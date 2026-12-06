lesson: 102
title: Variable rate shading
emoji: 📐
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps and a run.

# Warm-up

One fixit from Lesson 101, about ten minutes. A colleague's check of a pipeline link refuses a link that is right.
Before you open a hint, say how many parts one pipeline library can hold.

@fixit 101a

# Before you start

@outcome
The half of variable rate shading that runs on any GPU: a compute shader that reads the previous frame and decides, for
each 8 by 8 tile, how coarsely it may be shaded. Measured first, on the course's GPU: the decision over a frame of four
quadrants, and each of its mistakes, with each rate image applied by an emulation of coarse shading, since the course's
GPU cannot apply rates itself. Then you write all of it: the app, `main.cpp`, and the decision, `shader.comp`.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Shading coarsely {background}

A frame shaded at one rate runs the fragment shader once for every pixel, the middle of a flat sky as often as the edge
of an eye. Variable rate shading lets parts of the screen be shaded once for each block of pixels up to 4 by 4: 2 by 2 and 4 by 4
here, though 2 by 1, 1 by 2, 4 by 2 and 2 by 4 are rates too. The
rasterizer still decides pixel by pixel which pixels a triangle covers, and depth is still tested for each pixel; what
changes is the fragment shader. It runs once for a **fragment area**, and every pixel of the area that the triangle
covers takes its colour. With one sample a pixel, and the sample positions left as they are, the Vulkan specification
puts the point the shader's inputs are interpolated at "at the center of the fragment area".

@figure areas

The rates come from a small image, the **shading rate attachment**, one texel for each tile of the framebuffer. The tile's
size is the application's choice, between the device's `minFragmentShadingRateAttachmentTexelSize` and
`maxFragmentShadingRateAttachmentTexelSize`, each a power of two. The specification
decodes each texel's value as a width of 2^((texel / 4) & 3) and a height of 2^(texel & 3): written,
`(log2(width) << 2) | log2(height)`, so 1 by 1 is 0, 2 by 2 is 5 and 4 by 4 is 10. It says two things more: "Applications
must not specify a width or height greater than 4", and the rate used must be one that
`vkGetPhysicalDeviceFragmentShadingRatesKHR` lists, a rate it does not list being clamped to one it does.

All of that is `VK_KHR_fragment_shading_rate`, and the course's GPU does not offer it: the app of this lesson asks, and
logs "VK_KHR_fragment_shading_rate: not offered by this device" (`renders/app.out`, `renders/app.txt`). What runs here is the other half, which runs on any GPU: deciding the rates.

## Step 2 · How coarse is too coarse {background}

A fragment area of size s puts a pixel up to (s - 1) / 2 pixels from where its colour was computed, in each direction:
half a pixel across and half down at 2 by 2, one and a half each way at 4 by 4. Where the colour changes by at most a
step from one pixel to the next, a pixel is wrong by at most that distance times the step, for each direction the colour
changes in: a colour that changes only across, or only down, by one and a half steps at 4 by 4; one that changes both
ways, by up to one and a half steps across plus one and a half down, twice as much. The rule below takes the first case,
and the frame has only that: each of its quadrants changes one way, or not at all. A frame of diagonal gradients would
need the limits halved. With a budget of two levels of an 8-bit colour, 2/255, a tile may take 4 by 4 when
its step is at most (2/255) / 1.5, 2 by 2 at most (2/255) / 0.5, and otherwise full rate. The step is measured on the
previous frame: the largest difference in luminance, in each 8 by 8 tile, between a pixel and its neighbour to the right
or below.

@figure budget

The frame, 128 by 128, is four quadrants: a flat colour; a grey gradient across, 0.2 to 0.6; horizontal stripes two
pixels high; and vertical stripes two pixels wide. The gradient's neighbouring pixels differ by 1 or 2 levels, its 0.4
over 63 pixels rounded to 8 bits: a step of 2/255, 0.0078, over the 4 by 4 limit and under the 2 by 2 one. The stripes
change by 0.6 at every edge. And one thing more, a **speck**: a single black pixel at (47, 23) in the flat quadrant, the
last pixel, row 7 and column 7, of tile (5, 2). A speck so small is a real thing in a frame, a bird far off in a flat sky
or a crack in a wall, and a tile that holds one must stay at full rate, or the speck is lost. It is black, darker than
its neighbours, and in the tile's last pixel, on purpose: Step 5 says why.

## Step 3 · Measured: the rates {background}

