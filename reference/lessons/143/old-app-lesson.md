lesson: 143
title: Refraction, total internal reflection and caustics
emoji: 💎
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 142, about ten minutes. A colleague's Russian roulette takes its survival chance from the
throughput, and the furnace with whiter walls comes out darker. Before you open a hint, say what a path that goes on
must be divided by.

@fixit 142a

# Before you start

@outcome
Glass in the path tracer: at every [[surface]] a path **[[reflects]]** or **refracts**, chosen at random with the **Fresnel**
probability, and bends by **Snell's law**; inside the glass, past the critical angle, it always [[reflects]]: **total
internal [[reflection]]**. A glass cube, twice: in a uniform sky, where correct glass is invisible and every pixel is exactly
0.6, and in a sky split at the horizon, where the cube flips the horizon into a bright chevron. Every pixel's exact value
worked out on the CPU, and the GPU's image measured against it, with four mistakes. Then you write the app and its
shader: Lesson 135's app without the acceleration structures, and a shader that follows paths through the cube, first
by Snell's law alone, then with Fresnel's choice.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Glass at one surface {background}

A ray that meets glass splits in two: part of the light [[reflects]], as from a mirror, and the rest enters the glass and
bends. How much [[reflects]] is the **Fresnel reflectance** `F`; the direction of the rest is **Snell's law**:

@figure surface

- **eta**: the index on the incoming side over the index on the far side: 1 / 1.5 going into the glass, 1.5 coming out.
- **Snell's law**: `sin(t) = eta x sin(i)`. In the shader, `cos(t) = sqrt(1 - eta^2 (1 - cos(i)^2))`, and the new
  direction `eta x d + (eta x cos(i) - cos(t)) x n`, with `n` the normal on the incoming side.
- **Fresnel, exactly**: `r_s = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, `r_p = (cos(i) - eta cos(t)) / (cos(i) +
  eta cos(t))`, and `F = (r_s^2 + r_p^2) / 2`, the average of the two polarisations.
- **Total internal [[reflection]]**: coming out of the glass, `eta` is 1.5, and past `asin(1 / 1.5)` = 41.8 degrees
  `eta^2 (1 - cos(i)^2)` is above 1: no refracted ray exists, and all the light [[reflects]]. `F` is 1.

@figure curve

## Step 2 · One path, one branch {background}

A path cannot follow both branches without doubling at every [[surface]]. It chooses one: reflect if a random number is
below `F`, refract otherwise, and its **weight stays 1**. Chosen `F` of the time, the [[reflection]] counts `F` on average;
chosen `1 - F` of the time, the refraction counts `1 - F`: exactly the split the glass makes.

@figure choice

Glass absorbs nothing, so every path ends in the sky sooner or later, whichever branches it took: in a sky of 0.6
everywhere, every path brings back 0.6, and the cube cannot be seen. That makes a uniform sky a **furnace** for glass,
as Lesson 142's box was for walls: any light lost or gained at a [[surface]] shows up as a shape. A sky split at the
horizon shows where the light goes instead: the cube bends directions, so it shows parts of the sky that are not behind
it.

The shader intersects the cube itself, a slab test against `[-0.5, 0.5]^3`, with no acceleration structure. That lets
the CPU follow exactly the same rays: from every pixel, both branches at every [[surface]], each weighted by its share, to
the pixel's exact expected value, and the spread one path's value has about it.

## Step 3 · Measured: the two halves {background}

The reference app's `shader.comp`, 256 by 128, 256 paths a pixel; each half's mean and spread taken as `RunApps`' checks take them;
every pixel against the CPU's exact value in **noise levels**, `|GPU - exact| / (one path's spread / 16 + 0.5 / 255)`:
the distance divided by the noise a 256-path average has (16 is the square root of 256) plus half a step of 8-bit
colour; the chevron's rectangle and one pixel (`renders/measure143.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out`):

@terminal renders/make.out 1-10

@image 143-given.png The reference app's shader, 256 paths a pixel. Left: the uniform sky of 0.6; right: 0.8 above the horizon, 0.1 below.

The CPU's exact values in the uniform half were 0.6 to nine digits in every pixel (it dropped the branches lighter than
1e-12, 2.9e-09 of a pixel in all over the 32,768 pixels of both halves), and the GPU drew 153 of 255 in every pixel of
it: the cube is invisible. In the
split half every one of 16,384 pixels was within four noise levels of its exact value, the worst at 3.2; the chevron's
rectangle came out 0.7561 against 0.7563. The validation layer reported nothing.

