# App 90b: a meadow in the wind

Lesson 90, mesh and task shaders. A field of 81 920 plots of grass, half a metre square each, seen from its south
edge, with a gust of wind crossing it. Nothing of the grass exists before the frame: one task workgroup a plot decides
whether the plot is in the view and how much detail it is worth at its distance, and launches up to four mesh
workgroups, which make the plot's blades, 16 each, out of nothing but the plot's number. A map in the top left corner
shows each plot's level of detail. It also uses two older lessons:
[30](../../lessons/30-descriptors.html) (the wind and the camera in a uniform buffer: a set layout that agrees with
the shaders' block in type, binding and stages, a pool, a set written before it is used; and the buffer written again
every frame) and [89](../../lessons/89-the-meshlet-pipeline-builder.html) (81 920 task workgroups are more than one
axis of a launch holds on the course's GPU: the launch is spread over two, and each workgroup makes its number from
its place in both).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Meadow>(argc, argv)`.
- `Source/Meadow.hpp` and `Source/Meadow.cpp`: the class `Apps::Meadow`, derived from `FRG::Framework::App`: its
  options, its Setup and its frames.
- `Source/Shaders/meadow.task`, `Source/Shaders/meadow.mesh` and `Source/Shaders/meadow.frag`: the three shaders.
  Stage 3 checks the mesh shader, by this path.

## The field (given)

320 plots from west to east and 256 from north to south, numbered row by row, the north row first: plot n is in column
`n % 320` of row `n / 320`. The ground is y = 0; x runs from -80 (west) to 80, z from -128 (north) to 0. The camera
stands at `(0, 1.5, 1)`, a step south of the middle of the south edge, and looks at `(0, 0.6, -10)`.

This block goes into `meadow.task` and into `meadow.mesh`, the same in both:

```glsl
const uint  kFieldWidth = 320u;   // plots from west (x = -80) to east (x = 80)
const uint  kFieldDepth = 256u;   // plots from north (z = -128) to south (z = 0), where the camera stands
const float kPlotSide   = 0.5;    // metres
const uint  kPlots      = kFieldWidth * kFieldDepth;   // 81 920

// The corner of plot n nearest the north-west, on the ground (x, z): plots are numbered row by row, the north row first.
vec2 PlotCorner(uint n)
{
    return vec2(-80.0, -128.0) + kPlotSide * vec2(n % kFieldWidth, n / kFieldWidth);
}
```

And this into `meadow.mesh` alone, under it:

```glsl
const vec3 kHaze   = vec3(0.62, 0.78, 0.92);   // the sky's colour: what is far away fades into it
const vec3 kGround = vec3(0.08, 0.17, 0.05);
const vec3 kRoot   = vec3(0.07, 0.22, 0.05);   // a blade at the ground
const vec3 kTip    = vec3(0.45, 0.68, 0.20);   // and at its tip
const vec3 kLodColour[4] = vec3[4](vec3(1.00, 0.93, 0.40), vec3(0.45, 0.85, 0.35), vec3(0.14, 0.50, 0.26),
                                   vec3(0.10, 0.22, 0.20));   // the map's colour for each level of detail

