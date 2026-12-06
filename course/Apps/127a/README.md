# App 127a: twins

Lesson 127, when inline beats a pipeline. One small scene, a checkered floor and three balls in a low sun, drawn
**twice in every frame**, side by side. The left view is drawn by a **ray tracing pipeline**: a ray generation shader,
a miss shader for the sky and one for shadows, a hit group for the floor and one for the balls, and a binding table
that says which runs when. The right view is drawn **inline**: one compute shader whose ray queries ask the same
questions and make the same decisions by branches. A third shader puts the two views side by side, compares them pixel
by pixel and draws a strip under them: the last frame's two times as bars, from a GPU timer, and a tile that is green
when the last frame's two views were the same in every pixel. It also uses two older lessons:
[119](../../lessons/119-the-ray-tracing-pipeline-builder.html) (a ray tracing pipeline by `RtPipelineBuilder`: its stages,
its groups in the order the binding table names them, its recursion depth) and
[80](../../lessons/80-timestamp-queries.html) (a `GpuTimer` of three regions, reset, begun and ended in the frame's
command buffer, read at the start of the next frame and checked with `ValidateTimings`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Twins>(argc, argv)`.
- `Source/Twins.hpp` and `Source/Twins.cpp`: the class `Apps::Twins`, derived from `FRG::Framework::App`: its option,
  its Setup and its frames.
- `Source/Shaders/camera.rgen`, `sky.rmiss`, `shadow.rmiss`, `floor.rchit`, `ball.rchit`: the pipeline's five shaders.
- `Source/Shaders/inline.comp`: the inline way, all of it.
- `Source/Shaders/panel.comp`: the picture: the two views, their comparison, the strip.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/inline.comp` by this path.

## The layout and the device

- The views are square, each half the target's width; the strip is the rows under them. A `--width` that is not a
  multiple of 16, or a `--height` under half the width plus 74, ends Setup before any device is made,
  `InvalidArgument`. The checks run at 640 x 400: two views of 320 x 320 and a strip of 80 rows.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`,
  `VK_KHR_ray_tracing_pipeline` and `VK_KHR_ray_query`; the features `accelerationStructure`, `rayTracingPipeline`,
  `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.

## The scene

- Two bottom levels by `RayTracing::BuildBottomLevel` (Lesson 118): `Common::MakePlane(1, 1)` and
  `Common::MakeSphere(1, 48, 24)`, each from `Resources::HostBuffer`s with the usages build input, read only, and
  shader device address; a `TriangleMeshDesc` with a stride of `sizeof(Common::Vertex3D)`; `ValidateTriangles` (a
  problem ends Setup, `InvalidArgument`); `DescribeTriangles`.
- Four instances through `MakeInstance`, in this order, in one top level by `RayTracing::BuildTopLevel`:

| Instance | Transform | Custom index | Binding table offset |
|---|---|---|---|
| the floor | the plane scaled by 12 | 0 | 0 |
| the red ball | the sphere scaled by 0.5, moved to (-1.05, 0.5, 0.2) | 1 | 1 |
| the gold ball | scaled by 0.35, moved to (0.25, 0.35, -0.7) | 2 | 1 |
| the blue ball | scaled by 0.6, moved to (1.05, 0.6, 0.35) | 3 | 1 |

  The custom index is what the inline shader branches on; the binding table offset is what the pipeline chooses a hit
  record by. Logged: `the scene: a floor and 3 balls, a top level of N bytes`.

## The sun, and what both ways draw

The sun is a direction, pushed to both ways as a `vec4` (16 bytes, xyz the direction towards the sun, w 0): its height
30 degrees above the horizon, its azimuth `--sun_azimuth` degrees (default -75) from straight ahead (-z) towards +x:
`(cos 30° sin a, sin 30°, -cos 30° cos a)`, worked out once in Setup.

Both ways do exactly this, one ray a pixel of a view of side `n`:

- The camera: the eye (0, 1.3, 4.0) looking at (0, 0.45, 0); `forward = normalize(look - eye)`,
  `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`; for pixel p,
  `screen = (p + 0.5) / n x 2 - 1` and the direction `normalize(forward + screen.x 0.6 right - screen.y 0.6 up)`; the
  ray from the eye, tmin 0.001, tmax 100, opaque, cull mask 0xFF.
- Nothing hit, the **sky**: `mix((0.95, 0.85, 0.70), (0.35, 0.55, 0.85), clamp(dir.y x 2 + 0.3, 0, 1))`.
- The **floor** (custom index 0): the point is the eye plus the direction times the hit's distance; its square,
  `(floor(2x) + floor(2z)) & 1`, is (0.80, 0.78, 0.72) for 0 and (0.55, 0.53, 0.50) for 1; the normal is up.
- A **ball** (custom index k from 1 to 3): the colour `kBalls[k - 1]`, (0.85, 0.20, 0.15), (0.95, 0.75, 0.20) and
  (0.20, 0.45, 0.85); the normal from the ball's centre, the last column of its object-to-world matrix, to the point.
- **Sunlight**: `facing = dot(normal, toSun)`; 0 where it is 0 or less, and no shadow ray; otherwise a shadow ray from
  the point towards the sun, tmin 0.001, tmax 100, opaque and ended at its first hit: `facing` where it meets nothing,
  0 where it meets anything. The colour is the base times `0.25 + 0.75 x sunlight`, alpha 1.

## The pipeline's way

The shaders and their contract with the app (each at `#version 460` with `GL_EXT_ray_tracing`):

```glsl
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;                     // camera.rgen, both rchit
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D pipelineView;            // camera.rgen
layout(push_constant) uniform Sun { vec4 toSun; } sun;                                 // both rchit
layout(location = 0) rayPayloadEXT vec3 colour;          // camera.rgen; rayPayloadInEXT in sky.rmiss and both rchit
layout(location = 1) rayPayloadEXT uint shadowed;        // both rchit; rayPayloadInEXT in shadow.rmiss
```

- `camera.rgen`: the camera's ray through `gl_LaunchIDEXT`, traced with record offset 0, stride 0, miss index 0; its
  payload stored in the view.
- `sky.rmiss`: the sky, from `gl_WorldRayDirectionEXT`. `shadow.rmiss`: sets `shadowed` to 0.
- `floor.rchit` and `ball.rchit`: the floor's and the balls' colours above, the point from `gl_WorldRayOriginEXT`,
  `gl_WorldRayDirectionEXT` and `gl_HitTEXT`, a ball's centre from `gl_ObjectToWorldEXT[3]` and its colour from
  `gl_InstanceCustomIndexEXT`. The shadow ray: `shadowed` set to 1, then traced with the flags opaque, first hit and
  skip closest hit, record offset 0, stride 0, **miss index 1**, payload location 1.
- The pipeline, by `RayTracing::RtPipelineBuilder` (Lesson 119): the five stages; the groups in this order: general
  `camera.rgen` (0), general `sky.rmiss` (1), general `shadow.rmiss` (2), triangle hit group `floor.rchit` (3),
  triangle hit group `ball.rchit` (4); recursion depth 2 (the hit shaders trace); the set's layout; a push constant
  range of 16 bytes for the closest-hit stage.
- The binding table (Lesson 123): `QuerySbtLimits`, `PlanSbt` for 2 miss and 2 hit records; the groups' handles by
  `vkGetRayTracingShaderGroupHandlesKHR`; a host-visible buffer, usages binding table and device address, of the
  table's size plus `baseAlignment`, its start moved up to a multiple of `baseAlignment` with `AlignUp`;
  `ValidateSbt` (a problem ends Setup, `InvalidArgument`); `FillSbt` with group 0 for ray generation, groups 1 and 2
  for the miss records, groups 3 and 4 for the hit records; `Flush`; the four regions by `StridedRegion`. Logged:
  `the binding table: B bytes; miss records at M, hit records at H, S bytes apart`.

## The inline way

`inline.comp` (`#version 460`, `GL_EXT_ray_query`, local size 8 x 8):

```glsl
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, rgba8) uniform writeonly image2D inlineView;
layout(push_constant) uniform Sun { vec4 toSun; } sun;
```

One invocation a pixel of its view; one outside the view returns. The camera's query, walked with
`rayQueryProceedEXT` until it returns false; nothing committed is the sky; otherwise the committed custom index chooses:
0 the floor, any other a ball. Sunlight is a function of its own with a second query. Every number is the pipeline's.
A compute pipeline with the set's layout and 16 bytes of push constants for the compute stage; the dispatch
`DispatchFor` the view's size in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
`two views of n x n: the trace n x n rays, the dispatch G x G groups of 8 x 8`.

## The panel and the picture

- Images of the app's own, all `R8G8B8A8_UNORM`: the two views (n x n, usage storage) and the **picture** (the
  target's size, usage storage and transfer source). The count of differing pixels: one `uint32_t` in a
  `Resources::HostBuffer`, usages storage buffer and transfer destination.
- One set for every shader: binding 0 the top level (ray generation, closest hit, compute), 1 the pipeline's view
  (ray generation, compute), 2 the inline view, 3 the picture, 4 the count (compute).
- `panel.comp` (`#version 460`, local size 8 x 8), dispatched over the whole picture:

```glsl
layout(set = 0, binding = 1, rgba8) uniform readonly image2D pipelineView;
layout(set = 0, binding = 2, rgba8) uniform readonly image2D inlineView;
layout(set = 0, binding = 3, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 4, std430) buffer Differing { uint pixels; } differing;
layout(push_constant) uniform Panel
{
    float pipelineShare;   // the pipeline's time over the longer of the two
    float inlineShare;     // the inline time over the longer of the two
    uint  pipelineKind;    // 0 no time yet, 1 a time, 2 no time
    uint  inlineKind;
    int   lastDiffering;   // the last frame's count; -1 before there is one
} panel;
```

  Over the views' rows: the left half copies the pipeline's view and the right half the inline view; each pixel of the
  left half is compared with the same pixel of the inline view, and `atomicAdd` counts it when they differ. Under them,
  on (0.07, 0.08, 0.10), with `x = pixel.x - 16`, `y = pixel.y - n` and `length = width - 160`: the pipeline's bar at
  rows 14 to 31 and the inline bar at rows 42 to 59, both from x = 0 to `length`; and the tile, x from `width - 128` to
  `width - 16`, rows 14 to 59. A bar of kind 0 is all track, (0.20, 0.20, 0.22); of kind 2 all red, (0.85, 0.10,
  0.10); of kind 1, its colour, (0.95, 0.55, 0.15) for the pipeline and (0.25, 0.60, 0.95) inline, for its first
  `max(4, share x length)` pixels, then track. The tile: track before there is a count, (0.20, 0.75, 0.35) when the
  last count was 0, red when not.

## The timer and every frame

- The timer: `QueryTimestampProperties` of the GPU and the graphics queue's family (logged:
  `the timer: P ns a tick, B valid bits`), then a `GpuTimer` of three regions: 0 the frame, 1 the trace, 2 the
  dispatch.
