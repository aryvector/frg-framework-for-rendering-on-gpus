# App 125a: a courtyard at night

Lesson 125, ray queries from a fragment shader. A paved yard at night, lit by one lamp hanging under a little hood
against the wall: three crates, a pillar, and two green trellis screens, one behind the other. Everything is
**rasterised**, with a depth buffer, as any raster app draws; but the fragment shader of every surface asks a **ray
query** whether anything lies between its point and the lamp, and leaves the point unlit if something does: hard
shadows, with no shadow map, no ray tracing pipeline and no binding table. The trellises are **not opaque**: the
traversal hands each of their triangles to the shader as a candidate, and the shader confirms it only where the ray
crossed a bar, so their shadows are lattices. It also uses two older lessons:
[25](../../lessons/25-rasterisation-rules-sample-locations-and-depth-bias.html) (the yard's painted lines lie in the
paving's own plane and win the depth test only by a **depth bias**: the raster twin of the shadow ray's own trouble,
a surface that meets itself) and [115](../../lessons/115-blas-and-tlas.html) (bottom levels used many times by the
instances of one top level, placed by the same matrices the objects are drawn with, and an instance mask that keeps
the lamp out of the shadow rays' way).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Courtyard>(argc, argv)`.
- `Source/Courtyard.hpp` and `Source/Courtyard.cpp`: the class `Apps::Courtyard`, derived from
  `FRG::Framework::App`: its Setup and its frames.
- `Source/Shaders/scene.vert`: every draw's vertex shader.
- `Source/Shaders/scene.frag`: every draw's fragment shader, with the shadow query.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/scene.frag`.

## The device

Graphics; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and `VK_KHR_ray_query`;
the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`. No ray tracing pipeline
extension: a ray query needs none.

## The meshes and the structures

- Two meshes from Common: the cube, `Common::MakeCube(1)` (24 vertices, 36 indices), and the square,
  `Common::MakePlane(1)` (4 vertices, 6 indices: 1 across in the xz plane, facing +y). Each in two
  `Resources::HostBuffer`s, its vertices (`Common::Vertex3D`, 32 bytes) and its indices, with the usages build input,
  read only; shader device address; and vertex buffer or index buffer: the builds and the draws read the same buffers.
- Three bottom levels, each with `RayTracing::BuildBottomLevel` (Lesson 118) of one `TriangleMeshDesc`: `box`, the
  cube, opaque; `slab`, the square, opaque; `lattice`, the same square, **`opaque` false**.
- One top level of ten instances, `RayTracing::BuildTopLevel`, one for each row of the table below, in its order,
  made with `MakeInstance`: its transform the row's model matrix, 16 floats column by column as glm keeps it; its
  bottom level `lattice` for a trellis, `box` for any other cube, `slab` for any other square; its mask **0x02 for the
  lamp, 0x01 for every other**. Logged: `10 objects: a top level of N bytes`.
- A row's model matrix, read from the right as matrices apply (with glm, `translate(...) * rotate(...) * ...`): a
  scale by `size`; a turn of `stand` degrees about x; a turn of `turn` degrees about y; a move to `at`.

| Object | Shape | at | size | stand | turn | colour | kind |
|---|---|---|---|---|---|---|---|
| the paving | square | (0, 0, 0) | (10, 1, 10) | 0 | 0 | 0x857F75 | solid |
| the wall | square | (0, 2, -3) | (10, 1, 4) | 90 | 0 | 0x8C6F5E | solid |
| an orange crate | cube | (-1.7, 0.45, -0.3) | (0.9, 0.9, 0.9) | 0 | 25 | 0xB3733F | solid |
| a small blue crate | cube | (-0.5, 0.3, 1.2) | (0.6, 0.6, 0.6) | 0 | -20 | 0x5A8CB3 | solid |
| a red crate in front | cube | (1.2, 0.25, 1.6) | (0.5, 0.5, 0.5) | 0 | 40 | 0x9C4A4A | solid |
| the pillar | cube | (0.3, 0.95, -1.6) | (0.5, 1.9, 0.5) | 0 | 10 | 0xBFB8A8 | solid |
| a trellis | square | (1.4, 0.8, -0.4) | (1.4, 1, 1.6) | 90 | -60 | 0x6B9E4A | lattice |
| and one behind it | square | (1.83, 0.8, -0.65) | (1.4, 1, 1.6) | 90 | -60 | 0x6B9E4A | lattice |
| the lamp | cube | (-1.4, 2.8, -0.9) | (0.2, 0.2, 0.2) | 0 | 0 | 0xFFEBB3 | lamp |
| its hood | cube | (-1.4, 3.02, -0.9) | (0.6, 0.05, 0.6) | 0 | 0 | 0x45454D | solid |

The kinds, the push constants' `kind`: solid 0, lattice 1, lamp 2. A colour 0xRRGGBB is each byte divided by 255
(`Common::Colour::FromHex`), stored as it is: the target is UNORM.

## The camera, the set and the pipelines

- The camera: `Common::Perspective` of 45 degrees (it takes radians: `glm::radians(45.f)`), the target's aspect, near
  0.1, far 30, times `Common::LookAt` from (0.4, 3.4, 6.6) towards (0.1, 0.7, -0.4). The view-projection, 64 bytes, in
  a `HostBuffer` with uniform buffer usage.
- A depth image of the app's own: the target's size, `VK_FORMAT_D32_SFLOAT`, depth attachment usage.
- The set: binding 0, the top level, an acceleration structure, for the **fragment** stage; binding 1, the camera, a
  uniform buffer, for the vertex stage.
- Two pipelines (`GraphicsPipelineBuilder`), each `scene.vert` and `scene.frag`: one vertex binding of 32 bytes,
  position at location 0 and normal at location 1, both `R32G32B32_SFLOAT`; no culling; the target's colour format;
  the depth format, depth test `LESS` and depth write; the set's layout; a push constant range of `sizeof(Draw)`, 84
  bytes, for the vertex and fragment stages. The first, `solid`, for the objects; the second, `paint`, for the painted
  lines, the same but with **`SetDepthBias(-1, -1)`**: a constant factor of -1 and a slope factor of -1.

## The painted lines

Five thin squares on the paving, in its plane (y = 0), colour 0xE0DCCB, kind solid, drawn with `paint`. Each line's
model matrix: a scale by (w, 1, d), then a move to (x, 0, z). They are drawn only: they are not in the top level.

| x | z | w | d |
|---|---|---|---|
| 0 | -2.2 | 6 | 0.1 |
| 0 | 2.6 | 6 | 0.1 |
| -3 | 0.2 | 0.1 | 4.9 |
| 3 | 0.2 | 0.1 | 4.9 |
| 0 | 0.2 | 0.1 | 4.9 |

## One frame

One command buffer: the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to
`DEPTH_ATTACHMENT_OPTIMAL`; rendering begun with the target cleared to 0x0B0E1A and depth to 1; the viewport and
scissor of the whole target; `solid` and the set; for each row of the table, in its order, the push constants (its
model matrix, its colour with alpha 1, its kind) and its mesh drawn; then `paint` and the set, and the five lines;
rendering ended; the target to its final layout; one `Submit`.

## The shaders

They share these declarations, the contract with the app and with one another, and these constants, which the checks
depend on:

```glsl
// scene.vert
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; } camera;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; uint kind; } draw;
layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec3 objectPosition;   // the vertex as it came in: the object's own space

