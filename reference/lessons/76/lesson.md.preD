lesson: 76
title: Residency and streaming
emoji: 🗺
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 75, about ten minutes. A colleague's shader reads four colours by address, and from the second on
each comes out of step. Before you open a hint, say how many bytes a `vec3` of an array takes in `std430`.

@fixit 75a

# Before you start

@outcome
Two apps that stream what they draw, on your framework, and `RunApps` checks both. App A surveys a world map far larger
than the memory it is given: one sparse image whose tiles get memory only near a moving camera, within a budget, the
least recently used given up first; its shader asks, pixel by pixel, whether the texel has memory, and draws an
unexplored chart where it has none. App B lays a stained-glass floor whose texture arrives one level a frame, the
smallest first; its shader works out the level each pixel wants and never reads below the finest level that has
arrived. Measured first, on the course's GPU, with Lesson 73's sparse image: what a level with no memory reads as, a
clamp on the level of detail, and the residency code a shader can ask for.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A texture streamed from the small levels up {background}

Lesson 74 chose the level a texture is worth at its size on screen, and which textures to keep. Loading takes time, so
a streamer loads the small levels first: they cost little (Lesson 74, Step 5: level 4 is a 256th of level 0) and they
let the texture be drawn at once, blurred, while its sharper levels come. With Lesson 73's sparse image, the image is
whole from the start and the streamer binds each level as it arrives.

@figure levels

So a frame can ask a texture for a level it does not have yet: close to the camera, level 0, while only 2 and smaller
are bound. Three questions for the shader. What does it get if it reads that level anyway? How does it draw the
sharpest level it has instead? And how does it tell the streamer which level it wanted, so that level is loaded next?

## Step 2 · Measured: a level with no memory {background}

A sparse 256 by 256 texture of 9 levels, levels 2 to 8 bound, one tile each, each filled with a colour of its own,
level k `rgb(20 + 25k, 200, 100 - 10k)`; levels 0 and 1 not bound. A compute shader reads its centre at levels of
detail from 0 to 3.5, two ways: `textureLod`, and `sparseTextureLodARB`, which returns the texel and a code
`sparseTexelsResidentARB` reads as resident or not (GLSL's `GL_ARB_sparse_texture2`, the `shaderResourceResidency`
feature). The sampler blends the two levels around the level of detail (`VK_SAMPLER_MIPMAP_MODE_LINEAR`)
(`renders/measure76.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-22

The program was run again on 13 November, `renders/make.sh` now taking the course's Vulkan 1.4.357 (its loader and its
validation layer): every line the same as the first run's, and `renders/make.out` is that run.

Levels 0 and 1 read as `rgba(0, 0, 0, 0)`: black, and transparent. That is what this GPU gave for levels nothing was
ever written to, not a rule: `residencyNonResidentStrict` is 0 (Lesson 73, Step 2), so what a read of memory that is
not there returns is undefined, and Lesson 73, Step 4 measured a tile without memory read back the blue a copy had put
into it. Between level 1 and level 2, the blend took that 0 for
level 1's share: at 1.5, half of level 2's colour and half see-through; at 1.9, nine tenths of it. The code said not
resident at all of them, and at 2.0 and 3.0 too, whole levels whose memory was there, while 2.1, 2.5 and 3.5 said
resident. The colours at 2.0 and 3.0 were right. The layer said nothing.

## Step 3 · Measured: a clamp on the level of detail {background}

The same texture, the sampler's `minLod` at 2, the first level bound: no read goes below level 2, whatever the shader
asks.

@terminal renders/make.out 23-43

Every colour came from a bound level: level 2 for everything at or below 2. The clamp works. The residency code,
though, still said not resident up to 2.0, the same answers as without the clamp: on this GPU it does not tell what
the clamped read touched. A clamp can also be the shader's own: a `textureLod` at the larger of the level it wants and
`firstResident`, a clamp handed in at or above the sharpest level from which every level to the last is bound (level
2 here), does the same for one texture without a sampler of its own. App B is built on that (Step 5).

## Step 4 · Measured: the nearest level {background}

The sampler taking the nearest level instead (`VK_SAMPLER_MIPMAP_MODE_NEAREST`), no clamp:

@terminal renders/make.out 44-64

One level, so the colour is a level's colour or nothing: levels 0 and 1, black and not resident; from 1.5, level 2,
resident. The code was right at every level of detail asked. Halfway between two levels, the rounding went both ways:
1.5 and 3.5 took the level above, 2.5 the level below. So a check at exactly .5 would test this GPU's rounding, not the
shader.

## Step 5 · Two apps: a map in tiles, a floor in levels {background}

A texture can be partly there in two ways: some of its tiles without memory (Lesson 73), or some of its levels (Steps 2
to 4). The two apps take one each.

**App A, a map in tiles.** A world of 2048 by 2048 texels, `R8G8B8A8_UNORM`: 16 MiB, if every texel had memory. It is
one sparse image of one level, 16 by 16 tiles of 128 by 128 texels, each tile one page of 64 KiB (the tile Lesson 73,
Step 2 measured for this format), and it is given 48 pages, 3 MiB. A camera surveys the map, swinging east and west as
it drifts south, and wants every tile within 176 texels of it. Each frame the app marks the wanted tiles it has as used
by this frame, loads the nearest missing ones, two a frame, makes room for each with Lesson 74's `ChooseEvictions` (the
least recently used first, never a tile a frame in flight uses), unbinds what it evicts and binds what it loads (Lesson
73), and uploads the new tiles' texels through a staging buffer (Lesson 15):

@figure streamer

The whole map is drawn on the 512 by 512 target, one pixel for 4 by 4 texels, and every pixel asks whether its texel
has memory. Not by the colour it reads: Step 2 found a level without memory reading as 0 here, and Lesson 73, Step 4
found a tile without memory reading the blue a copy had left in it. Only the residency code says, and the map has one
level, so the code is asked at level 0 and nothing blends two levels: Step 2's wrong answers at 2.0 and 3.0 came with
that blend. Where the code says no, the shader draws a chart: amber where the camera wants the tile and it waits for
its upload, dark blue elsewhere. Frame 87, the picture the checks read, tile by tile:

@figure tiles

The app logs counts, not tiles. The tiles' histories come from a run of the reference app with one more log line a
frame, the tiles wanted, loaded and evicted (`renders/trace.sh`, its `trace.patch`, and `trace_tiles.py`, which reads
those lines):

@terminal renders/trace.out 1-13

**App B, a floor in levels.** A stained-glass floor going away to the horizon. Its texture is 1024 by 1024 with 11
levels, stored as `R5G6B5_UNORM_PACK16`: two bytes a texel, half of what RGBA8 would have to stream (Lesson 49). The
levels are made on the CPU, each the mean of four texels of the one before (Lesson 29, Step 1), and they arrive one a
frame, the smallest first, each with memory of its own: by frame 8, levels 2 to 10 have arrived, and levels 0 and 1
have no memory. The floor's shader works out the level each pixel wants from how fast its texel position changes
(Lesson 29, Step 7), and reads the texture at the larger of that and the finest level that has arrived: Step 3's clamp,
the shader's own. It never asks the residency code: the app knows which levels it has bound, and hands the shader the
number. A bar of 11 cells in the sky shows which levels have memory.

@figure clamp

The figure is worked out from `FloorUv`, down the middle column, not measured. There, from row 264 down, the floor
wants a level finer than 2; across a whole row the change down grows towards the edges, and every pixel of a row wants
less than 2 only from row 295 down. At frame 8 all of those pixels are drawn from level 2: blurred, never black. Two
frames later level 0 has arrived ("level 0: 4 x 8 tiles, 2048 KiB; levels 0 to 10 resident", `renders/trace.out`) and
the near floor is sharp: the brightness of rows 400 to 511 scatters more, 0.0828 against 0.0733 at frame 8, because the
lead lines are crisp.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). The validation layer was 1.4.357, on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318), through the framework's own messenger: it logs every message and lets the call go on, and stage 4
fails a run whose log has a layer error. Run a18 changes the state after Step 11, not the finished app:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 76 | the residency code asked and its answer ignored | stage 5, 3 of 6 | the chart, waiting, the evicted tile: black |
| a02 | 76 | an evicted tile not unbound | stage 5, 5 of 6 | the evicted tile: another tile's texels |
| a03 | 76 | no limit of uploads a frame | stage 5, 5 of 6 | the waiting tile: loaded |
| a04 | 76 | the device without `shaderResourceResidency` | stage 4 | a validation error at the shader's module |
| a05 | 76 | the map made without `SPARSE_RESIDENCY` | stage 4 | a validation error at the binds, ten times (the layer's limit) |
| a06 | 76 | the map read with `textureLod`, no code | stage 3 | both of the shader's checks |
| a07 | 76 | no `Cleanup` | stage 4 | "2 leaked objects" |
| a17 | 76 | the map [[moved]] from `UNDEFINED` at every upload | passes, 6 of 6 | none |
| a18 | 76 | Step 11's state, the map never [[moved]] before the draw | stage 4 | a validation error at the submission |
| a08 | 74 | a wanted tile not stamped as used by its frame | stage 4, exit code 1 | the app's own check, at frame 82 |
| a09 | 74 | `ChooseEvictions` told 0 frames in flight | passes, 6 of 6 | none |
| a10 | 74 | the budget given in pages, not bytes | stage 5, 3 of 6 | the three of the map: nothing loads |
| a11 | 74 | an evicted tile left in the resident list | stage 4, exit code 1 | the app's own check |
| a12 | 15 | every copy region from the buffer's start | stage 5, 4 of 6 | the kept tile, the staging buffer's part |
| a13 | 15 | a tile's place with x and y swapped | stage 5, 3 of 6 | the three of the map |
| a14 | 15 | the staging buffer a local of `Upload` | stage 4 | validation errors, then a crash |
| a15 | 15 | the staging buffer without transfer-source usage | stage 4 | a validation error at the copy |
| a16 | 15 | the staging buffer made before the tiles are painted | stage 5, 3 of 6 | the three of the map: black |
| b01 | 76 | the floor read at the level it wants, no clamp | stage 5, 3 of 5 | R5G6B5, the near floor: black |
| b02 | 76 | every level at the first frame | stage 5, 4 of 5 | level 1's cell |
| b03 | 76 | the levels bound, never uploaded | stage 5, 2 of 5 | R5G6B5, the near floor, the far floor |
| b04 | 76 | the device without `sparseResidencyImage2D` | stage 4 | a validation error at the image |
| b14 | 76 | each level a frame late | stage 5, 4 of 5 | level 2's cell |
| b05 | 15 | the staging buffer dropped when `Upload` returns | stage 4 | validation errors, then a crash |
| b06 | 29 | the floor read at the clamp alone, no level wanted | stage 5, 4 of 5 | the far floor |
| b07 | 29 | the level from the smaller change, not the larger | stage 5, 4 of 5 | the far floor |
| b08 | 29 | each level one texel of four, not their mean | stage 5, 4 of 5 | the far floor |
| b09 | 29 | ρ as the level, no `log2` | stage 3 | "The level is the change's power of two" |
| b13 | 29 | the sampler on the nearest level, not a blend of two | passes, 5 of 5 | none |
| b15 | 29 | `texture()`: the GPU chooses the level | stage 3 | the two checks of `textureLod` |
| b16 | 29 | the change down alone, no `dFdx` | stage 3 | "The level comes from the change across" |
| b17 | 29 | the change across alone, no `dFdy` | stage 3 | "The level comes from the change down" |
| b10 | 49 | the texels encoded as `B5G6R5`: red and blue swapped | stage 5, 4 of 5 | R5G6B5 |
| b11 | 49 | the texels encoded as `R8G8B8A8`, four bytes | stage 5, 2 of 5 | R5G6B5, the near floor, the far floor |
| b12 | 49 | the image made `R8G8B8A8_UNORM`, its bytes R5G6B5 | stage 4 | a validation error at every copy |

The lessons are those each mistake belongs to: this lesson's (76), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Three mistakes pass, each for a reason measured and said
where the code is written: 0 frames in flight (a09: with 48 pages and at most 14 tiles wanted, the least recently used
tile is never one the frame uses, Step 11), the map [[moved]] from `UNDEFINED` (a17: this GPU kept the texels, Step 12),
and the nearest level (b13: a choice, not a mistake of the specification's, that this floor cannot tell from a blend at
the rows the check reads, Step 16). Two mistakes of Lesson 74's bookkeeping, a08 and a11, are stopped by Lesson 73's
`ValidateTileBindings`, which the app calls before every bind: each puts one tile into a batch twice, which the
validation layer did not report in Lesson 73, Step 7 (1.4.357).

# Part 2 · Where the code goes

## Step 7 · Two apps, five files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/76a/Source/` (new) | `main.cpp`, `Explorer.hpp`, `Explorer.cpp`, `Shaders/map.vert`, `Shaders/map.frag` | 8 to 12 |
| `Apps/76b/Source/` (new) | `main.cpp`, `Glass.hpp`, `Glass.cpp`, `Shaders/floor.vert`, `Shaders/floor.frag` | 13 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, and a block
of code to copy, the world for App A and the glass's first level for App B, which the checks depend on to the texel and
which this lesson is not about) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`,
derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every
frame uses, `ExecuteIteration` records and submits one frame, `Cleanup` gives back what the app made itself, and
`main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 74](lesson:74) (`ChooseEvictions`: what to evict for a load, in a budget, the least recently used
  first, nothing a frame in flight uses) and [Lesson 15](lesson:15) (a staging buffer, and a copy of each tile from its
  own part of it to its own place in the image).
