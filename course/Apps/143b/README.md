# App 143b: Snell's window

Lesson 143, total internal reflection. You lie on the floor of a pool and look up. The whole sky, from one horizon to
the other, comes through one bright circle of the water's surface, **Snell's window**: a ray from under the water
leaves for the air only if it meets the surface at less than 48.8 degrees, the critical angle of water. Past the
window's edge the surface is a **mirror**: no refracted ray exists, every ray reflects, and the pool and its balls are
seen in it upside down. Close to the edge, Fresnel's reflection rises fast, so the window's rim darkens towards the
mirror. Ray traced with a ray tracing pipeline, 128 paths a pixel, 512 by 288. It also uses two older lessons:

- [Lesson 122](../../lessons/122-intersection-shaders.html), **intersection shaders**: nothing in this scene is made of
  triangles. The bottom level holds boxes: one the pool's own box, which every ray starts inside and leaves by one of
  its six faces, and one round each ball. One intersection shader finds the face a ray leaves the pool by, or the
  point it meets a ball at, and reports it with a hit kind that says what was met.
- [Lesson 142](../../lessons/142-russian-roulette.html), **Russian roulette**: the pool is lit only by the sky through
  the window, and the light goes round the tiles and the mirror many times before it reaches the eye. After three sure
  bounces a path goes on with the chance of its throughput's largest channel, at most 0.95, and is divided by it.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::SnellsWindow>(argc, argv)`.
- `Source/SnellsWindow.hpp` and `Source/SnellsWindow.cpp`: the class `Apps::SnellsWindow`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the scene, the picture, the set, the pipeline, the binding
  table) and its frame.
- `Source/Shaders/paths.rgen`: the ray generation shader: the camera and the paths.
- `Source/Shaders/nothing.rmiss`: miss index 0, for a ray that meets nothing.
- `Source/Shaders/shapes.rint`: the intersection shader: the pool from inside, and the balls.
- `Source/Shaders/shapes.rchit`: the closest-hit shader, which hands back what was met.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/shapes.rint`.

## The device and the scene

- The device: compute as well as graphics; the extensions `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`,
  `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`.
- **The pool**: the water fills the box from (-4, -3, -4) to (4, 0, 4); its top, y = 0, is the surface. Primitive 0.
- **The balls**, primitives 1 to 4, each a centre, a radius and a colour:

  | Ball | Centre | Radius | Colour |
  |---|---|---|---|
  | 1 | (-1.3, -2.45, -0.9) | 0.55 | (0.85, 0.18, 0.12) |
  | 2 | (1.0, -2.6, -1.8) | 0.40 | (0.92, 0.78, 0.15) |
  | 3 | (0.2, -2.5, -0.3) | 0.50 | (0.90, 0.90, 0.88) |
  | 4 | (1.5, -0.9, -0.6) | 0.45 | (0.95, 0.45, 0.10) |

- The balls go into one `Resources::HostBuffer` with storage-buffer usage, 32 bytes a ball (std430): its centre and
  radius as one `vec4`, its colour and a float of padding as another. A member: the shaders read it every frame.
- The boxes, `VkAabbPositionsKHR`: the pool's own first, then for each ball its centre less the radius and its centre
  plus it on x, y and z; in a second `HostBuffer` with the usages build input, read only, and shader device address.
- One bottom level, `RayTracing::BuildBottomLevel` (Lesson 118), of one geometry of type
  `VK_GEOMETRY_TYPE_AABBS_KHR`, opaque, stride `sizeof(VkAabbPositionsKHR)`, its range's `primitiveCount` 5.
- One top level, `RayTracing::BuildTopLevel`, of one instance made with `MakeInstance`, its transform the identity.
  Logged: `the pool and 4 balls in 5 boxes: a bottom level of N bytes`.
- `--samples 0` ends Setup with `InvalidArgument`.

## The picture, the set, the pipeline, the binding table and the frame

- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by the rays,
  blitted onto the target.
- The set: binding 0, the picture, a storage image in `GENERAL`, for the ray generation stage; binding 1, the top
  level, for the ray generation stage; binding 2, the balls, a storage buffer, for the ray generation and
  intersection stages.
- The pipeline: `RayTracing::RtPipelineBuilder` with four shaders and three groups, in this order: group 0 a general
  group of `paths.rgen`, group 1 a general group of `nothing.rmiss`, group 2 a procedural hit group of `shapes.rint`
  and `shapes.rchit`. Maximum recursion depth 1; the set's layout; 8 bytes of push constants for the ray generation
  stage (`SnellsWindow::Push`): `uint32_t samples, seed`.
- The binding table: three regions of one record each, every region on the base alignment, each record's stride the
  handle size rounded up to the handle alignment (as Lesson 122's apps make it).
- **The frame**: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants;
  `vkCmdTraceRaysKHR` of the target's width and height; the picture to `TRANSFER_SRC_OPTIMAL`; the target from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`.

## The shaders

What a ray met travels in the payload, at location 0 in every shader that uses it:

```glsl
struct Hit
{
    vec3  normal;   // on the ray's side, length 1
    float t;        // -1: nothing met
    uint  kind;     // kFloor, kSurface, kWall or kBall
    int   shape;    // 0 the pool, 1 to 4 the balls
};
```

