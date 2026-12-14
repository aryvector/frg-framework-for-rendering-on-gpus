# App 76b: a stained-glass floor, streamed level by level

Lesson 76, residency and streaming. A floor of stained glass going away to the horizon, under a sky. Its texture,
1024 x 1024 with 11 levels, arrives one level a frame, the smallest first, each level getting memory of its own as it
arrives: until the fine levels come, the near floor is drawn blurred from the finest level there is, never black. A bar
of 11 cells in the sky shows which levels have memory. It also uses two older lessons:
[29](../../lessons/29-mipmaps-and-lod-selection.html) (each level the mean of four texels of the one before, made on
the CPU; and the level each pixel wants, worked out in the shader from both derivatives) and
[49](../../lessons/49-formats-and-their-rules.html) (`R5G6B5_UNORM_PACK16`: two bytes a texel, red in the top 5 bits,
each texel encoded with `Formats::EncodeTexel`).

## Your files

In `Apps/76b/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Glass>(argc, argv);`);
`Glass.hpp` and `Glass.cpp`, the class `Apps::Glass`, derived from `FRG::Framework::App`; and in `Shaders/`,
`floor.vert` and `floor.frag`. RunApps builds every `.cpp` in `Source/`; stage 3 looks for the fragment shader by this
path.

## The texture

- An image of the app's own, made with `vkCreateImage`: 2D, 1024 x 1024, `R5G6B5_UNORM_PACK16`, 11 levels (1024 down
  to 1), usage sampled and transfer destination, flags `SPARSE_BINDING` and `SPARSE_RESIDENCY`. Its tiles and its mip
  tail: `GpuMemory::QuerySparseLayout` (Lesson 73). On the RX 9070 XT this lesson runs on, a tile of this format is
  256 x 128 texels, a page 64 KiB, 42 tiles in all, and levels 3 to 10 are the mip tail, 64 KiB: the reference app's
  log, in Lesson 76's `renders/trace.out`. Its view: all 11 levels.
- The levels, made in Setup on the CPU: level 0 is `PaintGlass(seed)`, given below; level k's texel (x, y) is the mean,
  channel by channel, of level k - 1's texels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1), (2x + 1, 2y + 1), in `float`. Each
  texel of each level is encoded with `Formats::EncodeTexel(VK_FORMAT_R5G6B5_UNORM_PACK16, {r, g, b, 1})`: two bytes.
  Log `the glass: 11 levels from 1024 x 1024, 2730 KiB as R5G6B5` (the reference's line, in Lesson 76's
  `renders/trace.out`).

## The levels arrive

- The levels due by frame f are the last `min(11, (f + 1) x levels_per_frame)`: with the default, level 10 is due at
  frame 0 and level 0 at frame 10; a level in the mip tail arrives with the whole tail (on the RX 9070 XT levels 3 to
  10 at frame 0, then level 2 at frame 8, 1 at 9, 0 at 10). Each frame, before the draw, while the finest level with
  memory is coarser than the finest level due, the next finer level arrives:
  - a level outside the mip tail: one memory object of one page a tile (`TilesInLevel` of it), of the lowest memory
    type the layout allows; tile (x, y) bound to page `y x tiles across + x` with `MakeTileBind`; the binds through
    `ValidateTileBindings` (each problem a failure), then `BindSparse`; log
    `level L: W x H tiles, K KiB; levels L to 10 resident`;
  - a level in the mip tail (`IsInMipTail`): the whole tail at once, one memory object of `mipTailBytes`, bound with
    `MakeMipTailBind` at offset 0; log `the mip tail: levels T to 10, K KiB`. On the RX 9070 XT the tail is levels 3 to
    10 and arrives at frame 0 (Lesson 76's `renders/trace.out`).
  - then its texels (or the tail's levels'): their bytes one level after another in one staging buffer
    (`Resources::HostBuffer`, transfer source), kept until the next frame; one copy a level
    (`Resources::MakeBufferImageCopy`, the level's bytes' offset); the texture from the layout it is in to
    `TRANSFER_DST_OPTIMAL`, the copies, then `SHADER_READ_ONLY_OPTIMAL`.
- `firstResident`, the finest level with memory, starts at 11 (none) and follows the arrivals.
- Before the draw the texture must be in `SHADER_READ_ONLY_OPTIMAL`: if nothing has moved it there yet, move it from
  `UNDEFINED`.

## The draw

- One triangle over the whole target, as App 76a's: corners (-1, -1), (-1, 3), (3, -1), uv = corner x 0.5 + 0.5. Not
  loaded, stored.
- `Source/Shaders/floor.frag`: set 0, binding 0, the texture, a `sampler2D` (linear filtering, linear between levels,
  repeating); a push block of `float firstResident`, `float levels` (8 bytes, the fragment stage).
  - The floor: p = uv x 2 - 1; below = p.y + 0.6; depth = 1 / max(below, 0.02); the floor's coordinate is
    (p.x x depth, depth) x 0.4. Every pixel computes it, the sky's too.
  - The level wanted: texel = the coordinate x `textureSize` of level 0; rho = the larger of the lengths of
    `dFdx(texel)` and `dFdy(texel)`; wanted = log2(rho). The glass: `textureLod` at `max(wanted, firstResident)`.
  - Fog from a depth of 3: far = max(depth - 3, 0); fog = 1 - exp(-0.004 x far x far); the floor is the glass mixed
    towards the horizon colour by fog.
  - The sky, where p.y is -0.6 or less (above the horizon): from the horizon colour (0.86, 0.80, 0.70) to the
    zenith's (0.22, 0.32, 0.52), mixed by clamp(-(p.y + 0.6) x 2.5, 0, 1). Where p.y is above -0.6, the floor.
  - The bar: pixels with `gl_FragCoord.y` from 16 to below 34, cell k = floor((x - 16) / 26) for k from 0 to below
    `levels`, where x - 16 - 26k is below 22: `(0.98, 0.86, 0.45)` if k is at least `firstResident`, else
    `(0.16, 0.18, 0.26)`.
- The device: `GraphicsOperations`, and the features `sparseBinding` and `sparseResidencyImage2D`.

## The glass (given)

Copy it into `Glass.cpp`'s unnamed namespace, after the constant `kSide`, 1024, which it uses (Step 14 of the lesson
declares it with `kLevels` and `kFormat`).

