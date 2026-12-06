lesson: 141
title: Multiple importance sampling
emoji: ⚖️
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 140, about ten minutes. A colleague's next event estimate is right under the lamp, but two
corners the lamp lights alike come out 5.8% too bright and 5.4% too dark. Before you open a hint, say where on the lamp
its points can land.

@fixit 140a

# Before you start

@outcome
Two ways to draw a direction, each good where the other is bad: from the BRDF's lobe, as in Lesson 137, and from the
light, as in Lesson 140. A glossy floor under two lights, in two rows: a small sun over a broad lobe, where light
sampling wins, and a large light over a sharp lobe, where BRDF sampling wins. **Multiple importance sampling** (MIS)
draws one direction each way and weighs both with the **balance heuristic**, and comes out right and quiet in both
rows. Measured first, on the course's GPU: the six cells, and six mistakes. Then you write the app and its shader:
Lesson 135's app at a new size, and a shader that draws all six cells, first two strategies, then MIS.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two rows, two sharp parts {background}

The floor is glossy: Lesson 137's normalised Phong lobe around the normal, reflectance 0.5, exponent `n`. The light is a
distant disc, a cone of angular radius `thetaMax` around the zenith with radiance `L_e`: a ray from the floor that
escapes inside the cone brings back `L_e`. The camera looks straight down, so every pixel's exact value is the same,
`0.5 x L_e x (1 - cos(thetaMax)^(n + 2))`, and a cell's spread is all noise.

@figure rows

- **Top**: a 5-degree sun, `L_e` 40, over a broad lobe, `n` 4: exact 0.4523. The light is the sharp part. A direction
  from the lobe lands in the sun 1.9% of the time, and then brings back about 24: `f x L_e x cos(theta) / pdf` is
  `0.5 x 6 / 5 x 40 x cos(theta)` for the lobe's directions.
- **Bottom**: a 60-degree light, `L_e` 1, over a sharp lobe, `n` 256: exact 0.5. The BRDF is the sharp part. A direction
  from the light is uniform over a cone of 60 degrees, and brings back `64.5 x cos(theta)^257`: above 1 only within 10.3
  degrees of the normal, for 3.2% of the light's directions, and up to 64.5 there.

Each strategy is right on average in both rows: Lesson 135 measured two pdfs that both were, and any pdf is that is
above 0 wherever the light can arrive. But each is quiet only where its own pdf follows the sharp part.

## Step 2 · Both at once: the balance heuristic {background}

Draw one direction from the lobe and one from the light, and divide each sample's `g = f x L_i x cos(theta)` not by the
pdf it came from but by the sum of both pdfs, each taken at that sample's own direction:

```
estimate = g(w1) / (p_lobe(w1) + p_light(w1))  +  g(w2) / (p_lobe(w2) + p_light(w2))
```

@figure mis

Why it is still right: the lobe's sample averages `the integral of g x p_lobe / (p_lobe + p_light)`, the light's
`the integral of g x p_light / (p_lobe + p_light)`, and the two shares add up to 1 at every direction, so the two
together average the integral of `g`. That needs only that one pdf or the other is above 0 wherever `g` is.

Why it is quiet: where one pdf is far larger than the other, that strategy gets nearly all the weight, and a sample the
other strategy drew there counts for little. In the top row the light's pdf inside the sun is 41.8, the lobe's at most
0.80: the light's share is 0.98, and a lobe direction that hits the sun brings back 0.440 to 0.448, not 24 (worked out:
`renders/make.out` line 88). In the bottom row
the lobe's pdf at the top of the lobe is 40.9, the light's 0.318:

@figure weights

## Step 3 · Measured: the six cells {background}

