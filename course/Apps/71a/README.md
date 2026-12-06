# App 71a: the dropped barrier

Lesson 71, finding a race on purpose. A harbour at dusk is drawn in light, measured by a light meter, a sum over the
whole picture in a tree, and exposed by what the meter read. Four barriers keep the work in order, and the app has an
option, `--mistake`, that leaves one of them out: run with it, the run must show the race. It also uses two older
lessons: [68](../../lessons/68-barriers-stages-access-masks.html) (a barrier between two dispatches, each part right,
and what the validation layer's synchronization checks say when one is missing) and
[58](../../lessons/58-reductions.html) (a tree in shared memory, in two levels, where a missing `barrier()` shows in
the picture).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::LightMeter>(argc, argv)`.
- `Source/LightMeter.hpp` and `Source/LightMeter.cpp`: the class `Apps::LightMeter`, derived from
  `FRG::Framework::App`, named `"LightMeter"` (the log and the capture take that name): its option, its Setup and its
  frames.
- `Source/Shaders/scene.comp`, `Source/Shaders/meter.comp` and `Source/Shaders/expose.comp`: the three passes' shaders.

## What it draws

- The **target**: the framework's, 512 x 512 by default. Every frame it starts in `UNDEFINED`; the app blits the
  picture over all of it (`VK_FILTER_LINEAR`, the picture's 512 x 512 to the target's size) and leaves it in
  `frame.Target().FinalLayout()`.
- **hdr**: an image of the app's own, 512 x 512, `R16G16B16A16_SFLOAT`, storage usage: the scene in light, values above
  1 allowed. **picture**: 512 x 512, `R8G8B8A8_UNORM`, storage and transfer source: what is shown. Both go from
  `UNDEFINED` to `GENERAL` at the start of every frame.
- The **scene** (`Shaders/scene.comp`, groups of 16 x 16, one invocation a pixel, `c` = the pixel's centre, y down):
  - above row 330, the sky: `mix((0.010, 0.014, 0.050), (0.90, 0.36, 0.12), h³)` with `h = c.y / 330`, plus the
    sun's glow `(1.6, 0.7, 0.25) × exp(-d / 40)`, `d` the distance from the sun's centre (300, 236); within 22 pixels
    of it, the sun, `(40, 30, 16)`;
  - the houses, in the sky's rows: pixel (x, y) belongs to house `x / 32` (whole numbers); its roof is at
    `330 - 16 - (Hash(house + 71) % 40)`; where `c.y` is past the roof, the house is `(0.020, 0.016, 0.030)`, and a
    window is lit, `(3.0, 1.9, 0.8)`, where, with `inHouse = (x % 32, 329 - y)`, `inHouse % 8` is 2 to 5 on both axes,
    `inHouse.y > 4`, and `Hash(house × 64 + (inHouse.y / 8) × 4 + inHouse.x / 8) % 3 == 0`;
  - from row 330 down, the sea: `mix((0.20, 0.08, 0.05), (0.006, 0.010, 0.030), sqrt(e))` with
    `e = (c.y - 330) / 182`, plus the sun's path `(5.0, 3.2, 1.4) × exp(-|c.x - 300| / (14 + 60 e)) × ripple × (1 - 0.6 e)`,
    where `ripple` is 1 when `Hash((y / 2) × 977 + (x + 7 y) / 14) % 5 < 2`, in whole numbers, and 0.15 otherwise.
  - `Hash(x)`: `x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`, 32-bit unsigned.
- The **meter** (`Shaders/meter.comp`, one group of 256 invocations along x, a push constant `uint level`): the sum of
  `log(0.0001 + luminance)`, luminance = `dot(light, (0.2126, 0.7152, 0.0722))`, over the picture, in two levels of
  the same tree in shared memory (256 `float`s).
  - Level 0, 256 groups, one a tile of 32 x 32: invocation i of group g sums the 2 x 2 pixels at
    `32 × (g % 16, g / 16) + 2 × (i % 16, i / 16)`; the group's sum goes to `tiles[g]`.
  - Level 1, one group: invocation i takes `tiles[i]`; the sum, divided by 512 x 512, goes to `mean`.
  - The tree: each value into its entry, `barrier()`; then for stride 128, 64, ... 1: the invocations below the stride
    add the entry a stride on to their own, then `barrier()`, outside the `if`. Invocation 0 writes the result.
- The **exposure** (`Shaders/expose.comp`, groups of 16 x 16): `exposure = 0.18 / exp(mean)`; each pixel
  `1 - exp(-exposure × light)`, encoded with the sRGB curve, stored in the picture.
- The **inset**, the meter's view, in the same pass: a black frame 2 pixels wide around (400, 400) to (495, 495), and
  in it 16 x 16 squares of 6 pixels, square (x, y) the grey `exp(tiles[y × 16 + x] / 1024)`, the tile's own mean
  luminance, exposed and encoded as the picture is.

## The frame, and its barriers

Set 0 for all three pipelines: binding 0 hdr (storage image), 1 tiles (a storage buffer of 256 `float`), 2 mean (a
storage buffer of one `float`), 3 picture (storage image). In the shaders, the tiles' block holds a runtime array,
`float sum[]`, not `float sum[256]`: declared `float sum[256]`, the same type as the meter's shared `float part[256]`,
this course's shader compiler (shaderc 2023.8) gave both one type with the buffer's array stride, and the validation
layer (1.4.357) reported an error making the module (`VUID-StandaloneSpirv-None-10684`): the run goes on to its end and
then fails, and stage 4 stops (the lesson's run a27). Another shaderc may keep the two types apart; `float sum[]` is
right with any. In order:

1. hdr and picture to `GENERAL`; the scene's dispatch, 32 x 32 groups.
2. **Barrier "scene"**: compute shader, shader storage write, to compute shader, shader storage read.
3. The meter, level 0: push constant 0, 256 groups.
4. **Barrier "tiles"**: compute shader, shader storage write, to compute shader, shader storage read and write. (The
   meter is one shader for both levels: its code stores to the tiles (level 0) and the mean (level 1) and loads the
   tiles (level 1), chosen at run time by the push constant. The layer reads the instructions, not the push constant,
   so it counts every meter dispatch as reading the tiles and writing both buffers: Lesson 68, Step 4, its case 12.)
5. The meter, level 1: push constant 1, one group.
6. **Barrier "mean"**: compute shader, shader storage write, to compute shader, shader storage read.
7. The exposure, 32 x 32 groups; the picture to `TRANSFER_SRC_OPTIMAL`; the target to `TRANSFER_DST_OPTIMAL`; the
   blit; the target to its final layout; one `Submit`.

The fourth barrier is in the shader: **"tree"**, the `barrier()` at the end of each round of the meter's tree.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--mistake NAME` | the one barrier to leave out: `none`, `scene`, `tiles`, `mean` (the barriers of the frame, by the names above), or `tree` (the meter's shader compiled with the define `DROP_TREE_BARRIER`, which its `#ifndef` around the round's `barrier()` tests) | `none` |

Name each pipeline (`SetDebugName`: "scene", "meter", "expose"), the images and the buffers as above: the validation
layer's messages then say which is which.

## The checks (`expected.spec`)

Stage 3, the meter's shader: **The meter's tree waits at its barriers**.

Stage 5, the picture, with every barrier in place:

- The exposure comes from the whole picture's mean
- The meter's first tile is its own mean
- The tile in the sun's glow is its own mean
- The last tile is measured

## Running it, both ways

```
RunApps.bat 71a
```

`RunApps` runs the app as it is: every barrier in place, all five stages must pass. Then make the races on purpose,
one run each, from the course's folder:

```
Apps\71a\Build\app.exe --mistake scene
shadertool.bat --check-image Apps\71a\Output\LightMeter_frame0000.png --spec Apps\71a\expected.spec
```

The app writes its log, `Apps/71a/Output/LightMeter.log`, and its picture beside
it. The last line it prints, `Finished: ok, exit code 0` or `Finished: FAILED, exit code 1`, gives the exit code; a
validation error makes it 1. In these runs the race is what you want to see: a report from the layer, or a check that
`shadertool` says FAILED, is the race showing. What each run gave on this course's GPU, three times each, the same
every time:

| `--mistake` | Exit code | The layer's report | `shadertool` |
|---|---|---|---|
| `none` | 0 | none | 4 of 4 passing |
| `scene` | 1 | `READ_AFTER_WRITE` at the meter's `vkCmdDispatch`: it reads the hdr image's view (descriptor binding 0) | 4 of 4 passing |
| `tiles` | 1 | two `WRITE_AFTER_WRITE` at level 1's `vkCmdDispatch`: `[tiles]` and `[mean]` | 4 of 4 passing |
| `mean` | 1 | two `READ_AFTER_WRITE` at the exposure's `vkCmdDispatch`: `[mean]` and `[tiles]` | 4 of 4 passing |
| `tree` | 0 | none | 1 of 4 passing: the exposure, the first tile and the sun's glow FAILED |

The layer's reports are the layer's reading of the command buffer, not of what the GPU did: with the same layer (1.4.357
here) and the setting your framework turns on (Lesson 37, Step 14), you should get the same reports on any GPU; another
layer version may report otherwise (Lesson 68, Step 4). The pictures are the GPU's: on this course's GPU the first three
stayed right; on yours they may not, sometimes. The tree's race may show differently on yours, or not at all.
