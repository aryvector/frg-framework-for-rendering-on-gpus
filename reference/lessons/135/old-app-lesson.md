lesson: 135
title: The rendering equation term by term
emoji: ∫
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 134, about ten minutes. A colleague's furnace pixel comes out right with one sample and far too
dark with four. Before you open a hint, say what the throughput is at the start of the second path.

@fixit 134a

# Before you start

@outcome
A matte floor under a sky that is brightest straight overhead, seen from straight above: every pixel is one evaluation
of the **rendering equation**, and its exact value is known, 0.5. The image estimates it two ways, by averaging
**samples** of `f x L_i x cos(theta) / pdf`: on the left with directions chosen uniformly over the hemisphere, on the
right with **cosine-weighted** directions, the choice Lesson 134's loop made. Both come out 0.5; the right is 2.5 times
less noisy. Measured first, on the course's GPU: the two halves at 16, 256 and 1,024 samples, and five mistakes. Then
you write all of it: the app, Lesson 126's with a floor and push constants, and its shader, the two estimators, in two
steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and
a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The rendering equation, one term at a time {background}

The light a point of a [[surface]] sends towards the camera is what it emits, plus what it [[reflects]]: of the light arriving
from every direction of the hemisphere above it, the share the [[surface]] sends the camera's way. Written as an integral,
for a [[surface]] that emits nothing:

@figure terms

Each term is a line of the shader you write (Steps 8 and 9), and the names here are the reference app's:

- `f`, the **BRDF**: how much of the light arriving from one direction leaves in another. A matte [[surface]] sends the
  same into every direction: its albedo over pi, `0.75 / pi` here.
- `incoming`, **L_i**: the light arriving along the direction. A ray query answers it: if the ray escapes, the sky's
  radiance in that direction, `cos(theta)` here; if it meets something, 0 in this scene, which has no other light.
- `cosTheta`, the **cosine term**: light arriving at a slant spreads over more of the floor, so it lights each bit of
  it less, by the cosine of its angle from the normal.
- The integral adds up every direction of the hemisphere, 2 pi of solid angle.

For this floor and sky the integral is `(0.75 / pi) x (2 pi / 3) = 0.5`, at every pixel. No real scene has an answer in
closed form; this one is built to, so that the estimates can be checked against it.

What the shader shares with the app is fixed by the app's set (Step 7) and its push constants: the frame at binding 0,
the scene at binding 1, and two unsigned integers pushed, the most bounces and the samples a pixel, in that order. That
much is the contract, so it is given here and in the README; the names are yours, the set, the bindings, the format,
the types and their order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

## Step 2 · Estimating it with random directions {background}

A shader cannot add up every direction. It chooses some at random, and for each works out `f x L_i x cos(theta)`, then
divides by `pdf`, how likely that direction was to be chosen: a direction chosen twice as often must count half as
much, or the directions chosen often would outweigh the rest. The average of many such samples is the integral; that it
always is, and how fast it gets there, is Lesson 136's.

@figure directions

- **Uniform**: `cos(theta)` uniform in [0, 1), so every bit of the hemisphere is as likely as every other: the band of a
  hemisphere between two heights has an area of 2 pi times the difference in height, and `cos(theta)` is the height, so
  equal steps of it hold equal areas. `pdf` is 1 over the hemisphere's 2 pi. One sample is `1.5 cos(theta)^2`: 0 near
  the horizon, 1.5 straight up.
- **Cosine-weighted**: `r` a random number uniform in [0, 1), a point `sqrt(r)` from the centre of a disc of radius 1, at
  a random angle around it (the square root makes equal areas of the disc equally likely, not equal distances from its
  centre), then lifted straight up onto the hemisphere: more directions near the normal, `pdf` `cos(theta) / pi`. Then `f x cos(theta) / pdf` is `(0.75 / pi) x cos(theta) /
  (cos(theta) / pi)`, the albedo, 0.75: one sample is the albedo times what arrives, `0.75 cos(theta)`.

That cancellation is why Lesson 134's bounce loop multiplies the throughput by the albedo and nothing else: its
directions are cosine-weighted. With uniform directions the weight is `f x cos(theta) / pdf`, `2 x albedo x
cos(theta)`, and the albedo alone is wrong.

Both kinds of sample average 0.5. They differ in how far one sample strays: worked out from the two formulas, a spread
of 0.447 for uniform directions and 0.177 for cosine-weighted ones; an average of N samples strays that over the square
root of N.