- App B uses [Lesson 29](lesson:29) (each level the mean of four texels of the one before, and the level a pixel wants,
  worked out from both derivatives) and [Lesson 49](lesson:49) (`R5G6B5_UNORM_PACK16`: where each component sits in the
  16 bits, and `EncodeTexel`).

`RunApps 76` runs both apps, App A and then App B, each through the five stages; `RunApps 76a` runs only App A. Run
`RunApps.bat 76a` (Linux: `./RunApps.sh 76a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can stream {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Explorer.hpp` and `Explorer.cpp`. The class
`Apps::Explorer` makes a device that can bind memory to an image a tile at a time and lets a shader ask whether a texel
has memory; each frame, it clears the whole target to the chart's colour and leaves it in the layout the framework
expects. Its input is the command line, which the framework reads; its result, a captured frame of one colour. A GPU
without the three features is not chosen, and a device that cannot be made comes back from `Setup` as an error, which
the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame,
   then `Cleanup` ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can stream.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   logs the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16),
   Step 16) that asks for a queue family that can draw and requires three features: `sparseBinding`, an image made
   with no memory and bound later; `sparseResidencyImage2D`, a 2D image bound a tile at a time; and
   `shaderResourceResidency`, a shader that asks the residency code. Required, each is a must: the framework chooses a
   GPU that has all three ([Lesson 37](lesson:37#step-15), Step 15). The course's GPU has them: Step 2's program asked
   for the same three.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **The chart, then the layout the framework reads.** `vkCmdClearColorImage` fills it with the chart's colour, (0.090,
   0.110, 0.165): until Step 10 draws, the whole map is unexplored. Then the target goes to its `FinalLayout()`, the
   layout the framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Explorer.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Explorer`.
2. `Explorer.hpp`: the class `Explorer`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Explorer.cpp`: the constructor passes the name `"Explorer"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`, then
   `Require()` of each of the three members of `VkPhysicalDeviceFeatures`, `sparseBinding`, `sparseResidencyImage2D`
   and `shaderResourceResidency`; return `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to the chart's colour, red `0.090f`, green `0.110f`, blue `0.165f`, alpha
   `1.f`, over its one level and one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Explorer`, derived from `FRG::Framework::App`, in `Source/Explorer.hpp` and `Source/Explorer.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three features required: `sparseBinding`, `sparseResidencyImage2D`, `shaderResourceResidency` | each is a rule of Vulkan's. Without `sparseBinding`, no image may have `VK_IMAGE_CREATE_SPARSE_BINDING_BIT` (`VUID-VkImageCreateInfo-flags-00969`); without `sparseResidencyImage2D`, no 2D image may have `VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT` (`VUID-VkImageCreateInfo-imageType-00971`); and a shader that asks the residency code declares the SPIR-V capability SparseResidency, which needs `shaderResourceResidency`. Measured, the last left out: the layer reports the shader's module, "SPIR-V Capability SparseResidency was declared, but one of the following requirements is required" (`VUID-VkShaderModuleCreateInfo-pCode-08740`); the framework's messenger lets the call go on, the app runs to frame 87, and stage 4 stops on the error the log counts (run a04).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | "Once per frame: a second Submit is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by ExecuteIteration's caller" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/map.frag`, which Step 10 writes: no check is read until then.

@hint
Lesson 56's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape. `Require` takes a
pointer to a member, `&VkPhysicalDeviceFeatures::sparseBinding`, and returns the set, so the three calls chain after
`GraphicsOperations()`. A `VkClearColorValue` holds its four floats in `float32`; a `VkImageSubresourceRange` of the
colour aspect, level 0, one level, layer 0, one layer, is "the whole target". The trap: `DeviceFeatureSet` cannot be
copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Explorer>(argc, argv)

Explorer(): App("Explorer", "A map far larger than its memory, ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
                  .Require(sparseBinding)
                  .Require(sparseResidencyImage2D)
                  .Require(shaderResourceResidency)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         (0.090, 0.110, 0.165, 1), the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The map: a sparse image with no memory {think}

@job
`Explorer.hpp` and `Explorer.cpp` again: one more step of `Setup`, `"map"`, and `Cleanup`. `"map"` makes the image that
holds the whole world, 2048 by 2048 texels, with no memory at all; asks the device how it is cut into tiles and pages;
logs that; and makes a view of it for the shader. `Cleanup` destroys the view and the image, which are the app's own.
Its result: the image, its [[layout]] of tiles and its view, kept as members, and one line in the log. An image the
device will not make is `VulkanCallFailed`; a device that reports no sparse [[layout]] for it comes back as
`QuerySparseLayout`'s `FeatureUnsupported`.

@idea
1. **Not `ImageBuilder`.** `ImageBuilder`'s `Build` ([Lesson 26](lesson:26#step-19), Step 19) allocates memory for the
   whole image and binds it: 16 MiB, the very thing this app must not spend. A sparse image is made with no memory, and
   bound a tile at a time ([Lesson 73](lesson:73#step-1), Step 1). So the app makes it with `vkCreateImage` itself.
2. **The description, made the usual way.** An `ImageDesc` holds the size, the format, the usage and the flags,
   `SPARSE_BINDING` and `SPARSE_RESIDENCY`; `MakeImageCreateInfo` ([Lesson 26](lesson:26#step-16), Step 16) turns it
   into the `VkImageCreateInfo` that `vkCreateImage` takes. The description is kept: the view needs it.
3. **The device's tiles.** `QuerySparseLayout` ([Lesson 73](lesson:73#step-12), Step 12) asks the device for the image's
   memory requirements and its sparse requirements, and returns them as one `SparseImageLayout`: the tile, the page,
   the memory types, the mip tail, or `FeatureUnsupported`. `TilesInLevel` ([Lesson 73](lesson:73#step-9), Step 9) of
   level 0 says how many tiles across and down: 16 by 16 here.
4. **A view needs no memory.** `ImageView::Create` ([Lesson 48](lesson:48#step-12), Step 12) makes a view of an image
   someone else owns. The image has no memory yet, and it does not need any: the view only describes the image.
5. **The app's own, given back.** The framework destroys what it made; the image is the app's. `Cleanup` runs after the
   last frame, and after a failure too, with the device idle (`Framework/App.hpp`): the view first, then the image.

@plan
1. `Explorer.hpp`: the override `Cleanup`, the function `MakeMap`, and the members: `map_`, a `VkImage`, null at first;
   `mapDesc_`, an `ImageDesc`; `layout_`, a `SparseImageLayout`; `tilesAcross_`, `0u` at first; and `mapView_`, an
   `std::optional` of `Resources::ImageView`.
2. `Explorer.cpp`: a constant `kMapSide`, `2048u`, in an unnamed namespace.
3. `Setup`: a second step, `"map"`, calling `MakeMap()`.
4. `MakeMap`: fill `mapDesc_`: extent 2048 by 2048, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_SAMPLED_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, flags `VK_IMAGE_CREATE_SPARSE_BINDING_BIT` and
   `VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT`, the name `"map"`.
5. `vkCreateImage` of `MakeImageCreateInfo()` of it, into `map_`; anything but `VK_SUCCESS`: return `Failed` with
   `ErrorCode::VulkanCallFailed` and a sentence.
6. `QuerySparseLayout()` of the device, `map_`, the extent and one level, moved into `layout_`; on failure, return it.
7. `tilesAcross_` is the width of `TilesInLevel()` of level 0. Log the map's size, the tile, the tiles across and down,
   and the page in KiB.
8. Return `ImageView::Create()` of the device, `map_`, `mapDesc_` and a default `ImageViewDesc` named `"map"`, moved
   into `mapView_`.
9. `Cleanup`: reset `mapView_`; if `map_` is not null, `vkDestroyImage()` it and set it to null; return success.

@rules
made with `vkCreateImage`, not `ImageBuilder` | `ImageBuilder` binds memory to the whole image (Lesson 26, Step 19), with `vkBindImageMemory`, and of an image with sparse flags "image must not have been created with any sparse memory binding flags" (`VUID-vkBindImageMemory-image-01045`): a sparse image is bound by `vkQueueBindSparse`, a tile at a time. Checked only by reading it: no run here tried.
flags `SPARSE_BINDING` and `SPARSE_RESIDENCY` | `SPARSE_RESIDENCY` is what lets tiles be bound one at a time, and it needs `SPARSE_BINDING` too (`VUID-VkImageCreateInfo-flags-00987`). Measured, `SPARSE_BINDING` alone: the image is made, and the layer reports the binds (`VUID-VkSparseImageMemoryBindInfo-image-02901`), ten times, its limit for one message; the framework's messenger lets each bind go on, and stage 4 stops on the errors the log counts (run a05).
`R8G8B8A8_UNORM`, 2048 by 2048, one level | the world is painted as four bytes a texel, red first (Step 12), and the checks read texels of the whole map at known places (`expected.spec`'s first lines).
usage sampled and transfer destination | the shader samples it (Step 10) and the uploads copy into it (Step 12). Checked only by reading it: no run here left a usage out.
destroyed in `Cleanup`, the view before the image | the framework destroys what it made, not the app's raw handles; `Cleanup` runs once the device is idle, and "All submitted commands that refer to image ... must have completed execution" (`VUID-vkDestroyImage-image-01000`). Measured, no `Cleanup`: the layer reports at the end "VkDevice ... has 2 leaked objects that have not been destroyed" (`VUID-vkDestroyDevice-device-05137`), and stage 4 stops (run a07).

@checks Still stage 3: the shader is Step 10's.

@hint
`Resources::MakeImageCreateInfo` is in `Resources/Image.hpp`, `Resources::ImageView` and `ImageViewDesc` in
`Resources/ImageView.hpp`, and Lesson 73's functions in `GpuMemory/Sparse.hpp`. `Device().Handle()` is the `VkDevice`.
`MakeImageCreateInfo` points into the description: keep `mapDesc_` alive (a member is), not a local.

@pseudo
constants: kMapSide = 2048

Setup: ... "device", then "map": MakeMap()

MakeMap:
    mapDesc_: extent kMapSide x kMapSide, R8G8B8A8_UNORM,
        usage SAMPLED | TRANSFER_DST,
        flags SPARSE_BINDING | SPARSE_RESIDENCY, name "map"
    info = MakeImageCreateInfo(mapDesc_)
    if vkCreateImage(device, info, &map_) != VK_SUCCESS:
        return Failed(VulkanCallFailed, "vkCreateImage of ... failed")
    QuerySparseLayout(Device(), map_, extent, 1).MoveInto(layout_)
        (failure: return it)
    tilesAcross_ = TilesInLevel(layout_, 0).width
    log "the map: 2048 x 2048, tiles of W x H, N x N tiles, P KiB a page"
    return ImageView::Create(Device(), map_, mapDesc_,
                             view named "map").MoveInto(mapView_)

Cleanup:
    mapView_.reset()
    if map_: vkDestroyImage(device, map_); map_ = null
    return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the map is first made at Step 10.

## Step 10 · The shader, its set, its pipeline, and the draw {think}

@job
`Shaders/map.vert` and `Shaders/map.frag`, new, and `Explorer.cpp` again: two more steps of `Setup`, `"set"` and
`"pipeline"`, and a frame that draws. The fragment shader draws the whole map and asks, for each pixel, whether its
texel has memory: where it has, the texel; where it has not, the chart, amber where the camera wants the tile, with the
grid; over it the camera's track so far and the circle of tiles it wants. The set holds the map and a sampler; the
pipeline draws one triangle over the target with a push constant of five numbers. Inputs: Step 9's map and view, and
the frame's number; result: the whole picture, every tile unexplored, since nothing has memory yet. A failure to make
the sampler, the set or the pipeline comes back as it was.

@idea
1. **One triangle over the target.** Three corners, (-1, -1), (-1, 3) and (3, -1), cover the whole target, and uv from 0
   to 1 across it is the map's own coordinate: the whole map on the target, 4 by 4 texels a pixel. The vertex shader
   makes them from `gl_VertexIndex`: no vertex buffer.
2. **Ask, then draw.** `sparseTextureLodARB` (GLSL's `GL_ARB_sparse_texture2`) reads the map at uv, at level 0, the
   map's one level, and returns the code with the texel; `sparseTexelsResidentARB` reads the code. Resident: draw the
   texel. Not: the chart. The colour cannot decide, because what a read without memory returns is not defined (Step
   2: 0 here). With one level, no blend of two levels can make the code wrong (Step 2's 2.0 and 3.0).
3. **Waiting, or unexplored.** A tile without memory is waiting when the camera wants it: the point of the tile nearest
   the camera is inside the circle. The shader works that out the app's way, in map coordinates (texels over 2048), from
   the camera and the radius the app pushes.
4. **The track and the circle.** The camera's path is the app's `CameraAt`, written again in the shader: the distance
   from the pixel to each frame's segment, up to this frame, draws the track; the distance to the circle draws the
   circle. A pixel's width in map coordinates, `fwidth(uv.x)`, makes both one pixel thin at any target size.
5. **The set, the pipeline, the push constant.** A sampler with linear filtering, clamped to the edge (Lesson 26's
   `SamplerBuilder`); a set of one combined image sampler for the fragment stage (Lessons 30 and 31), the map's view in
   `SHADER_READ_ONLY_OPTIMAL`; `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24) with the
   two shaders, the target's format, the set's [[layout]] and a push constant range of the 20-byte `View`.
6. **The map's layout before the draw.** The shader reads the map in `SHADER_READ_ONLY_OPTIMAL`, the layout the set
   names. Until Step 12 uploads into it, nothing has [[moved]] it there: it is [[moved]] from `UNDEFINED` once, and the
   app remembers the layout it is in.

@figure shader_a

@plan
1. `Shaders/map.vert`: GLSL version 450; uv out at location 0; the three corners in a constant array, the corner of
   `gl_VertexIndex` as the position, uv the corner times 0.5 plus 0.5.
2. `Shaders/map.frag`: version 450, the extension `GL_ARB_sparse_texture2` required; the map at set 0, binding 0, a
   `sampler2D`; a `push_constant` block `View` of `camera`, `radius`, `tiles`, `frame`; uv in at location 0; the colour
   out at location 0; the five colours of the README as constants.
3. A function `CameraAt` of the frame, as the README gives it, over 2048; a function `DistanceToSegment` of a point
   and a segment's two ends.
4. `main`: `sparseTextureLodARB()` of the map at uv, level `0.0`, into a texel; if `sparseTexelsResidentARB()` of its
   code, the colour is the texel's; else the waiting colour when the pixel's tile's nearest point to the camera is
   within the radius, the chart otherwise, and on the tile's first pixel column or row, 80 % towards the grid.
5. Then the track (the least distance to every frame's segment so far, 60 % towards the track's colour within a pixel)
   and the circle (towards its colour within 1.5 pixels); alpha 1.
6. `Explorer.hpp`: the struct `View`, public, with `camera` (a `glm::vec2`), `radius`, `tiles`, `frame`; the functions
   `MakeSet` and `MakePipeline`; the members `mapLayout_`, `VK_IMAGE_LAYOUT_UNDEFINED` at first, `sampler_`,
   `setLayout_`, `sets_`, `set_` and `pipeline_`.
7. `Explorer.cpp`: the constant `kWantedRadius`, `176.f`, and the function `CameraAt` of the frame's number, as the
   README gives it; `Setup`: `"set"` and `"pipeline"` after `"map"`.
8. `MakeSet`: `SamplerBuilder` with `Filter::Linear` and `AddressMode::ClampToEdge`; a set [[layout]] of one
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` at binding 0 for the fragment stage; an allocator of one set; the set;
   `DescriptorWriter` writes the map's view and the sampler at binding 0, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
9. `MakePipeline`: `GraphicsPipelineBuilder`, `AddShader()` of both files by `ShaderPath()`, `AddColorAttachment()` of
   `TargetFormat()`, the set's [[layout]], `AddPushConstantRange()` for the fragment stage, offset `0u`, the size of
   `View`; moved into `pipeline_`.
10. `ExecuteIteration`, in place of the clear: the camera, `CameraAt()` of the frame's index; if `mapLayout_` is
    `VK_IMAGE_LAYOUT_UNDEFINED`, move the map to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` and remember it.
11. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `vkCmdBeginRendering()`
    on its view, not loaded, stored; bind the pipeline, the viewport and scissor, the set; push a `View` of the camera
    and the radius over 2048, the tiles across and the frame's number; `vkCmdDraw()` of 3 vertices;
    `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
`map.frag`: the extension `GL_ARB_sparse_texture2`, and the map read with `sparseTextureLodARB` at level 0 | the two stage-3 checks look for `OpImageSparseSampleExplicitLod` and `OpImageSparseTexelsResident`, which `sparseTextureLodARB` and `sparseTexelsResidentARB` compile to. Measured, the map read with `textureLod` and drawn whatever it held: stage 3 stops, both checks failing: neither instruction is in the SPIR-V (run a06).
the texel drawn only when `sparseTexelsResidentARB` says it is resident | the colour of a texel without memory is not defined (Step 2: 0 here, black). Measured, the code asked and its answer ignored: every tile without memory is black, and the checks of the chart, the waiting tile and the evicted tile fail (run a01).
the chart `(0.090, 0.110, 0.165)`, the waiting colour `(0.420, 0.300, 0.090)`, the grid, the track and the circle as the README gives them | the checks read the chart and the waiting colour exactly (23, 28, 42 and 107, 76, 23), at pixels away from the grid, the track and the circle.
the push block: `vec2 camera`, `float radius`, `float tiles`, `float frame`, 20 bytes, the C++ `View` in the same order | the shader finds `camera` at byte 0 and the three floats at 8, 12 and 16, where `glm::vec2` and three floats lie in the C++ struct; another order moves every number. "a push constant range in [[layout]] must match both the shader stage and range" (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`): the range is the fragment stage's, 20 bytes. Checked only by reading it: no run here changed the order.
the map in `SHADER_READ_ONLY_OPTIMAL` when it is drawn | the set names that layout, and the layout an image is in when it is read must be the one its descriptor names (`VUID-vkCmdDraw-imageLayout-00344`, and the layer's `VUID-vkCmdDraw-None-09600`, both rules of 1.4.357's registry, not 1.3.275's). Measured, in Step 11's state, with the map never moved: the layer reports the frame's submission, "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (`VUID-vkCmdDraw-None-09600`); the submission still reaches the queue, `Submit` returns `ValidationFailed`, and the run stops after frame 0: stage 4 (run a18). In the finished app frame 0's upload [[moves]] the map first, so this move never runs; Steps 10 and 11 need it.

@checks

@hint
`fwidth()` of uv's x is one pixel in map coordinates. `fract(uv × tiles)` is where the pixel is inside its tile, from 0
to 1; `floor(uv × tiles)` is which tile. The nearest point of a tile to the camera is `clamp()` of the camera between
the tile's two corners. `vkCmdPushConstants()` takes the pipeline's layout, `pipeline_->Layout()`.
`Resources::SamplerBuilder` is in `Resources/Sampler.hpp`, the descriptor builders in
`Descriptors/DescriptorSetLayout.hpp`, `GraphicsPipelineBuilder` in `Pipelines/GraphicsPipelineBuilder.hpp`.

@pseudo
map.frag:
  CameraAt(f) = (1024 + 760 sin(0.12 f), 250 + 10 f) / 2048
  main:
    pixel = fwidth(uv.x)
    code = sparseTextureLodARB(map, uv, 0.0, texel)
    if sparseTexelsResidentARB(code): c = texel.rgb
    else:
        tile = floor(uv * tiles)
        nearest = clamp(camera, tile / tiles, (tile + 1) / tiles)
        c = distance(nearest, camera) <= radius ? waiting : chart
        if any(fract(uv * tiles) < pixel * tiles): c = mix(c, grid, 0.8)
    track = least DistanceToSegment(uv, CameraAt(f), CameraAt(f + 1)),
            f from 0 below frame
    c = mix(c, trackColour, 0.6 * clamp(1 - track / pixel, 0, 1))
    c = mix(c, ring, clamp(1.5 - |distance(uv, camera) - radius| / pixel,
                           0, 1))
    colour = (c, 1)

ExecuteIteration: begin
    camera = CameraAt(frame.Index())
    if mapLayout_ == UNDEFINED: TransitionImage(map_ -> SHADER_READ_ONLY)
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(target's view, DONT_CARE load, STORE)
    pipeline_->Bind; SetViewportAndScissor; vkCmdBindDescriptorSets
    vkCmdPushConstants(View{camera / 2048, 176 / 2048, tiles, frame})
    vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndRendering
    TransitionImage(target -> FinalLayout()); end; Submit

@mine

@seen Every stage runs now. No tile has memory yet, so every pixel is the chart: amber where the camera wants a tile, all of them waiting, with the track and the circle over it. The three checks that need no memory pass; the three that need the map fail, reading the chart.

## Step 11 · The pages, and the streamer {think}

@job
`Explorer.hpp` and `Explorer.cpp` again: the pages, and each frame's decisions. A fourth step of `Setup`, `"pages"`,
allocates one memory object of `--budget` pages. Each frame, before the draw, `Stream` works out the tiles the camera
wants, marks the resident ones as used, loads at most `--uploads` missing ones, nearest first, evicting what
`ChooseEvictions` says for each, checks every bind and unbind of the frame, makes them in one batch, and logs the
frame. Inputs: the frame's number and the camera; results: the tiles bound, the list of the tiles loaded (Step 12
uploads them), one log line. A budget or uploads of 0 is `InvalidArgument`; a bind the check refuses is
`InvalidArgument` with its sentence; a failed bind comes back as `BindSparse` returned it.

@idea
1. **The pages: one memory object, cut into pages.** `budget × pageBytes` bytes of the lowest memory type the
   [[layout]]'s `memoryTypeBits` allows; page k starts at `k × pageBytes`, a multiple of the page, as a tile's bind
   needs (`VUID-VkSparseImageMemoryBind-memory-01105`, Lesson 73, Step 6). A list of free pages, and for each tile the
   page it has while it is resident.
2. **Wanted: the circle's tiles, nearest first.** Every tile whose point nearest the camera is within 176 texels; in
   order of the distance from the camera to the tile's middle, then the lower [[id]], so that the same frame always
   loads the same tiles.
3. **Used: the frame stamps its tiles.** Every resident tile the camera wants gets this frame's number as its
   `lastUsedFrame`. That stamp is what makes "least recently used" mean something: a tile the camera keeps seeing
   stays young, however long ago it was loaded.
4. **Room, decided first.** For each missing tile, `ChooseEvictions` ([Lesson 74](lesson:74#step-8), Step 8) is given
   the resident tiles, the budget in bytes, one page's bytes, the frame and 1 frame in flight (the framework waits for
   each frame's fence before the next: [Lesson 74](lesson:74#step-4), Step 4). It answers whether the load fits and
   what to evict: the least recently used first, never a tile this frame uses. If it does not fit, the frame loads no
   more.
5. **Unbind, then bind.** Each tile it lists leaves the resident list, gives its page back, and is unbound: a bind to
   no memory, `MakeTileBind` with a null memory ([Lesson 73](lesson:73#step-10), Step 10). The new tile takes a free
   page and is bound to it. A tile only taken out of the list would still point at a page another tile now uses.
6. **Checked, then made, in one batch.** `ValidateTileBindings` ([Lesson 73](lesson:73#step-11), Step 11) of the
   frame's binds and unbinds, in the pages' memory: each sentence it returns is a mistake the layer may not report
   (Lesson 73, Step 7, with the layer 1.4.357). Then one `BindSparse` ([Lesson 73](lesson:73#step-13), Step 13), which
   waits for its fence: the tiles have their memory when it returns, before the frame is recorded further.

@figure streamer

@plan
1. `Explorer.hpp`: the functions `MakePages`, `WantedTiles` (const, of a `glm::vec2` camera, returning the [[ids]]),
   `IsResident` (const, of an [[id]]), and `Stream` (of the frame's number and the camera, returning a `Result` of the
   [[ids]] loaded); the options `budget_` (`48u`) and `uploads_` (`2u`); the members `pages_` (a `VkDeviceMemory`,
   null), `freePages_` (offsets), `resident_` (a vector of `GpuMemory::Streamable`) and `pageOf_` (an offset for each
   tile).
2. `Explorer.cpp`: the constant `kFramesInFlight`, `1u`; in the constructor, `AddOption()` of `"budget"` and
   `"uploads"`; `Setup`: `"pages"` after `"map"`.
3. `MakePages`: a budget or uploads below 1: `Failed` with `ErrorCode::InvalidArgument`. Allocate the budget times
   `pageBytes` bytes, memory type `std::countr_zero()` of `memoryTypeBits`; else `VulkanCallFailed`. Push the page
   offsets onto `freePages_` from the last to the first, so the first is taken first; `pageOf_` one entry a tile; log
   the budget.
4. `WantedTiles`: for every tile, its corner in texels; the camera clamped between the corner and the corner plus the
   tile is the nearest point; within `kWantedRadius`: keep the pair of the distance to the tile's middle and the [[id]].
   Sort; return the [[ids]].
5. `Stream`: the wanted [[ids]]; every resident item whose [[id]] is wanted gets `lastUsedFrame` = the frame.
6. For each wanted [[id]] not resident, until `uploads_` are loaded: `ChooseEvictions()` of `resident_`, the budget
   times `pageBytes`, `pageBytes`, the frame, `kFramesInFlight`; not `fits`: stop. Each victim: erase it from
   `resident_`, push its page onto `freePages_`, add a `TileBinding` with no offset and `MakeTileBind()` with
   `VK_NULL_HANDLE`.
7. Then pop a free page; push a `Streamable` of the [[id]], `pageBytes`, priority `0.f` and the frame; record the page
   in `pageOf_`; add its `TileBinding` and `MakeTileBind()` to `pages_` at that page; remember the [[id]] as loaded.
8. `ValidateTileBindings()` of the frame's list in the budget times `pageBytes` bytes, without aliasing: the first
   sentence, if any, as `InvalidArgument`. Then `BindSparse()` of `map_` and the binds, no tail; its error as it is.
9. Log the frame's line, as the README gives it: the tiles wanted, loaded, evicted, waiting and resident; return the
   loaded [[ids]].
10. `ExecuteIteration`: after the camera, `Stream()` of the frame's index and the camera, moved into a vector; on
    failure return it. `Cleanup`: free `pages_` after the image.

@rules
the budget and the load in bytes: `budget × pageBytes`, and `pageBytes` | `ChooseEvictions` compares bytes. Measured, the budget given as 48 (pages, read as bytes): a page can never fit, nothing ever loads, and every tile the camera wants stays waiting: the check of the kept tiles fails (run a10).
each frame, every resident tile the camera wants stamped with the frame, before the loads | "least recently used" is by `lastUsedFrame`, and a tile the frame uses is in flight, never evicted. Measured, never stamped (each keeps the frame it was loaded): at frame 82 a tile the camera still wanted was the oldest loaded, so it was evicted, then loaded again as wanted, in the same batch; `ValidateTileBindings` refused it, "listed more than once", and the run stopped, exit code 1 (run a08).
`ChooseEvictions` told 1 frame in flight | the framework waits for each frame's fence before the next (Lesson 74, Step 4). Measured, told 0: every check passes, and the log of frame 87 is the same (run a09): the budget, 48, is far larger than the 14 tiles a frame wants at most, so the least recently used tile is never one this frame uses. Checked only by reading it.
an evicted tile taken out of the resident list | Measured, left in: `ChooseEvictions` chose it again later, and its tile was listed twice in a batch; `ValidateTileBindings` refused it and the run stopped (run a11).
an evicted tile unbound, in the same batch as the new binds | Lesson 73, Step 5 measured two tiles on one page reading the same texels. Measured, not unbound: the evicted tiles keep their binding, and the page the new tile takes shows in both: the tile used longest ago shows another tile's texels, and its check fails (run a02).
`ValidateTileBindings` before `BindSparse`, each sentence a failure | of seven broken binds the layer reported four (1.4.357, Lesson 73, Step 7); runs a08 and a11 show it stopping mistakes the layer did not report.
at most `--uploads` tiles a frame, nearest first | the checks read frame 87, where two tiles wait. Measured, no limit: nothing waits, and the waiting tile's check fails (run a03).

@checks

@hint
`GpuMemory::ChooseEvictions` and `Streamable` are in `GpuMemory/Streaming.hpp`. `std::erase_if` takes a vector and a
test; `std::sort` of pairs sorts by the first, then the second. A function that returns a `Result` of a vector returns a
failure as `Failed(...).GetError()` (an `Error` converts to any `Result`). `MakeTileBind` takes a `TileCoord` of x, y
and level 0.

@pseudo
MakePages:
    if budget_ < 1 or uploads_ < 1: return Failed(InvalidArgument, ...)
    allocate budget_ * pageBytes, type countr_zero(memoryTypeBits)
    freePages_ = (budget_ - 1) * pageBytes, ..., pageBytes, 0
    pageOf_ = one 0 a tile; log "the budget: 48 pages, 3072 KiB"

WantedTiles(camera): for each tile (tx, ty):
    corner = (tx, ty) * side; nearest = clamp(camera, corner, corner + side)
    if length(camera - nearest) <= 176:
        keep (length(camera - (corner + side / 2)), ty * 16 + tx)
    sort; return the ids

Stream(frame, camera):
    wanted = WantedTiles(camera)
    for r in resident_: if r.id in wanted: r.lastUsedFrame = frame
    for id in wanted, not IsResident(id):
        if loaded.size() == uploads_: break
        room = ChooseEvictions(resident_, pageBytes * budget_,
                               pageBytes, frame, 1)
        if not room.fits: break
        for victim in room.evict:
            erase victim from resident_; freePages_ += pageOf_[victim]
            plan += {tile of victim, no offset}
            binds += MakeTileBind(layout_, tile, VK_NULL_HANDLE, 0)
        page = freePages_.pop_back()
        resident_ += {id, pageBytes, 0, frame}; pageOf_[id] = page
        plan += {tile, page}; binds += MakeTileBind(..., pages_, page)
        loaded += id
    problems = ValidateTileBindings(layout_, plan, pageBytes * budget_,
                                    false)
    if problems: return Failed(InvalidArgument, problems[0]).GetError()
    BindSparse(Device(), map_, binds, {}) (failure: its error)
    log the frame; return loaded

@mine

@seen The 48 resident tiles are black: bound, so the code says resident, but no texel has been uploaded, and their pages read 0 here. Tile (1, 7) waits in amber, as it will in the finished app; the map's three checks still fail, reading black.

## Step 12 · The uploads {think}

@job
`Explorer.hpp` and `Explorer.cpp` again: the tiles loaded this frame get their texels. `Upload` paints each loaded tile
on the CPU with the README's world, one after another into one staging buffer, and records one copy region a tile into
the frame's command buffer, between the map's two layout [[moves]]. The staging buffer is kept as a member until the
next frame. The option `--seed` chooses the world. Inputs: the loaded [[ids]] and the frame's command buffer; result:
the frame's copies recorded. Nothing loaded: nothing recorded. A staging buffer that cannot be made comes back as it
was.

@idea
1. **The world, given.** `PaintTile` and the functions under it (the README's block) paint a tile's 128 by 128 texels
   from the world's height: value noise, coloured from water to snow, lit from the north-west. Copied as they are,
   they make the texels the checks expect.
2. **One staging buffer for the frame's tiles.** Tile i of the frame's loads takes the texels from `i × 128 × 128` on,
   so its bytes start at `i × 64 KiB`. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible
   buffer of the data given, with the usage given, and copies the data in when it makes it: so the tiles are painted
   first.
3. **One copy region a tile.** Each region names where its bytes start in the buffer (`bufferOffset`) and where the
   tile goes in the image: its corner in texels, `imageOffset`, and a whole tile, `imageExtent`. Rows packed tight:
   `bufferRowLength` and `bufferImageHeight` 0.
4. **The map's layout, around the copy.** A copy writes in `TRANSFER_DST_OPTIMAL`, the shader reads in
   `SHADER_READ_ONLY_OPTIMAL`. The map goes from the layout the app remembers to the first, then to the second. From
   the second frame on that is `SHADER_READ_ONLY_OPTIMAL`, not `UNDEFINED`: an image [[moved]] from `UNDEFINED` may lose
   what it held, every tile uploaded before.
5. **How long a staging buffer lives.** The copy runs when the frame runs, after `ExecuteIteration` returns: a buffer
   destroyed at the end of `Upload` would be gone before the GPU read it ([Lesson 15](lesson:15#step-6), Step 6). Kept
   as a member, it is replaced at the next frame's upload, after the framework has waited for this frame's fence.
   That holds because the app keeps the framework's one frame in flight; an app that asks for more
   (`SetFramesInFlight`, [Lesson 37](lesson:37#step-19), Step 19) keeps such data once per slot, picked by
   `frame.Slot()`.

@plan
1. `Explorer.hpp`: the function `Upload` (of a span of [[ids]] and the command buffer); the option `seed_` (`76u`); the
   member `staging_`, an `std::optional` of `Resources::Buffer`.
2. `Explorer.cpp`: the README's world block in the unnamed namespace; `AddOption()` of `"seed"`.
3. `Upload`: nothing loaded, return success. Else a vector of `uint32_t`, 128 by 128 texels a tile; for each loaded
   tile i, `PaintTile()` of its x, y, the side, the seed and the span of its part.
4. For each, a `VkBufferImageCopy`: `bufferOffset` i times a tile's bytes; colour aspect, level 0, layer 0, one layer;
   `imageOffset` the tile's x and y times 128, z 0; `imageExtent` 128 by 128 by 1.
5. `HostBuffer()` of the texels with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`, named `"staging"`, moved into `staging_`; on
   failure, return it.
6. The map from `mapLayout_` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdCopyBufferToImage()` from the staging
   buffer to the map, every region; the map to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, remembered in `mapLayout_`.
7. `ExecuteIteration`: after `Stream`, `Upload()` of the loaded [[ids]] and the command buffer; on failure, return it.

@rules
the world copied from the README, as it is | the checks read the world's colours at five places, to within 3: a world painted another way fails them.
the texels painted before `HostBuffer` | `HostBuffer` copies the data when it makes the buffer (Lesson 15, Step 19). Measured, the buffer made first: the buffer holds the zeros the vector had when it was made: every tile is black, and the three checks of the map fail (run a16).
tile i's region from `i × 128 × 128 × 4` bytes into the buffer | Measured, every region from 0: each tile of a frame shows the frame's first tile, and the check of the second tile of frame 74 fails (run a12).
the region at the tile's corner, `(tx × 128, ty × 128)`, a whole tile | Measured, x and y swapped: tiles land at each other's places, some on tiles with no memory, where the copy writes nothing anyone reads, and the check of tile (7, 8) fails (run a13).
the staging buffer with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT` | "srcBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdCopyBufferToImage-srcBuffer-00174`). Measured, storage usage instead: the layer reports the copy, `VUID-vkCmdCopyBufferToImage-srcBuffer-00174`, ten times, its limit for one message; the copies are recorded all the same, the app runs to frame 87, and stage 4 stops on the errors the log counts (run a15).
the staging buffer kept until the frame has run | Lesson 15, Step 6. Measured, a local of `Upload`: the layer says the frame's command buffer is "in an invalid state" because "VkBuffer ... [staging] was destroyed", then the app crashes, exit code 139: stage 4 stops (run a14).
the map moved from the layout it is in, then to `SHADER_READ_ONLY_OPTIMAL` | the copy names `TRANSFER_DST_OPTIMAL` and the set names `SHADER_READ_ONLY_OPTIMAL` (`VUID-vkCmdCopyBufferToImage-dstImageLayout-00180`, and Step 10's rule). From `UNDEFINED` at every upload, what the image held may be lost: measured, on this GPU it was not, every check passed (run a17), so it is checked only by reading it.

@checks

@hint
`Resources::HostBuffer` has a form that takes a `std::span` of any plain type: `std::span<const uint32_t>(texels)`.
`std::span(texels).subspan(i × size, size)` is tile i's part. `vkCmdCopyBufferToImage` takes the regions as a count
and a pointer. The world needs `glm`.

@pseudo
Upload(loaded, cb):
    if loaded is empty: return Ok()
    texels = loaded.size() * 128 * 128 uint32_t
    for i, id in loaded:
        tx = id % 16, ty = id / 16
        PaintTile(tx, ty, 128, seed_, texels from i * 128 * 128)
        copies += {bufferOffset = i * 128 * 128 * 4,
                   {COLOR, level 0, layer 0, 1 layer},
                   imageOffset = (tx * 128, ty * 128, 0),
                   imageExtent = (128, 128, 1)}
    HostBuffer(Device(), Allocator(), span(texels), TRANSFER_SRC,
               "staging").MoveInto(staging_)       (failure: return it)
    TransitionImage(cb, map_, mapLayout_ -> TRANSFER_DST)
    vkCmdCopyBufferToImage(cb, staging_, map_, TRANSFER_DST, copies)
    TransitionImage(cb, map_, TRANSFER_DST -> SHADER_READ_ONLY)
    mapLayout_ = SHADER_READ_ONLY
    return Ok()

ExecuteIteration: ... loaded = Stream(...); Upload(loaded, cb) ...

@mine

@seen

## Step 13 · App B: the app, and a device for sparse levels {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Glass.hpp` and `Glass.cpp`. The class
`Apps::Glass` makes a device that can bind memory to an image a tile at a time and, each frame, clears the whole target
to the colour of the horizon. Input: the command line; result: a captured frame of one colour. A GPU without the two
features is not chosen; a device that cannot be made comes back from `Setup` as an error, logged by the framework,
exit code 1.

@idea
1. **The same start as App A.** The class, one line of `main`, `Setup` as named steps, a frame that begins, [[moves]]
   the target, clears it, [[moves]] it to `FinalLayout()` and submits once: Step 8's shape, with another name and
   another colour.
2. **Two features, not three.** `sparseBinding` and `sparseResidencyImage2D`: the texture is made with no memory and
   bound a level at a time. Not `shaderResourceResidency`: this shader never asks the residency code. The app binds
   the levels, so it knows which have memory, and tells the shader (Step 16).

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Glass.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Glass`.
2. `Glass.hpp`: the class `Glass`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup` and `ExecuteIteration`.
3. `Glass.cpp`: the constructor passes `"Glass"` and a one-line brief to `App`. `Setup`: `RunSteps` of `"device"`: a
   `DeviceFeatureSet` with `GraphicsOperations()` and `Require()` of `sparseBinding` and `sparseResidencyImage2D`;
   `CreateDevice` of it, moved in.
4. `ExecuteIteration`: begin; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`;
   clear it to `0.86f`, `0.80f`, `0.70f`, alpha `1.f`; to `FinalLayout()`; end; return the frame's `Submit()`.

@rules
the class `Apps::Glass` in `Source/Glass.hpp` and `Source/Glass.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` (stage 2), and the README asks for these names.
`sparseBinding` and `sparseResidencyImage2D` required | without them no image may have the sparse flags Step 15 gives it (`VUID-VkImageCreateInfo-flags-00969`, `VUID-VkImageCreateInfo-imageType-00971`). Measured, `sparseResidencyImage2D` left out: the layer reports the image, `VUID-VkImageCreateInfo-imageType-00971`; the image is made all the same, the levels arrive, and stage 4 stops on the error the log counts (run b04).
the target cleared from `TRANSFER_DST_OPTIMAL`, then left in `FinalLayout()`; one `Submit` | as in Step 8.

@checks Stage 3 first looks for `Source/Shaders/floor.frag`, which Step 16 writes.

@hint
Step 8 is the model, line for line; only the names, the features and the colour change.

@pseudo
main(argc, argv): return Run<Apps::Glass>(argc, argv)

Glass(): App("Glass", "A stained-glass floor whose texture streams in, ...")
Setup: RunSteps("Setup", { "device": features.GraphicsOperations()
           .Require(sparseBinding).Require(sparseResidencyImage2D);
           return CreateDevice(move(features)) })
ExecuteIteration: as Step 8's, the clear colour (0.86, 0.80, 0.70, 1)

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/floor.frag`, Step 16's.

## Step 14 · The levels, on the CPU {think}

@job
`Glass.hpp` and `Glass.cpp` again: a second step of `Setup`, `"levels"`, and the option `--seed`. It paints the glass's
level 0 with the README's `PaintGlass`, makes each smaller level from the one before, every texel the mean of the four
it covers, and encodes every texel of every level as the texture stores it, `R5G6B5_UNORM_PACK16`, two bytes. Result:
eleven byte arrays, kept as a member until they are uploaded, and one log line with their size. A texel the encoder
refuses comes back as `EncodeTexel`'s error.

@idea
1. **Level 0, given.** `PaintGlass` (the README's block) paints 1024 by 1024 colours from 0 to 1: 64 cells of glass,
   lead between them, from a seed. Copied as it is, it makes the colours the checks expect.
2. **Each level from the one before, a mean of four.** Level k's texel (x, y) covers level k - 1's texels (2x, 2y),
   (2x + 1, 2y), (2x, 2y + 1) and (2x + 1, 2y + 1); their mean is what a pixel that covers all four should see. That is
   the chain [Lesson 29](lesson:29#step-1), Step 1 builds, here on the CPU: the levels arrive one at a time, so each
   must be ready before the texture is. Down to level 10, 1 by 1, the mean of the whole glass.
3. **Encoded as the format stores it.** `R5G6B5_UNORM_PACK16` is one 16-bit word a texel: red in its top 5 bits, green
   in the middle 6, blue in the low 5, "the first component specified in the name of the format is in the
   most-significant bits" ([Lesson 49](lesson:49#step-2), Step 2), each a normalized number of its bits (Lesson 49, Step
   3). `EncodeTexel` ([Lesson 49](lesson:49#step-13), Step 13) does all of that for one texel, given the format and four
   numbers, and returns its bytes, or an error for a format it does not cover.
4. **Why two bytes.** The whole chain is 2730 KiB as R5G6B5 and would be twice that as RGBA8: every level that streams
   in costs half. The price is precision, 32 steps of red and blue, 64 of green, and the glass's colours were chosen as
   a designer writes them: the checks expect each rounded to those steps.

@plan
1. `Glass.hpp`: the function `PaintLevels`; the option `seed_`, `76u`; the member `encoded_`, a vector of eleven byte
   vectors.
2. `Glass.cpp`: in an unnamed namespace, `kSide` (`1024u`), `kLevels` (`11u`), `kFormat`
   (`VK_FORMAT_R5G6B5_UNORM_PACK16`), then the README's block (`kCells`, `kLead`, `kGlass`, `kLeadColour`, `Rgb`,
   `HexToRgb`, `PaintGlass`); `AddOption()` of `"seed"`; `Setup`: `"levels"` after `"device"`.
3. `PaintLevels`: eleven vectors of `Rgb`; the first is `PaintGlass()` of the seed.
4. For each level from 1 to 10: its side is 1024 halved that many times; each texel the sum of the four texels of the
   level before at twice its x and y, plus 0 or 1 each, over 4, channel by channel.
5. For each level, each texel: `EncodeTexel()` of `kFormat` and a `TexelValue` of its red, green, blue and alpha 1; on
   failure return the error; append the bytes to that level's vector.
6. Log the levels, the size of level 0 and the total in KiB; return success.

@rules
level 0 from the README's `PaintGlass`, as it is | the checks read the glass's colours: another glass fails them.
each level the mean of four texels of the one before | Lesson 29, Step 1. Measured, one texel of the four instead: the coarse levels are no longer the means of the glass, the far floor flickers from pixel to pixel, and its check fails (run b08).
every texel encoded by `EncodeTexel` for `VK_FORMAT_R5G6B5_UNORM_PACK16` | the image is that format (Step 15), and the copy [[moves]] bytes, not colours. Measured, the bytes of `B5G6R5`: red and blue change places, and the glass's colour check fails (run b10). Measured, the bytes of `R8G8B8A8_UNORM`, four a texel: the copy still takes two bytes a texel, so each level gets the first half of its bytes, two 16-bit words from every RGBA8 texel: the colours are nonsense, and three checks fail (run b11).
two bytes a texel, eleven levels, from 1024 by 1024 | the log says `2730 KiB as R5G6B5` (`renders/trace.out`, the reference's run at `--frames 9`): 1 398 101 texels, 2 796 202 bytes. Checked only by reading it: no run here changed the size.

@checks Still stage 3.

@hint
`Formats::EncodeTexel` and `TexelValue` are in `Formats/Formats.hpp`; a `TexelValue` is four doubles, red, green, blue,
alpha. `EncodeTexel` returns a `Result` of a byte vector: `MoveInto` a local, then insert it at the end of the level's
vector. A level's side: `kSide >> level`.

@pseudo
PaintLevels:
    levels[0] = PaintGlass(seed_)
    for level from 1 below 11:
        from = 1024 >> (level - 1), to = 1024 >> level
        for each (x, y) below to:
            levels[level][y * to + x] = mean of levels[level - 1] at
                (2x, 2y), (2x + 1, 2y), (2x, 2y + 1), (2x + 1, 2y + 1)
    for each level, each texel t:
        bytes = EncodeTexel(R5G6B5_UNORM_PACK16, (t.r, t.g, t.b, 1))
            (failure: return it)
        encoded_[level] += bytes
    log "the glass: 11 levels from 1024 x 1024, N KiB as R5G6B5"

@mine

@seen Still stage 3.

## Step 15 · The texture, with no memory {quick}

@job
`Glass.hpp` and `Glass.cpp` again: a third step of `Setup`, `"texture"`, and `Cleanup`. It makes the texture, 1024 by
1024, eleven levels, `R5G6B5_UNORM_PACK16`, with no memory; asks the device for its tiles and its mip tail; logs them;
makes a view of every level. `Cleanup` destroys the view and the image. As Step 9, with levels where App A had one.

@idea
1. **Step 9's image, with eleven levels.** `vkCreateImage` of `MakeImageCreateInfo` of an `ImageDesc` with the two
   sparse flags; `QuerySparseLayout` with eleven levels.
2. **What the device says.** Here a tile of this 16-bit format is 256 by 128 texels, 64 KiB: level 0 is 4 by 8 tiles,
   level 1 2 by 4, level 2 1 by 2, and every level from 3 to 10, smaller than a tile, has one tile of its own, 50 in
   all. No mip tail: "mip tail from level 11", past the last. All of that is what the reference app logged
   (`renders/trace.out`). Another GPU may put its small levels in a tail, bound whole (Step 17).
3. **Nothing has memory yet.** The finest level with memory starts as 11, one past the last: none.
4. **A view of every level.** The shader reads any level from 0 to 10 (`ImageViewDesc`'s range: level 0, eleven
   levels); the view needs no memory.

@plan
1. `Glass.hpp`: `Cleanup`, `MakeTexture`, and the members `texture_` (a `VkImage`, null), `textureDesc_`, `layout_`,
   `textureView_` (an `std::optional` of `ImageView`), `firstResident_` (`0u`).
2. `Setup`: `"texture"` after `"levels"`.
3. `MakeTexture`: `textureDesc_`: extent 1024 by 1024, `kFormat`, `kLevels` levels, usage sampled and transfer
   destination, flags `VK_IMAGE_CREATE_SPARSE_BINDING_BIT` and `VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT`, the name
   `"glass"`. `vkCreateImage()` of `MakeImageCreateInfo()` of it; else `VulkanCallFailed`.
4. `QuerySparseLayout()` of the device, the image, the extent and `kLevels`, into `layout_`; on failure return it.
   `firstResident_` = `kLevels`. Log the size, the levels, the tile, `TileCount()` and where the mip tail starts.
5. Return `ImageView::Create()` with an `ImageViewDesc` whose range is the colour aspect, level 0, `kLevels` levels,
   layer 0, one layer, named `"glass"`, moved into `textureView_`.
6. `Cleanup`: reset the view; destroy the image if there is one, and set it to null; return success.

@rules
flags `SPARSE_BINDING` and `SPARSE_RESIDENCY`, made with `vkCreateImage` | Step 9's reasons: a sparse image is bound a tile at a time, never with `vkBindImageMemory` ("image must not have been created with any sparse memory binding flags", `VUID-vkBindImageMemory-image-01045`).
the view of all eleven levels | the shader reads every level the clamp allows, down to level 0 once it has arrived. A view's levels start at its range's first level ([Lesson 48](lesson:48#step-5), Step 5, the view range), so a view from level 2 would make the view's level 0 the image's level 2, and every read two levels coarser than the shader asked: checked only by reading it.
`firstResident_` at 11 until a level arrives | the shader's clamp and the bar read it (Step 16): 11 is "no level has memory".
destroyed in `Cleanup` | Step 9's reason.

@checks Still stage 3.

@hint
Step 9 is the model. `ImageViewDesc`'s `range` is a `VkImageSubresourceRange`: aspect, base level, level count, base
layer, layer count. `GpuMemory::TileCount` is in `GpuMemory/Sparse.hpp`.

@pseudo
MakeTexture:
    textureDesc_: 1024 x 1024, R5G6B5_UNORM_PACK16, 11 levels,
        SAMPLED | TRANSFER_DST, SPARSE_BINDING | SPARSE_RESIDENCY
    vkCreateImage(MakeImageCreateInfo(textureDesc_)) into texture_
        (not VK_SUCCESS: Failed(VulkanCallFailed, ...))
    QuerySparseLayout(Device(), texture_, extent, 11).MoveInto(layout_)
    firstResident_ = 11
    log "the texture: 1024 x 1024, 11 levels, tiles of W x H, N tiles,
         mip tail from level T"
    return ImageView::Create(... range {COLOR, 0, 11, 0, 1} ...)
Cleanup: textureView_.reset(); vkDestroyImage(texture_); Ok()

@mine

@seen Still stage 3: the texture is first made at Step 16.

## Step 16 · The floor's shader, its set, its pipeline, and the draw {think}

@job
`Shaders/floor.vert` and `Shaders/floor.frag`, new, and `Glass.cpp` again: `"set"` and `"pipeline"`, and a frame that
draws. The fragment shader draws a floor going away to the horizon under a sky. For each pixel of the floor it works out
the level of detail the floor wants there, and reads the texture at the larger of that and the finest level with
memory, which the app pushes; at the top, a bar of eleven cells shows which levels have memory. Inputs: Step 15's
texture and view, and the finest level with memory; result: the picture, a black floor for now: nothing has memory
yet.

@idea
1. **The floor, every pixel.** One triangle over the target, as App A's. Each pixel's floor coordinate comes from a
   floor in perspective: the further below the horizon, the nearer the floor. Above the horizon the distance is held,
   so every pixel, sky too, has a coordinate: derivatives need the whole quad ([Lesson 29](lesson:29#step-8), Step 8).
2. **The level it wants.** The coordinate times the texture's size, `textureSize` of level 0, is the position in
   texels of level 0. `dFdx` and `dFdy` give how far it [[moves]] to the next pixel across and down; the larger of the
   two lengths is ρ, and the level is log2 ρ ([Lesson 29](lesson:29#step-2), Steps 2 and 7). Near the bottom it is
   about 0: a texel a pixel. Towards the horizon it grows.
3. **The level it gets.** `textureLod` at the larger of the level wanted and `firstResident`: the clamp of Step 3, the
   shader's own. No read goes below the finest level with memory, so nothing without memory is read: a level without
   memory reads as 0 here (Step 2), black, and as anything at all elsewhere. `texture()` would let the GPU choose the
   level, and nothing would clamp it.
4. **The bar.** Eleven cells along the top, level 0 on the left: lit where the level has memory, the cell's number at
   or past `firstResident`. The checks read two of its cells: a count made visible.
5. **The push constant.** Two floats, `firstResident` and the number of levels, 8 bytes, for the fragment stage;
   pushed every frame, after the levels that frame brings (Step 17).
6. **The texture's layout.** As in Step 10: the shader reads it in `SHADER_READ_ONLY_OPTIMAL`; until an upload [[moves]]
   it there, it is [[moved]] once from `UNDEFINED`.

@figure clamp

@plan
1. `Shaders/floor.vert`: App A's `map.vert`, as it is.
2. `Shaders/floor.frag`: version 450; the texture at set 0, binding 0, a `sampler2D`; a `push_constant` block
   `Residency` of `firstResident` and `levels`; uv in, colour out, at location 0; the README's four colours.
3. A function `FloorUv` with an out parameter `depth`: p is uv times 2 minus 1; `below` is p's y plus 0.6; depth is 1
   over the larger of `below` and 0.02; the coordinate is (p's x times depth, depth) times 0.4.
4. `main`: the coordinate and depth; the position in texels, the coordinate times `textureSize()` of level 0; ρ the
   larger of the lengths of `dFdx()` and `dFdy()` of it; `wanted` its `log2()`; the glass `textureLod()` at the larger
   of `wanted` and `firstResident`.
5. The fog, from a depth of 3 on: one minus `exp()` of minus 0.004 times the square of the depth past 3; the floor
   mixed towards the horizon by it. The sky from the horizon colour to the zenith's over a fifth of the picture above
   the horizon; the floor below the horizon, the sky above.
6. The bar: in rows 16 to 33, from x 16, cells 22 pixels wide every 26; cell k lit if k is at least `firstResident`,
   dark otherwise. Alpha 1.
7. `Glass.hpp`: the struct `Residency` (two floats), `MakeSet`, `MakePipeline`, and the members `textureLayout_`,
   `sampler_`, `setLayout_`, `sets_`, `set_`, `pipeline_`.
8. `MakeSet`: `SamplerBuilder` with `Filter::Linear`, `MipmapMode::Linear` and `AddressMode::Repeat`; the set as App
   A's, the texture's view in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. `MakePipeline`: as App A's, with
   `floor.vert`, `floor.frag` and the size of `Residency`.
9. `ExecuteIteration`, in place of the clear: the texture's first move if its layout is still `UNDEFINED`; then App
   A's rendering, pushing a `Residency` of `firstResident_` and `kLevels`, as floats.

@rules
`textureLod` at the larger of the level wanted and `firstResident`, and no `texture()` | stage 3's checks: `OpImageSampleExplicitLod` is required, `OpImageSampleImplicitLod` forbidden. Measured, `texture()`: stage 3 stops, both checks failing (run b15). Measured, the level wanted, no clamp: where the floor wants a level finer than 2 (from row 264 down in the middle column, Step 5), it reads the levels with no memory, and the near floor is black (run b01).
the level from both derivatives, the larger length, through `log2` | Lesson 29, Steps 2 and 7; stage 3 requires `OpDPdx`, `OpDPdy` and `GLSL.Log2`. Measured, the smaller length: the far floor reads levels too fine, and shimmers (run b07). Measured, the clamp alone, no level wanted: the far floor reads level 2 everywhere (run b06). Measured, ρ itself as the level, no `log2`: stage 3 stops on `GLSL.Log2` (run b09). Measured, either change alone: stage 3 stops on the derivative left out (runs b16 and b17); Lesson 29, Step 7 found the change down alone passing its pixel checks on a floor like this one.
the floor's coordinate, the fog, the sky and the bar as the README gives them | the checks read the bar's cells and the floor's colours at known places.
the sampler: linear filtering, linear between levels, repeating | the glass repeats along the floor, and the README asks for a blend of the two levels around the one wanted. Measured, the nearest level instead: every check passes (run b13), since at the rows the far floor's check reads one level or a blend of two scatter alike. Checked only by reading it.
the push block `Residency`, `float firstResident`, `float levels`, 8 bytes, as the C++ struct | the push constant range is the fragment stage's 8 bytes (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`, as in Step 10). Checked only by reading it: no run here changed the block.
the texture in `SHADER_READ_ONLY_OPTIMAL` when it is drawn | as in Step 10: the layout the set names. Measured in App A (run a18), not in App B: here checked only by reading it.

@checks

@hint
`textureSize(glass, 0)` is an `ivec2`: `vec2()` of it. `gl_FragCoord.xy` is the pixel's middle, (0.5, 0.5) for the
top-left pixel. In C++, `Residency{static_cast<float>(firstResident_), static_cast<float>(kLevels)}`.

@pseudo
floor.frag:
  FloorUv(out depth): p = uv * 2 - 1; below = p.y + 0.6
      depth = 1 / max(below, 0.02); return (p.x * depth, depth) * 0.4
  main:
    floorUv = FloorUv(depth)
    texel = floorUv * vec2(textureSize(glass, 0))
    rho = max(length(dFdx(texel)), length(dFdy(texel)))
    wanted = log2(rho)
    seen = textureLod(glass, floorUv, max(wanted, firstResident)).rgb
    far = max(depth - 3, 0); fog = 1 - exp(-0.004 * far * far)
    c = below the horizon ? mix(seen, horizon, fog) : the sky
    if the pixel is in cell k of the bar (rows 16 to 33, from x 16,
       22 wide every 26, k below levels):
        c = k >= firstResident ? lit : dark
    colour = (c, 1)

ExecuteIteration: begin; first move of the texture if UNDEFINED;
    rendering as App A's; push Residency{firstResident_, 11}; draw 3

@mine

@seen Every stage runs. No level has memory: `firstResident` is 11, the shader reads at level 11, which the sampler takes as the last level, 10, and that has no memory either: the floor is black, and every cell of the bar dark. Only the dark cell of level 1 is right.

## Step 17 · The levels arrive: memory and binds {think}

@job
`Glass.hpp` and `Glass.cpp` again: the option `--levels_per_frame`, and each frame's arrivals. Each frame, before the
draw, every level due by then that has not arrived arrives, the coarsest first: a level outside the mip tail gets a
memory object of its own, one page a tile, every tile bound; the mip tail, if the device has one, arrives whole the
first time any level in it is due. `firstResident_` follows. `Cleanup` frees every level's memory. Result: the levels
bound, one log line each, and the bar lit; the floor stays black, since no texel is uploaded yet (Step 18). A
`--levels_per_frame` of 0 is `InvalidArgument`; a failed allocation `VulkanCallFailed`; a bind the check refuses
`InvalidArgument`.

@idea
1. **What is due.** By frame f, the last `(f + 1) × levelsPerFrame` levels, at most 11: one a frame by default, level
   10 at frame 0, level 2 at frame 8, level 0 at frame 10. A rule of the frame's number, not of what happened before,
   so a frame that brings the tail brings no more than it must.
2. **The coarsest first.** While the finest level with memory is coarser than the finest due, the next finer one
   arrives: the next is `firstResident - 1`. A level coarser than the finest with memory is never missing: the bar
   is always lit from some cell to the end, and the clamp holds.
3. **A level of its own.** `TilesInLevel` (Lesson 73, Step 9) gives its tiles; one memory object of that many pages;
   tile i of the level bound to page i (`MakeTileBind`, Step 10 of Lesson 73), checked by `ValidateTileBindings`, bound
   by `BindSparse`. Memory follows the stream: level 0, 32 tiles, 2 MiB, is the last to cost anything.
4. **The tail, whole.** `IsInMipTail` (Lesson 73, Step 9) says whether the next level is in the device's tail. A tail is
   bound as one range through the image's opaque memory, `MakeMipTailBind` (Lesson 73, Step 10), never tile by tile
   (Lesson 73, Step 3), so all its levels arrive together. The course's GPU has none, so this path has not run here.
5. **Given back.** Each level's memory is the app's own: `Cleanup` frees them after the image is destroyed.

@figure arrivals

@plan
1. `Glass.hpp`: `StreamLevel` (a level and the command buffer) and `StreamTail` (the command buffer); the option
   `levelsPerFrame_`, `1u`; the member `levelMemory_`, a vector of `VkDeviceMemory`.
2. `Glass.cpp`: `AddOption()` of `"levels_per_frame"`; at the top of `MakeTexture`, a `levelsPerFrame_` below 1 is
   `Failed` with `ErrorCode::InvalidArgument`.
3. `StreamLevel`: the level's tiles from `TilesInLevel()`; allocate that many pages, memory type `std::countr_zero()` of
   `memoryTypeBits`, else `VulkanCallFailed`; keep the memory in `levelMemory_`.
4. For each tile, row by row: its page offset, its row times the tiles across plus its column, times `pageBytes`; a
   `TileBinding` and a `MakeTileBind()` of the tile, the level, the memory and the offset.
5. `ValidateTileBindings()` in the allocation's size, without aliasing (the first sentence as `InvalidArgument`);
   `BindSparse()` of the binds and no tail. `firstResident_` = the level; log the level, its tiles, its KiB and the
   levels resident; return success (Step 18 uploads here).
6. `StreamTail`: allocate `mipTailBytes`; `MakeMipTailBind()` at offset `0u`; `BindSparse()` with no tiles and that one
   bind; `firstResident_` = `mipTailFirstLevel`; log it; return success.
7. `ExecuteIteration`, before the draw: `due` is the smaller of `kLevels` and the frame's index plus 1, times
   `levelsPerFrame_`. While `firstResident_` is above `kLevels` minus `due`: the next is `firstResident_` minus 1;
   `StreamTail()` if `IsInMipTail()` says it is in the tail, else `StreamLevel()` of it; a failure returned as it is.
8. `Cleanup`: after the image, `vkFreeMemory()` of each of `levelMemory_`, then clear it.

@rules
levels due by frame f: the last `(f + 1) × levelsPerFrame`, at most 11 | the checks read frame 8, where levels 2 to 10 have memory and 0 and 1 have none. Measured, every level at once: the near floor is sharp and the bar's cell for level 1 is lit: its check fails (run b02). Measured, one frame late (`f × levelsPerFrame`): level 2 has not arrived, and the bar's cell for level 2 is dark (run b14).
the coarsest missing level first | the clamp keeps reads off every level finer than `firstResident`, and only that: a level coarser than it must have memory, or the far floor reads one without (fixit 76a, Lesson 77's warm-up, is that mistake). Checked only by reading it: no run here brought the levels in another order.
one memory object a level, every tile bound to its own page | `VUID-VkSparseImageMemoryBind-memory-01105`: the offset a multiple of the page, and the memory one the image allows (Lesson 73, Step 6). Checked only by reading it: no run here bound a level otherwise.
the tail, when there is one, bound whole with `MakeMipTailBind` | Lesson 73, Step 3. Not run here: the course's GPU has no tail (Step 15's log).
each level's memory freed in `Cleanup`, after the image | the image's binds point at it: freed first, the image would be bound to memory that no longer exists. Checked only by reading it.

@checks

@hint
`GpuMemory::IsInMipTail`, `TilesInLevel`, `MakeTileBind`, `MakeMipTailBind`, `ValidateTileBindings` and `BindSparse` are
all in `GpuMemory/Sparse.hpp`. `BindSparse` takes two spans: the tiles, and the tail's binds; `std::span(&tail, 1u)` is
a span of the one tail bind. `std::min<uint64_t>` keeps both sides one type.

@pseudo
StreamLevel(level, cb):
    tiles = TilesInLevel(layout_, level); n = tiles.width * tiles.height
    memory = vkAllocateMemory(n * pageBytes, countr_zero(memoryTypeBits))
    levelMemory_ += memory
    for y, x over tiles: page = (y * tiles.width + x) * pageBytes
        plan += {{x, y, level}, page}
        binds += MakeTileBind(layout_, {x, y, level}, memory, page)
    problems = ValidateTileBindings(layout_, plan, n * pageBytes, false)
    if problems: return Failed(InvalidArgument, problems[0])
    BindSparse(Device(), texture_, binds, {})   (failure: return it)
    firstResident_ = level; log; return Ok()

StreamTail(cb):
    memory = vkAllocateMemory(mipTailBytes, ...); levelMemory_ += memory
    tail = MakeMipTailBind(layout_, memory, 0)
    BindSparse(Device(), texture_, {}, span(&tail, 1))
    firstResident_ = layout_.mipTailFirstLevel; log; return Ok()

ExecuteIteration, before the draw:
    due = min(11, (frame.Index() + 1) * levelsPerFrame_)
    while firstResident_ > 11 - due:
        next = firstResident_ - 1
        IsInMipTail(layout_, next) ? StreamTail(cb) : StreamLevel(next, cb)

@mine

@seen The bar is lit from level 2 to 10: by frame 8 those levels have memory. The floor is still black: bound, never written, their pages read 0 here.

## Step 18 · The uploads {quick}

@job
`Glass.hpp` and `Glass.cpp` again: each level that arrives gets its texels. `Upload` of a range of levels puts their
bytes, one level after another, in one staging buffer, and records one copy a level between the texture's two layout
[[moves]]; `StreamLevel` ends by uploading its level, `StreamTail` every level of the tail. The staging buffers are kept
until the next frame. Result: the floor, as the checks expect it.

@idea
1. **Step 12's upload, by level.** A copy region a level: `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step
   11) of the image's description, the level, layer 0, one layer, and where its bytes start in the buffer: the whole
   level, rows packed tight.
2. **Kept until the frame has run.** The copy runs with the frame. A frame may bring more than one level (the tail, or
   `--levels_per_frame` above 1), so the frame keeps a list of staging buffers, emptied at the start of the next frame,
   after the framework has waited for this one's fence (Lesson 15, Step 6).
3. **The layout around the copy.** As Step 12: from the layout the app remembers to `TRANSFER_DST_OPTIMAL`, the copy,
   then `SHADER_READ_ONLY_OPTIMAL`.

@plan
1. `Glass.hpp`: `Upload` (a first and a last level, the command buffer); the member `staging_`, a vector of
   `Resources::Buffer`.
2. `Upload`: for each level from first to before last, a `MakeBufferImageCopy()` of `textureDesc_`, the level, `0u`,
   `1u` and the bytes so far as its offset; then that level's bytes appended.
3. `HostBuffer()` of the bytes, `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`, `"staging"`, into a local `std::optional`; on
   failure return it.
4. The texture from `textureLayout_` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdCopyBufferToImage()` of every
   region; to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, remembered; the buffer moved onto the end of `staging_`.
5. `StreamLevel` returns `Upload()` of the level to the level plus 1; `StreamTail` of `mipTailFirstLevel` to `kLevels`.
6. `ExecuteIteration`: first of all, clear `staging_`.

@rules
the staging buffers kept until the next frame | Lesson 15, Step 6. Measured, the buffer dropped when `Upload` returns: the frame's command buffer is "in an invalid state" because "VkBuffer ... [staging] was destroyed", then the app crashes, exit code 139: stage 4 stops (run b05).
each level copied whole, from its own bytes | Measured, bound and never uploaded: the floor is black where it would show those levels, and the near floor's checks fail (run b03). A level copied from the wrong place in the buffer was not run: that is checked only by reading it.

@checks

@hint
`Resources::MakeBufferImageCopy` is in `Resources/ImageView.hpp`; its last parameter is the offset in the buffer.
`staging_.push_back(std::move(*staging))` keeps the buffer; a `Buffer` moves, it does not copy.

@pseudo
Upload(first, last, cb):
    for level from first below last:
        copies += MakeBufferImageCopy(textureDesc_, level, 0, 1,
                                      bytes.size())
        bytes += encoded_[level]
    staging = HostBuffer(..., bytes, TRANSFER_SRC, "staging")
    TransitionImage(texture_, textureLayout_ -> TRANSFER_DST)
    vkCmdCopyBufferToImage(staging, texture_, TRANSFER_DST, copies)
    TransitionImage(texture_, TRANSFER_DST -> SHADER_READ_ONLY)
    textureLayout_ = SHADER_READ_ONLY; staging_ += move(staging)
StreamLevel: ... return Upload(level, level + 1, cb)
StreamTail: ... return Upload(mipTailFirstLevel, 11, cb)
ExecuteIteration: first, staging_.clear()

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 76
RunApps.bat 76
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each
frame, and passed every check of their [[specs]], with no error from the validation layer 1.4.357 in the log (the
framework's messenger logs every message it gets):

@terminal renders/window.out

App B's mip-tail path has not run
anywhere: the course's GPU has no tail. On the RX 9070 XT the earlier app of this lesson met a tail: `docs/STATUS.md`
records, of its run on 9 November, that "the RX 9070 XT puts level 2 on in one". That app's texture was 256 x 256,
`R8G8B8A8_UNORM`, 9 levels (its answer, kept in the course's maintainer bundle, not shipped). What the RX 9070 XT does
with this lesson's 1024 x 1024 `R5G6B5` texture was not measured.

Then play: App A's README suggests `--frames 160`, `--budget 128` and `--uploads 1`; App B's, `--frames 11` and
`--levels_per_frame 3`.

@box At work
Virtual texturing runs both apps' loops at once: a texture far too large for memory, cut into tiles at every level; the
shaders draw with the tiles that are there, clamped by a small table of the finest resident level of each part of the
texture, and write which tiles and levels they wanted into a feedback buffer, often at a lower resolution than the
screen. The streamer reads it a frame or two later, loads and binds what was asked for most, evicts what has not been
used for longest, and lowers the clamp. A frame drawn before the sharp level arrives is blurred for a moment, never
black.
@end

# Where this shows up next

- [Lesson 77](lesson:77) is bandwidth as the limit.
