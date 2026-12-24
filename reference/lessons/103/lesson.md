lesson: 103
title: Conservative rasterisation
emoji: 🔲
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 102, about ten minutes. A colleague's CPU copy of the rate decision gives horizontal stripes 4 by
4. Before you open a hint, say how much a pixel of a horizontal stripe differs from the pixel to its right.

@fixit 102a

# Before you start

@outcome
Coverage that counts a pixel when a triangle overlaps any part of its square, not only its centre. Voxelising a mesh
(finding the cells of a 3D grid, its *voxels*, that it passes through), binning lights to tiles and occlusion tests
need it. Measured first, on the course's GPU: three triangles over a 32 by 32 grid, covered by the separating [[axis]]
test, by the GPU's own rasterizer and by two shortcuts. Each is checked against another method. Then two apps on your
framework. App A lays three thin wires on a grid of cells and counts, with atomic adds, every cell each wire touches.
App B draws a fan of slivers twice, side by side: the ordinary rasterizer's coverage, every cell once, and the
conservative one, every sliver that touches a cell. Each app uses the GPU's own conservative mode when the GPU offers
it, and an emulation of it when not, and says which.

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pixel's square, not its centre {background}

**What it is for.** With one sample a pixel, the rasterizer covers a pixel when the triangle covers the sample at its
centre ([Lesson 25](lesson:25#step-1), Step 1). That is right
for a picture, where a pixel half covered should be drawn half the time. It is wrong where a pixel stands for a region
of space: a tile a light may reach, a voxel a mesh may pass through. There a triangle that touches any part of the
square must count, or the light has holes and the voxels have gaps. Counting every pixel a triangle overlaps is
called *conservative* rasterization.

**How to tell.** A triangle and a square are both convex: no dent anywhere. Two convex shapes are apart exactly when
some line, an *[[axis]]*, separates them: their shadows on that line do not overlap. This is the
*separating [[axis]] test*. For a triangle and a square, five [[axes]] are enough to try. The square's two, x and y,
together are the triangle's bounding box against the square. The other three are the *normals* of the triangle's three
edges, each a direction at a right angle to its edge (Step 8 works them out). For an edge, the square is wholly
outside when even its corner furthest along the edge's *inward* normal, the one pointing into the triangle, is
outside. The normal's signs say which corner that is. When no [[axis]] separates them, they overlap.

@figure sat

**Where it sits.** The rasterizer can do this itself, with the extension `VK_EXT_conservative_rasterization`. In its
*overestimation* mode, in the words of the extension's appendix (Vulkan specification 1.4.357), "if any part of the
primitive, including its edges, covers any part of the rectangular pixel area, including its sides, then a fragment is
generated with all coverage samples turned on". The course's GPU does not offer the extension. Your GPU, the AMD
Radeon RX 9070 XT, does: Step 4 says what that changes.

## Step 2 · Measured: the test, against another method {background}

Three triangles over a grid of 32 by 32 pixels: a needle at most 0.6 of a pixel high, an ordinary triangle, and a
spike. The needle's corners go round the other way from the other two's (Step 8 says why that matters). Their 18
numbers are `renders/triangles.txt`, packed as floats into `renders/triangles.bin`. A program in plain Vulkan, built
with cl (MSVC 19.51), ran on the course's GPU, lavapipe (llvmpipe, a software GPU), with validation layer 1.4.357. It is
not in your copy, because it holds Step 8's test. It covers each triangle alone and the three together three ways:

- each triangle clipped to each square on the CPU in double precision, a square covered when something with an area is
  left (the method the test is checked against)
- the separating [[axis]] test in a compute shader
- the GPU's rasterizer drawing the triangles.

The program's own messenger collects what the layer reports and lets every call go on; "the layer: nothing" under a
method means the layer reported nothing while that method ran. Everything it printed is
`renders/make.out`:

@terminal renders/make.out 1-12

@figure pictures

The separating [[axis]] test and the clipping agree on every pixel: 163, none extra, none missed. The rasterizer covered
83: 7 of the needle's 38 pixels, and none of the spike's 29, a spike that never holds a pixel's centre. All 80 it did
not cover are pixels the triangles overlap.

## Step 3 · Measured: two shortcuts {background}

Two shorter tests, each tempting. First the test with the square's own [[axes]] left out (no box); then each pixel's
centre taken within half a pixel of every edge, instead of a corner tested for each:

@terminal renders/make.out 13-23

@figure mistakes

With the edges alone, 19 pixels too many, every one outside the triangles and past one of their corners. Some are far
past: the farthest, (10, 6), is 9.22 pixels from the spike whose edges took it. Past a sharp corner, each edge's line
is passed by a different corner of the square. So each line has some corner of the square on its inner side, and
still no point of the square is in the triangle. The box rules those squares out.

With the centre within half a pixel, 14 missed along slanted edges: a square's corner is up to 0.707 of a pixel from
its centre along a diagonal. So a triangle can cut the corner while its edges stay more than half a pixel from the
centre.

@terminal renders/make.out 24-27

The centre tested in the shader, as an edge test against the square's middle, covered 83 pixels, 0 differing from
the rasterizer's. On these three triangles, the rasterizer covered exactly the pixels the centre test did.

@details Deeper: two of the 19 depend on rounding
The same edges-only test on the CPU in double takes 19 pixels with the floats of `triangles.bin` and 17 with the
coordinates rounded back to tenths (the two lines under case 4 of `renders/make.out`). A float cannot hold most tenths
exactly: 18.2 is 18.200000762939453 as a float. Two squares sit so close to an edge's line that the difference [[moves]]
them across it.
@end

## Step 4 · Two paths, and two apps {background}

The extension is there on some GPUs and not on others. The report of your GPU you sent (its gpuinfo file; no run here
used that GPU) lists `VK_EXT_conservative_rasterization`, revision 1, with `primitiveOverestimationSize` 0.0. The GPU
grows each triangle at its edges by that many pixels beyond the rule, here none. The course's GPU, lavapipe, does not
list the extension. So both apps of this lesson ask for the extension as optional, and take one of two paths:

@figure paths

- **The GPU's own mode.** The pipeline that counts is an ordinary one, with one more structure,
  `VkPipelineRasterizationConservativeStateCreateInfoEXT`, on its rasterization state's chain, mode
  `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`. The triangles are drawn as they are, and the rasterizer makes
  a fragment for every pixel each one touches.
- **The emulation.** The rasterizer only makes fragments where it covers a centre. So each triangle is drawn as a bigger
  one: a right triangle whose two short sides are twice the box's, the box grown first by a pixel on every side. Its
  fragments reach every pixel the real triangle could touch. The fragment shader then runs Step 1's test against the
  real triangle, whose corners it is handed, and throws away every pixel the triangle does not overlap:

@figure grown

The two paths agree on every pixel a triangle overlaps by an area, and on every pixel it stays clear of. They differ in
two places. A pixel the triangle only touches, at a corner or along a side, is covered by the GPU's mode, "including its
edges"; the emulation runs Step 1's test, for which a touch is no overlap. And a GPU may grow each triangle by its
`primitiveOverestimationSize`. So every check of conservative coverage reads a cell that each triangle either overlaps
by more than 0.1 of a cell or misses by more than 0.1, and the same checks judge both paths. Only the emulation runs on
the course's GPU; each step says what your GPU's path does instead. [Lesson 104](lesson:104) models the specification's
mode on the CPU, touches included.

**App A, a thin-wire voxeliser.** Three wires, red, green and blue, each a ribbon 0.3 of a cell wide, lie across a grid
of 64 by 64 cells. Each is a triangle strip ([Lesson 22](lesson:22)); the green one's triangles go round the other way.
The cells are the pixels of a 64 by 64 rendering, so the rasterizer decides which cells a triangle reaches. Every
fragment adds 1 to its cell's count with an atomic add into a storage image ([Lesson 57](lesson:57)), one byte of the
count a wire, so crossing wires never mix. The grid is shown 8 by 8 pixels a cell, each wire's colour where it touched,
brighter the more of its triangles touched; the wires themselves are drawn over it.

**App B, a coverage map of slivers.** A fan of 48 slivers around a hub, on a grid of 32 by 32 cells, counted twice into
one image, each fragment adding 1 by blending. On the left, the ordinary rasterizer: the slivers share their edges,
and the rule for a sample on a shared edge ([Lesson 25](lesson:25)) gives every cell inside the fan exactly one count.
On the right, conservative: every sliver that touches a cell counts, up to all 48 at the hub. Both maps are shown in
colours by count, and the slivers' edges are drawn over them in polygon mode LINE ([Lesson 23](lesson:23)).

@details Deeper: the rest of your GPU's report
`maxExtraPrimitiveOverestimationSize` 0.0: a pipeline may ask for no growth of its own.
`primitiveUnderestimation` true: the GPU also has the opposite mode, a fragment only where the triangle covers the
whole pixel. `conservativePointAndLineRasterization` false: triangles only, so a line or point pipeline must leave the
mode off (Step 16). All three from the same report.
@end

## Step 5 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and
validation layer 1.4.357 on the course's GPU, on the emulated path. Each mistake is a patch in `renders/variants/`;
what each run printed is in `renders/appvariants.out`. The framework's messenger logs what the layer reports and lets
the call go on, so a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks lacks an instruction the spec looks for.
- **Stage 4** stops: the layer reported something, the frames were drawn anyway, and the run fails at its end on the
  count of errors; or the app refused to run.
- **Stage 5** fails some of the checks of the picture (App A has 7, App B 5), and names them.

Four mistakes pass every check (a07, a08, a11, a15); the step where each is written says why. The build steps'
By-hand answers name each run; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (103), or an older one the apps use.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 103 | the cells drawn by the ordinary rasterizer: nothing emulated | stage 5, 1 of 7 | six: every one that reads a lit cell |
| a02 | 103 | emulated, each triangle drawn as it is, not grown | stage 5, 1 of 7 | the same six |
| a03 | 103 | the test stops at the box | stage 5, 6 of 7 | the empty cell inside a box |
| a04 | 103 | the test without the box | stage 5, 4 of 7 | the cell crossed off its centre, the green wire, the shared cell: counts too high |
| a05 | 103 | the sign of the area left out | stage 5, 5 of 7 | the green wire, the shared cell |
| a06 | 103 | the square's corner nearest the outside tested | stage 5, 1 of 7 | the same six as a01 |
| a07 | 103 | a touch counted: `<` in the edge test | passes, 7 of 7 | none |
| a08 | 103 | the GPU's mode chained without asking whether the device has it | passes, 7 of 7 | none |
| a09 | 22 | the strip expanded as a list | stage 5, 2 of 7 | five, among them every triangle of the strip |
| a10 | 22 | the wires' pipeline with a list topology | stage 5, 6 of 7 | the wire drawn whole |
| a11 | 22 | the strip's every second triangle not turned round | passes, 7 of 7 | none |
| a12 | 57 | every wire's add into the same byte | stage 5, 4 of 7 | the green wire, the shared cell, the count from 0 |
| a13 | 57 | the add as a load, an add and a store | stage 3 | "Each touch is counted with an atomic add" |
| a14 | 57 | the cells not cleared each frame | stage 5, 1 of 7 | the same six as a01: every count doubled |
| a15 | 57 | no barrier between the adds and the pass that reads them | passes, 7 of 7 | none |
| a16 | 57 | `fragmentStoresAndAtomics` not asked of the device | stage 4 | a validation error at the cells pipeline |
| a17 | 103 | the cells pipeline's attachment of the target's format, the rendering's view null | stage 4 | a validation error at every draw of the cells pass |
| a18 | 103 | the cells pipeline with the builder's default cull mode, back faces culled | stage 5, 1 of 7 | the same six as a01: no cell is counted |
| a19 | 103 | the wires' pipeline with the builder's default cull mode | stage 5, 6 of 7 | the wire drawn whole: the red wire's line is gone |
| b01 | 103 | the right map drawn by the ordinary rasterizer | stage 5, 4 of 5 | the cell four slivers touch |
| b02 | 103 | emulated, each sliver drawn as it is, not grown | stage 5, 4 of 5 | the same |
| b03 | 103 | the test stops at the box | stage 5, 4 of 5 | the same: more than four |
| b04 | 103 | a cell the sliver misses left with `return`, not `discard` | stage 3 | "Emulated, a cell the sliver does not overlap adds nothing" |
| b05 | 103 | the counts written, not added: no additive blending | stage 5, 4 of 5 | the cell four slivers touch |
| b06 | 25 | each sliver widened by 1 % at its rim | stage 5, 3 of 5 | both centres on a shared edge: counted twice |
| b07 | 25 | each sliver narrowed by 1 % at its rim | stage 5, 3 of 5 | both centres on a shared edge: not counted |
| b08 | 23 | the edges' pipeline in polygon mode Fill | stage 5, 1 of 5 | four: every one that reads a map |
| b09 | 23 | the edges' pipeline in polygon mode Point | {os|stage 4|stage 5, 4 of 5} | {os|a validation error at the edges' pipeline|the edges drawn as lines} |
| b10 | 23 | `fillModeNonSolid` not asked of the device | stage 4 | `Build` refuses the edges' pipeline |
| b11 | 23 | the edges' pipeline bound, its draws left out | stage 5, 4 of 5 | the edges drawn as lines |
| b12 | 103 | `count.frag`'s cell not taken less the origin | stage 5, 4 of 5 | the cell four slivers touch: the right map empty |
| b13 | 103 | the right map's viewport at (0, 0), its origin still (32, 0) | stage 5, 4 of 5 | the same: the right map empty |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. `renders/greencells.out` and `renders/wirepixels.out` count what some of these runs drew, from their captures.
@end

# Part 2 · Where the code goes

## Step 6 · Two apps, and where their code goes {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/103a/Source/` (new) | `main.cpp`, `Voxeliser.hpp`, `Voxeliser.cpp`; in `Shaders/`, `cells.vert`, `cells.frag`, `show.vert`, `show.frag`, `wire.vert`, `wire.frag` | 7 to 12 |
| `Apps/103b/Source/` (new) | `main.cpp`, `Slivers.hpp`, `Slivers.cpp`; in `Shaders/`, `fan.vert`, `count.frag`, `show.vert`, `show.frag`, `wire.frag` | 13 to 17 |

Given: each app's `README.md` (the whole assignment) and `expected.spec` (the checks). The README says what the app
draws, its numbers, its option and its checks. It also holds a block of code to copy, the wires for App A and the fan
for App B. The checks depend on that code to the last float, and this lesson is not about it. Each app is a class of
yours in `namespace Apps`, derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11
to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the
one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 22](lesson:22) (a triangle strip, its triangles made from its points with `PrimitiveCount` and
  `PrimitiveVertices`, and drawn with a strip topology). It also uses [Lesson 57](lesson:57) (an atomic add: many
  fragments add to one cell at the same moment, here in a storage image).
