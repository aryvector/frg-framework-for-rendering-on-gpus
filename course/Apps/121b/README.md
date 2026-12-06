# App 121b: a golf ball on the green

Lesson 121, closest hit and any hit. A golf ball sits on a mown green in the afternoon sun, its shadow beside it. The
ball is a sphere of only 224 triangles, yet it looks round: its **closest-hit shader** fetches the three corners of the
triangle the ray hit and blends their normals by the hit's **barycentric weights**, so the light turns smoothly from
one triangle to the next (only the outline, where no shading reaches, shows the triangles' edges). The dimples are a
normal map worked out from the texture coordinate, in **tangent space**: the closest-hit shader builds each triangle's
frame from its edges and turns the map's normal into the world. The green asks a **shadow ray** whether the sun is
seen. It also uses two older lessons: [33](../../lessons/33-tangent-space.html) (the frame T, B, N
from how the position and the coordinate change across the triangle, T made square to N, B by the frame's handedness)
and [120](../../lessons/120-ray-generation-and-miss-shaders.html) (the closest hit that colours by its instance's custom index
and sends a shadow ray with a miss shader of its own, miss index 1, and the binding table's second miss record).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Ball>(argc, argv)`.
- `Source/Ball.hpp` and `Source/Ball.cpp`: the class `Apps::Ball`, derived from `FRG::Framework::App`: its Setup and
  its frames.
- `Source/Shaders/camera.rgen`: the ray generation shader, the camera.
- `Source/Shaders/sky.rmiss`: miss index 0, the sky.
- `Source/Shaders/shadow.rmiss`: miss index 1, the sun seen.
- `Source/Shaders/surface.rchit`: the closest-hit shader of the ball and the green, and the green's shadow rays.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/surface.rchit`.

## The device and the scene

- The device: App 121a's (compute as well as graphics; `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations`, `VK_KHR_ray_tracing_pipeline`; `accelerationStructure`, `rayTracingPipeline`,
  `bufferDeviceAddress`).
- Two bottom levels, each built by `RayTracing::BuildBottomLevel` from one mesh whose vertices (`Common::Vertex3D`, 32
  bytes: position, normal, uv) and indices are in two `Resources::HostBuffer`s with the usages build input, read only;
  shader device address; and storage buffer. The ball, `Common::MakeSphere(1, 16, 8)`: 16 slices around, 8 stacks
  from pole to pole, 224 triangles; its two buffers are members, kept for every frame, since the closest-hit shader
  reads them. The green, `Common::MakePlane(1, 1)`; its buffers may go once its build is done.
- One top level, `RayTracing::BuildTopLevel`, of two instances made with `MakeInstance`, mask 0xFF. Logged:
  `the ball, 224 triangles, on the green: a top level of N bytes`.

| Instance | Mesh | Transform (read from the right) | Custom index |
|---|---|---|---|
| the ball | sphere | a turn of 30° about x; a turn of 20° about y; a move to (0, 1, -4.5) | 0 |
| the green | plane | a scale by 200 | 1 |

The ball's turns tip its poles away from straight up: its own space is not the world's.

## The pipeline and the binding table

- The picture: App 121a's (the target's size, `R8G8B8A8_UNORM`, storage and transfer source, blitted onto the target).
- The set: binding 0, the picture, a storage image in `GENERAL`, for the ray generation stage; binding 1, the top
  level, for the ray generation and closest-hit stages; bindings 2 and 3, the ball's vertices and indices, storage
  buffers, for the closest-hit stage.
- The pipeline, with `RtPipelineBuilder`: the stages `camera.rgen`, `sky.rmiss`, `shadow.rmiss`, `surface.rchit`; the
  groups, in this order: 0 a general group of `camera.rgen`, 1 of `sky.rmiss`, 2 of `shadow.rmiss`, 3 a triangle hit
  group of `surface.rchit`; recursion depth 2; the set's layout.
- The binding table, laid out by hand, as Lesson 120's App A lays it out: the ray generation region, one record; the
  miss region, two records a stride apart, group 1's handle then group 2's; the hit region at the next multiple of the
  base alignment, one record, group 3's. Logged: `the binding table: 128 bytes, 2 miss records at 32, the hit record
  at 96` (the numbers are this GPU's).
- One frame: App 121a's.

## The shaders

They share these declarations, the contract with the app's set and with one another, and these constants, which the
checks depend on:

```glsl
// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT vec3 colour;          // the light the ray brings back
const vec3  kEye     = vec3(0.0, 1.2, 0.0);
const float kTanHalf = 0.40;                              // the tangent of half the angle of view, top to bottom

// sky.rmiss
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kHorizon = vec3(0.62, 0.72, 0.84);
const vec3 kZenith  = vec3(0.12, 0.28, 0.66);

// shadow.rmiss
layout(location = 1) rayPayloadInEXT float sunSeen;

// surface.rchit
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) readonly buffer Vertices { float vertices[]; };   // the ball's: 8 floats a vertex
layout(set = 0, binding = 3, std430) readonly buffer Indices { uint indices[]; };      // the ball's: 3 a triangle
layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT float sunSeen;
hitAttributeEXT vec2 bary;                                // the weights of the triangle's corners 1 and 2
const uint  kBall = 0u, kGreen = 1u;                      // the custom indices
const vec3  kSunDirection = vec3(-0.5025, 0.7035, 0.5025);   // from the left, above, behind the camera
const vec3  kSkyLight     = vec3(0.20, 0.24, 0.30);
const vec3  kSunLight     = vec3(1.00, 0.94, 0.82);
const vec3  kBallColour   = vec3(0.82, 0.82, 0.80);
const vec2  kDimples      = vec2(24.0, 12.0);             // dimples around the ball, and from pole to pole
const float kDimpleRadius = 0.38;                         // in a dimple's cell, which is 1 across
const float kDimpleSlope  = 1.5;
const vec3  kGrass[2]     = vec3[2](vec3(0.09, 0.26, 0.05), vec3(0.13, 0.34, 0.07));
const float kStripeWide   = 1.2;
```

- `camera.rgen`: App 121a's camera from `kEye`, flags `gl_RayFlagsOpaqueEXT`, greatest distance 1000, the sRGB curve
  on the store.
- `sky.rmiss`: `up = sqrt(clamp(2.5 normalize(gl_WorldRayDirectionEXT).y, 0, 1))`; the colour is
  `mix(kHorizon, kZenith, up)`.
- `shadow.rmiss`: `sunSeen = 1.0`.
- `surface.rchit`, the point hit is `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT gl_HitTEXT`:
  - **the green** (custom index `kGreen`): `grass = kGrass[int(floor(point.x / kStripeWide)) & 1]`. Set `sunSeen` to 0;
    trace the shadow ray from the point towards `kSunDirection`, flags `gl_RayFlagsOpaqueEXT |
    gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT`, cull mask 0xFF, record offset 0, record
    stride 1, miss index 1, least distance 0.001, greatest 1000, payload location 1. The colour:
    `grass (kSkyLight + kSunLight kSunDirection.y sunSeen)`.
  - **the ball**: corner k (0, 1, 2) of triangle `gl_PrimitiveID` is vertex `indices[3 gl_PrimitiveID + k]`, whose 8
    floats from `vertices[8 index]` are its position (3), normal (3) and uv (2). The weights
    `w = (1 - bary.x - bary.y, bary.x, bary.y)`; the normal `n = normalize(w0 n0 + w1 n1 + w2 n2)`; the coordinate
    `uv = w0 uv0 + w1 uv1 + w2 uv2`.
  - The triangle's frame: `e1 = p1 - p0`, `e2 = p2 - p0`, `d1 = uv1 - uv0`, `d2 = uv2 - uv0`,
    `det = d1.x d2.y - d2.x d1.y`, `dP/du = (e1 d2.y - e2 d1.y) / det`, `dP/dv = (e2 d1.x - e1 d2.x) / det`. Into the
    world with `toWorld = mat3(gl_ObjectToWorldEXT)`: `N = normalize(toWorld n)`, `U = toWorld dP/du`,
    `V = toWorld dP/dv`; `T = normalize(U - N (N . U))`; `B = cross(N, T)`, turned round where `B . V` is below 0.
  - The dimple's normal in tangent space: `d = fract(uv kDimples) - 0.5`; where `length(d)` is at least
    `kDimpleRadius`, `m = (0, 0, 1)`; inside, `m = normalize((-d kDimpleSlope, 1))`. The shading normal
    `s = normalize(T m.x + B m.y + N m.z)`; the colour `kBallColour (kSkyLight + kSunLight max(s . kSunDirection, 0))`.

## Options

None of its own: the standard ones. The checks run at 640 x 480 (`--width 640 --height 480`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/surface.rchit`: **The closest hit finds the triangle it hit**, and **The tangent frame's B is
square to N and T**.

Stage 5, the picture, at 640 x 480:

- Between the dimples, the ball is round, not cut into faces
- Each corner's normal has its own weight
- The normal is turned into the world
- A dimple's upper wall, turned from the sun
- The same dimple's lower wall, facing the sun
- A dimple low on the ball, its wall turned right away from the sun
- The ball's shadow on the green
- The green in the sun

Stage 4 catches what changes no pixel here: the ball's buffers without storage usage, and the top level's binding
without the closest-hit stage. Five choices no check can see here, measured: the blended normal not made of length 1,
T not made square to N, B taken as minus `cross(N, T)` without the test (on this ball that sign is right wherever a
check can see; on another mesh it is not), recursion depth 1, and the miss region one record long. Do as above.

## Running it

```
RunApps.bat 121b
```
