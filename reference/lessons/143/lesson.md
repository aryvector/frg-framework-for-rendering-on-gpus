lesson: 143
title: Refraction, total internal reflection and caustics
emoji: 💎
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 142, about ten minutes. A colleague's Russian roulette takes its survival chance from the
throughput, and the furnace with whiter walls comes out darker. Before you open a hint, say what a path that goes on
must be divided by.

@fixit 142a

# Before you start

@outcome
Glass in the path tracer: at every [[surface]] a path **[[reflects]]** or **refracts**, chosen at random with the **Fresnel**
probability, and bends by **Snell's law**; inside the glass, past the critical angle, it always [[reflects]]: **total
internal [[reflection]]**. Measured first, with a program in plain Vulkan: a glass cube, twice: in a uniform sky, where
correct glass is invisible and every pixel is exactly 0.6, and in a sky split at the horizon, where the cube flips the
horizon into a bright chevron. Every pixel's exact value worked out on the CPU, and the GPU's image measured against
it, with four mistakes. Then two apps of yours on your framework, checked by `RunApps`. App A hangs a glass ball over a
tiled floor: the ball gathers the light into a **caustic** in its own shadow, every pixel path traced in a compute
shader, the floor lit by multiple importance sampling. App B lies you on the floor of a pool, looking up: the sky comes
through one circle of the surface, **Snell's window**, and past its edge the surface is a mirror, the pool and its
balls found by an intersection shader and the paths ended by Russian roulette.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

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

Part 1's shader intersects the cube itself, a slab test against `[-0.5, 0.5]^3`, with no acceleration structure. That lets
the CPU follow exactly the same rays: from every pixel, both branches at every [[surface]], each weighted by its share, to
the pixel's exact expected value, and the spread one path's value has about it.

## Step 3 · Measured: the two halves {background}

Part 1's shader, `renders/shaders/shader.comp`, 256 by 128, 256 paths a pixel; each half's mean and spread taken as an
app's region checks take them; every pixel against the CPU's exact value in **noise levels**, `|GPU - exact| / (one path's spread / 16 + 0.5 / 255)`:
the distance divided by the noise a 256-path average has (16 is the square root of 256) plus half a step of 8-bit
colour; the chevron's rectangle and one pixel (`renders/measure143.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out`):

@terminal renders/make.out 1-10

@image 143-given.png Part 1's shader, 256 paths a pixel. Left: the uniform sky of 0.6; right: 0.8 above the horizon, 0.1 below.

The CPU's exact values in the uniform half were 0.6 to nine digits in every pixel (it dropped the branches lighter than
1e-12, 2.9e-09 of a pixel in all over the 32,768 pixels of both halves), and the GPU drew 153 of 255 in every pixel of
it: the cube is invisible. (The shader's 256 float additions of 0.6, over 256, store 0.60000014, 153.00004 of
255: rounded to nearest, 153; a GPU that rounds up, which the specification allows, Step 6, would write 154.
`renders/round153.py`, its output in `renders/round153.out`.) In the
split half every one of 16,384 pixels was within four noise levels of its exact value, the worst at 3.2; the chevron's
rectangle came out 0.7561 against 0.7563. All of it ran on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) with
validation layer 1.4.357 and the program's own messenger, which takes validation errors only and lets every call go
on: it reported no error (`renders/words.out`, where it writes each message, is empty).

These numbers come from one stream of random numbers, and your apps will draw others. Your apps' checks are ranges,
and Step 6 measures how far other numbers, and a GPU that rounds another way, [[move]] what they read.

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

The uniform sky sees every energy mistake and no direction mistake; the split sky sees both. At 16 paths a pixel
(case 6) the image is noisier, but the left half is exact at any count, and the chevron's rectangle, which averages 256
pixels, came out 0.7594. Eleven pixels were past four noise levels, the worst 11.2: where a branch is rare, one path that
takes it [[moves]] a 16-path average further than the bell curve the noise levels assume.

## Step 5 · Two apps: a glass ball, and Snell's window {background}

Steps 1 to 4 measured glass on a cube, with a program in plain Vulkan. Now two apps of yours, on your framework: one
where glass bends light into a picture of its own, and one where total internal [[reflection]] is the picture.

**App A, a glass ball and its caustic.** A glass ball, index 1.5, hangs a little above a tiled floor, lit by a ball of
light up and to the left; above it all, a dim sky. Every pixel is path traced in a compute shader, 1024 paths a pixel,
512 by 384, the ball, the floor and the light worked out in the shader, as Part 1's cube was. Three things to look at:

- **The caustic.** The ball is a lens: the light that passes through it is bent twice and gathered into a bright patch
  on the floor, in the middle of the ball's own shadow.
- **The glass itself.** Through the ball the floor behind it shows bent and upside down; on its top, the light,
  [[reflected]] with Schlick's F from [Lesson 38](lesson:38#step-2) (Step 2 there), F0 = ((n - 1) / (n + 1))^2 = 0.04; at
  its bottom, light that was [[reflected]] inside it.
