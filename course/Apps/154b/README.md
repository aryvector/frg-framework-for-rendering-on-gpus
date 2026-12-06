# App 154b: the courtyard for less

Lesson 154, capstone integration. App A's courtyard, made more thriftily, and checked as it is made:

- **The G-buffer, by mesh shaders.** No vertex buffer: one task workgroup tests each of the 48 patches' bounding
  spheres against the view's six planes and launches a mesh workgroup only for those it keeps; each mesh workgroup
  makes its patch's quads, and App A's fragment shader writes the G-buffer.
- **Checked frame by frame.** The task shader also writes each kept patch's number into a list. A frame later the CPU
  reads the list back and checks it against its own test of every patch, in `double`, with a band where the shader's
  `float` may decide either way, as Lesson 112's harbour does; a map shows the verdict on each patch.
- **The bounce and its filter**: App A's, unchanged.
- **The light at rates.** One fragment shader puts the light together: it reads the G-buffer, asks the sun's ray query
  itself and adds the filtered bounce, at a rate each 8 x 8 tile chooses: full rate at the edges and near, 2 x 1 further
  away, 2 x 2 far away.

It also uses three older lessons: [90](../../lessons/90-mesh-and-task-shaders.html) (a task shader that culls and
launches, a mesh shader that makes the geometry), [102](../../lessons/102-variable-rate-shading.html) (a rate image of
8 x 8 tiles, applied by the GPU or emulated in the fragment shader) and
[112](../../lessons/112-verifying-gpu-driven-results.html) (a GPU's decisions read back and checked against the CPU's,
each patch counted, with a band for the arithmetic).

**Two paths, one picture.** Where the GPU offers `VK_KHR_fragment_shading_rate` with its `attachmentFragmentShadingRate`
feature, and takes a rate image of 8 x 8 tiles, the GPU applies the rate image: it runs the light's fragment shader once
for each fragment area. Where it does not, the fragment shader emulates it: each pixel reads its tile's rate and shades
at the centre of the fragment area it falls in. The app logs which. The checks hold on both, because they read only what
the Vulkan specification pins down. The course's GPU (lavapipe) has no such extension: everything here was run with the
rates emulated. **The GPU's path was not run here.** Run `RunApps.bat 154` on your own GPU (an AMD Radeon RX 9070 XT has
the extension, 8 x 8 tiles and the rates this app uses): the log should say `rates: applied by the GPU`, and the same
checks should pass. `--vrs emulate` runs the emulation on any GPU, so you can compare the two.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Thrifty>(argc, argv)`.
- `Source/Thrifty.hpp` and `Source/Thrifty.cpp`: the class `Apps::Thrifty`, derived from `FRG::Framework::App`: its
  options, its Setup (the shaders, the device, the rates, the scene, the images, the sets, the pipelines), the check and
  its frames.
- `Source/Shaders/gbuffer.task` and `Source/Shaders/gbuffer.mesh`: the culling and the patches; `Source/Shaders/gbuffer.frag`:
  App A's.
- `Source/Shaders/rates.comp`: the rates, one invocation a tile.
- `Source/Shaders/bounce.comp` and `Source/Shaders/filter.comp`: App A's.
- `Source/Shaders/light.vert` and `Source/Shaders/light.frag`: one triangle over the view; the light.
- `Source/Shaders/panel.comp`: the picture: the view, the rates, the verdicts.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/gbuffer.task` by this path.

## The picture and the device

- The target: 256 pixels wider than high, its height a multiple of 8 and at least 256; else, or with `--samples 0` or
  `--passes` above 5, Setup ends before a device is made, `InvalidArgument`. The view is the height's square. The checks
  run at 768 x 512.
- Left, the **view**. Right, above, the **rate map**: the rate image scaled to 256 x 256, 1 x 1 (0.85, 0.85, 0.88),
  2 x 1 (0.95, 0.65, 0.20), 2 x 2 (0.55, 0.30, 0.75). Below, the **verdict map**: the floor's patches as a map seen from
  above, x east and z south, patch row x 6 + column in a cell of 28 pixels every 32 from (32, 16) of the lower square;
  patches 36 to 47 in a row of cells of 16 pixels every 20 from (8, 220). Elsewhere (0.07, 0.08, 0.10).
