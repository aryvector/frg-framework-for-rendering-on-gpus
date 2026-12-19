lesson: 152
title: Spatiotemporal filtering
emoji: 🎚️
kind: Shader
time: about four hours: ten minutes of warm-up, forty-five of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 151, about ten minutes. A colleague's blur turns a flat grey image dark at its corners. Before
you open a hint, say what the weights of the taps that exist at a corner add up to.

@fixit 151a

# Before you start

@outcome
The essentials of SVGF, spatiotemporal variance-guided [[filtering]]: each pixel **accumulates** its estimates over frames, a running mean and a running mean of the
square, so that it knows its own **variance**, how noisy it is; then a-trous passes guided by depth **and by
brightness**: a neighbour that differs from this pixel by more than its noise explains counts for little. That stops
the blur at a shadow's edge, which depth cannot see. Measured first, with a program in plain Vulkan on Lesson 146's
floor, box and 32 lights, four bands and five mistakes. Then two apps of yours on your framework, checked by
`RunApps`. App A, a **denoised path trace**: one sample a pixel a frame of three balls under a lamp and the sky, a camera
circling them, each pixel's history found again by [Lesson 147](lesson:147)'s **reprojection**, then
[Lesson 151](lesson:151)'s [[filter]] beside the same [[filter]] guided by the noise. App B, the **footprints**: the
guided [[filter]] worked from tiles in **shared memory**, as [Lesson 57](lesson:57) taught, carrying four sparks that
show where it takes each pixel's value from, with rings drawn at 4 samples a pixel ([Lesson 45](lesson:45)).

**Time:** about four hours: ten minutes of warm-up, forty-five of reading with measurements, then twelve steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Accumulating, and knowing the noise {background}

Lesson 151 filtered one frame. Most frames look like the one before, so a pixel can average its own estimates over
time first, without blurring anything: the camera here does not move, so each pixel's history is its own, and with
motion Lesson 147's reprojection would find it. Alongside the mean, each pixel keeps the mean of its estimates'
squares:

@figure accumulate

The mean square is what makes this more than an average. `E[x^2] - E[x]^2` is the variance of the pixel's estimates:
how far apart they scatter, so how much of any difference between this pixel and its neighbour could be noise.
Before the [[filter]] starts, that variance is averaged over the 3 x 3 pixels around it on the same [[surface]], since 8
frames give only a rough figure for one pixel.

Two things about these numbers, worked out from the alphas in the figure:

- **The mean is less noisy than one estimate.** After 8 frames the first five estimates count 0.1024 each in the mean
  and the last three 0.128, 0.16 and 0.2; their squares add up to 0.1344, so the mean has 0.1344 of one estimate's
  variance, as though 7.4 frames had been averaged equally (8 would give 0.125). The 20% floor costs that little here,
  where nothing [[moves]]; it is there so that a history can follow a change.
- **The variance is one estimate's**, how far a single frame's `x` strays, not the mean's. The guide in Step 2 uses that
  larger figure, as SVGF does; Step 3 measures what it allows.

## Step 2 · Brightness as a guide {background}

@figure guide

A neighbour whose value differs from this pixel's (in the [[filter]]'s first iteration their means; after that, what the
iteration before made) by far more than this pixel's noise is showing something else, a shadow's edge, and its weight is
cut: `exp(-|c_p - c_q| / (4 x sqrt(var_p) + 1e-4))`, multiplied into Lesson 151's
depth weight. The 1e-4 keeps a pixel with no noise at all from dividing by 0.

## Step 3 · Measured: four bands, and the shadow {background}

Part 1's shader, `renders/shaders/shader.comp`, run by a program in plain Vulkan, does its work in four passes, one
dispatch each, told which by a push constant:

- **pass 0** renders one estimate a pixel and accumulates it: once a frame, 8 frames;
- **pass 1** starts the [[filter]]: it copies each pixel's mean and prefilters the variance over 3 x 3;
- **pass 2** is one a-trous iteration, run five times; the bands' "3 passes" and "5 passes" count these iterations, and
  bands B and C copy their image unchanged in the last two;
- **pass 3** writes the picture.

