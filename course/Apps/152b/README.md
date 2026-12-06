# App 152b: filter footprints

Lesson 152, spatiotemporal filtering: **where a filter takes each pixel's value from**. A floor and two balls under a
square lamp and a blue sky, seen from above by a still camera, one sample a pixel a frame for 8 frames. Each pixel
averages its samples, and keeps the mean of their brightness and of its square, so it knows its **variance**. Then five
a-trous passes guided by depth, normal and that variance, each pass worked from **tiles in a workgroup's shared
memory**, as [Lesson 57](../../lessons/57-workgroups-and-shared-memory.html) taught: a workgroup takes 8 x 8 pixels
spaced by the pass's gap, so that all their taps lie on one 12 x 12 lattice, loaded once. Beside the colour the passes
carry four **sparks**, a 1 at four pixels and 0 everywhere else, with the same weights: after the last pass each spark
has spread over its **footprint**, the pixels whose value took something from it. **Rings drawn with 4 samples a pixel**
and resolved ([Lesson 45](../../lessons/45-multisampling-and-resolve.html)) mark how far the filter would reach with no
guides. 768 by 256, three square panels of the same view:

| Left: **the average over time** | Middle: **the filtered picture** | Right: **the footprints** |
|---|---|---|
| each pixel's 8 samples averaged, a white dot at each spark | five passes guided by depth, normal and the noise | each spark's spread on a heat scale over the filtered picture dimmed, a ring around each |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Footprints>(argc, argv)`.
- `Source/Footprints.hpp` and `Source/Footprints.cpp`: the class `Apps::Footprints`, derived from
  `FRG::Framework::App`: its option, its Setup (the device, the images, the pipelines) and its frame.
- `Source/Shaders/scene.comp`: the sample, the averages, the guides, the filter's input and the sparks.
- `Source/Shaders/footprint.comp`: one a-trous pass from shared-memory tiles.
- `Source/Shaders/ring.vert` and `Source/Shaders/ring.frag`: the rings.
- `Source/Shaders/compose.comp`: the three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the images, the pipelines and the frame

- The device: compute operations, and nothing more asked for. A queue that can draw, which the blit and the rings
  need, is `DeviceFeatureSet`'s default.
- The width must be three times the height (three square panels), and the height a multiple of 128 (a workgroup at gap
  16 spans 8 x 16 pixels), else Setup ends with `InvalidArgument`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target
  pixel for pixel.
- Each a panel's size, usage storage: the **average** (`R16G16B16A16_SFLOAT`), the **moments** (`R32G32_SFLOAT`), the
  **depth** and its gradient (`R32G32_SFLOAT`), the **normal** (`R16G16B16A16_SFLOAT`), **ping** and **pong**
  (`R16G16B16A16_SFLOAT`), **spark ping** and **spark pong** (`R32_SFLOAT`).
- **The rings**: `Rasterizer::ChooseSampleCount` (Lesson 45) for `R8G8B8A8_UNORM`, 4 wanted; anything else ends Setup
  with `NotSupported`. An image of the picture's size with those 4 samples, usage colour attachment and transient
  attachment; and the **rings** image, 1 sample, usage colour attachment and storage, that it is resolved into.
- **The view**: a host buffer of one `Footprints::View`, usage uniform buffer, written once in Setup: the camera at
  (0, 4.2, 3.6) looking at (0, 0, 0.2) with up (0, 1, 0), `Common::Perspective` with a vertical field of view of
  45 degrees (given in radians: `glm::radians(45.0f)`), aspect 1, near 0.1, far 100, times `Common::LookAt`; its inverse; the eye; the four sparks' pixels; the
  seed. Each frame writes its index into `frame` (at its offset in the block) and flushes.
- One set layout: binding 0 the view (uniform buffer, compute and vertex stages), 1 the picture, 2 the average, 3 the
  moments, 4 the depth, 5 the normal, 6 ping, 7 pong, 8 spark ping, 9 spark pong, 10 the rings (storage images,
  `GENERAL`, compute stage). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of one panel in groups of 8 x 8, checked by `ValidateDispatch`.
- Three compute pipelines with that layout: `scene.comp` and `compose.comp` with no push constants, `footprint.comp`
  with 8 bytes, one `Footprints::FilterPass`; and a graphics pipeline from `ring.vert` and `ring.frag`: colour format
  `R8G8B8A8_UNORM`, the chosen sample count, no culling, the same set layout.
- **The frame**: on frame 0 only, every image but the picture and the rings from `UNDEFINED` to `GENERAL`; the picture
  from `UNDEFINED` to `GENERAL`; a memory barrier from the compute shader's storage writes to its storage reads and
  writes; the scene pass; a barrier; five passes, pushed `{i, 1 << i}`, each followed by a barrier; the rings: the
  4-sample image and the rings image from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`, `MakeResolvingColorAttachment`
  (Lesson 45) of the two, cleared to (0, 0, 0, 0), the whole target's area, `vkCmdDraw` of 384 vertices and 4
  instances, and the rings image to `GENERAL`; the compose pass; the picture to `TRANSFER_SRC_OPTIMAL`; the target from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`.

| Spark | Pixel in a panel | Where |
|---|---|---|
| 0 | (44, 44) | the lit floor |
| 1 | (96, 96) | the orange ball |
| 2 | (150, 150) | the floor left of the teal ball |
| 3 | (80, 175) | the floor in the orange ball's shadow |

```cpp
struct View final          // 224 bytes, std140, as the shaders read it
{
    glm::mat4 viewProjection, inverseViewProjection;
    glm::vec4 eye;
    glm::vec4 sparks[4];   // each spark's pixel in x and y
    uint32_t  frame, seed, padding[2];
};