- App B uses [Lesson 25](lesson:25) (a sample on an edge two triangles share is covered by exactly one of them) and
  [Lesson 23](lesson:23) (polygon mode LINE, and the `fillModeNonSolid` feature it needs).

`RunApps.bat 103` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 103a` runs only App A. Run `RunApps.bat 103a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and which path {think sim=7}

App A's first form runs: it makes a device, decides which path it takes and says so in its log, and each frame clears
the target to the grid's background. The background and the path, by numbers:

```
VkClearColorValue background{{0.055f, 0.063f, 0.090f, 1.f}};   // the grid's background
long red = std::lround(background.float32[0] * 255.f);         // 14: the target keeps a byte; green 16, blue 23
bool offered = false;                                          // IsExtensionEnabled's answer on the course's GPU
Voxeliser::Mode mode = Voxeliser::Mode::Auto;                  // no --conservative given: auto
bool gpuConservative = offered && mode == Voxeliser::Mode::Auto;   // false: the emulation
```

**The contract.** `Setup` runs one named step, `"device"`: a device that can draw and whose fragment shaders may write
storage images, the extension asked for but not required, and one log line saying which path runs. Each frame clears
the whole target to (0.055, 0.063, 0.090), leaves it in `FinalLayout()`, and submits once.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails,
returning its error. An option of the app's own is declared in the constructor. `AddChoiceOption` (`Framework/App.hpp`;
[Lesson 37](lesson:37#step-17), Step 17 parses it) takes:

- the name `"conservative"` and a line for `--help`
- the table of words `auto` and `emulate` with their `Mode`
- the member it writes before `Setup`, and the default `"auto"`.

`emulate` lets you run the emulation on a GPU that has the mode, and compare.

A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) says what the device needs:

