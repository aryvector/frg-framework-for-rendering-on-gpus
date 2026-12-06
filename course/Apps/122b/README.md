# App 122b: hills under broken cloud

Lesson 122, intersection shaders. Green hills, rock and snow on the heights, lakes in the hollows, and a layer of
broken cloud overhead whose shadows lie on the ground. Nothing in the scene is a triangle. The ground is a **height
field**: the bottom level holds a box around each of its 120 tiles, and the ground's **intersection shader** marches
along the ray inside the box, each step a part of the height above the ground, until the ray goes under it; then it
halves the last step to find the point and reports it. The clouds are one thin box: their intersection shader finds
where the ray crosses the plane at height 10, and reports it with a hit kind of its own. It also uses two older
lessons: [121](../../lessons/121-closest-hit-and-any-hit-shaders.html) (an **any-hit shader** in the cloud's hit group,
on geometry that is not opaque, ignores every candidate where the cloud is thin: the gaps) and
[120](../../lessons/120-ray-generation-and-miss-shaders.html) (the ground's closest hit sends a **shadow ray** with a
miss shader of its own, miss index 1, the binding table's second miss record, recursion depth 2; here the shadow ray
is not opaque, so it passes through the gaps too).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Terrain>(argc, argv)`.
- `Source/Terrain.hpp` and `Source/Terrain.cpp`: the class `Apps::Terrain`, derived from `FRG::Framework::App`: its
  Setup and its frames.
- `Source/Shaders/camera.rgen`: the ray generation shader, the camera.
- `Source/Shaders/sky.rmiss`: miss index 0, the sky.
- `Source/Shaders/shadow.rmiss`: miss index 1, the sun seen.
- `Source/Shaders/terrain.rint`: the ground's intersection shader, the march.
- `Source/Shaders/cloud.rint`: the cloud layer's intersection shader, a plane.
- `Source/Shaders/cloud.rahit`: the cloud layer's any-hit shader, the gaps.
- `Source/Shaders/surface.rchit`: the closest-hit shader of the ground and the clouds, and the ground's shadow rays.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/terrain.rint`.

## The device and the scene

- The device: App 122a's (compute as well as graphics; `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations`, `VK_KHR_ray_tracing_pipeline`; `accelerationStructure`, `rayTracingPipeline`,
  `bufferDeviceAddress`).
- The height field, `kWater` = -1.2:
  `Height(x, z) = 2.2 sin(0.21 x + 0.4) cos(0.17 z) + 1.1 sin(0.43 x - 0.31 z + 1.3) + 0.45 sin(0.9 x + 0.83 z)`, and
  the ground `max(Height(x, z), kWater)`: where the height is below -1.2, a lake.
- The tiles: 12 across and 10 deep, each 6 across, from x -36 to 36 and z -60 to 0, row by row from the far row
  (z -60), each row from the left. Tile (i, j) runs from x `-36 + 6 i` and z `-60 + 6 j`. Its box: from height
  `kWater - 0.05` to the highest ground on a grid of 33 x 33 samples over the tile (edges included) plus `kMargin`,
  0.3 (the ground rises at most 1.34 for each unit across: never more than that between two samples). The 120 boxes
  go into a `Resources::HostBuffer` with the usages build input, read only; shader device address; and storage
  buffer: the ground's intersection shader reads its box from it. A member.
- The cloud layer: one box, from (-80, 9.9, -120) to (80, 10.1, 10), in a second `HostBuffer` (build input and device
  address), which may go once the build is done.
- One bottom level, `RayTracing::BuildBottomLevel`, of two geometries of type `VK_GEOMETRY_TYPE_AABBS_KHR`, each filled
  as App 122a fills its one (stride 24): geometry 0, the 120 tiles, flags `VK_GEOMETRY_OPAQUE_BIT_KHR`; geometry 1,
  the cloud box, **no flags**: not opaque, so the cloud's any hit runs.
