# App 68a: a two-pass glow

Lesson 68, barriers, stages, access masks. A neon sign on a dark wall, and its glow. A compute shader writes the sign
into the first mip level of an image of its own; blits make every smaller level from the one before; a fragment shader
draws the sign from the first level and its glow from the smaller ones, each already a blurred copy. Between the
compute pass and the fragment pass sit the blits, and between every two of these steps a barrier of yours, with the
stages and accesses of exactly the work on each side. It also uses two older lessons:
[29](../../lessons/29-mipmaps-and-lod-selection.html) (a mip chain, built level by level, and levels chosen by the
shader with `textureLod`) and [28](../../lessons/28-samplers-and-filtering.html) (a sampler: linear filtering, and what
happens at the edge of the image).

## Your files

In `Apps/68a/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Glow>(argc, argv);`);
`Glow.hpp` and `Glow.cpp`, the class `Apps::Glow`, derived from `FRG::Framework::App`; and in `Shaders/`, `sign.comp`,
`glow.vert` and `glow.frag`. RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the
lesson's, and stage 3 looks for the fragment shader by this path.

## What it draws

- The **chain**: an image of the app's own, 256 x 256, `R16G16B16A16_SFLOAT`, a full mip chain (9 levels: 256, 128,
  64 ... 1), usage storage, transfer source, transfer destination and sampled. `R16G16B16A16_SFLOAT` holds light
  brighter than 1: a tube is 4 times brighter than white, so that it still glows after the chain has averaged it over
  32 x 32 texels.
- The **sign**, in level 0, written by `sign.comp`, one invocation a texel, in linear light. Texel (x, y)'s middle is
  p = (x + 0.5, y + 0.5). The wall is (0.012, 0.010, 0.030). A tube adds `4 x colour x clamp(2 - d, 0, 1)`, d the
  distance from p to the tube's middle line, in texels: full within 1 texel, nothing past 2. Three tubes:
  - the **ring**: centre (128, 112), radius 64, d = | |p - centre| - 64 |; colour (0.15, 0.85, 1.00);
  - the **bar**: the segment from (64, 212) to (192, 212); colour (1.00, 0.50, 0.08);
  - the **edge tube**: the segment from (6, 40) to (6, 216), 6 texels from the left edge; colour (1.00, 0.10, 0.60).
- **Levels 1 to 8**: each blitted from the level before with `VK_FILTER_LINEAR`, the whole of one level into the whole
  of the next, half its size: each new texel the mean of four (Lesson 29, Step 1).
- The **target**: the framework's, 512 x 512 by default, drawn by one triangle that covers it, corners (-1, -1),
  (-1, 3), (3, -1), uv = corner x 0.5 + 0.5 (0 to 1 across the target). The rendering does not load the target (the
  triangle covers every pixel) and stores it. The colour of a pixel, from the chain through a sampler:
  `light = textureLod(chain, uv, 0)`, plus `strength x` the sum, over the levels from 1 to `widest`, of `Soft(level)`:
  the mean of four `textureLod` reads at that level, at uv plus and minus half a texel of that level on x and on y
  (half a texel is 0.5 over `textureSize(chain, level)`). The pixel is `1 - exp(-light)`, alpha 1: bright light
  towards 1, never past it.
- The **sampler**: linear filtering (magnification and minification), linear between levels, and clamped to the edge
  on both axes: nothing past the right edge is read from the left.

## Barriers

Every barrier between two uses of the chain is the app's own: one `VkImageMemoryBarrier2` on the levels it names,
recorded with `vkCmdPipelineBarrier2`. Each side names the stage of the work on that side, what it does to the image
there (its access), and the layout it needs: exactly that work, no more. In each frame, in this order:

1. Level 0, before the dispatch: from nothing (stage `NONE`, no access, `UNDEFINED`) to `COMPUTE_SHADER`,
   `SHADER_STORAGE_WRITE`, `GENERAL`.
2. After the dispatch, one dependency of two barriers: level 0 from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL`
   to `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL`; levels 1 to 8 from nothing to `BLIT`, `TRANSFER_WRITE`,
   `TRANSFER_DST_OPTIMAL`.
3. After the blit into level k, for k from 1 to 7: level k alone from `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`
   to `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL`.
4. After the last blit, one dependency of two barriers to `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`,
   `SHADER_READ_ONLY_OPTIMAL`: levels 0 to 7 from `BLIT`, no access, `TRANSFER_SRC_OPTIMAL` (a read leaves nothing to
   make available); level 8 from `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`.

A blit runs at the `BLIT` stage: Lesson 66's copy rows name `COPY`, the stage of copies, which does not cover a blit.
The target's two moves (to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, to `frame.Target().FinalLayout()` after)
are Lesson 26's `TransitionImage`.

## The shaders and the app

- `Source/Shaders/sign.comp`: local size 8 x 8; set 0, binding 0: level 0, `rgba16f`, `writeonly image2D`. 32 x 32
  groups.
- `Source/Shaders/glow.vert`: no inputs; the corner from `gl_VertexIndex`; uv out at location 0.
- `Source/Shaders/glow.frag`: set 0, binding 1: the chain, `sampler2D`; a push block of two floats, `strength` and
  `widest`; uv in at location 0; colour out at location 0.
- One descriptor set for both pipelines: binding 0 a storage image for the compute stage (a view of level 0 alone, in
  `GENERAL`), binding 1 a combined image sampler for the fragment stage (the chain's own view, every level, in
  `SHADER_READ_ONLY_OPTIMAL`, with the sampler).
- The draw pipeline: `Pipelines::GraphicsPipelineBuilder` with the two shaders, one colour attachment of
  `TargetFormat()`, the set's layout, a push range of 8 bytes for the fragment stage; everything else the builder's
  default.
- Setup refuses (`InvalidArgument`) a `--widest` outside 1 to 7, and logs `the chain: 256 x 256, 9 levels`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--strength S` | how bright the glow is: 0 is none | 1 |
| `--widest N` | the coarsest level the glow reads, 1 to 7 | 5 |

Try `--widest 7` (the glow fills the ring) and `--strength 0` (the sign alone). The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the fragment shader:

- The glow reads the levels it chooses
- No level is left to the GPU

Stage 5, the picture, at the default size and options:

- The wall far from the sign is dark
- The ring is lit
- The tube's edge is smooth
- The glow spreads past the ring
- Under the bar, the widest levels glow
- The edge tube's glow stays on the left

Stage 4 is where a barrier done wrong shows: RunApps runs the app with the validation layer and its synchronization
checks on, and stops on anything the layer reports. On the course's GPU a barrier mistake does not show in the picture
(Lesson 68, Step 3 measured it); every one measured here stops at stage 4 but one: a barrier wider than it must be (`ALL_COMMANDS` and `MEMORY_READ`,
`MEMORY_WRITE` on both sides) is correct, only slower on a GPU that could have overlapped the work, and passes. Nor
can any check see a barrier missing between one frame and the next: the framework waits for each frame's fence before
the next begins. Write both as above, and check them by reading.

## Running it

```
RunApps.bat 68a
```
