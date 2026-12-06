# App 130a: mirror balls

Lesson 130, traced reflections. Four balls over a **polished checkerboard**, chrome, gold, copper and black glass, drawn
by a **ray tracing pipeline**. Every surface a camera ray meets sends a second ray in the **mirror direction** and shows
what that ray meets, as much of it as **Schlick's Fresnel** says: the floor a little where you look down on it and nearly
all at a grazing angle, the metal balls nearly all of it, tinted by their metal, and the black glass ball only a little,
except at its edge. A mirror ray that meets a ball sends its own, so the balls show each other, again and again, up to
`--bounces` mirror rays deep. It also uses two older lessons: [38](../../lessons/38-energy-conservation-and-fresnel.html)
(Schlick's Fresnel, how much of a reflection shows at each angle) and
[123](../../lessons/123-the-shader-binding-table.html) (a binding table laid out, checked and filled with
`QuerySbtLimits`, `PlanSbt`, `ValidateSbt`, `FillSbt` and `StridedRegion`, each instance's hit record chosen by its
binding table offset).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Mirrors>(argc, argv)`.
- `Source/Mirrors.hpp` and `Source/Mirrors.cpp`: the class `Apps::Mirrors`, derived from `FRG::Framework::App`: its
  option, its Setup and its frames.
- `Source/Shaders/camera.rgen`, `sky.rmiss`, `floor.rchit` and `mirror.rchit`: the pipeline's four shaders.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/mirror.rchit` by this path.

## The device, and how deep

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's
  `bufferDeviceAddress`.
- `--bounces N` (default 4): the most mirror rays one camera ray may lead to. The camera's ray is level 1 of the
  recursion and each mirror ray one level more, so the pipeline needs `N + 1` levels. Read
  `VkPhysicalDeviceRayTracingPipelinePropertiesKHR::maxRayRecursionDepth`, chained behind
  `VkPhysicalDeviceProperties2`; if `N + 1` is more, Setup ends with `InvalidArgument`. Logged:
  `bounces: N, a recursion depth of N + 1 of the M this GPU allows` (M is 31 on the course's GPU).

## The scene

Two bottom levels by `RayTracing::BuildBottomLevel` (Lesson 118): `Common::MakePlane(1, 1)` and
`Common::MakeSphere(1, 64, 32)`, each from `Resources::HostBuffer`s with the usages build input, read only, and shader
device address; a `TriangleMeshDesc` with a stride of `sizeof(Common::Vertex3D)`; `ValidateTriangles` (a problem ends
Setup, `InvalidArgument`); `DescribeTriangles`. Five instances through `MakeInstance`, in this order, in one top level
by `RayTracing::BuildTopLevel`:

| Instance | Transform | Custom index | Binding table offset |
|---|---|---|---|
| the floor | the plane scaled by 40 | 0 | 0 |
| the chrome ball | the sphere scaled by 0.7, moved to (0, 0.7, 0) | 1 | 1 |
| the gold ball | scaled by 0.5, moved to (-1.55, 0.5, 0.75) | 2 | 1 |
| the copper ball | scaled by 0.45, moved to (1.5, 0.45, 0.85) | 3 | 1 |
| the black glass ball | scaled by 0.42, moved to (0.7, 0.42, 1.75) | 4 | 1 |

The binding table offset chooses each instance's hit record, so its hit shader; the custom index tells the mirror shader
which ball it is. Logged: `the scene: a floor and 4 mirror balls, a top level of N bytes`.

## The shaders

Each at `#version 460` with `GL_EXT_ray_tracing`. Their contract with the app, and with each other:

```glsl
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;          // camera.rgen, both rchit
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;       // camera.rgen
layout(push_constant) uniform Bounces { uint bounces; } limit;                // both rchit
struct Ray { vec3 colour; uint depth; };   // what the ray saw; how many mirror rays came before it
layout(location = 0) rayPayloadEXT Ray ray;      // camera.rgen; rayPayloadInEXT in sky.rmiss and both rchit
layout(location = 1) rayPayloadEXT Ray bounce;   // both rchit: the payload of the mirror ray they trace
```

- `camera.rgen`: the eye (0, 1.35, 5.4) looking at (0, 0.55, 0); `forward = normalize(look - eye)`,
  `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`; for pixel p of a picture w x h,
  `screen = (p + 0.5) / (w, h) x 2 - 1` and the direction
  `normalize(forward + screen.x x 0.42 x w / h x right - screen.y x 0.42 x up)`. The ray from the eye, depth 0, tmin
  0.001, tmax 100, opaque, cull mask 0xFF, record offset 0, stride 0, miss index 0, payload location 0; its colour
  stored with alpha 1.
- `sky.rmiss`: from the direction d, `mix((0.92, 0.86, 0.78), (0.22, 0.42, 0.78), sqrt(clamp(d.y, 0, 1)))`; where
  `dot(d, normalize(-0.45, 0.65, 0.62)) > 0.9992`, the sun, (4.0, 3.7, 3.2).
- `floor.rchit`: the point is the ray's origin plus its direction times `gl_HitTEXT`; the normal (0, 1, 0); its
  square, `(floor(x) + floor(z)) & 1`, is (0.85, 0.85, 0.82) for 0 and (0.10, 0.10, 0.12) for 1. At depth
  `bounces` or more, the square's colour. Otherwise Fresnel with F0 = 0.04,
  `F = 0.04 + 0.96 x (1 - c)^5`, `c = max(dot(-dir, normal), 0)`; a mirror ray of depth + 1 in the direction
  `reflect(dir, normal)`, from the point moved 0.001 along the normal, tmin 0, tmax 100, opaque, record offset 0,
  stride 0, miss index 0, payload location 1; the colour `mix(square, what it saw, F)`.
- `mirror.rchit`: at depth `bounces` or more, black. Otherwise the normal from the ball's centre,
  `gl_ObjectToWorldEXT[3]`, to the point; the ball's F0 by `gl_InstanceCustomIndexEXT - 1`: chrome
  (0.95, 0.93, 0.88), gold (1.00, 0.78, 0.34), copper (0.95, 0.64, 0.54), black glass 0.04 in all three;
  `F = F0 + (1 - F0) x (1 - c)^5`, each channel, with c as the floor's; the mirror ray as the floor's; the colour
  `F x what it saw`.

## The pipeline, the table and every frame

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usages storage and transfer source.
  One set: binding 0 the top level (ray generation and closest hit), binding 1 the picture (ray generation).
- The pipeline, by `RayTracing::RtPipelineBuilder` (Lesson 119): the four stages; the groups in this order: general
  `camera.rgen` (0), general `sky.rmiss` (1), triangle hit group `floor.rchit` (2), triangle hit group `mirror.rchit`
  (3); recursion depth `bounces + 1`; the set's layout; a push constant range of 4 bytes for the closest-hit stage.
- The binding table (Lesson 123): `QuerySbtLimits`, `PlanSbt` for 1 miss and 2 hit records; the groups' handles by
  `vkGetRayTracingShaderGroupHandlesKHR`; a host-visible buffer, usages binding table and device address, of the
  table's size plus `baseAlignment`, its start moved up to a multiple of `baseAlignment` with `AlignUp`;
  `ValidateSbt` (a problem ends Setup, `InvalidArgument`); `FillSbt` with group 0 for ray generation, group 1 for the
  miss record, groups 2 and 3 for the hit records (refused: `InvalidArgument`); `Flush`; the four regions by
  `StridedRegion`. Logged: `the binding table: B bytes; the miss record at M, hit records at H, S bytes apart`.
- Every frame, in one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline bound with the set at
  the ray tracing bind point, `bounces` pushed, `vkCmdTraceRaysKHR` of the target's width by its height; the picture
  to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the picture blitted onto it pixel
  for pixel, the target left in its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--bounces N` | the most mirror rays one camera ray may lead to | 4 |

Try `--bounces 0` (no reflections: the balls black, the floor plain), `--bounces 1` (each ball shows the others
black, and the floor shows each ball black) and `--bounces 12` (hardly a change from 4). Each was run on the course's
GPU (Lesson 130, Step 20). The checks run with the default at 640 x 360, so other numbers may fail some of them.

## The checks (`expected.spec`)

Stage 3, `mirror.rchit`:

- The mirror balls trace their own mirror rays

Stage 5, the picture:

- The chrome ball shows the sky above it
- The gold ball is drawn by the mirror's hit group: the sky in it, tinted gold
- The black glass ball shines at its top edge, and only there
- Far off, the polished floor shows the sky
- Close up, the floor shows its own dark square
- The floor shows the gold ball
- The floor is drawn by the floor's hit group
- The floor's mirror rays do not hit the floor they leave

Stage 4 is where the recursion's mistakes show, and a table that `ValidateSbt` or `FillSbt` refuses, and the bounces
never pushed: RunApps runs the app with the validation layer on, and stops on any validation error, a crash or a failed
`Setup`. Hit records in the wrong order show at stage 5, in the picture. Lesson 130, Step 6 lists every mistake measured and where it
stops.

## Running it

```
RunApps.bat 130a
```