// scene.frag
layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec3 objectPosition;
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; uint kind; } draw;
layout(location = 0) out vec4 outColour;
const uint  kSolid = 0u, kLattice = 1u, kLamp = 2u;
const vec3  kLight   = vec3(-1.4, 2.8, -0.9);   // the lamp
const float kAmbient = 0.16;
const float kStart   = 0.001;                   // the shadow ray's tmin
const float kCells   = 6.0;                     // a trellis is 6 x 6 cells
const float kBar     = 0.3;                     // the bars take this much of each cell, along each side
```

- `scene.vert`: the world position, `model` times the vertex with w 1; the world normal, `mat3(model)` times the
  normal (every normal here is along an axis the scale keeps, so this is enough); `objectPosition` the vertex
  untouched; `gl_Position`, the view-projection times the world position.
- A trellis's rule, in its own space (the square: x and z from -0.5 to 0.5): `cell = fract((p.xz + 0.5) × kCells)`;
  the point is **on a bar** where `cell.x < kBar` or `cell.y < kBar`, and in a hole otherwise.
- `scene.frag`, for the lamp (kind 2): the colour as it is. For a trellis (kind 1): `discard` where `objectPosition`
  is not on a bar. Then, with `toLight = kLight - worldPosition`: `lambert = max(dot(normalize(worldNormal),
  normalize(toLight)), 0)`; `fall = 9 / (1 + dot(toLight, toLight))`; lit is `lambert × fall` where lambert is above 0
  and the point is not shadowed, else 0; the colour, `colour.rgb × (kAmbient + lit)`, alpha 1.
- **Shadowed**: one ray query from the world position towards the lamp: direction `toLight` made of length 1, tmin
  `kStart`, tmax the distance to the lamp, flags `gl_RayFlagsTerminateOnFirstHitEXT` (one hit is enough), cull mask
  0x01. While `rayQueryProceedEXT` returns true: if the candidate is a triangle, find the point the ray crossed it in
  the object's own space (the candidate's object-space origin plus its object-space direction times its distance) and
  confirm it where that point is on a bar. Shadowed when, after the loop, the committed intersection is a triangle.

## Options

None of its own: the standard ones (`--width`, `--height`, `--frames` and the rest). The checks run at 512 x 512.

## The checks (`expected.spec`)

Stage 3, `Shaders/scene.frag`: **It lets the traversal run** and **It confirms the candidates that block the lamp**.

Stage 5, the picture, at 512 x 512:

- The paving in the lamp's light is lit
- The wall is evenly lit: no shadow acne
- The orange crate's shadow, where the crate's turn puts it
- A trellis bar's shadow on the paving
- Light through a trellis's hole
- Behind both trellises, a bar of the far one
- The trellis drawn with its bars, and its holes cut out
- The painted line is whole

Stage 4 catches two mistakes: the top level's binding for the vertex stage only, and the `rayQuery` feature not asked
for.

One choice no check can see here, measured: the depth bias without its constant factor, `SetDepthBias(0, -1)`. Do as
above.

## Running it

```
RunApps.bat 125a
```
