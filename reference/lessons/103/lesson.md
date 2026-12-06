lesson: 103
title: Conservative rasterisation
emoji: 🔲
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 102, about ten minutes. A colleague's CPU copy of the rate decision gives horizontal stripes 4 by
4. Before you open a hint, say how much a pixel of a horizontal stripe differs from the pixel to its right.

@fixit 102a

# Before you start

@outcome
Coverage that counts a pixel when a triangle overlaps any part of its square, not only its centre: what voxelising a
mesh, binning lights to tiles and occlusion tests need. Measured first, on the course's GPU: three triangles over a 32
by 32 grid, covered by the separating axis test, by the GPU's own rasterizer, and by two shortcuts, each against a
check by another method. Then two apps on your framework. App A lays three thin wires on a grid of cells and counts,
with atomic adds, every cell each wire touches. App B draws a fan of slivers twice, side by side: the ordinary
rasterizer's coverage, every cell once, and the conservative one, every sliver that touches a cell. Each app uses the
GPU's own conservative mode when the GPU offers it, and an emulation of it when not, and says which.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pixel's square, not its centre {background}

With one sample a pixel, the rasterizer covers a pixel when the triangle covers the sample at its centre: Vulkan
defines single-sample rasterization as "a single sample in the center of each fragment". That is right for a picture,
where a pixel half covered should be drawn half the time. It is wrong where a pixel stands for a region of space: a tile
a light may reach, a voxel a mesh may pass through. There a triangle that touches any part of the square must count, or
the light has holes and the voxels have gaps.

A triangle and a square are convex, and two convex shapes are apart exactly when some axis separates them: their
shadows on that line do not overlap. For a triangle and a square, five axes are enough to try: the square's two, which
together are the triangle's bounding box against the square, and the normals of the triangle's three edges. For an
edge, the square is wholly outside when even its corner furthest along the edge's inward normal is outside; the furthest
corner is read off the normal's signs. When no axis separates them, they overlap.

@figure sat

The rasterizer can do this itself, with the extension `VK_EXT_conservative_rasterization`. In its overestimation mode,
in the words of the extension's own description (the appendix `VK_EXT_conservative_rasterization` of the Vulkan
specification, 1.4.357), "if any part of the primitive, including its edges, covers any part of the rectangular
pixel area, including its sides, then a fragment is generated with all coverage samples turned on"; and a device may
grow each triangle further, by its `primitiveOverestimationSize`, "the size in pixels the generating primitive is
increased at each of its edges". The course's GPU does not offer the extension. Your GPU, the AMD Radeon RX 9070 XT,
does: Step 4 says what that changes.

## Step 2 · Measured: the test, against another method {background}

`triangles.bin` (in the course as text, `renders/triangles.txt`: `make.sh` packs its 18 numbers back into the same 72
bytes): a needle at most 0.6 of a pixel high, an ordinary triangle, and a spike; the needle's corners go round
the other way from the other two's (Step 8 says why that matters). Each triangle alone and the three together, covered
three ways: each triangle clipped to each square on the CPU in double precision, a square covered when something with an
area is left, the method the test is checked against; the separating axis test in a compute shader on the GPU; and the
GPU's rasterizer drawing the triangles (`renders/measure103.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`; what the layer itself said would be in `renders/words.out`, which is empty):

@terminal renders/make.out 1-12

Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318): `make.sh` sets up the
course's Vulkan 1.4.357 before it compiles and runs. The program's own messenger collects what the layer reports and
lets every call go on; "the layer: nothing" under a method means the layer reported nothing while that method ran.
Run again on 22 November, from the course's `triangles.txt`: every line the same as `renders/make.out`.

@figure pictures

The separating axis test and the clipping agree on every pixel: 163, none extra, none missed. The rasterizer covered
83: 7 of the needle's 38 pixels, and none of the spike's 29, a spike that never holds a pixel's centre. All 80 it did
not cover are pixels the triangles overlap.

## Step 3 · Measured: two shortcuts {background}

The test with the square's own axes left out, the bounding box; then each pixel's centre taken within half a pixel of
every edge, instead of a corner tested for each:

@terminal renders/make.out 13-23

@figure mistakes

With the edges alone, 19 pixels too many, every one outside the triangles and past one of their corners, and not only
just past: the farthest, (10, 6), is 9.22 pixels from the spike whose edges took it. Past a sharp corner, each edge's line
is passed by a different corner of the square: each line has some corner of the square on its inner side, and still no
point of the square is in the triangle. The box rules those squares out. Two of the 19 depend on rounding: the same test
on the CPU in double takes 19 with the floats of `triangles.bin` and 17 with the coordinates rounded back to tenths,
which a float cannot hold exactly (18.2 is 18.200000762939453 as a float).

With the centre within half a pixel, 14 missed along slanted edges: a square's corner is up to 0.707 of a pixel from its
centre along a diagonal, so a triangle can cut the corner while its edges stay more than half a pixel from the centre.

@terminal renders/make.out 24-27

The centre tested in the shader, as an edge test against the square's middle, covered exactly the rasterizer's 83
pixels: the rasterizer is the centre test, done in hardware.

## Step 4 · Two paths, and two apps {background}

The extension is there on some GPUs and not on others. Your GPU's report lists `VK_EXT_conservative_rasterization`,
revision 1, with `primitiveOverestimationSize` 0.0 (no growth beyond the specification's rule),
`maxExtraPrimitiveOverestimationSize` 0.0 (a pipeline may ask for none), `primitiveUnderestimation` true, and
`conservativePointAndLineRasterization` false: triangles only. The course's GPU, lavapipe, does not list it. So both
apps of this lesson ask for the extension as optional, and take one of two paths:

@figure paths

- **The GPU's own mode.** The pipeline that counts is an ordinary one, with one more structure,
  `VkPipelineRasterizationConservativeStateCreateInfoEXT`, on its rasterization state's chain, mode
  `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`. The triangles are drawn as they are, and the rasterizer makes a
  fragment for every pixel each one touches.
- **The emulation.** The rasterizer only makes fragments where it covers a centre, so each triangle is drawn as a
  bigger one: a triangle twice the size of its box, grown by a pixel on every side, whose fragments reach every pixel the
  real triangle could touch. The fragment shader then runs Step 1's test against the real triangle, whose corners it is
  handed, and throws away every pixel the triangle does not overlap:

@figure grown

The two paths agree on every pixel a triangle overlaps by an area, and on every pixel it stays clear of. They differ in
two places. A pixel the triangle only touches, at a corner or along a side, is covered by the GPU's mode, "including
its edges"; the emulation runs Step 1's test, for which a touch is no overlap. And a GPU may grow each triangle by its
`primitiveOverestimationSize` (yours: 0.0). So the apps' checks read only cells that every triangle either overlaps by
more than 0.1 of a cell or misses by more than 0.1, and the same checks judge both paths. [Lesson 104](lesson:104),
later, models the specification's mode on the CPU, touches included. Only the emulation runs here; the page says, at
every step that differs, what your GPU's path does instead.

**App A, a thin-wire voxeliser.** Three wires, red, green and blue, each a ribbon 0.3 of a cell wide, lie across a grid
of 64 by 64 cells. Each is a triangle strip ([Lesson 22](lesson:22)); the green one's triangles go round the other way. The
cells are the pixels of a 64 by 64 rendering, so the rasterizer decides which cells a triangle reaches, and every
fragment adds 1 to its cell's count with an atomic add into a storage image ([Lesson 57](lesson:57)), one byte of the
count a wire, so crossing wires never mix. The grid is shown 8 by 8 pixels a cell, each wire's colour where it
touched, brighter the more of its triangles touched; the wires themselves are drawn over it.

**App B, a coverage map of slivers.** A fan of 48 slivers around a hub, on a grid of 32 by 32 cells, counted twice into
one image, each fragment adding 1 by blending. On the left, the ordinary rasterizer: the slivers share their edges, and
the rule for a sample on a shared edge ([Lesson 25](lesson:25)) gives every cell inside the fan exactly one count. On
the right, conservative: every sliver that touches a cell counts, up to all 48 at the hub. Both maps are shown in
colours by count, and the slivers' edges are drawn over them in polygon mode LINE ([Lesson 23](lesson:23)).

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework, on the
emulated path (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by
`renders/make_variants.py`; every line of what was said is in `renders/appvariants.out`):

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
| b09 | 23 | the edges' pipeline in polygon mode Point | stage 4 | a validation error at the edges' pipeline |
| b10 | 23 | `fillModeNonSolid` not asked of the device | stage 4 | `Build` refuses the edges' pipeline |
| b11 | 23 | the edges' pipeline bound, its draws left out | stage 5, 4 of 5 | the edges drawn as lines |
| b12 | 103 | `count.frag`'s cell not taken less the origin | stage 5, 4 of 5 | the cell four slivers touch: the right map empty |
| b13 | 103 | the right map's viewport at (0, 0), its origin still (32, 0) | stage 5, 4 of 5 | the same: the right map empty |

The lessons are those each mistake belongs to: this lesson's (103), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. Four mistakes pass, each for a reason measured and said where the code is written: a touch counted (a07: no
check reads a cell a triangle only touches, Step 8); the GPU's mode chained on a device without the extension (a08:
the validation layer, 1.4.357, said nothing, and lavapipe ignored the structure, Step 10); the strip's triangles not
turned round (a11: the test's sign of the area takes either winding, Step 9); and no barrier between the cells pass and
the grid (a15: the synchronization checks reported nothing, Step 11).

# Part 2 · Where the code goes

## Step 6 · Two apps, and where their code goes {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/103a/Source/` (new) | `main.cpp`, `Voxeliser.hpp`, `Voxeliser.cpp`; in `Shaders/`, `cells.vert`, `cells.frag`, `show.vert`, `show.frag`, `wire.vert`, `wire.frag` | 7 to 12 |
| `Apps/103b/Source/` (new) | `main.cpp`, `Slivers.hpp`, `Slivers.cpp`; in `Shaders/`, `fan.vert`, `count.frag`, `show.vert`, `show.frag`, `wire.frag` | 13 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks, and a block of
code to copy, the wires for App A and the fan for App B, which the checks depend on to the last float and which this
lesson is not about) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from
your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses two
older lessons, where it needs them:

