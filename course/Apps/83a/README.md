# App 83a: a field of houses

Lesson 83, draw indirect and multi-draw. A village seen from above: 144 plots, and on most of them a cottage, a barn or
a tower. Nothing on the CPU knows how many houses there are. A compute pass zones the plots, and writes each kind's
count straight into the command its draw will read; three indexed indirect draws, one a kind, then draw whatever the
pass counted, every kind from one shared pool of vertices and indices. A census of three bars shows the counts. It also
uses two older lessons: [55](../../lessons/55-compute-pipelines.html) (the dispatch: 144 plots in groups of 64, rounded
up, and the invocations past the last plot) and [22](../../lessons/22-primitive-assembly-and-topology.html) (each house
a few triangle strips in one 16-bit index buffer, cut by the restart index, each face's flat colour from its provoking
vertex).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Village>(argc, argv)`.
- `Source/Village.hpp` and `Source/Village.cpp`: the class `Apps::Village`, derived from `FRG::Framework::App`: its
  option, its Setup and its frames.
- `Source/Shaders/zoning.comp`: the compute shader that zones the plots and counts the houses.
- `Source/Shaders/house.vert` and `Source/Shaders/house.frag`: the houses.
- `Source/Shaders/census.vert`: the bars (drawn with `house.frag` too).

## The field

- The **target**: the framework's, 512 x 512, `R8G8B8A8_UNORM`; the picture's layout is in pixels of that size. Each
  frame it is cleared to the grass, `7BA05B`, stored as it is, and left in `frame.Target().FinalLayout()`.
- **144 plots**, 12 x 12, each 32 x 32 pixels. Plot p is column `p % 12`, row `p / 12`; its top-left corner is the
  pixel `(16 + 32 column, 16 + 32 row)`. A house is given in **plot units**: (0, 0) the plot's top-left corner, (1, 1)
  its bottom-right, y down.
- Three **kinds** of house: 0 the cottage, 1 the barn, 2 the tower.

## The pool: three houses, one vertex buffer, one index buffer

Every vertex is a `Common::Vertex2DColour`: a position in plot units and a colour, stored as it is
(`Common::Colour::FromHex(...).AsVec3()`). The three houses' vertices go one after another into one vertex buffer, the
cottage's, then the barn's, then the tower's; their indices, 16 bits each (`uint16_t`), one after another into one
index buffer, each house's indices counted from that house's own first vertex. Both with `Resources::HostBuffer`.

The pipeline draws **triangle strips**, with **primitive restart** on: the index `0xFFFF` ends a strip. Each colour is
passed to the fragment shader `flat`, so a triangle takes the colour of its provoking vertex: in a strip, triangle i
takes vertex i's (Lesson 22, Step 4). Each house is three strips, in this order, a restart index between two strips:

| House | Strip 1: its shadow, `5E8045` | Strip 2: its roof | Strip 3 |
|---|---|---|---|
| cottage | the rectangle (0.21, 0.26) to (0.91, 0.86) | one strip of six vertices, two faces: the north face, the rectangle (0.15, 0.2) to (0.85, 0.5), `D9644A`; the south face, (0.15, 0.5) to (0.85, 0.8), `A8432F` | the chimney: the rectangle (0.6, 0.28) to (0.7, 0.4), `4A4A4A` |
| barn | the rectangle (0.16, 0.36) to (0.96, 0.76) | one strip of six vertices, two faces: the west face, (0.1, 0.3) to (0.5, 0.7), `B5835A`; the east face, (0.5, 0.3) to (0.9, 0.7), `8A5A36` | the silo: the rectangle (0.72, 0.08) to (0.88, 0.24), `D8D2C4` |
| tower | the rectangle (0.26, 0.26) to (0.86, 0.86) | one strip of five vertices, three faces of a pyramid whose corners are (0.2, 0.2), (0.8, 0.2), (0.8, 0.8), (0.2, 0.8) and whose apex is (0.5, 0.5): the north face `8FA8C8`, the east face `6C86A8`, the south face `4E6585` | the west face alone, three vertices, `5F7898` |

A rectangle of one colour is a strip of four vertices. Which vertex carries which face's colour is yours to work out:
the vertices no triangle is provoked by may have any colour. The cottage and the barn then have 14 vertices and 16
indices each, the tower 12 vertices and 14 indices: 40 vertices, 46 indices.

## The commands, and the lists of plots

- **Three commands**, `VkDrawIndexedIndirectCommand`, 20 bytes each, one after another in one buffer
  (`Resources::HostBuffer`; usage indirect buffer, storage buffer and transfer destination). Command k draws kind k:
  its `indexCount` and `firstIndex` are its house's indices in the pool, its `vertexOffset` its house's first vertex,
  its `firstInstance` is `k x 144`, and its `instanceCount` is written as 0: the GPU counts.
- Before the buffer is made, each call is checked as it will be made, with Lesson 82's functions: for each k,
  `ValidateIndirectDraw` of the buffer's 60 bytes and usage, offset `20 k`, 1 draw, stride 20, command size 20; then
  `FirstInstanceViolations` of the three commands' first instances. The limits: `QueryIndirectLimits` of the GPU, each
  feature kept only if the device was made with it (`Features().IsEnabled(...)`). Any problem is a failure of Setup
  (`NotSupported`).
- The **plot lists**: one storage buffer of `3 x 144` `uint`s (`Resources::BufferBuilder`). Kind k's list starts at
  entry `k x 144`, its command's `firstInstance`; entry i of it is the plot of that kind's house number i.
- The device: `ComputeOperations()`, and the feature `drawIndirectFirstInstance` required. It does **not** ask for
  `multiDrawIndirect`: the three draws are three calls of one command each.
- One descriptor set, used by the compute pass and by both vertex shaders: binding 0 the commands, binding 1 the plot
  lists, both storage buffers.

## The zoning pass

`Source/Shaders/zoning.comp`: local size 64, one invocation a plot. Set 0, binding 0: the commands, an array of 3 of a
struct with the command's five fields (`uint`, `uint`, `uint`, `int`, `uint`), `std430`; binding 1: the plot lists,
`uint plots[]`. A push-constant block of one `uint seed`. What a plot holds is given: copy this into the shader.

```glsl
const uint kPlots = 144u;
const uint kCottage = 0u, kBarn = 1u, kTower = 2u, kNothing = 3u;

