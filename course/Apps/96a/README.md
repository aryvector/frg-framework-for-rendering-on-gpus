# App 96a: a corridor of tiles, textured late

Lesson 96, deferred texturing. A corridor of painted tiles, a floor and two walls running away from the camera. The
first pass draws every tile and samples nothing: it stores, for each pixel, what a texture will need, the texture
coordinate, how fast that coordinate changes one pixel to the right and one pixel down (its two rates), and which
texture. The second pass covers the screen with one triangle and samples each pixel's texture from what was stored. It
also uses two older lessons: [42](../../lessons/42-the-bindless-table.html) (every texture in one table, each tile's
texture a place in it: the binding's four flags, the device's features, a set whose size is chosen when it is made)
and [28](../../lessons/28-samplers-and-filtering.html) (anisotropic filtering: several samples along the long side of
a pixel's footprint, each from a sharper level, so that the far floor and walls keep their patterns).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Tiles>(argc, argv)`.
- `Source/Tiles.hpp` and `Source/Tiles.cpp`: the class `Apps::Tiles`, derived from `FRG::Framework::App`: its option,
  its Setup (the textures and their table, the corridor's two buffers, the G-buffer and its set, the two pipelines)
  and its frame.
- `Source/Shaders/scene.vert` and `Source/Shaders/gbuffer.frag`: the first pass.
- `Source/Shaders/fullscreen.vert` and `Source/Shaders/resolve.frag`: the second pass. Stage 3 checks
  `resolve.frag`, by this path.

## What it draws

The framework's target, 512 x 512 by default. Where no tile is, the sky: from (0.20, 0.38, 0.75) at the top of the
picture to (0.80, 0.88, 0.97) at the bottom, mixed by the pixel's height. The camera: `Common::Perspective` of 60
degrees (it takes radians), the target's aspect, near 0.1, far 100, times `Common::LookAt` from (0, 1, 1.5) to
(0, 0.8, -10).

## The corridor

Every tile is a square metre and its own four corners, so that each tile has its own texture coordinates, 0 to 1
across it. A corner is 24 bytes, `Tiles::TileVertex`: a `glm::vec3` position, a `glm::vec2` texture coordinate and a
`uint32_t`, the place of its tile's texture in the table. A tile with a corner at c, an edge `along` and an edge `up`
has, in order, the corners c (0, 0), c + along (1, 0), c + up (0, 1) and c + along + up (1, 1), and the six indices
0, 1, 2, 2, 1, 3 of them. 24 rows of tiles, row r at z = -r, from the camera's end:

- the floor, 4 tiles across, column k from x = -2 + k: c = (-2 + k, 0, -r), along (1, 0, 0), up (0, 0, -1),
  material (k + r) mod 2;
- the left wall, 3 tiles high, course h: c = (-2, h, -r), along (0, 0, -1), up (0, 1, 0), material 2 + (r + h) mod 2;
- the right wall the same at x = 2, material 4 + (r + h) mod 2.

For each row, the floor's four tiles, then for each course the left wall's tile and the right wall's: 240 tiles, 960
corners, 480 triangles. One vertex buffer and one index buffer (`Resources::HostBuffer`, 32-bit indices). Log, at
Info: `240 tiles, 480 triangles` (the numbers counted).

## The materials

Seven textures, 64 x 64, `R8G8B8A8_UNORM`, each with its full chain of 7 levels, 64 down to 1: the six materials of
the tiles, and the missing material, squares of magenta and black, which is what a tile shows when its place was
never set. Level 0 is painted by the code below, and each level is made from the one before by `NextLevel`, on the
CPU. All seven levels go, one after another, into one staging buffer (`HostBuffer`, transfer source); one
`vkCmdCopyBufferToImage` copies them with seven regions, region k `Resources::MakeBufferImageCopy` of level k at the
level's offset in the buffer, in one `Commands::ImmediateSubmit` with the framework's `SetupPool()`, between the image
moved from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` and moved on to `SHADER_READ_ONLY_OPTIMAL`.

The painter is given: copy it into `Tiles.cpp` (it needs `Common/Maths.hpp` and `<vector>`).

```cpp
constexpr uint32_t kMaterials   = 6u;    // the tiles' six
constexpr uint32_t kMissing     = 6u;    // the texture of a mistake: what a tile with no material shows
constexpr uint32_t kTextureSize = 64u;   // texels across, level 0; 7 levels, 64 down to 1

/// The colour of material @p material at texel (x, y) of level 0. Every pattern repeats from one edge to the other.
glm::vec3 MaterialColour(uint32_t material, uint32_t x, uint32_t y)
{
    switch (material)
    {
    case 0u:   // slate: a checker of 4-texel squares, two blues
        return ((x / 4u + y / 4u) % 2u) ? glm::vec3{0.10f, 0.20f, 0.45f} : glm::vec3{0.55f, 0.70f, 0.90f};
    case 1u:   // candy: diagonal stripes, red and white, 8 texels a pair
        return ((x + y) % 8u < 4u) ? glm::vec3{0.85f, 0.10f, 0.15f} : glm::vec3{0.97f, 0.95f, 0.92f};
    case 2u:   // brick: courses of 16 by 8, every other course half a brick along, in mortar 1 texel wide
    {
        const uint32_t row = y / 8u, along = (x + (row % 2u) * 8u) % 16u;
        if (y % 8u == 0u || along == 0u) return {0.85f, 0.82f, 0.74f};
        return {0.70f, 0.30f, 0.16f};
    }
    case 3u:   // lime: a grid of green lines 3 texels wide, every 16, on yellow
        return (y % 16u < 3u || x % 16u < 3u) ? glm::vec3{0.15f, 0.45f, 0.10f} : glm::vec3{0.90f, 0.92f, 0.35f};
    case 4u:   // plum: one-texel lines, purple on pink, every 4 texels down
        return (y % 4u == 0u) ? glm::vec3{0.35f, 0.08f, 0.45f} : glm::vec3{0.95f, 0.65f, 0.80f};
    case 5u:   // teal: a fine checker of single texels, teal and cream
        return ((x + y) % 2u) ? glm::vec3{0.05f, 0.45f, 0.45f} : glm::vec3{0.95f, 0.92f, 0.80f};
    default:   // the missing material: squares of magenta and black
        return ((x / 16u + y / 16u) % 2u) ? glm::vec3{0.f, 0.f, 0.f} : glm::vec3{1.f, 0.f, 1.f};
    }
}

/// Level 0 of material @p material: kTextureSize x kTextureSize texels of R8G8B8A8_UNORM, row by row.
std::vector<uint32_t> PaintMaterial(uint32_t material)
{
    std::vector<uint32_t> texels(kTextureSize * kTextureSize);
    for (uint32_t y = 0u; y < kTextureSize; ++y)
        for (uint32_t x = 0u; x < kTextureSize; ++x)
        {
            const glm::vec3 c = MaterialColour(material, x, y);
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kTextureSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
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
```

The **sampler** of every texture: linear between texels and between levels, repeating, and no anisotropy of its own
(the second pass does the anisotropic filtering, below).

The **table**: one descriptor set of one binding, an array of 16 combined image samplers for the fragment stage,
with the flags `Descriptors::RequiredBindingFlags()` gives, in a layout made with
`VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`, allocated with a count of 16 from a pool of its own
made with `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`, as in App 95a (not Lesson 42's `BindlessTable` itself:
its `Create` accepts this device too, but this app builds each part, so you see each flag).

- A texture's place in the table is what a `Descriptors::BindlessIndexAllocator` of 16 places (and 1 frame in
  flight) gives: `Acquire()`. The missing material is placed first, so it has place 0; then materials 0 to 5.
- A tile's corners carry the place its material was given, not the material's number.
- The device: `runtimeDescriptorArray`, `shaderSampledImageArrayNonUniformIndexing`,
  `descriptorBindingPartiallyBound`, `descriptorBindingSampledImageUpdateAfterBind`,
  `descriptorBindingUpdateUnusedWhilePending` and `descriptorBindingVariableDescriptorCount`, all of
  `VkPhysicalDeviceVulkan12Features`.
- Log, at Info: `6 materials and the missing one in a table of 16`.

## The first pass: the G-buffer

Three targets of the target's size, each with colour-attachment and sampled usage, cleared to 0 and stored:

| Location | Target | Format | What it holds |
|---|---|---|---|
| 0 | `uvs` | `R32G32_SFLOAT` | the texture coordinate |
| 1 | `rates` | `R16G16B16A16_SFLOAT` | `dFdx` of the coordinate in x and y, then `dFdy` in z and w |
| 2 | `places` | `R32_UINT` | the texture's place in the table, plus 1; 0, the clear, is the sky |

One draw of the 480 triangles, no depth test (seen from inside, no tile of the corridor hides another) and no culling
(both walls are built from the same two edges, so one of them is seen from its back).
`scene.vert`: in, location 0 a `vec3` position, 1 a `vec2` coordinate, 2 a `uint` place (formats
`R32G32B32_SFLOAT`, `R32G32_SFLOAT`, `R32_UINT`, one binding of 24 bytes); out, location 0 the coordinate and location
1 the place, the place `flat`;
`gl_Position` is `viewProjection * position`, with `viewProjection` a `mat4` push constant for the vertex stage.
`gbuffer.frag` writes the three outputs. After the pass, the hand-over: each of the three from
`COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`.

## The second pass

One rendering into the frame's target (nothing loaded, stored), one draw of 3 vertices with `fullscreen.vert`
(vertex k at clip position (-1, -1), (3, -1), (-1, 3): one triangle over the screen), no culling. The G-buffer's
three targets are read through one nearest sampler (an integer format allows no other).

`resolve.frag`'s declarations, a contract with the sets `Tiles.cpp` writes:

```glsl
layout(set = 0, binding = 0) uniform sampler2D  uvs;
layout(set = 0, binding = 1) uniform sampler2D  rates;
layout(set = 0, binding = 2) uniform usampler2D places;
layout(set = 1, binding = 0) uniform sampler2D  materials[];

layout(push_constant) uniform Filtering { uint taps; } filtering;   // the most samples along the long side
```

For each pixel:

1. The place: `texelFetch` of `places` at the pixel's own texel. 0 is the sky.
2. Otherwise the coordinate and the two rates, `texelFetch` of `uvs` and `rates` at the same texel, and the texture,
   `materials[nonuniformEXT(place - 1u)]`.
3. Anisotropic filtering, by hand. The longer of the two rates (compared by length; x when they are equal) is the
   footprint's long side, the other its short side. The count of samples: the long side's length over the short's,
   rounded up, at least 1 and at most `filtering.taps`. The step: the long side divided by the count. Sample k, for k
   from 0 to the count less 1, at the coordinate plus the step times (k + 0.5 - count / 2), with `textureGrad` and
   the rates (the step, the short side). The colour: their average, alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--taps N` | the most samples the second pass takes along a pixel's long side; 1 is no anisotropic filtering | 16 |

`taps_` is a `uint32_t`, pushed to the second pass each frame.

## The checks (`expected.spec`)

Stage 3, `resolve.frag`:

- The second pass reads the G-buffer with texelFetch
- Nothing is sampled at a level the GPU works out

Stage 5, the picture:

- Where no tile is, the sky
- Each tile wears its own texture
- No seam where two tiles meet
- A pixel at a tile's edge reads its own tile's texture
- A far tile reads a coarser level
- The far right wall keeps its lines
- The far floor does not shimmer
- The samples run along the footprint's long side
- The samples are centred on the pixel

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. That is where
these stop: no hand-over between the passes; the G-buffer's sampler left linear; a device without
`runtimeDescriptorArray` or `shaderSampledImageArrayNonUniformIndexing`; the table's pool without its flag; a table too
small for its textures; a texture written to another place than the one it was given; and a sampler with an
anisotropy of its own on a device without `samplerAnisotropy`.

Four things no check can see on this GPU; write them as above, and check them by reading: the place target cleared to
0 (a target that is not cleared kept zeros here); the four flags of the table's binding; the four features that go
with them; and the count of samples capped at `--taps`.

## Running it

```
RunApps.bat 96a
```
