# App 142b: a variance poster

Lesson 142, Russian roulette. Four ways to end a path, side by side, in a furnace whose answer is known exactly: a
closed box whose every wall emits 0.1 and reflects 0.8, seen from its centre, so that every pixel is worth
0.1 / (1 - 0.8) = 0.5. The poster is 512 by 320, four bands of 128 columns:

| Band | How a path ends |
|---|---|
| A | after 4 bounces: at the fifth wall it reaches |
| B | after 64 bounces |
| C | Russian roulette at every wall: it goes on with the chance 0.8, divided by 0.8 |
| D | 3 sure bounces, then Russian roulette as C |

Each band shows three things, top to bottom:

- **The estimates**: 128 rows, every pixel the mean of its 16 paths. A and B are smooth; C and D are grainy.
- **The standard errors**: 128 rows, every pixel the standard error of the mean above it, worked out from that pixel's
  own 16 paths, from what [Lesson 136](../../lessons/136-monte-carlo-estimation.html) taught: the paths' variance
  over n - 1, over n again, square-rooted. Shown 4 times larger.
- **The time**: a bar, the band's time on the GPU in the frame before, measured with
  [Lesson 80](../../lessons/80-timestamp-queries.html)'s timestamps, as a share of the longest band's. Orange when it
  is a time; red when there is none.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::VariancePoster>(argc, argv)`.
- `Source/VariancePoster.hpp` and `Source/VariancePoster.cpp`: the class `Apps::VariancePoster`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the picture, the pipeline, the timer) and its frame.
- `Source/Shaders/poster.comp`: one band.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the picture, the pipeline, the timer and the frame

- The device: no extension and no feature; a queue that draws (on by default, and needed by the blit) and that also
  dispatches (`ComputeOperations`): the box is worked out in the shader, with no acceleration structure.
- The **picture**: the target's size, which must be 512 by 320, else Setup ends with `InvalidArgument`; so does
  `--samples` below 2 (a standard error needs two paths). `R8G8B8A8_UNORM`, usage storage and transfer source;
  written by `poster.comp`, blitted onto the target pixel for pixel.
- One set layout for the compute stage: binding 0 a storage image (the picture). One set.
- The groups: one dispatch a band, `Pipelines::DispatchFor` (Lesson 55) of 128 x 320 in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8 a band; N paths a pixel`.
- One compute pipeline from `Shaders/poster.comp` with that layout and 24 bytes of push constants
  (`VariancePoster::Push`): `uint32_t band, samples, seed, frame`, `float share` and `uint32_t timed`.
- **The timer**: `Profiling::QueryTimestampProperties` of the device's GPU and its graphics queue's family (logged:
  `the timer: P ns a tick, B valid bits`), then a `Profiling::GpuTimer` of 5 regions: region b for band b, region 4 for
  the four bands together.
- **The frame**:
  - From frame 1 on, first the frame before's times: `Read()`; a band's time counts as a time when it and region 4's
    are there and `ValidateTimings` finds nothing wrong with the band's inside region 4's. Each band's share is its time
    over the longest that counts; one with no time gets the share 1 and is drawn red. Logged, a line a band:
    `band A: T ms` (or `no time`, or `, not a time` after the time).
  - The picture from `UNDEFINED` to `GENERAL`; the pipeline and the set; the timer's `Reset`; region 4's `Begin`;
    then for each band: its `Begin`, its push constants (the band, the samples, the seed, the frame's index, its share
    and whether it was timed), the dispatch, its `End`, and a barrier from the compute shader's storage writes to its
    storage writes, since the next band writes the same picture; then region 4's `End`.
  - The picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target
    to its final layout; one `Submit`.

## The shader

`Source/Shaders/poster.comp` starts with these lines, the contract with the app, and these constants, which the checks
depend on:

```glsl
#version 460

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;

layout(push_constant) uniform Push
{
    uint  band;      // 0 to 3: A, B, C, D
    uint  samples;   // paths a pixel
    uint  seed;      // mixed into every pixel's random numbers
    uint  frame;     // this frame's number
    float share;     // the band's time over the longest band's, in the frame before
    uint  timed;     // 1 when the band's time is a time, 0 when there is none
} push;

const float kPi = 3.14159265358979;

// The furnace: a closed box, -1 to 1 on every axis, every wall emitting kEmit and reflecting kAlbedo.
const float kEmit   = 0.1;
const float kAlbedo = 0.8;

// The poster: four bands of 128 columns; in each, 128 rows of paths, 128 of standard errors, then the bar.
const int kBandWidth = 128;
const int kRows      = 128;

// How each band ends a path: A and B after a fixed number of bounces; C and D by Russian roulette, D only after
// three sure bounces; every path at most kMostWalls walls long.
const int   kLimit[4]   = int[4](4, 64, 0, 0);    // A and B: the last wall's number, counted from 0
const int   kSure[4]    = int[4](0, 0, 0, 3);     // C and D: the first wall played for
const float kSurvive    = 0.8;                    // the roulette's chance of going on
const int   kMostWalls  = 4096;
```

- One invocation for each place (x, y) of a band, x from 0 to 127, y from 0 to 319; its pixel is
  (band x 128 + x, y). One outside returns.
- **The random numbers**: Lesson 139's PCG in GLSL; each pixel's state is
  `PixelRng(pixel.x, pixel.y, width, PcgHash(push.seed) + push.frame)`, and every path of the pixel draws on from it.
- **A path**, from (0, 0, 0) along `normalize((x + u) / 128 - 0.5, 0.5 - (y + u') / 128, -1)`; radiance 0, throughput
  1. At each wall, numbered from 0: the wall it reaches is worked out (for each axis, the distance to the face ahead,
  `|(±1 - p) / d|`; the nearest; its normal points into the box); radiance plus throughput times `kEmit`; throughput
  times `kAlbedo`. Then: in bands A and B, the path ends at wall `kLimit[band]`; in bands C and D, from wall
  `kSure[band]` on, a new number at or above `kSurvive` ends it, and a path that goes on has its throughput divided by
  `kSurvive`. Else the next direction is cosine-weighted about the wall's normal (Lesson 135), from two new numbers.
  At most `kMostWalls` walls.
- **Rows 0 to 127**: `samples` paths; their sum and the sum of their squares; the mean, sum over n; the variance,
  `(squares - n mean^2) / (n - 1)`, at least 0; the standard error, `sqrt(variance / n)`. The mean is stored at the
  pixel, grey; 4 times the standard error at the pixel 128 rows below.
- **Rows 256 to 319**: the bar. Rows 16 to 47 of these 64, from x = 8, while `x - 8 < share x 112`: orange,
  (0.95, 0.6, 0.15), when `timed` is 1, red, (0.85, 0.1, 0.1), when it is 0. Everything else (0.08, 0.08, 0.08).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel, at least 2 | 16 |
| `--seed N` | mixed into every pixel's random numbers | 142 |

The checks run at 512 x 320 and 3 frames (`--width 512 --height 320 --frames 3`, the spec's `args` line): the capture
is frame 2, whose bars show frame 1's times. Try `--samples 64`: bands C and D grow smoother, and their standard
errors fall by half, as the square root of four says.

## The checks (`expected.spec`)

Stage 5, the picture:

- Band A, stopped after 4 bounces, leaves a third of the light out
- Band B, stopped after 64 bounces, is right
- Band C's roulette is right on average
- Band C's roulette makes noise
- Band D's roulette is right on average
- Band D's three sure bounces halve the noise
- Band A's paths are all alike: no standard error
- Band C's standard errors, from each pixel's own paths
- Band D's standard errors, from each pixel's own paths
- Band B took the longest: its bar runs to the end
- Band C's time was measured: its bar is orange
- Band C's bar ends before three quarters of band B's

The bars' lengths are this machine's times: no check reads a length beyond "longest" and "shorter than three quarters
of the longest". Lesson 142, Step 7 has every mistake measured.

## Running it

```
RunApps.bat 142b
```
