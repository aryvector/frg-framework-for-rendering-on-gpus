# App 153a: a sunset graded four ways, as one matrix product

Lesson 153, cooperative matrices. A small sunset is graded four ways at once: as shot, teal and orange, faded film and
noir. Every pixel's colour is turned into 16 numbers, its **terms**, and each look is a set of weights on those terms;
so the whole grade of the whole picture is one matrix product, C = A x B, which the GPU does 16 pixels at a time. Where
the GPU offers cooperative matrices (`VK_KHR_cooperative_matrix`), a whole subgroup does each 16 x 16 x 16 product with
one instruction: the **real path**. Where it does not, the subgroup's lanes share the same product out between them: the
**emulated path**. Both are written to draw the same picture, and the same checks judge both. The app also uses two
older lessons: [19](../../lessons/19-subgroups.html) (the subgroup as the unit of work: its size read, never assumed,
every subgroup full) and [49](../../lessons/49-formats-and-their-rules.html) (halves: 16-bit floats, made on the CPU
with `FloatToSmallFloat`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Grade>(argc, argv)`.
- `Source/Grade.hpp` and `Source/Grade.cpp`: the class `Apps::Grade`, derived from `FRG::Framework::App`: its option,
  its Setup and its frames.
- `Source/Shaders/grade_coop.comp`: the real path's product, with cooperative matrices.
- `Source/Shaders/grade.comp`: the emulated path's product, the subgroup's lanes sharing each tile.
- `Source/Shaders/show.comp`: the picture, from the product.

## What it draws

- The **scene**: 256 x 256 pixels, each channel 0 to 1, made on the CPU by the code below (copy it into `Grade.cpp`;
  the checks depend on it to the pixel, and this lesson is not about it).
- The **picture**: an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, usage storage and transfer source, written
  by `show.comp`, then blitted onto the target. Four looks of the scene, 256 x 256 each: look 0, as shot (top left);
  look 1, teal and orange (top right); look 2, faded film (bottom left); look 3, noir (bottom right). Pixel (x, y) of
  look L is at (x + 256 (L % 2), y + 256 (L / 2)), its four channels stored as they are, clamped to 0 to 1.

```cpp
struct Rgb final
{
    float r, g, b;
};
Rgb Mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }

// The sky above the horizon (row 160): a gradient, the sun and its glow, and the hills in front of them.
Rgb Sky(float x, float y)
{
    Rgb c = Mix({0.06f, 0.10f, 0.32f}, {0.98f, 0.52f, 0.22f}, (y / 160.f) * (y / 160.f));
    const float d2   = (x - 176.f) * (x - 176.f) + (y - 112.f) * (y - 112.f);
    const float glow = std::exp(-d2 / 1800.f);
    c = {c.r + 0.55f * glow, c.g + 0.30f * glow, c.b + 0.10f * glow};
    if (d2 < 256.f)
        c = {1.f, 0.94f, 0.78f};
    const float ridge = 128.f + 9.f * std::sin(x * 0.05f) + 5.f * std::sin(x * 0.17f + 1.f);
    if (y > ridge)
        c = Mix({0.20f, 0.11f, 0.22f}, {0.10f, 0.06f, 0.14f}, (y - ridge) / (160.f - ridge));
    return c;
}