// A number from 0 to 1, always the same for the same n: an integer hash.
float Random(uint n)
{
    n ^= n >> 16; n *= 0x7FEB352Du; n ^= n >> 15; n *= 0x846CA68Bu; n ^= n >> 16;
    return float(n & 0xFFFFFFu) / 16777216.0;
}
```

In GLSL `patch` is a reserved word, which is why the plots are not called patches.

## The uniform block

Set 0, binding 0, a uniform block of 96 bytes that the task and the mesh shader both declare, and that the app writes
as a struct of the same layout (std140):

| Member | Type | Bytes | What it is |
|---|---|---|---|
| `viewProjection` | `mat4` | 0 to 63 | the world to clip space |
| `eye` | `vec4` | 64 to 79 | the camera's place; w is not used |
| `windDirection` | `vec2` | 80 to 87 | the way the wind blows over the ground, (x, z), of length 1 |
| `windStrength` | `float` | 88 to 91 | 0 is still air |
| `time` | `float` | 92 to 95 | seconds since frame 0 |

The app: one host-visible buffer (`Resources::HostBuffer`, uniform usage); a set layout of one uniform buffer at
binding 0, for the task and the mesh stage; a pool of one set; the set, written once with the buffer. Every frame,
before recording: `time` = the frame's number x `--step`, and the whole block written into the buffer again (`Write`,
then `Flush`). One buffer is enough: the framework waits for each frame's fence before the next frame begins. The
matrix: `Common::Perspective` with a field of view of 50 degrees (it takes radians), near 0.05, far 300, times
`Common::LookAt` of the camera. The wind's direction: `(cos(direction), sin(direction))`, `--direction` in degrees.

## The three shaders

All three start with `#version 460`; the task and the mesh shader need the extension `GL_EXT_mesh_shader`.

**The payload**, the same struct in the task and the mesh shader, declared `taskPayloadSharedEXT`: two `uint`, the
plot's number and its level of detail.

**`meadow.task`**: a workgroup of one invocation, one workgroup a plot.

- Its plot is its place in the launch: `gl_WorkGroupID.x + gl_WorkGroupID.y x gl_NumWorkGroups.x`. A number of
  81 920 or more is no plot: it launches nothing.
