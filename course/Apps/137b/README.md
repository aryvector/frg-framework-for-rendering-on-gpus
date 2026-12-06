# App 137b: a ball under a sunset sky

Lesson 137, importance sampling. A white ball lit by an **environment map**: a sky at sunset, light from every
direction, with a small bright sun low on the left, as in [Lesson 40](../../lessons/40-image-based-lighting.html). The
map is made on the GPU, 256 x 128 texels, and so is the table that draws directions in proportion to its light: a
**prefix sum** along every row, then one down the rows' totals, Lesson 58's rounds in shared memory
([Lesson 58](../../lessons/58-reductions.html)). The ball is drawn twice, 64 directions a pixel: on the left
cosine-weighted, which finds the sun at most once in about 127 directions and comes out speckled; on the right with
directions drawn from the map's own light, which sends 37 in every 100 to the sun's 42 texels (they hold 0.367 of the
map's weight) and comes out smooth on the sunlit side.
Across the top the map itself; under it the two prefix sums as strips, each climbing from 0 to 1, with the sun's jump
in them.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::SkyLight>(argc, argv)`.
- `Source/SkyLight.hpp` and `Source/SkyLight.cpp`: the class `Apps::SkyLight`, derived from `FRG::Framework::App`: its
  options, its Setup (the device, the resources, the pipelines) and its frame.
- `Source/Shaders/rows.comp`: one group a row: the map's texels, and each row's prefix sum.
- `Source/Shaders/marginal.comp`: one group: the prefix sum of the rows' totals.
- `Source/Shaders/picture.comp`: the map, the two strips and the two balls.

## The device and the resources

- The device: compute, nothing more.
- The picture is 512 x 512 (the default size); another size ends Setup with `InvalidArgument`, as does `--samples 0`.
- The **picture**: `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target.
- Three storage buffers, device local, each written by one pass and read by the next:
  - **map**: one `vec4` a texel, 256 x 128, row after row: the light in rgb, the texel's weight in a;
  - **rows**: one float a texel: the row's running sum of the weights over the row's total;
  - **marginal**: 2 x 128 + 1 floats: each row's total, the running sum of those over the map's total, then the map's
    total.
- One set layout for the compute stage, one set: binding 0 the picture (storage image), 1 the map, 2 the rows, 3 the
  marginal (storage buffers).
- Three compute pipelines, `Shaders/rows.comp`, `Shaders/marginal.comp` and `Shaders/picture.comp`, each with that
  layout and 8 bytes of push constants (`SkyLight::Push`): `uint32_t samples`, `uint32_t seed`. The picture's groups:
  `Pipelines::DispatchFor` of 512 x 512 in groups of 8 x 8, checked by `ValidateDispatch` (a problem ends Setup,
  `NotSupported`). Logged: `a map of 256 x 128 texels; N directions a pixel of each ball`.
- The frame: `rows.comp` as 128 groups; a memory barrier from the compute shader's storage writes to its storage
  reads and writes; `marginal.comp` as one group; the same barrier; the picture from `UNDEFINED` to `GENERAL`;
  `picture.comp`; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the
  blit; the target to its final layout; one `Submit`.

## The shaders

The three share the set and the push block:

```glsl
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1, std430) buffer Map { vec4 texel[]; } map;   // rgb the light, a the weight
layout(set = 0, binding = 2, std430) buffer Rows { float cdf[]; } rows;
layout(set = 0, binding = 3, std430) buffer Marginal
{
    float rowTotal[128];   // each row's weights added up
    float cdf[128];        // their prefix sum over the map's total
    float total;           // the map's total
} marginal;

layout(push_constant) uniform Push
{
    uint samples;   // directions a pixel of each ball
    uint seed;      // mixed into every pixel's random numbers
} push;
```

(each shader declares the ones it uses, `readonly` or `writeonly` as it uses them). `rows.comp` has the sky:

```glsl
const float kPi = 3.14159265358979;
const uint  kWidth = 256u, kHeight = 128u;   // longitude across, latitude down: row 0 at the zenith

const vec3  kGround   = vec3(0.20, 0.17, 0.14);
const vec3  kHorizon  = vec3(1.00, 0.62, 0.35);
const vec3  kZenith   = vec3(0.10, 0.20, 0.50);
const vec3  kSun      = vec3(-0.90, 0.20, 0.30);   // towards the sun, not yet unit length
const float kSunCos   = 0.9962;                    // the sun's edge: about 5 degrees from its centre
const vec3  kSunLight = vec3(100.0, 75.0, 45.0);
```

- **The sky** in a direction d: `kGround` where d.y is below 0, else `mix(kHorizon, kZenith, sqrt(d.y))`; plus
  `kSunLight` where `dot(d, normalize(kSun))` is above `kSunCos`.
- **`rows.comp`**, local size 256, one group a row r, one invocation a column c: the texel's direction has
  theta = pi (r + 0.5) / 128 from the zenith and phi = 2 pi (c + 0.5) / 256, `(sin theta cos phi, cos theta,
  sin theta sin phi)`; its light is the sky there; its weight is the light's brightness,
  `dot(light, (0.2126, 0.7152, 0.0722))`, times sin(theta). Map texel `r x 256 + c` = (light, weight). Then the
  row's inclusive prefix sum of the weights in a shared array of 256, by rounds at distance 1, 2, 4 ... 128, a
  `barrier()` after the weights are written, and in every round one after the reads and one after the writes; each
  entry over the row's total (the last entry) into `rows.cdf`; invocation 0 writes the total into `rowTotal[r]`.
- **`marginal.comp`**, local size 128, one group: the same rounds over the 128 row totals (distances 1 to 64); each
  over the map's total into `marginal.cdf`; invocation 0 writes the total.
- **`picture.comp`**, groups of 8 x 8, one invocation a pixel, with `kSunRow = 55`, the camera
  `kEye = (0, 0, 4)` and `kTanHalf = 0.32` (half the vertical angle of view), `kAlbedo = (0.8, 0.8, 0.8)`:
  - rows 0 to 255: the map, texel (x / 2, y / 2), each channel at most 1;
  - rows 256 to 271: `marginal.cdf[x / 4]` times (0.6, 0.9, 1.0);
  - rows 272 to 287: `rows.cdf[55 x 256 + x / 2]` times (1.0, 0.75, 0.4);
  - rows 288 to 511: two panels of 256 x 224, the ball of radius 1 about the origin seen from `kEye`:
    `screen = ((x mod 256, y - 288) + 0.5) / (256, 224) x 2 - 1`, its x times 256 / 224; the ray
    `normalize((screen.x kTanHalf, -screen.y kTanHalf, -1))`. A ray that misses shows the map in its direction.
  - **The map by direction**: theta = `acos(d.y)`, phi = `atan(d.z, d.x)`, plus 2 pi when below 0; the column is
    `phi / (2 pi) x 256`, the row `theta / pi x 128`, each at most its last.
  - **Random numbers** as App 137a's: `Hash(y * 512 + x) ^ push.seed`, each number the state hashed again, its top 24
    bits over 2^24.
  - **Left ball, cosine-weighted**: r, then phi = 2 pi times the next number; `(cos phi sqrt(r), sin phi sqrt(r),
    sqrt(1 - r))` about n; pdf = (n . l) / pi.
  - **Right ball, from the map**: the row is the first whose `marginal.cdf` entry is above the first number, the
    column the first in that row whose `rows.cdf` entry is above the second (binary searches); theta =
    pi (row + the third number) / 128, phi = 2 pi (column + the fourth) / 256; pdf = weight / total x 256 x 128 /
    (2 pi^2 sin theta).
  - **The estimate**: a sample whose `n . l` is 0 or below, or whose pdf is not above 0, adds nothing and still counts;
    the others add `kAlbedo / pi x L x (n . l) / pdf`, L the map in the direction l. The sum over `samples`, each
    channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | directions a pixel of each ball | 64 |
| `--seed N` | mixed into every pixel's random numbers | 137 |

## The checks (`expected.spec`)

No stage 3 checks: the spec names no shader. Stage 4 stops on a missing barrier between the passes (the layer reports a
hazard on `[marginal]`). Stage 5, the picture:

- The map has the sun where its direction puts it
- The map's top rows are the zenith
- The rows' prefix sum climbs from 0 to 1
- The rows' prefix sum ends at 1
- The sun row's prefix sum climbs from 0 to 1
- The sun row's prefix sum ends at 1
- The ball's shaded side is the sky's light times albedo / pi
- The map's own directions leave little grain on the sunlit side
- Samples from the map are divided by their own pdf
- Directions from the map light the shaded side right too

Some mistakes pass every check: weights without sin(theta) (the pdf is worked out from the same weights, so the
estimate stays right, only a little noisier), every direction from its texel's centre, an exclusive sum, and no
`barrier()` before the first round. Lesson 137, Step 7 has the runs.

## Running it

```
RunApps.bat 137b
```
