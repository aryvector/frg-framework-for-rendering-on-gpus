# App 103b: a coverage map of slivers

Lesson 103, conservative rasterisation. A fan of 48 thin triangles, slivers, around a hub, on a grid of 32 x 32
cells, counted twice side by side: on the left by the ordinary rasterizer, which covers a cell only when a sliver
covers the cell's centre; on the right conservatively, every sliver that touches a cell counted in it. Each count is a
fragment adding 1 to its cell. The two maps are shown 8 x 8 pixels a cell, coloured by count, and the slivers' edges
are drawn over both. It also uses two older lessons:
[25](../../lessons/25-rasterisation-rules-sample-locations-and-depth-bias.html) (the rule for a sample on an edge two
triangles share: exactly one of them covers it, so the left map counts every cell inside the fan once, with no gap and
nothing twice) and [23](../../lessons/23-lines-points-and-polygon-mode.html) (the edges drawn in polygon mode LINE,
which needs the device's `fillModeNonSolid`).

## Two paths: the GPU's own mode, or an emulation

As App 103a: the app asks for `VK_EXT_conservative_rasterization` as an optional extension, logs which path it takes
(the GPU's own mode when the device has it and `--conservative` is `auto`, the default), and draws the right map

- **with the GPU's own mode** (the learner's AMD Radeon RX 9070 XT offers it): the left map's pipeline again, with a
  `VkPipelineRasterizationConservativeStateCreateInfoEXT` on its rasterization state's chain (mode
  `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`, extra size `0`), the same shaders, nothing emulated;