- At the start of every frame after the first, the last frame's numbers, before anything is recorded: `Read()` the
  timer; a way's time is a time only when both its region and the frame's came back and `ValidateTimings` of it inside
  the frame says nothing (kind 1, its share of the longer time), otherwise no time (kind 2); then the count, after
  `Invalidate`. Logged: `the pipeline T ms, inline T ms; N pixels differ` (`no time` for a way that has none).
- In the frame's command buffer, in this order: the timer's `Reset`, `Begin` of region 0; the count filled with 0 and a
  barrier from the clear to the compute shader; the three images from `UNDEFINED` to `GENERAL`; `Begin` 1, the
  pipeline bound with the set, the sun pushed, `vkCmdTraceRaysKHR` of n x n, `End` 1; `Begin` 2, the inline pipeline,
  the set, the sun, the dispatch, `End` 2; a barrier from both ways' shader writes to the compute shader's reads and
  writes; the panel, the set, the panel's push constants, its dispatch; a barrier for the host to read the count; the
  picture to `TRANSFER_SRC_OPTIMAL`, blitted onto the target pixel for pixel, the target left in its final layout;
  `End` of region 0; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--sun_azimuth A` | where the sun stands, in degrees from straight ahead (-z) towards +x | -75 |

Try `--sun_azimuth -20` (the shadows come towards you) or `--sun_azimuth 60`, and `--frames 30`, which logs the times of
twenty-nine frames (a frame's times are read at the start of the next): watch them change from frame to frame. The checks run with the default at 640 x 400 and `--frames 3`.

## The checks (`expected.spec`)

Stage 3, `inline.comp`:

- The inline view asks ray queries
- The inline view tells the floor from a ball by the custom index

Stage 5, the picture of frame 2:

- The pipeline's view: the sky miss shader colours a ray that meets nothing
- The pipeline's view: the floor in the sun
- The pipeline's view: the red ball's shadow on the floor
- The pipeline's view: the red ball, by its own hit group
- The pipeline's view: the blue ball
- The inline view: the sky where the query commits nothing
- The inline view: the floor in the sun
- The inline view: the red ball's shadow on the floor
- The inline view: the red ball
- The inline view: the blue ball
- The two views are the same, pixel for pixel
- The pipeline's trace was timed
- The inline dispatch was timed

No check reads a time. The bars' lengths are this machine's, and change from run to run: the checks read only the
colour at each bar's foot, which says whether its time was read and was a time. Stage 4 is where mistakes of the
binding table, the push constants and the barriers show: RunApps runs the app with the validation layer on, and stops
on any validation error, a crash or a failed `Setup`. Lesson 127, Step 6 lists every mistake measured and where it
stops, including those no check can see.

## Running it

```
RunApps.bat 127a
```
