# App 103a: a thin-wire voxeliser

Lesson 103, conservative rasterisation. Three thin wires, red, green and blue, lie across a grid of 64 x 64 cells, each
wire a ribbon 0.3 of a cell wide, far thinner than a cell. Every cell a wire touches is counted, wire by wire, by atomic
adds into a storage image: the cells are drawn as pixels of a 64 x 64 rendering, so the rasterizer decides which cells
a triangle reaches, and the ordinary rasterizer, which covers a cell only when the triangle covers its centre, would
leave the thin wires full of gaps. Conservative rasterization counts every cell a triangle touches. The grid is then
shown 8 x 8 pixels a cell, each wire's colour where it touched, brighter the more of its triangles touched the cell, the
colours of crossing wires added; the wires themselves are drawn over it, half see-through. It also uses two older
lessons: [22](../../lessons/22-primitive-assembly-and-topology.html) (each wire is a triangle strip: its triangles made
from the strip's points as the GPU makes them, and drawn as a strip) and
[57](../../lessons/57-workgroups-and-shared-memory.html) (an atomic add: many fragments add to one cell at the same
moment, here in a storage image).

## Two paths: the GPU's own mode, or an emulation

The app asks for `VK_EXT_conservative_rasterization` as an optional extension, takes the GPU's own mode when the device
has it and `--conservative` is `auto` (the default), the emulation otherwise, and logs which:

- **The GPU's own mode** (the extension is offered: the learner's AMD Radeon RX 9070 XT offers it): the cells pipeline
  draws each triangle as it is, with a `VkPipelineRasterizationConservativeStateCreateInfoEXT` on its rasterization
  state's chain, mode `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`, extra size `0`. The log line:
  `conservative rasterization: the GPU's own (VK_EXT_conservative_rasterization), primitiveOverestimationSize S`,
  S the device's growth, read with `vkGetPhysicalDeviceProperties2`.
