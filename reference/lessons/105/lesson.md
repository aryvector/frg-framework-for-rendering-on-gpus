lesson: 105
title: Coverage and sample masks
emoji: 🌿
kind: Shader
time: about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two apps, each run.

# Warm-up

One fixit from Lesson 104, about ten minutes. A colleague's model of overestimating rasterization leaves out the
pixels a needle touches only at its corner. Before you open a hint, say what the specification counts as covered when
overestimating.

@fixit 104a

# Before you start

@outcome
Two apps about the samples of a pixel, on your framework, and `RunApps` checks both. App A draws three panes of
coloured glass twice at four samples a pixel: above, blended and sorted far to near; below, stippled, each pane opaque
but keeping only some of each pixel's samples through `gl_SampleMask`, so that the depth test orders them and no sort
is needed. App B draws a path between two hedges of mipmapped grass: the left hedge a cut-out, which thins out and
vanishes down the path, the right one drawn with alpha to coverage from the same [[pipeline]], which fades instead.
Measured first, on the course's GPU, in a small frame of plain Vulkan: what a mask keeps, what each mistake with it
does, and how often the fragment shader runs.

**Time:** about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then eight steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Samples a pixel keeps {background}

At four samples a pixel, each pixel has four colour and four depth values, at the four standard positions Vulkan gives
for four samples to a device whose `standardSampleLocations` is `VK_TRUE`, as the course's GPU's is (`renders/limits.out`). Lesson 45 drew into
such images and resolved them: the resolve averages each pixel's four colours into one. The rasterizer works out which
of the four a triangle covers, the pixel's **coverage**; the fragment shader reads it as `gl_SampleMaskIn[0]`, one bit a
sample, and may write `gl_SampleMask[0]`. The specification is short about what that does: "If the bit in `SampleMask`
which is associated with that same sample index is set to 0, that coverage mask bit is set to 0." A mask can take
samples away and never add one.

@figure masks

