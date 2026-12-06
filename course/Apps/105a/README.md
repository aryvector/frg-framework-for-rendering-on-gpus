# App 105a: stippled glass

Lesson 105, coverage and sample masks. Three panes of coloured glass, a ruby, an emerald and a sapphire, overlap over
a checkered backdrop, drawn twice at four samples a pixel. In the upper half they are blended, sorted far to near, as
[Lesson 44](../../lessons/44-transparency-and-sort-order.html) draws see-through surfaces. In the lower half they are
stippled: each pane is opaque, but its fragment shader keeps only some of each pixel's four samples, chosen by a sample
mask, and the depth test orders the samples, so the panes are drawn in any order. The four samples are resolved into
the target, as [Lesson 45](../../lessons/45-multisampling-and-resolve.html) taught. The lower half is see-through
without any blending and without any sorting. Where one pane lies over the backdrop the two halves agree within a
level (the sapphire averaged over each 2 x 2 block of its dither); where panes overlap they differ, since four samples
hold less than blending mixes.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Stipple>(argc, argv)`.
- `Source/Stipple.hpp` and `Source/Stipple.cpp`: the class `Apps::Stipple`, derived from `FRG::Framework::App`: its
  Setup (the device, the four-sample images, three pipelines) and its frame.
- `Source/Shaders/fullscreen.vert` and `backdrop.frag`: the checkered backdrop.
- `Source/Shaders/pane.vert`: a pane's disc, from what is pushed.
- `Source/Shaders/blend.frag` (the upper half) and `stipple.frag` (the lower half, with the sample mask).

## What it draws

The framework's target, 512 x 512 by default. Every pane is drawn once into each half; a half is the target's whole
width and half its height.

| Rows | What |
|---|---|
| 0 to 255 | the backdrop, and the three panes blended over it, far to near |
| 256 to 511 | the backdrop, and the three panes stippled, in the list's order |

**The backdrop**: a checker of squares 32 pixels a side over the whole target, from `gl_FragCoord`: the square
(x / 32, y / 32), cream (0.93, 0.89, 0.80) where its column plus its row is even, slate (0.18, 0.20, 0.25) where it is
odd. It is drawn first, with one triangle over the target (`fullscreen.vert`: corner k at (-1, -1), (3, -1), (-1, 3)),
no depth test, no depth writes.

**The panes**, in this order (the list's order, nearest first). A pane's centre and radius are in pixels of a half,
512 x 256, measured from the half's top left corner:

| Pane | Centre | Radius | Colour | Alpha | Depth | First sample |
|---|---|---|---|---|---|---|
| ruby | (210, 105) | 80 | (0.90, 0.15, 0.20) | 0.5 | 0.3 | 2 |
| emerald | (302, 105) | 80 | (0.15, 0.75, 0.30) | 0.75 | 0.5 | 1 |
| sapphire | (256, 170) | 80 | (0.15, 0.35, 0.90) | 0.375 | 0.7 | 0 |

- Each pane is a disc of 64 triangles round its centre, `vkCmdDraw` of 192 vertices with no vertex buffer:
  `pane.vert` makes vertex i from triangle i / 3 and corner i mod 3, corner 0 at the centre, corners 1 and 2 on the rim
  at angles 2 pi (t + corner - 1) / 64 for triangle t. Its clip position is (x, y, the pane's depth, 1).
- What a pane's draw is pushed, to the vertex and the fragment stage, 40 bytes (`Stipple::Pane`): `vec2 centre`,
  `vec2 radius`, both in clip space of the half (the centre (cx, cy) in pixels is (cx / 256 - 1, cy / 128 - 1), the
  radius r is (r / 256, r / 128)); `vec4 colour`, the rgb and the alpha; `float depth`; `uint first`.
- Each half has its own viewport and scissor: x 0, width the target's; y 0 or half the target's height, height half
  the target's.

## The upper half: blended

- `blend.frag` writes the pane's colour with its alpha. The pipeline's colour attachment blends with
  `BlendMode::AlphaBlend` (source alpha over one minus source alpha). No depth test, no depth writes.
- The panes are drawn far to near: a copy of the list sorted by depth, largest first. Blending does not commute: the
  order of the draws is part of the answer.

## The lower half: stippled

- `stipple.frag` writes the pane's colour with alpha 1, and `gl_SampleMask[0]`:
  - the pixel's place in its 2 x 2 block, `ivec2(gl_FragCoord.xy)` with each of x and y taken mod 2, picks a threshold:
    0.125 for (0, 0), 0.625 for (1, 0), 0.875 for (0, 1), 0.375 for (1, 1) (Bayer's 2 x 2 matrix 0 2 / 3 1, plus a half,
    over 4);
  - the samples kept: `kept = floor(alpha x 4 + threshold)`, 0 to 4;
  - the mask: the lowest `kept` bits set, `(1 << kept) - 1`, turned round inside the four bits so that it starts at
    the pane's first sample: `((bits << first) | (bits >> (4 - first))) & 15`.
- No `discard` and no `demote`: the mask is the only way the pane is see-through.
- The pipeline has the depth test `LESS` with depth writes on. The panes are drawn in the list's order, nearest first:
  where two panes keep the same sample, the depth test keeps the nearer, whichever came first.

## The images and the frame

- The sample count: `Rasterizer::ChooseSampleCount` of the GPU, the target's format and `VK_FORMAT_D32_SFLOAT`, 4
  wanted. Any other count fails `Setup` with `NotSupported`.
- A colour image of the target's size and format, 4 samples, colour-attachment usage; a depth image of the target's
  size, `D32_SFLOAT`, 4 samples, depth-attachment usage. All three pipelines draw at 4 samples, with the depth format
  `D32_SFLOAT` and one colour attachment in the target's format.
- The frame: the colour image and the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`, the depth image to
  `DEPTH_ATTACHMENT_OPTIMAL`; one rendering over the whole target whose colour attachment is
  `Rasterizer::MakeResolvingColorAttachment` of the colour image into the target, cleared to (0, 0, 0, 0), and whose
  depth attachment is the depth image, cleared to 1.0, not stored; the backdrop, the upper half, the lower half; then
  the target to its `FinalLayout()`.
- The device: `GraphicsOperations`, nothing more.

## Options

None of its own: the framework's standard options only. The checks read the picture at the default size.

## The checks (`expected.spec`)

Stage 3, the shader `stipple.frag`:

- The mask is made of bits, one a sample kept
- The number of samples kept is the alpha times four plus the dither, rounded down
- No discard
- No demote

Stage 5, the picture:

- The backdrop is drawn and resolved into the target
- The ruby's rim is smoothed: four samples a pixel, averaged
- Above, the ruby alone is blended at alpha 0.5
- Above, the ruby is over the emerald: drawn far to near
- Above, all three overlap in the order far to near
- Below, the ruby keeps two samples of four
- Below, the emerald keeps three samples of four
- Below, the sapphire's dither keeps one sample in pixel (even, even)
- Below, the sapphire's dither keeps two samples in pixel (odd, even)
- Below, the ruby and the emerald share the pixel by their masks
- Below, all three overlap: each sample is its nearest pane's
- Below, the emerald over the sapphire leaves the sapphire its sample 0

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. A pipeline whose
sample count is not its images' stops there.

## Running it

```
RunApps.bat 105a
```
