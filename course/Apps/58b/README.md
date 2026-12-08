# App 58b: ribbons of running totals

Lesson 58, reductions and prefix sums. A stacked ribbon chart: 64 ribbons over 121 columns, each column's 64 bar
heights stacked by a prefix sum on the GPU, the running totals becoming the ribbons' edges, drawn as triangles through
an index buffer. It also uses two older lessons: [19](../../lessons/19-subgroups.html) (the running total inside each
subgroup is one subgroup operation, and the subgroups' totals join them) and
[22](../../lessons/22-primitive-assembly-and-topology.html) (a triangle list through an index buffer, each triangle's
first vertex chosen so that its flat colour is its ribbon's). The barrier between the scan and the draw is
[Lesson 26](../../lessons/26-images-and-layouts.html)'s.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Ribbons>(argc, argv)`.
- `Source/Ribbons.hpp` and `Source/Ribbons.cpp`: the class `Apps::Ribbons`, derived from `FRG::Framework::App`: its
  option, its Setup (the subgroups asked, the heights, the vertices and indices, the set, the pipelines) and its frames.
- `Source/Shaders/ribbons.comp` (the scan), `Source/Shaders/ribbons.vert` and `Source/Shaders/ribbons.frag` (the draw).

## What it draws

- The **target**: the framework's, 512 x 512 by default. Every frame it starts in `UNDEFINED`, goes to
  `COLOR_ATTACHMENT_OPTIMAL` for one rendering (dynamic rendering, `vkCmdBeginRendering`), cleared to `12141C`, and is
  left in `frame.Target().FinalLayout()`.
- The **heights**: 64 bands (k = 0 at the bottom to 63) at each of 121 columns (c), one `uint32_t` each, column after
  column: index `c * 64 + k`. From `Common::CpuRandom` seeded with `--seed` (58), band after band: band k starts at
  `h = 1 + Below(11)`; at each column after the first, `h = clamp(h + Below(3), 2, 12) - 1` (it moves by -1, 0 or +1 and
  stays within 1 to 11).
- The **vertices**: 65 a column (the lower edge of each band, edge k, and the top, edge 64), column after column:
  vertex `c * 65 + e`, a `vec2` in clip space. Edge e of column c is at x = 16 + 4c and y = 488 - (the heights of bands
  0 to e - 1 of that column) pixels of a 512 x 512 target, that is `(16 + 4c, 488 - total) / 256 - 1` in clip space.
  One pixel a unit of height; at 512 x 512 the tallest column, 404, reaches y = 84.
- The **triangles**: between columns c and c + 1, band k is a quad of two triangles, with `b0 = c * 65 + k`,
  `t0 = b0 + 1`, `b1 = b0 + 65`, `t1 = b1 + 1`: indices `b0, b1, t0` and `b1, t1, t0`. 16-bit indices
  (`VK_INDEX_TYPE_UINT16`: the 7865 vertices fit), 120 x 64 x 6 = 46080 of them, one `vkCmdDrawIndexed`. A triangle
  list, no culling.
- The **colours**: band k's colour mixes four stops, `5A2A82`, `C2357F`, `F28C28`, `FFE8A3`, at k = 0, 21, 42, 63
  (`t = k / 63 * 3`, between stop `min(floor(t), 2)` and the next), every odd band times 0.8. The vertex shader gives a vertex
  the colour of band `min(e, 63)` of its edge e, as a `flat` output: a triangle takes its first vertex's (the provoking
  vertex), which the index order puts on the band's lower edge.

## The scan

- `Source/Shaders/ribbons.comp`: local size 64, one group a column (121 groups), one invocation a band. Set 0, binding
  0: the heights, `readonly` std430 `uint`; binding 1: the vertices, `writeonly` std430 `vec2`.
- The band an invocation stacks is `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID`: Vulkan promises that
  numbering, 0 to 63 in subgroup order, when the subgroups are full, which they are when the group's size is a multiple of
  the subgroup's and the shader is SPIR-V 1.6 (as `RunApps` compiles it, for Vulkan 1.3).
- Inside its subgroup: `subgroupInclusiveAdd(height)` (this band and the ones before it in the subgroup) and
  `subgroupAdd(height)` (the subgroup's total), both outside any `if`. One invocation a subgroup (`subgroupElect()`)
  writes the total into a `shared` array; `barrier()`; each invocation adds the totals of the subgroups before its own.
- A band's lower edge is the sum of the bands under it: the totals of the subgroups before its own, plus its inclusive
  total, less its own height. The invocation of band 63 also writes the top, vertex 64 of its column, with its own
  height in it.
- The C++ side: before anything else, the GPU's subgroup properties (`vkGetPhysicalDeviceProperties2` with
  `VkPhysicalDeviceSubgroupProperties` and `VkPhysicalDeviceVulkan13Properties`): arithmetic in compute shaders, and a
  largest subgroup size of at most 64, else `NotSupported`. The heights in a `HostBuffer` (storage usage); the vertices in
  a `HostBuffer` made holding zeros (usage storage and vertex: a vertex the scan forgets is drawn at the middle of the
  target, where it shows); the indices in a `HostBuffer` (index usage).
- One frame: the scan's dispatch; a barrier from its storage writes to the vertex attribute reads; the target to
  `COLOR_ATTACHMENT_OPTIMAL`; the rendering, cleared; viewport and scissor; the pipeline, the vertex buffer, the index
  buffer; the draw; the end of the rendering; the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | the random seed of the heights | 58 |

The checks run with the defaults. Try another `--seed`: a column taller than 488 runs off the top of the target.

## The checks (`expected.spec`)

Stage 3, the scan's shader: **The running totals come from subgroup operations**, **The subgroups' totals are written
before they are read**.

Stage 5, the picture, at the default size and options:

- The bottom ribbon is band 0, on the baseline
- Band 40 stands on the 40 bands under it
- The top ribbon is band 63, up to the column's total
- Nothing above the column's total
- Each ribbon is one colour

Stage 4 is where a mistake the validation layer sees shows: `RunApps` runs the app with validation and synchronization
validation on, and fails on any error (16-bit indices bound as 32-bit, say). Five mistakes pass every stage on the
course's GPU, measured with validation layer 1.4.357 (Lesson 58's page, Step 7): numbering the bands by
`gl_LocalInvocationIndex`, which agrees with the subgroup numbering here and is not promised to elsewhere; no barrier
between the scan and the draw, which the layer does not report; the rendering's store op `DONT_CARE`, which this GPU
stored all the same; back faces culled (the builder's default), which loses nothing here because every triangle faces
the front; and the scan dispatched one column short, whose wrong triangles fan out on the right half, where no check
looks. Write all five as above, and check them by reading.

## Running it

```
RunApps.bat 58b
```
