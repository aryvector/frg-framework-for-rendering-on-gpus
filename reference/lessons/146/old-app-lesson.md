lesson: 146
title: ReSTIR for direct light
emoji: 🔦
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 145, about ten minutes. A colleague's light picker never chooses the two dimmest of four lights.
Before you open a hint, say what the sum of the powers is when the second light is offered.

@fixit 145a

# Before you start

@outcome
Many lights, few shadow rays. A floor and a box lit by 32 point lights, every pixel allowed four shadow rays, and four
ways to choose where each one goes: uniformly, by power, and by Lesson 145's reservoir over 8 or 32 cheap candidates,
each weighed by its **unshadowed contribution**. That last is the heart of **ReSTIR**. Every pixel's exact value is
worked out on the CPU, shadows and all, so each band's error is measured, not guessed: RIS with 32 candidates came out
3.3 times closer than uniform choice for the same shadow rays. Then you write both files: the app, Lesson 135's with the
box, and the shader, the four bands one by one.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many lights, four shadow rays {background}

The floor is matte, albedo 0.5; the box, from x -0.5 to 0.5, y 0.25 to 0.55 and z -0.35 to 0.35, is held above it, its
top seen by the camera and its shadow cast beside it. 32 point lights, of power 0.09 to 1.40, hang between 1.2 and 2.5
above the floor. A light's **contribution** to a floor point, if nothing is in the way, is

```
c_k = (albedo / pi) x I_k x cos(theta) / d^2
```

a few multiplications. Whether something is in the way, `V`, takes a **shadow ray**: a ray query, the expensive part.
Every pixel's value is the sum of `c_k x V_k` over all 32; the CPU works it out exactly, testing each light against the
box itself. Each pixel here may trace four shadow rays, so each picks four lights, and the question is which. The
shader you write in Steps 8 to 10 answers it four ways, one band of the picture each:

@figure bands

## Step 2 · Choosing by contribution {background}

