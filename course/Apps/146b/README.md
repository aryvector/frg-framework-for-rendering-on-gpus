# App 146b: a reservoir debug view

Lesson 146, ReSTIR for direct light, seen from the inside. A grey floor with three low white blocks under 64 little
lamps hung in a grid of 8 by 8, 40 of them lit at a time, seen from straight above, twice side by side, 512 by 256.
Each lamp is a coloured point that lights nothing further than 0.8 away; one in seven is two and a half times as
bright as the rest. Every pixel of the left half keeps **one lamp in a reservoir**: 32 candidates drawn uniformly from
the lit lamps, each weighed by its unshadowed light here over its chance
([Lesson 145](../../lessons/145-reservoir-storage.html)'s reservoir, in GLSL). The reservoir is **stored**, 16 bytes a
pixel, in a buffer.

- The **left half** is the floor lit through those reservoirs: one shadow ray a pixel, to the lamp kept, its light
  weighed by `W`. The lit lamps are drawn as dots of their colour.
- The **right half** is a **debug view of the same buffer**: a heat-map, black through red and yellow to white, of
  each reservoir's `weightSum / count`, the reservoir's own estimate of all the light that could reach its point (in
  the target's units; white is 4 or more). A reservoir that kept nothing, where no lit lamp reaches, is dark blue.
- Along the bottom of the right half, **seven tiles**: the app reads the buffer back after each frame and **checks
  every reservoir by hand** (the five rules Lesson 149 will later write into the engine), and also tries its checks on
  six reservoirs made to be wrong. Green: as it should be; red: not; grey: not checked yet.

The lamps live in a **table of slots** that the shader reads by index, handed out and taken back by
[Lesson 41](../../lessons/41-bindless-indexing.html)'s `BindlessIndexAllocator`. Every frame one row of lamps goes out
and another lights up. A reservoir keeps a lamp's **slot**: the check of a reservoir asks whether that slot holds a
lamp lit in the frame the reservoir was made.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::ReservoirDebug>(argc, argv)`.
- `Source/ReservoirDebug.hpp` and `Source/ReservoirDebug.cpp`: the class `Apps::ReservoirDebug`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the scene, the buffers, the pipeline), its lamps, its
  checks of the reservoirs and its frame.
- `Source/Shaders/reservoirs.comp`: both passes, both halves.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the buffers and the pipeline

- The device: as App 146a's, compute with the acceleration structure, deferred host operations and ray query
  extensions, and the features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The scene**: two bottom levels, `Common::MakePlane(8, 1)` (the floor, x and z from -4 to 4 at y = 0) and
  `Common::MakeCube(1)`; four instances: the floor as it is, custom index 0, and the cube scaled by (0.3, 0.2, 0.3)
  and moved to (0, 0.1, 0), (-1, 0.1, 1) and (1, 0.1, -0.5), custom indices 1, 2 and 3: blocks 0.2 high. The lamps
  are not in the scene.
- The width must be twice the height, else Setup ends with `InvalidArgument`; so must `--candidates 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source, blitted onto the target.
- **The table**: a host buffer of 48 `ReservoirDebug::Lamp`s, usage storage buffer. 48 slots: 40 lamps lit, plus the
  8 changed a frame times the 1 frame in flight, as Lesson 41, Step 5 sizes a table.
- **The list**: a host buffer of one `ReservoirDebug::LightList`, usage storage buffer.
- **The reservoirs**: a host buffer of one `FRG::PathTracing::GpuReservoir` (Lesson 145) for each pixel of the left
  half, row by row, all zero at first, usage storage buffer. Logged: `a lamp table of 48 slots; 65536 reservoirs of
  16 bytes`.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 an acceleration structure (the
  scene), 2 a storage buffer (the table), 3 a storage buffer (the list), 4 a storage buffer (the reservoirs). One set.
- The groups: `DispatchFor` the target's size in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `X x Y groups of 8 x 8, twice a frame; M candidates a reservoir`.
- One compute pipeline from `Shaders/reservoirs.comp` with that layout and 24 bytes of push constants
  (`ReservoirDebug::Push`): `uint32_t frame, seed, count, candidates, pass, tiles`.

```cpp
struct Lamp final        // 32 bytes, as the shader reads it
{
    float position[3];
    float range;         // it lights nothing further away than this
    float intensity[3];  // the light it sends in every direction
    float brightness;    // the luminance of its intensity, 0.2126 r + 0.7152 g + 0.0722 b
};
struct LightList final   // 256 bytes
{
    uint32_t slot[64];   // the first count entries: each lit lamp's slot in the table
};
```

## The lamps

Fixture f, from 0 to 63, is column `c = f mod 8` and row `r = f / 8`:

- its position `(-1.75 + 0.5 c, 0.4 + 0.05 ((3 r + 5 c) mod 4), -1.75 + 0.5 r)`, its range 0.8;
- its intensity, one of four colours, number `(r + 3 c) mod 4` of `(1, 0.85, 0.6)`, `(1, 0.55, 0.2)`,
  `(1, 0.4, 0.55)`, `(0.35, 0.8, 1)`, times 0.75 when `f mod 7` is 3 and 0.3 otherwise; its brightness the luminance of
  its intensity.

**The frames.** The allocator is `BindlessIndexAllocator(48, 1)`: the framework waits for every frame before the next
(Lesson 37), so it has 1 frame in flight. Frame 0 lights rows 0 to 4. Every later frame k first puts out row
`(k - 1) mod 8`, then lights row `(k + 4) mod 8`, so after frame k rows k to k + 4 are lit, counted round the eight.
Lighting a lamp: `Acquire` a slot (none: the frame ends with `OutOfMemory`, `the lamp table is full: no slot for lamp
F`), write the lamp into the table at that slot, keep the slot beside the fixture. Putting one out: `Release` its slot
(refused: `InvalidArgument`) and forget it. Then the list: every lit fixture's slot, in order 0 to 63. Write the list,
flush the table and the list, log `frame K: 40 lamps lit, P slots waiting`.

## The checks of the reservoirs, by hand

`ReservoirDebug::Problems(r, lit, cap)` gives a reservoir's problems, a bit each:

| Bit | Name | When |
|---|---|---|
| 1 | `kNotFinite` | `W` or `weightSum` is NaN or infinite (`std::isfinite`) |
| 2 | `kNegative` | `W` or `weightSum` is below 0 |
| 4 | `kLampNotLit` | `W > 0`, and its `sample` is not a slot of the table or the slot holds no lit lamp |
| 8 | `kCountOverCap` | `count` is above `cap`, the candidates a reservoir weighs |
| 16 | `kWeightWithoutCount` | `W > 0` with `count` 0 |

A reservoir that kept nothing (everything 0 but its count) is healthy, whatever its `sample`.

**Every frame from frame 1 on, before its lamps change**, `CheckReservoirs` (frame 0 has no lamp lit yet and no
reservoir: it checks nothing, and every tile stays grey): which slots hold a lit lamp now (the lamps the last
frame's reservoirs chose from); then six reservoirs made on purpose, each checked, tile 1 to 6 green when its problems
are exactly the ones listed (red otherwise):

| Tile | The reservoir (sample, weightSum, count, W) | Its problems must be |
|---|---|---|
| 1 | (the first lit slot, NaN, 1, NaN) | `kNotFinite` only |
| 2 | (the first lit slot, 1, 1, -0.5) | `kNegative` only |
| 3 | (the first slot with no lit lamp, 1, 1, 1) | `kLampNotLit` only |
| 4 | (the first lit slot, 1, candidates + 1, 1) | `kCountOverCap` only |
| 5 | (the first lit slot, 1, 0, 1) | `kWeightWithoutCount` only |
| 6 | (the first slot with no lit lamp, 0, candidates, 0) | none |

Tile 0: the last frame's reservoirs, read back (`Invalidate`, then the buffer's mapped memory), each
checked; green when none has a problem, red otherwise. Logged: `frame K's 65536 reservoirs checked: B with a problem`,
and when B is not 0, `the first, reservoir I, problems P`. Each tile is two bits of `tiles`, tile i at bits 2i and
2i + 1: 0 grey (not checked yet), 1 green, 2 red.

**The frame**, after the checks and the lamps: the picture from `UNDEFINED` to `GENERAL`; bind; push `pass` 0 and
dispatch; a barrier from the compute shader's storage writes to its storage reads and writes; push `pass` 1 and
dispatch; a host read barrier from the compute shader's storage writes (the CPU reads the reservoirs next frame); the
picture to `TRANSFER_SRC_OPTIMAL`, the blit, the target to its final layout; submit; then `EndFrame` once.

## The shader

`Source/Shaders/reservoirs.comp` starts with these lines and constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

// One lamp: a point that lights nothing further than its range.
struct Lamp
{
    vec3  position;
    float range;
    vec3  intensity;    // the light it sends in every direction
    float brightness;   // the luminance of its intensity
};
layout(set = 0, binding = 2, std430) readonly buffer Table { Lamp lamp[]; } table;

// The lamps lit this frame: the first push.count entries, each a slot of the table.
layout(set = 0, binding = 3, std430) readonly buffer List { uint slot[64]; } list;

// Lesson 145's GpuReservoir, 16 bytes: one for each pixel of the left half, row by row.
struct StoredReservoir
{
    uint  light;                // the slot of the lamp kept (the engine's sample)
    float weightSum;
    uint  count;
    float contributionWeight;   // W
};
layout(set = 0, binding = 4, std430) buffer Reservoirs { StoredReservoir reservoir[]; } reservoirs;

layout(push_constant) uniform Push
{
    uint frame;        // this frame's index, for its random numbers
    uint seed;         // mixed into every pixel's random numbers
    uint count;        // lamps in the list
    uint candidates;   // lamps a reservoir weighs
    uint pass;         // 0: the reservoirs and the left half; 1: the heat-map and the tiles
    uint tiles;        // two bits a tile: 0 not checked yet, 1 passed, 2 failed
} push;

const float kPi = 3.14159265358979;

// Each half sees x and z from -2 to 2, from straight above.
const float kHalfView    = 2.0;
const vec3  kFloorAlbedo = vec3(0.6), kBlockAlbedo = vec3(0.8);
const float kMarker      = 0.04;                    // a lit lamp is drawn as a dot of this radius, seen from above
const vec3  kEmpty       = vec3(0.1, 0.15, 0.5);    // the heat-map's colour for a reservoir that kept nothing
const float kHeatScale   = 4.0;                     // the target's sum the heat-map shows as white
```

- One invocation for each pixel; one outside the image returns, and so does one not in this pass's half: pass 0 draws
  the left half, pass 1 the right. `index` is the pixel's row times the half's width plus its column in its half.
- **Pass 1**: a pixel of the tiles (row from `height - 30` to `height - 4`; tile `(x - 8) / 34` of 7, its first 26
  columns of 34, from column 8) is its tile's colour: `(0.1, 0.8, 0.1)` green, `(0.9, 0.1, 0.1)` red, `(0.5)` grey.
  Any other pixel reads reservoir `index`: `W > 0` gives `Heat(weightSum / count / kHeatScale)`, where
  `Heat(v) = clamp((3v, 3v - 1, 3v - 2), 0, 1)`; otherwise `kEmpty`.
- **Pass 0**: `at = ((x, y) in its half + 0.5) / (halfWidth, height) x 2 - 1`, times `kHalfView`; a ray from
  (at.x, 5, at.y) straight down, tMax 10: the floor (custom index 0) has `kFloorAlbedo`, a block `kBlockAlbedo`; the
  normal is +y either way. Shadow rays start at `OffsetRayOrigin(p, +y)`, Lesson 129's.
- **The random numbers**: `PixelRng(x, y, width, push.frame + 65536 x push.seed)`, Lesson 139's.
- **A lamp's light** at the point, unshadowed: `albedo / pi x intensity x cos(theta) / d^2 x falloff(d)`, with
  `cos(theta) = d.y / |d|` (0 or below: none) and `falloff(d) = clamp(1 - (|d| / range)^4, 0, 1)^2`. **Its target**:
  `brightness x max(cos(theta), 0) / d^2 x falloff(d)`.
- **The reservoir**: empty; `candidates` times (none when the list is empty), the entry
  `min(floor(u x count), count - 1)` of the list, its slot offered with the weight `target x count` and the next number
  (Lesson 145's `UpdateReservoir`); then `FinalizeReservoir`. Stored at `index` as (the slot kept, `weightSum`,
  `count`, `W`).
- **The pixel**: if `W > 0` and a shadow ray from the start to the kept lamp, tMax `|d| x (1 - 1e-4)`, meets nothing,
  the kept lamp's light times `W`; else black. A lit lamp whose x and z are within `kMarker` of `at` draws the pixel as
  its intensity over its largest channel. Each channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--candidates N` | lamps a reservoir weighs | 32 |
| `--seed N` | mixed into every pixel's random numbers | 146 |

The checks run at 512 x 256 for 4 frames (`--width 512 --height 256 --frames 4`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, the shader:

- Every ray query is run to its end

Stage 5, the picture:

- A reservoir that kept nothing is drawn as nothing
- The heat-map is hottest round a bright lamp
- Between the lamps the heat-map is cooler
- The floor is lit through W
- The lamps put out are out
- The lamps lit in fresh slots shine
- Tile 0: Every reservoir of the last frame passes the checks
- Tile 1: The checks find a NaN
- Tile 2: The checks find a negative weight
- Tile 3: The checks find a lamp that is not lit
- Tile 4: The checks find a count over the cap
- Tile 5: The checks find a weight with no candidates
- Tile 6: An empty reservoir passes the checks

## Running it

```
RunApps.bat 146b
```
