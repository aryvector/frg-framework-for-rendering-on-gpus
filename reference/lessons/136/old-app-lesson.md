lesson: 136
title: Monte Carlo estimation
emoji: 🎲
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 135, about ten minutes. A colleague's uniform estimate comes out half the answer, however many
draws it takes. Before you open a hint, say how much solid angle a hemisphere has.

@fixit 135a

# Before you start

@outcome
An **estimate** is an average of random **samples**; its mean is the mean of one sample, and its **spread**, how far one
pixel strays, is one sample's over the square root of how many there are. Lesson 135's floor and sky, with albedo 0.5,
so the exact answer is 1/3 and one uniform sample is cos² θ: the image in four bands of 4, 16, 64 and 256 samples a pixel,
each the same grey on average, each half as noisy as the one before. Measured first, on the course's GPU: the four
bands against 0.298 / √N, how far each check's value [[moves]] with other random numbers, and the mistakes. Then you write
both files: the app, Lesson 135's with other push constants, and the shader, the estimate in four bands.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An estimate is an average {background}

Lesson 135 estimated an integral by averaging samples, `f x L_i x cos(theta) / pdf` for random directions. Each sample
is a random number with a **mean**, what it comes to on average, and a **spread**, how far one sample strays from that:
its standard deviation.

For this lesson's floor, albedo 0.5, a uniform sample is `(0.5 / pi) x cos(theta) x cos(theta) x 2 pi`, which is
`cos(theta)^2`, with `cos(theta)` uniform in [0, 1). Its mean is the average of `c^2` for `c` from 0 to 1, 1/3: the
exact answer. Its spread is the square root of the average of `c^4`, 1/5, less the mean squared, 1/9: `sqrt(4 / 45)`,
0.298.

The average of N samples has the same mean, 1/3, at any N: averaging does not move the answer, so the estimate is
**unbiased**. What averaging changes is the spread.

## Step 2 · Why the noise falls as the square root {background}

Add N independent samples and their spreads do not add; their **variances**, the spreads squared, do: the sum's
variance is N times one sample's. Dividing the sum by N divides its spread by N, so its variance by N squared: the
average's variance is one sample's over N, and its spread one sample's over the square root of N.

@figure sqrtn

So halving the noise takes four times the samples: 0.298 at one sample, 0.149 at 4, 0.0745 at 16, 0.0373 at 64,
0.0186 at 256. Every ray after the first few buys less than the one before. The lessons that follow are mostly about
the other way: making each sample stray less.

## Step 3 · Measured: four bands, and other random numbers {background}

