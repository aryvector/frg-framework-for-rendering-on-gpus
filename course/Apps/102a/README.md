# App 102a: a street under a lamp

Lesson 102, variable rate shading. A cobbled street at night, seen from straight above, lit by one street lamp and a
little moonlight. Every frame a compute shader decides, for each 8 x 8 tile of the picture, how coarsely it may be
shaded: at full rate where the lamp's light falls, 2 x 1 at the edge of its light, 2 x 2 in the dark. It writes the
decision into a rate image, a storage image of one texel a tile. Then the street is drawn at those rates. It also uses
two older lessons: [09](../../lessons/09-lighting-from-scratch.html) (Blinn-Phong: the lamp's light on each stone, its
normal unit length, its highlight from the halfway vector) and [48](../../lessons/48-image-types-in-use.html) (a 1D
image: the shape of the lamp's beam, a table of 256 texels read from 0 to 1).

**Two paths, one picture.** Where the GPU offers `VK_KHR_fragment_shading_rate` with its `attachmentFragmentShadingRate`
feature, and takes a rate image of 8 x 8 tiles, the GPU applies the rate image: it runs the fragment shader once for
each fragment area. Where it does not, the fragment shader emulates it: each pixel reads its tile's rate and shades at
the centre of the fragment area it falls in. The app logs which. The checks hold on both, because they read only what
the Vulkan specification pins down. The course's GPU (lavapipe) has no such extension: everything here was run with
the rates emulated. **The GPU's path was not run here.** Run `RunApps.bat 102` on your own GPU (an AMD Radeon RX 9070
XT has the extension, 8 x 8 tiles and the rates this app uses): the log should say `rates: applied by the GPU`, and
the same checks should pass. `--vrs emulate` runs the emulation on any GPU, so you can compare the two.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Spotlight>(argc, argv)`.
- `Source/Spotlight.hpp` and `Source/Spotlight.cpp`: the class `Apps::Spotlight`, derived from
  `FRG::Framework::App`: its options, its Setup and its frames.
- `Source/Shaders/rates.comp`: the decision, one invocation a tile.
- `Source/Shaders/street.vert` and `Source/Shaders/street.frag`: one triangle over the target; the street.

## What it draws

- The target is 512 x 512 by default. Pixel coordinates: x across from the left, y down from the top, a pixel's
  centre at (x + 0.5, y + 0.5).
- The **lamp** hangs 260 pixels over the point (300, 228) of the street (options `--lamp_x`, `--lamp_y`). Its pool of
  light on the street has a radius of 210 pixels: at a point p of the street, `u = distance(p, foot) / 210`, and the
  lamp's light there is `(1.0, 0.86, 0.62) x Beam(u)`.
- The **beam**: a 1D image, 256 texels, `R8_UNORM`, usage sampled and transfer destination, texel i holding
  `Beam((i + 0.5) / 256)`, rounded to a byte; read with a sampler of linear filtering, clamped to the edge, at level 0,
  at the coordinate u. Past u = 1 the last texel, 0. The function is given below.
- The **stones**: rows of cells 32 pixels high, every other row (odd row numbers, `floor(y / 32)`) shifted 16 pixels
  across. In a cell, `local` is the point less the cell's centre. Within 14 pixels of the centre is a stone: a dome
  `6 (1 - r² / 14²)` high, its normal `normalize(2 x 6 x local / 14², 1)`, its albedo `(0.56, 0.52, 0.47) x (0.75 + 0.5
  Hash(cell))`. Elsewhere the mortar: albedo `(0.20, 0.19, 0.18)`, normal `(0, 0, 1)`. `Hash` is integer arithmetic,
  given below, so every GPU gives the same.
- The **grain**: the albedo is multiplied by `1 + 0.3 Grain(p)`, `Grain(p) = 0.5 (sin(π mod(p.x, 2)) +
  sin(π mod(p.y, 2)))`: +1 or -1 at a pixel's centre, 0 on a whole number. Finer than a coarse rate can keep: it is
  how the picture shows the rate.
- The **light**, Blinn-Phong (Lesson 09): `L` to the lamp from `(p, 0)`, `V = (0, 0, 1)`, `H = normalize(L + V)`, each
  unit length; `colour = (moon + max(N . L, 0) x light) x albedo + pow(max(N . H, 0), 32) x light x 0.5`, moonlight
  `moon = (0.16, 0.18, 0.26)`.
- Everything is worked out at one point, the **shading point**: the pixel's centre at 1 x 1, the centre of its
  fragment area at a coarser rate.

## The rates

- The rate image: `R8_UINT`, one texel for each 8 x 8 tile, `ceil(width / 8) x ceil(height / 8)`; usage storage (and
  fragment shading rate attachment when the GPU applies it). The device requires `shaderStorageImageExtendedFormats`:
  a GPU that has it promises storage-image support for `R8_UINT`, so the framework chooses only such a GPU.
- `Source/Shaders/rates.comp`: local size 8 x 8, one invocation a tile. Set 0: binding 0 the rate image, `r8ui`,
  `writeonly uimage2D`; binding 1 the beam, `sampler1D`. A push-constant block `Lamp`: `vec2 foot`, `float height`,
  `float radius` (16 bytes; the same block in `street.frag`). An invocation past the image's size returns.
- A tile's light is the beam at its **brightest point**, the point of its square (8 pixels a side) nearest the lamp's
  foot: the beam never rises as u grows. At least 0.30: 1 x 1; at least 0.04: 2 x 1; less: 2 x 2.
- The code is Vulkan's: `(log2(width) << 2) | log2(height)`: 0, 4 and 5. These three rates are ones every GPU with the
  extension must offer, so none is changed into another.
- Every frame: the rate image from `UNDEFINED` to `GENERAL`, the decision, then the rate image to whoever reads it:
  the street's fragment shader (`GENERAL`, a storage read) or the GPU (`FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`,
  the shading rate attachment read).
- **Emulated** (`street.frag` without `DEVICE_RATES` defined): set 0, binding 0 the rate image, `r8ui`, `readonly
  uimage2D`; binding 1 the beam. Each pixel reads the code of its tile, `imageLoad` at `(x / 8, y / 8)`, decodes the
  width from bits 2 and 3 and the height from bits 0 and 1, and shades at `(floor(gl_FragCoord.xy / size) + 0.5) x
  size`: the areas laid from the target's corner.
- **The GPU's**: `street.frag` compiled with `DEVICE_RATES` defined shades at `gl_FragCoord.xy`, which the
  specification puts at the centre of the fragment. The pipeline: the flag
  `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` and a
  `VkPipelineFragmentShadingRateStateCreateInfoKHR` of 1 x 1, combiners `KEEP` then `REPLACE`; the rendering: a
  `VkRenderingFragmentShadingRateAttachmentInfoKHR` with the rate image's view, its layout, texels of 8 x 8.

## The beam and the hash (given)

```cpp
float Smooth(float e0, float e1, float x)
{
    const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// Bright on the axis, a plateau, then a soft edge; it never rises as u grows, and it is 0 from u = 1 on.
float Beam(float u)
{
    return (1.f - 0.3f * Smooth(0.f, 0.4f, u)) * (1.f - Smooth(0.6f, 1.f, u));
}
```

```glsl
// A number from 0 to 1 for a stone, the same on every GPU: integer arithmetic only.
float Hash(uvec2 cell)
{
    uint h = cell.x * 0x8DA6B343u ^ cell.y * 0xD8163841u;
    h ^= h >> 13;
    h *= 0x5BD1E995u;
    h ^= h >> 15;
    return float(h & 1023u) / 1023.0;
}
```

## Options

| Option | Meaning | Default |
|---|---|---|
| `--vrs auto` or `--vrs emulate` | who applies the rates: the GPU if it can, or always the fragment shader | `auto` |
| `--lamp_x X`, `--lamp_y Y` | the point under the lamp, in pixels | 300, 228 |

Try `--lamp_x 120 --lamp_y 400`: the pool moves, and the tiles at full rate move with it. The checks run with the
defaults.

## The checks (`expected.spec`)

Stage 3, the shader `rates.comp`: **The rates are written into the rate image with imageStore**, and **The decision
asks the rate image's size**.

Stage 5, the picture:

- In the lamp's pool, every pixel is shaded on its own (1 x 1)
- At the edge of the light, two pixels across share one shading (2 x 1)
- In the dark, each 2 x 2 area is shaded once
- In the dark, a stone's pixels are one colour
- A tile the light only touches is decided by its brightest point
- The stone's normal is unit length (Lesson 09)
- The highlight is Blinn's, with the halfway vector (Lesson 09)
- The highlight is the lamp's colour, added after the stone's (Lesson 09)
- The beam comes from its 1D image, u from 0 to 1 (Lesson 48)

Stage 4 catches what changes no pixel here: a barrier missing between the decision and the street, a rate image of
another format than the shaders declare, a beam made as a 2D image or given a 2D view. One thing no check can see:
leaving out `shaderStorageImageExtendedFormats` (enabling it "has no practical effect", the specification says: it
only chooses a GPU that promises the format, and the course's GPU has storage on `R8_UINT` either way). Write it as
above, and check it by reading. The pixels checked in the 2 x 1 and 2 x 2 tiles give the same colour wherever a GPU
starts its fragment areas, which the specification does not say.

## Running it

```
RunApps.bat 102a
```
