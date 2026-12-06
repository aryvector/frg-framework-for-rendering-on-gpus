lesson: 137
title: Importance sampling in practice
emoji: 🎯
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 136, about ten minutes. A colleague's 4-sample pixels come out a third too bright and the 64-sample
ones nearly right. Before you open a hint, say what 4 / 3 of 1/3 is.

@fixit 136a

# Before you start

@outcome
A glossy floor, whose light comes almost all from a narrow **lobe** around the mirror direction, under Lesson 135's
sky. The same estimate in both halves, `f x L_i x cos(theta) / pdf`, 256 samples a pixel: on the left with
cosine-weighted directions, Lesson 134's choice; on the right with directions drawn from the lobe itself, **importance
sampling**. Same answer, same cost a sample, and 134 times less noise a sample on the right. Measured first, on the
course's GPU: both halves, how far each check's value [[moves]] with other random numbers, and the mistakes. Then you write
both files: the app, Lesson 135's renamed, and the shader, cosine-weighted in both halves first, then the lobe's
directions on the right.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A glossy floor {background}

Lesson 135's floor was matte: it sent the same light every way. This one is glossy: its BRDF is a normalised **Phong
lobe**, `f = rho (n + 2) / (2 pi) x cos(alpha)^n`, alpha the angle between the light's direction and the mirror
direction, with reflectance `rho` 0.25 and exponent `n` 64. Looking straight down, the mirror direction is the normal,
so alpha is theta. The `(n + 2) / (2 pi)` is what makes the lobe reflect at most `rho` of the light, however narrow:
exactly `rho` of light arriving along the normal, since `cos(theta)^(n + 1)` over the hemisphere adds up to
`2 pi / (n + 2)`, and less of light arriving at a slant, whose lobe leans over and partly lies below the floor.

Under Lesson 135's sky, `f x L_i x cos(theta)` is a constant times `cos(theta)^66`, and the exact answer, the integral of
it, is `rho (n + 2) / (n + 3)`: 0.25 x 66 / 67, 0.2463 at every pixel.

@figure lobe

Half the integrand's peak is gone 8.3 degrees off the normal, and 90% of the light comes from within 15 degrees. Cosine-weighted
directions do not know that: of 16 evenly spaced ones, 1 lands within 15 degrees.

## Step 2 · Drawing directions from the lobe {background}

Any pdf that is above 0 wherever the integrand is gives the right average, so long as each sample is divided by the pdf
its direction really came from: Lesson 135's Step 2, a direction chosen twice as often counts half as much; it measured
two such pdfs. A pdf that is 0 somewhere the integrand is not never looks there, and its average comes out short by
what it missed. What the pdf changes is the spread. Choose directions where the integrand is large, and each sample's
`f x L_i x cos(theta) / pdf` is nearly the same:

- The lobe's own shape: `pdf = (n + 1) / (2 pi) x cos(theta)^n`; the `(n + 1) / (2 pi)` makes it add up to 1 over the
  hemisphere.
- To draw from it: `cos(theta) = u^(1 / (n + 1))`, `u` uniform in [0, 1), and the angle around the normal uniform. The
  chance that `cos(theta)` is below `t` is then `t^(n + 1)`, which is what that pdf adds up to.

@figure weights

Then `f x cos(theta) / pdf` is `rho (n + 2) / (n + 1) x cos(theta)`, and a sample is that times the sky's
`cos(theta)`: only the `cos(theta)^2` the pdf left out still varies. Worked out from the formulas, one sample spreads by
0.985 with cosine-weighted directions and by 0.0074 with the lobe's: 134 times less. To match it with cosine-weighted
directions would take 134 squared, about 18,000, times the samples.

## Step 3 · Measured: the two halves, and other random numbers {background}