struct FilterPass final    // 8 bytes of push constants
{
    uint32_t iteration;    // 0 to 4
    uint32_t gap;          // 1 << iteration
};
```

## The shaders

The compute shaders: `#version 460`, `layout(local_size_x = 8, local_size_y = 8) in;`, the bindings each uses as the set
layout above gives them, with these formats: the picture and the rings `rgba8`, the average, the normal, ping and pong
`rgba16f`, the moments and the depth `rg32f`, the sparks `r32f`; the view block in the order of `Footprints::View`.

**`scene.comp`**, one invocation a pixel of one panel:

- The ray through the pixel's centre, as `ndc = (pixel + 0.5) / size x 2 - 1` and `inverseViewProjection`. What it
  meets is worked out in the shader: the floor y = 0 and two balls, centre (-0.5, 0.6, 0.1) radius 0.6, albedo
  (0.85, 0.45, 0.15), and centre (0.9, 0.45, 0.9) radius 0.45, albedo (0.15, 0.60, 0.65); the floor's albedo
  (0.70, 0.66, 0.60). The point p, its normal n; rays from it start at `p + 0.001 n`.
- The sample, from the stream `PixelRng(x, y, size, frame + 65536 x seed)`: a point on the lamp, `(-1.2, 2.6, -1.6) +
  ((u1 - 0.5) x 2, 0, (u2 - 0.5) x 2)`, a 2 by 2 square facing down, radiance (6.0, 5.2, 4.2): if `cos(here) = n . l`
  is above 0 and nothing is met nearer than that point, the sample gets
  `albedo / pi x radiance x cos(here) x l.y x 2^2 / d^2`; then a direction of the sky drawn by the cosine from u3 and
  u4, as App A draws it: if the ray meets nothing, the sample gets `albedo x (0.22, 0.28, 0.40)`.
- The average and the moments `(b, b^2)`, b the brightness `0.2126 r + 0.7152 g + 0.0722 b`: on frame 0 as they are,
  then each mixed towards the new ones by `1 / (frame + 1)`. The camera is still, so a pixel's history is its own.
- The depth, the w of `viewProjection x (p, 1)`, and its **gradient**: for the ray through the next pixel across, and
  the next down, the w where it meets the plane through p with normal n; the larger change from this pixel's w.
  The normal, as it is.
- Ping: the average, and the variance `max(m2 - m1^2, 0)` in alpha. Spark ping: 1 at the four sparks' pixels, 0
  elsewhere.

**`footprint.comp`**, one invocation a pixel of one panel, dispatched as for one pixel a lane:

- The workgroup `group` takes lattice `group % gap` and block `group / gap`: its pixels are
  `lattice + gap x (block x 8 + local)`. Its tile is the 12 x 12 lattice points from `lattice + gap x (block x 8 - 2)`,
  point (i, j) at that plus `gap x (i, j)`.
- Shared: the tile's colour and variance (`vec4`), its normal and depth (`vec4`; depth -1 for a point outside the
  panel) and its spark (`float`), 144 of each. The 64 invocations load them, invocation k the points k, k + 64 and
  k + 128 below 144, from ping and spark ping when the iteration is even, from pong and spark pong when it is odd; then
  `barrier()`.
- The taps, the tile's 5 x 5 points around the pixel's own, those inside the panel: weight `k[dx + 2] x k[dy + 2]`
  times `DepthWeight(z_p, z_q, gradient_p, |(dx, dy)| x gap)` times `max(0, n_p . n_q)^128` times
  `exp(-|b_p - b_q| / (4 x sqrt(max(variance_p, 0)) + 1e-4))`, as App A's noise-guided filter.
- Written to pong and spark pong (even) or ping and spark ping (odd): the weighted colour over the weights' sum, the
  sum of weight^2 x variance over the square of the weights' sum, and the weighted sparks over the weights' sum.

**`ring.vert`** and **`ring.frag`**: instance i is a ring around spark i in the third panel, centre the spark's pixel
centre plus (512, 0); radius `2 sqrt(341)`, about 36.9 pixels, two standard deviations of the five passes unguided
(each pass's B3-spline has a variance of gap^2 along x: 1 + 4 + 16 + 64 + 256 = 341); from 1 pixel inside to 1 pixel
outside that; 64 segments of two triangles, vertex v of segment `v / 6`. Positions in the picture's pixels, divided by
(768, 256), times 2, less 1. The fragment shader writes (1, 1, 1, 1).

**`compose.comp`**: panel 1 the average, white within 1 pixel of each spark; panel 2 pong (five passes end in pong);
panel 3 `0.3 x pong + heat(spark pong)`, `h = clamp(1 + log10(s) / 4, 0, 1)` (0 for s of 0), the colour
`(min(1.6 h, 1), h^2, 0.6 h^3)`; then mixed towards white by the rings image's alpha at that pixel of the picture.
Every colour is clamped to 0 to 1, alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | mixed into every pixel's random numbers | 152 |

The checks run 8 frames at 768 x 256 (the spec's `args` line) and read the last.

## The checks (`expected.spec`)

Stage 5, the picture:

- The filter smooths the orange ball's shadow
- Filtering keeps the lit floor's brightness
- On the lit floor a spark's footprint reaches 12 pixels
- The footprint in the shadow stops at the shadow's edge
- The footprint beside the teal ball stays out of the orange ball's shadow
- The rings' edges are smoothed by 4 samples

Some mistakes pass every check, and are wrong all the same: Lesson 152, Step 6 has the runs.

## Running it

```
RunApps.bat 152b
```
