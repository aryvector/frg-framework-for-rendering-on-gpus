# App 122a: a strand of DNA

Lesson 122, intersection shaders. A short strand of DNA lies across the picture against a dark backdrop: two
backbones winding round each other, and between them the base pairs, eighty beads in all. Not one bead is made of
triangles. The bottom level holds only a **box** around each bead, geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR`; for
every box a ray enters, an **intersection shader** solves the ray-sphere quadratic and, if the ray meets the bead,
reports the distance to the nearer point and hands its normal on in a **hit attribute**. The closest-hit shader lights
that point with Blinn-Phong. It also uses two older lessons:
[114](../../lessons/114-acceleration-structure-basics.html) (a bottom level's geometry and its range: the boxes, their
stride and their count; and the instance's transform, column by column) and
[09](../../lessons/09-lighting-from-scratch.html) (Blinn-Phong: ambient, a diffuse term cut off at 0, and a white
highlight from the halfway vector, every vector made of length 1).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Helix>(argc, argv)`.
- `Source/Helix.hpp` and `Source/Helix.cpp`: the class `Apps::Helix`, derived from `FRG::Framework::App`: its Setup
  and its frames.
- `Source/Shaders/camera.rgen`: the ray generation shader, the camera.
- `Source/Shaders/sky.rmiss`: miss index 0, the backdrop.
- `Source/Shaders/bead.rint`: the intersection shader, which finds the bead inside its box.
- `Source/Shaders/bead.rchit`: the closest-hit shader, which lights the point found.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/bead.rint`.

## The device and the scene

- The device: compute as well as graphics; the extensions `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`,
  `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`.
- The beads, in the helix's own space: 20 rungs up the y axis, rung k (0 to 19) at the height
  `kRise (k - 9.5)`, `kRise` = 0.45, turned `kTwist k` degrees about y, `kTwist` = 30. With `out` = (cos, 0, sin) of that
  angle and `axis` = (0, height, 0), each rung adds four beads, in this order: the first backbone at `axis + out`, the
  second at `axis - out`, both of radius 0.30; then the two bases at `axis + 0.45 out` and `axis - 0.45 out`, of
  radius 0.22. Eighty beads; bead `4k + m` is rung k's m-th.
- Colours: the first backbone (0.85, 0.45, 0.12), the second (0.20, 0.42, 0.85). The bases by `k % 4`: A-T, T-A, G-C,
  C-G, with A (0.25, 0.70, 0.25), T (0.80, 0.20, 0.20), G (0.85, 0.75, 0.15) and C (0.55, 0.25, 0.80).
- The beads go into one `Resources::HostBuffer` with storage-buffer usage, 32 bytes a bead (std430): its centre and
  radius as one `vec4`, its colour and a float of padding as another. A member: the shaders read it every frame.
- A box around each bead, a `VkAabbPositionsKHR` of the centre less the radius and the centre plus it on x, y and z,
  in a second `HostBuffer` with the usages build input, read only, and shader device address; it may go once the
  build is done.
- One bottom level, `RayTracing::BuildBottomLevel` (Lesson 118), of one geometry you fill yourself (there is no
  `DescribeTriangles` for boxes): a `RayTracing::BlasGeometry` whose geometry is of type `VK_GEOMETRY_TYPE_AABBS_KHR`,
  flags `VK_GEOMETRY_OPAQUE_BIT_KHR`, its `aabbs` member's `sType`
  `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR`, the boxes' device address and the stride
  `sizeof(VkAabbPositionsKHR)`, 24 bytes; its range's `primitiveCount` the number of boxes, 80.
- One top level, `RayTracing::BuildTopLevel`, of one instance made with `MakeInstance`, mask 0xFF. Its transform, read
  from the right: a scale by 0.8; a turn of -75° about z; a move to (0, -0.1, -6.2). Logged:
  `80 beads in 80 boxes: a bottom level of N bytes`.

The instance is scaled and turned on purpose: the helix's own space is not the world's, and a ray's direction in the
helix's space is not of length 1.

## The pipeline and the binding table

- The picture: an image of the target's size, `R8G8B8A8_UNORM`, with storage and transfer-source usage. The rays
  write it in `GENERAL`; each frame it is blitted onto the target (with `--window` a swapchain image, made without
  storage usage).
- The set: binding 0, the picture, a storage image in `GENERAL`, for the ray generation stage; binding 1, the top
  level, for the ray generation stage; binding 2, the beads, a storage buffer, for the intersection and closest-hit
  stages.
- The pipeline, with `RtPipelineBuilder`: the stages `camera.rgen`, `sky.rmiss`, `bead.rint`, `bead.rchit`; the
  groups, in this order: 0 a general group of `camera.rgen`, 1 of `sky.rmiss`, 2 a **procedural hit group** of
  `bead.rint` and `bead.rchit` (`AddProceduralHitGroup`: the intersection first, then the closest hit); recursion
  depth 1; the set's layout.
- The binding table, laid out by hand: three regions of one record each, each region on the base alignment. Logged:
  `the binding table: 96 bytes, the miss record at 32, the hit record at 64` (the numbers are this GPU's).
- One frame: the picture to `GENERAL`, bind the pipeline and the set, trace one ray for each pixel, the picture to
  `TRANSFER_SRC_OPTIMAL`; the target to `TRANSFER_DST_OPTIMAL`, the blit, the target to its `FinalLayout()`.

## The shaders

They share these declarations, the contract with the app's set and with one another, and these constants, which the
checks depend on:

```glsl
// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT vec3 colour;          // the light the ray brings back
const vec3  kEye     = vec3(0.0, 0.0, 0.0);
const float kTanHalf = 0.40;                              // half the angle of view, top to bottom

