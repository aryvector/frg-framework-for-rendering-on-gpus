lesson: 96
title: Deferred texturing
emoji: 🧵
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 95, about ten minutes. A colleague's CPU copy of the rebuild puts every point it rebuilds at the
floor's near edge. Before you open a hint, say what the three weights add up to after each is divided by its vertex's
w.

@fixit 95a

# Before you start

@outcome
Two apps that sample their textures late, on your framework, and `RunApps` checks both. App A is a corridor of
painted tiles: its first pass stores each pixel's texture coordinate, the coordinate's two rates of change and the
tile's place in a table of textures, and samples nothing; its second pass samples every texture from what was stored,
filtering anisotropically by hand. App B is a mosaic floor of 1600 tesserae (a tessera is one small tile of a mosaic) drawn as a visibility buffer: its second
pass rebuilds each pixel's coordinate and its rates from the triangle alone, and samples the stone's part of one atlas
of sixteen stones, compressed to BC1 on the CPU. Measured first, on the course's GPU: a floor resolved with the rates of
the pixel's own triangle, with the hardware's rates, with level 0 forced, with each rate left out, and with the hardware's rates of the rebuilt
coordinate; then whether this
GPU's sampler filters anisotropically through `textureGrad`.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Which level of the texture {background}

A texture with a mip chain has a level for each size, each the one before averaged down by 2. Which level a sample
reads is set by how fast its coordinate changes from one pixel to the next: one texel a pixel, level 0; 64 texels a
pixel, level 6, the 1 by 1 average. `texture(tex, uv)` finds that rate itself. The GPU shades pixels in 2 by 2 blocks,
and takes the rate as a pixel's `uv` less its neighbour's in the block; drawn forward, the block is always one
triangle's, the rasterizer adding pixels past the triangle's edge to fill it.

In a resolve pass the block is four pixels of the screen. At a tile edge, two can be one tile's, `u` near 1, and two the
next tile's, `u` starting again at 0: the rate says a whole tile in one pixel, and the sampler takes the coarsest level,
6, the 1 by 1 average of the whole checker.

@figure block

The resolve knows each pixel's triangle. `textureGrad` takes, with the coordinate, the two rates it is given: the
coordinate one pixel to the right and one pixel down, from the same triangle, less the coordinate here.

## Step 2 · Measured: the rates, six ways {background}

Sixteen tiles, 0.6 wide and 0.7 deep, and in front of them a narrow seventeenth, 0.03 wide and 0.4 deep, each its own
four vertices and its own coordinates from 0 to 1; a 64 by 64 checker of red and green cells with one blue cell (texels
8 to 15 across, 0 to 7 down, so that the checker is not the same turned about its diagonal), its 7 levels, sampled
linearly between texels and between levels; 256 by 192. Drawn forward, then as a visibility buffer resolved six ways (`renders/measure96.cpp`, run by `renders/make.sh`; what
it printed is `renders/make.out`). Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318). The program has a messenger of its own, which hears the layer's errors only and lets every call go on
to the driver; "the layer: nothing" means it heard none (the layer's own words would be in `renders/words.out`, which
is empty):

@terminal renders/make.out 1-27

With the rates of the pixel's own triangle, not one of the 9932 floor pixels was more than 8 off the forward frame.
With the hardware's, 793 were, and every one of them in a 2 by 2 block of more than one tile: the seams. Level 0 forced
had no seams, and 6412 pixels wrong, the distance among them: far away many texels fall in one pixel, and only a coarser
level averages them. 875 of those are in blocks of more than one tile too, but only because the far floor is wrong
everywhere, edges and all; no rate is taken, so no block can spoil one. With the vertical rate left out, 5766 wrong,
the level too fine everywhere the floor recedes. With the horizontal rate left out, 148 wrong: the sampler follows the
larger of the two rates, and on the sixteen tiles that is the vertical one at every one of their 9778 pixels, the
horizontal rate at most 0.794 of the vertical; on the narrow tile it is the horizontal, 9.4 to 13.0 times the vertical over
its 154 pixels, because its whole width of coordinates is crossed in 3.0 to 4.1 pixels of a row (worked out from the camera and the tiles:
`renders/rates.py`, `renders/rates.out`). And the hardware's rates of the rebuilt coordinate, `dFdx` and `dFdy` passed
to `textureGrad`, put 797 pixels wrong, all in blocks of more than one tile: seams again, from the same 2 by 2 blocks,
though not the same pixels as `texture()`'s 793.

## Step 3 · Two ways to keep the rates {background}

Step 2's resolve rebuilt the rates from the pixel's triangle. There is a second way: take them where they are right,
in the first pass. Drawn forward, every 2 by 2 block is one triangle's (Step 1), so `dFdx` and `dFdy` there are the
forward frame's own rates. The first pass stores them beside the coordinate and samples nothing; the second pass reads
the three back at its pixel and samples. That is deferred texturing in its plainest form: what a texture needs is
stored, and the texture is sampled later, once a pixel. The images the first pass stores into are together called a
G-buffer, a geometry buffer: what the first pass keeps for the second.

