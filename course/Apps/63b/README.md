# App 63b: a shuffle ripple

Lesson 63, ballot, shuffle, clustered. A ripple of 64 rings around the middle of the target, as on water after a
stone. A compute shader gives each ring a width (a swell and a jitter), smooths the widths four rings at a time with two
subgroup shuffles, and adds the widths up into radii; one triangle over the whole target then draws the rings, as made
on the left half and smoothed on the right. Where the halves meet, every fourth ring lines up: smoothing keeps each
four's total. It also uses two older lessons: [58](../../lessons/58-reductions.html) (a prefix sum in shared memory,
in rounds, two barriers a round: the radii) and [21](../../lessons/21-pipeline-builder.html) (the graphics pipeline
builder: one triangle that covers the target, drawn into it with dynamic rendering).

## Your files

In `Apps/63b/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Ripple>(argc, argv);`);
`Ripple.hpp` and `Ripple.cpp`, the class `Apps::Ripple`, derived from `FRG::Framework::App`; and in `Shaders/`,
`ripple.comp`, `ripple.vert` and `ripple.frag`. RunApps builds every `.cpp` in `Source/`, so other names would build
too; these are the lesson's, and stage 3 looks for the compute shader by this path.

## What it draws

- The **target**: the framework's, 512 x 512 by default, drawn into directly: one rendering, its colour attachment the
  target's view, cleared to `2E3440` (no pixel of the ripple is that colour) and stored. Every frame the target starts
  in `UNDEFINED`; the app moves it to `COLOR_ATTACHMENT_OPTIMAL` for the rendering and leaves it in
  `frame.Target().FinalLayout()`.
- The **rings**: 64, ring 0 at the centre. Ring i's **width** in pixels is `10 + swell + jitter`, where
  `swell = round(4 sin(2 pi i / 16))` and `jitter = Hash(i + 64 x seed) % 9 - 4`, `seed` the option `--seed` (63), and `Hash`
  the 32-bit hash `lowbias32`, on `uint`s, every multiply wrapping at 2^32:

  ```
  uint Hash(uint x)
  {
      x ^= x >> 16;
      x *= 0x7feb352du;
      x ^= x >> 15;
      x *= 0x846ca68bu;
      x ^= x >> 16;
      return x;
  }
  ```

  So every width is 2 to 18 pixels. Every check of the picture was worked out from these widths: the hash must be
  exactly this one.
- **Smoothed**: each ring's width is replaced by the mean of the four widths of its quad (rings 0 to 3, 4 to 7, and so
  on). Widths and radii are kept in quarter pixels, whole numbers: as made, a width is 4 x its pixels; smoothed, it is
  the sum of the quad's four widths in pixels, which is their mean in quarter pixels.
- **Radii**: ring i's inner radius is the sum of the widths of rings 0 to i - 1 (an exclusive prefix sum), both ways.
- The **centre** is the middle of pixel (256, 256): `(width / 2 + 0.5, height / 2 + 0.5)`. A pixel left of the centre
  (its middle's x less than the centre's) shows the rings as made; any other, the rings smoothed. A pixel at distance d
  from the centre lies in the ring with `inner <= 4d < inner + width`; `across = (4d - inner) / width`. Its colour is
  `mix(trough, crest, (0.5 - 0.5 cos(2 pi across)) x (1 - i / 80))`: trough (0.02, 0.10, 0.22); crest (0.75, 0.95, 1.00)
  for an even ring, (0.20, 0.62, 0.92) for an odd one. Past the last ring, black (no pixel of a 512 x 512 target is).

## The shaders and the app

- `Source/Shaders/ripple.comp`: local size 64, one group. Set 0, binding 0: a `writeonly` std430 storage buffer of 64
  `uvec4`: for each ring, the inner radius and width as made, then the inner radius and width smoothed. A push block of
  one `uint seed`. Ring i is the invocation's place, `gl_SubgroupID x gl_SubgroupSize + gl_SubgroupInvocationID`
  (Lesson 62). The smoothing: `quad = w + subgroupShuffleXor(w, 1)`, then `quad += subgroupShuffleXor(quad, 2)`, both
  taken by every invocation. The radii: Lesson 58's inclusive prefix sum of the two widths at once, in a shared array of
  64 `uvec2`, rounds d = 1, 2, 4 ... 32, a barrier after the first write and two in each round; less the ring's own
  width.
- `Source/Shaders/ripple.vert`: no inputs; the corner of vertex k is (-1, -1), (-1, 3), (3, -1) for k = 0, 1, 2, a
  triangle that covers the whole target, counter-clockwise on the screen.
- `Source/Shaders/ripple.frag`: the same buffer at set 0, binding 0, `readonly`; a push block of one `vec2 centre`;
  the colour above.
- Setup refuses (`NotSupported`) a GPU whose subgroups cannot shuffle, or whose compute shaders may get subgroups
  narrower than 4 (the quads would not fit) or wider than 64 (a group of 64 would not hold whole subgroups, and the
  place above would not be promised): a SPIR-V 1.6 shader's subgroups may be any size from `minSubgroupSize` to
  `maxSubgroupSize` (`VkPhysicalDeviceSubgroupSizeControlProperties`, Vulkan 1.3). It logs the sizes.
- The rings' buffer: 1024 bytes, storage usage, device-local; one descriptor set of one storage buffer, for the
  compute and the fragment stage, shared by both pipelines.
- The draw pipeline: `Pipelines::GraphicsPipelineBuilder` with the two shaders, one colour attachment of the target's
  format (`TargetFormat()`), the set's layout, a push range of 8 bytes for the fragment stage; everything else the
  builder's default (triangles, back faces culled).
- One frame: the compute pipeline, the set, the seed pushed, one dispatch of 1 x 1 x 1; a memory barrier from the
  compute shader's storage writes to the fragment shader's storage reads; the target to `COLOR_ATTACHMENT_OPTIMAL`; the
  rendering, the draw pipeline, the viewport and scissor, the set, the centre pushed, one draw of 3 vertices; the end of
  the rendering; the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed S` | which jitter the ring widths get | 63 |

Try `--seed 7`. The checks run with the default.

## The checks (`expected.spec`)

Stage 3, the compute shader:

- The widths are smoothed with shuffles
- The prefix sum's rounds wait at a barrier

Stage 5, the picture:

- The first ring starts at the centre
- The radii add up all the rings inside
- Each smoothed ring is its four's mean
- The smoothing holds near the centre too
- Smoothing keeps each four's total: ring 16 starts at the same radius on both sides
- The triangle covers the far corner

Stage 4 is where a colour attachment of the wrong format, a missing barrier between the dispatch and the draw, the
target in the wrong layout, the buffer's binding without the fragment stage, the set not bound for the draw, or no
viewport and scissor, shows. Measured on the course's GPU, and seen by no check here: the ring taken from
`gl_LocalInvocationIndex` (the same numbers as the place on this GPU, not on every GPU), the barrier before the first
round of the prefix sum, and the attachment stored with `VK_ATTACHMENT_STORE_OP_DONT_CARE` (its contents after the
rendering are undefined; this GPU kept them). Write all three as above, and check them by reading.

## Running it

```
RunApps.bat 63b
```
