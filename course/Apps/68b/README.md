# App 68b: a painter's pipeline

Lesson 68, barriers, stages, access masks. Five brush strokes on a canvas, made in one buffer in one frame by three
kinds of work: a copy puts the strokes' descriptions into the buffer, a compute shader turns each stroke into a ribbon
of vertices in the same buffer, and a draw reads those vertices as its vertex input and paints the strokes one after
another, each over the ones before. Between the copy and the dispatch, and between the dispatch and the draw, a buffer
barrier of yours: its stages, its accesses, and the bytes it covers. It also uses two older lessons:
[21](../../lessons/21-pipeline-builder.html) (the graphics pipeline builder: its vertex input, and a pipeline that
draws with dynamic rendering into the target) and [22](../../lessons/22-primitive-assembly-and-topology.html) (a
triangle strip, and the way it turns every second triangle round).

## Your files

In `Apps/68b/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Painter>(argc, argv);`);
`Painter.hpp` and `Painter.cpp`, the class `Apps::Painter`, derived from `FRG::Framework::App`; and in `Shaders/`,
`ribbons.comp`, `brush.vert` and `brush.frag`. RunApps builds every `.cpp` in `Source/`, so other names would build too;
these are the lesson's.

## What it draws

- The **canvas**: the framework's target, 512 x 512 by default, drawn into directly: one rendering, its colour
  attachment the target's view, cleared to `F2E8D5` and stored.
- The **strokes**: five, painted in this order, each over the ones before. Positions are 0 to 1 across and down the
  canvas; a stroke runs from `from` to `to`, its middle pushed sideways by `bend`, its half width `width` at its middle:

  | Stroke | from | to | bend | width | paint |
  |---|---|---|---|---|---|
  | 0 | (0.08, 0.30) | (0.92, 0.22) | 0.08 | 0.045 | `2A4BA0` |
  | 1 | (0.15, 0.80) | (0.85, 0.55) | -0.10 | 0.050 | `B22234` |
  | 2 | (0.20, 0.10) | (0.55, 0.90) | 0.12 | 0.040 | `D99A2B` |
  | 3 | (0.62, 0.12) | (0.45, 0.88) | -0.08 | 0.040 | `2E8B6E` |
  | 4 | (0.70, 0.70) | (0.92, 0.86) | 0.03 | 0.025 | `23211F` |

  The paint is the stored numbers of the hex colour (`Common::Colour::FromHex`), alpha 1.
- A **ribbon**: `sections` cross-sections (the option `--sections`, 48), section i at u = i / (sections - 1). With
  chord = to - from, side = the chord turned a quarter, normalized ((-y, x)): the middle line is
  `mix(from, to, u) + side x bend x sin(pi u)`, its direction `chord + side x bend x pi x cos(pi u)`, and across = that
  direction turned a quarter, normalized. The half width is `width x (0.3 + 0.7 x sqrt(sin(pi u)))`: the brush presses
  hardest in the middle. Section i gives two vertices: 2i at middle - across x half width, on the stroke's left as one
  walks from `from` to `to` on the screen, and 2i + 1 at middle + across x half width, on its right. Each vertex's
  position is in clip space (x 2 - 1); its brush coordinates are (u, 1) for 2i and (u, -1) for 2i + 1; its colour, the
  stroke's paint.
- The **paint** of a pixel: the colour, times `0.86 + 0.14 x bristles`, times `edge`, where
  `bristles = 0.5 + 0.5 sin(23 v + 2 sin(9 u))` and `edge = 1 - 0.3 |v|^6`, (u, v) the interpolated brush coordinates.

## One buffer, three kinds of work

- The **strokes** buffer: a `HostBuffer` of the five `Stroke`s (48 bytes each, the shader's std430 struct: `from`,
  `to`, `colour`, `bend`, `width`, two floats unused), transfer source.
- The **paint** buffer: one device-local buffer, usage transfer destination, storage buffer and vertex buffer. Bytes 0
  to 239: the five strokes. From byte 1024: the vertices, room for 5 x 256 x 2 of 32 bytes (`position`, `brush`,
  `colour`: two `vec2`, a `vec4`). 1024 is a multiple of 256, the largest `minStorageBufferOffsetAlignment` Vulkan
  allows, so the vertices' binding is aligned on any GPU.
- Each frame, in this order:
  1. `vkCmdCopyBuffer` of the 240 bytes of strokes to the paint buffer's start.
  2. A buffer barrier on bytes 0 to 239, between the copy's write and the dispatch's read.
  3. The dispatch: `ribbons.comp`, local size 64 x 1, one invocation a section, `ceil(sections / 64)` x 5 groups;
     set 0, binding 0 the strokes (bytes 0 to 239, `readonly`), binding 1 the vertices (from byte 1024, `writeonly`);
     a push block of one `uint`, `sections`.
  4. A buffer barrier on the vertices' bytes, between the dispatch's writes and the draw's read of them as vertices.
  5. The target to `COLOR_ATTACHMENT_OPTIMAL`; the rendering; the paint buffer bound as vertex buffer 0 at byte 1024;
     one draw a stroke, 2 x sections vertices from vertex 2 x sections x stroke; the end of the rendering; the target
     to its final layout; one `Submit`.
- The draw pipeline: `brush.vert` and `brush.frag`; vertex binding 0 of stride 32; attributes 0 `R32G32_SFLOAT` at 0
  (position), 1 `R32G32_SFLOAT` at 8 (brush), 2 `R32G32B32A32_SFLOAT` at 16 (colour); topology
  `TRIANGLE_STRIP`; one colour attachment of `TargetFormat()`; everything else the builder's default (back faces
  culled, counter-clockwise the front).
- Setup refuses (`InvalidArgument`) a `--sections` outside 2 to 256.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--sections N` | how many cross-sections each stroke has, 2 to 256 | 48 |
| `--reverse` | paint the strokes in the opposite order: the first one on top | off |

Try `--sections 4` (each stroke a few flat pieces) and `--reverse`. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3: this app's spec names no shader, and RunApps says so and goes on.

Stage 5, the picture, at the default size and options:

- The canvas is cleared
- The first stroke is drawn from the buffer
- The second stroke is drawn too
- The ribbon has no gaps
- The last stroke is the thinnest
- A later stroke covers an earlier one
- The green stroke is over the ochre one

Stage 4 is where a barrier done wrong shows, and a pipeline made for another format than the target's: RunApps runs the
app with the validation layer and its synchronization checks on, and stops on anything the layer reports. Lesson 68,
Step 3 measured, for two dispatches, a read after a missing barrier seeing the right values; the apps' pictures with a
mistake were not compared, and every one measured here stops at stage 4 but two, which are not wrong: a barrier on the
whole buffer, and barriers of `ALL_COMMANDS` with `MEMORY_READ` and `MEMORY_WRITE`. Both wait for more than they must.
Nor can any check see a barrier missing between one frame and the next (the next frame's copy writes what this frame's
dispatch read): the framework waits for each frame's fence before the next begins. Write the barriers as above, and
check them by reading.

## Running it

```
RunApps.bat 68b
```