The decision as this lesson writes it, run on the GPU over the frame, the 16 by 16 rate image read back. Then the
emulation: each pixel given the scene's colour at the centre of its fragment area, laid from the framebuffer's origin as
the specification lays them, and compared with the frame. The scene is the frame's own description in code; at each
pixel's centre it gave every pixel of `previous_frame.png` (`renders/measure102.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

Flat tiles 4 by 4 but the speck's, the gradient 2 by 2, the stripes full rate: 9532 fragment shader invocations where
one a pixel is 16384, 58 in every 100. Shaded at those rates, no pixel was more than 1 level off, in the gradient, under
the budget of 2. The emulation is this course's, not a GPU's: what a real one draws depends on the rates it supports and
how it clamps the others.

## Step 4 · Measured: the rule's mistakes {background}

The same, with the rule changed one way at a time:

@terminal renders/make.out 11-28

@figure grids

Compared only across, the horizontal stripes looked flat and took 4 by 4: in each fragment area two rows light and two
dark, one colour, 2048 pixels 153 levels off. Compared only down, the vertical stripes did the same, and the gradient,
which changes only across, took 4 by 4 and came out up to 3 levels off: over the budget.

@terminal renders/make.out 29-46

Compared past the tile's edge, every tile whose neighbour to the right or below is another quadrant's saw that quadrant's
pixels: 15 flat tiles and 8 of the gradient's at full rate, with the speck's 16 of the flat quadrant's, 10816
invocations instead of 9532. The picture was hardly better: no pixel over the budget in either, the most 1 level off in
both; 3024 pixels off by that level instead of 3456.
And with the sizes written as they are, `(4 << 2) | 4` is 20, which the specification decodes as 2 by 1; the gradient's
`(2 << 2) | 2` is 10, which is 4 by 4, and it came out up to 3 levels off; the stripes' 5 is 2 by 2, which on this frame
happens to cover each stripe exactly, two pixels wide, starting at an even pixel; and the speck's tile, full rate written
as `(1 << 2) | 1`, is 5 too, 2 by 2, and 3 of its pixels came out 204 levels off (line 45). The stripes alone draw right
at the wrong code: there, nothing but the codes says the rule is wrong.

@terminal renders/make.out 47-55

With the loops stopped at 7, so that the tile's last row and last column are never the pixel compared from, every tile's
rate came out as the lesson's but the speck's: its tile took 4 by 4, and the speck was lost, 204 levels off. Inside its
tile, the speck has only two neighbours, the pixel to its left and the pixel above it (the ones to its right and below
are in other tiles). The first pair lies along the tile's row 7, the second down its column 7, and loops that stop at 7
reach neither.

## Step 5 · What the app does {background}

Lesson 58's app, with the previous frame uploaded as Lesson 96 uploads its checker's first level: `previous_frame.png`
into a staging buffer, then into a sampled RGBA8 image. The rate image is 16 by 16 `R8_UINT`, a storage image; one
invocation of the shader for each tile writes it; it is read back and written to `--out` as a 16 by 16 picture whose grey
value is each tile's code. `RunApps` checks a tile of each quadrant, the flat tile at (7, 7), whose neighbours to the
right and below are not flat, and the speck's tile at (5, 2); and that the shader reads with `texelFetch` and writes with
`imageStore`. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| neighbours across only | stage 5, 5 of 6 | the horizontal stripes' tile is 10 |
| neighbours down only | stage 5, 4 of 6 | the gradient's tile and the vertical stripes' are 10 |
| neighbours past the tile's edge | stage 5, 5 of 6 | the tile at (7, 7) is 0 |
| the sizes instead of their logarithms | stage 5, 0 of 6 | the flat tile is 20 |
| the loops stopped at 7: the last row and column of the tile left out | stage 5, 5 of 6 | the speck's tile, (5, 2), is 10 |
| no absolute value: each difference taken as it comes | stage 5, 5 of 6 | the speck's tile, (5, 2), is 10 |
| the luminance as the green channel alone | passes, 6 of 6 | |
| the frame read through the sampler | stage 3, 1 of 2 | `OpImageFetch does not appear in the compiled shader` |
| a linear sampler | passes, 6 of 6 | |
| the rate image `R8_UNORM` | stage 4 | `VUID-vkCmdDispatch-format-07753` |
| the previous frame left in `TRANSFER_DST_OPTIMAL` | stage 4 | `SYNC-HAZARD-READ-AFTER-WRITE` |

