lesson: 140
title: Next event estimation
emoji: 💡
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 139, about ten minutes. A colleague's float in [0, 1) comes out exactly 1.0 for the three bit
patterns it tries from 0xFFFFFF80 up, and its bin is one past the end. Before you open a hint, say how many bits a float holds exactly.

@fixit 139a

# Before you start

@outcome
A matte floor lit only by a small square lamp, and every pixel's exact value known. On the left, **BRDF sampling**,
Lesson 137's way for a matte floor: cosine-weighted bounces, which bring back light only when they happen to hit the lamp. On the right, **next event
estimation**: a point chosen on the lamp, a **shadow ray** to it, and the weight from maths day [M21](maths:21)'s change
of measure. Same 16 samples a pixel; the right half came out 21 times closer to the exact values. Measured first, on the
course's GPU: both halves, how far each check's value [[moves]] with other random numbers, and the mistakes. Then you
write both files: the app, Lesson 135's with the lamp added above the floor, and the shader, BRDF sampling on the left
first, then next event estimation on the right.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A small lamp {background}

The floor is matte, albedo 0.5, and the only light is a square lamp, side 0.5, emission 8, at height 1 and facing down.
The camera looks straight down at x and z from -1 to 1, from a height of 0.5, below the lamp; each half of the 256 by
128 image shows that same square of floor. One more thing is in the scene, for the shadow rays: a small **plate** at
height 0.51, x and z from 0.34 to 0.62, between the floor's far corner and the lamp. The cameras start below it and
look down, so it never shows; only its shadow does, black around the corner at (0.98, 0.98).

@figure scene

The light a floor point sends up is `albedo x emission x F`, where `F` is the **form factor**: the share of a
cosine-weighted hemisphere the lamp covers, seen from that point. It has an exact formula for a point and a rectangle,
so every pixel's exact value is known: 0.294 under the lamp's centre, 0.040 at pixel (2, 2), 0.037 in the far corner.
Where the plate hides part of the lamp, the exact value is that less the part hidden, summed over the lamp
(`renders/measure140.cpp`; `renders/make.out`, lines 11 and 12): 0 in its full shadow, nine pixels at a half's far
corner, (126, 126) among them, and darker by more than one step of 8-bit colour in 1,190 pixels; 0.1345 averaged over
a half. The two pixels the other checks read, (64, 64) and (2, 2) of a half, under
the lamp and near the opposite corner, are out of its shadow.

**BRDF sampling** draws each direction from the BRDF's own shape, as Lesson 137 drew from its glossy lobe; a matte
BRDF's shape is the cosine, so here that is a cosine-weighted bounce, Lesson 134's, and it adds the lamp's light only if
the bounce hits the lamp. The chance that it does is `F` itself: 7.3% under the lamp's centre, 1.0% at (2, 2). A hit brings back
`f x L_e x cos(theta) / pdf`, which for cosine-weighted directions is `albedo x emission`, 4; a miss brings back 0. The
average is right, but it is made of a few 4s among many 0s.

## Step 2 · Choosing a point on the lamp {background}

Next event estimation turns it round: instead of hoping a direction finds the lamp, choose a point on the lamp, uniform
over its area, and look at it.

- **The pdf**: a point uniform over the lamp has `p_A = 1 / area` per unit of area. The estimate needs a pdf per unit of
  solid angle, and maths day [M21](maths:21) converts one into the other: `p_omega = p_A x d^2 / cos(theta')`, `d` the
  distance to the point and `theta'` the angle at the lamp between its normal and the way back to the floor.
- **The sample**: `f x L_e x cos(theta) / p_omega`, which is `f x L_e x cos(theta) x cos(theta') x area / d^2`.
- **The shadow ray**: the lamp counts only if nothing is in the way, so a ray query from the floor point towards the
  lamp point, stopped just short of it.
- **Not twice**: the next event has counted all the light the lamp sends to this point. If the path goes on and its
  bounce hits the lamp, that bounce adds nothing.

@figure samples