- `GraphicsOperations()`, a queue that can draw
- `Require` of `&VkPhysicalDeviceFeatures::fragmentStoresAndAtomics`, a feature it must have (Step 8's fragment shader
  adds into a storage image)
- `OptionalExtension`, an extension it takes when the GPU offers it.

`CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) chooses a GPU with everything the set requires and makes the
device. After it, the app's `Features()` (`Framework/App.hpp`) is the set as `CreateDevice` applied it, and its
`IsExtensionEnabled` ([Lesson 10](lesson:10#step-37), Step 37) answers whether the device has the extension.

With the GPU's mode, the log line also gives `primitiveOverestimationSize`, which the checks assume is at most 0.1
(Step 4). It comes from `vkGetPhysicalDeviceProperties2`, given a `VkPhysicalDeviceProperties2` whose `pNext` points at
a `VkPhysicalDeviceConservativeRasterizationPropertiesEXT`. Each structure's `sType` must be set, or the driver does not
know what to fill. The README gives the three log lines word for word: the GPU's own mode, or the emulation with its
reason (`--conservative emulate`, or the extension not offered).

`TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] an image between layouts. The target starts
every frame in `UNDEFINED`, `vkCmdClearColorImage` needs `TRANSFER_DST_OPTIMAL`, and the framework captures the target
from `FinalLayout()`. Step 11 draws the grid in the clear's place.

@byhand
Q: The device made without requiring `fragmentStoresAndAtomics`. Where does `RunApps` stop, once Step 10 builds the cells pipeline?
A: Stage 4 (run a16). The validation layer (1.4.357) reports the pipeline: "vkCreateGraphicsPipelines(): pCreateInfos[0].pStages[1] shader [VK_SHADER_STAGE_FRAGMENT_BIT] uses descriptor [Set 0, Binding 0, variable "cells"] (type VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) which is not marked with NonWritable, but fragmentStoresAndAtomics was not enabled." The framework's messenger lets the call go on, so the frames are drawn, and the run fails at its end with "The validation layer reported 1 error(s)".
Q: The extension asked for with `RequireExtension` instead?
A: The course's GPU does not offer it, so no GPU has everything the set requires and no device is made. Checked only by reading: no run here required it.
Q: A GPU that offers the extension, run with `--conservative emulate`. Which path, and why the option at all?
A: The emulation: `gpuConservative` is `offered && mode == Mode::Auto`, false. The option lets you compare the two paths on the same GPU.

**Also required.** The class `Apps::Voxeliser`, final, derived from `FRG::Framework::App`, in `Source/Voxeliser.hpp`
and `Source/Voxeliser.cpp`, with a public `enum class Mode` of `Auto` and `Emulate`; `main.cpp` only returns what
`FRG::Framework::Run<Apps::Voxeliser>` gives (the README's names). One `Submit` a frame (`Framework/App.hpp` refuses a
second). The log line is in `Apps/103a/Output/RunApps/Voxeliser.log` after `RunApps`; no check reads it. All checked
only by reading: no run here changed them.

