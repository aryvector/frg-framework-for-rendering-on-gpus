# App 136b: a poster of noise against samples

Lesson 136, Monte Carlo estimation. A poster of six panels side by side, each the same ball under an even sky: the sky
gives 1 from every direction above the horizon and nothing from below. The first five panels estimate the light the
ball sends back with 1, 4, 16, 64 and 256 directions a pixel, uniform over the hemisphere; the sixth draws the exact
answer. The grain fades from left to right, halving every panel. Under each ball stands a bar: its **error**, the root
mean square of the difference between the estimate and the exact answer over the panel's pixels (0 off the ball),
measured on the GPU by a reduction in shared memory, as [Lesson 58](../../lessons/58-reductions.html) taught. Beside each bar
two white marks show where 1 / sqrt(N) puts it, from the first bar. The picture is written in sRGB, through the curve
of [Lesson 46](../../lessons/46-gamma-and-colour.html); the errors are measured in light, before the curve.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Poster>(argc, argv)`.
- `Source/Poster.hpp` and `Source/Poster.cpp`: the class `Apps::Poster`, derived from `FRG::Framework::App`: its
  option, its Setup (the device, the resources, the pipelines), its frame and its Cleanup.
- `Source/Shaders/balls.comp`: the six balls and every pixel's squared error.
- `Source/Shaders/reduce.comp`: one group a panel, the error of its ball.
- `Source/Shaders/bars.comp`: the bars and the marks.

## The device and the resources

- The device: compute, nothing more: the balls are worked out, not traced.
- The width must be six panels and the height more than a panel: `TargetWidth()` a multiple of 6, `TargetHeight()`
  above `TargetWidth() / 6`; else Setup ends with `InvalidArgument`. A panel is `TargetWidth() / 6` wide, and the
  balls' row is a panel high.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target.
- The **errors**: a storage buffer, device local, of one float a pixel of the balls' row (`width x panel` pixels):
  the squared error on a ball, 0 off it.
- The **results**: `Resources::HostBuffer` of 6 floats, 0 to begin with, usage storage: each panel's error.
- One set layout for the compute stage: binding 0 a storage image (the picture), bindings 1 and 2 storage buffers (the
  errors, the results). One set. Three compute pipelines with that layout and 12 bytes of push constants
  (`Poster::Push`: `uint32_t width`, `uint32_t panel`, `uint32_t seed`): `Shaders/balls.comp`, `Shaders/reduce.comp`,
  `Shaders/bars.comp`. The groups: `Pipelines::DispatchFor` of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch` (a problem ends Setup, `NotSupported`).

## The frame

The picture from `UNDEFINED` to `GENERAL`; `balls.comp` over the whole target's groups; a memory barrier from the
compute shader's storage writes to its storage reads and writes; `reduce.comp`, 6 groups, one a panel; the same
barrier; `bars.comp` over the whole target's groups; `Resources::RecordHostReadBarrier` from the compute shader's
storage writes; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit;
the target to its final layout; one `Submit`. `Cleanup` (the framework has waited for the frame) invalidates the
results and logs them: `the error of each panel: E0 E1 E2 E3 E4 E5`.

## The shaders

Every shader declares the same push block, and the bindings it uses:

```glsl
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1, std430) buffer Errors { float errors[]; };   // readonly or writeonly as each uses it
layout(set = 0, binding = 2, std430) buffer Results { float rms[]; };

layout(push_constant) uniform Push
{
    uint width;   // the picture's width, the errors' row length
    uint panel;   // a panel's width, and the height of the balls' row
    uint seed;    // mixed into every pixel's random numbers
} push;
```

**balls.comp**, local size 8 x 8, one invocation a pixel of the balls' row (y below `panel`; any other returns).
Constants: `kPi = 3.14159265358979`, `kAlbedo = 0.5`, `kRadius = 0.4` (the ball's radius as a share of the panel),
`kBackground = (0.010, 0.012, 0.020)`.

- The panel is `x / panel`; the pixel's index in the errors is `y * width + x`.
- The ball, seen straight on: `uv = ((x - panel index x panel, y) + 0.5 - panel / 2) / (kRadius x panel)`, with its y
  turned round (y up). Off the ball (`dot(uv, uv) >= 1`): the background, and the error 0. On it, the normal
  `n = (uv.x, uv.y, sqrt(1 - dot(uv, uv)))`.
- The exact answer: `kAlbedo x (1 + n.y) / 2`: an even sky over the upper half of the directions lights a surface by
  (1 + n.y) / 2 of what a whole sky would.
- Panels 0 to 4: `1 << (2 x panel)` samples, the state `Hash(index) ^ push.seed` (`Hash` the "lowbias32" mix, each
  number the state hashed again, its top 24 bits over 2^24, as App A); each a direction w uniform over the hemisphere
  about n (Duff and others' basis; c, then φ = 2π times the next number, `s = sqrt(max(0, 1 - c²))`,
  `(cos φ s, sin φ s, c)`), the sample `(kAlbedo / pi) x Sky(w) x dot(w, n) / (1 / (2 pi))`, `Sky(w)` 1 when
  `w.y > 0`, else 0. The estimate is the sum divided by the number of samples. Panel 5: the exact answer.
- The error `(estimate - exact)²`, in light; the picture: the estimate through the sRGB curve,
  `12.92 l` up to 0.0031308, else `1.055 l^(1/2.4) - 0.055`. The background goes through the curve too.

**reduce.comp**, local size 256, one group a panel (`gl_WorkGroupID.x`). Each invocation sums the squared errors of
every 256th pixel of its panel, starting at its own index (pixel i of the panel is at x = panel index x panel + i mod panel,
y = i / panel); `shared float partial[256]`; a `barrier()`; a tree of strides 128 down to 1, each adding the entry a
stride further on to the invocations below the stride, with a `barrier()` after every step, outside the `if`;
invocation 0 writes the root of the sum over the panel's pixels, `sqrt(sum / (panel x panel))`, to `rms[panel]`.

**bars.comp**, local size 8 x 8, one invocation a pixel below the balls' row. The bars stand on row `height - 8`:
a pixel `above` rows above it (from 1). A bar is 32 pixels wide, centred in its panel, `round(rms[panel] x 800)`
pixels high, colour (0.90, 0.30, 0.04). The marks, for panels 0 to 4, are 8 pixels wide each side of the bar, 2 pixels
from it, at `round(rms[0] / sqrt(samples) x 800)` rows, within 1 row; white. Everything else is the background. Every
colour through the sRGB curve.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | mixed into every pixel's random numbers | 2654435769 (0x9E3779B9) |

The checks run at 768 x 320 (`--width 768 --height 320`, the spec's `args` line): six panels of 128.

## The checks (`expected.spec`)

No shader method checks: stage 3 has nothing to look for. Stage 5, the picture:

- The exact ball is written in sRGB
- The background is written in sRGB too
- 256 samples: right on average
- One sample: grainy
- 16 samples: a quarter of the grain of one
- 256 samples: a sixteenth of the grain of one
- The reduction measures one sample's error
- 16 samples: a quarter of the error
- 256 samples: a sixteenth of the error
- The exact panel has no error

## Running it

```
RunApps.bat 136b
```
