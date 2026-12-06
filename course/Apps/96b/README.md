# App 96b: a mosaic from an atlas

Lesson 96, deferred texturing. A floor of 1600 stone tesserae, laid in rings and rays, seen from above, at a slant.
Its sixteen stones are one texture, an atlas, four stones by four, compressed to BC1. The first pass writes which
triangle covers each pixel and nothing else. The second pass rebuilds, from the triangle alone, the pixel's texture
coordinate and that coordinate's two rates, one pixel to the right and one pixel down, moves them into the stone's
part of the atlas, keeps the coordinate inside that part, and samples. It also uses two older lessons:
[95](../../lessons/95-the-visibility-buffer.html) (the visibility buffer: a triangle's number plus 1 in an `R32_UINT`
target, and the rebuild of the pixel's place in its triangle, corrected for perspective) and
[51](../../lessons/51-compressed-formats.html) (compressed textures: BC1 blocks of 4 by 4 texels in 8 bytes, two
R5G6B5 colours and sixteen 2-bit codes, encoded on the CPU level by level, each level's offset counted in whole
blocks).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Mosaic>(argc, argv)`.
- `Source/Mosaic.hpp` and `Source/Mosaic.cpp`: the class `Apps::Mosaic`, derived from `FRG::Framework::App`: its Setup
  (the atlas, the floor's two buffers, the ids and the two sets, the two pipelines) and its frame.
- `Source/Shaders/tessera.vert` and `Source/Shaders/ids.frag`: the first pass.
- `Source/Shaders/fullscreen.vert` and `Source/Shaders/resolve.frag`: the second pass. Stage 3 checks
  `resolve.frag`, by this path.

## What it draws

The framework's target, 512 x 512 by default. Where no tessera is, the grout: (0.16, 0.14, 0.12), between the
tesserae and beyond the floor. The camera: `Common::Perspective` of 50 degrees (it takes
radians), the target's aspect, near 0.5, far 100, times `Common::LookAt` from (0, 10, 22) to (0, 0, 2).

## The floor

40 x 40 cells of side 1 on the plane y = 0, centred on the origin: cell (i, j) has its middle at
(i - 19.5, 0, j - 19.5). Each holds a tessera, a square of side 0.86 (the rest of the cell is grout), turned about
its middle by an angle t: for the cells in the order j from 0 to 39, and i from 0 to 39 within each j, t is the next
`Range(-8.f, 8.f)` degrees of one `Common::CpuRandom` made with the seed 96. With a = (cos t, sin t) and
b = (-sin t, cos t), corner k, for k from 0 to 3, is at the middle plus 0.86 times
((k & 1) - 0.5) a + ((k >> 1) - 0.5) b, in x and z, and its texture coordinate is (k & 1, k >> 1). Each tessera is
its own four corners and the six indices 0, 1, 2, 2, 1, 3 of them: tessera n is triangles 2n and 2n + 1.

A corner is 16 bytes, `Mosaic::Corner`: a `glm::vec3` position and a `uint32_t`, its tessera's stone (the same at all
four). One buffer of the 6400 corners and one of the 9600 indices (32-bit), each with vertex (or index) and storage
usage: the first pass reads them as vertices, the second as storage buffers. Log, at Info:
`1600 tesserae, 3200 triangles` (the numbers counted).

Which stone each cell holds is given: copy this into `Mosaic.cpp` (it needs `Common/Maths.hpp`, `<array>` and
`<cmath>`).

```cpp
// ---- The floor (given in the README). ----

constexpr uint32_t kGrid       = 40u;    // tesserae along each side of the floor
constexpr float    kTessera    = 0.86f;  // a tessera's side; its cell's is 1, the rest is grout

/// The stone of the tessera in cell (i, j) of the floor: a border of basalt and marble, then rings about the middle,
/// warm stones on six of twelve rays and cool ones on the other six.
uint32_t StoneOf(uint32_t i, uint32_t j)
{
    constexpr std::array<uint32_t, 7> kWarm{7u, 3u, 2u, 13u, 6u, 10u, 4u};
    constexpr std::array<uint32_t, 7> kCool{12u, 14u, 9u, 5u, 11u, 8u, 15u};
    if (i == 0u || j == 0u || i == kGrid - 1u || j == kGrid - 1u) return 0u;
    if (i == 1u || j == 1u || i == kGrid - 2u || j == kGrid - 2u) return 1u;
    const float x = static_cast<float>(i) - 19.5f, y = static_cast<float>(j) - 19.5f;
    const uint32_t ring = static_cast<uint32_t>(std::sqrt(x * x + y * y) / 2.f) % 7u;
    const uint32_t ray  = static_cast<uint32_t>((std::atan2(y, x) + Common::kPi) / (2.f * Common::kPi) * 12.f) % 2u;
    return ray == 0u ? kWarm[ring] : kCool[ring];
}

// ---- End of the given part. ----
```

## The atlas

A 256 x 256 image of `VK_FORMAT_BC1_RGB_UNORM_BLOCK`, usage sampled and transfer destination, with **5** levels,
256 down to 16. Stone s has the texels from (64 (s mod 4), 64 (s / 4)) to 63 further each way of level 0. Level 4,
16 x 16, is the last at which a stone is one whole 4 x 4 block: below it a block would hold four stones, or sixteen,
and BC1 keeps two colours a block.

Level 0 is painted by the code below, as `R8G8B8A8` texels on the CPU; each level after it is made from the one
before by `NextLevel`. Each level is then encoded to BC1, block by block, row by row of blocks:

- the block's 16 texels, texel 4y + x at (x, y) of the block;
- its two colours: the texels' largest in each channel, then their smallest, each made R5G6B5 (red in the top 5
  bits, green in the next 6, blue in the low 5, each channel's top bits);
- the four colours a reader makes of them, each of the two expanded back to 8 bits a channel (each channel's top
  bits repeated below), then (2 c0 + c1) / 3 and (c0 + 2 c1) / 3;
- each texel's code: the one of those four nearest it (the smallest sum of squared differences, the first on a tie);
- the 8 bytes: `Formats::PackBc1Block(color0, color1, codes)` (Lesson 51).

A level's bytes must be `Formats::LevelBytes` of the format's `FormatInfo` (`Formats::FindFormat`) and the level's
size, or `Setup` fails. All five levels go, one after another, into one staging buffer; one `vkCmdCopyBufferToImage`
copies them with five regions, region k `Resources::MakeBufferImageCopy` of level k at the level's offset, in one
`Commands::ImmediateSubmit` with `SetupPool()`, between `UNDEFINED` to `TRANSFER_DST_OPTIMAL` and on to
`SHADER_READ_ONLY_OPTIMAL`. A BC image cannot be a blit's destination on this GPU, so its levels are made on the CPU.
Log, at Info: `16 stones in a BC1 atlas of 256 x 256, 5 levels, 43648 bytes`. Its sampler: linear between texels and
between levels, clamped to the edge.

The painter is given: copy it into `Mosaic.cpp` (it needs `<algorithm>`, `<array>` and `<vector>`).

```cpp
// ---- The stones (given in the README). ----

constexpr uint32_t kStones     = 16u;    // four by four in the atlas
constexpr uint32_t kStoneSize  = 64u;    // texels across one stone, level 0
constexpr uint32_t kAtlasSize  = 256u;   // four stones across

struct StoneColours final { glm::vec3 a, b; };
constexpr std::array<StoneColours, kStones> kStoneColours{{
    {{0.08f, 0.08f, 0.09f}, {0.24f, 0.24f, 0.26f}},   //  0 basalt
    {{0.94f, 0.93f, 0.90f}, {0.68f, 0.68f, 0.71f}},   //  1 marble
    {{0.74f, 0.34f, 0.18f}, {0.50f, 0.21f, 0.11f}},   //  2 terracotta
    {{0.88f, 0.67f, 0.25f}, {0.62f, 0.43f, 0.14f}},   //  3 ochre
    {{0.12f, 0.24f, 0.66f}, {0.32f, 0.48f, 0.88f}},   //  4 lapis
    {{0.13f, 0.52f, 0.33f}, {0.36f, 0.76f, 0.52f}},   //  5 jade
    {{0.92f, 0.57f, 0.62f}, {0.69f, 0.34f, 0.41f}},   //  6 rose
    {{0.97f, 0.82f, 0.30f}, {0.74f, 0.54f, 0.09f}},   //  7 gold
    {{0.42f, 0.45f, 0.50f}, {0.24f, 0.26f, 0.30f}},   //  8 slate
    {{0.20f, 0.72f, 0.76f}, {0.09f, 0.44f, 0.53f}},   //  9 turquoise
    {{0.47f, 0.21f, 0.52f}, {0.29f, 0.10f, 0.34f}},   // 10 plum
    {{0.52f, 0.57f, 0.20f}, {0.34f, 0.39f, 0.11f}},   // 11 olive
    {{0.96f, 0.89f, 0.71f}, {0.79f, 0.70f, 0.53f}},   // 12 cream
    {{0.78f, 0.10f, 0.15f}, {0.49f, 0.05f, 0.09f}},   // 13 crimson
    {{0.57f, 0.77f, 0.96f}, {0.34f, 0.54f, 0.80f}},   // 14 sky
    {{0.72f, 0.46f, 0.30f}, {0.44f, 0.24f, 0.14f}},   // 15 copper
}};

/// A number from 0 to 1 for a lattice point of one stone: the same for the same point, every time.
float Lattice(uint32_t stone, int32_t x, int32_t y)
{
    uint32_t h = static_cast<uint32_t>(x & 63) * 0x8DA6B343u ^ static_cast<uint32_t>(y & 63) * 0xD8163841u ^
                 (stone + 1u) * 0xCB1AB31Fu;
    h ^= h >> 13u;
    h *= 0x5BD1E995u;
    h ^= h >> 15u;
    return static_cast<float>(h & 0xFFFFu) / 65535.f;
}

/// How far texel (x, y) of a stone is from its first colour towards its second, 0 to 1: veins of 8 texels, grain of 1.
float Grain(uint32_t stone, uint32_t x, uint32_t y)
{
    const int32_t cx = static_cast<int32_t>(x / 8u), cy = static_cast<int32_t>(y / 8u);
    const float   tx = static_cast<float>(x % 8u) / 8.f, ty = static_cast<float>(y % 8u) / 8.f;
    const float   a = Lattice(stone, cx, cy), b = Lattice(stone, cx + 1, cy);
    const float   c = Lattice(stone, cx, cy + 1), d = Lattice(stone, cx + 1, cy + 1);
    const float   veins = (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
    const float   grain = Lattice(stone + 16u, static_cast<int32_t>(x), static_cast<int32_t>(y));
    return std::clamp(1.6f * veins - 0.3f + 0.35f * (grain - 0.5f), 0.f, 1.f);
}

/// The atlas's level 0: stone s at texels (64 (s mod 4), 64 (s / 4)), as R8G8B8A8 texels, row by row.
std::vector<uint32_t> PaintAtlas()
{
    std::vector<uint32_t> texels(kAtlasSize * kAtlasSize);
    for (uint32_t y = 0u; y < kAtlasSize; ++y)
        for (uint32_t x = 0u; x < kAtlasSize; ++x)
        {
            const uint32_t stone = (y / kStoneSize) * 4u + x / kStoneSize;
            const float    t     = Grain(stone, x % kStoneSize, y % kStoneSize);
            const glm::vec3 c    = kStoneColours[stone].a + (kStoneColours[stone].b - kStoneColours[stone].a) * t;
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kAtlasSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
        }
    return texels;
}

/// The next mip level of a square level @p size texels across: each texel the average of the four above it.
std::vector<uint32_t> NextLevel(const std::vector<uint32_t>& level, uint32_t size)
{
    const uint32_t half = size / 2u;
    std::vector<uint32_t> next(half * half);
    for (uint32_t y = 0u; y < half; ++y)
        for (uint32_t x = 0u; x < half; ++x)
        {
            uint32_t out = 0u;
            for (uint32_t channel = 0u; channel < 32u; channel += 8u)
            {
                uint32_t sum = 0u;
                for (uint32_t k = 0u; k < 4u; ++k)
                    sum += (level[(2u * y + k / 2u) * size + 2u * x + k % 2u] >> channel) & 255u;
                out |= ((sum + 2u) / 4u) << channel;
            }
            next[y * half + x] = out;
        }
    return next;
}

// ---- End of the given part. ----
```

The device: `GraphicsOperations`, and the features `geometryShader` (`gl_PrimitiveID` read in a fragment shader) and
`textureCompressionBC`.

## The first pass: the ids

One target of the target's size, `R32_UINT`, colour attachment and sampled, cleared to 0 and stored. One draw of the
3200 triangles, no depth test (the tesserae lie flat, side by side) and no culling (seen from the camera, every
tessera shows the face the default cull mode removes). `tessera.vert`: in, location 0 a
`vec3` position (one binding of 16 bytes); `gl_Position` is `viewProjection * position`, a `mat4` push constant for
the vertex stage. `ids.frag`: out, a `uint` at location 0, `gl_PrimitiveID` plus 1. After the pass, the hand-over:
from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`.

## The second pass

One rendering into the frame's target (nothing loaded, stored), one draw of 3 vertices with `fullscreen.vert` (vertex
k at clip position (-1, -1), (3, -1), (-1, 3)), no culling. The ids are read through a nearest sampler.

`resolve.frag`'s declarations, a contract with the sets `Mosaic.cpp` writes:

```glsl
struct Corner { float x, y, z; uint stone; };

layout(set = 0, binding = 0) uniform usampler2D ids;
layout(set = 0, binding = 1) uniform sampler2D  atlas;
layout(std430, set = 1, binding = 0) readonly buffer Corners { Corner corners[]; };
layout(std430, set = 1, binding = 1) readonly buffer Indices { uint indices[]; };

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;   // the same matrix, for the fragment stage
```

For each pixel:

1. The id: `texelFetch` of `ids` at the pixel's own texel. 0 is the grout.
2. Otherwise the triangle is the id less 1, its corners the indices 3t, 3t + 1 and 3t + 2. Each corner goes through
   `viewProjection`, and lands on the screen at its x and y over its w, times 0.5, plus 0.5, times the ids' size. A
   corner's texture coordinate comes from its vertex's number v: (v mod 4) & 1 and (v mod 4) >> 1.
3. The coordinate at a screen position p: p's three weights among the corners on the screen, each divided by its
   corner's w, then all three by their sum, times the three coordinates. `here` is that at `gl_FragCoord.xy`; the
   rates are that at `gl_FragCoord.xy` plus (1, 0), less `here`, and plus (0, 1), less `here`: all on this
   triangle.
4. Into the atlas: the stone's origin, (s mod 4, s / 4) times 0.25; the coordinate, the origin plus `here` times 0.25;
   both rates times 0.25.
5. Kept inside its stone: the level the rates ask for, the base-2 logarithm of the longer rate's length times 256,
   rounded up and clamped from 0 to 4; half a texel of that level, 0.5 times 2 to that level, over 256; the
   coordinate clamped between the origin plus that and the origin plus 0.25 less that, both ways.
6. The colour: `textureGrad` of the atlas at that coordinate with the two rates, alpha 1.

While the app is being built, the page asks for an id shown as a colour of its own:

```glsl
vec3 IdColour(uint id)
{
    const uint h = id * 2654435761u;
    return vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.0;
}
```

## Options

None of its own: the framework's standard options only.

## The checks (`expected.spec`)

Stage 3, `resolve.frag`:

- The second pass reads the ids with texelFetch
- Nothing is sampled at a level the GPU works out

Stage 5, the picture:

- Where no tessera is, the grout
- The first pass adds 1 to the triangle's number
- The second pass takes the 1 off
- No seam at a tessera's edge
- The rates are moved into the atlas with the coordinate
- A tessera never shows its neighbour's stone
- The far tesserae read only levels with one stone to a block
- No black that the stone does not have
- Each texel of a block takes its own code
- The stones keep their colours

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. That is where
these stop: no hand-over between the passes; the ids' sampler left linear; a device without `geometryShader`; and a
level's offset in the staging buffer counted in anything but whole blocks, which runs past the buffer's end.

Two things no check can see on this GPU; write them as above, and check them by reading: the weights' perspective
correction (on tesserae this small the uncorrected weights change no checked pixel enough; App 95a checks it) and the
device's `textureCompressionBC`.

## Running it

```
RunApps.bat 96b
```
