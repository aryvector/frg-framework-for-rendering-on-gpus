# App 148b: sixteen neighbours

Lesson 148, temporal and spatial reuse: this app is the **spatial** half. A grey floor and three low blocks under **64
coloured lamps**, seen from straight above. Every pixel first makes a reservoir of its own from 8 fresh candidate
lamps ([Lesson 145](../../lessons/145-reservoir-storage.html)) and stores it; then, after a barrier, it **combines**
its own with the reservoirs of **16 neighbours** within 16 pixels, each neighbour's lamp weighed by its target at this
pixel, and spends one shadow ray on the lamp the combined reservoir kept. A neighbour on another surface, a block's top
for the floor or the floor for a top, is left out. The neighbours are chosen two ways: by random numbers, Lesson 139's
PCG, and by a scrambled **Sobol set** ([Lesson 144](../../lessons/144-low-discrepancy-sequences.html)), each pixel's
own. A poster shows where the neighbours fall, and the share of them taken, counted a **subgroup** at a time, one sum
and one atomic a subgroup, as [Lesson 62](../../lessons/62-subgroups-as-a-technique.html) counted. 1024 by 256, four
square panels:

| First: **no reuse** | Second: **16 random neighbours** | Third: **16 Sobol neighbours** | Fourth: **the poster** |
|---|---|---|---|
| each pixel's own reservoir, one shadow ray | its own and its neighbours', one shadow ray | the same, the neighbours from the Sobol set | where the neighbours fall; the share taken |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Neighbours>(argc, argv)`.
- `Source/Neighbours.hpp` and `Source/Neighbours.cpp`: the class `Apps::Neighbours`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, its subgroups, the scene, the buffers, the pipeline) and
  its frame.
- `Source/Shaders/neighbours.comp`: three passes, chosen by a push constant.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the buffers, the pipeline and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`. Then its subgroups, asked through
  `VkPhysicalDeviceProperties2` with a `VkPhysicalDeviceSubgroupProperties` chained on (Lesson 62): a device whose
  subgroup operations do not reach the compute stage, or lack basic and arithmetic, ends Setup with `NotSupported`.
  Logged: `subgroups: N lanes`.
- **The scene**: two bottom levels, `Common::MakePlane(4, 1)` (the floor, x and z from -2 to 2 at y = 0) and
  `Common::MakeCube(1)`; four instances: the floor, custom index 0, and the cube scaled and moved to each of the three
  blocks below, custom indices 1 to 3, each 0.5 high, standing on the floor.

| Custom index | Centre x, z | Width (x) | Depth (z) |
|---|---|---|---|
| 1 | (-0.9, -0.7) | 0.9 | 0.6 |
| 2 | (0.8, 0.2) | 0.6 | 1.0 |
| 3 | (-0.3, 1.0) | 1.0 | 0.5 |

