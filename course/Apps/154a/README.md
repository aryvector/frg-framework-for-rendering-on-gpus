# App 154a: a courtyard in one frame

Lesson 154, capstone integration. A small sunny courtyard (a floor, a red wall, a white wall, a tall white box and a
low blue box) made the way a hybrid renderer makes a frame, in five passes:

1. **The G-buffer**: a raster pass draws every surface into three images, what each pixel sees: its albedo, its point in
   the world (with the surface's number), its normal.
2. **The shadows**: a compute pass asks one ray query towards the sun from every pixel's point. Hard shadows, exact.
3. **The bounce**: a compute pass sends two rays out from every pixel's point, in cosine-weighted directions, for the
   light the courtyard bounces back: one bounce of global illumination. Fair, and noisy.
4. **The filter**: four a-trous passes take the bounce's noise out, guided by depth and normal.
5. **The compose**: the view lit by the sun that reaches each point plus the filtered bounce; beside it four of the
   passes' images; under them a strip.

It also uses two older lessons: [66](../../lessons/66-the-render-graph-part-two.html) (the barriers between the passes
chosen from what each pass does with each image: `StageAccessFor`, `BarrierFor`, and no barrier where `BarrierFor`
returns none) and [80](../../lessons/80-timestamp-queries.html) (a `GpuTimer` of six regions, one a pass and one round
the frame, read at the start of the next frame and checked with `ValidateTimings`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Courtyard>(argc, argv)`.
- `Source/Courtyard.hpp` and `Source/Courtyard.cpp`: the class `Apps::Courtyard`, derived from `FRG::Framework::App`:
  its options, its Setup (the device, the scene, the images, the sets, the pipelines, the timer) and its frames.
- `Source/Shaders/gbuffer.vert` and `Source/Shaders/gbuffer.frag`: the G-buffer.
- `Source/Shaders/direct.comp`: the shadows. `Source/Shaders/bounce.comp`: the bounce.
  `Source/Shaders/filter.comp`: one a-trous pass. `Source/Shaders/compose.comp`: the picture.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/bounce.comp` by this path.

## The picture and the device

- The target: twice the view across, the view plus 128 rows down; any other size, `--samples 0` or `--passes` above 5
  ends Setup before a device is made, `InvalidArgument`. The checks run at 1024 x 640: the view is 512 x 512.
- Left, the **view**. Right, four images of the view at half size (each pixel the view's pixel at twice its place):
  the albedo (top left), the sunlight (top right), the bounce as traced (bottom left), the bounce filtered (bottom
  right). Under them, the **strip** of 128 rows.
- The device: graphics and compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`
  and `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.

## The courtyard

Every surface is a **patch**: a corner, two edges (across and down) and a count of quads across and down; its normal is
`normalize(cross(across, down))`. Its grid point (i, j) is `corner + across x i / quadsAcross + down x j / quadsDown`;
quad (i, j) is two triangles, `(a, b, c)` and `(a, c, d)`, with `a` point (i, j), `b` (i + 1, j), `c` (i + 1, j + 1),
`d` (i, j + 1). The 48 patches, in this order:

| Patches | Corner | Across | Down | Quads | Surface |
|---|---|---|---|---|---|
| 0 to 35, the floor: patch row x 6 + column, row and column 0 to 5 | (-12 + 4 column, 0, -12 + 4 row) | (0, 0, 4) | (4, 0, 0) | 4 x 4 | 0 |
| 36, the red wall | (-3, 0, 3) | (0, 0, -6) | (0, 3, 0) | 4 x 2 | 1 |
| 37, the white wall | (-3, 0, -3) | (6, 0, 0) | (0, 3, 0) | 4 x 2 | 2 |
| 38 to 42, the tall box | from (0.3, 0, -1.5) to (1.5, 2.0, -0.3) | | | | 3 |
| 43 to 47, the blue box | from (-1.7, 0, 0.3) to (-0.7, 0.8, 1.3) | | | | 4 |

A box from (x0, 0, z0) to (x1, h, z1), with w = x1 - x0 and d = z1 - z0, is five patches in this order: +x
`(x1, 0, z1), (0, 0, -d), (0, h, 0)`, 1 x 2; -x `(x0, 0, z0), (0, 0, d), (0, h, 0)`, 1 x 2; +z `(x0, 0, z1), (w, 0, 0),
(0, h, 0)`, 1 x 2; -z `(x1, 0, z0), (-w, 0, 0), (0, h, 0)`, 1 x 2; the top `(x0, h, z1), (w, 0, 0), (0, 0, -d)`, 1 x 1.

The surfaces' albedos: 0 the floor (0.58, 0.56, 0.52), 1 the red wall (0.80, 0.12, 0.10), 2 the white wall
(0.80, 0.80, 0.78), 3 the tall box (0.80, 0.80, 0.78), 4 the blue box (0.15, 0.28, 0.80).

- One mesh of every patch's quads (`Common::Vertex3D`, the surface's number in `uv.x`), in host buffers with the usages
  vertex (or index) buffer, build input read only and device address; one bottom level of it by
  `RayTracing::BuildBottomLevel` (`ValidateTriangles` first: a problem ends Setup, `InvalidArgument`), one instance of
  it, the identity, in one top level by `RayTracing::BuildTopLevel`. Logged: `the courtyard: 48 patches, 986 vertices,
  1220 triangles`.
- The **triangles' records**: one `vec4` a triangle, in the mesh's order, xyz its patch's normal and w its surface, in a
  storage buffer. A bounce ray finds what it met by the triangle's number in the bottom level.
- The **camera**: the eye (5.0, 3.6, 6.5) looking at (-0.6, 0.7, -0.6), `Common::Perspective` of 50 degrees, aspect 1,
  near 0.1, far 100, times `Common::LookAt`. (`Perspective` takes its angle in radians: `glm::radians(50.0f)`.) The **sun**: towards `normalize(0.7, 0.55, -0.25)`.

## The light

- `kSun = (1.8, 1.7, 1.5)`: the sun's light on a surface facing it, over pi. `kSky = (0.16, 0.22, 0.34)`: the sky's
  light, every direction the same.
- A point's **sunlight**: `max(dot(n, toSun), 0)` when a ray query from `OffsetRayOrigin(p, n)` (Lesson 129, in GLSL)
  towards the sun, tmin 0, tmax 100, opaque and ended at its first hit, commits nothing; else 0.
- A point's **bounce**: the mean, over `--samples` rays, of the light coming back along a cosine-weighted direction
  about n (Lesson 135): the sky when the ray, from `OffsetRayOrigin(p, n)`, tmin 0, tmax 100, opaque, meets nothing;
  else, at the hit, with the record's normal turned to face the ray, the hit's albedo times `kSun` times the hit's
  sunlight. The random numbers: `PixelRng(x, y, view, frame)` of Lesson 139, two a ray (r, then phi).
- The direction about n from r and phi: `t = normalize(cross(n, |n.y| < 0.9 ? (0, 1, 0) : (1, 0, 0)))`,
  `b = cross(n, t)`, `normalize(t cos(2 pi phi) sqrt(r) + b sin(2 pi phi) sqrt(r) + n sqrt(1 - r))`.
- The **view**: the sky where nothing is drawn, from (0.78, 0.82, 0.86) at the horizon to (0.30, 0.45, 0.75) by the
  ray's height (`mix(horizon, zenith, clamp(2 d.y, 0, 1))`); elsewhere `Show(albedo x (kSun x sunlight + filtered
  bounce))`, where `Show(x) = pow(x / (1 + x), 1 / 2.2)`.

## The images, the sets and the passes

- Images of the view's size: albedo `R8G8B8A8_UNORM`, position `R32G32B32A32_SFLOAT` (w the surface, -1 the sky: its
  clear), normal `R16G16B16A16_SFLOAT` (all three colour attachments and storage), depth `D32_SFLOAT`; sunlight,
  bounce, ping and pong `R16G16B16A16_SFLOAT`, storage. The picture: the target's size, `R8G8B8A8_UNORM`, storage and
  transfer source, blitted onto the target pixel for pixel (with `--window` the target is a swapchain image, made
  with no storage usage).
- One uniform block of 112 bytes, std140, the same in every shader:

```glsl
layout(set = 0, binding = 0, std140) uniform Scene
{
    mat4 viewProjection;   // world to clip
    vec4 eye;              // w unused
    vec4 toSun;            // length 1; w unused
    uint frame;            // this frame's index
    uint samples;          // bounce rays a pixel
    uint view;             // the view's side, in pixels
    uint padding;
} scene;
```

- **Set 0**, for every pass: 0 the block (vertex and compute), 1 the top level, 2 the triangles' records, 3 the albedo,
  4 the position, 5 the normal, 6 the sunlight, 7 the bounce, 8 the picture (compute). **Set 1**, for the filter and
  the compose: 0 a source, 1 a destination; three sets of it: (bounce, ping), (ping, pong), (pong, ping). Filter pass
  i takes the first for i = 0, then the second for odd i and the third for even i; the compose takes the one the next
  pass would, so that its binding 0 is the result.
- The G-buffer: the mesh's vertex and index buffers, `gbuffer.vert` and `gbuffer.frag`, three colour attachments and
  the depth (cleared to 1, test LESS, writes on), no culling, set 0. Rendering over the view's square, viewport and
  scissor the same.
- `direct.comp`, `bounce.comp`: one invocation a pixel of the view, 8 x 8 groups. `filter.comp`: Lesson 151's a-trous
  pass in GLSL, 5 x 5 B3-spline taps, `gap` apart, each weighed by `DepthWeight` (depth the distance from the eye; the
  gradient the larger of the smaller changes across and down, as Lesson 152's App A) and `NormalWeight` (128); the sky
  skipped; the sum over the weights. Push constants `{uint iteration, gap}`, gap `1 << iteration`.
- `compose.comp`: one invocation a pixel of the picture; push constants `Courtyard::Strip`, 48 bytes:
  `float share[5]; uint kind[5]; uint barriers; uint passes;`.

## The graph, and the barriers

The images are slots: albedo, position, normal, depth, sunlight, bounce, ping, pong, picture. Before each pass, the app
says which slots it uses and how (`FrameGraph::Usage`): the G-buffer the first three as `ColourAttachment` and the
depth as `DepthAttachment`; each compute pass what it reads as `StorageRead` and what it writes as `StorageWrite`; the
compose reads the albedo, the position, the sunlight, the bounce and the result, and writes the picture. For each use:
at a slot's first use in the frame, a barrier from nothing (`NONE`, `UNDEFINED`) to `StageAccessFor(usage)`; after
that, `BarrierFor(last use, this use)`, recorded when it is not empty. A pass's barriers go in one
`vkCmdPipelineBarrier2`. The rendering's layouts are `StageAccessFor`'s. Logged: `the graph recorded 20 image
barriers`. The picture's move to `TRANSFER_SRC_OPTIMAL` for the blit is outside the graph (Lesson 66's copy rows name
`COPY`, which does not cover a blit).

## The timer and the strip

- `Profiling::QueryTimestampProperties` of the GPU and the graphics queue's family (logged: `the timer: P ns a tick, B
  valid bits`); a `Profiling::GpuTimer` of 6 regions: 0 the G-buffer, 1 the shadows, 2 the bounce, 3 the filter's
  passes together, 4 the compose, 5 the whole frame.
- At the start of each frame after the first, before anything is recorded: `Read()`; a pass's time is a time when it
  and the frame's came back and `ValidateTimings` of it inside the frame's says nothing: `kind` 1, `share` its time over
  the frame's; otherwise `kind` 2. Logged: `the frame before: G-buffer T ms, shadows T ms, ...`.
- In the frame: `Reset`, `Begin(5)`; each pass between its own `Begin` and `End`; `End(5)` after the blit.
- The strip (y from the view's bottom): five bars, one a pass, rows 12 + 22 k to 25 + 22 k, from x = 16, `view - 32`
  long: kind 0 all track (0.20, 0.20, 0.22); kind 2 all red (0.85, 0.10, 0.10); kind 1 its colour for its first
  `max(4, share x length)` pixels, then track. The colours: (0.95, 0.55, 0.15), (0.90, 0.80, 0.25), (0.35, 0.75, 0.40),
  (0.30, 0.65, 0.95), (0.75, 0.45, 0.90). Then 30 ticks, 8 pixels wide every 12, from x = view + 32, rows 30 to 89:
  (0.85, 0.90, 0.95) for the first `barriers`, track for the rest. Elsewhere (0.07, 0.08, 0.10).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | bounce rays a pixel, at least 1 | 2 |
| `--passes N` | a-trous passes of the filter, 0 to 5 | 4 |

Try `--passes 0` (the bounce unfiltered: the view speckles), `--samples 16` (less noise before the filter, and a much
longer bounce bar), or `--frames 10` and watch the times in the log change from frame to frame. The checks run with
the defaults at 1024 x 640 and `--frames 3` (the spec's `args` line): the capture is frame 2, whose bars show frame
1's times.

## The checks (`expected.spec`)

Stage 3, `bounce.comp`:

- The bounce asks ray queries
- The bounce finds what it hit by the triangle's number

Stage 5, the picture:

- The G-buffer: the blue box's albedo
- The G-buffer keeps the nearer face: the tall box's front, turned from the sun
- The shadows: the tall box's shadow on the floor
- The shadows: the floor in the sun has the sun's cosine
- The shadows: no speckles on the open floor
- The bounce as traced is noisy
- The filter takes the noise out
- The filter keeps the light
- The bounce: the red wall's light on the floor beside it
- The view: the floor in the shadow is lit by the bounce
- The view: the floor in the sun
- The G-buffer pass was timed
- The filter's passes were timed
- The graph recorded 20 image barriers
- The graph records no barrier that is not needed
- The filter keeps the wall's light off the floor at its foot
- The white wall beside the tall box keeps its own light
- The white wall in the shadow is lit only by what the sun reaches
- The view is lit by the filtered bounce

No check reads a time. Stage 4 is where the graph's mistakes in layouts and barriers show: RunApps runs the app with
the validation layer and synchronization validation on, and stops on any error or hazard. Lesson 154, Step 6 lists
every mistake measured and where it stops.

## Running it

```
RunApps.bat 154a
```