The speck is there for two mistakes. First the loops. Without it, the stripes change every two pixels and the gradient by 1 or 2 levels at
every step across, so a tile's first seven rows and columns already hold its largest step: in 0 of the 256 tiles did
the loops stopped at 7 give another step. With it, 1 of 256 does, the speck's tile (`renders/last_row.py`,
`renders/last_row.out`), and the check at (5, 2) reads it. Then the absolute value. Every step this frame depends on is
above 0 when taken as the neighbour less the pixel: the gradient rises to the right, each stripe has a rising edge in
its tile, and a white speck, brighter than its neighbours, would too. So the speck is black: its two differences inside
the tile, the speck less each neighbour, are below 0, and a step taken without the absolute value stays at 0 there.
Two changes pass. A linear sampler, because `texelFetch` reads the texel it names and filters nothing. And other
weights for the luminance: every change in this frame is between greys, or between the flat colour and the black
speck, so the green channel alone gave the same rates; the weights are checked only by reading them. Every other
change fails something.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson102/main.cpp` (new) | Lesson 58's app, the previous frame, the rate image | 7 |
| `apps/lesson102/shader.comp` (new) | the rate decision | 8 |

Given: `README.md` (the assignment), `expected.spec` (the checks), `previous_frame.png`, and `apps/common/ReadPng.hpp`
and `WritePng.hpp`. Run `RunApps.bat 102` (Linux: `./RunApps.sh 102`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 58 app: the previous frame, `previous_frame.png`, uploaded into a sampled image; the
16 by 16 rate image, one texel for each 8 by 8 tile, written by the shader with one invocation a tile; the rates read
back and written to `--out` as a 16 by 16 grey picture whose value at each pixel is that tile's code. It also logs
whether this device offers `VK_KHR_fragment_shading_rate`, the extension that would apply the rates. Its result is the
picture in that file and exit code 0; anything that fails is logged, saying what failed, and ends the program with
another code. Until there is a shader `RunApps` stops before it runs the app (Step 8 writes it), so for now it only has
to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/ReadPng.hpp` and `../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Two images go through one submission, each in the order its users need: the frame is copied in, then read by the
shader; the rates are written by the shader, then copied out. Each hand-over is a transition, which also makes the
next user wait for the last (Lesson 56, Step 10). The rate image is the decision's whole output, one byte a tile in an
unsigned integer format, which is what a shading rate attachment is; so its format must be asked about first, since a
storage image of it is not promised everywhere. The figure is the one submission.

@figure app

@rules
== From your Lesson 58 app
your Lesson 58 app, renamed: the log category `Lesson102`, the program `lesson102`, the title "Variable rate shading", the application name `lesson102`; the option `out` described as "Where to write the rate image", its default `rates.png` | the log and `--help` then say which lesson's app this is, and what the picture is.
kept: the option `out` and the exit codes; the instance with the validation layer on; a device that need not present; the command pool for the graphics queue's family; `Take` and `Fail`; files read from the app's own folder; the group size read from the shader's SPIR-V, and `ValidateDispatch`; the pipeline's [[layout]] with the set's; the host-read barrier and `Invalidate` | Lesson 58, Step 8: the same five stages judge it. The pool: `ImmediateSubmit` submits to the graphics queue (`VUID-vkQueueSubmit2-commandBuffer-03878`); this GPU has one queue family (Lesson 56, Step 8), so that is checked only by reading it.
taken out: Lesson 58's RGBA8 image, its clear and its log line of the groups | the shader writes the rate image, every tile of it (Step 8), and nothing else does.
== The previous frame
`previous_frame.png`, from the app's folder, read with `frgapp::ReadPng`; false is a failure, "Could not read previous_frame.png"; the tiles, its width and its height over 8 | 128 by 128 pixels, 16 by 16 tiles: the checks read a 16 by 16 picture.
a staging buffer of the picture's bytes, transfer source, host-visible, written through its mapping, "Creating the staging buffer"; the previous frame: its size, `VK_FORMAT_R8G8B8A8_UNORM`, sampled and transfer-destination usages, "Creating the previous frame" | Lesson 96's upload: `frgapp::ReadPng` gives 4 bytes a pixel, red, green, blue, alpha, rows top to bottom, which is this format, copied as it is.
a sampler, nearest between texels and between levels; "Creating the sampler" | binding 1 is a combined image sampler (the README's declaration), which needs one. The shader's `texelFetch` reads the texel it names and filters nothing: measured, with a linear sampler all six pass (`renders/variants.out`, lines 243 to 252).
whether `VK_KHR_fragment_shading_rate` is among the extensions `DescribePhysicalDevice` lists for this device; logged at Info as "VK_KHR_fragment_shading_rate: offered by this device" or "not offered by this device" | not checked: the rates are decided on any GPU, and applying them needs the extension. The course's GPU does not offer it (Step 1, `renders/app.out`).
== The rate image
an `ImageBuilder` of 16 by 16, `VK_FORMAT_R8_UINT`, storage and transfer-source usages; `CheckImageSupport` of this device and the builder's description before it is built, its error logged at Error and the program ended with code 1; "Creating the rate image" | an `R8_UINT` storage image is one of Vulkan's extended storage formats, promised only with `shaderStorageImageExtendedFormats`. Vulkan 1.4 requires the feature (the specification's Feature Requirements, read online: the specification installed here is 1.3.275, older than 1.4), and the course's GPU has it (vulkaninfo), so the question is checked only by reading it (Lesson 50, Step 11). The format is what the shader's `r8ui` names: measured, as `R8_UNORM` stage 4 stops on `VUID-vkCmdDispatch-format-07753`, "the numeric type of the image view's format and the Sampled Type operand of the OpTypeImage must match" (lines 253 to 262).
the read-back buffer: 16 × 16 bytes, one a tile, host-cached, transfer destination | the copy writes the rates into it, and the CPU reads them (Lesson 56, Step 8).
== The set and the pipeline
set 0: binding 0 a storage image, the rate image's view, no sampler, `GENERAL`; binding 1 a combined image sampler, the previous frame's view with the sampler, `SHADER_READ_ONLY_OPTIMAL`; both for the compute stage; an allocator with room for one set of one of each | the README's two declarations, the contract with the shader (Step 8).
the pipeline from `shader.comp` in the app's folder, with the set's [[layout]]; the groups `DispatchFor` of 16 × 16 × 1 for the shader's size | one invocation a tile: 2 by 2 groups of 8 by 8.
== The commands
in one `ImmediateSubmit`, "Running the dispatch failed" on failure: the previous frame from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the staging buffer copied into it, the whole image, colour aspect, level 0, layer 0; then to `SHADER_READ_ONLY_OPTIMAL` | the copy names the layout the image is in, and the transition after it makes the shader's reads wait for the copy's writes. Measured: without it, stage 4 stops on `SYNC-HAZARD-READ-AFTER-WRITE` (lines 263 to 273).
then the rate image from `UNDEFINED` to `GENERAL`; the pipeline and the set bound at the compute bind point, the dispatch; the rate image to `TRANSFER_SRC_OPTIMAL`, copied into the read-back buffer, 16 by 16 by 1; the host-read barrier; then `Invalidate`, "Reading the rates back failed" | the shader writes the rates in `GENERAL` (Lesson 56, Step 3), and the copy reads them after its transition, as Lesson 56's did.
the picture: 16 by 16, 4 bytes a pixel, red, green and blue each the tile's code and alpha 255; `frgapp::WritePng` to `--out`, "Could not write the image" | the checks read a tile's code as its grey: rgb(10, 10, 10) for 4 by 4, rgb(5, 5, 5) for 2 by 2, rgb(0, 0, 0) for full rate, each with a tolerance of 0.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 8.

@hint
`frgapp::ReadPng` fills a `frgapp::Picture` (its width, its height, its `rgba` bytes). `DescribePhysicalDevice` (Lesson
10, Step 27) gives the device's extensions as strings; `std::find` looks for one. `CheckImageSupport` (Lesson 50, Step 11) takes
an `ImageDesc`, which a builder gives with `Desc()`: so keep the `ImageBuilder` in a variable, ask, then `Build` it.
`SamplerBuilder` with `Filter::Nearest` and `MipmapMode::Nearest`; `vkCmdCopyBufferToImage` with one
`VkBufferImageCopy`, as Lesson 96's upload.

@pseudo
from your Lesson 58 app: rename to Lesson102 / "lesson102",
    Arguments("lesson102", "Variable rate shading"),
    out: "Where to write the rate image", default "rates.png", 'o'
    take out the RGBA8 image, its clear, its log line; kTile = 8
frame = frgapp::ReadPng(folder / "previous_frame.png"):
    false: Fail("Could not read previous_frame.png")
T = frame.width / kTile, U = frame.height / kTile      (16 x 16)
after the device and the pool:
    offered = DescribePhysicalDevice(physical, VK_NULL_HANDLE).extensions
    log at Info "VK_KHR_fragment_shading_rate: " + "offered" or
        "not offered" + " by this device"
staging: the frame's bytes, TRANSFER_SRC, HostVisible; copy them in
readback: T * U bytes, TRANSFER_DST, HostCached
previous = ImageBuilder: the frame's size, R8G8B8A8_UNORM,
    SAMPLED | TRANSFER_DST; "Creating the previous frame"
rateDesc = ImageBuilder: T x U, R8_UINT, STORAGE | TRANSFER_SRC
if not CheckImageSupport(physical, rateDesc.Desc()):
    log its error at Error; return 1
rates = rateDesc.Build; "Creating the rate image"
sampler = SamplerBuilder: Nearest, mipmap Nearest
layout: AddBinding(0, STORAGE_IMAGE, COMPUTE),
        AddBinding(1, COMBINED_IMAGE_SAMPLER, COMPUTE)
sets: 1 set, 1 STORAGE_IMAGE and 1 COMBINED_IMAGE_SAMPLER a set
DescriptorWriter: WriteImage(0, rates view, VK_NULL_HANDLE, GENERAL,
    STORAGE_IMAGE), WriteImage(1, previous view, the sampler,
    SHADER_READ_ONLY_OPTIMAL, COMBINED_IMAGE_SAMPLER); Update
pipeline as Lesson 58's; groups = DispatchFor({T, U, 1}, local)

ImmediateSubmit, recording:
    previous: UNDEFINED -> TRANSFER_DST_OPTIMAL
    vkCmdCopyBufferToImage(staging, previous, the whole frame)
    previous: TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL
    rates: UNDEFINED -> GENERAL
    bind the pipeline and the set; vkCmdDispatch(groups)
    rates: GENERAL -> TRANSFER_SRC_OPTIMAL
    vkCmdCopyImageToBuffer(rates, readback, T x U x 1)
    RecordHostReadBarrier(COPY, TRANSFER_WRITE)
on failure: Fail("Running the dispatch failed")
Invalidate: Fail("Reading the rates back failed")
pixels: T * U * 4 bytes; each pixel's r, g, b = its tile's code, a 255
WritePng(out, pixels, T, U): Fail("Could not write the image")
return 0

@mine

@seen The shader is not there yet: stage 3 says so.

## Step 8 · The rate decision {think}

@job
`shader.comp`, new, beside `main.cpp`: one invocation for each 8 by 8 tile of the previous frame. Each finds its tile's
step, the largest difference in luminance between two neighbouring pixels of the tile, across or down, and writes the
coarsest rate whose error stays within two levels into the rate image at its tile, in Vulkan's encoding. Its inputs and
output are the README's two declarations, the contract with Step 7's set, so they are given:
`layout(set = 0, binding = 0, r8ui) uniform writeonly uimage2D rateImage;` and
`layout(set = 0, binding = 1) uniform sampler2D previousFrame;`.

@idea
A tile's rate is one decision over its 64 pixels, so one invocation a tile, looping over them. The question to ask of
each pixel is how much it differs from the neighbours that matter: the one to its right and the one below, since those
two cover every pair of neighbours once, and only when the neighbour is in the same tile, since the rate is for this
tile's pixels. The loops run over all eight rows and all eight columns, and each comparison asks whether its neighbour
is still inside; stopping the loops at 7 instead loses the last row's pairs across and the last column's pairs down
(Step 4). The largest difference then picks the rate against Step 2's two limits.

@figure budget

@rules
== The shader's frame
the file `shader.comp`, beside `main.cpp`, `#version 450`; the group 8 by 8 | stage 3 checks `shader.comp`, and the app loads it by that name and reads its group size (Step 7).
the two declarations of the job: the rate image at set 0, binding 0, `r8ui`, `writeonly`, a `uimage2D`; the previous frame at set 0, binding 1, a `sampler2D` | Step 7's set. `r8ui` is the rate image's `R8_UINT`.
the tile: the global invocation [[id]]'s x and y; its pixels the 8 by 8 from the tile times 8 | one invocation a tile.
== The step
a pixel's luminance: its red, green and blue weighted 0.2126, 0.7152 and 0.0722, summed | the README's weights: the step is of luminance, one number a pixel. Checked only by reading it: every change in this frame is between greys, or between the flat colour and the black speck, so other weights give the same rates here. Measured: the green channel alone, all six pass (`renders/variants.out`, lines 233 to 242).
the pixels read with `texelFetch`, at their integer coordinates, level 0 | the step is between exact neighbouring texels; read through the sampler, what comes back depends on its filter and on where the coordinate falls. Stage 3's "The previous frame is read with texelFetch" looks for `OpImageFetch`: measured, read with `textureLod`, stage 3 passes 1 of 2 (Step 5).
every pixel of the tile, all 8 rows and all 8 columns; each compared with the pixel to its right when that one is in the tile, and with the pixel below when that one is | Step 4: across only, the horizontal stripes took 4 by 4, 2048 pixels 153 levels off; down only, the vertical stripes and the gradient (Step 5: 5 of 6 and 4 of 6). Past the tile's edge, 23 tiles more went to full rate, and no pixel came nearer the budget (Step 5: the tile at (7, 7), 5 of 6). The loops stopped at 7, the speck's tile took 4 by 4 and the speck was lost (Step 4; Step 5: 5 of 6).
the step: the largest of those differences, each as an absolute value | how much a pixel can be off depends on the size of the change, not its direction. Measured: without the absolute value, the black speck's tile took 4 by 4, 5 of 6 (lines 205 to 232): the speck is darker than both its neighbours in the tile (Step 5).
== The rate
`kMaxError` = 2.0 / 255.0; 4 by 4 when the step is at most `kMaxError` / 1.5; otherwise 2 by 2 when it is at most `kMaxError` / 0.5; otherwise full rate | Step 2: 1.5 and 0.5 are the farthest a pixel lies from its fragment area's centre at 4 by 4 and at 2 by 2. The checks expect the flat tile 4 by 4 (step 0), the gradient's 2 by 2 (0.0078, between 0.0052 and 0.0157), the stripes' full rate (0.6).
the code: log2 of the width shifted left by 2, ORed with log2 of the height; 10 for 4 by 4, 5 for 2 by 2, 0 for full rate | Step 1's encoding. Measured: the sizes written as they are, 20 for the flat tile, 0 of 6 (Step 5).
one `imageStore` of the code, as a `uvec4`, at the tile | every tile written: nothing else writes the rate image, and what a new image holds is not promised (Lesson 56, Step 9). Stage 3's "The rate is stored with imageStore" looks for `OpImageWrite`.

