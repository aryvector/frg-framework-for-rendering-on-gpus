# App 86a: a city behind a wall

Lesson 86, hierarchical depth and occlusion. A wall with a gate, and a city of 24 buildings, most of them behind it. The
app draws the wall, builds a pyramid of the wall's depth with a compute shader, tests every building's rectangle against
the pyramid with a second one, draws the buildings the test kept, and draws the ones it culled as red stripes through the
wall, so the picture shows every verdict. Three panels along the bottom show three levels of the pyramid. It also uses
two older lessons: [58](../../lessons/58-reductions.html) (a reduction by a tree in shared memory, a `barrier()` after
every step: here the tree keeps the farthest of four depths, and each of its steps is a level of the pyramid) and
[29](../../lessons/29-mipmaps-and-lod-selection.html) (a chain of levels, each half the one before, and a level read by
its number with `textureLod`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Rampart>(argc, argv)`.
- `Source/Rampart.hpp` and `Source/Rampart.cpp`: the class `Apps::Rampart`, derived from `FRG::Framework::App`: its
  options, its Setup, its frames and its Cleanup.
- `Source/Shaders/scene.vert` and `Source/Shaders/scene.frag`: every box of the scene.
- `Source/Shaders/pyramid.comp`: four levels of the pyramid a dispatch.
- `Source/Shaders/cull.comp`: the test, one invocation a building.
- `Source/Shaders/panel.vert` and `Source/Shaders/panel.frag`: the three panels.

## The scene (given)

- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to `1B2440`, stored as it is.
- The **camera**: the eye at (0, 2.2, 14), looking at (0, 2.2, 0); `Common::Perspective` of 50 degrees (it takes
  radians), aspect 1, near 4, far 48, times `Common::LookAt`. Depth is 0 at the near plane and 1 at the far one.
- Every box is `Common::MakeCube(2.f)`, a cube from -1 to 1, scaled by the box's half sizes and moved to its centre. The
  shaders read the boxes from one storage buffer, 48 bytes a box: `vec4 centre`, `vec4 halfSize`, `vec4 colour` (rgb as
  stored; a is 1 for a building, 0 for an occluder).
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
  wall, beside the gate.
- A box's **colour** on the picture: its colour times `0.55 + 0.45 * max(dot(normal, sun), 0)`, with the sun at
  `(-0.4, 0.8, 0.45)`, the face's normal the cube's. On a building's walls (the faces whose normal's y is below 0.5 in
  size), windows: with `along` the world's z on a face whose normal lies along x, the world's x on the others, the cell
  is `(along / 0.8, y)`; where the cell's fraction is from 0.3 to 0.7 across and from 0.35 to 0.8 up, a window, lit,
  `(1.0, 0.82, 0.42)`, when `fract(sin(dot(floor(cell), vec2(12.9898, 78.233))) * 43758.5453)` is above 0.4, and the
  face's lit colour times 0.45 when it is not.

## The pyramid, the test, and what is drawn

- The **depth buffer**: `D32_SFLOAT`, 512 x 512, cleared to 1, test `LESS`. The first rendering draws the occluders
  alone into it, and into the picture.
- The **pyramid**: one image, `R32_SFLOAT`, 256 x 256, with 8 levels: 256, 128, 64, 32, 16, 8, 4 and 2 texels a side. A
  texel of level 0 holds the farthest (largest) of the 2 x 2 depths under it; a texel of each level above, the farthest
  of the 2 x 2 texels of the level below.
- `Source/Shaders/pyramid.comp`: local size 8 x 8. Set 0, binding 0: `sampler2D source`, read with `texelFetch`; binding
  1: `writeonly image2D levels[4]`, `r32f`. One invocation a texel of the first level it writes: the farthest of the four
  texels of the source under it goes into that level and into a `shared float` array of 64; a tree in shared memory, three
  steps, makes the next three levels (each step: the invocations whose cell is a multiple of 2, then 4, then 8 each way
  keep the farthest of their own depth and the three a stride away, 1, 2, then 4, to the right, below, and both), a
  `barrier()` after the first writes and after every step, outside the `if`. Each image of `levels` is named by a
  constant index, 0 to 3, never by a number worked out as the shader runs. Dispatched twice: 32 x 32 groups read the
  depth buffer and write levels 0 to 3; then 2 x 2 groups read level 3 and write levels 4 to 7.
- The **test**, `Source/Shaders/cull.comp`: local size 16, one invocation a building. The box's eight corners, each
  through the camera's matrix (a `mat4` push constant) and divided by w, give a rectangle in pixels
  (`(ndc.xy * 0.5 + 0.5) * 512`) and the nearest depth. The rectangle in texels of level 0 is its pixels over 2, rounded
  down, kept from 0 to 255. The level is the finest (lowest) at which the last texel shifted right by the level, less the
  first shifted right by it, is at most 1 across and down. The farthest depth is the largest of every texel from the
  first to the last at that level, read with `texelFetch`: up to four. The building is **culled** when its nearest depth
  is greater than that; kept otherwise. The verdict, 1 for kept, goes into a storage buffer of 24 `uint`.
- The second rendering loads what the first left. The culled buildings are drawn with no depth test, as stripes: a pixel
  is `(0.93, 0.18, 0.14)` where `mod(gl_FragCoord.x + gl_FragCoord.y, 8)` is below 3, and not drawn elsewhere. Then the
  kept buildings, with the depth test. The scene's vertex shader reads the verdicts, and puts a building that is not to
  be drawn outside the clip volume.
- The **panels**: three squares of 128 x 128 pixels at (32, 372), (192, 372) and (352, 372), each with a frame 2 pixels
  wide, `(0.95, 0.65, 0.2)`, round it. Panel p shows level `first_level + 2p` of the pyramid, read with `textureLod` at
  the pixel's place in the panel over 128, through a sampler with nearest filtering, nearest mipmap mode and clamp to
  edge: the colour is `mix((0.05, 0.07, 0.15), (1.0, 0.93, 0.75), d * d * d * d)` for a depth d.
- At the end (`Cleanup`), the app reads the verdicts and logs `the pyramid kept K of 24 buildings; culled: ...`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--wall H` | the wall's height, from 3.5 to 12 (`InvalidArgument` outside) | 5 |
| `--first_level N` | the level the first panel shows, 0 to 3 (`InvalidArgument` above); the others show N + 2 and N + 4 | 2 |

The checks run with the defaults. Try `--wall 9`: four of the five towers are hidden now, and still kept (the page says
why); and `--first_level 0`, where the first panel is level 0 itself.

## The checks (`expected.spec`)

Stage 3, the pyramid's shader: **The tree's steps wait for each other**.

Stage 5, the picture, at the default size and options:

- A house behind the wall is culled
- A small shed far behind is culled at a finer level
- A tower that rises above the wall is kept
- A house seen through the gate is kept
- The sentry box in front of the wall is kept
- A hidden hall the pyramid cannot prove hidden is kept
- The palace, wider than half the picture, is kept
- Level 2 keeps the gate's top row
- Level 4 keeps the top of the gate
- The second panel shows level 4
- The third panel shows whole texels of level 6
- Level 6 keeps the gate

Stage 4 is where a layout or a barrier left out shows, when the validation layer sees it: `RunApps` runs the app with
validation and synchronization validation on, and fails this stage on any error the layer reports. Lesson 86's page,
Step 6, lists every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 86a
```

Five stages: your framework builds, the app builds, the shader's check, the run (validation on, no error), the picture's
checks. The capture is `Apps/86a/Output/RunApps/capture.png`; the log beside it has the line of what was kept.