Uniform choice wastes most rays on lights that give a point little. Choosing by power is better, but power is the same
everywhere: a bright light far off to the side gives less than a dim one overhead. The best choice would be in
proportion to `c_k` itself at this point. Drawing exactly that would need all 32 `c_k` added up and searched, every
sample; Lesson 145's RIS gets close for less: draw `M` lights uniformly, offer each to a reservoir with weight `c_k / (1 /
32)`, the target `c_k` over the pdf it was drawn with, keep one, and weigh its shadow ray with `W`.

@figure pixel

The target leaves out the one thing that matters most in a shadow: whether the light is hidden. That is what keeps it
cheap, and it is also why RIS cannot be perfect: at the point in the figure, pixel (38, 95) of each band, inside the
shadow beside the box, the light with the largest `c_k` is behind the box.

## Step 3 · Measured: the four bands, and other random numbers {background}

The reference app's `shader.comp`, the one you write in Steps 8 to 10, 256 by 128, four shadow rays a pixel, then 64;
each band's mean and spread taken as `RunApps`' checks take them, each band against the exact values, root mean square,
and the box's top and the shadow beside it (`renders/measure146.cpp`, run by `renders/make.sh`; everything it printed is
in `renders/make.out`):

@terminal renders/make.out 1-19

@image 146-given.png,146-unshadowed.png Left: as written. Right: the shadow ray left out, every light counted as seen. Bands A to D, left to right; the box's top in the middle of each, its shadow beside it.

All four bands averaged the exact 0.2586 to within 0.0015. Off the exact values, a pixel at a time: uniform 0.1943, by
power 0.1343, RIS of 8 0.0877, RIS of 32 0.0586, 3.3 times closer than uniform and 2.3 times closer than power, for the
same four shadow rays. Part of every band's spread is not noise: the exact values alone spread by 0.0768 across a band,
the real fall-off of light. At 64 shadow rays the bands came out 0.0533, 0.0347, 0.0216 and 0.0150 off: the order holds.
The validation layer reported nothing in any run.

Your shader will not draw the reference's random numbers: your seed, even the order you draw them in, may be another.
So each check is a range, and the range must hold for any correct shader. The same program measured how far each
check's value [[moves]] when only the random numbers change: 100 other seeds of Lesson 139's PCG, 100 streams of another
generator, and the reference's own picture with every pixel rounded down and then up to its 8 bits, since the
specification lets a GPU return either of the two nearest values (`renders/streams.sh`; every run is in
`renders/streams.out`):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 337-347

Each line of the second block is one check over the 200 streams: the range it allows, the range the streams' values
covered, their mean and standard deviation, and how many standard deviations the nearer end of the range is from that
mean, first as measured and then with the mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it. Once rounding
is counted, every check's nearer end was more than 6.5 standard deviations away, in either set of 100 alone and in both. Band A's mean averaged 0.2540 over the 200 streams, below the exact 0.2586, and came out above it in only
3: a uniform sample counts 32 times one light, and the few pixels whose four samples average above 1 are stored as 1. Band
C's mean [[moved]] from stream to stream with a standard deviation of 0.0010, and rounding alone [[moved]] it by 0.002: Step 4
comes back to that.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 20-54

| The change | What it shows |
|---|---|
| W without M | bands C and D 0.9630 and 0.9927, white where they should be 0.26 |
| candidates weighed by p_hat alone, not p_hat / p | bands C and D 0.0081, 32 times too dark |
| the weight added after the keep test | bands C and D 0.2636 and 0.2621, 2% and 1% too bright |
| no shadow ray | every band about 0.30, the 0.3021 with no shadows; the shadow 0.28 |
| power sampling not normalised | band B 0.0170, 15 times too dark |

- **W without M** and **the weight added after the test** are Lesson 145's mistakes, here in GLSL. The second is small,
  2%, 0.005 in band C. Band C's spread, 0.1180, over the square root of 8,192 is 0.0013; measured over 200 streams, band
  C's mean [[moved]] with a standard deviation of 0.0010, and rounding to 8 bits alone may [[move]] it by 0.002 (Step 3). So one
  render at 4 samples a pixel cannot catch this mistake: over 100 streams, band C's mean with the mistake came out
  0.2608 to 0.2658, against 0.2561 to 0.2614 without it (`renders/streams.out`). The checks allow for every correct
  stream and either rounding, and so the mistake passes them (Step 5). The bias is not even across a band: a search of
  every window of bands C and D found it largest in band D's right 16 columns, rows 24 to 93, about 0.008, and even
  there it clears the rounding allowance by only 1.9 standard deviations at 4 samples. More samples would catch it: in
  that window, at 256 samples a pixel, every correct render came out 0.2146 to 0.2193 and every render with the mistake
  0.2225 to 0.2271, whichever way the pixels were rounded; at 4 samples the two overlap (`renders/windows.sh`,
  `renders/windows.out`). This app renders 4 samples, so it does not. Lesson 145's engine test "Each candidate is kept in
  proportion to its weight" catches the mistake exactly, on the CPU; Lesson 149 measures a bias like it over several
  renders.
- **`p_hat` alone**: the candidates came from `p = 1/32`, and leaving it out makes every weight, and `W`, 32 times too
  small.
- **No shadow ray**: the box casts no shadow, and every band averages the unshadowed 0.3021.
- **Power not normalised**: dividing by `I_k` instead of `I_k / 15.13`, the light's probability, leaves the band 15.13
  times too dark.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app with a second bottom level, the box, from -1 to 1 on every axis: six faces of four corners and two
triangles each. Its [[instance]]'s **transform** scales it by (0.5, 0.15, 0.35) and [[moves]] it up by 0.4, so the same box from
-1 to 1 lands at its place in the scene. The finished app changed one way at a time, through `RunApps` with the reference
engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 10 of 10 | |
| W without M | stage 5, 5 of 10 | bands C and D 0.9630 and 0.9927 |
| candidates weighed by p_hat alone | stage 5, 4 of 10 | bands C and D 0.0081 |
| no reservoir: bands C and D choose uniformly | stage 5, 7 of 10 | bands C and D's spreads 0.2059 and 0.2039 |
| no shadow ray | stage 5, 3 of 10 | every band about 0.30 |
| power sampling not normalised | stage 5, 8 of 10 | band B 0.0170 |
| the contribution without its cosine | stage 5, 1 of 10 | every band about 0.34 |
| the shading point not offset, the shadow ray from it with tmin 0 | stage 5, 7 of 10, on the course's GPU | bands B to D 0.2417 to 0.2436 |
| every pixel seeded alike | stage 5, 3 of 10 | band B 0.1732, band C 0.3740 |
| one camera across the whole width, not one a band | stage 5, 3 of 10 | the box top 0.2126 |
| the samples' sum not divided by their number | stage 5, 0 of 10 | every band 0.70 to 0.88 |
| the box's transform left out | stage 5, 0 of 10 | the box top 0.5225 |
| the box left out of the top level | stage 5, 0 of 10 | the box top 0.3010, no shadow |
| 16 samples pushed, not 4 | stage 5, 6 of 10 | every band's spread too small |
| the box's corners in reading order, not round each face | stage 5, 9 of 10 | the box top 0.3479 |
| the box's transform written row-major | stage 5, 1 of 10 | the box top 0.3275, the shadow 0.2486 |
| the push constants not recorded | stage 4 | `VUID-vkCmdDispatch-maintenance4-08602` |
| the pipeline without the set's [[layout]] | stage 4 | `VUID-VkComputePipelineCreateInfo-layout-07988`, then the app crashes: exit code 139 |
| the weight added after the keep test | passes, 10 of 10 | bands C and D 2% and 1% too bright, within the checks (Step 4) |
| the shadow ray as long as the distance to the light | passes, 10 of 10 | |
| the shadow ray without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 10 of 10 | |
| no guard for a reservoir that kept nothing | passes, 10 of 10 | |

Without its transform the box is the size of the floor's whole [[view]], from -1 to 1, and its top at y = 1, nearer the
lights: every check fails. With its corners in reading order, (-1, -1), (1, -1), (-1, 1), (1, 1) on each face, the two
triangles 0, 1, 2 and 0, 2, 3 cover only three quarters of the face, and the camera and the shadow rays go through the
hole. Written row-major, the 0.4 lands in the matrix's bottom row, which an [[instance]]'s 3 x 4 transform does not keep:
the box is not [[moved]] up, and sits in the floor.

Four changes pass. The weight added after the keep test is a real mistake, a bias of 2%, that one render at 4
samples a pixel cannot tell from noise; 256 samples in one band would (Step 4). The other three change nothing here, and why is the scene: the lights are
points in empty space, so a shadow ray that runs all the way to one meets nothing more there; any hit says hidden,
so a trace that looks on for the nearest instead of stopping at the first answers the same, only slower; and every
light is above every [[surface]], so every candidate's weight is above 0 and a reservoir always keeps one. Each is
still written as the rules say. Every other change measured here fails something.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson146/main.cpp` (new) | Lesson 135's app, with the box | 7 |
| `apps/lesson146/shader.comp` (new) | the shading point and uniform choice; then by power; then the reservoir | 8, 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, and two `uint`s of push constants in this order. The names are yours; the
sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

