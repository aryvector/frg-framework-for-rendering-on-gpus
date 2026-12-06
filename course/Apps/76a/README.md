# App 76a: a map streamed tile by tile

Lesson 76, residency and streaming. A world map far larger than the memory it is given: one sparse image of
2048 x 2048 texels, of which only the tiles near a moving camera have memory, at most a budget of 48 pages at once. A
camera surveys the map, swinging east and west as it drifts south; each frame the app works out which tiles it wants,
loads the nearest missing ones (two a frame), evicts the least recently used to make room, binds and unbinds the tiles'
pages, and uploads the new tiles' texels. A fragment shader draws the whole map and asks, for every pixel, whether its
texel has memory: where it has, the map; where it has not, an unexplored chart. It also uses two older lessons:
[74](../../lessons/74-the-streaming-allocator.html) (`ChooseEvictions`: what to evict for a load, the least recently
used first, never what a frame in flight uses) and [15](../../lessons/15-buffers-and-staging.html) (a staging buffer
and copies: each tile's texels from its own part of the buffer to its own place in the image).

## Your files

In `Apps/76a/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Explorer>(argc, argv);`);
`Explorer.hpp` and `Explorer.cpp`, the class `Apps::Explorer`, derived from `FRG::Framework::App`; and in `Shaders/`,
`map.vert` and `map.frag`. RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the
lesson's, and stage 3 looks for the fragment shader by this path.

## The map

- An image of the app's own, made with `vkCreateImage` (not `ImageBuilder`, which would give it memory): 2D,
  2048 x 2048, `R8G8B8A8_UNORM`, 1 level, usage sampled and transfer destination, flags `SPARSE_BINDING` and
  `SPARSE_RESIDENCY`. Its tiles and pages as the device reports them: `GpuMemory::QuerySparseLayout` (Lesson 73). On
  the course's GPU a tile is 128 x 128 texels and a page 64 KiB, so the map is 16 x 16 tiles. Tile (tx, ty) has the id
  `ty x 16 + tx`. Its view: every level, colour.
- The pages: one memory object of `budget x pageBytes` bytes, of the lowest memory type the layout's
  `memoryTypeBits` allows. A tile with memory has one page of it to itself.
- The world painted into a tile is given below: copy it into `Explorer.cpp`.

## The camera and the streamer

- The camera at frame f, in texels: `(1024 + 760 sin(0.12 f), 250 + 10 f)`, in `float`.
- The tiles it wants: every tile whose point nearest the camera is at most 176 texels from it. In order: the nearest
  first, by the distance from the camera to the tile's middle, then the lower id.