- Before the device, both shaders `gbuffer.task` and `gbuffer.mesh` are compiled (`Shaders::LoadShaderCode`): a local
  size written as `LocalSizeId` needs `maintenance4` (Lesson 89's `NeedsMaintenance4`), logged `maintenance4 on` or
  `off`.
- The device: App A's, and `VK_EXT_mesh_shader` with `meshShader` and `taskShader`; `shaderStorageImageExtendedFormats`
  (the rate image is `r8ui`); `maintenance4` when needed; and, optionally, `VK_KHR_fragment_shading_rate` with
  `attachmentFragmentShadingRate`. The mesh shaders' limits must take 25 vertices and 32 triangles
  (`MeshShading::QueryMeshSupport`), and `vkCmdDrawMeshTasksEXT` must be found.

## The courtyard, the camera, the sun, the light

App A's, all of it: the 48 patches in the same order, the mesh and its bottom level, the triangles' records, the
camera, the sun, `kSun`, `kSky`, the bounce, the filter and the view's colour. The block is App A's with two changes,
208 bytes:

```glsl
layout(set = 0, binding = 0, std140) uniform Scene
{
    mat4 viewProjection;
    vec4 eye;
    vec4 toSun;
    uint frame;
    uint samples;
    uint view;
    uint faults;      // 1: the three planted faults
    vec4 planes[6];   // left, right, top, bottom, near, far: inside where dot(xyz, p) + w >= 0
} scene;
```

The planes are worked out once on the CPU, in `float`, as Lesson 85's: rows 3 + 0, 3 - 0, 3 + 1, 3 - 1, 2 and 3 - 2 of
the view-projection matrix, each divided by the length of its first three numbers. The block is written once in Setup;
each frame writes only `frame`.

## The patches, the task shader and the mesh shader

- Each patch's record, std430, 80 bytes, in a storage buffer: `vec4 corner` (w unused), `vec4 across` (w the quads
  across), `vec4 down` (w the quads down), `vec4 normal` (w the surface), `vec4 bound` (xyz the middle,
  `corner + (across + down) / 2`, w the radius, half the length of `across + down`), worked out on the CPU in `float`.
- `gbuffer.task`: one workgroup of 64 invocations, `vkCmdDrawMeshTasksEXT(1, 1, 1)`; invocation p tests patch p (p
  below 48): outside when, for any plane q, `q.x m.x + q.y m.y + q.z m.z + q.w < -r`. A kept patch takes a slot of the
  payload (`uint ids[64]`) with `atomicAdd` on a shared count, and a slot of the list with `atomicAdd` on the list's
  count, writing its number there if the slot is below 64. Then a `barrier()` and `EmitMeshTasksEXT(kept, 1, 1)`.
  With `faults` 1: patch 41 (the tall box's back) is never kept, patch 35 (behind the camera) is always kept, and patch
  22 is kept twice.
- `gbuffer.mesh`: local size 32, `max_vertices 25`, `max_primitives 32`; workgroup k draws the payload's `ids[k]`:
  `SetMeshOutputsEXT((across + 1)(down + 1), 2 across down)`, vertex v the grid point (v mod (across + 1),
  v / (across + 1)), quad q = (q mod across, q / across) the triangles (a, b, c) and (a, c, d) as App A's; out to App A's
  fragment shader the point, the normal and the surface (flat), locations 0, 1 and 2.
- The G-buffer pipeline: the task and mesh shaders' code, App A's fragment shader, App A's attachments, depth and
  culling; validated by `MeshShading::ValidateMeshStages`.

## The list, and the check

- The **list**: a host-visible storage buffer of `uint count; uint padding[3]; uint ids[64];`, usage also transfer
  destination. Each frame: `vkCmdFillBuffer` of its count to 0 and a barrier from the transfer to the task shader's
  storage reads and writes; after the G-buffer, `Resources::RecordHostReadBarrier` from the task shader's writes.
- At the start of each frame after the first, the frame before's list (`Invalidate`, then the count, at most 64, and
  its slots): how many times each patch is there. The **reference**, for each patch and each plane, in `double` from the
  same `float` numbers: the five terms `q.x m.x`, `q.y m.y`, `q.z m.z`, `q.w` and `r`; their sum the margin; the band
  `10 u` times the sum of their sizes, `u = 2^-24` (the shader declares no rounding mode, so each of its multiplies and
  adds may be off by a whole float step, `2 u` of its result: Lesson 53, Step 4). A margin below minus the band on any
  plane: **cull**; above the band on every plane: **keep**; else **either**.
- The **verdicts**, one `uint` a patch, in a host-visible storage buffer, written and flushed each frame (all 0 on the
  first):

| Verdict | When | Colour |
|---|---|---|
| 0 unchecked | the first frame | `64748B` |
| 1 kept | keep, once | `4ADE80` |
| 2 culled | cull, never | `475569` |
| 3 either | either, never or once | `F59E0B` |
| 4 missing | keep, never | `EF4444` |
| 5 kept though culled | cull, once | `FDE047` |
| 6 kept more than once | twice or more, whatever the reference | `D946EF` |

- Logged each frame after the first: `frame F's list: N slots; the reference: K keep, C cull, E either;` then each fault,
  or `no fault`.

## The rates, and the light

