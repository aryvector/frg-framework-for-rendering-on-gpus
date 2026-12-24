lesson: 96
title: Deferred texturing
emoji: 🧵
kind: Shader
shape: 4
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 95, about ten minutes. A colleague's CPU copy of the rebuild puts every point it rebuilds at the
floor's near edge. Before you open a hint, say what the three weights add up to after each is divided by its vertex's
w.

@fixit 95a

# Before you start

@outcome
Two apps that sample their textures late, on your framework, and `RunApps` checks both. App A is a corridor of
painted tiles. Its first pass stores each pixel's texture coordinate, the coordinate's two rates of change and the
tile's place in a table of textures, and samples nothing. Its second pass samples every texture from what was stored,
filtering anisotropically by hand. App B is a mosaic floor of 1600 tesserae (a tessera is one small tile of a
mosaic) drawn as a visibility [[buffer]]. Its second pass rebuilds each pixel's coordinate and its rates from the
triangle alone. It samples the stone's part of one atlas of sixteen stones, compressed to BC1 on the CPU. Measured
first: a floor resolved with its rates taken six ways, and whether this GPU's sampler filters anisotropically through
`textureGrad`.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Which level of the texture {background}

A texture with a mip chain has a level for each size, each the one before averaged down by 2. Which level a sample
reads is set by how fast its coordinate changes from pixel to pixel. One texel a pixel is level 0; 64 texels a pixel
is level 6, the 1 by 1 average. `texture(tex, uv)` finds that rate itself. The GPU shades pixels in 2 by 2 blocks,
and takes the rate as a pixel's `uv` less its neighbour's in the block. Drawn forward, the block is always one
triangle's: the rasterizer adds pixels past the triangle's edge to fill it.

In a resolve pass the block is four pixels of the screen. At a tile edge, two can be one tile's, `u` near 1, and two the
next tile's, `u` starting again at 0. So the rate says a whole tile in one pixel, and the sampler takes the coarsest
level, 6, the 1 by 1 average of the whole checker.

@figure block

The resolve knows each pixel's triangle. `textureGrad` takes, with the coordinate, the two rates it is given: the
coordinate one pixel to the right and one pixel down, from the same triangle, less the coordinate here.

## Step 2 · Measured: the rates, six ways {background}