- The width must be four times the height, else Setup ends with `InvalidArgument`; so must `--candidates 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source, blitted onto the target.
- **The lamps**: a host buffer of 64 `Neighbours::Lamp`s, usage storage buffer, the same 32-byte form as App A's
  lights.
- **The reservoirs**: one `PathTracing::GpuReservoir` (16 bytes) a pixel of the view, the target's height by its
  height; **the heights**: one `float` a pixel; **the counts**: two `uint32_t`s, usage storage buffer and transfer
  destination. All device-local. Logged: `64 lamps; 65536 reservoirs of 16 bytes`.
- One set layout for the compute stage: binding 0 the picture (storage image, `GENERAL`), 1 the scene, 2 the lamps, 3
  the reservoirs, 4 the heights, 5 the counts (storage buffers). One set.
- The groups: `Pipelines::DispatchFor` of the view in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `32 x 32 groups of 8 x 8, three passes; 8 fresh candidates a pixel; 16 neighbours`.
- One compute pipeline from `Shaders/neighbours.comp` with that layout and 16 bytes of push constants
  (`Neighbours::Push`: `uint32_t pass, frame, seed, candidates`).
- **The frame**: a memory barrier from the compute shader's storage writes to the transfer stage's writes and the
  compute shader's storage reads and writes (last frame read what this frame writes again); `vkCmdFillBuffer` of the
  counts with 0; a barrier from the transfer writes to the compute shader's storage reads and writes; the picture from
  `UNDEFINED` to `GENERAL`; then three dispatches, pass 0, 1 and 2, each with its push constants, and before pass 1
  and before pass 2 a memory barrier from the compute shader's storage writes to its storage reads and writes; the
  picture to `TRANSFER_SRC_OPTIMAL`, the blit, the target to its final layout, one `Submit`.

## The lamps

Lamp i, from 0 to 63: `x = -1.75 + 0.5 (i % 8) + 0.3 (fract(0.618034 i) - 0.5)`,
`z = -1.75 + 0.5 floor(i / 8) + 0.3 (fract(0.7548777 i) - 0.5)`, its height `0.15 + 0.5 fract(0.5698403 i)`, plus 0.6
when it stands over a block (`|x - centre x| < width / 2 + 0.05` and the same in z); its hue `h = fract(0.381966 i)`,
its colour `clamp((|6h - 3| - 1, 2 - |6h - 2|, 2 - |6h - 4|), 0, 1)`, its intensity `0.15` times its colour, and its
brightness the mean of its intensity's red, green and blue. Most lamps hang lower than a block's top, 0.5: they light
the floor, and never a top.

## The shader

`Source/Shaders/neighbours.comp` starts with these lines:

```glsl
#version 460
#extension GL_EXT_ray_query : require
#extension GL_KHR_shader_subgroup_basic : require
#extension GL_KHR_shader_subgroup_arithmetic : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct Lamp
{
    vec3  position;
    float brightness;   // the mean of its intensity's red, green and blue
    vec3  intensity;    // the light it sends in every direction
    float padding;
};
layout(set = 0, binding = 2, std430) readonly buffer Lamps { Lamp lamp[]; } lamps;

// Lesson 145's GpuReservoir, 16 bytes: the kept lamp, the sum of the weights, the count M, and W.
struct StoredReservoir
{
    uint  light;
    float weightSum;
    uint  count;
    float W;
};
layout(set = 0, binding = 3, std430) buffer Reservoirs { StoredReservoir r[]; } reservoirs;
layout(set = 0, binding = 4, std430) buffer Heights { float h[]; } heights;
layout(set = 0, binding = 5, std430) buffer Counts { uint n[2]; } counts;   // neighbours taken: random, Sobol

