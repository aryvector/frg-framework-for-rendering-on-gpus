lesson: 152
title: Spatiotemporal filtering
emoji: 🎚️
kind: Shader
time: about four hours: ten minutes of warm-up, forty-five of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 151, about ten minutes. A colleague's blur turns a flat grey image dark at its corners. Before
you open a hint, say what the weights of the taps that exist at a corner add up to.

@fixit 151a

# Before you start

@outcome
The essentials of SVGF, spatiotemporal variance-guided [[filtering]]. Each pixel **accumulates** its estimates over
frames, a running mean and a running mean of the square, so it knows its own **variance**, how noisy it is. Then
a-trous passes are guided by depth **and by brightness**. A neighbour that differs from this pixel by more than its
noise explains counts for little. That stops the blur at a shadow's edge, which depth cannot see. Measured first, with
a program in plain Vulkan on Lesson 146's floor, box and 32 lights, four bands and five mistakes. Then two apps of
yours on your framework, checked by `RunApps`. App A, a **denoised path trace**: one sample a pixel a frame of three
balls under a lamp and the sky, and a camera circling them. Each pixel's history is found again by
[Lesson 147](lesson:147)'s **reprojection**. Then [Lesson 151](lesson:151)'s [[filter]] runs beside the same
[[filter]] guided by the noise. App B, the **footprints**: the guided [[filter]] worked from tiles in **shared
memory**, as [Lesson 57](lesson:57) taught. It carries four sparks that show where it takes each pixel's value from,
with rings drawn at 4 samples a pixel ([Lesson 45](lesson:45)).

**Time:** about four hours. Ten minutes of warm-up, forty-five of reading with measurements, then twelve steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Accumulating, and knowing the noise {background}

Lesson 151 filtered one frame. Most frames look like the one before, so a pixel can average its own estimates over
time first, without blurring anything. The camera here does not move, so each pixel's history is its own; with motion,
Lesson 147's reprojection would find it. Alongside the mean, each pixel keeps the mean of its estimates'
squares:

@figure accumulate

The mean square is what makes this more than an average. `E[x^2] - E[x]^2` is the variance of the pixel's estimates:
how far apart they scatter, so how much of any difference between this pixel and its neighbour could be noise.
Before the [[filter]] starts, that variance is averaged over the 3 x 3 pixels around it on the same [[surface]], since 8
frames give only a rough figure for one pixel.

Two things about these numbers, worked out from the alphas in the figure (arithmetic):

- **The mean is less noisy than one estimate.** After 8 frames the first five estimates count 0.1024 each in the mean,
  and the last three 0.128, 0.16 and 0.2. Their squares add up to 0.1344, so the mean has 0.1344 of one estimate's
  variance, as though 7.4 frames had been averaged equally (8 would give 0.125). The 20% floor costs that little here,
  where nothing [[moves]]; it lets a history follow a change.
- **The variance is one estimate's**, how far a single frame's `x` strays, not the mean's. The guide in Step 2 uses that
  larger figure, as SVGF does; Step 3 measures what it allows.

## Step 2 · Brightness as a guide {background}

@figure guide

A neighbour's value is compared with this pixel's: in the [[filter]]'s first iteration their means, after that what
the iteration before made. A neighbour that differs by far more than this pixel's noise shows something else, a
shadow's edge, and its weight is cut: `exp(-|c_p - c_q| / (4 x sqrt(var_p) + 1e-4))`, multiplied into Lesson 151's
depth weight. The 1e-4 keeps a pixel with no noise from dividing by 0.

## Step 3 · Measured: four bands, and the shadow {background}

Part 1's shader, `renders/shaders/shader.comp`, run by a program in plain Vulkan, does its work in four passes, one
dispatch each, told which by a push constant:

- **pass 0** renders one estimate a pixel and accumulates it: once a frame, 8 frames;
- **pass 1** starts the [[filter]]: it copies each pixel's mean and prefilters the variance over 3 x 3;
- **pass 2** is one a-trous iteration, run five times; the bands' "3 passes" and "5 passes" count these iterations, and
  bands B and C copy their image unchanged in the last two;
- **pass 3** writes the picture.

Measured for each band by `renders/measure152.cpp`:

- its mean and spread, taken as `RunApps` takes a region's (the mean, and the standard deviation, of its pixels'
  brightness);
- its error against Lesson 146's exact values;
- its mean over a window in the box's shadow on the floor, band columns 32 to 43, rows 89 to 100.

Everything it printed is in `renders/make.out`, and what the validation layer said goes to `renders/words.out`, which
is empty:

@terminal renders/make.out 1-11

@image 152-given.png,152-novariance.png Left: Part 1's shader. Right: the variance guide off. Bands A to D, left to right.

- **Accumulation alone**, band A: 0.0438 off the exact values a pixel, against one frame's 0.120 (case 4 in Step 4,
  each frame replacing the last); mean 0.2586, the exact mean. 0.120 times the square root of Step 1's 0.1344 is 0.0440.
- **By depth**, band B: 0.0101, but the shadow window came out 0.1584 against an exact 0.1459, 8.6% too bright. The
  lit floor beside the shadow, at the same depth, was averaged in.
- **By depth and variance**, band C: 0.0077, the lowest, and the shadow 0.1501.
- **Five passes**, band D: 0.0105, and the shadow 0.1550. The variance guide softens what wider passes cost, but does
  not remove it: three passes did better than five. (Without the guide, Step 4's case 2, five came out 0.0257 against
  three's 0.0098.)

Measured on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) with validation layer 1.4.357, which reported nothing
(the last line of `renders/make.out` names both). That program turns on the layer's core checks, not synchronization
validation, and its messenger returns `VK_FALSE`: a call the layer reported would still have gone to the driver.

Where band C's guide does its work, the same program measured it in the shadow window, one iteration at a time. It
took the noise scale each pixel's guide divides by, `4 x sqrt(var_p) + 1e-4`, and the taps on the brighter floor next
to the shadow:

@terminal renders/make.out 42-49

The last case in `renders/make.out`, case 8, checks the program, not the [[filter]]. The shader keeps every tap inside
its own band. With taps let into the next band, 4266 pixels change, by at most 6 of 255, from 0 to 30 columns from
their band's nearer edge. No band's error moves by more than 0.0006. The four bands are measured apart.

- **Iteration 1** meets no brighter tap: none of its taps, 1 and 2 pixels away, is 0.05 brighter. Its 4 x noise, 0.546,
  the scatter of single estimates, would have forgiven one that was: exp(-0.05 / 0.546) is 0.91.
- **Iteration 2**: the variance passed on is smaller, 4 x noise 0.152. But the brighter taps, 2 and 4 pixels away,
  differ by 0.075, none of them by more than 4 x noise. Their brightness weight is still 0.61.
- **Iteration 3**, taps 4 pixels apart: 4 x noise is down to 0.043, and the brighter taps differ by 0.066. The 589 of
  them count 0.23 on average, and 538 differ by more than 4 x noise. Here, for the first time, most of the brighter
  floor is refused, and it can be because each iteration passed on the variance of what it made.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 12-41