The split half's numbers come from one stream of random numbers, and yours will be another: your shader draws its
numbers in its own order. So the reference app was also run with 32 other streams, its generator seeded with frames 1
to 32 in place of 0, each through the app as `RunApps` runs it and read as its checks read the picture
(`renders/streams.py`, `renders/streams.out`). The uniform half came out 153 in every pixel of all 32; the chevron's
rectangle ranged from 0.7551 to 0.7578; every check passed in all 32, the chevron's window 9 standard deviations of that
scatter from its nearer edge. A GPU may also store a value that falls between two of the 255 levels as either of them:
the specification says implementations "should round to nearest", not that they must. The same 32 streams were run
with every pixel rounded down to a level, and again rounded up: every check passed in all of them. Rounded up, the
uniform half is 154 everywhere, since the shader's sum of 256 values of 0.6, over 256, comes to a hair over 0.6, 153.00004
of 255: its window, 0.598 to 0.605, allows that 0.6039. The chevron's window, 0.750 to 0.762, is narrow on purpose:
Schlick's approximation of F, which Lesson 130 used, brings the chevron to about 0.765, and failed it in all 32 streams
here (Step 5). With 16 paths a pixel the chevron scatters four times as widely: over 200 streams it failed in 3, 197
passing. 256 is the number that keeps the check safe.

Where the chevron comes from, followed on the CPU along the likeliest branch:

@figure paths

The camera sees two faces of the cube: the **front**, z = 0.5, and the side x = 0.5. The ray through pixel (193, 92),
in the middle of the chevron, enters the front going down, meets the bottom from inside at 76.6 degrees, far past
41.8, [[reflects]] totally, and leaves through the **back**, z = -0.5, going up, into the bright sky: below the horizon
the cube shows what is above it. Pixel (43, 61) does the same off the side x = -0.5, at 60.8 degrees, and leaves going
down. Not every ray of the chevron's rectangle enters by the front: the one through (208, 95) enters by the side
x = 0.5.

## Step 4 · Measured: four mistakes {background}

@terminal renders/make.out 11-40

@image 143-ended.png Paths ended at total internal [[reflection]]. Left: the uniform sky, where the glass should be invisible; right: the split sky.

| The change | The uniform half | (43, 61) | The chevron |
|---|---|---|---|
| paths ended at total internal [[reflection]] | 0.5156; 3,811 pixels not 153 | 2 | 0.0061 |
| the index ratio upside down | 0.6, every pixel 153 | 153 | 0.1021 |
| the weight multiplied by F as well as chosen with F | 0.5667; the darkest 90 | 128 | 0.6217 |
| Fresnel [[reflection]] ignored | 0.6, every pixel 153 | 153 | 0.8000 |

- **Ended at total internal [[reflection]]**: the light that goes round the inside of the cube never comes out: black
  where it carries the pixel, 2 at (43, 61), and the chevron gone.
- **The weight multiplied by F as well**: each branch counts `F^2` or `(1 - F)^2`, which add up to less than 1, so light
  is lost at every [[surface]] that both [[reflects]] and refracts: at a [[surface]] met at 45 degrees, as in Step 1's figure,
  `1 - (0.950^2 + 0.050^2)`, 9.5% of it. A [[surface]] that [[reflects]] totally, `F` 1, loses nothing. The darkest pixel came out 90, 63 levels under 153.
- **The index ratio upside down**: going in with 1.5 and out with 1 / 1.5 turns which side [[reflects]] totally round; every
  path still ends in the sky, so the uniform half cannot see it, and the chevron came out 0.1021.
- **Fresnel ignored**: every path refracts unless it must reflect; no energy is lost, so the uniform half cannot see it
  either. In the chevron every path now takes the way to the bright sky, 0.8, where about 5% at the front and 5% at the
  back should have [[reflected]] elsewhere: 0.7563.