// The scene: the sky, and below row 160 the sea, the sky mirrored, darker, in ripples. Each channel 0 to 1.
Rgb Scene(uint32_t x, uint32_t y)
{
    const float fx = float(x), fy = float(y);
    Rgb c;
    if (y < 160u)
        c = Sky(fx, fy);
    else
    {
        const float ripple = 0.8f + 0.2f * std::sin(fy * 1.1f + 3.f * std::sin(fx * 0.06f));
        const Rgb   mirror = Sky(fx, float(319u - y));
        c = {0.6f * ripple * mirror.r, 0.6f * ripple * mirror.g, 0.6f * ripple * mirror.b};
    }
    auto unit = [](float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); };
    return {unit(c.r), unit(c.g), unit(c.b)};
}
```

## The matrices

- **A**, the terms: 65,536 rows of 16 halves, one row a pixel, row `y * 256 + x`. With the pixel's colour (r, g, b)
  and its light `L = 0.2126 r + 0.7152 g + 0.0722 b`, term `4 p + k` is the k-th of (r, g, b, 1) times L to the power
  p, p from 0 to 3: r, g, b, 1, rL, gL, bL, L, rL², gL², bL², L², rL³, gL³, bL³, L³.
- **B**, the looks: 16 x 16 halves, row-major: element (term, 4 x look + channel) at `term * 16 + 4 * look + channel`,
  channel 0 to 3 being red, green, blue and alpha. Every element is 0 but these:

| Look | Its weights |
|---|---|
| every look | alpha: 1 on term 3 |
| 0, as shot | 1 on terms 0, 1, 2 for red, green, blue |
| 1, teal and orange | channel c: 1 on term c; `teal[c]` on term 3; `orange[c] - teal[c]` on term 7; teal (-0.12, 0.03, 0.14), orange (0.18, 0.00, -0.16) |
| 2, faded film | channel c: `lift[c]` on term 3; `gain[c]` on term c; -0.15 on term 8 + c; lift (0.10, 0.07, 0.12), gain (0.85, 0.82, 0.62) |
| 3, noir | channel c: `3 tint[c]` on term 11, `-2 tint[c]` on term 15; tint (0.92, 0.97, 1.05) |

- Every half is made with `Formats::FloatToSmallFloat(value, 5, 10, true)` (Lesson 49): 1 sign bit, 5 exponent bits,
  10 fraction bits, rounded to the nearest.
- **C**, the graded colours: 65,536 rows of 16 floats, row-major, written by the product, read by `show.comp`; pixel
  (x, y) of look L is row `y * 256 + x`, columns `4 L` to `4 L + 3`. A and B are host buffers (Lesson 15's
  `HostBuffer`); C is a buffer of the app's own, usage storage.

## The two paths

- The device: compute; `storageBuffer16BitAccess` and `computeFullSubgroups` required; the extension
  `VK_KHR_cooperative_matrix`, and `cooperativeMatrix`, `shaderFloat16` and `vulkanMemoryModel`, optional (a GPU
  without them is still chosen).
- `grade_coop.comp` is compiled (`Shaders::LoadShaderCode`) on every GPU, before anything else is decided, and its
  size logged: `grade_coop.comp compiled: N words`. A mistake in it stops the run on any GPU.
- The **real path** is taken when all of these hold, and the app logs
  `path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`: `--emulated` not given; the
  extension and the three optional features enabled; `cooperativeMatrixSupportedStages` (read with
  `vkGetPhysicalDeviceProperties2`) includes the compute stage; and `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR`
  (found with `vkGetInstanceProcAddr`) lists M = N = K = 16, A and B `FLOAT16`, C and the result `FLOAT32`, subgroup
  scope. Log every shape it lists: `offered: 16 x 16 x 16, A fp16, B fp16, C fp32, result fp32, subgroup scope`.
- Otherwise the **emulated path**, logged `path: emulated, ` and the first reason, in this order:
  `--emulated asked for it`; `this GPU does not offer VK_KHR_cooperative_matrix`;
  `this GPU lacks cooperativeMatrix, shaderFloat16 or vulkanMemoryModel`;
  `this GPU has no cooperative matrices in compute shaders`;
  `this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`.

## The shaders

- Both products: local size 64. Set 0: binding 0 A (`float16_t`), binding 1 B (`float16_t`), binding 2 C (`float`),
  each a `std430` storage buffer. **One tile of 16 rows a subgroup**: the tile is `gl_WorkGroupID.x * gl_NumSubgroups
  + gl_SubgroupID`, and a subgroup whose tile is 4,096 or more returns at once.
- `grade_coop.comp`: the tile of A from element `tile * 256`, B from element 0, each 16 elements a row, row-major, as
  cooperative matrices of subgroup scope (`coopMatLoad`); an accumulator of floats from 0; one `coopMatMulAdd`; the
  accumulator stored at C's element `tile * 256`, 16 a row, row-major (`coopMatStore`).
- `grade.comp`: lane `i` of the subgroup takes the tile's elements `i`, `i + S`, `i + 2S`, ..., with S the subgroup's
  size, `gl_SubgroupSize`; element e is row `16 tile + e / 16`, column `e % 16`, the sum over k of
  `float(A's (row, k)) * float(B's (k, column))`, in `float`.
- `show.comp`: local size 16 x 16, one invocation a pixel of the picture. Set 0: binding 0 C, binding 1 the picture,
  `rgba8`, `writeonly image2D`.

## The C++ side

- The subgroups, read with `vkGetPhysicalDeviceProperties2` (`VkPhysicalDeviceSubgroupProperties` and
  `VkPhysicalDeviceSubgroupSizeControlProperties`): compute must be among the subgroup stages, and `maxSubgroupSize`
  at most 64 (else the run fails: a group of 64 would not hold whole subgroups). Logged:
  `subgroups: 8 lanes, between 8 and 8; 512 groups of 64 for 4096 tiles`.
- The groups: every group of 64 holds at least `64 / maxSubgroupSize` subgroups, each a tile:
  `4096 / (64 / maxSubgroupSize)` groups.
- The product's pipeline: from `grade_coop.comp` on the real path, else `grade.comp`, with the stage flag
  `VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT`: every subgroup full, so that `gl_SubgroupSize` lanes are
  really there.
- One frame, one command buffer: the product; a barrier from its writes to `show.comp`'s reads; the picture from
  `UNDEFINED` to `GENERAL`; `show.comp`, 32 x 32 groups; the picture to `TRANSFER_SRC_OPTIMAL`; the target from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit, nearest, to the target's size; the target to its final layout; one
  `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--emulated` | take the emulated path even on a GPU that offers cooperative matrices | off |

On a GPU with cooperative matrices, run it twice, with and without `--emulated`, and compare the two pictures: they
should be the same. The checks run without it.

## The checks (`expected.spec`)

Stage 3, the shader `grade_coop.comp`: **The tiles are loaded by the whole subgroup**, **Each tile is graded by one
multiply-add**, **The graded tile is stored by the whole subgroup**.

Stage 5, the picture, at the default size:

- As shot: the sky arrives as halves, unchanged
- Every subgroup grades its own tile, every lane its share
- Teal and orange: the hills' shadows turn teal
- Teal and orange: the glow turns orange
- Faded film: the blacks are lifted
- Noir: the S-curve of the light, a cold grey

Stage 4 is where a missing feature or barrier shows: RunApps runs the app with validation and synchronization
validation on, and stops on any validation error or hazard.

## Running it

```
RunApps.bat 153a
```

The course's GPU (lavapipe) has no cooperative matrices: there the app takes the emulated path, and
`grade_coop.comp` is compiled and checked at stage 3 but never run. Your GPU, if it offers the shape, takes the real
path: open `Apps/153a/Output/RunApps/Grade.log` to see which path ran and the shapes your GPU offered.
