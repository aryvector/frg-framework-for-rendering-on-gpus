# App 102b: a foveated mandala

Lesson 102, variable rate shading. Three rings of petals over a deep blue ground, drawn at four samples a pixel and
resolved into the target, and shaded the way a headset shades what the eye looks at: at full rate in the middle, 2 x 1
in a ring around it, 2 x 2 outside. The rates are a rate image made once, on the CPU, from each tile's distance to the
centre. It also uses two older lessons: [45](../../lessons/45-multisampling-and-resolve.html) (four samples a pixel,
averaged into the target when the rendering ends, so the petals' edges are smooth) and
[32](../../lessons/32-push-descriptors-dynamic-offsets-and-descriptor-copies.html) (dynamic offsets: the ground and
the three rings are four slices of one uniform buffer, and one set is bound four times, each draw with its own
offset).

**Two paths, one picture.** As in App A: where the GPU offers `VK_KHR_fragment_shading_rate` with
`attachmentFragmentShadingRate` and takes a rate image of 8 x 8 tiles, the GPU applies the rate image; elsewhere the
fragment shader emulates it. The app logs which. The checks read only what the Vulkan specification pins down, so
both pass them. The course's GPU (lavapipe) has no such extension: everything here was run with the rates emulated.
**The GPU's path was not run here.** Run `RunApps.bat 102` on your own GPU: the log should say `rates: applied by the
GPU`, and the same checks should pass. `--vrs emulate` runs the emulation on any GPU.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Mandala>(argc, argv)`.
- `Source/Mandala.hpp` and `Source/Mandala.cpp`: the class `Apps::Mandala`, derived from `FRG::Framework::App`: its
  option, its Setup and its frame.
- `Source/Shaders/petal.vert` and `Source/Shaders/petal.frag`: the ground and the petals.

## What it draws

- The target is 512 x 512 by default; its centre `c = (width / 2, height / 2)`, (256, 256).
- Four **slices**, drawn in this order, each over the ones before (no depth test):

| Slice | What | Colour | Petals | From, to (pixels from c) | Turned |
|---|---|---|---|---|---|
| 0 | the ground: one triangle over the target | (0.05, 0.10, 0.28) | 0 | | |
| 1 | the outer ring, red | (0.86, 0.30, 0.32) | 12 | 120, 232 | 0 |
| 2 | the middle ring, gold | (0.96, 0.72, 0.26) | 12 | 70, 170 | π / 12 |
| 3 | the inner ring, teal | (0.36, 0.78, 0.86) | 8 | 14, 96 | 0 |

- A **petal** i of a ring of n petals: its middle line at the angle `turn + 2π i / n`, measured from straight up,
  clockwise (a point at radius r and angle a is `c + r (sin a, -cos a)`). Twelve slices along it, t from 0 to 1 from
  the inner radius to the outer, two triangles each, 72 vertices; at t its half width is the angle `0.5 x (2π / n) x
  0.92 x sin(π t)`. One instance a petal.
- The **colour** at the shading point p (the pixel's centre, or its fragment area's centre at a coarser rate), with
  `d = p - c`, `r = length(d)`: the ground, `colour x (1.6 - r / 300)`; a petal, `colour x (0.55 + 0.45 (1 - side²)) x
  (0.8 + 0.2 t)`, where `side` is how far p is from the petal's middle line, as a share of its half width there (at
  most 1), and t is `(r - from) / (to - from)`, clamped to 0 to 1. Every value then times `1 + 0.3 Grain(p)`,
  `Grain(p) = 0.5 (sin(π mod(p.x, 2)) + sin(π mod(p.y, 2)))`: +1 or -1 at a pixel's centre, 0 on a whole number. No
  input is interpolated: everything comes from p.
- **Four samples** a pixel: a colour image of the target's size and format, 4 samples, usage colour attachment;
  `Rasterizer::ChooseSampleCount` must give 4. The rendering clears it and resolves it into the target with
  `VK_RESOLVE_MODE_AVERAGE_BIT` (`Rasterizer::MakeResolvingColorAttachment`).