- The plot is in the view when a sphere round it and its grass, centre (the plot's middle, 0.3 above the ground),
  radius 1, reaches into the view: App A's test of the four sides, with this app's matrix. Out of the view, it
  launches nothing.
- Its level of detail, from the distance over the ground between the plot's middle and the camera: under 8 m, level
  0; under 24 m, 1; under 56 m, 2; else 3.
- It launches 4 mesh workgroups for level 0, 2 for level 1, 1 for level 2, and 1 for level 3: `EmitMeshTasksEXT`
  with that count, 1 and 1. Every task workgroup calls `EmitMeshTasksEXT` exactly once, with 0 when it launches
  nothing.

**`meadow.mesh`**: a workgroup of one invocation; at most 120 vertices and 84 triangles; one output a vertex, its
colour (location 0, a `vec3`).

- Mesh workgroup g of a plot makes blades 16 g to 16 g + 15 of that plot; at level 3, no blade. The first workgroup
  (g = 0) also makes the plot's ground and, if the plot's column and row are both even, its cell of the map.
- A vertex in the world is its place times the matrix, and its colour mixed towards `kHaze` by
  `1 - exp(-0.00035 x d x d)`, d its distance from the camera.
- **Blade k** (0 to 63), with `seed = (plot x 64 + k) x 4`:
  - its place on the ground: the plot's corner + 0.5 x (`Random(seed)`, `Random(seed + 1)`);
  - its height: 0.28 + 0.30 x `Random(seed + 2)`; its shade: 0.80 + 0.40 x `Random(seed + 3)`;
  - the gust at its place: `0.5 + 0.5 x sin(dot(windDirection, place) x 2 pi / 12 - time x pi)`: a wave 12 m long
    that travels with the wind, half a wave a second;
  - its lean: height x (0.15 + 0.75 x windStrength x gust); its bend: the wind's direction, on the ground, times the
    lean;
  - its tip's colour: `kTip` x shade x (0.75 + 0.65 x windStrength x gust);
  - it has 3 pieces at level 0, 2 at level 1 and 1 at level 2. For each piece s, with t = s / pieces: the middle is
    the root + (0, height x t, 0) + bend x t x t; two vertices, the middle minus and plus the half width, in the
    colour `mix(kRoot, tip colour, t)`. Then one vertex at the tip: the root + (0, height, 0) + bend, in the tip's
    colour. So a blade is 7, 5 or 3 vertices;
  - the half width: 0.011 x (1 + 0.8 x level) x (1 - 0.6 x t), along the ground direction at right angles to the line
    from the camera to the blade's place: with v that line's direction of length 1, (v.y, -v.x);
  - its triangles: two for each piece but the last, (a, a + 1, a + 2) and (a + 1, a + 3, a + 2) with a the piece's
    first vertex; one for the last piece, its two vertices and the tip. So 5, 3 or 1 triangles.
- The ground: the plot's four corners at y = 0, in `kGround`, two triangles.
- The map's cell: one pixel, the pixel `(16 + column / 2, 16 + row / 2)` of a 512 x 512 picture: in clip space its
  corner is that over 256, minus 1, its side 1 / 256, at depth 0 and w 1, in `kLodColour[level]`, with no haze.

**`meadow.frag`**: its input the vertex colour, its output that colour, alpha 1.

## The app

- The device, the depth image, the stages' check and the launch's limits as in App A: `VK_EXT_mesh_shader`,
  `meshShader`, `taskShader`, `maintenance4` when `MeshShading::NeedsMaintenance4` says so; `VK_FORMAT_D32_SFLOAT`;
  `MeshShading::ValidateMeshStages`; a GPU whose mesh shaders cannot write 120 vertices and 84 triangles is refused.
- The pipeline: the three shaders, no face culled (a blade is seen from both sides), the target's format, depth test
  `LESS` and depth write, the set's layout. No push constants.
- The launch: 81 920 task workgroups through `MeshShading::SplitGroupCount`, for a pipeline with a task shader, with
  the limits' x axis lowered to 65 535 at most: the least Vulkan promises. A GPU's own figure can be wrong: an AMD
  Radeon RX 9070 XT reports 4 294 967 295 and ran only the first 16 384 of a row of 81 920 (Lesson 90, Step 17). The
  launch is 40 960 x 2 x 1 on every GPU.
- Each frame: the uniform block written; the target cleared to the sky, `(0.62, 0.78, 0.92)`, the depth to 1; the
  pipeline, the viewport and scissor, the set bound, one `vkCmdDrawMeshTasksEXT`; the target left in its
  `FinalLayout()`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--strength S` | the wind's strength; 0 is still air | 1 |
| `--direction DEGREES` | the way the wind blows over the ground; 0 is along +x, 90 towards the camera | 20 |
| `--step SECONDS` | how long a frame is | 0.1 |

Try `--strength 0`, `--strength 2 --direction 100`, and `--frames 40 --capture_frame 25`. The checks run with the
defaults and `--frames 11`: the picture is frame 10, one second after frame 0.

## The checks (`expected.spec`)

Stage 3, the mesh shader:

- The mesh shader says how many vertices and triangles it makes

Stage 5, the picture of frame 10:

- The plot at the camera's feet has the finest level of detail
- A plot 18 metres away has the second level
- A plot 40 metres away has the third level
- Past 56 metres a plot is its ground alone
- A plot outside the view launches nothing
- The near meadow is made of blades
- The nearest plots have all their blades, bent by the wind
- By frame 10 the gust has crossed to the left of the meadow

Stage 4 catches what changes no pixel here: a set layout that does not name the mesh stage, a set never written or
never bound, a buffer made without uniform usage, all 81 920 task workgroups launched on one axis, `maintenance4` not
asked for when the SPIR-V needs it. A set layout of another type than the pool's is refused by your framework's own
allocator. Four things no check can see on this GPU; write them as above, and check them by reading. A blade's pieces
by its level: with one triangle a blade at every level, every check passes. The time written before the frame is
recorded, not after its `Submit`: here the late write still lands before the frame runs. `SplitGroupCount` told
there is a task shader: this GPU's task and mesh limits are the same. And the x axis capped at 65 535: this GPU
holds 65 536, so the cap changes no number here.

## Running it

```
RunApps.bat 90b
```