- **`shapes.rint`** writes a hit attribute, `vec3 normal`, of length 1 and facing the ray, and reports a distance and
  a hit kind: `kFloor` 0, `kSurface` 1, `kWall` 2, `kBall` 3. For primitive 0, the pool from inside: on each axis the
  distances to the box's two planes, the farther of the two; the ray leaves by the nearest of those three; the normal,
  on that axis, minus the sign of the ray's direction; the kind `kWall` for an x or z face, and for a y face
  `kSurface` going up, `kFloor` going down. For a ball (`balls[gl_PrimitiveID - 1]`): the quadratic in the ray's
  distance, the nearer root, the normal from the centre to the point over the radius; kind `kBall`. Nothing reported
  where the ray passes the ball by. For both: the normal is written only for a distance from `gl_RayTminEXT` to
  `gl_RayTmaxEXT`, a report the ray's range lets through; for any other, or a NaN, the shader returns first (Lesson 143,
  Step 16).
- **`shapes.rchit`** copies the normal, `gl_HitTEXT`, `gl_HitKindEXT` and `gl_PrimitiveID` into the payload.
  **`nothing.rmiss`** sets the payload's `t` to -1.
- **`paths.rgen`** starts with these lines and constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_tracing : require

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct Ball
{
    vec4 centreRadius;
    vec4 colour;
};
layout(set = 0, binding = 2, std430) readonly buffer Balls { Ball balls[]; };

layout(push_constant) uniform Push
{
    uint samples;   // paths a pixel
    uint seed;      // mixed into every pixel's random numbers
} push;

const float kPi = 3.14159265358979;
const uint  kFloor = 0u, kSurface = 1u, kWall = 2u, kBall = 3u;

// The camera: under water near the floor, looking up the pool; kTanHalf the tangent of half the angle of view,
// top to bottom.
const vec3  kEye     = vec3(0.0, -2.6, 3.0);
const vec3  kLookAt  = vec3(0.0, -0.4, -1.0);
const float kTanHalf = 0.62;

// The water: its index, and how much of each colour it takes away along a metre.
const float kWater   = 1.33;
const vec3  kAbsorb  = vec3(0.22, 0.06, 0.04);

// The tiles of the floor and the walls: kTile across, the grout kGrout of it.
const float kTile    = 0.5;
const float kGrout   = 0.08;
const vec3  kTileColour  = vec3(0.60, 0.80, 0.88);
const vec3  kGroutColour = vec3(0.18, 0.22, 0.26);

// The sky, above the water: brighter towards the top, and a glow round the sun.
const vec3  kHorizon = vec3(1.60, 1.70, 1.90);
const vec3  kZenith  = vec3(0.70, 1.10, 2.20);
const vec3  kSun     = vec3(0.3487, 0.8137, -0.4650);   // towards the sun: length 1
const vec3  kSunGlow = vec3(5.0, 4.6, 3.8);

// How a path ends: three sure bounces, then Russian roulette.
const int   kSureBounces  = 3;
const int   kMostSurfaces = 64;   // a guard: no path is longer
const float kNudge        = 1e-3;
```

- **The camera** as App A's (forward, right, up from `kEye` and `kLookAt`; a random point of the pixel; aspect the
  width over the height). **The random numbers**: Lesson 139's PCG in GLSL, each pixel's state
  `PixelRng(x, y, width, PcgHash(push.seed))`.
- **The sky** in a direction d: `mix(kHorizon, kZenith, max(d.y, 0)) + kSunGlow max(d.kSun, 0)^32`.
- **The tiles**: the two coordinates along the face (x and z on the floor, z and y on an x wall, x and y on a z wall)
  over `kTile`, their fractions; grout where either is within `kGrout / 2` of 0 or of 1.
- **A path**, `samples` times a pixel: every ray traced opaque, mask 0xFF, record offset 0, stride 1, miss 0, tMin 0,
  tMax 100. A ray that meets nothing ends the path. After every ray the throughput is multiplied by
  `exp(-kAbsorb t)`.
- **At the surface**, from below: `cos(i) = -d.n`, `eta` = 1.33, `sin^2(t) = eta^2 (1 - cos^2(i))`. At 1 or more, F is
  1: total internal reflection. Otherwise `cos(t) = sqrt(1 - sin^2(t))` and F is the exact Fresnel reflectance,
  `rs = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, `rp = (cos(i) - eta cos(t)) / (cos(i) + eta cos(t))`,
  `F = (rs^2 + rp^2) / 2`. A new number below F reflects, `d + 2 cos(i) n`, from the point plus `kNudge n`, and the
  path goes on; otherwise the path ends with the sky along the refracted direction,
  `normalize(eta d + (eta cos(i) - cos(t)) n)`, times the throughput. The throughput is never multiplied by F.
- **At a tile or a ball**: a diffuse bounce, the colour (the ball's, or the tile's or the grout's) times the
  throughput, a cosine-weighted direction about the normal, from the point plus `kNudge n`. From the third such bounce
  on, Russian roulette: the chance of going on is the throughput's largest channel, at most 0.95; a new number at or
  above it ends the path; a path that goes on has its throughput divided by it.
- **The pixel**: the paths' radiance over `samples`; the picture is `1 - exp(-x)`, a channel at a time, alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel | 128 |
| `--seed N` | mixed into every pixel's random numbers | 143 |

The checks run at 512 x 288 (`--width 512 --height 288`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, the intersection shader: The intersection shader reports what it found. Stage 5, the picture:

- Snell's window: the sky, straight up
- The window's edge, at 48.8 degrees
- Past the edge, the surface is a mirror
- The sun, where the bent rays find it
- The white ball, its near side found by the intersection shader
- The white ball's top edge, inside its box
- Russian roulette keeps the light of the deep bounces

Lesson 143, Step 7 has every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 143b
```