The 32 lights are data the checks depend on, so they are given too, as the reference shader declares them: x, y and z,
then the power. Every exact value and every check is this table's:

```
const vec4 kLights[32] = vec4[](
  vec4(-2.9062, 1.2000, -2.0000, 0.0900), vec4(-0.8438, 1.6810, 0.4721, 1.1273),
  vec4(1.2188, 2.1620, -1.0557, 0.8670),  vec4(-2.7188, 1.3430, 1.4164, 0.6543),
  vec4(-0.6562, 1.8240, -0.1115, 0.4845), vec4(1.4062, 2.3050, -1.6393, 0.3528),
  vec4(-2.5312, 1.4860, 0.8328, 0.2542),  vec4(-0.4688, 1.9670, -0.6950, 0.1840),
  vec4(1.5938, 2.4480, 1.7771, 0.1373),   vec4(-2.3438, 1.6290, 0.2492, 0.1094),
  vec4(-0.2812, 2.1100, -1.2786, 0.0954), vec4(1.7812, 1.2910, 1.1935, 0.0906),
  vec4(-2.1562, 1.7720, -0.3344, 1.4033), vec4(-0.0938, 2.2530, -1.8622, 1.0965),
  vec4(1.9688, 1.4340, 0.6099, 0.8417),   vec4(-1.9688, 1.9150, -0.9180, 0.6339),
  vec4(0.0938, 2.3960, 1.5542, 0.4685),   vec4(2.1562, 1.5770, 0.0263, 0.3405),
  vec4(-1.7812, 2.0580, -1.5016, 0.2453), vec4(0.2812, 1.2390, 0.9706, 0.1778),
  vec4(2.3438, 1.7200, -0.5573, 0.1335),  vec4(-1.5938, 2.2010, 1.9149, 0.1073),
  vec4(0.4688, 1.3820, 0.3870, 0.0945),   vec4(2.5312, 1.8630, -1.1409, 0.0904),
  vec4(-1.4062, 2.3440, 1.3313, 1.3673),  vec4(0.6562, 1.5250, -0.1966, 1.0664),
  vec4(2.7188, 2.0060, -1.7245, 0.8169),  vec4(-1.2188, 2.4870, 0.7477, 0.6140),
  vec4(0.8438, 1.6680, -0.7802, 0.4528),  vec4(2.9062, 2.1490, 1.6919, 0.3287),
  vec4(-1.0312, 1.3300, 0.1641, 0.2367),  vec4(1.0312, 1.8110, -1.3638, 0.1720));
```