## Step 3 · Measured: the two halves {background}

The reference app's shader, one bounce, with the floor and the sky above; 256 by 128, each half's mean and spread taken
as `RunApps`' checks take them, the standard deviation of a half's pixels (`renders/measure135.cpp`, run by
`renders/make.sh`, with a copy of the shader beside it, `renders/shaders/terms.comp`, the same file; everything it
printed is in `renders/make.out`):

@terminal renders/make.out 1-17

@image 135-given.png,135-sixteen.png Left: 256 samples a pixel, the reference app's. Right: 16 samples a pixel. In each, uniform directions on the left, cosine-weighted on the right.

Both halves came out 0.5 at every sample count, to the third decimal. The spreads follow the square root: 0.447 / 16 is
0.0280, measured 0.0277; 0.177 / 16 is 0.0110, measured 0.0112; at 16 samples 0.1107 and 0.0447, at 1,024, 0.0140 and
0.0057. Cosine-weighted directions were 2.5 times less noisy for the same samples; the same noise from uniform ones
would take 6 times the samples. The third line of each case is one pixel of each half, its red byte from 0 to 255:
(64, 64) in the uniform half, (192, 64) in the cosine half; the exact 0.5 is 127.5.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 18-42

| The change | The uniform half | The cosine half |
|---|---|---|
| the albedo alone as the weight, in both halves | 0.3751 | 0.5001, right |
| the uniform pdf written 1 / pi | 0.2501 | 0.5001, right |
| the cosine term left out | 0.7502 | 0.7490, spread 0 |
| cosine-weighted directions in both halves | 0.4999, spread 0.0110 | 0.5001 |
| the bounce ray from the hit point itself, not offset | 0.4256 | 0.4253 |

The albedo alone is right only where the cosine and the pdf cancel: with uniform directions it is the average of
`0.75 cos(theta)`, 0.375. A pdf of 1 / pi says the hemisphere is pi of solid angle, half its real 2 pi, so every sample
counts half, and the answer halves. Without the cosine term, the cosine half's every sample is `(0.75 / pi) x cos(theta)
/ (cos(theta) / pi)`, where the `cos(theta)` on top is now the sky's L_i, not the cosine term: 0.75 exactly, no noise at
all, and wrong. 0.75 is 191.25 of 255, which the 8-bit frame stores as 191: the 0.7490 measured. Cosine-weighted directions in both halves give two right answers; only the left half's spread shows that it
is not the estimator the lesson asked for. And a bounce ray started on the floor itself, with no offset, lost 15% of the
light on the course's GPU: some of the rays met the floor they started on, the mistake Lesson 129's offset is for.
Another GPU may lose more, less or none: how often a ray from exactly on a [[surface]] meets it is the GPU's.

## Step 5 · What the app does, and its mistakes {background}

Lesson 126's app, with: the scene, one square 100 across at y = 0, one instance; a 256 by 128 frame; 8 bytes of push
constants, `maxBounces` 1 and `samples` 256; the dispatch, `PlanPathTracer`'s groups. The finished app changed one way
at a time, through `RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 5 of 5 | |
| the albedo alone as the weight | stage 5, 3 of 5 | the uniform half's mean 0.3751 |
| the uniform pdf written 1 / pi | stage 5, 2 of 5 | the uniform half's mean 0.2501 |
| the cosine term left out | stage 5, 1 of 5 | means 0.7502 and 0.7490; the cosine half's spread 0 |
| cosine-weighted directions in both halves | stage 5, 4 of 5 | the uniform half's spread 0.0110 |
| the halves the other way round: uniform on the right | stage 5, 3 of 5 | the left half's spread 0.0110, the right's 0.0283 |
| the bounce ray not offset | stage 5, 3 of 5 | means 0.4256 and 0.4253 |
| `OffsetRayOrigin` without its rule near zero, the camera ray's distance one float step past 2 | stage 5, 1 of 5 | means 0.0747 |
| 16 samples pushed, not 256 | stage 5, 3 of 5 | spreads 0.1107 and 0.0447 |
| no push constants recorded | stage 4 | `VUID-vkCmdDispatch-maintenance4-08602` |
| no push constants recorded, maintenance4 enabled | stage 5, 0 of 5 | both halves 1, white, spread 0; the layer silent |
| one random state for every pixel | stage 5, 1 of 5 | means 0.5608 and 0.4745, spreads 0 |
| the random state without its constant | stage 5, 4 of 5 | pixel (0, 0) black |
| the seed a hash of the pixel's index | stage 5, 4 of 5 | pixel (0, 0) black |
| `maxBounces` 0 pushed, not 1 | passes, 5 of 5 | nothing: the shader never reads it |
| no bounce ray: the sky's radiance taken for every direction | passes, 5 of 5 | |
| cosine-weighted directions with `r`, not its square root, for the radius | passes, 5 of 5 | |
| the camera's hit assumed at distance 2, not read from the query | passes, 5 of 5 | |
| `OffsetRayOrigin` without its rule near zero | passes, 5 of 5 | |
| the camera ray's distance one float step past 2 | passes, 5 of 5 | |
| two other seeds for the random state | passes, 5 of 5 | |