The uniform sky sees every energy mistake and no direction mistake; the split sky sees both. At 16 paths a pixel the
image is noisier but every check still passes: the left half is exact at any count, and the chevron's rectangle averages
256 pixels, 0.7594. Eleven pixels were past four noise levels, the worst 11.2: where a branch is rare, one path that
takes it [[moves]] a 16-path average further than the bell curve the noise levels assume.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app with the acceleration structures taken out: no ray-query extensions on the device, no bottom or top
level, the set with the frame alone. After the frame is read back, the app counts the uniform half's pixels that are not
153 and logs it: 0 is the furnace passing. What the shader shares with the app is the frame at set 0, binding 0, and
Lesson 135's two `uint`s of push constants; there is no scene to bind. That is the contract, given here and in the
README; the names are yours:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

The shader reads `samples`, the paths a pixel, and never reads `maxBounces`: a path's own limit is 64 [[surfaces]]. The
finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`,
`renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 4 of 4 | |
| paths ended at total internal [[reflection]] | stage 5, 0 of 4 | (43, 61) rgb(2, 2, 2); the chevron 0.0061 |
| the index ratio upside down | stage 5, 3 of 4 | the chevron 0.1021 |
| the weight multiplied by F as well | stage 5, 0 of 4 | the left half 0.5667 |
| Fresnel [[reflection]] ignored | stage 5, 3 of 4 | the chevron 0.8000 |
| Schlick's approximation in place of the exact Fresnel | stage 5, 3 of 4 | the chevron 0.7653 |
| the outward normal used inside the glass, not turned round | stage 5, 0 of 4 | (43, 61) rgb(11, 11, 11); the left half 0.4661 |
| the next rays from the hit point itself, not 0.0001 off it | passes, 4 of 4 | the furnace count 0 |
| the store rounded up, as a GPU that rounds up | passes, 4 of 4 | the uniform half 154 everywhere; its log 16384 of 16384 |
| 16 paths pushed, not 256 | passes, 4 of 4, here | the chevron 0.7594; in 3 streams of 200 it failed (Step 3) |
| the push constants never recorded | stage 4 | VUID-vkCmdDispatch-maintenance4-08602 |
| the furnace count taken over the whole frame | passes, 4 of 4 | its log says 16384 of 16384 pixels not 153 |
| Lesson 135's ray-query device kept | passes, 4 of 4 | |