The reference app's `shader.comp`, the one you write in Steps 8 and 9: one bounce, 256 by 128, 256 samples a pixel;
each half's mean and spread taken as `RunApps`' checks take them (`renders/measure137.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-9

@terminal renders/make.out 35-39

@image 137-given.png,137-sixteen.png Left: 256 samples a pixel, as the reference app writes it. Right: 16 samples a pixel. In each, cosine-weighted directions on the left, the lobe's on the right.

Both halves came out right: 0.2461 and 0.2470, the second 63 of 255, the nearest step to 0.2463 x 255 = 62.8. The
cosine half spreads by 0.0618, the 0.0616 predicted; the lobe half by 0.0003, because its pixels are 63 nearly
everywhere: the 0.00046 predicted is about a tenth of one step of 8-bit colour, 0.12 of 1/255. At 16 samples a pixel the lobe half, spread
0.0021, is still quieter than the cosine half at 256.

Your shader will not draw the reference's random numbers, so each check is a range, and the range must hold for any
correct shader. The same program measured that, with the reference shader changed only in where its numbers come
from: 100 other seed constants, 100 streams of PCG, the generator Lesson 139 builds, and the reference's own numbers
rounded down and up to 8 bits, since the specification lets a GPU return either of the two nearest values
(`renders/streams.sh`; every run's values are in `renders/streams.out`):

@terminal renders/streams.out 207-211

@terminal renders/streams.out 223-228

Over the 200 streams the cosine half's mean and spread stayed 16 and 33 standard deviations inside their checks (the
mean 12 on a GPU that rounds down: 0.2441, (0.2441 - 0.238) / 0.0005). The
lobe half's mean came out 0.2470 in every run, and its spread 0.0003 or 0.0004: nearly every pixel 63 whatever the
numbers. Rounded down, the lobe half is 62 nearly everywhere, 0.2433, still inside its check, 0.240 to 0.249.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 10-34

| The change | The lobe half |
|---|---|
| lobe directions weighed with the cosine pdf | white, mean 1 |
| the lobe's pdf without its normalisation | white, mean 1 |
| the lobe's pdf normalised with n, not n + 1 | 0.2509 |
| the cosine term left out of the weight | 0.2510 |
| cosine-weighted directions in both halves | 0.2463, right; spread 0.0618 |

Divided by the cosine pdf, a lobe direction's sample is `8.25 x cos(theta)^65`, which for the lobe's directions
averages about 4, 17 times the answer: white. Without `(n + 1) / (2 pi)`, the pdf is about 10 times too small: white. Normalised with n,
every sample is 65 / 64 too large, 1.6%, and the check fails only because this half is so quiet that its check can be
tight: 0.240 to 0.249. Without the cosine term, a sample is `rho (n + 2) / (n + 1) x cos(theta)`, whose average is
0.25, 64 of 255: 0.2510. In the cosine half the same change gives `8.25 x cos(theta)^64`, whose average is 0.25
too: 0.2498 measured, inside that half's looser check. And cosine-weighted directions in both halves are right on average; only the spread shows they are not the lobe's.

Two of those mistakes are only one step of 8-bit colour, and the specification lets a GPU round a colour to either of
its two nearest steps. The same program, each pixel rounded down, then up:

@terminal renders/make.out 40-54

@terminal renders/make.out 77-91

A correct app passes on all three roundings: its lobe half is 62, 0.2433, rounded down, 63, 0.2470, to the nearest, and
0.2472 rounded up, all inside 0.240 to 0.249. The lobe pdf normalised with n and the cosine term left out fail on a GPU
that rounds to the nearest or up, and pass only on one that rounds down: there they are 63, 0.2472 and 0.2471, the very
step a right shader gives elsewhere, so no range can tell them apart on every GPU. This GPU rounds to the nearest; the
other two roundings were made in the shader, not measured on such a GPU.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app, renamed: the same floor, frame and push constants. The finished app changed one way at a time, through
`RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 4 of 4 | |
| lobe directions weighed with the cosine pdf | stage 5, 3 of 4 | the lobe half's mean 1 |
| the lobe pdf without its normalisation | stage 5, 3 of 4 | the lobe half's mean 1 |
| the lobe pdf normalised with n | stage 5, 3 of 4 | the lobe half's mean 0.2509 |
| the cosine term left out of the weight | stage 5, 3 of 4 | the lobe half's mean 0.2510 |
| cosine-weighted directions in both halves | stage 5, 3 of 4 | the lobe half's spread 0.0618 |
| 16 samples pushed, not 256 | stage 5, 3 of 4 | the cosine half's spread 0.2414 |
| the BRDF without its normalisation, (n + 2) / (2 pi) | stage 5, 1 of 4 | the means 0.0234 and 0.0235 |
| no `pow` anywhere: `exp2` and `log2` in the draw, the BRDF and the pdf | stage 3, 1 of 2 | "GLSL.Pow does not appear in the compiled shader" |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the lobe's draw from u, not 1 - u | passes, 4 of 4 | nothing |
| the pdf guard left out | passes, 4 of 4 | nothing |
| the lobe's draw by `exp2` and `log2`, not `pow` | passes, 4 of 4 | nothing: the BRDF's `pow` meets stage 3 |
| the cosine pdf written 1 / pi | passes, 4 of 4 | the cosine half's mean 0.2425, inside its check |
| the bounce from the hit point itself, not offset | passes, 4 of 4 | nothing |
| the seed without its constant | passes, 4 of 4 | pixel (0, 0) white |

Six changes pass. Two pass each on its own, and fail together on some streams. A u of exactly 0 puts a lobe direction
drawn from u, not 1 - u, on the horizon, where its pdf is 0; a frame makes 2^22 lobe draws, so with numbers of 24 bits
about one stream in four draws such a u. The reference's stream never does, so u for 1 - u passed it; with the seed's
constant 0x85EBCA6B, whose stream does, it passed too, because the pdf guard skipped that direction, whose sample would
have been 0 (`renders/variants.out`, lines 283 to 292). Without the guard as well, that stream gave one white pixel, 0 / 0,
and failed the lobe half's spread, 0.0059: 3 of 4 (lines 293 to 313). The guard alone, left out with 1 - u kept, never acts: no pdf of those
draws is 0. Both rules stay; on the reference's stream they are checked only by reading. One is about stage 3: its check finds GLSL's
`pow` anywhere, and the BRDF's `cos(alpha)^64` is one, so it cannot tell how the lobe's directions are drawn; the lobe
half's spread check is what sees that. The other three change the picture too little or in one pixel:

@terminal renders/make.out 55-76

- **The cosine pdf written 1 / pi**: the cosine half's sample becomes `8.25 x cos(theta)^66`, whose average is 0.2426,
  1.5% low: measured 0.2425, inside the half's check of 0.238 to 0.256. A range tight enough to fail it, with its lower end
  between 0.2425 and 0.2441, would fail the right shader too on a GPU that rounds down, whose mean is 0.2441 (Step 4)
  and strays by 0.0005 from one stream to another (Step 3).
- **The bounce from the hit point itself**: both halves came out the same as the reference's to four places, where
  Lesson 136's uniform directions, which reach down to the horizon, lost 15% of the light without the offset
  (Lesson 136, Step 5). The offset stays: whether a ray from a [[surface]] finds that [[surface]] falls to rounding.
- **The seed without its constant**: pixel (0, 0) is stuck, as in Lesson 136, and comes out white here, every sample
  straight up, where the right shader gives it 60. Every other pixel draws other numbers, and the half's mean and spread,
  0.2468 and 0.0619, stay inside their checks: Lesson 136's check of that pixel is the one that sees it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson137/main.cpp` (new) | Lesson 135's app, renamed | 7 |
| `apps/lesson137/shader.comp` (new) | the glossy floor, cosine-weighted in both halves; then the lobe's directions on the right | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, and two `uint`s of push constants in this order. The names are yours; the
sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

Run `RunApps.bat 137` (Linux: `./RunApps.sh 137`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {quick}

@job
`main.cpp`, new: your Lesson 135 app, renamed and otherwise unchanged. The floor in a top level, the 256 by 128 frame
and the set the shader reads, the push constants `maxBounces` 1 and `samples` 256, one invocation a pixel, and the
frame written to the file `--out` names, with exit code 0; anything that fails is logged, and the program ends with
another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it only has to build. `main.cpp`
includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the
standard headers it uses, since an app has no `Pch.hpp`.

@idea
Only what the shader does with each pixel changes: the floor is the same flat square, and only its BRDF, which lives in
the shader, is glossy now. So the app is Lesson 135's, down to the 256 samples it pushes and the plan made for them.

@rules
Lesson 135's app, renamed: the log category `Lesson137`, the program `lesson137`, the title "Importance sampling in practice" | no check reads the names; they are what the log and `--help` say.
the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8).
the device, the allocator and the structures as your Lesson 135 app makes them: the acceleration structure, ray query and deferred host operations extensions, the acceleration structure and ray query features, device addresses for the device and the allocator, and the structure functions found by `vkGetDeviceProcAddr` | the shader traces with ray queries from a compute shader, as Lesson 135's does (Lesson 126 first); the loader does not export the structure functions (Lesson 115). Nothing of this changes here.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0, so a pool left at its default passes here: checked only by reading it.
the floor: two triangles, the corners (-50, 0, -50), (50, 0, -50), (50, 0, 50) and (-50, 0, 50); one bottom level; one [[instance]], the identity, custom index 0, in the top level; each build's barrier to the next build and to the compute shader stage | the camera rays look straight down at x from -2 to 2 and z from -1 to 1 (Step 8), so every one hits it, and every bounce ray escapes to the sky.
the frame: 256 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the set: binding 0 the frame, binding 1 the top level, both for the compute stage; the pipeline: `shader.comp` from the app's folder, the set's [[layout]], 8 bytes of push constants for the compute stage | the checks read the two halves of a 256 by 128 picture; the contract (Step 6) says the rest.
the push constants `maxBounces` 1 and `samples` 256, recorded before the dispatch; the plan `PlanPathTracer({256, 128}, 256, 1, local)`, its `groups` dispatched, its `maxRaysPerFrame` to the log | 256 samples: with 16 pushed, the cosine half spread by 0.2414, too wide for its check, 3 of 4; the lobe half, quiet at any count, did not show it (Step 5).

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
All of it is your Lesson 135 app: copy it, then change the names, in `FRG_LOG_CATEGORY_FILE`, `FRG::Core::Arguments` and
`InstanceBuilder::SetApplicationName`.

@pseudo
from your Lesson 135 app, renamed:
    the log category: FRG_LOG_CATEGORY_FILE(Lesson137)
    Arguments("lesson137", "Importance sampling in practice")
    InstanceBuilder: SetApplicationName("lesson137")
everything else as it is: pushed {1, 256}; the plan
    PlanPathTracer({256, 128}, 256, 1, local)

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes `shader.comp`.

## Step 8 · The glossy floor, cosine-weighted {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame. Each
invocation finds the floor point under its pixel with a camera ray, and averages `samples` samples of the light that
point sends up, each `f x L_i x cos(theta) / pdf` with `f` the glossy floor's BRDF (Step 1), for directions drawn
cosine-weighted from the pixel's own random numbers. For now both halves draw that way; Step 9 makes the right half
draw from the lobe. Its declarations are Step 6's contract.

@idea
The estimator is Lesson 135's, and only the BRDF is new: a lobe so narrow that most cosine-weighted directions land
where it is near 0, and a few land in it and bring back up to 8.25 (Step 2's second figure). That is why this half is noisy: the
directions do not know where the light is. Writing both halves this way first shows the noise you are about to remove:
the right half's spread check fails until Step 9. The pdf a sample is divided by is the one its direction came from;
it is the cosine's here, in both halves. The figure is where the light is, and where each kind of direction goes.

@figure lobe

@rules
== The contract
`#version 460`, and the extension `GL_EXT_ray_query`, required | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 251 to 262).
the three declarations of Step 6; the group 8 by 8 | Step 7's set and push constants; the app plans its groups from the group's size it reads from the shader, 32 by 16 of 8 by 8 here.
== The floor point and the random numbers, as Lesson 136's
an invocation outside the frame returns before writing; the camera ray from the eye ((x + 0.5) / width x 4 - 2, 2, (y + 0.5) / height x 2 - 1), straight down, opaque, cull mask 0xFF, tMin 0, tMax 100, magenta (1, 0, 1) if it hits nothing | Lesson 136, Step 8: the groups cover the frame exactly, and every camera ray hits the floor.
the bounce's origin: the hit point [[moved]] off the floor by your `OffsetRayOrigin` port with the normal (0, 1, 0) | the bounce rays start at tMin 0. Here every check passed without it, both halves the same to four places (`renders/variants.out`, lines 241 to 250; `renders/make.out`, lines 72 to 76), where Lesson 136's lost 15% of the light (Lesson 136, Step 5): checked only by reading it here.
your Lesson 136 random numbers: a hash, a number from the state hashed again, its top 24 bits over 2^24, the state passed `inout`, and a seed from the pixel's x and y that is never 0 | each pixel its own stream (Lesson 136, Step 4). The checks allow for any good stream: Step 3. A seed of 0 at pixel (0, 0) would stick there, as in Lesson 136: measured, pixel (0, 0) came out white, 255 where the right shader gives 60, and all four checks passed (`renders/make.out`, lines 55 to 66; `renders/variants.out`, lines 263 to 272): this lesson's checks are of halves, and Lesson 136's check of that pixel is the one that sees it.
== The estimate
the BRDF: `rho (n + 2) / (2 pi) x cos(alpha)^n`, `rho` 0.25 and `n` 64, with cos(alpha) the direction's y | Step 1: looking straight down, the mirror direction is the normal, so alpha is theta. Without (n + 2) / (2 pi), both halves came out about a tenth as bright, 0.0234 and 0.0235: 1 of 4 (`renders/variants.out`, lines 189 to 230).
a cosine-weighted direction: cos(theta) the square root of 1 - r for a number r, the angle around the normal 2 pi times the next number; the direction (cos(phi) sin(theta), cos(theta), sin(phi) sin(theta)), sin(theta) the square root of 1 - cos(theta)^2 kept from going below 0; its pdf cos(theta) / pi | cos(theta)^2 uniform is cosine-weighted (Lesson 134). Written 1 / pi, the cosine half came out 0.2425, 1.5% low, and still inside its check (`renders/make.out`, lines 67 to 71): checked only by reading it (Step 5).
a direction whose pdf is 0 or below adds nothing and is skipped | at cos(theta) 0 the sample would be 0 / 0. With these draws it never happens: `sqrt(1 - r)` is at least 2^-12, since r is at most 1 - 2^-24. Measured: without the guard all four checks passed (`renders/variants.out`, lines 151 to 160): checked only by reading it.
each sample's light: a ray query from the bounce's origin along the direction, opaque, cull mask 0xFF, tMin 0, tMax 100; the sky's radiance, the direction's y kept from going below 0, if it hits nothing; 0 if it hits | Lesson 135's sky. Stage 3's check "The shader traces with a ray query" looks for `OpRayQueryInitializeKHR`, which the camera ray's query compiles to as well; nothing is above the floor, so every bounce escapes, and no check can tell a bounce ray from the sky taken always (Lesson 136, Step 5).
the sample: f x L_i x cos(theta) / pdf, with cos(theta) the direction's y | the same in both halves, whatever the directions: only the pdf follows them. Without the cosine, the cosine half came out 0.2498, inside its check, and the lobe half, once Step 9 has it, 0.2510 (Step 4).
the estimate: the sum over the pushed `samples`, 256, written with `imageStore` as (estimate, estimate, estimate, 1) | the checks read (r + g + b) / 3.
both halves cosine-weighted, for now | Step 9 gives the right half the lobe's directions. Until then its spread is the cosine half's, 0.0618, where its check wants at most 0.004 (Step 4).

@checks Stage 3 checks this file's methods; then the app runs and the picture is checked. The right half's spread check fails: it is cosine-weighted too (What you see now). Stage 3's check "The shader uses pow" passes already: the BRDF's `cos(alpha)^64` is a `pow`, so stage 3 cannot tell whether the lobe's directions use one.

@hint
Lesson 136's shader is most of it: the floor point, the random numbers, the loop. `pow(x, y)` is x to the y. The trap:
the pdf a sample is divided by must be the one its direction was drawn from; dividing a cosine-weighted direction's
sample by anything else [[moves]] the average.

@pseudo
#version 460, extension GL_EXT_ray_query : require
the group: local size x 8, y 8; the three declarations of Step 6
kPi = 3.14159265358979, kRho = 0.25, kShininess = 64.0
Hash, Random, OffsetRayOrigin, Sky: as in your Lesson 136 shader
Around(cosTheta, phi):
    s = sqrt(max(0, 1 - cosTheta * cosTheta))
    return (cos(phi) * s, cosTheta, sin(phi) * s)
CosineDirection(inout state):
    r = Random(state); return Around(sqrt(1 - r), 2 * kPi * Random(state))
Brdf(cosAlpha) = kRho * (kShininess + 2) / (2 * kPi)
                 * pow(cosAlpha, kShininess)

main:
    px, size, the bounds, the eye, the camera's query q, magenta on a
        miss, hit = OffsetRayOrigin(...): as in your Lesson 136 shader
    state = Hash(uint(px.x) * 9781 ^ uint(px.y) * 6271 ^ 0x9E3779B9)
    sum = 0
    for s in 0 .. pc.samples - 1:
        w = CosineDirection(state); pdf = w.y / kPi         (until Step 9)
        if pdf <= 0: continue
        query b: scene, Opaque, 0xFF, hit, 0.0, w, 100.0
        while Proceed(b): nothing
        incoming = Sky(w) if b committed nothing, else 0
        sum += Brdf(w.y) * incoming * w.y / pdf
    e = sum / pc.samples
    imageStore(frame, px, (e, e, e, 1))

@mine

@seen Stages 1 to 4 pass, and the picture is checked: 3 of 4. The right half spreads by 0.0618, as much as the left, where its check wants at most 0.004: it is cosine-weighted too. Both means are already right: the estimate is unbiased whichever pdf, so long as it is the directions' own. Step 9 makes the right half quiet.

## Step 9 · Directions from the lobe {think}

@job
`shader.comp` again: the right half, columns 128 to 255, now draws its directions from the lobe itself, each with the
lobe's pdf, while the left half stays cosine-weighted. Nothing else changes: the same sample, the same sum, the same
256. This is the step that teaches the technique, and the right half's spread check is the one that fails without it.

@idea
Step 2 is the whole idea: draw `cos(theta)` as `u^(1 / (n + 1))`, and the directions bunch where the lobe is, so each
sample's BRDF over its pdf is nearly the same number, and the half goes almost quiet. The draw and the pdf are a pair:
the pdf must be the density the draw really has, or the average [[moves]] (Step 4). The figure is what one sample brings
back in each half.

@figure weights

@rules
the half: the pixel's x at least half the frame's width draws from the lobe; the others stay cosine-weighted | the checks read columns 0 to 127 as the cosine half and 128 to 255 as the lobe's.
the lobe's draw: cos(theta) = (1 - u)^(1 / (n + 1)) for a number u, the angle around the normal 2 pi times the next number, the direction as Step 8's | Step 2: then cos(theta) below t has the chance t^(n + 1), the lobe's shape. `1 - u` is as uniform as u, and never 0: u is in [0, 1), so `1 - u` is in (0, 1], and cos(theta) is at least (2^-24)^(1 / 65), 0.774. Measured: with u in place of 1 - u all four passed too (lines 141 to 150). The reference's stream never draws a u of exactly 0, but a frame makes 2^22 lobe draws, so about one stream in four does: then the guard skips that direction, whose sample would be 0. Without the guard as well, such a stream gave one white pixel and failed the lobe half's spread, 0.0059: 3 of 4 (lines 293 to 313; Step 5).
its pdf: (n + 1) / (2 pi) x cos(theta)^n | Step 4: weighed with the cosine pdf, or without its (n + 1) / (2 pi), the half came out white; with n for n + 1, 0.2509: 3 of 4 each (`renders/variants.out`, lines 11 to 76). n for n + 1 fails rounded to the nearest or up, and passes only on a GPU that rounds down; a correct draw passes on all three (Step 4).
`pow` in the shader | stage 3's check "The shader uses pow" looks for GLSL's `pow`. The BRDF's and the pdf's `cos^64` are `pow`s too, so it passed at Step 8: with no `pow` anywhere, `exp2` and `log2` in the draw, the BRDF and the pdf, stage 3 stopped on "GLSL.Pow does not appear in the compiled shader" (lines 171 to 188); with `exp2` and `log2` in the draw alone it passed (lines 161 to 170). Stage 3 cannot see how the draw is written; the lobe half's spread check sees whether its directions are the lobe's.

@checks The right half's spread check, the one that failed at Step 8, starts passing: all four pass.

@hint
GLSL's `pow(x, y)` is x to the y, so the draw is one `pow` of 1 less a number, with the exponent 1 over n + 1, in
floats. The pixel's half is its x against half the frame's width. The trap: the pdf goes with the draw, so the half that draws from the lobe must divide by the lobe's pdf, and the other
half by the cosine's.

@pseudo
LobeDirection(inout state):
    return Around(pow(1 - Random(state), 1 / (kShininess + 1)),
                  2 * kPi * Random(state))

in main: lobeHalf = px.x >= size.x / 2
in the loop, in place of Step 8's one way:
    if lobeHalf: w = LobeDirection(state)
                 pdf = (kShininess + 1) / (2 * kPi) * pow(w.y, kShininess)
    else:        w = CosineDirection(state); pdf = w.y / kPi

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 137           # Linux: ./RunApps.sh 137
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 4 of 4 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the move of the shader out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Production path tracers draw their bounce directions from the material's own lobe, or from a shape close to it, for
exactly this reason; for materials with several lobes they choose one lobe at random first. Where the lobe is narrow and
the light is small, drawing from the light instead can be better still: Lessons 140 and 141 take that up.
@end

# Where this shows up next

- [Lesson 138](lesson:138) is accumulation buffers.
