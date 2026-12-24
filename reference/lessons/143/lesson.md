lesson: 143
title: Refraction, total internal reflection and caustics
emoji: 💎
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 142, about ten minutes. A colleague's Russian roulette takes its survival chance from the
throughput, and the furnace with whiter walls comes out darker. Before you open a hint, say what a path that goes on
must be divided by.

@fixit 142a

# Before you start

@outcome
Glass in the path tracer. At every [[surface]] a path **[[reflects]]** or **refracts**, chosen at random with the
**Fresnel** probability, and bends by **Snell's law**. Inside the glass, past the critical angle, it always
[[reflects]]: **total internal [[reflection]]**. Measured first, with a program in plain Vulkan, on a glass cube,
twice. In a uniform sky correct glass is invisible, and every pixel is exactly 0.6. In a sky split at the horizon, the
cube flips the horizon into a bright chevron. Every pixel's exact value worked out on the CPU, and the GPU's image
measured against it, with four mistakes. Then two apps of yours on your framework, checked by `RunApps`. App A hangs
a glass ball over a tiled floor. The ball gathers the light into a **caustic** in its own shadow. Every pixel is path
traced in a compute shader, the floor lit by multiple importance sampling. App B lies you on the floor of a pool,
looking up. The sky comes through one circle of the [[surface]], **Snell's window**, and past its edge the
[[surface]] is a mirror. An intersection shader finds the pool and its balls, and Russian roulette ends the paths.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Glass at one surface {background}

**What it is for.** Glass, water, a diamond: whatever you can see through bends the light that passes through it, and
mirrors a little of it. A renderer that does neither draws a glass ball as a grey ball.

**Where it sits.** All of it happens at the [[surface]], where a ray crosses from one [[material]] into another. Each
[[material]] has an **index of refraction**: how many times slower light travels in it than in empty space. Air's is 1
to three places, water's is 1.33, and the glass of this lesson's is 1.5.

**One ray, by numbers.** A ray in air meets glass at 45 degrees from the normal:

@figure surface

- **The refracted ray** is the part that goes on into the glass. **Snell's law** gives its angle `t` from the angle
  `i` the ray arrived at: `sin(t) = eta x sin(i)`. **eta** is the index on the side the ray comes from over the index
  on the side it goes to: 1 / 1.5 going into the glass, 1.5 coming out. Here `sin(t) = 0.707 / 1.5 = 0.471`, so `t` is
  28.1 degrees: going in, a ray bends towards the normal.
- **The Fresnel [[reflectance]]** `F` is the share of the light mirrored instead of going on. It follows from
  `cos(i)`, `cos(t)` and `eta` alone, by the formula in the box at the end of this step. At 45 degrees going in, `F`
  is 0.050: one twentieth [[reflects]], the rest refracts.
- **The critical angle.** Coming out of the glass, `eta` is 1.5, and `sin(t) = 1.5 sin(i)` reaches 1 where `i` is
  `asin(1 / 1.5)`, 41.8 degrees.
- **Total internal [[reflection]].** Past the critical angle no angle `t` exists: there is no refracted ray, all the
  light [[reflects]], and `F` is 1.

A shader never takes the angles. With `d` the ray's direction and `n` the normal on the side the ray comes from, both
of length 1, `cos(i) = -d.n` and `sin^2(t) = eta^2 (1 - cos^2(i))`. Where that is below 1,
`cos(t) = sqrt(1 - sin^2(t))` and the refracted direction is `eta d + (eta cos(i) - cos(t)) n`. The mirrored direction
is `d + 2 cos(i) n`.

@figure curve