- **The floor**, lit two ways and weighed by the balance heuristic, as [Lesson 141](lesson:141#step-14)'s App A did it
  (Step 14 there): a point chosen on the light, and the floor's own cosine-weighted direction. The glass stands in the
  way of every point on the light seen from the caustic, so the caustic is found by the floor's own directions alone.

@figure lens

**App B, Snell's window.** You lie on the floor of a pool, 3 metres deep and 8 across, and look up. A ray from under
the water leaves for the air only if it meets the [[surface]] at less than `asin(1 / 1.33)` = 48.8 degrees, and bends
away from the normal as it goes, to skim the water at 48.8: the whole sky is squeezed into one bright circle of the
[[surface]]. Past the circle's edge no refracted ray exists, and the [[surface]] is a mirror that shows the pool and its balls
upside down. 512 by 288, 128 paths a pixel, with a ray tracing pipeline:

- **Intersection shaders**, from [Lesson 122](lesson:122#step-10) (Step 10 there): nothing here is made of triangles.
  The bottom level holds five boxes: the pool's own, which every ray starts inside and leaves by one of its faces, and
  one round each of four balls. One intersection shader finds the face a ray leaves the pool by, or the point it meets
  a ball at, and reports it with a hit kind that says what was met.
- **Russian roulette**, from [Lesson 142](lesson:142#step-13) (Step 13 there): the pool is lit only by the sky through
  the window, and that light goes round the tiles and the mirror many times before it reaches the eye. After three
  sure bounces a path goes on with the chance of its throughput's largest channel, at most 0.95, and is divided by it.
- At the [[surface]], this lesson's exact Fresnel (Step 1), which rises fast towards the critical angle and darkens the
  window's rim.

@figure window

@image 143-reference-a.png,143-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 384, the glass ball, its caustic and its shadow; App B, 512 by 288, Snell's window from the bottom of a pool, the mirror past its edge showing the pool upside down.

What the two pictures hold, from the finished apps' runs (`renders/appvariants.out`, the first two runs):

- **App A.** The caustic's middle reads 0.9342: brighter than the lit floor round the ball, 0.5256, though it lies in
  the ball's shadow, where the floor next to it reads 0.0626. The light's [[reflection]] on top of the ball reads 0.6821,
  and the light [[reflected]] inside it, at its bottom, 0.1743.
- **App B.** The sky straight up reads 0.6747, and just inside the window's edge 0.6117, darker as F rises; past the
  edge, the mirror shows the pool's walls upside down, 0.1617, and the orange ball that floats under the [[surface]]
  beside its own [[reflection]]. The sun's glow sits where the bent
  rays find it, 0.6733. The floor, lit only through the window by many bounces, reads 0.1339.

## Step 6 · Measured: other seeds {background}

Your shaders will draw other numbers than the finished apps' shaders did. Both apps take a `--seed`, mixed into every
pixel's random numbers. Each finished app, built once against the reference framework and run as `RunApps` runs it
with the seeds 1 to 8 and with its default, 143, each region check read as `RunApps` reads it; then with its default
seed and every value stored already rounded down to an 8-bit level, and rounded up, since the specification says a GPU
"should round to nearest", not that it must (`renders/seeds.sh`; every run is in `renders/seeds.out`, each value with
its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 13-15

Over the 9 runs of App A every region stayed inside its range: the lit floor from 0.5248 to 0.5268 (0.50 to 0.555),
the caustic from 0.9331 to 0.9352 (0.90 to 0.97), the light's [[reflection]] from 0.6748 to 0.6829 (0.62 to 0.74), the
shadow from 0.0612 to 0.0629 (at most 0.10), the light [[reflected]] inside the ball from 0.1685 to 0.1748 (0.14 to 0.21).
App B's too: the sky straight up from 0.6746 to 0.6750 (0.64 to 0.71), the window's edge from 0.6116 to 0.6128 (0.58
to 0.64), the mirror from 0.1609 to 0.1624 (0.135 to 0.19), the sun from 0.6728 to 0.6733 (0.64 to 0.71), the white
ball from 0.2462 to 0.2477 (0.243 to 0.255), the ball's top edge from 0.3464 to 0.3504 (0.32 to 0.38), the floor from
0.1314 to 0.1340 (0.117 to 0.15). Rounded down or up, every
mean [[moved]] by at most 0.0021, about half an 8-bit level, and every check passed (lines 11, 12, 23 and 24 of
`renders/seeds.out`).

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). App A has five picture checks and no
shader method check; App B has one shader method check and seven picture checks. In App A, "the floor" is the lit tile
of the first check, "the caustic" the second, "the [[reflection]]" the light seen on top of the ball, the third, "the
shadow" the fourth, "inside" the light [[reflected]] inside the ball, the fifth. In App B, "the sky" is the first picture
check, "the edge" the second, "the mirror" the third, "the sun" the fourth, "the ball" the white ball's lower half, the
fifth, "the top" the white ball's top edge, the sixth, "the floor" the seventh.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 143 | the index ratio upside down: 1.5 going in, 1 / 1.5 coming out | stage 5, 1 of 5 | the caustic 0.1444, the [[reflection]] 0.9905 |
| a02 | 143 | inside the glass, the outward normal used, not turned round | stage 5, 2 of 5 | the caustic 0.0849, inside 0.8185 |
| a03 | 143 | the refracted direction with `eta cos(i) + cos(t)`, not minus | stage 5, 2 of 5 | the caustic 0.1077, inside 0.0167 |
| a04 | 143 | the path weighted by F or 1 - F as well as chosen with it | stage 5, 3 of 5 | the [[reflection]] 0.2706, inside 0.0573 |
| a05 | 143 | a path ended at total internal [[reflection]] | passes, 5 of 5 | every check's value within 0.0001 |
| a06 | 143 | the refracted ray started on the near side of the [[surface]], not past it | passes, 5 of 5 | every check's value within 0.0001 |
| a07 | 38 | Fresnel ignored: F 0 wherever a refracted ray exists | stage 5, 3 of 5 | the [[reflection]] 0.2844, inside 0.0647 |
| a08 | 38 | F0 as (n - 1) / (n + 1), 0.2, not its square | stage 5, 2 of 5 | the caustic 0.8605, the [[reflection]] 0.9585, inside 0.2628 |
| a09 | 38 | Schlick's F coming out taken at the angle on the glass side, i, not t | passes, 5 of 5 | inside 0.1688 |
| a10 | 38 | Schlick's power 2 in place of 5 | stage 5, 3 of 5 | the [[reflection]] 0.9575, inside 0.3556 |
| a11 | 141 | MIS left out: both ways counted in full, each over its own pdf | stage 5, 3 of 5 | the floor 0.7580, the [[reflection]] 0.7574 |
| a12 | 141 | MIS: the point on the light over its own pdf alone | stage 5, 4 of 5 | the floor 0.5819 |
| a13 | 141 | MIS: the floor's direction that meets the light counted in full | stage 5, 3 of 5 | the floor 0.7263, the [[reflection]] 0.7479 |
| a14 | 141 | MIS: the point on the light left out | stage 5, 3 of 5 | the floor 0.1642, the [[reflection]] 0.5909 |
| a15 | 141 | MIS: the floor's direction that meets the light left out | stage 5, 4 of 5 | the floor 0.4604 |
| a16 | 141 | MIS: a light met through the glass weighed as if met from the floor | stage 5, 3 of 5 | the caustic 0.6354, inside 0.1046 |
| a17 | 141 | the point on the light: the glass ball not tested in the way | stage 5, 4 of 5 | the shadow 0.2886 |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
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
| b20 | 143 | the normal written for every report, also for one the ray's range refuses | stage 5, 5 of 7 | the ball 0.1686, the top 0.2997 |

What they show, in short:

- **The ball as a lens (a01 to a03, a16).** Upside down, the ratio makes the ball spread the light out instead of
  gathering it, and turns its outer ring into a mirror going in: no caustic. The outward normal inside gets the far
  side's `cos(i)` and every direction from it wrong; the plus sign bends every refracted ray the wrong way. A light met
  right after the glass, weighed as if the floor had found it straight, keeps only the share `pdfFloor / (pdfFloor +
  pdfLight)`; the rest belongs to the point on the light, which the glass blocks, so that share is lost and the caustic
  dims.
- **A sphere never [[reflects]] totally (a05).** A ray that enters a sphere meets its far side at the angle it was bent to,
  which is below 41.8 degrees: no path in App A ever meets total internal [[reflection]], and ending it changes nothing
  any check reads. App B is where it matters (b02). The rule stays, checked only by reading it in App A.
- **The nudge inside (a06).** Started on the near side, the next ray inside the glass still looks for the ball's far
  side, the farther root, and finds it: nothing changed. A rule all the same, checked only by reading it.
- **Fresnel, Lesson 38's (a07 to a10).** With F 0 the light's [[reflection]] vanishes from the ball's top and the light
  [[reflected]] inside it from its bottom. F0 not squared, or Schlick's power 2, [[reflects]] far too much. Weighted as well as
  chosen (a04), every [[reflection]] counts `F^2`, not F. Coming out, Schlick's F at the glass side's angle (a09) is a
  little smaller than at the air side's; inside [[moved]] from 0.1743 to 0.1688, inside its range: the ball's inner
  [[reflections]] are too faint for a check to tell. The air side's angle follows from Lesson 38's F0, a material in air
  (Step 2 there), not from its Step 3; checked only by reading it.
- **MIS (a11 to a17).** Both counted in full, the light is counted twice on the lit floor. Either way left out, its share
  is missing: the point on the light carries most of the floor's light, the floor's own directions the rest
  (0.4604 without them). The light's [[reflection]] on the ball [[moves]] with the floor too: the
  ball shows the floor through and round it. Not tested against the glass, a point on the light counts the light straight through the ball, and the
  shadow fills in (a17).
- **Snell's window (b01 to b07).** Upside down, nothing [[reflects]] totally: the mirror is sky. Ended at total internal
  [[reflection]], the mirror is black, as in the right-hand picture below. Glass's index makes the window smaller, 41.8
  degrees, and its edge region falls into the mirror. F ignored brightens the window's edge, weighted as well as chosen
  darkens it. Schlick's F (b06) [[moved]] the edge from 0.6117 to 0.6086, inside its range: Schlick's curve is close to the
  exact one for water, and the exact one is the rule here; checked only by reading it. The sky looked up along the ray
  under water (b07) puts the sun where it is not.
- **The intersection shader (b08 to b14, b20).** Without a report nothing is ever hit, and stage 3 sees it. The farther root
  puts each ball's point on its far side, with a normal that faces away from the ray; a normal not of length 1 makes
  every bounce from a ball wrong; boxes too small cut the balls off. That shows at a ball's edge: with boxes 60% of the
  balls the top edge reads 0.1413, the wall behind showing through, and from 0.1391 to 0.1434 over 9 seeds and both
  roundings (`renders/b11seeds.out`). The ball's lower half alone, 0.2411, would not do: rounded up, it reads 0.2431,
  inside its range. The pool reported at its near planes gives distances behind the ray, which the report
  refuses, so no ray ever meets a face of the pool: no path reaches the [[surface]], and no light comes in; its normal along the ray sends every bounce out of the pool; the [[surface]] given the
  floor's kind is a tiled ceiling, and no light comes in at all. The normal written for every report (b20) leaves the
  white ball too dark here, 0.1686: lavapipe handed the closest hit a normal from a report that was refused (Step 16).
  An AMD Radeon RX 9070 XT drew that same shader as the guarded one draws here, 0.2477 (`renders/attribute.out`).
- **The roulette (b15 to b19).** As in Lesson 142: not divided, or stopped after three bounces, the deep light is too
  dim; divided by the chance of ending, it never settles; the wrong way round, a path with a small chance almost
  always goes on and is divided by that small chance, so the dim paths' light is multiplied many times. With the
  chance taken from the throughput, sure bounces change little here (b19), as in Lesson 142's App A: most first
  bounces are off tiles or balls, whose largest channel is 0.85 to 0.95 (the tiles' 0.88, the README's colours), and
  the water takes least of blue, the tiles' largest (`kAbsorb` 0.04 a unit), so the first chances are mostly high;
  only the grout keeps at most 0.26. That reason is worked out from the README's numbers, not measured; the rule is
  checked only by reading it.

@image 143-a16-glass-weighed.png,143-b02-tir-ends.png Left: App A with a light met through the glass weighed as if met from the floor (run a16): the caustic dims. Right: App B with every path ended at total internal [[reflection]] (run b02): everything past the window's edge is black, and the upper half of the walls with it, since it was the mirror.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and seven {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/143a/Source/` (new) | `main.cpp`, `GlassBall.hpp`, `GlassBall.cpp`, `Shaders/glass.comp` | 9 to 13 |
| `Apps/143b/Source/` (new) | `main.cpp`, `SnellsWindow.hpp`, `SnellsWindow.cpp`, `Shaders/paths.rgen`, `Shaders/nothing.rmiss`, `Shaders/shapes.rint`, `Shaders/shapes.rchit` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant: the set, the push
constants and the scene's numbers are the contract between the shaders and the app, and the numbers the checks read
the picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 38](lesson:38) (Schlick's Fresnel: F0 from the index, and the angle it is taken at) and
  [Lesson 141](lesson:141) (multiple importance sampling: at the floor, a point on the light and the floor's own
  direction, each over the sum of both pdfs).
- App B uses [Lesson 122](lesson:122) (intersection shaders: boxes in the bottom level, and a shader that finds the
  shape inside each and reports it) and [Lesson 142](lesson:142) (Russian roulette after three sure bounces).

Both draw their random numbers with [Lesson 139](lesson:139)'s PCG, ported to GLSL. `RunApps 143` runs both apps, App A
and then App B, each through the five stages; `RunApps 143a` runs only App A. Run `RunApps.bat 143a` (Linux:
`./RunApps.sh 143a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can dispatch {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `GlassBall.hpp` and `GlassBall.cpp`. The class
`Apps::GlassBall` declares two options of its own, `--samples` (paths a pixel, 1024) and `--seed` (mixed into every
pixel's random numbers, 143); makes a device that can dispatch compute work; and each frame clears the whole target to
one dark grey and leaves it in the layout the framework expects. A device that cannot be made comes back from `Setup`
as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The samples decide the work of a frame; the seed decides which random numbers are drawn (Step 6).
3. **A device that can dispatch.** The ball, the floor and the light are worked out in the shader, so the device
   needs nothing for ray tracing: a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with
   `ComputeOperations()`, made into the device by `CreateDevice` inside one step of `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11), which logs the step if it fails.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 10 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `GlassBall.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::GlassBall`.
2. `GlassBall.hpp`: the class `GlassBall`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members: `samples_` of `1024u`
   and `seed_` of `143u`.
3. `GlassBall.cpp`: the constructor passes the name `"GlassBall"` and a one-line brief to
   `App`, then calls `AddOption()` twice: `"samples"` and `"seed"`, each into its member, each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `0.1f` in red, green and blue and
   `1.f` in alpha, over its one level and one layer.
7. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::GlassBall`, derived from `FRG::Framework::App`, in `Source/GlassBall.hpp` and `Source/GlassBall.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 1024 and `seed` 143 | the checks run with the defaults, and their ranges were measured with them. The seed's default is not checked: all 9 seeds tried passed (Step 6).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame. One `Submit`: a second is refused, InvalidArgument "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`, `Submit`'s "What must hold"). Checked here only by reading it.

@checks Stage 3 has no shader method checks for App A, whose spec names no shader. Stage 5 reads the grey: no check
passes until Step 11.

@hint
The sample in `Framework/App.hpp`'s comment is the shape of the class. `AddOption` takes the option's name without its
dashes, a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::GlassBall>(argc, argv)

GlassBall(): App("GlassBall", "A glass ball, its caustic and ...")
    AddOption("samples", "Paths a pixel", samples_)                   1024
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)  143

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, (0.1, 0.1, 0.1, 1),
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build and run. Stage 3 has nothing to check for App A; stage 5 reads Step 9's dark grey, 0.1020 in every region: 0 of 5.

## Step 10 · The picture, the pipeline, and what each ray meets {think}

@job
Everything a frame needs, and the shader in its first form. `MakePicture`: `--samples 0` refused with
`InvalidArgument`; an image of the target's size, `R8G8B8A8_UNORM`, that the shader writes and the frame blits onto the
target. `MakePipeline`: a set with the picture at binding 0, the groups for the target's size, and a compute pipeline
from `Shaders/glass.comp` with 8 bytes of push constants. Each frame: the picture to `GENERAL`, the dispatch, the
picture blitted onto the target. The shader starts with the README's lines and constants; for now it sends one ray
through each pixel's centre and draws flat what the ray meets first: the light, the floor's tile at a quarter of its
colour, the ball a dark grey, or the sky.

@idea
1. **A picture of its own.** With `--window` the target is a swapchain image, which has no storage usage
   ([Lesson 37](lesson:37#step-16), Step 16), so a compute shader cannot write it: the shader writes an image of the
   app's own, which the frame blits onto the target, pixel for pixel. The blit works either way.
2. **A set and a pipeline.** The set layout says the shader reads one storage image at binding 0; the pipeline is the
   shader with that [[layout]] and the 8 bytes of `Push`, the samples and the seed, recorded each frame with
   `vkCmdPushConstants`. The groups: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the picture up to
   whole groups of 8 by 8, and `ValidateDispatch` (Step 11 there) checks them against the device's limits, a list of
   problems, empty when the dispatch is allowed.
3. **What a ray meets, worked out.** Two spheres' quadratics and one plane: the ball's nearer root, the
   floor's `-o.y / d.y` for a ray going down, the light's nearer root, and the nearest of the three wins. Inside the
   glass only the ball's far side, its farther root, can be met: the floor and the light are outside it. No
   acceleration structure: as Part 1's cube, the scene is small enough to test every ray against all of it.
4. **The camera.** Forward from the eye to the point it looks at, right across it and up, each of length 1; a pixel's
   ray is forward plus its place on the screen along right and up, made of length 1, so the picture is a square-pixelled
   [[view]] whatever its size. For now the ray goes through the pixel's centre: Step 11's paths pick a random point in it.
5. **The tools, from earlier lessons.** `ImageBuilder` ([Lesson 26](lesson:26#step-16), Steps 16 and 19 there): its
   setters, then `Build`, a result holding the `Image`. `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-11),
   Step 11; `Build` at Step 14), a result holding the set layout; `DescriptorAllocatorBuilder` and its `Allocate`
   (Steps 17 and 18 there), a result holding the allocator, then one holding the `VkDescriptorSet`.
   `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Steps 11 and 13 there): its writes, then `Update`, which
   returns nothing. `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-12), Steps 12 and 13 there), declared in
   `Pipelines/GraphicsPipelineBuilder.hpp`: its setters, then `Build`, a result holding the `Pipeline`.

@plan
1. `GlassBall.hpp`: the includes for the set layout, the compute pipeline, the pipeline and the image; a public struct
   `Push` of two `uint32_t`, `samples` and `seed`; private `MakePicture()` and `MakePipeline()`, each returning a result;
   members: an optional image `picture_`, an optional set layout `setLayout_`, an optional descriptor allocator
   `sets_`, a `VkDescriptorSet` `set_`, an optional pipeline `glass_` and a `DispatchSize` `groups_`.
2. `GlassBall.cpp`: in an unnamed namespace, `kGroup` of `8u`, and a `static_assert` that `Push` is 8 bytes. `Setup`:
   two more steps, `"picture"` and `"pipeline"`.
3. `MakePicture`: if `samples_` is `0u`, return `Failed()` with `ErrorCode::InvalidArgument`; build the picture with
   `ImageBuilder`: the target's extent, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, into `picture_`.
4. `MakePipeline`: the set layout, binding 0 a `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` for `VK_SHADER_STAGE_COMPUTE_BIT`;
   an allocator of one set and one storage image; the set; `DescriptorWriter` writes the picture's view at binding 0
   in `VK_IMAGE_LAYOUT_GENERAL`. Each failure, returned.
5. `groups_` from `DispatchFor()` of the target's width and height and 1, in groups of `kGroup` by `kGroup`; if
   `ValidateDispatch()` of the groups, the local size and the limits from `QueryComputeLimits()` of
   the device's physical handle gives any problem, return `NotSupported` with the first. Log the
   groups and the samples.
6. Return `ComputePipelineBuilder` with `ShaderPath()` of `"Shaders/glass.comp"`, the set layout and a push-constant
   range for the compute stage, 0 to the size of `Push`, built into `glass_`.
7. `ExecuteIteration`, in place of the clear: the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the set; push `samples_` and `seed_`; `vkCmdDispatch()` of the
   groups; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
8. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the
   whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
9. `Shaders/glass.comp`: the README's lines and constants down to the floor's and the sky's, without `kGlass` and
   `kF0` (Steps 12 and 13); the four kinds `Trace()` returns, `kNothing`, `kFloor`, `kBall` and `kLight`. `Sphere()`: given an
   origin, a direction of length 1, a centre, a radius and whether the ray is inside, the nearer root, or the farther
   from inside, if it is ahead of the ray; -1 otherwise. `Trace()`: the ball first; inside, only the ball; else the floor
   for a ray going down and the light, the nearest kept, with how far through an `out` parameter. `Tile()`: the
   tile's colour at a point.
10. `main`: the pixel, returning if it is outside the picture; forward, right, up and the aspect; the ray through the
   pixel's centre; `Trace()` from `kEye`; the light's `kLightLight`, a quarter of the tile's colour, `0.1` for the ball
   or `kSky`; stored as `1.0` minus `exp()` of minus it, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, usage storage and transfer source, the target's size; written in `GENERAL`, then `TRANSFER_SRC_OPTIMAL` for the blit | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way.
binding 0 a storage image for the compute stage; 8 bytes of push constants, samples then seed | the README's contract: the shader declares the same. Checked here only by reading it: no run here left them out.
the groups from `DispatchFor` of the target's size in 8 by 8, checked by `ValidateDispatch` | 512 and 384 are multiples of 8, so every pixel has its invocation; a size that is not still is, rounded up, and the shader's own test returns the ones outside.
`--samples 0` refused with `InvalidArgument` | the shader divides the paths' sum by `samples`. Checked only by reading it.
== The shader
the README's first lines and constants | every check's region is where these numbers put the ball, its caustic and its shadow; other numbers move them.
`Sphere`: `b = (o - c).d`, `disc = b^2 - (|o - c|^2 - r^2)`; no hit for `disc` below 0; the nearer root `-b - sqrt(disc)`, or from inside the farther `-b + sqrt(disc)`; no hit unless it is above 0 | the quadratic of Lesson 122, Step 10, with a direction of length 1, so `a` is 1. From inside the nearer root is behind the ray. Checked here only by reading it: no run here changed it.
`Trace`: from inside the glass, the ball alone; else the nearest of the ball, the floor (only for `d.y` below 0, at `-o.y / d.y`) and the light | the floor is outside the glass and the light outside both: a ray inside meets nothing but the glass's far side. Checked here only by reading it: no run here changed it.
the camera: forward `normalize(kLookAt - kEye)`, right `normalize(cross(forward, (0, 1, 0)))`, up `cross(right, forward)`; the direction `normalize(forward + screen.x aspect kTanHalf right - screen.y kTanHalf up)` | the README's camera: the checks' regions are where it sees things. `screen.y` is turned round because the picture's rows go down. Checked here only by reading it: no run here changed it.
the tile: `floor(p.xz / kTile)`, `kTileA` where the two add up to an even number, `kTileB` where odd | the check "The floor in the light" reads one tile, and its range was measured on that tile's colour. Checked here only by reading it: no run here swapped the colours.

@checks

@hint
Lesson 142's App B made its picture, its set and its compute pipeline the same way, with a dispatch a band. GLSL's
`sqrt`, `dot`, `normalize` and `cross` work on `vec3` at once. The trap: from inside the glass the nearer root is
behind the ray; the farther is where it leaves.

@pseudo
MakePicture: samples_ == 0: Failed(InvalidArgument)
    ImageBuilder: target's extent, R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC
MakePipeline: layout { 0: storage image, compute }; allocator; set
    write the picture's view at 0, GENERAL
    groups_ = DispatchFor({w, h, 1}, {8, 8, 1}); ValidateDispatch -> any
        problem: Failed(NotSupported, first)
    ComputePipelineBuilder: "Shaders/glass.comp", the layout, push 8 bytes
frame: picture UNDEFINED -> GENERAL; bind, set, push {samples_, seed_}
    dispatch groups_; picture -> TRANSFER_SRC
    target UNDEFINED -> TRANSFER_DST; blit, nearest; target -> final

glass.comp:
Sphere(o, d, c, r, inside): b = dot(o - c, d)
    disc = b * b - (dot(o - c, o - c) - r * r); disc < 0: -1
    t = inside ? -b + sqrt(disc) : -b - sqrt(disc); t > 0 ? t : -1
Trace(o, d, inside, out t): the ball; inside: it alone
    d.y < 0: the floor at -o.y / d.y if nearer
    the light (outside) if nearer; return what, t
main: pixel; outside: return
    forward, right, up, aspect; d through the pixel's centre
    what = Trace(kEye, d, false, t)
    shown = light: kLightLight; floor: 0.25 * Tile(p); ball: 0.1; else kSky
    store 1 - exp(-shown), alpha 1

@mine

@seen Every stage runs now: the ball a dark grey disc, the floor's tiles flat at a quarter of their colours all the way to the top of the picture, where the far tiles run together; the light is above the picture. 0 of 5: the lit floor reads 0.1752, a flat tile, where Step 11's light belongs.

## Step 11 · The floor, lit two ways: multiple importance sampling {think}

@job
`glass.comp` again: paths. Each pixel draws its own stream of random numbers, Lesson 139's PCG; `samples` paths, each
from the eye through a random point of the pixel, at most `kMostSurfaces` [[surfaces]]. A path that meets nothing brings
back the sky, one that meets the light brings back its light and ends. At the floor the light is found two ways, a point
chosen on the light (counted only if the glass ball is not in the way) and the floor's own cosine-weighted direction,
each weighed by the balance heuristic. The ball is black for now: a path that meets it ends. The pixel is the paths'
average.

@idea
1. **Lesson 139's numbers.** Lesson 139's `PcgHash`, `NextUint`, `NextFloat` and `PixelRng`
   ([Lesson 139](lesson:139#step-10), Steps 8 to 10 there), ported to GLSL, the state a `uint` passed `inout` (the
   README names them, without their bodies): each pixel its own stream, seeded from its place and the seed.
   `PixelRng` is `PcgHash()` of the pixel's index, `y * width + x`, XOR `PcgHash()` of its last argument.
2. **A point on the light.** Uniform over the light ball's area: `z = 1 - 2u`, an angle `2 pi u'`, the point at the
   radius along that direction from the centre. Its pdf per unit of solid angle seen from the floor is
   `d^2 / (cos(theta') 4 pi r^2)` ([Lesson 140](lesson:140#step-2), Step 2): the area's pdf, `1 / (4 pi r^2)`, turned
   into solid angle. A point on the light's far side, `cos(theta')` 0 or below, brings nothing.
3. **The glass in the way.** A point on the light counts only if nothing stands between: the ray from the floor towards
   it is tested against the glass ball, and a hit nearer than the light means nothing. That is the ball's shadow. The
   light that comes through the glass is not lost: Step 12's floor directions find it.
4. **The floor's own direction.** Cosine-weighted about the normal, as [Lesson 141](lesson:141#step-17)'s App B drew
   them (Step 17 there): pdf `cos(theta) / pi`, and for a matte floor, `f = albedo / pi`, so the throughput is simply
   times the albedo. The path goes on along it.
5. **Both, weighed.** Each way's light over the sum of both pdfs at its own direction, the balance heuristic
   ([Lesson 141](lesson:141#step-14), Step 14): the point on the light gives `albedo / pi x L x cos(theta) /
   (pdfLight + pdfFloor)`; the floor's direction, when it meets the light, `throughput x L x pdfFloor / (pdfFloor +
   pdfLight)`, with `pdfLight` worked out at the point it met. A light met straight from the camera, which no point on
   the light could have found, counts in full: the flag `sharp` says so.

@figure lens

@plan
1. `glass.comp`: `kNudge` and `kMostSurfaces`, as the README; Lesson 139's `PcgHash()`,
   `NextUint()`, `NextFloat()` and `PixelRng()`, ported to GLSL; `AboutNormal()`, Duff and others' basis.
2. `PdfLight()`: given a squared distance and the cosine at the light, 0 if the cosine is 0 or below, else the squared
   distance over the cosine times 4 pi `kLightRadius` squared.
3. `FromLight()`: given the floor's point, its normal, its albedo and the stream: a point uniform on the light; its
   squared distance and direction; the two cosines, nothing if either is 0 or below; `Sphere()` of the glass ball from
   the point plus `kNudge` along the normal, nothing if it is met nearer than the light; otherwise the albedo over pi
   times `kLightLight` times the cosine, over the sum of `PdfLight()` and the cosine over pi.
4. `main`, in place of the one ray: the stream from `PixelRng()` of the pixel, the width and `PcgHash()` of the seed;
   for each of `samples` paths, the ray through a random point of the pixel from `kEye`; radiance 0, throughput 1,
   `inside` false, `sharp` true, `pdfFloor` 0.
5. Up to `kMostSurfaces` times: `Trace()`. Nothing: add the throughput times `kSky`, and stop. The light: add the
   throughput times `kLightLight`, in full if `sharp`, else times `pdfFloor` over the sum of `pdfFloor` and
   `PdfLight()` of the squared distance and the cosine at the point met; stop.
6. The floor: the normal (0, 1, 0), the albedo `Tile()`; add the throughput times `FromLight()`; a cosine-weighted
   direction, `pdfFloor` its cosine over pi, the throughput times the albedo, the next ray from the point plus `kNudge`
   along the normal, `sharp` false; go on.
7. The ball: stop, for now. After the path, add its radiance to the sum; the pixel is the sum over `samples`, stored as
   `1.0` minus `exp()` of minus it.

@rules
the point on the light uniform over its whole area; nothing from a point whose `cos(theta')` is 0 or below; `pdfLight = d^2 / (cos(theta') 4 pi r^2)` | a uniform point's pdf over the area, turned into solid angle (Lesson 140, Step 2); the points on the far side are part of the area, and bring 0.
the glass ball tested between the floor and the point on the light; nothing if it is met nearer | measured with no test: the shadow came out 0.2886, "The ball casts a shadow round its caustic" failing (Step 7, run a17).
the point on the light: `albedo / pi x L x cos(theta) / (pdfLight + pdfFloor)` | the balance heuristic. Over its own pdf alone, the lit floor came out 0.5819, "The floor in the light" failing (run a12); left out, 0.1642 (run a14).
the floor's direction that meets the light: `throughput x L x pdfFloor / (pdfFloor + pdfLight)`, `pdfLight` at the point it met | counted in full, the lit floor came out 0.7263 (run a13); left out, 0.4604 (run a15); both counted in full, 0.7580 (run a11).
a light met straight from the camera, `sharp`, counts in full | no point on the light could have found it: its whole share belongs to this way. Checked here only by reading it: no run here changed it.
the floor's direction cosine-weighted, `pdfFloor = cos / pi`, the throughput times the albedo | `f cos / pdf` for a matte floor is its albedo (Lesson 141, Step 17). Checked here only by reading it: no run here changed it.
each pixel's stream `PixelRng(x, y, width, PcgHash(seed))` | any good stream gives the same checks: 9 seeds passed every check (Step 6).

@checks

@hint
Lesson 142's App A had the same point on a light ball and the same `PdfLight`; its glossy walls are a matte floor
here, so the lobe's pdf is `cos / pi`. The trap: the floor's direction that meets the light needs `pdfLight` of the
point it met, worked out from how far it went and the light's normal there, `normalize(p - kLightAt)`.

@pseudo
PdfLight(d2, cosL) = cosL <= 0 ? 0 : d2 / (cosL * 4 pi kLightRadius^2)
FromLight(p, n, albedo, rng):
    z = 1 - 2 u; phi = 2 pi u'; s = sqrt(1 - z^2); o = (s cos, z, s sin)
    q = kLightAt + kLightRadius * o; d2 = |q - p|^2; w = (q - p) / sqrt(d2)
    cosT = dot(n, w); cosL = dot(o, -w); either <= 0: 0
    Sphere(p + n * kNudge, w, the ball) met and t^2 < d2: 0
    return albedo / pi * L * cosT / (PdfLight(d2, cosL) + cosT / pi)
main: rng = PixelRng(x, y, width, PcgHash(push.seed))
    each of samples paths: d through (pixel + (u, u')); o = kEye
        radiance 0; throughput 1; inside false; sharp true; pdfFloor 0
        up to kMostSurfaces:
            what = Trace(o, d, inside, t); none: += tp * kSky; stop
            light: += tp * L * (sharp ? 1 : pdfFloor / (pdfFloor + pdfL))
                   stop
            floor: += tp * FromLight(p, (0, 1, 0), Tile(p), rng)
                   d = cosine-weighted; pdfFloor = cos / pi; tp *= Tile(p)
                   o = p + n * kNudge; sharp = false
            ball: stop                                       (Step 12)
    store 1 - exp(-(sum / samples))

@mine

@seen The floor is lit now, the light's glow fading towards the far floor, and the ball a black disc over its shadow. 2 of 5: the ball is black, so the caustic's own patch, in its shadow, reads 0.0344 where Step 12 will light it: no light gets through a black ball.

## Step 12 · Snell's law: the glass bends the light {think}

@job
`glass.comp` again: at the ball a path no longer ends. It finds the normal on its own side of the glass, the index
ratio and, by Snell's law, whether a refracted ray exists. Where none does it [[reflects]], total internal [[reflection]];
everywhere else, for now, it refracts, and goes on inside the glass or out of it. A light met right after the glass
counts in full.

@idea
1. **The normal on the ray's side.** The ball's outward normal at the point, `(p - kBallAt) / kBallRadius`, faces the
   ray only from outside; inside, it is turned round. Step 1's formulas want the normal on the incoming side and a
   positive `cos(i) = -d.n`.
2. **The ratio.** `eta` is the index on the incoming side over the far side's (Step 1): 1 / 1.5 going in, 1.5 coming
   out. The flag `inside` says which.
3. **Snell's law.** `sin^2(t) = eta^2 (1 - cos^2(i))`: at 1 or more no refracted ray exists, and the [[surface]] [[reflects]]
   everything, F 1. Otherwise `cos(t)` is the square root of one less it, and the direction is
   `eta d + (eta cos(i) - cos(t)) n`, made of length 1 (Step 1).
4. **Off the [[surface]], on the side it goes to.** A [[reflected]] ray starts just outside the [[surface]] it leaves, along
   `n`; a refracted one just past it, against `n`, and the path is now on the other side. A sphere never [[reflects]]
   totally to a ray that entered it (Step 7, run a05), but the rule is the glass's, not the ball's.
5. **Through the glass, counted in full.** A path that reaches the light right after the glass could have been found by
   nothing else, since a point on the light seen through the glass is blocked: so the glass sets `sharp`. This is the
   caustic.

@figure surface

@plan
1. `glass.comp`: `kGlass` of `1.5`, as the README.
2. In `main`, in place of the ball's stop: the outward normal, turned round if `inside`; cos(i) the dot product of
   the direction and that normal, negated; `eta` `kGlass` if `inside`, else its inverse; sin^2(t).
3. cos(t) 0 and F `1.0`; if sin^2(t) is below `1.0`: cos(t) the `sqrt()` of one less it, and F `0.0` for now.
4. A new number below F: the direction plus two cos(i) times the normal, the next ray from the point plus `kNudge`
   times the normal. Otherwise: the refracted direction, made of length 1 with `normalize()`, the next ray from the
   point less `kNudge` times the normal, and `inside` turned round.
5. Either way, `sharp` true.

@rules
the normal on the ray's side: the outward normal, turned round inside the glass; `cos(i) = -d.n` | Step 1's formulas want it. Measured with the outward normal inside: the caustic 0.0849, inside 0.8185, three checks failing (Step 7, run a02).
`eta` 1 / 1.5 going in, 1.5 coming out | the index on the incoming side over the far side's. Upside down, the ball spreads the light: the caustic 0.1444, four checks failing (run a01).
no refracted ray where `sin^2(t)` is 1 or more: F 1, [[reflect]] | total internal [[reflection]] (Step 1). A sphere never meets it from inside: ended there, every value stayed within 0.0001 (run a05). Checked here only by reading it; App B's mirror checks it (run b02).
the refracted direction `eta d + (eta cos(i) - cos(t)) n`, of length 1 | Snell's direction (Step 1). With a plus: the caustic 0.1077 (run a03).
the [[reflected]] ray from `p + kNudge n`, the refracted from `p - kNudge n`, `inside` turned round | on the side it goes to. Started on the near side, the next ray inside still finds the far root: every value within 0.0001 (run a06). Checked only by reading it.
after the glass, `sharp` true: a light met counts in full | weighed as if met from the floor: the caustic 0.6354, two checks failing (run a16).
for now F 0 wherever a refracted ray exists | a stand-in until Step 13: every path refracts unless it must [[reflect]].

@checks

@hint
Part 1's shader does the same at the cube, with the cube's normal in place of the ball's. The trap: `eta` and the
normal both depend on `inside`, and both must turn together.

@pseudo
glass: out = (p - kBallAt) / kBallRadius; n = inside ? -out : out
    cosi = -dot(d, n); eta = inside ? kGlass : 1 / kGlass
    sint2 = eta * eta * (1 - cosi * cosi)
    cost = 0; F = 1
    sint2 < 1: cost = sqrt(1 - sint2); F = 0                    (Step 13)
    NextFloat(rng) < F: d = d + 2 cosi n; o = p + n * kNudge
    else: d = normalize(eta d + (eta cosi - cost) n); o = p - n * kNudge
          inside = !inside
    sharp = true

@mine

@seen The ball is glass: the tiles behind it bent and upside down, and the caustic lit in its shadow, 0.9502 as run a07 measured it (`renders/appvariants.out`). 3 of 5: no light is [[reflected]] yet, so the light's [[reflection]] on top of the ball reads 0.2844 and the light [[reflected]] inside it 0.0647, as in run a07.

## Step 13 · Fresnel's choice, by Schlick {think}

@job
`glass.comp` again: where a refracted ray exists, part of the light [[reflects]] too, Schlick's F of Lesson 38, and the
path chooses at random, [[reflect]] with chance F, refract otherwise, its throughput left as it is.

@idea
1. **Schlick's F.** `F = F0 + (1 - F0)(1 - c)^5`, with `F0 = ((n - 1) / (n + 1))^2`, 0.04 for glass
   ([Lesson 38](lesson:38#step-2), Step 2 there).
2. **Which angle.** The exact Fresnel is the same from both sides of one pair of angles: light inside at i [[reflects]]
   as much as light outside at t (at i = 35 degrees, 0.0861 both ways: `renders/fresnel_sym.py`, its output in `renders/fresnel_sym.out`). Schlick's formula approximates that curve as a
   function of the angle in the air, the one Lesson 38's F0 is for, a material in air
   ([Lesson 38](lesson:38#step-2), Step 2 there). So the cosine is the air side's: going in that is `cos(i)`; coming
   out of the glass it is `cos(t)`. Taken at the glass side's angle, F stays near F0 up to the critical angle and misses
   the climb to 1 (at i = 40 degrees: 0.0407 against the exact 0.2453; at t, 0.2456). Where Snell's law gives no
   refracted ray, F stays 1.
3. **The choice is the weighting.** Step 2: chosen F of the time, a [[reflection]] counts F on average; multiplied by F
   as well, it would count `F^2`.

@figure choice

@plan
1. `glass.comp`: `kF0` of `0.04`, as the README.
2. `Fresnel()`: given cos(i), cos(t) and whether the ray is inside, the cosine on the air side, cos(t) inside and
   cos(i) outside; return `kF0` plus one less `kF0`, times `pow()` of one less that cosine, to the `5.0`.
3. In `main`, where a refracted ray exists: F is `Fresnel()` of cos(i), cos(t) and `inside`, in place of `0.0`.

@rules
Schlick's F with `F0 = 0.04`, `((n - 1) / (n + 1))^2` | Lesson 38, Step 2. Ignored: the [[reflection]] 0.2844, inside 0.0647 (run a07); F0 not squared, 0.2: the caustic 0.8605, the [[reflection]] 0.9585 (run a08); the power 2 for 5: the [[reflection]] 0.9575 (run a10).
the cosine on the air side: `cos(i)` going in, `cos(t)` coming out | Schlick's curve is the air side's. At the glass side's angle coming out, inside came out 0.1688, inside its range (run a09): checked only by reading it.
a new number below F [[reflects]]; the throughput never multiplied by F or 1 - F | Step 2. Weighted as well: the [[reflection]] 0.2706, inside 0.0573 (run a04).

@checks

@hint
Step 12 already has `cos(i)` and `cos(t)` where F is set. The trap: inside the glass, `cos(i)` is the glass side's
angle; Schlick wants the air's.

@pseudo
Fresnel(cosi, cost, inside):
    c = inside ? cost : cosi
    return kF0 + (1 - kF0) * pow(1 - c, 5)
in main, where sint2 < 1: F = Fresnel(cosi, cost, inside)

@mine

@seen All five stages pass, 5 of 5: App A is done. As the finished app's run measured them (`renders/appvariants.out`, reference-a): the light's [[reflection]] on top of the ball, 0.6821; the light [[reflected]] inside it, at its bottom, 0.1743; the caustic 0.9342, a little dimmer than Step 12's now that the glass [[reflects]] some of the light away.

## Step 14 · App B: the app, its options, and a device that can trace rays {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `SnellsWindow.hpp` and `SnellsWindow.cpp`. The
class `Apps::SnellsWindow` declares `--samples` (paths a pixel, 128) and `--seed` (143); makes a device that can build
acceleration structures and run a ray tracing pipeline; and each frame clears the target to one dark grey, as App A's
first step did. A GPU without one of the three extensions or the three features is not chosen, and a device that
cannot be made comes back from `Setup` as an error.

@idea
1. **The same start as App A.** The class, `main`'s one line, the two options, one `RunSteps` step for the device and a
   frame that clears the target (Step 9).
2. **Three extensions, three features.** As [Lesson 122](lesson:122#step-8)'s apps (Step 8 there):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_tracing_pipeline` for the
   pipeline and its shaders, and `VK_KHR_deferred_host_operations`, which the first requires; and the features
   `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build
   and the binding table are named by addresses.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `SnellsWindow.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::SnellsWindow`.
2. `SnellsWindow.hpp`: the class `SnellsWindow`, final, in the namespace `Apps`, derived from `FRG::Framework::App`,
   with a constructor, `Setup`, `ExecuteIteration`, and two `uint32_t` members: `samples_` of `128u` and `seed_` of
   `143u`.
3. `SnellsWindow.cpp`: the constructor passes `"SnellsWindow"` and a brief, and adds
   the options `"samples"` and `"seed"`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; `RequireExtension()` of
   `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`, `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and
   `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; `Require()` of `accelerationStructure` of
   `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayTracingPipeline` of
   `VkPhysicalDeviceRayTracingPipelineFeaturesKHR` and `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`;
   return `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: App A's grey clear of Step 9, word for word.

@rules
the class `Apps::SnellsWindow` in `Source/SnellsWindow.hpp` and `Source/SnellsWindow.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the three extensions and the three features | the app builds structures and runs a ray tracing pipeline. No run here left one out: checked only by reading it.
the options `samples` 128 and `seed` 143 | the checks run with the defaults; all 9 seeds tried passed (Step 6).

@checks Stage 3 first looks for `Source/Shaders/shapes.rint`, which Step 16 writes: no check is read until then.

@hint
Lesson 122's App A asked for the same device. The trap, as in App A: make the `DeviceFeatureSet`, call its setters,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::SnellsWindow>(argc, argv)
SnellsWindow(): App("SnellsWindow", "Snell's window: ...")
    AddOption("samples", ..., samples_)  128
    AddOption("seed", ..., seed_)  143
Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray tracing pipeline)
                  .Require(accelerationStructure)
                  .Require(rayTracingPipeline)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
              return CreateDevice(move(features)) })
ExecuteIteration(frame): App A's Step 9 clear

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source/Shaders/shapes.rint`, which Step 16 writes.

## Step 15 · The pool and the balls: a box for each {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the scene the rays meet. The four balls, from the README's table, into a
storage buffer the shaders read; five boxes, the pool's own first and then one round each ball, into the input of one
bottom level of one geometry of boxes; one top level of one [[instance]], its transform the identity. It logs the
shapes and the bottom level's size. A buffer, a build or an [[instance]] that fails ends `Setup` with its error.

@idea
1. **A box is all the build knows.** A bottom level of boxes, `VK_GEOMETRY_TYPE_AABBS_KHR`, holds nothing but where each
   box is ([Lesson 122](lesson:122#step-9), Step 9): the shape inside is the intersection shader's to find. A ray that
   enters a box hands its primitive index, the box's place in the list, to the intersection shader.
2. **The pool is a box too.** The water fills the box from (-4, -3, -4) to (4, 0, 4), and every ray starts inside it.
   A ray that starts inside a box still enters it, so the intersection shader runs for it, and there it looks for the
   face the ray leaves by. Primitive 0 is the pool; primitive k, from 1 to 4, is ball k, `balls[k - 1]` in the buffer.
3. **The balls, for the shaders.** One storage buffer, 32 bytes a ball: the centre and the radius in one `vec4`, the
   colour and a float of padding in another, std430's [[layout]]. The intersection shader reads the centre and the radius,
   the ray generation shader the colour.
4. **The builds.** `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) of one `BlasGeometry` filled by hand,
   as Lesson 122's App A filled it: opaque, the boxes' address, a stride of `sizeof(VkAabbPositionsKHR)`, 24 bytes,
   and a count of 5. One [[instance]] from `MakeInstance`, the identity, and `BuildTopLevel` of it.
5. **The tools, from earlier lessons.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19 there): a host-visible buffer
   of exactly the data's size holding the data, in one call, a result holding the `Buffer`. `BuildBottomLevel` and `BuildTopLevel` (Lesson 118, Step 10):
   each a result holding an `AccelerationStructure`, built and waited for. `MakeInstance`
   ([Lesson 114](lesson:114#step-9), Step 9 there): an optional record, empty when it refuses the description, a BLAS
   address of 0 among the refusals.

@plan
1. In an unnamed namespace in `SnellsWindow.cpp`: a struct `Ball` of two `glm::vec4`, `centreRadius` and `colour`;
   `kPoolMin` and `kPoolMax`, the README's corners; `kBalls`, an array of four `Ball`, the README's table.
2. `SnellsWindow.hpp`: a private `BuildScene()` returning a result; members: an optional buffer `balls_`, and optional
   acceleration structures `boxes_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: a vector of `VkAabbPositionsKHR`, the pool's box first, then for each ball its centre less and plus
   its radius on x, y and z.
5. `HostBuffer()` of `kBalls` with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"balls"`, into `balls_`;
   `HostBuffer()` of the boxes with `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, named `"boxes"`, into a local optional; its `DeviceAddress()`. Each
   failure, returned.
6. A `RayTracing::BlasGeometry`: its geometry's `sType`, `VK_GEOMETRY_TYPE_AABBS_KHR`, `VK_GEOMETRY_OPAQUE_BIT_KHR`,
   the `aabbs` member's `sType`, the address and the stride; its range's `primitiveCount` the number of boxes.
   `BuildBottomLevel()` of it, named `"boxes"`, into `boxes_`.
7. An `AsInstanceDesc` with the identity's 16 floats and `boxes_`'s `Address()`; `MakeInstance()`; refused, return
   `InvalidArgument`. `BuildTopLevel()` of the record, named `"pool"`, into `scene_`; log the pool, the balls, the boxes
   and the bottom level's `Size()`; return success.

@rules
the pool's box first, primitive 0; ball k's box at primitive k, from 1 | the intersection shader tells the pool from a ball by the primitive index, and reads ball k at `balls[k - 1]`. Checked here only by reading it: no run here changed it.
each ball's box from its centre less its radius to its centre plus it | the box is all the build knows: a box too small cuts the ball off. Measured with boxes 60% of the balls: the ball's lower half 0.2411, close enough to its range that a GPU rounding up brings it to 0.2431, inside; the ball's top edge 0.1413, the wall behind showing through, and from 0.1391 to 0.1434 over 9 seeds and both roundings. "The white ball's top edge, inside its box" fails every time (Step 7, run b11; `renders/b11seeds.out`).
the balls 32 bytes each, centre and radius then colour and padding | std430's [[layout]] of two `vec4`, as the shaders declare them. Checked here only by reading it: no run here changed it.
the geometry opaque; the stride `sizeof(VkAabbPositionsKHR)` | opaque: no any-hit shader is asked about any box. The stride: 24 bytes, six floats a box (Lesson 122, Step 9). Checked here only by reading it.
the [[instance]]'s transform the identity | the shapes are given where they are, and the intersection shader works in the [[instance]]'s own space: with the identity, that is the world. Checked here only by reading it: no run here changed it.

@checks Still stage 3.

@hint
Lesson 122's App A built its beads' boxes the same way; here the first box is not round a ball but the whole pool. The
trap: `std::span` of the array `kBalls` gives the buffer its bytes; the boxes are a vector of their own.

@pseudo
kPoolMin = (-4, -3, -4); kPoolMax = (4, 0, 4)
kBalls: the README's four balls, { (centre, radius), (colour, 0) }
BuildScene:
    boxes = { the pool: kPoolMin to kPoolMax }
    each ball: boxes += { centre - r to centre + r }
    balls_ = HostBuffer(kBalls, STORAGE_BUFFER, "balls")
    boxBuffer = HostBuffer(boxes, BUILD_INPUT_READ_ONLY | DEVICE_ADDRESS)
    geometry: AABBS, OPAQUE, boxBuffer's address, stride 24; count 5
    boxes_ = BuildBottomLevel(geometry, "boxes")
    record = MakeInstance(identity, boxes_); none: Failed(InvalidArgument)
    scene_ = BuildTopLevel(record, "pool"); log; return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 16.

## Step 16 · The intersection shader, the pipeline, the table and the trace {think}

@job
The shaders and everything that runs them. `shapes.rint` finds, for the pool's box, the face a ray leaves the pool by,
and for a ball's box, the nearer point the ray meets the ball at; it reports the distance with a hit kind, the floor,
the [[surface]], a wall or a ball, and hands on the normal, facing the ray, but only for a report the ray's range lets
through. `shapes.rchit` copies what was met into the payload; `nothing.rmiss` marks a ray that met nothing. In the app: the picture, the set, the pipeline of four shaders in
three groups, the binding table and, each frame, the trace. `paths.rgen`, for now, sends one ray through each pixel's
centre and draws flat what it met: a tile or a ball at half its colour, the [[surface]] a pale blue.

@idea
1. **The pool from inside.** On each axis the ray has two distances to the box's two planes; the larger of each pair is
   the plane it goes out through on that axis, and the smallest of those three is where it leaves the box. The normal
   is that axis's, against the ray, back into the water. A y face going up is the [[surface]]; going down, the floor; an x
   or z face is a wall. That is the hit kind.
2. **A ball.** The quadratic of [Lesson 122](lesson:122#step-10) (Step 10 there): `b = (o - c).d`,
   `disc = b^2 - a (|o - c|^2 - r^2)` with `a = d.d`, the nearer root `(-b - sqrt(disc)) / a`, the normal from the
   centre to the point over the radius. A report outside the ray's range is refused: a ball behind the ray is not met.
3. **The normal only for a report that counts.** The ray's range runs from `gl_RayTminEXT` to `gl_RayTmaxEXT`. Inside
   an intersection shader, `gl_RayTmaxEXT` is the ray's own tmax before any hit, and the nearest accepted hit after
   one. A distance outside that range is refused: behind the ray, or past a nearer hit. Neither Vulkan's specification
   nor GLSL's ray tracing extension says in words which normal the closest-hit shader reads when a refused call wrote
   one. Measured: lavapipe can hand it such a normal, even one whose report was never made. An AMD Radeon RX 9070 XT,
   running the unguarded shader, drew what the guarded shader draws on lavapipe. So check the range first. Return
   before writing the normal unless `t` is inside it. Written as `!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT)`, the
   test refuses a NaN too. The guarded shader has not been run on that AMD GPU.
4. **What travels.** The closest hit runs once, for the nearest report, and copies the normal from the hit attribute,
   `gl_HitTEXT`, `gl_HitKindEXT` and `gl_PrimitiveID` into the payload; a miss sets the distance to -1. The ray
   generation shader then does all the light's work itself, with the payload: no shader calls another.
5. **The pipeline, the table and the trace**, as Lesson 122's App A made them ([Lesson 122](lesson:122#step-12),
   Step 12): four shaders, three groups (the ray generation, the miss, and one procedural hit group of the
   intersection and the closest hit), recursion depth 1; a binding table of three regions of one record, each on the
   base alignment; `vkCmdTraceRaysKHR` of the target's size, the picture blitted onto the target as in App A.
6. **The push constants** are App A's, for the ray generation stage only.
7. **The tools, from earlier lessons.** `RtPipelineBuilder` ([Lesson 119](lesson:119#step-9), Steps 8 to 13 there):
   `AddShader` and the `Add...Group` calls return the index the stage or group was given, so they do not chain;
   `SetMaxRecursionDepth` (Step 10 there) returns the builder; `Build` (Step 13 there), a result holding the
   `Pipeline`. `AlignUp` ([Lesson 114](lesson:114#step-10), Step 10 there): the value rounded up to a multiple of the
   alignment, a power of two.

@plan
1. `SnellsWindow.hpp`: `Push`, as App A's; `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`; members:
   an optional image `picture_`, the set layout, the allocator and the set, an optional pipeline `pipeline_`, an
   optional buffer `table_` and four `VkStridedDeviceAddressRegionKHR`: `raygenRegion_`, `missRegion_`, `hitRegion_`
   and `callableRegion_`.
2. `SnellsWindow.cpp`: `kRaygenGroup`, `kMissGroup` and `kHitGroup`, `0u` to `2u`, and `kGroups` of `3u`;
   `Setup`'s steps `"picture"`, `"set"`, `"pipeline"` and `"binding table"`.
3. `MakePicture`: App A's, zero samples refused. `MakeSet`: binding 0 a storage image and binding 1 an acceleration
   structure, for `VK_SHADER_STAGE_RAYGEN_BIT_KHR`; binding 2 a storage buffer for the ray generation and
   `VK_SHADER_STAGE_INTERSECTION_BIT_KHR`; one set; the picture's view in `VK_IMAGE_LAYOUT_GENERAL`, `scene_`'s
   `Handle()`, and `balls_`, whole.
4. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of `Shaders/paths.rgen`, `Shaders/nothing.rmiss`,
   `Shaders/shapes.rint` and `Shaders/shapes.rchit`; `AddGeneralGroup()` of the first, then of the second;
   `AddProceduralHitGroup()` of the third and the fourth; `SetMaxRecursionDepth()` of `1u`, the set's [[layout]], a
   push-constant range for the ray generation stage of the size of `Push`; built into `pipeline_`.
5. `MakeTable`: Lesson 122's, without its log line: the properties, the stride, three regions on the base alignment,
   the [[handles]] from `vkGetRayTracingShaderGroupHandlesKHR()`, a host-visible buffer one base alignment larger, each record
   copied to its region's start, the regions kept.
6. `ExecuteIteration`, in place of the clear: the picture to `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the set
   at `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR`; push the samples and the seed; `vkCmdTraceRaysKHR()` of the four
   regions and the target's width and height; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; App A's blit.
7. `shapes.rint`: `Ball` and the buffer at binding 2; the hit attribute `normal`; `kPoolMin`, `kPoolMax` and the four
   kinds. For primitive 0: the far distances on each axis, the least of them, its axis; return if it is outside the
   ray's range; the normal, the kind; `reportIntersectionEXT()`. Otherwise: the ball balls[gl_PrimitiveID - 1], the
   quadratic, return if `disc` is below 0, the nearer root; return if it is outside the ray's range; the normal,
   `reportIntersectionEXT()` with `kBall`.
8. `shapes.rchit` and `nothing.rmiss`: the README's `Hit` at location 0, filled as the README says.
9. `paths.rgen`: the README's lines down to the tiles' constants, without `kPi`, the water's and the sky's, the payload
   `Hit` among them; `Tiles()`; in
   `main`, App A's camera through the pixel's centre, `traceRayEXT()` from `kEye`, and the flat colour stored.

@rules
== The intersection shader
the pool from inside: the farther of the two distances on each axis, the least of those three; the normal on that axis, minus the sign of the ray's direction there | the face the ray leaves by, and a normal back into the water. Reported at the near planes instead, the distances are behind the ray and the pool's every report is refused, so no path reaches the [[surface]]: black, 0.0000 in every region, 0 of 7 (Step 7, run b12). The normal along the ray: every bounce leaves the pool, 0 of 7 (run b13).
the kind: a wall for an x or z face; for a y face `kSurface` going up, `kFloor` going down | the ray generation shader treats the [[surface]] as water and air and everything else as tiles. The [[surface]] given the floor's kind: a tiled ceiling, black, 0 of 7 (run b14).
a ball: the nearer root `(-b - sqrt(disc)) / a`, `a = d.d`; the normal `(o + t d - c) / r` | the near side. The farther root: the white ball 0.2246 (run b09); the normal not over `r`: 0.2364 (run b10).
for the pool and for a ball: return before writing the normal unless `t` is from `gl_RayTminEXT` to `gl_RayTmaxEXT`, tested as `!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT)` so that a NaN returns too | the closest-hit shader must read the normal of the hit that counted. With the normal written for every report, lavapipe reads the white ball's lower half at 0.1686 (Step 7, run b20). Two runs that differ in one write show the cause (`renders/attribute.out`): a ball behind the ray never reported, its normal still written, 0.1686; neither reported nor written, 0.2476. Guarded, lavapipe reads 0.2477. The guarded picture on lavapipe differs from an AMD Radeon RX 9070 XT's capture of the unguarded app by 0.003 of an 8-bit level on average: 12 of 147456 pixels more than 8 levels off.
`reportIntersectionEXT` of the distance and the kind, for the pool and for each ball met | "The intersection shader reports what it found" (stage 3) looks for the instruction. With no report: stage 3 stops (run b08).
== The pipeline and the trace
groups in the order ray generation, miss, procedural hit group of `shapes.rint` and `shapes.rchit`; recursion depth 1 | the binding table's records name the groups by these numbers; no shader traces from inside another, so depth 1 is enough (Lesson 122, Step 12). Checked here only by reading it: no run here changed it.
three regions of one record, each on `shaderGroupBaseAlignment`, the miss and hit regions' stride the handle size rounded up to `shaderGroupHandleAlignment`, the ray generation region's stride equal to its size | the alignment rules for the regions `vkCmdTraceRaysKHR` reads, which Lesson 122, Step 12 gives with their VUIDs. No run here broke them: checked only by reading it.
binding 2 for the ray generation and intersection stages | the intersection shader reads the centres and radii; the ray generation shader the colours (here for the flat picture, from Step 17 for the bounces). Checked here only by reading it; Lesson 122 measured a stage left out of its own binding 2: the layer reported `VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988` (Lesson 122, Step 12, run a10).
the payload `Hit` at location 0 in the ray generation, closest-hit and miss shaders | `traceRayEXT`'s last argument names location 0: the three shaders must agree on what is there. Checked here only by reading it: no run here changed it.
the trace of the target's width and height; the picture blitted as in App A | one ray generation for each pixel. Checked here only by reading it: no run here changed it.

@checks

@hint
Lesson 122's App A had the same pipeline, table and trace, three groups in the same order; its `bead.rint` is the
ball here, plus one thing: this lesson's guard. Lesson 122's shader writes its normal unguarded, and passes on both
GPUs. The trap: from inside the pool, the face the ray leaves by is the nearest of the far planes, not the
farthest of the near ones, which is behind it. The second trap: a normal written for a report that is then refused.
Check that `t` is from `gl_RayTminEXT` to `gl_RayTmaxEXT` before you write it.

@pseudo
shapes.rint:
    o = gl_ObjectRayOriginEXT; d = gl_ObjectRayDirectionEXT
    primitive 0: far = max((kPoolMin - o) / d, (kPoolMax - o) / d)
        t = min of far's three; axis = the one that gave it
        not (t >= gl_RayTminEXT and t <= gl_RayTmaxEXT): return
        normal = 0; normal[axis] = -sign(d[axis])
        report(t, axis != y ? kWall : (d.y > 0 ? kSurface : kFloor))
    else: ball = balls[gl_PrimitiveID - 1]; oc = o - centre
        b = dot(oc, d); disc = b^2 - dot(d, d) (dot(oc, oc) - r^2)
        disc < 0: return
        t = (-b - sqrt(disc)) / dot(d, d)
        not (t >= gl_RayTminEXT and t <= gl_RayTmaxEXT): return
        normal = (oc + t d) / r
        report(t, kBall)
shapes.rchit: hit = (normal, gl_HitTEXT, gl_HitKindEXT, gl_PrimitiveID)
nothing.rmiss: hit.t = -1
paths.rgen: d through the pixel's centre; traceRayEXT(scene, opaque, 0xFF,
        0, 1, 0, kEye, 0, d, 100, 0)
    shown = surface: (0.7, 0.85, 1); else 0.5 * the ball's or the tile's
    store shown
app: MakeSet, MakePipeline, MakeTable as Lesson 122's App A, plus binding
    2 and the push range; frame: GENERAL, bind, push, vkCmdTraceRaysKHR,
    TRANSFER_SRC, blit

@mine

@seen Every stage runs now, and stage 3's check passes. The pool drawn flat: the tiled walls and floor, the balls in their colours, and the whole [[surface]] pale blue, since nothing bends at it yet. 0 of 7: the four regions on the [[surface]] all read 0.8497, its flat blue.

## Step 17 · Snell's window: Fresnel at the surface, and paths {think}

@job
`paths.rgen` again: paths, lit by the sky alone. Each pixel draws its own stream; `samples` paths, each from the eye
through a random point of the pixel, at most `kMostSurfaces` [[surfaces]]. Along every ray the water takes its share of
the light. At the [[surface]], from below: Snell's law, the exact Fresnel [[reflectance]], and Fresnel's choice: [[reflect]], and
go on; or leave for the sky, which the path brings back along the refracted direction, and end. At a tile or a ball: a
diffuse bounce. For now every path stops after its third diffuse bounce.

@idea
1. **The [[surface]], from below.** The normal the intersection shader gave points down, into the water, so `cos(i) =
   -d.n`; `eta` is 1.33, water over air. `sin^2(t) = eta^2 (1 - cos^2(i))` is 1 or more past 48.8 degrees: no refracted
   ray, F 1, the mirror (Step 1, and the figure).
2. **The exact Fresnel**, Step 1's: `rs = (eta cos(i) - cos(t)) / (eta cos(i) + cos(t))`, `rp = (cos(i) - eta cos(t)) /
   (cos(i) + eta cos(t))`, `F = (rs^2 + rp^2) / 2`. Near the critical angle `cos(t)` falls to 0 and F climbs to 1: the
   window's rim darkens into the mirror.
3. **The choice.** As in App A: a new number below F [[reflects]], and the path goes on down into the pool; otherwise the
   path leaves the water, and brings back the sky along `eta d + (eta cos(i) - cos(t)) n`, made of length 1, the
   direction the light really came from. The throughput is never multiplied by F.
4. **The water.** Light that travels t metres keeps `exp(-kAbsorb t)` of each colour: red goes first, so the pool is
   blue-green, and the far side of the mirror darker.
5. **The tiles and the balls.** A diffuse bounce, cosine-weighted, the throughput times the colour, as App A's floor
   (Step 11) without the point on a light: the light here is the whole sky through the window, and a point on it seen
   through the [[surface]] would have to be bent there, so the paths' own directions find it.

@figure window

@plan
1. `paths.rgen`: `kPi`, the water's, the sky's and the path's constants of the README, `kSureBounces` among them,
   with the comment "for now after three bounces"; Lesson 139's four functions; `AboutNormal()`; `Sky()`, the
   README's; `Fresnel()`: given cos(i), cos(t) and `eta`, the average of `rs` and `rp` squared.
2. `main`, in place of the one ray: the stream; for each of `samples` paths, the ray through a random point of the
   pixel; radiance 0, throughput 1, `bounces` 0.
3. Up to `kMostSurfaces` times: `traceRayEXT()` from the origin along the direction, tMin `0.0`, tMax `100.0`. A miss
   ends the path. The throughput times `exp()` of minus `kAbsorb` times the distance; the point; the normal.
4. The [[surface]]: cos(i), `eta` `kWater`, sin^2(t); cos(t) 0 and F `1.0`, or cos(t) its `sqrt()` and F
   `Fresnel()`. A new number below F: the mirror direction, the next ray from the point plus `kNudge` times the normal,
   go on. Otherwise: add the throughput times `Sky()` of the refracted direction, made of length 1; end the path.
5. A tile or a ball: the colour, the ball's from the buffer or `Tiles()`; a cosine-weighted direction about the normal;
   the next ray from the point plus `kNudge` along the normal; the throughput times the colour; one more bounce; at
   `kSureBounces`, end the path.
6. The pixel: the sum over `samples`, stored as `1.0` minus `exp()` of minus it.

@rules
`eta` 1.33 from the water to the air; no refracted ray where `sin^2(t)` is 1 or more | the critical angle, 48.8 degrees, is the window's edge. Upside down, nothing [[reflects]] totally: the mirror 0.9539, 0 of 7 (Step 7, run b01). Glass's 1.5: the edge 0.2101, 0 of 7 (run b05).
past the critical angle, [[reflect]] and go on | the mirror. Ended there: the mirror 0.0090, "Past the edge, the [[surface]] is a mirror" failing (run b02).
F the exact Fresnel, `(rs^2 + rp^2) / 2` | Step 1. Ignored: the edge 0.6538 (run b03). Schlick's with F0 0.02 at the air side's angle: the edge 0.6086, passing (run b06): the exact one is the rule, checked only by reading it.
a new number below F [[reflects]]; the throughput never multiplied by F or 1 - F | weighted as well as chosen: the edge 0.5479 (run b04).
the sky along the refracted direction, of length 1 | the light that reaches the eye came from there. Along the ray under water: the sky 0.7423, the sun 0.9537 (run b07).
the throughput times `exp(-kAbsorb t)` after every ray | the README's water; every check's value was measured with it. Checked here only by reading it: no run here changed it.
the next ray from `p + kNudge n` | `n` faces the ray, back into the water: the next ray starts in the water. Checked only by reading it.

@checks

@hint
App A's glass does the same at the ball, with Schlick's F in place of the exact one and a path that can go on through.
The trap: when the path leaves the water it is finished: the sky is all there is above.

@pseudo
Fresnel(cosi, cost, eta): rs = (eta cosi - cost) / (eta cosi + cost)
    rp = (cosi - eta cost) / (cosi + eta cost); return (rs^2 + rp^2) / 2
main: rng; each of samples paths: d through (pixel + (u, u')); o = kEye
    radiance 0; throughput 1; bounces 0
    up to kMostSurfaces:
        traceRayEXT(..., o, 0, d, 100, 0); hit.t < 0: stop
        tp *= exp(-kAbsorb * hit.t); p = o + hit.t d; n = hit.normal
        surface: cosi = -dot(d, n); sint2 = 1.33^2 (1 - cosi^2)
            cost = 0; F = 1; sint2 < 1: cost = sqrt(1 - sint2);
                                        F = Fresnel(cosi, cost, 1.33)
            NextFloat(rng) < F: d = d + 2 cosi n; o = p + n kNudge; go on
            radiance += tp * Sky(normalize(1.33 d + (1.33 cosi - cost) n))
            stop
        else: colour = ball's or Tiles(p, n); d = cosine-weighted about n
            o = p + n kNudge; tp *= colour; bounces++
            bounces == 3: stop                                  (Step 18)
    store 1 - exp(-(sum / samples))

@mine

@seen Snell's window is there: the sky through one circle of the [[surface]], its rim darkening, the sun's glow in it; past the edge, the mirror shows the pool upside down. 3 of 7: the sky 0.6746, the edge 0.6110, the sun 0.6723, as run b18 measured them (`renders/appvariants.out`). With three bounces at most, the deep light is missing: the mirror reads 0.1202, the white ball 0.1907, its top edge 0.3160 and the floor 0.0791, as in run b18.

## Step 18 · Russian roulette after three sure bounces {think}

@job
`paths.rgen` again: a path no longer stops at its third bounce. From the third diffuse bounce on it plays Russian
roulette: it goes on with the chance of its throughput's largest channel, at most 0.95, and a path that goes on has its
throughput divided by that chance.

@idea
1. **Why the pool needs it.** The pool is lit only through the window; the light goes round the tiles, the balls and
   the mirror many times before it reaches the eye, and every bounce keeps most of it: three bounces leave much of the
   light out (Step 17's numbers). A fixed limit of 64 would let a path that stays in the pool trace up to 64 rays, most of them for almost nothing.
2. **The roulette**, [Lesson 142](lesson:142#step-2)'s (Step 2 there): whatever the rest of the path would bring
   back is 0 with chance `1 - p` and, divided by `p`, `X / p` with chance `p`: on average `X`. Nothing is left out, and
   no path runs for ever. The chance from the throughput, as Lesson 142's App A took it ([Lesson 142](lesson:142#step-13),
   Step 13): a path that carries little light is likely to end.
3. **Three sure bounces.** The roulette starts at the third: the first bounces carry the most light. `kMostSurfaces`
   stays as a guard.

@plan
1. `paths.rgen`: the README's comment on `kSureBounces` in place of Step 17's.
2. In place of the stop at the third bounce: from `kSureBounces` on, the chance, the largest of the throughput's three
   channels, at most `0.95`; a new number at or above it ends the path; otherwise the throughput over it.

@rules
from the third diffuse bounce on: `p = min(the throughput's largest channel, 0.95)`; a number at or above `p` ends the path; the throughput over `p` | Lesson 142, Step 2. Not divided: the floor 0.0907, three checks failing (Step 7, run b15); divided by `1 - p`: 0.8676 (run b16); the wrong way round: 0.1658 (run b17); no roulette, stopped after three: 0.0791 (run b18).
three sure bounces | the first bounces carry the most light. From the first bounce instead: the floor 0.1320, passing (run b19), since most first bounces are off tiles or balls whose largest channel is 0.85 to 0.95 (the tiles' 0.88), so the first chances are mostly high (worked out from the README's colours, not measured). Checked only by reading it.
at most `kMostSurfaces` [[surfaces]] | a guard: no path is longer. The roulette ends paths long before.

@checks

@hint
Lesson 142's App A plays the same roulette, after three sure walls. The trap: the test is "at or above `p` ends the
path"; the other way round ends the paths that should go on.

@pseudo
after a diffuse bounce, in place of Step 17's stop:
    bounces >= kSureBounces:
        p = min(max(tp.r, max(tp.g, tp.b)), 0.95)
        NextFloat(rng) >= p: stop
        tp /= p

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The deep light is back, as the finished app's run measured it (`renders/appvariants.out`, reference-b): the mirror 0.1617, the white ball 0.2477, its top edge 0.3483, the floor 0.1339.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 143
RunApps.bat 143
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). No window was opened: this machine
has no display.
Every picture check is a range that held for 9 seeds and for a store rounded down or up (Step 6). On a hardware GPU:
the learner's AMD Radeon RX 9070 XT ran App B on Windows (24 November), with the intersection shader of before the
guard, and its capture passes all 7 picture checks (`renders/attribute.out`, its last run). The guarded shader has not
been run there, and App A has not been run on a hardware GPU.

Then play: App A with `--samples 16`, and watch the whole floor grow grainy and the caustic and the shadow round it fill
with bright specks, since the paths that find the light through the glass are the rare ones. Run here
(`renders/samples16.sh`, its output in `renders/samples16.out`): the step
from one pixel to the next in the caustic's region grew from 0.0085 on average to 0.1395, and three checks fall out of
their ranges, the caustic at 0.8616 among them. App B with `--seed 7`: another set of numbers but the same pool, every
region within 0.0012 of the default seed's (Step 6, `renders/seeds.out`).

@box At work
Production renderers treat glass exactly so, a Fresnel choice between a mirror and a refraction at every [[surface]], with
the glass a triangle mesh in the acceleration structure. A caustic thrown onto a floor, as App A's, is hard for a path
tracer: a path from the floor reaches the light through the glass only by chance, and App A's 1024 paths a pixel are
there for it. That is what bidirectional methods and photon mapping are for. Snell's window is what every swimmer sees
looking up; renderers of water get it for free from the same Fresnel choice, as App B does.
@end

# Where this shows up next

- [Lesson 144](lesson:144) is low-discrepancy sequences.