The reference app's `shader.comp`, the one you write in Steps 8 and 9: Lesson 135's floor and sky with albedo 0.5,
uniform directions, 256 by 128 in four bands of 64 columns, the push constant `samples` 4 and each band four times the
one before; each band's mean and spread taken as `RunApps`' checks take them (`renders/measure136.cpp`, run by
`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

@image 136-given.png The four bands, 4, 16, 64 and 256 samples a pixel, left to right.

Every band's mean came out 1/3 to within 0.001. The spreads, 0.1475, 0.0735, 0.0375 and 0.0189, are within 2% of
0.298 / √N, and each about half the one before. The line `pixel (0, 0) 41; (1, 0) 136` is the red byte, 0 to 255, of
the first two pixels of the top row: two different estimates, as two pixels should be. Step 4 comes back to them.

Your shader will not draw the reference's random numbers: your seed, even your generator, may be another. So each check
is a range, not a value, and the range must hold for any correct shader. The same program measured that, with the
reference shader changed only in where its numbers come from: 100 other seed constants, 100 streams of PCG, the
generator Lesson 139 builds, and the reference's own numbers rounded down and up to 8 bits, since the specification
lets a GPU return either of the two nearest values (`renders/streams.sh`; every run's values are in
`renders/streams.out`):

@terminal renders/streams.out 207-211

@terminal renders/streams.out 233-243

Over the 200 streams no band's mean or spread came within 8 standard deviations of either end of its check: 7 on a
GPU that rounds down, where band 1's mean sits 0.002 lower, (0.3333 - 0.0020 - 0.32) / 0.00158 = 7.2 below its end. Rounding
every pixel down or up [[moved]] each band's mean by 0.002, and its spread by at most 0.0001. Pixel (0, 0), the line
before the last, came out from 6 to 192, never black: Step 5 says why it has a check of its own.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 11-45

@figure seed

@image 136-noseed.png The pixel left out of the seed: every pixel of a band the same.

| The change | The means | The spreads |
|---|---|---|
| the pixel left out of the seed | 0.1608, 0.2863, 0.3333, 0.3765 | 0 in every band |
| every band 4 samples | 1/3 | about 0.149 in every band |
| the sum divided by N - 1 | 0.4454, 0.3563, 0.3383, 0.3345 | N / (N - 1) wider: 0.1961 at 4 |
| the sum divided by 4 whatever N | 0.3342, then 0.9830, 1, 1 | |
| the seed without its constant | 1/3 | right; pixel (0, 0) black |

- **The pixel left out of the seed**: every pixel draws the same random numbers, so every pixel of a band is the same
  one estimate: no spread at all, and a mean that is one guess, 0.1608 for 4 samples and 0.3765 for 256. Pixels (0, 0)
  and (1, 0) are both 41.
- **N - 1**: dividing a sum of squared differences by N - 1 is the correction for estimating a variance from its own
  samples' mean; it does not belong on a mean. Divided by 3 instead of 4, every 4-sample pixel is 4/3 as bright as it
  should be, 0.444; at 16 samples 16/15 as bright, 0.356; at 64 and 256, 0.3383 and 0.3345, too little to fail.
- **Divided by 4 whatever N**: band 2's sum of 16 samples divided by 4 is 4 times too bright, clamped to 1 by the 8 bits
  of the frame.
- **The seed without its constant**: the reference's seed is the hash of three numbers joined by exclusive or: the
  pixel's x times 9781, its y times 6271, and the constant 0x9E3779B9. Without the constant, pixel (0, 0)'s seed is the
  hash of 0, which is 0, and its next number the hash of 0 again: every `cos(theta)` it draws is 0, and the pixel is
  black: `pixel (0, 0) 0`. The hash sends 0, and only 0, to 0: each of its steps can be undone (a shift and an
  exclusive or, or a multiply by an odd number), so no two inputs give the same output, and 0 already gives 0. The
  constant keeps every seed of an image this size off 0 (x times 9781 and y times 6271 stay below 2^22 here, and the
  constant is above 2^31), so no pixel's numbers ever stop.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app, with: the names; the push constants `maxBounces` 1 and `samples` 4, the first band's count; the plan
at the most a band takes, 256 samples a pixel. The finished app changed one way at a time, through `RunApps` with the
reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 9 of 9 | |
| the pixel left out of the seed | stage 5, 2 of 9 | every spread 0 |
| every band 4 samples | stage 5, 6 of 9 | bands 2 to 4 spread 0.1492, 0.1471, 0.1489 |
| the sum divided by N - 1 | stage 5, 6 of 9 | band 1's mean 0.4454, band 2's 0.3563 |
| the sum divided by 4 whatever N | stage 5, 3 of 9 | bands 2 to 4's means 0.9830, 1, 1 |
| 16 samples pushed, not 4 | stage 5, 5 of 9 | spreads 0.0741, 0.0368, 0.0189, 0.0095 |
| the seed without its constant | stage 5, 8 of 9 | pixel (0, 0) black |
| the bounce from the hit point itself, not offset | stage 5, 5 of 9 | every band's mean 0.2833 to 0.2843 |
| the uniform pdf written 1 / pi | stage 5, 1 of 9 | every mean 0.1665 to 0.1671 |
| the cosine left out of the sample | stage 5, 5 of 9 | every mean 0.4996 to 0.5011 |
| the albedo alone for f | stage 5, 2 of 9 | means 0.8379, 0.9305, 0.9728, 0.9929 |
| the random state passed by value, not `inout` | stage 5, 5 of 9 | every spread 0.2983 to 0.3020, one sample's |
| no push constants recorded | stage 4 | `VUID-vkCmdDispatch-maintenance4-08602` |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the build's barrier without the compute stage | passes, 9 of 9 | nothing |
| the camera ray left out: the floor point taken under the eye | passes, 9 of 9 | nothing |
| the bounce ray left out: the sky taken always | passes, 9 of 9 | nothing |

Pushing 16 makes every band right on average and too quiet for its checks: the spreads are those of four times the
samples. A check of the mean alone would have passed it.

The seed without its constant draws other numbers in every pixel, and only pixel (0, 0) goes wrong: one black pixel of
the 8,192 in band 1, whose mean and spread came out 0.3343 and 0.1508 (Step 4), inside 0.32 to 0.35 and 0.131 to 0.169.
No band check can see it, so one check reads that pixel alone and wants it not black, any red from 1 to 255. A correct
shader's pixel (0, 0) is one estimate of 4 samples, and it rounds to black only if its four `cos(theta)^2` add up to
less than 2/255 (4/255 on a GPU that rounds down): a chance of 1.90 in 100,000, or 7.59 on a GPU that rounds down
(`renders/streams.out`, line 243). A seed fixes the starting state at (0, 0), so a given shader's pixel (0, 0) is black in
every run or in none. If yours is one of those rare streams, the check fails a correct shader, and its hint says
so: a seed that cannot be 0 and a black pixel mean a stream whose four directions all lie near the horizon, and another
constant in the seed is the cure. Lesson 139 comes back to it, the stuck pixel of the old generator.

Three changes pass, each for a reason of its own. The build's barrier without the compute stage: the dispatch comes
in a later submission, after `ImmediateSubmit` has waited for the build, and this GPU shows nothing without the
barrier, nor does the layer. The specification still asks for it: "When vkCmdPipelineBarrier2 is submitted to a queue,
it defines memory dependencies between commands that were submitted to the same queue before it, and those submitted
to the same queue after it" ("[[Pipeline Barriers]]"), and the dispatch's reads are among those after it. The camera ray
and the bounce ray: the floor is flat and right below the eye, and nothing is above it, so the floor point and the
sky can be worked out without tracing, and the picture is the same. Stage 3's one check looks for a ray query, which
either ray's query satisfies. Neither ray is this lesson's subject; Steps 7 and 8 say which rules are checked only by
reading them.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson136/main.cpp` (new) | Lesson 135's app, with other push constants | 7 |
| `apps/lesson136/shader.comp` (new) | the estimate: a floor point, uniform directions, the average; then four bands | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, and two `uint`s of push constants in this order. The names are yours; the
sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

Run `RunApps.bat 136` (Linux: `./RunApps.sh 136`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {quick}

@job
`main.cpp`, new: your Lesson 135 app, renamed, with one pushed number changed: `samples` is now 4, the first band's
count. Everything else is Lesson 135's: the floor in a top level, the 256 by 128 frame and the set the shader reads,
one invocation a pixel, and the frame written to the file `--out` names, with exit code 0; anything that fails is
logged, and the program ends with another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it
only has to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Lesson 135's app already does everything this one needs; only what the shader does with each pixel changes. The one
number the app tells the shader, `samples`, is now the first band's count: the shader takes four times as many in each
band to its right (Step 9). The plan, which says how many rays a frame may trace, is made for the most any band takes,
256 samples a pixel, which is Lesson 135's own count: so it stays as it was.

@rules
== From Lesson 135
Lesson 135's app, renamed: the log category `Lesson136`, the program `lesson136`, the title "Monte Carlo estimation" | no check reads the names; they are what the log and `--help` say.
the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8).
the device, the allocator and the structures as your Lesson 135 app makes them: the acceleration structure, ray query and deferred host operations extensions, the acceleration structure and ray query features, device addresses for the device and the allocator, and the structure functions found by `vkGetDeviceProcAddr` | the shader traces with ray queries from a compute shader, as Lesson 135's does (Lesson 126 first); the loader does not export the structure functions (Lesson 115). Nothing of this changes here.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0, so a pool left at its default passes here: checked only by reading it.
the floor: two triangles, the corners (-50, 0, -50), (50, 0, -50), (50, 0, 50) and (-50, 0, 50); one bottom level; one [[instance]], the identity, custom index 0, in the top level | the camera rays look straight down at x from -2 to 2 and z from -1 to 1 (Step 8), so every one hits it; nothing is above it, so every bounce ray escapes to the sky.
each build's barrier: from the build's writes to the next build and to the compute shader stage's reads | the shader's ray queries read the top level. The barrier's second scope reaches the dispatch in its later submission: "When vkCmdPipelineBarrier2 is submitted to a queue, it defines memory dependencies between commands that were submitted to the same queue before it, and those submitted to the same queue after it" (the specification, "[[Pipeline Barriers]]"). Measured: without the compute stage, all nine checks passed and the layer said nothing (`renders/variants.out`, lines 707 to 716): checked only by reading it.
the frame: 256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the set: binding 0 the frame, binding 1 the top level, both for the compute stage | the checks read four bands of 64 columns of a 256 by 128 picture; `rgba8` in the contract (Step 6) is this format.
the pipeline: `shader.comp` from the app's folder, the set's [[layout]], and 8 bytes of push constants for the compute stage | the contract's block is two `uint`s, 8 bytes. `RunApps` runs the app from the course's folder, so the shader is found beside `main.cpp`, in the parent of the folder the program is in (Lesson 56, Step 8). Measured: with no push constants recorded, stage 4 stopped on `VUID-vkCmdDispatch-maintenance4-08602` (`renders/variants.out`, lines 697 to 706).
== What changes
the push constants: `maxBounces` 1 and `samples` 4, recorded before the dispatch | 4 is the first band's count; the shader multiplies it by 4, 16 and 64 for the others (Step 9). Pushed 16, every band was right on average and too quiet for its checks: 5 of 9, the spreads 0.0741, 0.0368, 0.0189 and 0.0095 (Step 5). The shader never reads `maxBounces`; 1 says what happens, one bounce.
the plan: `PlanPathTracer({256, 128}, 256, 1, local)`, `local` the shader's group size as reflected; its `groups` dispatched, its `maxRaysPerFrame` to the log | Lesson 135's, unchanged: 256 samples is the most a band takes. `maxRaysPerFrame`, 16,777,216, counts every pixel at 256 samples of 2 rays each, a camera ray and a bounce, as Lesson 134's plan counts them; this shader traces fewer, counted from its loops: one camera ray a pixel and 4, 16, 64 or 256 bounce rays, 8,192 pixels a band, 2,818,048 rays, about a sixth of it. The groups, 32 by 16 of 8 by 8, cover the frame exactly.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
All of it is your Lesson 135 app: copy it, then change the names and the pushed `samples`. The names are in
`FRG_LOG_CATEGORY_FILE`, `FRG::Core::Arguments` and `InstanceBuilder::SetApplicationName`. The trap: the pushed `samples` is
the first band's count, while the plan counts for the most a band takes; the two numbers differ now.

@pseudo
from your Lesson 135 app, renamed:
    the log category: FRG_LOG_CATEGORY_FILE(Lesson136)
    Arguments("lesson136", "Monte Carlo estimation")
    InstanceBuilder: SetApplicationName("lesson136")
the push constants, recorded before the dispatch:
    pushed = {1, 4}                  (maxBounces, the first band's samples)
    vkCmdPushConstants(the compute stage, offset 0, 8 bytes, pushed)
the plan, unchanged: PlanPathTracer({256, 128}, 256, 1, local)
    log "rays at most: " and its maxRaysPerFrame; dispatch its groups

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes `shader.comp`.

## Step 8 · The shader: one estimate a pixel {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame. Each
invocation finds the floor point under its pixel with a camera ray, averages `samples` samples of the light that point
sends up, each `f x L_i x cos(theta) / pdf` for a direction drawn uniformly over the hemisphere from the pixel's own
random numbers, and writes the average into the frame as a grey. For now every pixel takes the pushed count, 4; Step 9
gives each band its own. Its declarations are Step 6's contract.

@idea
Each sample is Lesson 135's uniform estimate, which for this floor is exactly `cos(theta)^2` (Step 1): the lesson is
what averaging several of them does. Two things make an average behave as Step 2 says. The samples must be
independent, so each pixel needs a stream of random numbers of its own: here a seed made of the pixel's position,
hashed again for every number. And the sum must be divided by the number of samples in it (Step 4). The trap is a seed
of 0, which this hash keeps at 0 for ever (Step 4). The figure is where a pixel's numbers come from, and the two ways
to lose them.

@figure seed

@rules
== The contract
`#version 460`, and the extension `GL_EXT_ray_query`, required | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 717 to 728).
the three declarations of Step 6 | Step 7's set has the frame at binding 0 and the top level at binding 1, and its pipeline 8 bytes of push constants: these must say the same.
the group: 8 by 8 | the app reads the group's size from the shader and plans its groups from it (Lesson 134's plan, whose groups are Lesson 55's `DispatchFor`): 32 by 16 of 8 by 8, exactly 256 by 128. 8 by 8 is Lesson 135's choice; no check reads it.
== The floor point
an invocation outside the frame returns before writing | here there is none, since the groups cover the frame exactly: checked only by reading it.
the camera ray: from the eye ((x + 0.5) / width x 4 - 2, 2, (y + 0.5) / height x 2 - 1), the width and height the image's own, straight down (0, -1, 0), opaque, cull mask 0xFF, tMin 0, tMax 100; a ray that hits nothing writes magenta (1, 0, 1) and returns | Lesson 135's camera: x from -2 to 2 and z from -1 to 1, all on the floor, so no pixel is magenta. The floor is flat and right below, so the point could be worked out without the ray: measured, with the camera ray left out and the point taken right under the eye, all nine checks passed (`renders/variants.out`, lines 729 to 738): checked only by reading it.
the bounce's origin: the eye plus the ray's direction times its hit distance, [[moved]] off the floor by your `OffsetRayOrigin` port with the normal (0, 1, 0) (Lesson 130, Step 9) | the bounce rays start at tMin 0. From the hit point itself, the floor met some of its own bounce rays: every band's mean came out 0.2833 to 0.2843 against 1/3, 5 of 9 (`renders/variants.out`, lines 376 to 433).
== The random numbers
the hash: one-to-one on 32 bits. The one the checks were measured with is lowbias32 (C. Wellons), which Lesson 126's reference app uses: xor the value with itself shifted right 16, multiply by 0x7feb352d, xor with itself shifted right 15, multiply by 0x846ca68b, xor with itself shifted right 16 | a hash that sends two inputs to one output can give two pixels one stream. Each of those five steps can be undone (Step 4), so the whole is one-to-one. Another good 32-bit hash will do: the checks allow for the stream (Step 3); a mix of your own invention may correlate its streams, which nothing here has measured.
a number: the state replaced by its hash, then its top 24 bits over 2^24; the state passed `inout`, so that each number [[moves]] it on | a float holds 24 bits exactly, so each of these numbers is exact and the largest is 1 - 2^-24: in [0, 1), never 1. Passed by value, the state never [[moved]], so every number of a pixel was the same and so was every sample: each band spread like one sample, 0.2983 to 0.3020, 5 of 9 (lines 749 to 809).
the seed: a hash of the pixel's x and y, different for every pixel and never 0 for any | Step 4: with the pixel left out, every spread was 0, 2 of 9. Without the constant, pixel (0, 0)'s state was 0 and the hash kept it there: that pixel black, and the check "Pixel (0, 0) is not black" failed, 8 of 9 (Step 5). So the seed must mix in both of the pixel's coordinates, so that no two pixels share it, and something that keeps it off 0 at every pixel, (0, 0) among them: Step 4 gives the reference's seed as an example.
== The estimate
a direction: cos(theta) a number, the angle around the normal 2 pi times the next; the direction (cos(phi) sin(theta), cos(theta), sin(phi) sin(theta)), sin(theta) the square root of 1 - cos(theta)^2 kept from going below 0; its pdf 1 / (2 pi) | cos(theta) uniform in [0, 1) makes the directions uniform over the hemisphere around +y, the floor's normal (Lesson 135); the pdf is one over the hemisphere's solid angle, 2 pi. Written 1 / pi, every band's mean came out 0.1665 to 0.1671, half of 1/3: 1 of 9 (`renders/variants.out`, lines 434 to 542).
each sample's light: a ray query from the bounce's origin along the direction, opaque, cull mask 0xFF, tMin 0, tMax 100; if it hits nothing, the sky's radiance, the direction's y kept from going below 0; if it hits, 0 | Lesson 135's sky. Nothing is above the floor, so every bounce escapes, and the sky's bound never acts here: with the bounce ray left out, the sky taken always, all nine checks passed (`renders/variants.out`, lines 739 to 748): checked only by reading it. Stage 3's one check, "The shader traces with a ray query", looks for `OpRayQueryInitializeKHR`, which the camera ray's query compiles to as well, so it cannot tell either.
the sample: f x L_i x cos(theta) / pdf, with f the albedo 0.5 over pi and cos(theta) the direction's y | Step 1: this is cos(theta)^2, mean 1/3. With the albedo alone for f, the means came out 0.8379 to 0.9929, 2 of 9 (lines 601 to 696); without the cosine, every mean 0.4996 to 0.5011, 5 of 9 (lines 543 to 600).
the count: the pushed `samples` for every pixel, for now | Step 9 gives each band its own; until then every band takes the first band's 4.
the estimate: the sum over the count, written with `imageStore` at the pixel as (estimate, estimate, estimate, 1) | the checks read (r + g + b) / 3 of each pixel. Divided by N - 1, band 1 came out 4/3 too bright (Step 4).

@checks Stage 3 checks this file's methods; then the app runs and the picture is checked. With 4 samples in every band, the spread checks of bands 2 to 4 fail: they want half, a quarter and an eighth of band 1's spread (What you see now).

@hint
A ray query, as in Lesson 126, Step 8: a `rayQueryEXT` variable, `rayQueryInitializeEXT`, a loop of
`rayQueryProceedEXT` with an empty body, then `rayQueryGetIntersectionTypeEXT(q, true)` compared with
`gl_RayQueryCommittedIntersectionNoneEXT`, and `rayQueryGetIntersectionTEXT(q, true)` for the distance. The pixel is
`gl_GlobalInvocationID.xy` as an `ivec2`; `imageSize(frame)` is the frame's size. The trap: a random state passed by
value never [[moves]], and every sample of a pixel then takes the same direction.

@pseudo
#version 460, extension GL_EXT_ray_query : require
the group: local size x 8, y 8
the three declarations of Step 6
kPi = 3.14159265358979, kAlbedo = 0.5

Hash(x): x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15
         x *= 0x846ca68b; x ^= x >> 16; return x       (lowbias32)
Random(inout state): state = Hash(state)
                     return float(state >> 8) * (1.0 / 16777216.0)
OffsetRayOrigin(p, n): your port, Lesson 130
Sky(w) = max(w.y, 0)
UniformDirection(inout state):
    c = Random(state); s = sqrt(max(0, 1 - c * c))
    phi = 2 * kPi * Random(state)
    return (cos(phi) * s, c, sin(phi) * s)

main:
    px = ivec2(global invocation id .xy); size = imageSize(frame)
    if px.x >= size.x or px.y >= size.y: return
    samples = pc.samples                                 (until Step 9)
    eye = ((px.x + 0.5) / size.x * 4 - 2, 2,
           (px.y + 0.5) / size.y * 2 - 1)
    query q: scene, Opaque, 0xFF, eye, 0.0, (0, -1, 0), 100.0
    while Proceed(q): nothing
    nothing committed: imageStore(frame, px, (1, 0, 1, 1)); return
    hit = OffsetRayOrigin(eye + (0, -1, 0) * q's distance, (0, 1, 0))
    state = Hash(uint(px.x) * 9781 ^ uint(px.y) * 6271 ^ 0x9E3779B9)
    sum = 0
    for s in 0 .. samples - 1:
        w = UniformDirection(state)
        query b: scene, Opaque, 0xFF, hit, 0.0, w, 100.0
        while Proceed(b): nothing
        incoming = Sky(w) if b committed nothing, else 0
        sum += (kAlbedo / kPi) * incoming * w.y / (1 / (2 * kPi))
    e = sum / samples
    imageStore(frame, px, (e, e, e, 1))

@mine

@seen Stages 1 to 4 pass, and the picture is checked: 6 of 9. Bands 2 to 4 spread by 0.1492, 0.1471 and 0.1489, as much as band 1, since every band takes 4 samples; their checks want half, a quarter and an eighth of it. Step 9 gives them 16, 64 and 256.

## Step 9 · Four bands {quick}

@job
`shader.comp` again: the number of samples now depends on the band. The frame is four bands of 64 columns, and each
takes four times the samples of the band to its left: 4, 16, 64 and 256, from the pushed 4. This replaces Step 8's
stand-in, the pushed count for every pixel; nothing else changes.

@idea
Four times the samples halves the spread (Step 2), so four bands, each four times the one before, should each be half
as noisy as the one before it and all the same grey on average. The band is the pixel's column over a quarter of the
width; four to the power of the band is a shift left by twice the band, since 4 is 2 squared. The sum is already
divided by this pixel's count, so the division follows on its own.

@figure sqrtn

@rules
the band: the pixel's x over a quarter of the frame's width, in integers: 0 to 3 | the checks' bands are the columns 0 to 63, 64 to 127, 128 to 191 and 192 to 255.
the count: the pushed `samples` times 4 to the power of the band | 4, 16, 64 and 256. Every band at 4, Step 8's stand-in, left bands 2 to 4 spread 0.1492, 0.1471 and 0.1489, where their checks want half, a quarter and an eighth of 0.149: 6 of 9 (Step 5).
the sum divided by this pixel's count, not the pushed one | the division follows the count: divided by the pushed 4 whatever the band, band 2 came out 0.9830 and bands 3 and 4 white, 3 of 9 (Step 5).

@checks Bands 2 to 4's spread checks, the three that failed at Step 8, start passing: all nine pass.

@hint
`<<` shifts a `uint` left; `2u * band` keeps the shift count unsigned.

@pseudo
in main, in place of Step 8's samples = pc.samples:
    band = uint(px.x) / uint(size.x / 4)                       (0 to 3)
    samples = pc.samples << (2 * band)                (4, 16, 64, 256)

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 136           # Linux: ./RunApps.sh 136
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 9 of 9 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's ninth check, the move of the shader out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Path tracers are judged by the noise they reach in a given time, and 1 / √N is the law every one of them fights: a
render that is twice as clean costs four times the rays, unless each sample strays less. Many renderers stop sampling a
pixel once its estimated spread is small enough, and keep sampling the pixels that are still noisy.
@end

# Where this shows up next

- [Lesson 137](lesson:137) is importance sampling in practice.