Worked out from the formulas (`renders/measure140.cpp` sums them over the lamp; lines 3 to 10 of `renders/make.out`),
under the lamp's centre one sample of BRDF sampling spreads by 1.04 and one of next event estimation by 0.0146, 71 times
less: every sample lands on the lamp, and only `d` and the two cosines vary, from 0.252 at the lamp's corners to 0.318 at
its centre. At (2, 2) it is 35 times less:

@terminal renders/make.out 3-10

@figure twice

## Step 3 · Measured: the two halves, and other random numbers {background}

The reference app's `shader.comp`, the one you write in Steps 8 and 9: one bounce, 256 by 128, 16 samples a pixel and
then 256; each half's mean and spread taken as `RunApps`' checks take them, and each half against the exact values,
pixel by pixel (`renders/measure140.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-2

@terminal renders/make.out 11-26

@image 140-given.png,140-many.png Left: 16 samples a pixel, as the reference app writes it. Right: 256 samples a pixel. In each, BRDF sampling on the left, next event estimation on the right.

Both halves averaged close to the exact 0.1345: 0.1368 and 0.1345. But at 16 samples the left half was off the exact values by
0.180 a pixel (root mean square), with 66 pixels white, where four or more of the 16 bounces hit; the pixel right under
the lamp, (64, 64), came out 0, as happens there 29.5% of the time (line 8): 16 bounces and none hit. The right half was off by 0.0084,
21 times closer, and its pixel under the lamp, (192, 64), was 74, against the exact 74.9; in the plate's full shadow,
(254, 126), it was 0, as it must be. With 256 samples the left half was still off by 0.0454, five times further than
the right half at 16.

The validation layer reported nothing in any run. The right half's spread, 0.0671, is not noise: the exact values alone
spread by 0.0666 across the half (line 4), the real fall-off of light from under the lamp to the corners.

Your shader will not draw the reference's random numbers, so each check is a range, and the range must hold for any
correct shader. Two of this lesson's checks read single pixels, which stray far more than a half's mean. The same
program measured it, with the reference shader changed only in where its numbers come from: 100 other frames of
Lesson 139's `PixelRng`, 100 seeds of Lesson 136's generator, and the reference's own numbers rounded down and up to 8
bits, since the specification lets a GPU return either of the two nearest values; and, for the plate's check, the
shader without its shadow ray in 100 frames (`renders/streams.sh`; every run's values are in `renders/streams.out`):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 332-348

Over the 200 streams pixel (192, 64) came out from 72 to 78 and pixel (130, 2) from 9 to 13, each straying about one
step of 8-bit colour from run to run (sd 0.97 and 0.76), with their means, 75.0 and 10.4, more than 4.5 such steps from
either end of their checks, 69 to 81 and 5 to 15. The half
checks stayed 6.5 or more standard deviations inside theirs. Pixel (254, 126), in the plate's full shadow, was 0 in
every run and every rounding: every shadow ray there is blocked, and an estimate of 0 stores 0 whichever way a GPU
rounds. Without a shadow ray it came out 8 to 11 (block D), far outside its check's 0 to 3. Rounding down or up [[moved]] each pixel by at most one step
and each mean by at most 0.002.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 27-61

| The change | The right half |
|---|---|
| the lamp counted twice: the bounce adds it too | mean 0.2667; (192, 64) 137 |
| the shadow ray all the way to the lamp | mean 0.1227; (192, 64) 65 |
| cos(theta') left out | mean 0.1616; (130, 2) 18 |
| d where d squared belongs | mean 0.1616; (130, 2) 18 |
| the lamp's area left out | mean 0.5311; 1,285 pixels white |

- **Counted twice**: each sample is a next event and, now and then, a bounce that hits the lamp, and each of the two
  averages the exact value on its own: together, about twice it, 0.2690. Measured 0.2667, with 152 pixels white, clipped
  at 1.
- **The shadow ray to the lamp itself**: a ray that reaches the lamp finds the lamp, and calls the point shadowed.
  Whether the hit at exactly `d` counts falls to rounding; measured, the half lost 9% of its light, 0.1227.
- **cos(theta') left out, or d for d squared**: the same mistake here, because the lamp is at height 1: `cos(theta')` is
  `1 / d`, so both leave out one factor of `1 / d`, which is below 1: the weight comes out too large. Under the lamp `d` is near 1 and (192, 64) came out 75, as near the exact 74.9 as the reference shader's 74; far
  from it the pixel (130, 2) came out 18, not 10.
- **The area left out**: `p_A` taken as 1, where the lamp's area is 0.25: everything four times too bright.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app with one thing more: a second bottom level, the lamp, two triangles at y = 1, and a second [[instance]].
The shader tells a hit on the lamp from a hit on the floor by the [[instance]]'s **custom index**: 1 for the lamp, 0 for
the floor. The lamp is stored in the top level first, so that an [[instance]]'s place there is not its custom index.
The finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`,
`renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 7 of 7 | |
| the lamp counted twice | stage 5, 4 of 7 | (192, 64) 137; the right half's mean 0.2667 |
| the shadow ray all the way to the lamp | stage 5, 5 of 7 | (192, 64) 65; the right half's mean 0.1227 |
| cos(theta') left out | stage 5, 5 of 7 | (130, 2) 18; the right half's mean 0.1616 |
| the lamp's area left out | stage 5, 3 of 7 | (192, 64) white; the right half's mean 0.5311 |
| no shadow ray: every lamp point counted as seen | stage 5, 6 of 7 | (254, 126) 9, in the plate's full shadow |
| the lamp left out of the top level | stage 5, 5 of 7 | the left half's mean and spread 0 |
| both [[instances]] custom index 0 | stage 5, 5 of 7 | the left half's mean and spread 0 |
| an [[instance]]'s place in the top level for its custom index | stage 5, 0 of 7 | the whole frame magenta |
| BRDF sampling in both halves | stage 5, 4 of 7 | (192, 64) white, (130, 2) 0; the right half's spread 0.1893 |
| one camera across the whole frame | stage 5, 5 of 7 | (192, 64) 44, (130, 2) 23 |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the place for the custom index, the floor stored first | passes, 7 of 7 | nothing |
| the bounce left out of the right half | passes, 7 of 7 | nothing |
| both cosines left unchecked | passes, 7 of 7 | nothing |
| the lamp point from one random number | passes, 7 of 7 | nothing |
| the floor point not offset | passes, 7 of 7 | nothing |

Without the lamp in the top level the right half still passes: next event estimation chooses its points from the lamp's
numbers in the shader, not from the geometry, and its shadow rays find nothing in the way. Only the left half, which must
hit the lamp, goes black. With both custom indices 0, a bounce that hits the lamp is taken for the floor: black again.
Read by its place in the top level instead of its custom index, the lamp, stored first, is taken for the floor and the
floor for the lamp: every camera ray then seems to miss the floor, and the whole frame is magenta. Stored the other way
round, the place and the custom index agree, and that mistake passes.

Four more changes pass, measured, and each for a reason of its own (`renders/make.out` has what each does to the halves,
the shadow ray's own row among them):

@terminal renders/make.out 62-89

- **No shadow ray** fails, but only one check sees it: the plate's pixel, (254, 126), 9 where the right shader gives 0.
  Everywhere else nothing stands between the floor and the lamp, and counting every lamp point as seen gives the same
  picture: the right half's mean came out 0.1363, inside its check, because the plate's shadow is only 1,190 pixels.
- **The bounce left out of the right half**: it adds nothing, so leaving it out changes no estimate's average. It is
  there for the path that goes on, and for the mistake of counting the lamp twice.
- **Both cosines left unchecked**: the lamp is above every floor point and faces down, so both cosines are always
  above 0 here.
- **The lamp point from one random number**: the points then lie on the lamp's diagonal only, a pdf that is not 1 /
  area, but on a lamp this small and square the diagonal's average comes out close to the square's: the right half
  0.1334, off the exact values by 0.0096 against 0.0084.
- **The floor point not offset**: some rays found the floor they leave, and the right half lost 2% of its light,
  0.1314 against 0.1345, inside its check of 0.130 to 0.139 (the left half, noisier, 0.1340). A check tight enough to
  fail it would leave a right shader on a GPU that rounds down, 0.1325 (Step 3), only 0.0011 of room, and how often a
  ray finds the [[surface]] it leaves differs from GPU to GPU; so the offset is checked only by reading it. Lesson
  136's floor point lost 15% of its light without it (Lesson 136, Step 5).

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson140/main.cpp` (new) | Lesson 135's app, with the lamp | 7 |
| `apps/lesson140/shader.comp` (new) | the two cameras, the random numbers and BRDF sampling on the left; then next event estimation on the right | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, and two `uint`s of push constants in this order. The names are yours; the
sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

Run `RunApps.bat 140` (Linux: `./RunApps.sh 140`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app, and the lamp {think}

@job
`main.cpp`, new: your Lesson 135 app, renamed, with the lamp and the plate. The scene now holds two objects, the floor
and a small square lamp above it, each its own bottom level and its own [[instance]], told apart by their custom
indices; the floor's bottom level also holds the plate (Step 1), so the shader takes it for floor. The app pushes and
plans for 16 samples a pixel. Everything else is Lesson 135's: the 256 by 128 frame and the set the
shader reads, one invocation a pixel, and the frame written to the file `--out` names, with exit code 0; anything that
fails is logged, and the program ends with another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for
now it only has to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step
7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
The two halves need the lamp in different ways. The left half's bounces must find it by tracing, so it must be in the
top level; the right half chooses its points on the lamp from numbers the shader knows, and only traces its shadow rays
through the scene. When a ray does hit something, the shader must tell the lamp from the floor, and an [[instance]]'s
custom index is the number the app gives it for exactly that. The plate needs no number of its own: whatever a ray
meets on its way to the lamp blocks it, so the plate only has to be there, out of the cameras' sight. The lamp goes into the top level first, so that its place
there, 0, is not its custom index, 1: a shader that reads the place instead shows it at once (Step 5). The figure is the
scene.

@figure scene

@rules
== From Lesson 135
Lesson 135's app, renamed: the log category `Lesson140`, the program `lesson140`, the title "Next event estimation" | no check reads the names; they are what the log and `--help` say.
the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8).
the device, the allocator and the structures as your Lesson 135 app makes them: the acceleration structure, ray query and deferred host operations extensions, the acceleration structure and ray query features, device addresses for the device and the allocator, and the structure functions found by `vkGetDeviceProcAddr` | the shader traces with ray queries from a compute shader, as Lesson 135's does (Lesson 126 first); the loader does not export the structure functions (Lesson 115). Nothing of this changes here.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0, so a pool left at its default passes here: checked only by reading it.
the floor: two triangles, the corners (-50, 0, -50), (50, 0, -50), (50, 0, 50) and (-50, 0, 50), its own bottom level; each build's barrier to the next build and to the compute shader stage | the camera rays look straight down at x and z from -1 to 1 (Step 8), so every one hits it. The barrier makes each build visible to the next build and to the shader's ray queries (Lesson 136, Step 7).
the frame: 256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the set: binding 0 the frame, binding 1 the top level, both for the compute stage; the pipeline: `shader.comp` from the app's folder, the set's [[layout]], 8 bytes of push constants for the compute stage | the checks read the two halves of a 256 by 128 picture; the contract (Step 6) says the rest.
== The plate
the plate: two more triangles in the floor's bottom level, the vertices (0.34, 0.51, 0.34), (0.62, 0.51, 0.34), (0.62, 0.51, 0.62) and (0.34, 0.51, 0.62) after the floor's four, the indices 4, 5, 6 and 4, 6, 7; that bottom level then has 8 vertices and 4 triangles | at height 0.51 it is above the cameras, which start at 0.5 and look down, so no camera ray meets it; between the floor's corner at (0.98, 0.98) and the lamp it hides the whole lamp, so pixel (254, 126) is exactly 0 (Step 1). That is the check that sees the shadow ray: without one, it came out 8 to 11 (Step 3). In the floor's bottom level it has custom index 0, so a bounce that meets it counts as meeting the floor, which adds nothing either. «PLATEV»
== The lamp
the lamp: two triangles, the corners (-0.25, 1, -0.25), (0.25, 1, -0.25), (0.25, 1, 0.25) and (-0.25, 1, 0.25), the indices 0, 1, 2 and 0, 2, 3; a bottom level of its own, built as the floor's | the lamp is its own object, and an [[instance]] of its own carries its own custom index. Either winding: the [[instances]]' flags are 0 (`AsInstanceDesc`'s `flags` starts at 0) and the shader's rays are only opaque, so nothing is culled, and the lamp is hit from below whichever way its triangles turn. That it faces down is in the shader's numbers (Step 9).
two [[instances]], both the identity, stored in this order: the lamp, custom index 1, then the floor, custom index 0; the top level's count 2 | the shader takes a hit for the lamp only at custom index 1 (Step 8). Stored in this order, an [[instance]]'s place is not its custom index: a shader that reads the place took the lamp for the floor, and the whole frame came out magenta, 0 of 7; with the floor stored first the two numbers agree and the same shader passed (`renders/variants.out`, lines 326 to 424). Both custom index 0: the left half black, 5 of 7 (lines 210 to 243). The lamp left out of the top level: the left half black, 5 of 7, the right half still right (lines 176 to 209; Step 5).
== What changes
the push constants `maxBounces` 1 and `samples` 16, recorded before the dispatch; the plan `PlanPathTracer({256, 128}, 16, 1, local)`, its `groups` dispatched, its `maxRaysPerFrame` to the log | the checks are made for 16: at 256 the left half's spread was 0.0806, below its check's 0.16 to 0.22 (Step 3). The plan counts 2 rays a sample, 1,048,576 for the frame (`renders/runlog.out`). Counted from the shader, the frame traces 819,200: 17 a pixel on the left, the camera ray and 16 bounces, and 33 on the right, the camera ray and a shadow ray and a bounce for each sample. The frame stays within its plan, though a right-half pixel traces one ray more than the 32 the plan gives it.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 135 app builds the floor's bottom level with one call of the function that builds a structure; the plate
is four more vertices and two more triangles in that same call, and the lamp is a second call, with its own vertices. `MakeInstance` (Lesson 114) takes an `AsInstanceDesc` for each [[instance]].
The trap: the top level now counts two [[instances]], in its build's count and in the size of the buffer that holds
them.

@pseudo
from your Lesson 135 app, renamed:
    the log category: FRG_LOG_CATEGORY_FILE(Lesson140)
    Arguments("lesson140", "Next event estimation")
    InstanceBuilder: SetApplicationName("lesson140")
floor = a bottom level of the floor's four vertices and the plate's four,
    {-50, 0, -50,  50, 0, -50,  50, 0, 50,  -50, 0, 50,
     0.34, 0.51, 0.34,  0.62, 0.51, 0.34,  0.62, 0.51, 0.62,
     0.34, 0.51, 0.62}, {0, 1, 2,  0, 2, 3,  4, 5, 6,  4, 6, 7}
lamp = a bottom level of {-0.25, 1, -0.25,  0.25, 1, -0.25,
                          0.25, 1, 0.25,  -0.25, 1, 0.25},
                         {0, 1, 2,  0, 2, 3}
for k in 1, 0:
    MakeInstance(transform the identity, customIndex k,
                 blas floor if k is 0 else lamp)
the top level of the two
pushed = {1, 16}
plan = PlanPathTracer({256, 128}, 16, 1, local)
    log "rays at most: " and its maxRaysPerFrame; dispatch its groups

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes `shader.comp`.

## Step 8 · The shader: two cameras, and BRDF sampling {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame. Each half of
the frame is a camera of its own over the same square of floor, x and z from -1 to 1. Each invocation finds its floor
point with a camera ray, then, in the left half, averages 16 samples of BRDF sampling: a cosine-weighted bounce from
its own random numbers, which brings back `albedo x emission` if it hits the lamp and nothing if it does not. The right
half adds nothing yet and stays black; Step 9 gives it next event estimation. Its declarations are Step 6's contract.

@idea
One small function answers the question every ray here asks, what does it find: nothing, the floor, or the lamp, told
apart by the custom index the app gave it (Step 7). With it, BRDF sampling is three lines of thought: draw a
cosine-weighted bounce, trace it, and if it found the lamp add `f x L_e x cos(theta) / pdf`, which for these directions
is the albedo times the emission, 4 (Step 1). The random numbers are Lesson 139's: each pixel its own stream from
`PixelRng`. The two cameras are one camera with the pixel's x taken within its half, so both halves see the same floor.

@figure samples

@rules
== The contract
`#version 460`, and the extension `GL_EXT_ray_query`, required | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 479 to 492).
the three declarations of Step 6; the group 8 by 8 | Step 7's set and push constants; the app plans its groups from the group's size it reads from the shader, 32 by 16 of 8 by 8 here. An invocation outside the frame returns before writing: here there is none, checked only by reading it.
== What a ray finds
`Trace`: a ray query from an origin along a direction, opaque, cull mask 0xFF, tMin 0, to a given tMax; the answer 0 if it commits nothing, 2 if what it commits has the custom index 1, else 1; and the distance it committed | 1 is the floor and 2 the lamp: the app gave the lamp custom index 1 (Step 7). The custom index, not the [[instance]]'s place: read by its place, the lamp, stored first, was taken for the floor and the floor for the lamp, so every camera ray seemed to miss the floor, and the whole frame came out magenta, 0 of 7 (`renders/variants.out`, lines 326 to 414).
== The camera
each half its own camera: the pixel's x within its half, x mod 128, and its y; the eye (((x + 0.5) / 128 - 0.5) x 2, 0.5, ((y + 0.5) / 128 - 0.5) x 2), with 128 the half's width and the frame's height, both from the image; straight down, tMax 100; if `Trace` finds anything but the floor, magenta (1, 0, 1) and return | each half shows the same floor, x and z from -1 to 1, so pixel (192, 64) is the floor point under the lamp's centre, as (64, 64) is in the left half, and (130, 2) is near the floor's corner: the checks read those two where this camera puts them. At height 0.5 the eye is below the lamp, so a camera ray never meets it. One camera across the whole frame: (192, 64) came out 44 and (130, 2) 23, 5 of 7 (lines 435 to 468).
the floor point: the eye plus the ray's direction times its distance, [[moved]] off the floor by your `OffsetRayOrigin` port with the normal (0, 1, 0) | the bounces and shadow rays start at tMin 0. Without it, some found the floor they leave: the right half came out 0.1314, 2% short of 0.1345, yet inside its check, so all seven passed (lines 469 to 478; `renders/make.out`, lines 76 to 82): checked only by reading it here (Step 5).
== The random numbers
your Lesson 139 `PcgHash`, `NextUint` and `NextFloat`, in GLSL: the same formulas, every `uint` wrapping at 2^32 as yours does; each pixel's stream `PixelRng(x, y, the frame's width, 0)` | Lesson 139's generator, whose streams never repeat a seed within a frame. Any good stream passes: the checks allow for it (Step 3).
== BRDF sampling, the left half
a cosine-weighted bounce: r and phi from the next two numbers, phi 2 pi times its number; the direction (cos(phi) sqrt(r), sqrt(1 - r), sin(phi) sqrt(r)), its pdf cos(theta) / pi | Lesson 134's cosine-weighted directions around +y, the floor's normal.
each sample: `Trace` the bounce from the floor point, tMax 100; if it finds the lamp, add the albedo 0.5 times the emission 8 | `f x L_e x cos(theta) / pdf` with `f` the albedo over pi and the pdf cos(theta) over pi: albedo x emission, 4 (Step 1). With both custom indices 0, no bounce found the lamp and the left half came out black, 5 of 7 (Step 5).
the estimate: the sum over the pushed `samples`, 16, written with `imageStore` as (estimate, estimate, estimate, 1) | the checks read (r + g + b) / 3. The left half's checks are a mean of 0.126 to 0.148 and a spread of 0.16 to 0.22, BRDF sampling's speckle.
the right half adds nothing, for now | it stays black: four of its checks fail until Step 9, and the plate's pixel, which wants black, passes for now, since the whole half is.

@checks Stage 3 checks this file's methods; then the app runs and the picture is checked. The left half's two checks pass; the right half's four fail, since it is black, and the plate's pixel passes for the same reason (What you see now). Stage 3's check "The shader traces with a ray query" passes already, with no shadow ray yet: it looks for `OpRayQueryInitializeKHR`, which the camera ray's and the bounces' queries compile to, so it cannot tell. The plate's pixel, (254, 126), is the check that sees the shadow ray (Step 9).

@hint
A ray query, as in Lesson 126, Step 8, with `rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)` for the custom
index of what it committed. Your Lesson 139 functions port to GLSL almost word for word: `uint` in place of
`uint32_t`, and the stream passed `inout`. The pixel's half is its x against half the frame's width. The trap: the custom index, not
`rayQueryGetIntersectionInstanceIdEXT`, which is the [[instance]]'s place in the top level.

@pseudo
#version 460, extension GL_EXT_ray_query : require
the group: local size x 8, y 8; the three declarations of Step 6
kPi = 3.14159265358979, kAlbedo = 0.5, kEmission = 8.0
PcgHash, NextUint, NextFloat, PixelRng: your Lesson 139 functions
OffsetRayOrigin(p, n): your port, Lesson 130
CosineDirection(inout s):
    r = NextFloat(s); phi = 2 * kPi * NextFloat(s); q = sqrt(r)
    return (cos(phi) * q, sqrt(1 - r), sin(phi) * q)
Trace(origin, dir, tmax, out t):
    query q: scene, Opaque, 0xFF, origin, 0.0, dir, tmax
    while Proceed(q): nothing
    nothing committed: t = tmax; return 0
    t = q's distance
    return 2 if q's committed custom index is 1, else 1

main:
    px = ivec2(global invocation id .xy); size = imageSize(frame)
    if px is outside size: return
    neeHalf = px.x >= size.x / 2
    local = (px.x % (size.x / 2), px.y) + 0.5; half = (size.x / 2, size.y)
    eye = ((local.x / half.x - 0.5) * 2, 0.5, (local.y / half.y - 0.5) * 2)
    if Trace(eye, (0, -1, 0), 100, t) is not 1:
        imageStore(frame, px, (1, 0, 1, 1)); return
    p = OffsetRayOrigin(eye + (0, -1, 0) * t, (0, 1, 0))
    state = PixelRng(px.x, px.y, size.x, 0)
    sum = 0
    for s in 0 .. pc.samples - 1:
        if neeHalf: nothing                                  (until Step 9)
        else:
            b = CosineDirection(state)
            if Trace(p, b, 100, tb) is 2: sum += kAlbedo * kEmission
    e = sum / pc.samples
    imageStore(frame, px, (e, e, e, 1))

@mine

@seen Stages 1 to 4 pass, and the picture is checked: 3 of 7. The left half's mean and spread pass: that half is BRDF sampling, done. The right half is black, so its two pixels, its mean and its spread fail, and the plate's pixel, which wants black, passes for now. Step 9 gives it next event estimation.

## Step 9 · Next event estimation {think}

@job
`shader.comp` again: the right half's samples. For each one, a point chosen uniformly on the lamp, a shadow ray from
the floor point toward it, and, if nothing is in the way, the weight `f x L_e x cos(theta) x cos(theta') x area / d^2`
(Step 2); then the path's bounce, which adds nothing whatever it hits. This is the step that teaches the technique: the
right half's checks are the ones that fail without it: left black, as at Step 8, all four; done by BRDF sampling
instead, three, while its mean, unbiased either way, passes (Step 5). Without the shadow ray alone, the plate's pixel,
(254, 126), fails.

@idea
Step 2 is the whole idea: choose the light, not the direction, and divide by the pdf of that choice turned into solid
angle, maths day [M21](maths:21)'s `d^2 / cos(theta')`. Every sample then lands on the lamp and differs only in its
distance and two cosines, so 16 of them are already close to the exact value. The shader cannot know the lamp from the
top level: it knows it from its own numbers, its corners, height, emission and area. Two traps, both in Step 4: a shadow
ray that runs all the way to the lamp finds the lamp itself, and a bounce that hits the lamp must not count it again.

@figure twice

@rules
the lamp's numbers in the shader: x and z from -0.25 to 0.25, height 1, facing down, emission 8, area 0.25 | the shader chooses its points from these, not from the geometry: so the right half passes even with the lamp left out of the top level (Step 5). They must agree with the app's lamp (Step 7), or the two halves see two lamps.
a point uniform over the lamp: its x and its z each from a number of its own | a uniform point has the pdf 1 / area (Step 2). With one number for both, the points lie on the lamp's diagonal only: all seven checks still passed (`renders/variants.out`, lines 425 to 434; `renders/make.out`, lines 69 to 75): checked only by reading it.
the way to it: the point less the floor point; `d^2` its length squared, `d` its length, `w` it over `d`; cos(theta) and cos(theta') both `w`'s y | the floor's normal is +y, and the lamp's is -y, facing down: the way back from the lamp is `-w`, whose dot product with -y is `w`'s y.
the shadow ray: `Trace` from the floor point along `w`, its tMax `d` times (1 - 1e-4); the lamp is seen if it finds nothing | stopped just short of the lamp: run all the way, it found the lamp itself, and the half lost 9% of its light, 5 of 7, (192, 64) 65 (`renders/variants.out`, lines 55 to 88). With no shadow ray at all, every lamp point counted as seen, the plate's pixel (254, 126) came out 9 where its check wants 0 to 3: 6 of 7 (lines 287 to 305; `renders/make.out`, lines 62 to 68); over 100 streams, 8 to 11 (Step 3). It is the one check that sees the shadow ray: nowhere else does anything stand between the floor and the lamp.
the weight, added when the lamp is seen and both cosines are above 0: `f x L_e x cos(theta) x cos(theta') x area / d^2`, `f` the albedo 0.5 over pi | Step 4: cos(theta') left out, the half came out 0.1616 and (130, 2) 18, 5 of 7 (lines 89 to 120); the area left out, four times too bright, 3 of 7 (lines 121 to 175). Both cosines left unchecked, all seven passed (lines 316 to 325): here they are always above 0, so the test is checked only by reading it.
then the path's bounce: a cosine-weighted direction, traced from the floor point with tMax 100, adding nothing whatever it finds | the next event has already counted all the light the lamp sends here: counted again, the half came out 0.2667 and (192, 64) 137, 4 of 7 (lines 11 to 54). Left out, all seven passed (lines 306 to 315; `renders/make.out`, lines 83 to 89): it adds nothing, so the picture is the same.

@checks The right half's four checks, which failed at Step 8, start passing: all seven pass. The plate's pixel passed already; now it passes because the shadow rays find the plate.

@hint
`dot`, `sqrt` and a division give `d^2`, `d` and `w`. The shadow ray is a call of your `Trace`, whose answer 0 means it
found nothing. The trap: the weight divides by `d` squared, and `cos(theta')` is a factor of its own, even though here
it is the same number as `cos(theta)`.

@pseudo
kLampHalf = 0.25, kLampHeight = 1.0; kLampArea = 4 * kLampHalf * kLampHalf
f = kAlbedo / kPi

in the loop, the right half, in place of Step 8's nothing:
    onLamp = (-kLampHalf + 2 * kLampHalf * NextFloat(state), kLampHeight,
              -kLampHalf + 2 * kLampHalf * NextFloat(state))
    toLamp = onLamp - p; d2 = dot(toLamp, toLamp); d = sqrt(d2)
    w = toLamp / d; cosTheta = w.y; cosThetaLamp = w.y
    visible = Trace(p, w, d * (1 - 1e-4), ts) is 0
    if visible and cosTheta > 0 and cosThetaLamp > 0:
        sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2
    b = CosineDirection(state); Trace(p, b, 100, tb)       (adds nothing)

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 140           # Linux: ./RunApps.sh 140
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 7 of 7 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's plate and its check, the change of the [[instances]]' order, the move of the shader out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Production path tracers do next event estimation at every bounce, usually for one light chosen at random from
many. Where the lamp is large or the [[surface]] glossy, BRDF sampling can be the better of the two, and renderers then
weigh both together: multiple importance sampling, Lesson 141.
@end

# Where this shows up next

- [Lesson 141](lesson:141) is multiple importance sampling.