```cpp
// ---- The glass (given in the README): level 0, as colours from 0 to 1. ----

constexpr uint32_t kCells = 8u;    // 8 x 8 cells, one seed each
constexpr float    kLead  = 7.f;   // texels of lead between two cells
constexpr std::array<uint32_t, 8> kGlass{0xB22234u, 0x1E46A0u, 0xE6961Eu, 0x148250u,
                                         0x6E328Cu, 0x148C96u, 0xF0C83Cu, 0xC8503Cu};
constexpr uint32_t kLeadColour = 0x1A1714u;

struct Rgb final { float r, g, b; };

Rgb HexToRgb(uint32_t hex)
{
    return {static_cast<float>((hex >> 16u) & 0xFFu) / 255.f, static_cast<float>((hex >> 8u) & 0xFFu) / 255.f,
            static_cast<float>(hex & 0xFFu) / 255.f};
}

// Each texel takes the colour of its nearest seed, or lead where the two nearest seeds are almost as near. One seed in
// each cell of an 8 x 8 grid, placed at random inside it; distances wrap round the edges, so copies meet without a seam.
std::vector<Rgb> PaintGlass(uint32_t seed)
{
    Common::CpuRandom random(seed);
    const float cell = static_cast<float>(kSide) / static_cast<float>(kCells);
    std::array<std::array<float, 2>, kCells * kCells> seeds{};
    std::array<uint32_t, kCells * kCells>             colourOf{};   // each cell's colour, an index into kGlass
    for (uint32_t i = 0u; i < kCells * kCells; ++i)
    {
        seeds[i] = {(static_cast<float>(i % kCells) + random.Range(0.15f, 0.85f)) * cell,
                    (static_cast<float>(i / kCells) + random.Range(0.15f, 0.85f)) * cell};
        colourOf[i] = random.Below(static_cast<uint32_t>(kGlass.size()));
    }
    std::vector<Rgb> texels(static_cast<size_t>(kSide) * kSide);
    for (uint32_t y = 0u; y < kSide; ++y)
        for (uint32_t x = 0u; x < kSide; ++x)
        {
            const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
            const int   cx = static_cast<int>(px / cell), cy = static_cast<int>(py / cell);
            float    nearest = 1e9f, second = 1e9f;
            uint32_t owner   = 0u;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                {
                    const int gx = cx + dx, gy = cy + dy;
                    const int wx = (gx + static_cast<int>(kCells)) % static_cast<int>(kCells);
                    const int wy = (gy + static_cast<int>(kCells)) % static_cast<int>(kCells);
                    const uint32_t i = static_cast<uint32_t>(wy) * kCells + static_cast<uint32_t>(wx);
                    const float sx = seeds[i][0] + static_cast<float>(gx - wx) * cell;   // the seed's copy beside us
                    const float sy = seeds[i][1] + static_cast<float>(gy - wy) * cell;
                    const float d  = std::hypot(px - sx, py - sy);
                    if (d < nearest) { second = nearest; nearest = d; owner = i; }
                    else if (d < second) { second = d; }
                }
            texels[static_cast<size_t>(y) * kSide + x] =
                second - nearest < kLead ? HexToRgb(kLeadColour) : HexToRgb(kGlass[colourOf[owner]]);
        }
    return texels;
}
```

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which glass | 76 |
| `--levels_per_frame N` | how many levels arrive each frame | 1 |

Setup refuses a `--levels_per_frame` of 0 (`InvalidArgument`). Try `--frames 11` (every level has arrived: the near
floor is sharp; measured in Lesson 76's `renders/trace.out`), `--frames 1` (level 10 alone) or `--levels_per_frame 3`.
The checks run with the defaults and `--frames 9`.

## The checks (`expected.spec`)

Stage 3, the fragment shader:

- The floor is read at a level the shader chooses
- No read leaves the level to the GPU
- The level comes from the change across
- The level comes from the change down
- The level is the change's power of two

Stage 5, the picture of frame 8:

- Level 1 has no memory at frame 8
- Level 2 has arrived by frame 8
- The glass is stored as R5G6B5
- The near floor is drawn from the finest level there is
- Far away, the floor reads coarse levels

Stage 4 catches what changes no pixel here: a staging buffer gone before its frame ran, a device without
`sparseResidencyImage2D`, an image of a format with more bytes than were uploaded. One choice no check can see: the
sampler taking the nearest level instead of blending two (the far floor's spread stays inside its range). Use linear,
as above.

## Running it

```
RunApps.bat 76b
```