uint Hash(uint x)
{
    uint state = x * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

uint KindOf(uint plot, uint seed)
{
    // How far from the middle, in plots: 0.5 for the four in the middle, 5.5 on the edge.
    float ring = max(abs(float(plot % 12u) - 5.5), abs(float(plot / 12u) - 5.5));
    float h = float(Hash(seed * 4096u + plot) >> 8u) / 16777216.0;                   // 0 to 1
    if (ring < 1.0) return kNothing;                                                 // the square
    if (ring < 2.5) return h < 0.8 ? kTower : kNothing;                             // the old town
    if (ring < 4.5) return h < 0.6 ? kCottage : (h < 0.8 ? kBarn : kNothing);       // the village
    return h < 0.3 ? kBarn : (h < 0.45 ? kCottage : kNothing);                      // the farms
}
```

- The plot is the invocation's `gl_GlobalInvocationID.x`. An invocation whose plot is 144 or more does nothing; so does
  one whose plot holds nothing.
- A house: `atomicAdd` of 1 on its kind's `instanceCount` gives its slot, the count before the add; the plot is written
  into the plot lists at the kind's `firstInstance` plus the slot.
- The groups: `Pipelines::DispatchFor` of 144 for groups of 64, checked with `ValidateDispatch` against
  `QueryComputeLimits` before the pipeline is built (Lesson 55); Setup logs
  `the zoning: 3 groups of 64 for 144 plots`.

## One frame

One command buffer, one `Submit`, in this order:

1. Three `vkCmdFillBuffer`, 4 bytes of 0 at each command's `instanceCount` (byte `20 k + 4`): the counts start every
   frame from 0.
2. A memory barrier (`Sync::RecordMemoryBarrier`): the fills' writes (stage `CLEAR`, access `TRANSFER_WRITE`) before
   the compute shader's reads and writes of storage.
3. The zoning pass: its pipeline, the set, the seed pushed, the dispatch.
4. A memory barrier: the compute shader's storage writes before the indirect reads (stage `DRAW_INDIRECT`, access
   `INDIRECT_COMMAND_READ`) and the vertex shaders' storage reads.
5. The rendering, the target cleared to the grass. The houses: the strip pipeline, the set, the vertex buffer, the
   index buffer as `VK_INDEX_TYPE_UINT16`, then for each kind k one `vkCmdDrawIndexedIndirect` of the commands' buffer
   at offset `20 k`, 1 draw, stride 20.
6. The census: a second pipeline (`census.vert`, `house.frag`, a triangle list, no vertex buffer), one `vkCmdDraw` of 6
   vertices and 3 instances.

`house.vert`: the vertex's position and colour at locations 0 and 1; the instance's plot is the plot lists at
`gl_InstanceIndex`, which counts from the command's `firstInstance`; the pixel is
`16 + (vec2(plot % 12, plot / 12) + position) x 32`, and `gl_Position` is `pixel / 256 - 1`. `house.frag` writes the
flat colour, alpha 1. `census.vert`: instance k is the bar of kind k, the rectangle 24 pixels wide from
`x = 420 + 32 k`, standing on row 400, `3 x commands[k].instanceCount` pixels tall, in `D9644A`, `B5835A` and `8FA8C8`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which village: the zoning hashes each plot with it | 83 |

Try `--seed 7`, or `--frames 30`: the same village every frame, because the counts start from 0 each time. The checks
run with the default seed and `--frames 2`.

## The checks (`expected.spec`)

Stage 3, the shader `zoning.comp`: **Each house is added to its kind's count atomically**.

Stage 5, the picture of the second frame, at the default size and seed:

- The census counts all 49 cottages, and no more than 49 cottages
- The census counts all 32 barns, and no more than 32 barns
- The census counts all 11 towers, and no more than 11 towers
- Every house has a plot of its own
- A barn has its silo
- A tower shows its west face
- A cottage's north roof is one flat colour
- A cottage's south roof takes the south colour
- A strip ends at the restart index
- The last row of plots is zoned
- Nothing is built past the last plot

Stage 4 is where a barrier done wrong shows: RunApps runs the app with validation and synchronization validation on,
and stops on any validation error or hazard. On the course's GPU a missing barrier changes no pixel. Stage 4 also
shows the app's own checks: a call `ValidateIndirectDraw` refuses, or a first instance the device does not allow, ends
Setup with exit code 1.

## Running it

```
RunApps.bat 83a
```
