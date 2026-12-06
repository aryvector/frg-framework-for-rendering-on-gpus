# App 57a: a starfield, with a glow

Lesson 57, workgroups and shared memory. One compute pass makes a small sky of stars; a second samples it at every
pixel of the picture and blurs it through tiles in shared memory, each group's tile with a halo around it, and adds
the blur back as a glow. It also uses two older lessons:
[28](../../lessons/28-samplers-and-filtering.html) (the sky sampled with linear filtering, at each pixel's centre,
clamped at its edges) and [26](../../lessons/26-images-and-layouts.html) (the barrier between the two passes: the sky
in the layout each pass expects, and the second pass waiting for the first).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Starfield>(argc, argv)`.
- `Source/Starfield.hpp` and `Source/Starfield.cpp`: the class `Apps::Starfield`, derived from
  `FRG::Framework::App`: its options, its Setup and its frames.
- `Source/Shaders/sky.comp` and `Source/Shaders/glow.comp`: the two passes' shaders.

## What it draws

- The **sky**: an image of the app's own, 128 x 128, `R8G8B8A8_UNORM`, usage storage and sampled, written by
  `sky.comp`. Black, alpha 1, but where there is a star.
- The **random stars**: texel (x, y) holds a star when `Hash(x + 128 y + 16384 seed) % 1000` is less than `--stars`
  (12). Its brightness is `0.2 + 0.8 u²`, with `u` the hash's bits 10 to 17 (`(h >> 10) & 255`) over 255; its tint,
  by the hash's bits 18 and 19 (`(h >> 18) & 3`): 0 blue-white (0.7, 0.8, 1.0), 1 white (1, 1, 1), 2 pale yellow
  (1.0, 0.92, 0.7), 3 orange (1.0, 0.7, 0.45). Its colour is the tint times the brightness.
- `Hash` is the PCG hash (Jarzynski and Olano, 2020), in 32-bit unsigned arithmetic:
  `state = v * 747796405 + 2891336453; word = ((state >> ((state >> 28) + 4)) ^ state) * 277803737;
  return (word >> 22) ^ word`.
- The **four fixed stars**, in every sky, whatever the seed: white (1, 1, 1) at texel (14, 50), pale yellow
  (1.0, 0.85, 0.6) at (15, 70), blue-white (0.6, 0.8, 1.0) at (19, 83), white at (127, 76), on the sky's right edge.
  The checks read around them.
- The **picture**: an image of the app's own, the target's size (512 x 512 by default), `R8G8B8A8_UNORM`, usage
  storage and transfer source, written by `glow.comp`, then blitted onto the target pixel for pixel. Why not write the
  target: with `--window` it is a swapchain image, `B8G8R8A8_UNORM`, made without storage usage; the blit converts.
- Pixel (x, y) of the picture is the **night** + the **sharp** sky + `--glow` (4) × the **blur**, each channel stored
  as it is (values above 1 store as 1):
  - the night: from (4, 6, 20) at the top row to (24, 12, 44) at the bottom row, over 255, mixed by y / (height - 1);
  - the sharp sky: the sky sampled at the pixel's centre, `((x + 0.5) / width, (y + 0.5) / height)`, with a sampler
    of linear filtering and the address mode clamp to edge, at mip level 0 (`textureLod`);
  - the blur: the average of the sharp sky over the 13 x 13 pixels from (x - 6, y - 6) to (x + 6, y + 6), pixels past
    the picture's edge included (the sampler clamps them).

## The shaders and the app

- `Source/Shaders/sky.comp`: local size 8 x 8, one invocation a texel. Set 0, binding 0: the sky, `rgba8`,
  `writeonly image2D`. A push-constant block of `uint seed`, `uint stars`, `float glow` (12 bytes; the same block in
  both shaders).
- `Source/Shaders/glow.comp`: local size 16 x 16, one invocation a pixel. Set 0, binding 0: the sky, a `sampler2D`;
  binding 1: the picture, `rgba8`, `writeonly image2D`; the same push constants. The **tile**: `shared vec4 tile[784]`,
  28 x 28 entries, row after row, 12544 bytes: the group's 16 x 16 pixels and a **halo** of 6 on every side, the
  corners included. Entry (i, j) is the sharp sky at the pixel (16 gx - 6 + i, 16 gy - 6 + j), for the group
  (gx, gy). The group's 256 invocations fill the 784 entries together, invocation k the entries k, k + 256, k + 512
  and k + 768 (when below 784): one sample an entry. Then `barrier()`, where every invocation of the group reaches it.
  Then each invocation reads its 169 entries from the tile, and its own: no sampling after the barrier.
- An invocation past the picture's edge returns after the barrier, never before it.
- The C++ side: `Settings`, a struct of the same three fields (`uint32_t`, `uint32_t`, `float`); both pipelines with
  a push-constant range of its size, for the compute stage. The sampler: `Resources::SamplerBuilder`, linear, clamp to
  edge (the builder's default address mode is repeat). The groups: `DispatchFor` of 128 x 128 for 8 x 8, 16 x 16; of
  the target's size for 16 x 16, 32 x 32; `ValidateDispatch` and `SharedMemoryFits` of 12544 bytes, before anything is
  recorded (Lesson 55).
- One frame, one command buffer: the sky from `UNDEFINED` to `GENERAL`; the sky pass; the sky from `GENERAL` to
  `SHADER_READ_ONLY_OPTIMAL`, the barrier between the passes; the picture from `UNDEFINED` to `GENERAL`; the glow pass;
  the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target
  to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed S` | which random stars the sky has | 57 |
| `--stars N` | random stars in a thousand texels | 12 |
| `--glow G` | how strongly the blur is added: 0 for none | 4 |

Try `--seed 3 --stars 30`, or `--glow 0` to see the sharp sky alone. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader `glow.comp`: **The tile is whole before anyone reads it**, and **The tile is filled by sampling
the sky**.

Stage 5, the picture, at the default size and options:

- The sky is filtered, from each pixel's centre
- A star glows six pixels around it
- The glow crosses into the next group
- The glow reaches round a group's corner
- Past the sky's edge is its edge, not the far side

Stage 4 is where a layout or a barrier done wrong shows: RunApps runs the app with validation and synchronization
validation on, and stops on any validation error or synchronization hazard (layer 1.3.275 names one
`SYNC-HAZARD-...`, layer 1.4.357 writes `... hazard detected`). On the course's GPU none of those mistakes changes a
pixel. The return after the barrier cannot be checked either: at 512 x 512 no invocation is past the edge, and at
500 wide the return before the barrier gave the same picture here. Write it after the barrier anyway, and check it by
reading.

## Running it

```
RunApps.bat 57a
```
