lesson: 76
title: Residency and streaming
emoji: 🗺
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 75, about ten minutes. A colleague's shader reads four colours by address, and from the second on
each comes out of step. Before you open a hint, say how many bytes a `vec3` of an array takes in `std430`.

@fixit 75a

# Before you start

@outcome
Two apps that stream what they draw, on your framework, and `RunApps` checks both. App A surveys a world map far larger
than the memory it is given. It is one sparse image whose tiles get memory only near a moving camera, within a budget,
the least recently used given up first. Its shader asks, pixel by pixel, whether the texel has memory, and draws an
unexplored chart where it has none. App B lays a stained-glass floor whose texture arrives from the smallest levels up;
its shader works out the level each pixel wants and never reads below the finest level that has arrived. Measured
first, with a sparse image like Lesson 73's: what a level with no memory reads as, a clamp on the level of detail, and
the residency code a shader can ask for.

Every run of this lesson was made on an AMD Radeon RX 9070 XT (driver 26.10.1), not on lavapipe as in the other
lessons. Lavapipe has no sparse binding, so neither app can run on it.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A texture streamed from the small levels up {background}

**What it is for.** A game's textures do not all fit in the graphics card's memory, and loading one takes time. So a
*streamer* loads them while the game runs. [Lesson 74](lesson:74#step-5) chose the level a texture is worth at its size
on screen. Step 5 there found a texture loaded from level 4 down is a 256th of its bytes from level 0 down. So a
streamer loads the small levels first: they cost little, and the texture can be drawn at once, blurred, while its
sharper levels come.

**Where it sits.** [Lesson 73](lesson:73#step-1) made a *sparse image*: an image made with no memory, whose
pieces get memory later, one bind at a time. The streamer makes the texture that way, whole from the start, and binds
each level as it arrives:

@figure levels

**One texture, by levels.** Close to the camera a pixel wants level 0. If only levels 2 and smaller have memory, the
frame asks the texture for a level it does not have yet. That raises three questions for the shader. What does it get
if it reads that level anyway? How does it draw the sharpest level it has instead? And how can it tell which reads
touched a level without memory? Steps 2 to 4 measure the answers.

## Step 2 · Measured: a level with no memory {background}

Lesson 73 made every piece of a sparse image a *tile*: a block of texels that gets its memory, a *page*, with one bind.
A device may also put the levels smaller than a tile into one *mip tail*, bound as a whole (Lesson 73, Step 3).

The measurement: a sparse 256 by 256 texture of 9 levels, levels 2 to 8 bound, each filled with a colour of its own,
level k `rgb(20 + 25k, 200, 100 - 10k)`; levels 0 and 1 not bound. A compute shader reads its centre at levels of
detail from 0 to 3.5, with a sampler that blends the two levels around the level of detail
(`VK_SAMPLER_MIPMAP_MODE_LINEAR`). The program is `renders/measure76.cpp`, built with MSVC 19.51 by `renders/make.py`
and run with the validation layer 1.4.357; it printed:

@terminal renders/make.out 1-23

Each level of detail is read two ways. `textureLod`, the read [Lesson 29](lesson:29#step-7) used, gives the colour.
`sparseTextureLodARB` gives the same colour and the *residency code* that [Lesson 73](lesson:73#step-4),
Step 4 introduced: `sparseTexelsResidentARB` reads it as resident or not. It comes from the same GLSL extension,
`GL_ARB_sparse_texture2`, and asking for it needs the same device feature, `shaderResourceResidency`.

Case 1's first line: on this GPU a tile of this format is 128 by 128 texels, a page 64 KiB, and the tail starts at
level 2. Levels 2 to 8 are one tail, bound with one bind of 64 KiB.

Levels 0 and 1 read as `rgba(0, 0, 0, 0)`: black, and transparent. On this GPU that is a rule, not luck: its
`residencyNonResidentStrict` is 1 (the first line). [Lesson 73](lesson:73#step-4), Step 4 quotes what that promises:
reads of memory that is not there return 0. A GPU with 0 there promises nothing: the read returns undefined values.

At 1.5 the blend took half of level 2's colour and half of level 1's 0, so the alpha is 128 of 255; at 1.9, nine
tenths of level 2. The code said not resident for 0, 1, 1.5 and 1.9: every read that touched level 0 or 1, even in
part. From 2.0 on, where only bound levels were read, it said resident. The layer reported no error (the program
listens for errors only).

## Step 3 · Measured: a clamp on the level of detail {background}

The same texture, with the sampler's `minLod` at 2, the first level bound: no read goes below level 2, whatever level
of detail the shader asks for.

@terminal renders/make.out 24-44

Every colour came from a bound level: level 2 for everything at or below 2. The clamp works. The code said resident at
every level asked, 0 included: on this GPU it tells what the clamped read touched, not what the shader asked for.

A clamp can also be the shader's own: a `textureLod` at the larger of the level it wants and `firstResident`, the
finest level from which every level to the last has memory (2 here). That does the same for one texture, without a
sampler of its own. App B is built on it (Step 5).

## Step 4 · Measured: the nearest level {background}

The sampler taking the nearest level instead of a blend (`VK_SAMPLER_MIPMAP_MODE_NEAREST`), no clamp:

@terminal renders/make.out 45-65

One level is read, so the colour is a level's colour or nothing: levels 0 and 1 black and not resident; from 1.5 on, a
bound level, resident. The code was right at every level of detail asked. Exactly halfway between two levels, at 1.5,
2.5 and 3.5, this GPU took the coarser level. App B's sampler blends two levels, so this rounding touches none of its
checks; the one mistake that takes the nearest level, run b13, passes every check (Step 16).

## Step 5 · Two apps: a map in tiles, a floor in levels {background}

A texture can be partly there in two ways: some of its tiles without memory (Lesson 73), or some of its levels (Steps 2
to 4). The two apps take one each.

**App A, a map in tiles.** A world of 2048 by 2048 texels, `R8G8B8A8_UNORM`: 16 MiB, if every texel had memory. It is
one sparse image of one level, 16 by 16 tiles of 128 by 128 texels, each tile one page of 64 KiB, and it is given 48
pages, 3 MiB. A camera surveys the map, swinging east and west as it drifts south, and wants every tile within 176
texels of it. Each frame the app marks the wanted tiles it has as used by this frame. It loads the nearest missing ones,
two a frame. It makes room for each with Lesson 74's `ChooseEvictions` (the least recently used first, never a tile a
frame in flight uses). It unbinds what it evicts and binds what it loads (Lesson 73). Then it uploads the new tiles'
texels through a staging buffer ([Lesson 15](lesson:15#step-1), Step 1):

@figure streamer

The whole map is drawn on the 512 by 512 target, one pixel for 4 by 4 texels, and every pixel asks whether its texel
has memory. Not by the colour it reads: a texel of 0 is also what a black texel of the map holds, and on a GPU without
`residencyNonResidentStrict` a texel with no memory may hold anything. The residency code says, and the map has one
level, so the code is asked at level 0. Step 2 found it right on this GPU: not resident exactly when a read touched a
level without memory. Where the code says no, the shader draws a chart: amber where the camera wants the tile and it
waits for its upload, dark blue elsewhere. Frame 87, the picture the checks read, tile by tile:

@figure tiles

The app logs counts, not tiles. The tiles' histories come from `renders/trace.out`, a run of the [[reference]]
app with one more log line a frame: the tiles wanted, loaded and evicted. Its first lines are the app's own log of the
map:

@terminal renders/trace.out 1-16

**App B, a floor in levels.** A stained-glass floor going away to the horizon. Its texture is 1024 by 1024 with 11
levels, stored as `R5G6B5_UNORM_PACK16`: two bytes a texel, half of what RGBA8 would have to stream
([Lesson 49](lesson:49#step-13), Step 13's table). The levels are made on the CPU, each the mean of four texels of the
one before ([Lesson 29](lesson:29#step-1), Step 1). One level is due a frame, the coarsest first, each with memory
of its own. The mip tail (on this GPU levels 3 to 10) arrives whole at frame 0, when its first level is due. So by
frame 8, levels 2 to 10 have arrived, and levels 0 and 1 have no memory. The floor's shader works out the level each
pixel wants from how fast its texel position changes ([Lesson 29](lesson:29#step-7), Step 7). It reads the texture at
the larger of that and the finest level that has arrived: Step 3's clamp, the shader's own. It never asks the residency
code: the app knows which levels it has bound, and hands the shader the number. A bar of 11 cells in the sky shows
which levels have memory.

@figure clamp

`FloorUv` stands here for the README's floor coordinate as one function of a pixel's middle:

- p = uv × 2 - 1
- depth = 1 / max(p.y + 0.6, 0.02)
- the coordinate (p.x × depth, depth) × 0.4.

The figure is worked out from it, down the middle column, not measured. There, from row 264 down, the floor wants a
level finer than 2 (Step 16 works row 264). Across a whole row the change down grows towards the edges, and every pixel
of a row wants less than 2 only from row 294 down. At frame 8 all those pixels are drawn from level 2: blurred, never
black. Two frames later level 0 has arrived, and the brightness of rows 400 to 511 scatters more, 0.0828 against 0.0733
at frame 8 (`renders/trace.out`, the last lines of its two runs of App B). The run measures the spread, not what makes
it.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework,
on Windows 11 with the RX 9070 XT and the validation layer 1.4.357. The mistakes are `renders/variants/*.patch`; what
each run printed, less the Why and Hint paragraphs, is in `renders/appvariants.out`. The framework's messenger logs
each report and lets the call go on (`VK_FALSE`). So most runs the layer reported on run to their end and capture their
frame. Stage 4 then fails them on the count ("The validation layer reported 1 error(s)", run a04). Run a18 stops at its
first frame: `Submit` returns the failure (Step 11). The layer reports one message 10 times at most, so a count of 10
may be capped. {os|No run crashed. Three|Two runs crashed after the layer's reports, exit code -11 (a14 and b05). Two} runs stop because the app itself returns an error: a check of its own (runs a08
and a11){os| or `Setup` (run a05)|}. Each build step's By-hand answers name these runs.

Three of the 35 runs pass every stage: a09, a17 and b13. Each is a mistake all the same; Steps 11, 12 and 16 say why
each passes here, and that it is checked only by reading.

@details Deeper: all 35 runs
| Run | Lesson | The change | Where `RunApps` stops | What fails, or what stops it |
|---|---|---|---|---|
| a01 | 76 | the residency code asked and its answer ignored | stage 5, 3 of 6 | the chart, waiting, the evicted tile: black |
| a02 | 76 | an evicted tile not unbound | stage 5, 5 of 6 | the evicted tile: another tile's texels |
| a03 | 76 | no limit of uploads a frame | stage 5, 5 of 6 | the waiting tile: loaded |
| a04 | 76 | the device without `shaderResourceResidency` | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` at the shader's module |
| a05 | 76 | the map made with `SPARSE_BINDING` alone | stage 4 | {os|`Setup` at step 2, map: `FeatureUnsupported`|`VUID-VkSparseImageMemoryBindInfo-image-02901` at the binds, 10 errors} |
| a06 | 76 | the map read with `textureLod`, no code | stage 3 | both of the shader's checks |
| a07 | 76 | no `Cleanup` | stage 4 | "has 2 leaked objects" (`VUID-vkDestroyDevice-device-05137`) |
| a17 | 76 | the map [[moved]] from `UNDEFINED` at every upload | passes, 6 of 6 | none: Step 12 |
| a18 | 76 | Step 11's state, the map never [[moved]] before the draw | stage 4 | `VUID-vkCmdDraw-None-09600` at the submission |
| a08 | 74 | a wanted tile not stamped as used by its frame | stage 4 | the app's own check, at frame 82 |
| a09 | 74 | `ChooseEvictions` told 0 frames in flight | passes, 6 of 6 | none: Step 11 |
| a10 | 74 | the budget given in pages, not bytes | stage 5, 3 of 6 | the three of the map: nothing loads |
| a11 | 74 | an evicted tile left in the resident list | stage 4 | the app's own check, at frame 33 |
| a12 | 15 | every copy region from the buffer's start | stage 5, 4 of 6 | the kept tile, the staging buffer's part |
| a13 | 15 | a tile's place with x and y swapped | stage 5, 3 of 6 | the three of the map |
| a14 | 15 | the staging buffer a local of `Upload` | stage 4 | {os|100 errors: the command buffer invalid|the command buffer invalid, then a crash} |
| a15 | 15 | the staging buffer without transfer-source usage | stage 4 | `VUID-vkCmdCopyBufferToImage-srcBuffer-00174`, 10 times |
| a16 | 15 | the staging buffer made before the tiles are painted | stage 5, 3 of 6 | the three of the map: black |
| b01 | 76 | the floor read at the level it wants, no clamp | stage 5, 3 of 5 | R5G6B5, the near floor: black |
| b02 | 76 | every level at the first frame | stage 5, 4 of 5 | level 1's cell |
| b03 | 76 | each level bound, never uploaded | stage 5, {os|3|2} of 5 | R5G6B5, the near floor{os||, the far floor} |
| b04 | 76 | the device without `sparseResidencyImage2D` | stage 4 | `VUID-VkImageCreateInfo-imageType-00971` at the image |
| b14 | 76 | each level a frame late | stage 5, 4 of 5 | level 2's cell |
| b05 | 15 | the staging buffer dropped when `Upload` returns | stage 4 | {os|22 errors: the command buffer invalid|the command buffer invalid, then a crash} |
| b06 | 29 | the floor read at the clamp alone, no level wanted | stage 5, 4 of 5 | the far floor |
| b07 | 29 | the level from the smaller change, not the larger | stage 5, 4 of 5 | the far floor |
| b08 | 29 | each level one texel of four, not their mean | stage 5, 4 of 5 | the far floor |
| b09 | 29 | ρ as the level, no `log2` | stage 3 | "The level is the change's power of two" |
| b13 | 29 | the sampler on the nearest level, not a blend of two | passes, 5 of 5 | none: Step 16 |
| b15 | 29 | `texture()`: the GPU chooses the level | stage 3 | the two checks of `textureLod` |
| b16 | 29 | the change down alone, no `dFdx` | stage 3 | "The level comes from the change across" |
| b17 | 29 | the change across alone, no `dFdy` | stage 3 | "The level comes from the change down" |
| b10 | 49 | the texels encoded as `B5G6R5`: red and blue swapped | stage 5, 4 of 5 | R5G6B5 |
| b11 | 49 | the texels encoded as `R8G8B8A8`, four bytes | stage 5, 2 of 5 | R5G6B5, the near floor, the far floor |
| b12 | 49 | the image made `R8G8B8A8_UNORM`, its bytes R5G6B5 | stage 4 | `VUID-vkCmdCopyBufferToImage-pRegions-00171` at the copies |

The lessons are those each mistake belongs to: this one (76), and the older ones the apps use. Every check of both
apps fails for at least one mistake aimed at it. In App A "the three of the map" are the kept tile, the staging
buffer's part and the tile's place; in App B "R5G6B5" is "The glass is stored as R5G6B5".
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, five files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/76a/Source/` (new) | `main.cpp`, `Explorer.hpp`, `Explorer.cpp`, `Shaders/map.vert`, `Shaders/map.frag` | 8 to 12 |
| `Apps/76b/Source/` (new) | `main.cpp`, `Glass.hpp`, `Glass.cpp`, `Shaders/floor.vert`, `Shaders/floor.frag` | 13 to 18 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, its
numbers, its options, its checks, and a block of code to copy (the world for App A, the glass's first level for App B).
The checks depend on that code to the texel; this lesson is not about it. Each app is a class of yours in
`namespace Apps`, derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21).
`Setup` makes what every frame uses, `ExecuteIteration` records and submits one frame, and `Cleanup` gives back what
the app made itself. `main.cpp` runs the class. App A also uses [Lesson 74](lesson:74) (`ChooseEvictions`) and
Lesson 15 (a staging buffer). App B uses Lesson 29 (the levels, and the level a pixel wants) and
[Lesson 49](lesson:49) (`R5G6B5_UNORM_PACK16`, and `EncodeTexel`).

`RunApps.bat 76` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6), Step
6; `RunApps.bat 76a` runs App A alone. Stage 3 checks the shader the spec's `shader` line names: App A's `map.frag`,
App B's `floor.frag`. Run `RunApps.bat 76a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can stream {quick sim=8}

App A's first form would clear the target to the chart's colour, the colour of a tile no one has explored. It
draws nothing yet. The colour, and the part of the target the clear covers:

```
VkClearColorValue chart{{0.090f, 0.110f, 0.165f, 1.f}};                 // stored in the target as 23, 28, 42
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0, one level; layer 0, one layer
```

**The contract.** `Setup` makes, in one named step `"device"`, a device that draws and requires three features:
`sparseBinding`, `sparseResidencyImage2D` and `shaderResourceResidency`. Each frame clears the target to the chart,
leaves it in `FinalLayout()`, and submits once.

The three features, one at a time. `sparseBinding`: an image made with no memory and bound later.
`sparseResidencyImage2D`: a 2D image bound a tile at a time. `shaderResourceResidency`: a shader that asks the residency
code. A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for each with `Require`, given the member of
`VkPhysicalDeviceFeatures`, after `GraphicsOperations()`; your framework then chooses only a GPU that has all three
([Lesson 37](lesson:37#step-15), Step 15). `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in
order and stops at the first that fails. The frame starts with the target in `UNDEFINED`; `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, where `vkCmdClearColorImage` may
write, then to `FinalLayout()`, the layout the framework captures it from.

@byhand
Q: The device made without `shaderResourceResidency`. Where does `RunApps` stop, once Step 10's shader asks the code?
A: Stage 4 (run a04). At the shader's module the layer reports "vkCreateShaderModule(): SPIR-V Capability SparseResidency was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::shaderResourceResidency)." (`VUID-VkShaderModuleCreateInfo-pCode-08740`). The framework's messenger lets the call go on: the app runs to frame 87 and fails on the count, 1.
Q: The target cleared while still in `UNDEFINED`?
A: Not run here. The rule is `VUID-vkCmdClearColorImage-imageLayout-01394`: "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL".

**Also required.** The class `Apps::Explorer` in `Source/Explorer.hpp` and `Source/Explorer.cpp`; `main.cpp` only runs
it (the README's names). One `Submit` a frame: a second is refused ("Frame::Submit called twice in frame N: a frame
submits once", `Framework/App.hpp`). Both checked only by reading.

**Write** `main.cpp`, `Explorer.hpp` and `Explorer.cpp`.

@details Need a reminder? A pointer to a member
`&VkPhysicalDeviceFeatures::sparseBinding` names a member of the structure, not of any one object. `Require` takes it
and finds that member in the structure it chains for the device. `std::move(features)` hands the set over: a
`DeviceFeatureSet` owns its structures and cannot be copied.
@end

@mine

@seen Stopped at stage 3: the spec names `Shaders/map.frag`, which Step 10 writes.

## Step 9 · The map: a sparse image with no memory {think sim=9}

`Setup`'s second step, `"map"`, makes the image that holds the whole world, with no memory. It asks the device how the
image is cut into tiles and pages, logs that, and makes a view of it for the shader. The map's numbers, as
`QuerySparseLayout` gave them here (2048 by 2048, one level):

```
map.tile = {128u, 128u};                       // R8G8B8A8_UNORM's tile here: 128 x 128 texels
map.pageBytes = 65536u;                        // one tile's memory, a page: 64 KiB
VkExtent2D tiles = GpuMemory::TilesInLevel(map, 0u);   // 16 x 16
uint64_t count = GpuMemory::TileCount(map);    // 256 tiles: 16 MiB if each had its page
```

**The contract.** `"map"` makes a 2048 by 2048 `R8G8B8A8_UNORM` image of one level, usage sampled and transfer
destination, flags `SPARSE_BINDING` and `SPARSE_RESIDENCY`, with `vkCreateImage`. It keeps its [[layout]] of tiles and
the tiles across, logs one line, and makes a view of it. `Cleanup` destroys the view, then the image. An image the
device will not make is `VulkanCallFailed`; no sparse layout is `QuerySparseLayout`'s `FeatureUnsupported`.

Not `ImageBuilder`: its `Build` ([Lesson 26](lesson:26#step-19), Step 19) allocates memory for the whole image and binds
it, 16 MiB, the thing this app must not spend. A sparse image is made with no memory and bound a tile at a time
([Lesson 73](lesson:73#step-1), Step 1). Its description is made the usual way, from an `ImageDesc`
([Lesson 26](lesson:26#step-16), Step 16).

`QuerySparseLayout` ([Lesson 73](lesson:73#step-12), Step 12) asks the device and returns one `SparseImageLayout`: the
tile, the page, the memory types, the mip tail. `TilesInLevel` and `TileCount` ([Lesson 73](lesson:73#step-9), Step
9) count from it. `ImageView::Create` ([Lesson 48](lesson:48#step-12), Step 12) makes a view of an image someone else
owns; a view only describes the image, so it needs no memory. `Cleanup` runs after the last frame, and after a
failure too, with the device idle (`Framework/App.hpp`).

@byhand
Q: The budget is 48 pages. How many bytes, and what share of the map's tiles?
A: 3 MiB, 48 of 256 tiles.
Q: A GPU whose tile of this format is 256 by 128?
A: 8 by 16 tiles, 128 in all: `TilesInLevel` counts from the layout, so nothing else changes.
Q: Tile (7, 8) has the [[id]] 8 × 16 + 7. Which tile is [[id]] 135?
A: 135 % 16 = 7 across, 135 / 16 = 8 down: (7, 8).
Q: The map made with `SPARSE_BINDING` alone?
A: {os|`Setup` stops at its step 2, map (run a05): "FeatureUnsupported: the device reports no sparse memory requirements for the image's colour aspect". Without `SPARSE_RESIDENCY` the device reported no tiles, so nothing could be bound a tile at a time.|`Setup` passes here. Then the layer reports the binds: "vkQueueBindSparse(): pBindInfo[0].pImageBinds[0].image was created with flags VK_IMAGE_CREATE_2_SPARSE_BINDING_BIT_KHR." (`VUID-VkSparseImageMemoryBindInfo-image-02901`), 10 times, the most it reports of one message, and stage 4 stops (run a05). An image without `SPARSE_RESIDENCY` may not be bound a tile at a time. On Windows `Setup` stopped at its step 2, map: the device reported no tiles for such an image.}
Q: No `Cleanup`?
A: Stage 4 (run a07): at the end the layer reports "vkDestroyDevice(): VkDevice ... has 2 leaked objects that have not been destroyed." (`VUID-vkDestroyDevice-device-05137`): the image and the pages' memory of Step 11.

**Also required.** The view before the image in `Cleanup`, each set to empty after. A sparse image is never bound with
`vkBindImageMemory`: "image must not have been created with any sparse memory binding flags"
(`VUID-vkBindImageMemory-image-01045`); no run here tried. Both checked only by reading. One log line at Info with the
map's size, the tile, the tiles across and down and the page in KiB (`LogInfo()` and `LogCategory()`, `Core/Log.hpp`).

**Write** the step `"map"` (`MakeMap`), `Cleanup`, and the members `map_`, `mapDesc_`, `layout_`, `tilesAcross_` and
`mapView_`.

@details Need a reminder? std::optional
`std::optional<T>` holds a `T` or nothing. It starts empty; `MoveInto` puts the made object in it; `reset()` destroys
what it holds. A member that is made in `Setup`, not in the constructor, is kept that way.
@end

@nudge
`vkCreateImage` takes a `VkImageCreateInfo`. Which function of Lesson 26 makes one, and what must still exist when the
view is made?

@nudge
`Cleanup` may run after a failed `Setup`. What must it ask before it destroys the image?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the map is first made at Step 10.

## Step 10 · The shader, its set, its pipeline, and the draw {think sim=10}

`map.vert` and `map.frag`, in `Source/Shaders/`, and two more steps of `Setup`, `"set"` and `"pipeline"`, and a frame
that draws. One triangle covers the target: three corners, (-1, -1), (-1, 3) and (3, -1), made from `gl_VertexIndex`,
no vertex buffer. Its uv goes from 0 to 1 across the target, and that is the map's own coordinate: the whole map on the
target, 4 by 4 texels a pixel. One pixel of `map.frag` at frame 87, worked on the CPU (`CameraAt` is the README's
camera, in texels):

```
glm::vec2 uv{48.5f / 512.f, 240.5f / 512.f};   // pixel (48, 240): uv (0.0947, 0.4697)
glm::vec2 tile = glm::floor(uv * 16.f);        // (1, 7): the tile under it
glm::vec2 camera = CameraAt(87u) / 2048.f;     // (0.1847, 0.5469): frame 87's camera, as pushed
glm::vec2 nearest = glm::clamp(camera, tile / 16.f, (tile + 1.f) / 16.f);   // (0.125, 0.5): its point nearest the camera
float d = glm::distance(nearest, camera);      // 0.0759: within 176 / 2048 = 0.0859, so wanted
View view{camera, 176.f / 2048.f, 16.f, 87.f}; // 20 bytes: camera at 0, radius at 8, tiles 12, frame 16
```

Tile (1, 7) has no memory at frame 87, so that pixel is drawn amber: wanted, and waiting for its upload.

@figure shader_a

**The contract.** `map.frag` reads the map at uv, level 0, with `sparseTextureLodARB`. Where `sparseTexelsResidentARB`
says resident, it draws the texel. Where not, it draws the waiting colour if the tile's point nearest the camera is
within the radius, the chart if not, and the grid on the tile's first pixel column and row. Over it, the track so far
and the circle. The C++ side: a set of the map and a sampler, a pipeline with a 20-byte push constant `View`, and each
frame one draw of 3 vertices with the map in `SHADER_READ_ONLY_OPTIMAL`.

`sparseTextureLodARB(map, uv, 0.0, texel)` returns the code as an `int` and writes the texel into its last argument;
`sparseTexelsResidentARB(code)` is a `bool`. The map has one level, so level 0 is the only one a read can touch, and
Step 2 found the code right whenever a read touched one level. `fwidth(uv.x)` is one pixel in map coordinates: it keeps
the grid, the track and the circle one pixel thin at any target size.

The C++ side:

- `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24) with linear filtering, clamped to the edge;
- a set [[layout]] of one combined image sampler for the fragment stage ([Lesson 30](lesson:30#step-11), Step 11);
- an allocator of one set ([Lesson 30](lesson:30#step-17), Step 17);
- `DescriptorWriter` writing the map's view and the sampler with the layout `SHADER_READ_ONLY_OPTIMAL`
  ([Lesson 31](lesson:31#step-11), Step 11);
- `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Step 14) with both shaders, the target's format, the
  set's [[layout]] and a push constant range of the fragment stage, `sizeof(View)` bytes.

Each frame is one rendering, its target [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` before it and to `FinalLayout()`
after, as in [Lesson 64](lesson:64#step-9), Step 9. Inside it, this app adds the pipeline, viewport and scissor, the
set, the push of `View{camera / 2048, 176 / 2048, tiles across, frame}` and `vkCmdDraw` of 3 vertices.

The map must be in `SHADER_READ_ONLY_OPTIMAL`, the layout the set names, when it is drawn. Until Step 12 uploads into
it, nothing has [[moved]] it there: [[move]] it once from `UNDEFINED`, and remember in a member the layout it is in.

@byhand
Q: Pixel (48, 48) at frame 87: what is drawn?
A: Tile (1, 1), far from the camera, never wanted and never bound: the chart, 23, 28, 42 (the spec's first pixel check).
Q: How many texels of the map is one pixel's `fwidth(uv.x)`, at 512 by 512?
A: 1 / 512 of the map: 4 texels. The grid takes the pixels where `fract(uv × 16)` is below 16 / 512 = 0.03125: the first column and row of a tile's 32.
Q: The code asked and its answer ignored: the texel drawn whatever it says?
A: 3 of 6 (run a01): every tile without memory is black, the 0 this GPU's rule gives, and the checks of the chart, the waiting tile and the evicted tile fail.
Q: The map read with `textureLod`, no code?
A: Stage 3 stops (run a06): both checks look for `OpImageSparseTexelsResident` and `OpImageSparseSampleExplicitLod`, which only the two sparse calls compile to.

**Also required.** Both shaders: version 450. `map.frag`:

- the extension `GL_ARB_sparse_texture2` required;
- the map a `sampler2D` at set 0, binding 0;
- the push block `View` of the README (`vec2 camera`, `float radius`, `float tiles`, `float frame`, in the C++
  struct's order);
- the README's five colours, its `CameraAt` over 2048, the track as the least distance to each frame's segment up to
  this frame, and the circle.

Stage 3 reads only the two sparse instructions; the
picture checks read the chart (23, 28, 42) and the waiting colour (107, 76, 23) away from the grid, the track and the
circle. The block's order, the track and the circle are checked only by reading.

**Write** `map.vert`, `map.frag`, the steps `"set"` and `"pipeline"` (`MakeSet`, `MakePipeline`), the struct `View`,
and the frame's draw.

@nudge
Where the code says not resident, the trace above decides between amber and the chart. Which of its lines become the
shader's test, and which of their values come from the push block?

@nudge
The set names `SHADER_READ_ONLY_OPTIMAL`, and an image starts in `UNDEFINED`. What must the first frame do before the
draw, and how does the app know it is the first time?

@mine

@seen Every stage runs now. No tile has memory yet, so every pixel is the chart: amber where the camera wants a tile, all of them waiting, with the track and the circle over it. The checks that need no memory pass; the three that need the map fail, reading the chart.

## Step 11 · The pages, and the streamer {think sim=11}

A fourth step of `Setup`, `"pages"`, allocates one memory object of `--budget` pages. Each frame, before the draw,
`Stream` decides which tiles have memory. Frame 87's wanted tiles, and one eviction worked by Lesson 74's function:

```
std::vector<uint32_t> wanted = WantedTiles(CameraAt(87u));   // 14 ids, nearest first: (2, 8), (3, 8), (2, 9) ...
std::vector<GpuMemory::Streamable> resident{{20u, 65536u, 0.f, 60u}, {21u, 65536u, 0.f, 86u}};   // last used 60, 86
GpuMemory::EvictionPlan room = GpuMemory::ChooseEvictions(resident, 2u * 65536u, 65536u, 87u, 1u);   // fits: evict 20
```

**The contract.** `"pages"` allocates `budget × pageBytes` bytes, page k at `k × pageBytes`. `Stream(frame, camera)`:

- works out the wanted tiles, nearest first;
- stamps every resident wanted tile with the frame;
- loads at most `--uploads` missing ones, each after `ChooseEvictions` makes room, unbinding what it evicts;
- checks the frame's binds with `ValidateTileBindings`;
- makes them in one `BindSparse`;
- logs the frame;
- returns the [[ids]] it loaded.

A budget or uploads of 0 is `InvalidArgument`, a bind the check refuses `InvalidArgument` with its sentence, a failed
bind its error.

**Wanted.** Every tile whose point nearest the camera is within 176 texels, ordered by the distance from the camera to
the tile's middle, then the lower [[id]]. So the same frame always loads the same tiles. `WantedTiles` is const: it
changes nothing.

**Used.** `Streamable` ([Lesson 74](lesson:74#step-7)) is one item: its [[id]], its bytes, a priority and
`lastUsedFrame`. Every resident tile the camera wants gets this frame's number there. That stamp makes "least recently
used" mean something: a tile the camera keeps seeing stays young, however long ago it was loaded.

**Room.** `ChooseEvictions` ([Lesson 74](lesson:74#step-8), Step 8) takes the resident items, the budget and the load
in bytes, the frame, and the frames in flight. The framework keeps 1 frame in flight: each frame waits for the one
before ([Lesson 74](lesson:74#step-4), Step 4). It answers whether the load fits and what to evict: the least recently
used first, never an item used by a frame in flight. If it does not fit, the frame loads no more.

**Unbind, then bind.** An evicted tile is unbound with `MakeTileBind` and no memory, `VK_NULL_HANDLE`
([Lesson 73](lesson:73#step-10), Step 10). The new tile
takes a free page and is bound to it. `ValidateTileBindings` ([Lesson 73](lesson:73#step-11), Step 11) checks the
frame's whole list first: one batch must not bind a tile twice, a rule with no VUID ([Lesson 73](lesson:73#step-6),
Step 6). Then one `BindSparse` ([Lesson 73](lesson:73#step-13), Step 13), which waits for its fence: the tiles have
their memory before the frame is recorded further.

@byhand
Q: At frame 87, which wanted tiles wait, and which two does the frame load?
A: Four wanted tiles have no memory. The frame loads the two nearest, (1, 8) and (1, 9); (2, 10) and (1, 7) wait (`renders/trace.out`).
Q: Both resident items last used at frame 87, the budget two pages, one more to load?
A: `fits` is false: both are in flight. The frame loads no more.
Q: The budget given as 48, read as bytes?
A: A page of 65536 bytes never fits: nothing ever loads, and the three checks of the map fail (run a10).
Q: The stamp never made: each tile keeps the frame it was loaded?
A: At frame 82 a tile the camera still wanted was the oldest loaded, so it was evicted and loaded again in one batch: "InvalidArgument: tile (5, 6) of level 0: listed more than once, and one batch must not bind a range more than once (vkQueueBindSparse)". The app stops, exit code 1 (run a08).
Q: An evicted tile left in the resident list?
A: `ChooseEvictions` chooses it again later, and the batch lists its tile twice: `ValidateTileBindings` refuses it at frame 33 (run a11).
Q: An evicted tile not unbound?
A: It keeps its page, and the tile that takes the page shows in both: the tile used longest ago shows another tile's texels, 5 of 6 (run a02).
Q: No limit of uploads a frame?
A: Nothing waits at frame 87, and the waiting tile's check fails, 5 of 6 (run a03).
Q: `ChooseEvictions` told 0 frames in flight?
A: Every check passes (run a09): with 48 pages and at most 14 tiles wanted, the least recently used tile is never one this frame uses. Checked only by reading.
Q: The map never [[moved]] to `SHADER_READ_ONLY_OPTIMAL` before the draw (Step 10's move left out)?
A: Stage 4 (run a18). At the frame's submission the layer 1.4.357 reports "vkQueueSubmit2(): pSubmits[0] command buffer VkCommandBuffer ... expects VkImage ... (subresource: aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, mipLevel = 0, arrayLayer = 0) to be in layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED." (`VUID-vkCmdDraw-None-09600`); `Submit` returns the failure, and the run stops after frame 0.

**Also required.** The options `--budget` (48) and `--uploads` (2), with `AddOption`. The free pages kept so that page
0 is taken first; the page each tile has, by [[id]]; the pages freed in `Cleanup`, after the image. One log line a
frame, as the README gives it. The order of the free pages and the log are checked only by reading.

**Write** the step `"pages"` (`MakePages`), `WantedTiles`, `IsResident`, `Stream`, and the call of `Stream` in the
frame, before the draw.

@details Need a reminder? Sorting pairs, and std::erase_if
`std::sort` of a vector of `std::pair`s orders them by `first`, and by `second` where the firsts are equal.
`std::erase_if(v, test)` removes every element of `v` for which `test` returns true.
@end

@nudge
`ChooseEvictions` compares bytes. What are the budget and one tile's load, in bytes?

@nudge
After `ChooseEvictions` names a victim, three things must happen to it before its page can go to the new tile. Which?

@mine

@seen The 48 resident tiles are black: bound, so the code says resident, but no texel has been uploaded, and their pages read 0 here. Tile (1, 7) waits in amber, as it will in the finished app; the map's three checks still fail, reading black.

## Step 12 · The uploads {think sim=12}

The tiles loaded this frame get their texels. `Upload` paints each loaded tile on the CPU with the README's world, one
after another into one staging buffer, and records one copy region a tile. The copy region of tile (7, 8), the only
tile loaded at frame 77:

```
uint32_t id = 8u * 16u + 7u;                   // 135: tile (7, 8)
VkBufferImageCopy region{};                    // every member 0: rows packed tight, level 0, layer 0
region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};   // the colour, level 0, layer 0, one layer
region.bufferOffset = 0u * 128u * 128u * 4u;   // 0: the frame's first tile starts the buffer
region.imageOffset = {int32_t(id % 16u * 128u), int32_t(id / 16u * 128u), 0};   // (896, 1024): the tile's corner
region.imageExtent = {128u, 128u, 1u};         // one whole tile
VkDeviceSize second = 1u * 128u * 128u * 4u;   // 65536: where a frame's second tile starts in the buffer
```

**The contract.** `Upload(loaded, cb)` does nothing for no loads. Otherwise it paints tile i of the loads into texels
`i × 128 × 128` on. It makes one host-visible staging buffer of them, usage transfer source, kept as a member until the
next frame. It records: the map from the layout it is in to `TRANSFER_DST_OPTIMAL`, one copy of every region, the
map to `SHADER_READ_ONLY_OPTIMAL`. A buffer that cannot be made comes back as its error.

`HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer and copies the data into it when it
makes it. The copy command runs when the frame runs, after `ExecuteIteration` returns ([Lesson 15](lesson:15#step-6),
Step 6). From the second frame on, the map's layout before the copy is
`SHADER_READ_ONLY_OPTIMAL`, not `UNDEFINED`: an image [[moved]] from `UNDEFINED` may lose what it held, every tile
uploaded before.

@byhand
Q: Frame 74 loads (9, 8), then (10, 9). Where does (10, 9)'s region start in the buffer, and where in the map?
A: At 65536 bytes, one tile in; at (1280, 1152).
Q: Every region from the buffer's start?
A: Each tile of a frame shows the frame's first tile: tile (10, 9) shows (9, 8)'s texels. Two checks fail, the staging buffer's and the kept tile's, 4 of 6 (run a12).
Q: x and y swapped in `imageOffset`?
A: Tile (7, 8) goes to (1024, 896), tile (8, 7)'s place, and its own place keeps what its page held: 3 of 6 (run a13).
Q: The staging buffer a local of `Upload`?
A: It is destroyed before the frame runs. The layer reports each later command of the frame, from "vkCmdPipelineBarrier2(): was called in VkCommandBuffer ... which is now in an invalid state (instead of recording state) because the following objects bound to the command buffer were [[invalidated]]"{os|: 100 errors, 10 message IDs at the layer's limit of 10 each, stage 4 (run a14). The app itself ran to its end.|. Then the app crashes, exit code -11: stage 4 (run a14).}
Q: The buffer made with storage usage, not transfer source?
A: "vkCmdCopyBufferToImage(): srcBuffer (VkBuffer ...[staging]) was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_TRANSFER_SRC_BIT." (`VUID-vkCmdCopyBufferToImage-srcBuffer-00174`), 10 times, the layer's limit; stage 4 (run a15).
Q: The buffer made before the tiles are painted?
A: It holds the zeros the vector had: every tile is black, 3 of 6 (run a16).
Q: The map [[moved]] from `UNDEFINED` at every upload?
A: Every check passes (run a17): this GPU kept the texels. Vulkan does not promise it, so it is checked only by reading.

**Also required.** The README's world block as it is: the checks read its colours to within 3. The option `--seed`
(76). Both checked by the picture.

**Write** `Upload`, the README's world block, the member `staging_`, and the call of `Upload` after `Stream`.

@details Need a reminder? std::span and subspan
`std::span<T>` is a [[view]] of contiguous `T`s, an array's or a vector's, that copies none of them.
`std::span(v).subspan(offset, count)` is the `count` elements from `offset` on: a part of `v` to write into.
@end

@nudge
`HostBuffer` copies the data when it makes the buffer. What must already be in the vector?

@nudge
The contract keeps the staging buffer as a member until the next frame. Why may the next frame's `Upload` replace it?

@mine

@seen

## Step 13 · App B: the app, and a device for sparse levels {quick sim=13}

App B's first form runs and clears the whole target to the colour of the horizon:

```
VkClearColorValue horizon{{0.86f, 0.80f, 0.70f, 1.f}};   // the sky at the horizon: the whole frame, for now
```

**The contract.** `Setup` makes, in one step `"device"`, a device that draws and requires `sparseBinding` and
`sparseResidencyImage2D`. Each frame clears the target to the horizon, leaves it in `FinalLayout()`, and submits once.

Step 8's shape, with another name, another colour, and two features: the texture is made with no memory and bound a
level at a time. Not `shaderResourceResidency`: this shader never asks the residency code. The app binds the levels,
so it knows which have memory, and tells the shader (Step 16).

@byhand
Q: The device made without `sparseResidencyImage2D`?
A: Stage 4 (run b04): "vkCreateImage(): pCreateInfo->flags includes VK_IMAGE_CREATE_SPARSE_BINDING_BIT and imageType is VK_IMAGE_TYPE_2D, but sparseResidencyImage2D feature was not enabled." (`VUID-VkImageCreateInfo-imageType-00971`). The messenger lets it go on: the image is made, the levels arrive, and the run fails on the count, 1.

**Also required.** The class `Apps::Glass` in `Source/Glass.hpp` and `Source/Glass.cpp`; `main.cpp` only runs it.
Checked only by reading.

**Write** `main.cpp`, `Glass.hpp` and `Glass.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/floor.frag`, Step 16's.

## Step 14 · The levels, on the CPU {think sim=14}

A second step of `Setup`, `"levels"`, paints the glass's level 0 with the README's `PaintGlass`, makes each smaller
level from the one before, and encodes every texel as the texture stores it. One texel of a level from four, and one
colour encoded:

```
float red[4] = {1.f, 1.f, 0.f, 0.f};           // the red of four texels of level k - 1: two red, two blue
float mean = (red[0] + red[1] + red[2] + red[3]) / 4.f;   // 0.5: level k's red at the texel over them
Formats::TexelValue glass{{178 / 255.0, 34 / 255.0, 52 / 255.0, 1.0}};   // glass B22234: 178, 34, 52
std::vector<std::byte> encoded = Formats::EncodeTexel(VK_FORMAT_R5G6B5_UNORM_PACK16, glass).Value();   // 06 B1: the word B106
uint16_t word = 22u << 11 | 8u << 5 | 6u;      // red 22 of 31 on top, green 8 of 63, blue 6 of 31
```

**The contract.** `"levels"` keeps eleven byte arrays: level k is `1024 >> k` texels on a side, level 0 `PaintGlass` of
the seed. Each other texel the mean of the four texels of the level before that it covers, channel by channel.
Every texel encoded by `EncodeTexel` as `VK_FORMAT_R5G6B5_UNORM_PACK16`, alpha 1. One log line with the total size.
A texel the encoder refuses comes back as its error.

Level k's texel (x, y) covers level k - 1's texels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1) and (2x + 1, 2y + 1). Their mean
is what a pixel that covers all four should see. That is the chain Lesson 29, Step 1 builds, here on the CPU, down to
level 10, 1 by 1. `R5G6B5_UNORM_PACK16` is one 16-bit word a texel: red in its top 5 bits, green in the middle 6, blue
in the low 5 (Lesson 49, Step 2). Each is a normalized number of its bits ([Lesson 49](lesson:49#step-3), Step 3).
`EncodeTexel` ([Lesson 49](lesson:49#step-13), Step 13) does all of that for one texel and returns its bytes, low byte
first.

@byhand
Q: The texel above, read back by the GPU: what colour?
A: 22 / 31, 8 / 63 and 6 / 31 of 255: 181, 32, 49. The spec's R5G6B5 check reads that colour at pixel (300, 480).
Q: How many bytes is the whole chain, level 0 to level 10?
A: 1398101 texels, 2796202 bytes: 2730 KiB, the log's number (`renders/trace.out`). As RGBA8, twice that.
Q: Red and blue swapped (the bytes of `B5G6R5`)?
A: The word is `6 << 11 | 8 << 5 | 22`, 0x3116: the colour check fails, 4 of 5 (run b10).
Q: Each level one texel of the four, not their mean?
A: The coarse levels are no longer the glass's means: the far floor flickers from pixel to pixel, and its check fails, 4 of 5 (run b08).
Q: Every texel encoded as `R8G8B8A8`, four bytes?
A: The copy still takes two bytes a texel, from bytes laid out four a texel. The run shows three checks failing: pixel (300, 480) reads 128, 225, 182, and the near floor's mean brightness and the far floor's spread are out of range, 2 of 5 (run b11).

**Also required.** The README's glass block as it is (`kCells`, `kLead`, `kGlass`, `kLeadColour`, `Rgb`, `HexToRgb`,
`PaintGlass`); the option `--seed` (76). The picture checks them.

**Write** the step `"levels"` (`PaintLevels`), the README's block, and the member `encoded_`.

@nudge
Level k's side is 1024 halved k times. Which four texels of level k - 1 does texel (x, y) of level k cover?

@nudge
`EncodeTexel` returns a `Result` of bytes. How do you take them out, and where do they go?

@mine

@seen Still stage 3.

## Step 15 · The texture, with no memory {quick sim=15}

A third step of `Setup`, `"texture"`, makes the texture with no memory, as Step 9 made the map, with eleven levels;
`Cleanup` destroys its view and the image. The texture's tiles, from the layout `QuerySparseLayout` gave here
(1024 by 1024, 11 levels; `renders/trace.out`):

```
glass.tile = {256u, 128u};                     // R5G6B5_UNORM_PACK16's tile here: 256 x 128 texels
glass.mipTailFirstLevel = 3u;                  // this GPU's tail: levels 3 to 10, bound whole
VkExtent2D level0 = GpuMemory::TilesInLevel(glass, 0u);   // 4 x 8
VkExtent2D level2 = GpuMemory::TilesInLevel(glass, 2u);   // 1 x 2: 256 x 256 texels
bool tail = GpuMemory::IsInMipTail(glass, 3u); // true: level 3, 128 x 128, is in the tail
uint64_t tiles = GpuMemory::TileCount(glass);  // 42: 32 + 8 + 2, the tail bound apart
```

**The contract.** `"texture"` makes a 1024 by 1024 `R5G6B5_UNORM_PACK16` image of 11 levels, usage sampled and transfer
destination, the two sparse flags, with `vkCreateImage`. It keeps its [[layout]] and sets the finest level with memory,
`firstResident_`, to 11, one past the last: none. It logs one line and makes a view of all eleven levels.

A tile of this 16-bit format is 256 by 128 texels, 64 KiB. Levels 0 to 2 are tiled; on this GPU levels 3 to 10, each
smaller than a tile, are the mip tail, bound as one range through the image's opaque memory (Lesson 73, Step 3). The
[[reference]] app's log:

@terminal renders/trace.out 17-24

`ImageViewDesc`'s `range` gives the view's levels: level 0, eleven levels.

@byhand
Q: Level 1's tiles, and its memory?
A: 2 by 4 tiles, 512 KiB.
Q: A GPU with no tail: how many tiles?
A: 50: every level from 3 to 10 has one tile of its own.
Q: The image made `R8G8B8A8_UNORM`, its bytes still R5G6B5?
A: Stage 4 (run b12). Each texel of the image now takes 4 bytes where the buffer holds 2, so every copy runs past the buffer's end: "vkCmdCopyBufferToImage(): pRegions[0] is trying to copy 16384 bytes to/from the (VkBuffer ...[staging]) which exceeds the VkBuffer total size of 10922 bytes." (`VUID-vkCmdCopyBufferToImage-pRegions-00171`), 9 errors in all.

**Also required.** The view of all eleven levels: a view's levels start at its range's first level
([Lesson 48](lesson:48#step-5), Step 5), so a view from level 2 would read every level two coarser than asked. Checked
only by reading.

**Write** the step `"texture"` (`MakeTexture`), `Cleanup`, and the members `texture_`, `textureDesc_`, `layout_`,
`textureView_` and `firstResident_`.

@mine

@seen Still stage 3: the texture is first made at Step 16.

## Step 16 · The floor's shader, its set, its pipeline, and the draw {think sim=16}

`floor.vert` and `floor.frag`, and `"set"`, `"pipeline"` and a frame that draws. The fragment shader draws a floor going
away to the horizon. For each pixel of the floor it works out the level of detail wanted there. It reads the
texture at the larger of that and the finest level with memory, which the app pushes. Pixel (256, 264), worked on the
CPU with `FloorUv`, the README's floor coordinate as one function (Step 5):

```
glm::vec2 here = FloorUv(256.5f, 264.5f) * 1024.f;          // (1.26, 646.87): in texels of level 0
glm::vec2 down = FloorUv(256.5f, 265.5f) * 1024.f - here;   // (-0.01, -3.97): to the pixel below
glm::vec2 across = FloorUv(257.5f, 264.5f) * 1024.f - here; // (2.53, 0): to the pixel on the right
float wanted = std::log2(std::max(glm::length(across), glm::length(down)));   // 1.99: rho is 3.97
float read = std::max(wanted, 2.f);            // 2: at frame 8 the finest level with memory is 2
```

That is Lesson 29, Steps 2 and 7: ρ is the larger change of the texel position to the next pixel, across or down, and
the level is log2 ρ. In the shader the changes are `dFdx` and `dFdy` of the texel position, the floor
coordinate times `textureSize(glass, 0)`.

**The contract.** `floor.frag`:

- below the horizon, the glass read with `textureLod` at the larger of the level wanted and `firstResident`, faded by
  the fog;
- above it, the sky;
- in the bar's rows, cell k lit when k is at least `firstResident`.

The C++ side: Step 10's set, pipeline and draw, with a linear sampler that also blends two levels and
repeats, and the push constant `Residency`, two floats, `firstResident_` and 11, pushed every frame.

Every pixel needs a floor coordinate, the sky too: derivatives are taken across a quad of four pixels
([Lesson 29](lesson:29#step-8), Step 8). The README's `max(below, 0.02)` gives a sky pixel a finite one: its depth
stops at 1 / 0.02 = 50, so a quad across the horizon still has derivatives. `texture()` would let the
GPU choose the level, and nothing would clamp it. The sampler: `SamplerBuilder` with `Filter::Linear`,
`MipmapMode::Linear` and `AddressMode::Repeat`. The texture, like the map, is [[moved]] once from `UNDEFINED` to
`SHADER_READ_ONLY_OPTIMAL` until an upload does it.

@byhand
Q: Row 263, the middle column?
A: ρ is just over 4: the level wanted is above 2, so the floor there reads level 2 by its own choice.
Q: Row 400, the middle column?
A: The change across is now the larger, 1.37 texels against 1.18 down: the level wanted is 0.46, and frame 8 reads level 2.
Q: Row 140?
A: About 6.14: far, coarse, and read where it wants.
Q: Pixel (79, 25) of the bar at frame 8?
A: Cell 2, lit: `firstResident` is 2. Stored 250, 219, 115, the spec's check of level 2. Pixel (53, 25) is cell 1, dark: 41, 46, 66.
Q: The floor read at the level it wants, no clamp?
A: Rows from 264 down in the middle read levels 0 and 1, which have no memory: the near floor is black, 3 of 5 (run b01).
Q: `texture()` in place of `textureLod`?
A: Stage 3 stops (run b15): `OpImageSampleExplicitLod` is required, `OpImageSampleImplicitLod` forbidden.
Q: The level from the smaller change? From the clamp alone, no level wanted? ρ as the level, no `log2`?
A: The far floor reads levels too fine (run b07) or level 2 everywhere (run b06): its check fails, 4 of 5. Without `log2`, stage 3 stops on `GLSL.Log2` (run b09).
Q: Only one of `dFdx` and `dFdy`?
A: Stage 3 stops on the one left out (runs b16 and b17).
Q: The sampler on the nearest level, not a blend of two?
A: Every check passes (run b13): the far floor's spread stays within the check's range. The run shows only that; the mistake is checked only by reading.

**Also required.** `floor.vert`: `map.vert` as it is. `floor.frag`:

- version 450;
- the glass a `sampler2D` at set 0, binding 0;
- the push block `Residency` (`float firstResident`, `float levels`, 8 bytes, the C++ struct's order);
- the README's floor coordinate, fog, sky and bar, and its four colours.

The checks read the bar's two cells and the floor's
colours; the block's order is checked only by reading.

**Write** `floor.vert`, `floor.frag`, `"set"`, `"pipeline"`, the struct `Residency`, and the frame's draw.

@nudge
Which function lets the shader choose the level, and what does it read below `firstResident`?

@nudge
`dFdx` and `dFdy` give two vectors. How does Lesson 29, Step 7 make one level from them?

@mine

@seen Every stage runs. No level has memory: `firstResident` is 11, the shader reads at level 11, which the sampler takes as the last level, 10, and that has no memory either: the floor is black, and every cell of the bar dark. Only the dark cell of level 1 is right.

## Step 17 · The levels arrive: memory and binds {think sim=17}

Each frame, before the draw, every level due by then that has not arrived arrives, the coarsest first. What frame 0
brings on this GPU, worked with Step 15's [[layout]]:

```
uint32_t firstResident = 11u;                  // no level has memory
uint64_t due = std::min<uint64_t>(11u, (0u + 1u) * 1u);   // 1: frame 0, one level a frame
uint32_t next = firstResident - 1u;            // 10: the coarsest level without memory
bool inTail = GpuMemory::IsInMipTail(glass, next);   // true: the whole tail arrives, levels 3 to 10
firstResident = glass.mipTailFirstLevel;       // 3
```

**The contract.** By frame f, the last `(f + 1) × levelsPerFrame` levels are due, at most 11. While `firstResident_`
is above 11 minus that, the next finer level arrives. A level outside the tail gets a memory object of its own, one page
a tile, every tile bound, checked and bound in one batch. The tail, the first time any level in it is due, gets one
memory object of `mipTailBytes`, bound whole. `firstResident_` follows, each arrival logs one line, and `Cleanup` frees
every level's memory after the image. A `--levels_per_frame` of 0 is `InvalidArgument`, a failed allocation
`VulkanCallFailed`.

What is due depends on the frame's number alone, so a frame that brings the tail brings no more than it
must. A level coarser than the finest with memory is never missing: the clamp keeps reads off every level finer than
`firstResident`, and only those. A level's tiles come from `TilesInLevel`; tile (x, y) takes page
`y × tiles across + x` of the level's memory (`MakeTileBind`). The tail is bound with `MakeMipTailBind` at offset 0,
never tile by tile ([Lesson 73](lesson:73#step-3), Step 3).

@figure arrivals

The [[reference]] app's log at `--frames 11`:

@terminal renders/trace.out 25-35

At `--frames 11` the capture is frame 10, when level 1 has memory, so the check "Level 1 has no memory at frame 8"
fails, as it must: the spec's checks are written for frame 8.

@byhand
Q: Frames 1 to 7: what arrives?
A: Nothing: `firstResident` is 3, and 11 minus the levels due is 3 or more until frame 8.
Q: Frame 8, then 9 and 10?
A: Level 2 (1 by 2 tiles, 128 KiB), then level 1, then level 0 (4 by 8 tiles, 2048 KiB): the last to cost anything is the largest.
Q: `--levels_per_frame 3`?
A: Frame 0 brings the tail (3 levels due, all of them in it), frame 1 nothing, frame 2 level 2, frame 3 levels 1 and 0.
Q: Every level at the first frame?
A: Every level has memory by frame 8 (its log: "levels 0 to 10 resident"), so the bar's cell for level 1 is lit. That check fails, 4 of 5 (run b02).
Q: Each level a frame late, `f × levelsPerFrame` due?
A: Level 2 has not arrived at frame 8: its cell is dark, 4 of 5 (run b14).

**Also required.** The coarsest missing level first: if a level came out of order and left a hole, the clamp at the
first bound level would still let the far floor read the hole. Fixit 76a, Lesson 77's warm-up, is that mistake; no run
here brought the levels in another order. Each level's memory freed after the image. Both checked only by reading.

**Write** `StreamLevel`, `StreamTail`, the option `--levels_per_frame`, the member `levelMemory_`, and the arrivals in
the frame, before the draw.

@details Need a reminder? std::min of two types
`std::min(a, b)` needs both of one type. `std::min<uint64_t>(11u, x)` names the type, so a `uint32_t` and a
`uint64_t` can be compared.
@end

@nudge
Which level is next while some have not arrived, and how do you know whether it is in the tail?

@nudge
A tail is bound as one range. Which of `BindSparse`'s two spans does it go in?

@mine

@seen The bar is lit from level 2 to 10: by frame 8 those levels have memory. The floor is still black: bound, never written, their pages read 0 here.

## Step 18 · The uploads {quick sim=18}

Each level that arrives gets its texels, Step 12's way, a whole level a region. Where each level of the tail starts in
its staging buffer:

```
VkDeviceSize level3 = 128u * 128u * 2u;        // 32768: level 3's bytes, so level 4's region starts there
VkDeviceSize level4 = level3 + 64u * 64u * 2u; // 40960: and level 5's
```

**The contract.** `Upload(first, last, cb)` puts the bytes of levels first to last - 1 one after another in one staging
buffer, kept until the next frame, and records one copy a level between the texture's two layout [[moves]].
`StreamLevel` ends by uploading its level, `StreamTail` every level of the tail; the frame first drops the last frame's
staging buffers.

`MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) makes a level's region from the image's description,
the level, its layers and where its bytes start in the buffer. A frame may bring more than one upload (the tail, or
`--levels_per_frame` above 1), so the frame keeps a list of staging buffers. The list is emptied at the start of the
next frame, after the framework has waited for this one's fence.

@byhand
Q: The staging buffer dropped when `Upload` returns?
A: The frame's command buffer becomes invalid: "VkBuffer ... [staging] was destroyed", {os|22 errors, stage 4|and then the app crashes, exit code -11: stage 4} (run b05).
Q: Each level bound, never uploaded in `StreamLevel`?
A: {os|3|2} of 5 (run b03): levels 2 to 0 read 0, so the glass's colour and the near floor fail. {os|The far floor passes on this GPU: its levels are in the tail, which `StreamTail` still uploads.|The far floor fails here too: its spread is 0.0268, where at least 0.0450 is due. In the Windows run it passed.}

**Write** `Upload`, the member `staging_`, and the calls in `StreamLevel` and `StreamTail`.

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 76
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours, on the RX 9070 XT. In a window, `RunApps.bat 76a window` and
`RunApps.bat 76b window`; both finished apps ran so here, each capture checked against its spec (`renders/window.out`):

@terminal renders/window.out

Then play: App A's README suggests `--frames 160`, `--budget 128` and `--uploads 1`; App B's, `--frames 11` and
`--levels_per_frame 3`.

@box At work
Virtual texturing runs both apps' loops at once. A texture far too large for memory is cut into tiles at every level.
The shaders draw with the tiles that are there, clamped by a small table of the finest resident level of each part of
the texture. They write which tiles and levels they wanted into a feedback buffer, often at a lower resolution than the
screen. The streamer reads it a frame or two later, loads and binds what was asked for most, evicts what has not been
used for longest, and lowers the clamp.
@end

# Where this shows up next

- [Lesson 77](lesson:77) is bandwidth as the limit.