- Each frame, in this order:
  1. Every resident tile the camera wants is used by this frame: its `lastUsedFrame` is the frame's number.
  2. The wanted tiles that have no memory, in order, at most `--uploads` of them (2): for each,
     `GpuMemory::ChooseEvictions(resident, budget x pageBytes, pageBytes, frame, 1)` (one frame in flight: the
     framework waits for each frame's fence before the next). If it does not fit, no more tiles load this frame. Else
     each tile it lists is evicted: taken out of the resident list, its page freed, the tile unbound (`MakeTileBind` with
     no memory). Then the new tile takes a free page and is bound to it.
  3. All of the frame's unbinds and binds, as `TileBinding`s, through `ValidateTileBindings` (each problem a failure),
     then one `BindSparse`.
  4. Log `frame F: W tiles wanted, L loaded, E evicted, A waiting, R resident`.
  5. The loaded tiles' texels, painted with `PaintTile`, one tile after another, in one staging buffer
     (`Resources::HostBuffer`, usage transfer source), kept as a member until the next frame: the copy reads it when the
     frame runs. One `VkBufferImageCopy` a tile: its offset in the buffer, the tile's corner in texels, a whole tile.
     The map moves from the layout it is in to `TRANSFER_DST_OPTIMAL`, the copy, then `SHADER_READ_ONLY_OPTIMAL`.
- Before the draw the map must be in `SHADER_READ_ONLY_OPTIMAL`: if no upload has moved it there yet, move it from
  `UNDEFINED`.

## The draw

- One triangle over the whole target, corners (-1, -1), (-1, 3), (3, -1), uv = corner x 0.5 + 0.5: the whole map, uv
  (0, 0) at the top left. The rendering does not load the target (the triangle covers it) and stores it.
- `Source/Shaders/map.frag`: set 0, binding 0, the map, a `sampler2D` (linear filtering, clamped to the edge); a push
  block of `vec2 camera`, `float radius`, `float tiles`, `float frame` (20 bytes; the camera and radius in map
  coordinates, texels over 2048). For each pixel: `sparseTextureLodARB` of the map at uv, level 0 (extension
  `GL_ARB_sparse_texture2`), and `sparseTexelsResidentARB` of the code it returns. Resident: the texel. Not resident:
  the chart, `(0.090, 0.110, 0.165)`, or `(0.420, 0.300, 0.090)`, waiting, when the pixel's tile is one the camera
  wants (the same test as the app's, in map coordinates); on the chart, the tile grid: a pixel within one pixel of a
  tile's left or top edge is mixed 80 % towards `(0.180, 0.215, 0.300)`. Over all of it, the track so far (every
  frame's segment from `CameraAt(f)` to `CameraAt(f + 1)` up to this frame, mixed 60 % towards `(0.95, 0.95, 0.90)`
  within a pixel) and the circle of the wanted radius, `(1.0, 0.82, 0.30)`, 1.5 pixels wide.
- The device: `GraphicsOperations`, and the features `sparseBinding`, `sparseResidencyImage2D` (the map) and
  `shaderResourceResidency` (the shader's residency code).

## The world (given)

```cpp
// ---- The world (given in the README): a height at every texel from value noise, then coloured and shaded. ----

// A number from 0 to 1 for a lattice point: an integer hash (it must be the same for the same point, every time).
float Lattice(int32_t x, int32_t y, uint32_t seed)
{
    uint32_t h = static_cast<uint32_t>(x) * 0x8DA6B343u ^ static_cast<uint32_t>(y) * 0xD8163841u ^ seed * 0xCB1AB31Fu;
    h ^= h >> 13u;
    h *= 0x5BD1E995u;
    h ^= h >> 15u;
    return static_cast<float>(h & 0xFFFFFFu) / 16777216.f;
}

float Smooth(float t) { return t * t * (3.f - 2.f * t); }

// Value noise of one octave: the four lattice points around (x, y), cells of side `cell` texels, blended smoothly.
float ValueNoise(float x, float y, float cell, uint32_t seed)
{
    const float   fx = x / cell, fy = y / cell;
    const float   ix = std::floor(fx), iy = std::floor(fy);
    const int32_t x0 = static_cast<int32_t>(ix), y0 = static_cast<int32_t>(iy);
    const float   tx = Smooth(fx - ix), ty = Smooth(fy - iy);
    const float   a = Lattice(x0, y0, seed), b = Lattice(x0 + 1, y0, seed);
    const float   c = Lattice(x0, y0 + 1, seed), d = Lattice(x0 + 1, y0 + 1, seed);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}

// The height of the world at texel (x, y), from 0 to 1: six octaves, from cells of 512 texels down to 16.
float Height(float x, float y, uint32_t seed)
{
    float height = 0.f, amplitude = 0.5f, cell = 512.f, total = 0.f;
    for (uint32_t octave = 0u; octave < 6u; ++octave)
    {
        height += amplitude * ValueNoise(x, y, cell, seed + octave);
        total += amplitude;
        amplitude *= 0.5f;
        cell *= 0.5f;
    }
    return height / total;
}

glm::vec3 Mix(glm::vec3 a, glm::vec3 b, float t) { return a + (b - a) * std::clamp(t, 0.f, 1.f); }

// The colour of the world at height h with the light `shade` (1 is full light): water, sand, grass, forest, rock, snow.
glm::vec3 Paint(float h, float shade)
{
    constexpr float kSea = 0.47f;
    if (h < kSea)
        return Mix({0.06f, 0.16f, 0.38f}, {0.16f, 0.45f, 0.66f}, (h - 0.30f) / (kSea - 0.30f));
    glm::vec3 land;
    if (h < 0.49f)      land = {0.86f, 0.79f, 0.55f};                                        // sand
    else if (h < 0.60f) land = Mix({0.42f, 0.62f, 0.27f}, {0.18f, 0.42f, 0.20f}, (h - 0.49f) / 0.11f);   // grass to forest
    else if (h < 0.70f) land = Mix({0.18f, 0.42f, 0.20f}, {0.48f, 0.43f, 0.38f}, (h - 0.60f) / 0.10f);   // to rock
    else                land = Mix({0.48f, 0.43f, 0.38f}, {0.96f, 0.96f, 0.98f}, (h - 0.70f) / 0.05f);   // to snow
    return land * shade;
}

uint32_t PackRgba8(glm::vec3 c)
{
    const auto byte = [](float v) { return static_cast<uint32_t>(std::lround(std::clamp(v, 0.f, 1.f) * 255.f)); };
    return byte(c.r) | byte(c.g) << 8u | byte(c.b) << 16u | 255u << 24u;   // R8G8B8A8_UNORM: red in the first byte
}

// One tile's texels, row by row: the height of each texel and of its neighbours, a light from the north-west.
void PaintTile(uint32_t tileX, uint32_t tileY, uint32_t side, uint32_t seed, std::span<uint32_t> out)
{
    const glm::vec3 light = glm::normalize(glm::vec3{-1.f, -1.f, 1.2f});
    for (uint32_t y = 0u; y < side; ++y)
        for (uint32_t x = 0u; x < side; ++x)
        {
            const float px = static_cast<float>(tileX * side + x) + 0.5f;
            const float py = static_cast<float>(tileY * side + y) + 0.5f;
            const float h  = Height(px, py, seed);
            const float dx = Height(px + 1.f, py, seed) - Height(px - 1.f, py, seed);
            const float dy = Height(px, py + 1.f, seed) - Height(px, py - 1.f, seed);
            const glm::vec3 normal = glm::normalize(glm::vec3{-dx * 60.f, -dy * 60.f, 1.f});
            const float shade = std::clamp(0.45f + 0.75f * glm::dot(normal, light), 0.f, 1.2f);
            out[y * side + x] = PackRgba8(Paint(h, shade));
        }
}
```

## Options

| Option | Meaning | Default |
|---|---|---|
| `--budget N` | pages of memory for the map: the most tiles resident at once | 48 |
| `--uploads N` | the most tiles loaded in one frame | 2 |
| `--seed N` | which world | 76 |

Setup refuses a budget or uploads of 0 (`InvalidArgument`). Try `--frames 160` (the survey reaches the south of the map),
`--budget 128` (a longer trail) or `--uploads 1` (more tiles waiting). The checks run with the defaults and
`--frames 88`.

## The checks (`expected.spec`)

Stage 3, the fragment shader:

- The shader asks whether its texels have memory
- The map is read with its residency code

Stage 5, the picture of frame 87:

- A tile that never had memory is drawn as the chart
- A wanted tile still waiting for its upload is drawn as waiting
- The tile used longest ago has been evicted
- The tiles the camera used last are kept
- Each tile's texels come from its own part of the staging buffer
- Each tile lands at its own place on the map

Stage 4 catches what changes no pixel here: a device without a feature the map or the shader needs, a map made without
`SPARSE_RESIDENCY`, a staging buffer without transfer-source usage or gone before its frame ran, a map and pages never
given back in `Cleanup`. Two mistakes of the streamer's bookkeeping stop the run with the app's own
`ValidateTileBindings`, which finds one tile twice in a batch: a wanted tile not stamped as used by its frame, and an
evicted tile left in the resident list. One mistake no check can see on this walk: telling `ChooseEvictions` 0 frames in
flight (the budget is far larger than the tiles a frame wants, so the least recently used tile is never one the frame
uses). Nor can one see the map moved from `UNDEFINED` at every upload: on this GPU it keeps its texels anyway. Write both
as above, and check them by reading.

## Running it

```
RunApps.bat 76a
```