@details Deeper: the exact Fresnel formula, and its two halves
Light is a wave that swings across the way it travels. The swing can lie in the plane that holds the ray and the
normal, or square to that plane: the two are light's two **polarisations**, and a [[surface]] mirrors them by
different amounts. With `cos(t)` from Snell's law, a swing square to the plane has `r_s^2` of its light mirrored,
where `r_s = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, and a swing in the plane `r_p^2`, where
`r_p = (cos(i) - eta cos(t)) / (cos(i) + eta cos(t))`. This lesson takes its light as an even mix of the two
(unpolarised), so `F = (r_s^2 + r_p^2) / 2`. At 45 degrees going in, `r_s` is -0.303 and `r_p` 0.092, and `F` is
0.050. Step 17 writes the formula in a shader.
@end

## Step 2 · One path, one branch {background}

A path cannot follow both branches without doubling at every [[surface]]. It chooses one: [[reflect]] if a random
number is below `F`, refract otherwise, and its **weight stays 1**. Chosen `F` of the time, the [[reflection]] counts
`F` on average; chosen `1 - F` of the time, the refraction counts `1 - F`: exactly the split the glass makes.

@figure choice

Glass absorbs nothing, so every path ends in the sky sooner or later, whichever branches it took: in a sky of 0.6
everywhere, every path brings back 0.6, and the cube cannot be seen. That makes a uniform sky a **furnace** for glass,
as the closed room of [Lesson 134](lesson:134#step-3) (Step 3 there) was for walls: any light lost or gained at a
[[surface]] shows up as a shape. A sky split at the horizon shows where the light goes instead: the cube bends
directions, so it shows parts of the sky that are not behind it.

Part 1's shader intersects the cube itself, a slab test against `[-0.5, 0.5]^3`, with no acceleration structure. That
lets the CPU follow exactly the same rays, from every pixel, both branches at every [[surface]], each weighted by its
share. It reaches the pixel's exact expected value, and the spread one path's value has about it.

## Step 3 · Measured: the two halves {background}

Part 1's shader, `renders/shaders/shader.comp`, draws 256 by 128 pixels with 256 paths a pixel: the uniform sky on the
left, the split sky on the right. `renders/measure143.cpp` ran it against the CPU's exact values; all it printed is
in `renders/make.out`. Each half's mean and spread are taken as an app's region checks take them. Every
pixel is held against its exact value in **noise levels**: `|GPU - exact| / (one path's spread / 16 + 0.5 / 255)`.
It is the distance over the noise a 256-path average has (16 is the square root of 256; for Step 4's 16 paths the
divisor is 4) plus half a step of 8-bit colour.

@terminal renders/make.out 1-10

@image 143-given.png Part 1's shader, 256 paths a pixel. Left: the uniform sky of 0.6; right: 0.8 above the horizon, 0.1 below.

The CPU's exact values in the uniform half were 0.6 to nine digits in every pixel, and the GPU drew 153 of 255 in every
pixel of it: the cube is invisible. In the split half every one of 16,384 pixels was within four noise levels of its
exact value, the worst at 3.2; the chevron's rectangle came out 0.7561 against 0.7563. All of it ran on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318) with validation layer 1.4.357 and the program's own messenger, which takes
validation errors only and lets every call go on. It reported no error: each case of `renders/make.out` ends with
`layer: nothing`, and the file's last line gives the layer's version and the device.

These numbers come from one stream of random numbers, and your apps will draw others. Your apps' checks are ranges,
and Step 6 measures how far other numbers, and a GPU that rounds another way, [[move]] what they read.

@details Deeper: why 153, and what the CPU left out
The shader's 256 float additions of 0.6, over 256, store 0.60000014, which is 153.00004 of 255: rounded to nearest,
153. A GPU that rounds up, which the specification allows (Step 6), would write 154. `renders/round153.py` does the
additions in 32-bit floats with numpy; its output is `renders/round153.out`. The CPU dropped the branches lighter than
1e-12: 2.9e-09 of a pixel in all, over the 32,768 pixels of both halves (the third line of `renders/make.out`).
@end

Where the chevron comes from, followed on the CPU along the likeliest branch:

@figure paths

The camera sees two faces of the cube: the **front**, z = 0.5, and the side x = 0.5. The ray through pixel (193, 92),
in the middle of the chevron, enters the front going down. It meets the bottom from inside at 76.6 degrees, far past
41.8, and [[reflects]] totally. It leaves through the **back**, z = -0.5, going up, into the bright sky: below the
horizon the cube shows what is above it. Pixel (43, 61) does the same off the side x = -0.5, at 60.8 degrees, and
leaves going down. Not every ray of the chevron's rectangle enters by the front: the one through (208, 95) enters by
the side x = 0.5.

## Step 4 · Measured: four mistakes {background}

The same shader, changed one way at a time (cases 2 to 5), and with 16 paths a pixel (case 6):

@terminal renders/make.out 11-40

@image 143-ended.png Paths ended at total internal [[reflection]]. Left: the uniform sky, where the glass should be invisible; right: the split sky.

| The change | The uniform half | (43, 61) | The chevron |
|---|---|---|---|
| paths ended at total internal [[reflection]] | 0.5156; 3,811 pixels not 153 | 2 | 0.0061 |
| the index ratio upside down | 0.6, every pixel 153 | 153 | 0.1021 |
| the weight multiplied by F as well as chosen with F | 0.5667; the darkest 90 | 128 | 0.6217 |
| Fresnel [[reflection]] ignored | 0.6, every pixel 153 | 153 | 0.8000 |

- **Ended at total internal [[reflection]]**: the light that goes round the inside of the cube never comes out. Black
  where it carries the pixel, and the chevron gone.
- **The weight multiplied by F as well**: each branch counts `F^2` or `(1 - F)^2`, which add up to less than 1. So
  light is lost at every [[surface]] that both [[reflects]] and refracts. At Step 1's 45 degrees,
  `1 - (0.950^2 + 0.050^2)`, 9.5% of it. A [[surface]] that [[reflects]] totally, `F` 1, loses nothing. The darkest
  pixel is 63 levels under 153.
- **The index ratio upside down**: going in with 1.5 and out with 1 / 1.5 turns which side [[reflects]] totally round;
  every path still ends in the sky, so the uniform half cannot see it.
- **Fresnel ignored**: every path refracts unless it must [[reflect]]; no energy is lost, so the uniform half cannot
  see it either. In the chevron every path now takes the way to the bright sky, where 4.8% at the front and 4.8% at
  the back should have [[reflected]] elsewhere (pixel (193, 92), Step 3's path).

The uniform sky sees every energy mistake and no direction mistake; the split sky sees both. At 16 paths a pixel (case
6) the image is noisier, but the left half is exact at any count, and the chevron's rectangle, which averages 256
pixels, came out 0.7594. Eleven pixels were past four noise levels, the worst 11.2: where a branch is rare, one path
that takes it [[moves]] a 16-path average further than the bell curve the noise levels assume.

## Step 5 · Two apps: a glass ball, and Snell's window {background}

Steps 1 to 4 measured glass on a cube, with a program in plain Vulkan. Now two apps of yours, on your framework: one
where glass bends light into a picture of its own, and one where total internal [[reflection]] is the picture.

**App A, a glass ball and its caustic.** A glass ball, index 1.5, hangs a little above a tiled floor, lit by a ball of
light up and to the left; above it all, a dim sky. Every pixel is path traced in a compute shader, 1024 paths a pixel,
512 by 384, the ball, the floor and the light worked out in the shader, as Part 1's cube was. Three things to look at:

- **The caustic.** The ball is a lens: the light that passes through it is bent twice and gathered into a bright patch
  on the floor, in the middle of the ball's own shadow. That patch is the **caustic**.
- **The glass itself.** Through the ball the floor behind it shows bent and upside down. On its top, the light,
  [[reflected]] with Schlick's F from [Lesson 38](lesson:38#step-2) (Step 2 there). At its bottom, light that was
  [[reflected]] inside it.
- **The floor**, lit two ways and weighed by the balance heuristic, as [Lesson 141](lesson:141#step-14)'s App A did it
  (Step 14 there): a point chosen on the light, and the floor's own cosine-weighted direction. The glass stands in the
  way of every point on the light seen from the caustic, so the caustic is found by the floor's own directions alone.

@figure lens

**App B, Snell's window.** You lie on the floor of a pool, 3 metres deep and 8 across, and look up. A ray from under
the water leaves for the air only if it meets the [[surface]] at less than `asin(1 / 1.33)` = 48.8 degrees. It bends
away from the normal as it goes, to skim the water at 48.8: the whole sky is squeezed into one bright circle of the
[[surface]]. Past the circle's edge no refracted ray exists, and the [[surface]] is a mirror that shows the pool and
its balls upside down. 512 by 288, 128 paths a pixel, with a ray tracing pipeline:

- **Intersection shaders**, from [Lesson 122](lesson:122#step-10) (Step 10 there): nothing here is made of triangles.
  The bottom level holds five boxes: the pool's own, which every ray starts inside and leaves by one of its faces, and
  one round each of four balls. One intersection shader finds the face a ray leaves the pool by, or the point it meets
  a ball at.
- **Russian roulette**, from [Lesson 142](lesson:142#step-13) (Step 13 there): the pool is lit only by the sky through
  the window. That light goes round the tiles and the mirror many times before it reaches the eye.
- At the [[surface]], this lesson's exact Fresnel (Step 1), which rises fast towards the critical angle and darkens the
  window's rim.

@figure window

@image 143-reference-a.png,143-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 384, the glass ball, its caustic and its shadow; App B, 512 by 288, Snell's window from the bottom of a pool, the mirror past its edge showing the pool upside down.

What the two pictures hold, from the finished apps' runs (`renders/appvariants.out`, the first two runs):

- **App A.** The caustic's middle reads 0.9342: brighter than the lit floor round the ball, 0.5256, though it lies in
  the ball's shadow, where the floor next to it reads 0.0626. The light's [[reflection]] on top of the ball reads
  0.6821, and the light [[reflected]] inside it, at its bottom, 0.1743.
- **App B.** The sky straight up reads 0.6747, and just inside the window's edge 0.6117, darker as F rises; past the
  edge, the mirror shows the pool's walls upside down, 0.1617. The sun's glow sits where the bent rays find it, 0.6733.
  The floor, lit only through the window by many bounces, reads 0.1339.

## Step 6 · Measured: other seeds {background}

Your shaders will draw other numbers than the finished apps' shaders did. Both apps take a `--seed`, mixed into every
pixel's random numbers. Each finished app was built once against the [[reference]] framework and run on lavapipe as
`RunApps` runs it. It used the seeds 1 to 8 and its default, 143, each region check read as `RunApps` reads it. Then
it ran with its default seed and every value stored already rounded down to an 8-bit level, and rounded up. Vulkan
1.4.357 lets a GPU store either of the two levels nearest a value, and says only "Implementations should round to
nearest" (Fundamentals, "Conversion From Floating-Point to Normalized Fixed-Point"). Every run is in
`renders/seeds.out`, each value with its check's range. Each app's first two runs, its default seed and seed 1:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 13-15

Over the 9 runs every region of both apps stayed inside its range. The nearest any came to an end of its range is App
B's white ball, 0.2462 to 0.2477 in a range of 0.243 to 0.255. Rounded down or up, every mean [[moved]] by at most
0.0021, about half an 8-bit level, and every check passed (the lines `143 floor` and `143 ceil` of each app in
`renders/seeds.out`).

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework. It ran on lavapipe with validation layer 1.4.357 and FRG's messenger, which lets a reported call go on.
Stage 4 fails on any error it reports. Each mistake is a patch in `renders/variants/`; what each run printed is in
`renders/appvariants.out`, with every region check's value, passing or not. App A has five picture checks and no
shader method check; App B has one shader method check and seven picture checks. A mistake here shows in one of two
ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for (run b08).
- **Stage 5** fails some of the picture's checks, and names them.

No run here stopped at stage 4: in every run that reached it, the layer reported nothing. One run, b02, App B with
every path ended at total internal [[reflection]]:

@terminal renders/appvariants.out 310-329

Two of them, as `RunApps` captured them:

@image 143-a16-glass-weighed.png,143-b02-tir-ends.png Left: App A with a light met through the glass weighed as if met from the floor (run a16): the caustic dims. Right: App B with every path ended at total internal [[reflection]] (run b02): everything past the window's edge is black, and the upper half of the walls with it, since it was the mirror.

{os|Five|Six} changes pass every check, each for a reason said where its code is written:

- a path ended at total internal [[reflection]] in App A (a05);
- a refracted ray started on the near side of the glass (a06);
- Schlick's F taken at the glass side's angle (a09);
- Schlick's F in place of the exact one in App B (b06);
- the roulette with no sure bounces (b19).

{os||The sixth is the normal written for every report (b20), which fails two checks in the Windows recording. }The By-hand answers name the runs; the tables have all of them.

@details Deeper: every run, by lesson
The lesson is the one that taught the method the mistake is made in: this lesson's (143), or an older one the apps
use. So Fresnel ignored is under 38 for App A, whose F is Schlick's, and under 143 for App B, whose F is the exact
one. Runs a16 and a17 break Lesson 141's weighing, though Steps 11 and 12 here are where it is written. A run named
a.. changes App A, b.. App B. In App A, the checks in order: "the floor" (the lit tile), "the caustic", "the
[[reflection]]" (the light seen on top of the ball), "the shadow" and "inside" (the light [[reflected]] inside the
ball). In App B, the picture checks in order: "the sky", "the edge", "the mirror", "the sun", "the ball" (the white
ball's lower half), "the top" (the white ball's top edge) and "the floor".

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 143 | the index ratio upside down: 1.5 going in, 1 / 1.5 coming out | stage 5, 1 of 5 | the caustic 0.1444, the [[reflection]] 0.9905 |
| a02 | 143 | inside the glass, the outward normal used, not turned round | stage 5, 2 of 5 | the caustic 0.0849, inside 0.8185 |
| a03 | 143 | the refracted direction with `eta cos(i) + cos(t)`, not minus | stage 5, 2 of 5 | the caustic 0.1077, inside 0.0167 |
| a04 | 143 | the path weighted by F or 1 - F as well as chosen with it | stage 5, 3 of 5 | the [[reflection]] 0.2706, inside 0.0573 |
| a05 | 143 | a path ended at total internal [[reflection]] | passes, 5 of 5 | every check's value within 0.0001 |
| a06 | 143 | the refracted ray started on the near side of the [[surface]], not past it | passes, 5 of 5 | every check's value within 0.0001 |
| a07 | 38 | Fresnel ignored: F 0 wherever a refracted ray exists | stage 5, 3 of 5 | the [[reflection]] 0.2844, inside 0.0647 |
| a08 | 38 | F0 as (n - 1) / (n + 1), 0.2, not its square | stage 5, 2 of 5 | the caustic 0.8605, the [[reflection]] 0.9585, inside 0.2628 |
| a09 | 38 | Schlick's F taken at the angle on the glass side coming out, i, not t | passes, 5 of 5 | inside 0.1688 |
| a10 | 38 | Schlick's power 2 in place of 5 | stage 5, 3 of 5 | the [[reflection]] 0.9575, inside 0.3556 |
| a11 | 141 | MIS left out: both ways counted in full, each over its own pdf | stage 5, 3 of 5 | the floor 0.7580, the [[reflection]] 0.7574 |
| a12 | 141 | MIS: the point on the light over its own pdf alone | stage 5, 4 of 5 | the floor 0.5819 |
| a13 | 141 | MIS: the floor's direction that meets the light counted in full | stage 5, 3 of 5 | the floor 0.7263, the [[reflection]] 0.7479 |
| a14 | 141 | MIS: the point on the light left out | stage 5, 3 of 5 | the floor 0.1642, the [[reflection]] 0.5909 |
| a15 | 141 | MIS: the floor's direction that meets the light left out | stage 5, 4 of 5 | the floor 0.4604 |
| a16 | 141 | MIS: a light met through the glass weighed as if met from the floor | stage 5, 3 of 5 | the caustic 0.6354, inside 0.1046 |
| a17 | 141 | the point on the light: the glass ball not tested in the way | stage 5, 4 of 5 | the shadow 0.2886 |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 143 | the index ratio upside down: 1 / 1.33 from the water to the air | stage 5, 0 of 7 | the mirror 0.9539, the sun 0.9552 |
| b02 | 143 | a path ended at total internal [[reflection]] | stage 5, 4 of 7 | the mirror 0.0090, the ball 0.2286, the floor 0.1120 |
| b03 | 143 | Fresnel ignored: F 0 wherever a refracted ray exists | stage 5, 5 of 7 | the edge 0.6538, the ball 0.2589 |
| b04 | 143 | the path weighted by F or 1 - F as well as chosen with it | stage 5, 5 of 7 | the edge 0.5479, the ball 0.2332 |
| b05 | 143 | glass's index, 1.5, in place of water's 1.33 | stage 5, 0 of 7 | the edge 0.2101, the sun 0.4504 |
| b06 | 143 | Schlick's F (F0 0.02, at the angle on the air side) in place of the exact one | passes, 7 of 7 | the edge 0.6086 |
| b07 | 143 | the sky looked up along the ray under water, not along the refracted ray | stage 5, 5 of 7 | the sky 0.7423, the sun 0.9537 |
| b08 | 122 | no `reportIntersectionEXT`: the shapes found, never reported | stage 3 | "The intersection shader reports what it found" |
| b09 | 122 | the balls: the farther root reported, not the nearer | stage 5, 6 of 7 | the ball 0.2246 |
| b10 | 122 | the balls' normal not divided by the radius | stage 5, 5 of 7 | the ball 0.2364, the top 0.2792 |
| b11 | 122 | the balls' boxes 60% of their size | stage 5, 5 of 7 | the ball 0.2411, the top 0.1413 |
| b12 | 122 | the pool: the farthest of its near planes reported, not the nearest far plane | stage 5, 0 of 7 | every region 0.0000 |
| b13 | 122 | the pool's normal along the ray, not against it | stage 5, 0 of 7 | every region 0.0000 |
| b14 | 122 | the [[surface]] reported with the floor's hit kind | stage 5, 0 of 7 | every region 0.0000 |
| b15 | 142 | the roulette: a path that goes on not divided by its chance | stage 5, 4 of 7 | the mirror 0.1281, the ball 0.2054, the floor 0.0907 |
| b16 | 142 | the roulette: divided by the chance of ending, not of going on | stage 5, 3 of 7 | the mirror 0.7412, the ball 0.9787, the top 0.8215, the floor 0.8676 |
| b17 | 142 | the roulette: the path ended when the number is below the chance | stage 5, 5 of 7 | the mirror 0.1995, the floor 0.1658 |
| b18 | 142 | no roulette: every path stopped after its three sure bounces | stage 5, 3 of 7 | the mirror 0.1202, the ball 0.1907, the top 0.3160, the floor 0.0791 |
| b19 | 142 | the roulette from the first bounce, with no sure bounces | passes, 7 of 7 | the floor 0.1320 |
| b20 | 143 | the normal written for every report, also for one the ray's range refuses | {os|stage 5, 5 of 7|passes, 7 of 7} | the ball {os|0.1686|0.2477}, the top {os|0.2997|0.3483} |
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and seven {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/143a/Source/` (new) | `main.cpp`, `GlassBall.hpp`, `GlassBall.cpp`, `Shaders/glass.comp` | 9 to 13 |
| `Apps/143b/Source/` (new) | `main.cpp`, `SnellsWindow.hpp`, `SnellsWindow.cpp`, `Shaders/paths.rgen`, `Shaders/nothing.rmiss`, `Shaders/shapes.rint`, `Shaders/shapes.rchit` | 14 to 18 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. Each README gives its shader's first lines and every constant. The set, the push
constants and the scene's numbers are the contract between the shaders and the app, and the numbers the checks read
the picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. App A uses [Lesson 38](lesson:38)'s Schlick Fresnel and
[Lesson 141](lesson:141)'s multiple importance sampling. App B uses [Lesson 122](lesson:122)'s intersection shaders
and [Lesson 142](lesson:142)'s Russian roulette. Both draw their random numbers with [Lesson 139](lesson:139)'s PCG,
ported to GLSL.

`RunApps.bat 143` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 143a` runs only App A. Run `RunApps.bat 143a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can dispatch {quick sim=9}

App A's first form runs. It has two options of its own, a device that can dispatch compute work, and a frame that
clears the whole target to a dark grey until Step 10 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
uint32_t samples = 1024u, seed = 143u;                                     // the two options' defaults
uint64_t paths = 512ull * 384ull * samples;                                // 201,326,592: the paths of one frame of the checks' size
```

**The contract.** The constructor declares `--samples` (1024) and `--seed` (143); `Setup` runs one step, `"device"`:
a `DeviceFeatureSet` with `ComputeOperations()`, made into the device with `CreateDevice`. Each frame clears `whole`
of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

`AddOption` names an option without its dashes, a line of help and the member it is read into; the framework parses
the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). The samples set
the work of a frame. The seed is mixed into every pixel's random numbers, so a run can be repeated exactly, or with
other numbers (Step 6).

The ball, the floor and the light are worked out in the shader, so the device needs nothing for ray tracing. It needs a
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) that asks for compute as well as drawing, which is on by
default. A device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the
run with code 1 ([Lesson 37](lesson:37#step-21), Step 21).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::GlassBall`, final, in `Source/GlassBall.hpp` and `Source/GlassBall.cpp`,
`main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame.
Checked only by reading.

**Write** `main.cpp`, `GlassBall.hpp` and `GlassBall.cpp`. `RunSteps()` is declared in `Framework/Steps.hpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build and run. Stage 3 has nothing to check for App A, whose spec names no shader. Stage 5 reads the grey: 0.1 is stored as the byte 26, and 26 / 255 is 0.1020 in every region. 0 of 5: even "The ball casts a shadow round its caustic", which asks for at most 0.10, fails.

## Step 10 · The picture, the pipeline, and what each ray meets {think sim=10}

`Setup` gains the steps `"picture"` and `"pipeline"`, each frame runs `glass.comp` and blits its picture onto the
target, and `glass.comp`, new, draws what each camera ray meets, flat. At 512 by 384, the ray through the centre of
pixel (160, 195), in the middle of the region "The floor in the light" reads:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 384u, 1u}, {8u, 8u, 1u});      // 64 x 48 x 1 groups
glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.55f, 0.f} - glm::vec3{0.f, 2.4f, 4.4f});  // (0, -0.388, -0.922)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));              // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                                    // (0, 0.922, -0.388)
glm::vec2 screen = (glm::vec2{160.f, 195.f} + 0.5f) / glm::vec2{512.f, 384.f} * 2.f - 1.f;    // (-0.373, 0.018)
glm::vec3 d = glm::normalize(forward + screen.x * (512.f / 384.f) * 0.4f * right - screen.y * 0.4f * up);  // (-0.195, -0.387, -0.901)
float floorT = -2.4f / d.y;                                             // 6.21: how far the floor, y = 0, is from the eye
glm::vec3 p = glm::vec3{0.f, 2.4f, 4.4f} + floorT * d;                  // (-1.211, 0, -1.194)
glm::ivec2 cell = glm::ivec2(glm::floor(glm::vec2{p.x, p.z} / 0.5f));   // (-3, -3): an even sum, so kTileA
```

The camera stands at `kEye`, (0, 2.4, 4.4), and looks at `kLookAt`, (0, 0.55, 0). The screen runs from -1 to 1 across
the picture and down it. `kTanHalf`, 0.4, is the tangent of half the angle of [[view]] from top to bottom, and the width
over the height keeps the pixels square. `screen.y` is taken away, since image rows count down from the top.

The ball is met by a quadratic. With `oc` the ray's origin less the ball's centre and `d` of length 1, the ray is on
the sphere where `t^2 + 2 (oc.d) t + (oc.oc - r^2) = 0`. With `b = oc.d`, the roots are `-b` less and plus the square
root of `b^2 - (oc.oc - r^2)`, and none where that is negative. [Lesson 122](lesson:122#step-10), Step 10, has it with
a direction of any length. Pixel (234, 112), which "The light, [[reflected]] in the glass" reads, has the ray `b`,
(-0.044, -0.232, -0.972), by the same arithmetic (`Sphere` is this step's function, in C++, the `k` names the README's
constants):

```
float t = Sphere(kEye, b, kBallAt, kBallRadius, false);                // 4.27: the nearer root, where the ray enters the ball
glm::vec3 q = kEye + t * b;                                            // (-0.188, 1.411, 0.251): on the ball's top, the camera's side
float behind = Sphere(q + 1e-4f * b, b, kBallAt, kBallRadius, false);  // -1: from just inside, the nearer root is behind the ray
float across = Sphere(q + 1e-4f * b, b, kBallAt, kBallRadius, true);   // 0.707: the farther root, the way out
```

**The contract.** `Setup` gains `"picture"`, the image `glass.comp` writes, and `"pipeline"`, the set, the groups and
the compute pipeline; each frame dispatches the shader and blits the picture onto the target. `glass.comp` stores what
the ray through each pixel's centre meets first: the light `kLightLight`, the floor a quarter of its tile's colour,
the ball 0.1, nothing `kSky`, each channel as `1 - exp(-x)`, alpha 1.

The README has each part and the frame's order ("The device, the picture, the pipeline and the frame"), the line
`"pipeline"` logs, and `glass.comp`'s first lines and constants.

A compute shader writes through a storage image. With `--window` the target is a swapchain image, made for drawing and
copying only ([Lesson 37](lesson:37#step-16), Step 16): so the shader writes a picture of its own and a blit copies it,
pixel for pixel. One invocation a pixel: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8
by 8 up; `ValidateDispatch` (Step 11 there) checks them against the limits `QueryComputeLimits` (Step 10 there) reads
from the physical device. The scene is three shapes, so the shader tests every ray against all of it, as Part 1's
shader did its cube. It takes the ball's nearer root, the floor at `-o.y / d.y` for a ray going down, and the light's
nearer root. The nearest of them wins.

@byhand
Q: At this step "The floor in the light" reads 0.1752. Why that number?
A: Its region lies inside one `kTileA` tile, cell (-3, -3). A quarter of (0.80, 0.78, 0.74) is (0.2, 0.195, 0.185); `1 - exp(-x)` of each is (0.181, 0.177, 0.169), stored as the bytes 46, 45 and 43. A check reads a pixel's brightness as (r + g + b) / 3 / 255: 134 / 765 = 0.1752.
Q: The two regions on the ball read 0.0941. Why?
A: `1 - exp(-0.1)` is 0.0952, stored as the byte 24, and 24 / 255 is 0.0941.
Q: A target of 500 by 380?
A: 63 by 48 groups: 504 by 384 invocations, and the ones outside the picture must return before they store.
Q: From inside the glass, which root does a ray need, and what else can it meet?
A: The farther one, 0.707 away in the trace: the nearer root is behind it. Nothing else: the floor and the light are outside the glass. No ray is inside at this step; Step 12's are.
Q: `--samples 0`?
A: `Setup` fails at `"picture"` with `InvalidArgument`, and the run ends with code 1 before any frame: Step 11's shader divides by the samples. Checked only by reading.
Q: The tile's colours swapped, `kTileB` where the sum is even?
A: The lit floor's region would read a `kTileB` tile, 0.1072 at this step; its range was measured on `kTileA`. Checked only by reading.

**Also required.** `"picture"` returns `InvalidArgument` for 0 samples and names its image `"picture"`; `"pipeline"`
returns `NotSupported` with the first problem `ValidateDispatch` finds; the blit is `VK_FILTER_NEAREST`, the whole
picture onto the whole target. The push block's 8 bytes, `samples` then `seed`, as the shader declares them: a
`static_assert` holds the size, and the order is yours to keep. A floor only for a ray going down, `d.y` below 0.
Checked only by reading.

**Write** the steps `"picture"` and `"pipeline"`, `MakePicture()`, `MakePipeline()`, the struct `Push`, the members
they fill, the frame's dispatch and blit in place of Step 9's clear, and `Shaders/glass.comp`:

- `Sphere`, given an origin, a direction, a centre, a radius and whether the ray is inside;
- `Trace`, which returns what a ray meets and gives the distance through an `out` parameter;
- `Tile`, a point's colour;
- `main`.

`GlassBall.cpp` includes `Pipelines/GraphicsPipelineBuilder.hpp`, which declares `ComputePipelineBuilder`.

@details Need a reminder? static_assert and sizeof
`static_assert(condition, "message")` is checked by the compiler: if the condition is false, the build stops with the
message. `sizeof(T)` is the number of bytes a `T` takes, so `static_assert(sizeof(Push) == 8u, "...")` holds a struct
to the size a shader expects.
@end

@nudge
Image rows count down from the top. Which sign does the screen's y need in the direction?

@nudge
A root of 0 or below is behind the ray. What should `Sphere` answer then, so that `Trace` can tell "nothing"?

@mine

@seen Every stage runs now: the ball a dark grey disc, the floor's tiles flat at a quarter of their colours all the way to the top of the picture, where the far tiles run together; the light is above the picture. 0 of 5: the lit floor reads 0.1752, a flat tile, where Step 11's light belongs, and the two regions on the ball 0.0941.

## Step 11 · The floor, lit two ways: multiple importance sampling {think sim=11}

`glass.comp` again: paths. Each pixel sends `samples` paths from the eye, each through a random point of the pixel, and
stores their average. The ball is black for now: a path that meets it ends.

Four things from earlier lessons carry a path:

- **Its numbers**: [Lesson 139](lesson:139#step-8)'s PCG in GLSL (`PcgHash`, Step 8 there; `NextUint` and `NextFloat`,
  Step 9), one stream a pixel, `PixelRng(x, y, width, PcgHash(push.seed))` (Step 10), drawn from in order.
- **Its throughput**: [Lesson 134](lesson:134)'s, 1 at the start, times the tile's colour at every bounce off the
  floor.
- **The floor's own direction.** Cosine-weighted about the normal, as [Lesson 136](lesson:136#step-12) drew it
  (Step 12 there): from two numbers `u` and `u'`, the point `(sqrt(u) cos, sqrt(u) sin, sqrt(1 - u))` at the angle
  `2 pi u'`, stood on the normal by Duff and others' basis, `AboutNormal`. Its pdf is `cos(theta) / pi`, so a matte
  floor's bounce comes to the throughput times the albedo.
- **A point on the light.** `z = 1 - 2 u` and an angle `2 pi u'` give a point uniform over the light ball's area, with
  the pdf `1 / (4 pi r^2)` over it. Seen from the floor that is `d^2 / (cos(theta') 4 pi r^2)` a unit of solid angle
  ([Lesson 140](lesson:140#step-2), Step 2). There `d` is the distance, and `theta'` the angle at the light between
  its normal and the way back.

At the floor the light is found both ways, and each is weighed by the balance heuristic
([Lesson 141](lesson:141#step-2), Step 2). Whichever way found a direction, what it brings is divided by the sum of
both ways' pdfs of that direction. Step 10's floor point, and the point of the light that faces it:

```
glm::vec3 p{-1.211f, 0.f, -1.194f}, n{0.f, 1.f, 0.f};      // Step 10's floor point, and the floor's normal
glm::vec3 outward = glm::normalize(p - kLightAt);          // the light's normal at the point that faces p
glm::vec3 onLight = kLightAt + kLightRadius * outward;     // (-1.278, 2.502, -1.047)
glm::vec3 toLight = onLight - p;
float d2 = glm::dot(toLight, toLight);                     // 6.28: the point is 2.51 away
glm::vec3 w = toLight / std::sqrt(d2);                     // (-0.027, 0.998, 0.059): almost straight up
float cosTheta = glm::dot(n, w);                           // 0.998: at the floor
float cosLight = glm::dot(outward, -w);                    // 1: at the light, which faces p there
float pdfLight = d2 / (cosLight * 4.f * kPi * kLightRadius * kLightRadius);  // 0.781: d^2 over the light's area, 8.04
float pdfFloor = cosTheta / kPi;                           // 0.318: the floor's own pdf of the same direction
glm::vec3 brought = kTileA / kPi * kLightLight * cosTheta / (pdfLight + pdfFloor);  // (4.39, 3.61, 2.52)
float lightShare = pdfLight / (pdfLight + pdfFloor);       // 0.711: of the times w is found, the point on the light found it
```

**The contract.** Each pixel stores the average of `samples` paths, each from `kEye` through a random point of the
pixel. A path is the README's (its items "A path", "At the floor" and "The pixel"), with one change for now: a path
that meets the ball ends.

In the trace `w` is one direction both ways can find. The point on the light brings `brought` when it finds it. The
floor's own direction, when it meets the light there, brings the throughput, already times the albedo, times
`kLightLight` times `pdfFloor / (pdfFloor + pdfLight)`: the same (4.39, 3.61, 2.52). The two ways do not differ in what
a direction brings, only in how often they find it, and the shares, 0.711 and 0.289, add up to 1. For a light met by
the floor's direction, `pdfLight` is worked out where it was met: `d^2` is the distance squared, and the light's
normal there is the way from its centre to that point.

The glass matters twice. A point on the light counts only if the ray towards it does not meet the glass ball first:
that is the ball's shadow. And the light that does come through the glass can only be found by the floor's own
directions (Step 5's figure): Step 12 makes it count.

@byhand
Q: The point on the light divided by its own pdf alone, not by the sum?
A: The lit floor reads 0.5819, and "The floor in the light, found two ways and weighed by MIS", whose range is 0.50 to 0.555, fails (run a12). The floor's own directions bring their share on top.
Q: The floor's direction that meets the light counted in full?
A: 0.7263 there (run a13). Both counted in full, 0.7580 (run a11): the light is counted twice.
Q: The point on the light left out? The floor's direction that meets the light left out?
A: 0.1642 (run a14) and 0.4604 (run a15): each way carries a share, and the point on the light carries the larger one, as `lightShare` says for this direction.
Q: The glass ball not tested between the floor and the point on the light?
A: The shadow fills in: 0.2886, and "The ball casts a shadow round its caustic", at most 0.10, fails (run a17).
Q: From the caustic's middle, the floor point (0.348, 0, 0.300), is the glass in the way of the light's centre?
A: Yes: the ray meets the ball 0.41 away, and the light's centre is 3.91 away. The point on the light brings nothing there.
Q: A point drawn on the light's far side?
A: `cos(theta')` is 0 or below: it brings nothing, and no other point is drawn in its place. The far half is part of the area the pdf is over, so the zero belongs in the average. Checked only by reading.
Q: Why does a light met straight from the camera count in full?
A: No point on the light was chosen on the way to it: nothing else could have found it. No pixel of the checks sees the light straight on (it is above the picture), so no run tells: checked only by reading.
Q: At this step the caustic's region reads 0.0344, and the two regions on the ball 0. Why?
A: The ball is black, so its regions are 0, and no light comes through it: the caustic's patch is plain shadow. 2 of 5 pass: the lit floor and the shadow.

**Also required.** `PdfLight` is 0 where `cos(theta')` is 0 or below, and a point with either cosine at 0 or below
brings nothing. The glass test starts at the point plus `kNudge` along the normal, and compares the ball's distance
with the point's. Any good stream passes the checks: 9 seeds did (Step 6).

**Write** in `glass.comp`:

- `kNudge` and `kMostSurfaces` as the README gives them;
- `PcgHash`, `NextUint`, `NextFloat`, `PixelRng` and `AboutNormal`;
- `PdfLight`, given a squared distance and the cosine at the light;
- `FromLight`, given the floor's point, its normal, its albedo and the stream;
- in `main`, the paths in place of Step 10's one ray.

@details Need a reminder? inout in GLSL
A GLSL function's parameter is copied in. Marked `inout`, it is copied back out when the function returns, so the
caller sees what the function did to it: a stream's state must be passed so, or every number drawn is the first.
@end

@nudge
The floor's direction met the light. Which two numbers does `PdfLight` need, and where are they measured from?

@nudge
After a bounce off the floor, what must the path remember so that a light met next can be weighed?

@mine

@seen The floor is lit now, the light's glow fading towards the far floor, and the ball a black disc over its shadow. 2 of 5: "The floor in the light" and the shadow pass. The ball is black, so the caustic's own patch, in its shadow, reads 0.0344 where Step 12 will light it, and the two regions on the ball read 0.

## Step 12 · Snell's law: the glass bends the light {think sim=12}

`glass.comp` again: at the ball a path no longer ends. It bends by Snell's law and goes on, into the glass or out of
it.

**The maths, whole.** Step 1's formulas want the normal on the side the ray comes from. The ball's outward normal at a
point `p` is `(p - kBallAt) / kBallRadius`. It faces a ray that arrives from outside; for a ray inside the glass it is
turned round. With that `n`, `cos(i) = -d.n` is positive.

`eta` is the index on the incoming side over the far side's: 1 / 1.5 for a ray going in, 1.5 for one coming out. The
path carries a flag that says whether it is inside the glass, and both `n` and `eta` follow it.

Then Snell's law: `sin^2(t) = eta^2 (1 - cos^2(i))`. At 1 or more there is no refracted ray: the path [[reflects]],
along `d + 2 cos(i) n`, and stays on its side. Below 1, `cos(t) = sqrt(1 - sin^2(t))`, and at this step the path
always refracts, along `eta d + (eta cos(i) - cos(t)) n` made of length 1, and is now on the other side. Step 13 adds
the choice.

A new ray starts a little off the [[surface]], on the side it goes to: a [[reflected]] one at `p + kNudge n`, a
refracted one at `p - kNudge n`.

Last, a light met right after the glass counts in full. From the caustic, a point on the light is blocked by the glass
(Step 11). So the floor's direction through the glass is the only way that light is found, and nothing is left to
share it with. Step 11's rule for the camera becomes: in full after the camera or the glass, weighed after the floor.

Step 10's ray `b` through pixel (234, 112), from where it enters the ball at `q` to where it leaves:

```
glm::vec3 outward = (q - kBallAt) / kBallRadius;        // (-0.314, 0.852, 0.418): the normal, out of the ball
float cosi = -glm::dot(b, outward);                     // 0.590: the ray meets the glass at 53.9 degrees
float eta = 1.f / 1.5f;                                 // going in: air over glass
float sint2 = eta * eta * (1.f - cosi * cosi);          // 0.290: below 1, a refracted ray exists
float cost = std::sqrt(1.f - sint2);                    // 0.843: 32.6 degrees, nearer the normal
glm::vec3 in = glm::normalize(eta * b + (eta * cosi - cost) * outward);       // (0.112, -0.538, -0.836)
glm::vec3 start = q - 1e-4f * outward;                  // just inside the glass
float across = Sphere(start, in, kBallAt, kBallRadius, true);                 // 1.011: to the far side
glm::vec3 q2 = start + across * in;                     // (-0.075, 0.868, -0.594)
glm::vec3 n2 = -(q2 - kBallAt) / kBallRadius;           // turned round: inside, the normal faces the ray
float cosi2 = -glm::dot(in, n2);                        // 0.843: it meets the far side at 32.6 degrees
float sint22 = 1.5f * 1.5f * (1.f - cosi2 * cosi2);     // 0.652: below 1 again, so it leaves
float cost2 = std::sqrt(1.f - sint22);                  // 0.590: out at 53.9 degrees, the angle it came in at
glm::vec3 out = glm::normalize(1.5f * in + (1.5f * cosi2 - cost2) * n2);      // (0.252, -0.770, -0.586): down, to the floor
```

@question 24.4 0.1
**A diamond's critical angle.** Step 1 gave glass's, 41.8 degrees. For a diamond, index 2.42, in degrees?
@hint
Coming out, `sin(t) = 2.42 sin(i)`. Where does it reach 1?
@worked
`asin(1 / 2.42) = asin(0.413) = 24.4` degrees. A ray inside a diamond that meets the [[surface]] further from the
normal than that cannot leave; in glass the same holds from `asin(1 / 1.5)`, 41.8 degrees.
@end

@question 35.3 0.1
**Going in.** A ray meets the glass from outside at 60 degrees. Its angle inside, in degrees?
@hint
Going in, `eta` is 1 / 1.5.
@worked
`sin(t) = sin(60) / 1.5 = 0.866 / 1.5 = 0.577`, so `t` is 35.3 degrees. Even a ray that skims the glass, at 90 degrees,
only reaches `asin(1 / 1.5)`, 41.8.
@end

@question 1.32 0.01
**Coming out.** A ray inside the glass meets the [[surface]] at 50 degrees. What is `sin^2(t)`?
@hint
`cos^2(50)` is 0.413, and `eta` is 1.5.
@worked
`2.25 x (1 - 0.413) = 2.25 x 0.587 = 1.32`: above 1, so no refracted ray exists, and the path [[reflects]].
@end

@question 32.6 0.1
**The far side of a ball.** The trace's ray is bent to 32.6 degrees going in. Before you read `cosi2`: at what angle
does it meet the far side?
@hint
The two points and the ball's centre make a triangle with two sides of one radius.
@worked
32.6 degrees: a triangle with two equal sides has two equal angles, so a chord meets a sphere at the same angle at
both ends. That angle is at most 41.8 (the second question), so a ray that entered a ball from outside never
[[reflects]] totally, here or after any number of [[reflections]] inside. The glass's rule still needs the test: App
B's water meets it at every angle.
@end

**Write** in `glass.comp`: `kGlass` as the README gives it, and in `main`, in place of the ball's stop, the normal on
the ray's side, `cos(i)`, `eta`, `sin^2(t)` and the two branches. Its edge cases:

- `n` and `eta` both follow the flag, and the flag turns only when the path refracts;
- where `sin^2(t)` is 1 or more the path [[reflects]] and no square root is taken;
- the refracted direction is made of length 1;
- each new ray starts on the side it goes to;
- after the glass, a light met counts in full.

@byhand
Q: The index ratio upside down, 1.5 going in and 1 / 1.5 coming out?
A: Going in with 1.5, `sin^2(t)` reaches 1 at 41.8 degrees, so the ball's outer ring [[reflects]] totally: the trace's ray, at 53.9 degrees, has `sin^2(t)` 1.47, and the light's [[reflection]] reads 0.9905. Nearer the middle a ray bends away from the normal going in (30 degrees becomes 48.6), so the ball no longer gathers the light: the caustic reads 0.1444. Four checks fail (run a01). The two readings are the run's; the reasons are worked out from Step 1's formulas, not measured.
Q: Inside the glass, the outward normal used as it is?
A: `cos(i)` comes out negative at the far side, -0.843 for the trace's ray, and the directions worked out from it are wrong: the caustic 0.0849, inside 0.8185, three checks failing (run a02). Fixit 143a is this mistake, on a block of glass.
Q: The refracted direction with `eta cos(i) + cos(t)`?
A: Every refracted ray bends the wrong way: the caustic 0.1077, inside 0.0167 (run a03).
Q: A light met right after the glass weighed as if met from the floor?
A: It keeps only the share `pdfFloor / (pdfFloor + pdfLight)`; the rest belonged to the point on the light, which the glass blocks, so it is lost: the caustic dims to 0.6354 (run a16).
Q: A path ended where `sin^2(t)` is 1 or more?
A: Every check passes, every value within 0.0001 (run a05): no path here meets total internal [[reflection]], as the last question worked out. In App A the rule is checked only by reading; App B's mirror checks it (Step 17, run b02).
Q: The refracted ray started at `p + kNudge n`, on the near side?
A: Every check passes, every value within 0.0001 (run a06): the next ray, inside, asks for the farther root, and still finds the far side. Checked only by reading.

@nudge
`cosi2` in the trace is positive. Which way did `n2` have to point for that?

@nudge
The path [[reflected]] at the far side, inside the glass. Is it inside or outside afterwards?

@mine

@seen The ball is glass: the tiles behind it bent and upside down, and the caustic lit in its shadow, 0.9502 as run a07 measured this step's shader (`renders/appvariants.out`). 3 of 5: no light is [[reflected]] yet, so the light's [[reflection]] on top of the ball reads 0.2844 and the light [[reflected]] inside it 0.0647.

## Step 13 · Fresnel's choice, by Schlick {think sim=13}

`glass.comp` again: where a refracted ray exists, part of the light [[reflects]] too, and the path chooses.

**The maths, whole.** App A takes `F` from Schlick's formula, [Lesson 38](lesson:38#step-2)'s (Step 2 there):
`F = F0 + (1 - F0)(1 - c)^5`, with `c` a cosine and `F0` the [[reflectance]] square on, `((n - 1) / (n + 1))^2` for a
[[material]] of index `n` in air. Lesson 38 used it for light arriving from the air.

Coming out of the glass, which cosine? The exact Fresnel of Step 1 is the same from both sides of one pair of angles.
Light inside at `i` [[reflects]] as much as light outside at `t` (at `i` = 35 degrees, 0.0861 both ways,
`renders/fresnel_sym.out`). Schlick's formula follows that curve as a function of the angle in the air. So `c` is the
cosine on the air side: `cos(i)` going in, `cos(t)` coming out. Where Snell's law gives no refracted ray, `F` stays 1.

Then the choice, Step 2's: a new number below `F` [[reflects]], any other refracts, and the throughput is left as it
is. Chosen `F` of the time, a [[reflection]] already counts `F` on average.

Step 12's ray again, at the point `q` where it enters the ball:

```
float F0 = ((1.5f - 1.f) / (1.5f + 1.f)) * ((1.5f - 1.f) / (1.5f + 1.f));   // 0.04
float goingIn = F0 + (1.f - F0) * std::pow(1.f - cosi, 5.f);       // 0.051: at 53.9 degrees, one path in twenty reflects
glm::vec3 mirror = b + 2.f * cosi * outward;                        // (-0.415, 0.774, -0.479): up and to the left
float lightT = Sphere(q + 1e-4f * outward, mirror, kLightAt, kLightRadius, false);   // 1.73: the reflected ray meets the light
glm::vec3 onAverage = goingIn * kLightLight;                        // (0.97, 0.82, 0.60): the light, (19, 16, 11.8), a twentieth of the time
float comingOut = F0 + (1.f - F0) * std::pow(1.f - cost2, 5.f);     // 0.051: at the far side, the air's cosine is cost2
float glassSide = F0 + (1.f - F0) * std::pow(1.f - cosi2, 5.f);     // 0.040: the glass side's cosine there: too small
```

That is the light on top of the ball: this pixel's [[reflected]] paths meet the light itself.

@question 0.172 0.001
**A diamond.** `F0` for a diamond, index 2.42?
@hint
`(n - 1) / (n + 1)`, squared.
@worked
`(1.42 / 3.42)^2 = 0.4152^2 = 0.172`: square on, a diamond mirrors more than four times as much as glass, whose `F0`
is 0.04.
@end

@question 0.07 0.001
**Going in at 60 degrees.** Schlick's `F`, with `F0` 0.04?
@hint
`cos(60)` is 0.5.
@worked
`0.04 + 0.96 x 0.5^5 = 0.04 + 0.96 x 0.03125 = 0.07`. The exact Fresnel there is 0.089.
@end

@question 0.246 0.001
**Coming out near the critical angle.** A ray inside meets the glass at `i` = 40 degrees; in the air its refracted ray
is at 74.6 degrees, `cos(t)` = 0.2652. Schlick's `F`?
@hint
The air side's cosine is `cos(t)`.
@worked
`0.04 + 0.96 x (1 - 0.2652)^5 = 0.04 + 0.96 x 0.2142 = 0.246`, where the exact Fresnel is 0.245. At the glass side's
cosine, `cos(40)` = 0.766, it would be `0.04 + 0.96 x 0.234^5 = 0.041`: flat at `F0` almost up to the critical
angle, where it must jump to 1 (`renders/fresnel_sym.out`, its last line).
@end

@question 0.5 0.001
**Weighted as well as chosen.** At `F` = 0.5 a path multiplies its throughput by `F` when it [[reflects]] and by
`1 - F` when it refracts, as well as choosing with `F`. What share of the light is left, on average?
@hint
Each branch's chance times its weight, added.
@worked
`0.5 x 0.5 + 0.5 x 0.5 = 0.5`: half the light is lost, and no `F` loses more. At Step 4's `F` of 0.05 the same sum
leaves `0.0025 + 0.9025 = 0.905`, the 9.5% lost there.
@end

**Write** in `glass.comp`: `kF0` as the README gives it; `Fresnel`, given `cos(i)`, `cos(t)` and whether the ray is
inside; and in `main`, `F` from it where a refracted ray exists. Its edge cases: the cosine is the air side's; `F`
stays 1 where there is no refracted ray; one new number decides, and the throughput is never multiplied by `F` or
`1 - F`.

@byhand
Q: `F` left at 0 wherever a refracted ray exists, as Step 12 had it?
A: The light vanishes from the ball's top, 0.2844, and from its bottom, 0.0647; "The light, [[reflected]] in the glass" and "Light [[reflected]] inside the ball" fail (run a07).
Q: `F0` as `(n - 1) / (n + 1)`, 0.2, not squared?
A: Five times too much is mirrored: the light's [[reflection]] reads 0.9585, inside 0.2628, and the caustic, robbed of light, 0.8605 (run a08).
Q: Schlick's power 2 in place of 5?
A: `F` climbs far too early: the [[reflection]] 0.9575, inside 0.3556 (run a10).
Q: The throughput multiplied by `F` or `1 - F` as well?
A: Every [[reflection]] counts `F^2`: the [[reflection]] 0.2706, inside 0.0573 (run a04).
Q: Coming out, `F` taken at `cos(i)`, the glass side's?
A: "Light [[reflected]] inside the ball" reads 0.1688 against 0.1743, inside its range, and every check passes (run a09): the ball's inner [[reflections]] are too faint for a check to tell. Checked only by reading.

@nudge
Inside the glass, which of `cos(i)` and `cos(t)` is measured in the air?

@nudge
A path [[reflects]] with chance `F`. What is its throughput afterwards?

@mine

@seen All five stages pass, 5 of 5: App A is done. As the finished app's run measured them (`renders/appvariants.out`, its run `reference-a`): the light's [[reflection]] on top of the ball, 0.6821; the light [[reflected]] inside it, at its bottom, 0.1743; the caustic 0.9342, a little dimmer than Step 12's now that the glass [[reflects]] some of the light away.

## Step 14 · App B: the app, its options, and a device that can trace rays {quick sim=14}

App B's first form is App A's three files as they stood after Step 9, the class renamed `SnellsWindow` and its brief
its own. It takes 128 samples by default, and its device can build acceleration structures and run a ray tracing
pipeline.

**The contract.** The constructor declares `--samples` (128) and `--seed` (143); `Setup` runs one step, `"device"`: a
`DeviceFeatureSet` with `ComputeOperations()`, the extensions `VK_KHR_acceleration_structure`,
`VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`, and the features `accelerationStructure`,
`rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`, made with `CreateDevice`. Each frame clears the target
to Step 9's grey, leaves it in `FinalLayout()`, and submits once.

It is the device Lesson 122's apps made ([Lesson 122](lesson:122#step-8), Step 8). A GPU without one of the six is
not chosen. Lavapipe has all of them, so no run here shows that: checked only by reading.

**Also required.** The class `Apps::SnellsWindow`, final, in `Source/SnellsWindow.hpp` and
`Source/SnellsWindow.cpp` (the README's names). Checked only by reading.

**Write** `main.cpp`, `SnellsWindow.hpp` and `SnellsWindow.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source\Shaders\shapes.rint`, which Step 16 writes.

## Step 15 · The pool and the balls: a box for each {think sim=15}

`Setup` gains a step `"scene"`, which builds what the rays will meet: one bottom level of five boxes and one top level
of one [[instance]]. A bottom level of boxes, `VK_GEOMETRY_TYPE_AABBS_KHR`, holds nothing but where each box is
([Lesson 122](lesson:122#step-9), Step 9). The shape inside is the intersection shader's to find. A ray that enters a
box hands the shader the box's place in the list, its primitive index. The white ball is ball 3 of the README's table.
`Ball` is the README's struct in C++: two `glm::vec4`, 32 bytes with no gap, which is how the README's `std430`
buffer holds a ball. The colour's fourth float is not used.

```
Ball white{{0.2f, -2.5f, -0.3f, 0.50f}, {0.90f, 0.90f, 0.88f, 0.f}};   // centre and radius, then colour and one unused float
glm::vec3 c = glm::vec3(white.centreRadius);
float r = white.centreRadius.w;
VkAabbPositionsKHR box{c.x - r, c.y - r, c.z - r, c.x + r, c.y + r, c.z + r};   // (-0.3, -3, -0.8) to (0.7, -2, 0.2)
size_t ballBytes = 4u * sizeof(Ball);                  // 128: four balls of 32 bytes, two vec4 each
size_t boxBytes = 5u * sizeof(VkAabbPositionsKHR);     // 120: the pool's box and four more, six floats each
```

The ball rests on the pool's floor, y = -3, and its box touches it. The pool is a box too: the water fills (-4, -3,
-4) to (4, 0, 4), and every ray starts inside it. A ray that starts inside a box still enters it, so the intersection
shader runs for it, and there looks for the face the ray leaves by (Step 16).

**The contract.** `"scene"` puts the four balls into a buffer the shaders read, and the pool's box and then the balls'
into a second that only the build reads. It builds one bottom level of the five boxes and one top level of one
[[instance]]. The README's "The device and the scene" has every usage and size, and the line the step logs.

`HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer of exactly the data's size, holding
the data. `BuildBottomLevel` and `BuildTopLevel` ([Lesson 118](lesson:118#step-10), Step 10) each build one structure
and wait for it; the bottom level takes a `BlasGeometry` filled by hand, as Lesson 122's App A filled its own.
`MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) turns a description, here the identity's 16 floats and the
bottom level's address, into the record a top level is built from. Primitive 0 is the pool; primitive k, from 1 to 4,
is ball k, `balls[k - 1]` in the buffer.

@byhand
Q: The boxes 60% of the balls' size. What is the white ball's box, and what happens outside it?
A: (-0.1, -2.8, -0.6) to (0.5, -2.2, 0). A ray that passes the ball's rim misses the box, and the intersection shader never runs for it. The wall behind shows through: "The white ball's top edge, inside its box" reads 0.1413 where 0.3483 belongs (run b11).
Q: Why is that check on the ball's edge, and not only on its lower half?
A: The lower half reads 0.2411 with the small boxes, just under its range of 0.243 to 0.255; stored rounded up, it reads 0.2431, inside. The top edge reads 0.1391 to 0.1434 over 9 seeds and both roundings, far from its 0.32 to 0.38 every time (`renders/b11seeds.out`).
Q: The pool's box put last, after the balls?
A: Primitive 0 would be the red ball, and the shader, which takes primitive 0 for the pool, would look for the pool in the red ball's box. Checked only by reading.
Q: Why does the balls' buffer stay a member, and the boxes' buffer not?
A: The shaders read the balls every frame. The boxes are read by the build only, which has finished when `BuildBottomLevel` returns.

**Also required.** `InvalidArgument` if `MakeInstance` refuses the description, and a failed buffer or build returned
as it was; the balls' buffer named `"balls"`. The geometry opaque, so no any-hit shader is asked; the
[[instance]]'s transform the identity, so the shader's space is the world. Checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, three members (the balls' buffer, the bottom level and the
top level), and the pool's corners and the README's table as constants in the unnamed namespace. `SnellsWindow.hpp`
includes `RayTracing/AsBuild.hpp` and `Resources/Buffer.hpp`; `SnellsWindow.cpp` includes `Common/Maths.hpp`.

@details Need a reminder? std::span
`std::span<const T>(x)` is a pointer and a count over elements that live elsewhere: an array's, a vector's, or one
object's with `std::span(&object, 1u)`. It copies nothing, so what it looks at must still be alive when it is used.
@end

@nudge
The intersection shader reads ball k at `balls[k - 1]`. Which box must come first for that to hold?

@nudge
`MakeInstance` returns an optional. What does `Setup` return when it is empty?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 16. The line it logs is the README's; no check reads it.

## Step 16 · The intersection shader, the pipeline, the table and the trace {think sim=16}

The shaders, and everything that runs them. `shapes.rint` finds what a ray meets in a box. `shapes.rchit` hands it to
the ray generation shader, `nothing.rmiss` marks a ray that met nothing, and `paths.rgen`, for now, sends one ray
through each pixel's centre and draws flat what it met. In the app: the picture, the set, the pipeline of four shaders
in three groups, the binding table and, each frame, the trace.

**The pool, from inside.** On each [[axis]] a ray has two distances, one to each of the box's two planes; the larger is
the plane it leaves by on that [[axis]]. The smallest of the three is where it leaves the box. Pixel (260, 18), which
"Snell's window: the sky, straight up" reads, has the ray `d`, (0.017, 0.840, -0.542), by Step 10's arithmetic with
App B's camera. `kEyeB` is App B's `kEye`, (0, -2.6, 3), and `kPoolMin` and `kPoolMax` are the pool's corners:

```
glm::vec3 farT = glm::max((kPoolMin - kEyeB) / d, (kPoolMax - kEyeB) / d);   // (234.7, 3.09, 12.9): the plane it leaves by, on each axis
float t = std::min(farT.x, std::min(farT.y, farT.z));                        // 3.09: y's is the nearest
glm::vec3 p = kEyeB + t * d;                                                 // (0.053, 0, 1.324): on y = 0, going up: the surface
glm::vec3 nearT = glm::min((kPoolMin - kEyeB) / d, (kPoolMax - kEyeB) / d);  // (-234.7, -0.48, -1.85): the other three are behind the ray
```

The normal is that [[axis]]'s, against the ray, back into the water: (0, -1, 0) here. A y face met going up is the
[[surface]]; going down, the floor; an x or z face is a wall. That is the **hit kind**, the second argument of
`reportIntersectionEXT`, which the closest-hit shader reads as `gl_HitKindEXT` ([Lesson 122](lesson:122#step-10),
Step 10).

**A ball** is Lesson 122's quadratic, with `a = d.d` kept in: the nearer root `(-b - sqrt(disc)) / a`, the normal
from the centre to the point over the radius, nothing reported where `disc` is below 0. Pixel (264, 275), which "The
white ball, its near side found by the intersection shader" reads, has the ray `e`, (0.032, -0.012, -0.999):

```
float ballT = Sphere(kEyeB, e, glm::vec3{0.2f, -2.5f, -0.3f}, 0.5f, false);   // 2.83: the white ball's near side
glm::vec3 poolFar = glm::max((kPoolMin - kEyeB) / e, (kPoolMax - kEyeB) / e);
float wallT = std::min(poolFar.x, std::min(poolFar.y, poolFar.z));            // 7.00: the wall z = -4, behind the ball
```

**The guard.** This ray is in two boxes, the pool's and the white ball's, and the intersection shader runs for both,
in an order the GPU chooses. `reportIntersectionEXT` accepts a distance only inside the ray's range, from
`gl_RayTminEXT` to `gl_RayTmaxEXT`, and an accepted distance becomes the new `gl_RayTmaxEXT`. GLSL's ray tracing
extension (GLSL_EXT_ray_tracing, revision 25) says a distance that "falls outside the current ray interval" is
rejected. So if the ball's 2.83 is reported first, the wall's 7.00 is refused, and the closest-hit shader must read
the ball's normal. Vulkan 1.4.357 says a reported candidate "includes the values stored in variables with the
HitAttributeKHR storage class at the time OpReportIntersectionKHR is executed" (Ray Traversal, "AABB Intersection
Candidates"): the normal as it stood at that report. On {os|lavapipe (Mesa 25.2.8)|the Windows recording's lavapipe (Mesa 25.2.8)} that is not what the closest-hit shader
got: a normal written for a candidate that was refused, or never reported, reached it (the runs are in the By-hand
answers). {os||The lavapipe here (Mesa 26.3.3) gave it the right normal without a guard; the guard makes both right. }So the shader returns before it writes the normal unless `t` is inside the range. Written as
`!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT)`, the test refuses a NaN too.

**The table** is Lesson 122's ([Lesson 122](lesson:122#step-12), Step 12): three regions of one record each. With
lavapipe's numbers, as that step gives them:

```
VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // lavapipe's
VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);               // 32: the ray generation region
VkDeviceSize missAt = raygenSize;                                          // 32
VkDeviceSize hitAt = RayTracing::AlignUp(missAt + stride, base);           // 64
VkDeviceSize bytes = hitAt + stride;                                       // 96: the buffer is one base alignment larger, 128
```

**The contract.** `shapes.rint` reports where a ray leaves the pool or meets a ball, with its hit kind and normal.
`shapes.rchit` and `nothing.rmiss` hand that back in the payload `Hit`. The app gains the picture, the set, the
pipeline and the binding table, and each frame traces and blits. For now `paths.rgen` sends one ray through each
pixel's centre and stores the [[surface]] as (0.7, 0.85, 1.0), a ball or a tile at half its colour, nothing as black.

The README has every part:

- "The shaders" for the four shaders, the payload and each ray's flags and range;
- "The picture, the set, the pipeline, the binding table and the frame" for the app's four new steps and its frame.

`RtPipelineBuilder`'s `AddShader` and its `Add...Group` calls return the index the stage or group was given
([Lesson 119](lesson:119#step-8), Steps 8 and 9), so they do not chain; `SetMaxRecursionDepth` (Step 10 there) returns
the builder. The ray generation shader does all the light's work itself, with the payload, so no shader traces from
inside another: depth 1. The intersection shader reads the balls' centres and radii, the ray generation shader their
colours, so binding 2 names both stages.

@byhand
Q: No `reportIntersectionEXT`?
A: Stage 3 stops: "The intersection shader reports what it found" looks for the instruction in the compiled shader (run b08). A box is all the bottom level knows; nothing is hit until the shader reports it.
Q: The pool: the farthest of the near planes, as a ray entering a box from outside would want?
A: -0.48 in the trace: behind the ray, and refused. No ray ever meets a face of the pool, no path reaches the [[surface]], and every region reads 0.0000, 0 of 7 (run b12).
Q: The pool's normal along the ray, not against it?
A: Every bounce starts outside the pool and leaves it: every region 0.0000 (run b13).
Q: The [[surface]] reported with the floor's kind?
A: A tiled ceiling: no light comes in at all, every region 0.0000 (run b14).
Q: A ball's farther root reported?
A: 3.77 for the trace's ray, not 2.83: the point is on the ball's far side, and its normal faces away from the ray. The white ball reads 0.2246 (run b09).
Q: A ball's normal not divided by the radius?
A: Half as long as it should be on the white ball, so every bounce from a ball goes wrong: the ball 0.2364, its top edge 0.2792 (run b10).
Q: The normal written before the range is tested?
A: {os|On lavapipe the white ball reads 0.1686 where 0.2477 belongs, and its top edge 0.2997 (run b20). Two more runs differ in one write (`renders/attribute.out`): a ball behind the ray never reported but its normal still written, 0.1686; neither reported nor written, 0.2476. One write for a candidate that does not count is enough.|Here nothing shows: the white ball reads 0.2477, as it should, and every check passes, 7 of 7 (run b20). In the Windows recording, with an older lavapipe, it read 0.1686, and its top edge 0.2997 where 0.3483 belongs, 5 of 7. There a normal written for a ball behind the ray, never reported, was enough to spoil it (`renders/attribute.out`).} The one picture from a hardware GPU is in Step 19.
Q: Binding 2 without the intersection stage?
A: Not run here. Lesson 122 measured a stage left out of its binding 2: the layer reported `VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988` and stage 4 failed ([Lesson 122](lesson:122#step-12), Step 12, its run a10).
Q: A GPU whose base alignment is 64, the handle as here?
A: The ray generation region is 64, the miss record at 64, the hit record at 128, 160 bytes: the table follows the device's own numbers.

**Also required.** The miss and hit regions' stride is the record's, the ray generation region's stride is its size,
and each region starts on the base alignment (the rules Lesson 122, Step 12 gives with their VUIDs). The payload `Hit`
at location 0 in all three shaders that use it. Checked only by reading.

**Write**:

- `shapes.rint`, `shapes.rchit`, `nothing.rmiss` and `paths.rgen` (the README's lines down to the tiles' constants,
  the payload, `Tiles`, and `main`);
- in the app, the four steps, `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`, their members, the
  group numbers, `Push`, and the frame's trace and blit in place of the clear.

`SnellsWindow.cpp` includes `RayTracing/RtPipelineBuilder.hpp`.

@details Need a reminder? A lambda that uses the function's locals
`auto put = [&](VkDeviceSize offset, uint32_t group) { ... };` is a small function written inside another. `[&]` lets
its body use the enclosing function's variables by reference, so a helper called three times needs no long list
of parameters.
@end

@nudge
From inside a box, is the face a ray leaves by among the nearer planes or the farther ones?

@nudge
What must be true of `t` before the hit attribute is written?

@mine

@seen Every stage runs now, and stage 3's check passes. The pool drawn flat: the tiled walls and floor, the balls in their colours, and the whole [[surface]] pale blue, since nothing bends at it yet. 0 of 7: the four regions on the [[surface]] all read 0.8497, its flat blue, stored as the bytes 178, 217 and 255; the white ball's lower half reads 0.4471, half its colour.

## Step 17 · Snell's window: Fresnel at the surface, and paths {think sim=17}

`paths.rgen` again: paths, lit by the sky alone. For now every path stops after its third diffuse bounce.

**The maths, whole.** A path starts as App A's did: the pixel's stream, a ray through a random point of the pixel,
radiance 0, throughput 1, at most `kMostSurfaces` rays. A ray that meets nothing ends the path.

After every ray the water takes its share: light that travels `t` metres keeps `exp(-kAbsorb t)` of each colour.
`kAbsorb` is (0.22, 0.06, 0.04) a metre, so red goes first, and the pool is blue-green.

At the [[surface]], from below, the normal the intersection shader gave points down, into the water, so `cos(i) = -d.n`
is positive. `eta` is 1.33, water over air. `sin^2(t) = eta^2 (1 - cos^2(i))` is 1 or more past the critical angle:
no refracted ray, `F` is 1, the mirror. Below 1, `cos(t) = sqrt(1 - sin^2(t))` and `F` is the exact Fresnel of Step
1's Deeper box: `rs = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, `rp = (cos(i) - eta cos(t)) / (cos(i) + eta
cos(t))`, `F = (rs^2 + rp^2) / 2`. Near the critical angle `cos(t)` falls to 0, both `rs` and `rp` go to 1 in size,
and `F` climbs to 1: the window's rim darkens into the mirror.

Then the choice, as in App A: a new number below `F` [[reflects]], along `d + 2 cos(i) n` from `p + kNudge n`, and the
path goes on down into the pool. Otherwise the path leaves the water and ends: it adds the throughput times the sky
along the refracted direction, `eta d + (eta cos(i) - cos(t)) n` made of length 1, the way the light came from. The
sky is the README's: `mix(kHorizon, kZenith, max(d.y, 0)) + kSunGlow max(d.kSun, 0)^32`.

At a tile or a ball: a diffuse bounce, as App A's floor without the point on a light. The throughput is multiplied by
the colour, and the path goes on along a cosine-weighted direction from `p + kNudge n`. The light here is the whole
sky through the window, bent at the [[surface]], so the paths' own directions find it.

Step 16's ray through pixel (260, 18), at the [[surface]] point it met after `t` = 3.09 metres (`Sky` is the README's
formula, in C++):

```
glm::vec3 n{0.f, -1.f, 0.f};                           // Step 16's normal at the surface: down, into the water
float cosi = -glm::dot(d, n);                          // 0.840: 32.8 degrees from straight up
float eta = 1.33f;                                     // water over air
float sint2 = eta * eta * (1.f - cosi * cosi);         // 0.520: below 1, inside the window
float cost = std::sqrt(1.f - sint2);                   // 0.693: 46.1 degrees in the air
float rs = (eta * cosi - cost) / (eta * cosi + cost);  // 0.235
float rp = (cosi - eta * cost) / (cosi + eta * cost);  // -0.046
float F = 0.5f * (rs * rs + rp * rp);                  // 0.029: 3 paths in 100 reflect back down
glm::vec3 above = glm::normalize(eta * d + (eta * cosi - cost) * n);   // (0.023, 0.693, -0.720): bent away from the normal
glm::vec3 kept = glm::exp(-kAbsorb * t);               // (0.506, 0.831, 0.884): what 3.09 metres of water leave
glm::vec3 brings = kept * Sky(above);                  // (0.605, 1.234, 2.010): what a path that leaves adds
```

Stored alone, `brings` would be a brightness of 0.677; 97 paths in 100 of this pixel leave so, and the check reads
0.6747 over its region.

@question 2.97 0.01
**The window's size.** The eye is 2.6 metres under the [[surface]]. How many metres from the point straight above it is
the window's edge?
@hint
The edge is where a ray from the eye meets the [[surface]] at the critical angle, `asin(1 / 1.33)`: 48.753 degrees.
@worked
`2.6 x tan(48.753) = 2.6 x 1.1404 = 2.97` metres: a circle almost 6 metres across, in a pool 8 across.
@end

@question 0.02 0.001
**Straight up.** `F` for a ray that meets the [[surface]] square on, `cos(i)` = `cos(t)` = 1?
@hint
`rs` and `rp` have the same size there.
@worked
`rs = (1.33 - 1) / (1.33 + 1) = 0.1416`, `rp = -0.1416`, `F = 0.1416^2 = 0.020`. Schlick's `F0` is the exact formula
square on: 0.02 is the `F0` of App B's Schlick trial (run b06).
@end

@question 1.33 0.01
**Past the edge.** A ray meets the [[surface]] at 60 degrees. `sin^2(t)`?
@hint
`sin^2(60)` is 0.75.
@worked
`1.33^2 x 0.75 = 1.769 x 0.75 = 1.33`: above 1, the mirror.
@end

@question 0.52 0.005
**The water.** How much of the red is left after 3 metres?
@hint
`exp(-kAbsorb t)`, with 0.22 a metre.
@worked
`exp(-0.66) = 0.52`. Of the blue, `exp(-0.12) = 0.89`.
@end

**Write** in `paths.rgen`:

- `kPi`, the README's constants for the water, the sky and the path, with `kSureBounces`;
- Lesson 139's four functions and `AboutNormal`, as App A's;
- `Sky`;
- `Fresnel`, given `cos(i)`, `cos(t)` and `eta`;
- in `main`, the paths in place of Step 16's one ray.

Its edge cases:

- a miss ends the path;
- the water's share is taken after every ray, before anything else;
- past the critical angle the path [[reflects]] and goes on, and no square root is taken;
- a path that leaves ends, with the sky along the refracted direction of length 1;
- the throughput is never multiplied by `F`;
- every new ray starts at `p + kNudge n`;
- a path stops when its diffuse bounces reach `kSureBounces`.

@byhand
Q: `eta` upside down, 1 / 1.33 from the water to the air?
A: Nothing [[reflects]] totally, so the mirror is sky: 0.9539, and the bent directions are all wrong, 0 of 7 (run b01).
Q: A path ended where `sin^2(t)` is 1 or more?
A: The mirror is black, 0.0090, and the pool it lit is darker: the white ball 0.2286, the floor 0.1120; three checks fail (run b02, Step 7's right-hand picture). This is the rule App A could not check.
Q: Glass's index, 1.5?
A: The window shrinks to 41.8 degrees, and the region just inside its edge falls into the mirror: 0.2101, 0 of 7 (run b05).
Q: `F` left at 0 wherever a refracted ray exists?
A: The rim does not darken: the edge reads 0.6538, above its range of 0.58 to 0.64 (run b03).
Q: The path weighted by `F` or `1 - F` as well as chosen with it?
A: The edge is too dark, 0.5479 (run b04).
Q: Schlick's `F`, with `F0` 0.02 at the air side's angle?
A: Every check passes: the edge reads 0.6086 against 0.6117 (run b06). Schlick's curve is close to the exact one for water. The exact one is the README's rule, checked only by reading.
Q: The sky looked up along the ray under water, not the refracted one?
A: The sky is not squeezed into the window: straight up reads 0.7423, and the sun is where it is not, 0.9537 (run b07).
Q: The new ray started at `p - kNudge n`?
A: `n` faces the ray, back into the water, so that start is outside the pool. Checked only by reading.

@nudge
A path refracts at the [[surface]]. What is above the water for it to meet?

@nudge
Which of `d` and the refracted direction points at the part of the sky the light came from?

@mine

@seen Snell's window is there: the sky through one circle of the [[surface]], its rim darkening, the sun's glow in it; past the edge, the mirror shows the pool upside down. 3 of 7: the sky 0.6746, the edge 0.6110 and the sun 0.6723, as run b18 measured this step's shader (`renders/appvariants.out`). With three bounces at most, the deep light is missing: the mirror reads 0.1202, the white ball 0.1907, its top edge 0.3160 and the floor 0.0791.

## Step 18 · Russian roulette after three sure bounces {think sim=18}

`paths.rgen` again: a path no longer stops at its third bounce. The pool is lit only through the window. The light
goes round the tiles, the balls and the mirror many times before it reaches the eye: three bounces leave much of it
out (Step 17's numbers).

Russian roulette is [Lesson 142](lesson:142#step-2)'s (Step 2 there): a path goes on with a chance `p`, and one that
goes on is divided by `p`. Whatever the rest of the path would bring, `X`, becomes 0 with chance `1 - p` and `X / p`
with chance `p`: on average `X`. The chance is taken from the throughput, as Lesson 142's App A took it
([Lesson 142](lesson:142#step-13), Step 13): a path that carries little light is likely to end. A path that has
bounced off three tiles and crossed 6 metres of water:

```
glm::vec3 tp = glm::pow(glm::vec3{0.60f, 0.80f, 0.88f}, glm::vec3{3.f}) * glm::exp(-kAbsorb * 6.f);  // (0.058, 0.357, 0.536)
float p = std::min(std::max(tp.r, std::max(tp.g, tp.b)), 0.95f);   // 0.536: its largest channel
bool ends = 0.7f >= p;                                             // true: a number of 0.7 ends the path
glm::vec3 on = tp / p;                                             // (0.108, 0.666, 1): what a path that goes on carries
```

**The contract.** From the third diffuse bounce on, after the throughput is multiplied by the colour:

- `p` is the throughput's largest channel, at most 0.95;
- a new number at or above `p` ends the path;
- otherwise the throughput is divided by `p`.

Before the third bounce nothing changes. `kMostSurfaces`, 64, stays as a guard.

@byhand
Q: A path that goes on is not divided by `p`?
A: The deep light is too dim: the floor reads 0.0907 where 0.1339 belongs, and three checks fail (run b15).
Q: Divided by `1 - p`, the chance of ending?
A: Bright paths, whose `1 - p` is small, are multiplied many times: the floor 0.8676, the white ball 0.9787 (run b16).
Q: The path ended when the number is below `p`?
A: A path with a small chance almost always goes on, and is divided by that small chance: the floor 0.1658, the mirror 0.1995 (run b17).
Q: No roulette, every path stopped after three bounces, as Step 17 had it?
A: The floor 0.0791, the mirror 0.1202: four checks fail (run b18).
Q: The roulette from the first bounce, `kSureBounces` 1?
A: Every check passes, the floor at 0.1320 (run b19), inside the 0.1314 to 0.1340 that 9 seeds of the finished app gave (`renders/seeds.out`). The roulette is right from any bounce: a path that goes on is divided by its chance, so the average stays where it was. Only the noise changes, which a region's mean does not show. That reason is this step's arithmetic, not a measurement. Three sure bounces is the README's rule, checked only by reading.
Q: A throughput of (0.97, 0.99, 1.0)?
A: `p` is 0.95, not 1: one path in twenty still ends, so no path can go on for ever between white [[surfaces]].

**Write** in `paths.rgen`, in `main`: the roulette, in place of Step 17's stop after the third bounce.

@nudge
Which comparison ends the path: the number below `p`, or at or above it?

@nudge
On average, what does a path that plays the roulette bring, against one that always goes on?

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The deep light is back, as the finished app's run measured it (`renders/appvariants.out`, its run `reference-b`): the mirror 0.1617, the white ball 0.2477, its top edge 0.3483, the floor 0.1339.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 143
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe,
with the course's [[reference]] framework in place of yours. Every picture check is a range that held for 9 seeds and
for a store rounded down or up (Step 6). No run here used another GPU. One kept picture did: the learner's capture of
App B on an AMD Radeon RX 9070 XT, kept from 24 November 2026; the operating system it ran on is not recorded with it.
App B's `expected.spec` says, at its fifth picture check, that it drew the shader that wrote the normal for every
report; nothing kept with the picture records which shader drew it. It reads 0.2477 on the white ball and 0.3483 on
its top edge, and passes all 7 picture checks. It differs from the guarded shader's picture on lavapipe by 0.003 of
an 8-bit level on average, with 12 of 147,456 pixels more than 8 levels off (`renders/attribute.out`). The guarded
shader has not been run there, and App A has not been run on a hardware GPU.

Then play: App A with `--samples 16`. Watch the whole floor grow grainy, and the caustic and the shadow round it fill
with bright specks, since the paths that find the light through the glass are the rare ones. Run here
(`renders/samples16.out`): the step from one pixel to the next in the caustic's region grew from 0.0085 on average to
0.1395. Three checks fall out of their ranges, the caustic at 0.8616 among them. App B with `--seed 7`: another
set of numbers but the same pool, every region within 0.0012 of the default seed's (`renders/seeds.out`).

@box At work
A caustic thrown onto a floor, as App A's, is hard for a path tracer: a path from the floor reaches the light through
the glass only by chance. App A's 1024 paths a pixel are there for it. That is what bidirectional methods and
photon mapping are for.
@end

# Where this shows up next

- [Lesson 144](lesson:144) is low-discrepancy sequences.