Without push constants, the shader reads values that were never set. The specification: "If the maintenance4 feature
is not enabled, then for each push constant that is statically used by a bound shader, a push constant value must have
been set for the same pipeline bind point, ..."; the rest of the sentence is about the pipeline layout being
compatible. The engine enables only the features an app asks for, and this app does not ask for maintenance4, so the
rule applies and the validation layer stopped stage 4. The last but one row enabled it as well (a
`VkPhysicalDeviceVulkan13Features` with `maintenance4` true, added to the device), and the rule is gone; the
specification says instead: "Reads of undefined push constant values by the executing shader return undefined
values." The layer said nothing, and on the course's GPU both halves came out white; another GPU may draw anything.
`maxBounces` 0 passed: the shader does one bounce whatever it is told, and never reads `maxBounces`.

The seed is yours: seven different seeds all passed. But a pixel whose state starts at 0 stays at 0, since the hash of 0
is 0, so all its numbers are 0 and it comes out black: the seed without its constant, a hash of the pixel's index, and
the index itself each do that to (0, 0), and the fifth check sees it (`renders/seeds.py`, `renders/seeds.out`). One state
for every pixel made every pixel the same estimate, and four checks failed.

The other rows that pass, each for a reason measured or worked out from the shader. No bounce ray: every bounce ray here
escapes, so the sky's radiance taken without tracing gives the same samples, and the stage 3 check, which looks for a ray
query anywhere in the shader, is satisfied by the camera ray's: the bounce ray is checked only by reading it. The radius
`r`: the direction's y is still the square root of 1 - `r`, and here a sample reads nothing else, since every bounce ray
escapes and the sky and the cosine read only y; the direction is then not of length 1, which a scene with something to
hit would show. The hit at distance 2: the floor is exactly there, 2 below the eye. And `OffsetRayOrigin` without its
rule near zero passed only because this GPU reports the camera ray's distance as exactly 2, so the hit point's y is
exactly 0: one float step further, as another GPU's rounding may give it, and every bounce ray started under the floor,
1 of 5. The reference app passed both ways.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson135/main.cpp` (new) | Lesson 126's app, the floor and the push constants | 7 |
| `apps/lesson135/shader.comp` (new) | the estimator, cosine-weighted; then uniform directions on the left | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 135`
(Linux: `./RunApps.sh 135`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 126 app, with its arrow and floor taken out: this lesson's floor, a square 100 across
at y = 0, as the only [[instance]] of the top level; a 256 by 128 frame; the compute pipeline from `shader.comp` with 8
bytes of push constants; the dispatch planned by your `PlanPathTracer` (Lesson 134), with the plan's most rays logged;
and the two push constants recorded before the dispatch, 1 bounce and 256 samples. The frame goes to `--out`, the
program exits with code 0, and anything that fails is logged and ends the program with another code. Until there is a
shader, `RunApps` stops before it runs the app, so for now it only has to build. `main.cpp` includes the engine headers
whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses,
since an app has no `Pch.hpp`.

@idea
Lesson 126's app already does everything but two things: it has no push constants, and it counts its groups itself.
The push constants are how the app tells the shader how many samples to take, so the pipeline's [[layout]] must have
room for them and the command buffer must set them before the dispatch that reads them. The plan is Lesson 134's: one
function that, from the frame's size, the samples and the bounces, gives both the groups to dispatch and the most rays
the frame can trace, so the numbers the app logs and the work it asks for come from one place. The scene is as simple
as a scene can be: one square, so large that the camera's rays, straight down, all meet it, and the bounce rays, up,
all miss it.

@figure terms

@rules
== From Lesson 126
Lesson 126's app, renamed: the log category `Lesson135`, the program `lesson135`, the title "The rendering equation, term by term"; the same device, acceleration-structure functions, properties, build barrier, set and commands; without the arrow, Lesson 126's floor and the two [[instances]] | the checks read this scene, the floor alone.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0 (Lesson 56, Step 8), so a pool left at its default family passes here: checked only by reading it.
== The scene
the floor: one geometry of the four corners (-50, 0, -50), (50, 0, -50), (50, 0, 50) and (-50, 0, 50), the indices 0, 1, 2 and 0, 2, 3; one bottom level of it | the shader's camera rays look straight down at x and z from -1 to 1 (Step 8), and one that missed the floor would draw magenta; the bounce rays go up, so 100 across is far more than they could ever meet.
one [[instance]] of it through `MakeInstance`: the identity, custom index 0, mask 0xFF; the top level of that one | the shader reads no custom index, but each [[instance]] gets its own number, the floor 0.
== The frame and the pipeline
the frame: 256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source, and its read-back buffer; the set as Lesson 126's, the frame at binding 0 and the top level at binding 1 | the checks read a 256 by 128 picture, two halves of 128 by 128; the contract of Step 1.
the compute pipeline from `shader.comp` in the app's folder, built with the set's [[layout]] and a push-constant range of 8 bytes at offset 0 for the compute stage | the `PC` block of Step 1, two `uint`s. "a descriptor slot in [[layout]] must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`; Lesson 126, Step 7).
== The plan and the dispatch
the plan: `PlanPathTracer({256, 128}, 256, 1, local)`, `local` the group size `shader.comp` declares, read from its SPIR-V; its `maxRaysPerFrame` logged at the info level; its `groups` dispatched, every message of `ValidateDispatch` ending the program, in place of Lesson 126's `DispatchFor` | Lesson 134, Step 10: 32 by 16 groups of 8 by 8 cover 256 by 128, and the most rays are 2 for each of 256 samples of each pixel, 16,777,216. This shader traces fewer, one camera ray a pixel and 256 bounce rays. No check reads the log line: checked only by reading it.
the push constants: two 32-bit unsigned integers, `maxBounces` 1 and then `samples` 256, 8 bytes at offset 0 for the compute stage, recorded after the set is bound and before the dispatch | the `PC` block, in its order. Step 5: 16 samples left both spreads too wide, 0.1107 and 0.0447, 3 of 5; never recorded, the layer stopped stage 4 on `VUID-vkCmdDispatch-maintenance4-08602`. The shader bounces once whatever it is told and never reads `maxBounces` (0 pushed, it still passed 5 of 5); 1 is pushed so that the block, and the plan's bounce count, say what happens.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet. The app first runs at Step 8.

@hint
`PlanPathTracer` and `PathTracerPlan` are in `<PathTracing/PathTracer.hpp>` (Lesson 134); the plan's `groups` is a
`DispatchSize`. The builder's `AddPushConstantRange` (Lesson 21); `vkCmdPushConstants` takes the pipeline's
[[layout]], `Layout()`, the stage, the offset, the size and a pointer to an array of two `uint32_t`. The trap: Lesson
126's floor is a square at z -0.6 facing +z; this one lies at y = 0 and faces +y.

@pseudo
from your Lesson 126 app: rename to Lesson135 / "lesson135",
    Arguments("lesson135", "The rendering equation, term by term")
    W = 256, H = 128; take out the arrow, the floor, the two instances
floor = build(BOTTOM, {geometry(fv, 4, {0, 1, 2, 0, 2, 3})}, {2}),
    fv the four corners (-50, 0, -50), (50, 0, -50),
                        (50, 0, 50), (-50, 0, 50)
one instance: identity, customIndex 0, blas floor; top level of it
frame, read-back, set layout and set: as Lesson 126
pipeline = ComputePipelineBuilder: SetShader(code),
    AddDescriptorSetLayout(layout),
    AddPushConstantRange(COMPUTE, 0, 8), Build(device)
plan = PlanPathTracer({W, H}, 256, 1, local)
LogInfo: "rays at most: " << plan.maxRaysPerFrame
groups = plan.groups; each ValidateDispatch message: Fail

ImmediateSubmit, recording:
    TransitionImage: UNDEFINED -> GENERAL
    pipeline.Bind; bind the set (COMPUTE)
    pushed = {1, 256}               (maxBounces, samples)
    vkCmdPushConstants(pipeline.Layout(), COMPUTE, 0, 8, pushed)
    dispatch(groups)
    GENERAL -> TRANSFER_SRC_OPTIMAL, the copy,
    RecordHostReadBarrier(COPY, TRANSFER_WRITE); fails: "Tracing failed"
Invalidate; WritePng to --out; destroy each structure; return 0

@mine

@seen

## Step 8 · The estimator, with cosine-weighted directions {think}

@job
`shader.comp`, new, beside `main.cpp`: one invocation a pixel of the 256 by 128 frame. Its camera ray goes straight
down onto the floor, and a ray query confirms the hit. From the hit point, offset off the floor, it averages `samples`
samples of `f x L_i x cos(theta) / pdf`: for each, a random direction over the hemisphere, the bounce ray traced to
find what arrives along it, and the four terms multiplied. The average is the pixel's grey. For now both halves choose
cosine-weighted directions; Step 9 gives the left half uniform ones. Its declarations are Step 1's contract.

@idea
Each line of the estimator is one term of Step 1's equation, and the whole of it is Step 2: choose a direction, ask
how likely it was, and weight what it brings by `f x cos(theta)` over that likelihood. Every term has a place to look
it up: `f` is a constant for a matte floor, `cos(theta)` is the direction's y since the floor's normal is +y, `L_i` is
what a ray along the direction finds, and `pdf` is what the way of choosing says. Random numbers come from a hash: each
pixel starts its own state from its position, and each draw hashes the state again, so pixels do not repeat each
other's directions. The figure is the two ways of choosing.

@figure directions

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required | as Lesson 126's shader: below 460 the compiler does not know `rayQueryEXT` (Lesson 126, Step 8).
the file is `shader.comp`, beside `main.cpp` | stage 3 checks the methods of `shader.comp` (the spec says `methods compute`): its one check, "The shader traces with a ray query", looks for `OpRayQueryInitializeKHR`, which the camera ray's query already puts in the shader: it cannot tell whether the bounce ray is traced. The app loads it by that name (Step 7).
the group: 8 by 8; the declarations of Step 1 | the app plans 32 by 16 groups of it (Step 7); Step 7's set and push constants are the contract.
the pixel: the global invocation [[id]]'s x and y, the size `imageSize(frame)`; outside the image it returns | 256 and 128 are multiples of 8, so no invocation is outside here: checked only by reading it.
== The camera's ray
each half its own [[view]] of the floor: the pixel's place in its half, (x mod 128, y), plus 0.5; the eye at ((that x / 128 - 0.5) times 2, 2, (that y / 128 - 0.5) times 2); the direction (0, -1, 0) | both halves look at the same square of floor, from -1 to 1 in x and z, so each pixel asks the same integral, 0.5, of the two estimators.
its query: `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, tmin 0, tmax 100; nothing committed: magenta, (1, 0, 1), alpha 1, and return | the hit confirmed, as every hit is: a camera ray that missed would show. None does here. With the hit assumed at distance 2, the eye's height, all five passed (`renders/variants.out`, lines 529 to 538): the floor is exactly there, so no check can see it.
the hit point: the eye plus the direction times the committed distance, then `OffsetRayOrigin` of it along the normal (0, 1, 0), your Lesson 130 port (Lesson 130, Step 9) | the bounce rays start off the floor, tmin 0. From the hit point itself, some bounce rays met the floor they started on, and on the course's GPU both halves lost 15 per cent of their light, 0.4256 and 0.4253: 3 of 5 (Step 5).
the port with its rule near zero: a coordinate under 1/32 in magnitude [[moves]] by the normal's component / 65536, added as a number | here it is the rule that does the work: the floor is at y = 0, so the hit point's y is 0 or one float step from it, and 256 steps of its bits would [[move]] it by about 3.6e-43, or leave it under the floor. Lesson 130 could not see this rule; here, without it, all five passed only because this GPU reports the distance as exactly 2. With the distance one float step past 2, as another GPU may report it, that port started every bounce ray under the floor: means 0.0747, 1 of 5 (`renders/variants.out`, lines 613 to 682), where the reference app passed (lines 603 to 612).
== The random numbers
a state for each pixel: `Hash` of x × 9781 XOR y × 6271 XOR 0x9E3779B9, of x and y as unsigned integers; `Hash` the lowbias32 mix of Lesson 126's shader | pixels must not repeat each other's numbers: one state for every pixel made every pixel the same estimate, spread 0 and both means off, 1 of 5 (lines 411 to 480). The seed is yours: seven different seeds passed all five (`renders/seeds.out`). Never 0 at any pixel: `Hash` of 0 is 0, and a state of 0 stays 0 for ever. Without the constant, or with a hash of the pixel's index, pixel (0, 0) starts from 0 and came out black: 4 of 5, the check "Every pixel's random numbers start from a state of its own" (lines 387 to 410 and 559 to 582).
each random number: the state hashed again, then its top 24 bits over 2^24, from 0 to just under 1 | a float holds 24 bits exactly, so each of the 2^24 values is a float of its own.
== One sample
the direction, cosine-weighted: r a random number, φ = 2π times another; s = the square root of r; the direction (cos φ times s, the square root of 1 - r, sin φ times s); its `pdf` its y over π | Step 2: a point of the unit disc lifted onto the hemisphere. With r in place of its square root, all five passed too (lines 481 to 490): the direction's y is still the square root of 1 - r, and in this scene a sample reads nothing else, since every bounce ray escapes and both the sky and the cosine read only y. The direction is then not of length 1, wrong in any scene that has something to hit: checked only by reading it.
`cosTheta` = the direction's y | the cosine term: the floor's normal is +y. Left out of the sample, both halves came out 0.75: 1 of 5 (Step 5).
`incoming`: the bounce ray from the offset hit point along the direction, `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, tmin 0, tmax 100; if it commits nothing, the sky's radiance in its direction, its y and at least 0; if it hits, 0 | L_i (Step 1): this scene has no light but the sky. No check can see whether this ray is traced: every bounce ray escapes, so the sky's radiance taken for every direction drew the same frame, all five passing (lines 583 to 592), and stage 3's check is satisfied by the camera ray's query. Checked only by reading it.
`f` = 0.75 / π, with π as 3.14159265358979 | the BRDF of a matte floor of albedo 0.75. The albedo alone in its place passed the cosine half, 0.5001, and failed the uniform half, 0.3751 (Step 4): it is the weight only where `pdf` cancels the cosine.
the sum of `f x incoming x cosTheta / pdf` over `samples` samples, `samples` from the push constants | one sample of the integral each (Step 2).
== The pixel
its grey: the sum over `samples`, the same in red, green and blue; alpha 1 | the checks read a half's mean and spread of (r + g + b) / (3 × 255); 0.5 is 127.5 of 255 (Step 3).
for now, cosine-weighted directions in both halves | Step 9. Until then the left half's spread is the right half's, 0.0110, and its check fails (What you see now).

@checks Stage 3's check starts passing, and four of the picture's five: both means, the cosine half's spread and pixel (0, 0). "Uniform directions are noisy" waits for Step 9.

@hint
GLSL's `floatBitsToInt` and `intBitsToFloat` are in your Lesson 130 port already. `uint(px.x)` makes the pixel's x an
unsigned integer; `^` is XOR; the reference app writes the constants with a `u`, `9781u`, so every term is plainly a `uint` (GLSL 4.60 would convert an `int` there itself). A function that changes its argument takes it
as `inout uint state`. `pc.samples` is the loop's bound. The trap: `pdf` is the direction's y over π, not π over it;
check it against Step 2's cancellation, where one sample comes out the albedo times what arrives.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the three declarations of Step 1
kPi = 3.14159265358979; kAlbedo = 0.75
Hash(x): Lesson 126's lowbias32
Random(inout state): state = Hash(state)
                     return float(state >> 8) * (1.0 / 16777216.0)
OffsetRayOrigin(p, n): your Lesson 130 port, with its rule near zero
Sky(w) = max(w.y, 0.0)
CosineDirection(inout state):
    r = Random(state); phi = 2 kPi * Random(state); s = sqrt(r)
    return (cos(phi) * s, sqrt(1.0 - r), sin(phi) * s)

main:
    px = the global invocation id's x and y; size = imageSize(frame)
    if px is outside size: return
    local = (px.x mod (size.x / 2), px.y) + 0.5; half = (size.x / 2, size.y)
    eye = ((local.x / half.x - 0.5) * 2.0, 2.0,
           (local.y / half.y - 0.5) * 2.0)
    q: rayQueryInitialize(scene, Opaque, 0xFF, eye, 0.0, (0, -1, 0), 100.0)
    while Proceed(q): nothing
    if the committed type is none:
        imageStore(frame, px, (1, 0, 1, 1)); return
    hitPoint = OffsetRayOrigin(eye + (0, -1, 0) * the committed distance,
                               (0, 1, 0))
    state = Hash(uint(px.x) * 9781 ^ uint(px.y) * 6271 ^ 0x9E3779B9)
    f = kAlbedo / kPi; sum = 0
    for s in 0 .. samples - 1:
        w = CosineDirection(state); pdf = w.y / kPi   (until Step 9)
        cosTheta = w.y
        b: rayQueryInitialize(scene, Opaque, 0xFF, hitPoint, 0.0, w, 100.0)
        while Proceed(b): nothing
        incoming = Sky(w) if the committed type is none, else 0.0
        sum += f * incoming * cosTheta / pdf
    imageStore(frame, px, (vec3(sum / float(samples)), 1.0))

@mine

@seen

## Step 9 · Uniform directions in the left half {quick}

@job
`shader.comp` again: the left half of the frame chooses its directions uniformly over the hemisphere, with the `pdf`
that goes with them, and the right half keeps Step 8's cosine-weighted ones. Both halves then estimate the same 0.5,
and the left one, with the same samples, is about 2.5 times noisier. This step is the comparison the lesson makes, and
"Uniform directions are noisy" is the check that fails without it.

@idea
Uniform over the hemisphere means equal areas of it equally likely, and Step 2's band argument says how: the height of
a band is `cos(theta)`, and equal steps of height hold equal areas, so the direction's y is a random number itself, and
the rest of the direction goes round the normal at a random angle, as far out as a direction of length 1 can. Every
direction is then as likely as any other, so `pdf` is 1 over the hemisphere's 2π. The estimator is unchanged: only the
way of choosing and its `pdf` change, which is the lesson's point.

@figure directions

@rules
the left half, x below half the frame's width, chooses uniformly; the right half as Step 8 | the checks read the left half's spread as the uniform one's. With the halves the other way round, the left spread 0.0110 and the right 0.0283: 3 of 5 (`renders/variants.out`, lines 491 to 528).
the uniform direction: c a random number, φ = 2π times another; s = the square root of 1 - c², at least 0; the direction (cos φ times s, c, sin φ times s) | Step 2: `cos(theta)` uniform from 0 to 1, so every bit of the hemisphere is as likely as every other; s makes the direction's length 1.
its `pdf`: 1 / (2π) | the hemisphere is 2π of solid angle. Written 1 / π, the uniform half came out 0.2501: 2 of 5 (Step 5).
the sample, the same `f x incoming x cosTheta / pdf` | the estimator does not change with the way of choosing; only `pdf` does. With the albedo alone as the weight, the uniform half came out 0.3751 (Step 4).

@checks

@hint
`max(0.0, 1.0 - c * c)` keeps the square root from a value just under 0. A `bool` computed once before the loop says
which half the pixel is in. The trap: the uniform direction's y is the random number c itself, not its square root.

@pseudo
UniformDirection(inout state):
    c = Random(state); s = sqrt(max(0.0, 1.0 - c * c))
    phi = 2 kPi * Random(state)
    return (cos(phi) * s, c, sin(phi) * s)

in main, before the loop: uniformHalf = px.x < size.x / 2
in the loop, in place of Step 8's line:
    if uniformHalf: w = UniformDirection(state); pdf = 1.0 / (2.0 kPi)
    else:           w = CosineDirection(state);  pdf = w.y / kPi

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 135           # Linux: ./RunApps.sh 135
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 5 of 5 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's change (the shader [[moved]] out of the folder for you to write, the fifth check at pixel (0, 0), and the spec's reworded check and hints; the shader itself is unchanged), so it has not been repeated on Windows.

@box At work
Every path tracer's inner loop is this estimator: a direction chosen with a known pdf, and what arrives along it
weighted by the BRDF and the cosine over that pdf. A scene whose answer is known in closed form, like this floor, is a
test for any change to the sampling: a change that [[moves]] the mean is a bug; one that only [[moves]] the spread is a
trade.
@end

# Where this shows up next

- [Lesson 136](lesson:136) is Monte Carlo estimation.
