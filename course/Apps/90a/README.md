# App 90a: a bunny of spheres, in meshlets

Lesson 90, mesh and task shaders. A bunny made of eleven spheres looks in at the right edge of the picture, its back
past the edge. Each sphere is cut into 18 meshlets, 198 in all, and no vertex buffer holds any of it: a task shader
tests every meshlet against the view and launches one mesh workgroup for each meshlet it keeps, and the mesh shader
writes that meshlet's vertices and triangles, each triangle in a colour of its own. A map in the top left corner has
one cell a meshlet, lit by the mesh workgroup that drew it. It also uses two older lessons:
[89](../../lessons/89-the-meshlet-pipeline-builder.html) (what the pipeline needs before it is made: the stages
checked, `maintenance4` when the SPIR-V needs it, the push constants' stages, a launch within the limits and nothing
done past the last meshlet) and [22](../../lessons/22-primitive-assembly-and-topology.html) (each triangle's three
vertices in order, which decides its front face and its normal, and the provoking vertex, which is why a triangle's
colour cannot travel through the meshlet's shared vertices).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Bunny>(argc, argv)`.
- `Source/Bunny.hpp` and `Source/Bunny.cpp`: the class `Apps::Bunny`, derived from `FRG::Framework::App`: its
  options, its Setup and its frame.
- `Source/Shaders/bunny.task`, `Source/Shaders/bunny.mesh` and `Source/Shaders/bunny.frag`: the three shaders. Stage
  3 checks the task shader, by this path.

## The scene (given)

Eleven spheres, each cut as `Common::MakeSphere` cuts one: 12 stacks from pole to pole, 24 slices round, so 12 x 24
squares, each two triangles (one at a pole). A meshlet is a block of 4 x 4 squares: 6 blocks round and 3 down, 18 a
sphere. Meshlet m belongs to sphere `m / 18`; its block is `m % 18`, in column `block % 6` and row `block / 6`; its
5 x 5 points are the stacks `4 x row` to `4 x row + 4` and the slices `4 x column` to `4 x column + 4`.

This block goes into `bunny.task` and into `bunny.mesh`, the same in both:

```glsl
// The bunny: eleven spheres, each a centre (x, y, z) and a radius. It faces left; y is up.
const vec4 kSpheres[11] = vec4[11](
    vec4( 0.20, 0.62,  0.00, 0.62),    //  0 body
    vec4( 0.72, 0.52,  0.00, 0.52),    //  1 haunch
    vec4(-0.50, 1.24,  0.00, 0.40),    //  2 head
    vec4(-0.87, 1.13,  0.00, 0.18),    //  3 snout
    vec4(-0.36, 1.72,  0.17, 0.16),    //  4 near ear, lower half
    vec4(-0.22, 2.00,  0.20, 0.14),    //  5 near ear, upper half
    vec4(-0.36, 1.72, -0.17, 0.16),    //  6 far ear, lower half
    vec4(-0.22, 2.00, -0.20, 0.14),    //  7 far ear, upper half
    vec4( 1.26, 0.60,  0.00, 0.17),    //  8 tail
    vec4(-0.36, 0.19,  0.22, 0.17),    //  9 front paw
    vec4( 0.60, 0.13,  0.36, 0.20));   // 10 hind foot

const uint kStacks = 12u;   // squares from pole to pole
const uint kSlices = 24u;   // squares round the sphere
const uint kBlock  = 4u;    // a meshlet is a block of 4 x 4 squares: 6 blocks round, 3 down, 18 a sphere

// The point of a sphere at stack i (0 at the top, kStacks at the bottom) and slice j (0 to kSlices, once round).
vec3 GridPoint(uint sphere, uint i, uint j)
{
    const float pi = 3.14159265358979;
    float theta = float(i) / float(kStacks) * pi;
    float phi   = float(j) / float(kSlices) * 2.0 * pi;
    vec3  n     = vec3(sin(theta) * sin(phi), cos(theta), sin(theta) * cos(phi));
    return kSpheres[sphere].xyz + kSpheres[sphere].w * n;
}
```

This goes into `bunny.task` alone, under it:

```glsl
// A sphere round meshlet m: xyz its centre, the middle point of the block; w its radius, as far as the farthest corner.
vec4 MeshletBound(uint m)
{
    uint  sphere = m / 18u, block = m % 18u;
    uint  i = (block / 6u) * kBlock, j = (block % 6u) * kBlock;
    vec3  middle = GridPoint(sphere, i + 2u, j + 2u);
    float radius = distance(middle, GridPoint(sphere, i, j));
    radius = max(radius, distance(middle, GridPoint(sphere, i, j + kBlock)));
    radius = max(radius, distance(middle, GridPoint(sphere, i + kBlock, j)));
    radius = max(radius, distance(middle, GridPoint(sphere, i + kBlock, j + kBlock)));
    return vec4(middle, radius);
}
```

And this into `bunny.mesh` alone:

```glsl
// A colour for each meshlet, so that the meshlets can be told apart.
vec3 Tint(uint meshlet)
{
    return 0.55 + 0.45 * cos(6.2831853 * (float(meshlet) * 0.618034 + vec3(0.0, 0.33, 0.67)));
}

const vec3 kLight = vec3(-0.4205, 0.7476, 0.5140);   // the way to the light, of length 1
```

## The three shaders

All three start with `#version 460` and require the extension `GL_EXT_mesh_shader`: the fragment shader too, since
`perprimitiveEXT` is the extension's word.

**Both the task and the mesh shader** declare the same two things, which is how they understand each other:

- the push constants, a block of a `mat4`, the view and projection, then a `uint`, the number of meshlets, 198;
- the payload: a struct of one array of 32 `uint`, declared `taskPayloadSharedEXT`. Slot k holds the number of the
  meshlet that mesh workgroup k draws.

**`bunny.task`**: a workgroup of 32 invocations, one for each of 32 meshlets.

- Invocation i of task workgroup g tests meshlet `32 g + i`, where g is the workgroup's place in the launch:
  `gl_WorkGroupID.x + gl_WorkGroupID.y x gl_NumWorkGroups.x`. A number of 198 or more is no meshlet: nothing is
  kept, and nothing is read, for it.
- A meshlet is kept when its sphere, `MeshletBound`, reaches into the view: for each of the view's four sides, left,
  right, top and bottom, the sphere's centre is no further outside than its radius. The four sides come from the
  matrix: with its rows r0 to r3, `r3 + r0`, `r3 - r0`, `r3 + r1` and `r3 - r1` are four planes; a plane's four numbers
  times the point (x, y, z, 1), divided by the length of its first three, is the point's distance from that side,
  positive inside.
- The meshlets kept are counted in shared memory: the count is set to 0 by invocation 0, then a `barrier()`; each
  meshlet kept takes the slot `atomicAdd` returns and writes its number there; then a `barrier()`; then every
  invocation launches the count with `EmitMeshTasksEXT`: count x 1 x 1 mesh workgroups.

**`bunny.mesh`**: a workgroup of one invocation that writes one meshlet: at most 29 vertices and 34 triangles.

- Its meshlet is the payload's entry at its own workgroup number, `gl_WorkGroupID.x`.
- The 25 vertices, row by row: vertex `5 r + c` is `GridPoint` of the block's stack r and slice c, times the matrix.
- The triangles, square by square, row by row: with a the square's top left vertex, b the one below a, d the one right
  of a and c the one below d, the triangles are (a, b, d) and (d, b, c): counter-clockwise seen from outside. A square
  on stack 0 has no first triangle and a square on stack 11 no second: at a pole all of a row's points are one point.
  So a block at a pole has 28 triangles and the others 32.
- Each triangle's colour is an output of the triangle, not of its vertices (`perprimitiveEXT`, location 0, a `vec3`):
  `Tint(meshlet) x (0.25 + 0.75 x max(dot(normal, kLight), 0))`, with the normal the cross product of the triangle's
  edges from its first vertex to its second and from its first to its third, made of length 1, from the points in the
  world.
- The meshlet's cell of the map, 4 vertices and 2 triangles more: a square 5 pixels wide whose top left corner is the
  pixel `(12 + 6 x (m % 32), 12 + 6 x (m / 32))` of a 512 x 512 picture, so in clip space the corner is that over 256,
  minus 1, and the side 5 / 256; at depth 0 and w 1. Its colour, for both triangles:
  `mix(vec3(0.30, 0.36, 0.50), vec3(1.00, 0.86, 0.35), gl_NumWorkGroups.x / 32)`, where `gl_NumWorkGroups.x` is the
  launch the task workgroup asked for. Its two triangles are counter-clockwise on the screen, where y grows downwards:
  top left, bottom left, bottom right; then top left, bottom right, top right.

**`bunny.frag`**: its input is the triangle's colour (`perprimitiveEXT`, location 0); its output that colour, alpha 1.

## The app

- The device: a queue family that draws; the extension `VK_EXT_mesh_shader` with its features `meshShader` and
  `taskShader`; and Vulkan 1.3's `maintenance4` if `MeshShading::NeedsMaintenance4` says the task's or the mesh
  shader's SPIR-V needs it. So both shaders are compiled (`Shaders::LoadShaderCode`) before the device is made.
- A depth image of the target's size, `VK_FORMAT_D32_SFLOAT`.
- The pipeline: the stages checked first with `MeshShading::ValidateMeshStages`; the task and mesh code already
  loaded, and `bunny.frag`; back faces culled, counter-clockwise front faces; the target's format; depth test `LESS`
  and depth write; one push-constant range of 68 bytes for the stages `MeshShading::PushConstantStages` gives.
- The launch: 7 task workgroups (198 meshlets, 32 a workgroup, rounded up), spread by
  `MeshShading::SplitGroupCount` with the device's limits (`MeshShading::QueryMeshSupport`) for a pipeline with a
  task shader; a launch of 0 is an error (`NotSupported`), and so is a GPU whose mesh shaders cannot write 29
  vertices and 34 triangles. `vkCmdDrawMeshTasksEXT` comes from the framework's `Functions()`.
- The camera: it aims at `(-0.80 + pan, 1.07, 0)` from `aim + 3 x (sin(turn), 0.05, cos(turn))`;
  `Common::Perspective` with a field of view of 40 degrees (it takes radians), near 0.1, far 20, times `Common::LookAt`.
- Each frame: the target cleared to `(0.055, 0.065, 0.095)`, the depth to 1; the pipeline, the viewport and scissor,
  the push constants, one `vkCmdDrawMeshTasksEXT`; the target left in its `FinalLayout()`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--pan X` | the camera's aim moves this far along x | 0 |
| `--turn DEGREES` | how far the camera goes round the bunny; 0 is side on | -15 |

Try `--pan 0.6` (186 of the 198 meshlets are kept), `--pan -0.8` (98) and `--turn 60` (140), and watch the map. The
checks run with the defaults, which keep 157.

## The checks (`expected.spec`)

Stage 3, the task shader:

- The task shader launches the mesh workgroups
- Each meshlet kept takes a slot of its own
- The workgroup waits before the count is read

Stage 5, the picture:

- A triangle has the colour of its own facet
- The triangle beside it has its own, darker
- A meshlet that reaches across the edge of the view is kept
- Each task workgroup tests its own 32 meshlets
- A task workgroup launches only the meshlets it keeps
- A meshlet outside the view is culled
- Nothing is drawn past the last meshlet

Stage 4 catches what changes no pixel here: a device without `taskShader`, or without `maintenance4` when the SPIR-V
needs it, and push constants made for a stage the pipeline does not have. Stages that do not go together are refused
by the app's own `ValidateMeshStages`. Three things no check can see on this GPU; write them as above, and check them
by reading. The `barrier()` after the count is set to 0: without it the picture is right in every run here, by the
order in which this GPU happens to run a workgroup's invocations, and with the 0 set by the last invocation instead the
same app crashed in four of five runs here, and the fifth drew what the count set to 0 by every invocation draws.
`SetMeshOutputsEXT` told 32 triangles for a block at a pole, which writes 28: the other four drew nothing here. And
`SplitGroupCount` told there is no task shader: this GPU's task and mesh limits are the same.

## Running it

```
RunApps.bat 90a
```
