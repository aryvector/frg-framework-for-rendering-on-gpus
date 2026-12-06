# App 112b: a telescope audited

Lesson 112, verifying GPU-driven results. A telescope's view of a starry sky: a compute shader keeps the stars the view
touches and writes one instanced draw command for each kind of star, and one indirect call draws them all. The CPU
never sees those commands. What it can see is what the draws did: a pipeline statistics query around the call counts
the vertices, the triangles and the vertex shader's runs, and the app audits those counts against what the CPU says the
draws should do. A second pass, the same generator with one number wrong on purpose, is audited the same way and must
be caught. The app also uses two older lessons: [81](../../lessons/81-occlusion-and-pipeline-statistics-queries.html)
(a pool of statistics queries, reset, begun and ended around a draw, read without waiting, each value found by its
bit) and [93](../../lessons/93-indirect-command-generation.html) (one instanced command a mesh, made on the GPU in
three phases, count, prefix sum and place, and the CPU's reference, `GenerateInstancedDraws`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Telescope>(argc, argv)`.
- `Source/Telescope.hpp` and `Source/Telescope.cpp`: the class `Apps::Telescope`, derived from `FRG::Framework::App`:
  its Setup, the audit and its frames.
- `Source/Shaders/generate.comp`: the generator, one invocation a star.
- `Source/Shaders/sky.vert` and `Source/Shaders/sky.frag`: the night sky and the telescope's view.
- `Source/Shaders/star.vert` and `Source/Shaders/star.frag`: the stars, from the commands and the instance list.

## The sky

- The **target**: 512 x 512. The **sky** is its top 512 x 384, drawn in a viewport of that size; the **panel** is the
  128 rows under it.
- The **view**: a circle of radius 150 about (256, 192), in the sky's pixels, y down. A star is kept when the distance
  between the centres is at most 150 plus the star's radius.
- The **stars**, 192: one in each cell of a 16 x 12 grid of 32-pixel cells. Star i (column i % 16, row i / 16) is,
  from `Common::CpuRandom random(112u)`, in this order: x = 16 + 32 column + `random.Range(-4.f, 4.f)`, y = 16 + 32 row
  + `random.Range(-4.f, 4.f)`, radius = `random.Range(7.f, 12.f)`, mesh = `random.Below(4u)`. Then five are set by
  hand: star 87 (240, 176) radius 12 mesh 0; star 88 (272, 176) 12, mesh 1; star 103 (240, 208) 12, mesh 2; star 104
  (272, 208) 12, mesh 3; star 0 (16, 16) 12, mesh 3, outside the view. A star is 16 bytes (std430): `vec2 centre`,
  `float radius`, `uint mesh`.
- The **meshes**: stars of 4, 5, 6 and 8 points, colours `93C5FD`, `FDE68A`, `FCA5A5`, `F8FAFC`. A star of p points is a
  fan of 2p triangles about (0, 0), 6p vertices: corner k (k = 0 to 2p) at angle π k / p, on the unit circle for even k
  and at 0.45 for odd k, at (r sin a, -r cos a); each triangle (0, 0), corner k, corner k + 1. One vertex buffer, the
  meshes one after another (`Common::Vertex2DColour`): 24 vertices from 0, 30 from 24, 36 from 54, 48 from 90.

## The generator (`generate.comp`)

- One group of 256 invocations, local size 256; invocation i is star i, and those past 191 keep nothing.
- Set 0, binding 0: the stars, `readonly`. Binding 1: the draws, std430: `uint listSize`, three `uint` of padding,
  four commands (each a `VkDrawIndirectCommand`: `vertexCount`, `instanceCount`, `firstVertex`, `firstInstance`), then
  `uint instances[]`, 192 slots. Push constants: the view's centre and radius, and `uint plant`: 16 bytes.
- Three phases with a `barrier()` before each (Lesson 93, Step 1), in shared memory: the four counts set to 0; each kept
  star adds 1 to its mesh's count; one invocation writes the four commands, mesh m's range starting at the sum of the
  counts before it, and the list's size; each kept star takes the next slot of its mesh's range (`atomicAdd` on that
  mesh's cursor) and writes its number there. All four commands are written, empty or not.
- With `plant` 1, mesh 0's commands have 27 vertices, not 24: one triangle too many, from the next mesh.
- The app runs it twice a frame, into two draws buffers (storage and indirect usage, host-visible): the sky's, `plant`
  0, and the planted pass's, `plant` 1. Then one barrier from the shader's writes to the indirect read and the vertex
  shader's read.

## The audit

- The device requires `multiDrawIndirect`, `drawIndirectFirstInstance` and `pipelineStatisticsQuery`.
- A pool of two statistics queries (`Profiling::QueryPool::CreateStatistics`) of input assembly vertices, input
  assembly primitives and vertex shader invocations. Each frame: the pool reset before rendering; inside the rendering,
  query 0 begun, the sky's `vkCmdDrawIndirect` (4 commands, stride 16), query 0 ended; then, in a viewport of 128 x 96
  at (384, 400), query 1 around the planted pass's call.
- **Expected**, once, on the CPU: the stars the view keeps, given to `GpuDriven::GenerateInstancedDraws` with each
  star's mesh, the four meshes' ranges and `EmptyMeshes::KeepSlot`; the vertices are the sum of each command's
  `vertexCount x instanceCount`; the triangles a third of that; the vertex shader at least as many runs as vertices
  (Vulkan: "A vertex shader must be executed at least once for each vertex specified by a drawing command"). Logged once.
- **Measured**, at the start of each frame after the first: `Read()` of the pool; each available query's three values,
  each found with `Profiling::StatisticIndex`. A query not available has no answer. Logged when it changes.
- Both queries are judged against the same expected numbers: vertices and triangles equal, the vertex shader at least.

## The panel

All with `vkCmdClearAttachments` inside the rendering, before the draws. The panel `0F172A`. Two audits side by side,
query 0 at x = 0 and query 1 at x = 192; three rows each, vertices, triangles, vertex shader, from y = 400, 436, 472:

- A lamp, 20 x 24 at (x + 8, y): `4ADE80` right, `EF4444` wrong, `475569` no answer.
- The expected bar, 150 x 24 at (x + 36, y), `334155`.
- The measured bar, 8 high at (x + 36, y + 8), `38BDF8`, 150 x measured / expected long, rounded, at most 154; none
  for no answer or a count of 0.

The sky: one triangle over its viewport, `070B1A`, mixed toward `131C35` at the view's middle inside the view, and a
rim `3B4B6B` within 1.5 pixels of its edge.

## Options

None of its own. The checks run with `--frames 2` (the spec's `args` line): frame 1 is captured, and its panel shows the
statistics of frame 0; frame 0's has no answer yet. Try `--window` on a machine with a display: this course's machine
has none, so no window has been opened here.

## The checks (`expected.spec`)

Stage 3, the generator: **The three phases are kept apart**, **Each star counts and takes its slot with an atomic
add**.

Stage 5, the picture:

- The sky's draws read as many vertices as the CPU says
- The sky's draws make as many triangles as the CPU says
- The sky's vertex shader ran at least once a vertex
- The planted fault shows in the vertices
- The planted fault shows in the triangles
- A bound from below says nothing of too much work
- The sky's vertices bar reaches its end
- The sky's vertices bar stops at its end
- The four-pointed star in the middle is drawn
- The five-pointed star in the middle is drawn
- The six-pointed star in the middle is drawn
- The eight-pointed star in the middle is drawn
- The star outside the view is not drawn

Stage 4 is where a query used against Vulkan's rules shows: RunApps runs the app with validation on, and stops on any
validation error.

## Running it

```
RunApps.bat 112b
```