Measured: each band's mean and spread taken as `RunApps` takes a region's (the mean, and the standard deviation, of its
pixels' brightness), its error against Lesson 146's exact values,
and its mean over a window in the box's shadow on the floor, band columns 32 to 43, rows 89 to 100
(`renders/measure152.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, and what the
validation layer said goes to `renders/words.out`, which is empty):

@terminal renders/make.out 1-11

@image 152-given.png,152-novariance.png Left: Part 1's shader. Right: the variance guide off. Bands A to D, left to right.

- **Accumulation alone**, band A: 0.0438 off the exact values a pixel, against one frame's 0.120 (case 4 in Step 4,
  each frame replacing the last); mean 0.2586, the exact mean. 0.120 times the square root of Step 1's 0.1344 is 0.0440.
- **By depth**, band B: 0.0101, but the shadow window came out 0.1584 against an exact 0.1459, 8.6% too bright: the
  lit floor beside the shadow, at the same depth, was averaged in.
- **By depth and variance**, band C: 0.0077, the lowest, and the shadow 0.1501.
- **Five passes**, band D: 0.0105, and the shadow 0.1550. The variance guide softens what wider passes cost, but does
  not remove it: three passes did better than five. (Without the guide, Step 4's case 2, five came out 0.0257 against
  three's 0.0098.)

Measured on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) with validation layer 1.4.357, which reported nothing.
That program turns on the layer's core checks, not synchronization validation, and its messenger returns `VK_FALSE`:
a call the layer reported would still have gone to the driver.

Where band C's guide does its work, the same program measured it in the shadow window, one iteration at a time: the
noise scale each pixel's guide divides by, `4 x sqrt(var_p) + 1e-4`, and the taps on the brighter floor next to the
shadow:

@terminal renders/make.out 42-49

- **Iteration 1** meets no brighter tap: none of its taps, 1 and 2 pixels away, is 0.05 brighter. Its 4 x noise, 0.546,
  the scatter of single estimates, would have forgiven one that was: exp(-0.05 / 0.546) is 0.91.
- **Iteration 2**: the variance passed on is smaller, 4 x noise 0.152, but the brighter taps, 2 and 4 pixels away, differ by
  0.075, none of them by more than 4 x noise: their brightness weight is still 0.61.
- **Iteration 3**, taps 4 pixels apart: 4 x noise is down to 0.043, and the brighter taps differ by 0.066; the 589 of
  them count 0.23 on average, and 538 differ by more than 4 x noise. Here, for the first time, most of the brighter floor is
  refused, and it can be because each iteration passed on the variance of what it made.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 12-41

| The change | What it shows |
|---|---|
| the variance guide off | band D's shadow 0.2138: washed out by the lit floor |
| the variance not carried through the passes | the same, 0.2133 |
| no accumulation: each frame replaces the last | bands A, C and D as noisy as one frame, 0.12 off |
| the variance E[x^2] - E[x] | bands C and D 0.043 off: nearly as noisy as band A |
| the guide dividing by the variance, not its root | bands C and D 0.0252 and 0.0257 off: too strict |

- **Not carried**: each iteration must know the noise of the image it reads. The first reads the accumulated mean; the
  second reads what the first made, already less noisy. Passed on unchanged, the variance stays in every iteration
  what pass 1 made of it, the scatter of single estimates (in the window, 4 x noise stays iteration 1's 0.546 above),
  so later, wider iterations forgive differences the noise no longer explains, and the shadow fills in as though the
  guide were off.
- **No accumulation**: the mean and the mean square are the last frame's `x` and `x x x`, so the variance is 0. Every
  tap that differs at all is refused, and bands C and D come out as noisy as one frame. Band B, guided by depth alone,
  came out 0.0127 off.
- **A square missing**: for an estimate between 0 and 1, `x x x` is less than `x`, so where a pixel's estimates are
  all below 1, `E[x^2] - E[x]` is negative and the `max` with 0 makes it 0. Bands C and D came out 0.0426 and 0.0431
  off, nearly band A's 0.0438: the guide refused nearly every tap, as with no accumulation, but the means are still
  the 8 frames'.
- **Not the root**: a variance below 1 is smaller than its square root, so the guide expects less noise than there is
  and refuses taps that differ only by noise.

## Step 5 · Two apps: a denoised path trace, and the footprints {background}

Steps 1 to 4 measured the [[filter]] on one still floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take it where it gets hard: a camera that [[moves]], so that a pixel's history must be found again; and the
question every [[filter]] raises, where each pixel's value comes from.

**App A, the denoised path trace.** A grey floor and three coloured balls under a square lamp and a blue sky, traced
with ray queries from a compute shader, **one sample a pixel a frame**: one point on the lamp and one direction of the
sky. The camera circles the balls, 2 degrees a frame; the 12th frame is captured. Each pixel keeps an average of its
samples, its moments and its history's length, two of each kind, last frame's and this frame's; last frame's are found
where last frame's camera put the point, with [Lesson 147](lesson:147#step-12)'s reprojection and its tests (Steps 11
to 13 there). Then [Lesson 151](lesson:151#step-10)'s a-trous [[filter]], five passes with its plan's gaps, guided by
depth and normal; and the same again guided by the noise too, as Step 2 has it. Five panels, 1280 by 256: one frame,
the average over time, Lesson 151's [[filter]], the [[filter]] guided by the noise, and the history's length.

@figure denoised

**App B, the footprints.** A floor and two balls under a square lamp and the sky, seen from above by a still camera,
8 frames of one sample a pixel, averaged with their moments. Five a-trous passes guided by depth, normal and the noise,
each worked from a tile of the picture in a workgroup's shared memory, as [Lesson 57](lesson:57#step-2) taught (Steps 2,
3 and 14 there). Beside the colour the passes carry four **sparks**: an image that is 1 at four pixels and 0 everywhere
else, weighed exactly as the colour is. After five passes each spark has spread over the pixels that took part of its
value: its footprint. A ring around each, drawn with 4 samples a pixel and resolved, as [Lesson 45](lesson:45#step-5)
taught (Steps 5, 13 and 15 there), marks how far the passes would reach with no guide at all. Three panels, 768 by
256: the average over time with a dot at each spark, the [[filtered]] picture, and the footprints.

The trick that lets shared memory serve every pass: a pass with gap g takes taps g pixels apart, so a workgroup that
takes 8 x 8 pixels **g apart** finds every one of their taps on the same lattice, 12 x 12 points, loaded once.

@figure lattice

@image 152-reference-a.png,152-reference-b.png The two finished apps, as `RunApps` captures them: App A, 1280 by 256, after 12 frames, and App B, 768 by 256, after 8.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). The GPU is lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318); the validation layer is 1.4.357 with the framework's settings and the framework's own
messenger, which reports a mistake and lets the call go on. App A has eleven picture checks, App B six.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 152 | no accumulation: every frame replaces the history | stage 5, 9 of 11 | the average's grain 0.0604, one frame's; the guided floor 0.0603 |
| a02 | 152 | alpha without its floor of 0.2: a plain average | passes, 11 of 11 | the average's grain 0.0199, less than 0.0222 |
| a03 | 152 | the variance E[x^2] - E[x] | stage 5, 10 of 11 | the guided floor's grain 0.0222 |
| a04 | 152 | the brightness guide left out | stage 5, 10 of 11 | the shadow under the green ball 0.3668 |
| a05 | 152 | the variance not carried from pass to pass | stage 5, 10 of 11 | the same shadow 0.2880 |
| a06 | 152 | the guide divides by the variance, not its root | stage 5, 10 of 11 | the guided floor's grain 0.0160 |
| a07 | 152 | a history under 4 frames trusted | stage 5, 10 of 11 | the floor the green ball uncovered 0.1752 |
| a08 | 152 | the moments not averaged: this frame's alone | stage 5, 10 of 11 | the guided floor's grain 0.0222 |
| a09 | 147 | no reprojection: the history at this pixel | stage 5, 9 of 11 | the shadow 0.2380; the uncovered floor's history 0.6398 |
| a10 | 147 | last frame's matrix not kept | stage 5, 9 of 11 | 0.2381; 0.6430 |
| a11 | 147 | last frame's clip position not divided by w | stage 5, 7 of 11 | no history anywhere: the floor's 0.2405 |
| a12 | 147 | no depth test | stage 5, 9 of 11 | a green trail, 0.3431; the uncovered floor 0.7333 |
| a13 | 147 | no off-screen test | passes, 11 of 11 | every check's value the reference's |
| a14 | 147 | the depth test against this frame's depth | stage 5, 10 of 11 | the floor's history 0.7105 |
| a15 | 151 | the depth weight left out | passes, 11 of 11 | Lesson 151's shadow 0.4082, not 0.3890 |
| a16 | 151 | the normal weight left out | stage 5, 9 of 11 | the green ball's underside 0.2741 |
| a17 | 151 | the depth weight with a gradient of 0 | stage 5, 9 of 11 | the red ball's grain 0.0247 |
| a18 | 151 | the gaps not the plan's: taps 1 apart | stage 5, 10 of 11 | Lesson 151's shadow kept, 0.2543 |
| a19 | 151 | the sum not divided by the weights | stage 5, 7 of 11 | the guided floor 0.0060 |
| a20 | 151 | the guided panel read from ping: four passes | passes, 11 of 11 | the short history's grain 0.0875 |
| a21 | 152 | no barrier between the trace and the [[filter]] | stage 4 | `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards |
| a22 | 152 | the history images never [[moved]] to `GENERAL` | stage 4 | "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" |
| b01 | 152 | the brightness guide left out | stage 5, 4 of 6 | the shadow's footprint out on the lit floor, 0.1457 |
| b02 | 152 | the variance not carried | stage 5, 4 of 6 | 0.1178; beside the teal ball 0.1350 |
| b03 | 152 | the guide divides by the variance | stage 5, 4 of 6 | the shadow's grain 0.0362; the lit footprint 0.2175 |
| b04 | 152 | the moments not averaged | stage 5, 4 of 6 | 0.0435; 0.1986 |
| b05 | 152 | the variance E[x^2] - E[x] | stage 5, 4 of 6 | the same as b04 |
| b06 | 152 | the sparks summed but not divided by the weights | stage 5, 5 of 6 | the lit footprint 0.1997 |
| b07 | 57 | no `barrier()` between loading the tile and reading it | stage 5, 4 of 6 | the shadow's grain 0.0369; its footprint 0.1489 (a race) |
| b08 | 57 | one point loaded an invocation: no halo | stage 5, 3 of 6 | the [[filtered]] panel black, 0.0000 |
| b09 | 57 | the group's pixels taken as 8 x 8 neighbours | stage 5, 4 of 6 | the shadow's grain 0.0625; the lit footprint 0.1621 |
| b10 | 57 | the tile loaded from neighbouring pixels, not g apart | stage 5, 2 of 6 | the [[filtered]] panel black, 0.0000 |
| b11 | 45 | the rings drawn with one sample, no resolve | stage 5, 5 of 6 | the ring's edge pixel 255, 255, 255 |
| b12 | 45 | the pipeline made for one sample, the image of 4 | stage 4 | "sample count (VK_SAMPLE_COUNT_4_BIT) which does not match ... rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)" |
| b13 | 45 | the resolved rings left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | "doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" |
| b14 | 152 | no barrier between the scene and the first pass | stage 4 | `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards |

Every topic's checks fail for its own mistakes: Lesson 152's for a01, a03 to a08, b01 to b06; Lesson 147's for a09 to
a12 and a14; Lesson 151's for a16 to a19; Lesson 57's for b07 to b10; Lesson 45's for b11, and b12 and b13 stop at
stage 4. Four pass, each said where its rule is (Steps 10, 11 and 12):

- **a02**, no floor on alpha: 12 frames of a plain average are less noisy here, 0.0199 against 0.0222; the floor of
  0.2 lets a history follow a change, a light switched on, a [[surface]] that [[moves]], and no check here makes one.
- **a13**, no off-screen test: every check's value came out the reference's, so whatever lavapipe returned for a read
  outside last frame's images did no harm here. Vulkan promises nothing for such a read without robustness features:
  the test is what makes it safe.
- **a15**, no depth weight: across a ball's edge the normals differ too, and the normal weight refuses those taps
  as well; Lesson 151's shadow went from 0.3890 to 0.4082, inside its range.
- **a20**, the guided panel from ping: four passes in place of five, which no check here can tell apart.

**b07 is a race.** Without the `barrier()`, an invocation may read a point of the tile that another has not written yet:
what it reads depends on the order lavapipe runs the 64 invocations in. Run three more times (`renders/race.sh`;
`renders/race.out`), it failed the same two checks each time, and the lit floor's brightness came out 0.4216 once and
0.4223 twice.

**a21, a22, b12, b13 and b14** are caught at stage 4, not in the picture. In a21, b12, b13 and b14 the layer reports
the mistake at a dispatch or a draw, the framework's messenger lets the call go on, and the app runs on, captures its
last frame and ends with exit code 1 on the count of errors: that is where `RunApps` stops. Every region's value in
those four captures is the reference's: lavapipe runs the passes in order and keeps an image's bytes whatever its
layout. a22 is reported at `vkQueueSubmit2`, inside the frame's `Submit`, which checks its call with `FRG_CHECK`: a
report during the call comes back as an error, the run ends at its first frame, and no capture is made (its output has
no "Captured frame" line), so nothing is known of its picture.

Both apps also take a `--seed`. Each finished app, built once against the reference framework and run as `RunApps`
runs it with the seeds 1 to 10, each region check read as `RunApps` reads it (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, 11 of 11 and 6 of 6, each region inside its range. App A: the
average's grain 0.0220 to 0.0230 (at most 0.035); the guided floor's 0.0092 to 0.0102 (at most 0.013); the shadow under
the green ball 0.1202 to 0.1321 (0.06 to 0.18); the short history's grain 0.0761 to 0.0904 (at most 0.13); Lesson 151's
shadow 0.3870 to 0.3917 (0.36 to 0.45); the red ball's grain 0.0093 to 0.0116 (at most 0.017); the green trail's place
0.4584 to 0.4637 (0.40 to 0.55). The two history checks came out the same for every seed, 0.3949 and 0.7333: a
history's length depends on where the camera was, not on the random numbers. App B: the shadow's grain 0.0251 to
0.0280 (at most 0.032); the lit footprint 0.2956 to 0.3608 (0.26 to 0.42), the widest, since a footprint is drawn by
noisy weights; the shadow's footprint 0.0566 to 0.0735 and the teal ball's 0.0451 to 0.0654 (each at most 0.10).

# Part 2 · Where the code goes

## Step 7 · Two apps, six files and eight {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/152a/Source/` (new) | `main.cpp`, `Denoised.hpp`, `Denoised.cpp`, `Shaders/trace.comp`, `Shaders/filter.comp`, `Shaders/show.comp` | 8 to 13 |
| `Apps/152b/Source/` (new) | `main.cpp`, `Footprints.hpp`, `Footprints.cpp`, `Shaders/scene.comp`, `Shaders/footprint.comp`, `Shaders/compose.comp`, `Shaders/ring.vert`, `Shaders/ring.frag` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its scene and camera, its numbers, its options, its
checks) and `expected.spec` (the checks). Each README gives the set's bindings, the uniform block and the push constants:
they are the contract between the shaders and their app. Each README also gives the order in which every random number
is drawn, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37#step-21), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Both draw with compute shaders into a picture of their
own and blit it onto the target: with `--window` the target is a swapchain's `B8G8R8A8_UNORM` image, made without
storage usage (Lesson 37, Step 16; the offscreen target has it, but the apps run with both).
Each app also uses older lessons, where it needs them:

- App A uses [Lesson 151](lesson:151#step-11) (the plan's gaps, `PlanDenoiser`, Step 11; the kernel and the two guides,
  `ATrousWeight`, `DepthWeight` and `NormalWeight`, Steps 8 and 9, in GLSL; one pass, `ATrousIteration`, Step 10, as
  a dispatch) and [Lesson 147](lesson:147#step-12) (reprojection: last frame's pixel of a point through last frame's
  [[view]]-projection matrix, the off-screen test, and the depth test, 1% of last frame's depth).
- App B uses [Lesson 57](lesson:57#step-2) (a tile in a workgroup's shared memory, its halo, and the `barrier()`
  between writing it and reading it) and [Lesson 45](lesson:45#step-13) (a sample count chosen with
  `ChooseSampleCount`, an image and a pipeline of 4 samples, and `MakeResolvingColorAttachment`'s resolve into one).

`RunApps 152` runs both apps, App A and then App B, each through the five stages: stage 1 builds your framework,
stage 2 the app, stage 3 has no shader method check here (neither spec names a shader), stage 4 runs it headless with
the validation layer and synchronization validation and wants exit code 0, a capture and no error, and stage 5 checks
the picture. `RunApps 152a` runs only App A. Run `RunApps.bat 152a` (Linux: `./RunApps.sh 152a`) before writing
anything:

@terminal sim/step-0.txt 1-5

From Step 8 on, "What you see now" shows what `RunApps` printed, which lists the checks that fail with their values.
Where a step's text gives the value of a check that passes, it was read from that step's picture as `RunApps` reads a
region (`renders/steps.sh`; every value is in `renders/steps.out`).

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Denoised.hpp` and `Denoised.cpp`. The class
`Apps::Denoised` declares two options of its own, `--step` (how far round the camera [[moves]] each frame, in degrees,
2) and `--seed` (mixed into every pixel's random numbers, 152); makes a device that can build acceleration structures
and ask ray queries from compute shaders; and each frame clears the whole target to one dark grey and leaves it in the
layout the framework expects. A GPU without one of the three extensions or the three features is not chosen, and a
device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with
code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The step decides how far every point [[moves]] on the picture from one frame to the next, so how much the
   reprojection has to do; the seed which random numbers are drawn. `step_` is a `float`: degrees need not be whole.
3. **Three extensions, three features**, as [Lesson 146](lesson:146#step-9)'s App A (Step 9 there):
   `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the first
   requires; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   a dark grey, a stand-in until Step 9 draws, and it goes on to its `FinalLayout()`. One command buffer, begun,
   recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Denoised.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Denoised`.
2. `Denoised.hpp`: the class `Denoised`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, a `float` member `step_` of `2.0f` and a `uint32_t`
   member `seed_` of `152u`.
3. `Denoised.cpp`: the constructor passes the name `"Denoised"` and a one-line brief to
   `App`, then calls `AddOption()` twice: `"step"` and `"seed"`, each into its member, each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`, each of its own features struct; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; [[move]] the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `0.1f` in red, green and blue and `1.f` in alpha; [[move]] it on to its `FinalLayout()`;
   end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Denoised`, derived from `FRG::Framework::App`, in `Source/Denoised.hpp` and `Source/Denoised.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `step` 2 and `seed` 152 | the checks run with the defaults, and their ranges were measured with them; seeds 1 to 10 passed too (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame. One `Submit`: the header says a second "is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by ExecuteIteration's caller".

@checks

@hint
Lesson 146's App A and Lesson 148's App A started the same way, with other options. `AddOption` takes the option's
name without its dashes, a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it,
call its setters, then `std::move` it into `CreateDevice`. `RunSteps` is in `Framework/Steps.hpp`, `TransitionImage`
in `Resources/Image.hpp`.

@pseudo
main(argc, argv): return Run<Apps::Denoised>(argc, argv)

Denoised(): App("Denoised", "One sample a pixel a frame, ...")
    AddOption("step", "How far round the camera moves ...", step_)   2.0
    AddOption("seed", "Mixed into every pixel's ...", seed_)          152

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; ComputeOperations()
              three RequireExtension, three Require
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, (0.1, 0.1, 0.1, 1), the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Every stage runs, and the grey frame is checked: 6 of 11, by accident. A grey has no grain, so the four grain checks pass, and its 0.1020 lies inside the ranges of the two dark regions under the green ball. The floor's brightness, 0.1020, is far below its range.

## Step 9 · The scene, the picture, and one sample a pixel {think}

@job
App A draws its first picture: one path-traced sample a pixel, the same in all five panels for now. `Setup` gains three
steps. `"scene"`: a floor and three balls in one top-level acceleration structure. `"images"`: the picture, an
`R8G8B8A8_UNORM` image of the target's size with storage and transfer-source usage, and the camera's uniform buffer of
one `Denoised::Camera`. `"pipelines"`: a set of three bindings (the camera, the scene, the picture), one set, the groups,
and the compute pipeline of `Shaders/trace.comp`. Each frame writes the camera, dispatches, and blits the picture onto
the target. A target whose width is not five times its height ends `Setup` with `InvalidArgument`; a build that fails,
or a mesh `ValidateTriangles` refuses, ends it with its error.

@idea
1. **The scene, as Lesson 146's App A made one** ([Lesson 146](lesson:146#step-10), Step 10): two bottom levels,
   `Common::MakePlane(40, 1)` and `Common::MakeSphere(1, 64, 32)`, each from host buffers with the build-input and
   device-address usages; four [[instances]], the floor with custom index 0 and the ball scaled and placed three times,
   custom indices 1 to 3. The custom index tells the shader what a ray met.
2. **The camera block, 224 bytes, std140.** Three matrices (this frame's [[view]]-projection, its inverse for the rays,
   last frame's for Step 11), the eye, and four `uint`s: the frame, the seed, whether there is a last frame (Step 10),
   and padding. std140 is GLSL's fixed [[layout]] of a uniform block: a `mat4` takes 64 bytes, a `vec4` 16, a `uint` 4,
   so 3 x 64 + 16 + 4 x 4 = 224. All of it is written now; what is not used yet is read from Step 10 on. A
   `static_assert` holds the C++ struct at 224 bytes, the shader's size.
3. **One sample, two rays more.** The camera's ray finds the point; one point drawn on the lamp, a 1.2 by 1.2 square
   facing down, lights it if a shadow ray reaches it; one direction drawn from the sky by the cosine lights it with the
   sky's colour if a ray along it meets nothing. Each pixel's numbers come from `PixelRng(x, y, size, frame + 65536 x
   seed)` ([Lesson 139](lesson:139#step-10), Step 10), new every frame, and its rays start at `OffsetRayOrigin(p, n)`
   ([Lesson 129](lesson:129#step-8), Step 8). Every pixel is a fair estimate, and noisy: that is what the rest of the
   app removes.
4. **Five panels, one [[view]].** The picture is five squares side by side; one invocation a pixel of one square, 32 x
   32 groups of 8 x 8 for 256 by 256 ([Lesson 55](lesson:55#step-9), Step 9). For now it writes its sample in all five.
5. **The camera circles.** Frame f's eye is 5.5 from the middle, 2.3 above the point it looks at, f x step degrees
   round from +z. The picture goes to `GENERAL` each frame, is written, goes to `TRANSFER_SRC_OPTIMAL`, and is blitted
   onto the target pixel for pixel: with `--window` the target, a swapchain image, has no storage usage.

@plan
1. `Denoised.hpp`: the includes of the set layout, the pipelines, the acceleration structures, the buffer, the image and
   `Common/Maths.hpp`; the struct `Camera`, final: three `glm::mat4`, `viewProjection`, `inverseViewProjection`,
   `previousViewProjection`; a `glm::vec4` `eye`; four `uint32_t`, `frame`, `seed`, `hasHistory`, `padding`. The
   declarations of `BuildScene()`, `MakeImages()` and `MakePipelines()`; members: three optional
   `AccelerationStructure`s, `floor_`, `ball_`, `scene_`; an optional `Buffer`, `camera_`; an optional `Image`,
   `picture_`; the set layout, the allocator, one `VkDescriptorSet`, an optional `Pipeline` `trace_`, and `groups_`.
2. `Denoised.cpp`, in an unnamed namespace: `kGroup`, `8u`; `kPanels`, `5u`; the `static_assert` of 224 bytes; `kBalls`,
   the README's three centres and radii; the camera's numbers, `kRadius` `5.5f`, `kHeight` `2.8f`, `kFovY` `50.0f` (degrees),
   `kNear` `0.1f`, `kFar` `100.0f`, `kLookAt` of `0.0f`, `0.5f`, `0.0f`.
3. `Setup`: after `"device"`, `"scene"`, `"images"` and `"pipelines"`, returning `BuildScene()`, `MakeImages()` and
   `MakePipelines()`.
4. `BuildScene()`: as Lesson 146's App A: a lambda that builds a bottom level from a mesh; the plane and the sphere; the
   four [[instances]] with `MakeInstance()`; `BuildTopLevel()` into `scene_`.
5. `MakeImages()`: refuse a width that is not `kPanels` times the height with `InvalidArgument`; a lambda that builds an
   image of a width, the panel's height, a format, a usage and a name; the picture with it; then a `HostBuffer()` of one
   default `Camera` with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, named `"camera"`, into `camera_`.
6. `MakePipelines()`: a `DescriptorSetLayoutBuilder` with binding 0 a uniform buffer, 1 an acceleration structure, 2 a
   storage image, all for the compute stage; an allocator of one set with one of each; the set, written with the camera,
   the scene and the picture's [[view]] in `VK_IMAGE_LAYOUT_GENERAL`; `groups_` from `DispatchFor()` of one panel in
   groups of `kGroup` each way, checked by `ValidateDispatch()` against the limits `QueryComputeLimits()` gives for the
   device's `PhysicalHandle()`: a problem ends with `NotSupported`; a lambda that builds a compute pipeline from a
   shader, its path from `ShaderPath()`, with push constants when it is given a size; the pipeline of
   `Shaders/trace.comp` into `trace_`.
7. `ExecuteIteration`: the angle, the frame's index times `step_`, turned from degrees into radians by
   `glm::radians()`; the eye; the [[view]]-projection, `Perspective()` times `LookAt()`, with `kFovY` through
   `glm::radians()` too, since `Perspective()` takes its field of [[view]] in radians; the camera's
   matrix, its inverse, the eye, the frame and the seed; `Write()` and `Flush()`. Then, in place of the clear: the picture
   to `VK_IMAGE_LAYOUT_GENERAL`, the pipeline and the set bound, the dispatch, the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`, the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, one `vkCmdBlitImage()`
   of the whole picture, the target to its `FinalLayout()`.
8. `trace.comp`, new: the camera block, the scene and the picture; the lamp's, the sky's and the balls' numbers;
   `PcgHash()`, `NextUint()`, `NextFloat()`, `PixelRng()`; `OffsetRayOrigin()`; `Trace()`, one ray query that returns
   the custom index met, or -1, and the distance; `Put()`; `main` as the README's sample, written into all five panels.

@rules
the scene: the floor, custom index 0, and the three balls of the README, custom indices 1 to 3 | the shader finds a ball's normal from its centre by the custom index: a ball elsewhere is lit with the wrong normal.
the camera block in the README's order, 224 bytes | std140 is the shader's [[layout]]; a `static_assert` holds the C++ struct to it.
the sample: the stream `PixelRng(x, y, size, frame + 65536 x seed)`; two numbers for the lamp, then two for the sky, in that order | every check's range was measured with these numbers (Step 6, seeds 1 to 10).
the lamp's term `albedo / pi x radiance x cos(here) x l.y x 1.2^2 / d^2`, when `cos(here)` is above 0 and the shadow ray, tMax the distance x `(1 - 1e-4)`, meets nothing | one point drawn uniformly on a square of area 1.44: its estimate is the radiance times both cosines over d^2, times the area. The lamp faces down, so its cosine is `l.y`.
the sky's term `albedo x sky`, when the ray along the cosine-drawn direction meets nothing | drawn by the cosine, the cosine and the 1 / pi cancel: the estimate is the albedo times the sky.
the picture blitted onto the target, `VK_FILTER_NEAREST`, the same size | with `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16), and the checks read the picture's pixels as they are.

@checks

@hint
Lesson 146's App A, Steps 10 and 11, has the scene, the camera's ray and `Trace()`; Lesson 148's App A has the picture
and the blit. What is new is the sample: two rays from the point, one to the lamp, one to the sky. `MakePlane` and
`MakeSphere` are in `Common/Shapes.hpp`, `ValidateTriangles` and `MakeInstance` in `RayTracing/AccelerationInputs.hpp`,
the two builds in `RayTracing/AsBuild.hpp`, `DispatchFor`, `QueryComputeLimits` and `ValidateDispatch` in
`Pipelines/Compute.hpp`.

@pseudo
BuildScene: bottom(MakePlane(40, 1)), bottom(MakeSphere(1, 64, 32))
    floor (identity, 0); ball i: translate(centre) x scale(r), 1 + i
    BuildTopLevel -> scene_
MakeImages: width == 5 x height, else InvalidArgument
    picture_ = image(width, R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC)
    camera_ = HostBuffer(Camera{}, UNIFORM_BUFFER, "camera")
MakePipelines: bindings 0 uniform, 1 AS, 2 storage image; one set
    groups_ = DispatchFor(size x size, 8 x 8); trace_ = trace.comp
ExecuteIteration: camera from angle f x step; Write, Flush
    picture -> GENERAL; bind, dispatch; picture -> TRANSFER_SRC
    target -> TRANSFER_DST; blit; target -> FinalLayout()
trace.comp main: ray through the pixel; nothing met: sky everywhere
    p, n, albedo; origin = OffsetRayOrigin(p, n)
    rng = PixelRng(x, y, size, frame + 65536 x seed); x = 0
    lamp point from 2 numbers; if lit and visible: x += lamp term
    sky direction from 2 numbers; if nothing met: x += albedo x sky
    Put x in all five panels

@mine

@seen The scene appears, one sample a pixel, the same in all five panels: grainy everywhere, the near floor's grain 0.0604; the shadows soft and speckled, the sky blue above the far floor. 5 of 11: the floor's brightness, 0.3589, and four regions that one noisy frame happens to fall inside, two of the three history checks among them: those two fail again in Step 10 and are right from Step 11. Every grain check fails, and "The floor keeps its history" waits for Step 10.

## Step 10 · The history: an average, its moments, at the same pixel for now {think}

@job
Each pixel now keeps a history: the average of its samples, the moments (the mean of their brightness and of its
square), and how many frames the average holds; and the guides, its depth and normal. All five are kept twice, part 0
and part 1, in the formats of Lesson 151's plan: frame f writes part `f % 2` and reads the other, which frame f - 1
wrote. For now last frame's history is read at the same pixel. `show.comp`, new, draws panel 2, the average, and panel
5, the history's length; panels 3 and 4 show the average too, until the [[filters]] exist.

@idea
1. **The plan says what the images are.** `PlanDenoiser` ([Lesson 151](lesson:151#step-11), Step 11) of one panel and
   5 passes: the gaps 1 to 16, and its images, a history (`RGBA16F`), moments (`RG32F`), a history length (`R16_UINT`),
   guides (depth `R32F` and normal `RG16`), and a ping-pong pair; 42 bytes a pixel, 2,752,512 for one panel. The app
   keeps two of each of a frame's kinds, a ping-pong pair from Step 12 and a second pair from Step 13.
2. **Two parts, two sets.** A frame reads last frame's history while it writes its own: the same images cannot be
   both. Set k binds part k as "this frame's" (bindings 3 to 7) and the other part as "last frame's" (8 to 12); frame f
   binds set `f % 2`.
3. **The images keep what they hold.** [[Moved]] to `GENERAL` once, on frame 0, never from `UNDEFINED` again, which would
   let their contents go. A barrier at the start of every frame orders last frame's writes before this frame's reads,
   and one after the trace orders its writes before `show.comp` reads them. The tool is `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25), which records one memory barrier into a command buffer: here from the
   compute shader's storage writes to its storage reads and writes, as Lesson 148's App A used it.
4. **A running mean.** With n frames in the history, the newest counts `alpha = max(1 / (n + 1), 0.2)`: a plain mean
   for the first five frames, then 20% (Step 1's figure). The moments are averaged the same way, the mean of b and of
   b^2, b the sample's brightness: they become the variance in Step 13. A pixel with no history starts from its sample.
5. **The normal in two numbers.** `R16G16_SNORM` holds a unit normal as Lesson 97's octahedral pair
   ([Lesson 97](lesson:97#step-5), Step 5 there): the normal folded onto an octahedron and seen from above.
6. **The sky has no history.** A pixel that meets nothing stores the sky's colour, length 0 and depth 0: no [[surface]]
   has a depth of 0, so nothing ever takes it as its history.

@plan
1. `Denoised.hpp`: include `PathTracing/Denoiser.hpp`; `plan_`, a `DenoiserPlan`; five arrays of two
   optional `Image`s, `history_`, `moments_`, `length_`, `depth_`, `normal_`; `set_` becomes an array of two
   `VkDescriptorSet`s; `show_` beside `trace_`.
2. `MakeImages()`: `plan_` from `PlanDenoiser()` of the panel and `5u`; for k 0 and 1, the five images of the panel's
   size, storage usage: `VK_FORMAT_R16G16B16A16_SFLOAT`, `VK_FORMAT_R32G32_SFLOAT`, `VK_FORMAT_R16_UINT`,
   `VK_FORMAT_R32_SFLOAT`, `VK_FORMAT_R16G16_SNORM`, named with their part; log the plan's passes, first and last gap,
   and bytes.
3. `MakePipelines()`: bindings 2 to 12 storage images; two sets; 11 storage images a set; for k 0 and 1, set k
   written with the camera, the scene, the picture, part k's five and the other part's five, in the README's order;
   `show_` from `Shaders/show.comp`.
4. `ExecuteIteration`: `hasHistory`, 0 on frame 0, 1 after. On frame 0, the ten images to `VK_IMAGE_LAYOUT_GENERAL`.
   A lambda that records the barrier with `RecordMemoryBarrier()`: from the compute stage and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the compute stage and both `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; another that binds a pipeline and set f mod 2. The barrier, the trace, the barrier, `show_`'s dispatch, then
   the picture's transitions and the blit as before.
5. `trace.comp`: bindings 3 to 11 (last frame's normal is bound but not read); `kAlphaFloor`, `0.2`; `OctEncode()`,
   Lesson 97's; `Brightness()`. The sky stores its colour, zeros, length 0. A [[surface]]: panel 1 only; the depth, the w
   of this frame's clip position, and the normal, encoded; `from` the pixel itself; n, last frame's length there when
   `hasHistory`, else 0; the average and the moments from the sample, mixed with last frame's by alpha when n is above
   0; the length, n plus 1.
6. `show.comp`, new: panel 2 the history, panels 3 and 4 the history for now, panel 5 the length over 10, at most 1, on
   the README's ramp.

@rules
the images in the plan's formats, two parts; frame f writes part `f % 2` | Lesson 151's plan (Step 11 there); a frame must read last frame's part while it writes its own.
the images [[moved]] to `GENERAL` on frame 0 only | from `UNDEFINED` the contents are not kept: the history would be lost every frame. Never [[moved]] at all, `RunApps` stopped at stage 4: "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a22).
a barrier at the start of the frame, and after every pass | each pass reads what the one before wrote. With none between the trace and the [[filter]] (Step 12), `RunApps` stopped at stage 4 on `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards (run a21). The frame's first one is not measured here; Lesson 148 measured its own App A without it, and every check passed, the framework waiting on each frame's fence (Lesson 148, Step 6, run a15): checked only by reading it.
`alpha = max(1 / (n + 1), 0.2)`, the average and both moments mixed by it | Step 1. Alpha 1, every frame replacing the history: "Averaging over time leaves less grain" fails, 0.0604 (run a01). Without the floor of 0.2 every check passed, the grain 0.0199 (run a02): the floor is for a history that must follow a change, checked only by reading it.
the length `n + 1`, stored as it is | Step 13 trusts a variance only from 4 frames on; panel 5 shows it.
the sky: length 0 and depth 0 | no [[surface]] has depth 0, so the depth test (Step 11) never takes the sky as a history.

@checks

@hint
`imageLoad` of an `r16ui` image is a `uvec4`: the length is its `x`. Two sets made in a loop, each written with the
same list of images in which only the parts swap, keep the two from drifting apart. `RecordMemoryBarrier` is in
`Sync/Sync.hpp`.

@pseudo
plan_ = PlanDenoiser(size x size, 5)
for k in 0, 1: history_[k] RGBA16F, moments_[k] RG32F,
    length_[k] R16_UINT, depth_[k] R32F, normal_[k] RG16_SNORM
set k: camera, scene, picture, part k's five, part (1 - k)'s five
frame 0: the ten images UNDEFINED -> GENERAL
frame: barrier; trace with set f % 2; barrier; show; blit
trace.comp, after the sample: Put(panel 1, x)
    depth = w of viewProjection x p; normal = OctEncode(n)
    from = pixel; n = hasHistory ? lastLength[from] : 0
    mean = x; m = (b, b x b)
    if n > 0: alpha = max(1 / (n + 1), 0.2)
              mean = mix(lastHistory, x, alpha)
              m = mix(lastMoments, m, alpha)
    store mean, m, n + 1

@mine

@seen Panel 2 is smoother, and smeared: each pixel averages what its own pixel saw while the camera turned, not its own [[surface]], so every ball drags a blur behind it, a green trail behind the green ball; and the history panel is gold nearly everywhere, the floor the red ball uncovered too, 0.7333. 5 of 11: the average's grain, 0.0214, passes; the trail's region, 0.5541, and the uncovered floor's history fail.

## Step 11 · Reprojection: the same surface, not the same pixel {think}

@job
`trace.comp` finds last frame's history where last frame's camera put the point, as Lesson 147 did, and takes it only
when last frame saw the same [[surface]] there. `ExecuteIteration` sends last frame's [[view]]-projection matrix, and
keeps this frame's for the next.

@idea
1. **Where was this point last frame?** Last frame's matrix takes the point to last frame's clip position; divided by
   its w and [[moved]] from -1..1 to 0..size, it is last frame's pixel, rounded down ([Lesson 147](lesson:147#step-11),
   Steps 11 and 12 there).
2. **Off screen: no history.** A point last frame did not see within the picture has nothing to read: the test comes
   before any read.
3. **Hidden: no history.** Last frame's pixel may have seen something else, a ball in front: the depth stored there
   must be within 1% of the point's depth in last frame's [[view]], the w of that same clip position
   ([Lesson 147](lesson:147#step-13), Step 13 there). Floor a ball uncovered this frame fails it, and starts again.
4. **The matrix is the app's to keep.** The GPU does not remember last frame's camera; the app sends it, frame 0
   sending its own.

@plan
1. `Denoised.hpp`: `previousViewProjection_`, a `glm::mat4` of `1.0f`.
2. `ExecuteIteration`: the camera's `previousViewProjection` is this frame's on frame 0, else `previousViewProjection_`;
   after the command buffer ends, `previousViewProjection_` becomes this frame's.
3. `trace.comp`: `last`, the previous matrix times the point; `from`, the floor of its x and y over w, times 0.5, plus
   0.5, times `size`. n is last frame's length at `from` only when `hasHistory` is 1, `from` is at least 0 and below
   `size` in both, and last frame's depth there is within `0.01` times `last.w` of `last.w`.

@rules
last frame's pixel `floor((clip.xy / clip.w x 0.5 + 0.5) x size)` of `previousViewProjection x (p, 1)` | Lesson 147. Without reprojection, the history read at the same pixel: the floor the red ball uncovered keeps the ball's history, 0.6398, and the shadow under the green ball fills, 0.2380 (run a09). The matrix not kept, this frame's sent: the same, 0.6430 and 0.2381 (run a10). Not divided by w: no pixel finds its history, "The floor keeps its history" fails, 0.2405 (run a11).
the off-screen test before any read | Vulkan promises nothing for an image read outside the image without robustness features. Left out, every check's value came out the reference's (run a13): checked only by reading it.
the depth test: last frame's depth within 1% of `last.w` | Lesson 147, Step 13. Without it the floor a ball uncovered takes the ball's history, and a green trail follows the green ball: 0.3431 (run a12). Tested against this frame's depth: "The floor keeps its history" fails, 0.7105 (run a14).

@checks

@hint
Lesson 147's App A, Steps 11 to 13, and Lesson 148's App A, Step 13, did the same with other names. Test that `from`
is inside before the depth test reads there.

@pseudo
ExecuteIteration: previous = frame 0 ? viewProjection
                                     : previousViewProjection_
    ... after vkEndCommandBuffer: previousViewProjection_ = this one
trace.comp: last = previousViewProjection x (p, 1)
    from = floor((last.xy / last.w x 0.5 + 0.5) x size)
    n = 0
    if hasHistory and from inside 0 .. size - 1
       and |lastDepth[from] - last.w| <= 0.01 x last.w:
        n = lastLength[from]

@mine

@seen The trails are gone: each pixel's history follows its [[surface]], and the history panel shows dark crescents behind each ball, the floor the turn uncovered, 0.3949, and a dark edge where the picture's left side came into [[view]]. 7 of 11: the history checks pass. The [[filter]] checks wait for Steps 12 and 13.

## Step 12 · Lesson 151's filter, as five dispatches {think}

@job
`filter.comp`, new: one a-trous pass of Lesson 151, in GLSL, guided by depth and normal, from one image of a ping-pong
pair into the other. The app makes the pair, "plain ping" and "plain pong" (bindings 13 and 14), a pipeline with 8
bytes of push constants, `Denoised::FilterPass` (the iteration and its gap), and dispatches it five times a frame with
the plan's gaps, a barrier after each. `trace.comp` writes the average into plain ping; `show.comp` draws plain pong,
where five passes end, in panel 3.

@idea
1. **One pass, Lesson 151's** (`ATrousIteration`, [Lesson 151](lesson:151#step-10), Step 10): the 25 taps
   `p + (dx, dy) x gap`, each weighed by the B3-spline's `k[dx + 2] x k[dy + 2]` (Step 8 there) times the two guides
   (Step 9 there), summed and divided by the weights used. A tap outside the panel or on the sky is skipped; the sky's
   own pixels are copied.
2. **The depth weight wants a gradient.** How much depth changes from one pixel to the next on this [[surface]]: across,
   the smaller of the changes to the left and to the right, so that a neighbour on another [[surface]] does not count as
   a slope; down, the same; the gradient is the larger. A tap `|(dx, dy)| x gap` away may differ by that many
   gradients before it counts for less.
3. **Ping and pong take turns.** Pass i reads ping and writes pong when i is even, the other way round when it is odd;
   after five passes the result is in pong. The plan's gaps, 1, 2, 4, 8, 16, come as push constants.
4. **What it cannot see.** Depth and normal stop the blur at a ball's edge; a shadow lies on the flat floor, at the same
   depth as the lit floor beside it, and five passes reaching 125 pixels across pour the light into it. Panel 3 shows
   that; Step 13 is the cure.

@plan
1. `Denoised.hpp`: the struct `FilterPass`, final: `uint32_t` `iteration` and `gap`; `plainPing_` and `plainPong_`,
   optional `Image`s; `filter_` beside `trace_` and `show_`.
2. `MakeImages()`: plain ping and plain pong, `VK_FORMAT_R16G16B16A16_SFLOAT`, storage usage.
3. `MakePipelines()`: bindings 2 to 14; 13 storage images a set; plain ping and plain pong at 13 and 14 in both sets;
   `filter_` from `Shaders/filter.comp` with `sizeof()` of `FilterPass` bytes of push constants.
4. `ExecuteIteration`: plain ping and pong to `GENERAL` on frame 0 too; after the trace's barrier, bind `filter_`, and
   for i from 0 to 4: push i and the plan's `stepWidths` of i, dispatch, barrier.
5. `trace.comp`: plain ping at 13; the sky writes its colour there, a [[surface]] its average, alpha 0 for now.
6. `filter.comp`, new: depth, normal, plain ping and pong; the push constants; `kB3`, `kSigmaNormal` `128.0`;
   `OctDecode()`, Lesson 97's; `DepthWeight()` and `NormalWeight()`, Lesson 151's with sigmaDepth 1; `Read()` and
   `Write()` by the iteration's parity; `DepthGradient()`; `main` as the README's pass.
7. `show.comp`: plain pong at 14 into panel 3.

@figure denoised_again

@rules
the taps `p + (dx, dy) x gap`, the gap from the plan's `stepWidths` | Lesson 151, Steps 8 and 11. Taps 1 apart in every pass: Lesson 151's [[filter]] reaches 10 pixels each way and keeps the shadow, and "Lesson 151's [[filter]], reaching 125 pixels, blurs the green ball's shadow away" fails, 0.2543 (run a18).
the weight `k[dx + 2] x k[dy + 2] x DepthWeight x NormalWeight`, the sum divided by the weights used | Lesson 151, Steps 9 and 10. Not divided: the floor comes out 0.0060, "[[Filtering]] keeps the floor's brightness" fails (run a19).
`DepthWeight(z_p, z_q, gradient, |(dx, dy)| x gap)`, sigmaDepth 1, the gradient as idea 2 | Lesson 151, Step 9. A gradient of 0: the red ball's grain 0.0247, "Lesson 151's [[filter]] smooths the red ball" fails (run a17). The depth weight left out: every check passed, Lesson 151's shadow 0.4082 (run a15): on this scene the normal weight refuses the same taps; checked only by reading it.
`NormalWeight`, `max(0, n_p . n_q)^128` | Lesson 151, Step 9. Left out: the lit floor is poured onto the green ball's underside, 0.2741 (run a16).
pass i reads ping and writes pong when i is even; panel 3 is plain pong | after five passes the result is in pong. Panel 4 read from ping in Step 13 (four passes): every check passed (run a20), checked only by reading it.

@checks

@hint
Lesson 151's `DepthWeight` takes a sigma; here it is 1, so leave it out. `Read()` and `Write()` hide the parity: the
pass's loop never says ping or pong. Skip the sky by its depth of 0, both the pixel and its taps.

@pseudo
filter.comp: if depth[p] <= 0: Write(p, Read(p)); return   (the sky)
    nP = OctDecode(normal[p]); g = DepthGradient(p)
    for dy, dx in -2 .. 2: q = p + (dx, dy) x gap
        skip q outside the panel, or on the sky
        w = kB3[dx + 2] x kB3[dy + 2]
          x DepthWeight(zP, zQ, g, |(dx, dy)| x gap)
          x NormalWeight(nP, OctDecode(normal[q]))
        sum += w x Read(q).rgb; weights += w
    Write(p, (sum / weights, 0))
Read/Write: even iteration: ping -> pong; odd: pong -> ping
ExecuteIteration: for i in 0 .. 4: push {i, stepWidths[i]};
    dispatch; barrier

@mine

@seen Panel 3 is smooth: the floor and the balls, the balls' edges sharp, and the shadows washed into the lit floor, the green ball's 0.3890. 9 of 11. Panel 4 still shows the average: its floor's grain, 0.0222, and the short history's, 0.1838, wait for Step 13.

## Step 13 · The noise as a guide {think}

@job
The second [[filter]]: the same five passes on a second pair, ping and pong (bindings 15 and 16), with a third weight,
the brightness guide of Step 2, and the variance carried from pass to pass in alpha. `trace.comp` gives each pixel's
variance to both pairs, from its moments, and a variance of 1 to a history of fewer than 4 frames. `FilterPass` gains
`byNoise`: 0 for Lesson 151's [[filter]], 1 for this one. Panel 4 shows pong.

@idea
1. **A pixel knows its noise.** The moments give the variance of one sample, `E[b^2] - E[b]^2`, at least 0 (Step 1).
2. **A short history does not.** One frame's moments give a variance of 0, two or three frames a rough one: such a pixel
   would refuse every tap, and floor just uncovered would stay grainy. Taken as 1 there, the brightness guide steps
   aside, and depth and normal alone guide the [[filter]] until the history holds 4 frames.
3. **The guide.** A tap whose brightness differs from this pixel's by more than its noise explains counts for little:
   `exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4))` (Step 2's figure). The shadow under a ball is darker than the
   lit floor by far more than the noise: the lit floor is refused.
4. **Each pass says how noisy it left the picture.** The variance of a weighted mean is the sum of the squared weights
   times the variances, over the square of the weights' sum. Written in alpha, the next, wider pass compares against the
   noise that is left (Step 3 measured it shrink).
5. **One shader, two [[filters]].** The push constant `byNoise` picks the pair and whether the third weight is used: the two
   panels differ by that weight alone.

@plan
1. `Denoised.hpp`: `byNoise` in `FilterPass`, after `gap`; `ping_` and `pong_`.
2. `MakeImages()`: ping and pong, as plain ping and pong.
3. `MakePipelines()`: bindings 2 to 16; 15 storage images a set; ping and pong at 15 and 16.
4. `ExecuteIteration`: ping and pong to `GENERAL` on frame 0; the passes in two loops, `byNoise` 0 then 1, each pass
   pushed i, the plan's `stepWidths` of i, and `byNoise`.
5. `trace.comp`: ping at 15; the sky writes its colour there too. The variance, 1 when n plus 1 is below 4, else the
   larger of 0 and the mean square less the square of the mean; the average and the variance into plain ping and ping.
6. `filter.comp`: ping and pong; `byNoise`; `kSigmaBrightness` `4.0`; `BrightnessWeight()` and `Brightness()`; `Read()`
   and `Write()` pick the pair by `byNoise`; with `byNoise` 1, each tap's weight times the brightness weight of this
   pixel's and the tap's brightness and this pixel's variance; the sum of the squared weights times the taps' variances,
   over the square of the weights, into alpha.
7. `show.comp`: pong at 16 into panel 4.

@figure guide_again

@rules
the variance `max(m2 - m1^2, 0)` | Step 1. The mean not squared, `m2 - m1`: the variance 0 wherever the brightness is below 1, every tap that differs refused, "The noise-guided [[filter]] smooths the floor" fails, 0.0222 (run a03). The moments not averaged, this frame's alone: the same, 0.0222 (run a08).
a variance of 1 while the history holds fewer than 4 frames | idea 2. Trusted there: the floor the green ball uncovered stays grainy, 0.1752 (run a07).
the brightness weight `exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4))`, only with `byNoise` 1 | Step 2. Left out: the lit floor poured into the shadow under the green ball, 0.3668 (run a04). Dividing by the variance, not its root: too strict, the floor's grain 0.0160 (run a06). The 1e-4 keeps a pixel with no noise from dividing by 0.
the variance carried: the sum of `w^2 x variance_q` over the square of the weights' sum | Step 4. Not carried, each pass passing on what it read: the shadow 0.2880 (run a05).

@checks

@hint
`Read()` and `Write()` now choose among four images: write them with `byNoise` first, then the parity. Read this pixel's
value and variance once, before the taps; the variance's sum uses the weight after the brightness weight.

@pseudo
trace.comp: variance = n + 1 < 4 ? 1 : max(m.y - m.x x m.x, 0)
    plainPing[p] = ping[p] = (mean, variance)
filter.comp: bP = Brightness(Read(p).rgb); varP = Read(p).a
    in each tap:
        if byNoise: w x= exp(-|bP - bQ|
                             / (4 x sqrt(max(varP, 0)) + 1e-4))
        sum += w x tap.rgb; vsum += w x w x tap.a; weights += w
    Write(p, (sum / weights, vsum / (weights x weights)))
ExecuteIteration: for byNoise in 0, 1: for i in 0 .. 4:
    push {i, stepWidths[i], byNoise}; dispatch; barrier

@mine

@seen All five stages pass, 11 of 11: App A is done. Panel 4 keeps the shadow under the green ball dark, 0.1231, where panel 3 washed it out, and its floor is as smooth, 0.0092.

## Step 14 · App B: the app, its option, and a device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Footprints.hpp` and `Footprints.cpp`. The class
`Apps::Footprints` declares one option of its own, `--seed` (152); makes a device for compute; and each frame clears the
target to one dark grey and leaves it in the layout the framework expects. A device that cannot be made comes back from
`Setup` as an error.

@idea
1. **The same start as App A**, without the ray tracing: App B works out its scene in the shader, a floor and two
   balls, with no acceleration structure, so the app asks for compute and nothing more. A queue that can draw is
   asked for already: `DeviceFeatureSet` has `GraphicsOperations` on by default, and App B needs it, for the blit onto
   the target and for Step 19's rings.
2. **One option.** The seed, mixed into every pixel's random numbers; the camera does not [[move]], so there is no
   step.
3. **The frame starts from nothing**, as in Step 8: the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, cleared,
   then to its `FinalLayout()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Footprints.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Footprints`.
2. `Footprints.hpp`: the class `Footprints`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup` and `ExecuteIteration`, and a `uint32_t` member `seed_` of `152u`.
3. `Footprints.cpp`: the constructor passes `"Footprints"` and a one-line brief to
   `App`, then `AddOption()` of `"seed"` into `seed_`.
4. `Setup`: `RunSteps()` of `"device"`: a `DeviceFeatureSet`, `ComputeOperations()`, `CreateDevice()` given it, [[moved]]
   in.
5. `ExecuteIteration`: as Step 8's.

@rules
the class `Apps::Footprints` in `Source/Footprints.hpp` and `Source/Footprints.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the option `seed` 152 | the checks run with it; seeds 1 to 10 passed too (Step 6).

@checks

@hint
Step 8's files, with another name, one option and `ComputeOperations()` alone.

@pseudo
main(argc, argv): return Run<Apps::Footprints>(argc, argv)
Footprints(): App("Footprints", "Where a spatiotemporal filter ...")
    AddOption("seed", "Mixed into every pixel's ...", seed_)   152
Setup: RunSteps("Setup", { "device": features; ComputeOperations()
                           return CreateDevice(move(features)) })
ExecuteIteration: the grey clear of Step 8

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 6, by accident: a grey has no grain.

## Step 15 · The scene, its average, and the guides {think}

@job
`scene.comp`, new: one sample a pixel of a floor and two balls under a square lamp and the sky, worked out in the shader;
the average over the frames so far and the moments; the guides, the depth with its gradient and the normal.
`compose.comp`, new: the average in all three panels, a white dot at each of the four sparks in the first. The app
makes the picture and the four images of the panel's size, the [[view]]'s uniform buffer, written once with the camera
and the sparks, one set of six bindings, two compute pipelines, and each frame writes its index into the buffer.

@idea
1. **No acceleration structure.** A floor at y = 0 and two balls: a ray meets the plane where its height reaches 0, and
   a ball where the quadratic of its distance to the centre has a root. The nearest wins.
2. **The same sample as App A**, a point on the lamp and a direction of the sky, each counted if nothing is in the way,
   with Lesson 139's `PixelRng`. Rays start a thousandth off the [[surface]], along its normal.
3. **A still camera.** Each pixel's history is its own: the average and the moments are mixed by `1 / (frame + 1)`, a
   plain mean of 8 frames, no reprojection.
4. **The gradient, exactly.** The ray through the next pixel across, and the next down, meets the plane tangent to this
   point at a w of its own: the larger change from this pixel's w is the gradient, the slope the depth weight allows. A
   ball's edge does not spoil it: it is the tangent plane's, not a neighbour's.
5. **The [[view]] is written once.** The camera, its inverse, the eye, the sparks and the seed do not change; each
   frame writes only its index, at its offset in the block, and flushes.

@plan
1. `Footprints.hpp`: the includes; `kSparks`, `4u`; the struct `View`, final: two `glm::mat4`, `viewProjection` and
   `inverseViewProjection`; a `glm::vec4` `eye`; four `glm::vec4` `sparks`; `uint32_t` `frame`, `seed`, and two of
   padding. `MakeImages()`, `MakePipelines()`; `view_`; optional `Image`s `picture_`, `mean_`, `moments_`, `depth_`,
   `normal_`; the set layout, the allocator, `set_`; `scene_` and `compose_`; `groups_`.
2. `Footprints.cpp`, in an unnamed namespace: `kGroup`, `kPanels` `3u`, the `static_assert` of 224 bytes; the camera's
   numbers; `kSparkPixels`, the README's four. `Setup`: `"images"` and `"pipelines"`.
3. `MakeImages()`: the width three times the height, else `InvalidArgument`; a lambda for an image of a width, the
   panel's height, a format, a usage, a name and a sample count, 1 by default; the picture; the average
   `VK_FORMAT_R16G16B16A16_SFLOAT`, the moments and the depth `VK_FORMAT_R32G32_SFLOAT`, the normal
   `VK_FORMAT_R16G16B16A16_SFLOAT`. Then the `View`: `Perspective()` times `LookAt()`, the README's 45 degrees turned
   into radians by `glm::radians()` (`Perspective()` takes radians); the inverse, the eye, the sparks, the seed; a
   `HostBuffer()` of it, uniform buffer usage, named `"view"`.
4. `MakePipelines()`: binding 0 the uniform buffer, 1 to 5 storage images; one set, written in that order; the groups,
   as in Step 9: `DispatchFor()`, then `ValidateDispatch()` against `QueryComputeLimits()`, a problem `NotSupported`;
   the compute pipelines of `Shaders/scene.comp` and `Shaders/compose.comp`.
5. `ExecuteIteration`: `Write()` of the frame's index at `offsetof()` of `View` and `frame`, `Flush()`; on frame 0 the
   four images to `GENERAL`; the picture to `GENERAL`; a barrier; the scene pass; a barrier; the compose pass; the blit.
6. `scene.comp` and `compose.comp`: the README's.

@rules
the scene, the lamp, the sky and the numbers drawn in the README's order | the checks' ranges were measured with them.
the average and the moments mixed by `1 / (frame + 1)` | a plain mean of 8 still frames: Step 18's variance is the variance of one sample, from those moments.
the gradient from the tangent plane at the next pixel across and down | the depth weight's slope (Lesson 151, Step 9): the floor recedes, and without it every tap up or down the floor would be an edge.
the [[view]] block in the README's order, 224 bytes, the frame written at its offset | std140; a `static_assert` holds the struct to the shaders' block.

@checks

@hint
App A's `trace.comp` has the sample; here `Hit()` takes the place of `Trace()`, with the plane and two balls worked out
by hand. `offsetof` gives the offsets.

@pseudo
scene.comp: d = ray through the pixel; what, t = Hit(eye, d)
    p, n, albedo; x = lamp term if nothing in the way
                    + sky term if the sky ray meets nothing
    frame 0: mean = x, m = (b, b x b); else mix by 1 / (frame + 1)
    w = (viewProjection x p).w
    gradient = max over across, down: |w of the ray to the next
               pixel, met with the tangent plane, - w|
    store mean, m, (w, gradient), n
compose.comp: panel 1 the average, white within 1 of a spark;
    panels 2 and 3 the average, for now

@mine

@seen The scene appears in all three panels: a floor and two balls from above, the lamp's light at the upper left, the balls' shadows soft and grainy, white dots at the four sparks in the first panel. 1 of 6: the lit floor's brightness, 0.4672. The shadow's grain, 0.0433, waits for the passes.

## Step 16 · Five passes, from tiles in shared memory {think}

@job
`footprint.comp`, new: one a-trous pass guided by depth and normal, each workgroup working from a 12 x 12 tile in shared
memory. The app makes ping and pong (bindings 6 and 7), the pipeline with 8 bytes of push constants, `FilterPass`, and
dispatches five passes a frame, gaps 1 to 16, a barrier after each. `scene.comp` writes the average into ping;
`compose.comp` shows pong in panels 2 and 3. A panel whose height is not a multiple of 128 ends `Setup` with
`InvalidArgument`.

@idea
1. **Every tap from global memory is 25 reads a pixel a pass.** Neighbouring pixels read mostly the same taps: a
   workgroup that loads them once into shared memory, and reads them from there, reads each from the image once
   ([Lesson 57](lesson:57#step-2), Step 2 there: the tile and its halo).
2. **The lattice.** With gap g, a pixel's taps are g apart. A workgroup of 8 x 8 neighbouring pixels would need a tile of
   8 + 4g each way; a workgroup of 8 x 8 pixels **g apart** finds all their taps on one lattice of 12 x 12 points, 8
   and a halo of 2 on every side, at every gap (the figure). Workgroup `group` takes the lattice `group % g` and the
   block `group / g`; at gap 16 a block spans 128 pixels, so the panel's height must be a multiple of 128.
3. **Loaded, then a barrier, then read.** 64 invocations load 144 points, invocation k the points k, k + 64 and k +
   128; a point outside the panel is marked by a depth of -1. `barrier()` ([Lesson 57](lesson:57#step-3), Step 3 there)
   holds every invocation until all have loaded: only then may any read another's points.
4. **The guides go in the tile too.** The weights need each tap's depth and normal; the gradient is only the pixel's
   own, read from the image.
5. **4,608 bytes, then 5,184.** 144 points of a colour and of a normal with its depth, 32 bytes each; from Step 17
   a spark too, 4 bytes more: well inside the 32,768 this GPU allows (`maxComputeSharedMemorySize`).

@figure lattice_again

@plan
1. `Footprints.hpp`: `FilterPass`, `uint32_t` `iteration` and `gap`; `ping_` and `pong_`; `filter_`.
2. `Footprints.cpp`: `kPasses`, `5u`. `MakeImages()`: the height a multiple of `kGroup` shifted by `kPasses` less 1, else
   `InvalidArgument`; ping and pong, `VK_FORMAT_R16G16B16A16_SFLOAT`.
3. `MakePipelines()`: bindings 1 to 7, 7 storage images; `filter_` from `Shaders/footprint.comp` with `sizeof()` of
   `FilterPass`.
4. `ExecuteIteration`: ping and pong to `GENERAL` on frame 0; after the scene's barrier, bind `filter_`; for i from 0
   to 4: push i and 1 shifted left by i, dispatch, barrier.
5. `scene.comp`: ping at 6, the average with alpha 0 for now.
6. `footprint.comp`, new: the README's bindings and push constants; `kTile` `12`; two shared arrays, the colours,
   the guides (the normal, and the depth in w), 144 each; `DepthWeight()` and `NormalWeight()`, Lesson 151's; `main`:
   the lattice, the block, the first point; the load loop; `barrier()`; the pixel and its tile index; the 25 taps from
   the tile; the result into pong (even) or ping (odd).
7. `compose.comp`: pong at 7 into panels 2 and 3.

@rules
a workgroup's pixels `lattice + gap x (block x 8 + local)`, its tile from `lattice + gap x (block x 8 - 2)`, g apart | idea 2. The pixels taken as 8 x 8 neighbours while the tile is the lattice: the shadow's grain 0.0625 (run b09). The tile loaded from neighbouring pixels: the [[filtered]] panel black, 0.0000 (run b10).
all 144 points loaded, by `k`, `k + 64` and `k + 128` | the halo is 80 of the 144. One point an invocation, no halo: the [[filtered]] panel black, 0.0000, the taps reading shared memory nothing wrote (run b08). Vulkan promises nothing about what such memory holds (Lesson 57, Step 5): black is what lavapipe gave here.
`barrier()` after the loads, before any read | Lesson 57, Step 3. Left out: the shadow's grain 0.0369 and its footprint 0.1489, "The [[filter]] smooths the orange ball's shadow" fails (run b07). It is a race: in the four runs kept these two values came out the same, and the lit floor's brightness did not, 0.4216 once and 0.4223 three times (Step 6); another GPU, or another run, may give others.
a barrier between the scene pass and the first pass, and after every pass | each reads what the last wrote. Left out after the scene: `RunApps` stopped at stage 4 on `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards (run b14).

@checks

@hint
Draw the lattice for gap 2 on paper first: workgroup (0, 0) takes the even pixels of the top-left 16 x 16, workgroup
(1, 0) the odd columns of the same. The tile's centre for the invocation at `local` is the point `local + 2`.

@pseudo
g = gap; lattice = group % g; block = group / g
first = lattice + g x (block x 8 - 2)
for k = invocation; k < 144; k += 64:
    at = first + g x (k % 12, k / 12)
    outside: guide[k].w = -1; else colour[k], guide[k] from images
barrier()
p = lattice + g x (block x 8 + local); c = (local.y + 2) x 12
                                             + local.x + 2
for dy, dx in -2 .. 2: k = c + dy x 12 + dx; skip guide[k].w < 0
    w = kB3 x kB3 x DepthWeight x NormalWeight; sum, weights
store sum / weights into pong (even) or ping (odd)

@mine

@seen Panels 2 and 3 are [[filtered]]: the floor smooth, 0.0235 in the shadow, the balls' edges sharp. 2 of 6. The footprints wait for Step 17.

## Step 17 · Four sparks, and their footprints {think}

@job
The passes carry four sparks: `scene.comp` writes spark ping, 1 at the four sparks' pixels and 0 everywhere else; each
pass loads the sparks into its tile beside the colours and writes the weighted sum of the sparks over the weights
into spark pong or spark ping, with the colour's own weights. `compose.comp` draws panel 3: the [[filtered]] picture
dimmed, and each spark's spread on a heat scale. The app makes spark ping and spark pong (bindings 8 and 9).

@idea
1. **A pass is a weighted mean.** The value at p after a pass is the sum of `w_pq x value_q` over the weights. Fed an
   image that is 1 at s and 0 elsewhere, the result at p is `w_ps` over p's weights: how much of s went into p.
2. **Five passes, carried.** Pass after pass with the same weights as the colour, the spark ends where the colour's
   value came from: its footprint. The weights are the colour's, so they come from the colour's guides; the spark only
   rides along.
3. **A scale of tens.** What a spark leaves at a pixel ranges from about 1 down to 1e-4 and below: the heat is `1 +
   log10(s) / 4`, 0 at 1e-4, 1 at 1, so a pixel holding a thousandth is a quarter lit.
4. **Depth and normal alone, for now.** The footprints stop at the balls' edges and spread over the floor, shadow and
   light alike, as far as the gaps reach: Step 18 adds the guide that stops them at a shadow.

@plan
1. `Footprints.hpp`: `sparkPing_` and `sparkPong_`.
2. `MakeImages()`: both, `VK_FORMAT_R32_SFLOAT`. `MakePipelines()`: bindings 1 to 9, 9 storage images. On frame 0 both
   to `GENERAL`.
3. `scene.comp`: spark ping at 8; 1 where the pixel is one of the four sparks, else 0.
4. `footprint.comp`: spark ping and pong at 8 and 9; a shared array of 144 floats; the load reads the spark of the
   iteration's image; each tap adds its weight times its spark; the sparks' sum over the weights into spark pong (even)
   or spark ping (odd).
5. `compose.comp`: spark pong at 9; `Heat()` and `HeatColour()`; panel 3, `0.3f` times the [[filtered]] colour plus the
   heat's colour.

@rules
the sparks weighed by the colour's weights and divided by the same sum | idea 1. Summed but not divided: the lit floor's footprint 0.1997, "On the lit floor a spark's footprint reaches 12 pixels" fails (run b06).
the sparks at the README's four pixels, 1 each | the checks read the footprints where these sparks put them.
the heat `clamp(1 + log10(s) / 4, 0, 1)`, 0 for a share of 0 | the checks read the heat's brightness.

@checks

@hint
The spark is one more float in the tile and one more sum in the taps' loop; nothing else in the pass changes. GLSL's
`log` is the natural logarithm: divide by `log(10.0)`.

@pseudo
scene.comp: sparkPing[p] = p is one of the 4 sparks ? 1 : 0
footprint.comp: load: spark[k] = even ? sparkPing[at] : sparkPong[at]
    in each tap: s += w x spark[k]
    store s / weights into sparkPong (even) or sparkPing (odd)
compose.comp: h = s <= 0 ? 0 : clamp(1 + log10(s) / 4, 0, 1)
    panel 3 = 0.3 x filtered + (min(1.6 h, 1), h^2, 0.6 h^3)

@mine

@seen Panel 3 shows the footprints: the spark on the orange ball stays on it, the one beside the teal ball stops at the ball's edge, and all spread over the floor, shadow and light alike: the shadow's spark reaches the lit floor, 0.1457. 3 of 6.

## Step 18 · The noise as a guide, and the footprints it draws {think}

@job
The brightness guide of Step 2 in `footprint.comp`: each tap weighed by how far its brightness differs from the pixel's
against the pixel's noise, and the variance carried in alpha from pass to pass. `scene.comp` writes the variance of one
sample into ping's alpha, from the moments.

@idea
1. **The variance from the moments**, as App A's, Step 13: `max(E[b^2] - E[b]^2, 0)`. After 8 frames every pixel's
   history holds 8 frames, so no pixel needs App A's stand-in for a short history.
2. **The same weight as App A's** guided [[filter]]. In the tile it needs nothing new: the colour's alpha is already
   there, beside the colour.
3. **What the footprints show.** On the lit floor the samples scatter and the guide forgives: the footprint spreads.
   In the shadow, a step down in brightness far past the noise: the footprint stays in it. Beside the teal ball, the
   footprint keeps to the lit floor and out of the orange ball's shadow. Two things the guide does not do: a footprint
   is grainy, since the guide judges each tap by its own noisy brightness; and an outlier keeps itself, a pixel brighter
   or darker than all its neighbours' noise explains refusing them all.

@plan
1. `scene.comp`: ping's alpha the larger of 0 and the mean square less the square of the mean.
2. `footprint.comp`: `kSigmaBrightness` `4.0`; `BrightnessWeight()` and `Brightness()`; this pixel's brightness, once;
   each tap's weight times the brightness weight with this pixel's variance, the tile centre's alpha; the sum of the
   squared weights times the taps' alphas, over the square of the weights, into the result's alpha.

@rules
the variance `max(m2 - m1^2, 0)` of the averaged moments | Step 1. The moments not averaged, or the mean not squared: the variance 0, the guide refuses every tap that differs at all; the shadow's grain 0.0435 and the lit footprint 0.1986 (runs b04 and b05).
the brightness weight `exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4))` | Step 2. Left out: the shadow's footprint spreads onto the lit floor, 0.1457, and beside the teal ball into the shadow, 0.1459 (run b01). Dividing by the variance, not its root: the lit footprint 0.2175 (run b03).
the variance carried: the sum of `w^2 x variance_q` over the square of the weights' sum | Step 4. Not carried: 0.1178 and 0.1350 (run b02).

@checks

@hint
App A's Step 13 in the tile: the tap's variance is `tileColour[k].w`, the pixel's is the centre's.

@pseudo
scene.comp: ping[p] = (mean, max(m.y - m.x x m.x, 0))
footprint.comp: bP = Brightness(colour[centre].rgb)
    in each tap: w x= exp(-|bP - Brightness(tap.rgb)|
                         / (4 x sqrt(max(c.w, 0)) + 1e-4))
                 vsum += w x w x tap.w
    alpha out = vsum / (weights x weights)

@mine

@seen The footprints change shape: the shadow's spark stays in the shadow, 0.0625, the one beside the teal ball keeps out of the orange ball's shadow, 0.0569, and the lit floor's spreads widest. 5 of 6: the rings wait for Step 19.

## Step 19 · Rings drawn with 4 samples {think}

@job
A ring around each spark in panel 3, two standard deviations of the unguided passes from it: drawn by a graphics
pipeline into an image of 4 samples a pixel, resolved into an image of one, `rings` (binding 10), which `compose.comp`
reads and mixes towards white by its alpha. A GPU that cannot draw `R8G8B8A8_UNORM` with 4 samples ends `Setup` with
`NotSupported`.

@idea
1. **How far the passes would reach unguided.** Each pass's B3-spline has a variance of `gap^2` along x (its taps at -2
   to 2 gaps, weighed 1/16, 1/4, 3/8, 1/4, 1/16: `2 x (1/4 x 1 + 1/16 x 4) = 1` gap squared); five passes add up to 1
   + 4 + 16 + 64 + 256 = 341, a standard deviation of 18.5 pixels. The ring, at twice that, 36.9 pixels, is the size of
   a footprint with no guide.
2. **Thin and round: the case for samples.** A ring 2 pixels wide drawn with one sample a pixel is a staircase: each
   pixel all ring or all floor. With 4 samples ([Lesson 45](lesson:45#step-5), Step 5 there) a pixel on the edge is
   covered by some of them, and the resolve averages them: half covered, half white.
3. **Choose, then draw, then resolve.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13 there) asks the
   format, 4 wanted; the image and the pipeline both of 4; `MakeResolvingColorAttachment`
   ([Lesson 45](lesson:45#step-15), Step 15 there) clears the samples to (0, 0, 0, 0) and resolves them, averaged, into
   the one-sample image when the rendering ends. The samples are not stored: the image is transient.
4. **Then a compute pass reads it.** The resolved image goes from `COLOR_ATTACHMENT_OPTIMAL` to `GENERAL`, the layout
   its storage-image descriptor names, and the transition is also the barrier between the resolve's writes and the
   compose pass's reads.

@plan
1. `Footprints.hpp`: `samples_`, a `VkSampleCountFlagBits` of `VK_SAMPLE_COUNT_1_BIT`; `ringSamples_` and `rings_`;
   `ring_`.
2. `MakeImages()`: `ChooseSampleCount()` of `VK_FORMAT_R8G8B8A8_UNORM`, `VK_SAMPLE_COUNT_4_BIT` wanted, into `samples_`;
   anything else, `NotSupported`; the samples image of the picture's size, that format and count,
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`; the rings image, one sample,
   colour attachment and storage usage.
3. `MakePipelines()`: binding 0 for the vertex stage too; bindings 1 to 10; 10 storage images; the rings at 10; after
   the compute pipelines, a `GraphicsPipelineBuilder()` of `Shaders/ring.vert` and `Shaders/ring.frag`, the colour
   format, `samples_`, no culling, the set layout, into `ring_`.
4. `ExecuteIteration`, after the passes: both ring images from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `MakeResolvingColorAttachment()` of the two, cleared to zeros; a
   `VkRenderingInfo` of the target's area, one layer, that attachment; begin the rendering; bind `ring_`, the viewport
   and scissor, the set; `vkCmdDraw()` of 384 vertices and `kSparks` [[instances]]; end; the rings image to
   `VK_IMAGE_LAYOUT_GENERAL`.
5. `ring.vert` and `ring.frag`, new: the README's. `compose.comp`: the rings at 10; panel 3 mixed towards white by the
   rings' alpha at the picture's pixel.

@rules
the samples image and the pipeline both of the chosen count, 4 | Lesson 45. The pipeline of one sample, the image of 4: `RunApps` stopped at stage 4, "... sample count (VK_SAMPLE_COUNT_4_BIT) which does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)" (run b12).
4 samples resolved by averaging into one | Drawn with one sample straight into the image: the ring's edge pixel (698, 151) all white, 255, 255, 255, where half covered is 129, 133, 136; "The rings' edges are smoothed by 4 samples" fails (run b11).
the rings image to `GENERAL` before the compose pass | the descriptor names `GENERAL`. Left in `COLOR_ATTACHMENT_OPTIMAL`: `RunApps` stopped at stage 4, "... doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL", and a `READ_AFTER_WRITE` hazard on a view "previously written at the end of the render pass instance (vkCmdEndRendering) by the attachment storeOp", the resolve (run b13).
the ring's radius `2 sqrt(341)`, 1 pixel each side of it | idea 1; the pixel check was measured with this ring.

@checks

@hint
Lesson 62's App B drew its diamonds the same way, with `ChooseSampleCount` and `MakeResolvingColorAttachment`, both in
`Rasterizer/Multisample.hpp`. The
vertex shader needs no vertex buffer: `gl_VertexIndex` picks the segment and the corner, `gl_InstanceIndex` the spark.

@pseudo
MakeImages: samples_ = ChooseSampleCount(R8G8B8A8_UNORM, 4)
    ringSamples_: 4 samples, COLOR_ATTACHMENT | TRANSIENT
    rings_: 1 sample, COLOR_ATTACHMENT | STORAGE
ExecuteIteration: both -> COLOR_ATTACHMENT_OPTIMAL
    colour = MakeResolvingColorAttachment(samples, rings, zeros)
    begin rendering; bind ring_; viewport; set
    vkCmdDraw(384, 4); end rendering; rings -> GENERAL
ring.vert: segment = v / 6; corner = v % 6 -> along, outer
    r = 2 sqrt(341) +- 1; at = spark + (512, 0) + 0.5
         + r (cos, sin)(2 pi (segment + along) / 64)
    gl_Position = (at / (768, 256) x 2 - 1, 0, 1)
compose.comp: panel 3 = mix(footprint, white, rings[at].a)

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The rings are round and smooth: the edge pixel (698, 151) is half white, 129, 133, 136.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 152
RunApps.bat 152
```

**Done when** all five stages pass for both apps: App A 11 of 11, App B 6 of 6. `RunApps` was run here on Linux, with
the course's GPU, lavapipe, through the app simulation (`sim/final_a.txt` and `sim/final_b.txt`). No window has been opened here (the machine
has no display), and the apps have not been run on Windows or on a hardware GPU.

@box At work
SVGF (Schied et al., "Spatiotemporal Variance-Guided [[Filtering]]: Real-Time Reconstruction for Path-Traced Global
Illumination", HPG 2017) is App A's two halves, with the parts these apps leave out: the history read with a bilinear
tap and a normal test beside the depth test; the first [[filtered]] pass fed back into the history; the [[surface]]'s
colour divided out before [[filtering]] and multiplied back after; for a history shorter than 4 frames, a variance
worked out from the neighbours, where App A takes 1; and the variance prefiltered over 3 x 3 for the guide in every
pass. Its alpha is App A's 0.2, and its guide's factor App A's 4. App B's footprints are a way to look at any such
[[filter]]: what it takes from where is the whole of what it does.
@end

# Where this shows up next

- [Lesson 153](lesson:153) is cooperative matrices.
- [Lesson 154](lesson:154) is the capstone.