- App A uses [Lesson 22](lesson:22) (a triangle strip: its triangles made from its points with `PrimitiveCount` and
  `PrimitiveVertices`, and drawn with a strip topology) and [Lesson 57](lesson:57) (an atomic add: many fragments add
  to one cell at the same moment, here in a storage image).
- App B uses [Lesson 25](lesson:25) (a sample on an edge two triangles share is covered by exactly one of them) and
  [Lesson 23](lesson:23) (polygon mode LINE, and the `fillModeNonSolid` feature it needs).

`RunApps 103` runs both apps, App A and then App B, each through the five stages; `RunApps 103a` runs only App A. Run
`RunApps.bat 103a` (Linux: `./RunApps.sh 103a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and which path {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Voxeliser.hpp` and `Voxeliser.cpp`. The class
`Apps::Voxeliser` has one option, `--conservative`, `auto` or `emulate`; `Setup` makes a device whose fragment shaders
may write storage images, asks for `VK_EXT_conservative_rasterization` without requiring it, decides which path the
app takes and logs it; each frame clears the target to the grid's background and leaves it in the layout the
framework expects. Its input is the command line; its result, the log line and a captured frame of one dark colour. A
device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with
code 1; an unknown `--conservative` stops the run before `Setup` (Lesson 37's parser).

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21). `Setup` does its work as named steps, with `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11): it runs them in order, stops at the first that fails and returns that
   step's error, or success when all have run.
2. **An option of two names.** `AddChoiceOption` (`Framework/App.hpp`; [Lesson 37](lesson:37#step-17), Step 17
   parses it), called in the constructor, declares `--conservative` with the table `auto` and `emulate` and writes the
   chosen value into a member before `Setup`. `emulate` lets you run the emulation on a GPU that has the mode, and
   compare.
3. **What the device must have, and what it may.** A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks
   for a queue that can draw, requires `fragmentStoresAndAtomics` (a fragment shader that writes a storage image, which
   Step 8's does), and asks for the extension with `OptionalExtension`: a GPU without it is still chosen.
   `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) takes the set, moved in, chooses a GPU that has everything
   the set requires and makes the device: it returns success, or the error to hand back.
