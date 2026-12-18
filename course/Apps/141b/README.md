# App 141b: the weights, seen

Lesson 141, multiple importance sampling, taken apart. A white ball under a sunset sky with a small bright sun, the
sky of [Lesson 137](../../lessons/137-importance-sampling-in-practice.html)'s App B, held in a map of 256 by 128
texels. Every pixel of the ball draws 32 pairs of directions: one **cosine-weighted** about its normal (BRDF sampling
for a matte ball, Lesson 136's), one drawn **from the map's own light**, by Lesson 137's two running sums and two
searches. Each sample is divided by the sum of both strategies' pdfs at its own direction, the **balance heuristic**.
The random numbers are [Lesson 139](../../lessons/139-random-numbers-per-pixel.html)'s PCG.

The picture, 768 by 256, is three panels of the same ball, from the same numbers:

- On the **left**, the estimate: the two kinds of sample added, with the sky behind the ball.
- In the **middle**, only what the cosine-weighted directions brought, each times its weight.
- On the **right**, only what the map's directions brought, each times its weight.

Each pixel of the middle and right panels draws exactly the numbers of the same pixel on the left, so the two shares
add up to the left panel, pixel for pixel, before each is rounded to 8 bits. The middle panel shows where cosine
directions win: the sky, everywhere. The right panel shows where the map's win: the sun, on the sunlit side.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::SkyWeights>(argc, argv)`.
- `Source/SkyWeights.hpp` and `Source/SkyWeights.cpp`: the class `Apps::SkyWeights`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the map, the picture, the pipeline) and its frame.
- `Source/Shaders/weights.comp`: the three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the map, the picture, the pipeline and the frame

- The device: graphics, which `DeviceFeatureSet` asks for by default and the blit needs, and compute
  (`ComputeOperations`); no ray tracing: the ball is a sphere the shader meets by its own sum, and nothing casts a
  shadow.
- **The sky**: below the horizon (`d.y < 0`) the ground, (0.20, 0.17, 0.14); above it `mix(horizon, zenith,
  sqrt(d.y))` with the horizon (1.00, 0.62, 0.35) and the zenith (0.10, 0.20, 0.50); plus, where `d . sun` is above
  0.9962, the sun's (100, 75, 45), `sun` being (-0.90, 0.20, 0.30) made unit length.
- **The map**, made on the CPU: texel (column, row) is the direction `theta = pi (row + 0.5) / 128` from +y and
  `phi = 2 pi (column + 0.5) / 256` around, `(sin theta cos phi, cos theta, sin theta sin phi)`. Its light is the sky
  there; its weight is the light's brightness, `0.2126 r + 0.7152 g + 0.0722 b`, times `sin(theta)`.
- **The rows' sums**: along each row, the running sum of the weights, over the row's total, so the row's last entry is
  1, or within one float step of it. **The marginal**: the running sum of the rows' totals, over the map's total, and
  the map's total.
- Three host buffers of storage: the map, 256 x 128 `vec4`s (rgb the light, a the weight), row by row; the rows' sums,
  256 x 128 floats; the marginal, 128 floats then the total (`SkyWeights::Marginal`). Logged:
  `a map of 256 x 128 texels, total weight W`.
- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`; so does
  `--samples 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1, 2 and 3 storage buffers (the map,
  the rows' sums, the marginal). One set.
- The groups: `Pipelines::DispatchFor` of the target's size in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `X x Y groups of 8 x 8; N pairs of directions a pixel`.
- One compute pipeline from `Shaders/weights.comp` with that layout and 8 bytes of push constants
  (`SkyWeights::Push`): `uint32_t samples, seed`.
- **The frame**: as App 141a's: the picture to `GENERAL`, the dispatch, the picture to `TRANSFER_SRC_OPTIMAL`, the
  target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the blit, the target to its final layout, one `Submit`.

## The shader

`Source/Shaders/weights.comp` starts with these lines and constants:

```glsl
#version 450

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1, std430) readonly buffer Map { vec4 texel[]; } map;   // rgb the light, a the weight
layout(set = 0, binding = 2, std430) readonly buffer Rows { float cdf[]; } rows;
layout(set = 0, binding = 3, std430) readonly buffer Marginal
{
    float cdf[128];   // the rows' running sum, over the map's total
    float total;      // the map's total weight
} marginal;

layout(push_constant) uniform Push
{
    uint samples;   // pairs of directions a pixel: one of each strategy
    uint seed;      // mixed into every pixel's random numbers
} push;

const float kPi = 3.14159265358979;
const uint  kWidth = 256u, kHeight = 128u;   // the map: longitude across, latitude down, row 0 at the zenith

// The camera of each panel: from kEye along -z, at the ball of radius 1 about the origin.
const vec3  kEye     = vec3(0.0, 0.0, 4.0);
const float kTanHalf = 0.32;   // the tangent of half the angle of view
const vec3  kAlbedo  = vec3(0.8);
```

- One invocation for each pixel; one outside the image returns. The panel is x over a third of the width: 0 the sum,
  1 the cosine directions' share, 2 the map's; `x` is the pixel's x within its panel.
- **The camera's ray**: with `screen = ((x, y) + 0.5) / (panelWidth, height) x 2 - 1`, the direction
  `normalize((screen.x kTanHalf, -screen.y kTanHalf, -1))` from `kEye`. It meets the ball of radius 1 about the origin
  where `b = kEye . ray`, `c = kEye . kEye - 1` and `b^2 - c` is at least 0, at the distance `-b - sqrt(b^2 - c)`; the
  normal is that point. Missing the ball: the left panel shows the map looked up along the ray, the other two black.
- **Looking the map up** by a direction: `theta = acos(d.y)`, `phi = atan(d.z, d.x)` plus `2 pi` when below 0; the
  column `phi / (2 pi) x 256` and the row `theta / pi x 128`, whole, each at most the last.
- **The random numbers**: Lesson 139's PCG in GLSL, the state passed `inout`; each pixel's state is
  `PixelRng(x, y, panelWidth, push.seed)`, with `x` within the panel: the same pixel of the three panels draws the same
  numbers.
- **A cosine-weighted direction**: `r` and `phi = 2 pi u` from the next two numbers, `(cos(phi) sqrt(r), sin(phi)
  sqrt(r), sqrt(1 - r))` about the normal (Duff and others' basis, as Lesson 136). Its pdf is `max(n.l, 0) / pi`.
- **A direction from the map**: a row, the first whose marginal `cdf` is above the next number; in it a column, the
  first whose `cdf` in that row is above the next; then `theta = pi (row + u) / 128` and `phi = 2 pi (column + u') /
  256` from the next two. Its pdf, of any direction `l`: the weight of `l`'s texel over the total, times 256 x 128,
  over `2 pi^2 sin(theta)`, `sin(theta) = sqrt(1 - l.y^2)`; 0 where that sine is 0.
- **A sample** of direction `l`: `g = kAlbedo / pi x` the map's light along `l` `x max(n.l, 0)`. A pair, `samples`
  times: the cosine direction's `g1 / (p_cos(l1) + p_map(l1))` into the cosine share, the map direction's
  `g2 / (p_cos(l2) + p_map(l2))` into the map share; a sample divided by a pdf of 0 adds nothing. Each share over
  `samples`. The left panel stores their sum, the middle the cosine share, the right the map share, each channel at
  most 1.
- **The searches**: any search that finds the first entry above the number will do. On lavapipe, the course's GPU, this
  shader with Lesson 137's search, a low and a high end meeting, crashed (exit code -1073741819, 0xC0000005, an
  access violation); the search by halves of Lesson 141, Step 18 ran.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | pairs of directions a pixel: one of each kind | 32 |
| `--seed N` | mixed into every pixel's random numbers | 141 |

The checks run at 768 x 256 (`--width 768 --height 256`, the spec's `args` line). Try `--samples 1024`, and watch the two shares.

## The checks (`expected.spec`)

Stage 5, the picture:

- The sum: the sunlit side
- The sum: little grain, and every pixel its own
- The sum: the side in shadow
- Cosine-weighted directions bring the sky, and hardly the sun
- The map's directions bring the sun
- The map's directions bring little to the side in shadow

Two changes pass every check: the map's pdf without `sin(theta)`, a mistake all the same (this sky's light is near
the horizon, where the sine is near 1: the ball came out 3% to 4% too bright); and each pixel's stream taken from its place
in the whole picture, not in its panel, which is not wrong, only no longer the same numbers in the three panels.
Lesson 141, Step 7 has the runs.

## Running it

```
RunApps.bat 141b
```