@checks Stage 3 reads only the shader; with it, the app runs and all six of the picture's checks pass.

@hint
`texelFetch(sampler, ivec2, lod)` returns a `vec4`; `dot` of its `.rgb` with the three weights is the luminance. A small
function for the luminance at a pixel keeps the loop short. `abs` and `max` for the step. `imageStore` into a
`uimage2D` takes a `uvec4`, and `<<` and `|` work on `uint`s (`2u`, `1u`).

@pseudo
#version 450
the group: local size x 8, y 8
the two declarations of the job
kTile = 8; kMaxError = 2.0 / 255.0

Luma(p): dot(texelFetch(previousFrame, p, 0).rgb,
             (0.2126, 0.7152, 0.0722))

main:
    tile = the global invocation id's x and y, as an ivec2
    step = 0.0
    for y from 0 to 7, for x from 0 to 7:
        p = tile * kTile + (x, y); here = Luma(p)
        if x + 1 < kTile: step = max(step, abs(Luma(p + (1, 0)) - here))
        if y + 1 < kTile: step = max(step, abs(Luma(p + (0, 1)) - here))
    rate = 0u                                  (1 x 1)
    if step <= kMaxError / 1.5: rate = (2u << 2) | 2u          (4 x 4)
    else if step <= kMaxError / 0.5: rate = (1u << 2) | 1u     (2 x 2)
    imageStore(rateImage, tile, uvec4(rate))

@mine

@seen

# Run it

## Step 9 · Run it {quick}

```
RunApps.bat 102           # Linux: ./RunApps.sh 102
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all
five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and
passed; that run predates the change of 11 November to the include lines, the speck in `previous_frame.png` and its
check, so it has not been repeated on Windows. The rates were not applied by any GPU here: on a GPU that offers
`VK_KHR_fragment_shading_rate`, the rate image is attached to the pass with a texel size of 8 by 8, one texel a tile,
when the device's minimum and maximum texel sizes allow 8 (Step 1); a device that does not needs tiles of another size.
What it draws is for you to look at.

@box At work
A renderer that shades at variable rates decides the rates from the frame before, as this one does, often with more
inputs: motion, where the eye cannot follow detail, and the distance from the screen's centre. What it checks is the
decision, tile by tile, as `RunApps` does here: the hardware's half is a clamp to the rates the device lists, and differs
from one GPU to the next.
@end

# Where this shows up next

- [Lesson 103](lesson:103) is conservative rasterisation.