Foliage is often drawn as [cut-outs](lesson:44#step-6), whose edges alias: each pixel is in or out. Blending it instead
needs sorting (Lesson 44). A shader can also make a [[surface]] part see-through without blending: keep n of the four
samples, n = round(alpha x 4), with the mask whose lowest n bits are set. The samples given up are left to whatever
else is drawn there, here the plane behind, and the resolve averages: n quarters of the [[surface]], the rest of what is
behind it. Unlike
blending it needs no sorting, since each sample is depth-tested as an opaque one; that is alpha to coverage, done by
hand.

## Step 2 · The frame measured {background}

Part 1 measures one small frame: one green foliage triangle at depth 0.2, drawn first; then a blue plane at depth 0.8, two triangles that
cover the whole frame. The foliage's alpha is 1 within 12 pixels of the frame's centre, and falls to 0 at 20, 8 pixels
later. The frame is 64 by 64, four samples a pixel, a depth test of `LESS`, resolved with `VK_RESOLVE_MODE_AVERAGE_BIT`.

The foliage is first on purpose, in front though it is. Drawn after it, the plane reaches a sample only by passing the
depth test there, which it does only in the samples the foliage gave up: the depth test is what keeps the plane out of
the foliage's. With the plane drawn first, the foliage would simply cover what it keeps
(Step 4 measures the plane drawn first).

## Step 3 · Measured: the frame, and the masks gone wrong {background}

The frame drawn in plain Vulkan with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318;
`renders/limits.sh` asked the machine, and `renders/limits.out` is its answer), the shader as the lesson writes it and changed one way at a
time: the colour at six pixels (one in each band, one where alpha is 0, one outside the foliage), how many pixels differ from the lesson's frame and how many are
neither the leaf's colour nor the plane's, and the fragment shader invocations, counted by a statistics query
(`renders/measure105.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-11

@image 105-right.png The frame as the lesson writes it, four times as large: the foliage opaque in the middle, then a band of three quarters, one of half, one of a quarter, then the plane.

Each band is an exact fraction: 45 166 89 is three quarters leaf, one quarter plane. "The layer: nothing" is the
program's own messenger speaking: it takes the layer's errors and returns `VK_FALSE`, so a call the layer reported
would still go on, and the line says that no error was reported in that run. With the foliage's mask ANDed with
`gl_SampleMaskIn` first, not one pixel changed: a mask can only remove what is covered.

@terminal renders/make.out 12-26

@image 105-count.png,105-noplane.png,105-darkened.png Left: the count written as the mask. Middle: the plane's path writing no mask. Right: the colour darkened, every sample kept.

The count written as the mask, `gl_SampleMask[0] = 4`, is 0100: one sample, and the opaque middle a quarter leaf. The
plane's path writing no mask lost the plane everywhere, black where it should show: a shader that writes the mask on one
path leaves it undefined on the others, as the OpenGL reference page for `gl_SampleMask` says (the rule is GLSL's), "undefined for any array elements of
any fragment shader invocation that fails to assign a value", and the course's GPU took that as no samples. The colour
darkened instead of samples given up made a dark green fade over black, never the plane behind.

## Step 4 · Measured: discard, and the samples shaded {background}

@terminal renders/make.out 27-46

@image 105-discard.png The foliage cut with discard below alpha 0.5: one hard edge, no bands.

Drawn the other way round, the plane first and then the foliage, the picture is the same: 0 pixels differ from the
lesson's frame (line 40).

How often did the fragment shader run? With the plane drawn first, 5822 invocations at four samples and 5692 at one
(lines 37 to 46): about one a pixel for each triangle that covers it, at either sample count. Once a sample would have
been 16384 for the plane alone, which covers every sample of the 4096 pixels. So the course's GPU ran the fragment
shader once a pixel, not once a sample. Drawn as the lesson draws, the foliage first, the same frame took 5268 at four
samples (line 5): 554 fewer, because where the foliage had already kept all four samples, nearer, the plane's fragments
failed the depth test before the shader ran, and never ran. These counts are this GPU's: statistics are counted
differently from one device to the next ([Lesson 97](lesson:97#step-2), Step 2, quotes the specification).

`discard` below 0.5 is Lesson 44's cut-out, and it takes away the coverage of every sample the invocation shaded. In the
words of the specification (1.4.357, the course's version, "Shader Termination and Demotion"): "samples covered by that shader
invocation have their coverage mask bits set to 0". The older 1.3.275 specification says it of the whole
fragment: a fragment can be "programmatically discarded" by `OpTerminateInvocation`, `OpDemoteToHelperInvocationEXT` or
`OpKill`. Here one invocation covered all four samples, and the cut came out hard: only 14 pixels were of a mixed
colour, all along the triangle's own lower right edge, where multisampling still smooths. At one sample a pixel, the
lesson's shader gives no fade at all: one sample, kept or not.


## Step 5 · Two apps: stippled glass, a meadow path {background}

@image 105a-step-11.png,105b-step-15.png Left, App A: above, the three panes blended far to near; below, stippled, each keeping some of every pixel's samples. Right, App B: the left hedge a cut-out, the right one drawn with alpha to coverage.

**App A, stippled glass.** Three panes of coloured glass, a ruby (alpha 0.5), an emerald (0.75) and a sapphire
(0.375), overlap over a checkered backdrop. The upper half draws them as [Lesson 44](lesson:44) does: blended, each
over what is there, so sorted far to near. The lower half draws them opaque, each keeping n of a pixel's four samples
through `gl_SampleMask`, n from its alpha, with a 2 x 2 dither for the alphas between quarters: the sapphire's 1.5
samples are 1 in half the pixels and 2 in the other half, a fine checker at full size. Each pane's mask starts at a
sample of its own, so that panes share as few samples as they can; the depth test then gives each sample to the
nearest pane that keeps it, so the lower half needs no sort. Where one pane lies over the backdrop, the halves agree
within a level (the sapphire over a 2 x 2 block); where panes overlap, four samples are too few to hold what blending
mixes, and the colours differ: (158, 119, 80) above and (184, 124, 96) below where the ruby covers the emerald.

**App B, a meadow path.** Two hedges of grass run beside a path to the horizon, one texture with all its levels
([Lesson 29](lesson:29)). The left hedge is a cut-out: alpha below 0.5 is discarded. Far down the path a pixel reads
a small level, whose alpha is the share of blade, about 0.3, and the cut-out discards it all: the hedge thins out and
vanishes. The right hedge is the same grass with alpha to coverage, which turns that 0.3 into a share of the
samples, about a quarter on the course's GPU (Step 15): it fades into a haze. Both hedges are drawn by one [[pipeline]] whose alpha-to-coverage switch is dynamic
state ([Lesson 100](lesson:100)), set off before the left hedge's draw and on before the right's.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework,
validation layer 1.4.357 and lavapipe (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). The lesson is the one each mistake belongs to: this lesson's
(105), or an older one the apps use. Where a row names a VUID, the framework's own messenger heard it: it returns
`VK_FALSE`, so the layer reports and the call goes on, and stage 4 fails when the run ends, on the count of errors.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 105 | the count of samples written as the mask, not its bits | stage 5, 6 of 12 | six of the lower half: the ruby's, the emerald's, the sapphire's pixel that keeps two, the three overlaps |
| a02 | 105 | the same, in Step 9's state, before the mask is turned | stage 3, 3 of 4 | "The mask is made of bits": no shift is left in the shader |
| a03 | 105 | every pane's mask from sample 0 | stage 5, 10 of 12 | the overlap of all three, and the emerald over the sapphire: the sapphire is hidden |
| a04 | 105 | the samples kept rounded, floor(alpha x 4 + 0.5), with no dither | stage 5, 11 of 12 | the sapphire's pixel that keeps one sample keeps two |
| a05 | 105 | `round()`, no `floor` and no dither | stage 3, 3 of 4 | "The number of samples kept is ... rounded down" |
| a06 | 105 | the stippled [[pipeline]] without the depth test | stage 5, 10 of 12 | the ruby over the emerald, and all three: the pane drawn last takes the shared samples |
| a07 | 105 | the depth test on, depth writes off | stage 5, 10 of 12 | the same two |
| a08 | 105 | a `discard` below alpha 0.5, the mask kept | stage 3, 3 of 4 | "No discard": `OpTerminateInvocation appears 1 time(s)` |
| a09 | 105 | a `demote` below alpha 0.5, the mask kept | stage 3, 3 of 4 | "No demote": `OpDemoteToHelperInvocation appears 1 time(s)` |
| a10 | 105 | the stippled half drawn far to near | passes, 12 of 12 | |
| a11 | 105 | the mask ANDed with `gl_SampleMaskIn[0]` | passes, 12 of 12 | |
| a12 | 44 | the blended half drawn in the list's order, nearest first | stage 5, 10 of 12 | the two upper overlaps: (256, 70) is (86, 176, 89), the emerald over the ruby |
| a13 | 44 | the blended [[pipeline]] `Opaque`, not `AlphaBlend` | stage 5, 8 of 12 | the four of the upper half: the ruby alone is (230, 38, 51), its own colour |
| a14 | 45 | one sample a pixel throughout, drawn into the target, nothing resolved | stage 5, 4 of 12 | the rim, and all seven of the lower half: one sample is kept or not |
| a15 | 45 | the resolve mode `NONE` | stage 5, 0 of 12 | every check: nothing is written into the target |
| a16 | 45 | the stippled [[pipeline]] at one sample, its images at four | stage 4 | `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` and `-07286` |
| b01 | 105 | alpha to coverage off for both hedges | stage 5, 5 of 9 | four of the right hedge: its gap, its tip, its far end's mean, its middle's spread |
| b02 | 105 | alpha to coverage on for both, the left still cut out | passes, 9 of 9 | |
| b03 | 105 | the colour written with alpha 1 | stage 5, 5 of 9 | the same four as b01 |
| b04 | 44 | no `discard` | stage 3, 1 of 2 | "The cut-out discards": `OpTerminateInvocation or OpDemoteToHelperInvocation does not appear` |
| b05 | 44 | the left hedge pushed `cutout` 0 | stage 5, 6 of 9 | the three of the left hedge: its gap, its tip, its far end |
| b06 | 29 | the grass with level 0 only | stage 5, 3 of 9 | six: both tips, both far ends' means, both spreads; the far end of the cut-out is noise, mean 0.8186 |
| b07 | 29 | each level's texel the top left of its four, not their mean | stage 5, 7 of 9 | both far ends' means: the levels keep single texels, a blade or a gap |
| b08 | 29 | `textureLod` at level 0 in place of `texture()` | stage 3, 1 of 2 | "The grass is sampled at the level the GPU chooses" |
| b09 | 29 | the sampler's mipmap mode `Nearest` | stage 5, 7 of 9 | both tips |
| b10 | 29 | the sampler repeating in v as well | passes, 9 of 9 | |
| b11 | 100 | alpha to coverage never set | stage 4 | the tracker's message ends the frame: "dynamic state 1000455007 is dynamic in the bound pipeline and has no value set" |
| b12 | 100 | alpha to coverage set before the left hedge only | stage 5, 5 of 9 | the same four as b01: the value set for the left hedge, off, stays |
| b13 | 100 | the [[pipeline]] without the dynamic state, the command still recorded | stage 4 | `VUID-vkCmdDraw-None-08608` |
| b14 | 100 | the device without `extendedDynamicState3AlphaToCoverageEnable` | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-extendedDynamicState3AlphaToCoverageEnable-07375` and `VUID-vkCmdSetAlphaToCoverageEnableEXT-None-09423` |
| b15 | 45 | one sample a pixel throughout, nothing resolved | stage 5, 6 of 9 | the right hedge's tip and both its spreads: at one sample a fragment keeps all or nothing |
| b16 | 45 | the resolve mode `NONE` | stage 5, 2 of 9 | seven: the sky, both gaps, both tips, both far ends' means |

Four changes pass, and none of them is a mistake here. The stippled half drawn far to near (a10) is the point of
stippling: the depth test, not the order, decides each sample. The mask ANDed with `gl_SampleMaskIn` (a11) changes
nothing, since a mask can only take samples away (Step 1). Alpha to coverage on for the left hedge as well (b02)
fails no check: the left hedge's checks read a gap, a tip and a far end whose alpha is below 0.5, which the
`discard` throws away either way; a pixel of alpha between 0.5 and 1 would keep only some of its samples, and none is
checked. The sampler repeating in v (b10) fails no check either: the clamp keeps the top row
from being filtered with the bottom row's blades, which no check reads, so it is checked only by reading it. And b11's
number, 1000455007, is `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT`: the tracker names a state by its number.

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/105a/Source/` (new) | `main.cpp`, `Stipple.hpp`, `Stipple.cpp`; in `Shaders/`: `fullscreen.vert`, `backdrop.frag`, `pane.vert`, `stipple.frag`, `blend.frag` | 8 to 11 |
| `Apps/105b/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`; in `Shaders/`: `fullscreen.vert`, `backdrop.frag`, `hedge.vert`, `hedge.frag` | 12 to 15 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks; App B's also gives
`PaintGrass`, the grass's level 0, to copy, since every check of a blade depends on it to the pixel and this lesson is
not about painting grass) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived
from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Both apps draw at
four samples a pixel and resolve into the target, and each uses older lessons where it needs them:

- App A uses [Lesson 45](lesson:45) (several samples a pixel: `ChooseSampleCount` for the count both formats allow,
  `MakeResolvingColorAttachment` for the resolve) and [Lesson 44](lesson:44) (see-through [[surfaces]]: blended over
  what is there, sorted far to near).
- App B uses [Lesson 29](lesson:29) (mipmaps: a level made from the one above, the level chosen from the derivatives),
  [Lesson 44](lesson:44) (the cut-out, Step 6) and [Lesson 100](lesson:100) (dynamic state: alpha to coverage set at
  draw time, and `DynamicStateTracker` checking each draw).

`RunApps 105` runs both apps, App A and then App B, each through the five stages; `RunApps 105a` runs only App A. Run
`RunApps.bat 105a` (Linux: `./RunApps.sh 105a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, four samples, and the backdrop {think}

@job
The three C++ files of App A in a first form, and the backdrop's two shaders: `main.cpp`, `Stipple.hpp`,
`Stipple.cpp`, `Shaders/fullscreen.vert` and `Shaders/backdrop.frag`. The class `Apps::Stipple` makes a device that
can draw, asks how many samples the target's format and the depth format can both be drawn with, four wanted, and
makes a colour image and a depth image of four samples a pixel, and the backdrop's [[pipeline]]. Each frame it draws
the backdrop into the four-sample images in one rendering, which resolves the colour into the target when it ends.
Input: the command line, which the framework reads (no option of the app's own). Result: a captured frame of the
checkered backdrop. Failures: a sample count other than four comes back from `Setup` as `NotSupported`; an image or a
[[pipeline]] that cannot be made comes back as its error. The framework logs either and ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can draw.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   logs the first that fails. The first is `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16), given a
   `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can draw.
3. **Four samples, asked first.** A mask has one bit a sample, and Step 9's masks are four bits. `ChooseSampleCount`
   ([Lesson 45](lesson:45#step-13), Step 13) returns the highest count, at most the one wanted, that every format given
   can be drawn with: here the target's format and `D32_SFLOAT`. Anything but four is the end of the app, said plainly.
4. **Two images of four samples.** An `ImageBuilder` with `SetSamples` ([Lesson 26](lesson:26#step-16), Step 16): the
   colour image in the target's format, the depth image in `D32_SFLOAT`. Every attachment of one rendering, and every
   [[pipeline]] that draws in it, has the same sample count.
5. **The backdrop.** One triangle that covers the viewport, made in `fullscreen.vert` from `gl_VertexIndex` with no
   vertex buffer, and a checker of 32-pixel squares from `gl_FragCoord` in `backdrop.frag`. Its [[pipeline]] draws at
   four samples, with no depth test, and names the rendering's colour and depth formats.
6. **One rendering, resolved.** `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) takes the colour image and
   the target to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to `DEPTH_ATTACHMENT_OPTIMAL`.
   `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15) gives the colour attachment: drawn into
   the four-sample image, averaged into the target when the rendering ends, its samples not stored. The depth is
   cleared to 1.0 and not stored. Then the target goes to its `FinalLayout()` and the frame is submitted once.

@plan
1. `main.cpp`: `main` returns what `FRG::Framework::Run` (`Framework/Run.hpp`) gives for `Apps::Stipple`.
2. `Stipple.hpp`: the class `Stipple`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor and the two overrides `Setup` and `ExecuteIteration`. Private: `MakeSamples` and `MakeBackdrop`;
   `samples_`, a `VkSampleCountFlagBits`; `colour_` and `depth_`, each an optional `Image`; `backdrop_`, an optional
   `Pipeline`.
3. `Stipple.cpp`: the depth format as a constant, `VK_FORMAT_D32_SFLOAT`. The constructor passes the name
   `"Stipple"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of three steps: `"device"` (a `DeviceFeatureSet`, its `GraphicsOperations()`, moved into
   `CreateDevice`), `"samples"` (`MakeSamples`) and `"backdrop"` (`MakeBackdrop`).
5. `MakeSamples`: an array of the two formats, `TargetFormat()` and the depth format; `ChooseSampleCount()` of the
   GPU's `PhysicalHandle()`, the array and `VK_SAMPLE_COUNT_4_BIT`, into `samples_`, its error returned as it is; any
   count but four, `NotSupported` with a sentence that says so. Then the two images with `ImageBuilder`: the target's
   width, height and format, `samples_`, `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`; and the same size in the depth format,
   `samples_`, `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`. Each with a debug name.
6. `MakeBackdrop`: a `GraphicsPipelineBuilder` with `Shaders/fullscreen.vert` and `Shaders/backdrop.frag` (each through
   `ShaderPath()`), no culling, the target's format as its colour format, the depth format, `samples_`.
7. `fullscreen.vert`: corner k of three from `gl_VertexIndex`, at (-1, -1), (3, -1) and (-1, 3), depth 1.
   `backdrop.frag`: the pixel's square is its `gl_FragCoord` divided by 32, whole numbers; cream (0.93, 0.89, 0.80)
   where the square's column plus row is even, slate (0.18, 0.20, 0.25) where it is odd; alpha 1.
8. `ExecuteIteration`: begin the frame's command buffer for one submission. Three transitions from
   `VK_IMAGE_LAYOUT_UNDEFINED`: the colour image and the target to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, the depth
   image, depth aspect, to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`.
9. The colour attachment: `MakeResolvingColorAttachment()` of the colour image's view, the target's view and a clear
   colour of zeros. The depth attachment by hand: the depth view, its layout, `VK_ATTACHMENT_LOAD_OP_CLEAR` to 1.0,
   `VK_ATTACHMENT_STORE_OP_DONT_CARE`. `vkCmdBeginRendering()` over the target's area with both.
10. The whole target's viewport and scissor (`SetViewportAndScissor()`), bind the backdrop, draw 3 vertices; end the
    rendering; the target to its `FinalLayout()`; end the buffer; return what `Submit` returns.

@rules
the class `Apps::Stipple`, derived from `FRG::Framework::App`, in `Source/Stipple.hpp` and `Source/Stipple.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the sample count from `ChooseSampleCount` of the target's format and `VK_FORMAT_D32_SFLOAT`, 4 wanted, and any other count `NotSupported` | a mask has one bit a sample, and every check of the lower half counts samples of four. `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) returns the highest count every format given can have, at most the one wanted; an image whose sample count its format cannot have breaks the specification's `VUID-VkImageCreateInfo-samples-02258`. The course's GPU draws both formats at four, so the question is checked only by reading it.
the colour image, the depth image and every [[pipeline]] at that one count | the [[pipeline]]'s count must be its attachments': measured, the stippled [[pipeline]] at one sample stops stage 4 on `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` and `-07286` (run a16, Step 6).
the colour drawn into the four-sample image and resolved into the target with `MakeResolvingColorAttachment` | the target has one sample a pixel, and the picture is what the resolve writes. Measured: with resolve mode `NONE` nothing is written into the target (run a15, Step 6); drawn straight into the target at one sample, 8 checks fail (run a14).
the backdrop: squares 32 pixels a side, cream where column plus row is even, slate where odd | "The backdrop is drawn and resolved into the target" reads (40, 40), in square (1, 1): cream.
the target left in `FinalLayout()`, one `Submit` a frame | the framework captures the target from that layout after the frame, and a frame submits once (`Framework/App.hpp`): a second `Submit` is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits once"; none is reported by `ExecuteIteration`'s caller.

@checks No check is read yet: stage 3 looks for `Shaders/stipple.frag`, which Step 9 writes.

@hint
Lesson 97's App A starts the same way (its Step 9). `ChooseSampleCount` takes a `std::span` of formats, which a
`std::array` of two converts to. `Common::Colour` is not needed: the checker's colours are the shader's constants. The
trap: `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Stipple>(argc, argv)

Setup: return RunSteps("Setup", {
    "device":   features.GraphicsOperations(); CreateDevice(move(features)),
    "samples":  MakeSamples(), "backdrop": MakeBackdrop() })

MakeSamples:
    formats = array {TargetFormat(), D32}
    samples_ = ChooseSampleCount(physical, formats, 4)
    if samples_ != 4: fail NotSupported
    colour_ = ImageBuilder: target's size and format, samples_, COLOR
    depth_  = ImageBuilder: target's size, D32, samples_, DEPTH_STENCIL

MakeBackdrop:
    backdrop_ = GraphicsPipelineBuilder: fullscreen.vert, backdrop.frag,
        cull none, colour format TargetFormat(), depth format D32,
        sample count samples_

ExecuteIteration(frame):
    begin cb; colour_, target: UNDEFINED -> COLOR_ATTACHMENT
    depth_, depth aspect: UNDEFINED -> DEPTH_ATTACHMENT
    colour = MakeResolvingColorAttachment(colour_ view, target view, 0)
    depth  = depth_ view, CLEAR to 1.0, DONT_CARE
    begin rendering over the target's area, colour and depth
    SetViewportAndScissor; bind backdrop_; draw 3
    end rendering; target -> FinalLayout(); end cb; Submit

fullscreen.vert: corner = ((i & 1) * 4 - 1, (i >> 1) * 4 - 1)
backdrop.frag: square = ivec2(gl_FragCoord.xy) / 32
    cream if (square.x + square.y) is even, else slate

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/stipple.frag`, which Step 9 writes, so the app does not run yet.

## Step 9 · The stippled panes: how many samples each keeps {think}

@job
The lower half of the picture: the three panes stippled. `Shaders/pane.vert` makes a pane's disc; `Shaders/stipple.frag`
keeps some of each pixel's four samples for it. In `Stipple.cpp`: the pane table (the README's), the push block a
pane's draw is given, the stippled [[pipeline]], and `DrawPanes`, which draws the three panes, in the list's order,
into one half of the target. Input: the table. Result: the lower half, where each pane alone is right and the overlaps
are not yet (Step 10). Failures: the [[pipeline]]'s, from `Setup`, as before.

@idea
1. **A mask is a set of samples.** Bit i of `gl_SampleMask[0]` keeps sample i (Step 1, and its figure): k samples
   kept is the number whose lowest k bits are set, `(1 << k) - 1`. Written as k itself, the count, it is the wrong set:
   2 is 0010, one sample.
2. **How many: the alpha times four.** Four samples give five levels, 0 to 4 kept. Alpha 0.5 keeps 2, 0.75 keeps 3.
   The sapphire's 0.375 is 1.5 samples, between two levels.
3. **A dither, for the levels between.** The pixel's place in its 2 x 2 block adds a threshold before rounding down:
   0.125, 0.625, 0.875 or 0.375, in Bayer's order. floor(1.5 + threshold) is 1, 2, 2 and 1 across the block: 6
   samples of 16, 0.375 exactly over the four pixels. An alpha that is a whole number of quarters keeps the same count
   everywhere, since the threshold is below 1.
4. **Opaque, and ordered by depth.** The pane writes its colour with alpha 1 and no `discard`: the samples it gives up
   keep whatever is there, the backdrop. Its depth is written only in the samples it keeps, so with the depth test
   `LESS` the nearer pane wins sample by sample, whichever is drawn first (Step 4's run 8 drew Part 1's frame the
   other way round: 0 pixels differ).
5. **A disc from nothing.** 64 triangles round the centre, 192 vertices, made in `pane.vert` from `gl_VertexIndex`. One
   push block, 40 bytes, read by both stages: the centre and radius in the half's clip space, the colour and alpha, the
   depth, and the first sample (Step 10's).
6. **One half.** The viewport and the scissor are the lower half of the target: the panes' clip space is the half's.

@plan
1. `Stipple.hpp`: a public struct `Pane`: `glm::vec2` `centre` and `radius`, `glm::vec4`
   `colour`, `float` `depth`, `uint32_t` `first`. Private: `MakeStippled`, `DrawPanes` (a command buffer, a
   [[pipeline]], the first row of the half), and `stippled_`, an optional `Pipeline`.
2. `Stipple.cpp`, in the unnamed namespace: a check at compile time that a `Pane` is 40 bytes; a small struct for one
   row of the README's table (x, y, radius, colour, alpha, depth, first) and an array of the three rows in the
   README's order; `ToPush`, which turns a row into a `Pane`: the centre's x over 256 less 1, its y over 128 less 1,
   the radius over 256 and over 128.
3. `Setup`: one step more, named stippled panes, that calls `MakeStippled`.
4. `MakeStippled`: as the backdrop's builder, with `Shaders/pane.vert` and `Shaders/stipple.frag`, the depth test
   `VK_COMPARE_OP_LESS` with depth writes on, and one push-constant range the size of a `Pane` for the vertex and the
   fragment stages.
5. `DrawPanes`: a viewport and a scissor from the half's first row, the target's width, half its height; bind the
   [[pipeline]]; for each row of the table, push its `Pane` and draw 192 vertices.
6. `ExecuteIteration`: after the backdrop, `DrawPanes` with the stippled [[pipeline]] and the row half the target's
   height down.
7. `pane.vert`: the push block as the struct; triangle `gl_VertexIndex` divided by 3, corner the remainder; corner 0 is
   the centre; corners 1 and 2 are on the rim, at the angle 2 pi times (triangle + corner - 1) over 64, the centre
   plus the radius times its cosine and sine. The clip position: that, the depth, 1.
8. `stipple.frag`: the same push block; an array of the four thresholds; the pixel's place, `gl_FragCoord`'s x and y
   as whole numbers, each ANDed with 1; `kept` is `floor()` of the alpha times 4 plus the threshold at x + 2y, as an
   `int`; the bits are 1 shifted left by `kept`, less 1; write them to element 0 of `gl_SampleMask`, and the colour with alpha 1.

@rules
`kept = floor(alpha × 4 + threshold)`, the threshold 0.125, 0.625, 0.875, 0.375 for the pixel's place (0, 0), (1, 0), (0, 1), (1, 1) in its 2 x 2 block | the checks of the sapphire read a pixel of each kind: (230, 486) keeps 1, (231, 486) keeps 2. Measured: rounded without the threshold, floor(alpha × 4 + 0.5), the first fails (run a04); with `round()` and no `floor`, stage 3 fails (run a05).
the mask the lowest `kept` bits, `(1 << kept) - 1` | a mask is a set of samples (Step 1). Measured: the count written as the mask fails 6 checks of the lower half (run a01); in this step's state, with no shift left in the shader, stage 3 fails (run a02).
the colour written with alpha 1, no `discard` and no `demote` | the mask is the pane's only way of being see-through; a `discard` takes every sample at once (Step 4). Measured: either one stops stage 3 (runs a08 and a09). With glslang 15.4 and later a `discard` compiles to `OpDemoteToHelperInvocation` for Vulkan 1.3, so a08 fails "No demote" instead of "No discard" (measured with 15.4.0, stage 3 alone: `renders/a08-glslang.out`).
the depth test `LESS` with depth writes on, each pane at its own depth | where two panes keep the same sample, the nearer must win, whichever came first: the checks of the overlaps. Measured: without the test, or without the writes, two of them fail (runs a06 and a07).
the push block 40 bytes, the same in the struct and in both shaders | the struct's size is checked at compile time; a block that disagrees with it puts every pane elsewhere. No run here changed it: checked only by reading it.
the disc: 64 triangles, corner 0 at the centre, the rim at the README's angles | every check of a pane reads a pixel well inside or outside a disc, except the rim's (Step 11). No run here changed the disc: checked only by reading it.

@checks Stage 3's four checks, and six of the picture's: the backdrop, the ruby's, the emerald's and the sapphire's two pixels below, and the ruby over the emerald, whose samples come out the same unturned (Step 10).

@hint
GLSL has `floor` for floats and `<<` for `int`s; `gl_SampleMask` is an array of `int`. A constant array is
`const float name[4] = float[4](...)`. In C++, `AddPushConstantRange` takes the two stage bits ORed. `glm::vec2` and
`glm::vec4` come from `glm/glm.hpp`. The trap:
`gl_FragCoord.xy` is the pixel's centre, (x + 0.5, y + 0.5): make it whole with `ivec2(...)` before taking it mod 2.

@pseudo
Pane: vec2 centre, vec2 radius, vec4 colour, float depth, uint first
kPanes: ruby, emerald, sapphire, as the README's table
ToPush(p): centre (p.x / 256 - 1, p.y / 128 - 1),
           radius (p.r / 256, p.r / 128), colour (p.rgb, p.alpha),
           depth, first

MakeStippled: as MakeBackdrop with pane.vert, stipple.frag,
    depth test LESS, depth writes on,
    push range sizeof(Pane), vertex | fragment

DrawPanes(cb, pipeline, top):
    viewport and scissor: (0, top), target width x height / 2
    bind pipeline
    for each p in kPanes: push ToPush(p); draw 192

ExecuteIteration: ... after the backdrop:
    DrawPanes(cb, stippled_, height / 2)

pane.vert: t = i / 3, c = i % 3; p = centre
    if c != 0: a = 2 pi (t + c - 1) / 64; p += radius * (cos a, sin a)
    gl_Position = (p, depth, 1)
stipple.frag: b = ivec2(gl_FragCoord.xy) & 1
    kept = int(floor(alpha * 4 + threshold[b.x + 2 * b.y]))
    gl_SampleMask[0] = (1 << kept) - 1; colour (rgb, 1)

@mine

@seen The lower half has its three panes, each one right where it is alone. Where it lies under the emerald the sapphire is gone, and where all three overlap it is missing: those two checks fail, and the four of the upper half, which is still the backdrop alone.

## Step 10 · Each pane its own samples {think}

@job
`stipple.frag` again, and nothing else: each pane's mask turned round inside its four bits so that it starts at the
pane's first sample (ruby 2, emerald 1, sapphire 0). Result: every check of the lower half passes.

@idea
1. **Where the samples overlap.** After Step 9 every mask starts at sample 0. The emerald keeps 0, 1 and 2; the
   sapphire, farther, keeps 0, or 0 and 1, by its dither: samples the emerald keeps too, and wins, being nearer. Where
   the two overlap the sapphire is gone, though blended glass would let some of it through.
2. **Turned, they share less.** Started at sample 1, the emerald keeps 1, 2 and 3; the sapphire, at 0, keeps sample 0
   for itself. The ruby, at 2, keeps 2 and 3. Where all three overlap, each sample is the nearest pane's that keeps it:
   0 the sapphire's, 1 the emerald's, 2 and 3 the ruby's. Every pane shows, as it does through blended glass.
3. **A turn of four bits.** Shift left by `first`; the bits that fall off the top come back at the bottom, shifted
   right by 4 - `first`; OR the two; keep the lowest four bits.
4. **The order still does not matter.** The depth test decides every sample, so the half can be drawn nearest first,
   as here, or in any order (run a10 draws it far to near: every check passes).

@figure stipple

@plan
1. In `stipple.frag`: `first` is the pushed first sample, as an `int`.
2. The mask: the bits shifted left by `first`, ORed with the bits shifted right by 4 less `first`, ANDed with 15.
   Write that to element 0 of `gl_SampleMask` in place of the bits alone.

@rules
the mask turned to start at the pane's first sample, the README's 2, 1 and 0 | the three checks of the overlaps read pixels where two or three panes share samples. Measured: every pane from sample 0, 2 of them fail (run a03).
the mask not ANDed with `gl_SampleMaskIn[0]` | needless: a mask can only take samples away (Step 1). Measured: ANDed, every check still passes (run a11).

@checks The two checks of the sapphire under the others: all seven of the lower half pass.

@hint
`>>` and `|` work on `int`s as in C++. A turn by 0 shifts right by 4, which leaves nothing of four bits: that is what
the turn should give.

@pseudo
stipple.frag, after bits:
    first = int(first)
    gl_SampleMask[0] = ((bits << first) | (bits >> (4 - first))) & 15

@mine

@seen The lower half is finished: where all three overlap, each shows. The upper half is the backdrop alone, and its four checks fail.

## Step 11 · The blended half, sorted far to near {think}

@job
The upper half: the same three panes blended, as Lesson 44 draws see-through [[surfaces]]. `Shaders/blend.frag`
writes a pane's colour with its alpha; a blended [[pipeline]] mixes it over what is there; `DrawPanes` learns to draw
a copy of the table sorted far to near. Result: the finished picture, and every check.

@idea
1. **Over does not commute.** A blended pane is mixed over what the pixel holds, so the picture depends on what was
   drawn before ([Lesson 44](lesson:44#step-3), Step 3): far to near is the answer.
2. **Sort, then draw.** The table is nearest first; a copy sorted by depth, the largest first, is far to near.
3. **The blend state.** `BlendMode::AlphaBlend` ([Lesson 21](lesson:21#step-15), Step 15; [Lesson 44](lesson:44#step-5),
   Step 5): source alpha over one minus source alpha. No depth test is needed here: nothing opaque is in front of the
   panes, and the order is the sort's.
4. **Four samples here too.** The blended [[pipeline]] draws in the same rendering at four samples, so the rims are
   smoothed by the resolve: a rim pixel is part pane, part backdrop.
5. **Two halves, one look.** Above, sorted blending; below, unsorted samples. Where the alphas are whole quarters the
   halves nearly agree; where three panes overlap, four samples are too few to hold three alphas, and they differ.

@plan
1. `Stipple.hpp`: `MakeBlended`, `blended_`, an optional `Pipeline`, and a fourth parameter for `DrawPanes`, `farFirst`.
2. `Setup`: a step named blended panes, which calls `MakeBlended`, before the stippled one.
3. `MakeBlended`: as the backdrop's builder, with `Shaders/pane.vert` and `Shaders/blend.frag`, one colour attachment in
   the target's format with `BlendMode::AlphaBlend` (in place of the colour format alone), no depth test, and the push
   range as the stippled one's.
4. `DrawPanes`: copy the table; if `farFirst`, sort the copy with `std::sort()`, the larger depth first; draw the copy.
5. `ExecuteIteration`: after the backdrop, `DrawPanes` with the blended [[pipeline]], row 0, far first; then the
   stippled one as before, not far first.
6. `blend.frag`: the push block; write the pane's colour, its alpha included.

@rules
the blended [[pipeline]]'s attachment `BlendMode::AlphaBlend`, and `blend.frag` writing the pane's alpha | "Above, the ruby alone is blended at alpha 0.5" reads (150, 70): half ruby, half cream. Measured: `Opaque`, 4 checks fail (run a13).
the blended half drawn far to near | the two checks of the upper overlaps. Measured: in the list's order, both fail, (256, 70) the emerald over the ruby (run a12).
the blended [[pipeline]] at four samples, in the resolving rendering | "The ruby's rim is smoothed" reads (153, 161), two samples in, two out. Measured: at one sample throughout, the whole pixel is the blended ruby, (138, 44, 58) (run a14).

@checks The four of the upper half: the rim, the ruby alone, and the two overlaps; with them all twelve.

@hint
`std::sort` with a lambda that compares two rows' depths, `a.depth > b.depth`, sorts the farthest first.
`AddColorAttachment(format, blend)` sets the format and the blend together.

@pseudo
MakeBlended: GraphicsPipelineBuilder: pane.vert, blend.frag, cull none,
    AddColorAttachment(TargetFormat(), AlphaBlend), depth format D32,
    sample count samples_, push range sizeof(Pane), vertex | fragment

DrawPanes(cb, pipeline, top, farFirst):
    panes = copy of kPanes
    if farFirst: sort panes by depth, largest first
    ... as before, over panes

ExecuteIteration: DrawPanes(cb, blended_, 0, true)
                  DrawPanes(cb, stippled_, height / 2, false)
blend.frag: out = colour

@mine

@seen

## Step 12 · App B: the app, four samples, and the sky {think}

@job
The three C++ files of App B in a first form, and the backdrop's two shaders: `main.cpp`, `Meadow.hpp`, `Meadow.cpp`,
`Shaders/fullscreen.vert` and `Shaders/backdrop.frag`. The class `Apps::Meadow` starts as App A did: a device that can
draw, four samples asked for the target's format and `D32_SFLOAT`, a four-sample colour image and depth image, and a
rendering that resolves into the target. What it draws for now is the sky above the horizon and the field below it.
Input: the command line. Result: a captured frame of sky and field. Failures: as App A's, `NotSupported` for a count
other than four, any image's or [[pipeline]]'s error as it is.

@idea
1. **The same start as App A.** `RunSteps`, `CreateDevice` with `GraphicsOperations` (Step 15 asks for more),
   `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13), two images with `SetSamples`, one rendering with
   `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15): Step 8, written again for this app.
2. **Why four samples here.** Alpha to coverage (Step 15) turns alpha into a number of samples; at one sample a pixel
   there is only all or nothing.
3. **The horizon in the middle.** The camera will look straight along the ground (Step 13), so the horizon is the
   target's middle row. `fullscreen.vert` hands `backdrop.frag` the corner's clip y, -1 at the top, 0 at the middle, 1
   at the bottom, interpolated: a value below 0 (above the middle row) is sky, lighter towards the horizon; 0 or more, field, darker
   towards the camera.

@plan
1. `main.cpp`: as App A's, for `Apps::Meadow`.
2. `Meadow.hpp`: the class `Meadow`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a constructor,
   `Setup` and `ExecuteIteration`. Private: `MakeSamples`, `MakeBackdrop`; `samples_`, `colour_`, `depth_` and
   `backdrop_`, as App A's.
3. `Meadow.cpp`: the depth format as a constant. The constructor passes `"Meadow"` and a brief. `Setup`: the steps
   `"device"`, `"samples"` and `"backdrop"`.
4. `MakeSamples` and `MakeBackdrop`: as App A's, the backdrop's shaders `Shaders/fullscreen.vert` and
   `Shaders/backdrop.frag`.
5. `fullscreen.vert`: as App A's, and an output at location 0, a `float`, the corner's y.
6. `backdrop.frag`: that height in at location 0. Below 0, `mix()` of the horizon's sky (0.85, 0.90, 0.95) and the top's
   (0.38, 0.62, 0.92) by minus the height; otherwise `mix()` of the far field (0.55, 0.47, 0.33) and the near field
   (0.33, 0.26, 0.17) by the height. Alpha 1.
7. `ExecuteIteration`: as App A's in Step 8, the backdrop drawn in the resolving rendering.

@rules
the class `Apps::Meadow` in `Source/Meadow.hpp` and `Source/Meadow.cpp`; `main.cpp` only runs it | stage 2 builds every `.cpp` of `Source/`; the README asks for these names.
four samples from `ChooseSampleCount`, any other count `NotSupported`, every image and [[pipeline]] at that count | alpha to coverage has only all or nothing at one sample. Measured: at one sample throughout, 3 checks of the right hedge fail (run b15, Step 6).
the colour resolved into the target with `MakeResolvingColorAttachment` | the picture is what the resolve writes. Measured: with resolve mode `NONE`, the target is never written (run b16).
the sky: `mix` of (0.85, 0.90, 0.95) and (0.38, 0.62, 0.92) by minus the clip y | "The sky is drawn and resolved into the target" reads (10, 10): (102, 161, 235). Every check of a gap or a far hedge reads this sky behind it.

@checks No check is read yet: stage 3 looks for `Shaders/hedge.frag`, which Step 13 writes.

@hint
Copy App A's `MakeSamples`, `MakeBackdrop` and frame: only the names and the shader change. A vertex shader's output
is interpolated across the triangle, so the corners' y gives every pixel its own.

@pseudo
Setup: RunSteps("Setup", { "device", "samples", "backdrop" }), as App A

fullscreen.vert: corner as App A's; out height = corner.y
backdrop.frag: in height
    h < 0: mix(horizon sky, top sky, -h)
    else:  mix(far field, near field, h)

ExecuteIteration: as App A's Step 8

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/hedge.frag`, which Step 13 writes, so the app does not run yet.

## Step 13 · The grass, and two cut-out hedges {think}

@job
The hedges, both drawn as cut-outs. In `Meadow.cpp`: the README's `PaintGrass`, copied; the grass texture, level 0
only for now, uploaded through a staging buffer; its sampler and its descriptor set; the two hedges' corners and the
camera; the hedges' [[pipeline]]; and `DrawHedge`, which draws one hedge's six corners. `Shaders/hedge.vert` places
a corner; `Shaders/hedge.frag` samples the grass and discards where its alpha is below 0.5. Inputs: `--seed` (105),
the README's numbers. Result: two hedges of grass beside the path. Failures: every make's error, as it is.

@idea
1. **A texture from the CPU.** `PaintGrass` gives 128 x 128 texels, four bytes each. A `HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19) with transfer-source usage holds them; `ImmediateSubmit`
   ([Lesson 15](lesson:15#step-16), Step 16) records, submits and waits for three commands: the image to
   `TRANSFER_DST_OPTIMAL`, the copy, the image to `SHADER_READ_ONLY_OPTIMAL`. `MakeBufferImageCopy`
   ([Lesson 48](lesson:48#step-11), Step 11) returns a level's region, a `VkBufferImageCopy`. This step has one level; Step 14 adds the rest, so the loop is written for several already.
2. **A sampler, and a set.** A `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24; `Resources/Sampler.hpp`)
   builds a `Result<Sampler>`, and a `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-17), Step 17, for its
   two sizes; Step 18 for `Build`; `Descriptors/DescriptorSetLayout.hpp`) a `Result<DescriptorAllocator>`, which
   allocates the set. The sampler is linear within a level and between levels; repeating along the path, clamped at the top
   and the bottom of the hedge, so that the top row is not filtered with the bottom row's blades. The set holds the
   texture with its sampler at binding 0 ([Lesson 30](lesson:30#step-11), Step 11, for the set [[layout]];
   [Lesson 31](lesson:31#step-11), Step 11, for the write).
3. **Two rectangles along the path.** Each hedge is two triangles, from z = -0.5 to z = -60, 1 tall, at x = -0.8 and
   0.8. u runs along the path, one tile a unit, so a tile is as long as the hedge is tall; v is 0 at the top.
4. **The camera.** `Common::Perspective` times `Common::LookAt` (`Common/Maths.hpp`): 50 degrees (`Perspective` takes
   radians: `glm::radians()`), from 0.35 above the path, looking straight down it. Pushed to the vertex stage as one
   `mat4`.
5. **The cut-out.** Where the texel's alpha is below 0.5, `discard`; elsewhere the fragment is opaque
   ([Lesson 44](lesson:44#step-6), Step 6). With the depth test on, the hedges can be drawn in any order.

@plan
1. `Meadow.hpp`: a public struct `Corner`: a `glm::vec3` `position` and a `glm::vec2` `uv`. Private: `MakeGrass`, `MakeHedges`, `DrawHedge` (a
   command buffer and the first corner); the option `seed_`, 105; the texture, its sampler, the allocator, the set
   [[layout]] and the set; the corners' buffer; `viewProjection_`; `hedges_`, an optional `Pipeline`.
2. `Meadow.cpp`, in the unnamed namespace: the README's block (it defines the size, 128); the format
   `VK_FORMAT_R8G8B8A8_UNORM` and a number of levels, 1 for now; a check at compile time that a `Corner` is 20 bytes. The constructor declares
   `"seed"` with `AddOption()`. `Setup`: the steps `"grass"` and `"hedges"` after the backdrop.
3. `MakeGrass`: an `ImageBuilder` of 128 by 128, the format, the number of levels, sampled and transfer-destination
   usage. A vector of texels and a vector of regions; level 0 from `PaintGrass()`; for each level, its region from
   `MakeBufferImageCopy()` at the texels' current size in bytes, then its texels appended, and a log line of its size
   and mean alpha. Build the image; a `HostBuffer()` of the texels with transfer-source usage; one `ImmediateSubmit()`
   with the two transitions round `vkCmdCopyBufferToImage()` of every region.
4. Still in `MakeGrass`: a `SamplerBuilder` with `Filter::Linear`, `MipmapMode::Linear`, and the address modes repeat,
   clamp to edge, clamp to edge. An allocator of one set and one combined image sampler; a set layout with that
   binding at 0 for the fragment stage; allocate the set; write the image's view, the sampler and
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` at binding 0.
5. `MakeHedges`: for x of -0.8 and then 0.8, six corners as the README orders them; the camera's matrix; a
   `HostBuffer()` of the corners with vertex-buffer usage. Then the [[pipeline]]: `Shaders/hedge.vert` and
   `Shaders/hedge.frag`, one binding of 20 bytes, the position at location 0 and the uv at location 1 (`offsetof()`),
   no culling, the target's format, the depth test `VK_COMPARE_OP_LESS` with writes, the depth format, `samples_`, the
   set layout, and a push range of one `glm::mat4` for the vertex stage.
6. `DrawHedge`: bind the [[pipeline]]; the whole target's viewport and scissor; bind the set; push the matrix; bind
   the vertex buffer; draw 6 vertices from the first corner.
7. `ExecuteIteration`: after the backdrop, `DrawHedge` from corner 0, then from corner 6.
8. `hedge.vert`: the two inputs, the push block, the uv out at location 0, the clip position the matrix times the
   position with w 1. `hedge.frag`: the sampler at set 0, binding 0; the texel is `texture()` of it at the uv; below
   0.5 alpha, `discard`; otherwise write the texel.

@rules
the grass exactly as the README's `PaintGrass` paints it, seed 105 | every check of a gap or a tip reads a pixel of these blades.
the texture `VK_FORMAT_R8G8B8A8_UNORM`, the texels' bytes r, g, b, a | `PaintGrass` packs r in the lowest byte, which is the first in memory on this little-endian machine: the format's order. No run here changed it: checked only by reading it.
the sampler repeating along the path, clamped at the top and bottom | the tile repeats along the hedge; above the top row there is nothing. Measured: repeating in v too changed no check (run b10), so the clamp is checked only by reading it.
the texel sampled with `texture()` | the level is the GPU's choice from the derivatives (Step 14). Measured: `textureLod` at level 0 stops stage 3 (run b08).
`discard` where the alpha is below 0.5 | the cut-out ([Lesson 44](lesson:44#step-6), Step 6): the gaps between blades are not drawn. Stage 3 requires what `discard` compiles to: `OpTerminateInvocation` with glslang up to 15.3 (this machine has 15.1.0), `OpDemoteToHelperInvocation` with 15.4 and later, when the target is Vulkan 1.3 (SPIR-V 1.6) ([glslang issue 4081](https://github.com/KhronosGroup/glslang/issues/4081); 16.4.0 measured in [Lesson 10](lesson:10#step-30), Step 30). The spec accepts either; measured: without the `discard`, stage 3 stops (run b04).
the hedges at x = -0.8 and 0.8, z from -0.5 to -60, 1 tall; the camera at 0.35, 50 degrees | the scene the checks read: each check of the right hedge has its mirror on the left. No run here changed it: checked only by reading it.
the depth test `LESS` with depth writes | the README's: an opaque cut-out is drawn with them ([Lesson 44](lesson:44#step-6), Step 6). Here the two hedges never overlap on the screen and the sky writes no depth, so no run could show it: checked only by reading it.

@checks Stage 3's two checks, and three of the picture's: the sky, and both hedges' gaps, which the cut-out discards.

@hint
`HostBuffer` takes a span: `std::span<const uint32_t>(texels)`. `MakeBufferImageCopy(builder.Desc(), level, 0, 1,
offset)` needs the builder's description before `Build`. `ImmediateSubmit` takes the device, `SetupPool()` and a
lambda that records. The headers of what is new in this app: `HostBuffer` is in `Resources/Buffer.hpp`,
`ImmediateSubmit` in `Commands/Command.hpp`, the image's view in `Resources/ImageView.hpp`, and the README's block
needs `Common/CpuRandom.hpp`.

@pseudo
MakeGrass:
    builder: 128 x 128, RGBA8, kGrassLevels levels, SAMPLED | TRANSFER_DST
    level = PaintGrass(seed_)
    for k, size = 128 halved each time, while k < kGrassLevels:
        regions += MakeBufferImageCopy(desc, k, 0, 1, bytes so far)
        texels += level; log size and mean alpha
    image = builder.Build; staging = HostBuffer(texels, TRANSFER_SRC)
    ImmediateSubmit: image UNDEFINED -> TRANSFER_DST; copy all regions;
                     image TRANSFER_DST -> SHADER_READ_ONLY
    sampler: linear, mipmaps linear, repeat / clamp / clamp
    sets: 1 set, 1 combined image sampler; layout: binding 0, fragment
    allocate set_; write binding 0: image view, sampler, SHADER_READ_ONLY

MakeHedges:
    for x in (-0.8, 0.8): corners += near-low, far-low, far-high,
                                     near-low, far-high, near-high
    viewProjection_ = Perspective(radians(50), 1, 0.1, 100)
                      * LookAt((0, 0.35, 0), (0, 0.35, -1))
    corners_ = HostBuffer(corners, VERTEX_BUFFER)
    hedges_ = builder: hedge.vert, hedge.frag, binding 20 bytes,
        locations 0 and 1, cull none, depth LESS + writes, samples_,
        set layout, push mat4 for the vertex stage

DrawHedge(cb, first): bind; viewport, scissor; set; push; vertices;
    draw 6 from first
hedge.frag: texel = texture(grass, uv); if texel.a < 0.5: discard
            out = texel

@mine

@seen Two hedges of grass, both cut out, both read at level 0 only: far down the path a pixel reads single texels, a blade or a gap, and the far ends are noise. Six checks fail.

## Step 14 · The levels {think}

@job
In `Meadow.cpp`: all 8 levels of the grass, each made from the one above by `NextLevel`, the mean of four texels,
channel by channel. Nothing else changes: the loop of Step 13 already uploads as many levels as there are, and the
sampler already blends between them. Result: far down the path both hedges thin out and vanish.

@idea
1. **Many texels to a pixel.** Down the path a hedge is seen edge on: one pixel spans more and more of the texture,
   along the path most of all. The sampler picks the level from the coordinate's derivatives, λ, the log2 of the
   texels a pixel spans ([Lesson 29](lesson:29#step-2), Step 2), and reads the level where a texel is about a pixel.
2. **A level is a mean.** Level k + 1's texel is the mean of four of level k's: its alpha is the share of blade among
   them. In the small levels every texel is about the whole tile's share, about 0.3: the app logs each level's mean
   alpha, 0.304 at level 0 and 0.306 at level 7 (`renders/levels.out`).
3. **The cut-out's problem.** 0.3 is below 0.5: in those levels every texel is discarded, and the hedge's far end
   vanishes. Without levels the far end read single texels of level 0, a blade or a gap, and came out as noise. With
   levels it is smooth, and gone. That is the problem alpha to coverage solves (Step 15).

@plan
1. The number of levels: 8 (128, 64, ... 1).
2. `NextLevel`, given a level and its size: a vector of half the size squared; for each of its texels, the four texels
   of the level above at twice its x and y and one more; for each of the four bytes, their sum plus 2, over 4, put
   back at its place.
3. In `MakeGrass`'s loop, after a level is appended and logged: if its size is above 1, it becomes `NextLevel()`
   of itself (the loop's next round halves the size).

@rules
all 8 levels, down to 1 x 1 | a pixel far down the path spans many texels; a level whose texels are as big as that is what the sampler needs. Measured: level 0 alone, 6 checks fail (run b06).
each texel the mean of four, channel by channel, alpha included, rounded | the alpha of a small level is the share of blade: what alpha to coverage keeps a share of samples for. Measured: the top left texel of four instead of their mean, the far ends' two checks of their means fail (run b07).
the sampler's mipmap mode linear | a pixel between two levels blends them. Measured: `Nearest`, the two tips' checks fail (run b09).

@checks Four more: the left hedge's tip, the far end of the cut-out hedge, and the right hedge's two spreads. Those two pass for a reason that is not yet the right one: the right hedge's far end has vanished as well, and sky has no spread.

@hint
Keep each byte apart: `(texel >> shift) & 0xFF` for shift 0, 8, 16 and 24. Adding 2 before dividing by 4 rounds to the
nearest.

@pseudo
NextLevel(level, size): half = size / 2; next = half * half texels
    for y, x below half:
        four = level at (2x, 2y), (2x + 1, 2y), (2x, 2y + 1),
               (2x + 1, 2y + 1)
        for shift in 0, 8, 16, 24:
            sum = the four's bytes at shift; next |= (sum + 2) / 4 << shift
in MakeGrass's loop: if size > 1: level = NextLevel(level, size)

@mine

@seen Both far ends have vanished: the small levels' alpha, about 0.3, is below the cut-out's 0.5. The two checks of the right hedge that need alpha to coverage fail: its tip, and its far end's mean.

## Step 15 · The right hedge: alpha to coverage, set at draw time {think}

@job
The right hedge drawn with alpha to coverage, from the same [[pipeline]] as the left one, which stays a cut-out. The
device asks for `VK_EXT_extended_dynamic_state3` and its feature `extendedDynamicState3AlphaToCoverageEnable`; the
[[pipeline]] lists alpha to coverage as dynamic state; `DrawHedge` sets it before each draw, off for the left hedge
and on for the right, and pushes `cutout` to the fragment shader, which discards only where it is 1 and writes the
texel's alpha. A `DynamicStateTracker` for the command buffer checks each draw. Result: the finished picture, and
every check. Failures: a GPU without the extension or the feature cannot be chosen, and the framework says so; a draw
the tracker finds wanting fails the frame with `InvalidArgument` and the tracker's message.

@idea
1. **Alpha into samples.** With alpha to coverage on, the fragment's first output's alpha chooses how many of the
   pixel's samples it covers ([Lesson 45](lesson:45#step-7), Step 7): "It is intended that the number of 1's in this
   value be proportional to the alpha value". Which ones is the GPU's choice: "No specific algorithm is specified", and
   "The algorithm may be different at different framebuffer coordinates" (the specification, 1.4.357, Multisample
   Coverage). Lesson 45 measured the course's GPU covering one count in half the pixels and the next in the other half.
2. **The far end fades.** The small levels' alpha, about 0.3, keeps a share of the samples: the far hedge is a
   haze of grass and sky, where the cut-out's was nothing. On the course's GPU the share is about a quarter, less
   than the alpha: the far end's box, (280, 240) to (300, 254), has a mean brightness of 0.8908 as sky (Step 14's
   run), 0.3543 as grass with every sample kept (run b01), and 0.760 in the finished picture (App B's `expected.spec`), which is (0.8908 - 0.760) / (0.8908 - 0.3543) = 0.24 of the way from sky to
   grass. A gap, alpha 0, keeps no sample, with no `discard`.
3. **One [[pipeline]], set at draw time.** Alpha to coverage is a field of the multisample state, fixed in a
   [[pipeline]] unless it is dynamic. `VK_EXT_extended_dynamic_state3` makes it dynamic, each of its states with a feature
   of its own (`Pipelines/DynamicState.hpp`; [Lesson 100](lesson:100#step-6), Step 6, set its polygon mode at draw
   time); the [[pipeline]] lists
   `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT` (`AddDynamicState`, [Lesson 21](lesson:21#step-20), Step 20), and
   `vkCmdSetAlphaToCoverageEnableEXT`, from the framework's `Functions()`, gives the value.
4. **Set before each draw.** A value set stays until it is set again ([Lesson 100](lesson:100#step-5), Step 5), so set
   only once it would hold for the right hedge too. `DynamicStateTracker` ([Lesson 100](lesson:100#step-11), Step 11)
   hears of each bind and each value set, and `CheckDraw` lists what a draw still lacks.
5. **The shader asks which hedge.** The left hedge's fragments still `discard` below 0.5; the right hedge's never do. A
   push of one `uint` at offset 64, after the camera's matrix, says which.

@figure coverage

@plan
1. `Meadow.hpp`: `DrawHedge` now takes the command buffer, a
   `DynamicStateTracker` by reference, the first corner and `cutout`, a `bool`, and returns a result.
2. `"device"`: after `GraphicsOperations()`, `RequireExtension()` with `"VK_EXT_extended_dynamic_state3"` and
   `Require()` of the member `extendedDynamicState3AlphaToCoverageEnable` of
   `VkPhysicalDeviceExtendedDynamicState3FeaturesEXT`.
3. The [[pipeline]]: `AddDynamicState()` with `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT`, and a second push range
   for the fragment stage, at the size of a `glm::mat4`, of one `uint32_t`.
4. `DrawHedge`: an array of the [[pipeline]]'s three dynamic states, the viewport's, the scissor's and alpha to
   coverage's. After the bind, tell the tracker with `BindPipeline()`; after each of the viewport and the scissor,
   `Set()` with its state. Then `vkCmdSetAlphaToCoverageEnableEXT()` through `Functions()`, `VK_FALSE` for a cut-out
   and `VK_TRUE` otherwise, and `Set()`. Push `cutout` as 1 or 0 at offset 64 for the fragment stage.
5. Before the draw: for each message of the tracker's `CheckDraw()`, return `InvalidArgument` with it. Return success
   after the draw.
6. `ExecuteIteration`: one tracker; the left hedge with `cutout` true, the right with false, each returning its
   failure.
7. `hedge.frag`: a push block with one `uint` at offset 64; `discard` only where it is not 0 and the alpha is below
   0.5; write the texel, alpha and all.

@rules
alpha to coverage `VK_FALSE` for the left hedge and `VK_TRUE` for the right, set before each draw | the right hedge's checks: its gap at (493, 210), its tip at (458, 125), its far end's mean and its middle's spread. Measured: off for both, 4 checks fail (run b01); set once, before the left hedge, the value stays off for the right, and the same 4 fail (run b12). On for both, every check passes (run b02): the left hedge's `discard` decides first.
the [[pipeline]] lists `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT` | a state set by a command must be dynamic in the bound [[pipeline]]. Measured: without it, stage 4 stops on `VUID-vkCmdDraw-None-08608` (run b13).
the device with `VK_EXT_extended_dynamic_state3` and `extendedDynamicState3AlphaToCoverageEnable` | each state of the extension has its own feature. Measured: without it, stage 4 stops on `VUID-VkGraphicsPipelineCreateInfo-extendedDynamicState3AlphaToCoverageEnable-07375` and `VUID-vkCmdSetAlphaToCoverageEnableEXT-None-09423` (run b14).
the tracker told of the bind and of each value, and `CheckDraw` before each draw | measured: alpha to coverage never set, the tracker's message ends the frame and stage 4 stops on the exit code (run b11).
the texel's alpha written with the colour | alpha to coverage reads the first output's alpha. Measured: alpha 1 written, the right hedge is solid: 4 checks fail (run b03).
`discard` only where the push says cut-out | measured: the left hedge pushed 0, drawn opaque with no `discard`, 3 checks fail (run b05).

@checks The right hedge's tip and its far end's mean: all nine.

@hint
A `Require` takes a member pointer: `&VkPhysicalDeviceExtendedDynamicState3FeaturesEXT::extendedDynamicState3AlphaToCoverageEnable`.
In GLSL, a member at an offset of its own: `layout(offset = 64) uint cutout;` inside the block. The trap: the fragment
range starts at 64, so the push for it is given offset 64 too.

@pseudo
device: features.GraphicsOperations()
            .RequireExtension("VK_EXT_extended_dynamic_state3")
            .Require(&...::extendedDynamicState3AlphaToCoverageEnable)
pipeline: ... AddDynamicState(ALPHA_TO_COVERAGE_ENABLE_EXT),
          push range: fragment, offset 64, 4 bytes

DrawHedge(cb, tracker, first, cutout):
    bind; tracker.BindPipeline({VIEWPORT, SCISSOR, ALPHA_TO_COVERAGE})
    viewport; tracker.Set(VIEWPORT); scissor; tracker.Set(SCISSOR)
    vkCmdSetAlphaToCoverageEnableEXT(cb, not cutout)
    tracker.Set(ALPHA_TO_COVERAGE)
    set; push matrix at 0; push cutout ? 1 : 0 at 64; vertices
    for each problem in tracker.CheckDraw(): fail InvalidArgument
    draw 6 from first

ExecuteIteration: tracker; DrawHedge(cb, tracker, 0, true)
                           DrawHedge(cb, tracker, 6, false)
hedge.frag: if cutout != 0 and texel.a < 0.5: discard; out = texel

@mine

@seen

# Run it

## Step 16 · Run it {quick}

```
REM Linux: ./RunApps.sh 105
RunApps.bat 105
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display.

Two things here are the course's GPU's own, and another GPU may differ. Which samples alpha to coverage keeps is the
GPU's choice (Step 15), so App B's checks of the right hedge read means, spreads and one tip with a wider tolerance,
not a sample pattern. And where the four samples sit inside a pixel is the standard pattern on a GPU whose
`standardSampleLocations` is `VK_TRUE`, as the course's is (`renders/limits.out`); App A's rim check, which counts the samples a 45-degree
rim leaves inside, assumes it.

Then play. App A: give the sapphire an alpha of 0.625 or 0.125 in the table and look at its dither at full size; set
every pane's first sample to 0 and watch the sapphire vanish under the emerald. App B: `--seed 7` grows other grass;
draw the right hedge with `cutout` 1 as well as alpha to coverage and see which one wins.

@box At work
A renderer draws grass and leaves this way where it cannot sort them: alpha to coverage, which the [[pipeline]] can
switch on with `alphaToCoverageEnable`, or which a shader can write by hand with `gl_SampleMask`, as App A does, to
choose its own pattern of samples. Its fade has one level more than there are samples, five at four, which is why such
renderers add a dither from one pixel to the next, as App A's 2 x 2 threshold does, or noise. The far end of App B's
cut-out hedge is a known problem with mipmapped cut-outs; one remedy besides alpha to coverage, not measured here, scales each level's alpha
so that the share of texels above the threshold stays what it was at level 0.
@end

# Where this shows up next

- [Lesson 106](lesson:106) is scene update and dirty tracking.