**Write** `main.cpp`, `Voxeliser.hpp` and `Voxeliser.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
`Require` and `OptionalExtension` return the set itself. How can the three calls be written as one statement?

@nudge
The properties structure is filled by the driver. What must you set in it, and in `VkPhysicalDeviceProperties2`, before
the call?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes: no check is read until then.

## Step 8 · The overlap test, in the cells' shaders {think sim=8}

Two new shaders, `Shaders/cells.vert` and `Shaders/cells.frag`: the cells pass, which Step 10 draws with. Each vertex
belongs to one triangle of a wire; each fragment is one cell, and adds 1 to its count when the triangle overlaps it.

**The maths, whole.** The triangles are in a storage buffer, three corners each, in cells (Step 9 fills it). The vertex
with index `gl_VertexIndex` belongs to the triangle whose first vertex is `gl_VertexIndex / 3 * 3`; it reads all three
corners and hands them to the fragment shader as `flat` outputs. *Flat* means no blending across the triangle: the
fragment gets one vertex's value, and since all three vertices write the same corners, it gets the triangle.

Where the vertex goes. With the GPU's own mode, at its own corner: the rasterizer does the rest. Emulated, at a corner
of Step 4's grown triangle. Take the box of the three corners, grown by a cell on every side: lo is the smallest x and
y less 1, size is the largest plus 1, less lo. Corner 0 is lo; corner 1 is lo plus twice size across; corner 2 is lo
plus twice size down. That triangle holds the whole grown box, so every cell the real triangle touches has its centre
inside it and gets a fragment. A point in cells becomes clip space as the point over 64, times 2, less 1: the 64 cells
span the viewport from -1 to 1.

The test, for the cell's square from lo = the cell to hi = the cell plus 1, is Step 1's, in this order:

1. **The box.** Apart when the triangle's largest x is at most lo.x, or its smallest x is at least hi.x; the same in y.
2. **The winding.** An edge going (dx, dy) has the normal (-dy, dx). It points inside a triangle whose corners go round
   one way, and outside one going round the other. The *cross product* of two 2D vectors, a.x b.y - a.y b.x, of `b - a`
   and `c - a` is the triangle's area, doubled, with a sign that says which way round it goes. Each normal times the
   sign of that area points inside, whichever way the triangle is wound. The green wire is wound the other way on
   purpose.
3. **Each edge.** From corner to next corner: its inward normal; the square's corner q furthest along it, hi.x where
   the normal's x is above 0 and lo.x otherwise, the same in y. Apart when the dot product of q less the edge's start
   with the normal is at most 0: if even that corner is not inside the edge, nothing of the square is.
4. **Overlap** when nothing above said apart. On the line counts as outside, as Step 2's clipping did: a touch is not an
   overlap.

Then the fragment adds. A cell missed is dropped with `discard`. `imageAtomicAdd`, the image form of
[Lesson 57](lesson:57#step-8)'s `atomicAdd` (Step 8), reads the cell's 32 bits, adds and writes them back as one step,
so two fragments adding to one cell at once both count. What it adds is 1 shifted left by 8 times the wire: the wire's
own byte.

The same arithmetic in C++, on Step 2's ordinary triangle (`Cross` is the cross product above, *Sign* is GLSL's
`sign()`, -1, 0 or 1, and `Overlaps(a, b, c, lo, hi)` is the test you are about to write):

```
glm::vec2 a{4.f, 12.f}, b{14.f, 12.5f}, c{6.5f, 27.f};       // Step 2's ordinary triangle, in cells
float s = Sign(Cross(b - a, c - a));                          // 1: the cross product is 148.75
glm::vec2 lo = glm::min(glm::min(a, b), c) - 1.f;             // (3, 11): the box's low corner, a cell further out
glm::vec2 size = glm::max(glm::max(a, b), c) + 1.f - lo;      // (12, 17): the grown box's size
glm::vec2 corner1 = lo + glm::vec2{2.f * size.x, 0.f};        // (27, 11): the grown triangle's corner 1
glm::vec2 corner2 = lo + glm::vec2{0.f, 2.f * size.y};        // (3, 45): its corner 2
glm::vec2 inward = s * glm::vec2{-(b.y - a.y), b.x - a.x};    // (-0.5, 10): edge a to b's normal, into the triangle
glm::vec2 q{8.f, 15.f};                                       // cell (8, 14)'s corner furthest along it
float d = glm::dot(q - a, inward);                            // 28: above 0, inside this edge
bool in = Overlaps(a, b, c, {8.f, 14.f}, {9.f, 15.f});        // true: no axis separates them
bool touch = Overlaps(a, b, c, {4.f, 18.f}, {5.f, 19.f});     // false: only its corner (5, 18) is on edge c to a
uint32_t add = 1u << (8u * 1u);                               // 256: the green wire's 1, in bits 8 to 15
```

Over the whole 32 by 32 grid, this test covers 96 cells of the triangle, as Step 2's clipping did.

@question 59 0
**The needle's grown triangle.** The needle's corners are (2, 3), (29, 5.6) and (29, 5). What is the x of its grown
triangle's corner 1?
@hint
lo.x is the smallest x less 1; size.x is the largest x plus 1, less lo.x; corner 1 is lo plus twice size across.
@worked
lo.x = 2 - 1 = 1; size.x = 29 + 1 - 1 = 29; corner 1's x = 1 + 2 × 29 = 59.
@end

@question -1 0
**The needle's winding.** What is the sign of the needle's area, `Sign(Cross(b - a, c - a))`?
@hint
b - a = (27, 2.6), c - a = (27, 2).
@worked
27 × 2 - 2.6 × 27 = 54 - 70.2 = -16.2: the sign is -1. Its corners go round the other way from the ordinary
triangle's, and without the sign every normal would point out of it.
@end

@question 3.25 0.001
**One edge, one cell.** For the ordinary triangle, the edge from b (14, 12.5) to c (6.5, 27) and cell (13, 14): what is
the dot product of q less b with the inward normal?
@hint
The normal is 1 × (-(27 - 12.5), 6.5 - 14) = (-14.5, -7.5). Both components are negative, so q takes lo in both.
@worked
q = (13, 14); q - b = (-1, 1.5); (-1) × (-14.5) + 1.5 × (-7.5) = 14.5 - 11.25 = 3.25. Above 0: this edge does not
separate them, and the cell overlaps the triangle.
@end

@question 65536 0
**The blue wire's add.** The blue wire is wire 2. What number does each of its fragments add?
@hint
1 shifted left by 8 times the wire.
@worked
1 << 16 = 65536: bits 16 to 23, the third byte.
@end

**Write** `cells.vert` and `cells.frag` as the README declares them:

- version 450
- set 0, binding 1, the `readonly` `std430` block `Triangles` of `vec2 v[]`
- set 0, binding 0, `cells`, an `r32ui` `uimage2D`
- the push block `Cells` of `uint emulated` and `uint wire`
- the three `flat` `vec2` corners at locations 0, 1 and 2 in both.

In `cells.frag`, a function `Overlaps(a, b, c, lo, hi)`. Its edge cases:

- a touch is no overlap (`<=` wherever an equal must say apart)
- the box first, then the edges
- the normals times the sign
- the furthest corner
- only when `emulated` is not 0, the grown triangle and the test.

The fragment's cell is `ivec2(gl_FragCoord.xy)`.

@byhand
Q: The cell (4, 18) only touches the triangle. What does your test say, and what would `<` instead of `<=` in the edge test change on the course's checks?
A: No overlap: the dot product for edge c to a is exactly 0 at the corner (5, 18). With `<` the touch counts; every check still passes (run a07, 7 of 7), because no check reads a cell a triangle only touches (Step 4). Checked only by reading.
Q: The box left out. Which checks fail?
A: Squares past a sharp corner are taken, as in Step 3: three checks fail on cells too bright (the cell crossed off its centre, the green wire, the shared cell), 4 of 7 (run a04).
Q: The test stopped at the box?
A: Cell (49, 9) is lit, inside the box of a blue triangle yet its square 2.11 cells from that triangle. "A cell inside a triangle's box that no wire touches stays empty" fails, 6 of 7 (run a03).
Q: The sign of the area left out?
A: The green wire's normals all point out of its triangles, so a square passes only where it reaches past all three edges of a triangle at once. Of the 140 cells green alone in the [[reference]] picture, 51 are left (`renders/greencells.out`), and cell (29, 22) is dark. "The green wire, wound the other way round, is counted too" and the shared cell fail, 5 of 7 (run a05).
Q: The square's corner nearest the outside tested, not the furthest along the normal?
A: Only cells wholly inside a triangle pass, and a wire 0.3 of a cell wide holds none: the six checks of lit cells fail, 1 of 7 (run a06).
Q: Emulated, the triangle drawn as it is, not grown?
A: The rasterizer makes fragments only where a centre is covered, and a thin wire covers few: the six checks of lit cells fail, 1 of 7 (run a02).
Q: Every wire adding 1, into byte 0?
A: The green wire and the shared cell come out red, and one blue triangle shows as red: 4 of 7 (run a12). Written as `imageLoad`, an add and `imageStore`, stage 3 stops: the spec looks for `OpAtomicIAdd` (run a13).

@nudge
`min()` and `max()` of two `vec2` work on each component. How do you get the smallest x of three corners in one line?

@nudge
A `const vec2 p[3]` lets one loop walk the edges. Which corner is the next one after corner k?

@nudge
Your vertex shader knows which corner of its triangle it is. How, from `gl_VertexIndex` and the first vertex's index?

@mine

@seen Every stage runs now: stage 3 finds the atomic add, and the app runs. Nothing draws with the shaders yet, so the picture is still the background, and only the check of an empty cell passes, for now only because nothing is drawn: it tests the box from Step 11 on, when the grid shows the counts.

## Step 9 · The wires: a strip, its triangles {think sim=9}

The wires, as the README gives them, and two buffers made from them: every wire's points in a vertex buffer, and every
wire's triangles, three corners each, in a storage buffer. A strip of n points makes n - 2 triangles, each sharing two
points with the one before ([Lesson 22](lesson:22#step-2), Step 2). Every second one is turned round so that all go
round one way ([Lesson 22](lesson:22#step-3), Step 3). Your `PrimitiveCount` ([Lesson 22](lesson:22#step-8), Step 8)
gives the count, and `PrimitiveVertices` ([Lesson 22](lesson:22#step-9), Step 9) the points of triangle t, in the
order the GPU's input assembly takes them:

```
auto strips = Voxeliser::MakeWires();                      // red 58 points, green 74, blue 38: two a centre point
uint32_t n = static_cast<uint32_t>(strips[0].size());     // 58
uint32_t triangles = Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n);   // 56: n - 2
auto t0 = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, 0u);       // 0, 1, 2
auto t1 = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, 1u);       // 1, 3, 2: turned round
```

@figure strip

**The contract.** A second step of `Setup`, `"wires"`:

- the points of the three strips, one wire after another, in a vertex buffer
- the corners of every triangle, as `PrimitiveVertices` orders them, in a storage buffer
- for each wire its first point, its point count, its first triangle and its triangle count.

It logs "the wires: 170 points, 164
triangles"; a buffer that cannot be made comes back as its error.

Two buffers, because two readers. The cells pass reads whole triangles by index (Step 8's vertex shader); the wires
drawn over the grid (Step 12) are drawn as strips, from the points themselves. `HostBuffer`
([Lesson 15](lesson:15#step-19), Step 19) makes a buffer from a span and fills it: the points with
`VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, the corners with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`. One small struct a wire,
`WireRange`, keeps where each wire is, for the draws.

@byhand
Q: Where does the green wire start, in points and in triangles? And the blue one?
A: Green: point 58, triangle 56 (after red's 58 points and 56 triangles). Blue: point 132, triangle 128.
Q: The strip read as a list, three points a triangle?
A: 58 points make only 19 triangles, the wires broken: five checks fail, among them "Every triangle of the strip is counted", 2 of 7 (run a09).
Q: The triangles taken as points t, t + 1 and t + 2, every second one not turned round?
A: Every check passes (run a11): Step 8's test multiplies by the sign of the area, so it takes either winding. No check here depends on the winding: checked only by reading.

**Also required.** `MakeWire` and `MakeWires` copied from the README, public and static: every check reads a cell
chosen for these floats. `points_` and `triangles_`, each an `std::optional` of `FRG::Resources::Buffer`. Checked only
by reading: no run here changed them.

**Write** `MakeWireBuffers`, and the step `"wires"`.

@details Need a reminder? std::span
`std::span<const T>` is a [[view]] of elements that sit one after another, as a vector's do: a pointer and a count,
with no copy. `std::span<const glm::vec2>(points)` hands a vector to a function that takes a span.
@end

@nudge
The first triangle of a wire in the storage buffer: how many corners came before it, and how many corners make a
triangle?

@nudge
`PrimitiveVertices` returns indices into the strip, not points. What do you push onto the corners?

@mine

@seen Still the background. The app's own log, `Apps/103a/Output/RunApps/Voxeliser.log`, has the line "the wires: 170 points, 164 triangles" (the finished app's run: `renders/Voxeliser.log`).

## Step 10 · The cells pass {think sim=10}

The cells image, its set, the cells pipeline, and each frame's cells pass: every wire's triangles drawn into a rendering
of 64 by 64 pixels, one a cell, with no image. The shader's atomic adds are its whole output. A count, and a
wire's draw, by numbers:

```
uint32_t count = 0u;                         // a cell, cleared
count += 1u << (8u * 0u);                    // 0x00000001: one red triangle
count += 1u << (8u * 0u);                    // 0x00000002: a second
count += 1u << (8u * 1u);                    // 0x00000102: one green
uint32_t green = (count >> 8u) & 255u;       // 1: the green wire's byte
uint32_t firstVertex = 3u * 56u;             // 168: the green wire's first triangle is 56
uint32_t vertexCount = 3u * 72u;             // 216: its 72 triangles
```

@figure count_bytes

**The contract.** Two more steps of `Setup`: `"cells"` makes a 64 by 64 image of `VK_FORMAT_R32_UINT`, a set of it and
the triangle buffer; `"cells pipeline"` builds Step 8's pipeline. A target smaller than 512 by 512 is
`InvalidArgument`. Each frame clears the counts to 0, then draws each wire once, pushed `emulated` and its number.

The image: `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) with usage storage (the shader adds) and transfer
destination (the clear). Adding to it atomically is a format feature, and one Vulkan 1.4.357 requires of every device
for this format (the table "Mandatory Format Support: 32-bit Components"): there is nothing to ask. The set:

- `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14) builds its [[layout]], binding 0 a storage
  image for the fragment stage and binding 1 a storage buffer for the vertex stage
- `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-18), Step 18) an allocator of one set, whose `Allocate`
  gives the set
- `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) collects the two writes, the image's view in
  `VK_IMAGE_LAYOUT_GENERAL` and the whole triangle buffer, and its `Update` ([Lesson 31](lesson:31#step-13), Step 13)
  puts them in.

A rendering with no image. A pipeline needs a colour attachment ([Lesson 21](lesson:21#step-15), Step 15's
`AddColorAttachment`); this pass writes none, so the rendering gives its attachment the view `VK_NULL_HANDLE`, and the
pipeline's attachment must then have the format `VK_FORMAT_UNDEFINED`. Cull mode `CullMode::None`: the builder's
default culls back faces, and the wires go round both ways, while every grown triangle goes round one way (corner 1
across, corner 2 down), the way the default culls.

The GPU's mode is one structure on the chain of the pipeline's rasterization state, only when `gpuConservative_`:
a `VkPipelineRasterizationConservativeStateCreateInfoEXT` with its `sType`, mode
`VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`, extra size 0. The builder's `Desc().rasterization` is that
state as it stands; `SetRasterizationState` ([Lesson 21](lesson:21#step-17), Step 17) replaces it whole, `pNext`
included. The structure is read when `Build` runs.

The counts are cleared with `vkCmdClearColorImage` in `TRANSFER_DST_OPTIMAL` and added to in `GENERAL`, the layout a
storage image is used in. The move between the two is also the barrier between the clear and the adds: by
[Lesson 26](lesson:26#step-3)'s table (Step 3), its masks make every later stage's memory accesses wait for the
transfer's writes. No run here leaves it out: checked only by reading. Each wire is one draw of its own triangles,
pushed `emulated` (1 when `gpuConservative_` is false) and its number through the pipeline's push constant range
([Lesson 21](lesson:21#step-20), Step 20). `gl_VertexIndex` counts from the draw's first vertex, so Step 8's index
finds the wire's own triangles.

@byhand
Q: The cells pipeline's attachment of the target's format, with the rendering's view still null?
A: Stage 4 (run a17). The validation layer (1.4.357) reports every draw of the pass, three a frame: "vkCmdDraw(): VkRenderingInfo::pColorAttachments[0].imageView is VK_NULL_HANDLE, but the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0] is VK_FORMAT_R8G8B8A8_UNORM (but must be VK_FORMAT_UNDEFINED)." (`VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08912`). The framework's messenger lets the draws go on; the run fails at its end with "The validation layer reported 6 error(s)": 2 frames.
Q: The builder's default cull mode left in?
A: Emulated, every grown triangle is a back face, and not one cell is counted: 7 cells not dark, each only under a wire's line (`renders/wirepixels.out`); six checks fail, 1 of 7 (run a18). With your GPU's mode the triangles are drawn as they are, and the default would cull the wires that go round one way: not run.
Q: The counts not cleared each frame?
A: The spec runs 2 frames, so the second frame's adds land on the first's. One blue triangle shows as two, 55 91 189 where 44 71 144 is expected, and six checks fail, 1 of 7 (run a14).
Q: `emulated` pushed 0 on the course's GPU?
A: The pipeline without the state is the ordinary rasterizer: the cells whose centre a wire covers, few for a ribbon 0.3 wide; six checks fail, 1 of 7 (run a01).
Q: The conservative state chained without asking whether the device has the extension?
A: On the course's GPU the run printed no validation error (layer 1.4.357), and every check passed on the emulated path (run a08). No run here shows the mistake: checked only by reading.

**Also required.** `cells_`, `setLayout_`, `sets_` and `cellsPipeline_` optional members, `set_` a `VkDescriptorSet`;
the push range of the vertex and fragment stages at 0, the size of a struct of two `uint32_t`. Checked only by reading.

**Write** `MakeCells`, `MakeCellsPipeline`, the two steps, and the cells pass at the start of `ExecuteIteration`.

@details Deeper: why the extra size is 0
The specification allows an extra size from 0 to the GPU's `maxExtraPrimitiveOverestimationSize`
(`VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769`), and your GPU's
is 0.0 (Step 4).
@end

@details Need a reminder? A copy, changed, handed back
`T copy = source;` makes a structure of your own with the same values. Changing a member of `copy` changes nothing in
`source`. To make the change count, hand `copy` back to whatever keeps the original, through its setter.
@end

@nudge
The structure that `pNext` points at: in which scope must it be declared, for it to exist when `Build` runs?

@nudge
Which value does the draw's first vertex take, for wire w, and what does `gl_VertexIndex` count from?

@mine

@seen The cells are counted, but the target is still only cleared: the same picture as Step 9.

## Step 11 · The grid {quick sim=11}

`Shaders/show.vert` and `Shaders/show.frag`, and the grid on the target in place of the clear. A cell's colour, by
numbers (*Bytes* rounds each channel times 255, as the target keeps it):

```
glm::vec3 one = kBackground + kWires[0] * (0.30f + 0.175f * 1.f);   // one red triangle: 0.506, 0.168, 0.209
glm::ivec3 bytes = Bytes(one);                                       // 129, 43, 53: the check of cell (60, 14)
glm::vec3 line = glm::mix(one, kGrid, 0.6f);                         // 70, 38, 49 as bytes: 60 % towards the grid, on row 8 y
```

**The contract.** A step `"show pipeline"`. Each frame, after the cells pass, a barrier, then one rendering of the
target with one triangle over it. Its fragment shader shows pixel (px, py) as cell (px / 8, py / 8):

- the background, plus each wire's colour times 0.30 + 0.175 × min(n, 4) for its count n
- every eighth row and column 60 % towards the grid's colour
- each channel at most 1.

`show.vert` is plumbing: corners (-1, -1), (3, -1) and (-1, 3) from the two lowest bits of `gl_VertexIndex`, one
triangle over the whole target, no vertex buffer. `show.frag` reads the cell with `imageLoad` and takes wire w's byte
as `(count >> (8u * w)) & 255u`; a cell past 63 (a target wider than 512) shows the background. The README gives the
colours: `kBackground` is the background, `kWires` the three wires' colours, `kGrid` the grid's.

The counts must be finished before the show pass reads them: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25),
Step 25) from the fragment shader's storage writes to its storage reads. The target goes from `UNDEFINED` to
`COLOR_ATTACHMENT_OPTIMAL`, is drawn in a rendering of its view and `TargetExtent()` (`Framework/App.hpp`: its width
and height), with the frame's `SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12), and goes to
`FinalLayout()`.