// sky.rmiss
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kLow  = vec3(0.010, 0.012, 0.020);
const vec3 kHigh = vec3(0.060, 0.080, 0.130);

// bead.rint and bead.rchit
struct Bead { vec4 centreRadius; vec4 colour; };
layout(set = 0, binding = 2, std430) readonly buffer Beads { Bead beads[]; };
hitAttributeEXT vec3 normal;                              // the normal at the point, in the helix's space

// bead.rchit
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3  kLightDirection = vec3(-0.4364, 0.6547, 0.6172);   // towards the light: length 1
const float kAmbient        = 0.10;
const float kShininess      = 32.0;
```

- `camera.rgen`: through each pixel's centre, `screen` from -1 to 1, the direction
  `normalize(screen.x (width / height) kTanHalf, -screen.y kTanHalf, -1)`; the payload set to 0, then one ray from
  `kEye`, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, record offset 0, stride 1, miss index 0, least distance
  0.001, greatest 1000, payload location 0; the colour stored with the sRGB curve on each channel (Lesson 46).
- `sky.rmiss`: `up = clamp(2.5 normalize(gl_WorldRayDirectionEXT).y + 0.5, 0, 1)`; the colour is `mix(kLow, kHigh, up)`.
- `bead.rint`, run for each box a ray enters: the bead `beads[gl_PrimitiveID]`; in the helix's own space,
  `o = gl_ObjectRayOriginEXT - centre` and `d = gl_ObjectRayDirectionEXT`; `a = d . d`, `b = o . d`,
  `c = o . o - r r`, `disc = b b - a c`. Below 0, report nothing. Otherwise `t = (-b - sqrt(disc)) / a`, the nearer
  root; the normal `(o + t d) / r`, written **before** `reportIntersectionEXT(t, 0u)`.
- `bead.rchit`: the material `beads[gl_PrimitiveID].colour.rgb`; `N = normalize(mat3(gl_ObjectToWorldEXT) normal)`,
  `L = kLightDirection`, `V = -normalize(gl_WorldRayDirectionEXT)`, `H = normalize(L + V)`;
  `colour = (kAmbient + max(0, N . L)) material + pow(max(0, N . H), kShininess)`, the highlight white.

## Options

None of its own: the standard ones. The checks run at 640 x 360 (`--width 640 --height 360`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/bead.rint`: **The intersection shader reports what it found**, and **It solves the quadratic**.

Stage 5, the picture, at 640 x 360:

- The backdrop where no bead is
- A bead's lit front
- The highlight: a white spot, Blinn's size
- A bead's side turned from the light: ambient only
- A bead's edge, at the edge of its box
- The last bead
- A ray through a box that misses its bead

Stage 4 catches, before any check of the picture: the beads' binding without the intersection stage, and the
procedural group's two shaders the other way round. Two choices no check can see here, measured: the normal written
after `reportIntersectionEXT` (undefined: write it before), and the geometry not opaque (there is no any hit to skip).
Do as above.

## Running it

```
RunApps.bat 122a
```