- The **rate image**: `R8_UINT`, one texel for each 8 x 8 tile of the view, usage storage (and fragment shading rate
  attachment on the GPU's path). `rates.comp`, one invocation a tile: a tile whose 64 pixels do not all hold the same
  surface (the position's w, -1 the sky) is 0, 1 x 1; otherwise, by the smallest distance from the eye to its points:
  under 8 m 0, under 11 m 4 (2 x 1), else 5 (2 x 2); the sky alone 5. The code is Vulkan's,
  `log2(width) << 2 | log2(height)`.
- `light.vert`: one triangle over the view, (-1, -1), (3, -1), (-1, 3). `light.frag` works out everything at one point,
  `ShadingPoint()`: the GPU's path `gl_FragCoord.xy` (compiled with `DEVICE_RATES`); emulated, the tile's code, the area
  `(1 << (code >> 2 & 3), 1 << (code & 3))`, and `(floor(gl_FragCoord.xy / area) + 0.5) x area`. It reads the G-buffer
  at the pixel `ivec2(point)`: the sky as App A's; else the albedo times `1 + 0.25 Grain(point)`, the sun's ray query
  from the point (App A's `SeesSun`), and `Show(albedo x (kSun x sunlight + filtered bounce))`. The grain:
  `0.5 (sin(pi mod(x, 2)) + sin(pi mod(y, 2)))`, +1 or -1 at a pixel's centre, 0 on a whole number.
- The light's pipeline: no culling, one colour attachment `R8G8B8A8_UNORM` (the lit view, storage too), sets 0 and 1. On
  the GPU's path also the flag `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` and a
  `VkPipelineFragmentShadingRateStateCreateInfoKHR` of 1 x 1 with the combiners `KEEP` and `REPLACE`; the rendering
  takes the rate image as a `VkRenderingFragmentShadingRateAttachmentInfoKHR` of 8 x 8 texels, in
  `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`.

## The sets and the frame

- **Set 0**, every binding seen by the compute, fragment, task and mesh stages: App A's 0 to 5, 7 and 8; 6 the rate
  image; 9 the lit view; 10 the patches; 11 the list; 12 the verdicts. **Set 1**: App A's pairs.
- Each frame: the check; the list's count to 0; the G-buffer from `UNDEFINED`; the draw; the host-read barrier; the
  G-buffer to `GENERAL` for the compute and fragment shaders; the rate image, the bounce, ping and pong from
  `UNDEFINED` to `GENERAL`; the rates, the bounce, and the filter's passes, each after a barrier from the compute
  shader's writes; a barrier from the compute shader's writes to the fragment shader's reads (and, on the GPU's path,
  the rate image to its attachment layout); the light; the lit view (and the rate image) to `GENERAL` for the panel;
  the picture from `UNDEFINED`; `panel.comp`; the blit onto the target; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--vrs auto` or `--vrs emulate` | who applies the rates: the GPU if it can, or the light's fragment shader | auto |
| `--faults none` or `--faults planted` | the culling's faults, made on purpose: patch 41 left out, 35 kept, 22 kept twice | none |
| `--samples N` | bounce rays a pixel, at least 1 | 2 |
| `--passes N` | a-trous passes of the filter, 0 to 5 | 4 |

The checks run with `--frames 3 --faults planted` at 768 x 512 (the spec's `args` line): frame 2 is captured, and it
shows the check of frame 1's list. Without the faults every patch is green or slate; the view is the same pixel for
pixel, since none of the three faults changes what is seen.

## The checks (`expected.spec`)

Stage 3, the task shader:

- The task shader launches the mesh workgroups
- Each kept patch takes its slot from a count

Stage 5, the picture:

- The mesh shaders draw every quad of the floor
- Near, every pixel is shaded on its own (1 x 1)
- Near, the grain is in every pixel
- Further, two pixels across share one shading (2 x 1)
- Far, each 2 x 2 area is shaded once
- Far, the wall's pixels are one colour
- An edge is shaded at full rate
- Far, a tile of one surface is 2 x 2
- Between 8 and 11 m, a tile is 2 x 1
- The light's own ray query: the tall box's shadow on the floor
- The bounce and its filter are App A's
- The check: a patch the view sees is kept once (patch 0)
- The check: a patch outside the view is culled (patch 5)
- The check: a patch across the view's edge is kept (patch 27)
- The check finds the patch kept twice (patch 22)
- The check finds the patch kept though outside the view (patch 35)
- The check finds the patch left out (patch 41)

Stage 4 is where most barriers left out show: RunApps runs the app with the validation layer and synchronization
validation on, and stops on any error or hazard. One does not: without the barrier between the count's fill and the task
shader the layer said nothing here, so that rule is checked only by reading it. Lesson 154, Step 6 lists every mistake
measured and where it stops.

## Running it

```
RunApps.bat 154b
```
