# App 153b: a tiny neural upscaler

Lesson 153, cooperative matrices. A tiny neural network makes a 64 x 64 picture four times larger. Each low-resolution
pixel's 4 x 4 neighbourhood goes in, 16 numbers; 16 hidden units, each a weighted sum of them with negatives cut to 0 (a
ReLU); and 16 numbers come out, the pixel's own 4 x 4 block at four times the size. For a row of 64 pixels, each layer
is one matrix product, 64 x 16 times 16 x 16: four tiles of 16 x 16 x 16, which the GPU's cooperative matrices do one
instruction a tile where it offers them (the **real path**), and the group's invocations share out where it does not
(the **emulated path**). Both are written to draw the same picture; the same checks judge both. The app also uses two
older lessons: [57](../../lessons/57-workgroups-and-shared-memory.html) (the row's inputs and its hidden layer kept in
shared memory, a barrier between writing and reading them) and [58](../../lessons/58-reductions.html) (each row's error
against the truth added up by a tree in shared memory, then the rows' sums added up again for the whole picture).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Upscaler>(argc, argv)`.
- `Source/Upscaler.hpp` and `Source/Upscaler.cpp`: the class `Apps::Upscaler`, derived from
  `FRG::Framework::App`: its option, its Setup and its frames.
- `Source/Weights.hpp`: the network's weights, given below: copy it as it is.
- `Source/Shaders/upscale.comp`: the emulated path: both layers, and each row's errors.
- `Source/Shaders/upscale_coop.comp`: the real path: the same, its two products with cooperative matrices.
- `Source/Shaders/show.comp`: the picture.

## What it draws

- The **truth**: 256 x 256 floats, grey, made on the CPU by `Truth` below (copy it into `Upscaler.cpp`): a ring, a
  disc, a diamond and a patch of stripes, 0.12 outside them and 0.92 inside, each edge anti-aliased over one pixel.
- The **input**: 64 x 64 floats, pixel (x, y) the mean of the truth's 4 x 4 block from (4x, 4y): what the network sees.
- The **picture**: an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, usage storage and transfer source, written
  by `show.comp`, then blitted onto the target. Four panels of 256 x 256: the input, each pixel a 4 x 4 block (top
  left); the network's (top right); the truth (bottom left); the **errors** (bottom right). Grey values are stored as
  they are, clamped to 0 to 1, alpha 1.
- The errors panel, background (0.06, 0.07, 0.1): for low-resolution row r, line `3 r` is the nearest pixel's bar,
  amber (1.0, 0.6, 0.15), and line `3 r + 1` the network's, cyan (0.2, 0.85, 1.0); line `3 r + 2` is a gap. Lines 200
  to 223 are the nearest pixel's bar over the whole picture, lines 230 to 253 the network's. A bar is lit from the
  panel's left edge for 1,000 pixels a unit of root-mean-square error: pixel x of the panel is lit when
  `x < 1000 * sqrt(sum / count)`, the sum of the squared errors over `count` pixels (1,024 a row, 65,536 in all). The
  **nearest pixel's** error is that of the top-left panel: each input pixel taken for all 16 of its block.

```cpp
// Coverage of a pixel by a shape, from its signed distance (negative inside): anti-aliased over one pixel.
float Cover(float distance) { return std::clamp(0.5f - distance, 0.f, 1.f); }

// The truth, 256 x 256, grey: a ring, a disc, a diamond and a patch of stripes, 0.12 outside them and 0.92 inside.
float Truth(uint32_t x, uint32_t y)
{
    const float px = float(x) + 0.5f, py = float(y) + 0.5f;
    float c = Cover(std::abs(std::hypot(px - 78.f, py - 80.f) - 48.f) - 5.f);
    c = std::max(c, Cover(std::hypot(px - 190.f, py - 66.f) - 34.f));
    c = std::max(c, Cover((std::abs(px - 186.f) + std::abs(py - 186.f) - 48.f) * 0.70710678f));
    const float t       = (px * 0.8660254f + py * 0.5f) / 14.f;
    const float stripes = std::abs(t - std::floor(t) - 0.5f) * 14.f - 3.f;
    const float patch   = std::max(std::abs(px - 64.f) - 48.f, std::abs(py - 190.f) - 48.f);
    c = std::max(c, Cover(std::max(stripes, patch)));
    return 0.12f + 0.8f * c;
}
```

## The network

- **Inputs**: for low-resolution pixel (x, y), input `k` (0 to 15) is the input picture at
  `(x + k % 4 - 1, y + k / 4 - 1)`, each coordinate clamped to 0 to 63: offsets -1 to 2, row by row.
- **Layer 1**: hidden unit j is `max(sum over k of input k * kLayer1[k * 16 + j], 0)`, then rounded to a half.
- **Layer 2**: output s is the sum over j of hidden j times `kLayer2[j * 16 + s]`: the pixel at
  `(4x + s % 4, 4y + s / 4)` of the upscaled picture.
- The weights are halves (`uint16_t` bit patterns), row-major, given here. They were trained by the course's
  maintainer with numpy on random shapes of the kinds the truth has, each 4 x 4 block averaged as the input is
  (`lessons/renders/153/train153.py`); the app does not train.

```cpp
// Source/Weights.hpp: the tiny upscaler's weights, as halves. Layer 1: row k is input k, column j hidden unit j.
// Layer 2: row j is hidden unit j, column s output s.
#pragma once

#include <Common/Std.hpp>   // uint16_t

namespace Apps
{

inline constexpr uint16_t kLayer1[256] = {
    0x2370, 0xb032, 0xac43, 0xb351, 0xb062, 0x1581, 0xae36, 0x29c6, 0xb401, 0xa926, 0x2f33, 0xb125, 0x2d6e, 0xb610, 0x180a, 0x2503,
    0x3492, 0x3803, 0x373f, 0x39bc, 0x327e, 0x9719, 0xab01, 0xb57e, 0xb69d, 0xb0db, 0xaca4, 0x3529, 0x28c9, 0x334c, 0x39ed, 0x36b7,
    0xba1a, 0xafc0, 0xb0f3, 0x341c, 0xb815, 0x1786, 0x2ff0, 0x357a, 0xac28, 0xb586, 0xb85f, 0xb8fc, 0x3526, 0x374f, 0x2cd2, 0xadc5,
    0x9efd, 0x2085, 0xb053, 0x30d6, 0xac73, 0x0605, 0xaf6d, 0xadea, 0xa8c1, 0xac9c, 0xb0ed, 0xab79, 0xab9b, 0x309a, 0x30c9, 0x2fd7,
    0x383d, 0x3693, 0xb874, 0x39e3, 0x393c, 0x968d, 0xb354, 0xacc4, 0x3517, 0xb623, 0xb915, 0x3c13, 0xb7ab, 0x2c95, 0x3444, 0xb53a,
    0x3afc, 0x3d25, 0x3d35, 0x3485, 0x3d80, 0x3c00, 0x3c85, 0x3305, 0x3d99, 0x3cc8, 0x3955, 0x35d5, 0xa964, 0x3291, 0xb90a, 0xba0d,
    0x290a, 0xac8e, 0x354a, 0xb655, 0xb437, 0x9780, 0x3b68, 0x3c7e, 0xad35, 0x3237, 0x3471, 0xb010, 0x3452, 0xb730, 0xb22f, 0x2de1,
    0x29b3, 0xadef, 0xa33c, 0xb72b, 0x2ac6, 0x120c, 0xafe1, 0xac29, 0x2e77, 0x3168, 0x34c5, 0x285a, 0xa443, 0xb435, 0xb438, 0xb016,
    0x30fa, 0xb4d8, 0x2a2d, 0xb922, 0x2262, 0x8a73, 0xb61f, 0xb829, 0x31f3, 0x2eb6, 0x359a, 0x31be, 0x36f9, 0x352d, 0x2e7f, 0x3916,
    0xb995, 0xb851, 0xb416, 0xb595, 0x28f0, 0x171c, 0x34b7, 0x36dd, 0x3540, 0x3818, 0x38c6, 0x3482, 0x3551, 0x33cd, 0xb73b, 0x32b2,
    0x2fc1, 0xa64f, 0xb4ad, 0x9702, 0xaabe, 0x91cd, 0x29f3, 0x30c1, 0x2b93, 0x2cb5, 0x2a4a, 0xadc5, 0xba43, 0xb01a, 0xb5ae, 0x2dcb,
    0x2dc5, 0xa216, 0x2979, 0x32a4, 0x2e9e, 0x8f80, 0xaed3, 0xb105, 0xb1f5, 0xb03b, 0xb08f, 0x316c, 0xb39b, 0xb418, 0x341d, 0x21e2,
    0x1cf5, 0x2dd4, 0x2843, 0x3099, 0xa76a, 0x918a, 0xa8f2, 0xb0a5, 0xb178, 0xad17, 0xad0b, 0xadff, 0xb12e, 0xb574, 0x20eb, 0xb174,
    0xaf0e, 0xa82d, 0x20d5, 0x2aaf, 0xacfa, 0x118b, 0x991c, 0x2c31, 0xb12e, 0xb325, 0xb48f, 0xb108, 0x37c1, 0x3845, 0x338b, 0x2231,
    0x25a4, 0x2f6a, 0x1d8f, 0x3441, 0xad93, 0x0089, 0xab57, 0xae91, 0x1fc8, 0xacb7, 0xa98d, 0xaec5, 0x332c, 0x31a0, 0x3801, 0x363c,
    0xad96, 0xb0b5, 0xac20, 0xb207, 0xae09, 0x09d4, 0xae43, 0xae84, 0xaf5f, 0xac13, 0xa4a1, 0xb01d, 0x2622, 0x1899, 0x2812, 0x3457,
};
inline constexpr uint16_t kLayer2[256] = {
    0xb5f1, 0xb5f6, 0xb2ac, 0xa9b6, 0xb4b3, 0xb0fd, 0x315b, 0x3607, 0xb3d4, 0x1ff8, 0x3627, 0x38a7, 0xb500, 0xaf5c, 0x324b, 0x3683,
    0x3c6a, 0x3bde, 0x3931, 0x34c3, 0x389e, 0x369e, 0x2d47, 0xb00e, 0xb2b9, 0xb63d, 0xb804, 0xb719, 0xb8f8, 0xb9b3, 0xb916, 0xb715,
    0xb783, 0xad28, 0x33d0, 0x3585, 0xb53f, 0xad74, 0x2dd0, 0x2f5e, 0x3002, 0x3086, 0xa371, 0xb1e2, 0x370f, 0x33d6, 0xb097, 0xb72e,
    0xb7b5, 0xb856, 0xb757, 0xb52f, 0xb5a8, 0xb592, 0xb2aa, 0xaecd, 0x2c04, 0x3232, 0x34a4, 0x3421, 0x35e4, 0x3865, 0x38bc, 0x37d9,
    0x3621, 0x330d, 0xb64a, 0xbb32, 0x3ae7, 0x3938, 0xb224, 0xbad9, 0x3af0, 0x38da, 0xb2c2, 0xba16, 0x35ee, 0x32b3, 0xb46c, 0xb876,
    0x3c15, 0x3bf4, 0x3c45, 0x3c1a, 0x3b15, 0x3bb6, 0x3c75, 0x3c2b, 0x3b01, 0x3bf8, 0x3c5d, 0x3b8b, 0x3c0d, 0x3c40, 0x3c05, 0x3a77,
    0xb78b, 0xb52a, 0x30aa, 0x3a18, 0xb79d, 0xb53c, 0x346b, 0x3b9f, 0xb900, 0xb72c, 0x33f6, 0x3b4e, 0xba32, 0xb88b, 0x2fae, 0x39a3,
    0x362b, 0x3411, 0xac40, 0xb5fb, 0x36ba, 0x3419, 0xb229, 0xb850, 0x3719, 0x336e, 0xb465, 0xb893, 0x3683, 0x32a5, 0xb325, 0xb6c6,
    0xb945, 0xb778, 0xb05a, 0x32a4, 0xafc2, 0xad8d, 0x24a9, 0x3168, 0x365b, 0x3317, 0x2885, 0xa969, 0x388b, 0x33ca, 0xac60, 0xb3e4,
    0xae10, 0xb51e, 0xb8f0, 0xbc2a, 0xb7cb, 0xb5ad, 0xb43a, 0xb7ab, 0xb7d1, 0x3086, 0x38ea, 0x3817, 0xaf89, 0x39c4, 0x3cac, 0x3c06,
    0x36e4, 0x384e, 0x381f, 0x37fe, 0x363c, 0x359b, 0x31c1, 0x303e, 0x2c15, 0xb2ae, 0xb742, 0xb67b, 0xb3b2, 0xb892, 0xb977, 0xb7d8,
    0x29c2, 0xa87a, 0x31eb, 0x36d6, 0xb570, 0xb754, 0xaf26, 0x3453, 0xb4f2, 0xb6a8, 0xada5, 0x336c, 0x302b, 0x2729, 0x314a, 0x3460,
    0xac20, 0xb441, 0xb58f, 0xb41a, 0xac09, 0xb12c, 0xb19e, 0xad67, 0x286f, 0x2caa, 0x2fcd, 0x3134, 0x3177, 0x3451, 0x34e7, 0x342b,
    0x31ae, 0x3510, 0x353a, 0x3209, 0x2df6, 0x31ec, 0x31f9, 0x2c34, 0xb033, 0xaf59, 0xae08, 0xb009, 0xb497, 0xb515, 0xb44e, 0xb2a8,
    0x33b1, 0x347d, 0x349f, 0x3486, 0x3225, 0x3221, 0x30e7, 0x2f6b, 0xa1cf, 0xad5b, 0xb05a, 0xb0da, 0xb39b, 0xb570, 0xb62b, 0xb636,
    0xb181, 0xb15a, 0xb14c, 0xb090, 0xafb2, 0xb000, 0xb057, 0xae23, 0x2add, 0x2b16, 0x2885, 0x2c66, 0x3322, 0x3350, 0x32f8, 0x340c,
};

} // namespace Apps
```

## The buffers

Host buffers (Lesson 15's `HostBuffer`), usage storage: the input (4,096 floats), the truth (65,536 floats), layer 1
and layer 2 (256 halves each), the upscaled picture (4,096 rows of 16 floats, row `y * 64 + x` the block of
low-resolution pixel (x, y), zeros at first), and the errors (64 pairs of floats, zeros at first).

## The shaders

- `upscale.comp` and `upscale_coop.comp`: local size 64, one group a low-resolution row (`gl_WorkGroupID.x`), one
  invocation a pixel of it (`gl_LocalInvocationID.x`). Set 0, each a `std430` storage buffer: binding 0 the input,
  1 the truth, 2 layer 1 (`float16_t`), 3 layer 2 (`float16_t`), 4 the upscaled picture, 5 the errors (`vec2`).
  Shared memory: `float16_t inputs[64 * 16]` (row i is pixel i's inputs), `float16_t hidden[64 * 16]`,
  `float outputs[64 * 16]`, `vec2 tree[64]`. In this order, with `barrier()` between the steps:
  1. Each invocation writes its own pixel's 16 inputs, as halves, to its row of `inputs`.
  2. Layer 1 into `hidden`, with the ReLU, as halves.
  3. Layer 2 into `outputs`.
  4. Each invocation copies its row of `outputs` to the upscaled picture, and adds up its squared errors against the
     truth's 16 pixels: the network's, and the input pixel's own value's (the nearest pixel's), into a `vec2`.
  5. The **tree**: each invocation's pair into `tree`; the stride halves from 32 to 1, `tree[i] += tree[i + stride]`
     for i below the stride, a barrier after every step, reached by every invocation; invocation 0 writes `tree[0]`
     to the row's errors.
- In `upscale.comp`, invocation i computes the elements `i`, `i + 64`, ..., `i + 960` of each 64 x 16 product:
  element e is row `e / 16`, column `e % 16`. In `upscale_coop.comp`, the row's 64 pixels are four tiles of 16 rows,
  shared out by subgroup: tile t from `gl_SubgroupID` while below 4, stepping by `gl_NumSubgroups`; each product
  loads the tile (`inputs` or `hidden`, from element `256 t`) and the layer (from element 0) as cooperative matrices,
  16 elements a row, row-major, an accumulator of floats from 0, one `coopMatMulAdd`, and stores the accumulator into
  `outputs` at element `256 t`. Layer 1's result goes through `outputs`, and step 2 then turns it into `hidden` with
  the ReLU, after a barrier.
- `show.comp`: local size 16 x 16, one invocation a pixel of the picture. Set 0: binding 0 the input, 1 the truth, 2 the
  upscaled picture, 3 the errors, 4 the picture, `rgba8`, `writeonly image2D`. The whole picture's sums: the 64 rows'
  pairs added up, in `show.comp`.

## The two paths

- The device: compute; `storageBuffer16BitAccess` and `shaderFloat16` required (halves in buffers, and halves in shared
  memory); the extension `VK_KHR_cooperative_matrix`, `cooperativeMatrix` and `vulkanMemoryModel` optional.
- `upscale_coop.comp` is compiled (`Shaders::LoadShaderCode`) on every GPU and its size logged:
  `upscale_coop.comp compiled: N words`.
- The **real path** when `--emulated` is not given, the extension and both optional features are enabled, compute is
  among `cooperativeMatrixSupportedStages`, `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR` lists 16 x 16 x 16,
  A and B `FLOAT16`, C and the result `FLOAT32`, subgroup scope, and `maxSubgroupSize` is at most 64. Logged
  `path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`; else `path: emulated, ` and the
  first reason that failed, in that order: `--emulated asked for it`, `this GPU does not offer
  VK_KHR_cooperative_matrix`, `this GPU lacks cooperativeMatrix or vulkanMemoryModel`, `this GPU has no cooperative
  matrices in compute shaders`, `this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`, `this
  GPU's subgroups may be wider than a group of 64`.
- One frame, one command buffer: the upscale pipeline (from the path's shader), 64 groups; a barrier from its writes to
  `show.comp`'s reads; the picture from `UNDEFINED` to `GENERAL`; `show.comp`, 32 x 32 groups; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit, nearest, to the target's
  size; the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--emulated` | take the emulated path even on a GPU that offers cooperative matrices | off |

## The checks (`expected.spec`)

Stage 3, the shader `upscale.comp`: **The rows in shared memory are whole before anyone reads them**.

Stage 5, the picture, at the default size:

- The network sharpens the ring's edge
- The stripes come back from their averages
- Row 8's error is added up whole
- The network's error over the whole picture
- The nearest pixel's error over the whole picture

## Running it

```
RunApps.bat 153b
```

The course's GPU (lavapipe) has no cooperative matrices: there the app takes the emulated path, and
`upscale_coop.comp` is compiled but never run. Your GPU, if it offers the shape, takes the real path: open
`Apps/153b/Output/RunApps/Upscaler.log` to see which path ran.
