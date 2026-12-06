# App 86b: a heat map of what is seen

Lesson 86, hierarchical depth and occlusion. App A's city again, the same wall and the same 24 buildings, and the same
question, which buildings does the wall hide, asked of the rasteriser this time. Each building is drawn twice inside
occlusion queries, once tested against the wall's depth and once not: the two counts say how much of it is seen. The
next frame reads them and colours every building, and its tile on a heat map along the bottom, by that share. On the GPU
the first count becomes a predicate: a building of which nothing is seen is skipped, with its tile, and drawn as blue
stripes through the wall instead. It also uses two older lessons:
[81](../../lessons/81-occlusion-and-pipeline-statistics-queries.html) (a pool of occlusion queries, each begun and ended
round one draw, with `PRECISE`; read a frame later, with each query's availability; `IsVisible`) and
[84](../../lessons/84-conditional-rendering.html) (a predicate copied on the GPU from a query, and draws inside a
condition on it, as it is and inverted).

Where App A's pyramid may keep a building that is hidden, a query counts the samples themselves: compare the two apps'
log lines, and their stripes.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Lookout>(argc, argv)`.
- `Source/Lookout.hpp` and `Source/Lookout.cpp`: the class `Apps::Lookout`, derived from `FRG::Framework::App`: its
  options, its Setup and its frames.
- `Source/Shaders/scene.vert` and `Source/Shaders/scene.frag`: every box of the scene.
- `Source/Shaders/tile.vert` and `Source/Shaders/tile.frag`: the heat map's board and tiles.

## The scene (given)

- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to `1B2440`, stored as it is.
- The **camera**: the eye at (0, 2.2, 14), looking at (0, 2.2, 0); `Common::Perspective` of 50 degrees (it takes
  radians), aspect 1, near 4, far 48, times `Common::LookAt`. Depth is 0 at the near plane and 1 at the far one.
- Every box is `Common::MakeCube(2.f)`, a cube from -1 to 1, scaled by the box's half sizes and moved to its centre. The
  shaders read the boxes from one storage buffer, 48 bytes a box: `vec4 centre`, `vec4 halfSize`, `vec4 colour` (rgb as
  stored). The app keeps its own copy of the boxes, because it changes the buildings' colours.
- The **occluders**, boxes 0 to 12, with the wall's height H (`--wall`, 5):

  | Box | Centre | Half sizes | Colour |
  |---|---|---|---|
  | 0, the ground | (0, -0.5, -10) | (40, 0.5, 34) | `2E3B2B` |
  | 1, the wall left of the gate | (-7.05, H / 2, 0) | (5.95, H / 2, 0.5) | `8C8778` |
  | 2, the wall right of the gate | (7.05, H / 2, 0) | (5.95, H / 2, 0.5) | `8C8778` |
  | 3, the lintel over the gate | (0, (3.2 + H) / 2, 0) | (1.1, (H - 3.2) / 2, 0.5) | `8C8778` |
  | 4 to 12, nine merlons, m = 0 to 8 | (-8 + 2m, H + 0.3, 0) | (0.5, 0.3, 0.5) | `8C8778` |

  The gate is 2.2 wide and 3.2 high.
- The **buildings**, boxes 13 to 36: building b is box 13 + b, standing on the ground: its centre is (x, height / 2, z),
  its half sizes (halfX, height / 2, halfZ). Copy the table as it is: the checks depend on it.

```cpp
struct Building final
{
    float    x, z, halfX, halfZ, height;
    uint32_t colour;
};
constexpr std::array<Building, 24> kCity{{
    {-7.0f, -4.f, 1.2f, 1.0f, 2.4f, 0xC9B79Cu},   {-4.0f, -4.f, 1.2f, 1.0f, 3.0f, 0xA4583Fu},
    {-1.4f, -4.f, 1.0f, 1.0f, 2.6f, 0xD8C38Au},   {1.5f, -4.f, 1.0f, 1.0f, 2.2f, 0x7C8F6Au},
    {4.3f, -4.f, 0.8f, 0.8f, 8.0f, 0xE0D6C2u},    {7.0f, -4.f, 1.2f, 1.0f, 2.0f, 0xB98A8Au},
    {-7.5f, -9.f, 1.2f, 1.0f, 3.2f, 0x6F7F95u},   {-4.5f, -9.f, 0.8f, 0.8f, 9.6f, 0xD9C7A7u},
    {-2.4f, -9.f, 1.2f, 1.0f, 3.6f, 0x4FA3A5u},   {1.5f, -9.f, 1.0f, 1.0f, 3.4f, 0xC9B79Cu},
    {4.5f, -9.f, 1.2f, 1.0f, 2.6f, 0xA4583Fu},    {7.5f, -9.f, 1.2f, 1.0f, 3.0f, 0xD8C38Au},
    {-7.5f, -14.f, 0.8f, 0.8f, 11.0f, 0xCFC4B4u}, {-4.5f, -14.f, 1.2f, 1.0f, 3.0f, 0x7C8F6Au},
    {-1.5f, -14.f, 1.0f, 1.0f, 3.6f, 0xB98A8Au},  {1.5f, -14.f, 1.0f, 1.0f, 2.4f, 0x6F7F95u},
    {4.5f, -14.f, 0.6f, 0.6f, 1.4f, 0xC9B79Cu},   {7.5f, -14.f, 0.8f, 0.8f, 9.4f, 0xE0D6C2u},
    {-14.0f, -19.f, 0.6f, 0.6f, 1.6f, 0xA4583Fu},  {-4.5f, -19.f, 1.2f, 1.0f, 3.4f, 0xD8C38Au},
    {-1.5f, -19.f, 0.8f, 0.8f, 12.5f, 0xD9C7A7u}, {1.5f, -19.f, 1.0f, 1.0f, 2.8f, 0xA4583Fu},
    {0.0f, -27.f, 11.0f, 1.5f, 14.0f, 0x8A4B4Bu}, {-1.7f, 3.f, 0.5f, 0.5f, 1.7f, 0x3C6FB0u},
}};
```

  Buildings 0 to 21 stand behind the wall, row by row; 22 is the palace, far behind; 23 is the sentry box, in front of the
  wall, beside the gate. The table's colours are App A's; this app does not use them: a building is `(0.6, 0.6, 0.6)`,
  grey, until a query has answered for it.
- A box's **colour** on the picture: its colour times `0.55 + 0.45 * max(dot(normal, sun), 0)`, with the sun at
  `(-0.4, 0.8, 0.45)`, the face's normal the cube's. No windows here.
- The scene's pipelines leave out the back faces: front face counter-clockwise, cull mode back
  (`Common/Shapes.hpp`: a mesh's triangles are counter-clockwise seen from outside, on the target too). Then a query
  counts each pixel of a building once.

## The queries, the heat, and the conditions

- The **depth buffer**: `D32_SFLOAT`, 512 x 512, cleared to 1.
- The **queries**: one pool of 48 occlusion queries, reset at the start of every frame, outside the rendering. After the
  occluders are drawn (depth test `LESS`, depth written), each building b is drawn twice, each draw alone inside a query
  begun with `PRECISE`: query `2b` round the building drawn with the depth test and nothing written (no depth, no
  colour: a colour write mask of 0), which counts its samples the occluders leave seen; query `2b + 1` round the same
  draw with no depth test, which counts all its samples. The device must be made with `occlusionQueryPrecise`.
- The **heat**: frame k, from 1, before it records anything, reads the pool (`QueryPool::Read`: frame k - 1 recorded the
  queries, and the framework has waited for its fence). For each building: with no answer for it, grey,
  `(0.6, 0.6, 0.6)`; when `IsVisible` of its count seen and `--threshold` says no, cold, `(0.16, 0.30, 0.48)`;
  otherwise `Heat(seen / all)`: from `(0.38, 0.12, 0.50)` at 0 to `(0.95, 0.45, 0.15)` at 0.5, from there to
  `(1.00, 0.95, 0.60)` at 1, mixed as stored numbers. The colours are written into the boxes' buffer. It logs
  `frame K: the queries saw S of 24 buildings; hidden: ...` and every building's two counts, seen/all.
- The **predicates**: one buffer of 24 values of 32 bits, usage conditional rendering and transfer destination, checked
  with `ValidatePredicate`. After the first rendering has ended, each building's count seen (query `2b`) is copied on the
  GPU into predicate b with `RecordPredicateFromOcclusion`. The device must be made with `VK_EXT_conditional_rendering`
  and its `conditionalRendering` feature.
- The second rendering loads what the first left. For each building, inside a condition on its predicate **inverted**:
  the building with no depth test, as stripes (a pixel is `(0.30, 0.70, 0.95)` where
  `mod(gl_FragCoord.x + gl_FragCoord.y, 8)` is below 3, and not drawn elsewhere). Then, for each building, inside a
  condition on its predicate: the building, with the depth test and its write.
- The **heat map**: a board from (60, 368) to (452, 504), `(0.07, 0.08, 0.12)`, drawn always; then building b's tile, 56
  x 24 pixels at `(68 + 64 * (b % 6), 376 + 32 * (b / 6))`, in the building's colour as stored, its draw inside a
  condition on predicate b. A hidden building's tile is not drawn: the board shows.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--wall H` | the wall's height, from 3.5 to 12 (`InvalidArgument` outside) | 5 |
| `--threshold N` | a building with fewer than N samples seen counts as hidden, and is coloured cold | 1 |

The checks run with the defaults, and with `--frames 2` (the spec's `args` line): frame 1 shows what frame 0's queries
counted. Try `--frames 1` (every building grey: no answer yet), `--wall 9` with App A's `--wall 9` (four of the five
towers: hidden here, kept there), and `--threshold 1000`.

## The checks (`expected.spec`)

Stage 5, the picture of frame 1, at the default size and options:

- A building in front of the wall is seen whole
- A tower's tile shows the share above the wall
- A tower barely above the wall is seen, faintly
- The palace is counted against the wall alone
- The tower itself is drawn in its heat
- A hidden building's tile is not drawn
- A hidden building is drawn as stripes
- A building that is seen has no stripes
- A hall the pyramid kept is hidden, to a query

There is no stage 3 check: no shader of this app has a method to look for. Stage 4 is where a rule of the queries or of
conditional rendering shows, when the validation layer sees it: `RunApps` runs the app with validation and
synchronization validation on, and fails this stage on any error the layer reports. Lesson 86's page, Step 6, lists
every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 86b
```

The capture is `Apps/86b/Output/RunApps/capture.png`; the log beside it has the counts.
