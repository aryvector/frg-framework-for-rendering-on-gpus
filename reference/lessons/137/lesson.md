lesson: 137
title: Importance sampling in practice
emoji: 🎯
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then nine steps over two apps, each run.

# Warm-up

One fixit from Lesson 136, about ten minutes. A colleague's 4-sample pixels come out a third too bright and the 64-sample
ones nearly right. Before you open a hint, say what 4 / 3 of 1/3 is.

@fixit 136a

# Before you start

@outcome
An estimate's average does not care where its directions come from, so long as each sample is divided by the **pdf** it
was really drawn with; its noise does. **Importance sampling** draws directions where the integrand (the thing under
the integral, here `f x L_i x cos(theta)`) is large, so each sample brings back nearly the same. Worked out first, then
measured on the course's GPU with a program in plain Vulkan: a glossy floor whose light comes almost all from a narrow
**lobe** (the bulge of directions a BRDF sends most of its light into); one sample spreads 134 times less with
directions drawn from the lobe than with cosine-weighted ones. Then two apps of yours on your framework, checked by `RunApps`. App A shows one gold
ball three times, under a sky with a sun: uniform directions, cosine-weighted ones, and directions drawn from the
ball's own microfacet lobe; same answer, same cost, the grain falling from left to right. App B lights a white ball
with an **environment map**, a sunset sky with a small bright sun, made on the GPU; two **prefix sums** turn its light
into a table that draws directions in proportion to it, and the ball drawn that way is smooth where the cosine-weighted
one is speckled.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then nine steps over two
apps, each run.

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
its direction really came from: Lesson 135's Step 2, a direction chosen twice as often counts half as much; its Step 3
measured two such pdfs. A pdf that is 0 where the integrand is not 0 never looks there, and its average comes out short by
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

A shader in plain Vulkan (`renders/shaders/shader.comp`): the glossy floor seen straight down, one bounce, 256 by 128,
256 samples a pixel, the left half's directions cosine-weighted and the right half's drawn from the lobe; each half's
mean and spread taken as `RunApps`' checks take them, (r + g + b) / 3 of each pixel and the standard deviation of the
half's pixels (`renders/measure137.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`).
It ran with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program's own
messenger takes the layer's validation errors and lets each call go on; `layer: nothing` means none came:

@terminal renders/make.out 1-9

@terminal renders/make.out 35-39

@image 137-given.png,137-sixteen.png Left: 256 samples a pixel. Right: 16 samples a pixel. In each, cosine-weighted directions on the left, the lobe's on the right.

Both halves came out right: 0.2461 and 0.2470, the second 63 of 255, the nearest step to 0.2463 x 255 = 62.8. The
cosine half spreads by 0.0618, the 0.0616 predicted; the lobe half by 0.0003, because its pixels are 63 nearly
everywhere: the 0.00046 predicted is about a tenth of one step of 8-bit colour, 0.12 of 1/255. At 16 samples a pixel the lobe half, spread
0.0021, is still quieter than the cosine half at 256.

A check of a noisy picture cannot ask for one value: another shader, another seed, even another generator draws other
random numbers, and every value [[moves]] a little. So a check is a range, and the range must hold for any correct
shader. The same program measured how far, with the shader changed only in where its numbers come from: 100 other seed
constants and 100 streams of PCG, the generator Lesson 139 builds; and, separately, each pixel's colour rounded down and
up to 8 bits, since the specification (Vulkan-Docs 1.4.357) lets a GPU return either of the two nearest values, though
it says implementations should round to nearest (`renders/streams.sh`; every run's
values are in `renders/streams.out`). Against ranges a check might use, 0.238 to 0.256 and 0.05 to 0.075 for the cosine
half's mean and spread, 0.240 to 0.249 and at most 0.004 for the lobe half's:

@terminal renders/streams.out 207-211

@terminal renders/streams.out 223-228