- **The guide off** (case 2): band D's shadow 0.2138, washed out by the lit floor.
- **Not carried** (case 3): each iteration must know the noise of the image it reads. The first reads the accumulated
  mean; the second reads what the first made, already less noisy. Passed on unchanged, the variance stays in every
  iteration what pass 1 made of it, the scatter of single estimates. (By arithmetic, not printed: in the window, 4 x
  noise would stay iteration 1's 0.546.) So later, wider iterations forgive differences the noise no longer explains.
  Band D's shadow came out 0.2133, as though the guide were off.
- **No accumulation** (case 4): the mean and the mean square are the last frame's `x` and `x^2`, so the variance is
  0. Every tap that differs is refused, and bands A, C and D come out as noisy as one frame, 0.12 off. Band B,
  guided by depth alone, came out 0.0127 off.
- **A square missing** (case 5), the variance `E[x^2] - E[x]`. For an estimate between 0 and 1, `x^2` is less than
  `x`. So where a pixel's estimates are all below 1, `E[x^2] - E[x]` is negative, and the `max` with 0 makes it 0.
  Bands C and D came out 0.0426 and 0.0431 off, nearly band A's 0.0438: the guide refused nearly every tap, as with no
  accumulation, but the means are still the 8 frames'.
- **Not the root** (case 6): a variance below 1 is smaller than its square root. So the guide expects less noise than
  there is, and refuses taps that differ only by noise. Bands C and D: 0.0252 and 0.0257 off.

## Step 5 · Two apps: a denoised path trace, and the footprints {background}

Steps 1 to 4 measured the [[filter]] on one still floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take it where it gets hard:

- a camera that [[moves]], so a pixel's history must be found again;
- the question every [[filter]] raises, where each pixel's value comes from.

**App A, the denoised path trace.** A grey floor and three coloured balls under a square lamp and a blue sky, traced
with ray queries from a compute shader. It takes **one sample a pixel a frame** (Part 1's estimate, `x`): one point on
the lamp and one direction of the sky. The camera circles the balls, 2 degrees a frame; the 12th frame is captured.
Each pixel keeps:

- an average of its samples;
- its **moments** (the mean of the samples' brightness and of its square, Step 1's two means);
- its **history's length** (how many frames the average holds).

Each is kept twice, last frame's and this frame's. Last frame's are found where last frame's camera put the
point, with [Lesson 147](lesson:147#step-12)'s reprojection and its tests (Steps 11 to 13 there). Then
[Lesson 151](lesson:151#step-10)'s a-trous [[filter]], five passes with its plan's gaps, guided by depth and normal;
and the same again guided by the noise too, as Step 2 has it. Five panels, 1280 by 256: one frame, the average over
time, Lesson 151's [[filter]], the [[filter]] guided by the noise, and the history's length.

@figure denoised

**App B, the footprints.** A floor and two balls under a square lamp and the sky, seen from above by a still camera,
8 frames of one sample a pixel, averaged with their moments. Five a-trous passes guided by depth, normal and the noise,
each worked from a tile of the picture in a workgroup's shared memory, as [Lesson 57](lesson:57#step-2) taught (Steps 2,
3 and 14 there). Beside the colour the passes carry four **sparks**, whose spread after five passes, a footprint, shows
where a pixel's value came from (Step 17). A ring around each, drawn with 4 samples a pixel and resolved, as
[Lesson 45](lesson:45#step-5)
taught (Steps 5, 13 and 15 there), marks how far the passes would reach with no guide. Three panels, 768 by
256: the average over time with a dot at each spark, the [[filtered]] picture, and the footprints.

@image 152-reference-a.png,152-reference-b.png The two finished apps, as `RunApps` captures them: App A, 1280 by 256, after 12 frames, and App B, 768 by 256, after 8.

## Step 6 · Measured: other seeds, and what each mistake looks like {background}

A check of a noisy picture is a range, and a range must hold for any correct app, not only for one stream of random
numbers. Both apps take a `--seed`. Each finished app was built once against the course's [[reference]] framework and
run as `RunApps` runs it with the seeds 1 to 10, each region check read as `RunApps` reads it. Every run is in
`renders/seeds.out`, each value with its check's range:

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, 11 of 11 and 6 of 6. Two of App A's checks came out the same for every
seed, 0.3949 and 0.7333: a history's length depends on where the camera was, not on the random numbers. The widest spread is App B's lit footprint, 0.2956 to 0.3608, since a footprint is drawn by noisy
weights.

@details Deeper: each check's values over the ten seeds
App A:

- the average's grain 0.0220 to 0.0230 (at most 0.035);
- the guided floor's 0.0093 to 0.0102 (at most 0.013);
- the shadow under the green ball 0.1202 to 0.1321 (0.06 to 0.18);
- the short history's grain 0.0760 to 0.0904 (at most 0.13);
- the floor's brightness 0.3584 to 0.3592 (0.30 to 0.42);
- Lesson 151's shadow 0.3870 to 0.3917 (0.36 to 0.45);
- the red ball's grain 0.0093 to 0.0116 (at most 0.017);
- the green ball's underside 0.1112 to 0.1150 (0.05 to 0.18);
- the green trail's place 0.4584 to 0.4637 (0.40 to 0.55).

App B:

- the shadow's grain 0.0251 to 0.0280 (at most 0.032);
- the lit floor 0.4668 to 0.4696 (0.40 to 0.55);
- the lit footprint 0.2956 to 0.3608 (0.26 to 0.42);
- the shadow's footprint 0.0566 to 0.0735 and the teal ball's 0.0451 to 0.0654 (each at most 0.10).

The rings' pixel check reads no region, so `seeds.out` does not list it.
@end

Then each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. The framework's own messenger reported a mistake and
let the call go on. Each mistake is a patch in `renders/variants/`; what each run printed is in
`renders/appvariants.out`, with every region check's value, passing or not. App A has eleven picture checks, App B
six. A mistake here shows in one of two ways:

- **Stage 4** stops: the validation layer reports an error while the app runs (a21, a22, b12, b13 and b14).
- **Stage 5** fails some of the checks of the picture, and names them.

No run stopped at stage 3: neither spec names a shader instruction to look for. One run, a04, App A with the
brightness guide left out:

@terminal renders/appvariants.out 56-68

Four runs pass every check, and are wrong all the same: a02, a13, a15 and a20. Each is explained where its rule is, in
a By-hand answer of Step 10, 11, 12 or 13. The two boxes below hold the race and the stage-4 runs, and every run with
the lesson it belongs to.

@details Deeper: b07's race, and the runs stopped at stage 4
**b07 is a race.** Without the `barrier()`, an invocation may read a point of the tile that another has not written
yet: what it reads depends on the order lavapipe runs the 64 invocations in. Run here four times (once in
`renders/appvariants.out`, three more times in `renders/race.out`), it passed 2 of 6 checks {os|twice and 3 of 6 twice|once and 3 of 6 three times}.
The filtered panel's lit floor came out from {os|0.0029 to 0.3937|0.0000 to 0.0026}, where 0.4666 is right:

@terminal renders/race.out 1-9

**a21, b12, b13 and b14** are caught at stage 4, not in the picture. The layer reports the mistake at a dispatch or a
draw, and the framework's messenger lets the call go on. The app runs on, captures its last frame and ends with exit
code 1 on the count of errors. Every region's value in those four captures is the finished app's: lavapipe runs the
passes in order and keeps an image's bytes whatever its layout. **a22** is reported at `vkQueueSubmit2`, inside the
frame's `Submit`, which checks its call with `FRG_CHECK`. A report during the call comes back as an error, and the run
ends at its first frame. No capture is made (its output has no "Captured frame" line), so nothing is known of its
picture.
@end

@details Deeper: every run, by lesson
The topic is the lesson each mistake belongs to: this lesson's (152), or an older one the apps use. A run named a..
changes App A, b.. App B. The last column is the step whose By-hand answer says what the run showed; every check's value
in every run is in `renders/appvariants.out`.

| Run | Topic | The mistake | Where `RunApps` stops | Its By-hand answer |
|---|---|---|---|---|
| a01 | 152 | no accumulation: every frame replaces the history | stage 5, 9 of 11 | Step 10 |
| a02 | 152 | alpha without its floor of 0.2: a plain average | passes, 11 of 11 | Step 10 |
| a03 | 152 | the variance E[x^2] - E[x] | stage 5, 10 of 11 | Step 13 |
| a04 | 152 | the brightness guide left out | stage 5, 10 of 11 | Step 13 |
| a05 | 152 | the variance not carried from pass to pass | stage 5, 10 of 11 | Step 13 |
| a06 | 152 | the guide divides by the variance, not its root | stage 5, 10 of 11 | Step 13 |
| a07 | 152 | a history under 4 frames trusted | stage 5, 10 of 11 | Step 13 |
| a08 | 152 | the moments not averaged: this frame's alone | stage 5, 10 of 11 | Step 13 |
| a09 | 147 | no reprojection: the history at this pixel | stage 5, 9 of 11 | Step 11 |
| a10 | 147 | last frame's matrix not kept | stage 5, 9 of 11 | Step 11 |
| a11 | 147 | last frame's clip position not divided by w | stage 5, 7 of 11 | Step 11 |
| a12 | 147 | no depth test | stage 5, 9 of 11 | Step 11 |
| a13 | 147 | no off-screen test | passes, 11 of 11 | Step 11 |
| a14 | 147 | the depth test against this frame's depth | stage 5, 10 of 11 | Step 11 |
| a15 | 151 | the depth weight left out | passes, 11 of 11 | Step 12 |
| a16 | 151 | the normal weight left out | stage 5, 9 of 11 | Step 12 |
| a17 | 151 | the depth weight with a gradient of 0 | stage 5, 9 of 11 | Step 12 |
| a18 | 151 | the gaps not the plan's: taps 1 apart | stage 5, 10 of 11 | Step 12 |
| a19 | 151 | the sum not divided by the weights | stage 5, 7 of 11 | Step 12 |
| a20 | 151 | the guided panel read from ping: four passes | passes, 11 of 11 | Step 13 |
| a21 | 152 | no barrier between the trace and the [[filter]] | stage 4 | Step 12 |
| a22 | 152 | the history images never [[moved]] to `GENERAL` | stage 4 | Step 10 |
| b01 | 152 | the brightness guide left out | stage 5, 4 of 6 | Step 18 |
| b02 | 152 | the variance not carried | stage 5, 4 of 6 | Step 18 |
| b03 | 152 | the guide divides by the variance | stage 5, 4 of 6 | Step 18 |
| b04 | 152 | the moments not averaged | stage 5, 4 of 6 | Step 18 |
| b05 | 152 | the variance E[x^2] - E[x] | stage 5, 4 of 6 | Step 18 |
| b06 | 152 | the sparks summed but not divided by the weights | stage 5, 5 of 6 | Step 17 |
| b07 | 57 | no `barrier()` between loading the tile and reading it | stage 5, 2 or 3 of 6 (a race) | Step 16 |
| b08 | 57 | one point loaded an invocation: no halo | stage 5, 3 of 6 | Step 16 |
| b09 | 57 | the group's pixels taken as 8 x 8 neighbours | stage 5, 4 of 6 | Step 16 |
| b10 | 57 | the tile loaded from neighbouring pixels, not g apart | stage 5, 2 of 6 | Step 16 |
| b11 | 45 | the rings drawn with one sample, no resolve | stage 5, 5 of 6 | Step 19 |
| b12 | 45 | the pipeline made for one sample, the image of 4 | stage 4 | Step 19 |
| b13 | 45 | the resolved rings left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | Step 19 |
| b14 | 152 | no barrier between the scene and the first pass | stage 4 | Step 16 |
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, six files and eight {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/152a/Source/` (new) | `main.cpp`, `Denoised.hpp`, `Denoised.cpp`, `Shaders/trace.comp`, `Shaders/filter.comp`, `Shaders/show.comp` | 8 to 13 |
| `Apps/152b/Source/` (new) | `main.cpp`, `Footprints.hpp`, `Footprints.cpp`, `Shaders/scene.comp`, `Shaders/footprint.comp`, `Shaders/compose.comp`, `Shaders/ring.vert`, `Shaders/ring.frag` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its scene and camera, its numbers, its options,
its checks), and `expected.spec`, the checks. Each README gives the set's bindings, the uniform block and the push
constants: they are the contract between the shaders and their app. Each README also gives the order every random
number is drawn in, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37#step-21), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Both draw with compute shaders into a picture of their
own and blit it onto the target. Each app also uses older lessons:

- App A uses [Lesson 151](lesson:151#step-11): the plan's gaps (`PlanDenoiser`, Step 11), and the kernel and the two
  guides in GLSL (`ATrousWeight`, `DepthWeight` and `NormalWeight`, Steps 8 and 9). Its one pass
  (`ATrousIteration`, Step 10) runs as a dispatch. It also uses [Lesson 147](lesson:147#step-12)'s reprojection: last frame's pixel of a
  point through last frame's [[view]]-projection matrix, the off-screen test, and the depth test, 1% of last frame's
  depth.
- App B uses [Lesson 57](lesson:57#step-2): a tile in a workgroup's shared memory, its halo, and the `barrier()`
  between writing it and reading it. It also uses [Lesson 45](lesson:45#step-13): a sample count chosen with
  `ChooseSampleCount`, an image and a pipeline of 4 samples, and `MakeResolvingColorAttachment`'s resolve into one.

`RunApps.bat 152` runs App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 152a` runs only App A. Stage 3 has nothing to check here: neither spec names a shader
instruction. Run `RunApps.bat 152a` before writing anything:

@terminal sim/step-0.txt 1-5

An "Also required" line names what no run here changed: unless it says otherwise, it is checked only by reading.

From Step 8 on, "What you see now" shows what `RunApps` printed, which lists the checks that fail with their values.
Where a step's text gives the value of a check that passes, it was read from that step's picture as `RunApps` reads a
region (every value is in `renders/steps.out`).

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick sim=8}

App A's first form runs, with two options of its own and a device that can build acceleration structures and ask ray
queries from a compute shader. Until Step 9 draws, its frame clears the whole target to a dark grey:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 9 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
float step = 2.0f;                                                         // --step: degrees round, each frame
uint32_t seed = 152u;                                                      // --seed: mixed into every pixel's numbers
long stored = std::lround(0.1f * 255.f);                                   // 26: a check reads the grey as 26 / 255, 0.1020
```

**The contract.** The constructor declares the README's two options, with the defaults above; `Setup` runs one step,
`"device"`. Each frame clears `whole` of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

`main.cpp` hands the class to `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21). `AddOption` names an
option without its dashes, a line of help and the member it is read into ([Lesson 37](lesson:37#step-17), Step 17);
`step_` is a `float`, since degrees need not be whole. The device is the one Lesson 146's App A made
([Lesson 146](lesson:146#step-9), Step 9 there): a `DeviceFeatureSet` with `ComputeOperations()`, the README's three
extensions and its three features, made with `CreateDevice`. A GPU without one of the six is not chosen. Lesson 126
measured a device without `rayQuery`: the layer reports at the shader's module and stage 4 stops
([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The target is in `UNDEFINED` at the start of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
takes it to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be
VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL",
`VUID-vkCmdClearColorImage-imageLayout-01394`, registry 1.4.357). After the clear it goes to `FinalLayout()`, the
layout the framework reads it from.

**Also required.** The class `Apps::Denoised`, final, derived from `FRG::Framework::App`, in `Source/Denoised.hpp`
and `Source/Denoised.cpp`, `main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of
`Source/`). One `Submit` a frame. A step that fails ends `Setup` with its error, which `RunSteps` logs
([Lesson 37](lesson:37#step-11), Step 11).

**Write** `main.cpp`, `Denoised.hpp` and `Denoised.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into `CreateDevice`.
@end

@mine

@seen Every stage runs, and the grey frame is checked: 6 of 11, by accident. A grey has no grain, so the four grain checks pass, and its 0.1020 lies inside the ranges of the two dark regions under the green ball. The floor's brightness, 0.1020, is far below its range.

## Step 9 · The scene, the picture, and one sample a pixel {think sim=9}

App A draws its first picture: one path-traced sample a pixel, the same in all five panels for now. `Setup` gains
three steps, `"scene"`, `"images"` and `"pipelines"`; `trace.comp`, new, traces the camera's ray and the sample's two
rays. The numbers the shader and the app share, for the frame the checks read:

```
uint32_t cameraBytes = 3u * 64u + 16u + 4u * 4u;      // 224: three mat4, the eye's vec4, four uint, in std140
uint32_t frameOffset = 3u * 64u + 16u;                // 208: where the uint `frame` starts in the block
float angle = glm::radians(11.f * 2.f);               // frame 11, the 12th, the one the checks read: 22 degrees round
glm::vec3 eye{5.5f * std::sin(angle), 2.8f, 5.5f * std::cos(angle)};   // (2.060, 2.8, 5.100)
Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1: one panel
```

**The contract.** `Setup` builds the README's scene into one top level, makes the picture and the camera's buffer,
and the set, the groups and the pipeline of `trace.comp`. Each frame writes the camera, dispatches, and blits the
picture onto the target.

**The scene, as Lesson 146's App A made one** ([Lesson 146](lesson:146#step-10), Step 10): two bottom levels,
`Common::MakePlane(40, 1)` and `Common::MakeSphere(1, 64, 32)`. Four [[instances]]: the floor with custom
index 0, and the ball scaled and placed three times, custom indices 1 to 3. The custom index tells the shader what a
ray met: a ball's normal comes from its centre, found by that index.

**The camera block, std140.** std140 is GLSL's fixed [[layout]] of a uniform block: a `mat4` takes 64 bytes, a `vec4`
16, a `uint` 4. The whole block is written now; what is not used yet is read from Step 10 on.

**One sample, two rays more.** The camera's ray finds the point. One point drawn on the lamp lights it if a shadow ray
reaches it; one direction drawn by the cosine lights it with the sky if a ray along it meets nothing. The README gives
both formulas. Each pixel's numbers come from `PixelRng(x, y, size, frame + 65536 x seed)`
([Lesson 139](lesson:139#step-10), Step 10), new every frame, two for the lamp and then two for the sky; its rays start
at `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8). Each pixel's sample is right on average, and
noisy; Steps 10 to 13 remove the noise.

@details Deeper: the camera block's members, and the sample's two formulas
The block holds this frame's [[view]]-projection matrix, its inverse for the rays, last frame's (for Step 11), and the
eye. Then come four `uint`s: the frame, the seed, whether there is a last frame (Step 10), and padding.

The lamp, a 1.2 by 1.2 square facing down: `albedo / pi x radiance x cos(here) x l.y x 1.2^2 / d^2`, Lesson 140's light
sample ([Lesson 140](lesson:140#step-13), Step 13 there), the lamp's cosine being `l.y` because it faces down. The sky:
`albedo x sky`, since for a direction drawn by the cosine the cosine and the 1 / pi cancel
([Lesson 135](lesson:135#step-11), Step 11 there). No trace here checks the two formulas; the checks' ranges were
measured with them, and seeds 1 to 10 passed (Step 6).
@end

**Five panels, one [[view]].** The picture is five squares side by side, and one invocation a pixel of one square:
`DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) of one panel in groups of 8 x 8. For now each invocation writes
its sample in all five. With `--window` the target is a swapchain's image, which has no storage usage
([Lesson 37](lesson:37#step-16), Step 16). So the shader writes the picture, an image of the app's own, in `GENERAL`.
Then `vkCmdBlitImage` copies it onto the target pixel for pixel, `VK_FILTER_NEAREST`.

@byhand
Q: A ray meets custom index 2. What did it meet, and where is its normal taken from?
A: The green ball, centre (0.9, 0.5, -0.7), radius 0.5, albedo (0.25, 0.70, 0.30): the normal is the point less that centre, normalised.
Q: How many invocations does the dispatch run, and how many pixels of the picture do they write for now?
A: 32 x 32 groups of 64: 65,536 invocations, one a pixel of a 256 by 256 panel. Each writes 5, one in each panel: 327,680, the whole 1280 by 256 picture.
Q: The app's `Camera` struct with `frame` one `uint` later, at byte 212, while the shader's block keeps it at 208?
A: The app's seed then sits at 216 and its `hasHistory` at 220. The shader reads at 208 whatever the app put there instead of the frame's index. Its seed, at 212, is the app's frame index. Its `hasHistory`, at 216, is the app's seed (1 to 10, never 0), so it uses a history from frame 0. Every pixel's stream changes, and the checks' ranges were measured with the README's. No run here made that change: checked only by reading, which is why a `static_assert` holds the struct at 224 bytes.

**Also required.** The README's scene numbers (the balls, the lamp, the sky, the albedos), its camera and the order of
the four numbers. Every check's range was measured with them, and seeds 1 to 10 passed (Step 6). A `static_assert`
that `Denoised::Camera` is 224 bytes. A target whose width is not five times its height ends `Setup` with
`InvalidArgument`. A mesh `ValidateTriangles` refuses, or a build that fails, ends it with its error. A dispatch the
device cannot take (`ValidateDispatch`) ends it with `NotSupported`.

**Write** the three steps of `Setup` with the members they fill; the struct `Camera`; the frame, from the camera's write
to the blit. In `trace.comp`: the README's first lines and numbers, Lesson 139's `PixelRng` with what it calls, Lesson
129's `OffsetRayOrigin`, one ray query that returns the custom index met (or -1) and the distance, and `main`.

@details Need a reminder? glm::radians, and the angles C++ takes
`std::sin` and `std::cos` take radians, and so does `Common::Perspective` for its field of [[view]].
`glm::radians(22.f)` turns 22 degrees into 0.384 radians. Both the camera's angle and its 50 degrees need it.
@end

@nudge
Lesson 146's App A built a scene of a floor and balls the same way. Which part of its `BuildScene` can you copy as it
is?

@nudge
Which layout must the picture be in while the shader writes it, and which while the blit reads it?

@mine

@seen The scene appears, one sample a pixel, the same in all five panels: grainy everywhere, the near floor's grain 0.0604; the shadows soft and speckled, the sky blue above the far floor. 5 of 11: the floor's brightness, 0.3589, and four regions that one noisy frame happens to fall inside, two of the three history checks among them: those two fail again in Step 10 and are right from Step 11. Every grain check fails, and "The floor keeps its history" waits for Step 10.

## Step 10 · The history: an average, its moments, at the same pixel for now {think sim=10}

Each pixel now keeps a history: the average of its samples, the moments (the mean of their brightness and of its
square), how many frames the average holds, and the guides, its depth and normal. All five are kept twice, part 0 and
part 1: frame f writes part `f % 2` and reads the other, which frame f - 1 wrote. For now last frame's history is read
at the same pixel. `show.comp`, new, draws panel 2, the average, and panel 5, the history's length; panels 3 and 4 show
the average too, until the [[filters]] exist.

**The maths, whole.** With n frames already in the history, this frame's sample counts `alpha = max(1 / (n + 1), 0.2)`:
`mean = mean + alpha x (x - mean)`, which is GLSL's `mix(mean, x, alpha)`. For n from 0 to 4 that is 1 / (n + 1), a
plain mean of the frames so far. From n = 4 on it is 0.2, the floor of Step 1, so a history can follow a change.
The moments are averaged the same way: the mean of b and the mean of b^2, b the sample's brightness, `0.2126 r +
0.7152 g + 0.0722 b`; Step 13 turns them into the variance, `E[b^2] - E[b]^2`. A pixel with no history (n = 0) starts
from its sample: the average is `x`, the moments `(b, b^2)`. The history's length becomes n + 1.

One pixel of grey floor through three frames (a grey's brightness is the grey itself, since the three weights add up
to 1):

```
float x0 = 0.40f, x1 = 0.10f, x2 = 0.25f;               // one pixel's samples in frames 0, 1 and 2, all grey: b = x
float mean = x0, m2 = x0 * x0;                         // frame 0, n = 0: from the sample; the length becomes 1
float alpha1 = std::max(1.f / (1 + 1), 0.2f);          // frame 1, n = 1: 0.5
mean = mean + alpha1 * (x1 - mean);                    // 0.25: the plain mean of 0.40 and 0.10
m2 = m2 + alpha1 * (x1 * x1 - m2);                     // 0.085: the plain mean of 0.16 and 0.01
float alpha2 = std::max(1.f / (2 + 1), 0.2f);          // frame 2, n = 2: 0.333
mean = mean + alpha2 * (x2 - mean);                    // 0.25: the mean of all three
m2 = m2 + alpha2 * (x2 * x2 - m2);                     // 0.0775: the mean of their squares
float variance = m2 - mean * mean;                     // 0.015: how far one sample strays, squared
```

**The images are the plan's.** `PlanDenoiser` ([Lesson 151](lesson:151#step-11), Step 11) of one panel and 5 passes
gives the gaps and the formats. They are a history `RGBA16F`, moments `RG32F`, a length `R16_UINT`, guides depth
`R32F` and normal `RG16` (the README's `R16G16_SNORM`), and a ping-pong pair:

```
PathTracing::DenoiserPlan plan = PathTracing::PlanDenoiser({256u, 256u}, 5u);   // one panel, five passes
uint32_t lastGap = plan.stepWidths[plan.iterations - 1u];                        // 16: the gaps are 1, 2, 4, 8, 16
uint64_t perPixel = plan.totalBytes / (256u * 256u);                             // 42 bytes: 2752512 in all
```

The app keeps two of each of a frame's kinds, a ping-pong pair from Step 12 and a second pair from Step 13. The normal
goes in two numbers, as Lesson 97's octahedral pair ([Lesson 97](lesson:97#step-5), Step 5 there). Set k binds part k
as "this frame's" (bindings 3 to 7) and the other part as "last frame's" (8 to 12); frame f binds set `f % 2`.

**The images keep what they hold.** They go to `GENERAL` once, on frame 0, never from `UNDEFINED` again, which would
let their contents go. A barrier at the start of every frame orders last frame's writes before this frame's reads. One
after the trace orders its writes before `show.comp` reads them. Both are `RecordMemoryBarrier`
([Lesson 26](lesson:26#step-25), Step 25), from the compute shader's storage writes to its storage reads and writes.

**The sky has no history.** A pixel that meets nothing stores the sky's colour, moments 0, length 0 and depth 0: no
[[surface]] has a depth of 0, so nothing ever takes it as its history (Step 11's depth test).

@question 0.333 0.001
**The third frame.** A pixel's history holds 2 frames. What does this frame's sample count?
@hint
n is the frames already in the history.
@worked
`max(1 / (2 + 1), 0.2) = 0.333`: a plain mean of three.
@end

@question 0.4 0.001
**A long history.** A pixel's history holds 9 frames and averages 0.30; this frame's sample is 0.80. What is the new
average?
@hint
From n = 4 on, alpha is the floor.
@worked
`alpha = max(1 / 10, 0.2) = 0.2`, so `0.30 + 0.2 x (0.80 - 0.30) = 0.40`. A plain mean of ten would give 0.35.
@end

@question 0.01 0.0001
**The moments' variance.** A pixel's moments are 0.30 and 0.10: the mean brightness and the mean square. What is its
variance?
@hint
`E[b^2] - E[b]^2`.
@worked
`0.10 - 0.30 x 0.30 = 0.01`: its samples stray from their mean by about 0.1.
@end

@question 4 0
**The length stored.** A pixel of floor seen in every frame from frame 0. What length does frame 3 store?
@hint
Frame 0 stores 1.
@worked
4: frame 3 reads n = 3 and stores n + 1.
@end

**Write** in `trace.comp`:

- last frame's five images and this frame's, at the README's bindings (last frame's normal is bound but not read);
- `OctEncode` (Lesson 97's) and the brightness;
- after the sample, panel 1 only;
- the depth, the w of this frame's clip position, and the normal, encoded;
- n, last frame's length at the same pixel when `hasHistory` is 1, else 0;
- the average and the moments as above;
- the length n + 1, at most 65,535, the largest an `R16_UINT` holds;
- the sky's five values.

`show.comp`, new: panel 2 the history, panels 3 and 4 the history for now,
panel 5 the length over 10, at most 1, on the README's ramp. In the app: the plan and the ten images, `hasHistory` (0
on frame 0, 1 after), the two sets, the barriers, `show`'s pipeline and its dispatch. Its edge cases: frame 0 has no
last frame; the first frame of a pixel's history starts from its sample; alpha never below 0.2; the images [[moved]] to
`GENERAL` on frame 0 only.

@byhand
Q: Alpha 1, every frame replacing the history?
A: No accumulation: "Averaging over time leaves less grain" fails, the average's grain 0.0604, one frame's (Step 6, run a01, 9 of 11).
Q: Alpha without its floor, a plain mean of every frame?
A: Every check passed, the average's grain 0.0199, less than the finished app's 0.0222 (run a02): 12 frames of a still floor are averaged best plainly. The floor lets a history follow a change, a light switched on, a [[surface]] that [[moves]], and no check here makes one: checked only by reading.
Q: The images never [[moved]] to `GENERAL`?
A: Stage 4: at `vkQueueSubmit2`, inside `Submit`, layer 1.4.357 reports that the command buffer expects each history image "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED". The run ends at its first frame with no capture (run a22).
Q: No barrier at the start of the frame?
A: Not measured in this app. Last frame's passes wrote what this frame's trace reads; Lesson 148 measured its own App A without it, and every check passed ([Lesson 148](lesson:148#step-6), Step 6, its run a15). Checked only by reading.

@details Need a reminder? std::max of two floats
`std::max(a, b)` gives the larger. Both must be the same type: `std::max(1.f / 3, 0.2f)` compiles, `std::max(1.0 / 3,
0.2f)` does not, since `1.0 / 3` is a `double`.
@end

@nudge
Frame f writes part `f % 2`. Which part does it read last frame's history from, and which set binds them that way?

@nudge
What must the shader store for a pixel that meets nothing, so that no later frame takes it as a history?

@mine

@seen Panel 2 is smoother, and smeared: each pixel averages what its own pixel saw while the camera turned, not its own [[surface]], so every ball drags a blur behind it, a green trail behind the green ball; and the history panel is gold nearly everywhere, the floor the red ball uncovered too, 0.7333. 5 of 11: the average's grain, 0.0214, passes; the trail's region, 0.5541, and the uncovered floor's history fail.

## Step 11 · Reprojection: the same surface, not the same pixel {think sim=11}

`trace.comp` finds last frame's history where last frame's camera put the point, as Lesson 147 did, and takes it only
when last frame saw the same [[surface]] there. `ExecuteIteration` sends last frame's [[view]]-projection matrix, and
keeps this frame's for the next. A floor point that frame 1 sees in pixel (123, 206), followed back into frame 0:

```
glm::mat4 projection = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f);
glm::mat4 previous = projection * Common::LookAt({0.f, 2.8f, 5.5f}, {0.f, 0.5f, 0.f});   // frame 0's camera
glm::vec4 last = previous * glm::vec4{0.f, 0.f, 2.f, 1.f};          // the point (0, 0, 2) in frame 0's clip space
glm::vec2 at = (glm::vec2(last) / last.w * 0.5f + 0.5f) * 256.f;    // (128.0, 206.5)
glm::ivec2 from{glm::floor(at)};                                    // (128, 206): last frame's pixel
float stored = 4.3101f;                                             // the depth frame 0 stored at (128, 206)
bool same = std::abs(stored - last.w) <= 0.01f * last.w;            // true: last.w is 4.3093, 0.0008 away
```

**The contract.** `trace.comp` reads last frame's length, average and moments at `from` only when:

- there is a last frame;
- `from` lies inside the panel;
- the depth stored there is within 1% of `last.w`.

Otherwise n is 0. Frame 0 sends its own matrix as last frame's; every frame keeps its matrix for the next.

**Where was this point last frame?** Last frame's matrix takes the point to last frame's clip position; divided by its
w and [[moved]] from -1..1 to 0..size, it is last frame's pixel, rounded down ([Lesson 147](lesson:147#step-12), Step 12
there). The camera turned 2 degrees, and the point [[moved]] 5 pixels across the picture.

**Two tests, in this order.** Off screen first: a point last frame did not see within the picture has nothing to read,
and the test comes before any read. Then hidden: last frame's pixel may have seen something else, a ball in front. The
depth stored there must be within 1% of the point's depth in last frame's [[view]], the w of that same clip position
([Lesson 147](lesson:147#step-13), Step 13 there). Frame 0 stored 4.3101 at (128, 206), since that pixel's ray met the
floor at (0.008, 0, 1.999), next to the point: the same [[surface]]. Floor a ball uncovered this frame fails the test,
and starts again.

@byhand
Q: No reprojection: the history read at the same pixel, as in Step 10?
A: The floor the red ball uncovered keeps the ball's history, 0.6398 on the history panel, and the shadow under the green ball fills, 0.2380 (Step 6, run a09, 9 of 11).
Q: Last frame's matrix not kept: this frame's sent as last frame's?
A: `from` is the pixel itself, as with no reprojection: 0.6430 and 0.2381 (run a10, 9 of 11).
Q: Last frame's clip position not divided by w?
A: No pixel finds its history: "The floor keeps its history" fails, 0.2405, and the average is as grainy as one frame, 0.0604 (run a11, 7 of 11).
Q: No depth test?
A: The floor a ball uncovered takes the ball's history: a green trail follows the green ball, 0.3431, and the uncovered floor's history is full, 0.7333 (run a12, 9 of 11).
Q: The depth test against this frame's depth, not `last.w`?
A: "The floor keeps its history" fails, 0.7105 (run a14, 10 of 11). Why, checked only by reading: the camera moved, so a point's depth in this frame's view is not its depth in last frame's, and far from the eye the two differ by more than 1%.
Q: No off-screen test?
A: Every check's value came out the finished app's (run a13): whatever lavapipe returned for a read outside last frame's images did no harm here. Vulkan promises nothing for such a read without robustness features, so the test is what makes it safe. Checked only by reading.

**Write** last frame's matrix, kept in the app and written to the camera's `previousViewProjection`, and in
`trace.comp` last frame's clip position, `from`, and the two tests before n is read.

@details Need a reminder? glm::floor and glm::ivec2
`glm::floor(v)` rounds each part of a `glm::vec2` down: (128.4, -0.3) becomes (128, -1). `glm::ivec2{v}` then keeps
the whole numbers. GLSL's `floor` and `ivec2` do the same, so a point just off the left edge gets -1, which the
off-screen test refuses.
@end

@nudge
Lesson 147's App A, Steps 12 and 13, did the same with other names. Which of its two tests must come first, and why?

@mine

@seen The trails are gone: each pixel's history follows its [[surface]], and the history panel shows dark crescents behind each ball, the floor the turn uncovered, 0.3949, and a dark edge where the picture's left side came into [[view]]. 7 of 11: the history checks pass. The [[filter]] checks wait for Steps 12 and 13.

## Step 12 · Lesson 151's filter, as five dispatches {think sim=12}

`filter.comp`, new: one a-trous pass of Lesson 151, in GLSL, guided by depth and normal, from one image of a ping-pong
pair into the other. The app makes the pair, "plain ping" and "plain pong" (bindings 13 and 14), and dispatches the
pass five times a frame with the plan's gaps, a barrier after each. `trace.comp` writes the average into plain ping;
`show.comp` draws plain pong, where five passes end, in panel 3. The weights of one pass:

```
float k[5] = {1.f / 16, 1.f / 4, 3.f / 8, 1.f / 4, 1.f / 16};   // Lesson 151's B3-spline, for dx or dy from -2 to 2
float centre = k[2] * k[2];                                    // 0.1406: the tap on the pixel itself
float corner = k[0] * k[0];                                    // 0.0039: two gaps away across and down
float depth = PathTracing::DepthWeight(5.0f, 5.06f, 0.02f, 2.f * 4.f, 1.f);   // 0.687: 0.06 deeper, 2 taps of gap 4
float normal = std::pow(0.99f, 128.f);                         // 0.276: normals 8.1 degrees apart
int reach = 2 * (1 + 2 + 4 + 8 + 16);                          // 62: five passes reach 62 pixels each way, 125 across
```

**The contract.** One pass writes, for each pixel off the sky, the sum of its taps' colours each times its weight,
over the sum of the weights used; the sky is copied. The app runs it five times a frame with the plan's gaps.

**One pass, Lesson 151's** (`ATrousIteration`, [Lesson 151](lesson:151#step-10), Step 10): the 25 taps
`p + (dx, dy) x gap`. Each is weighed by the B3-spline's `k[dx + 2] x k[dy + 2]` (Step 8 there) times the two guides
(Step 9 there), `DepthWeight` with sigmaDepth 1 and `NormalWeight`, `max(0, n_p . n_q)^128`. A tap outside the panel
or on the sky (depth 0) is skipped, so the weights used no longer add up to 1: the sum is divided by them.

**The depth weight wants a gradient.** How much depth changes from one pixel to the next on this [[surface]]. Across,
the smaller of the changes to the left and to the right, so that a neighbour on another [[surface]] does not
count as a slope. Down, the same. The gradient is the larger of the two. A pixel whose left neighbour is 0.020 deeper
and whose right neighbour is a ball 0.900 nearer has 0.020 across. A tap `|(dx, dy)| x gap` away may then differ by
that many gradients before it counts for less. 2 taps of gap 4 are 8 pixels away, and 0.06 deeper is 0.375 of
8 x 0.02, a weight of exp(-0.375).

**Ping and pong take turns.** Pass i reads plain ping and writes plain pong when i is even, the other way round when it
is odd; after five passes the result is in plain pong. The pass's index and its gap come as push constants,
`Denoised::FilterPass`, 8 bytes for now.

**What it cannot see.** Depth and normal stop the blur at a ball's edge. A shadow lies on the flat floor, at the same
depth as the lit floor beside it. Five passes reaching 125 pixels across pour the light into it. Panel 3 shows
that; Step 13 stops it.

@byhand
Q: Taps 1 apart in every pass, not the plan's gaps?
A: Five passes reach 10 pixels each way, and Lesson 151's [[filter]] keeps the shadow: "Lesson 151's [[filter]], reaching 125 pixels, blurs the green ball's shadow away" fails, 0.2543 (Step 6, run a18, 10 of 11).
Q: The sum not divided by the weights?
A: Every pixel comes out darker, by however much its weights fell short of 1: the floor 0.0060, and "[[Filtering]] keeps the floor's brightness" fails (run a19, 7 of 11).
Q: A gradient of 0?
A: Every tap at another depth counts nothing, and the red ball's side stays grainy: 0.0247, "Lesson 151's [[filter]] smooths the red ball" fails (run a17, 9 of 11).
Q: The normal weight left out?
A: The lit floor is poured onto the green ball's underside, 0.2741 (run a16, 9 of 11).
Q: The depth weight left out?
A: Every check passed, Lesson 151's shadow 0.4082 where 0.3890 is the finished app's (run a15): across a ball's edge the normals differ too, and the normal weight refuses those taps. Checked only by reading.
Q: No barrier between the trace and the first pass?
A: Stage 4: the layer reports `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards at `vkCmdDispatch` (run a21); every region of its capture has the finished app's value, so only the layer can tell.

**Also required.** `Denoised::FilterPass` in the README's order, the iteration then the gap. A barrier after every
pass. The sky skipped by its depth of 0, both the pixel and its taps. Only the barrier after the trace was left out in
a run (a21).

**Write** in `filter.comp`:

- the README's first lines, the depth, the normal and the pair;
- the push constants;
- the B3-spline, `OctDecode` (Lesson 97's), `DepthWeight` and `NormalWeight` (Lesson 151's), and the gradient;
- `main`, which reads and writes the pair by the pass's parity.

In the app: the pair and its two bindings, the struct `FilterPass`,
the pipeline with its push constants, and the five passes after the trace's barrier. `trace.comp` writes plain ping;
`show.comp` reads plain pong.

@details Need a reminder? std::pow
`std::pow(x, y)` is x to the power y: `std::pow(0.99f, 128.f)` multiplies 0.99 by itself 128 times. GLSL's `pow` is
the same, defined only for x of 0 or more, which `max(0, ...)` makes sure of.
@end

@nudge
Lesson 151's `DepthWeight` takes a sigma; here it is 1. What does it divide the depth difference by?

@nudge
Which image of the pair does pass 3 read, and which does it write?

@mine

@seen Panel 3 is smooth: the red ball's side, 0.0255 in Step 11's panel 3, is 0.0103; the balls' edges sharp, and the shadows washed into the lit floor, the green ball's 0.3890. 9 of 11. Panel 4 still shows the average: its floor's grain, 0.0222, and the short history's, 0.1838, wait for Step 13.

## Step 13 · The noise as a guide {think sim=13}

The second [[filter]]: the same five passes on a second pair, ping and pong (bindings 15 and 16). It adds a third
weight, the brightness guide of Step 2. The variance is carried from pass to pass in alpha, the colour's fourth
channel (not Step 10's blend factor). `trace.comp` gives each pixel's variance to both pairs, in alpha. `FilterPass`
gains `byNoise`: 0 for Lesson 151's [[filter]], 1 for this one. Panel 4 shows pong.

**The maths, whole.** A pixel's variance is that of one sample, `max(E[b^2] - E[b]^2, 0)`, from the moments Step 10
averages (Step 1). A history of fewer than 4 frames cannot tell yet: one frame's moments give 0, two or three a rough
figure. Such a pixel would refuse every tap, so floor just uncovered would stay grainy. Its variance is taken as 1:
the brightness guide steps aside, and depth and normal alone guide the [[filter]] there. Part 1's pass 1 also averaged
the variance over 3 x 3 (Step 1); these apps do not.

The guide: a tap whose brightness differs from this pixel's by more than its noise explains counts for little, its
weight times `exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4))`, b the brightness of this pass's input and
variance_p this pixel's alpha. The shadow under a ball is darker than the lit floor by far more than the noise: the lit
floor is refused.

```
float bP = 0.30f, bQ = 0.45f;                            // this pixel's brightness, and a tap's, 0.15 brighter
float variance = 0.0025f;                                // this pixel's: its samples stray by about 0.05
float explained = 4.f * std::sqrt(variance) + 1e-4f;     // 0.2001: the difference its noise explains
float weight = std::exp(-std::abs(bP - bQ) / explained); // 0.473: the tap counts about half
```

Each pass says how noisy it left the picture. The variance of a weighted mean is the sum of the squared weights times
the variances, over the square of the weights' sum. Written in alpha, the next, wider pass compares against the noise
that is left (Step 3 measured it shrink):

```
float w[4] = {0.4f, 0.3f, 0.2f, 0.1f};                   // four taps' weights; each tap's variance is 0.01
float sum = w[0] + w[1] + w[2] + w[3];                   // 1
float squares = w[0] * w[0] + w[1] * w[1] + w[2] * w[2] + w[3] * w[3];   // 0.30
float carried = squares * 0.01f / (sum * sum);           // 0.003: the mean is less noisy than one tap's 0.01
```

One shader, two [[filters]]: the push constant `byNoise` picks the pair and whether the third weight is used, so the two
panels differ by that weight alone.

@question 0.0025 0.0001
**From the moments.** A pixel's history holds 8 frames, its moments 0.30 and 0.0925. What variance goes into alpha?
@hint
The mean square less the square of the mean, at least 0.
@worked
`0.0925 - 0.30 x 0.30 = 0.0025`.
@end

@question 0.473 0.001
**One tap.** That pixel, brightness 0.30, and a tap of brightness 0.45. What is the tap's brightness weight?
@hint
4 times the root of the variance, plus 1e-4, is what the noise explains.
@worked
`exp(-0.15 / (4 x 0.05 + 1e-4)) = exp(-0.7496) = 0.473`, the first trace above.
@end

@question 0.951 0.001
**A short history.** A pixel whose history holds 3 frames, and a tap 0.2 brighter. What is the brightness weight?
@hint
Below 4 frames the variance is taken as 1.
@worked
`exp(-0.2 / (4 x 1 + 1e-4)) = 0.951`: the guide nearly steps aside.
@end

@question 0.00625 0.00001
**Carried.** A pass with two taps, weights 0.6 and 0.2, each of variance 0.01. What variance does it write?
@hint
The sum of `w^2 x variance` over the square of the weights' sum.
@worked
`(0.36 + 0.04) x 0.01 / 0.8^2 = 0.004 / 0.64 = 0.00625`.
@end

@question 0 0.001
**Not the root.** The first tap again, but the guide divides by `4 x variance + 1e-4`. What is its weight?
@hint
4 x 0.0025 is 0.01: much less than the difference.
@worked
`exp(-0.15 / 0.0101)`, about 3.5e-7: 0 to three decimals. A variance below 1 is smaller than its root, so the guide
expects less noise than there is.
@end

**Write** in `trace.comp`:

- ping at 15;
- the sky writes its colour there too, variance 0;
- the variance, 1 when the length stored (n + 1) is below 4, else the larger of 0 and the mean square less the square
  of the mean;
- the average and the variance into plain ping and ping.

In `filter.comp`:

- ping and pong, `byNoise`, the brightness and its weight;
- the pair chosen by `byNoise`, then the image by the parity;
- with `byNoise` 1, each tap's weight times the brightness weight, from this pixel's and the tap's brightness and this
  pixel's variance;
- the carried variance into alpha, in both [[filters]].

In the app: ping and pong, `byNoise` in `FilterPass` after `gap` (12 bytes now), the
passes in two loops, `byNoise` 0 then 1. `show.comp`: pong into panel 4. Its edge cases: a variance below 0 never
reaches the root; a pixel with no noise divides by 1e-4, not 0; the sky's taps are skipped as before.

@byhand
Q: The variance `m2 - m1`, a square missing?
A: Where the brightness is below 1, `m2` is below `m1`, and the `max` with 0 makes the variance 0. The guide refuses every tap that differs, and "The noise-guided [[filter]] smooths the floor" fails, 0.0222 (Step 6, run a03, 10 of 11).
Q: The moments not averaged: this frame's alone?
A: The variance of one sample, `b^2 - b^2`, is 0: the same, 0.0222 (run a08, 10 of 11).
Q: The brightness guide left out?
A: The lit floor is poured into the shadow under the green ball, 0.3668, as in Lesson 151's panel (run a04, 10 of 11).
Q: The variance not carried: each pass passing on what it read?
A: Later, wider passes forgive differences the noise no longer explains: the shadow 0.2880 (run a05, 10 of 11).
Q: Dividing by the variance, not its root?
A: Too strict: the floor's grain 0.0160 (run a06, 10 of 11).
Q: A history under 4 frames trusted?
A: The floor the green ball uncovered stays grainy, 0.1751, and "A short history is filtered too" fails (run a07, 10 of 11).
Q: Panel 4 read from ping, after four passes?
A: Every check passed, the short history's grain 0.0875 (run a20): no check here tells four passes from five. Checked only by reading.

@nudge
A pass now reads one of four images. Which question picks it first?

@nudge
The variance's sum uses the weight after the brightness weight. Whose variance does the brightness weight read, and
whose does the sum read?

@mine

@seen All five stages pass, 11 of 11: App A is done. Panel 4 keeps the shadow under the green ball dark, 0.1231, where panel 3 washed it out, and its floor's grain is 0.0092, against the average's 0.0222.

## Step 14 · App B: the app, its option, and a device {quick sim=14}

App B's first form runs, as App A's did at Step 8: the class and `main`, one option, a device for compute, and the grey
frame.

**The contract.** The constructor declares the README's one option, `--seed`, 152. `Setup` runs one step,
`"device"`, with `ComputeOperations()` and nothing more asked; the frame is App A's at Step 8, the grey clear.

App B works out its scene in the shader, with no acceleration structure, so its device asks for compute and nothing
more. A queue that can draw is asked for already: `DeviceFeatureSet` has `GraphicsOperations` on by default, and App B
needs it, for the blit onto the target and for Step 19's rings. The camera does not [[move]], so there is no step.

**Also required.** The class `Apps::Footprints`, final, in `Source/Footprints.hpp` and `Source/Footprints.cpp`,
`main.cpp` only running it (the README's names). The seed's default: the checks' ranges were measured with it, and
seeds 1 to 10 passed too (Step 6).

**Write** `main.cpp`, `Footprints.hpp` and `Footprints.cpp`: App A's Step 8, with App B's names, one option, and
`ComputeOperations()` alone.

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 6, by accident: a grey has no grain.

## Step 15 · The scene, its average, and the guides {think sim=15}

`scene.comp`, new: one sample a pixel of a floor and two balls under a square lamp and the sky, worked out in the
shader. It also writes the average over the frames so far, the moments, and the guides: the depth with its gradient
and the normal.
`compose.comp`, new: the average in all three panels, a white dot at each of the four sparks in the first. The ray
through the middle of the panel, pixel (128, 128), and the numbers the app writes:

```
glm::vec3 d{0.0016f, -0.7783f, -0.6279f};               // the ray through pixel (128, 128), worked as App A's
float t = -4.2f / d.y;                                  // 5.396: from the eye's height, 4.2, down to y = 0
glm::vec3 p = glm::vec3{0.f, 4.2f, 3.6f} + t * d;       // (0.009, 0, 0.212): the floor, no ball nearer
float alpha = 1.f / (7 + 1);                            // 0.125: frame 7, the last, counts an eighth
uint32_t frameOffset = 2u * 64u + 16u + 4u * 16u;       // 208: where each frame writes its index in the block
```

**The contract.** `scene.comp` writes each pixel's average and moments over the frames so far, its depth with its
gradient, and its normal; `compose.comp` writes the three panels. The app writes the [[view]] once, in `Setup`, and
each frame's index at its offset.

**No acceleration structure.** A floor at y = 0 and two balls. A ray meets the plane where its height reaches 0, as
above, and a ball where the quadratic of its distance to the centre has a root. The nearest wins. The sample is App
A's, a point on the lamp and a direction of the sky, each counted if nothing is in the way, with Lesson 139's
`PixelRng`. Rays start a thousandth off the [[surface]], along its normal.

**A still camera.** Each pixel's history is its own: the average and the moments are mixed by `1 / (frame + 1)`, a
plain mean of 8 frames, no reprojection.

**The gradient, exactly.** The ray through the next pixel across, and the next down, meets the plane tangent to this
point at a w of its own. The larger change from this pixel's w is the gradient, the slope the depth weight allows.
At pixel (128, 128) it is 0.0141. A ball's edge does not spoil it: it is the tangent plane's, not a neighbour's.

**The [[view]] is written once.** The camera, its inverse, the eye, the sparks and the seed do not change; each frame
writes only its index, at its offset in the block, and flushes. The block, std140: two `mat4`, the eye's `vec4`, four
`vec4` sparks, then the frame, the seed and two of padding, 224 bytes.

@byhand
Q: Frame 0: what does the average hold?
A: The sample itself: `1 / (0 + 1)` is 1.
Q: The spark at pixel (80, 175): what does its ray meet?
A: The floor at (-0.739, 0, 1.150), in the orange ball's shadow; its depth, the w, is 4.806.

**Also required.** The README's scene, lamp, sky and the order of the numbers drawn: the checks' ranges were measured
with them. The `static_assert` of 224 bytes. A width that is not three times the height ends `Setup` with
`InvalidArgument`.

**Write**:

- as steps of `Setup`, the images (the picture, average, moments, depth and normal, then the `View` and its buffer)
  and the pipelines (one set of six bindings, the groups, two compute pipelines);
- the struct `View` and the four sparks;
- the frame: the index written, the images to `GENERAL` on frame 0 only, the scene and compose passes with a barrier
  between, the blit as App A's.

`scene.comp` and `compose.comp`, as the README gives them.

@details Need a reminder? offsetof
`offsetof(View, frame)` is how many bytes into a `View` its member `frame` starts: 208 here. With a buffer's
`Write(bytes, offset)`, it writes that one member and leaves the rest of the block as it was.
@end

@nudge
App A's `trace.comp` has the sample. What takes the place of its `Trace`, and what does it return?

@nudge
Which members of the `View` change from frame to frame?

@mine

@seen The scene appears in all three panels: a floor and two balls from above, the lamp's light at the upper left, the balls' shadows soft and grainy, white dots at the four sparks in the first panel. 1 of 6: the lit floor's brightness, 0.4672. The shadow's grain, 0.0433, waits for the passes.

## Step 16 · Five passes, from tiles in shared memory {think sim=16}

`footprint.comp`, new: one a-trous pass guided by depth and normal, each workgroup working from a 12 x 12 tile in
shared memory. The app makes ping and pong (bindings 6 and 7), the pipeline with 8 bytes of push constants,
`FilterPass`, and dispatches five passes a frame, gaps 1 to 16, a barrier after each. `scene.comp` writes the average
into ping; `compose.comp` shows pong in panels 2 and 3.

**The maths, whole.** Every tap read from an image is 25 reads a pixel a pass, and neighbouring pixels read mostly the
same taps. A workgroup that loads them once into shared memory, and reads them from there, reads each from the image
once ([Lesson 57](lesson:57#step-2), Step 2 there: the tile and its halo). With gap g a pixel's taps are g apart. A
workgroup of 8 x 8 neighbouring pixels would need a tile of 8 + 4g each way. A workgroup of 8 x 8 pixels **g apart**
finds all their taps on one lattice of 12 x 12 points, 8 and a halo of 2 on every side, at every gap.

Workgroup `group` takes the lattice `group % g` and the block `group / g`: its pixels are `lattice + g x (block x 8 +
local)`, and its tile starts 2 gaps before them, at `lattice + g x (block x 8 - 2)`, point (i, j) of the tile being
that plus `g x (i, j)`. The panel is still 32 x 32 groups: at gap g there are g lattices each way, each of 32 / g
blocks. At gap 16 a block spans 8 x 16 = 128 pixels, so the panel's height must be a multiple of 128.

```
int gap = 4;                                            // the third pass
glm::ivec2 group{5, 0};                                 // a workgroup in the top row of the dispatch
glm::ivec2 lattice = group % gap;                       // (1, 0): columns 1, 5, 9, ...: one more than a multiple of 4
glm::ivec2 block = group / gap;                         // (1, 0): the second block of 8 on that lattice
glm::ivec2 first = lattice + gap * (block * 8 - 2);     // (25, -8): the tile's point (0, 0), 2 gaps before the block
glm::ivec2 pixel = lattice + gap * (block * 8);         // (33, 0): invocation (0, 0)'s pixel, the tile's point (2, 2)
```

**Loaded, then a barrier, then read.** 64 invocations load 144 points, invocation k the points k, k + 64 and k + 128
below 144. A point outside the panel, such as row -8 above, is marked by a depth of -1, and its taps are skipped.
`barrier()` ([Lesson 57](lesson:57#step-3), Step 3 there) holds every invocation until all have loaded: only then may
any read another's points. The guides go in the tile too, the normal and the depth, since each tap's weight needs
them; the gradient is only the pixel's own, read from the image. 144 points of a colour and of a normal with its
depth, 16 bytes each, are 4,608 bytes. From Step 17 a spark too, 4 bytes more a point: 5,184, well inside the 16,384
that every Vulkan device must allow (the specification's least `maxComputeSharedMemorySize`).

@figure lattice

@question 128 0
**The widest block.** At gap 16, how many pixels across does one workgroup's block of 8 span?
@hint
Its 8 pixels are 16 apart.
@worked
8 x 16 = 128: the panel's height, 256, is two blocks.
@end

@question 61 0
**The last pixel of the row.** Gap 4, group (5, 0): which column does invocation (7, 0) write?
@hint
`lattice + gap x (block x 8 + local)` with lattice 1 and block 1.
@worked
`1 + 4 x (8 + 7) = 61`. Its row's pixels are 33, 37, ..., 61.
@end

@question 2 0
**Who loads what.** How many points of the tile does invocation 20 load?
@hint
k, k + 64, k + 128, each only below 144.
@worked
2: 20 and 84; 148 is past the tile. Invocations 0 to 15 load 3, the other 48 load 2: 16 x 3 + 48 x 2 = 144.
@end

@question -3 0
**Off the panel.** Gap 2, group (1, 0): which column is its tile's point (0, 0) in?
@hint
Lattice 1, block 0.
@worked
`1 + 2 x (0 - 2) = -3`: outside the panel, marked by a depth of -1, as are the points at -1. Its taps there are skipped.
@end

**Write** in `footprint.comp`:

- the README's bindings and push constants;
- two shared arrays of 144, the colours and the guides (the normal, and the depth in w);
- `DepthWeight` and `NormalWeight`, Lesson 151's;
- `main`, which loads the tile, waits at `barrier()`, then weighs its 25 taps from the tile.

In the app: ping and pong, `FilterPass`, the pipeline, the
refusal of a height that is not a multiple of 128 with `InvalidArgument`, and five passes after the scene's barrier,
each followed by a barrier. `scene.comp` writes ping, alpha 0 for now; `compose.comp` shows pong in panels 2 and 3.
Its edge cases: the halo off the panel; the last invocations load two points, not three; every invocation reaches the
`barrier()`.

@byhand
Q: No `barrier()` between loading and reading?
A: A race: 2 or 3 of 6 checks passed in four runs here (Step 6's first Deeper box, run b07). Another GPU, or another run, may give others.
Q: One point loaded an invocation, 64 of the 144: no halo?
A: The taps read shared memory nothing wrote: the [[filtered]] panel black, 0.0000 (run b08, 3 of 6). Vulkan promises nothing about what such memory holds ([Lesson 57](lesson:57#step-5), Step 5): black is what lavapipe gave here.
Q: The group's pixels taken as 8 x 8 neighbours while the tile is the lattice?
A: Every pixel reads the wrong taps: the shadow's grain 0.0625 and the lit footprint 0.1621 (run b09, 4 of 6).
Q: The tile loaded from neighbouring pixels, not g apart?
A: The [[filtered]] panel black, 0.0000 (run b10, 2 of 6).
Q: No barrier between the scene pass and the first pass?
A: Stage 4: `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards (run b14).

**Also required.** `FilterPass`, 8 bytes, the iteration then the gap.

@details Need a reminder? % and / on glm::ivec2
On whole-number vectors, `/` and `%` work on each part: `glm::ivec2{5, 0} / 4` is (1, 0), `glm::ivec2{5, 0} % 4` is
(1, 0). GLSL's `ivec2` does the same, and so does `gl_WorkGroupID.xy` once made an `ivec2`.
@end

@nudge
Draw the lattice for gap 2 on paper: which pixels does workgroup (0, 0) take, and which does workgroup (1, 0)?

@nudge
The tile's centre for the invocation at `local` is the point `local + 2`. Why 2?

@mine

@seen Panels 2 and 3 are [[filtered]]: the floor smooth, 0.0235 in the shadow, the balls' edges sharp. 2 of 6. The footprints wait for Step 17.

## Step 17 · Four sparks, and their footprints {think sim=17}

The passes carry four sparks. `scene.comp` writes spark ping, 1 at the four sparks' pixels and 0 everywhere else. Each
pass loads the sparks into its tile beside the colours. It writes the weighted sum of the sparks over the weights into
spark pong or spark ping, with the colour's own weights. `compose.comp` draws panel 3: the [[filtered]] picture
dimmed, and each spark's spread on a heat scale. The app makes spark ping and spark pong (bindings 8 and 9).

**The maths, whole.** A pass is a weighted mean: the value at p after it is the sum of `w_pq x value_q` over p's
weights. Fed an image that is 1 at s and 0 elsewhere, the result at p is `w_ps` over p's weights: how much of s went
into p. Pass after pass with the same weights as the colour, the spark ends where the colour's value came from: its
footprint. The weights come from the colour's guides; the spark only rides along.

What a spark leaves at a pixel ranges from about 1 down to 1e-4 and below, so it is drawn on a scale of tens. The heat
is `clamp(1 + log10(s) / 4, 0, 1)`, 0 for a share of 0, and its colour `(min(1.6 h, 1), h^2, 0.6 h^3)`. One pass of
the bare B3-spline over a flat floor, for a spark:

```
float k[5] = {1.f / 16, 1.f / 4, 3.f / 8, 1.f / 4, 1.f / 16};   // the B3-spline
float stays = k[2] * k[2];                                     // 0.1406: what the spark's own pixel keeps
float right = k[1] * k[2];                                     // 0.0938: the pixel one gap to its right, from its tap dx = -1
float heat = std::clamp(1.f + std::log10(0.001f) / 4.f, 0.f, 1.f);   // 0.25: a thousandth is a quarter lit
```

For now depth and normal alone guide the passes: the footprints stop at the balls' edges and spread over the floor,
shadow and light alike, as far as the gaps reach. Step 18 adds the guide that stops them at a shadow.

@question 0.0039 0.0001
**The far corner.** One bare pass over a flat floor: what does the pixel 2 gaps right and 2 gaps down of the spark get?
@hint
Its tap on the spark is dx = -2, dy = -2.
@worked
`k[0] x k[0] = 1/256 = 0.0039`.
@end

@question 1 0.001
**Nothing lost.** One bare pass over a flat floor, every tap's weights adding up to 1. What do all the pixels' shares of
the spark add up to?
@hint
Each pixel within 2 gaps takes the spark's weight in its own sum.
@worked
1: the 25 pixels around the spark take the 25 weights of the spline, which add up to 1. The guides, and the edge of the
panel, change that: each pixel divides by its own weights.
@end

@question 0.5 0.001
**A hundredth.** What is the heat of a pixel that holds 0.01 of a spark?
@hint
`1 + log10(s) / 4`.
@worked
`1 + (-2) / 4 = 0.5`.
@end

@question 0.25 0.001
**Its colour.** That pixel's heat colour: what is its green?
@hint
Green is `h^2`.
@worked
`0.5^2 = 0.25`; red `min(0.8, 1) = 0.8`, blue `0.6 x 0.125 = 0.075`: an orange.
@end

**Write** in `scene.comp`: spark ping, 1 where the pixel is one of the four sparks, else 0. In `footprint.comp`:

- spark ping and pong;
- a shared array of 144 floats;
- the load reads the spark of the iteration's image;
- each tap adds its weight times its spark;
- the sparks' sum over the weights into spark pong (even) or spark ping (odd).

In `compose.comp`: spark
pong; the heat and its colour; panel 3, `0.3` times the [[filtered]] colour plus the heat's colour. In the app: the two
spark images, `VK_FORMAT_R32_SFLOAT`, their bindings, to `GENERAL` on frame 0. Its edge cases: a share of 0 has no
logarithm; the sparks divided by the same weights as the colour.

@byhand
Q: The sparks summed but not divided by the weights?
A: A pixel's share is no longer a part of 1: the lit floor's footprint 0.1997, and "On the lit floor a spark's footprint reaches 12 pixels" fails (Step 6, run b06, 5 of 6).
Q: GLSL's `log` in place of `log10`?
A: `log` is the natural logarithm, 2.303 times `log10`: a thousandth would come out `1 - 6.91 / 4`, below 0, so no heat. Not measured; divide by `log(10.0)`, or GLSL has no `log10`. Checked only by reading.

@nudge
The spark is one more float in the tile and one more sum in the taps' loop. What else in the pass changes?

@nudge
What does the heat formula give for a share of 0?

@mine

@seen Panel 3 shows the footprints: the spark on the orange ball stays on it, the one beside the teal ball stops at the ball's edge, and all spread over the floor, shadow and light alike: the shadow's spark reaches the lit floor, 0.1457. 3 of 6.

## Step 18 · The noise as a guide, and the footprints it draws {think sim=18}

The brightness guide of Step 2 in `footprint.comp`: each tap weighed by how far its brightness differs from the
pixel's against the pixel's noise, and the variance carried in alpha from pass to pass. `scene.comp` writes the
variance of one sample into ping's alpha, from the moments. The tile already holds what the guide needs:

```
glm::ivec2 local{3, 5};                                 // an invocation of the group
int centre = (local.y + 2) * 12 + local.x + 2;          // 89: its own point in the tile
int left = centre - 1, up = centre - 12;                // 88 and 77: its taps one gap left and one gap up
```

**The contract.** Each tap's weight is also multiplied by the brightness weight of App A's Step 13, with this
pixel's variance, the alpha of the tile's centre; each pass writes the carried variance into alpha.

**The variance from the moments**, as App A's: `max(E[b^2] - E[b]^2, 0)`. After 8 frames every pixel's history holds
8 frames, so no pixel needs App A's stand-in for a short history. In the tile the colour's alpha is already
beside the colour: the tap's variance is the alpha of its point, the pixel's that of the centre.

**What the footprints show.** On the lit floor the samples scatter and the guide forgives: the footprint spreads. In
the shadow, a step down in brightness far past the noise: the footprint stays in it. Beside the teal ball, the
footprint keeps to the lit floor and out of the orange ball's shadow. Two things the guide does not do:

- a footprint is grainy, since the guide judges each tap by its own noisy brightness;
- an outlier keeps itself: a pixel brighter or darker than all its neighbours' noise explains refuses them all.

@byhand
Q: The brightness guide left out?
A: The shadow's footprint spreads onto the lit floor, 0.1457, and beside the teal ball into the shadow, 0.1459 (Step 6, run b01, 4 of 6).
Q: The variance not carried?
A: 0.1178 and 0.1350 (run b02, 4 of 6).
Q: Dividing by the variance, not its root?
A: The guide refuses too much: the lit footprint 0.2175, and the shadow's grain 0.0362 (run b03, 4 of 6).
Q: The moments not averaged, or the mean not squared?
A: The variance 0: the guide refuses every tap that differs; the shadow's grain 0.0435 and the lit footprint 0.1986, the same in both runs (runs b04 and b05, 4 of 6).

**Also required.** The guide's factor 4 and the 1e-4: the checks were measured with them.

**Write** in `scene.comp`: ping's alpha the variance. In `footprint.comp`: the brightness and its weight; this pixel's
brightness, once; each tap's weight times the brightness weight; the carried variance into
the result's alpha.

@nudge
App A's Step 13 did this with images. Where in the tile is the tap's variance?

@mine

@seen The footprints change shape: the shadow's spark stays in the shadow, 0.0625, the one beside the teal ball keeps out of the orange ball's shadow, 0.0569, and the lit floor's spreads widest. 5 of 6: the rings wait for Step 19.

## Step 19 · Rings drawn with 4 samples {think sim=19}

A ring around each spark in panel 3, two standard deviations of the unguided passes from it. A graphics pipeline draws
the rings into an image of 4 samples a pixel. They are resolved into an image of one, `rings` (binding 10), which
`compose.comp` reads and mixes towards white by its alpha. The ring's numbers:

```
float spread = 1.f + 4.f + 16.f + 64.f + 256.f;         // 341: the five passes' variances along x, gap^2 each
float radius = 2.f * std::sqrt(spread);                 // 36.93 pixels: two standard deviations
uint32_t vertices = 64u * 6u;                           // 384: 64 segments of two triangles
int v = 7;                                              // one vertex of the draw
int segment = v / 6, corner = v % 6;                    // segment 1, corner 1: the inner edge, at the segment's far end
glm::vec2 centre = glm::vec2{44.f, 44.f} + glm::vec2{512.f, 0.f} + 0.5f;   // (556.5, 44.5): spark 0's ring, panel 3
```

**The contract.** `Setup` chooses 4 samples for `R8G8B8A8_UNORM`, or ends with `NotSupported`; each frame draws the
four rings into the 4-sample image, resolves them into `rings`, and [[moves]] `rings` to `GENERAL` before the compose
pass.

**How far the passes would reach unguided.** Each pass's B3-spline has a variance of `gap^2` along x: its taps at -2 to
2 gaps, weighed 1/16, 1/4, 3/8, 1/4, 1/16, give `2 x (1/4 x 1 + 1/16 x 4) = 1` gap squared. Variances of passes run one
after another add, so five give 341, a standard deviation of 18.5 pixels. The ring, at twice that, is the size of a
footprint with no guide.

**Thin and round: the case for samples.** A ring 2 pixels wide drawn with one sample a pixel is a staircase: each
pixel all ring or all floor. With 4 samples ([Lesson 45](lesson:45#step-5), Step 5 there) a pixel on the edge is
covered by some of them, and the resolve averages them: half covered, half white. `ChooseSampleCount`
([Lesson 45](lesson:45#step-13), Step 13 there) asks the format, 4 wanted. The image and the pipeline are both of 4.
`MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15 there) clears the samples to (0, 0, 0, 0).
When the rendering ends, it resolves them, averaged, into the one-sample image. The samples are not stored: the image
is transient.

**Then a compute pass reads it.** The resolved image goes from `COLOR_ATTACHMENT_OPTIMAL` to `GENERAL`, the layout its
storage-image descriptor names, and the transition is also the barrier between the resolve's writes and the compose
pass's reads. The vertex shader needs no vertex buffer: `gl_VertexIndex` picks the segment and the corner,
`gl_InstanceIndex` the spark. This page numbers a segment's six corners as the answer's `ring.vert` does. Corners 0, 1
and 2 are inner near, inner far and outer far; corners 3, 4 and 5 are inner near, outer far and outer near. Any order
that covers the segment with two triangles draws the same ring.

@byhand
Q: Drawn with one sample straight into the image, no resolve?
A: The ring's edge pixel (698, 151) all white, 255, 255, 255, where half covered is 129, 133, 136: "The rings' edges are smoothed by 4 samples" fails (Step 6, run b11, 5 of 6).
Q: The pipeline made for one sample, the image of 4?
A: Stage 4: at `vkCmdDraw` layer 1.4.357 reports that the attachment "was created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)" (run b12).
Q: The rings left in `COLOR_ATTACHMENT_OPTIMAL` for the compose pass?
A: Stage 4: at `vkCmdDispatch` layer 1.4.357 reports that the rings' `GENERAL` "doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL". It also reports a `READ_AFTER_WRITE` hazard: the compute shader reads the rings' view, "which was previously written at the end of the render pass instance (vkCmdEndRendering) by the attachment storeOp" (run b13).
Q: Vertex 11: which segment and corner, and which edge of the ring?
A: Segment 1, corner 5: the outer edge, at the segment's near end.

**Also required.** The ring 1 pixel each side of its radius: the pixel check was measured with this ring.

**Write** in the app:

- the sample count, the two ring images, the choice and its refusal;
- binding 10 and binding 0 for the vertex stage too;
- the graphics pipeline of `ring.vert` and `ring.frag` (the colour format, that sample count, no culling, the set
  layout);
- after the passes, the two images to `COLOR_ATTACHMENT_OPTIMAL`, the rendering of 384 vertices and four
  [[instances]], and the rings to `GENERAL`.

`ring.vert` and `ring.frag`, new, as the README gives them;
`compose.comp` mixes panel 3 towards white by the rings' alpha.

@nudge
Lesson 62's App B drew its diamonds the same way ([Lesson 62](lesson:62#step-17), Steps 17 and 22). Which two calls
of `Rasterizer/Multisample.hpp` did it use?

@nudge
Which layout must the rings be in while the rendering writes them, and which while the compose pass reads them?

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The rings are round and smooth: the edge pixel (698, 151) is half white, 129, 133, 136.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 152
```

**Done when** all five stages pass for both apps: App A 11 of 11, App B 6 of 6. Each step's What you see now comes
from `RunApps` run here, on lavapipe, with the course's [[reference]] framework in place of yours. Every picture check
is a range that held for 10 seeds (Step 6). Another GPU's arithmetic should stay inside them, but no run here used
another GPU, and b07's race may come out otherwise on one.

@box At work
SVGF (Schied et al., "Spatiotemporal Variance-Guided [[Filtering]]: Real-Time Reconstruction for Path-Traced Global
Illumination", HPG 2017) is App A's two halves, with the parts these apps leave out:

- the history read with a bilinear tap and a normal test beside the depth test;
- the first [[filtered]] pass fed back into the history;
- the [[surface]]'s colour divided out before [[filtering]] and multiplied back after;
- for a history shorter than 4 frames, a variance worked out from the neighbours, where App A takes 1;
- the variance prefiltered over 3 x 3 for the guide in every pass.

Its alpha is App A's 0.2, and its guide's factor App A's 4. This list is from the paper and was not checked against it
here. App B's footprints show, for any such [[filter]], where each pixel's value comes from.
@end

# Where this shows up next

- [Lesson 153](lesson:153) is cooperative matrices.
- [Lesson 154](lesson:154) is the capstone.
