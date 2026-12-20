lesson: 105
title: Coverage and sample masks
emoji: 🌿
kind: Shader
time: about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 104, about ten minutes. A colleague's model of overestimating rasterization leaves out the
pixels a needle touches only at its corner. Before you open a hint, say what the specification counts as covered when
overestimating.

@fixit 104a

# Before you start

@outcome
Two apps about the samples of a pixel, on your framework, and `RunApps` checks both. App A: panes of glass that each
keep only some of every pixel's samples, so that no sort is needed. App B: a hedge of grass that fades with alpha to
coverage where a cut-out hedge vanishes. Measured first, in a small frame of plain Vulkan: what a sample mask keeps.

**Time:** about three and a half hours. Ten minutes of warm-up, forty of reading with measurements, then eight steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Samples a pixel keeps {background}

**What it is for.** Leaves, grass and glass are partly see-through. Blended, they must be sorted far to near
([Lesson 44](lesson:44#step-3), Step 3); as a [cut-out](lesson:44#step-6), each pixel is in or out. A third way: a
[[surface]] keeps only part of each pixel.

**Where it sits.** [Lesson 45](lesson:45) drew into images of four samples a pixel. Each pixel keeps four colours and
four depths, at four fixed places inside it, and the *resolve* averages the four colours into the one pixel of the
target. A triangle over two of the four places gives the pixel half its colour, half what was there.

One new word: a pixel's **coverage**, the set of its samples a triangle covers, one bit a sample. Sample i is bit i, and
bits are written highest first: a triangle over samples 0 and 1 has the coverage 0011.

The fragment shader reads that coverage as `gl_SampleMaskIn[0]`. It may also write its own, `gl_SampleMask[0]`, the
**sample mask**. The specification (1.4.357): "If the bit in `SampleMask` which is
associated with that same sample index is set to 0, that coverage mask bit is set to 0." A mask takes samples away,
and never adds one.

**One pixel, by numbers.** A green leaf of alpha 0.75 over a blue plane. The leaf keeps n = round(alpha × 4) = 3 of
the four samples: the mask whose lowest three bits are set, 0111. The plane keeps the other one, and the resolve
averages: three quarters leaf, one quarter plane.

@figure masks

This is *alpha to coverage* by hand; [Lesson 45](lesson:45#step-7), Step 7 met the GPU's own. It needs no sort: each
kept sample is opaque and depth-tested.

## Step 2 · The frame measured {background}

Part 1 measures one small frame: 64 by 64 pixels, four samples a pixel, a depth test `LESS`, resolved by averaging
(`VK_RESOLVE_MODE_AVERAGE_BIT`). Two things are drawn:

- first, a green foliage triangle at depth 0.2. Its alpha is 1 within 12 pixels of the frame's centre, and falls to 0
  at 20 pixels;
- then a blue plane at depth 0.8, two triangles over the whole frame.

The foliage is drawn first, though it is in front: the plane reaches only the samples the foliage gave up, by the
depth test, not the order. Step 4 draws the plane first and gets the same picture.

## Step 3 · Measured: the frame, and the masks gone wrong {background}

Drawn with validation layer 1.4.357 on the course's GPU, lavapipe (`renders/limits.out`), by `renders/measure105.cpp`,
which `renders/make.py` builds and runs on `renders/layers.bin`, the frame's three triangles. For each version of the
foliage's shader:

- six pixels' colours;
- how many pixels differ from the lesson's frame;
- how many are *mixed* (neither leaf nor plane);
- the fragment shader's runs.

@terminal renders/make.out 1-11

@image 105-right.png The frame as the lesson writes it, four times as large: the foliage opaque in the middle, then a band of three quarters, one of half, one of a quarter, then the plane.

Each band is an exact fraction: (28, 18), 45 166 89, is three quarters leaf (51 204 51) and one quarter plane
(26 51 204). "The layer: nothing": no error reported. ANDing the mask with `gl_SampleMaskIn[0]` changed no pixel.

@terminal renders/make.out 12-26

@image 105-count.png,105-noplane.png,105-darkened.png Left: the count written as the mask. Middle: the plane's path writing no mask. Right: the colour darkened, every sample kept.

- **The count written as the mask**, `gl_SampleMask[0] = 4`: 4 is 0100, one sample, so the opaque middle is a quarter
  leaf.
- **The plane's path writing no mask**: the plane is black everywhere. GLSL leaves an unwritten mask undefined, and
  the course's GPU took it as no samples: write the mask on every path.
- **The colour darkened by alpha**, every sample kept: a dark green fade over black, never the plane behind.

## Step 4 · Measured: discard, and the samples shaded {background}

@terminal renders/make.out 27-46

@image 105-discard.png The foliage cut with discard below alpha 0.5: one hard edge, no bands.

`discard` below 0.5 is Lesson 44's cut-out (make.out's item 6). It takes away every sample the shader's run covers:
"samples covered by that shader invocation have their coverage mask bits set to 0" (the specification, 1.4.357, "Shader
Termination and Demotion"). The cut came out hard: only 14 pixels are mixed, all along the triangle's own lower right
edge, where multisampling still smooths. At one sample a pixel (item 7) the lesson's shader gives no fade at all: one
sample, kept or not. Drawn the other way round, the plane first, the picture is the same: 0 pixels differ (item 8).

@details Deeper: how often the fragment shader ran
The counts are from a pipeline statistics query ([Lesson 81](lesson:81)). With the plane first, 5822 runs at four
samples and 5692 at one (items 8 and 9): about one a pixel for each triangle that covers it. Run once a sample, it would
have run 16384 times for the plane alone, which covers all four samples of 4096 pixels. So the course's GPU ran the
fragment shader once a pixel, not once a sample. Drawn as the lesson draws, foliage first, the frame took 5268
(item 1), 554 fewer by arithmetic. That is consistent with the plane's fragments failing the depth test before the
shader ran, where the foliage had already kept all four samples, nearer; no run here shows that cause. These counts are this GPU's:
statistics are counted differently from one device to the next ([Lesson 97](lesson:97#step-2), Step 2, quotes the
specification).
@end

## Step 5 · Two apps: stippled glass, a meadow path {background}

@image 105a-step-11.png,105b-step-15.png Left, App A: above, the three panes blended far to near; below, stippled, each keeping some of every pixel's samples. Right, App B: the left hedge a cut-out, the right one drawn with alpha to coverage.

**App A, stippled glass.** Three panes of glass over a checkered backdrop: a ruby (alpha 0.5), an emerald (0.75) and
a sapphire (0.375). The upper half blends them, sorted far to near. The lower half draws them opaque, each keeping
some of a pixel's four samples through `gl_SampleMask`; the depth test gives each sample to the nearest pane that
keeps it. The sapphire's 1.5 samples become 1 or 2 by a *dither*, a fixed pattern over each 2 x 2 block of pixels.
Where the ruby covers the emerald, the halves differ: (158, 119, 80) above, (184, 124, 96) below. A pane's *rim* is
its edge, where a pixel is part pane, part backdrop.

**App B, a meadow path.** Two hedges of mipmapped grass ([Lesson 29](lesson:29)) beside a path to the horizon. Far
away a pixel reads a small level, alpha about 0.3: the left hedge, a cut-out, vanishes; the right, with alpha to
coverage, fades into a haze. One [[pipeline]] draws both: alpha to coverage is its *dynamic state*
([Lesson 100](lesson:100)), set at draw time.

App B's checks read the picture at a *gap* between blades (alpha 0), at a blade's thin *tip* (alpha below 0.5, not
0), and over boxes:

- at each hedge's *far end*, down the path, the box's mean brightness;
- at the right hedge's far end and middle, its *spread*, how much the brightness varies from pixel to pixel (its
  standard deviation).

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time (a patch in `renders/variants/`) and run as `RunApps` runs it, with the
reference framework and the validation layer 1.4.357 (`renders/appvariants.out`). The framework's messenger logs what
the layer reports and lets the call go on. A mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks lacks an instruction it requires, or holds one it forbids.
- **Stage 4** stops: the layer reported something and the run fails at its end on the count of errors; or the app
  ended its frame with an error of its own.
- **Stage 5** fails some checks of the picture, and names them.

Four changes pass every check (a10, a11, b02, b10); the By hand answers say why. The table has every run.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (105), or an older one the apps use.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 105 | the count of samples written as the mask, not its bits | stage 5, 6 of 12 | six of the lower half: the ruby's, the emerald's, the sapphire's pixel that keeps two, the three overlaps |
| a02 | 105 | the same, in Step 9's state, before the mask is turned | stage 3, 3 of 4 | "The mask is made of bits": no shift is left in the shader |
| a03 | 105 | every pane's mask from sample 0 | stage 5, 10 of 12 | the overlap of all three, and the emerald over the sapphire: the sapphire is hidden |
| a04 | 105 | the samples kept rounded, floor(alpha × 4 + 0.5), with no dither | stage 5, 11 of 12 | the sapphire's pixel that keeps one sample keeps two |
| a05 | 105 | `round()`, no `floor` and no dither | stage 3, 3 of 4 | "The number of samples kept is ... rounded down" |
| a06 | 105 | the stippled [[pipeline]] without the depth test | stage 5, 10 of 12 | the ruby over the emerald, and all three: the pane drawn last takes the shared samples |
| a07 | 105 | the depth test on, depth writes off | stage 5, 10 of 12 | the same two |
| a08 | 105 | a `discard` below alpha 0.5, the mask kept | stage 3, 3 of 4 | "No demote": `OpDemoteToHelperInvocation appears 1 time(s)` |
| a09 | 105 | a `demote` below alpha 0.5, the mask kept | stage 3, 3 of 4 | "No demote": `OpDemoteToHelperInvocation appears 1 time(s)` |
| a10 | 105 | the stippled half drawn far to near | passes, 12 of 12 | |
| a11 | 105 | the mask ANDed with `gl_SampleMaskIn[0]` | passes, 12 of 12 | |
| a12 | 44 | the blended half drawn in the table's order, nearest first | stage 5, 10 of 12 | the two upper overlaps: (256, 70) is (86, 176, 89), the emerald over the ruby |
| a13 | 44 | the blended [[pipeline]] `Opaque`, not `AlphaBlend` | stage 5, 8 of 12 | the four of the upper half: the ruby alone is (230, 38, 51), its own colour |
| a14 | 45 | one sample a pixel throughout, drawn into the target, nothing resolved | stage 5, 4 of 12 | the rim, and all seven of the lower half: one sample is kept or not |
| a15 | 45 | the resolve mode `NONE` | stage 5, 0 of 12 | every check: nothing is written into the target |
| a16 | 45 | the stippled [[pipeline]] at one sample, its images at four | stage 4 | `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` and `-07286` |
| b01 | 105 | alpha to coverage off for both hedges | stage 5, 5 of 9 | four of the right hedge: its gap, its tip, its far end's mean, its middle's spread |
| b02 | 105 | alpha to coverage on for both, the left still cut out | passes, 9 of 9 | |
| b03 | 105 | the colour written with alpha 1 | stage 5, 5 of 9 | the same four as b01 |
| b04 | 44 | no `discard` | stage 3, 1 of 2 | "The cut-out discards": `OpTerminateInvocation or OpDemoteToHelperInvocation does not appear in the compiled shader` |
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

Every check but App A's "No discard" fails for at least one mistake aimed at it. Here a `discard` compiles to a
demote, so "No demote" catches it (a08), and "No discard" catches nothing on this machine.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/105a/Source/` (new) | `main.cpp`, `Stipple.hpp`, `Stipple.cpp`; in `Shaders/`: `fullscreen.vert`, `backdrop.frag`, `pane.vert`, `stipple.frag`, `blend.frag` | 8 to 11 |
| `Apps/105b/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`; in `Shaders/`: `fullscreen.vert`, `backdrop.frag`, `hedge.vert`, `hedge.frag` | 12 to 15 |

Given: each app's `README.md`, the whole assignment (App B's also gives `PaintGrass` to copy), and `expected.spec`,
the checks. Each app is a class of yours derived from `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21):
`Setup` makes what every frame uses, `ExecuteIteration` records and submits one frame.

`RunApps.bat 105` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6: build the framework, build the app, check the shader, run the app, check the picture. `RunApps.bat 105a` runs
only App A. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, four samples, and the backdrop {think sim=8}

App A's first form runs: a device, two images of four samples a pixel, and the checkered backdrop drawn into them and
resolved into the target. The backdrop, by numbers, at the pixel the spec reads:

```
glm::ivec2 pixel{40, 40};                       // the spec's backdrop pixel
glm::ivec2 square = pixel / 32;                 // (1, 1): squares 32 pixels a side
bool cream = (square.x + square.y) % 2 == 0;    // true: column plus row is even; odd is slate
long red = std::lround(0.93f * 255.f);          // 237: cream's red as a byte; green 227, blue 204
```

**The contract.** `Setup` runs `"device"`, a device that can draw; `"samples"`, four samples for the target's format
and `D32_SFLOAT` or `NotSupported`, and a colour image and a depth image at that count; and `"backdrop"`. Each frame
draws the backdrop in one rendering that resolves into the target, leaves the target in `FinalLayout()`, and submits
once.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs the steps. `"device"`: a `DeviceFeatureSet`
([Lesson 06](lesson:6#step-16), Step 16) with `GraphicsOperations()`, then `CreateDevice`
([Lesson 37](lesson:37#step-16), Step 16). `"samples"`: Step 9's masks are four bits, so `ChooseSampleCount`
([Lesson 45](lesson:45#step-13), Step 13) must give exactly four; `ImageBuilder` ([Lesson 26](lesson:26#step-16),
Step 16) with `SetSamples` makes both images. Every attachment of a rendering, and every [[pipeline]] that draws in
it, has the same sample count.

`"backdrop"`: one triangle over the viewport from `gl_VertexIndex` in `fullscreen.vert`, corners (-1, -1), (3, -1)
and (-1, 3) at depth 1, no vertex buffer, no depth test, no culling; `backdrop.frag` colours the checker.

The frame: `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) takes the colour image and the target to
`COLOR_ATTACHMENT_OPTIMAL`, the depth image to `DEPTH_ATTACHMENT_OPTIMAL`. `MakeResolvingColorAttachment`
([Lesson 45](lesson:45#step-15), Step 15) averages the colour into the target. The depth is cleared to 1.0, not
stored. Then the target goes to `FinalLayout()`.

@byhand
Q: Which colour is pixel (40, 72)?
A: Square (1, 2): column plus row is odd, so slate, (46, 51, 64) as bytes.
Q: A GPU draws `D32_SFLOAT` at 2 samples at most. What does `Setup` do?
A: `ChooseSampleCount` returns 2, and `"samples"` fails with `NotSupported`; the framework logs it and the run ends with code 1. Checked only by reading: the course's GPU draws both formats at four.
Q: In the finished app, the colour attachment's resolve mode `VK_RESOLVE_MODE_NONE`?
A: Nothing is written into the target: every check of App A fails, 0 of 12 (run a15).
Q: In the finished app, everything at one sample, drawn straight into the target?
A: 4 of 12 pass: the rim is all ruby or all slate, and every pane of the lower half keeps all of a pixel or none (run a14).

**Also required.** The class `Apps::Stipple`, final, derived from `FRG::Framework::App`, in `Source/Stipple.hpp` and
`Source/Stipple.cpp`; `main.cpp` only runs it through `FRG::Framework::Run` (the README's names). One `Submit` a frame:
`Frame::Submit` refuses a second. No run here changed these: checked only by reading.

**Write** `main.cpp`, `Stipple.hpp` and `Stipple.cpp`, and the plumbing shaders `fullscreen.vert` and `backdrop.frag`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
`ChooseSampleCount` takes a `std::span` of formats. What can hold your two formats so that it converts to one?

@nudge
The rendering ends with the target in `COLOR_ATTACHMENT_OPTIMAL`. Which layout must it be in when the frame is
submitted, and who reads it there?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/stipple.frag`, which Step 9 writes, so the app does not run yet.

## Step 9 · The stippled panes: how many samples each keeps {think sim=9}

The lower half: the three panes, stippled. Two shaders, `Shaders/pane.vert` for a pane's disc and
`Shaders/stipple.frag` for its samples; in `Stipple.cpp`, the pane table, the stippled [[pipeline]] and `DrawPanes`.

**The maths, whole.** Four samples give five levels, 0 to 4 kept. A pane of alpha a wants a × 4 samples: the ruby's 0.5
is 2, the emerald's 0.75 is 3, the sapphire's 0.375 is 1.5, between two levels.

The dither spreads the half sample over the pixels. A pixel's *place* in its 2 x 2 block is its x and its y, each taken
mod 2. Each place has a threshold: 0.125, 0.625, 0.875 and 0.375 for the places (0, 0), (1, 0), (0, 1) and (1, 1),
a quarter apart, each in the middle of its quarter. The samples kept are floor(a × 4 + threshold). An alpha that is
a whole number of quarters keeps the same count everywhere, since every threshold is below 1.

The mask is a set of samples, not a count. Bit i keeps sample i, so k samples kept is the number whose lowest k bits
are set, (1 << k) - 1.

The pane writes its colour with alpha 1, no `discard`, and its depth only in the samples it keeps: with the depth
test `LESS`, the nearer pane wins sample by sample, whichever is drawn first. One pixel of the sapphire:

```
float alpha = 0.375f;                                    // the sapphire's
float threshold[4] = {0.125f, 0.625f, 0.875f, 0.375f};   // for the places (0, 0), (1, 0), (0, 1), (1, 1)
glm::ivec2 place = glm::ivec2(230, 486) & 1;             // (0, 0): pixel (230, 486), x and y each mod 2
int kept = int(std::floor(alpha * 4.f + threshold[place.x + 2 * place.y]));   // 1: floor(1.5 + 0.125)
int bits = (1 << kept) - 1;                              // 1, or 0001: sample 0 alone
```

@question 2 0
**The pixel to its right.** How many samples does the sapphire keep at (231, 486)?
@hint
Its place is (1, 0).
@worked
floor(1.5 + 0.625) = floor(2.125) = 2.
@end

@question 6 0
**One block.** How many of the 16 samples of one 2 x 2 block does the sapphire keep?
@hint
Add its four pixels.
@worked
1 + 2 + 2 + 1 = 6, and 6 / 16 = 0.375: its alpha.
@end

@question 1 0
**The count as the mask.** The ruby's count, 2, written straight into `gl_SampleMask[0]`. How many samples does the
ruby keep?
@hint
Write 2 in bits.
@worked
2 is 0010: one sample, sample 1, where the ruby wanted two (run a01).
@end

@question -0.180 0.001
**A pane's centre.** The ruby's centre is (210, 105) in pixels of a 512 x 256 half. What is its x in the half's clip
space, which runs from -1 at the left to 1 at the right?
@hint
Pixel 256 is the middle, 0.
@worked
210 / 256 - 1 = -0.180.
@end

**Write** `pane.vert`, plumbing: the README's disc, 192 vertices from `gl_VertexIndex`. And `stipple.frag`: element 0
of `gl_SampleMask`, and the colour with alpha 1. Edge cases: `gl_FragCoord` is the pixel's centre, so make it whole
before mod 2; kept 0 is the mask 0, kept 4 is 1111; no `discard`, no `demote`.

In `Stipple.cpp`, as the README gives them:

- the struct `Pane` and the three panes in the half's clip space (the last question);
- a `Setup` step `"stippled panes"` whose [[pipeline]] has the depth test `LESS` with writes;
- `DrawPanes(cb, pipeline, top)`, which draws the panes into the half from row `top`.

The frame calls it after the backdrop.

@byhand
Q: `round(alpha * 4.0)`, with no `floor` and no threshold?
A: Stage 3 stops: "The number of samples kept is the alpha times four plus the dither, rounded down", `GLSL.Floor does not appear in the compiled shader` (run a05).
Q: `floor(alpha * 4.0 + 0.5)`, rounded with no dither?
A: 1.5 becomes 2 in every pixel: (230, 486) keeps two samples, and "Below, the sapphire's dither keeps one sample in pixel (even, even)" fails, 11 of 12 (run a04).
Q: A `discard` where the alpha is below 0.5, the mask kept?
A: Stage 3 stops on "No demote", `OpDemoteToHelperInvocation appears 1 time(s)` (run a08). The course's compiler, glslang 16.4.0 of the Vulkan SDK 1.4.357, turns `discard` into that instruction for Vulkan 1.3 ([Lesson 10](lesson:10#step-30), Step 30). A `demote` fails the same check (run a09). Either one gives up every sample of the fragment at once.
Q: The stippled [[pipeline]] without the depth test, or with the test and no depth writes?
A: Where panes share a sample, the pane drawn last takes it: the ruby over the emerald and the overlap of all three fail, 10 of 12 (runs a06 and a07).

**Also required.** A `static_assert` that a `Pane` is 40 bytes. The same 40 bytes in both shaders, and the disc's
angles, are checked only by reading.

@nudge
`gl_SampleMask` is an array of `int`. Which of your values are `float`s, and where does one become an `int`?

@nudge
The three panes go into the lower half. What must be set before the first draw, and from which row?

@mine

@seen The lower half has its three panes, each one right where it is alone. Under the emerald the sapphire is gone, and where all three overlap it is missing: those two checks fail, and the four of the upper half, which is still the backdrop alone.

## Step 10 · Each pane its own samples {think sim=10}

`stipple.frag` again, and nothing else: each pane's mask turned round inside its four bits to start at the pane's
first sample. The README gives 2 for the ruby, 1 for the emerald and 0 for the sapphire.

**The maths, whole.** After Step 9 every mask starts at sample 0. Where the emerald (0111) lies over the sapphire
(0001 or 0011), the emerald keeps every sample the sapphire keeps, and wins: it is nearer. The sapphire is gone there.

A *turn* of four bits by `first` shifts each bit `first` places up; the bits that leave the top come back at the
bottom. One turn by 2, worked:

```
int bits = 0b0111;                  // three samples kept: 0, 1 and 2
int up = bits << 2;                 // 28, or 11100: turned by 2, bit 4 has left the four
int back = bits >> (4 - 2);         // 1, or 0001: the bit that left, back at the bottom
int mask = (up | back) & 15;        // 13, or 1101: samples 0, 2 and 3
```

Turned, the panes share less. Where all three overlap, each sample is the nearest pane's that keeps it:

@figure stipple

@question 14 0
**The emerald.** Its bits are 0111 and its first sample 1. What is its mask?
@hint
Turned by 1, no bit leaves the four.
@worked
0111 up by 1 is 1110, 14; shifted right by 3 it is 0.
@end

@question 1 0
**The sapphire.** It keeps 1 sample, from sample 0. What is its mask?
@hint
Shifted right by 4 - 0.
@worked
0001 up by 0 is 0001; 0001 shifted right by 4 is 0. The mask is 1: a turn by 0 changes nothing, as it should.
@end

@question 184 0
**A resolved colour.** At (256, 326) the ruby (red 0.90) and the emerald (0.15) cover the pixel and the sapphire does
not. Sample 0 is the cream's (0.93). What is the pixel's red, as a byte?
@hint
Which pane wins samples 1, 2 and 3? Then the mean of the four, times 255.
@worked
Samples 2 and 3 are the ruby's, 1 the emerald's, 0 the cream's: (0.90 + 0.90 + 0.15 + 0.93) / 4 × 255 = 183.6, so 184.
@end

**Write** the turn in `stipple.frag`. Edge cases: `first` 0, where `bits >> 4` is 0, the right answer; kept 4, which
every turn leaves 1111; `first` is a `uint`, the bits an `int`.

@byhand
Q: Every pane's mask left starting at sample 0?
A: "Below, all three overlap: each sample is its nearest pane's" and "Below, the emerald over the sapphire leaves the sapphire its sample 0" fail, 10 of 12 (run a03).
Q: The stippled half drawn far to near?
A: Every check passes (run a10): the depth test decides each sample, not the order.
Q: The mask ANDed with `gl_SampleMaskIn[0]`?
A: Every check passes (run a11): a mask can only take samples away (Step 1), so the AND is needless.

@nudge
Turn 1111 by 3 on paper, bit by bit. Which bits leave the four, and where do they come back?

@nudge
What does `bits >> 4` give for four bits, and is that what a turn by 0 should add?

@mine

@seen The lower half is finished: where all three overlap, each shows. The upper half is the backdrop alone, and its four checks fail.

## Step 11 · The blended half, sorted far to near {think sim=11}

The upper half: the same panes blended, as Lesson 44 draws see-through [[surfaces]]. A pane goes *over* the pixel:
its colour times its alpha, plus what was there times one minus its alpha. The ruby over the cream:

```
glm::vec3 cream{0.93f, 0.89f, 0.80f};
glm::vec4 ruby{0.90f, 0.15f, 0.20f, 0.5f};
glm::vec3 over = glm::vec3(ruby) * ruby.a + cream * (1.f - ruby.a);   // 0.915, 0.52, 0.5: (233, 133, 128) as bytes
```

**The contract.** `Setup` runs `"blended panes"` before `"stippled panes"`. Each frame draws, after the backdrop, the
upper half blended far to near, then the lower half stippled in the table's order.

Over does not commute ([Lesson 44](lesson:44#step-3), Step 3), so the blended half draws a copy of the table sorted by
depth, the largest first. Its blend is `BlendMode::AlphaBlend` ([Lesson 21](lesson:21#step-15), Step 15), with no
depth test, at four samples in the same rendering: a rim pixel is part pane, part backdrop.

The spec's four pixels of the upper half, each within 3 of the colour given. The GPU rounds as it blends, in bytes:
the trace's (233, 133, 128) is (233, 132, 128) here.

| Pixel | What covers it | Colour |
|---|---|---|
| (150, 70) | the ruby alone, over cream | (233, 132, 128) |
| (256, 70) | the emerald, then the ruby over it | (158, 119, 80) |
| (256, 128) | the sapphire, the emerald, the ruby | (149, 112, 81) |
| (153, 161) | the ruby's rim: two samples ruby over slate, two slate | (92, 48, 61) |

@byhand
Q: The blended half drawn in the table's order, nearest first?
A: The emerald ends up over the ruby: (256, 70) is (86, 176, 89), and both upper overlaps fail, 10 of 12 (run a12).
Q: The blended [[pipeline]] `Opaque`, not `AlphaBlend`?
A: Each pane is its own colour: the ruby alone is (230, 38, 51), and the four checks of the upper half fail, 8 of 12 (run a13).
Q: Why may the stippled half be drawn in any order, and the blended half not?
A: A blend reads what is already in the pixel; the stippled samples are opaque and the depth test decides each one (run a10).

**Also required.** `blend.frag` writes the pane's colour with its alpha; only the picture checks it.

**Write** `MakeBlended` and its [[pipeline]], a fourth parameter `farFirst` for `DrawPanes`, the frame's two calls,
and `blend.frag`, plumbing: the push block and one line.

@details Need a reminder? std::sort with a lambda
`std::sort(first, last, before)` orders the range so that no element comes after one it should be `before`.
`before(a, b)` returns true when `a` must come first. A lambda, `[](const T& a, const T& b) { return ...; }`, is a
small function written where it is used.
@end

@nudge
`DrawPanes` is `const` and the table is a constant. What do you sort?

@nudge
The blended [[pipeline]] has the same push block as the stippled one. What else does it share with it, and what does
it lack?

@mine

@seen

## Step 12 · App B: the app, four samples, and the sky {think sim=12}

App B starts as App A did, with four samples: alpha to coverage (Step 15) needs them. For now it draws the sky above
the horizon and the field below. The sky at the spec's pixel (10, 10):

```
float h = (10.5f / 512.f) * 2.f - 1.f;    // -0.959: row 10's clip y at its centre; -1 is the top, 1 the bottom
glm::vec3 sky = glm::mix(glm::vec3{0.85f, 0.90f, 0.95f}, glm::vec3{0.38f, 0.62f, 0.92f}, -h);   // 0.399, 0.631, 0.921: (102, 161, 235)
```

**The contract.** `Setup` runs `"device"`, `"samples"` and `"backdrop"`, as App A's. Each frame draws the sky and the
field in one rendering that resolves into the target, leaves the target in `FinalLayout()`, and submits once.

The camera looks straight along the ground (Step 13), so the horizon is the middle row. `fullscreen.vert` hands
`backdrop.frag` the corner's clip y, a `float` at location 0, which the GPU interpolates into each pixel's h.
`mix(a, b, t)` is a + (b - a) × t: the sky by -h where h is below 0, the field by h elsewhere, in the README's
colours.

@byhand
Q: Row 255, just above the horizon?
A: h = -0.002, so the horizon's sky: (217, 229, 242). Arithmetic, as the trace's.
Q: In the finished app, everything at one sample?
A: The right hedge's tip and both its spreads fail, 6 of 9: at one sample a fragment keeps all of the pixel or none (run b15).
Q: In the finished app, the resolve mode `NONE`?
A: The target is never written: only the two spreads pass, 2 of 9, since a black box has no spread (run b16).

**Also required.** The class `Apps::Meadow` in `Source/Meadow.hpp` and `Source/Meadow.cpp`; `main.cpp` only runs it.

**Write** `main.cpp`, `Meadow.hpp` and `Meadow.cpp`, and the plumbing shaders `fullscreen.vert` and `backdrop.frag`.

@nudge
Which parts of App A's `Stipple.cpp` carry over unchanged, and which names change?

@nudge
What must the vertex shader's output and the fragment shader's input share for h to arrive?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/hedge.frag`, which Step 13 writes, so the app does not run yet.

## Step 13 · The grass, and two cut-out hedges {think sim=13}

The hedges, both cut-outs for now, from a grass texture of one level, by numbers:

```
std::vector<uint32_t> texels = PaintGrass(105);   // 16384 texels: 128 x 128, r g b a in one uint32_t each
uint32_t alpha = texels[0] >> 24;                  // 0: the top left texel is a gap between blades
Resources::ImageBuilder builder;
builder.SetExtent(128, 128).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetMipLevels(8);
VkBufferImageCopy level0 = Resources::MakeBufferImageCopy(builder.Desc(), 0, 0, 1, 0);       // 128 x 128 texels from byte 0
VkBufferImageCopy level1 = Resources::MakeBufferImageCopy(builder.Desc(), 1, 0, 1, 65536);   // 64 x 64 from byte 65536
glm::vec3 eye{0.f, 0.35f, 0.f};                    // the camera, 0.35 above the path
glm::mat4 camera = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) *
                   Common::LookAt(eye, eye + glm::vec3{0.f, 0.f, -1.f});
glm::vec4 clip = camera * glm::vec4(0.8f, 0.35f, -60.f, 1.f);   // the right hedge's far end, at the camera's height
float column = (clip.x / clip.w * 0.5f + 0.5f) * 512.f;         // 263.3: 7 pixels right of the middle column
```

**The contract.** `Setup` runs `"grass"`, the texture with its levels uploaded (1 for now), its sampler and its set;
and `"hedges"`, the corners, the camera and the hedges' [[pipeline]]. Each frame draws, after the sky, the left hedge
from corner 0 and the right one from corner 6, both cut out.

The README's "The texture" and "The hedges' pipeline, and the frame" list each part. The tools are taught:

- a `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19), `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11),
  Step 11) and `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) for the upload;
- `SamplerBuilder` ([Lesson 26](lesson:26#step-24), Step 24);
- an allocator ([Lesson 30](lesson:30#step-17), Step 17), a set layout ([Lesson 30](lesson:30#step-11), Step 11) and
  a write ([Lesson 31](lesson:31#step-11), Step 11) for the set.

Edge case: write the upload's loop for several levels now (Step 14 adds them). `hedge.frag`, plumbing: `texture()` of the grass,
`discard` below alpha 0.5, else the texel.

@byhand
Q: `textureLod(grass, uv, 0.0)` in place of `texture()`?
A: Stage 3 stops: "The grass is sampled at the level the GPU chooses", `OpImageSampleImplicitLod does not appear in the compiled shader` (run b08).
Q: No `discard`?
A: Stage 3 stops: "The cut-out discards", `OpTerminateInvocation or OpDemoteToHelperInvocation does not appear in the compiled shader` (run b04). Either instruction passes: what `discard` compiles to depends on the compiler (Step 9).
Q: The sampler repeating in v too?
A: Every check passes (run b10): no check reads the top row, so the clamp is checked only by reading.
Q: Why does `PaintGrass`'s r | g << 8 | b << 16 | a << 24 match `VK_FORMAT_R8G8B8A8_UNORM`?
A: r is the lowest byte, the first in memory on this little-endian machine: the format's order. No run here changed it: checked only by reading.

**Also required.** The option `--seed` (`AddOption`, 105 by default); `PaintGrass` copied from the README unchanged:
every check of a gap or a tip reads its blades. The depth test is checked only by reading.

**Write** `Corner`, `MakeGrass`, `MakeHedges` and `DrawHedge(cb, first)`, the frame's two draws, and the shaders
`hedge.vert` and `hedge.frag`.

@details Need a reminder? offsetof, and a span of a vector
`offsetof(S, m)` is the number of bytes from the start of a struct `S` to its member `m`. `std::span<const T>(v)` shows
a `std::vector<T>`'s elements without copying them: what `HostBuffer` takes.
@end

@nudge
`MakeBufferImageCopy` needs the image's description. Has the image been built when you make the regions?

@nudge
`ImmediateSubmit` takes a lambda that records. Which three commands go in it, in which order?

@mine

@seen Two hedges of grass, both cut out, both read at level 0 only: far down the path a pixel reads single texels, a blade or a gap, and the far ends are noise. Six checks fail.

## Step 14 · The levels {think sim=14}

All 8 levels of the grass, each made on the CPU from the one above by `NextLevel`. A texel of the next level is the
mean of four of the level above, channel by channel, rounded:

```
std::vector<uint32_t> level{0xFF204D1Au, 0x00204D1Au, 0x00204D1Au, 0xFF204D1Au};   // 2 x 2: two blade texels, two gaps
std::vector<uint32_t> next = NextLevel(level, 2);                                   // one texel, 0x80204D1A: alpha 128
```

**The contract.** `NextLevel(level, size)` returns the level of size / 2 by size / 2. Its texel (x, y) is the mean of
the texels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1) and (2x + 1, 2y + 1). Each of the four bytes is (sum + 2) / 4.
`MakeGrass` makes all 8 levels, 128 down to 1.

| Four alphas | The mean's alpha | Why |
|---|---|---|
| 255, 0, 0, 0 | 64 | (255 + 2) / 4: the 2 rounds to the nearest |
| 255, 255, 255, 0 | 191 | (765 + 2) / 4 is 191.75, and integer division drops the fraction |

Down the path one pixel spans more and more texels, and the sampler reads the level where a texel is about a pixel
([Lesson 29](lesson:29#step-2), Step 2). The reference app logs each level's mean alpha (`renders/levels.out`):

@terminal renders/levels.out 2-9

0.3 is below the cut-out's 0.5, so the far end vanishes. Without levels it was noise; with them it is smooth, and
gone. Step 15 keeps it.

@byhand
Q: How many bytes does the staging buffer hold for all 8 levels?
A: (16384 + 4096 + 1024 + 256 + 64 + 16 + 4 + 1) × 4 = 87380.
Q: In the finished app, level 0 alone?
A: 6 checks fail, 3 of 9 (run b06): the far end of the cut-out hedge is noise, mean 0.8186 where sky is 0.87 or more.
Q: Each texel the top left of its four, not their mean?
A: The levels keep single texels, a blade or a gap: both far ends' means fail, 7 of 9 (run b07).
Q: The sampler's mipmap mode `Nearest`?
A: Both tips fail, 7 of 9 (run b09): a pixel between two levels reads one of them instead of a blend of both.

**Write** `NextLevel` and the number of levels, 8; in `MakeGrass`'s loop, each level after the first made from the one
before.

@details Need a reminder? the bytes of a uint32_t
`x >> n` shifts `x`'s bits n places down, and `& 0xFF` keeps the lowest 8 of them. `x << n` shifts them up, and `|`
keeps every bit that either side has.
@end

@nudge
A texel holds four bytes. What goes wrong if you add the four texels as whole `uint32_t`s and divide by 4?

@nudge
The loop halves the size each round. After which level must the texels not be shrunk any more?

@mine

@seen Both far ends have vanished: the small levels' alpha, about 0.3, is below the cut-out's 0.5. The two checks of the right hedge that need alpha to coverage fail: its tip, and its far end's mean.

## Step 15 · The right hedge: alpha to coverage, set at draw time {think sim=15}

The right hedge drawn with alpha to coverage ([Lesson 45](lesson:45#step-7), Step 7), from the same [[pipeline]] as
the cut-out left one. The alpha chooses how many samples a fragment covers; the GPU chooses which (the Deeper box).

@figure coverage

It is [[pipeline]] state, fixed unless listed as dynamic; then a command sets it at draw time
([Lesson 100](lesson:100#step-6), Step 6), and it stays until set again ([Lesson 100](lesson:100#step-5), Step 5).
`DynamicStateTracker` ([Lesson 100](lesson:100#step-11), Step 11) lists what a draw still lacks:

```
std::array states{VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT, VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
Pipelines::DynamicStateTracker t;
t.BindPipeline(states);                              // three dynamic states, none set
t.Set(VK_DYNAMIC_STATE_VIEWPORT);
t.Set(VK_DYNAMIC_STATE_SCISSOR);
std::vector<std::string> lacking = t.CheckDraw();    // one: "dynamic state 1000455007 is dynamic in the bound pipeline and has no value set"
t.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
lacking = t.CheckDraw();                             // none: the draw may go
```

1000455007 is `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT`: the tracker names a state by its number.

**The contract.** The device asks for `VK_EXT_extended_dynamic_state3` and its feature
`extendedDynamicState3AlphaToCoverageEnable`, and the [[pipeline]] lists alpha to coverage as dynamic.
`DrawHedge(cb, tracker, first, cutout)` sets alpha to coverage off for a cut-out and on otherwise, pushes `cutout`, and
returns `InvalidArgument` with the tracker's message before a draw the tracker finds wanting.

`hedge.frag` learns which hedge from a `uint` `cutout` pushed at offset 64, after the camera's matrix: not 0 and
alpha below 0.5, `discard`; else the texel, alpha and all. A gap, alpha 0, then keeps no sample.

@details Deeper: which samples, and how many, on the course's GPU
The specification (1.4.357, Multisample Coverage) leaves the pattern open: "No specific algorithm is specified", and
"The algorithm may be different at different framebuffer coordinates". Lesson 45 measured the course's GPU covering
one count in half the pixels and the next in the other half. How many, at the far end? The box (280, 240) to
(300, 254) of the right hedge has a mean brightness of 0.8908 as sky (Step 14's run) and 0.3543 as grass with every
sample kept (run b01). It is 0.760 in the finished picture (the reference app's, in App B's `expected.spec`). That is
(0.8908 - 0.760) / (0.8908 - 0.3543) = 0.24 of the way from sky to grass. The small levels' alpha is about 0.3, and
the course's GPU keeps about a quarter of the samples for it.
@end

@byhand
Q: Alpha to coverage set once, before the left hedge only?
A: The value set for the left hedge, off, stays for the right: four checks of the right hedge fail, 5 of 9, as with it off for both (runs b12 and b01).
Q: Alpha to coverage on for both hedges?
A: Every check passes (run b02): the left hedge's checks read a gap, a tip and a far end whose alpha is below 0.5, which its `discard` throws away first. A pixel of alpha between 0.5 and 1 would keep only some samples, and none is checked.
Q: The [[pipeline]] without the dynamic state, the command still recorded?
A: Stage 4: the layer reports `VUID-vkCmdDraw-None-08608` (run b13).
Q: The device without the feature?
A: Stage 4: the layer reports `VUID-VkGraphicsPipelineCreateInfo-extendedDynamicState3AlphaToCoverageEnable-07375` and `VUID-vkCmdSetAlphaToCoverageEnableEXT-None-09423` (run b14).
Q: Alpha to coverage never set?
A: The tracker's message ends the frame, and stage 4 stops on the exit code (run b11).
Q: The colour written with alpha 1?
A: The right hedge is solid: the same four checks fail, 5 of 9 (run b03).
Q: The left hedge pushed `cutout` 0?
A: It is drawn opaque with no `discard`: its gap, its tip and its far end fail, 6 of 9 (run b05).

**Also required.** The fragment stage's push range starts at 64, and its push is given offset 64 too.

**Write** the device's extension and feature, the dynamic state and the fragment push range in `MakeHedges`, the new
`DrawHedge`, the frame with one tracker, and `cutout` in `hedge.frag`.

@details Need a reminder? a pointer to a member
`&S::m` names the member `m` of any `S`, without an object. `Require` takes one, here of
`VkPhysicalDeviceExtendedDynamicState3FeaturesEXT`, and finds the feature in the structure by it.
@end

@nudge
The fragment stage's push block starts at byte 64. How does GLSL say so inside the block?

@nudge
After `BindPipeline`, which states must the tracker hear of before `CheckDraw` lists nothing?

@mine

@seen

# Run it

## Step 16 · Run it {quick}

```
RunApps.bat 105
```

**Done when** both apps pass all five stages. In a window: `RunApps.bat 105a window` and `RunApps.bat 105b window`.
Both finished apps ran so here, each capture checked against its spec, the validation layer 1.4.357 on
(`renders/limits.out` names it) and no ERROR or hazard line in the log (`renders/window.out`):

@terminal renders/window.out 1-12

@details Deeper: what another GPU may do differently
Two things here belong to the course's GPU, and no other GPU was run. Which samples alpha to coverage keeps is the
GPU's choice (Step 15), so App B's checks of the right hedge read means, spreads and one tip with a wider tolerance,
not a sample pattern. And the four samples sit at Vulkan's standard places inside a pixel only on a GPU whose
`standardSampleLocations` is `VK_TRUE`, as the course's is (`renders/limits.out`). App A's rim check, which counts the
samples a 45-degree rim leaves inside, assumes it.
@end

Then play. App A: give the sapphire an alpha of 0.625 or 0.125 in the table and look at its dither at full size. Set
every pane's first sample to 0 and watch the sapphire vanish under the emerald. App B: `--seed 7` grows other grass;
draw the right hedge with `cutout` 1 as well as alpha to coverage, and see which one wins.

@box At work
A renderer draws grass and leaves this way where it cannot sort them. It uses alpha to coverage, switched on in the
[[pipeline]], or a sample mask written by hand, as App A does, to choose its own pattern of samples. Its fade has one
level more than there are samples, five at four. So such renderers add a dither from one pixel to the next, as
App A's 2 x 2 threshold does, or noise. The far end of App B's cut-out hedge shows what the small levels do to any
cut-out. One remedy besides alpha to coverage, not measured here, scales each level's alpha so that the share of
texels above the threshold stays what it was at level 0.
@end

# Where this shows up next

- [Lesson 106](lesson:106) is scene update and dirty tracking.