## The rates

- The rate image: `R8_UINT`, `ceil(width / 8) x ceil(height / 8)`, made once in Setup: a tile whose centre is nearer
  c than 100 pixels is 1 x 1, nearer than 180 is 2 x 1, the rest 2 x 2, each as Vulkan's code
  `(log2(width) << 2) | log2(height)`. Log `rate image: 64 x 64 tiles, A at 1 x 1, B at 2 x 1, C at 2 x 2`. Uploaded
  through a staging buffer with one copy, then left in the layout its reader needs: `SHADER_READ_ONLY_OPTIMAL` for the
  emulation, `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` for the GPU. Its usage: `TRANSFER_DST` and `SAMPLED` on
  both paths, and `FRAGMENT_SHADING_RATE_ATTACHMENT` as well for the GPU (`SAMPLED` stays there because the
  framework's `Image` makes a view only for a usage that has one of its six, Lesson 26, and the rendering needs the
  view). At four samples these three rates are ones
  every GPU with the extension must offer.
- **Emulated** (`petal.frag` without `DEVICE_RATES` defined): set 0, binding 1 the rate image, a `usampler2D` (a
  sampler of nearest filtering); each pixel reads its tile's code with `texelFetch` at `(x / 8, y / 8)` and shades at
  `(floor(gl_FragCoord.xy / size) + 0.5) x size`.
- **The GPU's**: `petal.frag` compiled with `DEVICE_RATES` defined shades at `gl_FragCoord.xy`; the pipeline and the
  rendering as in App A (the flag, the pipeline's rate 1 x 1 with combiners `KEEP` then `REPLACE`, the rate image's
  view as the rendering's shading rate attachment, texels of 8 x 8).

## The slices and the set

- One uniform buffer of four slices, `struct Slice { vec4 colour; vec4 shape; }` (32 bytes in std140; shape: petals,
  from, to, turn), each slice `DynamicStride(32, minUniformBufferOffsetAlignment)` bytes after the one before.
- Set 0, binding 0: the slice, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`, for the vertex and fragment stages,
  written once with a range of one slice. Binding 1 (the emulation's): the rate image. Every offset is checked with
  `ValidateDynamicOffsets` in Setup.
- A push-constant block of `vec2 centre` (8 bytes, vertex and fragment stages): c.
- Each draw k binds the set with the one offset `k x stride`: draw 0 three vertices, the others 72 vertices and one
  instance a petal.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--vrs auto` or `--vrs emulate` | who applies the rates: the GPU if it can, or always the fragment shader | `auto` |

The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader `petal.frag`: **The emulation reads its tile's rate with texelFetch**.

Stage 5, the picture:

- In the middle, every pixel is shaded on its own (1 x 1)
- In the middle ring, two pixels across share one shading (2 x 1)
- Outside, each 2 x 2 area is shaded once
- A petal's edge is a blend of its samples (Lesson 45)
- The inner ring is drawn with its own slice: teal, 8 petals (Lesson 32)
- The middle ring is drawn with its own slice: gold, 12 petals (Lesson 32)
- The outer ring is drawn with its own slice: red, 12 petals (Lesson 32)

Stage 4 catches a pipeline and a colour image of different sample counts, a resolve that takes sample 0 (not allowed
for a colour format that is not an integer one), a slice written with the whole buffer as its range, and a plain
uniform buffer bound with an offset (`ValidateDynamicOffsets` stops Setup). Two things no check can see here: the stride (both the course's GPU and the learner's
align uniform offsets to 16 bytes, and a slice is 32), and sample shading, which a GPU that applies the rates must
answer with full rate everywhere (the specification's rule) while the emulation does not know it is on. Write both as
above and check them by reading.

## Running it

```
RunApps.bat 102b
```