- **The emulation** (the extension is not offered: the course's GPU, lavapipe, does not): the same pipeline without
  the structure; the vertex shader draws, for each triangle, a triangle twice the size of its box grown by a cell on
  every side, so that every cell the triangle touches gets a fragment, and the fragment shader keeps only the cells whose
  square the triangle overlaps (Lesson 103's separating axis test). The log line:
  `conservative rasterization: emulated (VK_EXT_conservative_rasterization not offered)`, or
  `conservative rasterization: emulated (--conservative emulate)` when the device has the extension.

The checks below hold for both: each reads a cell that every triangle either overlaps by more than 0.1 of a cell or
misses by more than 0.1, so a touch (which the GPU's mode counts and the emulation does not) and a growth of up to 0.1 of
a pixel change nothing they read. Only the emulation was run for this course; on a GPU with the extension, run
`RunApps 103`, and the app's log line says which path ran.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Voxeliser>(argc, argv)`.
- `Source/Voxeliser.hpp` and `Source/Voxeliser.cpp`: the class `Apps::Voxeliser`, derived from `FRG::Framework::App`;
  its Setup, its frames, and the wires (`Voxeliser::MakeWire` and `Voxeliser::MakeWires`, given below).
- `Source/Shaders/cells.vert` and `cells.frag`: the cells pass. `show.vert` and `show.frag`: the grid.
  `wire.vert` and `wire.frag`: the wires over it.

## The wires (given)

Each wire is a centre line of points, in cells, widened to a ribbon: at every point, a point 0.15 of a cell to its
left and one to its right, across the direction from the point before to the point after (the line's own point at
its ends). The strip takes them in pairs, left then right, except the green wire's, right then left: so the green
wire's triangles go round the other way from the others'. Copy this into `Voxeliser.cpp`:

```cpp
std::vector<glm::vec2> Voxeliser::MakeWire(const std::vector<glm::dvec2>& centre, bool rightFirst)
{
    std::vector<glm::vec2> strip;
    const size_t n = centre.size();
    for (size_t i = 0; i < n; ++i)
    {
        const glm::dvec2 before = centre[i == 0 ? 0 : i - 1];
        const glm::dvec2 after  = centre[i + 1 == n ? n - 1 : i + 1];
        const glm::dvec2 along  = after - before;
        const double     length = std::sqrt(along.x * along.x + along.y * along.y);
        const glm::dvec2 side{-along.y / length * 0.15, along.x / length * 0.15};
        const glm::vec2  left(centre[i] + side), right(centre[i] - side);
        strip.push_back(rightFirst ? right : left);
        strip.push_back(rightFirst ? left : right);
    }
    return strip;
}

std::array<std::vector<glm::vec2>, 3> Voxeliser::MakeWires()
{
    std::vector<glm::dvec2> red, green, blue;
    for (int k = 0; k < 29; ++k)
        red.push_back({4.0 + 2.0 * k, 20.0 + 10.0 * std::sin(0.2 * (4.0 + 2.0 * k))});
    for (int k = 0; k < 37; ++k)
    {
        const double angle = 2.0 * 3.141592653589793 * k / 36.0 + 0.3;
        green.push_back({34.0 + 16.0 * std::cos(angle), 38.0 + 16.0 * std::sin(angle)});
    }
    for (int t = 0; t < 19; ++t)
        blue.push_back({5.0 + 54.0 * t / 18.0, 59.0 - 52.0 * t / 18.0 + 3.0 * std::sin(1.1 * t)});
    return {MakeWire(red, false), MakeWire(green, true), MakeWire(blue, false)};
}
```

(The answer keeps the 0.15 as a constant, `kHalfWidth`.) The three strips have 58, 74 and 38 points: 170 points, 164
triangles.

## The device

`GraphicsOperations`; the feature `fragmentStoresAndAtomics` required (a fragment shader that writes a storage image);
`VK_EXT_conservative_rasterization` asked for as an optional extension. After `CreateDevice`, `Features()` says whether
the device has it. With it and `--conservative auto`, read its `VkPhysicalDeviceConservativeRasterizationPropertiesEXT`
(through `vkGetPhysicalDeviceProperties2`) for the log line.

## The buffers

- `points`: every wire's strip, one after another, a `Resources::HostBuffer` of `glm::vec2`, usage vertex buffer.
- `triangles`: every wire's triangles, three corners each (six floats), one after another, a `Resources::HostBuffer`,
  usage storage buffer. A wire of n points has `Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n)`
  triangles; triangle t's corners are the points `Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n,
  t)` lists (Lesson 22).
- Remember, for each wire, its first point and point count, and its first triangle and triangle count.

## The cells

- An image of the app's own: 64 x 64, `VK_FORMAT_R32_UINT`, usage storage and transfer destination. A cell's 32 bits
  are four bytes, a byte a wire: bits 0 to 7 count the red wire's triangles that touched it, 8 to 15 the green's, 16
  to 23 the blue's.
- Set 0: binding 0, the cells, a storage image (fragment stage), `VK_IMAGE_LAYOUT_GENERAL`; binding 1, the triangles,
  a storage buffer (vertex stage), the whole buffer.
- Each frame, first: the cells from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, cleared to 0, then to `GENERAL`.

## The cells pass

- A rendering of 64 x 64 with one colour attachment whose view is `VK_NULL_HANDLE`: no image at all. The pipeline is
  made for one colour attachment of `VK_FORMAT_UNDEFINED` (the builder wants one; an attachment with no view must have
  no format). Viewport and scissor 64 x 64: one pixel a cell.
- Pipeline: `Shaders/cells.vert` and `cells.frag`, cull mode none, the set's layout, a push constant range of 8 bytes
  for the vertex and fragment stages: `uint emulated` (1 for the emulation, 0 for the GPU's own mode) and `uint wire`
  (0, 1, 2). With the GPU's own mode, the conservative state on its rasterization state's chain (above).
- One draw a wire: `3 x triangleCount` vertices from vertex `3 x firstTriangle`, after pushing its number.
- `cells.vert`: set 0, binding 1, `readonly buffer Triangles { vec2 v[]; }` (std430). The first corner of the vertex's
  triangle is `v[gl_VertexIndex / 3 * 3]`, the others after it; all three go to the fragment shader as `flat` outputs
  at locations 0, 1, 2. The position: the vertex's own corner; emulated, instead, with lo the triangle's smallest x and y
  less 1 and size its largest x and y plus 1, less lo: corner 0 at lo, corner 1 at lo plus twice size's x across,
  corner 2 at lo plus twice size's y down. A point p in cells is `p / 64 x 2 - 1` in clip space.
- `cells.frag`: set 0, binding 0, `r32ui uimage2D cells`. The cell is the fragment's pixel. Emulated, a cell whose
  square, from (x, y) to (x + 1, y + 1), the triangle does not overlap adds nothing. The overlap test: the triangle's
  box against the square (no overlap when the largest x is at most the square's left, or the smallest at least its
  right; the same in y); then each edge's inward normal, the edge's direction (dx, dy) turned to (-dy, dx) times the
  sign of the cross product of b - a and c - a, and the square's corner furthest along it: no overlap when that corner
  less the edge's first corner has a dot product with the normal of at most 0. A touch is not an overlap. Then
  `imageAtomicAdd` of 1 shifted left by 8 times the wire.

## The grid and the wires

- A barrier between the two passes: the fragment shader's storage writes before the fragment shader's storage reads.
- The target to `COLOR_ATTACHMENT_OPTIMAL`; one rendering of the whole target; `show.vert`, one triangle over the
  target, corners (-1, -1), (3, -1), (-1, 3) from `gl_VertexIndex`; `show.frag` reads the cells with `imageLoad` (the
  same set, binding 0). Pixel (px, py) shows cell (px / 8, py / 8): the background `(0.055, 0.063, 0.090)`, plus, for
  each wire w whose byte n is not 0, its colour times `0.30 + 0.175 x min(n, 4)`; red `(0.95, 0.22, 0.25)`, green
  `(0.20, 0.85, 0.35)`, blue `(0.25, 0.45, 1.00)`; each channel at most 1. A pixel whose x or y is a multiple of 8 is
  mixed 60 % towards the grid's `(0.120, 0.135, 0.180)`. Past cell 63, the background.
- Then the wires, in the same rendering: `wire.vert` (`vec2 point` at location 0, the `points` buffer at binding 0,
  stride 8; the same mapping as cells.vert's, over a viewport of 512 x 512), `wire.frag`
  `(1.0, 0.97, 0.88, 0.55)`, `BlendMode::AlphaBlend`, topology `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`, cull mode none.
  One draw a wire: all its points, from its first.
- The target to `FinalLayout()`.

The target must be at least 512 x 512 (`InvalidArgument` otherwise).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--conservative auto` or `emulate` | the GPU's own mode when it has the extension, or the emulation always | `auto` |

The checks run with the default and `--frames 2`. On a GPU with the extension, run it both ways and compare.

## The checks (`expected.spec`)

Stage 3, `Shaders/cells.frag`: **Each touch is counted with an atomic add**.

Stage 5, the grid after the second frame:

- A cell the wire crosses away from its centre is counted
- A cell inside a triangle's box that no wire touches stays empty
- The green wire, wound the other way round, is counted too
- Where two wires share a cell, it holds both counts
- The cells are counted again from 0 each frame
- Every triangle of the strip is counted
- The wire itself is drawn whole, as a strip

Four mistakes passed every stage on the course's GPU, measured: the conservative state chained without asking whether
the device has the extension (the validation layer, 1.4.357, said nothing, and lavapipe ignored the structure); no
barrier between the cells pass and the grid (the synchronization checks reported nothing); a touch counted as an
overlap (no check reads a cell a triangle only touches); and the strip's every second triangle not turned round (the
test's sign of the area takes either winding). Write them as this README says, and check them by reading.

## Running it

```
RunApps.bat 103a
```

Was not run here: the GPU's own mode (lavapipe lacks the extension), Windows, a window. On the AMD Radeon RX 9070 XT,
whose report gives `primitiveOverestimationSize` 0.0, the log should say `the GPU's own` and that size, and the checks
should pass as they do here. The GPU's mode also counts a cell a triangle only touches, which the emulation leaves out,
so a few cells there may be lit, or brighter, where the course's picture has none; no check reads such a cell.