Over the 200 streams the cosine half's mean and spread stayed 16.5 and 33.2 standard deviations inside those ranges.
On a GPU that rounds down the mean is 0.2441, about 12 of those standard deviations inside (worked out from
`streams.out`'s sd: (0.2441 - 0.238) / 0.0005 = 12.2). The
lobe half's mean came out 0.2470 in every run, and its spread 0.0003 or 0.0004: nearly every pixel 63 whatever the
numbers. Rounded down, the lobe half is 62 nearly everywhere, 0.2433, still inside 0.240 to 0.249.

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
every sample is 65 / 64 too large, 1.6%, and a range catches it only because this half is so quiet that its range can be
tight: 0.240 to 0.249. Without the cosine term, a sample is `rho (n + 2) / (n + 1) x cos(theta)`, whose average is
0.25, 64 of 255: 0.2510. In the cosine half the same change gives `8.25 x cos(theta)^64`, whose average is 0.25
too: 0.2498 measured, inside that half's looser range. And cosine-weighted directions in both halves are right on average; only the spread shows they are not the lobe's.

Two of those mistakes are only one step of 8-bit colour, and the specification lets a GPU round a colour to either of
its two nearest steps. The same program, each pixel rounded down, then up:

@terminal renders/make.out 40-54

@terminal renders/make.out 77-91

A correct shader stays inside 0.240 to 0.249 on all three roundings: its lobe half is 62, 0.2433, rounded down, 63,
0.2470, to the nearest, and 0.2472 rounded up. The lobe pdf normalised with n and the cosine term left out fall outside
on a GPU that rounds to the nearest or up, and inside only on one that rounds down: there they are 63, 0.2472 and
0.2471, the very step a right shader gives elsewhere, so no range can tell them apart on every GPU. This GPU rounds to
the nearest; the other two roundings were made in the shader, not measured on such a GPU. A check of a mistake one step
of colour wide is a check that some GPU passes: the apps' checks look for mistakes many steps wide.

## Step 5 · Two apps: a gold ball three ways, and a sunset sky {background}

Steps 1 to 4 measured one lobe on a floor, with a program in plain Vulkan. Now two apps of yours, on your framework,
take the idea to a ball: App A to a glossy metal under a sky, App B to light that comes from a map.

**App A, a gold ball three ways.** One gold ball, three times side by side, 768 by 256, under a sky with a sun. Every
pixel on the ball averages 64 samples of `f x L x cos(theta) / pdf`, as [Lesson 136](lesson:136#step-1) (Step 1 there)
taught, with `f` the microfacet BRDF of [Lesson 39](lesson:39#step-9) (Step 9 there): GGX's D, Smith's G, Schlick's F,
divided by 4 cos cos, here for a metal with no diffuse part. Only where the directions come from differs:

- **uniform** over the hemisphere on the left, pdf `1 / (2 pi)`;
- **cosine-weighted** in the middle, pdf `cos(theta) / pi`;
- drawn from the ball's own **GGX lobe** on the right. This lobe is not a shape about the normal, as Step 2's was: it
  is a distribution of **facet normals**. So the draw takes a facet normal h with the density D(h) cos(theta_h), as
  `cos(theta_h)^2 = (1 - u) / (1 + (a^2 - 1) u)` for a uniform u (a the roughness squared, the angle around the normal
  uniform), then [[reflects]] the eye's direction v about it: `l = reflect(-v, h)`, the light's direction a mirror facet facing h would
  send to the eye. The pdf the sample is divided by must be the pdf of l, not of h. A small turn of h turns l twice as
  far, so a patch of facet normals becomes a patch of light directions `4 (v . h)` times larger, and the pdf of l is
  `D(h) cos(theta_h) / (4 (v . h))`.

@figure ggx

Then `f x cos(theta) / pdf` is `F G (v . h) / ((n . v)(n . h))`: D is gone, and what is left changes slowly. Directions
whose l falls below the [[surface]] add nothing, and still count as samples. All three panels have the same answer and cost
the same; their grain falls from left to right.

**App B, a ball under a sunset sky.** Light from every direction, as in [Lesson 40](lesson:40#step-1) (Step 1 there),
here held in an **environment map**: 256 by 128 texels, row 0 the zenith and row 127 the nadir, each texel the light
from its direction (Lesson 40 looked a cube map up by a direction, [Step 2](lesson:40#step-2); this map is a
latitude-longitude rectangle). The sky is a gradient at sunset and a small sun 12 degrees above the horizon, 42 texels
that hold 0.367 of the map's light. A white ball under it, diffuse, sends back `albedo / pi` times the light arriving,
gathered over its hemisphere with the cosine: Lesson 40's irradiance ([Step 3](lesson:40#step-3)).

- On the left the ball is estimated with cosine-weighted directions. They find the sun's texels at most once in about
  127 directions, so a pixel's 64 samples catch it mostly once or not at all: speckles.
- On the right with directions drawn **in proportion to the map's light**. Each texel gets a **weight**, its
  brightness times `sin(theta)` (a texel near a pole covers less of the sphere); then two **prefix sums**, as
  [Lesson 58](lesson:58#step-4) (Step 4 there) taught: along every row, over the row's total, and down the rows'
  totals, over the map's. That second one is the **marginal**: each row's total, and their prefix sum, which picks the
  row. A row is drawn by the first entry of the rows' prefix sum above a uniform number, a column of
  that row the same way in its own prefix sum, then a point inside the texel. The chance of a texel is its weight over
  the total; spread over its area of the map, 1 / (256 x 128) of it, that is the weight over the total times 256 x 128.
  Over the map phi runs across 2 pi and theta down pi, and a direction's `d(omega)` is `sin(theta) d(phi) d(theta)`, so
  a unit of the map's area is `2 pi^2 sin(theta)` of directions, and the pdf over directions is that divided by
  `2 pi^2 sin(theta)`. 37 of every 100 directions go to the sun.

@figure mapdraw

Two strips under the map show the two prefix sums, the rows' and the sun row's, each climbing from 0 to 1 with a jump
where the sun is. On the shaded side the map's directions look grainier than cosine-weighted ones in the picture (no
check measures that side's grain): most of them go to the sun, which is behind the [[surface]] there, and add nothing. Lesson 141 mixes the two ways so that each does what it is
good at.

@image 137-reference-a.png,137-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, and App B, 512 by 512.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app, built once against the reference framework and run as `RunApps` runs it with the seeds 1 to 20 and
with its default, 137, each region check read as `RunApps` reads it (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-25

Over the 21 runs of App A every region stayed inside its range: the right panel's grain went from 0.0083 to 0.0165
(at most 0.025), its highlight from 0.8685 to 0.8766 (0.85 to 0.90) and its rim from 0.1943 to 0.2033 (0.185 to
0.215); the middle panel's mean from 0.1549 to 0.1639 (0.145 to 0.18); the left panel's mean from 0.1562 to 0.1694
(0.145 to 0.185) and its grain from 0.0656 to 0.0755 (at least 0.05). The middle and left panels' means below the
centre agree, as two unbiased estimates of one integral must (the right panel's region there checks its grain, not its
mean); the left panel's wanders further, since its samples stray most. App B's map, strips and top rows use no random
numbers, so the seed cannot change them; the seed runs read the region checks only, and the top rows came out 0.2675 in
every run. Its balls stayed inside: the cosine-weighted shaded side from 0.2342 to 0.2373 (0.22 to 0.25), the map's sunlit side's
grain from 0.0565 to 0.0648 (at most 0.10) and its mean from 0.5780 to 0.5932 (0.55 to 0.62), its shaded side from
0.2275 to 0.2415 (0.21 to 0.26).

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). App A has six picture checks, App B
ten; neither has shader method checks.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 137 | the right panel cosine-weighted, as the middle one | stage 5, 4 of 6 | the right panel's grain 0.0527 |
| a02 | 137 | the lobe's pdf without its `4 (v . h)`: the pdf of h | stage 5, 4 of 6 | the highlight 0.3978 |
| a03 | 137 | the lobe's directions divided by the cosine pdf | stage 5, 4 of 6 | the highlight white |
| a04 | 137 | the lobe drawn with a where a squared belongs | stage 5, 3 of 6 | the highlight 0.5168, the grain 0.0333 |
| a05 | 137 | the facet normal h taken as the light's direction | stage 5, 3 of 6 | the rim 0.0215 |
| a06 | 136 | the uniform pdf written 1 / pi | stage 5, 4 of 6 | the left panel 0.0827, half its 0.1655 |
| a07 | 136 | the cosine-weighted pdf written 1 / pi | stage 5, 5 of 6 | the middle panel 0.1298 |
| a08 | 136 | the pixel left out of the seed | stage 5, 3 of 6 | the left panel's grain 0.0076 |
| a09 | 136 | the sample without its cos(theta) | stage 5, 1 of 6 | the rim 0.5520 |
| a10 | 136 | divided by the samples that counted, not all 64 | stage 5, 5 of 6 | the rim 0.2223 |
| a11 | 39 | no G | stage 5, 5 of 6 | the rim 0.4046 |
| a12 | 39 | F held at F0 | passes, 6 of 6 | the rim 0.1899 |
| a13 | 39 | GGX with a = roughness, in D and in the draw | stage 5, 2 of 6 | the highlight 0.5168 |
| a14 | 39 | the BRDF not divided by 4 cos cos | stage 5, 1 of 6 | the middle panel 0.4389 |
| a15 | 137 | no guard on the pdf | passes, 6 of 6 | every value the same |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 137 | the right ball cosine-weighted, as the left one | stage 5, 8 of 10 | the sunlit side's grain 0.3259 |
| b02 | 137 | the pdf over directions without its sin(theta) | stage 5, 8 of 10 | the sunlit side 0.6546 |
| b03 | 137 | the pdf without the 256 x 128 of the texel's area | stage 5, 8 of 10 | the sunlit side white |
| b04 | 137 | the texel's weight not over the map's total | stage 5, 8 of 10 | the sunlit side black |
| b05 | 137 | the weights without sin(theta) | passes, 10 of 10 | the sunlit side 0.5905, its grain 0.0751 |
| b06 | 137 | every direction at its texel's centre | passes, 10 of 10 | the sunlit side 0.5963 |
| b07 | 137 | divided by the samples that counted, not all 64 | stage 5, 8 of 10 | the shaded side 0.7376 |
| b08 | 58 | no `barrier()` after a round's reads, in the rows | stage 5, 6 of 10 | both checks of the sun row's strip: a race |
| b09 | 58 | no `barrier()` after a round's writes, in the rows | stage 5, 9 of 10 | the sunlit side 0.2172: a race |
| b10 | 58 | no `barrier()` before the first round | passes, 10 of 10 | |
| b11 | 58 | an exclusive sum | passes, 10 of 10 | the sunlit side 0.5943 |
| b12 | 58 | the rows' sums not divided by the row's total | stage 5, 6 of 10 | both checks of the sun row's strip |
| b13 | 58 | the rows' rounds stop at distance 64 | stage 5, 9 of 10 | the sunlit side 0.2172 |
| b14 | 58 | no barrier between the rows and the marginal | stage 4 | `WRITE_AFTER_WRITE hazard` on `[marginal]` |
| b15 | 58 | no barrier between the marginal and the picture | stage 4 | `READ_AFTER_WRITE hazard` on `[marginal]` |
| b16 | 40 | the diffuse BRDF `albedo`, not `albedo / pi` | stage 5, 7 of 10 | the shaded side 0.7367 |
| b17 | 40 | the map looked up with theta from the nadir | stage 5, 8 of 10 | the sunlit side 0.2639 |
| b18 | 40 | the map made with row 0 at the nadir | stage 5, 8 of 10 | the top rows 0.1699 |
| b19 | 40 | the map looked up with `atan(d.x, d.z)` | stage 5, 9 of 10 | the sunlit side 0.2395 |
| b20 | 58 | no `barrier()` after a round's reads, in the marginal | stage 5, 7 of 10 | "The rows' prefix sum climbs from 0 to 1": a race |
| b21 | 58 | the marginal's sums not divided by the total | stage 5, 6 of 10 | both checks of the rows' strip |
| b22 | 58 | the marginal's rounds stop at distance 32 | stage 5, 8 of 10 | the sunlit side 0.0724 |

What they show, in short:

- **The lobe (a01 to a05).** Cosine-weighted directions in the right panel are right on average away from the sun and
  far noisier: 0.0527 where the lobe's leave 0.0122. At the highlight a pixel whose few samples catch the sun is stored
  at most 1 and loses the rest, most likely why the region comes out 0.7605, below its range (no run measured it
  unclamped). The pdf of h instead of the pdf of l
  (a02) leaves every sample `4 (v . h)` times too small. a04 and a13 give the same right panel to four places: in a13
  the draw and the pdf both use a = roughness, so the estimate is right for a wider lobe; in a04 the draw is that same
  wider lobe and the pdf the narrow one, and since D cancels between the BRDF and the pdf, the samples come to the
  same numbers.
- **The estimate (a06 to a10).** The uniform pdf written 1 / pi halves every sample, a constant error; the
  cosine-weighted pdf written 1 / pi leaves a cos(theta) too many in each. Without the pixel in the seed every pixel of
  a panel draws the same 64 random numbers: no grain, and one error everywhere.
- **Lesson 39's terms (a11 to a14).** Without G the rim, where the division by 4 cos cos is by a small number, doubles.
  F held at F0 passes: gold's F0 is already 1.00 in red and 0.71 in green, so Fresnel's rise towards white changes the
  rim by about 0.01, inside its range (a12). Step 11 says so.
- **Two that pass in App A.** a12, above, and a15: with these draws no pdf comes out 0, so the guard never acts.
- **The map's draw (b01 to b07).** Each of the pdf's three parts is needed; without the sin(theta) the sunlit side is
  0.6546. Divided by the samples that counted, the shaded side, where most of the map's directions go behind the
  [[surface]] to the sun, is 0.7376, three times its 0.2345. Two pass: weights without sin(theta), since the pdf is worked
  out from the same weights and the estimate stays right (b05); directions at their texel's centre, 0.5963 where the
  app gives 0.5920 (b06). Step 17 says so.
- **The sums (b08 to b15, b20 to b22).** A missing `barrier()` inside a round lets one invocation read an entry
  another is writing: a data race, whose numbers another run need not repeat. Without the barrier before the first
  round this run happened to read every weight after it was written (b10), as Lesson 58's own measurement found
  ([Lesson 58](lesson:58#step-4), Step 4). An exclusive sum passed (b11): its table is one texel late, so each texel
  is drawn with its left neighbour's chance. A row's texel 0 is never drawn and its last texel takes two shares; both
  are wrong only where neighbours differ, at the sun's edge and at phi = 0, where they are nearly equal. On lavapipe b09
  and b13 gave the same numbers: leaving out the barrier after a round's writes acted exactly like stopping the rounds
  early, though b09 is still a race in general. Rounds that stop at 64 or 32 add only the nearest 128 or 64 entries, and the table's steps
  are no longer the weights. Without the barriers between the passes the layer, 1.4.357, reported a hazard on the
  marginal buffer through the framework's own messenger, which lets the call go on (the regions came out as the
  reference's); the framework then failed the run at its end, "The validation layer reported 1 error(s)", and stage 4
  stopped (b14, b15). The buffer's handle in the message, `0xd000000000d`, is this run's and may differ in yours.
- **The look-ups (b16 to b19).** Without the pi the shaded side is 0.7367, pi times its 0.2345. A look-up whose theta
  or phi is not the map's own takes the light of another direction: the sunlit side comes out 0.2639 and 0.2395.

@image 137-a01-lobe-panel-cosine.png,137-b01-map-panel-cosine.png Left: App A with the right panel cosine-weighted too (run a01). Right: App B with the right ball cosine-weighted too (run b01).

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/137a/Source/` (new) | `main.cpp`, `Glossy.hpp`, `Glossy.cpp`, `Shaders/glossy.comp` | 9 to 12 |
| `Apps/137b/Source/` (new) | `main.cpp`, `SkyLight.hpp`, `SkyLight.cpp`, `Shaders/rows.comp`, `Shaders/marginal.comp`, `Shaders/picture.comp` | 13 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README gives its shader's first lines and every constant: the set, the push
constants, the camera, the ball and the sky are the contract between the shader and its app, and the numbers the checks
read the picture by. App B's README gives the bindings and the push block its three shaders share, and the sky.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Neither app traces a ray: each ball is a sphere worked
out in the shader, so the device needs only compute. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 136](lesson:136) (an estimate as an average of samples, each divided by its pdf; uniform and
  cosine-weighted directions; every pixel its own random numbers) and [Lesson 39](lesson:39) (the microfacet BRDF: D,
  G, F and the division by 4 cos cos).
- App B uses [Lesson 40](lesson:40) (light from everywhere, looked up by a direction, and a diffuse [[surface]]'s light
  gathered over its hemisphere, times `albedo / pi`) and [Lesson 58](lesson:58) (a prefix sum in shared memory, in
  rounds, with a `barrier()` after the reads and one after the writes of every round; and two levels, here two
  dispatches with a barrier between).

`RunApps 137` runs both apps, App A and then App B, each through the five stages; `RunApps 137a` runs only App A. Run
`RunApps.bat 137a` (Linux: `./RunApps.sh 137a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Glossy.hpp` and `Glossy.cpp`. The class
`Apps::Glossy` declares two options of its own, `--samples` (directions a pixel, 64) and `--seed` (mixed into every
pixel's random numbers, 137); makes a device that can dispatch compute shaders; and each frame clears the whole target
to one dark grey and leaves it in the layout the framework expects. Its result: a captured frame of one colour. A device
that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The samples decide how much grain each panel keeps; the seed decides which random numbers they draw, so
   that a run can be repeated exactly, or with other numbers (Step 6).
3. **Only compute.** The ball is a sphere worked out in the shader, not traced: no extension, no feature. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks for a queue family that can dispatch. Drawing (graphics operations), on by default, stays
   asked for: Step 10's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 10 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Glossy.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Glossy`.
2. `Glossy.hpp`: the class `Glossy`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members, `samples_` of `64u` and
   `seed_` of `137u`.
3. `Glossy.cpp`: the constructor passes the name `"Glossy"` and a one-line brief to `App`,
   then calls `AddOption()` twice: `"samples"` into `samples_`, and `"seed"` into `seed_`, each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `0.1f` in red, green and blue and
   `1.f` in alpha, over its one level and one layer.
7. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Glossy`, derived from `FRG::Framework::App`, in `Source/Glossy.hpp` and `Source/Glossy.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples`, default 64, and `seed`, default 137 | the checks run with the defaults, and their ranges were measured at 64 samples. The seed's default is not checked: all 21 seeds tried passed all six checks, every one a region check (Step 6).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame. A second `Submit` is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`).

@checks App A's spec has no shader method checks, so stage 3 has nothing to look for: the app runs, and its grey frame is checked.

@hint
Lesson 136's App A started the same way, with three extensions more. `AddOption` takes the option's name without its
dashes, a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setter,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Glossy>(argc, argv)

Glossy(): App("Glossy", "A gold ball three times: ...")
    AddOption("samples", "Directions a pixel", samples_)              64
    AddOption("seed", "Mixed into every pixel's random numbers", seed_) 137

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

@seen Every stage runs: the spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. 1 of 6: an even grey has no grain at all, so "The lobe's directions leave little grain" passes by accident.

## Step 10 · The picture, the pipeline, and a mirror of gold {think}

@job
Everything a frame needs, and the shader in its first form. `MakePicture`: the width checked against three square
panels, the samples against 0, and an image the shader writes. `MakePipeline`: the set (the picture at binding 0), the
groups, and the compute pipeline from `Shaders/glossy.comp` with 8 bytes of push constants. Each frame pushes the
samples and the seed, dispatches, and blits the picture onto the target. `Shaders/glossy.comp`, new: its first lines
and the camera, ball and sky constants as the README gives them, but for `kPi` and `kRoughness`, which Step 11 adds;
one invocation a pixel. Each pixel finds its panel, its camera ray, and where the ray meets the ball: off the ball the
sky; on it, for now, a perfect mirror of gold, the sky in the mirror direction times F0. A width that is not three
times the height, or `--samples 0`, ends `Setup` with `InvalidArgument`; a size the GPU cannot dispatch, with
`NotSupported`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. With `--window` the target is a
   swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16):
   so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and the frame blits it onto the target, pixel
   for pixel, as Lesson 136's apps did.
2. **One invocation a pixel.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up,
   and `ValidateDispatch` (Step 11 there) checks them against the GPU's limits: 768 by 256 is 96 by 32 groups.
3. **Three panels, one camera.** The panel is the pixel's x over a third of the width. Inside its panel each pixel's
   centre runs from -1 to 1 across and down; the ray from `kEye`, (0, 0, 4), goes through
   `(screen.x kTanHalf, -screen.y kTanHalf, -1)`, so the row counts down and the ray's y up.
4. **A ball without a ray query.** The ball is the sphere of radius 1 about the origin. A ray `kEye + t d` meets it
   where `t^2 + 2 t (kEye . d) + kEye . kEye - 1 = 0`: with `b = kEye . d` and `c = kEye . kEye - 1`, no hit when
   `b^2 - c` is below 0, else the nearer `t = -b - sqrt(b^2 - c)`. At that point the normal is the point itself (the
   radius is 1), and v, towards the eye, is the ray turned round.
5. **A mirror first.** A perfect mirror sends to the eye the light from one direction only, `reflect(ray, n)`: the
   gold ball as a mirror is the sky there times F0, (1.00, 0.71, 0.29). It shows the scene is right, the sun's
   [[reflection]] up and to the left, before Step 11 makes each pixel an estimate.
6. **The tools, all built before.** `ImageBuilder()` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) describes the
   picture, and its `Build` returns a `Core::Result<Image>`. `DescriptorSetLayoutBuilder()`
   ([Lesson 30](lesson:30#step-11), Steps 11 and 14) returns a `Core::Result<DescriptorSetLayout>`;
   `DescriptorAllocatorBuilder()` (Step 17 there) an allocator, whose `Allocate` (Step 18 there) returns a
   `Core::Result<VkDescriptorSet>`; `DescriptorWriter()` ([Lesson 31](lesson:31#step-11), Steps 11 and 13) writes the
   set with `WriteImage` and `Update`, and returns nothing. `QueryComputeLimits()` of the physical device,
   `Device().PhysicalHandle()` ([Lesson 55](lesson:55#step-10), Step 10), returns the `ComputeLimits` that
   `ValidateDispatch` needs; `ValidateDispatch` returns a list of problems, empty when the dispatch fits.
   `ComputePipelineBuilder()` (Step 13 there) returns a `Core::Result<Pipeline>`, with the shader at `ShaderPath()`
   ([Lesson 37](lesson:37#step-13), Step 13), the shader's path inside the app's `Source` folder.

@plan
1. `Glossy.hpp`: the struct `Push`: `uint32_t` `samples` and `seed`; private `MakePicture()` and `MakePipeline()`; the
   members `picture_`, `setLayout_`, `sets_`, `set_`, `shade_` and `groups_`.
2. `Glossy.cpp`: `kPanels` of `3u`, `kGroup` of `8u`, and a `static_assert` that `Push` is `8u` bytes.
3. `Setup`: two more steps, `"picture"` and `"pipeline"`.
4. `MakePicture`: if the width is not `kPanels` times the height, return `InvalidArgument`; the same if `samples_` is
   `0u`. Then an `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
5. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, for `VK_SHADER_STAGE_COMPUTE_BIT`;
   an allocator of one set with one storage image; the set allocated; the picture's view written at binding 0 in
   `VK_IMAGE_LAYOUT_GENERAL`.
6. `DispatchFor()` of the target's size and `kGroup` by `kGroup` by `1u` into `groups_`; `QueryComputeLimits()` of
   the device's `PhysicalHandle()` ([Lesson 55](lesson:55#step-10), Step 10); if `ValidateDispatch()` of the groups, the
   group size and those limits lists a problem, return `NotSupported` with the first; log the groups and the samples.
7. A `ComputePipelineBuilder()` with the shader at `ShaderPath()` of `"Shaders/glossy.comp"`, the set layout, and a
   push-constant range for the compute stage, at `0u`, the size of `Push`; built into `shade_`.
8. `ExecuteIteration`, in place of Step 9's clear: a `Push` of `samples_` and `seed_`; the picture from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the pipeline; `vkCmdBindDescriptorSets()` with
   the set; `vkCmdPushConstants()` of the push; `vkCmdDispatch()` of `groups_`; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
9. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the
   whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
10. `Shaders/glossy.comp`, new: the first lines as the README gives them, with `kEye`, `kTanHalf`, `kF0` and the sky's
    six constants, but not `kPi` or `kRoughness`, which Step 11 adds. `Sky()` of a direction: `kGround` below the
    horizon, else `mix()` of `kHorizon` and `kZenith` by `sqrt()` of its y; plus `kSunLight` where its `dot()` with
    the sun's unit direction is above `kSunCos`.
11. `main`: the pixel from `gl_GlobalInvocationID`; the size from `imageSize()`; an invocation outside it returns. The
    panel's width is a third of the image's; the panel is the pixel's x over it.
12. The ray: the pixel's centre in its panel, from -1 to 1 both ways; the direction, `normalize()` of x times
    `kTanHalf`, minus y times `kTanHalf`, and `-1.0`.
13. `b` is the `dot()` of `kEye` and the ray, `c` that of `kEye` with itself less `1.0`. If `b` squared less `c` is
    below `0.0`: `imageStore()` of the sky in the ray's direction, each channel at most `1.0`, alpha `1.0`, and return.
14. Else the normal `n` is `normalize()` of `kEye` plus the nearer root times the ray; `v` is the ray turned round. For
    now `imageStore()` of the sky at `reflect()` of the ray about `n`, times `kF0`, each channel at most `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8`, and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way (the windowed blit was not run here: the machine has no display).
the width three times the height | the shader's panels are a third of the width each and square, and the checks read them at 768 by 256.
the push block: two `uint`s, `samples` then `seed`, 8 bytes | the shader's `push_constant` block in the README; `Glossy::Push` must lay its bytes out the same: the `static_assert` holds its size to 8 bytes; the order, `samples` then `seed`, is yours to keep.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture at the places, and with the light, these numbers give.
the camera's ray through the pixel's centre in its panel, y turned so that the row counts down | the three panels must show the same ball at the same pixels, since the checks read the same region of each.

@checks Three checks pass, all by accident: a mirror has no grain, and below the centre a mirror of gold shows the even ground times F0, close to what the estimates give there (both means). The highlight, the rim and the left panel's grain fail: a mirror's sun is a white disc, not a glossy highlight, and has no grain.

@hint
Lesson 136's App A made its picture, set and blit the same way. A ray that misses shows the sky in its own direction:
the ground below the middle of the picture, the gradient above. The trap: `reflect()` takes the incoming direction,
the ray itself, not v.

@pseudo
MakePicture: width == 3 x height and samples_ > 0, else InvalidArgument
    ImageBuilder: target's size, R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC,
                  "picture" -> picture_

MakePipeline:
    set layout: 0 storage image (compute); allocator of 1 set
    set_ = Allocate; write picture view (GENERAL) at 0
    groups_ = DispatchFor({width, height, 1}, {8, 8, 1}); ValidateDispatch
    shade_ = ComputePipelineBuilder: "Shaders/glossy.comp", the layout,
             push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: push = {samples_, seed_}
    picture UNDEFINED -> GENERAL; bind, set, push, dispatch(groups_)
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST
    blit, NEAREST; target -> FinalLayout(); submit

glossy.comp main:
    pixel, size; outside: return
    panelWidth = size.x / 3; panel = pixel.x / panelWidth
    screen = ((pixel.x - panel * panelWidth, pixel.y) + 0.5)
             / (panelWidth, size.y) * 2 - 1
    ray = normalize(screen.x * kTanHalf, -screen.y * kTanHalf, -1)
    b = dot(kEye, ray); c = dot(kEye, kEye) - 1
    b * b - c < 0: imageStore(min(Sky(ray), 1)); return
    n = normalize(kEye + (-b - sqrt(b * b - c)) * ray); v = -ray
    for now: imageStore(min(Sky(reflect(ray, n)) * kF0, 1))

@mine

@seen Three gold mirrors, the same in each panel: the sky's gradient above, the ground below, the sun a small white disc up and to the left. 3 of 6.

## Step 11 · Lesson 39's model, and the estimate two ways {think}

@job
`Shaders/glossy.comp` again: each pixel on the ball becomes a Monte Carlo estimate. The pixel's own random numbers;
Lesson 39's microfacet BRDF; 64 directions about the normal, uniform in the left panel and cosine-weighted in the
middle one, each sample `f x Sky(l) x cos(theta) / pdf`, with the pdf of the way it was drawn; a direction below the
[[surface]] adds nothing and still counts. The estimate is the sum over the samples. For now the right panel is
cosine-weighted too: Step 12 gives it the lobe's directions.

@idea
1. **A pixel's own numbers.** As Lesson 136's App A ([Lesson 136](lesson:136#step-11), Step 11): the state starts as
   a hash of the pixel's index, y times the width plus x, exclusive-or'd with the seed; each number is the state hashed
   again, its top 24 bits over 2^24, from 0 to just under 1. No two pixels start from the same state, so no two draw
   the same directions.
2. **Directions about the normal.** A direction "cos(theta) c, angle phi" is built about +z, `(cos(phi) s, sin(phi) s,
   c)` with `s = sqrt(1 - c^2)`, then turned onto n by Duff and others' basis, as Lesson 136's App A did.
3. **Two ways to draw, each with its pdf.** Uniform: cos(theta) uniform from 0 to 1, since equal heights of a
   hemisphere hold equal areas: pdf `1 / (2 pi)` ([Lesson 135](lesson:135#step-2), Step 2). Cosine-weighted:
   cos(theta) the square root of a uniform number: pdf `cos(theta) / pi`. Divided by its own pdf, each way averages
   the integral (Step 2).
4. **Lesson 39's model, a metal.** [Lesson 39](lesson:39#step-9), Step 9, whole, but with no diffuse part, since gold
   is a metal: `a = roughness^2`, GGX's D, Smith's G with Schlick's factors and `k = (roughness + 1)^2 / 8`,
   Schlick's F with the coloured F0, and `D G F / max(0.001, 4 (n . l)(n . v))`, every cosine kept from going below 0.
5. **Every sample counts.** A direction below the [[surface]] brings no light, and is still one of the 64: the estimate
   is the sum over all of them. Divided only by those that counted, the average is of the directions above the [[surface]]
   alone, a different question: the rim, where many fall below, comes out too bright (run a10, 0.2223).

@plan
1. Add `kPi` and `kRoughness` as the README gives them.
2. `Hash()` and `Random()` as the README gives them, `Random()` taking the state `inout`.
3. `AboutNormal()` of a direction about +z and a normal, Duff and others' basis as Lesson 136's App A; `Around()` of a
   cosine, an angle and a normal: the sine from `sqrt()` of 1 less the cosine squared, kept from going below `0.0`, and
   the direction about +z given to `AboutNormal()`.
4. `D()` of the cosine n . h; `G1()` of a cosine; `Brdf()` of n, v and l: h, the four cosines each kept from going
   below `0.0`, F, and D times both G1s times F over `max()` of `0.001` and 4 times n . l times n . v.
5. In `main`, in place of the mirror: the state, `Hash()` of the pixel's index, exclusive or the seed; a sum from
   `0.0`.
6. `samples` times: in panel 0, the direction `Around()` of a number, 2 pi times the next, n; the pdf 1 over 2 pi. In
   the other panels, for now, `Around()` of `sqrt()` of 1 less a number, 2 pi times the next, n; the pdf `dot()` of n
   and l, kept from going below `0.0`, over pi.
7. The cosine, `dot()` of n and l; if it is `0.0` or below, or the pdf is, go on to the next sample. Else add
   `Brdf()` times `Sky()` of l times the cosine over the pdf.
8. The estimate is the sum over `samples`; `imageStore()` it, each channel at most `1.0`, alpha `1.0`.

@rules
== Lesson 136: an estimate
uniform: cos(theta) the first number, the angle 2 pi times the second; pdf `1 / (2 pi)` | the hemisphere has 2 pi of solid angle. Measured with `1 / pi`: the left panel's region 0.0827, half its 0.1655, and "Uniform samples are divided by 1 / (2 pi)" fails (run a06).
cosine-weighted: cos(theta) the square root of 1 less the first number, the angle 2 pi times the second; pdf `cos(theta) / pi` | its directions bunch towards the normal as `cos(theta)` does. Measured with `1 / pi`: 0.1298, and "Cosine-weighted samples are divided by cos(theta) / pi" fails (run a07).
every sample `f x L x cos(theta) / pdf` | the integrand has the cosine. Measured without it: 1 of 6 (run a09).
a direction below the [[surface]] adds 0 and still counts; the estimate is the sum over `samples` | measured divided by the samples that counted: the rim 0.2223, and "The ball's rim keeps Lesson 39's G" fails (run a10).
the state `Hash()` of the pixel's index, exclusive or the seed | measured with the seed alone: every pixel the same directions, the left panel's spread 0.0076, and "Every pixel draws its own directions" fails (run a08).
== Lesson 39: the BRDF
`a` the roughness squared, in D | measured with `a` the roughness, in D and in Step 12's draw: the highlight 0.5168, 2 of 6 (run a13).
G, both factors, `k = (roughness + 1)^2 / 8` | measured with G left out: the rim 0.4046, and "The ball's rim keeps Lesson 39's G" fails (run a11).
the division by `max(0.001, 4 (n . l)(n . v))` | measured without it: 1 of 6 (run a14).
F, Schlick's, with `kF0` | measured with F held at F0: the rim 0.1899, inside its range: 6 of 6 (run a12). Gold [[reflects]] most of the light at every angle, so the rim changes by about 0.01: checked only by reading it.

@checks "The ball's rim keeps Lesson 39's G", "Cosine-weighted samples are divided by cos(theta) / pi", "Uniform samples are divided by 1 / (2 pi)" and "Every pixel draws its own directions" pass. The right panel, cosine-weighted for now, fails its two: cosine-weighted, as the middle panel is, its grain is 0.0527, and its highlight 0.7605.

@hint
Every function of this step is one formula of Lesson 39's Step 9 or one draw of Lesson 135's Step 2; write them one at
a time. GLSL's `pow(x, 5.0)` is x to the fifth. The trap: the `continue` must not skip the count; the estimate is
divided by `push.samples`, however many samples added light.

@pseudo
Hash, Random: as the README
Around(c, phi, n): s = sqrt(max(0, 1 - c * c))
    return AboutNormal((cos(phi) * s, sin(phi) * s, c), n)
D(nh): a = kRoughness^2; d = nh * nh * (a * a - 1) + 1
       return a * a / (kPi * d * d)
G1(c): k = (kRoughness + 1)^2 / 8; return c / (c * (1 - k) + k)
Brdf(n, v, l): h = normalize(v + l); nl, nv, nh, hv each max(..., 0)
    F = kF0 + (1 - kF0) * pow(1 - hv, 5)
    return D(nh) * G1(nl) * G1(nv) * F / max(0.001, 4 * nl * nv)

main, after n and v:
    state = Hash(pixel.y * size.x + pixel.x) ^ push.seed; sum = 0
    for s in 0 .. samples - 1:
        panel 0: l = Around(Random, 2 pi Random, n); pdf = 1 / (2 pi)
        else:    l = Around(sqrt(1 - Random), 2 pi Random, n)
                 pdf = max(dot(n, l), 0) / kPi        (until Step 12)
        c = dot(n, l); c <= 0 or pdf <= 0: continue
        sum += Brdf(n, v, l) * Sky(l) * c / pdf
    imageStore(min(sum / samples, 1))

@mine

@seen Three grainy gold balls, the sun's highlight a speckled patch in each; the left panel the grainiest. 4 of 6: the right panel's two checks wait for Step 12.

## Step 12 · Directions from the lobe {think}

@job
`Shaders/glossy.comp` again: the right panel, panel 2, now draws its directions from the ball's own GGX lobe, each
with that lobe's pdf, while the other two panels stay as they are. Nothing else changes: the same sample, the same sum,
the same 64. This is the step that teaches the technique, and the right panel's grain check is the one that fails
without it.

@idea
1. **A facet normal first.** GGX describes where the facets face, not where the light goes. So the draw takes a facet
   normal h, at the angle theta_h from n, with the chance D(h) cos(theta_h): `cos(theta_h)^2 = (1 - u) / (1 +
   (a^2 - 1) u)` for a uniform u, the angle around n uniform. Near u = 0 that is 1, h along n; as u grows h leans
   further, and how fast depends on a: a narrow lobe for a small a.
2. **Then the light's direction.** A mirror facet facing h sends light from `l = reflect(-v, h)` to the eye. Most of
   the l drawn this way land where the lobe sends the most light; some land below the [[surface]] and add nothing, but
   still count.
3. **The pdf of l, not of h.** h was drawn with the density `D(h) cos(theta_h)` over facet normals. Turning h by a
   small angle turns l by twice that, and a patch of facet normals becomes a patch of light directions `4 (v . h)`
   times larger, so the density over light directions is `D(h) cos(theta_h) / (4 (v . h))`. Divided by the pdf of h
   instead, the samples are `4 (v . h)` times too small: the highlight 0.3978 (run a02).
4. **What is left.** `f cos(theta) / pdf` comes to `F G (v . h) / ((n . v)(n . h))`: D, the steep part, is gone,
   and what is left changes slowly. That is why the right panel is nearly smooth, 0.0122 where, cosine-weighted as the middle
   panel is, it was 0.0527 with the same 64 samples.

@figure ggx

@plan
1. In `main`, before the loop: `a`, `kRoughness` squared.
2. In the loop, panel 1 alone keeps the cosine-weighted draw; a third branch for panel 2:
3. u is a number; h is `Around()` of `sqrt()` of 1 less u, over 1 plus `a` squared less 1 times u; the angle 2 pi
   times the next number; n.
4. l is `reflect()` of v turned round, about h.
5. n . h and h . v, each kept from going below `0.0`; the pdf is `D()` of n . h times n . h over `max()` of
   1e-8 and 4 times h . v.

@rules
the draw: `cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u))`, `a` the roughness squared | it is the lobe's own shape, D cos. Measured with `a` in place of `a^2` in the draw alone: a wider lobe than the pdf's, the highlight 0.5168 and the grain 0.0333, 3 of 6 (run a04).
`l = reflect(-v, h)` | the light comes to the eye by the facet's mirror. Measured with l = h: the highlight 0.7890, the rim 0.0215, 3 of 6 (run a05).
the pdf `D(h) cos(theta_h) / (4 (v . h))` | it is the density l was drawn with. Measured without the `4 (v . h)`: the highlight 0.3978, 4 of 6 (run a02); with the cosine pdf in its place: white, 4 of 6 (run a03).
the lobe's draw in panel 2 alone | measured with panel 2 cosine-weighted too, Step 11's state: its grain 0.0527, and "The lobe's directions leave little grain" fails (run a01).
a pdf of 0 or below skipped | `D(h)` is above 0 for every h above the [[surface]], and `max(1e-8, ...)` keeps the division finite. Measured without the guard: 6 of 6, every value the same (run a15): with these draws no pdf comes out 0, so it is checked only by reading it.

@checks "The lobe's directions leave little grain" and "The lobe's samples are weighed by the lobe's own pdf" start passing: all six pass.

@hint
`(1.0 - u) / (1.0 + (a * a - 1.0) * u)` under one `sqrt()`, and `Around()` does the rest. GLSL's `reflect(i, n)`
takes the incoming direction, here `-v`. The trap: the pdf goes with the draw, so it is the pdf of l, with the
`4 (v . h)`, and only panel 2 uses it.

@pseudo
before the loop: a = kRoughness * kRoughness
in the loop, panel 1 as before, then:
    panel 2: u = Random(state)
             h = Around(sqrt((1 - u) / (1 + (a * a - 1) * u)),
                        2 pi Random(state), n)
             l = reflect(-v, h)
             nh = max(dot(n, h), 0); hv = max(dot(h, v), 0)
             pdf = D(nh) * nh / max(1e-8, 4 * hv)

@mine

@seen The right ball turns smooth and glossy, the sun's highlight a soft round glow, with the same 64 samples as its grainy neighbours. App A passes all five stages, 6 of 6.

## Step 13 · App B: the app, and a device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `SkyLight.hpp` and `SkyLight.cpp`. The class
`Apps::SkyLight` declares the same two options as App A, `--samples` (directions a pixel of each ball, 64) and `--seed`
(137); makes a device that can dispatch; and each frame clears the target to one dark grey and leaves it in the layout
the framework expects. A device that cannot be made comes back from `Setup` as an error.

@idea
1. **Only compute, again.** The map, its sums and the balls are all compute shaders, and the ball is worked out, not
   traced: `ComputeOperations()`, and no extension.
2. **The same shape as App A.** The class, `main`, two options read into members before `Setup`, `RunSteps`, and the
   clear of Step 9, a stand-in until Step 14 draws.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `SkyLight.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::SkyLight`.
2. `SkyLight.hpp`: the class `SkyLight`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration`, and two `uint32_t` members, `samples_` of `64u` and `seed_` of `137u`.
3. `SkyLight.cpp`: the constructor passes `"SkyLight"` and a one-line brief to `App`, and
   calls `AddOption()` of `"samples"` into `samples_` and of `"seed"` into `seed_`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`, `ComputeOperations()`, given to
   `CreateDevice()`, [[moved]] in.
5. `ExecuteIteration`: as Step 9's: begin the command buffer; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`,
   cleared to `0.1f` grey, to its `FinalLayout()`; end it; return what `Submit()` returns.

@rules
the class `Apps::SkyLight` in `Source/SkyLight.hpp` and `Source/SkyLight.cpp`; the options `samples`, default 64, and `seed`, default 137 | the README asks for these names; the checks run with the defaults; with all 21 seeds tried the five region checks passed, and the other five read no random numbers (Step 6).

@checks App B's spec has no shader method checks either: the app runs, and its grey frame is checked.

@hint
Step 9 again, with a new name.

@pseudo
main(argc, argv): return Run<Apps::SkyLight>(argc, argv)
SkyLight(): App("SkyLight", "A ball under a sunset sky: ...")
    AddOption("samples", "Directions a pixel of each ball", samples_)
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)
Setup: RunSteps("Setup", { "device": features.ComputeOperations();
                           return CreateDevice(move(features)) })
ExecuteIteration: as Step 9's: the target cleared to (0.1, 0.1, 0.1, 1)

@mine

@seen Every stage runs, and the grey frame is checked. 1 of 10: an even grey has no grain, so "The map's own directions leave little grain on the sunlit side" passes by accident.

## Step 14 · The buffers, the map, and the picture {think}

@job
`MakeResources`: the size checked (512 by 512) and the samples against 0; the picture, and three storage buffers the
GPU alone uses: the map (one `vec4` a texel of 256 by 128), the rows (one float a texel) and the marginal (2 x 128 + 1
floats). `MakePipelines`: one set for every shader of the app (the picture at binding 0, the three buffers at 1, 2 and
3), the picture's groups, and two compute pipelines, `Shaders/rows.comp` and `Shaders/picture.comp`, each with 8 bytes
of push constants. Each frame: `rows.comp` as one group a row, a memory barrier, `picture.comp`, and the blit.
`Shaders/rows.comp`, new: each invocation one texel, its light (the sky in its direction) and its weight.
`Shaders/picture.comp`, new: the map across the top, each texel 2 by 2 pixels; for now black under it.

@idea
1. **A map in a buffer.** 256 columns of longitude by 128 rows of latitude, row 0 at the zenith: texel (c, r) is the
   sky in the direction `theta = pi (r + 0.5) / 128` from the zenith and `phi = 2 pi (c + 0.5) / 256` around,
   `(sin theta cos phi, cos theta, sin theta sin phi)`. A plain storage buffer, row after row, is enough: every read
   is of one whole texel, with no filtering, unlike Lesson 40's cube map, which a sampler reads
   ([Lesson 40](lesson:40#step-2), Step 2); Step 17 draws whole texels.
2. **A weight beside the light.** Each texel's `a` holds its weight, the light's brightness
   `dot(light, (0.2126, 0.7152, 0.0722))` times `sin(theta)`: a texel near a pole covers less of the sphere than one at
   the horizon, by `sin(theta)`, and Step 17 draws texels in proportion to the light they bring.
3. **One group a row.** `rows.comp` runs 128 groups of 256: the group is the row, the invocation the column. Step 15
   adds the row's prefix sum in the same group, which is why a row is one group.
4. **A barrier between the passes.** `picture.comp` reads what `rows.comp` wrote. Two dispatches in one command buffer
   may overlap unless a barrier orders them: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the
   compute shader's storage writes to its storage reads and writes.
5. **The buffers are the GPU's own.** Device local, written and read only by shaders: no `HostBuffer`. The CPU never
   sees them.

@plan
1. `SkyLight.hpp`: the struct `Push`, `uint32_t` `samples` and `seed`; private `MakeResources()` and
   `MakePipelines()`; the members `picture_`, `map_`, `rows_`, `marginal_`, `setLayout_`, `sets_`, `set_`,
   `rowSums_`, `draw_` and `groups_`.
2. `SkyLight.cpp`: `kMapWidth` of `256u`, `kMapHeight` of `128u`, `kGroup` of `8u`, a `static_assert` that `Push` is
   `8u` bytes; `Setup`: the steps `"resources"` and `"pipelines"`.
3. `MakeResources`: if the target is not `512u` by `512u`, or `samples_` is `0u`, return `InvalidArgument`. The
   picture as App A's.
4. A `BufferBuilder()` ([Lesson 15](lesson:15#step-10), Step 10) for each buffer: its size, the usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, `GpuMemory::MemoryUsage::DeviceLocal`, a name. `map_`: 4 floats a texel;
   `rows_`: one float a texel; `marginal_`: twice `kMapHeight` and one floats.
5. `MakePipelines`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and bindings 1, 2 and 3,
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, all for the compute stage; an allocator of one set with one image and three
   buffers; the set; `WriteImage()` of the picture at 0 in `VK_IMAGE_LAYOUT_GENERAL`, `WriteBuffer()` ([Lesson 31](lesson:31#step-11),
   Step 11) of each buffer, whole, at 1, 2 and 3, as `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`.
6. `DispatchFor()`, `QueryComputeLimits()` and `ValidateDispatch()` as App A's; a log line of the map's size and the samples.
7. A lambda that builds a pipeline from a shader path, the set layout and the push range; `rowSums_` from
   `"Shaders/rows.comp"`, `draw_` from `"Shaders/picture.comp"`.
8. `ExecuteIteration`: a `Push` of `samples_` and `seed_`; a lambda that binds a pipeline, the set, the push constants,
   and dispatches; `rowSums_` as `kMapHeight` by `1u` groups; `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage and storage
   reads and writes; the picture to `VK_IMAGE_LAYOUT_GENERAL`, `draw_` as `groups_`, to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the blit and the target as App A's.
9. `Shaders/rows.comp`, new: version 450, local size 256; the map at binding 1,
   `writeonly`, a `vec4` array `texel`; `kPi`, `kWidth` and `kHeight`, and the sky's six constants and `Sky()` as the
   README gives them.
10. `main`: the column is the local invocation's x, the row the group's x; theta, phi and the direction; the light is
    `Sky()` there; the weight `dot()` of the light and the brightness weights, times `sin()` of theta; the texel at the
    row times `kWidth` plus the column holds the light and the weight.
11. `Shaders/picture.comp`, new: local size 8 by 8; the picture at binding 0 and the map at binding 1, `readonly`;
    `kWidth`, `kHeight`, `kMapRows` of `256` and `kStrip` of `16`. Outside the image, return. Above row `kMapRows`:
    the texel at half the pixel's y and half its x, its light, each channel at most `1.0`; return. Below, for now,
    black.

@rules
== The app
the map: 256 by 128 `vec4`s, rgb the light and a the weight; the rows: one float a texel; the marginal: 128 row totals, 128 sums, the total | the README's [[layout]]: every shader of the app reads them so.
one set, the picture at binding 0 and the three buffers at 1, 2 and 3, for all three pipelines | the README's bindings.
a memory barrier, compute storage writes to compute storage reads and writes, between `rows.comp` and the next dispatch | the next pass reads what this one wrote. Measured with the barrier between the two passes of Step 15 left out: the layer reports through the framework's own messenger, which lets the dispatch go on, and the framework fails the run at its end ("The validation layer reported 1 error(s)"), so stage 4 stops: "vkCmdDispatch(): WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer 0xd000000000d[marginal], which was previously written by another vkCmdDispatch command" (run b14, layer 1.4.357; the handle is that run's and may differ in yours).
== The shaders
texel (c, r): theta `pi (r + 0.5) / 128` from the zenith, phi `2 pi (c + 0.5) / 256`, the direction `(sin theta cos phi, cos theta, sin theta sin phi)` | row 0 must be the zenith: Step 16 looks texels up by direction the same way. Measured with the map made from the nadir up: the sun's pixel not white and the top rows 0.1699, "The map has the sun where its direction puts it" and "The map's top rows are the zenith" fail (run b18).
the map drawn 2 by 2 pixels a texel in rows 0 to 255 | the checks read the sun at pixel (230, 111), texel (115, 55), and the zenith in the top 16 rows.

@checks "The map has the sun where its direction puts it" and "The map's top rows are the zenith" start passing; the grain check still passes by accident, on black.

@hint
The buffers are three calls of one `BufferBuilder` chain with different sizes: a lambda keeps it short, as Lesson
136's App B made its pipelines. In `rows.comp`, `gl_LocalInvocationID.x` is the column and `gl_WorkGroupID.x` the row.
The trap: the map's row 0 is the zenith, the top of the picture, so theta grows with the row.

@pseudo
MakeResources: target 512 x 512 and samples_ > 0, else InvalidArgument
    picture as App A's
    buffer(bytes, name): BufferBuilder: bytes, STORAGE_BUFFER,
                         DeviceLocal, name
    map_ = buffer(256 * 128 * 16, "map"); rows_ = buffer(256 * 128 * 4)
    marginal_ = buffer((2 * 128 + 1) * 4, "marginal")

MakePipelines: layout 0 image, 1 2 3 buffers (compute); one set;
    write the picture (GENERAL) and the three buffers, whole
    groups_ = DispatchFor(512 x 512, 8 x 8); ValidateDispatch
    rowSums_ = make("Shaders/rows.comp")
    draw_ = make("Shaders/picture.comp")

ExecuteIteration: push = {samples_, seed_}
    run(rowSums_, 128 x 1); RecordMemoryBarrier(compute W -> compute RW)
    picture UNDEFINED -> GENERAL; run(draw_, groups_); -> TRANSFER_SRC
    the blit as App A's

rows.comp: column = local x; row = group x
    theta = pi (row + 0.5) / 128; phi = 2 pi (column + 0.5) / 256
    light = Sky(direction); weight = brightness(light) * sin(theta)
    map.texel[row * 256 + column] = (light, weight)

picture.comp: y < 256: imageStore(min(map.texel[y/2 * 256 + x/2].rgb, 1))
    else, for now: black

@mine

@seen The sunset sky across the top, the sun a small white disc left of the middle, the ground below the horizon; black under it. 3 of 10.

## Step 15 · The prefix sums {think}

@job
`rows.comp` again: after its texel, each group works out its row's inclusive prefix sum of the weights in shared
memory, divides every entry by the row's total, and writes the entries into the rows buffer and the total into the
marginal's `rowTotal`. `Shaders/marginal.comp`, new: one group of 128 does the same over the 128 row totals, into the
marginal's `cdf`, and writes the map's total. The frame runs it between `rows.comp` and the picture, with a barrier on
each side. `picture.comp` draws the two sums as strips under the map: the rows' prefix sum, and the sun row's.

@idea
1. **A prefix sum turns weights into a table to draw from.** Entry k of a row's inclusive prefix sum is the sum of the
   weights of texels 0 to k; over the row's total it climbs from near 0 to exactly 1, and each texel owns the step from
   the entry before it to its own: a step as tall as its share of the row. A uniform number u falls in texel k's step
   with exactly that chance. Step 17 searches the table.
2. **Lesson 58's rounds.** [Lesson 58](lesson:58#step-4), Step 4: at distance 1, 2, 4 ... 128, each invocation adds
   the running total that far to its left. After the round at distance d, each entry holds the sum of the 2d entries
   ending at it, so after 8 rounds it holds all 256. A `barrier()` after the weights are written, then in every round
   one after the reads (no invocation may overwrite an entry another has not read yet) and one after the writes (the
   next round reads this round's totals).
3. **Two levels.** A row is one group, but the rows' totals meet only after every group has finished, and nothing in
   one dispatch lets a group wait for another ([Lesson 58](lesson:58#step-6), Step 6). So a second dispatch,
   `marginal.comp`, sums the 128 totals the same way, after a barrier; a third, the picture, reads both, after another.
4. **Divided by the last entry.** Each entry over the total ends the table at 1: the last entry is the total over
   itself. Not divided, the table runs to the row's total, and a number u
   below 1 never reaches most of it.
5. **The strips.** Under the map, rows 256 to 271: the rows' prefix sum, 4 pixels a row, times (0.6, 0.9, 1.0); rows
   272 to 287: row 55's, the sun's, 2 pixels a texel, times (1.0, 0.75, 0.4). Each climbs from 0 to 1, with a jump at
   the sun.

@figure mapdraw

@plan
1. `rows.comp`: the rows at binding 2, `writeonly`, a float array `cdf`; the marginal at binding 3, `writeonly`, with
   `rowTotal` and `cdf` of 128 floats and `total`, as the README gives it; a `shared` array `running` of 256 floats.
2. After the texel: `running` at the column is the weight; `barrier()`. For a distance from `1u` while below `kWidth`,
   doubling: `add` is the entry the distance to the left, or `0.0` where there is none; `barrier()`; the entry at the
   column plus `add`; `barrier()`.
3. The total is the last entry; the rows' `cdf` at the row times `kWidth` plus the column is the entry over the total.
   Invocation `0u` writes the total into `rowTotal` at the row.
4. `Shaders/marginal.comp`, new: local size 128; the marginal at binding 3, read and written; `running` of 128 floats.
   The entry at the row is `rowTotal` at the row; the same rounds, distances from `1u` while below `128u`; the
   marginal's `cdf` at the row is the entry over the last; invocation `0u` writes the total.
5. `SkyLight.hpp`: one more pipeline, `rowTotals_`. `MakePipelines`: built from `"Shaders/marginal.comp"`.
6. `ExecuteIteration`: after the barrier that follows `rowSums_`, `rowTotals_` as one group, and the same barrier
   again.
7. `picture.comp`: the rows at binding 2 and the marginal at binding 3, both `readonly`; `kSunRow` of `55u` and
   `kBallsTop`, `kMapRows` plus two strips. Under the map: rows up to `kMapRows` plus `kStrip`, the marginal's `cdf`
   at x over 4 times the blue-white; up to `kBallsTop`, the rows' `cdf` at `kSunRow` times `kWidth` plus x over 2
   times the orange; for now black under them.

@rules
== Lesson 58: the rounds
a `barrier()` after a round's reads, before its writes | measured without it, in `rows.comp`: both checks of the sun row's strip fail, 6 of 10 (run b08); in `marginal.comp`: "The rows' prefix sum climbs from 0 to 1" fails, 7 of 10 (run b20). A race: another run, or another GPU, need not repeat these numbers.
a `barrier()` after a round's writes, before the next round | measured without it, in `rows.comp`: the sunlit side 0.2172, 9 of 10 (run b09). A race.
a `barrier()` after the weights are written, before the first round | measured without it: 10 of 10 (run b10). This GPU happened to have every weight written before any read; it is still a data race ([Lesson 58](lesson:58#step-6), Step 6), so it is checked only by reading it.
the distances 1 to 128 along a row, 1 to 64 down the rows | measured with the rows' rounds stopping at 64: the sunlit side 0.2172, 9 of 10 (run b13); the marginal's at 32: 0.0724, 8 of 10 (run b22).
the inclusive sum, each entry over the last | measured not divided, in the rows: both checks of the sun row's strip fail, 6 of 10 (run b12); in the marginal: both checks of the rows' strip, 6 of 10 (run b21). An exclusive sum, each entry without its own weight, passed, 10 of 10 (run b11): the table is then one texel late, each texel drawn with its left neighbour's chance; a row's texel 0 is never drawn and its last texel takes two shares. Both are wrong only where neighbours differ, at the sun's edge and at phi = 0, where they are nearly equal: checked only by reading it.
== The passes
a barrier between `rows.comp` and `marginal.comp`, and between `marginal.comp` and the picture | measured without the first: stage 4, "WRITE_AFTER_WRITE hazard detected ... [marginal]" (run b14); without the second: stage 4, "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xd000000000d[marginal], which was previously written by another vkCmdDispatch command" (run b15), both layer 1.4.357, through the framework's own messenger, which lets the call go on; the framework fails the run at its end.
the strips: the marginal's `cdf` in rows 256 to 271, 4 pixels an entry, times (0.6, 0.9, 1.0); row 55's `cdf` in rows 272 to 287, 2 pixels an entry, times (1.0, 0.75, 0.4) | the checks read them: row 264 and row 280, one row of each strip, must never fall, and end at (153, 230, 255) and (255, 191, 102).

@checks The four strip checks start passing: both sums climb from 0 to 1 and end at 1. 7 of 10.

@hint
Write the rounds once in `rows.comp`, then copy them into `marginal.comp` with 128 for 256. The `add` is read before
the first `barrier()` of the round and added after it: an invocation must not write its entry while its neighbour to
the right may still be reading it. The trap: every `barrier()` is outside any `if`, so every invocation of the group
reaches it.

@pseudo
rows.comp, after the texel:
    running[column] = weight; barrier()
    for distance = 1; distance < 256; distance *= 2:
        add = column >= distance ? running[column - distance] : 0
        barrier()
        running[column] += add
        barrier()
    total = running[255]
    rows.cdf[row * 256 + column] = running[column] / total
    column == 0: marginal.rowTotal[row] = total

marginal.comp: running[row] = rowTotal[row]; barrier(); the same rounds
    to 128; cdf[row] = running[row] / running[127]
    row == 0: marginal.total = running[127]

frame: rows (128 groups); barrier; marginal (1 group); barrier; picture
picture.comp, under the map:
    y < 272: marginal.cdf[x / 4] * (0.6, 0.9, 1.0)
    y < 288: rows.cdf[55 * 256 + x / 2] * (1.0, 0.75, 0.4)
    else, for now: black

@mine

@seen Two strips under the map: the rows' sum, dark until the sun's rows and then a jump to blue-white; the sun row's, dark until the sun's texels and then a jump to orange. 7 of 10.

## Step 16 · The ball under the map, cosine-weighted {think}

@job
`picture.comp` again: under the strips, the white ball twice, two panels of 256 by 224, each pixel on it an estimate of
the light it sends to the eye with 64 cosine-weighted directions: the map looked up in each direction, times the
cosine, over the pdf, times `albedo / pi`. A ray that misses the ball shows the map in its direction. For now the right
ball is cosine-weighted too: Step 17 gives it the map's directions.

@idea
1. **The map looked up by a direction.** The inverse of Step 14's texel direction: `theta = acos(d.y)`,
   `phi = atan(d.z, d.x)`, plus 2 pi when below 0; the column `phi / (2 pi) x 256`, the row `theta / pi x 128`, each
   kept to its last. Lesson 40 looked a cube map up by a direction ([Lesson 40](lesson:40#step-2), Step 2); a
   latitude-longitude map is looked up by these two angles.
2. **What a diffuse ball sends.** Lesson 40's irradiance ([Lesson 40](lesson:40#step-3), Step 3): the light from
   every direction of the hemisphere, times its cosine, added up; a diffuse [[surface]] sends `albedo / pi` of it to every
   direction. Estimated with cosine-weighted directions, a sample is `(albedo / pi) L cos(theta) / (cos(theta) / pi)`,
   which is `albedo x L`: the cosine cancels, as in Lesson 135's Step 2.
3. **The same camera as App A,** in a panel 256 wide and 224 tall: the screen's x stretched by 256 / 224 so that the
   ball stays round, and the ball's normal the hit point itself.
4. **Speckles, and why.** The sun's 42 texels cover 0.0247 steradians, a fifth of 1% of the sphere; a cosine-weighted direction lands in them
   with a chance of at most 0.0079, 1 in 127 (`renders/share.out`). A pixel's 64 samples catch the sun mostly once or
   not at all, and one that does is far brighter than its neighbours: a cosine-weighted ball's sunlit side is
   speckled. The right ball made cosine-weighted, as the left one is, spreads by 0.3259 there (run b01, Step 7).

@plan
1. `picture.comp`: the push block as the README gives it; `kPi`; next to `kBallsTop`, the constants `kEye` of (0, 0, 4),
   `kTanHalf` of `0.32`, `kAlbedo` of `0.8` in each channel. `Hash()` and `Random()` as App A's.
2. `TexelOf()` of a direction: theta and phi as above, the texel's index; `Lookup()` of a direction, that texel's
   light. `AboutNormal()` as App A's.
3. `main`, under the strips: the panel's width, half the image's, and its height, the image's less `kBallsTop`;
   `fromMap` when x is in the right half; the pixel's centre in its panel from -1 to 1, its x times the width over the
   height; the ray as App A's.
4. The ball as App A's; a ray that misses: `imageStore()` of `Lookup()` of the ray, each channel at most `1.0`.
5. The state and the sum as App A's. `samples` times, for now the same in both panels: r, then phi; the direction
   `AboutNormal()` of `cos()` of phi times `sqrt()` of r, `sin()` of phi times it, and `sqrt()` of 1 less r; the pdf
   `dot()` of n and l, kept from going below `0.0`, over pi.
6. The cosine; if it is `0.0` or below, or the pdf is not above `0.0`, go on. Else add `kAlbedo` over pi times
   `Lookup()` of l times the cosine over the pdf.
7. The estimate is the sum over `samples`; `imageStore()` it, each channel at most `1.0`.

@rules
the diffuse BRDF `albedo / pi` | it sends `albedo` of the light arriving, no more. Measured with `albedo` alone: the shaded side 0.7367, and "The ball's shaded side is the sky's light times albedo / pi" fails, 7 of 10 (run b16).
the look-up: theta `acos(d.y)` from the zenith, phi `atan(d.z, d.x)` from 0 to 2 pi | the inverse of the map's own directions (Step 14). Measured with theta from the nadir: the light comes from the wrong half of the sky, 8 of 10 (run b17); with `atan(d.x, d.z)`: from the wrong side, 9 of 10 (run b19).
a direction below the [[surface]] adds 0 and still counts | as App A's; Step 17's run b07 measures it for the map's directions.

@checks "The ball's shaded side is the sky's light times albedo / pi" starts passing, and so does "Directions from the map light the shaded side right too", since the right ball is cosine-weighted for now and right on average. Its grain on the sunlit side, 0.3259, and that side's mean fail.

@hint
GLSL's `atan(y, x)` takes two arguments, the y first, and returns -pi to pi. The trap: the look-up must be the inverse
of `rows.comp`'s direction, axis for axis, or every sample reads the light of another direction.

@pseudo
TexelOf(d): theta = acos(clamp(d.y, -1, 1)); phi = atan(d.z, d.x)
    phi < 0: phi += 2 pi
    column = min(uint(phi / (2 pi) * 256), 255)
    row = min(uint(theta / pi * 128), 127)
    return row * 256 + column
Lookup(d) = map.texel[TexelOf(d)].rgb

main, under the strips:
    panelWidth = 256; panelHeight = 224; fromMap = x >= 256
    screen = ((x % 256, y - 288) + 0.5) / (256, 224) * 2 - 1,
             its x times 256 / 224
    ray, ball, n as App A's; miss: imageStore(min(Lookup(ray), 1))
    for s in 0 .. samples - 1 (both panels, until Step 17):
        r, phi; l = AboutNormal((cos phi sqrt r, sin phi sqrt r,
                                 sqrt(1 - r)), n); pdf = max(n.l, 0) / pi
        c = dot(n, l); c <= 0 or not pdf > 0: continue
        sum += kAlbedo / pi * Lookup(l) * c / pdf
    imageStore(min(sum / samples, 1))

@mine

@seen Two balls under the sky, both speckled on the side towards the sun, where a few pixels' samples caught it. 8 of 10: the right ball's two checks wait for Step 17.

## Step 17 · Directions from the map's light {think}

@job
`picture.comp` again: the right ball now draws its directions from the map's light, each with its own pdf, while the
left ball stays cosine-weighted. A row by a binary search of the rows' prefix sum, a column by one of that row's, a
point inside the texel, and the pdf over directions. Nothing else changes: the same sample, the same sum, the same 64.
This is App B's step of the lesson's technique, and the right ball's grain check is the one that fails without it.

@idea
1. **Searching the table.** A uniform number u falls in one step of a prefix sum: the first entry above u. A binary
   search finds it in 7 looks among 128 rows and 8 among 256 columns: keep a low and a high end, look at the middle,
   and keep the half that holds the first entry above u.
2. **A row, then a column.** The rows' prefix sum draws a row with the chance of its total over the map's; that row's
   own prefix sum draws a column with the chance of its weight over the row's total. Together: a texel with the chance
   of its weight over the map's total.
3. **A point inside the texel.** Two more numbers place the direction anywhere in the texel, theta from `pi row / 128`
   to `pi (row + 1) / 128`, phi likewise, so that every direction can be drawn, not only the texels' centres.
4. **The pdf over directions.** Over the map's rectangle of 1 by 1, the texel's chance is spread over its area of
   1 / (256 x 128): a density of the weight over the total times 256 x 128. With s and t the map's coordinates,
   `d(omega) = 2 pi^2 sin(theta) d(s) d(t)` (phi runs over 2 pi, theta over pi, and a patch of directions is
   `sin(theta) d(phi) d(theta)`), so the pdf over directions is that density over `2 pi^2 sin(theta)`, with this
   direction's own theta. Then a sample of the sun's texels is nearly the same every time: the sunlit side 0.0611
   where the right ball, cosine-weighted, is 0.3259.

@figure mapdraw

@plan
1. `FindRow()` of a number u: low `0u`, high `kHeight` less one; while low is below high, the middle; if the
   marginal's `cdf` there is above u, high is the middle, else low is the middle plus one; return low.
   `FindColumn()` of a row and u: the same over the rows' `cdf` from the row times `kWidth`.
2. In the loop, the left ball keeps the cosine-weighted draw; the right ball: the row from `FindRow()` of a number, the
   column from `FindColumn()` of the row and the next number; theta, pi times the row plus a number, over `kHeight`;
   phi, 2 pi times the column plus a number, over `kWidth`; l from theta and phi as `rows.comp` makes a direction.
3. The pdf: the texel's weight, the `a` of the map at the row times `kWidth` plus the column, over the marginal's
   `total`, times `kWidth` times `kHeight`, over 2 pi squared times `sin()` of theta.

@rules
the pdf `weight / total x 256 x 128 / (2 pi^2 sin(theta))` | it is the density l was drawn with. Measured without the `sin(theta)`: the sunlit side 0.6546, 8 of 10 (run b02); without the 256 x 128: white, 8 of 10 (run b03); not over the total: black, 8 of 10 (run b04).
the row by the rows' prefix sum, the column by that row's, each the first entry above a number | the two together draw a texel with the chance of its weight. Measured with the right ball cosine-weighted too, Step 16's state: its grain 0.3259, and "The map's own directions leave little grain on the sunlit side" fails (run b01).
a direction below the [[surface]] adds 0 and still counts | on the shaded side most of the map's directions go to the sun, behind the [[surface]]. Measured divided by the samples that counted: the shaded side 0.7376, 8 of 10 (run b07).
a point drawn inside the texel | measured with every direction at its texel's centre: 10 of 10, the sunlit side 0.5963 where the app gives 0.5920 (run b06). The directions then come from 32,768 points only, which no check here can see: checked only by reading it.
the weight with its `sin(theta)` (Step 14) | measured without it: 10 of 10, the sunlit side 0.5905 and its grain 0.0751 (run b05). The pdf is worked out from the same weights, so the estimate stays right; only more directions go to the poles, where a texel is small: checked only by reading it.

@checks "The map's own directions leave little grain on the sunlit side" and "Samples from the map are divided by their own pdf" start passing: all ten pass.

@hint
Both searches are one loop each; they differ only in the buffer they look into. Four numbers a sample: the row's, the
column's, and two inside the texel. The trap: the `sin(theta)` in the pdf is of the direction's own theta, the one
just drawn, which may be anywhere in the texel.

@pseudo
FindRow(u): low = 0, high = 127
    while low < high: middle = (low + high) / 2
        marginal.cdf[middle] > u ? high = middle : low = middle + 1
    return low
FindColumn(row, u): the same over rows.cdf[row * 256 + 0 .. 255]

in the loop, the left ball as before, then the right ball:
    row = FindRow(Random); column = FindColumn(row, Random)
    theta = pi (row + Random) / 128; phi = 2 pi (column + Random) / 256
    l = (sin theta cos phi, cos theta, sin theta sin phi)
    pdf = map.texel[row * 256 + column].a / marginal.total * 256 * 128
          / (2 pi^2 sin(theta))

@mine

@seen The right ball turns smooth on its sunlit side, lit from the left, its shaded side a little grainy, where most of its samples went to the sun behind it. App B passes all five stages, 10 of 10.

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 137
RunApps.bat 137
```

**Done when** all five stages pass for both apps: App A 6 of 6, App B 10 of 10. `RunApps` was run here on Linux, with
the course's GPU, lavapipe, through the app simulation, each app on its own (`sim/final_a.txt` and `sim/final_b.txt`). No window has been opened here (the machine
has no display), and the apps have not been run on Windows or on a hardware GPU.

@box At work
Production path tracers draw their bounce directions from the material's own lobe, or from a shape close to it, for
exactly this reason; for materials with several lobes they choose one lobe at random first. Environment maps are often drawn
from with App B's two levels of prefix sums: PBRT (4th edition, Section A.5.5, "Piecewise-Constant 2D Distributions")
draws a row from the marginal, then a column from that row's own distribution, and names environment maps as a use.
Where the lobe is
narrow and the light is small, or the light is behind the [[surface]], one way alone does badly: Lessons 140 and 141 take
that up, drawing from the lights and mixing the two ways.
@end

# Where this shows up next

- [Lesson 138](lesson:138) is accumulation buffers.
- [Lesson 141](lesson:141) mixes directions drawn from the BRDF and from the light, each weighed so that neither's
  worst cases show.