The reference app's `shader.comp`, 384 by 256, 16 pairs a pixel, 32 rays, then 64 pairs; each cell's mean and spread taken as
`RunApps`' checks take them, its pixels at white and at black, and its root mean square off the exact value
(`renders/measure141.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-24

@image 141-given.png The reference app's shader, 16 pairs a pixel. Columns: BRDF sampling, light sampling, MIS. Top: the small sun; bottom: the large light.

@figure cells

Where a single strategy suits the row it came out within 8-bit colour's rounding of the exact value, 0.4513 and 0.5001,
with almost no spread. Where it does not, its mean is no guide: the top BRDF cell came out 0.3736 because its pixels clip at 1. Of
its 16,384 pixels 8,888 were black, no direction of 32 hitting the sun, which happens 54.3% of the time; 2,019 were white,
two hits or more, 12.2% worked out and 12.3% measured. That is why the checks on those cells are on the spread.

MIS came out 0.4516 and 0.5001, spreads 0.0151 and 0.0234. With 64 pairs, four times the rays, its spreads halved,
0.0080 and 0.0118, as Lesson 136's square root says; the top BRDF cell still spread by 0.27, with 576 pixels white. The
validation layer reported nothing in any run.

These numbers come from one stream of random numbers, and yours will be another: your shader draws its numbers in its
own order. So the reference app was also run with 32 other streams, its generator seeded with frames 1 to 32 in place
of 0, each through the app as `RunApps` runs it and read as its checks read the picture (`renders/streams.py`,
`renders/streams.out`). Every checked mean and spread stayed within 0.0043 of the values above, every check passed in
all 32, and every window's nearer edge was 37 or more standard deviations of that scatter away: a correct shader's own
stream cannot move a check across its edge. A GPU may also store a value that falls between two of the 255 levels as
either of them: the specification says implementations "should round to nearest", not that they must. So the same 32
streams were run with every pixel rounded down to a level, and again rounded up: every check passed in all of them,
the nearest edge 30 standard deviations away. Another GPU's own precision in `pow` and `cos` was not run here.

## Step 4 · Measured: six mistakes {background}

@terminal renders/make.out 25-84

| The change | MIS, top | MIS, bottom |
|---|---|---|
| both samples added, each over its own pdf | 0.5962, 4,321 white | 0.6630 |
| the lobe's sample over its own pdf alone | 0.5901, 4,321 white | 0.5189 |
| the light's sample over its own pdf alone | 0.4601 | 0.6486 |
| the other pdf taken at the other sample's direction | 0.4556 | spread 0.0550 |
| the light's pdf over the hemisphere, 1 / (2 pi) | 1, all white | 0.5107 |
| the lobe's pdf normalised with n, not n + 1 | 0.4546 | 0.5020 |

- **Each over its own pdf**: each sample alone averages the exact value, so the two added average twice it, 0.905 on top
  and 1 below, clipped at 1 pixel by pixel. On top, a pixel whose 16 lobe directions miss the sun is 0.45; one hit makes
  it white: 4,321 pixels, 26%.
- **One sample over its own pdf alone**: it counts in full, and the other still counts its share, so the pair averages
  the exact value plus the other's share: on top, the lobe's sample alone adds 0.444, the light's share, and the light's
  alone adds 0.008, the lobe's: 0.4601 against 0.4523 + 0.008. The shares are worked out by integrating them over the
  cone (`renders/measure141.cpp`; shown below the list).
- **The other pdf at the other direction**: the shares no longer add up to 1 at any one direction: wrong on top, 0.4556,
  and more than twice as noisy below, 0.0550 against 0.0234.
- **The light's pdf over the hemisphere**: 263 times too small, `1 / (1 - cos 5 degrees)`: the top row white in both
  columns that use it.
- **The lobe's pdf with n**: 257 / 256 too large in the bottom row, 0.5020 where 0.5 belongs, less than one step of 8-bit
  colour. In the top row, where n is 4, every BRDF sample is 5 / 4 too large: that cell's spread grew from 0.4137 to
  0.4752, and its check, whose window ends at 0.45, sees it (Step 5). At Lesson 137's exponent, 64, it is 65 / 64,
  1.6%, a single step of 8-bit colour: there its check sees it on a GPU that rounds a stored colour to the nearest step
  or up, and not on one that rounds down (Lesson 137, Step 4). Here the spread sees it at every rounding (Step 3).

The shares, worked out, with the bottom row's: there the lobe's sample alone adds the light's 0.0187, 0.5 + 0.0187 =
0.5187, measured 0.5189.

@terminal renders/make.out 85-87

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app, at 384 by 256: the same floor, one instance. The light is not geometry: the shader decides from a ray
that escaped whether it is inside the cone. What the shader shares with the app is Lesson 135's: the frame at set 0,
binding 0, the scene at set 0, binding 1, and two `uint`s of push constants. That is the contract, given here and in the
README; the names are yours:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

The shader reads `samples` as pairs of directions, two rays each, and never reads `maxBounces`: it bounces once, from
the floor. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| MIS: both samples added, each over its own pdf | stage 5, 4 of 8 | MIS's means 0.5962 and 0.6630 |
| MIS: the lobe's sample over its own pdf alone | stage 5, 5 of 8 | MIS's means 0.5901 and 0.5189 |
| MIS: the light's sample over its own pdf alone | stage 5, 5 of 8 | MIS's means 0.4601 and 0.6486 |
| MIS: the other pdf at the other direction | stage 5, 7 of 8 | the bottom MIS spread 0.0550 |
| MIS left out: one sample of each, averaged, each over its own pdf | stage 5, 4 of 8 | MIS's means 0.4254 and 0.4188, spreads 0.3309 and 0.2679 |
| MIS's pair halved, as the single strategies' are | stage 5, 4 of 8 | MIS's means 0.2269 and 0.2501 |
| the power heuristic in place of the balance heuristic | stage 5, 6 of 8 | MIS's spreads 0.0015 and 0.0124, below their windows |
| the light's pdf over the hemisphere | stage 5, 4 of 8 | the light and MIS columns white on top |
| the lobe's pdf normalised with n | stage 5, 7 of 8 | the top BRDF spread 0.4752 |
| the floor's rays from the hit point itself, not offset | passes, 8 of 8 | not one pixel changes here (`renders/offset.out`) |
| 32 pairs pushed, not 16 | stage 5, 7 of 8 | the bottom MIS spread 0.0165 |
| Lesson 135's size left, 256 by 128 | stage 5 | the image is 256x128 |
| the pipeline without the set's [[layout]] | stage 4 | exit code 139 after `VUID-VkComputePipelineCreateInfo-layout-07988` |

Two rows are not mistakes in the mathematics: the power heuristic, and 32 pairs pushed. Both are right on average, and
quieter than the assignment: Veach's power heuristic gives the larger pdf still more of the weight, and 32 pairs are
twice the samples. So MIS spreads fall below windows that were set for the balance heuristic at 16 pairs, both of the
power heuristic's and the bottom one of 32 pairs: the assignment is the balance heuristic at 16 pairs, and the checks
hold you to it. One row passes, and is still a mistake:
the floor's rays started at the hit point itself, without the offset, changed not one pixel here
(`renders/offset.out`), where in Lesson 135 the same mistake lost 15% of the light (Lesson 135, Step 4): another
direction, or another GPU, can show it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson141/main.cpp` (new) | Lesson 135's app, at 384 by 256 | 7 |
| `apps/lesson141/shader.comp` (new) | the six cells: the floor, the light and the two single strategies; then MIS | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 141`
(Linux: `./RunApps.sh 141`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {quick}

@job
`main.cpp`, new, from your Lesson 135 app: the same device, floor, set, pipeline and dispatch, with a 384 by 256 frame, a
plan for 32 one-bounce paths a pixel, and 16 pushed as the samples. Its result is the frame in `--out` and exit code 0;
anything that fails is logged and ends the program with another code. Until there is a shader, `RunApps` stops before it
runs the app, so for now it only has to build. `main.cpp` includes the engine headers whose names it uses
(`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no
`Pch.hpp`.

@idea
Nothing in the scene changes: the floor is Lesson 135's, and the light is no geometry at all, only a test the shader
makes on a ray that escaped (Step 5). What changes is how much is drawn and how it is counted. The frame holds six cells
of 128 by 128, three strategies across and two settings down, so it is 384 by 256. Each pixel traces 32 rays from the
floor, as 16 pairs of directions, so the shader is told 16, and the plan is for 32 paths of one bounce. The figure is the
six cells as the reference app drew them.

@figure cells

@rules
== From Lesson 135
Lesson 135's app, renamed: the log category `Lesson141`, the program `lesson141`, the title "Multiple importance sampling" | the same app under this lesson's name. `RunApps` reads only the picture, so the names are for you and the log.
the option `out`, where the frame is written; exit code 0 once it is, another on any failure; the instance with the validation layer on | `RunApps` runs `app --out <file>`. Stage 4 fails on a non-zero exit code, on no image at `--out`, on any line of the log with "SYNC-HAZARD" and on any line with "Validation Error"; a "Validation Warning" or "Validation Performance Warning" passes. The layer's lines reach the log only when the instance enables it (Lesson 56, Step 8).
the device with ray queries, the acceleration-structure functions, the floor (100 across at y = 0, one [[instance]], the identity, custom index 0) and its top level, the frame (`VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source) and its read-back, the set (the frame at binding 0, the top level at binding 1), the pipeline with the set's [[layout]] and 8 bytes of push constants, the push constants recorded before the dispatch, the command pool for the graphics queue's family, the commands and the end: all as Lesson 135's | the shader reads the same two bindings and the same two push constants (Step 5's contract). Without the push constants recorded, Lesson 135's app stopped stage 4 on `VUID-vkCmdDispatch-maintenance4-08602` (Lesson 135, Step 5). Without the set's [[layout]] in the pipeline: measured, the layer reported `VUID-VkComputePipelineCreateInfo-layout-07988` and the app crashed, stage 4 stopping on "Your app exited with code 139" (Step 5). The pool's family is checked only by reading it: this GPU has one queue family (Lesson 126, Step 7).
== This lesson's numbers
the frame 384 by 256 | three columns and two rows of 128 (the figure). With Lesson 135's 256 by 128 left, stage 5 stopped on "the image is 256x128" (Step 5).
the push constants 1 and 16: `maxBounces`, then `samples` | `samples` counts pairs of directions, two rays each: 16 pairs is 32 rays a pixel. With 32 pushed, the bottom MIS cell's spread fell to 0.0165, below its check's 0.017 (Step 5), and in each of 32 other streams, 0.0163 to 0.0168 (`renders/streams.out`). `maxBounces` is never read; 1 says what the shader does, as in Lesson 135.
the plan `PlanPathTracer({384, 256}, 32, 1, local)`, `local` the shader's group size as reflected; its rays at most logged; its groups checked with `ValidateDispatch` and dispatched | 32 one-bounce paths a pixel: the plan's most, 6,291,456 rays, 64 a pixel, covers the 33 a pixel the shader traces, the camera's ray and 32 from the floor. Its groups, 48 by 32 of 8 by 8, cover 384 by 256 exactly.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet.

@hint
Your Lesson 135 app has every part this needs: only the names, the frame's size, the plan's numbers and the pushed
samples change. `PlanPathTracer` is Lesson 134's (Lesson 134, Step 10): it takes the paths a pixel and the bounces a
path, and gives the groups and the rays at most.

@pseudo
from your Lesson 135 app: rename to Lesson141 / "lesson141",
    Arguments("lesson141", "Multiple importance sampling")
W = 384, H = 256
plan = PlanPathTracer({W, H}, 32, 1, local)
log "rays at most: " and plan.maxRaysPerFrame
the push constants: {1, 16}       (maxBounces, samples: pairs)
everything else as Lesson 135's

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · The floor, the light, and one strategy each {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 384 by 256 frame. Each invocation
finds its cell (Step 7's figure), sends a ray straight down to the floor, and from the point it hits estimates the light
the floor sends back up, with `samples` pairs of directions. The first column draws both directions of a pair from the
BRDF's lobe, the second both from the light, each sample divided by the pdf it came from; the pixel is the average. The
third column, MIS, draws one direction of each and traces both, but adds nothing yet: it stays black until Step 9. Its
declarations are Step 5's contract.

@idea
Every sample asks three questions: which direction, how likely was it, and what does it bring back. A direction and its
pdf are a pair, and each strategy is one such pair (Step 1). The lobe's is Lesson 137's (Lesson 137, Step 2). The
light's is uniform over the cone: that means `cos(theta)` uniform between `cos(thetaMax)` and 1, because a band of the
sphere has an area in proportion to its height, so its pdf is one over the cone's solid angle, `2 pi (1 - cos(thetaMax))`,
inside the cone and 0 outside. What a direction brings back is `g = f x L_i x cos(theta)`, and `L_i` comes from tracing
it: `L_e` if the ray escapes inside the cone, 0 otherwise. Every column traces two rays a pair, 32 a pixel, so the
contest between the columns is fair. The figure is the two settings.

@figure rows

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; Step 5's declarations; the file `shader.comp` beside `main.cpp` | as Lesson 135's shader: the app loads `shader.comp`, counts its groups from the size it declares, binds the frame at 0 and the scene at 1, and pushes the two `uint`s. Stage 3's check "The shader traces with a ray query" looks for `OpRayQueryInitializeKHR`; the camera ray's query satisfies it too, so it does not show that the floor's rays are traced.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns | 384 and 256 are multiples of 8, so none is outside here: checked only by reading it.
== The cell
the column: the pixel's x over 128, whole: 0 BRDF sampling, 1 light sampling, 2 MIS; the row: the top for y under 128 | the checks read each 128 by 128 cell as one strategy under one setting (Step 7's figure).
the top row's setting: the lobe's exponent n 4, the light's angular radius 5 degrees, its radiance `L_e` 40; the bottom's: n 256, 60 degrees, `L_e` 1 | Step 1: exact values 0.4523 and 0.5, and the checks' windows are around them.
the BRDF: `f = 0.5 x (n + 2) / (2 pi) x cos(theta)^n`, `cos(theta)` the direction's y; pi as 3.14159265358979 | Lesson 137's normalised Phong lobe around the normal, +y, reflectance 0.5 (Step 1).
== The floor point
the camera's ray: from (a, 2, b), a and b the pixel's place in its cell, `(x mod 128 + 0.5) / 128 x 2 - 1` and the same for y; straight down, (0, -1, 0); tmin 0, tmax 100; opaque, cull mask 0xFF; with no hit, the pixel magenta, (1, 0, 1), and return | every pixel sees the floor, 100 across, and every floor point is the same, so where in the cell it lands does not change the value. Magenta would show a missed floor.
the point the floor's rays start from: the hit point, the eye plus the direction times the committed distance, [[moved]] off the floor by your Lesson 130 port of `OffsetRayOrigin` along the normal (0, 1, 0) | the next ray must not find the [[surface]] it leaves (Lesson 135, Step 4: there, from the hit point itself, both halves lost 15% of their light). Here, without it, not one pixel changed and all eight checks passed (`renders/offset.out`, Step 5): whether a ray from the hit point meets its own [[surface]] depends on its direction and on the GPU, so this one is checked only by reading it.
== The random numbers
one stream a pixel: Lesson 139's PCG in GLSL, `PixelRng` of the pixel, the image's width and frame 0, then `NextFloat` for each number, in [0, 1) | `NextFloat` never returns 1, so `1 - u` is never 0. Any good stream gives the same checks: over 32 other streams of this generator, every check passed (Step 3).
== The two strategies
the lobe's direction: `cos(theta) = (1 - u)^(1 / (n + 1))`, the angle around the normal 2 pi times the next number; its pdf `(n + 1) / (2 pi) x cos(theta)^n` | Lesson 137, Step 2. `1 - u`, not `u`: `u` can be 0, and then `cos(theta)` is 0, the pdf 0, and the sample 0 / 0; `1 - u` never is. Stage 3's check "The shader uses pow" looks for GLSL's `pow`, which the BRDF's `cos^n` calls too, so it does not show where the directions come from. The picture's check "BRDF sampling gets the sharp lobe exactly" does: with the directions drawn cosine-weighted and the lobe's pdf kept, that cell came out white, 1.0, in every one of 32 streams (`renders/streams.out`). With n for n + 1 in the pdf, the top BRDF cell's spread came out 0.4752, past its window's 0.45: 7 of 8 (Step 5).
the light's direction: `cos(theta) = cos(thetaMax) + (1 - cos(thetaMax)) x u`, the angle 2 pi times the next number; its pdf `1 / (2 pi (1 - cos(thetaMax)))` where `cos(theta)` is at least `cos(thetaMax)`, and 0 elsewhere | uniform over the cone's solid angle (the idea). Over the hemisphere, `1 / (2 pi)`, the light column went white on top, 4 of 8 (Step 5). Light sampling never draws outside the cone, and `g` is 0 there; only the lobe draws there, in the MIS column.
a direction from `cos(theta)` and the angle: (cos(angle) x s, `cos(theta)`, sin(angle) x s), with s = sqrt(max(0, 1 - `cos(theta)`^2)) | around the floor's normal, +y. The max keeps a rounding just past 1 from a square root of a negative number.
what a direction brings back: a ray from the [[moved]] point along it, tmin 0, tmax 100, opaque, cull mask 0xFF; `L_e` if it commits no hit and its `cos(theta)` is at least `cos(thetaMax)`, 0 otherwise | the light is not geometry (Step 5): a ray that escapes inside the cone sees it. The floor is the only thing to hit, and a ray from above it going up never does.
a sample: `g = f x L_i x cos(theta)`, divided by the pdf of the strategy that drew it | Step 1: each strategy alone is right on average with its own pdf.
in the first two columns, both directions of a pair from the column's strategy, and the pair `0.5 x (g1 / p(w1) + g2 / p(w2))` | a pair is two samples of one strategy, averaged.
in the MIS column, the first direction from the lobe and the second from the light, both traced; nothing added yet | every column traces 32 rays a pixel; Step 9 adds them.
the pixel: the sum over the `samples` pairs, divided by `samples`, the same in red, green and blue, alpha 1 | the checks read brightness, (r + g + b) / 3; a value over 1 clips at white (Step 3).

@checks Both of stage 3's checks pass, the app runs, and stage 5 finds the four single-strategy cells right. The MIS
column is black, so its four checks fail until Step 9.

@hint
The ray query is Lesson 126's: `rayQueryInitializeEXT`, `rayQueryProceedEXT` in a loop, `rayQueryGetIntersectionTypeEXT`
with `true` for the committed hit, against `gl_RayQueryCommittedIntersectionNoneEXT`, and `rayQueryGetIntersectionTEXT`.
`OffsetRayOrigin` is your Lesson 130 port; the generator's four functions are Lesson 139's, in GLSL as
`lessons/renders/139/shaders/random.comp` writes them. A `struct` of n, `cos(thetaMax)` and `L_e` keeps a row's setting
together. The trap: each sample divides by the pdf of the strategy that drew it; in light sampling that is the light's,
though `f` is the lobe's.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the three declarations of Step 5
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
OffsetRayOrigin(p, n): your Lesson 130 port
Around(c, angle) = (cos(angle) * s, c, sin(angle) * s),
    s = sqrt(max(0, 1 - c * c))
Setting: n, cosMax, emission
Brdf(k, mu) = 0.5 * (k.n + 2) / (2 pi) * pow(mu, k.n)
PdfBrdf(k, mu) = (k.n + 1) / (2 pi) * pow(mu, k.n)
PdfLight(k, mu) = 1 / (2 pi (1 - k.cosMax)) if mu >= k.cosMax, else 0
Incoming(k, p, w):
    query from p along w, Opaque, 0xFF, tmin 0, tmax 100; proceed
    a committed hit: return 0
    return k.emission if w.y >= k.cosMax, else 0

main:
    px; outside the image: return
    column = px.x / 128
    k = (4, cos 5 degrees, 40) if px.y < 128, else (256, cos 60 deg, 1)
    eye = ((px.x % 128 + 0.5) / 128 * 2 - 1, 2,
           (px.y % 128 + 0.5) / 128 * 2 - 1)
    query from eye along (0, -1, 0), Opaque, 0xFF, tmin 0, tmax 100
    no hit: store (1, 0, 1, 1); return
    p = OffsetRayOrigin(eye + (0, -1, 0) * distance, (0, 1, 0))
    state = PixelRng(px.x, px.y, width, 0); sum = 0
    for each of pc.samples pairs:
        lobe:  Around(pow(1 - u, 1 / (k.n + 1)), 2 pi u')
        light: Around(k.cosMax + (1 - k.cosMax) u, 2 pi u')
        w1 = a lobe direction unless column is 1, else a light one
        w2 = a lobe direction if column is 0, else a light one
        g1 = Brdf(k, w1.y) * Incoming(k, p, w1) * w1.y; g2 likewise
        column 0: sum += 0.5 * (g1 / PdfBrdf(w1) + g2 / PdfBrdf(w2))
        column 1: sum += 0.5 * (g1 / PdfLight(w1) + g2 / PdfLight(w2))
        column 2: nothing yet (Step 9)
    store sum / pc.samples in red, green and blue; alpha 1

@mine

@seen Four of eight: the BRDF and light columns are right in both rows. The MIS column is black, means and spreads 0, so
its four checks fail; Step 9 fills it.

## Step 9 · MIS: the balance heuristic {think}

@job
`shader.comp` again: the MIS column's pairs now count. Each pair is one direction from the lobe and one from the light,
as Step 8 draws them; each sample's `g` is divided by the sum of both strategies' pdfs, each taken at that sample's own
direction, and the two are added. This is the step that teaches the technique, and the MIS column's four checks are the
ones that fail without it: with nothing added they read a black column (Step 8), and with the two samples simply
averaged, each over its own pdf, its means came out 0.4254 and 0.4188 and its spreads 0.3309 and 0.2679 (Step 5).

@idea
Step 2 is the whole idea. A direction either strategy could have drawn is counted by both, and each sample takes only
its share: its own pdf over the sum of both. The shares add up to 1 at every direction, so the estimate stays right; and
where one pdf is far larger, the strategy that suits that direction gets nearly all of the weight, so a rare sample from
the other cannot blow up. Dividing `g` by the sum of the pdfs is that share times `g` over the sample's own pdf, in one
step. The figure is the estimate.

@figure mis

@rules
the MIS column's pair: the first direction from the lobe, the second from the light | one sample of each strategy a pair, as Step 2's estimate is.
each sample's `g` divided by `p_lobe(w) + p_light(w)`, both pdfs taken at that sample's own direction | Step 2: the two shares then add up to 1 at every direction. Measured (Step 5): both samples over their own pdf, MIS's means 0.5962 and 0.6630; the lobe's alone, 0.5901 and 0.5189; the light's alone, 0.4601 and 0.6486; each pdf at the other sample's direction, the bottom spread 0.0550.
the two added, not averaged | the pair is one estimate, each sample carrying its share; a single strategy's pair is two whole estimates, so it is averaged. Halved: MIS's means came out 0.2269 and 0.2501, 4 of 8 (Step 5).
the balance heuristic, not the power heuristic | Veach's power heuristic squares the pdfs; it is right on average too, and quieter here: its spreads came out 0.0015 and 0.0124, below windows set for the balance heuristic, 6 of 8. Over 32 streams, 0.0015 and 0.0123 on average, in every stream below (Step 5; `renders/streams.out`).

@checks The MIS column's four checks start passing: all eight now.

@hint
Step 8's `PdfBrdf` and `PdfLight` take a direction's `cos(theta)`, its y: call each twice, once at each direction. The
trap: each denominator is at its own sample's direction, `w1`'s two pdfs under `g1` and `w2`'s under `g2`.

@pseudo
column 2, in place of Step 8's nothing:
    sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y))
         + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y))

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 141           # Linux: ./RunApps.sh 141
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 8 of 8 (11 November, this step's simulation). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the move of the shader out of the folder, the module [[layout]]'s include lines and the checks' changes (a narrower window, two new titles), so it has not been repeated on Windows.

@box At work
Production path tracers combine BRDF sampling and light sampling at every bounce with MIS, nearly always with the
balance heuristic or Veach's power heuristic, which squares the pdfs and favours the larger one more. The scheme is Eric
Veach and Leonidas Guibas's, from 1995. A renderer that did only one of the two would be noisy wherever lights are
large and [[surfaces]] glossy, or lights small and [[surfaces]] rough.
@end

# Where this shows up next

- [Lesson 142](lesson:142) is Russian roulette.