`RunApps` checks the picture, not the log: a wrong furnace count passes every stage, and only reading `run.log` finds
it. A device that asks for ray queries also passes here, because the course's GPU has them; that it would refuse to start
on a GPU without them was not run here.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson143/main.cpp` (new) | Lesson 135's app, without the acceleration structures | 7 |
| `apps/lesson143/shader.comp` (new) | the camera, the cube and Snell's law; then Fresnel's choice | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 143`
(Linux: `./RunApps.sh 143`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app, without the acceleration structures {think}

@job
`main.cpp`, new, from your Lesson 135 app: the same frame, set, pipeline, plan and dispatch, but nothing of ray tracing:
no ray-query device, no acceleration structures, and the set with the frame alone. After the frame is read back, it
counts the uniform half's pixels that are not 153 and logs the count. Its result is the frame in `--out` and exit code
0; anything that fails is logged and ends the program with another code. Until there is a shader, `RunApps` stops before
it runs the app, so for now it only has to build. `main.cpp` includes the engine headers whose names it uses
(`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no
`Pch.hpp`.

@idea
The shader intersects its cube itself (Step 2), so the app has no scene to build: everything Lesson 135's app did for
the floor goes, and what is left is a plain compute app with push constants. The one thing it adds is a check of its
own. In the uniform sky every path of correct glass brings back exactly 0.6, so every pixel of the left half must be
153 of 255: a count of the pixels that are not is the furnace test in one number, and it should be 0. `RunApps` does not
read it (Step 5); you do. The figure is two of the paths the shader will follow.

@figure paths

@rules
== From Lesson 135, without the acceleration structures
Lesson 135's app, renamed: the log category `Lesson143`, the program `lesson143`, the title "Refraction, total internal [[reflection]] and caustics" | the same app under this lesson's name. `RunApps` reads only the picture, so the names are for you and the log.
the option `out`, where the frame is written; exit code 0 once it is, another on any failure; the instance with the validation layer on | `RunApps` runs `app --out <file>`. Stage 4 fails on a non-zero exit code, on no image at `--out`, on any line of the log with "SYNC-HAZARD" and on any line with "Validation Error"; a "Validation Warning" or "Validation Performance Warning" passes. The layer's lines reach the log only when the instance enables it (Lesson 56, Step 8).
the device: `SetPresentRequired(false)` and `SetComputeRequired(true)`, and nothing else; the allocator with nothing set | the shader uses no ray queries. A device that asks for them would refuse to start on a GPU without them; kept, it still passes here, where the GPU has them (Step 5): that it would refuse was not run here. `SetBufferDeviceAddress` and `SetDeviceAddresses` were there for the acceleration structures' buffers; with those gone, nothing reads an address.
taken out: the acceleration-structure functions, the buffers, the floor, the [[instance]], the top level, their destruction at the end, binding 1 of the set's [[layout]], and the acceleration structure in the descriptor allocator | the shader declares only the frame and the push constants (Step 5's contract).
the frame (256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source) and its read-back, the set with the frame at binding 0, the pipeline with the set's [[layout]] and 8 bytes of push constants, the push constants recorded before the dispatch, the command pool for the graphics queue's family, the commands: all as Lesson 135's | the checks read a 256 by 128 picture, two halves of 128. Never recorded, the push constants stopped stage 4 with `VUID-vkCmdDispatch-maintenance4-08602` (Step 5). The pool's family is checked only by reading it: this GPU has one queue family (Lesson 126, Step 7).
== This lesson's numbers
the plan `PlanPathTracer({256, 128}, 256, 63, local)`, its rays at most logged | a path meets at most 64 [[surfaces]], so 63 bounces: the plan's most is 536,870,912 rays, each here a test against the cube, 64 for each of 256 paths a pixel, logged as `rays at most: 536870912`.
the push constants 1 and 256: `maxBounces`, then `samples` | the shader reads only `samples`. 16 passed here (Step 5), but its chevron scatters four times as much, and over 200 streams it failed the chevron's check in 3 (Step 3): 256 keeps the split half's noise far inside.
== The furnace count
after the frame is invalidated: the left half's pixels, x below 128, whose red byte is not 153, counted and logged as "the uniform half: ", the count, " of ", 16384, " pixels not 153" | the furnace in the app's own log: 0 is correct glass, on a GPU that stores a value as the nearest of the 255 levels, as this one does. A GPU that rounds up stores the shader's 153.00004 as 154, and logs 16384 of 16384 with correct glass (`renders/variants.out`, the rounded-up run): the count assumes rounding to nearest. Ended at total internal [[reflection]], 3,811 pixels were not 153; weighted twice, 3,922 (Step 4). Counted over the whole frame, it still passes every stage and logs 16384 of 16384 (Step 5): no check reads this line.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet.

@hint
Your Lesson 135 app is the start: delete, do not add. The read-back's mapping is four bytes a pixel, red first, rows of
256 pixels: pixel (x, y)'s red byte is at (y times 256 plus x) times 4. The trap: the count is over the left half only;
the split half is meant to differ.

@pseudo
from your Lesson 135 app: rename to Lesson143 / "lesson143",
    Arguments("lesson143",
              "Refraction, total internal reflection and caustics")
device = DeviceBuilder().SetPresentRequired(false)
             .SetComputeRequired(true).Build(instance)
allocator = AllocatorBuilder().Build(device)
take out: the acceleration structures, their functions, buffers and
    destruction; binding 1; the allocator's acceleration structure
plan = PlanPathTracer({256, 128}, 256, 63, local); pushed {1, 256}
after Invalidate:
    off = the pixels with x < 128 whose red byte is not 153
    log "the uniform half: " + off + " of " + 16384 + " pixels not 153"
WritePng to --out

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · The camera, the cube, and Snell's law {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame, two [[views]] of
the same cube side by side. Each invocation sends `samples` paths from the camera through its pixel's centre; a path
that meets the cube bends into it by Snell's law, and out of it again, and [[reflects]] where no refracted ray exists,
total internal [[reflection]], until it leaves the glass for the sky, which is 0.6 everywhere on the left and split at
the horizon on the right. Fresnel's partial [[reflection]] is not there yet: Step 9 adds it. Its declarations are Step
5's contract.

@idea
A path here is a loop over [[surfaces]], as Lesson 142's was over walls, but it needs no acceleration structure: the
cube is six planes, and the slab test (Step 2) finds where a ray enters and leaves it. At each [[surface]] the thinking
is in one order: which way is the normal on the ray's side, which way is eta, does a refracted ray exist, and then which
way to go. Snell's law answers the third: past the critical angle, inside the glass, there is no refracted ray, and the
path must [[reflect]] (Step 1). The new ray starts a little off the [[surface]], on the side it is going to, so that the
next test does not find the [[surface]] it leaves. The figure is one [[surface]].

@figure surface

@rules
== The shader
`#version 460`, no extension; the group 8 by 8; Step 5's declarations; the file `shader.comp` beside `main.cpp` | the app loads `shader.comp`, counts its groups from the size it declares, binds the frame at 0 and pushes the two `uint`s. No ray query: the cube is intersected here. Stage 3's check "Snell's law and Fresnel take square roots" looks for GLSL's `sqrt`.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns | 256 and 128 are multiples of 8, so none is outside here: checked only by reading it.
== The camera
the half: the split sky for x at least half the image's width, the uniform sky otherwise | the checks read the left 128 columns as the uniform half and the right as the split one.
the eye (1.8, 0.45, 2.2); forward, from the eye to the origin, normalised; right, forward crossed with (0, 1, 0), normalised; up, right crossed with forward | the camera looks at the cube's centre; right and up are the picture's own axes.
the direction: forward plus u times right plus v times up, normalised, with u = ((x mod 128 + 0.5) / 128 x 2 - 1) x 0.45 and v = (1 - (y + 0.5) / 128 x 2) x 0.45 | each half is the same 128 by 128 [[view]]; every path of a pixel goes through its centre, so that the CPU's exact value (Step 3) is the value of that one ray. The checks read (43, 61) and the chevron's rectangle, x 177 to 208, y 88 to 95, where this camera sees them.
== The cube and the skies
the slab test against the cube from -0.5 to 0.5 on every axis: on each axis the distances to its two planes, the nearer and the farther; the entry the largest of the three nearer ones, the exit the smallest of the three farther ones | Step 2: the cube is the three slabs' overlap.
from outside the glass: no hit if the entry is past the exit or the exit is under 0.000001; otherwise the entry, and the outward normal of the face whose axis gave it, pointing against the ray on that axis. From inside: the exit, and the outward normal of its face, pointing along the ray on that axis | inside the glass a ray always leaves the cube, so only its exit is wanted.
the sky in a direction: the left half 0.6 everywhere; the split half 0.8 where the direction's y is above 0, 0.1 elsewhere | the uniform sky is the furnace: correct glass is invisible in it (Step 2).
== A path
it starts at the eye along the pixel's direction, outside the glass; at most 64 [[surfaces]]; a path that finds no [[surface]] brings back the sky in its direction and ends; a path still in the glass after 64 [[surfaces]] brings back 0 | a guard: the CPU's uniform half, 0.6 to nine digits, shows that such paths weigh too little to see (Step 3).
at a [[surface]]: the hit point, the ray's origin plus its direction times the distance; the normal on the incoming side, the outward normal turned round when the ray is inside; cos(i), minus the dot product of the direction and that normal | the formulas of Step 1 want the normal on the ray's side, and a positive cos(i). Measured with the outward normal inside the glass: (43, 61) came out rgb(11, 11, 11), the uniform half 0.4661, the chevron 0.0061, 0 of 4 (`renders/variants.out`).
eta: 1 / 1.5 going in, 1.5 coming out | the index on the incoming side over the far side's (Step 1). Upside down, the chevron came out 0.1021 (Step 4).
Snell's law: `sin^2(t) = eta^2 (1 - cos^2(i))`; at 1 or more there is no refracted ray, and the [[surface]] [[reflects]] all of it, F 1; otherwise `cos(t) = sqrt(1 - sin^2(t))` | total internal [[reflection]], past 41.8 degrees inside the glass (Step 1). Ended there instead of [[reflected]], (43, 61) came out 2 (Step 4).
to [[reflect]]: the direction plus 2 cos(i) times the normal; the next ray from the hit point plus 0.0001 times the normal; still on the same side | the mirror direction. The next ray starts just off the [[surface]], on the side it is going to: here it is a guard: from the hit point itself all four checks passed and the furnace count was 0 (`renders/variants.out`), so it is checked only by reading it.
to refract: `eta x d + (eta cos(i) - cos(t)) x n`, normalised; the next ray from the hit point less 0.0001 times the normal; now on the other side | Snell's direction (Step 1), and the start just past the [[surface]], in the glass going in, out of it coming out.
for now: [[reflect]] only where Snell's law leaves no refracted ray, refract everywhere else | a stand-in, until Step 9's choice: no light is lost or gained, so the uniform half is already invisible.
the pixel: the paths' values added and divided by `samples`, the same in red, green and blue, alpha 1 | the checks read brightness, (r + g + b) / 3, and the pixel at (43, 61) as rgb.

@checks Stage 3's check passes, the app runs, and stage 5 finds the uniform half invisible already, (43, 61) included:
Snell's law alone loses no light. The chevron's check fails until Step 9.

@hint
`min`, `max`, `dot`, `normalize`, `cross`, `sign` and `sqrt` are GLSL's, and work on a `vec3` at once: the slab test is
two divisions of vectors and four `min` or `max`. A function can return its distance and give its normal through an
`out` parameter. The trap: from inside the cube, the face you leave by is the one whose farther plane came first, and
its outward normal points the way the ray goes.

@pseudo
#version 460; local size 8 x 8; the two declarations of Step 5
BoxHit(o, d, inside, out n):
    t0 = (-0.5 - o) / d; t1 = (0.5 - o) / d
    near = min(t0, t1); far = max(t0, t1)
    entry = the largest of near; exit = the smallest of far
    inside: n = sign(d) on the axis that gave exit; return exit
    entry > exit or exit < 1e-6: return -1
    n = -sign(d) on the axis that gave entry; return entry
Snell(cosi, eta, out cost):        (Step 9 makes it Fresnel)
    sint2 = eta * eta * (1 - cosi * cosi)
    sint2 >= 1: cost = 0; return 1             (total reflection)
    cost = sqrt(1 - sint2); return 0           (for now)
Sky(d, split) = (0.8 if d.y > 0 else 0.1) if split, else 0.6

main:
    px; outside the image: return; split = px.x >= width / 2
    eye = (1.8, 0.45, 2.2); fwd = normalize(-eye)
    right = normalize(cross(fwd, (0, 1, 0))); up = cross(right, fwd)
    u = ((px.x % 128 + 0.5) / 128 * 2 - 1) * 0.45
    v = (1 - (px.y + 0.5) / 128 * 2) * 0.45
    dir = normalize(fwd + u * right + v * up)
    for each of pc.samples paths:
        o = eye; d = dir; inside = false; value = 0
        for k = 0 while k < 64:
            t = BoxHit(o, d, inside, n)
            t < 0: value = Sky(d, split); stop
            p = o + d * t; facing = -n if inside, else n
            cosi = -dot(d, facing); eta = 1.5 if inside, else 1 / 1.5
            F = Snell(cosi, eta, cost)
            F is 1: d = d + 2 cosi facing; o = p + facing * 1e-4
            else:   d = normalize(eta d + (eta cosi - cost) facing)
                    o = p - facing * 1e-4; inside = not inside
        sum += value
    store sum / pc.samples in red, green and blue; alpha 1

@mine

@seen Three of four: the uniform half is 153 everywhere. The chevron came out 0.8000, the bright sky alone: with no
partial [[reflection]], every path that can refract does, and takes the way up. Step 9 has about 5% of them
[[reflect]] at the front and 5% at the back instead (Step 4).

## Step 9 · Fresnel, and the choice {think}

@job
`shader.comp` again: at a [[surface]] where a refracted ray exists, part of the light [[reflects]] too, the Fresnel
reflectance F, and a path now chooses at random, [[reflect]] with chance F, refract otherwise, with its weight left at 1.
That needs a stream of random numbers, one a pixel. This is the step that teaches the technique, and the chevron's
check is the one that fails without it: with Step 8's refraction alone it came out 0.8000 (Step 5).

@idea
Step 2 is the whole idea: a path cannot follow both branches, so it follows one, and choosing the [[reflection]] F of
the time already counts it F on average. Weighting it by F as well would count it twice, and lose light at every
[[surface]] (Step 4). F itself is the exact Fresnel formula of Step 1, the average of the two polarisations, and it
needs the `cos(t)` Snell's law just gave. Where Snell's law gave no refracted ray, F is 1, and the choice [[reflects]]
for certain: total internal [[reflection]] is the same choice, with no chance left in it. The figure is the choice.

@figure choice

@rules
F where a refracted ray exists: `r_s = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, `r_p = (cos(i) - eta cos(t)) / (cos(i) + eta cos(t))`, and `F = (r_s^2 + r_p^2) / 2` | Step 1's exact Fresnel, unpolarised light. Ignored, F 0 there, the chevron came out 0.8000, 3 of 4 (Step 5). Schlick's approximation in its place: the chevron came out 0.7653, 3 of 4 (Step 5). Over 32 streams Schlick's chevron ranged from 0.7639 to 0.7670, and failed in all 32 here (`renders/streams.out`).
one stream a pixel: Lesson 139's PCG in GLSL, `PixelRng` of the pixel, the image's width and frame 0, then `NextFloat`, in [0, 1) | any good stream gives the same checks: over 32 other streams of this generator, every check passed (Step 3). `NextFloat` never returns 1, so where F is 1 the path always [[reflects]], and where F is 0 never.
the choice: a new number under F [[reflects]], as Step 8 does; anything else refracts | Step 2: the choice is the weighting.
the path's weight stays 1: nothing multiplied by F or 1 - F | weighted as well as chosen, the uniform half came out 0.5667 and (43, 61) 128: 0 of 4 (Step 5).

@checks The chevron's check starts passing: all four now. Read the furnace count in `run.log` too (Step 10).

@hint
Step 8's function already has `cos(t)` when it returns: give it the two ratios and their average before it returns, in
place of the 0. The generator's four functions are Lesson 139's, in GLSL as `lessons/renders/139/shaders/random.comp`
writes them. The trap: the comparison is under F for the [[reflection]]; the other way round [[reflects]] the light
that should pass.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
Fresnel(cosi, eta, out cost):       (Step 8's Snell, its 0 replaced)
    ... as Step 8, then:
    rs = (eta cosi - cost) / (eta cosi + cost)
    rp = (cosi - eta cost) / (cosi + eta cost)
    return 0.5 * (rs * rs + rp * rp)

in main: state = PixelRng(px.x, px.y, width, 0)
at a surface, in place of Step 8's "F is 1":
    NextFloat(state) < F: reflect, as Step 8; else refract, as Step 8

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 143           # Linux: ./RunApps.sh 143
```

**Done when** all five stages pass, and `apps/lesson143/build/run.log` shows `the uniform half: 0 of 16384 pixels not
153`. `RunApps` does not read that line (Step 5): you do. On a GPU that rounds the store up, correct glass logs 16384
of 16384 instead, every pixel 154 (Step 7). The reference app's run here, with, after `RunApps`' own
output, the app's two lines from its `run.log`, their time and source columns left out (`renders/variants.out`):

@terminal renders/variants.out 1-12

`RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 4 of 4 (11 November, this step's simulation). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the move of the shader out of the folder, the module [[layout]]'s include lines and the two changed windows, so it has not been repeated on Windows.

@box At work
Production renderers treat glass exactly so, a Fresnel choice between a mirror and a refraction at every [[surface]], with
the cube a triangle mesh in the acceleration structure instead of a slab test. The bright chevron is a **caustic** seen
directly; a caustic thrown onto a floor, the bright patch under a glass on a table, is much harder for a path tracer,
because a path from the floor reaches the light through the glass only by chance: that is what bidirectional methods
and photon mapping are for.
@end

# Where this shows up next

- [Lesson 144](lesson:144) is low-discrepancy sequences.