- **or emulated** (lavapipe, the course's GPU, does not offer it): the left map's pipeline itself, pushed
  `emulated = 1`: the vertex shader grows each sliver, the fragment shader keeps only the cells it overlaps.

The log line is `conservative rasterization: the GPU's own (VK_EXT_conservative_rasterization)`,
`conservative rasterization: emulated (VK_EXT_conservative_rasterization not offered)`, or
`conservative rasterization: emulated (--conservative emulate)` when the device has the extension. The checks hold for
both (each conservative count it reads comes from slivers that overlap the cell by more than 0.1 of a cell or miss it
by more than 0.1); only the emulation was run for this course.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Slivers>(argc, argv)`.
- `Source/Slivers.hpp` and `Source/Slivers.cpp`: the class `Apps::Slivers`, derived from `FRG::Framework::App`; its
  Setup, its frames, and the fan (`Slivers::MakeFan`, given below).
- `Source/Shaders/fan.vert` and `count.frag`: the count passes. `show.vert` and `show.frag`: the maps. `wire.frag`:
  the edges (with `fan.vert`).

## The fan (given)

The hub is the centre of cell (16, 16), (16.5, 16.5); the rim is a square 24 cells across around it, a point every 2
cells, 48 points going round clockwise on the screen; sliver i is the hub, rim point i and rim point i + 1 (the last
with the first). Every corner is one of these 49 points, the same float wherever it is used. Copy this into
`Slivers.cpp`:

```cpp
std::vector<glm::vec2> Slivers::MakeFan()
{
    std::vector<glm::vec2> rim;
    for (int k = -12; k < 12; k += 2) rim.push_back({12.f, float(k)});     // right side, going down
    for (int k = 12; k > -12; k -= 2) rim.push_back({float(k), 12.f});     // bottom, going left
    for (int k = 12; k > -12; k -= 2) rim.push_back({-12.f, float(k)});    // left side, going up
    for (int k = -12; k < 12; k += 2) rim.push_back({float(k), -12.f});    // top, going right
    const glm::vec2 hub{16.5f, 16.5f};
    std::vector<glm::vec2> fan;
    for (size_t i = 0; i < rim.size(); ++i)
    {
        fan.push_back(hub);
        fan.push_back(hub + rim[i]);
        fan.push_back(hub + rim[(i + 1) % rim.size()]);
    }
    return fan;
}
```

The fan goes into a `Resources::HostBuffer` of its 144 corners, usage storage buffer.

## The device

`GraphicsOperations`; the feature `fillModeNonSolid` required (polygon mode LINE); `VK_EXT_conservative_rasterization`
asked for as an optional extension; after `CreateDevice`, `Features()` says whether the device has it.

## The coverage image and the set

- An image of the app's own: 64 x 32, `VK_FORMAT_R16_SFLOAT`, usage colour attachment and sampled: the left map in
  texels 0 to 31 across, the right map in 32 to 63. A count is a small whole number, which a 16-bit float holds exactly.
- A sampler, nearest, clamped to the edge.
- Set 0: binding 0, the coverage image and the sampler (fragment stage), `SHADER_READ_ONLY_OPTIMAL`; binding 1, the fan,
  a storage buffer (vertex stage), the whole buffer.

## The count passes

- One rendering of the coverage image, 64 x 32, cleared to 0, stored.
- The count pipeline: `fan.vert` and `count.frag`, cull mode none, one colour attachment of `VK_FORMAT_R16_SFLOAT` with
  `BlendMode::Additive`: what a fragment writes is added to the cell. The set's layout; a push constant range of 12 bytes
  for the vertex and fragment stages: `vec2 origin` (where the map's cells start in the image, in texels) and
  `uint emulated`.
- The left map: viewport and scissor 32 x 32 at (0, 0); push origin (0, 0), emulated 0; draw 144 vertices.
- The right map: viewport and scissor 32 x 32 at (32, 0); the conservative pipeline with emulated 0, or the count
  pipeline with emulated 1; push origin (32, 0); draw 144 vertices.
- `fan.vert`: set 0, binding 1, `readonly buffer Fan { vec2 v[]; }` (std430); the push block. As App 103a's
  `cells.vert`, with 32 cells: the three corners of the vertex's sliver as `flat` outputs at locations 0, 1, 2; the
  position the vertex's own corner or, emulated, the corner of the grown triangle; `p / 32 x 2 - 1` in clip space.
- `count.frag`: the push block; the corners; one `float` output at location 0. The cell is the fragment's pixel less
  origin. Emulated, a cell whose square the sliver does not overlap is discarded (App 103a's test, word for word);
  otherwise it writes 1.
- The coverage image then to `SHADER_READ_ONLY_OPTIMAL`.

## The maps and the edges

- The target to `COLOR_ATTACHMENT_OPTIMAL`; one rendering of the whole target, cleared to 0 (the maps' pass then
  writes every pixel).
- `show.vert` (one triangle over the target, as App 103a's) and `show.frag`: the maps from row 128, 256 x 256 each,
  the left at x 0, the right at x 256. Pixel (px, py) with py - 128 from 0 to 255: map px / 256, cell
  `((px mod 256) / 8, (py - 128) / 8)`, its count n read with `texelFetch` from texel (cell's x + 32 x map, cell's y).
  Elsewhere, and where n is 0, the background `(0.050, 0.055, 0.075)`. Otherwise the colour of `min(n, 5)`:
  1 `(0.13, 0.35, 0.72)`, 2 `(0.10, 0.62, 0.58)`, 3 `(0.55, 0.80, 0.30)`, 4 `(0.98, 0.78, 0.25)`, 5 or more
  `(0.98, 0.42, 0.22)`. A pixel of a map whose x or y within the map is a multiple of 8 is mixed 60 % towards the
  grid's `(0.140, 0.150, 0.190)`.
- Then the edges, in the same rendering: the wire pipeline, `fan.vert` and `wire.frag` (`(0.02, 0.03, 0.05, 1)`),
  `PolygonMode::Line`, cull mode none, the target's format, the set's layout and the same push constant range; push
  origin (0, 0), emulated 0; for each map, viewport and scissor 256 x 256 at (256 x map, 128), draw 144 vertices.
- The target to `FinalLayout()`.

The target must be at least 512 x 512 (`InvalidArgument` otherwise).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--conservative auto` or `emulate` | the GPU's own mode when it has the extension, or the emulation always | `auto` |

The checks run with the defaults. On a GPU with the extension, run it both ways and compare.

## The checks (`expected.spec`)

Stage 3, `Shaders/count.frag`: **Emulated, a cell the sliver does not overlap adds nothing**.

Stage 5, the two maps:

- A centre on an edge two slivers share is covered once
- A centre on a slanted shared edge is covered once
- Four slivers touch this cell, and it counts four
- The slivers' edges are drawn as lines
- Inside a sliver, between its edges, the map shows through

Stage 4 catches two mistakes of polygon mode: a device without `fillModeNonSolid` (the pipeline builder refuses the
wire pipeline, Lesson 23) and polygon mode Point (the validation layer: no point size written).

## Running it

```
RunApps.bat 103b
```

Was not run here: the GPU's own mode (lavapipe lacks the extension), Windows, a window. On the AMD Radeon RX 9070 XT the
log should say `the GPU's own`, and the checks should pass as they do here. Its mode also counts a cell a sliver only
touches, at a corner or along a side, which the emulation leaves out: the fan's spokes pass exactly through some cells'
corners, so a few cells of the right map may count one more there than in the course's picture; no check reads such a
cell. The left map's cells on the fan's outer edge (columns 4 and 28, rows 4 and 28, whose centres lie exactly on the
rim) are the GPU's choice: the rule for a sample on an edge says only that two triangles sharing an edge cover it once,
and the rim is shared by none.