Sixteen tiles, 0.6 wide and 0.7 deep, and in front of them a narrow seventeenth, 0.03 wide and 0.4 deep, each its own
four vertices and coordinates from 0 to 1. The texture is a 64 by 64 checker of red and green cells with one blue
cell, its 7 levels, sampled linearly between texels and between levels; 256 by 192. Drawn forward, then
as a visibility [[buffer]] resolved six ways (`renders/measure96.cpp`, run by `renders/make.py`; what it printed is
`renders/make.out`). Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318).
The program's own messenger hears the layer's errors and lets every call go on; "the layer: nothing" means it heard
none (`renders/words.out`, where the layer's words would be, is empty):

@terminal renders/make.out 1-27

With the rates of the pixel's own triangle, {os|not one|only one} of the 9932 floor pixels was more than 8 off the forward frame.
With the hardware's, {os|793|798} were, all in 2 by 2 blocks of more than one tile: the seams. Level 0 forced
had no seams to blame: 6412 pixels wrong, the distance among them, where many texels fall in one pixel and only a
coarser level averages them. With the vertical rate left out, {os|5766|5807} wrong, the level too fine everywhere the floor
recedes. With the horizontal rate left out, {os|148|149} wrong: the sampler follows the larger of the two rates, and on this
floor that is nearly always the vertical one. And the hardware's rates of the rebuilt coordinate, `dFdx` and `dFdy`
passed to `textureGrad`, put {os|797|808} pixels wrong, all in blocks of more than one tile: seams again, from the same 2 by 2
blocks.

@details Deeper: where the horizontal rate matters, and the blocks of the other runs
On the sixteen tiles the vertical rate is the larger at every one of their 9778 pixels, the horizontal at most 0.794 of
it. On the narrow tile it is the horizontal, 9.4 to 13.0 times the vertical over its 154 pixels, because a row
crosses its whole width of coordinates in 3.0 to 4.1 pixels. `renders/rates.py` worked this out from the camera and
the tiles; its output is `renders/rates.out`. Level 0 forced also has 875 wrong pixels in blocks of more than one
tile, but only because the far floor is wrong everywhere, edges and all. No rate is taken, so no block can spoil one.
The {os|797|808} of the last run are not the same pixels as `texture()`'s {os|793|798}.
@end

## Step 3 · Two ways to keep the rates {background}

Step 2's resolve rebuilt the rates from the pixel's triangle. There is a second way: take them where they are right,
in the first pass. Drawn forward, every 2 by 2 block is one triangle's (Step 1), so `dFdx` and `dFdy` there are the
forward frame's own rates. The first pass stores them beside the coordinate and samples nothing; the second pass reads
the three back at its pixel and samples. That is deferred texturing in its plainest form: what a texture needs is
stored, and the texture is sampled later, once a pixel.

The images the first pass stores into are [Lesson 65](lesson:65)'s G-[[buffer]], a geometry [[buffer]]: what the
first pass keeps for the second. App A's has three images, one for the coordinate, one for the rates, one for the
texture's place.

Stored, the rates cost bytes. App A keeps 8 bytes of coordinate (`R32G32_SFLOAT`), 8 of rates
(`R16G16B16A16_SFLOAT`) and 4 of the texture's place (`R32_UINT`): 20 bytes a pixel. A visibility [[buffer]] keeps 4
([Lesson 95](lesson:95#step-1), Step 1). Rebuilt, they cost work: App B keeps the 4, and its second pass
fetches the triangle and works the coordinate out three times a pixel, at the pixel and one pixel to each side.

A level stored in place of the two rates would not do. A far floor's pixel covers a patch of texture long one way and
short the other. Anisotropic filtering ([Lesson 28](lesson:28#step-9), Step 9) reads several samples along the
long side, each from the level of the short one: it needs both.

## Step 4 · Measured: this GPU's anisotropic filtering, through textureGrad {background}

Lesson 28 measured this GPU's anisotropic filtering with `texture()`: the far rows of its floor kept their squares a
little longer. A second pass samples with `textureGrad`. App A's [[reference]] app ran with one sample a pixel
(`--taps 1`), the device asking for `samplerAnisotropy`. The sampler's anisotropy was set to 1 and 16,
through `textureGrad` with the stored rates and through `texture()` (`renders/aniso.out`). Validation layer 1.4.357
was on; the script counts the log's lines of ERROR and of hazards. Line 2 is the framework's own log line as it makes
the instance:

@terminal renders/aniso.out 1-7

Through `textureGrad`, the sampler's anisotropy changed {os|no pixel: this GPU applies it only to the rates it takes
itself.|136966 of the 262144 pixels, about as many as through `texture()`: this GPU applies it to the rates it is given
too. On Windows, with an older version of lavapipe (Mesa 25.2.8; here 26.3.3), it changed no pixel.} Lesson 28 quotes the specification: "the particular scheme for anisotropic texture filtering is
implementation-dependent". So App A filters by hand, with samples of its own along the long side, which runs on any
GPU. What a hardware GPU does was not measured: none was run.

## Step 5 · Two apps: a corridor textured late, a mosaic from an atlas {background}

**App A, a corridor of tiles, textured late.** A floor 4 tiles wide and two walls 3 tiles high, 24 rows deep: 240
tiles. Each has four corners and coordinates of its own, 0 to 1 across it, so the coordinate jumps from 1 back to 0
at every tile's edge, as Step 1's did. Six painted materials, each 64 by 64 with its 7 levels, and the missing
material, in one table of textures ([Lesson 42](lesson:42#step-1), Step 1): a tile carries its texture's place in it.
The first pass stores the coordinate, its two rates and the place plus 1. The second pass reads them back and
filters anisotropically by hand (Step 4), with at most `--taps` samples a pixel, 16 unless told.

App A builds the table from its parts, as App 95a does, because its README asks for each part. Lesson 42's
`BindlessTable` would do as well: its `Create` accepts a device made with the same six descriptor-indexing
features (run a40 of [Lesson 95](lesson:95#step-13), Step 13).

**App B, a mosaic from an atlas.** A floor of 40 by 40 tesserae, each a square of side 0.86 in a cell of 1, turned a
little at random, its stone chosen by rings and rays: 1600 tesserae, 3200 triangles. The first pass is Lesson 95's,
the triangle's number plus 1 ([Lesson 95](lesson:95#step-1), Step 1). Sixteen stones are one texture, an **atlas**,
four by four, so the second pass needs one texture and no table. A stone's part of the atlas is a quarter of it each
way: the coordinate is [[moved]] into that part, and its rates are a quarter as large.

**What an atlas adds.** Its levels must stop while a texel is still one stone's. The atlas is compressed to BC1
([Lesson 51](lesson:51#step-4), Step 4): a block of 4 by 4 texels in two colours and two between them. At level 4,
16 by 16, a stone is one block; below it a block would hold four stones, so the atlas has 5 levels. And the linear
filter must not reach the stone beside it: Step 17 keeps the coordinate half a texel inside its stone.

@figure atlas

## Step 6 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time (`renders/variants/*.patch`), and each change run as `RunApps` runs
it, with the [[reference]] framework. What `RunApps` printed, without the Why and Hint paragraphs, is in
`renders/appvariants.out`. So are the first ten lines of errors and warnings of each log, and the number of pixels
each picture differs in from its app's own. Run b03 is App B one step before the end. The build steps' By-hand
answers name these runs.

Every run is with validation layer 1.4.357 on lavapipe. The framework's messenger logs what the layer reports and lets
the call go on. So a run the layer reports in still draws its picture, and fails at the end of stage 4, on the count
of errors. Every check fails in at least one run. {os|Five|Seven} mistakes change nothing `RunApps` sees here (a12, a27, a34,
b12, b25{os||, and a08 and b14, which layer 1.4.357 reports and layer 1.4.370 does not}); the steps that make those parts say so.

@details Deeper: every run, in one table
Each check is named by a few words of its title.

- In App A: the sky, its own texture, the seam, the tile's edge, the coarser level, the wall's lines, the far floor,
  the long side and centred.
- In App B: the grout, adds 1, takes the 1 off, the tessera's edge, the rates [[moved]], the neighbour's stone, one
  stone a block, no black, its own code and the colours.

Stage 3's two checks read the shader, not the picture.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail, and what shows |
|---|---|---|---|---|
| a01 | 96 | the rates taken in the second pass, `dFdx` and `dFdy` of the stored coordinate | stage 5, 8 of 9 | the seam |
| a02 | 96 | every sample at level 0, `textureLod`, the rates not used for the level | stage 5, 7 of 9 | the coarser level, the wall's lines |
| a03 | 96 | the rates stored in an 8-bit target, `R8G8B8A8_UNORM` | stage 5, 6 of 9 | the coarser level, the wall's lines, the far floor |
| a04 | 96 | one rate stored, the longer, as both | stage 5, 7 of 9 | the wall's lines, the long side |
| a05 | 96 | the place stored without its 1 | stage 5, 1 of 9 | all but the sky |
| a06 | 96 | the vertical rate stored as `dFdx` again | stage 5, 6 of 9 | the wall's lines, the far floor, the long side |
| a07 | 96 | no hand-over between the passes (Step 9: each target's barrier and change of layout) | stage 4 | a validation error and a hazard at the second pass's draw, for each of the three targets (`VUID-vkCmdDraw-imageLayout-00344`); the picture right |
| a08 | 96 | the G-[[buffer]]'s sampler left linear, the builder's default | {os|stage 4|passes, 9 of 9} | {os|a validation error at the draw, for the place target (`VUID-vkCmdDraw-magFilter-04553`)|none} |
| a09 | 96 | each sample with `texture()`, the level left to the GPU | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| a10 | 96 | the G-[[buffer]] read through its sampler, with `texture()` | stage 3, 0 of 2 | "The second pass reads the G-[[buffer]] with texelFetch", "Nothing is sampled at a level the GPU works out" |
| a11 | 96 | the second pass's pipeline with the builder's default cull mode | stage 5, 0 of 9 | all: every checked pixel black |
| a12 | 96 | the place target not cleared, loaded with `DONT_CARE` | passes, 9 of 9 | none: the picture the same; checked only by reading it |
| a13 | 96 | only level 0 of each texture copied: one region of the seven | stage 5, 7 of 9 | the coarser level, the long side |
| a14 | 96 | the first pass's pipeline with the builder's default cull mode | stage 5, 7 of 9 | the coarser level, the wall's lines: the right wall not drawn |
| a20 | 42 | a tile given its material's number, not its place in the table | stage 5, 1 of 9 | all but the sky |
| a21 | 42 | the index into the table without `nonuniformEXT` | stage 5, 5 of 9 | the seam, the tile's edge, the coarser level, the long side |
| a22 | 42 | the device without `runtimeDescriptorArray` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a23 | 42 | the device without `shaderSampledImageArrayNonUniformIndexing` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a24 | 42 | the table's pool without `UPDATE_AFTER_BIND` | stage 4 | a validation error at the allocation (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`) |
| a25 | 42 | a table with room for 4 textures | stage 4 | `Setup` fails, "the table of 4 textures is full", exit code 1 |
| a26 | 42 | every texture written to place 0 of the table | stage 4 | a crash, exit code -1073741819 |
| a27 | 42 | the table's binding without its four flags | passes, 9 of 9 | none: the picture the same; checked only by reading it |
| a30 | 28 | one sample a pixel: `--taps 1`, no anisotropic filtering | stage 5, 7 of 9 | the wall's lines, the long side |
| a31 | 28 | the samples spread along the short side | stage 5, 6 of 9 | the seam, the far floor, the long side |
| a32 | 28 | each sample read with the whole long rate, not cut by their number | stage 5, 6 of 9 | the seam, the wall's lines, the long side |
| a33 | 28 | the samples started at the coordinate, not centred on it | stage 5, 6 of 9 | its own texture, the seam, centred |
| a34 | 28 | the count of samples not capped by `--taps` | passes, 9 of 9 | none: 486 pixels changed at the corridor's far end; checked only by reading it |
| a35 | 28 | the sampler's own anisotropy, 16, with `samplerAnisotropy`, and one sample | stage 5, 7 of 9 | {os|the wall's lines, the long side: the same picture as a30, pixel for pixel|the seam, the long side: 136966 pixels unlike a30's (Step 4)} |
| a36 | 28 | the sampler's own anisotropy, 16, on a device without `samplerAnisotropy` | stage 4 | `Setup` fails, `FeatureUnsupported`, naming `VUID-VkSamplerCreateInfo-anisotropyEnable-01070`, exit code 1 |
| b01 | 96 | the rates taken with `dFdx` and `dFdy` of the rebuilt coordinate | stage 5, 9 of 10 | the tessera's edge |
| b02 | 96 | the rates left as the stone's own, not a quarter as large | stage 5, 8 of 10 | the rates [[moved]], its own code |
| b03 | 96 | Step 16's state: the coordinate not kept inside its stone | stage 5, 8 of 10 | the rates [[moved]], the neighbour's stone |
| b04 | 96 | the atlas with 7 levels, down to 4 by 4 | stage 5, 9 of 10 | one stone a block |
| b05 | 96 | the inset of the finer level, the level rounded down | stage 5, 9 of 10 | the neighbour's stone |
| b06 | 96 | the stone's part of the atlas with its column and row swapped | stage 5, 4 of 10 | adds 1, takes the 1 off, the neighbour's stone, one stone a block, no black, the colours |
| b07 | 96 | the atlas sampled with `texture()`, the level left to the GPU | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| b10 | 95 | the first pass writes the number itself, without the 1 | stage 5, 6 of 10 | adds 1, the rates [[moved]], one stone a block, its own code |
| b11 | 95 | the second pass takes nothing off the [[id]] | stage 5, 7 of 10 | takes the 1 off, no black, the colours |
| b12 | 95 | the weights not corrected for perspective | passes, 10 of 10 | none: 80245 pixels changed; checked only by reading it |
| b13 | 95 | no hand-over between the passes | stage 4 | a validation error and a hazard at the second pass's draw (`VUID-vkCmdDraw-imageLayout-00344`); the picture right |
| b14 | 95 | the [[ids]]' sampler left linear, the builder's default | {os|stage 4|passes, 10 of 10} | {os|a validation error at the draw (`VUID-vkCmdDraw-magFilter-04553`)|none} |
| b15 | 95 | the device without `geometryShader` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| b16 | 95 | the second pass's pipeline with the builder's default cull mode | stage 5, 0 of 10 | all: every checked pixel black |
| b17 | 95 | the [[id]] read through the sampler, with `texture()` | stage 3, 0 of 2 | "The second pass reads the [[ids]] with texelFetch", "Nothing is sampled at a level the GPU works out" |
| b18 | 95 | the first pass's pipeline with the builder's default cull mode | stage 5, 1 of 10 | all but the grout: no tessera drawn |
| b20 | 51 | each block's smaller colour first | stage 5, 9 of 10 | no black |
| b21 | 51 | a block's codes taken column by column | stage 5, 8 of 10 | the rates [[moved]], its own code |
| b22 | 51 | R5G6B5 with red and blue the other way round | stage 5, 1 of 10 | all but the grout |
| b23 | 51 | the atlas made as `BC1_RGB_SRGB` | stage 5, 1 of 10 | all but the grout |
| b24 | 51 | each level's offset counted at 4 bytes a texel, as for `R8G8B8A8` | stage 4 | validation errors at the copy (`VUID-vkCmdCopyBufferToImage-pRegions-00171`) |
| b25 | 51 | the device without `textureCompressionBC` | passes, 10 of 10 | none: the picture the same; checked only by reading it |

Exit code -1073741819 is 0xC0000005, an access violation: the program read or wrote memory it had no right to.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/96a/Source/` (new) | `main.cpp`, `Tiles.hpp`, `Tiles.cpp`, `Shaders/scene.vert`, `Shaders/gbuffer.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 8 to 12 |
| `Apps/96b/Source/` (new) | `main.cpp`, `Mosaic.hpp`, `Mosaic.cpp`, `Shaders/tessera.vert`, `Shaders/ids.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 13 to 17 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, its
numbers, its option, its checks, the shaders' declarations, and blocks of code to copy. The checks depend on those
blocks to the pixel: App A's painter of its textures and their levels, App B's floor and its painter of the stones.
Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. App A also uses [Lesson 42](lesson:42) (one table of
textures) and [Lesson 28](lesson:28) (anisotropic filtering); App B, [Lesson 95](lesson:95) (the visibility
[[buffer]]) and [Lesson 51](lesson:51) (BC1).

`RunApps.bat 96` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 96a` runs only App A. Run `RunApps.bat 96a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a frame of sky {quick sim=8}

App A's first form runs and clears the target to the sky's colour at the horizon, and draws nothing. The colour, as the
code will give it:

```
VkClearColorValue horizon{{0.80f, 0.88f, 0.97f, 1.f}};  // the sky at the picture's bottom: r 0.80, g 0.88, b 0.97, alpha 1
long red = std::lround(horizon.float32[0] * 255.f);     // 204: the target keeps a byte, the value times 255, rounded
```

**The contract.** `Setup` makes, in one named step `"device"`, a device from a `DeviceFeatureSet` that asks for a queue
family that can draw. Each frame clears the whole target to the horizon's colour, leaves it in `FinalLayout()`, and
submits once.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for a queue family that can draw with
`GraphicsOperations()`, and `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) makes the device from it. Keep the
device in a function of its own, `MakeDevice`: Step 11 adds what a table of textures needs. The frame starts with the
target in `UNDEFINED`. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to
`TRANSFER_DST_OPTIMAL`, the layout `vkCmdClearColorImage` writes in (`VUID-vkCmdClearColorImage-imageLayout-01394`),
and after the clear to `FinalLayout()`, the layout the framework captures it from.

@byhand
Q: Which colour, as bytes, does this frame leave in every pixel?
A: rgb(204, 224, 247): 0.80, 0.88 and 0.97, each times 255 and rounded. No check reads it: from Step 9 on the second pass draws every pixel.

**Also required.** The class `Apps::Tiles` in `Source/Tiles.hpp` and `Source/Tiles.cpp`, with a private `MakeDevice`;
`main.cpp` only runs it (the README's names). One `Submit` a frame (`Framework/App.hpp`: a second is refused). Both
checked only by reading.

**Write** `main.cpp`, `Tiles.hpp` and `Tiles.cpp`.

@details Need a reminder? A move
`std::move(features)` hands the set to `CreateDevice` instead of copying it. A `DeviceFeatureSet` owns its structures
and cannot be copied, so the move is the only way to pass it on. After the move, `features` is not used again.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The G-buffer, and a pass that shows it {think sim=9}

Two more steps of `Setup` and two new shaders, `Shaders/fullscreen.vert` and `Shaders/resolve.frag`, in a first form.
The second pass is built first, in a form that shows what the first pass stored. The moment Step 10 draws its first
tiles, they are on the screen, and every later step changes a picture you can look at. The G-[[buffer]]'s size, the
triangle that covers the screen, and the sky at the pixel the check "Where no tile is, the sky" reads:

```
uint32_t bytes = 8 + 8 + 4;                       // 20 a pixel: R32G32_SFLOAT, R16G16B16A16_SFLOAT, R32_UINT
uint32_t gbuffer = 512 * 512 * bytes;             // 5242880 bytes: the three targets of a 512 by 512 frame
int vertex = 2;                                   // fullscreen.vert's third vertex
int x = ((vertex << 1) & 2) * 2 - 1;              // -1: the left edge
int y = (vertex & 2) * 2 - 1;                     // 3: a whole screen's height below its bottom edge
glm::vec3 zenith{0.20f, 0.38f, 0.75f}, horizon{0.80f, 0.88f, 0.97f};   // the sky at the top, and at the bottom
float down = 40.5f / 512.f;                       // 0.079: pixel (256, 40)'s centre, counted from the top
glm::vec3 sky = glm::mix(zenith, horizon, down);  // (0.247, 0.420, 0.767): stored rgb(63, 107, 196), the check's sky
```

**The contract.** `Setup` adds `"g-buffer"` (three targets, a nearest sampler, one set reading them) and `"resolve"`.
Each frame: a first pass clears the three to 0, the hand-over, and a second pass of 3 vertices over the target.

| Location | Target | Format | Holds |
|---|---|---|---|
| 0 | `uvs` | `VK_FORMAT_R32G32_SFLOAT` | the coordinate, two floats |
| 1 | `rates` | `VK_FORMAT_R16G16B16A16_SFLOAT` | `dFdx` of u and v, then `dFdy` of u and v: four half-floats |
| 2 | `places` | `VK_FORMAT_R32_UINT` | the texture's place plus 1; 0, the clear, is "no tile here", the sky |

Each target is made with `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19), with colour-attachment and sampled
usage ([Lesson 95](lesson:95#step-9), Step 9). The first pass renders into the three in the order of the location
column. The **hand-over** after it is `TransitionImage` of each target from `COLOR_ATTACHMENT_OPTIMAL` to
`SHADER_READ_ONLY_OPTIMAL`: it waits for the pass's writes and puts the image in the layout the set names. The set
comes from a `DescriptorAllocator` ([Lesson 30](lesson:30#step-18), Step 18), with a [[layout]] of three bindings
([Lesson 30](lesson:30#step-11), Step 11), written by a `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11).
`texelFetch` reads a texel by its address, so no filter runs, but a combined image sampler still needs a sampler: one
nearest sampler from `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24) serves all three. The second pass's
pipeline, from `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-24), Step 24), needs `SetCullMode` none
([Lesson 21](lesson:21#step-17), Step 17): this triangle's corners run the way the builder's default removes
([Lesson 95](lesson:95#step-4), Step 4).

@byhand
Q: The rates stored in an 8-bit target, `R8G8B8A8_UNORM`?
A: A rate is a small number, often below 0: an 8-bit unsigned format clamps the negative ones to 0 and rounds the small ones to steps of 1/255. The far walls and floor read too fine a level, and three checks fail, 6 of 9 (run a03).
Q: The place target loaded with `DONT_CARE`, not cleared?
A: The same picture, pixel for pixel, and the layer said nothing (run a12): on this GPU the target's memory held zeros. Checked only by reading.
Q: No hand-over?
A: The layer reports the second pass's draw once for each target, "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`), and three hazards, "READ_AFTER_WRITE hazard detected". The framework's messenger lets the draw go on: the picture is right, and stage 4 fails at the run's end, on the count of errors (run a07).
Q: The builder's sampler, linear, the default?
A: {os|The layer|Layer 1.4.370 says nothing, and all 9 checks pass (run a08). Layer 1.4.357, on Windows,} reports the draw for the place target: "VK_FILTER_LINEAR ... but image view's ... format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT" (`VUID-vkCmdDraw-magFilter-04553`), and stage 4 fails{os| (run a08)|}. An integer format allows no linear filter ([Lesson 95](lesson:95#step-9), Step 9).
Q: The second pipeline with the builder's default cull mode?
A: Nothing of the second pass is drawn, and every checked pixel fails, 0 of 9 (run a11).

**Also required.** `fullscreen.vert` as App 95a's, the trace's corners. `resolve.frag` with the README's set 0: a
place of 0 is the sky, the trace's `mix` by the pixel's height; any other shows the stored coordinate, u in red and v
in green. Stage 3's check "The second pass reads the G-[[buffer]] with texelFetch" looks for `OpImageFetch`: read with
`texture()`, both of stage 3's checks fail (run a10).

**Write** the steps `"g-buffer"` and `"resolve"`, a first pass that clears and stores, the hand-over, the second pass,
and the two shaders.

@nudge
The first pass's three attachments and the fragment shader's three outputs of Step 10: in which order must the
attachments go?

@nudge
A combined image sampler needs a sampler even when `texelFetch` filters nothing: which filter does `R32_UINT` allow?

@mine

@seen Every stage runs now. The picture is sky from edge to edge: every place is 0, and your second pass drew each
pixel of it. The checks on tiles read things that are not drawn yet.

## Step 10 · The corridor, and a first pass that stores {think sim=10}

Two more steps of `Setup` and two new shaders, `Shaders/scene.vert` and `Shaders/gbuffer.frag`. `"scene"`, before
`"g-buffer"`, makes the corridor's 240 tiles, their two buffers and the camera's matrix; `"first pass"`, after it,
builds the pipeline that draws them into the three targets. The numbers use `FloorAt(camera, pixel)`, a helper of
this trace. It finds from the camera the floor point a pixel's centre shows, as (tiles across from the left wall,
tiles deep from the first row):

```
uint32_t tiles = 24 * (4 + 3 + 3);                     // 240: each row, 4 floor tiles and 3 on each wall
uint32_t triangles = 2 * tiles;                        // 480: the README's line, "240 tiles, 480 triangles"
glm::vec3 eye{0.f, 1.f, 1.5f}, aim{0.f, 0.8f, -10.f};  // the README's camera: from eye, looking at aim
glm::mat4 camera = Common::Perspective(glm::radians(60.f), 1.f, 0.1f, 100.f) *
                   Common::LookAt(eye, aim);           // aspect 1: the target is 512 by 512
glm::vec2 at = FloorAt(camera, {400.5f, 480.5f});      // (2.622, 0.393): row 0, column 2, a slate tile, uv (0.622, 0.393)
glm::vec2 dx = FloorAt(camera, {401.5f, 480.5f}) - at; // (0.0043, 0.0000): one pixel right, u grows a little
glm::vec2 dy = FloorAt(camera, {400.5f, 481.5f}) - at; // (-0.0027, -0.0082): one pixel down, nearer the camera
```

**The contract.** The first pass draws every tile and stores, for each pixel, the coordinate, `dFdx` and `dFdy` of it,
and the tile's material number plus 1 (its place in a table comes in Step 11). `MakeScene` logs the README's line.

The README gives the corners' order and the six indices, and the
three lines that lay the floor and the two walls. A corner, `TileVertex`, is 24 bytes: a position, a coordinate and a
place, at locations 0, 1 and 2 of one binding, in `R32G32B32_SFLOAT`, `R32G32_SFLOAT` and `R32_UINT`. The two buffers
are `HostBuffer`s ([Lesson 15](lesson:15#step-19), Step 19), bound with `BindAsVertexBuffer` and `BindAsIndexBuffer`
([Lesson 21](lesson:21#step-26), Step 26). `Common::Perspective` and `Common::LookAt` (given, in `Common/Maths.hpp`)
make the camera, as the trace does; their product is a push constant for the vertex stage. Seen from inside, no tile
hides another, so the pass has no depth target. And no culling. The README builds both walls from the same two edges,
along the corridor and up. So their corners run in the same order, and from inside one wall is seen from its back.

**The maths.** `gbuffer.frag` runs drawn forward, so its 2 by 2 blocks are one triangle's (Step 1), and `dFdx` and
`dFdy` of the coordinate there are the forward frame's own rates. They are numbers like the trace's `dx` and `dy`, in
the tile's units: 1 is the whole tile.

@question 0.28 0.01
**The rate in texels.** At (400, 480), `dx`'s u is 0.0043 of the slate tile. The slate is 64 texels across at level
0: how many texels a pixel is that?
@hint
Times 64.
@worked
0.0043 × 64 = 0.28: one pixel to the right moves the coordinate about a quarter of a texel. `dFdx(uv)` there holds
(0.0043, 0.0000), in the tile's units; Step 11 reads a level from it.
@end

**Also required.** `scene.vert`: the README's inputs and push block `Camera`; out the coordinate and the place, at
locations 0 and 1. `gbuffer.frag`: out the coordinate, its two rates and the place plus 1, in the table's order of
Step 9. Its edge cases:

- the rates taken here, in the first pass, never in the second;
- both rates, x first, then y;
- the place an integer input, which a fragment shader must take `flat` (one corner's value, as it is);
- the 1 added here, so that 0 stays the sky.

Static-assert that `TileVertex` is 24 bytes.

**Write** the steps `"scene"` and `"first pass"`, the draw inside the first pass, and the two shaders.

@byhand
Q: The rates taken in the second pass instead, `dFdx` and `dFdy` of the stored coordinate?
A: (59, 254), the lime tile's first column of texels, comes out pale yellow, rgb(197, 214, 78), the lime's yellow and green blended. Its rate along x said a whole tile in one pixel: a seam at every tile's edge, 8 of 9 (run a01).
Q: The vertical rate stored as `dFdx` again?
A: The far floor's spread is 0.2218, noise, where 0.07 to 0.12 is due, and three checks fail, 6 of 9 (run a06).
Q: One rate, the longer, stored as both?
A: The far right wall's lines are gone, a spread of 0.0403, 7 of 9 (run a04).
Q: The place stored as it is, without the 1?
A: Every tile reads the texture before its own, and the near slate tile shows the missing material: 1 of 9 (run a05).
Q: The place a `uint` input of `gbuffer.frag` with no `flat`?
A: glslangValidator 16.4.0, the SDK's, refuses it: "ERROR: noflat.frag:2: 'uint' : must be qualified as flat in". The vertex shader's `uint` output without `flat` compiles (`renders/flat.out`).
Q: The first pipeline with the builder's default cull mode?
A: The right wall is not drawn: 48205 pixels changed, all at x 291 to 511. (315, 262), which the check "A far tile reads a coarser level" reads, is sky, rgb(129, 162, 220). The far right wall's spread is 0.0385: 7 of 9 (run a14).

@details Need a reminder? offsetof
`offsetof(S, m)` is the byte where member `m` starts inside struct `S`, worked out by the compiler. A vertex
attribute names its member that way, so the numbers follow the struct when it changes.
@end

@nudge
The walls' tiles have their "up" edge along y and their "along" edge along -z; the floor's "up" is along -z. Which
lines of the README do you copy exactly?

@nudge
`gbuffer.frag` writes three outputs: which formats in the pipeline must they match, and in which order?

@mine

@seen The corridor, in the stored coordinates: each tile black at its first corner, red at the end of its edge along,
green at the end of its edge up, yellow at the far corner. The checks on tiles read their textures, which Step 11
makes. The log has the line `240 tiles, 480 triangles`.

## Step 11 · The textures, every one in a table {think sim=11}

A new step of `Setup`, `"materials"`, before `"scene"`, paints the README's seven textures and makes each one's
levels. It fills an image with them and puts them all in one descriptor set, a table, at places an allocator hands
out. `AddTexture` does one texture. The second pass draws one triangle for the whole screen, so it cannot bind a
texture per tile. Every texture goes into one array, and a tile carries a place in it
([Lesson 42](lesson:42#step-1), Step 1). One texture's levels, and two places:

```
uint32_t levels = Resources::MipLevelCount({64u, 64u});   // 7: 64, 32, 16, 8, 4, 2 and 1 texels across
VkDeviceSize level1 = 64 * 64 * 4;                        // 16384: level 1 starts where level 0's bytes end
VkDeviceSize level2 = level1 + 32 * 32 * 4;               // 20480
std::vector<uint32_t> teal = PaintMaterial(5);            // texel 0 cream rgb(242, 235, 204), texel 1 teal rgb(13, 115, 115)
std::vector<uint32_t> next = NextLevel(teal, 64);         // level 1: every texel rgb(128, 175, 160), two of each averaged
Descriptors::BindlessIndexAllocator slots{16u, 1u};       // 16 places, 1 frame in flight
std::optional<uint32_t> missing = slots.Acquire();        // 0: the missing material goes in first
std::optional<uint32_t> slate = slots.Acquire();          // 1: material 0, the slate
uint32_t stored = *slate + 1;                             // 2: what the first pass stores for a slate tile
```

**The contract.** Each texture is an image of 7 levels, every level copied from one staging buffer, given a place by
`Acquire` and written into the table at that place; a tile's corners carry its material's place. The second pass
samples `materials[place - 1]` with `textureGrad`, at the stored coordinate, with the stored rates.

rgb(128, 175, 160) is the colour the check "A far tile reads a coarser level" expects: far away many texels fall in one
pixel, and only a coarser level gives their colour. `PaintMaterial` and `NextLevel` are the README's, and
`MipLevelCount` ([Lesson 26](lesson:26#step-12), Step 12) is what `SetFullMipChain` asks for. A level's region of the
copy is what `Resources::MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) returns for it at its byte
offset, and `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) runs the copy and waits.
`BindlessIndexAllocator::Acquire` ([Lesson 41](lesson:41#step-9), Step 9) hands out the next free place, or nothing
when the table is full. The table is App 95a's ([Lesson 95](lesson:95#step-13), Step 13), with the parts and the six
features the README lists. `RequiredBindingFlags()` ([Lesson 42](lesson:42#step-8), Step 8) and `Allocate` given the
count ([Lesson 42](lesson:42#step-9), Step 9) are Lesson 42's.

**The maths.** `textureGrad` takes its level from the rates it is given: log2 of the longer one's length in texels
(Step 2). `texture()` would take them from the pixel's 2 by 2 block, which in this pass spans tiles (Step 1).

@question 0 0
**A near level.** At (400, 480), Step 10's rates are `dx` (0.0043, 0.0000) and `dy` (-0.0027, -0.0082), of a tile
64 texels across. Which level does `textureGrad` read there?
@hint
The longer is `dy`: its length times 64, then log2. A level below 0 is held at 0.
@worked
`dy` is 0.0086 long, 0.55 texels: log2(0.55) = -0.86, below 0, so level 0. Near the camera a texel covers about two
pixels, and the sharpest level is the right one.
@end

**Also required.** The region of a level is made before its texels are appended, or its offset is the next level's.
`Acquire` returning nothing is an `Error` of `ErrorCode::OutOfMemory`, "the table of 16 textures is full". The
README's log line. `resolve.frag`: `GL_EXT_nonuniform_qualifier` and the README's set 1; a tile's colour is a
`textureGrad` of its texture in `materials`. Its edge cases:

- the index is the stored place less 1;
- it differs from pixel to pixel, so it is qualified `nonuniformEXT`;
- the coordinate and both rates are the stored ones, read with `texelFetch`;
- no sample whose level the GPU works out.

**Write** the step `"materials"` and `AddTexture`, the six features in `MakeDevice`, the places in `MakeScene`, the
second set in the pipeline and the frame, and the sample in `resolve.frag`.

@byhand
Q: A tile given its material's number, not its place?
A: The slate tile reads place 0, the missing material, magenta and black: 1 of 9 (run a20).
Q: Only level 0 copied, one region of the seven?
A: The other six levels are never written: (315, 262) comes out rgb(185, 111, 171) where rgb(128, 175, 160) is due, 7 of 9 (run a13).
Q: The index into `materials` without `nonuniformEXT`?
A: The check "A pixel at a tile's edge reads its own tile's texture" reads a candy stripe at (19, 487). That pixel takes the slate tile's texture beside it, and 5 of 9 pass (run a21).
Q: The pool without `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`?
A: The layer reports the allocation, "pSetLayouts[0] was created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT but the descriptorPool was created with VkDescriptorPoolCreateFlags(0)" (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`), stage 4 (run a24).
Q: The binding without its four flags?
A: The same picture, and the layer silent (run a27), although nine of the sixteen places are never written: by the specification only `PARTIALLY_BOUND` allows that, which no run here shows. Checked only by reading.
Q: The device without `runtimeDescriptorArray`, or without `shaderSampledImageArrayNonUniformIndexing`?
A: The layer reports the shader's module, "SPIR-V Capability RuntimeDescriptorArray was declared" (run a22) or "SPIR-V Capability SampledImageArrayNonUniformIndexing was declared" (run a23), both `VUID-VkShaderModuleCreateInfo-pCode-08740`. The messenger lets the call go on: the picture is right, and stage 4 fails on the count of errors. The other four features are checked only by reading.
Q: A table of 4 places for 7 textures?
A: `Acquire` gives nothing for the fifth, and `Setup` fails with "the table of 4 textures is full", exit code 1 (run a25).
Q: Every texture written at place 0?
A: The app crashes during its frame, after `Setup`, exit code -1073741819, an access violation, at stage 4 (run a26). The run does not show where; the likely reason is that places 1 to 6 were never written, and the tiles index them.
Q: Every sample at level 0, `textureLod`?
A: The far teal tile reads the few texels it lands on, rgb(56, 138, 132), and the far right wall is too noisy: 7 of 9 (run a02). With `texture()`, stage 3 stops on "Nothing is sampled at a level the GPU works out" (run a09).

@nudge
The missing material must have place 0: which texture must `AddTexture` be given first?

@nudge
`MakeBufferImageCopy`'s last argument is a byte offset: how many bytes have gone into the buffer before level k?

@mine

@seen The corridor in its materials. Two checks still fail, both on the far walls: one sample a pixel reads the level of
the footprint's long side and blurs its short side with it, and the plum tiles' lines go.

## Step 12 · Anisotropic filtering, by hand {think sim=12}

`resolve.frag` and the app, finished. App A gets its option, `--taps`, the most samples a pixel may take, 16 unless
told, and pushes it to the second pass each frame. The second pass filters each pixel anisotropically.

**The maths, whole.** A pixel's two rates are two sides of the patch of texture it covers: one pixel to the right, one
pixel down. Far down the corridor one side is many times the other ([Lesson 28](lesson:28#step-9), Step 9).
`textureGrad` with the two rates reads the level of the longer side (Step 2), and so blurs the short side as much as
the long one. The far right wall's plum lines, one texel thick every four, vanish into pink: a spread of 0.0403 where
0.085 to 0.115 is due (Step 11's picture, as run a30). The fix: cut the long side into n equal steps, n the long
side's length over the short's, rounded up, at least 1 and at most `--taps`. Each sample's footprint, a step by the
short side, is about as long as it is wide, and reads the level of the short side. Sample k of n sits at the
coordinate plus the step times (k + 0.5 - n / 2): from half the long side before the coordinate to half after it.
Their average covers the whole footprint. The longer side is found by comparing lengths: `dot(v, v)`, a vector's
squared length, keeps the order of lengths, and x wins a tie.

@figure aniso

A far slate tile on the floor, the pixel the check "The samples are centred on the pixel" reads, worked on the CPU
with Step 10's `FloorAt(camera, pixel)`:

```
glm::vec2 at = FloorAt(camera, {216.5f, 332.5f});        // (1.531, 3.750): row 3, column 1, a slate tile
glm::vec2 dx = FloorAt(camera, {217.5f, 332.5f}) - at;   // (0.0119, 0.0000): 0.76 of a texel across
glm::vec2 dy = FloorAt(camera, {216.5f, 333.5f}) - at;   // (0.0055, -0.0618): 3.97 texels down the corridor
bool xLonger = glm::dot(dx, dx) >= glm::dot(dy, dy);     // false: the long side is dy
float ratio = glm::length(dy) / glm::length(dx);         // 5.22
uint32_t count = uint32_t(std::clamp(std::ceil(ratio), 1.f, 16.f));   // 6 samples, with --taps 16
glm::vec2 step = dy / float(count);                      // (0.0009, -0.0103): a sixth of the long side
float first = 0.f + 0.5f - 0.5f * float(count);          // -2.5: sample 0 sits 2.5 steps before the coordinate
```

@question 4 0
**A cap.** The same pixel with `--taps 4`: how many samples?
@hint
The count is clamped between 1 and the taps.
@worked
`ceil(5.22)` is 6, clamped to at most 4: 4 samples, each a quarter of the long side, longer than wide.
@end

@question 2.5 0.001
**The last sample.** With 6 samples, how many steps after the coordinate does sample 5 sit?
@hint
k + 0.5 - n / 2, with k 5 and n 6.
@worked
5 + 0.5 - 3 = 2.5: samples 0 to 5 sit at -2.5, -1.5, -0.5, 0.5, 1.5 and 2.5 steps, centred on the coordinate.
@end

@question 1.99 0.01
**One sample's level.** One sample with both stored rates reads the level of the long side: log2 of its length in
texels. Which level?
@hint
The long side is 3.97 texels.
@worked
log2(3.97) = 1.99, level 2: four texels averaged across, where each of the six samples, a step of 0.66 texels by the
short side's 0.76, reads level 0. The one sample blurs across the corridor what only the length needed.
@end

**Write** `Anisotropic` in `resolve.frag`, of the place, the coordinate and the two rates, and the push block
`Filtering` of one `uint`, `taps`, as the README declares it; `main` writes its result, alpha 1. In the app:

- a member `taps_` of 16;
- `AddOption` ([Lesson 37](lesson:37#step-17), Step 17; given, in `Framework/App.hpp`) of `"taps"` in the constructor;
- a push-constant range of one `uint32_t` for the fragment stage;
- `vkCmdPushConstants` of it each frame.

Its edge cases:

- the longer rate by length, x on a tie;
- the shorter's length kept above a millionth of a millionth before it divides;
- the count from 1 to `taps`;
- each sample read with the step and the short rate, not the two stored rates.

@byhand
Q: One sample, `--taps 1`?
A: The same picture as Step 11's: the far right wall's spread 0.0403 where 0.085 to 0.115 is due, 7 of 9 (run a30).
Q: The samples spread along the short side?
A: A far lime tile on the left wall lands on one green line, rgb(41, 117, 27) where rgb(187, 208, 75) is due, and the far floor is noise: 6 of 9 (run a31).
Q: Each sample read with the whole long rate?
A: Every sample reads the level one sample would: as blurred as one sample, 6 of 9 (run a32).
Q: The samples started at the coordinate?
A: A far slate tile shows the texels a little further on, rgb(35, 61, 124) where rgb(82, 114, 172) is due: 6 of 9 (run a33).
Q: No cap at `--taps`?
A: 486 pixels changed, all in a band at the corridor's far end (x 202 to 309, y 266 to 275), and every check still passes (run a34). The band lies outside every pixel and region the checks read; the nearest are (315, 262) and the far floor's region from y 290 down. Checked only by reading.
Q: The sampler's own anisotropy of 16, the device with `samplerAnisotropy`, and one sample?
A: {os|The same picture as one sample alone, pixel for pixel (the comparison of runs a35 and a30 at the end of `renders/appvariants.out`), 7 of 9 (run a35): through `textureGrad` this GPU ignores it (Step 4).|Another picture than one sample alone: 136966 pixels differ (the comparison of runs a35 and a30 at the end of `renders/appvariants.out`), for this GPU applies it through `textureGrad` (Step 4). Still 7 of 9 (run a35): the far right wall keeps its lines, but "No seam where two tiles meet" fails, and so does the check of the long side. On Windows the GPU ignored it, and the two pictures were the same.} Without the feature, `SamplerBuilder::Build` refuses: "an anisotropy of 16 needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true) (VUID-VkSamplerCreateInfo-anisotropyEnable-01070)", and `Setup` fails, exit code 1 (run a36).

@nudge
`ceil` gives a `float`. Where does the `uint()` go, before or after the clamp?

@nudge
Each sample's own rates go to `textureGrad`: which two, so that each reads the level of the short side?

@mine

@seen All five stages pass, 9 of 9. The two checks on the far walls pass now: the far right wall keeps its plum lines,
and the far lime tile on the left wall its own colour.

## Step 13 · App B: the app, the ids, and a pass that shows them {think sim=13}

App B's files in a first form that runs: `main.cpp`, `Mosaic.hpp`, `Mosaic.cpp`, `Shaders/fullscreen.vert` and
`Shaders/resolve.frag`. Most of it is App A's Steps 8 and 9 with one target in place of three, and the [[ids]] are
App 95a's ([Lesson 95](lesson:95#step-9), Step 9). The second pass colours each pixel from its [[id]]: the grout for
0, and for any other number the README's `IdColour`. It scrambles each number into a colour, so neighbouring
numbers get unrelated colours:

```
glm::vec3 grout{0.16f, 0.14f, 0.12f};   // stored rgb(41, 36, 31): what every pixel shows until Step 14 draws
glm::vec3 first = IdColour(1);          // rgb(121, 55, 158): the id of triangle 0, its number plus 1
glm::vec3 second = IdColour(2);         // rgb(243, 110, 60): the next number, an unrelated colour
```

**The contract.** `Setup` runs `"device"`, `"ids"` and `"resolve"`. Each frame: the first pass clears the [[ids]]
(`R32_UINT`, the target's size) to 0 and stores them, the hand-over, and the second pass over the whole target.

The allocator is made once, with room for the two sets the app will have: 2 sets a pool, 2 combined image samplers and
2 storage buffers a set. This set gets a second binding, the atlas, in Step 16; the other set holds the floor's two
buffers, from Step 15. Nothing will ever write 0 into the [[ids]] (Step 14), so 0 stays "no tessera here".

@byhand
Q: No hand-over?
A: The layer reports the second pass's draw, `VUID-vkCmdDraw-imageLayout-00344`, and a hazard, "READ_AFTER_WRITE hazard detected": the picture is right, and stage 4 fails (run b13), as App A's run a07.
Q: The builder's linear sampler?
A: {os|`VUID-vkCmdDraw-magFilter-04553`, stage 4 (run b14), as App A's run a08.|As App A's run a08: layer 1.4.370 says nothing, and all 10 checks pass (run b14). Layer 1.4.357, on Windows, reports `VUID-vkCmdDraw-magFilter-04553`, stage 4.}
Q: The second pipeline with the builder's default cull mode?
A: Every checked pixel is black, rgb(0, 0, 0): 0 of 10 (run b16).
Q: The [[id]] read with `texture()`?
A: It is the only read of the [[ids]], so no `OpImageFetch` is left, and both of stage 3's checks fail (run b17).

**Also required.** App A's `Attachment` helper without its clear value: a value-initialised `VkClearValue` already
clears an integer target to 0. `resolve.frag` with set 0, binding 0 a `usampler2D` `ids`, the grout and the README's
`IdColour`. `fullscreen.vert` is App A's.

**Write** App B's three C++ files and its two shaders.

@nudge
What can you copy from App A's Steps 8 and 9 as it is, and what has one target where App A had three?

@mine

@seen Every stage runs. The picture is grout from edge to edge: every [[id]] is 0. The checks on tesserae read things
that are not drawn yet.

## Step 14 · The floor, and a first pass that numbers its triangles {think sim=14}

Two more steps of `Setup` and two new shaders, `Shaders/tessera.vert` and `Shaders/ids.frag`. `"scene"`, before
`"ids"`, lays the README's 1600 tesserae, their corners and indices in two buffers, and the camera's matrix; `"first
pass"`, after `"ids"`, builds the pipeline that draws them into the [[ids]]. The numbers of one tessera, the near
copper one the checks read at (214, 481):

```
Common::CpuRandom sequence{96u};                // the README's one sequence
float turn = sequence.Range(-8.f, 8.f);         // -1.276 degrees: tessera 0's turn, cell (0, 0)
uint32_t tessera = 33 * 40 + 19;                // 1339: cell (19, 33), the cells taken row by row
uint32_t triangle = 2 * tessera;                // 2678: its first triangle; the second is 2679
uint32_t id = triangle + 1;                     // 2679: what ids.frag writes over triangle 2678
uint32_t stone = StoneOf(19, 33);               // 15: copper
glm::vec3 shown = IdColour(id);                 // rgb(123, 138, 182): (214, 481) in Step 14's picture
```

**The contract.** The first pass draws every tessera and writes, for each pixel, its triangle's number plus 1.
`MakeScene` logs the README's line, `1600 tesserae, 3200 triangles`.

`Common::CpuRandom` (given, in `Common/CpuRandom.hpp`) gives one sequence for a seed: its `Range` returns the next
number of it, from the first bound up to the second. One number a tessera, in the README's order, so every tessera
turns as the checks expect. Each tessera is four corners of its own and two triangles: tessera n is triangles 2n
and 2n + 1. Its corner k carries the coordinate (k & 1, k >> 1), which the second pass works out from the vertex's
number (Step 15). So a corner, `Corner`, stores only its position and its tessera's stone: 16 bytes. The corners and
the indices are a vertex and an index buffer for the first pass, and storage buffers for the second: each
`HostBuffer` has both usages.
`ids.frag` writes `gl_PrimitiveID` plus 1 ([Lesson 95](lesson:95#step-1), Step 1): the triangle's place in the draw,
counted from 0. Reading `gl_PrimitiveID` in a fragment shader declares SPIR-V's `Geometry` capability, so the device
requires `geometryShader`. The tesserae lie side by side on one plane: no depth target. And no culling: with the
README's corners and this camera, every tessera shows the face the builder's default removes.

@byhand
Q: The number itself, without the 1?
A: Every pixel rebuilds the triangle before its own, and an even triangle's is the tessera before, here a sky-blue one: rgb(125, 178, 235) where terracotta is due. "The first pass adds 1 to the triangle's number" fails, 6 of 10 (run b10).
Q: The device without `geometryShader`?
A: "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`), stage 4 (run b15).
Q: The first pipeline with the builder's default cull mode?
A: No tessera is drawn; every pixel the checks read is grout, rgb(41, 36, 31), and only the check on the grout passes, 1 of 10 (run b18).

**Also required.** The README's floor block and camera, copied as they are: a turn taken out of order turns every
tessera after it. The position is (x, 0, z): the floor is the plane y = 0. Static-assert that `Corner` is 16 bytes.
`tessera.vert`: the position at location 0 and the push block `Camera`. `ids.frag`: one `uint` out.

**Write** the steps `"scene"` and `"first pass"`, `geometryShader` in `MakeDevice`, the draw in the first pass, and
the two shaders.

@nudge
`random.Range` is called once a tessera. What goes wrong for tessera 2 if tessera 1 calls it twice?

@mine

@seen The floor in its [[ids]]' colours: every triangle a colour of its own, two to a tessera, on the grout. The log
has the line `1600 tesserae, 3200 triangles`.

## Step 15 · The rebuild: a coordinate and its rates, from the triangle {think sim=15}

`resolve.frag` and the app again. The second pass gets a second set, the floor's two buffers, and the camera's matrix
as a push constant. From a pixel's [[id]] it works out the pixel's coordinate, and the coordinate one pixel to the
right and one pixel down, all from this triangle. For now it shows the coordinate as a colour.

**The maths, whole.** The [[id]] less 1 is the triangle t. Its corners are the indices 3t, 3t + 1 and 3t + 2, and each
index is a vertex of the corners' buffer. Corner k of a tessera is vertex 4n + k, so k is the vertex's number mod 4,
and its coordinate is (k & 1, k >> 1): `CornerUV`, nothing stored. Each corner goes through the same matrix c; its x
and y over its w, times 0.5, plus 0.5, times the target's size, is where it landed, s
([Lesson 95](lesson:95#step-12), Step 12). Then Lesson 95's rebuild. `Cross2(a, b)` is the z of the cross product of
two `vec2`, a.x b.y - b.x a.y. With e1 = s1 - s0, e2 = s2 - s0 and d = p - s0, the weights of p are 1 - b1 - b2, b1
and b2. Here b1 = `Cross2(d, e2)` / `Cross2(e1, e2)` and b2 = `Cross2(e1, d)` / `Cross2(e1, e2)`. Each weight is
divided by its corner's w, and all three by their sum; times the corners' coordinates. Written once, as `UVAt`, a
function of the position p. `UVAt` at the pixel's centre is the coordinate. At the centre plus (1, 0) and plus
(0, 1), less it: the two rates, on this triangle's plane even where those pixels show another tessera, or
the grout (Step 1's figure).

@figure rates

The near copper tessera's pixel, worked on the CPU with the floor's two buffers as `MakeScene` fills them, the camera,
and the README's `CornerUV` and `UVAt`:

```
uint32_t id = 2679;                                    // what the first pass wrote at pixel (214, 481)
uint32_t triangle = id - 1;                            // 2678: tessera 1339's first triangle
uint32_t vertex = indices[3 * triangle + 2];           // 5358: the triangle's third corner
glm::vec2 uv = CornerUV(vertex);                       // (0, 1): 5358 % 4 = 2, the tessera's corner 2
glm::vec4 c = camera * glm::vec4(corners[vertex].position, 1.f);   // w 11.689
glm::vec2 s = (glm::vec2(c) / c.w * 0.5f + 0.5f) * 512.f;          // (212.36, 506.59): where the first pass put it
glm::vec2 here = UVAt({214.5f, 481.5f}, screen, clip, uvs);       // (0.003, 0.238): just inside the left edge
glm::vec2 dx = UVAt({215.5f, 481.5f}, screen, clip, uvs) - here;  // (0.026, 0.000): 1.66 texels of the stone
glm::vec2 dy = UVAt({214.5f, 482.5f}, screen, clip, uvs) - here;  // (0.002, 0.032)
```

(`screen`, `clip` and `uvs` are the three corners' s, c and coordinate, each worked as for corner 2.)

@question 1344 0
**Another tessera.** At (482, 504), the near gold tessera, the first pass wrote 2690. Which tessera is it?
@hint
The [[id]] less 1 is the triangle; two triangles a tessera.
@worked
2690 - 1 = 2689, its second triangle: 2689 / 2 = 1344, rounded down. Its cell is (1344 mod 40, 1344 / 40) = (24, 33).
@end

@question 3 0
**A corner.** That triangle's third index is vertex 5379. Which corner of its tessera is it?
@hint
k is the vertex's number mod 4.
@worked
5379 mod 4 = 3: corner 3, coordinate (1, 1), the far corner. Its index is the 6th of the tessera's six, 0, 1, 2, 2, 1,
3: the second triangle is (2, 1, 3).
@end

@question 1.66 0.01
**The rate in texels.** At (214, 481), `dx`'s u is 0.026 of the stone. The stone is 64 texels across at level 0:
how many texels is that?
@hint
Times 64.
@worked
0.026 × 64 = 1.66 texels a pixel to the right (the trace's unrounded 0.0260 gives the same). Step 16 [[moves]] it into
the atlas, a quarter as large: 0.0065 of the atlas, still 1.66 texels of 256.
@end

**Write** in `resolve.frag` the README's `Corner`, set 1 and push block `Camera`, then `Cross2`, `CornerUV` and
`UVAt`. In `main`, after the grout: the coordinate and its two rates at the pixel, the coordinate shown as red and
green. In the app: the second set, the floor's two storage buffers for the fragment stage (the corners at binding 0,
the indices at 1), and the matrix pushed to the fragment stage each frame. Its edge cases: `CornerUV` of the
vertex's number read from the buffer, not of the corner's place 0, 1 or 2 in the triangle; the rates from `UVAt` on
this triangle, never `dFdx` or `dFdy`.

@byhand
Q: The weights not divided by each corner's w?
A: On tesserae this small the screen's weights are nearly right: 80245 pixels changed, and every check passes (run b12). Checked only by reading here; App 95a checks it.
Q: The rates taken with `dFdx` and `dFdy` of `here`?
A: The far copper tessera at (270, 152), at its edge beside the grout, comes out a lighter copper, rgb(188, 117, 74) where rgb(139, 83, 49) is due. Its block held grout pixels, which rebuilt no coordinate, and "No seam at a tessera's edge" fails (run b01).
Q: The 1 left on the [[id]]?
A: Each pixel rebuilds the triangle after its own, and an odd triangle's is the next tessera's: "The second pass takes the 1 off" fails, 7 of 10 (run b11).

@nudge
`UVAt` takes arrays: what are the three things it needs to know about each corner?

@nudge
A pixel at the tessera's edge: does `UVAt` one pixel to the right still use this triangle's corners?

@mine

@seen Every tessera in its coordinate's colours: black at its first corner, red and green at the next two, yellow at
the far one, whatever its neighbours are. The checks on stones still fail: there are no stones yet.

## Step 16 · The atlas: sixteen stones in BC1 {think sim=16}

A new step of `Setup`, `"atlas"`, after `"device"`, paints the README's sixteen stones into one 256 by 256 picture
and makes its levels down to 16 by 16. It encodes each level to BC1 on the CPU, block by block, and fills one image
with all five. The image set gets the atlas as its binding 1, and the second pass samples the stone's part of it.
The sizes, one colour packed, and one stone's part:

```
const Formats::FormatInfo& bc1 = *Formats::FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);
VkDeviceSize level0 = Formats::LevelBytes(bc1, {256u, 256u, 1u});  // 32768: 64 by 64 blocks of 8 bytes
VkDeviceSize all = level0 + 8192 + 2048 + 512 + 128;             // 43648: five levels, the staging buffer's size
uint16_t gold = To565({247u, 209u, 77u});                        // 0xF689: red 30 of 31, green 52 of 63, blue 9 of 31
glm::ivec3 back = From565(gold);                                 // (247, 211, 74): near the colour, not exact
uint32_t stone = 15;                                             // copper
glm::vec2 origin = glm::vec2(stone % 4, stone / 4) * 0.25f;      // (0.75, 0.75): the atlas's bottom right quarter
```

**The contract.** The atlas: one `VK_FORMAT_BC1_RGB_UNORM_BLOCK` image, 256 by 256, 5 levels encoded on the CPU. The
second pass samples it with `textureGrad` at the stone's origin plus the coordinate times 0.25, both rates times 0.25.

`FindFormat` (given, in `Formats/FormatTable.hpp`; [Lesson 49](lesson:49)) returns a pointer to a format's
description, or null for a format the table does not have. `LevelBytes` ([Lesson 51](lesson:51#step-8), Step 8)
counts a level's bytes in blocks. A level's offset is the bytes of the levels before it
([Lesson 51](lesson:51#step-2), Step 2). A BC image cannot be a blit's destination on this GPU
([Lesson 51](lesson:51#step-3), Step 3, measured it), so its levels are made on the CPU with the README's `NextLevel`.
One copy of five regions fills it, as App A's `AddTexture` does. The encoder is Lesson 51's BC1
([Lesson 51](lesson:51#step-4), Step 4): a block's two colours in R5G6B5 and a 2-bit code for each texel, which
`PackBc1Block` ([Lesson 51](lesson:51#step-11), Step 11) packs into the 8 bytes. The atlas holds the stones' colours
as painted, so `UNORM`, not `SRGB`, hands them to the shader as they are.

@byhand
Q: The atlas made as `BC1_RGB_SRGB`?
A: Every stone darker, the gold rgb(153, 81, 3) where rgb(203, 153, 27) is due: 1 of 10 (run b23).
Q: 7 levels, down to 4 by 4?
A: The farthest tesserae read levels with four or sixteen stones to a block: the turquoise at (383, 135) comes out rgb(75, 131, 136), 9 of 10 (run b04).
Q: Each block's smaller colour first?
A: The block is read in three colours and black: every texel coded 3 is black, and the near gold tessera at (482, 504) reads rgb(2, 2, 1), 9 of 10 (run b20).
Q: R5G6B5 with red and blue the other way round?
A: Gold comes out blue, rgb(17, 139, 190): 1 of 10 (run b22).
Q: The codes taken column by column?
A: Every block is turned about its diagonal; the near copper at (229, 477) is darker, rgb(123, 71, 38): 8 of 10 (run b21).
Q: Each offset counted at 4 bytes a texel, as for `R8G8B8A8`?
A: Level 1 starts at 262144, past the 43648 bytes. The layer reports the copy, "pRegions[1] is trying to copy 270336 bytes to/from the (VkBuffer ...[staging]) which exceeds the VkBuffer total size of 43648 bytes" (`VUID-vkCmdCopyBufferToImage-pRegions-00171`), stage 4 (run b24). 270336 is that offset plus level 1's 8192.
Q: The device without `textureCompressionBC`?
A: The same picture, and the layer said nothing (run b25): this GPU has the feature. No valid-usage rule of the 1.4.357 registry names it (its `validusage.json`); asked for, it keeps the framework's choice of GPU to those that have the BC formats. Checked only by reading.
Q: The rates left as the stone's own, not a quarter as large?
A: A level two coarser, the grain blurred: rgb(162, 98, 60) where rgb(125, 72, 40) is due, 8 of 10 (run b02). With the stone's column and row swapped, every tessera shows another stone, 4 of 10 (run b06). With `texture()`, stage 3 stops (run b07).

**Also required.** The encoder's edge cases:

- a block's two colours are its texels' largest and smallest in each channel;
- `To565` puts red in the top 5 bits and blue in the low 5, and `From565` repeats each channel's bits below
  themselves;
- the larger colour, as a number, goes first, or the block is read in three colours and black;
- texel 4y + x gets the code of the nearest of the four colours, by the sum of squared differences.

A level whose blocks are not `LevelBytes` of it is a failure of `Setup`. The next level is made from this level's
texels, not from its blocks, and the region before the blocks are appended. `textureCompressionBC` in `MakeDevice`.
The README's log line. The sampler linear both ways, clamped to the edge. `resolve.frag`: set 0, binding 1 a
`sampler2D` `atlas`, the stone read at the triangle's first index, its origin (stone mod 4, stone / 4) times 0.25.

**Write** the step `"atlas"`, `To565`, `From565` and `EncodeBc1`, binding 1 in `MakeIds`, and the atlas sample in
`resolve.frag`.

@details Need a reminder? Shifts and masks
`v >> 3` drops the lowest 3 bits of `v`: 247, binary 11110111, becomes 30, binary 11110. `v << 11` [[moves]] the bits 11
places up, and `a | b` joins two numbers whose set bits do not overlap. `(c >> 5) & 63` takes the 6 bits above the
lowest 5.
@end

@nudge
Each level's region comes before its blocks go into the buffer: what is the byte offset of level 2?

@nudge
A block's palette: which of its four colours is the first, and why must that one be the larger as a number?

@mine

@seen The mosaic in its stones. Two checks still fail. The far lapis tessera, read at its edge, comes out a darker
blue, rgb(43, 61, 120), where rgb(54, 88, 196) is due. The pixel the check on the rates reads, (214, 481) on a near
copper tessera, comes out greyish, rgb(115, 105, 114), where rgb(125, 72, 40) is due. Step 17 puts both right.

## Step 17 · Kept inside its stone {think sim=17}

`resolve.frag`, finished. Before it samples, the second pass clamps the coordinate half a texel of the level it reads
inside the stone's part of the atlas. So the linear filter never reads a texel of the stone beside it.

**The maths, whole.** A linear sample at a coordinate blends the four texels round it: half a texel each way, so at a
stone's edge two of them are the next stone's. The sampler blends two levels, and the coarser has the larger texels.
The level the rates ask for is the base-2 logarithm of the longer rate's length in texels, the length times 256: λ
(lambda). Rounded up, it is the coarser of the two, and it cannot be past the atlas's last level, 4. At level L a
texel is 2 to the L texels of level 0, 2 to the L over 256 of the atlas: the inset is half of that. The coordinate is
clamped between the origin plus the inset and the origin plus a quarter less the inset, both ways.

The far lapis tessera the check "A tessera never shows its neighbour's stone" reads at (380, 162), its rates worked as
in Step 15 and [[moved]] into the atlas:

```
glm::vec2 ddx = dx * 0.25f, ddy = dy * 0.25f;          // pixel (380, 162): (0.0179, -0.0006) and (-0.0104, 0.0609)
float lambda = std::log2(std::max(glm::length(ddx), glm::length(ddy)) * 256.f);    // 3.98: between levels 3 and 4
float inset = 0.5f * std::exp2(std::clamp(std::ceil(lambda), 0.f, 4.f)) / 256.f;   // 0.03125: half a texel of level 4
glm::vec2 origin = glm::vec2(4 % 4, 4 / 4) * 0.25f;     // (0, 0.25): lapis, stone 4
glm::vec2 want = origin + here * 0.25f;                 // (0.177, 0.253): 0.003 inside the stone's top edge
glm::vec2 at = glm::clamp(want, origin + inset, origin + 0.25f - inset);   // (0.177, 0.281): v held 0.03125 inside
```

@question 4 0
**The coarser level.** At (380, 162), which level does `ceil(lambda)` give?
@hint
λ is 3.98.
@worked
4, the atlas's last level, where a texel is 16 texels of level 0 and a stone is one block.
@end

@question 2 0
**A near pixel.** At (214, 481), the near copper pixel, λ is 1.03. How many texels of level 0 is the inset there?
@hint
`ceil(1.03)` is 2; the inset is half a texel of that level.
@worked
Level 2's texel is 4 texels of level 0: the inset is half of it, 2 texels, 0.0078 of the atlas.
@end

@question 0.5 0
**Close up.** A pixel whose longer rate is less than one texel of level 0 has a λ below 0. How many texels of level 0
is its inset?
@hint
The clamp holds the level at 0 or more.
@worked
`ceil` of a λ below 0 is 0 or less, clamped to 0: half a texel of level 0, 0.5.
@end

**Write** in `resolve.frag` the constant `kLastLevel`, 4, then λ, the inset and the clamped coordinate, and sample
there. Its edge cases:

- λ from the longer of the two [[moved]] rates;
- rounded up, not down;
- held between 0 and 4;
- the clamp round the stone's part, origin to origin plus 0.25, not round the whole atlas.

@byhand
Q: No inset, Step 16's state?
A: The lapis at (380, 162) comes out a darker blue, rgb(43, 61, 120) where rgb(54, 88, 196) is due, with texels of the stone beside it: 8 of 10 (run b03).
Q: The level rounded down, the finer of the two?
A: Half a texel of level 3, 4 texels of level 0 here, is not enough: the lapis is still mixed with its neighbour, rgb(48, 73, 155), 9 of 10 (run b05).

@nudge
`clamp` on a `vec2` with `vec2` bounds: what are the two bounds, in the atlas's numbers?

@nudge
Why does the inset follow the coarser of the two levels the sampler blends, not the finer?

@mine

@seen All five stages pass, 10 of 10. The far lapis tessera keeps its blue at its edge, and the pixel on the near
copper one reads its own copper.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 96
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 96a window` and `RunApps.bat 96b window`.
Both finished apps were run here in a window, each capture checked against its spec. App A was run once more, without
a window, with its option `--taps 4`, four samples at most (`renders/window.out`). Lines 3 and 12 are the framework's
own log line as it makes the instance:

@terminal renders/window.out 1-15

With four samples at most App A still passes every check: the far wall's lines need more than one sample, and four
are enough for the pixels the checks read. `--taps 1` is run a30 (Step 6). The checks' colours are the
[[reference]] apps' on this GPU; a hardware GPU was not tried.

@box At work
A renderer that textures late keeps what a texture needs, the coordinate, its rates, which texture, or rebuilds them
from the triangle, and samples once a pixel, after the depth of the frame is settled. Its rates come from the first
pass or from the triangle, never from the screen's 2 by 2 blocks, which in a full-screen pass span tiles and edges. A
`texture()` call in such a pass makes seams, and a check like stage 3's, no implicit-level sample in the second pass,
finds it before any picture does. Atlases and compressed textures come with
it: one texture for many materials, its levels stopped while a block is still one material's.
@end

# Where this shows up next

- [Lesson 97](lesson:97) is bandwidth compared with a G-buffer.