- One top level of one instance of it, the identity transform: the world is the bottom level's space. Logged:
  `120 tiles, the highest box top H, and the cloud layer: a bottom level of N bytes`.

## The pipeline and the binding table

- The picture: App 122a's.
- The set: binding 0, the picture, for the ray generation stage; binding 1, the top level, for the ray generation and
  closest-hit stages; binding 2, the tiles' boxes, a storage buffer, for the intersection stage.
- The pipeline, with `RtPipelineBuilder`: the stages `camera.rgen`, `sky.rmiss`, `shadow.rmiss`, `terrain.rint`,
  `cloud.rint`, `cloud.rahit`, `surface.rchit`; the groups, in this order: 0 a general group of `camera.rgen`, 1 of
  `sky.rmiss`, 2 of `shadow.rmiss`, 3 a procedural hit group of `terrain.rint` and `surface.rchit`, 4 a procedural hit
  group of `cloud.rint`, `surface.rchit` and `cloud.rahit`; recursion depth 2; the set's layout.
- The binding table, laid out by hand: the ray generation region, one record; the miss region, two records a stride
  apart, group 1's handle then group 2's; the hit region at the next multiple of the base alignment, two records a
  stride apart, group 3's then group 4's. A hit on geometry k of the bottom level takes hit record k (the trace's record
  stride is 1). Logged: `the binding table: 160 bytes, 2 miss records at 32, 2 hit records at 96` (this GPU's numbers).
- One frame: App 122a's.

## The shaders

They share these declarations and constants:

```glsl
// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT vec3 colour;
const vec3  kEye     = vec3(0.0, 3.6, -1.0);
const vec3  kForward = vec3(0.0, -0.1736, -0.9848);       // 10 degrees down
const vec3  kUp      = vec3(0.0, 0.9848, -0.1736);
const vec3  kRight   = vec3(1.0, 0.0, 0.0);
const float kTanHalf = 0.40;

// sky.rmiss: App 121b's sky
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kHorizon = vec3(0.62, 0.72, 0.84);
const vec3 kZenith  = vec3(0.12, 0.28, 0.66);

// shadow.rmiss
layout(location = 1) rayPayloadInEXT float sunSeen;

// terrain.rint
layout(set = 0, binding = 2, std430) readonly buffer Tiles { float tiles[]; };   // 6 floats a box
hitAttributeEXT vec3 normal;
const float kWater = -1.2, kStepFraction = 0.4, kLeastStep = 0.05;
const int   kMostSteps = 96, kHalvings = 8;

// cloud.rint
hitAttributeEXT vec3 normal;
const float kCloudHeight = 10.0;

// cloud.rahit
hitAttributeEXT vec3 normal;
const float kCover = 0.15;

// surface.rchit
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT float sunSeen;
hitAttributeEXT vec3 normal;
const uint  kGround = 0u, kCloud = 1u;                    // the hit kinds
const vec3  kSunDirection = vec3(-0.8772, 0.4335, -0.2064);   // from the left, low, a little beyond: length 1
const vec3  kSkyLight = vec3(0.20, 0.24, 0.30), kSunLight = vec3(1.00, 0.94, 0.82);
const float kLift  = 0.05;
const float kWater = -1.2, kSnow = 2.4;
const vec3  kLake = vec3(0.05, 0.14, 0.24), kGrass = vec3(0.18, 0.36, 0.08);
const vec3  kRock = vec3(0.32, 0.28, 0.24), kWhite = vec3(0.85, 0.87, 0.90);
const vec3  kCloudColour = vec3(0.80, 0.82, 0.87);
const vec3  kHaze = vec3(0.62, 0.72, 0.84);
const float kHazeFall = 0.008;
```

- `camera.rgen`: the direction `normalize(kRight screen.x (width / height) kTanHalf - kUp screen.y kTanHalf +
  kForward)`; the ray from `kEye` with flags **`gl_RayFlagsNoneEXT`** (the clouds' any hit must run), otherwise as App
  122a's camera, the sRGB curve on the store.
- `sky.rmiss`: `up = sqrt(clamp(2.5 normalize(gl_WorldRayDirectionEXT).y, 0, 1))`; `mix(kHorizon, kZenith, up)`.
- `shadow.rmiss`: `sunSeen = 1.0`.
- `terrain.rint`, run for each tile's box a ray enters, in the bottom level's space (`gl_ObjectRayOriginEXT`,
  `gl_ObjectRayDirectionEXT`): the box `tiles[6 gl_PrimitiveID]` to `[6 gl_PrimitiveID + 5]`. Where the ray is inside
  it: for each axis `(least - o) / d` and `(greatest - o) / d`; `enter` the largest of the three smaller ones and
  `gl_RayTminEXT`, `leave` the smallest of the three larger ones and `gl_RayTmaxEXT`; if `enter >= leave`, nothing.
  `Above(p) = p.y - max(Height(p.xz), kWater)`. If the ray is already under the ground at `enter`, report there.
  Otherwise, at most `kMostSteps` times while `t < leave`: `next = min(t + max(kStepFraction Above, kLeastStep),
  leave)`; if `Above` at `next` is at most 0, halve the gap from `t` to `next` `kHalvings` times (keep the half where
  the ray goes under) and report its far end. The normal: (0, 1, 0) on a lake; elsewhere `normalize(H(x - e, z) -
  H(x + e, z), 2e, H(x, z - e) - H(x, z + e))` with `e` = 0.01; written before `reportIntersectionEXT(t, 0u)`.
- `cloud.rint`: if `d.y` is 0, nothing; `t = (kCloudHeight - o.y) / d.y`; the normal (0, -1, 0) for a ray going up,
  (0, 1, 0) going down; `reportIntersectionEXT(t, 1u)`.
- `cloud.rahit`: the point `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT gl_HitTEXT`;
  `Thickness(p) = sin(0.13 p.x + 0.7 sin(0.09 p.z)) sin(0.11 p.z + 0.5) + 0.5 sin(0.31 p.x + 0.23 p.z)`; below
  `kCover`, `ignoreIntersectionEXT`.
- `surface.rchit`: a hit of kind `kCloud` is `kCloudColour`. The ground: the point
  `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT gl_HitTEXT`; its albedo `kLake` at the lakes' level (at most
  `kWater + 0.001`), else `kWhite` above `kSnow`, else `kRock` where `normal.y < 0.72`, else `kGrass`. Set `sunSeen`
  to 0; trace the shadow ray from `point + normal kLift` towards `kSunDirection`, flags
  `gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT` (not opaque), cull mask 0xFF, record offset
  0, stride 1, miss index 1, least distance 0.001, greatest 1000, payload location 1. Lit:
  `albedo (kSkyLight + kSunLight max(normal . kSunDirection, 0) sunSeen)`; the colour
  `mix(lit, kHaze, 1 - exp(-kHazeFall gl_HitTEXT))`.

## Options

None of its own: the standard ones. The checks run at 640 x 360 (`--width 640 --height 360`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/terrain.rint`: **The ground's intersection shader reports what it found**.

Stage 5, the picture, at 640 x 360:

- The sky through a gap in the clouds
- A cloud
- The ground in the sun
- Under a cloud: its shadow
- A lake
- A summit
- A far hill, behind the near ones
- Sunlit ground, not shadowed by itself

Stage 4 catches, before any check of the picture: the tiles' binding without the intersection stage, and the top
level's binding without the closest-hit stage. Four choices no check can see here, measured: each step the whole
height above the ground, no halving, a ray that comes into a box under the ground left unreported (each moves pixels
no check reads), and recursion depth 1 (this GPU traces deeper than it is told). Do as above.

## Running it

```
RunApps.bat 122b
```