Run `RunApps.bat 146` (Linux: `./RunApps.sh 146`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 135 app: the same floor, device, set, pipeline and dispatch, with a second bottom
level, the box, and two [[instances]] in the top level, the floor and the box placed by its transform; and other
push constants and plan, four samples a pixel. Its result is the 256 by 128 frame in the file `--out` names, with exit
code 0; anything that fails is logged, and the program ends with another code. Until `shader.comp` exists `RunApps`
stops at stage 3, so for now it only has to build. `main.cpp` includes the engine headers whose names it uses
(`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no
`Pch.hpp`.

@idea
One shape, placed by its [[instance]]: the box's bottom level is the same box from -1 to 1 whatever its size, and the
[[instance]]'s transform scales and [[moves]] it to its place (Lesson 114). So the new thinking is in two places. The
corners of each face must go round it, since the two triangles 0, 1, 2 and 0, 2, 3 cover a square only then. And the
transform is 16 numbers in column-major order: the scale on the diagonal, the [[move]] up in the last column (Step 5
measured both wrong). The shader changes far more than the app: the app only tells it how many samples a pixel takes.

@rules
== From Lesson 135
Lesson 135's app, renamed: the log category `Lesson146`, the program `lesson146`, the title "ReSTIR for direct light"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, on no image at `--out`, and on any line "Validation Error" or "SYNC-HAZARD" in the log, which reach the log only when the instance enables the layer (Lesson 56, Step 8); validation warnings do not fail it. No check reads the names.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0, so a pool left at its default passes here: checked only by reading it.
the floor as Lesson 135's: (-50, 0, -50), (50, 0, -50), (50, 0, 50) and (-50, 0, 50), the indices 0, 1, 2 and 0, 2, 3; each build's barrier to the next build and to the compute stage | the camera rays look straight down at x and z from -1 to 1 (Step 8), so every one hits the floor or the box; the shader's ray queries read the top level.
the frame 256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the set: binding 0 the frame, binding 1 the top level, both for the compute stage; the pipeline: `shader.comp` from the app's folder, the set's [[layout]], 8 bytes of push constants for the compute stage | the contract (Step 6). Without the set's [[layout]] in the pipeline, the layer reported `VUID-VkComputePipelineCreateInfo-layout-07988` and the app crashed: stage 4, code 139 (`renders/variants.out`, lines 998 to 1012). With no push constants recorded, stage 4 stopped on `VUID-vkCmdDispatch-maintenance4-08602` (lines 988 to 997).
== The box
a second bottom level: 24 corners, four a face, each face at -1 or 1 on one axis and its other two from -1 to 1, the four in order round the face; for face f, the indices 4f + 0, 1, 2 and 4f + 0, 2, 3; 12 triangles | one shape, placed by its [[instance]]. In order round the face, the two triangles cover it; in reading order a quarter of every face was left open, and 9 of 10 passed, the box's top 0.3479 (Step 5).
two [[instances]] by `MakeInstance`, in the top level: the floor, the identity, custom index 0; the box, custom index 1, its transform the column-major {0.5, 0, 0, 0,  0, 0.15, 0, 0,  0, 0, 0.35, 0,  0, 0.4, 0, 1} | the scale on the diagonal, the [[move]] up 0.4 the 14th of the 16, in the last column: the box lands at x -0.5 to 0.5, y 0.25 to 0.55, z -0.35 to 0.35. The transform left out, 0 of 10; written row-major, 1 of 10; the box left out of the top level, 0 of 10 (Step 5). The shader never reads the custom index, so nothing can see it: checked only by reading it.
== What changes
the push constants: `maxBounces` 1 and `samples` 4, recorded before the dispatch | four shadow rays a pixel, the budget the checks are made for: pushed 16, every band's spread came out too small, 6 of 10 (Step 5). The shader never reads `maxBounces`; it stays so that the block is Lesson 135's 8 bytes.
the plan: `PlanPathTracer({256, 128}, 4, 1, local)`, `local` the shader's group size as reflected; its groups, 32 by 16 of 8 by 8, dispatched; its `maxRaysPerFrame` to the log as "rays at most: " | Lesson 134's plan counts 256 x 128 x 4 x (1 + 1) = 262,144 rays at most; this shader traces fewer, one camera ray and four shadow rays a pixel, 163,840.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 135 app has the floor's bottom level, the build and the top level; the box is a second call of the same
build with its own vertices and indices, and the top level then counts two [[instances]]. `AsInstanceDesc` and
`MakeInstance` are Lesson 114's (Step 9); its `transform` is 16 floats, the x column first. The names are in
`FRG_LOG_CATEGORY_FILE`, `FRG::Core::Arguments` and `InstanceBuilder::SetApplicationName`. The trap: the corners of each face
in order round it, not in reading order.

@pseudo
from your Lesson 135 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson146)
    Arguments("lesson146", "ReSTIR for direct light")
    InstanceBuilder: SetApplicationName("lesson146")
the floor as before: build(BOTTOM, {geometry(floor, 4, {0, 1, 2, 0, 2, 3})})
box corners, four a face, round it, e.g. y = -1:
    (-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1); then y = 1,
    x = -1, x = 1, z = -1, z = 1 the same way
box indices: for f in 0 to 5: 4f + 0, 1, 2, 0, 2, 3
box = build(BOTTOM, {geometry(box corners, 24, box indices)}, {12})
instances, by MakeInstance:
    k 0: the identity, customIndex 0, blas floor
    k 1: {0.5, 0, 0, 0,  0, 0.15, 0, 0,  0, 0, 0.35, 0,  0, 0.4, 0, 1},
         customIndex 1, blas box
the top level of the two
the frame, the set, the pipeline as Lesson 135
plan = PlanPathTracer({256, 128}, 4, 1, local)
    log "rays at most: " and plan.maxRaysPerFrame
in the command buffer: pushed = {1, 4}; vkCmdPushConstants(8 bytes);
    dispatch plan.groups; the copy and the PNG as Lesson 135

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · The shading point, and a light chosen uniformly {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame, four bands of
64 columns. Each pixel finds the [[surface]] its camera ray sees straight below it, the floor or the box's top, and
averages the pushed number of samples, each one light's contribution times one shadow ray. This step writes band A,
which chooses each sample's light uniformly; bands B to D add nothing yet and stay black until Steps 9 and 10. Its
declarations and its lights are Step 6's contract.

@idea
Everything the four bands share is here: the point, a light's contribution `c_k` (Step 1's formula, no ray), its
visibility `V` (one ray query, the cost), and the random numbers. The estimate of a sum over 32 lights from one light
chosen with probability `p` is that light's term divided by `p` (Lesson 136's estimate); uniform choice has `p` 1/32, so
one sample counts 32 times its light. The trap is in the shadow ray: it starts on the [[surface]] it is testing, so it
leaves from Lesson 129's offset origin, and it must stop just short of the light, which is a point, not geometry.

@figure bands

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations and the lights of Step 6; the file `shader.comp` beside `main.cpp` | the app loads `shader.comp` and counts its groups from the size it declares (Step 7). Stage 3's check, "Every sample traces one shadow ray", looks for `OpRayQueryInitializeKHR`.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns at once; the band, x / 64 | 256 by 128 is 32 by 16 groups exactly, so none is outside here: checked only by reading it.
== The point
the eye ((x mod 64 + 0.5) / 64 × 2 − 1, 2, (y + 0.5) / 128 × 2 − 1), the ray straight down, (0, −1, 0): one opaque query, cull mask 0xFF, tmin 0, tmax 100 | each band sees the same square of floor, x and z from −1 to 1, with the box's top in its middle, so the four bands are the same picture chosen four ways. With one camera across the whole width instead, each band saw a quarter of the floor and the box's top was missed: 3 of 10 (`renders/variants.out`, lines 807 to 879).
nothing hit: magenta, (1, 0, 1), and return | the floor is 100 across, so every ray hits it or the box: checked only by reading it.
the point: the eye plus (0, −1, 0) times the committed distance, [[moved]] off the [[surface]] by your `OffsetRayOrigin` port with the normal (0, 1, 0) (Lesson 130, Step 9) | the floor or the box's top, both facing up. The shadow rays leave from it with tmin 0. From the hit itself, with tmin 0, the shadow rays met the [[surface]] they left often enough to darken bands B to D to 0.2417 to 0.2436: 7 of 10 (lines 588 to 625).
== A light's two parts
the contribution of light k at `p`: d = the light less `p`; (0.5 / π) × power × max(d.y, 0) / |d| / |d|² | Step 1's `c_k`: albedo 0.5, cos θ = d.y / |d| for a normal straight up, kept from going below 0. Without the cosine, every band came out about 0.34 and the box's top 0.6010: 1 of 10 (lines 717 to 806).
the shadow ray to light k: one query from `p` toward it, `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, tmin 0, the direction d / |d|, tmax |d| × (1 − 1e-4); 1 if nothing was committed, else 0 | any hit says hidden, so the first will do. It stops just short of the light, as Lesson 140's did of the lamp. The lights are points in empty space, so a ray as long as the whole distance meets nothing more there: all ten passed (lines 626 to 635), and the shortening is checked only by reading it. Without the first-hit flag the trace looks on for the nearest hit, but a hit is still a hit, so all ten passed (lines 636 to 645): the flag saves work.
== The random numbers
Lesson 139's PCG in GLSL: `PcgHash`, `NextUint`, `NextFloat` (the top 24 bits times 2^-24) and `PixelRng`, the same constants; one stream a pixel, `PixelRng(x, y, 256, 0)`, passed `inout` | the same function as the engine's (Lesson 139, Steps 8 to 10): each pixel its own numbers, from [0, 1). The checks allow for any correct stream, other seeds or another generator (Step 3). With every pixel seeded alike, every pixel drew the same numbers and the bands' means and spreads went wrong: 3 of 10 (lines 646 to 716).
== Band A
for each of the pushed `samples`: in band 0, the light k = min(⌊u × 32⌋, 31), and the sample 32 × c_k × V_k | `p` = 1/32, so its inverse, 32. u is below 1, so ⌊u × 32⌋ is at most 31 and the min never binds: a guard.
the pixel: the sum over the samples divided by `samples`, written as a grey, alpha 1; bands 1 to 3 add nothing until Steps 9 and 10 | the checks read each band's mean and spread as greys. Not divided, every band came out 0.70 to 0.88: 0 of 10 (lines 880 to 977).

@checks Band A's two checks pass after this step, with stage 3's; bands B to D are black, and their checks wait for Steps 9 and 10.

@hint
Lesson 139's four functions are a few lines of `uint` arithmetic, which wraps at 2^32 in GLSL as `uint32_t` does in C++.
Your Lesson 130 shader has the `OffsetRayOrigin` port and the query calls (`rayQueryInitializeEXT`,
`rayQueryProceedEXT`, `rayQueryGetIntersectionTypeEXT`, `rayQueryGetIntersectionTEXT`). `NextFloat` takes the state as
`inout uint`. The trap: `px.x % 64` for the eye, so each band has its own camera over the same floor.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the three declarations and kLights of Step 6
kPi = 3.14159265358979; kAlbedo = 0.5
PcgHash, NextUint(inout s), NextFloat(inout s), PixelRng(x, y, w, f):
    Lesson 139's, in GLSL
OffsetRayOrigin(p, n): your port, Lesson 130
Contribution(p, k):
    d = kLights[k].xyz - p; d2 = dot(d, d)
    return kAlbedo / kPi * kLights[k].w * max(d.y, 0) / sqrt(d2) / d2
Visible(p, k):
    d = kLights[k].xyz - p; dist = length(d)
    query: Opaque | TerminateOnFirstHit, 0xFF, p, 0.0, d / dist,
           dist * (1.0 - 1e-4); proceed until done
    return 1.0 if nothing committed, else 0.0

main:
    px = global id .xy; size = imageSize(frame)
    if px is outside size: return
    band = px.x / 64
    eye = ((px.x % 64 + 0.5) / 64 * 2 - 1, 2, (px.y + 0.5) / 128 * 2 - 1)
    query: Opaque, 0xFF, eye, 0.0, (0, -1, 0), 100.0; proceed until done
    nothing committed: imageStore magenta (1, 0, 1, 1); return
    p = OffsetRayOrigin(eye + (0, -1, 0) * distance, (0, 1, 0))
    state = PixelRng(px.x, px.y, size.x, 0); sum = 0
    for s below pc.samples:
        if band is 0:
            k = min(uint(NextFloat(state) * 32), 31)
            sum += 32 * Contribution(p, k) * Visible(p, k)
    imageStore(frame, px, (sum / samples as a grey, 1))

@mine

@seen Stages 3 and 4 pass, and stage 5 passes 2 of its 10 checks: band A's mean and spread. Bands B to D are still
black, so their checks fail, and so do the box's top and the shadow beside it, which are read in band D.

## Step 9 · A light chosen by power {quick}

@job
`shader.comp` again: band B. Each sample chooses its light with probability in proportion to its power, `I_k` over the
total of all 32, and counts that light's contribution and shadow ray divided by that probability. Everything else is
Step 8's.

@idea
To draw a light in proportion to its power, line the 32 powers up end to end, from 0 to their total, and pick a point
on that line uniformly: the light whose stretch it falls in has a chance of its own length over the total. So the walk
adds the powers in order until the running sum passes the point. And whatever the chance, the estimate is the term over
it (Step 8): here `c_k × V_k` times the total over `I_k`.

@rules
the total power: the sum of the 32 lights' powers, 15.13 | the probability of light k is its power over this total.
in band 1: target = u × the total; light k, the first whose running sum of powers, from light 0, is more than target; the walk stops at light 31 | light k is chosen with probability `I_k` / 15.13. The stop at 31 is a guard: the running sum reaches the total, which u × the total, u below 1, never does, so it never binds here.
the sample: c_k × V_k × the total / `I_k` | the term over its probability. Divided by the power alone, band B came out 15 times too dark, 0.0170, and 8 of 10 passed (Step 5).

@checks Band B's two checks start passing.

@hint
A `while` loop over the lights with a running sum; `kLights[k].w` is a light's power. The total is the same for every
pixel: work it out once in `main`, before the samples.

@pseudo
before the samples: totalPower = the sum of kLights[k].w over k below 32
in the loop over the samples, after band 0:
    else if band is 1:
        target = NextFloat(state) * totalPower
        k = 0; acc = kLights[0].w
        while acc <= target and k < 31: k += 1; acc += kLights[k].w
        sum += Contribution(p, k) * Visible(p, k) * totalPower
               / kLights[k].w

@mine

@seen Band B's mean and spread pass as well: 4 of 10. The six that still fail are bands C and D's, the box's top and
the shadow among them: Step 10 writes them.

## Step 10 · The reservoir {think}

@job
`shader.comp` again: bands C and D, Lesson 145's RIS in GLSL. Each sample offers M candidate lights, drawn uniformly, to
a reservoir, each weighed by its contribution over the probability it was drawn with; the reservoir keeps one; and the
sample is that light's contribution times its one shadow ray times the reservoir's contribution weight `W`. M is 8 in
band C and 32 in band D. RIS is this step's technique, and band C's and D's spread checks are the ones that see it:
with both bands choosing uniformly instead, their spreads came out 0.2059 and 0.2039, 7 of 10 (Step 5).

@idea
A reservoir is four numbers: the sum of the weights so far, the light kept, its target, and, with M known, `W` (Lesson
145, Step 1). Each candidate adds its weight to the sum first and then replaces the kept light with a chance of its
weight over that sum: so after M candidates each was kept in proportion to its weight. The candidates are cheap, no ray;
only the light kept gets a shadow ray. `W` = (the sum) / (M × `p_hat` of the kept light) makes `c × V × W` an unbiased
estimate whatever M is (Lesson 145, Step 2). The figure is one pixel's candidates.

@figure pixel

@rules
in bands 2 and 3, for each sample: M = 8 in band 2, 32 in band 3; a reservoir started empty: the sum 0, the target kept 0 | the band's number of candidates; every sample its own reservoir.
each candidate: light k = min(⌊u × 32⌋, 31), as band A's; its target `p_hat` = c_k; its weight c_k × 32 | the weight is `p_hat / p`, and p is 1/32. Without the 32, bands C and D came out 0.0081, 4 of 10 (Step 5).
the weight added to the sum, then the candidate kept when the next u times the sum is below its weight: the light and its target | Lesson 145's keep test (Lesson 145, Step 8): its chance is its weight over everything offered, itself included, and a multiplication chooses alike on every GPU. Tested before the sum, the bands came out 2% and 1% too bright (Step 4), and one render at 4 samples a pixel cannot catch it: over 100 streams its band C came out 0.2608 to 0.2658, inside a range that must hold a correct shader's 0.2561 to 0.2614 and either rounding, and RunApps passed it, 10 of 10 (`renders/variants.out`, lines 130 to 139). 256 samples in one band would (Step 4); Lesson 145's engine test catches it.
after the M candidates, when the target kept is above 0: W = the sum / (M × the target kept); the sample c_kept × V_kept × W | Lesson 145's `W` (Lesson 145, Step 9). Without M, bands C and D came out white, 0.9630 and 0.9927, 5 of 10 (Step 5). The guard: a reservoir that kept nothing has no target to divide by and adds nothing. Every light is above every [[surface]] here, so every weight is above 0 and the first candidate is always kept: without the guard all ten passed (lines 978 to 987), so it is checked only by reading it.
one shadow ray a sample, the kept light's | the point of RIS: the candidates cost no ray. Stage 3's check is called "Every sample traces one shadow ray".

@checks

@hint
Three floats and a `uint` in `main` are the reservoir: no struct is needed. The keep test is `u * sum < weight`, with u
the next `NextFloat` after the candidate's own. The trap is the order inside the loop: the sum first, then the test.

@pseudo
in the loop over the samples, after band 1:
    else:
        m = 8 if band is 2, else 32
        weightSum = 0; kept = 0; keptTarget = 0
        for i below m:
            k = min(uint(NextFloat(state) * 32), 31)
            target = Contribution(p, k); weight = target * 32
            weightSum += weight
            if NextFloat(state) * weightSum < weight:
                kept = k; keptTarget = target
        if keptTarget > 0:
            W = weightSum / (m * keptTarget)
            sum += Contribution(p, kept) * Visible(p, kept) * W

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 146           # Linux: ./RunApps.sh 146
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 10 of 10 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's wider ranges for bands A, C and D and the shadow, the [[move]] of the shader out of the folder for you to write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
This is the first half of ReSTIR, Bitterli et al., 2020: candidates resampled by their unshadowed contribution, one
shadow ray for the one kept. The second half reuses reservoirs across neighbouring pixels and across frames, so each
pixel's choice is in effect made over hundreds of candidates for the price of a few: Lessons 147 and 148 build up to it.
@end

# Where this shows up next

- [Lesson 147](lesson:147) is reprojection and its failures.
