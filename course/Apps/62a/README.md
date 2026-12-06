# App 62a: subgroup sparkle

Lesson 62, subgroups as a technique. A night sky in tiles: in each tile the lanes find the brightest star, a subgroup at
a time and then across the subgroups; that star sparkles, the tile glows with it, and the subgroup that held it is
underlined in gold, so you can see your GPU's subgroups. It also uses two older lessons:
[06](../../lessons/06-device-and-features.html) (the device asked, through a pNext chain, what its subgroups can do and
how wide they may be) and [58](../../lessons/58-reductions.html) (each tile's brightest found again by Lesson 58's tree,
as the baseline the subgroups must agree with).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Sparkle>(argc, argv)`.
- `Source/Sparkle.hpp` and `Source/Sparkle.cpp`: the class `Apps::Sparkle`, derived from
  `FRG::Framework::App`: its option, its Setup and its frames.
- `Source/Shaders/sparkle.comp`: the compute shader that paints the sky and the legend.

## What it draws

- The **sky**: an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, usage storage and transfer source, written by
  the compute shader and blitted over the whole target with `VK_FILTER_NEAREST` (at the default size, pixel for pixel).
  Why not write the target: with `--window` it is a swapchain image, `B8G8R8A8_UNORM`, made without storage usage. The
  colours are the numbers stored: no sRGB curve in this app.
- Its top 448 rows: **8 x 7 tiles** of 64 x 64 pixels. A tile is **8 x 8 cells** of 8 x 8 pixels. One workgroup a tile,
  one lane a cell: the shader's local size is 64 x 1 x 1.
- A lane's **place** in its tile, 0 to 63: `gl_SubgroupID` x `gl_SubgroupSize` + `gl_SubgroupInvocationID` (what
  Vulkan promises for full subgroups). Its cell is (place % 8, place / 8) of the tile.
- A cell's **star**: brightness `b = u x (0.2 + 0.8 exp(-a²))`, where `u` is the top 24 bits of
  `Hash(cell.x, cell.y, seed)` over 2^24, and `a = (cell.y + 0.6 cell.x - 44) / 9` puts a band of the galaxy across
  the sky. The hash is the shader's: `h = x * 0x8da6b343 ^ y * 0xd8163841 ^ seed * 0xcb1ab31f`, then
  `h ^= h >> 16; h *= 0x7feb352d; h ^= h >> 15; h *= 0x846ca68b; h ^= h >> 16`, all in 32-bit unsigned arithmetic.
- The **tile's brightest**: each subgroup's `subgroupMax` of `b`; one lane of each subgroup (`subgroupElect`) writes it
  into a shared array of 64 floats at `gl_SubgroupID`; `barrier()`; every lane takes the largest of the first
  `gl_NumSubgroups` entries.
- The **vote**: `subgroupAny(b == tile's brightest)`, taken by every lane: true in the subgroup that holds the star.
- The **baseline**: Lesson 58's tree over the same 64 values, with `max` in place of `+`: a shared array of 64, every
  lane writes its `b` at its place, `barrier()`, then strides 32, 16, 8, 4, 2, 1, the lanes below the stride keeping the
  larger of their entry and the one a stride on, a `barrier()` at the end of every round. The tree agrees when its entry
  0 equals the tile's brightest.
- A cell's **8 x 8 pixels**, in this order, each later rule replacing what was there: the night `(0.02, 0.03, 0.08)`
  plus the glow `(0.10, 0.18, 0.42)` times the tile's brightest squared; in the cell's last row of pixels, gold
  `(0.95, 0.70, 0.20)` if its subgroup voted yes; plus the star, `(0.85, 0.90, 1.00) x b x exp(-d² / 1.5)`, d the
  distance from the cell's middle, (4, 4), to the pixel's, (x + 0.5, y + 0.5); in the sparkle's arms (pixel column 3 or
  4, or pixel row 3 or 4) of the tile's brightest star, `(1.00, 0.88, 0.55)`, and white in its 2 x 2 middle; on the
  tile's edge (its first or last row or column of pixels), black where the tree agrees and red where it does not. Each
  channel at most 1.
- The **legend**, the last 64 rows, painted by an eighth row of 8 groups, one lane a column of pixels: green
  `(0.06, 0.24, 0.10)` when the shader's `gl_SubgroupSize` lies between the two sizes the app read from the device, red
  `(0.45, 0.06, 0.06)` when not; a ruler of 64 slots, 8 pixels each, in rows 468 to 491, the first `gl_SubgroupSize`
  gold and the rest `(0.12, 0.13, 0.18)` (pixel columns 1 to 6 of each slot); and white marks in rows 496 to 501 (pixel
  columns 2 to 5) under slots `fewest - 1` and `most - 1`, counting slots from 0: the 8th slot for a size of 8.

## The app

- **Setup** steps: `device` (a `DeviceFeatureSet` with compute), `subgroups`, `sky`, `set`, `pipeline`.
- `subgroups`: `VkPhysicalDeviceSubgroupProperties` and `VkPhysicalDeviceSubgroupSizeControlProperties` linked
  behind `VkPhysicalDeviceProperties2` with `Devices::LinkExtensionStructs`, filled by
  `vkGetPhysicalDeviceProperties2`. Refused, `NotSupported`: no compute stage in `supportedStages`; operations that do
  not contain basic, vote and arithmetic (`SubgroupOps::FromMask(...).Contains(...)`); a `maxSubgroupSize` above 64 (a
  tile of 64 lanes would not hold whole subgroups). Logged: `subgroups: 8 lanes, between 8 and 8` on this course's GPU.
- `Source/Shaders/sparkle.comp`: set 0, binding 0, the sky (`rgba8`, `writeonly image2D`); push constants, 12 bytes:
  `uint fewest` (minSubgroupSize), `uint most` (maxSubgroupSize), `uint seed`. Extensions
  `GL_KHR_shader_subgroup_arithmetic` and `GL_KHR_shader_subgroup_vote`, required.
- One frame: the sky from `UNDEFINED` to `GENERAL`; the pipeline, the set and the push constants; `vkCmdDispatch(8, 8, 1)`;
  the sky to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its
  final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed S` | which sky: the stars' brightness is a hash of the cell and this | 62 |

Try `--seed 7`. The checks run with the default.

## The checks (`expected.spec`)

Stage 3, the shader:

- Each subgroup finds its brightest in one operation
- One lane of each subgroup writes its subgroup's brightest
- The subgroups vote
- Shared memory is read after a barrier

Stage 5, the picture:

- The brightest star of a tile sparkles
- Only the brightest star of a tile sparkles
- The tile glows with its brightest star
- The subgroup that holds the brightest star is underlined
- The tree agrees with the subgroups, along the top
- The tree agrees with the subgroups, down the left
- The shader's subgroups are a size the device said it may use

Every check reads something that is the same whatever the size of your GPU's subgroups (the underline: from 2 lanes
up). Stage 4 is where the device's answers show: a GPU refused in `subgroups` stops the run there. Three mistakes no
check sees on this course's GPU, whose subgroups are 8 lanes and hold places in order: the place taken from
`gl_LocalInvocationIndex`, the number of subgroups written in as 8, and the tree's barrier inside its if. Lesson 62's
page says what each does elsewhere; write them right, and check them by reading.

## Running it

```
RunApps.bat 62a
```