Each way has its price. Stored, the rates cost bytes: App A keeps 8 bytes of coordinate (`R32G32_SFLOAT`), 8 of rates
(`R16G16B16A16_SFLOAT`) and 4 of the texture's place (`R32_UINT`), 20 bytes a pixel, where a visibility buffer keeps 4
([Lesson 95](lesson:95#step-1), Step 1). Rebuilt, they cost work: App B keeps the 4, and its second pass fetches the
triangle and works the coordinate out three times a pixel, at the pixel and one pixel to each side.

Both rates are needed, not one. The sampler's level follows the longer of the two (Step 2), but a far floor is a pixel
whose footprint in the texture is long one way and short the other, and anisotropic filtering
([Lesson 28](lesson:28#step-9), Step 9) reads several samples along the long side, each from the level of the short
one. A single number, a level, stored in place of the rates, would lose that.

## Step 4 · Measured: this GPU's anisotropic filtering, through textureGrad {background}

Lesson 28 measured this GPU's anisotropic filtering with `texture()`: the far rows of its floor kept their squares a
little longer. A second pass samples with `textureGrad`. App A's reference app, with the sampler's own anisotropy made
an option (the device asked for `samplerAnisotropy`) and one sample a pixel, `--taps 1`, run with the sampler's
anisotropy at 1 and at 16: once as it is, each sample through `textureGrad` with the stored rates, and once through
`texture()`, the rates the GPU takes itself (`renders/aniso.sh`; what it printed is `renders/aniso.out`). Validation
layer 1.4.357 was on, through the framework's own messenger, and the framework logs each error the layer reports as
a line of ERROR: the script counts those lines, and hazards:

@terminal renders/aniso.out 1-7

Through `textureGrad`, the sampler's anisotropy changed no pixel: this GPU applies it only to the rates it takes
itself. Lesson 28 quotes the specification: "the particular scheme for anisotropic texture filtering is
implementation-dependent". On a GPU that filters anisotropically with the rates it is given, the sampler would do the
work; on this one it does not, so App A does it by hand, with samples of its own along the long side, which runs on
any GPU. The page does not claim what a hardware GPU does: none was run here.

## Step 5 · Two apps: a corridor textured late, a mosaic from an atlas {background}

**App A, a corridor of tiles, textured late.** A floor 4 tiles wide and two walls 3 tiles high, 24 rows deep: 240
tiles, each its own four corners and its own coordinates, 0 to 1 across it, so that the coordinate jumps from 1 back
to 0 at every tile's edge, as Step 1's did. Six painted materials, each 64 by 64 with its 7 levels, and the missing
material, in one table of textures ([Lesson 42](lesson:42#step-1), Step 1): a tile carries its texture's place in it.
The first pass stores the coordinate, its two rates and the place plus 1, three targets of the target's size. The
second pass reads them back and filters anisotropically by hand (Step 4): as many samples along the footprint's long
side as it is longer than the short side, up to an option, `--taps`, 16 unless told.

**App B, a mosaic from an atlas.** A floor of 40 by 40 tesserae, each a square of side 0.86 in a cell of 1, turned a
little at random, its stone chosen by rings and rays: 1600 tesserae, 3200 triangles. The first pass is Lesson 95's,
the triangle's number plus 1 ([Lesson 95](lesson:95#step-1), Step 1). Sixteen stones are one texture, an atlas, four by
four, so the second pass needs one texture and no table. A stone's part of the atlas is a quarter of it each way: the
coordinate is [[moved]] into that part, and its rates are a quarter as large. Two things an atlas adds. Its levels must
stop while a texel is still one stone's: the atlas is compressed to BC1 ([Lesson 51](lesson:51#step-4), Step 4), a
block of 4 by 4 texels in two colours and two between them, and at level 4, 16 by 16, a stone is one block; below it a
block would hold four stones, so the atlas has 5 levels. And the filter must not reach a neighbour: at a stone's edge
the linear filter reads texels on both sides of the coordinate, so the coordinate is kept half a texel of the level
it reads inside its stone.

@figure atlas

Neither app uses Lesson 42's `BindlessTable` itself: [Lesson 95](lesson:95#step-5), Step 5, measured that its `Create`
refuses the framework's device, and built the same set from the same parts; App A does as App 95a did.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` printed is in `renders/appvariants.out`, less the Why and Hint paragraphs under each failed check and with
the first ten of the log's lines of errors and warnings, and with the number of pixels each picture differs in from
its app's own). Run b03 is not a change: it is App B as it stands one step before the end.

Every run is with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The layer speaks
through the framework's own messenger, which logs what the layer reports and lets the call go on to the driver. So a
run the layer reports in still draws its picture, and fails at the end of stage 4, on the count of errors: that is
what "stage 4" means in the table.

Each check is named by a few words of its title: in App A the sky, its own texture, the seam, the tile's edge, the
coarser level, the wall's lines, the far floor, the long side and centred; in App B the grout, adds 1, takes the 1
off, the tessera's edge, the rates [[moved]], the neighbour's stone, one stone a block, no black, its own code and the
colours. Stage 3's two checks read the shader, not the picture.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail, and what shows |
|---|---|---|---|---|
| a01 | 96 | the rates taken in the second pass, `dFdx` and `dFdy` of the stored coordinate | stage 5, 8 of 9 | the seam |
| a02 | 96 | every sample at level 0, `textureLod`, the rates not used for the level | stage 5, 7 of 9 | the coarser level, the wall's lines |
| a03 | 96 | the rates stored in an 8-bit target, `R8G8B8A8_UNORM` | stage 5, 6 of 9 | the coarser level, the wall's lines, the far floor |
| a04 | 96 | one rate stored, the longer, as both | stage 5, 7 of 9 | the wall's lines, the long side |
| a05 | 96 | the place stored without its 1 | stage 5, 1 of 9 | all but the sky |
| a06 | 96 | the vertical rate stored as `dFdx` again | stage 5, 6 of 9 | the wall's lines, the far floor, the long side |
| a07 | 96 | no hand-over between the passes | stage 4 | a validation error and a hazard at the second pass's draw, for each of the three targets (`VUID-vkCmdDraw-imageLayout-00344`); the picture right |
| a08 | 96 | the G-buffer's sampler left linear, the builder's default | stage 4 | a validation error at the draw, for the place target (`VUID-vkCmdDraw-magFilter-04553`) |
| a09 | 96 | each sample with `texture()`, the level left to the GPU | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| a10 | 96 | the G-buffer read through its sampler, with `texture()` | stage 3, 0 of 2 | "The second pass reads the G-buffer with texelFetch", "Nothing is sampled at a level the GPU works out" |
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
| a26 | 42 | every texture written to place 0 of the table | stage 4 | a crash, exit code 139 |
| a27 | 42 | the table's binding without its four flags | passes, 9 of 9 | none: the picture the same; checked only by reading it |
| a30 | 28 | one sample a pixel: `--taps 1`, no anisotropic filtering | stage 5, 7 of 9 | the wall's lines, the long side |
| a31 | 28 | the samples spread along the short side | stage 5, 6 of 9 | the seam, the far floor, the long side |
| a32 | 28 | each sample read with the whole long rate, not cut by their number | stage 5, 6 of 9 | the seam, the wall's lines, the long side |
| a33 | 28 | the samples started at the coordinate, not centred on it | stage 5, 6 of 9 | its own texture, the seam, centred |
| a34 | 28 | the count of samples not capped by `--taps` | passes, 9 of 9 | none: 486 pixels changed at the corridor's far end; checked only by reading it |
| a35 | 28 | the sampler's own anisotropy, 16, with `samplerAnisotropy`, and one sample | stage 5, 7 of 9 | the wall's lines, the long side: the same picture as a30, pixel for pixel |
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
| b14 | 95 | the [[ids]]' sampler left linear, the builder's default | stage 4 | a validation error at the draw (`VUID-vkCmdDraw-magFilter-04553`) |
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

Every check fails in at least one run. Five mistakes change nothing that `RunApps` can see here, and the steps that
make those parts say so: the place target not cleared (a12), the table's binding without its flags (a27), the count of
samples not capped (a34), the rebuild without its perspective correction, on tesserae this small (b12), and the device
without `textureCompressionBC` (b25). And the sampler's own anisotropy of 16 with one sample (a35) fails only because
the app's own filtering is gone: through `textureGrad` this GPU ignores it (Step 4), and the picture is a30's, pixel
for pixel.

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/96a/Source/` (new) | `main.cpp`, `Tiles.hpp`, `Tiles.cpp`, `Shaders/scene.vert`, `Shaders/gbuffer.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 8 to 12 |
| `Apps/96b/Source/` (new) | `main.cpp`, `Mosaic.hpp`, `Mosaic.cpp`, `Shaders/tessera.vert`, `Shaders/ids.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 13 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks, the
declarations that are a contract between a shader and the sets the app writes, and the blocks of code to copy, which
the checks depend on to the pixel and which this lesson is not about: App A's painter of its seven textures and the
averaging that makes their levels, App B's floor and its painter of the sixteen stones) and `expected.spec` (the
checks). Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 42](lesson:42) (every texture in one table: the binding's four flags, the device's features, a set
  whose size is chosen when it is made, and a tile's texture a place in it) and [Lesson 28](lesson:28) (anisotropic
  filtering: several samples along the long side of a pixel's footprint, each from a sharper level).
- App B uses [Lesson 95](lesson:95) (the visibility buffer: the triangle's number plus 1, taken off again, and the
  rebuild of the pixel's place in its triangle, corrected for perspective) and [Lesson 51](lesson:51) (BC1: its two
  R5G6B5 colours, which come first, the order of its sixteen codes, and the format the atlas is made in).

`RunApps 96` runs both apps, App A and then App B, each through the five stages; `RunApps 96a` runs only App A. Run
`RunApps.bat 96a` (Linux: `./RunApps.sh 96a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a frame of sky {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Tiles.hpp` and `Tiles.cpp`. The class
`Apps::Tiles` makes a device that can draw; each frame, it clears the whole target to the sky's colour at the horizon
and leaves it in the layout the framework expects. Its input is the command line, which the framework reads; its
result, a frame of one colour. `RunApps` does not run the app yet: stage 3 first asks for the shader Step 9 writes,
so the first picture comes in Step 9. A device that cannot be made comes back from `Setup` as an error, which the
framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The device, in a function of its own.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in
   order and logs the first that fails. The first step is `"device"`: a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can draw, handed to `CreateDevice`
   ([Lesson 37](lesson:37#step-16), Step 16). It is a function, `MakeDevice`, because Step 11 adds what a table of
   textures needs.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear may write in.
4. **The sky's horizon, then the layout the framework reads.** `vkCmdClearColorImage` fills it with (0.80, 0.88,
   0.97): until Step 9 draws, nothing is there. Then the target goes to its `FinalLayout()`.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence ([Lesson 37](lesson:37#step-12), Step 12).

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Tiles.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Tiles`.
2. `Tiles.hpp`: the class `Tiles`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides, `Setup` and `ExecuteIteration`, and a private `MakeDevice`.
3. `Tiles.cpp`: a constant `kHorizon`, a `VkClearColorValue` of red `0.80f`, green `0.88f`, blue `0.97f`, alpha
   `1.f`. The constructor passes the name `"Tiles"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which returns `MakeDevice()`.
5. `MakeDevice`: a `DeviceFeatureSet`; call its `GraphicsOperations()`; return `CreateDevice` given that set, moved
   in: a feature set cannot be copied.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect; clear it with `vkCmdClearColorImage` to `kHorizon`, over its one level and one
   layer; [[move]] it on to the target's `FinalLayout()`.
8. End the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Tiles`, derived from `FRG::Framework::App`, in `Source/Tiles.hpp` and `Source/Tiles.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, `InvalidArgument`: "Frame::Submit called twice in frame N: a frame submits once"; none is reported by `ExecuteIteration`'s caller: "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/resolve.frag`, which Step 9 writes: no check is read until then.

@hint
App 95a started the same way; the sample in `Framework/App.hpp`'s comment is the shape. A `VkClearColorValue` holds
its four floats in `float32`; a `VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one layer,
is "the whole target". The trap: `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it
into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Tiles>(argc, argv)

Tiles(): App("Tiles", "A corridor of tiles, textured late: ...")

Setup: return RunSteps("Setup", { "device": return MakeDevice() })

MakeDevice:
    features = DeviceFeatureSet
    features.GraphicsOperations()
    return CreateDevice(move(features))

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kHorizon,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The G-buffer, and a pass that shows it {think}

@job
`Tiles.hpp` and `Tiles.cpp` again, and two shaders, new: `Shaders/fullscreen.vert` and `Shaders/resolve.frag`, in a
first form. `Setup` gets two more steps: `"g-buffer"` makes the three targets the first pass will store into, a sampler
for them, and the descriptor set the second pass reads them through; `"resolve"` builds the second pass's pipeline.
Each frame now has both passes in place: the first clears the three targets to 0 and draws nothing yet; then the
hand-over; then the second pass covers the target with one triangle and gives every pixel a colour from what was
stored: the sky where the place is 0, the stored coordinate as a colour anywhere else. Inputs: the framework's target.
Result: a picture of sky, every pixel of it drawn by your second pass. An image, a sampler, a set or a pipeline that
cannot be made comes back from `Setup` as it was.

@idea
1. **The viewer before the [[view]].** The second pass is built first, in a form that shows what the first pass
   stored. The moment Step 10 draws its first tiles, they are on the screen, and every later step changes a picture you
   can look at.
2. **Three targets, three formats.** `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes three images of
   the target's size: the coordinate in `VK_FORMAT_R32G32_SFLOAT`, two floats; its two rates in
   `VK_FORMAT_R16G16B16A16_SFLOAT`, four half-floats, `dFdx` of u and v, then `dFdy`; the place in
   `VK_FORMAT_R32_UINT`, a whole number. Each has colour-attachment usage, for the pass that draws into it, and sampled
   usage, for the pass that reads it ([Lesson 95](lesson:95#step-9), Step 9).
3. **0 is the sky.** The first pass is one rendering with the three as its colour attachments, each cleared and
   stored. A place is stored plus 1 (Step 10), so the cleared 0 is "no tile here", the sky.
4. **The hand-over.** After the first pass, each target goes from `COLOR_ATTACHMENT_OPTIMAL` to
   `SHADER_READ_ONLY_OPTIMAL`: `TransitionImage` waits for the pass's writes and puts the image in the layout the set
   names.
5. **A sampler that filters nothing.** The shader reads each texel by its address, `texelFetch`, and no filter runs.
   The descriptors are combined image samplers and need a sampler; a linear one may be used only with a format that
   allows linear filtering, and `R32_UINT` does not ([Lesson 95](lesson:95#step-9), Step 9). One nearest sampler,
   `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24), serves all three.
6. **The set.** A `DescriptorAllocator` ([Lesson 30](lesson:30#step-18), Step 18) with room for one set of three
   combined image samplers; a [[layout]] of three bindings ([Lesson 30](lesson:30#step-11), Step 11); `DescriptorWriter`
   ([Lesson 31](lesson:31#step-11), Step 11) writes each target's view, the sampler and the layout it is read in.
7. **One triangle over the screen.** `fullscreen.vert` puts vertices 0, 1 and 2 at (-1, -1), (3, -1) and (-1, 3), as
   App 95a's did. `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-24), Step 24) collects a pipeline's
   description, and its `Build` returns the pipeline, or an error. Left alone it removes back faces, and this
   triangle's corners run the way it removes, so `SetCullMode` ([Lesson 21](lesson:21#step-17), Step 17) is given
   none ([Lesson 95](lesson:95#step-4), Step 4).
8. **The sky, from the pixel's height.** `resolve.frag` reads the place at its own texel. 0 is the sky: the zenith's
   colour, (0.20, 0.38, 0.75), mixed towards the horizon's, (0.80, 0.88, 0.97), by the pixel's y over the target's
   height. Anywhere else, for now, the stored coordinate: u in red, v in green.

@figure gbuffer

@plan
1. `Shaders/fullscreen.vert`: version 460, no inputs; `gl_Position` from the vertex's index as App 95a's: x the index
   shifted left by 1 and masked with 2, y the index masked with 2, both as floats, times `2.0` minus `1.0`, z `0.0`, w
   `1.0`.
2. `Shaders/resolve.frag`: version 460; at set 0, binding 0 a `sampler2D` `uvs`, binding 1 a `sampler2D` `rates`,
   binding 2 a `usampler2D` `places`; the output, a `vec4` at location 0; the constants `kZenith` and `kHorizon`.
3. Its `main`: the pixel, `gl_FragCoord.xy` as an `ivec2`; the place, the first component of `texelFetch()` of
   `places` there at level 0. If it is `0u`: the output is `mix()` of `kZenith` and `kHorizon` by `gl_FragCoord.y`
   over the height `textureSize()` gives, alpha `1.0`, and return. Otherwise the coordinate, the first two components
   of `texelFetch()` of `uvs`; the output is it, with blue `0.0` and alpha `1.0`.
4. `Tiles.hpp`: `MakeGBuffer`, `MakeResolve` and `RecordFirstPass`, which takes a command buffer; the members `uvs_`,
   `rates_`, `places_`, `gbufferSampler_`, `sets_`, `gbufferLayout_`, `gbufferSet_` and `resolve_`.
5. `Tiles.cpp`: the constants `kUvFormat`, `kRateFormat` and `kPlaceFormat`; `kHorizon` goes. A helper `Attachment`,
   which fills a `VkRenderingAttachmentInfo` from a view, a layout, a load operation, a store operation and a clear
   value that is all zeros unless given.
6. `MakeGBuffer`: each target with `ImageBuilder`: the target's width and height, its format, the usages
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`. The sampler with `SamplerBuilder`:
   `SetFilter()` and `SetMipmapMode()`, both nearest.
7. The allocator with `DescriptorAllocatorBuilder`: 1 set a pool, 3 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` a
   set. The [[layout]]: bindings 0, 1 and 2, each a combined image sampler for the fragment stage. Allocate
   `gbufferSet_`; `WriteImage()` each target's view at its binding with the sampler and
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; `Update()`.
8. `MakeResolve`: `GraphicsPipelineBuilder`: `AddShader()` of the two files' `ShaderPath()`, `SetCullMode()` none,
   `SetColorFormat()` the target's format, `AddDescriptorSetLayout()` of `gbufferLayout_`; build into `resolve_`.
9. `RecordFirstPass`: each of the three targets from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a rendering over `TargetScissor()` with the three as its attachments,
   in the order uvs, rates, places, each `VK_ATTACHMENT_LOAD_OP_CLEAR` and `VK_ATTACHMENT_STORE_OP_STORE`, begun and
   ended; then each to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
10. `ExecuteIteration`: after the begin, `RecordFirstPass()`. In place of the clear: the target from
    `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a rendering over the target's `Area()`
    with the target's view, `VK_ATTACHMENT_LOAD_OP_DONT_CARE` and `VK_ATTACHMENT_STORE_OP_STORE`; inside it, bind
    `resolve_`, call the frame's `SetViewportAndScissor()`, bind `gbufferSet_` as set 0 with
    `vkCmdBindDescriptorSets()`, and `vkCmdDraw()` 3 vertices, 1 [[instance]]; after it, the target to its
    `FinalLayout()`.
11. `Setup`: the steps `"g-buffer"` and `"resolve"`, after `"device"`.

@rules
the three targets: the target's size; `R32G32_SFLOAT`, `R16G16B16A16_SFLOAT` and `R32_UINT`; usage colour attachment and sampled | the README's G-buffer, read by `resolve.frag`'s declarations. Measured, the rates in `R8G8B8A8_UNORM`: a rate is a small number, often below 0: an 8-bit unsigned format clamps the negative ones to 0 and rounds the small ones to steps of 1/255; the far walls and floor read too fine a level, and three checks fail, 6 of 9 (run a03).
the place target cleared to 0 | 0 is "no tile here": the check "Where no tile is, the sky" reads (256, 40). Measured, the place target loaded with `DONT_CARE` instead: the picture was the same, pixel for pixel, and the layer said nothing (run a12): on this GPU a target that is not cleared keeps what its memory held, here zeros. Checked only by reading it.
after the first pass, each target from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` | Lesson 94's hand-over, as in Lesson 95. Measured, left out: the layer reports the second pass's draw three times, once for each target, "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`), and three hazards, "READ_AFTER_WRITE hazard detected". The framework's messenger lets the draw go on, so the picture is the right one, pixel for pixel, and stage 4 fails at the run's end, on the count of errors (run a07).
a nearest sampler | `texelFetch` filters nothing, but a linear sampler may be used only with a format that allows linear filtering. Measured, the builder's linear one: the layer reports the draw for the place target, "VK_FILTER_LINEAR ... but image view's ... format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT" (`VUID-vkCmdDraw-magFilter-04553`), and stage 4 fails (run a08).
`fullscreen.vert`: vertices 0, 1 and 2 at (-1, -1), (3, -1) and (-1, 3); the second pipeline with `CullMode::None` | every pixel runs the second pass once. Measured, the builder's default cull mode left: nothing of the second pass is drawn, and every checked pixel fails, 0 of 9 (run a11).
each target read with `texelFetch` at `ivec2(gl_FragCoord.xy)`, level 0 | stage 3's check "The second pass reads the G-buffer with texelFetch" looks for `OpImageFetch`. Measured, the three read with `texture()` at the pixel's centre over the size: no `OpImageFetch` is left, and stage 3 stops with both its checks failing (run a10).

@checks

@hint
`(gl_VertexIndex << 1) & 2` is 0, 2, 0 for the three vertices and `gl_VertexIndex & 2` is 0, 0, 2. `texelFetch` takes
the sampler, an `ivec2` and a level; from a `usampler2D` it returns a `uvec4`, `.r` the place. `mix(a, b, t)` is a
plus t times (b less a). A lambda that takes a format, a name and the member to fill makes the three targets in three
lines. The trap: the three attachments of the rendering are in the order of the fragment shader's outputs, locations
0, 1 and 2, and Step 10's pipeline names their formats in that order too.

@pseudo
fullscreen.vert: as App 95a's

resolve.frag: set 0: 0 sampler2D uvs, 1 sampler2D rates,
                     2 usampler2D places; out vec4 colour
    main: pixel = ivec2(gl_FragCoord.xy)
          place = texelFetch(places, pixel, 0).r
          if place == 0: colour = (mix(kZenith, kHorizon,
                  gl_FragCoord.y / height), 1); return
          uv = texelFetch(uvs, pixel, 0).xy
          colour = (uv, 0, 1)

MakeGBuffer:
    uvs_, rates_, places_ = ImageBuilder: target's size, their formats,
                            COLOR_ATTACHMENT | SAMPLED
    gbufferSampler_ = SamplerBuilder: filter Nearest, mipmap Nearest
    sets_ = DescriptorAllocatorBuilder: 1 set a pool,
            3 COMBINED_IMAGE_SAMPLER a set
    gbufferLayout_ = 0, 1, 2: COMBINED_IMAGE_SAMPLER, FRAGMENT
    gbufferSet_ = sets_->Allocate(*gbufferLayout_)
    write: 0 uvs_, 1 rates_, 2 places_: the sampler,
           SHADER_READ_ONLY; Update

RecordFirstPass(cb):
    for each target: TransitionImage(UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(TargetScissor(), uvs, rates, places:
                        CLEAR, STORE)
    vkCmdEndRendering
    for each target: TransitionImage(COLOR_ATTACHMENT -> SHADER_READ)

ExecuteIteration, between the begin and the end:
    RecordFirstPass(cb)
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(frame.Target().Area(), target: DONT_CARE, STORE)
        resolve_->Bind(cb); frame.SetViewportAndScissor(cb)
        vkCmdBindDescriptorSets(GRAPHICS, set 0, gbufferSet_)
        vkCmdDraw(cb, 3, 1, 0, 0)
    vkCmdEndRendering
    TransitionImage(target: COLOR_ATTACHMENT -> FinalLayout())

@mine

@seen Every stage runs now. The picture is sky from edge to edge: every place is 0, and your second pass drew each pixel of it. The checks on tiles read things that are not drawn yet.

## Step 10 · The corridor, and a first pass that stores {think}

@job
`Tiles.hpp` and `Tiles.cpp` again, and two shaders, new: `Shaders/scene.vert` and `Shaders/gbuffer.frag`. Two more
steps of `Setup`: `"scene"`, before `"g-buffer"`, makes the corridor's 240 tiles, their vertex and index buffers and
the camera's matrix; `"first pass"`, after it, builds the pipeline that draws them into the three targets. The first
pass now draws every tile and stores, for each pixel, the tile's coordinate, the coordinate's two rates and the
tile's material number plus 1 (its place in a table comes in Step 11). Inputs: the README's corridor and camera.
Result: the corridor in the stored coordinates' colours, u in red and v in green, and one line in the log. A buffer or a pipeline that cannot be made comes back as it was.

@idea
1. **Every tile its own corners.** A tile's four corners are its own, so its coordinate runs from 0 to 1 across it
   and starts again at the next tile: the jump that makes a seam in a second pass (Step 1). The README gives the
   corners' order, (0, 0), (1, 0), (0, 1), (1, 1), and the six indices 0, 1, 2, 2, 1, 3 of them.
2. **A corner, as the vertex shader reads it.** `TileVertex` is 24 bytes: a position, a coordinate and a place, at
   locations 0, 1 and 2 of one binding; their formats are `R32G32B32_SFLOAT`, `R32G32_SFLOAT` and `R32_UINT`. The
   buffers are `HostBuffer`s ([Lesson 15](lesson:15#step-19), Step 19), bound with `BindAsVertexBuffer` and
   `BindAsIndexBuffer` ([Lesson 21](lesson:21#step-26), Step 26).
3. **The camera.** `Common::Perspective` (given, in `Common/Maths.hpp`) returns the projection matrix for a vertical
   field of [[view]] in radians, here 60 degrees turned to radians, an aspect and the near and far distances.
   `Common::LookAt` (the same header) returns the [[view]] matrix of a camera at one point looking at another, here from
   (0, 1, 1.5) to (0, 0.8, -10). Their product is one matrix, a push constant for the vertex stage.
4. **The rates, where they are right.** `gbuffer.frag` runs drawn forward: its 2 by 2 blocks are one triangle's, the
   rasterizer adding pixels past the triangle's edge to fill a block (Step 1). `dFdx` and `dFdy` of the coordinate
   there are the forward frame's own rates, and they are stored beside it.
5. **A place as a whole number, handed on flat.** The place is the same at all four corners, and a whole number
   cannot be interpolated: GLSL asks that a fragment shader's integer input be `flat`, which hands on one corner's
   value as it is. `gbuffer.frag` declares the place so, `scene.vert`'s output says the same, and `gbuffer.frag`
   stores it plus 1.
6. **No depth target, and no culling.** Seen from inside, no tile of the corridor is behind another on the screen, so
   the pass needs no depth target. And it must not cull: the README builds both walls from the same two edges, along
   the corridor and up, so their corners run in the same order, and from inside one wall is seen from its front and
   the other from its back. The builder's default removes back faces: measured, the right wall is not drawn (run
   a14).

@plan
1. `Tiles.hpp`: the public struct `TileVertex`, a `glm::vec3` `position`, a `glm::vec2` `uv` and a `uint32_t`
   `place`; `MakeScene` and `MakeFirstPass`; the members `vertices_`, `indices_`, `indexCount_`, `viewProjection_` and
   `first_`.
2. `Tiles.cpp`: a static assertion that `TileVertex` is 24 bytes.
3. `MakeScene`: a lambda that adds one tile from a corner, an edge along, an edge up and a material: its four corners
   in the README's order, each with the material as its place for now, and its six indices. For each of the 24 rows,
   the README's four floor tiles, then for each of the three courses the left wall's tile and the right wall's.
4. Keep the index count; log the README's line. The camera: `Common::Perspective()` of `glm::radians()` of `60.f`,
   the target's aspect, `0.1f` and `100.f`, times `Common::LookAt()` of the README's eye and point.
5. `HostBuffer()` of the vertices with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` into `vertices_`, and of the indices with
   `VK_BUFFER_USAGE_INDEX_BUFFER_BIT` into `indices_`.
6. `MakeFirstPass`: `GraphicsPipelineBuilder`: `AddShader()` of `Shaders/scene.vert` and `Shaders/gbuffer.frag`;
   `AddVertexBinding()` 0 of the vertex's size; `AddVertexAttribute()` for locations 0, 1 and 2 with their formats and
   `offsetof()`; `SetCullMode()` none; `AddColorAttachment()` of the three formats, in order; a push constant range
   of one `glm::mat4` for the vertex stage; build into `first_`.
7. `RecordFirstPass`, inside the rendering: bind `first_`; `vkCmdSetViewport()` and `vkCmdSetScissor()` of
   `TargetViewport()` and `TargetScissor()`; `vkCmdPushConstants()` of the matrix; bind the two buffers, 32-bit
   indices; `vkCmdDrawIndexed()` of the index count.
8. `Shaders/scene.vert`: in, location 0 a `vec3`, 1 a `vec2`, 2 a `uint`; the push block `Camera` of one `mat4`;
   out, location 0 the coordinate, location 1 the place, `flat`; `gl_Position` the matrix times the position, w
   `1.0`.
9. `Shaders/gbuffer.frag`: in, the coordinate and the place, `flat`; out, location 0 a `vec2`, 1 a `vec4`, 2 a
   `uint`: the coordinate; `dFdx()` of it, then `dFdy()` of it; the place plus `1u`.
10. `Setup`: `"scene"` before `"g-buffer"`, `"first pass"` after it.

@rules
the corridor as the README gives it: 240 tiles, each its own four corners in the order (0, 0), (1, 0), (0, 1), (1, 1), indices 0, 1, 2, 2, 1, 3 | the checks read pixels of these tiles at these places. The log line `240 tiles, 480 triangles` is the README's.
the rates stored are `dFdx` and `dFdy` of the coordinate, in the first pass | drawn forward, a block is one triangle's. Measured, the rates taken instead in the second pass, `dFdx` and `dFdy` of the stored coordinate: (59, 254), the lime tile's first column of texels, came out pale yellow, rgb(197, 214, 78), the lime's yellow and green blended: its rate along x said a whole tile in one pixel, a seam at every tile's edge (run a01).
both rates, `dFdy` the vertical one | Step 3. Measured, the vertical rate stored as `dFdx` again: the far floor's spread 0.2218, noise, where 0.07 to 0.12 is due, and two more checks fail, 6 of 9 (run a06). Measured, one rate, the longer, stored as both: the far right wall's lines gone, a spread of 0.0403, 7 of 9 (run a04).
the place stored plus 1 | 0 is the sky (Step 9). Measured, stored as it is: every tile reads the texture before its own, and the near slate tile shows the missing material; 1 of 9 passes (run a05).
the place `flat` in `gbuffer.frag` | an integer input of a fragment shader must be. Measured, a fragment shader with a `uint` input and no `flat`: the compiler refuses it, "'uint' : must be qualified as flat in"; the vertex shader's `uint` output without `flat` compiles (glslangValidator 15.1.0; `renders/flat.sh`, `renders/flat.out`). `scene.vert` writes it too, so that both declarations say the same.
the first pipeline with `CullMode::None` | both walls have their corners in the same order, so one of them is seen from its back. Measured, the builder's default cull mode: the right wall is not drawn, 48205 pixels changed, all at x 291 to 511; (315, 262), which the check "A far tile reads a coarser level" reads, is sky, rgb(129, 162, 220), and the check on the far right wall's lines fails too, its region's spread 0.0385: 7 of 9 (run a14).

@checks

@hint
`offsetof(TileVertex, uv)` gives a member's offset; the formats follow the types. A lambda capturing the two vectors
by reference adds a tile in five lines: `first` is the vertices' size before the four go in, and the six indices are
`first` plus 0, 1, 2, 2, 1, 3. The trap: the walls' tiles have their "up" edge along y and their "along" edge along
-z, the floor's "up" along -z: copy the README's three lines exactly, or the checks read another tile.

@pseudo
add(corner, along, up, material):
    first = vertices.size(); place = material   (Step 11: its place)
    vertices += (corner, (0, 0), place), (corner + along, (1, 0), place),
                (corner + up, (0, 1), place),
                (corner + along + up, (1, 1), place)
    indices += first + 0, 1, 2, 2, 1, 3
for row in 0 .. 23: z = -row
    for column in 0 .. 3: add((-2 + column, 0, z), (1, 0, 0),
                              (0, 0, -1), (column + row) % 2)
    for course in 0 .. 2:
        add((-2, course, z), (0, 0, -1), (0, 1, 0), 2 + (row + course) % 2)
        add((2, course, z), (0, 0, -1), (0, 1, 0), 4 + (row + course) % 2)
log "240 tiles, 480 triangles"
viewProjection_ = Perspective(radians(60), aspect, 0.1, 100)
                * LookAt((0, 1, 1.5), (0, 0.8, -10))

scene.vert: outUv = uv; outPlace = place (flat)
            gl_Position = viewProjection * (position, 1)
gbuffer.frag: outUv = uv; outRates = (dFdx(uv), dFdy(uv))
              outPlace = place + 1

RecordFirstPass, inside the rendering:
    first_->Bind(cb); viewport and scissor; push viewProjection_
    vertices_->BindAsVertexBuffer(cb); indices_->BindAsIndexBuffer(UINT32)
    vkCmdDrawIndexed(cb, indexCount_, 1, 0, 0, 0)

@mine

@seen The corridor, in the stored coordinates: each tile black at its first corner, red at the end of its edge along, green at the end of its edge up, yellow at the far corner. The checks on tiles read their textures, which Step 11 makes. The log has the line `240 tiles, 480 triangles`.

## Step 11 · The textures, every one in a table {think}

@job
`Tiles.hpp` and `Tiles.cpp` again, and `Shaders/resolve.frag` in a second form. A new step of `Setup`,
`"materials"`, before `"scene"`: it paints the README's seven textures, makes each one's levels, fills an image with
them and puts them all in one descriptor set, a table, at places it is handed by an allocator; `AddTexture` does one
texture. Each tile's corners get its texture's place, `MakeDevice` asks for what such a table needs, and the second
pass samples each pixel's texture with `textureGrad`, at the stored coordinate, with the stored rates. Inputs: the
README's painter. Result: the corridor in its six materials. A table that is full, an image or a set that cannot be
made: an error from `Setup`.

@idea
1. **One table, one number a tile.** The second pass draws one triangle for the whole screen: it cannot bind a
   texture per tile. Every texture goes into one array, and a tile carries a place in it
   ([Lesson 42](lesson:42#step-1), Step 1), stored with the coordinate (Step 10).
2. **The same parts as App 95a.** One binding, an array of 16 combined image samplers, with `RequiredBindingFlags()`
   ([Lesson 42](lesson:42#step-8), Step 8); the [[layout]] and the pool each with their update-after-bind flag;
   `Allocate` given the count ([Lesson 42](lesson:42#step-9), Step 9); the six features ([Lesson 95](lesson:95#step-13),
   Step 13).
3. **Every level, made on the CPU.** Far away many texels fall in one pixel, and only a coarser level gives their
   colour (Step 2: level 0 alone put 6412 pixels wrong). The README's `NextLevel` averages each 2 by 2 texels of a
   level into one of the next: 7 levels, 64 down to 1, as `MipLevelCount` counts them
   ([Lesson 26](lesson:26#step-12), Step 12), which `SetFullMipChain` asks.
4. **One buffer, seven regions.** The levels go one after another into one staging buffer; one copy with seven
   regions, each what `Resources::MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) returns for its level,
   a `VkBufferImageCopy` of the whole level at its level's offset in the buffer, fills the image in one
   `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16), between the image [[moved]] to `TRANSFER_DST_OPTIMAL`
   and on to `SHADER_READ_ONLY_OPTIMAL`.
5. **A place is the allocator's to give.** `BindlessIndexAllocator::Acquire` ([Lesson 41](lesson:41#step-9), Step 9)
   hands out the next free place; the missing material goes in first and gets place 0, so material k is at place
   k + 1. A tile is given its material's place, not its number.
6. **The level, from the stored rates.** `textureGrad(texture, coordinate, rate along x, rate along y)` samples with
   the level the rates ask for. The index into the array differs from pixel to pixel, so it is qualified
   `nonuniformEXT`.

@plan
1. `Tiles.hpp`: a public constant `kTableCapacity`, `16u`; `MakeMaterials`, and `AddTexture`, which takes a material
   and returns a `Result` of a `uint32_t`; the members `textures_` (a vector of images), `textureSampler_`,
   `tableLayout_`, `tableSets_`, `tableSet_`, `slots_` (a `BindlessIndexAllocator` of `kTableCapacity` places and 1
   frame in flight) and `materialSlots_` (a vector of `uint32_t`).
2. `Tiles.cpp`: the README's painter and its constants. `MakeDevice`: `Require()` of the six members of
   `VkPhysicalDeviceVulkan12Features` the README lists.
3. `MakeMaterials`: a sampler with `SamplerBuilder`: `SetFilter()` linear, `SetMipmapMode()` linear,
   `SetAddressMode()` repeat. The table's [[layout]]: binding 0, `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, fragment
   stage, a count of `kTableCapacity`; `SetBindingFlags()` of `Descriptors::RequiredBindingFlags()`; `AddFlags()` of
   `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`.
4. A second allocator, `tableSets_`: 1 set a pool, `kTableCapacity` combined image samplers a set, `AddFlags()` of
   `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`. Allocate `tableSet_` with the count `kTableCapacity`.
5. `AddTexture()` of `kMissing`, its place not kept; then of each material from 0 to 5, its place appended to
   `materialSlots_`. Log the README's line.
6. `AddTexture`: an `ImageBuilder`, 64 by 64, `VK_FORMAT_R8G8B8A8_UNORM`, `SetFullMipChain()`, the usages
   `VK_IMAGE_USAGE_SAMPLED_BIT` and `VK_IMAGE_USAGE_TRANSFER_DST_BIT`; the level count, `MipLevelCount()` of the size.
7. Level 0 is `PaintMaterial()`. For each level: a region, `Resources::MakeBufferImageCopy()` of the builder's
   description at that level, layer 0, one layer, at the bytes gathered so far; append the level's texels; unless the
   level is 1 texel across, the next level is `NextLevel()` of this one.
8. Build the image; `HostBuffer()` of all the texels with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`. In one
   `Commands::ImmediateSubmit()` with `SetupPool()`: the image from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; one `vkCmdCopyBufferToImage()` with every region; the image to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
9. `Acquire()` a place from `slots_`; none left is an `Error` of `ErrorCode::OutOfMemory`. `WriteImage()` at binding
   0 the image's view, the sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, as a combined image sampler, at
   that array element; `Update()` of `tableSet_`. Keep the image in `textures_`; return the place.
10. `MakeScene`: a tile's place is `materialSlots_` at its material. `Setup`: `"materials"` before `"scene"`.
11. `MakeResolve`: a second `AddDescriptorSetLayout()`, of `tableLayout_`. `ExecuteIteration`: bind two sets,
    `gbufferSet_` and `tableSet_`.
12. `Shaders/resolve.frag`: require `GL_EXT_nonuniform_qualifier`; at set 1, binding 0, `materials`, an array of
    `sampler2D` with no size. In `main`, after the coordinate: the rates, `texelFetch()` of `rates`; the output is the
    first three components of `textureGrad()` of `materials` at `nonuniformEXT()` of the place less `1u`, at the
    coordinate, with the rates' first two components and their last two, alpha `1.0`.

@rules
the table: 16 combined image samplers with `RequiredBindingFlags()`, the [[layout]] with `UPDATE_AFTER_BIND_POOL`, a pool with `UPDATE_AFTER_BIND`, allocated with a count of 16 | App 95a's table, Lesson 42's parts. Measured, the pool without its flag: "pSetLayouts[0] was created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT but the descriptorPool was created with VkDescriptorPoolCreateFlags(0)" (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`), stage 4 (run a24). Measured, the binding without its four flags: the picture the same and the layer silent (run a27), as in App 95a: nine of the sixteen places are never written, which only `PARTIALLY_BOUND` allows. Checked only by reading it.
the device made with the six features | each is a rule of Vulkan's. Measured, two of them left out in turn: both times the layer reports the shader's module, "SPIR-V Capability RuntimeDescriptorArray was declared" (run a22) and "SPIR-V Capability SampledImageArrayNonUniformIndexing was declared" (run a23), both `VUID-VkShaderModuleCreateInfo-pCode-08740`. The framework's messenger lets the call go on: the app runs and draws the right picture, 0 pixels unlike the reference, and stage 4 fails at the end, because the run reported an error. The other four are checked only by reading them.
a texture's place is what `Acquire` returned, and its descriptor is written at that array element | Measured, every texture written at place 0: the app crashed during its frame, after `Setup`, with exit code 139, at stage 4 (run a26). The run does not show where; the likely reason is that places 1 to 6 were never written, and the tiles index them. A table of 4 places for 7 textures: `Acquire` returns nothing for the fifth, and `Setup` fails with "the table of 4 textures is full", exit code 1 (run a25).
the missing material first, at place 0; a tile's place is `materialSlots_` at its material | the check "Each tile wears its own texture" reads a near slate tile, material 0, at place 1. Measured, the tiles given numbers: the slate tile shows the missing material, magenta and black, and 1 of 9 passes (run a20).
every level, each made by `NextLevel` from the one before, each copied at its own offset | the far tiles read coarse levels: the check "A far tile reads a coarser level" reads one, the teal checker averaged, rgb(128, 175, 160). Measured, only level 0 copied, one region of the seven: the other six levels are never written, and that pixel came out rgb(185, 111, 171), 7 of 9 (run a13).
the texture sampled with `textureGrad` and the stored rates | stage 3's check "Nothing is sampled at a level the GPU works out" forbids `OpImageSampleImplicitLod`. Measured, each sample with `texture()`: stage 3 stops on that check (run a09). Measured, every sample at level 0, with `textureLod`: the far teal tile reads the few texels it lands on, rgb(56, 138, 132), and the far right wall is too noisy, 7 of 9 (run a02).
the index into `materials` qualified `nonuniformEXT` | the index differs from pixel to pixel within one draw. Measured, without it: the pixel the check "A pixel at a tile's edge reads its own tile's texture" reads, a candy stripe at (19, 487), took the slate tile's texture beside it, and 5 of 9 pass (run a21).

@checks

@hint
`AddBinding`'s fourth argument is the count; `SetBindingFlags` is for the binding added last. `Allocate` has a second
form that takes the count for a binding of variable size. `MakeBufferImageCopy`'s last argument is the offset in
bytes: the texels gathered so far times `sizeof(uint32_t)`. `WriteImage`'s fifth argument is the descriptor's type
and its sixth the array element. `std::move(result).Value()` moves an image out of its `Result`. The trap: the region
must be made before the level's texels are appended, or its offset is the next level's.

@pseudo
MakeMaterials:
    textureSampler_ = SamplerBuilder: Linear, mipmap Linear, Repeat
    tableLayout_ = 0: COMBINED_IMAGE_SAMPLER, FRAGMENT, count 16
                   SetBindingFlags(RequiredBindingFlags())
                   AddFlags(UPDATE_AFTER_BIND_POOL)
    tableSets_ = 1 set a pool, 16 COMBINED_IMAGE_SAMPLER a set,
                 AddFlags(UPDATE_AFTER_BIND)
    tableSet_ = tableSets_->Allocate(*tableLayout_, 16)
    AddTexture(kMissing)                               // place 0
    for material in 0 .. 5: materialSlots_ += AddTexture(material)
    log "6 materials and the missing one in a table of 16"

AddTexture(material):
    builder: 64 x 64, R8G8B8A8_UNORM, SetFullMipChain(),
             SAMPLED | TRANSFER_DST
    levels = MipLevelCount(64 x 64); level = PaintMaterial(material)
    for k in 0 .. levels - 1, size from 64 halving:
        regions += MakeBufferImageCopy(desc, k, 0, 1,
                                       texels.size() * 4)
        texels += level
        if size > 1: level = NextLevel(level, size)
    texture = builder.Build(); staging = HostBuffer(texels, TRANSFER_SRC)
    ImmediateSubmit(SetupPool()):
        TransitionImage(UNDEFINED -> TRANSFER_DST)
        vkCmdCopyBufferToImage(staging, texture, TRANSFER_DST, regions)
        TransitionImage(TRANSFER_DST -> SHADER_READ_ONLY)
    slot = slots_.Acquire(); none: Error(OutOfMemory, "... is full")
    WriteImage(0, view, textureSampler_, SHADER_READ_ONLY,
               COMBINED_IMAGE_SAMPLER, slot); Update(tableSet_)
    textures_ += texture; return slot

resolve.frag: set 1, binding 0: sampler2D materials[]
    rate = texelFetch(rates, pixel, 0)
    colour = (textureGrad(materials[nonuniformEXT(place - 1)], uv,
                          rate.xy, rate.zw).rgb, 1)

@mine

@seen The corridor in its materials. Two checks still fail, both on the far walls: one sample a pixel reads the level of the footprint's long side and blurs its short side with it, and the plum tiles' lines go.

## Step 12 · Anisotropic filtering, by hand {think}

@job
`Tiles.hpp`, `Tiles.cpp` and `Shaders/resolve.frag`, finished. The app gets its option, `--taps`, the most samples a
pixel may take, 16 unless told, and pushes it to the second pass each frame. The second pass filters each pixel
anisotropically: it finds the long side and the short side of the pixel's footprint in the texture from the two stored
rates, takes as many samples along the long side as the long side is longer than the short (at most `--taps`), each
with the long side cut by their number, and averages them. Inputs: the stored rates. Result: the finished picture, the
far floor and walls with their patterns kept.

@idea
1. **The footprint.** A pixel's two rates are two sides of the patch of texture it covers: one pixel to the right, one
   pixel down. Far down the corridor one side is many times the other ([Lesson 28](lesson:28#step-9), Step 9).
2. **One sample blurs.** `textureGrad` with the two rates reads the level of the longer side (Step 2), and so blurs the
   short side as much as the long one: the far right wall's plum lines, one texel thick every four, vanish into pink
   (Step 11's picture).
3. **Several samples, each sharper.** Cut the long side into n equal steps, with n the long side's length over the
   short's, rounded up: each sample's footprint, a step by the short side, is about as long as it is wide, and reads
   the level of the short side. Their average covers the whole footprint.
4. **Centred on the pixel.** Sample k of n is at the coordinate plus the step times (k + 0.5 - n / 2): from half the
   long side before the coordinate to half after it.
5. **At most `--taps`.** Each sample is a texture read; the count is capped, as a sampler's `maxAnisotropy` is
   (16 on the course's GPU, [Lesson 28](lesson:28#step-9), Step 9). Here the cap of 16 binds on a few hundred pixels
   near the corridor's far end, none of them one a check reads (run a34).
6. **An option, pushed.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17; given, in `Framework/App.hpp`),
   called in the constructor, declares `--taps` and writes its value into a member before `Setup`. `--taps 1` is no
   anisotropic filtering at all: the same picture as Step 11's.

@figure aniso

@plan
1. `Tiles.hpp`: a member `taps_`, a `uint32_t` of `16u`.
2. `Tiles.cpp`, the constructor: `AddOption()` of `"taps"`, a line of help, and `taps_`.
3. `MakeResolve`: a push constant range of one `uint32_t` for the fragment stage. `ExecuteIteration`, after binding
   the sets: `vkCmdPushConstants()` of `taps_`.
4. `Shaders/resolve.frag`: the push block `Filtering` of one `uint`, `taps`.
5. A function `Anisotropic` of the place, the coordinate and the two rates: whether x is the longer, `dot()` of each
   with itself compared, x on a tie; the longer rate and the shorter; their lengths' ratio, the shorter's length kept
   above a millionth of a millionth.
6. The count: `ceil()` of the ratio, clamped between `1.0` and the taps, as a `uint`. The step: the longer rate over
   the count.
7. For each k below the count: the coordinate plus the step times k plus `0.5` less half the count; add the first
   three components of `textureGrad()` of `materials` at `nonuniformEXT()` of the place, there, with the step and the
   shorter rate. Return the sum over the count.
8. `main`: the output is `Anisotropic()` of the place less `1u`, the coordinate, and the two rates, alpha `1.0`.

@rules
the samples along the longer rate, compared by length | the check "The samples run along the footprint's long side" reads a far lime tile on the left wall. Measured, the samples spread along the short side: it lands on one green line, rgb(41, 117, 27) where rgb(187, 208, 75) is due, and the far floor is noise, 6 of 9 (run a31).
the count: the ratio rounded up, from 1 to `--taps`; each sample read with the step and the short rate | Measured, one sample, `--taps 1`: the far right wall's spread 0.0403 where 0.085 to 0.115 is due, 7 of 9 (run a30). Measured, each sample read with the whole long rate: as blurred as one sample, 6 of 9 (run a32).
the samples centred: the step times (k + 0.5 - n / 2) | the check "The samples are centred on the pixel" reads a far slate tile. Measured, started at the coordinate: the colour of the texels a little further on, rgb(35, 61, 124) where rgb(82, 114, 172) is due, 6 of 9 (run a33).
at most `--taps` samples | each sample is a read. Measured, the cap left out: 486 pixels changed, all in a band at the corridor's far end (x 202 to 309, y 266 to 275), and every check still passed (run a34): no footprint where a check looks is more than 16 times longer than it is wide. Checked only by reading it.
the sampler's own anisotropy left at 1 | Step 4: this GPU ignores it through `textureGrad`. Measured, the sampler's anisotropy of 16 with one sample: the same picture as one sample alone, pixel for pixel (the comparison of runs a35 and a30 in `renders/appvariants.out`), and the same two checks fail, 7 of 9 (run a35). And it needs the device's `samplerAnisotropy`: without it, `SamplerBuilder::Build` refuses, "an anisotropy of 16 needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true) (VUID-VkSamplerCreateInfo-anisotropyEnable-01070)", and `Setup` fails, exit code 1 (run a36).

@checks

@hint
`dot(v, v)` is the squared length: comparing those is comparing lengths. `ceil` returns a `float`; `uint()` of it
after the `clamp`. A loop of a `uint` k from `0u` while k is below the count. The trap: each sample's own rates are the
step and the short rate, not the two stored rates: with the long rate whole, every sample reads the level one sample
would, and the filter does nothing.

@pseudo
Anisotropic(place, uv, dx, dy):
    xLonger = dot(dx, dx) >= dot(dy, dy)
    longer = xLonger ? dx : dy; shorter = xLonger ? dy : dx
    ratio = length(longer) / max(length(shorter), 1e-12)
    count = uint(clamp(ceil(ratio), 1, filtering.taps))
    step = longer / count
    sum = 0
    for k in 0 .. count - 1:
        at = uv + step * (k + 0.5 - 0.5 * count)
        sum += textureGrad(materials[nonuniformEXT(place)], at,
                           step, shorter).rgb
    return sum / count

main: colour = (Anisotropic(place - 1, uv, rate.xy, rate.zw), 1)

@mine

@seen All five stages pass, 9 of 9. The two checks on the far walls pass now: the far right wall keeps its plum lines, and the far lime tile on the left wall its own colour.

## Step 13 · App B: the app, the ids, and a pass that shows them {think}

@job
App B's files in a first form that runs: `main.cpp`, `Mosaic.hpp` and `Mosaic.cpp`, and two shaders,
`Shaders/fullscreen.vert` and `Shaders/resolve.frag`. The class `Apps::Mosaic` makes a device that can draw, a target
of [[ids]], a sampler for it and the descriptor set the second pass reads it through, and the second pass's pipeline.
Each frame has both passes in place: the first clears the [[ids]] to 0 and draws nothing yet; then the hand-over; then
the second pass covers the target with one triangle and colours every pixel from its [[id]]: the grout for 0, a colour
of its own for any other number. Inputs: the command line, which the framework reads. Result: a picture of grout,
every pixel of it drawn by your second pass. A device, an image, a sampler, a set or a pipeline that cannot be made
comes back from `Setup` as it was.

@idea
1. **App A's start, and App 95a's viewer.** The class, `main`, `RunSteps` and `MakeDevice` are Step 8's; the [[ids]],
   their sampler, the set and the full-screen triangle are App 95a's ([Lesson 95](lesson:95#step-9), Step 9),
   already yours: this step puts them together.
2. **A target of whole numbers.** `ImageBuilder` makes the [[ids]], the target's size, `VK_FORMAT_R32_UINT`, with
   colour-attachment and sampled usage. The first pass clears them to 0 and stores them; nothing will ever write 0
   (Step 14), so 0 stays "no tessera here", the grout.
3. **Room for both sets.** The allocator is made once, with room for the two sets the app will have: this one, which
   gets a second binding, the atlas, in Step 16; and the floor's two buffers, Step 15's.
4. **A sampler that filters nothing**, the hand-over after the first pass, and a second pipeline with no culling, as
   in App A (Step 9).
5. **A colour for a number.** `resolve.frag` reads its pixel's own texel with `texelFetch` and takes the first
   component. 0 is the grout, (0.16, 0.14, 0.12); any other number goes through the README's `IdColour`, which
   scrambles it into a colour, so that neighbouring numbers get unrelated colours.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Mosaic.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Mosaic`.
2. `Mosaic.hpp`: the class `Mosaic`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, `Setup` and `ExecuteIteration`; private, `MakeDevice`, `MakeIds`, `MakeResolve` and
   `RecordFirstPass`, which takes a command buffer; the members `ids_`, `idSampler_`, `sets_`, `imageLayout_`,
   `imageSet_` and `resolve_`.
3. `Mosaic.cpp`: a constant `kIdFormat`, `VK_FORMAT_R32_UINT`; App A's `Attachment` helper, without its clear value
   (a value-initialised one clears an integer target to 0). The constructor passes the name `"Mosaic"` and a brief.
4. `Setup`: `RunSteps` of `"device"`, `"ids"` and `"resolve"`. `MakeDevice`: as Step 8's.
5. `MakeIds`: the [[ids]] with `ImageBuilder`; a sampler with `SetFilter()` and `SetMipmapMode()` nearest; an
   allocator of 2 sets a pool, 2 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and 2 `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`
   a set; the [[layout]] `imageLayout_`, binding 0 a combined image sampler for the fragment stage; allocate
   `imageSet_`; `WriteImage()` the [[ids]]' view, the sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`;
   `Update()`.
6. `MakeResolve`: as App A's in Step 9, with `imageLayout_`.
7. `RecordFirstPass` and `ExecuteIteration`: as App A's in Step 9, with the one target of [[ids]], and `imageSet_`
   bound as set 0.
8. `Shaders/fullscreen.vert`: App A's. `Shaders/resolve.frag`: version 460; at set 0, binding 0 a `usampler2D`
   `ids`; the output; the constant `kGrout`; the README's `IdColour`. In `main`: the [[id]], `texelFetch()` at the
   pixel; `0u` is `kGrout`, alpha `1.0`, and return; else `IdColour()` of it, alpha `1.0`.

@rules
the [[ids]]: the target's size, `R32_UINT`, usage colour attachment and sampled; cleared to 0 and stored | Lesson 95's target: one number a pixel, written by the first pass and read by the second. The check "Where no tessera is, the grout" reads (256, 40).
after the first pass, the [[ids]] from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` | Lesson 95's hand-over. Measured, left out: the layer reports the second pass's draw, "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`), and a hazard, "READ_AFTER_WRITE hazard detected". The framework's messenger lets the draw go on, so the picture is the right one, and stage 4 fails at the run's end, on the count of errors (run b13).
a nearest sampler | Measured, the builder's linear one: `VUID-vkCmdDraw-magFilter-04553`, stage 4 (run b14), as in App A's run a08.
the second pipeline with `CullMode::None` | Measured, the builder's default cull mode: nothing of the second pass is drawn, every checked pixel is black, rgb(0, 0, 0), and 0 of 10 pass (run b16).
the [[id]] read with `texelFetch` at `ivec2(gl_FragCoord.xy)`, level 0 | stage 3's check "The second pass reads the [[ids]] with texelFetch" looks for `OpImageFetch`. Measured, the [[id]] read with `texture()`: it is the only read of the [[ids]], so no `OpImageFetch` is left, and both of stage 3's checks fail (run b17).

@checks

@hint
Most of this step is App A's Step 9 with one target in place of three: copy what you can, and keep the names the
README gives. `IdColour` is given in the README; constants of a `uint` end in `u`. The trap: the [[ids]]' clear value
is `clearValue.color.uint32`, which a zeroed `VkClearValue` already holds as 0; `Attachment` needs no clear value at
all.

@pseudo
Mosaic(): App("Mosaic", "A mosaic floor from a visibility buffer, ...")
Setup: RunSteps("Setup", { "device", "ids", "resolve" })

MakeIds:
    ids_ = ImageBuilder: target's size, R32_UINT,
           COLOR_ATTACHMENT | SAMPLED
    idSampler_ = SamplerBuilder: filter Nearest, mipmap Nearest
    sets_ = 2 sets a pool; 2 COMBINED_IMAGE_SAMPLER and
            2 STORAGE_BUFFER a set
    imageLayout_ = 0: COMBINED_IMAGE_SAMPLER, FRAGMENT
    imageSet_ = sets_->Allocate(*imageLayout_)
    write: 0 ids_ view, idSampler_, SHADER_READ_ONLY; Update

MakeResolve, RecordFirstPass, ExecuteIteration: App A's (Step 9),
    one target of ids, imageSet_ as set 0

resolve.frag: set 0, binding 0: usampler2D ids; out vec4 colour
    id = texelFetch(ids, ivec2(gl_FragCoord.xy), 0).r
    colour = (id == 0 ? kGrout : IdColour(id), 1)

@mine

@seen Every stage runs. The picture is grout from edge to edge: every [[id]] is 0. The checks on tesserae read things that are not drawn yet.

## Step 14 · The floor, and a first pass that numbers its triangles {think}

@job
`Mosaic.hpp` and `Mosaic.cpp` again, and two shaders, new: `Shaders/tessera.vert` and `Shaders/ids.frag`. Two more
steps of `Setup`: `"scene"`, before `"ids"`, lays the README's 1600 tesserae, their corners and indices in two buffers,
and the camera's matrix; `"first pass"`, after `"ids"`, builds the pipeline that draws them into the [[ids]]. The
first pass now writes, for each pixel, its triangle's number plus 1, and the device asks for the feature that needs.
Inputs: the README's floor and camera. Result: the floor in its [[ids]]' colours, every triangle a colour of its own,
and one line in the log. A buffer or a pipeline that cannot be made comes back as it was.

@idea
1. **Every tessera its own corners.** Each tessera is four corners of its own and two triangles: tessera n is
   triangles 2n and 2n + 1. Its corner k carries the coordinate (k & 1, k >> 1), which the second pass will work out
   from the vertex's number (Step 15), so a corner stores only its position and its tessera's stone.
2. **Laid by hand, turned a little.** The README's floor: cell (i, j), a tessera of side 0.86 turned by an angle from
   one `Common::CpuRandom` of seed 96 (given, in `Common/CpuRandom.hpp`; its `Range` returns the next number of its
   sequence, from the first bound up to the second), taken in the cells' order; its stone from the README's `StoneOf`.
   The camera is made as App A's (Step 10), with `Common::Perspective` and `Common::LookAt`.
3. **One pair of buffers for both passes.** The corners and the indices are a vertex and an index buffer for the
   first pass, and storage buffers for the second: each `HostBuffer` has both usages.
4. **The number, plus 1.** `ids.frag` writes `gl_PrimitiveID` plus 1 ([Lesson 95](lesson:95#step-1), Step 1): the
   triangle's place in the draw, counted from 0, and 0 stays the grout. Reading `gl_PrimitiveID` in a fragment shader
   declares SPIR-V's `Geometry` capability: the device asks for `geometryShader`.
5. **Flat on the floor.** The tesserae lie side by side on one plane: none hides another, so the pass has no depth
   target. And no culling: with the README's corners and this camera, every tessera shows the face the builder's
   default removes. Measured, with the default not one tessera is drawn (run b18).

@plan
1. `Mosaic.hpp`: the public struct `Corner`, a `glm::vec3` `position` and a `uint32_t` `stone`; `MakeScene` and
   `MakeFirstPass`; the members `corners_`, `indices_`, `indexCount_`, `viewProjection_` and `first_`.
2. `Mosaic.cpp`: a static assertion that `Corner` is 16 bytes; the README's floor block.
   `MakeDevice`: `Require()` of `geometryShader`, a member of `VkPhysicalDeviceFeatures`.
3. `MakeScene`: a `Common::CpuRandom` of `96u`. For j from 0 to 39 and, inside, i from 0 to 39: the middle, the turn
   (`glm::radians()` of the random's `Range()` from `-8.f` to `8.f`), the two directions; the four corners, each with
   `StoneOf()` of the cell; the six indices.
4. Keep the index count; log the README's line. The camera: `Common::Perspective()` of `glm::radians()` of `50.f`, the aspect, `0.5f`
   and `100.f`, times `Common::LookAt()` from (0, 10, 22) to (0, 0, 2).
5. `HostBuffer()` of the corners with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` and `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`,
   and of the indices with `VK_BUFFER_USAGE_INDEX_BUFFER_BIT` and `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`.
6. `MakeFirstPass`: `GraphicsPipelineBuilder`: `AddShader()` of the two shaders; one binding of the corner's size and
   one attribute, location 0, `VK_FORMAT_R32G32B32_SFLOAT` at the position's offset; `SetCullMode()` none;
   `AddColorAttachment()` of `kIdFormat`; a push constant range of one `glm::mat4` for the vertex stage.
7. `RecordFirstPass`, inside the rendering: as App A's in Step 10, with the corners and the indices.
8. `Shaders/tessera.vert`: in, location 0 a `vec3`; the push block `Camera`; `gl_Position` the matrix times it.
   `Shaders/ids.frag`: out, a `uint` at location 0: `uint()` of `gl_PrimitiveID`, plus `1u`.
9. `Setup`: `"scene"` before `"ids"`, `"first pass"` after it.

@rules
the floor as the README gives it: the cells in its order, one `Common::CpuRandom` of seed 96, side 0.86, corner k at ((k & 1) - 0.5, (k >> 1) - 0.5) of the two directions, indices 0, 1, 2, 2, 1, 3 | the checks read pixels of these tesserae at these places. The log line `1600 tesserae, 3200 triangles` is the README's.
the first pass writes `gl_PrimitiveID` plus 1 | 0 is the grout. Measured, the number itself: every pixel rebuilds the triangle before its own, and an even triangle's is the tessera before, here a sky-blue one, rgb(125, 178, 235) where terracotta is due; the check "The first pass adds 1 to the triangle's number" fails, 6 of 10 (run b10).
the device with `geometryShader` | Lesson 95, Step 4. Measured, left out: "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`), stage 4 (run b15).
the first pipeline with `CullMode::None` | Measured, the builder's default cull mode: no tessera is drawn, every pixel the checks read is grout, rgb(41, 36, 31), and only the check on the grout passes, 1 of 10 (run b18).
the two buffers with both usages | the first pass binds them as a vertex and an index buffer, the second reads them as storage buffers (Step 15): a buffer is used only as its usage allows.

@checks

@hint
`random.Range(-8.f, 8.f)` is one number of the sequence: take it once a tessera, in the README's order, or every
tessera after the first mistake turns the wrong way. The two directions are (cos t, sin t) and (-sin t, cos t); a
corner's x and z are the middle's plus 0.86 times their sum, weighted. The trap: the position is (x, 0, z): the floor
is the plane y = 0, and the 2D maths gives x and z.

@pseudo
random = CpuRandom(96)
for j in 0 .. 39: for i in 0 .. 39:
    middle = (i - 19.5, j - 19.5); t = radians(random.Range(-8, 8))
    a = (cos t, sin t); b = (-sin t, cos t); first = corners.size()
    for k in 0 .. 3:
        at = middle + 0.86 * (((k & 1) - 0.5) * a + ((k >> 1) - 0.5) * b)
        corners += ((at.x, 0, at.y), StoneOf(i, j))
    indices += first + 0, 1, 2, 2, 1, 3
log "1600 tesserae, 3200 triangles"
viewProjection_ = Perspective(radians(50), aspect, 0.5, 100)
                * LookAt((0, 10, 22), (0, 0, 2))
corners_ = HostBuffer(corners, VERTEX_BUFFER | STORAGE_BUFFER)
indices_ = HostBuffer(indices, INDEX_BUFFER | STORAGE_BUFFER)

ids.frag: id = uint(gl_PrimitiveID) + 1

@mine

@seen The floor in its [[ids]]' colours: every triangle a colour of its own, two to a tessera, on the grout. The log has the line `1600 tesserae, 3200 triangles`.

## Step 15 · The rebuild: a coordinate and its rates, from the triangle {think}

@job
`Mosaic.hpp`, `Mosaic.cpp` and `Shaders/resolve.frag` again. The second pass gets a second set, the floor's two
buffers, and the camera's matrix as a push constant; for each pixel it fetches its triangle's three corners, puts
them on the screen as the first pass did, and works out the pixel's texture coordinate, and the coordinate one pixel
to the right and one pixel down, all from this triangle. For now it shows the coordinate as a colour. Inputs: the
[[ids]] and the two buffers. Result: every tessera in the colours of its coordinate, its own whatever its neighbours
are.

@idea
1. **The [[id]] less 1 is the triangle.** Its corners are the indices 3t, 3t + 1 and 3t + 2, and each index is a corner
   in the buffer the first pass drew from.
2. **On the screen as the first pass put them.** Each corner goes through the same matrix; its x and y over its w, times
   0.5, plus 0.5, times the target's size, is where it landed ([Lesson 95](lesson:95#step-12), Step 12).
3. **A corner's coordinate from its number.** Corner k of a tessera is vertex 4n + k, so k is the vertex's number mod
   4, and its coordinate is (k & 1, k >> 1): nothing to store.
4. **The rebuild, as a function.** Lesson 95's weights of a screen position among the three corners, each divided by
   its corner's w and all three by their sum, times the corners' coordinates: written once, as `UVAt`, a function of
   the position.
5. **The rates, from this triangle.** `UVAt` at the pixel's centre is the coordinate; at the centre plus (1, 0) and
   plus (0, 1), less the coordinate, the two rates: on this triangle's plane even where those pixels show another
   tessera, or the grout (Step 1's figure). In App B a 2 by 2 block at a tessera's edge holds grout, which never
   rebuilt a coordinate at all.

@figure rates

@plan
1. `Mosaic.hpp`: the members `sceneLayout_` and `sceneSet_`.
2. `MakeIds`: a second [[layout]], `sceneLayout_`: bindings 0 and 1, each a `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` for
   the fragment stage; allocate `sceneSet_`; `WriteBuffer()` the corners at 0 and the indices at 1, each from `0u`,
   `VK_WHOLE_SIZE`, as storage buffers; `Update()`.
3. `MakeResolve`: a second `AddDescriptorSetLayout()`, of `sceneLayout_`, and a push constant range of one
   `glm::mat4` for the fragment stage. `ExecuteIteration`: bind both sets, then `vkCmdPushConstants()` of the matrix.
4. `Shaders/resolve.frag`: the README's `Corner`, its two buffers at set 1 and the push block `Camera`; `IdColour`
   goes.
5. Three functions: `Cross2` of two `vec2`, the z of their cross product; `CornerUV` of a vertex's number; `UVAt` of
   a position, the three screen corners, their clip positions and their coordinates.
6. `main`, after the grout: the triangle, the [[id]] less `1u`; the target's size, `textureSize()` of the [[ids]]. For
   each k of 0, 1, 2: the vertex, `indices` at three times the triangle plus k; its clip position, the matrix times
   the corner's x, y, z and `1.0`; its place on the screen; its coordinate, `CornerUV()` of the vertex.
7. `here`, `UVAt()` at `gl_FragCoord.xy`; `dx` and `dy`, `UVAt()` at `gl_FragCoord.xy` plus (1, 0) and plus (0, 1),
   each less `here`. The output: `here` as red and green, blue `0.0`, alpha `1.0`.

@rules
`resolve.frag`'s declarations as the README gives them | they are a contract with the sets `Mosaic.cpp` writes: set 0 the [[ids]] (and the atlas from Step 16), set 1 the corners and the indices.
the weights divided by each corner's w, then by their sum | Lesson 95's perspective correction. Measured, left out: on tesserae this small the weights as the screen gives them are nearly right, 80245 pixels changed, and every check passed (run b12). Checked only by reading it here; App 95a checks it.
the rates: `UVAt` one pixel right and one pixel down, less `here`, all on this triangle | Step 2. Measured, `dFdx` and `dFdy` of `here` instead: the far copper tessera at (270, 152), at its edge beside the grout, came out a lighter copper, rgb(188, 117, 74) where rgb(139, 83, 49) is due: its block held grout pixels, and the check "No seam at a tessera's edge" fails (run b01).
the triangle is the [[id]] less 1 | Measured, the 1 left on: each pixel rebuilds the triangle after its own, and an odd triangle's is the next tessera's; the check "The second pass takes the 1 off" fails, 7 of 10 (run b11).

@checks Every check on a tessera reads a colour its stone gives, and there are no stones until Step 16.

@hint
A GLSL function can take arrays: `vec2 s[3]` as a parameter. `Cross2(e1, e2)` of the triangle's two edges from corner
0 is twice its area on the screen; the weights of a point d from corner 0 are `Cross2(d, e2)` and `Cross2(e1, d)`
over it, and 1 less both for corner 0. The trap: `CornerUV` of the vertex's number, the index read from the buffer,
not of k, the corner's place 0, 1 or 2 in the triangle.

@pseudo
CornerUV(vertex): k = vertex % 4; return (float(k & 1), float(k >> 1))
UVAt(p, s[3], c[3], uv[3]):
    e1 = s[1] - s[0]; e2 = s[2] - s[0]; d = p - s[0]
    den = Cross2(e1, e2); b1 = Cross2(d, e2) / den; b2 = Cross2(e1, d) / den
    w = (1 - b1 - b2, b1, b2) / (c[0].w, c[1].w, c[2].w)
    w /= w.x + w.y + w.z
    return w.x * uv[0] + w.y * uv[1] + w.z * uv[2]
main, after the grout:
    triangle = id - 1; size = vec2(textureSize(ids, 0))
    for k in 0, 1, 2:
        vertex = indices[3 * triangle + k]; corner = corners[vertex]
        c[k] = camera.viewProjection * (corner.x, corner.y, corner.z, 1)
        s[k] = (c[k].xy / c[k].w * 0.5 + 0.5) * size
        uv[k] = CornerUV(vertex)
    here = UVAt(gl_FragCoord.xy, s, c, uv)
    dx = UVAt(gl_FragCoord.xy + (1, 0), s, c, uv) - here
    dy = UVAt(gl_FragCoord.xy + (0, 1), s, c, uv) - here
    colour = (here, 0, 1)

@mine

@seen Every tessera in its coordinate's colours: black at its first corner, red and green at the next two, yellow at the far one, whatever its neighbours are. The checks on stones still fail: there are no stones yet.

## Step 16 · The atlas: sixteen stones in BC1 {think}

@job
`Mosaic.hpp`, `Mosaic.cpp` and `Shaders/resolve.frag` again. A new step of `Setup`, `"atlas"`, after `"device"`: it
paints the README's sixteen stones into one 256 by 256 picture, makes its levels down to 16 by 16, encodes each level
to BC1 on the CPU, block by block, and fills one image with all five. The image set gets the atlas as its binding 1;
the device asks for BC formats; and the second pass samples the stone's part of the atlas with `textureGrad`, the
coordinate and both rates [[moved]] into that part. Inputs: the README's painter. Result: the mosaic in its stones. A level
of the wrong size, an image, a buffer or a copy that fails: an error from `Setup`.

@idea
1. **One texture, sixteen stones.** Stone s is the square of the atlas at column s mod 4 and row s / 4, a quarter of the atlas each way: a tessera
   needs no place in a table, only its stone, which every corner carries.
2. **Into the stone's part.** The coordinate, 0 to 1 across the tessera, becomes the stone's origin plus a quarter of
   it; the rates are a quarter as large, since the coordinate [[moves]] a quarter as far for each pixel.
3. **Levels that keep one stone to a block.** Each level is the one before averaged (`NextLevel`), as in App A. BC1
   cuts a level into blocks of 4 by 4 texels ([Lesson 51](lesson:51#step-1), Step 1); a stone is 64 texels across
   at level 0 and 4 at level 4: one block. Below that a block would hold four stones in its two colours. Five levels,
   256 to 16.
4. **A block, encoded.** Its two colours are its texels' largest and smallest in each channel, each made R5G6B5. The
   larger goes first: a block whose first colour, as a number, is the larger is read in four colours, the two and two
   between them; otherwise in three and black ([Lesson 51](lesson:51#step-4), Step 4). Each texel gets the code of the
   nearest of the four, texel 4y + x; `PackBc1Block` ([Lesson 51](lesson:51#step-11), Step 11) makes the 8 bytes.
5. **Sizes in blocks.** A level's bytes are `LevelBytes` of BC1 and its size ([Lesson 51](lesson:51#step-8), Step 8):
   its blocks times 8. `LevelBytes` takes the format as `Formats::FindFormat` gives it (given, in
   `Formats/FormatTable.hpp`; [Lesson 49](lesson:49)): a pointer to the format's description, or null for a format
   the table does not have. Each level's offset in the staging buffer is the sum of the levels before it, counted so
   ([Lesson 51](lesson:51#step-2), Step 2). A BC image cannot be a blit's destination on this GPU
   ([Lesson 51](lesson:51#step-3), Step 3, measured it), so its levels are
   made on the CPU, and one copy of five regions fills it.
6. **`UNORM`, not `SRGB`.** The atlas's numbers are the stones' colours as painted; `VK_FORMAT_BC1_RGB_UNORM_BLOCK`
   hands them to the shader as they are.

@figure atlas

@plan
1. `Mosaic.hpp`: `MakeAtlas`; the members `atlas_` and `atlasSampler_`.
2. `Mosaic.cpp`: a constant `kAtlasFormat`, `VK_FORMAT_BC1_RGB_UNORM_BLOCK`; the README's stones block. `MakeDevice`:
   `Require()` of `textureCompressionBC`.
3. `To565` of a `glm::uvec3`: red shifted right by 3, then left by 11; green right by 2, left by 5; blue right by 3;
   joined. `From565` of a `uint16_t`, back to a `glm::ivec3`: each channel's bits, then repeated below
   themselves.
4. `EncodeBc1` of a level and its size: for each block, row by row: its 16 texels, texel k at k mod 4 across and
   k / 4 down; their largest and smallest in each channel; `color0` the largest's `To565()`, `color1` the smallest's;
   the four colours, `From565()` of each, then two thirds and one third between them; each texel's code, the nearest
   of the four by the sum of squared differences; append `Formats::PackBc1Block()` of the two and the codes.
5. `MakeAtlas`: a builder of 256 by 256, `kAtlasFormat`, `SetMipLevels()` of 5, sampled and transfer-destination
   usage. For each level, from `PaintAtlas()` down: its blocks, `EncodeBc1()`; if their size is not
   `Formats::LevelBytes()` of what `Formats::FindFormat()` finds for the format, and the level's size, a failure; the region at
   the bytes so far; append the blocks; the next level, `NextLevel()`.
6. Build the image; `HostBuffer()` of the bytes; one `ImmediateSubmit()` as App A's `AddTexture`; keep the image in
   `atlas_`; log the README's line; the sampler, linear both ways, clamped to the edge, into `atlasSampler_`.
7. `MakeIds`: binding 1 of `imageLayout_`, a combined image sampler for the fragment stage; `WriteImage()` 1 the
   atlas's view, its sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. `Setup`: `"atlas"` after `"device"`.
8. `Shaders/resolve.frag`: at set 0, binding 1, `atlas`, a `sampler2D`; the constants `kAtlasSize`, `256.0`, and
   `kShare`, `0.25`. The stone, `corners` at the triangle's first index. The origin, the stone mod 4 and the stone
   over 4, times `kShare`; `ddx` and `ddy`, the rates times `kShare`. The output: `textureGrad()` of the atlas at the
   origin plus `here` times `kShare`, with `ddx` and `ddy`, alpha `1.0`.

@rules
the atlas: `VK_FORMAT_BC1_RGB_UNORM_BLOCK`, 256 by 256, 5 levels | the check "The stones keep their colours" reads a near gold tessera. Measured, `BC1_RGB_SRGB`: every stone darker, the gold rgb(153, 81, 3) where rgb(203, 153, 27) is due, 1 of 10 (run b23). Measured, 7 levels, down to 4 by 4: the farthest tesserae read levels with four or sixteen stones to a block, and the turquoise at (383, 135) came out rgb(75, 131, 136), 9 of 10 (run b04).
a block's two colours: the largest in each channel first, the smallest second | four colours, no black. Measured, the smaller first: every texel coded 3 is black, and the near gold tessera at (482, 504) reads rgb(2, 2, 1), 9 of 10 (run b20).
R5G6B5: red in the top 5 bits, green in the next 6, blue in the low 5 | "the R channel in the high 5 bits, G in the next 6 bits and B in the low 5 bits" (Lesson 51, Step 4). Measured, red and blue the other way round: gold comes out blue, rgb(17, 139, 190), 1 of 10 (run b22).
the codes for texel 4y + x | `PackBc1Block`'s order (`Formats/Compressed.hpp`). Measured, taken column by column: every block turned about its diagonal, the near copper at (229, 477) darker, rgb(123, 71, 38), 8 of 10 (run b21).
each level's offset the bytes of the levels before it | Lesson 51, Step 2: a level's bytes are its blocks. Measured, each offset counted at 4 bytes a texel, as for `R8G8B8A8`: the offsets run past the 43648 bytes of the staging buffer, and the layer reports the copy, "pRegions[1] is trying to copy 270336 bytes to/from the (VkBuffer ...[staging]) which exceeds the VkBuffer total size of 43648 bytes" (`VUID-vkCmdCopyBufferToImage-pRegions-00171`), stage 4 (run b24).
the device with `textureCompressionBC` | the framework chooses "the best that has everything" the feature set requires (`Framework/App.hpp`, `CreateDevice`): asked for, the feature keeps that choice to GPUs that have the BC formats. No valid-usage rule of the 1.4.357 registry names the feature (its `validusage.json`). Measured, left out on this GPU, which has it: the same picture, and the layer said nothing (run b25). Checked only by reading it.
the coordinate and both rates [[moved]] into the stone's part of the atlas | the check "The rates are [[moved]] into the atlas with the coordinate" reads a near copper tessera. Measured, the rates left as the stone's own: a level two coarser, the grain blurred, rgb(162, 98, 60) where rgb(125, 72, 40) is due, 8 of 10 (run b02). Measured, the stone's column and row swapped: every tessera shows another stone, and 4 of 10 pass (run b06).
the atlas sampled with `textureGrad` | stage 3's check "Nothing is sampled at a level the GPU works out". Measured, the atlas sampled with `texture()`: stage 3 stops on that check (run b07).

@checks

@hint
`glm::max` and `glm::min` of two `glm::uvec3` work channel by channel. `(2 * c0 + c1) / 3` on `glm::ivec3` divides
each channel as an integer. A block is `by` and `bx` stepping by 4 through the level, its texel k at row `by + k / 4`
and column `bx + k % 4`. `LevelBytes` takes a `VkExtent3D`, depth 1. The trap: the region of a level must be made
before its blocks are appended, as in App A, and the next level is made from this level's texels, not from its blocks.

@pseudo
To565(c) = (c.r >> 3) << 11 | (c.g >> 2) << 5 | c.b >> 3
EncodeBc1(level, size):
    for by, bx in 0, 4, 8 .. size - 4:
        texel[k] = level[(by + k / 4) * size + bx + k % 4], k in 0 .. 15
        high, low = their max and min, channel by channel
        color0 = To565(high); color1 = To565(low)
        c0, c1 = From565(color0), From565(color1)
        palette = c0, c1, (2 c0 + c1) / 3, (c0 + 2 c1) / 3
        codes[k] = the nearest of the palette to texel[k]
        blocks += PackBc1Block(color0, color1, codes)
MakeAtlas:
    level = PaintAtlas()
    for k in 0 .. 4, size from 256 halving:
        blocks = EncodeBc1(level, size)
        if blocks.size() != LevelBytes(BC1, size x size): fail
        regions += MakeBufferImageCopy(desc, k, 0, 1, bytes.size())
        bytes += blocks; level = NextLevel(level, size)
    atlas_ = built; ImmediateSubmit: as AddTexture's
resolve.frag:
    stone = corners[indices[3 * triangle]].stone
    origin = (stone % 4, stone / 4) * 0.25
    ddx = dx * 0.25; ddy = dy * 0.25
    colour = (textureGrad(atlas, origin + here * 0.25, ddx, ddy).rgb, 1)

@mine

@seen The mosaic in its stones. Two checks still fail. The far lapis tessera, read at its edge, comes out a darker blue, rgb(43, 61, 120), where rgb(54, 88, 196) is due. The pixel the check on the rates reads, (214, 481) on a near copper tessera, comes out greyish, rgb(115, 105, 114), where rgb(125, 72, 40) is due. Step 17 puts both right.

## Step 17 · Kept inside its stone {quick}

@job
`Shaders/resolve.frag`, finished. Before it samples, the second pass works out which level the rates ask for and
clamps the coordinate half a texel of that level inside the stone's part of the atlas, so that the linear filter never reads a
texel of the stone beside it. Inputs: the coordinate in the atlas and its rates. Result: the finished mosaic.

@idea
1. **The filter reaches out.** A linear sample at a coordinate blends the four texels round it: half a texel each way.
   At a stone's edge, two of them are the next stone's.
2. **The texel that matters.** The sampler blends two levels; the coarser has the larger texels. The level the rates
   ask for is the base-2 logarithm of the longer rate's length in texels, the length times 256; rounded up, it is the
   coarser of the two, and it cannot be past the atlas's last level, 4.
3. **Half a texel of it.** At level L a texel is 2 to the L texels of level 0, 2 to the L over 256 of the atlas: the
   coordinate is clamped between the origin plus half of that and the origin plus a quarter less half of that, both
   ways.

@plan
1. `Shaders/resolve.frag`: a constant `kLastLevel`, `4.0`.
2. After the rates: `lambda`, `log2()` of the longer of `length()` of `ddx` and of `ddy`, times `kAtlasSize`.
3. The inset: `0.5` times `exp2()` of `ceil()` of `lambda`, clamped from `0.0` to `kLastLevel`, over `kAtlasSize`.
4. The coordinate: `clamp()` of the origin plus `here` times `kShare`, between the origin plus the inset and the origin
   plus `kShare` less the inset. The output samples there.

@rules
the inset: half a texel of the level the rates ask for, rounded up and clamped to 4 | the check "A tessera never shows its neighbour's stone" reads a far lapis tessera at its edge. Measured, no inset, Step 16's state: it comes out a darker blue, rgb(43, 61, 120) where rgb(54, 88, 196) is due, with texels of the stone beside it, 8 of 10 (run b03). Measured, the level rounded down, the finer of the two: the lapis at (380, 162) still mixed with its neighbour, rgb(48, 73, 155), 9 of 10 (run b05).

@checks

@hint
`clamp(v, lo, hi)` on a `vec2` with `vec2` bounds clamps both components at once. `max(length(ddx), length(ddy))` is
the longer rate's length. The trap: the clamp is round the stone's part, origin to origin plus `kShare`, not round
the whole atlas.

@pseudo
lambda = log2(max(length(ddx), length(ddy)) * 256)
inset = 0.5 * exp2(clamp(ceil(lambda), 0, 4)) / 256
at = clamp(origin + here * 0.25, origin + inset, origin + 0.25 - inset)
colour = (textureGrad(atlas, at, ddx, ddy).rgb, 1)

@mine

@seen All five stages pass, 10 of 10. The far lapis tessera keeps its blue at its edge, and the pixel on the near copper one reads its own copper.

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 96
RunApps.bat 96
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The checks' colours are the reference apps'
on this GPU; a hardware GPU filters and rounds its own way, and was not tried. The nearest it comes to a window: both
finished apps ran on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets,
presented each frame, and passed every check of their `expected.spec`, with nothing from validation layer 1.4.357, which was on (each log's
line "validation on"); and App A ran with its option, `--taps 4`, four samples at most (`renders/window.sh`,
`renders/window.out`):

@terminal renders/window.out 1-15

With four samples at most App A still passes every check: the far wall's lines need more than one sample, and four
are enough for the pixels the checks read. `--taps 1` is run a30 (Step 6).

@box At work
A renderer that textures late keeps what a texture needs, the coordinate, its rates, which texture, or rebuilds them
from the triangle, and samples once a pixel, after the depth of the frame is settled. Its rates come from the first
pass or from the triangle, never from the screen's 2 by 2 blocks, which in a full-screen pass span tiles and edges; a
`texture()` call that slips into such a pass is a seam waiting for the right [[view]], and a check like stage 3's, no
implicit-level sample in the second pass, finds it before any picture does. Atlases and compressed textures come with
it: one texture for many materials, its levels stopped while a block is still one material's.
@end

# Where this shows up next

- [Lesson 97](lesson:97) is bandwidth compared with a G-buffer.
