# App 62b: a heat map of occupancy

Lesson 62, subgroups as a technique. A field of 512 x 448 cells, each full or empty, in 8 x 7 tiles: a compute shader
counts each tile's full cells, each subgroup adding up its own in one operation and one of its lanes adding that sum to
the tile's count, one atomic a subgroup rather than one a cell. The counts are drawn as a heat map of diamonds, with a
bar of the ramp below. It also uses two older lessons: [45](../../lessons/45-multisampling-and-resolve.html) (4 samples
a pixel, resolved, so that the diamonds' slanted edges are smooth) and [46](../../lessons/46-gamma-and-colour.html) (a
ramp mixed in light and stored with the sRGB curve, by an `_SRGB` image).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Heatmap>(argc, argv)`.
- `Source/Heatmap.hpp` and `Source/Heatmap.cpp`: the class `Apps::Heatmap`, derived from
  `FRG::Framework::App`: its option, its Setup and its frames.
- `Source/Shaders/occupancy.comp`: the counting shader; `Source/Shaders/heat.vert` and `Source/Shaders/heat.frag`:
  the diamonds' and the bar's.

## What it counts

- **Cell** (x, y), 0 to 511 and 0 to 447, is full when the low 16 bits of `Hash(x, y, seed)` are below its
  `Chance(x, y)`, out of 65536. The hash is App 62a's: `h = x * 0x8da6b343 ^ y * 0xd8163841 ^ seed * 0xcb1ab31f`, then
  `h ^= h >> 16; h *= 0x7feb352d; h ^= h >> 15; h *= 0x846ca68b; h ^= h >> 16`, 32-bit unsigned.
- `Chance` is whole numbers only: 2048, plus, for each of three warm spots (x, y, radius) = (120, 140, 150),
  (390, 110, 110), (300, 340, 170) whose circle holds the cell, `(r² - d²) x 256 / r²` (integer division, d² the
  squared distance) times 240; at most 65535.
- **Tile** i = (y / 64) x 8 + x / 64: 56 tiles of 64 x 64 = 4096 cells. Its **count** is how many are full.
- `Source/Shaders/occupancy.comp`: local size 8 x 8, one lane a cell. Set 0, binding 0: a std430 buffer of 56 `uint`,
  the counts. Push constants: `uint seed`. Each lane: `full` (1 or 0); `subgroupAdd(full)`; in `if (subgroupElect())`,
  `atomicAdd` of that sum to its tile's count. A group of 8 x 8 never spans two tiles (64 is a multiple of 8), so each
  subgroup's cells are all in one tile. Extension `GL_KHR_shader_subgroup_arithmetic`, required.
- Every frame: `vkCmdFillBuffer` sets the counts to 0; a barrier from that clear's write to the compute shader's storage
  reads and writes; `vkCmdDispatch(64, 56, 1)`; a barrier from the compute shader's storage writes to the vertex shader's
  storage reads. RunApps runs 2 frames (the spec's `args` line): the second frame's counts must not include the first's.

## What it draws

- Two images of the app's own, the target's size, in the target's format as `_SRGB` (`R8G8B8A8_UNORM` becomes
  `R8G8B8A8_SRGB`, `B8G8R8A8_UNORM` becomes `B8G8R8A8_SRGB`; any other format is refused, `NotSupported`): one of 4
  samples a pixel (colour attachment and transient usage), drawn into; one of 1 sample (colour attachment and transfer
  source), resolved into. The count of samples comes from `Rasterizer::ChooseSampleCount` of that format, 4 wanted; a
  GPU that cannot give 4 is refused.
- One rendering (`vkCmdBeginRendering`), its colour attachment from `Rasterizer::MakeResolvingColorAttachment`: cleared to
  the background `0E1018` (decoded to light, each channel with `SrgbToLinear`), resolved by averaging when it ends.
- The graphics pipeline: `Shaders/heat.vert` and `Shaders/heat.frag`, 4 samples, no culling, the counts' set,
  push constants for the fragment stage: the ramp's five stops as light, `vec4 stops[5]` (80 bytes).
- `vkCmdDraw(6, 57, 0, 0)`: instance i below 56 is tile i's **diamond**, centred at
  ((i % 8) x 64 + 32, (i / 8) x 64 + 32), its corners 28 pixels above, right, below and left of the centre (two
  triangles), at `t = count / 4096`; instance 56 is the **bar**, from x = 32.5 to 480.5 and y = 464 to 496, `t` from 0
  at its left edge to 1 at its right. Positions in pixels of the 512 x 512 layout become clip space as
  `p / 256 - 1`.
- The **ramp**: stops at t = 0, 1/4, 1/2, 3/4, 1, written as sRGB bytes `1B1A3A`, `5E2A7E`, `C23B5B`, `F2903E`,
  `F9E88B`, decoded on the CPU; the fragment shader mixes the two stops around t (clamped to 0 to 1) in light, and the
  `_SRGB` image encodes what it is given.
- Then the resolved image to `TRANSFER_SRC_OPTIMAL`, the target to `TRANSFER_DST_OPTIMAL`, `vkCmdCopyImage` of the
  whole of it (the bytes as they are: the twin formats lay them out alike), the target to its final layout, one
  `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed S` | which field: whether a cell is full is a hash of the cell and this | 62 |

Try `--seed 7`. The checks run with the default.

## The checks (`expected.spec`)

Stage 3, the counting shader:

- Each subgroup adds up its full cells in one operation
- One lane of each subgroup adds its subgroup's count
- The counts are added to atomically

Stage 5, the picture of frame 2:

- A quiet tile has its count
- The fullest tile has its count
- The diamonds' edges are smoothed by 4 samples
- The background is cleared as the colour it is written as
- The bar shows the ramp's second stop at a quarter
- The middle of the bar is the third stop
- Between two stops the ramp is mixed in light

Every count is the same whatever the size of your GPU's subgroups. The edge's check accepts both ways a GPU may resolve an
`_SRGB` image: averaging its samples as light (this course's GPU) or as the stored numbers (which Vulkan also allows).
It assumes the standard sample locations (`standardSampleLocations` true, as on this course's GPU): with other
locations, pixel (46, 18) may have 1 or 3 of its 4 samples inside the diamond, and that check may fail. Stage 4 is where a pipeline and an image of
different sample counts show.

## Running it

```
RunApps.bat 62b
```