layout(push_constant) uniform Push
{
    uint pass;         // 0 the fresh reservoirs, 1 the reuse and its counts, 2 the poster
    uint frame;        // this frame's index, for its random numbers
    uint seed;         // mixed into every pixel's random numbers
    uint candidates;   // fresh candidates a pixel
} push;
```

One invocation for each pixel of the view, `size` the picture's height; one outside the view returns. The pixel's
point is straight below it: `xz = ((pixel + 0.5) / size x 2 - 1) x 2`, at the height of what it sees. Every surface
faces up (+y); the albedo is 0.6. A lamp's contribution, its target and its shadow ray are App A's (Lesson 140's next
event, for a point), with the normal +y; the shadow ray starts at `OffsetRayOrigin(p, (0, 1, 0))`.

**Pass 0, the fresh reservoirs.** A ray straight down from height 10 finds the height (0 if it meets nothing). The
stream `PixelRng(x, y, size, 2 frame + 65536 seed)`; `candidates` times, a lamp `min(floor(u x 64), 63)` offered with
the weight `target x 64` and the next u; `FinalizeReservoir`. Stored at the pixel's index: the reservoir and the
height.

**Pass 1, the reuse.** The pixel's own reservoir and height, read back. The stream
`PixelRng(x, y, size, 2 frame + 1 + 65536 seed)`, which draws, in order:

1. the 16 random neighbours' offsets, each two numbers `(u1, u2)`;
2. the u for the own reservoir combined into the random panel's reservoir, then the u for the own reservoir into the
   Sobol panel's;
3. one u for each random neighbour, in order, then one for each Sobol neighbour, drawn whether or not it is taken.

A point `(u1, u2)` of the unit square becomes the offset `floor((u1, u2) x 32) - 16`, -16 to 15 pixels each way. The
**Sobol** neighbours of a pixel are the first 16 points of Lesson 144's set, `SobolDimension0(k)` and
`SobolDimension1(k)`, each scrambled by `OwenScramble` with the pixel's own seeds, `seedX = PcgHash(the stream's
start)` and `seedY = PcgHash(seedX)`, each made a float by `ToUnitFloat` (the top 24 bits times 2^-24).

A neighbour q is **taken** when it is inside the view, it is not the pixel itself, and its height is within 0.05 of
the pixel's. Each reservoir, random and Sobol: an empty one; the own reservoir combined in first (Lesson 145's
`CombineReservoirs`, with its target here), then every neighbour taken, its lamp weighed by its target **at this
pixel's point**; then `FinalizeReservoir`. The panels: first, the own reservoir alone (its target worked out again);
second, the random neighbours' reservoir; third, the Sobol neighbours'; each the kept lamp's contribution times W,
one shadow ray, clamped to 0 to 1.

**The counts.** Each invocation counts the neighbours it took, random and Sobol; `subgroupAdd` sums each count over
the subgroup, and one invocation of the subgroup, `subgroupElect`, adds the two sums to `counts.n[0]` and
`counts.n[1]` with `atomicAdd`.

**Pass 2, the poster**, the fourth panel, one invocation a pixel of it, `at` from (0, 0) to (255, 255); background
`(0.08, 0.08, 0.1)`:

- Top left (`at` below 128 both ways): the random neighbours of the pixel `(size / 2, size / 2)`, drawn as pass 1
  drew them. Each neighbour's offset + 16 is a slot of 4 x 4 pixels; the cell is 32 x 32 slots, cut into 4 x 4
  squares of 8 x 8 slots, each square coloured by how many of the 16 neighbours fell in it: none `(0.3, 0.06, 0.06)`,
  one `(0.15, 0.45, 0.2)`, two or more `(0.85, 0.45, 0.1)`; and a white dot, the inner 2 x 2 pixels of the slot, at
  each neighbour.
- Top right (x from 128): the same for the same pixel's Sobol neighbours.
- Bottom left (y from 128, x below 128): the Sobol neighbours of 16 pixels, `(32 + 64 i, 32 + 64 j)` for i and j
  from 0 to 3, all as white dots in one cell, on the background.
- Bottom right: two bars, the share of the 16 x size x size neighbours offered that were taken, random (rows 160 to
  183, `(0.95, 0.6, 0.2)`) and Sobol (rows 200 to 223, `(0.3, 0.7, 0.95)`), from x = 136, 112 pixels for a share of
  1; the rest of each bar's 112 pixels `(0.2, 0.2, 0.2)`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--candidates N` | fresh candidate lamps a pixel | 8 |
| `--seed N` | mixed into every pixel's random numbers | 148 |

The checks run 2 frames at 1024 x 256 (the spec's `args` line) and read the second: the counts must start from 0 in
every frame.

## The checks (`expected.spec`)

Stage 5, the picture:

- Sixteen neighbours leave less grain
- A neighbour's lamp is weighed by its target here
- The floor beside a block is not darkened
- Sobol neighbours fill every square once
- Each pixel scrambles its own points
- Each subgroup's count is added once
- Neighbours on another surface are not taken

Some mistakes pass every check, and are wrong all the same: Lesson 148, Step 6 has the runs.

## Running it

```
RunApps.bat 148b
```
