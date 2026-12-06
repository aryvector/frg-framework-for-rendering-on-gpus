# App 120a: standing stones at sundown

Lesson 120, ray generation and miss. Five standing stones on a plain, the sun setting behind them. A ray tracing
pipeline draws it: the ray generation shader sends one ray through each pixel; where a ray meets nothing, the sky's
miss shader paints the sky and the sun's disc; where it meets the plain or a stone, the closest-hit shader colours it
and sends a **shadow ray** towards the sun, with a miss shader of its own that says the sun is seen. The shadows of the
stones reach towards the camera. It also uses two older lessons:
[119](../../lessons/119-the-ray-tracing-pipeline-builder.html) (`RtPipelineBuilder`: the four stages, the four groups
that name them in the order the binding table expects, the recursion depth a shadow ray needs, the set's layout) and
[46](../../lessons/46-gamma-and-colour.html) (the shaders work in light; the picture stores numbers, so the ray
generation shader encodes each channel with the sRGB curve before it stores it).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Sunset>(argc, argv)`.
- `Source/Sunset.hpp` and `Source/Sunset.cpp`: the class `Apps::Sunset`, derived from `FRG::Framework::App`: its
  Setup and its frames.
- `Source/Shaders/camera.rgen`: the ray generation shader, the camera.
- `Source/Shaders/sky.rmiss`: miss index 0, the sky and the sun.
- `Source/Shaders/shadow.rmiss`: miss index 1, the sun seen.
- `Source/Shaders/surface.rchit`: the closest-hit shader of the plain and the stones, and their shadow rays.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/sky.rmiss`.

## The device and the scene

- The device: compute as well as graphics; the extensions `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`,
  `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`.
- Two bottom levels, each built by `RayTracing::BuildBottomLevel` (Lesson 118) from one mesh whose vertices
  (`Common::Vertex3D`, 32 bytes, the position first) and indices are in two `Resources::HostBuffer`s with the usages
  build input, read only, and shader device address: the plain, `Common::MakePlane(1, 1)`; a stone,
  `Common::MakeCube(1)`.
- One top level, `RayTracing::BuildTopLevel`, of six instances made with `MakeInstance`, all with mask 0xFF. Each
  transform is read from the right, as matrices apply; with glm, `translate(...) * rotate(...) * scale(...)`:

| Instance | Mesh | Transform | Custom index |
|---|---|---|---|
| the plain | plane | a scale by 4,000 | 0 |
| stone 1 | cube | a scale by (0.8, 2.2, 0.6); a turn of 30° about y; a move to (-6.5, 1.1, -12) | 1 |
| stone 2 | cube | a scale by (1.0, 3.0, 0.6); a turn of 10°; a move to (-4.0, 1.5, -15) | 1 |
| stone 3 | cube | a scale by (1.1, 3.6, 0.6); a turn of -5°; a move to (-1.6, 1.8, -17) | 1 |
| stone 4 | cube | a scale by (0.9, 2.6, 0.6); a turn of 15°; a move to (1.2, 1.3, -16) | 1 |
| stone 5 | cube | a scale by (1.0, 3.2, 0.6); a turn of -20°; a move to (6.0, 1.6, -14) | 1 |

Each stone stands on the plain: its centre is half its height up. Logged: `the plain and 5 stones: a top level of N
bytes`.

## The pipeline and the binding table

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the ray generation shader, then blitted onto the target pixel for pixel (with `--window` the target is a
  swapchain image without storage usage; the blit converts its format).
- The set: binding 0, the picture, a storage image in `GENERAL`, for the ray generation stage; binding 1, the top
  level, for the ray generation and closest-hit stages.
- The pipeline, with `RtPipelineBuilder`: the stages `camera.rgen`, `sky.rmiss`, `shadow.rmiss`, `surface.rchit`; the
  groups, in this order: 0 a general group of `camera.rgen`, 1 a general group of `sky.rmiss`, 2 a general group of
  `shadow.rmiss`, 3 a triangle hit group of `surface.rchit`; recursion depth 2; the set's layout.
- The binding table, laid out by hand (the framework's own comes in Lesson 123), from the device's
  `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`: the stride is the handle size rounded up to the handle alignment;
  the ray generation region, one record, its size and stride the stride rounded up to the base alignment; the miss
  region next, two records a stride apart, group 1's handle then group 2's; the hit region at the next multiple of the
  base alignment, one record, group 3's. The buffer: host visible, usages shader binding table and shader device
  address, the base alignment larger than the table, and the table placed at the first address in it that is a
  multiple of the base alignment. The callable region is empty, all zeros. Logged: `the binding table: 128 bytes, 2
  miss records at 32, the hit record at 96` (the numbers are this GPU's).
- One frame, one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline and the set at the ray
  tracing bind point; `vkCmdTraceRaysKHR` over the target's width and height; the picture to `TRANSFER_SRC_OPTIMAL`;
  the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`.

## The shaders

They share these declarations, the contract with the app's set and with one another, and these constants, which the
checks depend on:

```glsl
// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT vec3 colour;          // the light the ray brings back
const vec3  kEye     = vec3(0.0, 1.5, 0.0);
const float kTanHalf = 0.40;                              // the tangent of half the angle of view, top to bottom

// sky.rmiss
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3  kHorizon      = vec3(1.00, 0.42, 0.12);
const vec3  kZenith       = vec3(0.04, 0.10, 0.32);
const vec3  kSunDirection = vec3(0.2074, 0.0698, -0.9758);   // 12 degrees to the right, 4 degrees up
const float kSunCosRadius = 0.99926;                         // cos(2.2 degrees)
const vec3  kSunColour    = vec3(0.90, 0.75, 0.45);
const float kGlowPower    = 400.0;

// shadow.rmiss
layout(location = 1) rayPayloadInEXT float sunSeen;

// surface.rchit
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT float sunSeen;
const vec3 kMaterial[2] = vec3[2](vec3(0.55, 0.36, 0.20), vec3(0.42, 0.40, 0.38));   // by custom index
const vec3 kSkyLight     = vec3(0.06, 0.08, 0.14);
const vec3 kSunLight     = vec3(0.95, 0.62, 0.34);
const vec3 kSunDirection = vec3(0.2074, 0.0698, -0.9758);
```

- `camera.rgen`: for launch (x, y) of a launch of width w and height h, `screen = ((x + 0.5) / w, (y + 0.5) / h) * 2
  - 1`; `direction = normalize((screen.x (w / h) kTanHalf, -screen.y kTanHalf, -1))`. Set `colour` to 0; trace from
  `kEye`, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, record offset 0, record stride 1, miss index 0, least distance
  0.001, greatest 10000, payload location 0. Store each channel of `colour` encoded with the sRGB curve: clamped to 0
  to 1, then `12.92 l` up to 0.0031308 and `1.055 l^(1/2.4) - 0.055` above; alpha 1.
- `sky.rmiss`: `direction = normalize(gl_WorldRayDirectionEXT)`. Where `dot(direction, kSunDirection)` is more than
  `kSunCosRadius`, the colour is `kSunColour`. Elsewhere `up = sqrt(clamp(2.5 direction.y, 0, 1))` and the colour is
  `mix(kHorizon, kZenith, up)` plus `kSunColour x 0.6 x max(dot, 0)^kGlowPower`.
- `shadow.rmiss`: `sunSeen = 1.0`.
- `surface.rchit`: `base = kMaterial[min(gl_InstanceCustomIndexEXT, 1)]`; the point hit is
  `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT gl_HitTEXT`. Set `sunSeen` to 0; trace the shadow ray from the
  point towards `kSunDirection`, flags `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT |
  gl_RayFlagsSkipClosestHitShaderEXT`, cull mask 0xFF, record offset 0, record stride 1, miss index 1, least distance
  0.001, greatest 10000, payload location 1. The colour: `base x (kSkyLight + kSunLight x sunSeen)`.

## Options

None of its own: the standard ones (`--width`, `--height`, `--frames` and the rest). Try `--width 1280 --height 720`.
The checks run at 640 x 360 (`--width 640 --height 360`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/sky.rmiss`: **The sky makes the ray's direction a unit vector**, and **The sun is found by its angle
to the ray**.

Stage 5, the picture, at 640 x 360:

- Looking up, the sky is deep blue
- At the horizon, the sky is warm
- The sun's disc
- Just outside the disc, the glow
- Sand in the sun
- A stone's shadow on the sand
- The stone's dark face is stored by the curve, not by 2.2