@byhand
Q: The barrier left out?
A: Every check passed here, and the synchronization checks (layer 1.4.357, shader accesses on) said nothing (run a15): lavapipe ran the two passes in order. Checked only by reading: another GPU may overlap them.

**Write** `show.vert`, `show.frag`, `MakeShowPipeline` (`CullMode::None`, an attachment of `TargetFormat()`, the set's
[[layout]]), and the show pass in place of the clear.

@mine

@seen The grid shows the counts: six of seven checks pass. The one left reads a wire's own line, which Step 12 draws.

## Step 12 · The wires over the grid {quick sim=12}

`Shaders/wire.vert` and `Shaders/wire.frag`: the wires themselves, drawn as strips over the grid, half see-through, in
the same rendering. A pixel inside a wire, over a red cell:

```
glm::vec3 cell = kBackground + kWires[0] * (0.30f + 0.175f * 2.f);   // two red triangles: 171, 53, 64 as bytes
glm::vec3 wire{1.0f, 0.97f, 0.88f};                                   // wire.frag's colour, alpha 0.55
glm::vec3 seen = wire * 0.55f + cell * (1.f - 0.55f);                 // 217, 160, 152 as bytes: the check at (101, 205)
```

**The contract.** A step `"wire pipeline"`: a pipeline with topology `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`
(`SetTopology`, [Lesson 21](lesson:21#step-16), Step 16), one `vec2` attribute, `CullMode::None`, and
`BlendMode::AlphaBlend` ([Lesson 21](lesson:21#step-12), Step 12). Each frame, after the grid's draw, one draw a wire:
all its points, from its first.

`wire.vert` takes a point in cells to clip space as `cells.vert` does; over a viewport of 512 by 512 instead of 64, a
cell is 8 pixels.

@byhand
Q: The wires' pipeline with a list topology?
A: The wires are drawn with gaps: "The wire itself is drawn whole, as a strip" reads 171 53 64, the cell with no line over it, 6 of 7 (run a10).
Q: The wires' pipeline with the builder's default cull mode?
A: The red and blue wires' triangles are back faces here. Their lines all but vanish: 11 pixels of line over red cells where the finished app has 1020, none over blue where it has 930. The green wire's line is whole, 1332 pixels in both (`renders/wirepixels.out`). The same check fails, 6 of 7 (run a19).

**Write** `wire.vert`, `wire.frag` (the colour 1.0, 0.97, 0.88, alpha 0.55), `MakeWirePipeline`, and the wires' draws.

@mine

@seen All seven checks pass, and all five stages: App A is done.

## Step 13 · App B: the app, and a device that draws lines {quick sim=13}

App B's first form is App A's Step 7, with `Slivers` for `Voxeliser`, and the maps' background:

```
VkClearColorValue background{{0.050f, 0.055f, 0.075f, 1.f}};   // the maps' background
long red = std::lround(background.float32[0] * 255.f);         // 13; green 14, blue 19
```

**The contract.** The class `Apps::Slivers`, its option `--conservative`, one step `"device"` that asks for the
extension as optional and logs the path (no properties this time), and each frame the target cleared to the background.
The device asks for no storage writes in fragment shaders; Step 17 adds the feature its edges need.

**Write** `main.cpp`, `Slivers.hpp` and `Slivers.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/count.frag`, Step 14's.

## Step 14 · The fan, and the left map {think sim=14}

`Shaders/fan.vert` and `Shaders/count.frag`, and three more steps of `Setup`: the fan, the coverage image, and the
count pipeline; each frame draws every sliver into the left half of the coverage image. The shaders are Step 8's,
changed where this app differs: 32 cells, a push block of `origin` and `emulated`, and the count written, not added. The
cell less `origin`, by numbers:

```
auto fan = Slivers::MakeFan();                               // 144 corners: 48 slivers, three corners each
glm::vec2 fragment{44.5f, 12.5f};                            // gl_FragCoord.xy in texel (44, 12) of the image
glm::vec2 cell = glm::floor(fragment) - glm::vec2{32.f, 0.f};   // (12, 12): the right map's origin taken away
glm::vec2 wrong = fragment - glm::vec2{32.f, 0.f};           // (12.5, 12.5): without floor, half a cell off
```

@figure shared

**The contract.** `"fan"` puts the README's 144 corners in a storage buffer and logs the number of slivers.
`"coverage"` makes a 64 by 32 image of `VK_FORMAT_R16_SFLOAT`, a nearest sampler clamped to the edge, and a set of the
two (the image to sample, the fan to read). `"count pipelines"` builds the count pipeline, blending by adding. Each
frame, one rendering of the coverage image, cleared to 0, its left map drawn with viewport and scissor 32 by 32 at
(0, 0), pushed origin (0, 0) and `emulated` 0.

One image, two maps: the left in texels 0 to 31, the right in 32 to 63. The cell is the fragment's pixel less
`origin`, so that the test sees the fan's own cells, 0 to 31, in either map. `gl_FragCoord` is the pixel's centre,
half a pixel past its corner: `floor` first.

Counting by blending: `BlendMode::Additive` ([Lesson 21](lesson:21#step-12), Step 12) adds what a fragment writes to
what is there. A 16-bit float holds every whole number up to 2048 exactly, so a cell's value is the number of fragments
it got. Blending into `VK_FORMAT_R16_SFLOAT` is a format feature Vulkan 1.4.357 requires of every device (the table
"Mandatory Format Support: 16-bit Components"). Emulated, a cell the sliver misses must add nothing, so `count.frag`
leaves it with `discard`: a fragment that returns without writing its output still reaches the blend, with a value
the shader never wrote. Checked only by reading: run b04 stops at stage 3, before any picture.

The left map is the ordinary rasterizer. The slivers share their edges, every corner the same float wherever it is
used. So the rule for a sample on a shared edge ([Lesson 25](lesson:25#step-4), Step 4) gives every cell centre inside
the fan to exactly one sliver. One count each, no gap, nothing twice. The sampler: `SamplerBuilder`
([Lesson 26](lesson:26#step-24), Step 24); the set as Step 10's, binding 0 a combined image sampler in
`VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.

@byhand
Q: A missed cell left with `return`, not `discard`?
A: Stage 3 stops: "Emulated, a cell the sliver does not overlap adds nothing" finds neither instruction (run b04).
Q: The count pipeline without additive blending?
A: The count is 1 wherever anything was drawn: "Four slivers touch this cell, and it counts four" fails, 4 of 5 (run b05).
Q: Each sliver widened by 1 % at its rim, to close gaps? Narrowed by 1 %?
A: Widened, the centres on a shared edge are counted twice, teal (b06); narrowed, not at all, the background (b07). Both checks of a shared edge fail, 3 of 5. Lesson 25's rule already leaves no gap between the slivers.
Q: `count.frag`'s cell not taken less `origin`?
A: The right map's cells are tested as cells 32 to 63 of the fan, which reaches no further than 28.5. So no cell of the right map gets a count (`renders/wirepixels.out`), and the check of four slivers fails, 4 of 5 (run b12).

**Also required.** `MakeFan` copied from the README, public and static: every corner one of 49 points, the same floats
wherever used, which the shared-edge rule needs. Checked only by reading.

**Write** `fan.vert`, `count.frag` (one `float` output, `count`, at location 0), `MakeFanBuffer`, `MakeCoverage`,
`MakeCountPipelines`, and the left map's pass at the start of `ExecuteIteration`.

@details Deeper: what stage 3 looks for
Stage 3 looks for what `discard` compiles to: `OpTerminateInvocation`, or `OpDemoteToHelperInvocation`, which glslang
15.4 and later give for Vulkan 1.3 ([glslang issue 4081](https://github.com/KhronosGroup/glslang/issues/4081)). The
Vulkan SDK 1.4.357's glslang, 16.4.0, gives the second
([Lesson 10](lesson:10#step-30), Step 30 measured it).
@end

@nudge
Copy your `cells.vert` and `cells.frag`. Which lines change for 32 cells, the new push block and a written output?

@nudge
The coverage image is drawn as a colour attachment. Which layout must it be in for the rendering?

@mine

@seen Every stage runs: stage 3 finds the `discard`. The target is only cleared, so every check of the picture fails.

## Step 15 · The maps on the target {quick sim=15}

`Shaders/show.vert` (App A's) and `Shaders/show.frag`: both maps on the target. A pixel, its map, its cell, its colour:

```
glm::ivec2 pixel{356, 225};                                    // the check of cell (12, 12) of the right map
glm::ivec2 local = pixel - glm::ivec2{0, 128};                 // (356, 97): from the maps' top
int side = local.x / 256;                                      // 1: the right map
glm::ivec2 cell = glm::ivec2{local.x % 256, local.y} / 8;      // (12, 12)
glm::ivec2 texel = cell + glm::ivec2{32 * side, 0};            // (44, 12)
glm::ivec3 four = Bytes(kCounts[4 - 1]);                       // 250, 199, 64: the colour of a count of 4
```

**The contract.** A step `"show pipeline"` as App A's. Each frame, the coverage image from `COLOR_ATTACHMENT_OPTIMAL`
to `SHADER_READ_ONLY_OPTIMAL`, then one rendering of the target. Rows 128 to 383 show the maps, 256 by 256 each, a cell
the colour of its count (`kCounts`: none, 1, 2, 3, 4, or 5 and more), the grid lines as App A's.

`texelFetch` reads one texel exactly, no filtering; its red channel is the count as a float, rounded with
`int(n + 0.5)`. The transition to the layout the set names is also the barrier: by
[Lesson 26](lesson:26#step-3)'s table (Step 3), its masks make the fragment shader's reads wait for the colour
attachment's writes. No run here leaves it out: checked only by reading.

**Write** `show.vert`, `show.frag`, `MakeShowPipeline`, and the show pass.

@mine

@seen The left map is there, every cell inside the fan once, in the colour of 1: 24 by 24 cells, since of the cells whose centres lie on the fan's outer edge the course's GPU counts those on two of its four sides, as Lesson 25's rule says (`renders/wirepixels.out`: 567 with a count and 9 under an edge in the finished picture). The right map is empty: nothing draws it yet. "Inside a sliver, between its edges, the map shows through" passes already, but only because no edge is drawn over the map yet: it checks something from Step 17 on.

## Step 16 · The right map: conservative {think sim=16}

The right map: the slivers drawn again into the right half of the coverage image, conservatively. Cell (12, 12):

```
auto fan = Slivers::MakeFan();
int touching = SliversOver(fan, {12.f, 12.f});   // 4: the slivers that overlap cell (12, 12)
```

(*SliversOver* runs Step 8's `Overlaps` for each sliver and counts those that overlap the cell.) Its centre lies on the
diagonal edge two of the four share, so the left map counts it once.

**The contract.** With the GPU's mode, `MakeCountPipelines` also builds a second pipeline, the count pipeline with the
conservative state (Step 10's way); without it, it builds no second. Each frame, after the left map, in the same
rendering: viewport and scissor 32 by 32 at (32, 0), and origin (32, 0). The slivers are drawn with the
conservative pipeline pushed `emulated` 0, or with the count pipeline pushed 1.

The GPU's mode is for the count pipeline's triangles only. Your GPU's `conservativePointAndLineRasterization` is
false, and a line or point topology must then leave the mode off
(`VUID-VkGraphicsPipelineCreateInfo-conservativePointAndLineRasterization-08892`).

@byhand
Q: The right map drawn by the ordinary rasterizer, or emulated without growing?
A: Cell (12, 12) counts 1, blue: "Four slivers touch this cell, and it counts four" fails, 4 of 5 (runs b01 and b02).
Q: The test stopped at the box?
A: More than four slivers' boxes hold cell (12, 12): it shows the colour of 5 and more, and the same check fails (run b03).
Q: The viewport left at (0, 0), the origin still (32, 0)?
A: The right map's draw lands on the left map's texels and tests them as cells -32 to -1. No cell of the right map gets a count, the left map is as it was (`renders/wirepixels.out`), and the check of four slivers fails (run b13).

**Write** the second pipeline and the right map's draw.

@nudge
`const Pipelines::Pipeline& right = ...` picks the pipeline once. Which pipeline's `Layout()` do you bind the set
and push with?

@nudge
What `emulated` value goes with each of the two pipelines?

@mine

@seen Both maps are there: on the right, 1 or 2 along the rim, more towards the hub, where all 48 slivers meet. The slivers' edges are not drawn yet.

## Step 17 · The edges, in polygon mode LINE {quick sim=17}

`Shaders/wire.frag`: the slivers' edges over both maps. The check's pixel lies on an edge:

```
glm::vec2 centre{150.5f, 278.5f};                            // the check's pixel, its centre on the target
glm::vec2 inMap = (centre - glm::vec2{0.f, 128.f}) / 8.f;    // (18.8125, 18.8125): x = y, on the edge to (28.5, 28.5)
```

**The contract.** The device now requires `fillModeNonSolid`. A step `"wire pipeline"` builds `fan.vert` and
`wire.frag` (colour 0.02, 0.03, 0.05) in `PolygonMode::Line` (`SetPolygonMode`, [Lesson 21](lesson:21#step-17), Step
17), with the same push range. Each frame, pushed origin (0, 0) and `emulated` 0, the fan drawn over each map with a
viewport of 256 by 256 at (256 times the map, 128): a cell 8 pixels.

In polygon mode LINE each triangle is assembled as before, then drawn as its three edges
([Lesson 23](lesson:23#step-6), Step 6); a shared edge is drawn twice, in the same colour here. Your `Build` refuses a
pipeline in that mode on a device without `fillModeNonSolid`, with the fix in its message
([Lesson 23](lesson:23#step-11), Step 11).

@byhand
Q: Polygon mode Fill?
A: The slivers drawn solid over both maps: four checks fail, 1 of 5 (run b08).
Q: Polygon mode Point?
A: {os|Stage 4 (run b09). The validation layer (1.4.357) reports the pipeline|"The slivers' edges are drawn as lines" fails, 4 of 5 (run b09), and layer 1.4.370 reports nothing. On Windows stage 4 stops: layer 1.4.357 reports the pipeline}: "vkCreateGraphicsPipelines(): pCreateInfos[0].pStages[0] shader [VK_SHADER_STAGE_VERTEX_BIT] PointSize is not written to, but Pipeline topology is set to VK_PRIMITIVE_TOPOLOGY_POINT_LIST." The framework's messenger lets the call go on, so the frames are drawn, and the run fails at its end on the count of errors.
Q: `fillModeNonSolid` not required?
A: `Build` refuses the pipeline, "polygon mode LINE needs the fillModeNonSolid feature", and `Setup` stops at step 6 of 6: stage 4 (run b10).
Q: The pipeline bound, its draws left out?
A: "The slivers' edges are drawn as lines" fails, 4 of 5 (run b11).

**Write** `wire.frag`, `MakeWirePipeline`, the feature, and the edges' draws.

@details Deeper: the line's pixel on another GPU
The check at (150, 278) reads a pixel whose centre the diagonal edge passes through, away from its ends. Both rules
the specification writes out for such a line (the parallelogram around it, and Bresenham's diamond-exit rule) cover
it, and lavapipe's line did. The specification (1.4.357, "Bresenham Line Segment Rasterization") lets another line
algorithm put a fragment up to one pixel from the diamond-exit rule's. Not run on another GPU.
@end

@mine

@seen All five checks pass, and all five stages: App B is done.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 103
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours, on the course's GPU, which does not offer
`VK_EXT_conservative_rasterization`: every run took the emulated path. Nothing here has drawn a pixel with the GPU's own
mode. Its code was compiled with every other line of both apps, and follows the specification's rules quoted in
Steps 10 and 16.

On your AMD Radeon RX 9070 XT, `RunApps.bat 103` should log `conservative rasterization: the GPU's own
(VK_EXT_conservative_rasterization)` for both apps, App A with `primitiveOverestimationSize 0`, and pass every check:
the checks read only cells where the two paths agree (Step 4). The pictures may differ from the course's in cells that
a triangle only touches, which your GPU's mode counts and the emulation does not. The line is in each app's own log,
`Apps/103a/Output/RunApps/Voxeliser.log` and `Apps/103b/Output/RunApps/Slivers.log`.

Then compare the two paths on your GPU: run each program `RunApps` built, from the course's folder, with
`--conservative emulate` (`RunApps` gives an app only the options its `expected.spec` names, so this run is yours).
Nothing checks these runs: compare their pictures by eye with the ones `RunApps` captured.

```
Apps\103a\Build\app.exe --conservative emulate
Apps\103b\Build\app.exe --conservative emulate
```

@box At work
A renderer voxelises a scene for global illumination: App A's grid in three dimensions. It draws each triangle with
conservative rasterization into a 3D image, one fragment a voxel it touches, with atomic operations where many
triangles share a voxel. Light and decal binning do the same in 2D with tiles for pixels, and occlusion culling rasterizes
occluders conservatively, underestimated, so that a hidden object is never one that shows through a gap. Where the
extension is missing, an emulation like App A's does the same job, at the price of the grown triangles' extra
fragments.
@end

# Where this shows up next

- [Lesson 104](lesson:104) asks the rasterizer for this itself, with `VK_EXT_conservative_rasterization`: what a device
  offers, the state, and a CPU model of both modes, measured on this lesson's three triangles. Its warm-up, fixit 103a,
  returns to Step 8's sign of the area.
- [Lesson 105](lesson:105) is coverage and sample masks.