4. **Which path.** After `CreateDevice`, `Features()` ([Lesson 37](lesson:37#step-13), Step 13) is the set as it was
   applied, and its `IsExtensionEnabled` ([Lesson 10](lesson:10#step-37), Step 37) says whether the device has the
   extension. The GPU's mode is taken when it has it and the option is `auto`. With it, the app also asks the device for
   its `primitiveOverestimationSize`, through `vkGetPhysicalDeviceProperties2` with the extension's properties
   structure on the chain, and logs it: the checks assume a growth of at most 0.1 of a pixel (Step 4).
5. **The background, for now.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it
   with the grid's background, (0.055, 0.063, 0.090); then it goes to its `FinalLayout()`. Step 11 draws the grid in
   its place.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Voxeliser.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Voxeliser`.
2. `Voxeliser.hpp`: the class `Voxeliser`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, the overrides `Setup` and `ExecuteIteration`; a public enum class `Mode` of `Auto` and `Emulate`; the
   function `MakeDevice`; the members `mode_`, `Mode::Auto` at first, and `gpuConservative_`, `false` at first.
3. `Voxeliser.cpp`: the constructor passes the name `"Voxeliser"` and a one-line brief
   to `App`, then `AddChoiceOption()` of `Mode`: `"conservative"`, a line of help, the table `"auto"` and `"emulate"`,
   `mode_`, and `"auto"`.
4. `Setup`: return `RunSteps()` of one step, `"device"`, calling `MakeDevice()`.
5. `MakeDevice`: a `DeviceFeatureSet`; its `GraphicsOperations()`, then `Require()` of `fragmentStoresAndAtomics`
   of `VkPhysicalDeviceFeatures`, then `OptionalExtension()` of `VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME`.
   `CreateDevice()` of the set, moved in; on failure return it.
6. Whether the device has the extension: `Features()`, its `IsExtensionEnabled()` of the same name. `gpuConservative_`
   is that, and `mode_` being `Mode::Auto`.
7. If `gpuConservative_`: a `VkPhysicalDeviceConservativeRasterizationPropertiesEXT` with its `sType`, on the `pNext`
   of a `VkPhysicalDeviceProperties2`; `vkGetPhysicalDeviceProperties2()` of `Device()`'s `PhysicalHandle()`; log
   the README's line for the GPU's own mode, with the size. Otherwise log the README's line for the emulation, with its
   reason: the option, when the extension was there, or the extension not offered. Return success.
8. `ExecuteIteration`: begin the frame's command buffer for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; cleared to
   `0.055f`, `0.063f`, `0.090f`, `1.f` over its one level and one layer; on to `FinalLayout()`; end the buffer; return
   what the frame's `Submit()` returns.

@rules
the class `Apps::Voxeliser`, derived from `FRG::Framework::App`, in `Source/Voxeliser.hpp` and `Source/Voxeliser.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names. No check reads the names: checked only by reading it.
`fragmentStoresAndAtomics` required | "If the fragmentStoresAndAtomics feature is not enabled, then all storage image, storage texel buffer, storage tensor, and storage buffer variables in the fragment stage must be decorated with the NonWritable decoration" (`VUID-RuntimeSpirv-NonWritable-06340`), and Step 8's fragment shader adds into a storage image. Measured, the feature not asked for: the validation layer (1.4.357) reports the cells pipeline, "uses descriptor [Set 0, Binding 0, variable "cells"] ... but fragmentStoresAndAtomics was not enabled". It reports through the framework's messenger, which lets the call go on: the pipeline is made, the run draws its frames, then fails at its end with "The validation layer reported 1 error(s)", and stage 4 stops (run a16). The framework's log line gives the message without its VUID: the VUID is the one the layer's source (1.4.357) gives this message.
the extension optional, not required | `RequireExtension` would leave the framework no GPU without it to choose (Lesson 37, Step 15): on the course's GPU, which does not offer it, no device would be made. Optional, it is enabled where the GPU offers it, and `IsExtensionEnabled` says so after. Not run with `RequireExtension`: checked only by reading it.
the GPU's mode only when `IsExtensionEnabled` says so | the conservative state belongs to the extension: on a device without it, the structure means nothing to the driver. Measured, the state chained without asking (in Step 10's pipeline): the validation layer, 1.4.357, said nothing, lavapipe ignored the structure, and every check passed on the emulated path (run a08). Checked only by reading it: nothing here can see the mistake, so the code must not make it.
the log line, one of three | it says which path ran. The checks are the same for both (Step 4), so the line is the only place a run says whether your GPU's own mode drew the picture. It is in the app's own log, `Apps/103a/Output/RunApps/Voxeliser.log` after `RunApps`. No check reads it: checked only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()` | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework reads the target from `FinalLayout()` after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). No variant leaves a layout out: checked only by reading it.
one `Submit` a frame | the header's "What must hold" (`Framework/App.hpp`, `Frame::Submit`): a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller. No variant of this app does either: checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/cells.frag`, which Step 8 writes: no check is read until then.

@hint
Lesson 102's App A chose between the GPU's rates and an emulation the same way. `Require` takes a pointer to a
member, `&VkPhysicalDeviceFeatures::fragmentStoresAndAtomics`, and returns the set, so the calls chain. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`; and the
properties structure needs its `sType` set, or the driver does not know what to fill.

@pseudo
main(argc, argv): return Run<Apps::Voxeliser>(argc, argv)

Voxeliser(): App("Voxeliser", "Three thin wires on a grid of cells: ...")
    AddChoiceOption<Mode>("conservative", "Who covers every cell ...",
        {{"auto", Auto}, {"emulate", Emulate}}, mode_, "auto")

Setup: return RunSteps("Setup", {"device": MakeDevice()})

MakeDevice:
    features.GraphicsOperations()
        .Require(fragmentStoresAndAtomics)
        .OptionalExtension(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME)
    CreateDevice(move(features)), failure: return it
    offered = Features().IsExtensionEnabled(the same name)
    gpuConservative_ = offered and mode_ == Auto
    if gpuConservative_:
        vkGetPhysicalDeviceProperties2(physical, properties
            -> conservative properties)
        log "conservative rasterization: the GPU's own (...), "
            "primitiveOverestimationSize " + its size
    else log "conservative rasterization: emulated (" + why + ")"
    return Ok()

ExecuteIteration(frame):
    begin cb; TransitionImage(target: UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, (0.055, 0.063, 0.090, 1), whole)
    TransitionImage(target -> FinalLayout()); end cb; return Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · The overlap test, in the cells' shaders {think}

@job
`Shaders/cells.vert` and `Shaders/cells.frag`, new: the two shaders of the cells pass, which Step 10 draws with. Each
vertex belongs to one triangle of a wire, whose three corners, in cells, are in a storage buffer three a triangle; the
vertex shader hands all three on to the fragment shader, and places the vertex: at its own corner, or, emulated, at a
corner of the grown triangle. Each fragment is one cell; it adds 1 to the wire's byte of the cell's count, with an atomic
add into the cells image, and, emulated, only when the triangle overlaps the cell's square. Their inputs are push
constants, whether to emulate and which wire, and the set of Step 10; the result is the counts. Nothing fails here:
a shader that does not compile stops the run at stage 3 and again when Step 10's pipeline is built.

@idea
1. **Three corners, flat.** The vertex reads its triangle from the buffer: corner one at the triangle's first vertex
   (`gl_VertexIndex` rounded down to a multiple of 3), the next two after it. A `flat` output takes one vertex's value for the whole triangle; all three vertices write the same
   corners, so whichever vertex Vulkan takes them from, the fragment shader gets the triangle.
2. **Where the vertex goes.** With the GPU's own mode, at its own corner: the rasterizer does the rest. Emulated, at a
   corner of the triangle of Step 4's figure: the box of the three corners, grown by a cell on every side, from lo to lo
   plus size; corner 0 at lo, corner 1 at lo plus twice size across, corner 2 at lo plus twice size down. That triangle
   holds the whole grown box, so every cell the real triangle touches has its centre inside it, and gets a fragment.
   Cells become clip space by dividing by 64, doubling and taking 1 away: the 64 cells span the viewport, from -1 to 1.
3. **The test.** Step 1's, word for word: the square's two axes first, the triangle's box against the cell; then each
   edge's inward normal, and the square's corner furthest along it. If even that corner is not inside, nothing of the
   square is. On the line counts as outside, as Step 2's clipping did.
4. **Inward, either way round.** The normal `(-dy, dx)` of an edge going `(dx, dy)` points inside a triangle whose
   corners go round one way, and outside one going round the other. The sign of the cross product of `b - a` and
   `c - a`, the triangle's area with its sign, says which: each normal times the sign points inside whichever way the
   triangle is wound. The green wire is wound the other way on purpose.
5. **Drop, or add.** Emulated, a cell the triangle does not overlap is dropped with `discard`, or simply skipped. Then
   one atomic add ([Lesson 57](lesson:57#step-8), Step 8): `imageAtomicAdd` reads the cell's 32 bits, adds and writes
   them back as one step, so two fragments adding to one cell at once both count. What it adds is 1 shifted left by 8
   times the wire: the wire's own byte.

@figure grown

@plan
1. `Shaders/cells.vert`: GLSL version 450. Set 0, binding 1: a `readonly` buffer block `Triangles`, `std430`, of an
   array `v` of `vec2`, of any length. A `push_constant` block `Cells` of two `uint`, `emulated` and `wire`. Three
   `flat` outputs of `vec2`,
   `cornerA`, `cornerB`, `cornerC`, at locations 0, 1 and 2. A constant `kCells`, `64.0`.
2. `main`: the first corner's index, the vertex index divided by 3 and times 3; the three corners from `v`; the point,
   `v` at the vertex's own index. If `emulated` is not 0: lo, the smallest x and y of the three, less 1; size, the
   largest plus 1, less lo; the point lo, plus twice size's x when the vertex is the triangle's second, plus twice
   size's y when its third.
3. `gl_Position` is the point over `kCells`, times 2, less 1, at depth 0 and w 1.
4. `Shaders/cells.frag`: version 450. Set 0, binding 0: `cells`, an `r32ui` `uimage2D`. The same push block; the three
   corners in, `flat`, at the same locations.
5. A function `Cross` of two `vec2`, and `Overlaps` of the three corners and the square's low and high corners: false
   when the largest x is at most the low x or the smallest at least the high x; the same in y. The sign of `Cross()` of
   b less a and c less a; for each of the three edges, from one corner to the next: the inward normal, the sign times
   the edge's y change negated and its x change; the corner `q`, the high x where the normal's x is above 0 and the low
   x otherwise, the same in y; false when `dot()` of q less the edge's start with the normal is at most 0. Else true.
6. `main`: the cell, the fragment's x and y as an `ivec2`. If `emulated` is not 0 and the triangle does not overlap the
   square from the cell to the cell plus 1: `discard`. Then `imageAtomicAdd()` of `cells` at the cell, 1 shifted left
   by 8 times `wire`.

@rules
`cells.frag` adds with `imageAtomicAdd`, into the wire's own byte | stage 3's "Each touch is counted with an atomic add" looks for `OpAtomicIAdd`. Measured: the add written as a load, an add and a store, stage 3 stops (run a13); every wire's add into byte 0, the green wire and the shared cell come out red, and the count of one blue triangle shows as the wrong colour: "The green wire...", "Where two wires share a cell...", "The cells are counted again from 0..." fail (run a12).
the box first, then the three edges | Step 3: without the box, squares past a sharp corner. Measured: the test stopped at the box, cell (49, 9), 2.11 cells from the nearest triangle, lit: "A cell inside a triangle's box that no wire touches stays empty" fails (run a03); without the box, triangles that do not touch a cell counted in it, three cells too bright (run a04).
each normal times the sign of the area | the green wire is wound the other way. Measured, the sign left out: of the 140 cells that are green alone in the reference picture, 51 are left (`renders/greencells.out`), and "The green wire, wound the other way round, is counted too" and the shared cell fail (run a05).
the corner furthest along the inward normal | Step 1. Measured, the corner nearest the outside: six checks fail, 1 of 7 (run a06).
on the line counts as outside: `<=` | Step 2's clipping keeps a cell only when an area is left. Measured, `<` in the edge test: every check passes (run a07), because no check reads a cell a triangle only touches (Step 4). Checked only by reading it: the GPU's mode counts touches, the emulation does not, and the checks are chosen so that both pass.
emulated, the vertex at a corner of the grown triangle | the rasterizer only makes fragments where a centre is covered. Measured, the triangle drawn as it is: the cells whose centre no triangle covers stay dark, 1 of 7 (run a02).
`flat` corners, at locations 0 to 2 in both shaders | a fragment shader input must have a matching output of the vertex shader at the same location, and `flat` keeps one vertex's value for the triangle instead of blending three. No variant changes either: checked only by reading it.

@checks "A cell inside a triangle's box that no wire touches stays empty" passes for now only because nothing is drawn yet: it tests the box from Step 11 on, when the grid shows the counts.

@hint
`min()` and `max()` of two `vec2` work on each component; `sign()` of a float is -1, 0 or 1. A `const vec2 p[3]`
lets one loop walk the edges, the next corner at `(k + 1) % 3`. `ivec2(gl_FragCoord.xy)` is the cell. The trap is the
comparisons: `<=` and `>=` wherever a touch must not count.

@pseudo
cells.vert:
    first = gl_VertexIndex / 3 * 3
    cornerA, cornerB, cornerC = v[first], v[first + 1], v[first + 2]
    p = v[gl_VertexIndex]
    if emulated != 0:
        lo = min of the corners - 1; size = max of the corners + 1 - lo
        k = gl_VertexIndex - first
        p = lo + (k == 1 ? 2 size.x : 0, k == 2 ? 2 size.y : 0)
    gl_Position = (p / 64 * 2 - 1, 0, 1)

cells.frag:
    Overlaps(a, b, c, lo, hi):
        box: max x <= lo.x or min x >= hi.x: false; the same in y
        s = sign(Cross(b - a, c - a))
        for each edge e0 -> e1 of (a, b), (b, c), (c, a):
            inward = s * (-(e1.y - e0.y), e1.x - e0.x)
            q = (inward.x > 0 ? hi.x : lo.x, inward.y > 0 ? hi.y : lo.y)
            if dot(q - e0, inward) <= 0: return false
        return true
    main:
        cell = ivec2(gl_FragCoord.xy)
        if emulated != 0 and not Overlaps(corners, cell, cell + 1):
            discard
        imageAtomicAdd(cells, cell, 1 << (8 * wire))

@mine

@seen Every stage runs now: stage 3 finds the atomic add, and the app runs. Nothing draws with the shaders yet, so the picture is still the background, and only the check of an empty cell passes.

## Step 9 · The wires: a strip, its triangles {think}

@job
`Voxeliser.hpp` and `Voxeliser.cpp` again: the three wires, as the README gives them, and two buffers made from them.
`MakeWire` widens a centre line into a strip of points, left and right in turn; `MakeWires` makes the three. A second
step of `Setup`, `"wires"`, puts every wire's points, one wire after another, in a vertex buffer, and every wire's
triangles, three corners each, in a storage buffer, and remembers where each wire's points and triangles start and
how many there are. It logs the totals. A buffer that cannot be made comes back as its error.

@idea
1. **The README's code.** The wires' shapes are not this lesson's subject, and the checks depend on them to the last
   float: copy `MakeWire` and `MakeWires` as they are.
2. **A strip, and its triangles.** A strip of n points makes n - 2 triangles, each sharing two points with the one
   before ([Lesson 22](lesson:22#step-2), Step 2), and every second one turned round so that all go round one way
   ([Lesson 22](lesson:22#step-3), Step 3). Your `PrimitiveCount` ([Lesson 22](lesson:22#step-8), Step 8) gives the
   count, and `PrimitiveVertices` ([Lesson 22](lesson:22#step-9), Step 9) the points of triangle t, in the order the
   GPU's input assembly would take them.
3. **Two buffers, two readers.** The cells pass reads whole triangles by index (Step 8's vertex shader), so it needs
   the triangles written out, three corners each. The wires drawn over the grid (Step 12) are drawn as strips, so they
   need the points themselves. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer from a span and
   fills it; one is a vertex buffer, the other a storage buffer.
4. **Where each wire is.** A draw needs its first vertex and its count: one small struct a wire, filled as the buffers
   are.

@figure strip

@plan
1. `Voxeliser.hpp`: the public static functions `MakeWire` (a vector of `glm::dvec2`, a `bool`) and `MakeWires`, as the
   README declares them; a private struct `WireRange` of `firstPoint`, `pointCount`, `firstTriangle` and
   `triangleCount`, all `0u`; the function `MakeWireBuffers`; the members `wires_`, an array of three `WireRange`,
   `points_` and `triangles_`, each an `std::optional` of `FRG::Resources::Buffer`.
2. `Voxeliser.cpp`: in an unnamed namespace, `kHalfWidth`, `0.15`; `MakeWire` and `MakeWires` from the README.
3. `Setup`: a second step, `"wires"`, calling `MakeWireBuffers()`.
4. `MakeWireBuffers`: two vectors of `glm::vec2`, the points and the corners; for each strip of `MakeWires()`, its
   number of points n; its `WireRange`: the first point, the points so far; the count, n; the first triangle, the
   corners so far over 3; the triangle count, `PrimitiveCount()` of `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP` and n.
5. Append the strip to the points; for each triangle t, for each index `PrimitiveVertices()` of the strip topology, n
   and t gives, append that point to the corners.
6. Log the number of points and of triangles, in the README's words.
7. `HostBuffer()` of the points, `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, `"points"`, moved into `points_`; on failure
   return it. Return `HostBuffer()` of the corners, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, `"triangles"`, moved into
   `triangles_`.

@rules
the wires as the README's code makes them | every check reads a cell chosen for these wires, worked out from these floats. No variant changes the wires: checked only by reading it.
each wire's triangles from `PrimitiveCount` and `PrimitiveVertices` of `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP` | Lesson 22. Measured, the strip read as a list, three points a triangle: a third of the triangles, the wires broken, five checks fail, among them "Every triangle of the strip is counted" (run a09).
every second triangle turned round, as `PrimitiveVertices` gives it | Lesson 22, Step 3. Measured, the triangles taken as points t, t + 1 and t + 2: every check passes (run a11), because Step 8's test takes either winding. Checked only by reading it here; it matters wherever the winding does, as in culling.
the points in a vertex buffer, the corners in a storage buffer | Step 10's set gives the corners to the vertex shader as a storage buffer (`VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`); Step 12 binds the points as a vertex buffer, and `BindAsVertexBuffer` asserts the usage (Lesson 21, Step 26). No variant swaps the usages: checked only by reading it.

@checks Still the background: the buffers exist, and nothing draws with them yet.

@hint
`std::span<const glm::vec2>(points)` hands a vector to `HostBuffer`. `PrimitiveVertices` returns a small vector of
indices; a range for loop over it pushes the corners. The functions are in `Rasterizer/PrimitiveAssembly.hpp`, in
the namespace `FRG::Rasterizer`.

@pseudo
MakeWireBuffers:
    for each strip (w) of MakeWires():
        n = strip.size()
        wires_[w] = {points.size(), n, corners.size() / 3,
                     PrimitiveCount(TRIANGLE_STRIP, n)}
        points += strip
        for t below wires_[w].triangleCount:
            for v in PrimitiveVertices(TRIANGLE_STRIP, n, t):
                corners += strip[v]
    log "the wires: P points, T triangles"
    HostBuffer(points, VERTEX_BUFFER, "points") -> points_
    return HostBuffer(corners, STORAGE_BUFFER, "triangles") -> triangles_

@mine

@seen Still the background. The app's own log, `Apps/103a/Output/RunApps/Voxeliser.log`, has the wires' line, `the wires: 170 points, 164 triangles` (here, from the finished app's run: `renders/Voxeliser.log`).

## Step 10 · The cells pass {think}

@job
`Voxeliser.hpp` and `Voxeliser.cpp` again: the cells image, its set, the cells pipeline, and each frame's cells pass.
Two more steps of `Setup`. `"cells"` makes a 64 by 64 image of 32-bit counts, a set layout of the image and the
triangle buffer, and the set. `"cells pipeline"` builds the pipeline of Step 8's shaders, with the conservative state
when the GPU's mode was chosen. Each frame clears the counts to 0 and draws every wire's triangles into a rendering of
64 by 64 pixels that has no image at all: the shader's atomic adds are its whole output. A target smaller than 512 by
512 is `InvalidArgument`; anything else that fails comes back as its error.

@idea
1. **A cell is a pixel.** A rendering of 64 by 64, its viewport and scissor the same, makes the rasterizer decide
   which cells each triangle reaches: one fragment a cell a triangle covers, conservatively or emulated.
2. **The counts, an image of the app's own.** `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19):
   `VK_FORMAT_R32_UINT`, usage storage (the shader adds) and transfer destination (the clear). Adding to it
   atomically is a format feature, `VK_FORMAT_FEATURE_STORAGE_IMAGE_ATOMIC_BIT`, and one the specification requires
   of every device for this format (Vulkan 1.4.357, the table "Mandatory Format Support: 32-bit Components"): there is
   nothing to ask. The shader reaches the image, and Step 9's triangles, through one descriptor set.
   `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14) builds the set's [[layout]], and
   `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-18), Step 18) an allocator, whose `Allocate` gives a set of
   that [[layout]]: each returns what it made, or an error. `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11)
   collects the two writes, and its `Update` ([Lesson 31](lesson:31#step-13), Step 13) puts them into the set. Four
   bytes a cell, a byte a wire:

@figure count_bytes

3. **A rendering with no image.** A pipeline needs a colour attachment (Lesson 21's `Validate`), which
   `AddColorAttachment` ([Lesson 21](lesson:21#step-15), Step 15) adds to the builder's description, with its format;
   this pass writes none.
   The rendering gives its one attachment the view `VK_NULL_HANDLE`, and then the pipeline's attachment must have the
   format `VK_FORMAT_UNDEFINED`. Measured, the target's format instead: the validation layer (1.4.357)
   reported every draw of the pass, three a frame, "pColorAttachments[0].imageView is VK_NULL_HANDLE, but the corresponding format in
   VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0] is VK_FORMAT_R8G8B8A8_UNORM (but must be
   VK_FORMAT_UNDEFINED)" (`VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08912`, run a17). The framework's messenger
   lets a reported call go on, so the frames were drawn and captured; the run then failed at its end, "The validation
   layer reported 6 error(s)".
4. **The GPU's mode: one structure.** `SetRasterizationState` ([Lesson 21](lesson:21#step-17), Step 17) replaces the
   rasterization state whole, `pNext` included. So: a copy of the builder's state as it stands (`Desc()`), its `pNext`
   pointing at the conservative structure, set back. The structure is read when `Build` runs: it must live until then.
   Cull mode none. The builder's default culls back faces, counter-clockwise being the front
   (`Pipelines/GraphicsPipelineBuilder.hpp`). The wires' triangles go round both ways, the green wire's opposite to
   the red and the blue wire's; and the emulation's grown triangles all go round one way (corner 1 across, corner 2
   down), which is the way the default culls. Measured, the default left in: emulated, not one cell is counted (run
   a18).
5. **Counts start at 0, every frame.** `vkCmdClearColorImage` in `TRANSFER_DST_OPTIMAL`, then the image to `GENERAL`,
   the layout a storage image is used in; `TransitionImage` makes the barrier that also orders the clear before the
   adds.
6. **One draw a wire.** Push `emulated` and the wire's number: the pipeline's [[layout]] has a range for them, from
   `AddPushConstantRange` ([Lesson 21](lesson:21#step-20), Step 20), beside the set's, from `AddDescriptorSetLayout`
   ([Lesson 30](lesson:30#step-16), Step 16). Then draw 3 vertices a triangle, from vertex 3 times its first
   triangle: `gl_VertexIndex` counts from there, so Step 8's index finds the wire's own triangles.

@plan
1. `Voxeliser.hpp`: the functions `MakeCells` and `MakeCellsPipeline`; the members `cells_`, an `std::optional` of
   `FRG::Resources::Image`; `setLayout_`, `sets_` (the optional set layout and allocator); `set_`, a `VkDescriptorSet`,
   null at first; `cellsPipeline_`, an optional `FRG::Pipelines::Pipeline`.
2. `Voxeliser.cpp`, in the unnamed namespace: `kCells`, `64u`; `kCellSize`, `8u`; a struct `CellsPush` of two
   `uint32_t`, `emulated` and `wire`; a function `BeginRendering` of a command buffer, a view and an extent: one
   colour attachment of that view in `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, `VK_ATTACHMENT_LOAD_OP_DONT_CARE`,
   `VK_ATTACHMENT_STORE_OP_STORE`, the render area from (0, 0), one layer; and `SetViewport` of a command buffer and an
   extent: viewport and scissor of that extent at (0, 0).
3. `Setup`: two steps, named cells and cells pipeline, calling `MakeCells()` and `MakeCellsPipeline()`.
4. `MakeCells`: a target narrower or shorter than 64 times 8: `Failed()` with `ErrorCode::InvalidArgument` and a
   sentence. `ImageBuilder` of 64 by 64, `VK_FORMAT_R32_UINT`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, named `"cells"`, built, into `cells_`.
5. The set layout: binding 0 `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` for the fragment stage, binding 1
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` for the vertex stage; an allocator of one set with one of each; the set;
   `DescriptorWriter` writes the image's view, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, at 0, and the whole triangle
   buffer at 1.
6. `MakeCellsPipeline`: a `GraphicsPipelineBuilder` with both shaders by `ShaderPath()`, `CullMode::None`, one colour
   attachment of `VK_FORMAT_UNDEFINED`, the set's layout, a push constant range of the vertex and fragment stages, at 0,
   the size of `CellsPush`.
7. A `VkPipelineRasterizationConservativeStateCreateInfoEXT` with its `sType`,
   `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`, extra size `0.f`. If `gpuConservative_`: a copy of the
   builder's `Desc()`'s `rasterization`, its `pNext` the structure's address, given to `SetRasterizationState()`. Build,
   into `cellsPipeline_`.
8. `ExecuteIteration`, first: the cells image from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; cleared to 0, one level, one layer; to `VK_IMAGE_LAYOUT_GENERAL`.
9. `BeginRendering()` with a null view and 64 by 64; bind the pipeline; `SetViewport()` of 64 by 64; bind the set at the
   graphics bind point; for each wire w: push a `CellsPush` of 0 when `gpuConservative_` and 1 when not, and w;
   `vkCmdDraw()` of 3 times its triangle count, one instance, from 3 times its first triangle. `vkCmdEndRendering()`.

@rules
the cells `VK_FORMAT_R32_UINT`, usage storage and transfer destination | `cells.frag` declares `r32ui`; the clear writes it as a transfer. The format's atomic feature (Idea 2) is one the specification requires of every device, so the app does not ask for it.
cleared to 0 at the start of every frame | the adds only add. Measured, no clear: the second frame's adds landed on the first's, every count doubled, six checks fail (run a14). The spec runs 2 frames for this.
the rendering's one attachment with a null view, the pipeline's of `VK_FORMAT_UNDEFINED` | "each element of the VkRenderingInfo::pColorAttachments array with an imageView equal to VK_NULL_HANDLE must have the corresponding element of VkPipelineRenderingCreateInfo::pColorAttachmentFormats used to create the bound pipeline equal to VK_FORMAT_UNDEFINED" (`VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08912`, unless the `dynamicRenderingUnusedAttachments` feature is enabled, which this device is not asked for). Measured, the target's format: stage 4 stops, three errors a frame (run a17).
the conservative state on the rasterization state, mode `OVERESTIMATE`, extra size 0, only with `gpuConservative_` | "extraPrimitiveOverestimationSize must be in the range of 0.0 to VkPhysicalDeviceConservativeRasterizationPropertiesEXT::maxExtraPrimitiveOverestimationSize inclusive" (`VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769`), and your GPU's maximum is 0.0. Not run here: lavapipe has no extension. Measured, the state chained without the extension: nothing said (run a08, Step 7).
cull mode none | a culled triangle makes no fragment. Measured, the builder's default (back faces culled): emulated, every grown triangle is a back face, no cell is counted (`renders/wirepixels.out`), six checks fail, 1 of 7 (run a18). With your GPU's own mode the triangles are drawn as they are, and the default would cull the wires that go round as back faces, as it does the red and blue lines of Step 12 (run a19): not run.
push `emulated` 1 exactly when the GPU's mode was not chosen | the pipeline without the state is the ordinary rasterizer. Measured, 0 pushed on the course's GPU: six checks fail, 1 of 7 (run a01).
one draw a wire: 3 times its triangle count, from 3 times its first triangle, its number pushed | Step 8's vertex shader finds the triangle from `gl_VertexIndex`, which counts from the draw's first vertex; the wire's number picks its byte. No variant changes the draws: checked only by reading it.

@checks Still the background on the target: the counts are made, and Step 11 shows them.

@hint
`ImageBuilder`, `DescriptorSetLayoutBuilder`, `DescriptorAllocatorBuilder` and `DescriptorWriter` are used as in
Lesson 57's apps. A `VkClearColorValue{}` is all zeros. `builder.Desc().rasterization` is a reference to the state;
copy it into a local before changing `pNext`. The trap: the conservative structure must be a local of the function
that calls `Build`, alive when it runs, not of an inner block.

@pseudo
MakeCellsPipeline:
    builder: cells.vert, cells.frag, CullMode::None,
             AddColorAttachment(VK_FORMAT_UNDEFINED), set layout,
             push range (VERTEX | FRAGMENT, 0, sizeof(CellsPush))
    conservative = {OVERESTIMATE, extra 0}
    if gpuConservative_:
        state = builder.Desc().rasterization; state.pNext = &conservative
        builder.SetRasterizationState(state)
    return builder.Build(Device()) -> cellsPipeline_

ExecuteIteration, first:
    TransitionImage(cells: UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cells, 0); TransitionImage(-> GENERAL)
    BeginRendering(cb, VK_NULL_HANDLE, 64 x 64)
    bind cellsPipeline_; SetViewport(64 x 64); bind the set
    for w in 0, 1, 2:
        push {gpuConservative_ ? 0 : 1, w}
        vkCmdDraw(3 * wires_[w].triangleCount, 1,
                  3 * wires_[w].firstTriangle, 0)
    vkCmdEndRendering

@mine

@seen The cells are counted, but the target is still only cleared: the same picture as Step 9.

## Step 11 · The grid {quick}

@job
`Shaders/show.vert` and `Shaders/show.frag`, new, and `Voxeliser.cpp` again: the grid on the target, in place of the
clear. A fifth step of `Setup`, `"show pipeline"`; each frame, after the cells pass, a barrier, then one rendering of the
target with one triangle over it, whose fragment shader reads each pixel's cell and colours it. Result: the grid, every
cell each wire touched in its colour.

@idea
1. **The counts, finished, then read.** The cells pass writes the counts in its fragment shader, and the show pass reads
   them in its own. `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the fragment shader's storage
   writes to the fragment shader's storage reads makes the reads wait for the writes and see them.
2. **One triangle over the target.** Corners (-1, -1), (3, -1) and (-1, 3) from `gl_VertexIndex` cover the whole
   target: no vertex buffer.
3. **A pixel, its cell, its colour.** Pixel (px, py) shows cell (px / 8, py / 8). `imageLoad` reads its 32 bits; each
   wire's byte n, when not 0, adds the wire's colour times `0.30 + 0.175 x min(n, 4)`: one triangle dim, four bright.
   Every eighth row and column is mixed towards the grid's colour. The colours are the README's: the checks read them.
4. **The target, drawn whole.** It goes from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`, is drawn in a rendering that
   need not load it, and goes to `FinalLayout()`. `TargetExtent` ([Lesson 37](lesson:37#step-13), Step 13) gives the
   target's size for the rendering, and the frame's `SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12)
   records a viewport and a scissor that cover the whole target.

@plan
1. `Shaders/show.vert`: version 450; the corner's x is -1 or 3 as the lowest bit of `gl_VertexIndex` is 0 or 1, its
   y -1 or 3 as the next bit is; at depth 0, w 1.
2. `Shaders/show.frag`: version 450; set 0, binding 0, `cells`, an `r32ui` `readonly` `uimage2D`; a `vec4` output at
   location 0; the README's background, grid and three wire colours as constants.
3. `main`: the pixel; its cell, the pixel over 8; the colour, the background; if both of the cell's coordinates are
   below 64: `imageLoad()` of the cell's red channel; for each wire w, n is that shifted right by 8 times w, and 255; if
   n is not 0, add the wire's colour times 0.30 plus 0.175 times the smaller of n and 4. On a pixel whose x or y is a
   multiple of 8, `mix()` 60 % towards the grid. The colour, at most 1 a channel, alpha 1.
4. `Voxeliser.hpp`: `MakeShowPipeline`, and `showPipeline_`. `Setup`: a step named show pipeline.
5. `MakeShowPipeline`: the two shaders, `CullMode::None`, one colour attachment of `TargetFormat()`, the set's [[layout]];
   built, into `showPipeline_`.
6. `ExecuteIteration`, after the cells pass: `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, to the same stage, `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
7. In place of the clear: the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`;
   `BeginRendering()` of the target's view and `TargetExtent()`; bind `showPipeline_`; the frame's
   `SetViewportAndScissor()`; bind the set; `vkCmdDraw()` of 3 vertices; `vkCmdEndRendering()`; the target to
   `FinalLayout()`.

@rules
the colours and the factor as the README gives them | the checks read exact colours, rgb(129, 43, 53) for one red triangle among them, give or take 2.
a barrier from the fragment shader's storage writes to its storage reads, between the passes | the reads must see the finished counts. Measured, no barrier: every check passed, and the synchronization checks (layer 1.4.357, the shader-access setting on) said nothing (run a15). Probably lavapipe ran the two passes in order; that was not measured. Checked only by reading it: another GPU may overlap them.
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`, then `FinalLayout()` | a rendering writes the target in `COLOR_ATTACHMENT_OPTIMAL` (its attachment's `imageLayout`); the framework reads it from `FinalLayout()`. No variant leaves a layout out: checked only by reading it.
a cell past 63 shows the background | the cells image is 64 by 64; `imageLoad` outside it returns nothing defined without the robustness features, and a target wider than 512 would read there. Not run with a wider target: checked only by reading it.

@checks

@hint
`imageLoad(cells, cell).r` is a `uint`. `(count >> (8u * w)) & 255u` is wire w's byte. `min(c, vec3(1.0))` keeps
the sum of crossing wires' colours at most 1.

@pseudo
show.frag:
    pixel = ivec2(gl_FragCoord.xy); cell = pixel / 8; c = background
    if cell.x < 64 and cell.y < 64:
        count = imageLoad(cells, cell).r
        for w in 0, 1, 2:
            n = (count >> (8 * w)) & 255
            if n > 0: c += wires[w] * (0.30 + 0.175 * min(n, 4))
        if pixel.x % 8 == 0 or pixel.y % 8 == 0: c = mix(c, grid, 0.6)
    colour = (min(c, 1), 1)

ExecuteIteration, after the cells pass:
    RecordMemoryBarrier(FRAGMENT_SHADER, STORAGE_WRITE,
                        FRAGMENT_SHADER, STORAGE_READ)
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    BeginRendering(cb, target's view, TargetExtent())
    bind showPipeline_; frame.SetViewportAndScissor(cb); bind the set
    vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndRendering
    TransitionImage(target -> FinalLayout())

@mine

@seen

## Step 12 · The wires over the grid {quick}

@job
`Shaders/wire.vert` and `Shaders/wire.frag`, new, and `Voxeliser.cpp` again: the wires themselves, drawn as strips
over the grid, half see-through, in the same rendering. A sixth step of `Setup`, `"wire pipeline"`. Result: the
finished picture, each thin wire over the cells it touched.

@idea
1. **The strip, as the GPU reads it.** The pipeline's topology is `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`
   (`SetTopology`, [Lesson 21](lesson:21#step-16), Step 16): the input assembly makes the triangles Step 9 wrote out by
   hand, from the points alone. One draw a wire: all its points, from its first.
2. **The same mapping, magnified.** `wire.vert` takes a point in cells to clip space as `cells.vert` does; over a
   viewport of 512 by 512 instead of 64 by 64, a cell is 8 pixels.
3. **Half see-through.** `BlendMode::AlphaBlend` ([Lesson 21](lesson:21#step-12), Step 12) mixes the wire's colour over
   the grid by its alpha, 0.55: the cells show through.

@plan
1. `Shaders/wire.vert`: version 450; `point`, a `vec2` input at location 0; the position, the point over `64.0`, times
   2, less 1, at depth 0 and w 1.
2. `Shaders/wire.frag`: version 450; the colour, `1.0`, `0.97`, `0.88`, alpha `0.55`.
3. `Voxeliser.hpp`: `MakeWirePipeline`, and `wirePipeline_`. `Setup`: a step named wire pipeline.
4. `MakeWirePipeline`: the two shaders; `AddVertexBinding()` 0 with the size of `glm::vec2`; `AddVertexAttribute()` at
   location 0, binding 0, `VK_FORMAT_R32G32_SFLOAT`, offset 0; `SetTopology()` of
   `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`; `CullMode::None`; a colour attachment of `TargetFormat()` with
   `BlendMode::AlphaBlend`; built, into `wirePipeline_`.
5. `ExecuteIteration`, after the grid's draw: bind `wirePipeline_`; `SetViewport()` of 512 by 512; the points buffer's
   `BindAsVertexBuffer()` at binding 0; for each wire, `vkCmdDraw()` of its point count, one instance, from its first
   point.

@rules
the topology `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`, all of a wire's points in one draw | Lesson 22. Measured, a list topology: the wires drawn with gaps, "The wire itself is drawn whole, as a strip" fails (run a10).
the colour `(1.0, 0.97, 0.88)` at alpha 0.55, alpha blending | the check at (101, 205) reads the wire over a red cell: rgb(217, 160, 152), give or take 3.
cull mode none | the wires go round opposite ways, so only `None` draws all three. Measured, the builder's default (back faces culled, counter-clockwise the front): the red and the blue wire's triangles are the back faces here and their lines are gone, the green wire's line is whole (`renders/wirepixels.out`), and "The wire itself is drawn whole, as a strip" fails, reading the red cell with no line over it (run a19).

@checks

@hint
`points_->BindAsVertexBuffer(cb, 0u)` binds the whole buffer; the draw's first vertex picks the wire.

@pseudo
wire.vert: gl_Position = (point / 64 * 2 - 1, 0, 1)
wire.frag: colour = (1.0, 0.97, 0.88, 0.55)

MakeWirePipeline: builder: wire.vert, wire.frag,
    binding 0 of vec2, attribute 0 R32G32_SFLOAT,
    SetTopology(TRIANGLE_STRIP), CullMode::None,
    AddColorAttachment(TargetFormat(), AlphaBlend) -> wirePipeline_

ExecuteIteration, after the grid:
    bind wirePipeline_; SetViewport(512 x 512)
    points_->BindAsVertexBuffer(cb, 0)
    for each wire: vkCmdDraw(cb, pointCount, 1, firstPoint, 0)

@mine

@seen

## Step 13 · App B: the app, and a device that draws lines {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Slivers.hpp` and `Slivers.cpp`. As App A's
Step 7: the class `Apps::Slivers`, the option `--conservative`, the device and the path, the log line, and the target
cleared to the maps' background each frame. The device asks for no storage writes in fragment shaders; Step 17 adds
the feature its edges need.

@idea
1. **App A's start, again.** The class, `main`, the option, `OptionalExtension` and `IsExtensionEnabled`, the log line
   of the path: as Step 7, with the names of this app.
2. **No properties this time.** The log line names the path only; App A's logs the growth.
3. **The background.** (0.050, 0.055, 0.075), cleared as in Step 7, until Step 15 draws the maps.

@plan
1. `main.cpp` and `Slivers.hpp`, as Step 7's with `Slivers` for `Voxeliser`: the constructor, `Setup`,
   `ExecuteIteration`, `Mode`, `MakeDevice`, `mode_` and `gpuConservative_`.
2. `Slivers.cpp`: the constructor passes `"Slivers"` and a brief to `App`, and declares
   `"conservative"` as Step 7 does.
3. `Setup`: one step, `"device"`, calling `MakeDevice()`.
4. `MakeDevice`: a `DeviceFeatureSet`, `GraphicsOperations()`, `OptionalExtension()` of
   `VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME`; `CreateDevice()`, moved in; on failure return it; `offered` and
   `gpuConservative_` as Step 7; log the README's line for the path taken, and for the emulation its reason; return
   success.
5. `ExecuteIteration`: as Step 7's, the clear `0.050f`, `0.055f`, `0.075f`, `1.f`.

@rules
the class `Apps::Slivers`, derived from `FRG::Framework::App`, in `Source/Slivers.hpp` and `Source/Slivers.cpp` | `RunApps` builds every `.cpp` of `Source/` (stage 2), and the README asks for these names. No check reads the names: checked only by reading it.
the extension optional; the GPU's mode only when `IsExtensionEnabled` says so and the option is `auto` | Step 7's rules, for the same reasons.

@checks Stage 3 first looks for `Source/Shaders/count.frag`, which Step 14 writes.

@hint
Copy your Step 7 and change the names; nothing here is new.

@pseudo
as Step 7, with Slivers for Voxeliser; MakeDevice:
    features.GraphicsOperations().OptionalExtension(conservative)
    CreateDevice(move(features)); offered = IsExtensionEnabled(...)
    gpuConservative_ = offered and mode_ == Auto
    log "conservative rasterization: " + which
ExecuteIteration: the target cleared to (0.050, 0.055, 0.075, 1)

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/count.frag`, Step 14's.

## Step 14 · The fan, and the left map {think}

@job
`Shaders/fan.vert` and `Shaders/count.frag`, new, and `Slivers.hpp` and `Slivers.cpp` again: the fan, the coverage
image, the count pipeline, and the left map drawn each frame. Three more steps of `Setup`: `"fan"` puts the README's
48 slivers in a storage buffer and logs the count; `"coverage"` makes the coverage image, 64 by 32 cells of 16-bit
floats, a sampler, and the set; `"count pipelines"` builds the count pipeline. Each frame draws every sliver into the
left half of the coverage image, each fragment adding 1 to its cell. The target is still only cleared. Errors come back
as App A's.

@idea
1. **App A's shaders, twice over.** `fan.vert` is `cells.vert` with 32 cells; `count.frag` runs the same test, and
   writes `1.0` instead of adding into an image. Both take a push block of `origin`, where this map starts in the
   coverage image, and `emulated`. The cell is the fragment's pixel less `origin`: the right map is drawn at x 32 to 63,
   and the test must see the fan's own cells, 0 to 31.
2. **Counting by blending.** `BlendMode::Additive` ([Lesson 21](lesson:21#step-12), Step 12) adds what a fragment
   writes to what is there. A 16-bit float holds every whole number up to 2048 exactly, so each cell's value is the
   number of fragments it got. Blending into `VK_FORMAT_R16_SFLOAT` is a format feature,
   `VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT`, and one the specification requires of every device for this format
   (Vulkan 1.4.357, the table "Mandatory Format Support: 16-bit Components"): there is nothing to ask. Emulated, a cell
   the sliver misses must add nothing: only `discard` stops the write, since a fragment that returns without writing
   its output still blends an undefined value in.
3. **One image, two maps.** 64 by 32: the left map in texels 0 to 31, the right in 32 to 63. One rendering of it,
   cleared to 0; the left map's viewport and scissor are its left half. Step 15 reads it through a sampler, made
   here: `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24), nearest and clamped to the edge, whose `Build`
   gives the sampler, or an error. The set is made as Step 10's.
4. **The left map: the ordinary rasterizer.** Pushed `emulated` 0, the count pipeline draws each sliver as it is. The
   slivers share their edges, every corner the same float wherever it is used, so the rule for a sample on a shared
   edge ([Lesson 25](lesson:25#step-4), Step 4) gives every cell centre inside the fan to exactly one sliver: one count
   each, no gap, nothing twice.

@figure shared

@plan
1. `Shaders/fan.vert`: `cells.vert` of Step 8, the block `Fan` for `Triangles`, a push block `Draw` of a `vec2`,
   `origin`, and a `uint`, `emulated`, and `kCells` `32.0`.
2. `Shaders/count.frag`: the push block `Draw`; the three corners in; one `float` output, `count`, at location 0;
   `Cross` and `Overlaps` as Step 8's. `main`: the cell, `floor()` of the fragment's x and y, less `origin`; emulated and
   no overlap of the square from the cell to the cell plus 1: `discard`; else `count` is `1.0`.
3. `Slivers.hpp`: `MakeFan`, public and static; `MakeFanBuffer`, `MakeCoverage`, `MakeCountPipelines`; the members
   `sliverCount_`, `0u`; `fan_`, `coverage_`, `sampler_` (an optional `FRG::Resources::Sampler`), `setLayout_`,
   `sets_`, `set_` and `countPipeline_`.
4. `Slivers.cpp`, in an unnamed namespace: `kCells`, `32u`; `kCellSize`, `8u`; a struct `CountPush` of a `glm::vec2`
   `origin` and a `uint32_t` `emulated`; `SetViewport` of a command buffer and a `VkRect2D`, the viewport and scissor
   of that rectangle; `BeginRendering` of a command buffer, a view, an extent and a clear colour: App A's, with
   `VK_ATTACHMENT_LOAD_OP_CLEAR` and the colour. `MakeFan` from the README.
5. `Setup`: three steps, named fan, coverage and count pipelines. `MakeFanBuffer`: the fan; `sliverCount_` its size
   over 3; log the number of slivers, in the README's words; return `HostBuffer()` of it, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, `"fan"`, into
   `fan_`.
6. `MakeCoverage`: a target under 512 by 512 is `InvalidArgument`. `ImageBuilder` of 64 by 32, `VK_FORMAT_R16_SFLOAT`,
   usage `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`, `"coverage"`; `SamplerBuilder` with
   `Filter::Nearest` and `AddressMode::ClampToEdge`; the set layout of binding 0
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` (fragment) and binding 1 `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` (vertex);
   the allocator and the set; the writes: the image's view with the sampler in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` at 0, the whole fan at 1.
7. `MakeCountPipelines`: a builder of the two shaders, `CullMode::None`, a colour attachment of `VK_FORMAT_R16_SFLOAT`
   with `BlendMode::Additive`, the set's [[layout]], a push range of the vertex and fragment stages, at 0, the size of
   `CountPush`; built, into `countPipeline_`.
8. `ExecuteIteration`, first: the coverage image from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `BeginRendering()` of its view, 64 by 32, cleared to 0; bind the count
   pipeline and the set; `SetViewport()` of 32 by 32 at (0, 0); push origin (0, 0) and 0; `vkCmdDraw()` of 3 times
   `sliverCount_`; `vkCmdEndRendering()`.

@rules
the fan as the README's code makes it | every corner one of 49 points, the same floats wherever it is used: the rule for a shared edge holds for "identical endpoints" only (Lesson 25, Step 4).
nothing grown or shrunk to close gaps | Lesson 25: the rule leaves none. Measured: each sliver widened by 1 % at its rim, the centres on a shared edge counted twice, both checks of a shared edge fail (run b06); narrowed by 1 %, not counted at all, the same two fail (run b07).
`count.frag` drops a missed cell with `discard` | stage 3's "Emulated, a cell the sliver does not overlap adds nothing" looks for what `discard` compiles to: `OpTerminateInvocation` with glslang up to 15.3 (this machine has 15.1.0), `OpDemoteToHelperInvocation` with 15.4 and later, when the target is Vulkan 1.3 (SPIR-V 1.6) ([glslang issue 4081](https://github.com/KhronosGroup/glslang/issues/4081); 16.4.0 measured in [Lesson 10](lesson:10#step-30), Step 30). The spec accepts either (`requires OpTerminateInvocation or OpDemoteToHelperInvocation`), and the device enables what the second needs (the same step). Measured, `return` instead: stage 3 stops (run b04).
the count pipeline blends by adding, into `VK_FORMAT_R16_SFLOAT` | a cell's value is its count. Measured, no blending: the count is 1 wherever anything was drawn, "Four slivers touch this cell, and it counts four" fails (run b05).
the cell less `origin` | the test compares the cell's square with the fan's own coordinates, 0 to 32; the right map's cells are 32 to 63 in the image. Measured, the origin not taken away: no cell of the right map gets a count (`renders/wirepixels.out`), and "Four slivers touch this cell, and it counts four" fails (run b12).

@checks Still the background on the target: the left map is counted, and Step 15 shows it.

@hint
Copy your `cells.vert` and `cells.frag`, then change what differs: 32 cells, the push block, the output. A
`VkRect2D` of `{{0, 0}, {32u, 32u}}` is the left map. The trap: `floor(gl_FragCoord.xy) - origin`, not
`gl_FragCoord.xy - origin`: the fragment's coordinate is the pixel's centre, half a pixel past its corner.

@pseudo
count.frag main:
    cell = floor(gl_FragCoord.xy) - origin
    if emulated != 0 and not Overlaps(corners, cell, cell + 1):
        discard
    count = 1.0

ExecuteIteration, first:
    TransitionImage(coverage: UNDEFINED -> COLOR_ATTACHMENT)
    BeginRendering(cb, coverage's view, 64 x 32, clear 0)
    bind countPipeline_ and the set
    SetViewport(cb, 32 x 32 at (0, 0)); push {(0, 0), 0}
    vkCmdDraw(cb, 3 * sliverCount_, 1, 0, 0); vkCmdEndRendering

@mine

@seen Every stage runs: stage 3 finds the `discard`. The target is only cleared, so every check of the picture fails.

## Step 15 · The maps on the target {quick}

@job
`Shaders/show.vert` and `Shaders/show.frag`, new, and `Slivers.cpp` again: both maps on the target, in place of the
clear. A step of `Setup`, `"show pipeline"`; each frame, the coverage image [[moved]] to where the shader reads it, then
one rendering of the target with one triangle over it. Result: the left map, every cell of the fan counted once; the
right map still empty.

@idea
1. **From attachment to texture.** The count pass wrote the coverage image as a colour attachment; the show pass
   samples it. `TransitionImage` from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`, the layout the set
   names, also makes the reads wait for the writes.
2. **A pixel, its map, its cell.** From row 128, 256 by 256 a map: map `px / 256`, cell `((px mod 256) / 8,
   (py - 128) / 8)`, texel the cell's x plus 32 times the map. `texelFetch` reads that texel exactly, no filtering.
3. **A colour a count.** None, 1, 2, 3, 4, or 5 and more: the README's five colours. The grid's lines as App A's.
4. **The target, as Step 11's.** `TargetExtent` ([Lesson 37](lesson:37#step-13), Step 13) gives its size for the
   rendering, and the frame's `SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12) records a viewport and
   a scissor that cover it.

@plan
1. `Shaders/show.vert`: App A's.
2. `Shaders/show.frag`: set 0, binding 0, `coverage`, a `sampler2D`; the README's background, grid and five colours;
   the pixel, its row from 128; if that row is 0 to 255: the map, the cell, `texelFetch()` at the texel, level 0, its
   red channel n; if n is above 0.5, the colour of the smaller of n rounded and 5; the grid lines 60 % towards the
   grid's colour; alpha 1.
3. `Slivers.hpp`: `MakeShowPipeline`, `showPipeline_`. `Setup`: a step named show pipeline; `MakeShowPipeline` as
   App A's.
4. `ExecuteIteration`, after the count pass: the coverage image from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
5. In place of the clear: the target to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `BeginRendering()` of its view and
   `TargetExtent()`, cleared to 0; the show pipeline, `SetViewportAndScissor()`, the set; 3 vertices;
   `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
the coverage image in `SHADER_READ_ONLY_OPTIMAL` when it is sampled | the set names that layout, and the layout an image is in when it is read must be the one its descriptor names (`VUID-vkCmdDraw-imageLayout-00344`, a rule of 1.4.357's registry). No variant leaves the transition out: checked only by reading it.
the colours as the README gives them | the checks read them exactly, give or take 2: rgb(33, 89, 184) for a count of 1.

@checks "Inside a sliver, between its edges, the map shows through" passes for now only because no edge is drawn over the map yet: it tests the edges from Step 17 on.

@hint
`texelFetch(coverage, ivec2, 0).r` is the count as a float; `int(n + 0.5)` rounds it. A GLSL constant array of five
`vec3` is indexed by the count less 1.

@pseudo
show.frag:
    local = pixel - (0, 128); c = background
    if 0 <= local.y < 256:
        side = local.x / 256; cell = (local.x % 256, local.y) / 8
        n = texelFetch(coverage, cell + (32 * side, 0), 0).r
        if n > 0.5: c = counts[min(int(n + 0.5), 5) - 1]
        if local.x % 8 == 0 or local.y % 8 == 0: c = mix(c, grid, 0.6)
    colour = (c, 1)

@mine

@seen The left map is there, every cell inside the fan once, in the colour of 1. The right map is empty: nothing draws it yet. "Inside a sliver, between its edges, the map shows through" passes already, but only because no edge is drawn over the map yet: it checks something from Step 17 on.

## Step 16 · The right map: conservative {think}

@job
`Slivers.cpp` again: the right map. `MakeCountPipelines` builds a second pipeline when the GPU's mode was chosen, the
count pipeline with the conservative state; each frame draws the slivers again into the right half of the coverage
image, with that pipeline, or with the count pipeline pushed `emulated` 1. Result: the right map, every sliver that
touches a cell counted in it.

@idea
1. **The GPU's mode: the same pipeline, one structure more.** Step 10's way: the builder's rasterization state, its
   `pNext` the conservative structure, set back, built again into a second pipeline. Same shaders, pushed `emulated` 0:
   the rasterizer does all of it. Not run here.
2. **The emulation: the same pipeline, pushed 1.** `fan.vert` grows each sliver and `count.frag` tests it, as App A's.
3. **The right half.** Viewport and scissor 32 by 32 at (32, 0), origin (32, 0): the same slivers, in the image's
   texels 32 to 63, and the cell less the origin is the fan's own cell again.

@plan
1. `Slivers.hpp`: `conservativePipeline_`, an optional `FRG::Pipelines::Pipeline`.
2. `MakeCountPipelines`: the count pipeline built as before, failure returned; if not `gpuConservative_`, return
   success. Otherwise Step 10's structure, a copy of the builder's state with its `pNext` at it, `SetRasterizationState()`,
   built again, into `conservativePipeline_`.
3. `ExecuteIteration`, after the left map's draw, in the same rendering: the pipeline, `conservativePipeline_` when
   `gpuConservative_` and `countPipeline_` when not; bind it and the set; `SetViewport()` of 32 by 32 at (32, 0); push
   origin (32, 0) and 0 or 1 as App A's; draw 3 times `sliverCount_`.

@rules
the right map conservative: the GPU's mode, or pushed `emulated` 1 | Measured: drawn by the ordinary rasterizer, every cell counts 1, "Four slivers touch this cell, and it counts four" fails (run b01); emulated without growing, the same (run b02); the test stopped at the box, cell (12, 12) counts more than four (run b03).
viewport and scissor of the right half, origin (32, 0) | the map is texels 32 to 63; the cell less the origin is the fan's own cell, which the test compares. Measured, the viewport left at (0, 0) with the origin (32, 0): no cell of the right map gets a count, the left map is as it was (`renders/wirepixels.out`), and "Four slivers touch this cell, and it counts four" fails (run b13).
the GPU's mode on the count pipeline's triangles only | your GPU's `conservativePointAndLineRasterization` is false, and "If conservativePointAndLineRasterization is not supported and the effective rasterization input topology is in line or point topology class, then ... conservativeRasterizationMode must be VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT" (`VUID-VkGraphicsPipelineCreateInfo-conservativePointAndLineRasterization-08892`). Not run here.

@checks

@hint
A reference, `const Pipelines::Pipeline& right = ...`, picks the pipeline once; bind the set with that pipeline's
`Layout()`.

@pseudo
MakeCountPipelines: ... count pipeline; if not gpuConservative_: Ok
    conservative = {OVERESTIMATE, 0}; state = builder.Desc().rasterization
    state.pNext = &conservative; SetRasterizationState(state)
    return builder.Build(Device()) -> conservativePipeline_

ExecuteIteration, after the left map:
    right = gpuConservative_ ? conservativePipeline_ : countPipeline_
    bind right and the set; SetViewport(cb, 32 x 32 at (32, 0))
    push {(32, 0), gpuConservative_ ? 0 : 1}
    vkCmdDraw(cb, 3 * sliverCount_, 1, 0, 0)

@mine

@seen Both maps are there: on the right, 1 or 2 along the rim, more towards the hub, where all 48 slivers meet. The slivers' edges are not drawn yet.

## Step 17 · The edges, in polygon mode LINE {quick}

@job
`Shaders/wire.frag`, new, and `Slivers.hpp` and `Slivers.cpp` again: the slivers' edges over both maps. The device
now requires `fillModeNonSolid`; a step of `Setup`, `"wire pipeline"`, builds a pipeline of `fan.vert` and
`wire.frag` in polygon mode LINE; each frame draws the fan over each map, magnified. A device without the feature is
not chosen; a pipeline the device cannot draw is refused by `Build`.

@idea
1. **The triangles' edges, not their inside.** `SetPolygonMode` ([Lesson 21](lesson:21#step-17), Step 17) with
   `Line`: each triangle is assembled as before, then drawn as its three edges ([Lesson 23](lesson:23#step-6), Step
   6). A shared edge is drawn twice, in the same colour here.
2. **A feature for it.** Polygon mode LINE needs `fillModeNonSolid`; your `Build` refuses a pipeline whose device lacks
   it, with the fix in the message ([Lesson 23](lesson:23#step-11), Step 11).
3. **The same vertex shader, a bigger viewport.** `fan.vert`, pushed `emulated` 0, puts the corners where they are; a
   viewport of 256 by 256 at (256 times the map, 128) makes a cell 8 pixels, over each map.

@plan
1. `Shaders/wire.frag`: version 450; the colour `0.02`, `0.03`, `0.05`, `1.0`.
2. `MakeDevice`: `Require()` of `fillModeNonSolid` of `VkPhysicalDeviceFeatures`, between `GraphicsOperations()` and
   `OptionalExtension()`.
3. `Slivers.hpp`: `MakeWirePipeline`, `wirePipeline_`. `Slivers.cpp`: `kMapsTop`, `128`. `Setup`: a step named wire
   pipeline.
4. `MakeWirePipeline`: `fan.vert` and `wire.frag`, `SetPolygonMode()` of `PolygonMode::Line`, `CullMode::None`, a
   colour attachment of `TargetFormat()`, the set's [[layout]] and the same push range; built, into `wirePipeline_`.
5. `ExecuteIteration`, after the maps' draw: bind the wire pipeline and the set; push origin (0, 0) and 0; for each of
   the two maps, `SetViewport()` of 256 by 256 at (256 times the map, 128) and draw 3 times `sliverCount_`.

@rules
polygon mode `Line` | Lesson 23. Measured: `Fill`, the slivers drawn solid over both maps, four checks fail (run b08); `Point`, the validation layer (1.4.357) reports the pipeline, "PointSize is not written to, but Pipeline topology is set to VK_PRIMITIVE_TOPOLOGY_POINT_LIST"; the framework's messenger lets the call go on, so the pipeline is built and the frames drawn, and the run fails at its end on the error count, stage 4 (run b09). The log line has no VUID: the layer's source (1.4.357) gives this message `VUID-VkGraphicsPipelineCreateInfo-topology-08773`, whose own text speaks of a point list topology; the layer applies it to polygon mode Point as well; the draws left out, "The slivers' edges are drawn as lines" fails (run b11).
`fillModeNonSolid` required | "If the fillModeNonSolid feature is not enabled, polygonMode must be VK_POLYGON_MODE_FILL or VK_POLYGON_MODE_FILL_RECTANGLE_NV" (`VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507`). Measured, not asked for: `Build` refused the pipeline, "polygon mode LINE needs the fillModeNonSolid feature", and the run stopped at stage 4 (run b10).
the edges' colour `(0.02, 0.03, 0.05)` | the check at (150, 278), a pixel whose centre lies on the diagonal edge to (28.5, 28.5): both rules the specification writes out for such a line (the parallelogram around it, and Bresenham's diamond-exit rule) cover a pixel whose centre it passes through, away from its ends, and lavapipe's line did (the reference run; run b11 without the draws). Not guaranteed on every GPU: the specification (1.4.357, "Bresenham Line Segment Rasterization") lets another line algorithm put a fragment up to one pixel from the diamond-exit rule's. Not run on another GPU.

@checks

@hint
The wire pipeline needs the push range too: `fan.vert` declares the push block, and a pipeline's [[layout]] must have a
range for every block its shaders use.

@pseudo
MakeDevice: GraphicsOperations().Require(fillModeNonSolid)
                                .OptionalExtension(...)
MakeWirePipeline: fan.vert, wire.frag, PolygonMode::Line,
    CullMode::None, AddColorAttachment(TargetFormat()), set layout,
    push range -> wirePipeline_
ExecuteIteration, after the maps:
    bind wirePipeline_ and the set; push {(0, 0), 0}
    for map in 0, 1:
        SetViewport(cb, 256 x 256 at (256 * map, 128))
        vkCmdDraw(cb, 3 * sliverCount_, 1, 0, 0)

@mine

@seen

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 103
RunApps.bat 103
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step), and every run took the emulated
path: lavapipe does not offer `VK_EXT_conservative_rasterization`. Not run here: the GPU's own mode, Windows, and a
window (this machine has no display). The GPU's path was compiled with every other line of both apps, and its
structure follows the specification's rules quoted in Steps 7, 10 and 16; nothing here has drawn a pixel with it.

On your AMD Radeon RX 9070 XT, `RunApps 103` should log `conservative rasterization: the GPU's own
(VK_EXT_conservative_rasterization)` for both apps, App A with `primitiveOverestimationSize` 0, and pass every check:
the checks read only cells where the two paths agree (Step 4). The pictures may differ from the course's in a few
cells that a triangle only touches, which your GPU's mode counts and the emulation does not: in App A a few cells lit
or brighter; in App B, cells whose corner a spoke of the fan passes exactly through. The line is in each app's own
log, which `RunApps` leaves in `Apps/103a/Output/RunApps/Voxeliser.log` and `Apps/103b/Output/RunApps/Slivers.log`.

Then run each app yourself with the emulation. `RunApps` gives an app only the options its `expected.spec` names, so
this run is yours: the program `RunApps` built, from the course's folder, with the option.

```
Apps\103a\Build\app.exe --conservative emulate
Apps\103b\Build\app.exe --conservative emulate
```

On Linux the programs are `Apps/103a/Build/app` and `Apps/103b/Build/app`. Each run writes its picture and its log into
the app's output folder (`Apps/103a/Output/Voxeliser_frame0000.png` and `Voxeliser.log`; run here on Linux for App A,
with the reference framework). Nothing checks these pictures: compare them by eye with the ones `RunApps` captured,
`Apps/103a/Output/RunApps/capture.png` and App B's. The emulation on your GPU should draw the course's pictures.

@box At work
A renderer voxelises a scene for global illumination by drawing each triangle with conservative rasterization into a
3D image, one fragment a voxel it touches, with atomic operations where many triangles share a voxel, App A's grid in
three dimensions. Light and decal binning do the same in 2D with tiles for pixels, and occlusion culling rasterizes
occluders conservatively, underestimated, so that a hidden object is never one that shows through a gap. Where the
extension is missing, an emulation like App A's does the same job, at the price of the grown triangles' extra
fragments.
@end

# Where this shows up next

- [Lesson 104](lesson:104) asks the rasterizer for this itself, with `VK_EXT_conservative_rasterization`: what a device
  offers, the state, and a CPU model of both modes, measured on this lesson's three triangles. Its warm-up, fixit 103a,
  returns to Step 8's sign of the area.
- [Lesson 105](lesson:105) is coverage and sample masks.
