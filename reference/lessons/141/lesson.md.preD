lesson: 141
title: Multiple importance sampling
emoji: ⚖️
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 140, about ten minutes. A colleague's next event estimate is right under the lamp, but two
corners the lamp lights alike come out 5.8% too bright and 5.4% too dark. Before you open a hint, say where on the lamp
its points can land.

@fixit 140a

# Before you start

@outcome
Two ways to draw a direction, each good where the other is bad: from the BRDF's lobe, as in Lesson 137, and from the
light, as in Lesson 140. **Multiple importance sampling** (MIS) draws one direction each way and weighs both with the
**balance heuristic**: each sample over the sum of both pdfs at its own direction. Measured first, on the course's GPU,
with a program in plain Vulkan: a glossy floor under a small sun and under a large light, where each single strategy
fails once and MIS never does. Then two apps of yours on your framework, checked by `RunApps`. App A follows Eric
Veach's test scene: four metal plates, sharp to rough, under four round lights, small to large, seen three times side by side,
by BRDF sampling, by light sampling, and by MIS. App B takes MIS apart: a white ball under a sunset sky, its estimate
on the left, and beside it, from the same numbers, what each strategy brought.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two rows, two sharp parts {background}

This part measures the idea on the simplest scene there is, with a program in plain Vulkan (`renders/measure141.cpp`),
before your two apps take it to Veach's plates and to a sky. The floor is glossy: Lesson 137's normalised Phong lobe
around the normal, reflectance 0.5, exponent `n`. The light is a distant disc, a cone of angular radius `thetaMax`
around the zenith with radiance `L_e`: a ray from the floor that escapes inside the cone brings back `L_e`. The camera
looks straight down, so every pixel's exact value is the same, `0.5 x L_e x (1 - cos(thetaMax)^(n + 2))`, and a
region's spread is all noise.

@figure rows

- **Top**: a 5-degree sun, `L_e` 40, over a broad lobe, `n` 4: exact 0.4523. The light is the sharp part. A direction
  from the lobe lands in the sun 1.9% of the time, and then brings back about 24: `f x L_e x cos(theta) / pdf` is
  `0.5 x 6 / 5 x 40 x cos(theta)` for the lobe's directions.
- **Bottom**: a 60-degree light, `L_e` 1, over a sharp lobe, `n` 256: exact 0.5. The BRDF is the sharp part. A direction
  from the light is uniform over a cone of 60 degrees, and brings back `64.5 x cos(theta)^257`: above 1 only within 10.3
  degrees of the normal, for 3.2% of the light's directions, and up to 64.5 there.

The numbers Steps 1 to 4 and their figures work out by hand (1.9%, 10.3 degrees, the pdfs and shares of Step 2, 54.3%,
12.2%, 263) are worked out again by `renders/worked.py`; its output is `renders/worked.out`.

Each strategy is right on average in both rows: [Lesson 135](lesson:135#step-3) measured two pdfs, uniform and
cosine-weighted, that both were (Step 3 there), and any pdf is, that is above 0 wherever the light can arrive. But each
is quiet only where its own pdf follows the sharp part.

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
`renders/make.out` line 88). In the bottom row the lobe's pdf at the top of the lobe is 40.9, the light's 0.318:

@figure weights

## Step 3 · Measured: the six cells {background}

Part 1's shader, `renders/shaders/shader.comp`, 384 by 256, 16 pairs a pixel, 32 rays, then 64 pairs; each cell's mean
and spread taken as `RunApps`' checks take a region's, its pixels at white and at black, and its root mean square off
the exact value (`renders/measure141.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-24

@image 141-given.png Part 1's shader, 16 pairs a pixel. Columns: BRDF sampling, light sampling, MIS. Top: the small sun; bottom: the large light.

@figure cells

Where a single strategy suits the row it came out within 8-bit colour's rounding of the exact value, 0.4513 and 0.5001,
with almost no spread. Where it does not, its mean is no guide: the top BRDF cell came out 0.3736 because its pixels
clip at 1. Of its 16,384 pixels 8,888 were black, no direction of 32 hitting the sun, which happens 54.3% of the time;
2,019 were white, two hits or more, 12.2% worked out and 12.3% measured. That is why a check of such a region reads its
spread.

MIS came out 0.4516 and 0.5001, spreads 0.0151 and 0.0234. With 64 pairs, four times the rays, its spreads halved,
0.0080 and 0.0118, as Lesson 136's square root says; the top BRDF cell still spread by 0.27, with 576 pixels white.
Every run was made with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The
program's own messenger takes the layer's errors of the validation kind and lets each call go on; `layer: nothing`
under a run means none came, and none came in any run.

These numbers come from one stream of random numbers, and your shaders will draw others. Your apps' checks are ranges,
and Step 6 measures how far other numbers, and a GPU that rounds another way, move what they read.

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
- **The other pdf at the other direction**: at a direction the two weights no longer add up to 1: wrong on top, 0.4556,
  and more than twice as noisy below, 0.0550 against 0.0234.
- **The light's pdf over the hemisphere**: 263 times too small, `1 / (1 - cos 5 degrees)`: the top row white in both
  columns that use it.
- **The lobe's pdf with n**: 257 / 256 too large in the bottom row, 0.5020 where 0.5 belongs, less than one step of 8-bit
  colour. In the top row, where n is 4, every BRDF sample is 5 / 4 too large: that cell's spread grew from 0.4137 to
  0.4752. At Lesson 137's exponent, 64, it is 65 / 64, 1.6%, a single step of 8-bit colour: there a range of 0.240 to
  0.249 sees it on a GPU that rounds a stored colour to the nearest step or up, and not on one that rounds down
  ([Lesson 137](lesson:137#step-4), Step 4).

The shares, worked out, with the bottom row's: there the lobe's sample alone adds the light's 0.0187, 0.5 + 0.0187 =
0.5187, measured 0.5189.

@terminal renders/make.out 85-87

## Step 5 · Two apps: Veach's plates, and the weights seen {background}

Steps 1 to 4 measured one floor under one light, with a program in plain Vulkan. Now two apps of yours, on your
framework, take MIS to a whole scene and then take it apart.

**App A, Veach's plates.** After the scene Eric Veach and Leonidas Guibas drew in 1995 to show MIS: glossy plates, one
behind the other, from sharp to rough, and above and behind them round lights in a row, from small to large. Here
there are four of each; the plates are metal, sharp at the back and rough at the front, and the four lights send out
the same power, so the small ones are bright and the large ones dim. Each plate shows each light's
image: on the sharp plates a small light is a bright dot and a large one a disc; on the rough plates each light is a
broad glow. The plates are [Lesson 39](lesson:39#step-9)'s microfacet model (Step 9 there), metal, with no diffuse
part. Three panels of the same camera, 768 by 256, 32 pairs of directions a pixel, each pair two rays:

- On the **left**, **BRDF sampling**: both directions of a pair drawn from the plate's GGX lobe, as
  [Lesson 137](lesson:137#step-12)'s App A drew them (Step 12 there): a facet normal `h` from `D x cos(theta_h)`, the
  eye's direction [[reflected]] about it, the pdf `D cos(theta_h) / (4 (v . h))`.
- In the **middle**, **light sampling**: both directions towards a point on a light, as
  [Lesson 140](lesson:140#step-2) chose a point on its lamp (Step 2 there): a light chosen with the chance 1 / 4, a
  point uniform over its sphere, the pdf over its area turned into solid angle by `d^2 / cos(theta')`, and a shadow ray.
- On the **right**, **MIS**: one direction of each kind, each over the sum of both pdfs at its own direction.

Which strategy carries a highlight depends on the plate and the light. At the centre of each light's image in each
plate, the lobe's pdf and the light strategy's pdf of the direction to the light, and the lobe's share (worked out from
the scene's numbers by the figure itself, `diagrams.py`):

@figure plates

So the left panel is right on the sharp plates and speckled on the rough ones, where the small lights' images are
found by one lobe direction in thousands; the middle panel is the other way round; the right panel is right on all
four.

**App B, the weights seen.** [Lesson 137](lesson:137#step-5)'s App B (Step 5 there): a white ball under a sunset sky
held in a map of 256 by 128 texels, a small sun 12 degrees above the horizon holding 0.367 of the map's light. That
lesson estimated the ball once with cosine-weighted directions and once with directions drawn from the map's light,
and found each better on one side. Here each pixel draws a pair, one of each, weighed by the balance heuristic. The
picture shows three panels of the same ball, from the same random numbers, pixel for pixel: the estimate on the left;
in the middle only what the cosine-weighted directions brought, each times its weight; on the right only what the
map's directions brought. The middle and the right add up to the left.

@figure shares

The random numbers of both apps are [Lesson 139](lesson:139#step-10)'s PCG (Step 10 there), each pixel its own
stream. App B gives the same pixel of each panel the same stream, `PixelRng` of its place in its panel: that is what
lets the middle and the right add up to the left exactly. Within a panel every pixel still has its own stream
([Lesson 139](lesson:139#step-5), Step 5).

@image 141-reference-a.png,141-reference-b.png The two finished apps, as `RunApps` captures them, each 768 by 256: App A, BRDF sampling, light sampling and MIS; App B, the estimate, the cosine directions' share and the map's share.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app, built once against the reference framework and run as `RunApps` runs it with the seeds 1 to 20 and
with its default, 141, each region check read as `RunApps` reads it; then with its default seed and every pixel stored
already rounded down to an 8-bit level, and rounded up, since the specification (Vulkan-Docs 1.4.357) says a GPU "should round to nearest",
not that it must (`renders/seeds.sh`; every run is in `renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-27

@terminal renders/seeds.out 47-48

Over the 21 runs of App A every region stayed inside its range: in the sharpest plate under the largest light, the
left panel from 0.4797 to 0.4801 (0.46 to 0.5), the middle panel's spread from 0.1228 to 0.1993 (at least 0.06), the
right panel from 0.4792 to 0.4807 (0.46 to 0.5) and its spread from 0.0072 to 0.0084 (at most 0.03); in the roughest
plate under the smallest light, the left panel's spread from 0.0782 to 0.1562 (at least 0.045), the middle panel from
0.0662 to 0.0694 and the right from 0.0664 to 0.0704 (0.06 to 0.08), the right's spread from 0.0317 to 0.0372 (at
most 0.06). App B's too: the sunlit side from 0.5774 to 0.5862 (0.55 to 0.62) and its spread from 0.0780 to 0.0840
(0.06 to 0.12); the side in shadow from 0.2388 to 0.2416 (0.22 to 0.26); the cosine share from 0.1842 to 0.1860 (0.16
to 0.21); the map's share on the sunlit side from 0.3928 to 0.4022 (0.36 to 0.44) and on the side in shadow from 0.0573
to 0.0591 (0.04 to 0.08). Rounded down or up, every mean [[moved]] by at most 0.0021, about half a step of 8-bit colour,
and every spread by at most 0.0005; every check passed.

The ranges that read a speckled panel are wide, because specks come and go with the numbers: the left panel's spread
in the roughest plate went from 0.0782 to 0.1562 over the 21 seeds. Each such range ends where the right strategy's
quiet region would be: a panel drawing with the other strategy spreads by 0.0031 or 0.0275 there (Step 7).

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). App A has one shader method check
and eight picture checks, App B six picture checks.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 141 | MIS: both samples added, each over its own pdf | stage 5, 4 of 8 | the right panel's sharpest plate spread 0.0743, its roughest 0.1032 |
| a02 | 141 | MIS: the lobe's sample over its own pdf alone | stage 5, 6 of 8 | the right panel's roughest plate 0.0813, spread 0.1032 |
| a03 | 141 | MIS: the light's sample over its own pdf alone | stage 5, 7 of 8 | the right panel's sharpest plate spread 0.0750 |
| a04 | 141 | MIS: the other pdf taken at the other sample's direction | stage 5, 6 of 8 | the right panel's sharpest plate 0.4343, its roughest spread 0.0965 |
| a05 | 141 | MIS's pair halved, as a single strategy's pair is | stage 5, 6 of 8 | the right panel's sharpest plate 0.2401, its roughest 0.0340 |
| a06 | 141 | MIS left out: one sample of each, averaged, each over its own pdf | stage 5, 4 of 8 | the right panel's sharpest plate 0.2587, spread 0.0922 |
| a07 | 141 | the power heuristic in place of the balance heuristic | passes, 8 of 8 | the right panel's spreads 0.0069 and 0.0335 |
| a08 | 141 | the left panel draws towards the lights | stage 5, 6 of 8 | the left panel's sharpest plate 0.0503, its roughest spread 0.0275 |
| a09 | 141 | the middle panel draws from the lobe | stage 5, 6 of 8 | the middle panel's sharpest plate spread 0.0031, its roughest 0.0281 |
| a10 | 140 | the light's area left out of its pdf | stage 5, 5 of 8 | the middle panel's roughest plate 0.9765 |
| a11 | 140 | `d` where `d^2` belongs | stage 5, 5 of 8 | the middle panel's roughest plate 0.5703 |
| a12 | 140 | the cosine at the light left out | stage 5, 6 of 8 | the middle panel's roughest plate 0.1359 |
| a13 | 140 | the light's chance, 1 / 4, left out | stage 5, 6 of 8 | the middle panel's roughest plate 0.0170 |
| a14 | 140 | no shadow ray | passes, 8 of 8 | every value the same |
| a15 | 39 | GGX's `a` taken as the roughness, not its square | stage 5, 3 of 8 | the left panel's sharpest plate 0.3247, the middle's roughest 0.0219 |
| a16 | 39 | G with the eye's factor only | stage 5, 4 of 8 | the left panel's sharpest plate 0.5319 |
| a17 | 39 | no division by `4 cos cos` | stage 5, 4 of 8 | the left panel's sharpest plate 0.6107 |
| a18 | 39 | D without its pi | stage 5, 5 of 8 | the middle panel's roughest plate 0.2137 |
| a19 | 137 | the lobe's pdf of `h`, not of `l`: no division by `4 (v . h)` | stage 5, 6 of 8 | the left panel's sharpest plate 0.2122 |
| a20 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 141 | MIS: both samples added, each over its own pdf | stage 5, 1 of 6 | the sunlit side 0.8398 |
| b02 | 141 | MIS: the cosine sample over its own pdf alone | stage 5, 2 of 6 | the cosine share 0.3694, the sunlit side's spread 0.1561 |
| b03 | 141 | MIS: the map's sample over its own pdf alone | stage 5, 2 of 6 | the map's share on the side in shadow 0.2374 |
| b04 | 141 | MIS: the other pdf taken at the other sample's direction | stage 5, 3 of 6 | the side in shadow 0.1771 |
| b05 | 141 | MIS: each sample weighed by the other strategy's share | stage 5, 1 of 6 | the cosine share 0.2200, the map's 0.1855 |
| b06 | 141 | MIS's pair halved | stage 5, 0 of 6 | the sunlit side 0.2921 |
| b07 | 141 | the power heuristic in place of the balance heuristic | stage 5, 5 of 6 | the map's share on the side in shadow 0.0284 |
| b08 | 137 | the map's pdf without `sin(theta)` | passes, 6 of 6 | the sunlit side 0.6009 |
| b09 | 137 | the map's pdf without its 256 x 128 | stage 5, 0 of 6 | the sunlit side white |
| b10 | 137 | the rows' running sums not over their totals | stage 5, 1 of 6 | the map's share on the sunlit side 0.0010 |
| b11 | 137 | the marginal not over the map's total | stage 5, 4 of 6 | the map's share on the sunlit side 0.0627 |
| b12 | 139 | the pixel's stream started again for every pair | stage 5, 4 of 6 | the sunlit side's spread 0.3275 |
| b13 | 139 | `NextFloat` given the state by value, not `inout` | stage 5, 5 of 6 | the sunlit side's spread 0.3652 |
| b14 | 139 | every pixel the same stream | stage 5, 5 of 6 | the sunlit side's spread 0.0333 |
| b15 | 139 | the stream of the picture's pixel, not the panel's | passes, 6 of 6 | every value within 0.0022 of the app's |

What they show, in short:

- **The weights (a01 to a06, b01 to b06).** Each sample must be divided by the sum of both pdfs, both at its own
  direction, and the pair's two added. Over its own pdf alone, a sample brings back the specks its strategy alone would
  have: the light's samples in the sharpest plate (a03, a spread of 0.0750 against 0.0078), the lobe's in the roughest
  (a02, 0.1032 against 0.0334). Halved, the pair is half as bright. Swapped (b05), each sample weighed by the other
  strategy's share: the weights still add up to 1, so before each pixel is stored the estimate is right on average,
  but the cosine directions now carry the sun, a few of them, hugely, and the middle panel is all specks. A speck
  clips at 1 pixel by pixel (Step 3), so the sunlit side reads 0.3737, not 0.5840, and fails (clipping is the reason
  the sums give; no run measured it unclipped).
- **The power heuristic (a07, b07).** Veach's other weighting squares the pdfs before it divides; it is right on average
  too. In App A it passes every check, its spreads 0.0069 and 0.0335 against the balance heuristic's 0.0078 and 0.0334. In App B it [[moves]] the shares: on the side in shadow the map's
  share falls from 0.0576 to 0.0284. The README asks for the balance heuristic, and its shares are what App B shows.
- **The two panels that fail (a08, a09).** The left and middle panels are the comparison: if both used one strategy,
  there would be nothing to compare, and their checks see it.
- **The light's pdf (a10 to a13).** Each part of `1 / 4 x d^2 / (cos(theta') 4 pi r^2)` is needed: without the area the
  smallest light's image is white; without its chance every light sample is four times too small. The shadow ray
  (a14) changes nothing here: nothing stands between a plate and a light. It is a rule all the same, checked only by
  reading it.
- **Lesson 39's model (a15 to a18).** `a` for `a^2` spreads the sharp plates' lobes far wider; one factor of G makes
  the plates too bright, 0.5319 and 0.0886 (against 0.4800 and 0.068); no `4 cos cos` scales every sample by
  `4 (n . l)(n . v)`, the sharpest plate brighter, 0.6107, the roughest darker, 0.0545; D without pi is pi times too bright, which BRDF sampling cannot see, since
  its pdf uses the same D and the two cancel, but light sampling and MIS do.
- **The lobe's pdf (a19).** The pdf of `h` is not the pdf of `l`: without `4 (v . h)` the left panel's sharpest plate
  comes out 0.2122 where 0.4800 belongs.
- **The map (b08 to b11).** Without the 256 x 128 the map's pdf is far too small: white. Running sums not over their
  totals put the draws at the start of each table, far from the sun (`renders/mapsums.out`): the marginal's first
  entry is 0.6296 and its second 2.5195, so a number from 0 to 1 draws row 0 or 1, at the zenith (b11); in the sun's
  rows the running sum passes 1 by column 2, and the sun is at columns 111 to 118 (b10). The map's share on the sunlit side: 0.0010 (b10) and 0.0627 (b11). Without `sin(theta)` the ball came out 3% to 4% too bright,
  inside every range: this sky's light is near the horizon, where the sine is near 1, and under MIS much of the error is
  weighed away. Lesson 137's App B, with directions from the map alone, failed its check without it
  (Lesson 137, Step 7, run b02). A rule all the same, checked only by reading it.
- **The random numbers (b12 to b15).** Started again for every pair, the stream gives every pair the same numbers:
  32 pairs are one pair, and the sunlit side spreads by 0.3275. Given by value, `NextFloat` returns the same number
  every time. One stream for every pixel leaves every pixel the same error, and no grain: a spread of 0.0333, below the
  range's 0.06. The picture's pixel in place of the panel's (b15) is not a mistake: the
  shares stay right on average, they are only no longer made of the same samples.

@image 141-a06-mis-left-out.png,141-b05-weights-swapped.png Left: App A with MIS left out, one sample of each averaged, each over its own pdf (run a06): the right panel speckled where either single strategy is. Right: App B with the weights swapped (run b05): the cosine directions now carry the sun, in specks.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/141a/Source/` (new) | `main.cpp`, `VeachScene.hpp`, `VeachScene.cpp`, `Shaders/plates.comp` | 9 to 14 |
| `Apps/141b/Source/` (new) | `main.cpp`, `SkyWeights.hpp`, `SkyWeights.cpp`, `Shaders/weights.comp` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant: the set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read the
picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 140](lesson:140) (light sampling: a light chosen with its chance, a point uniform over its area,
  the pdf turned into solid angle by `d^2 / cos(theta')`, and a shadow ray) and [Lesson 39](lesson:39) (the
  microfacet BRDF: GGX's D, Smith's G, Schlick's F, over `4 cos cos`), whose lobe it draws from as
  [Lesson 137](lesson:137) did.
- App B uses [Lesson 137](lesson:137) (directions drawn in proportion to a map's light, by two running sums and two
  searches, and the pdf of a direction from a texel's chance) and [Lesson 139](lesson:139) (each pixel its own stream
  of PCG numbers, every number drawn from it in order).

Both draw their random numbers with Lesson 139's PCG, ported to GLSL; App A traces with ray queries from a compute
shader, as [Lesson 126](lesson:126)'s apps did, and starts every ray from a plate at Lesson 129's `OffsetRayOrigin`.
`RunApps 141` runs both apps, App A and then App B, each through the five stages; `RunApps 141a` runs only App A. Run
`RunApps.bat 141a` (Linux: `./RunApps.sh 141a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `VeachScene.hpp` and `VeachScene.cpp`. The class
`Apps::VeachScene` declares two options of its own, `--samples` (pairs of directions a pixel, 32) and `--seed` (mixed
into every pixel's random numbers, 141); makes a device that can build acceleration structures and ask ray queries
from compute shaders; and each frame clears the whole target to one dark grey and leaves it in the layout the framework
expects. A GPU without one of the three extensions or the three features is not chosen, and a device that cannot be
made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The samples decide the work of a frame: each pair is two rays from a plate, so 32 pairs are 64 rays a
   pixel in every panel. The seed decides which random numbers are drawn, so that a run can be repeated exactly, or with
   other numbers (Step 6).
3. **Three extensions, three features.** As [Lesson 140](lesson:140#step-9)'s App A (Step 9 there):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_query` for the queries, and
   `VK_KHR_deferred_host_operations`, which the first requires; and the features `accelerationStructure`, `rayQuery`
   and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) asks by default for a queue family that can draw, which the frame's blit
   needs (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`: a pool of a family that supports graphics), and
   `ComputeOperations()` asks that it can dispatch too.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 11 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `VeachScene.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::VeachScene`.
2. `VeachScene.hpp`: the class `VeachScene`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members: `samples_` of `32u` and
   `seed_` of `141u`.
3. `VeachScene.cpp`: the constructor passes the name `"VeachScene"` and a one-line brief
   to `App`, then calls `AddOption()` twice: `"samples"` and `"seed"`, each into its member, each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayQuery` of
   `VkPhysicalDeviceRayQueryFeaturesKHR` and `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `0.1f` in red, green and blue and
   `1.f` in alpha, over its one level and one layer.
7. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::VeachScene`, derived from `FRG::Framework::App`, in `Source/VeachScene.hpp` and `Source/VeachScene.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 32 and `seed` 141 | the checks run with the defaults, and their ranges were measured with them. The seed's default is not checked: all 21 seeds tried passed (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery` (Lesson 126, Step 6, run a19): FRG's messenger logs `VUID-VkShaderModuleCreateInfo-pCode-08740` at the shader's module and lets the call through; the app runs and draws, and the run ends with "The validation layer reported 1 error(s)" and exit code 1, so stage 4 fails.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and "imageLayout must specify the layout of the image subresource ranges of image specified in pRanges at the time this command is executed on a VkDevice" (`VUID-vkCmdClearColorImage-imageLayout-00004`; both Vulkan-Docs 1.4.357), which the transition makes true; the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame. One `Submit`: a second is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`).

@checks Stage 3 first looks for `Source/Shaders/plates.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 140's App A started the same way, with four options where this has two; the sample in `Framework/App.hpp`'s
comment is the shape of the class. `AddOption` takes the option's name without its dashes, a line of help and the
variable. `Require` takes a pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of
the set returns the set, so the calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its
setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::VeachScene>(argc, argv)

VeachScene(): App("VeachScene", "Veach's plates: ...")
    AddOption("samples", "Pairs of directions a pixel: ...", samples_)  32
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)  141

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray query)
                  .Require(accelerationStructure)
                  .Require(rayQuery)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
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

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 10 · The plates and the lights: eight instances {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the scene the shader traces. Two meshes, each in a bottom level of its
own: a square 2 wide facing +y, and a ball of radius 1. One top level of eight [[instances]], each the square or the
ball under a transform of its own and with a custom index of its own: the four plates, 0 to 3, far to near, and the
four lights, 4 to 7, small to large, as the README's table gives them. It logs the scene and the top level's size. A
mesh the engine finds wrong, or an [[instance]] `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that
fails ends it with the build's error.

@idea
1. **One square, four times.** Each plate is the square scaled to 6.4 by 1.2, then turned about x, then [[moved]] to its
   centre. A turn about x by a positive angle takes +y towards +z, the camera's side, so a plate's normal is
   (0, cos, sin) of its turn. Each turn makes its plate face half-way between the camera and the row of lights, so that
   every light's image lands across the middle of every plate: 20.3 degrees for the far plate, 1.4 for the near one.
2. **One ball, four times.** The lights are the ball scaled by its radius, 0.03, 0.1, 0.3 and 0.9, and [[moved]] to
   x = -3, -1, 1 and 3, at height 5, 3.5 behind the origin. In the scene, the lights can be met: a direction from a
   plate's lobe finds a light by meeting it, and the camera sees them.
3. **Told apart by the custom index.** The shader learns what a ray met from the committed [[instance]]'s custom index:
   below 4 a plate, whose normal and roughness it looks up; 4 or more a light, whose radiance, centre and radius it
   looks up. The shader holds the same numbers as the app: the two must agree.
4. **The bottom levels.** As [Lesson 140](lesson:140#step-10)'s App A (Step 10 there): for each mesh two `HostBuffer`s
   with the usages a build reads by address; `ValidateTriangles` checks the description and `DescribeTriangles` makes
   the geometry; `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds it, or returns an error. One
   lambda serves both meshes.
5. **The transforms.** `glm::translate`, `glm::rotate` and `glm::scale` build each matrix, the translation first in the
   code, so that it is applied last; `MakeInstance` takes its 16 floats column by column, as `glm::value_ptr` gives
   them.

@plan
1. In an unnamed namespace in `VeachScene.cpp`: `kPlateAt`, the four plates' centres, and `kPlateTilt`, their four
   turns in degrees, as the README's table; `kPlateHalfWidth` of `3.2f` and `kPlateHalfDepth` of `0.6f`; `kLightAt`
   and `kLightRadius`, the four lights' centres and radii; `kFirstLight` of `4u`.
2. `VeachScene.hpp`: a private `BuildScene()` returning a result, and three optional `AccelerationStructure` members,
   `square_`, `ball_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: Lesson 140's lambda, given a mesh, a name and an optional structure to fill. Call it for `MakePlane()`
   of `2.f` and `1u`, `"square"`, into `square_`, then for `MakeSphere()` of `1.f`, `64u` and `32u`, `"ball"`, into
   `ball_`. A failure, returned.
5. A second lambda, given a matrix, a custom index and a bottom level, that fills an `AsInstanceDesc`, calls
   `MakeInstance()` and keeps the record; it says whether `MakeInstance` gave one.
6. For each plate i: `glm::scale()` by `kPlateHalfWidth`, `1.f` and `kPlateHalfDepth` of `glm::rotate()` by
   `glm::radians()` of its tilt about x of `glm::translate()` to its centre; added with custom index i and the square.
   For each light i: `glm::scale()` by its radius of `glm::translate()` to its centre, custom index `kFirstLight` plus
   i, the ball. If any is refused, return `InvalidArgument`.
7. `BuildTopLevel()` of the records, named `"scene"`, into `scene_`; log the count and the top level's `Size()`;
   return success.

@rules
the custom indices 0 to 3 for the plates, far to near, and 4 to 7 for the lights, small to large | the shader takes each plate's normal and roughness, and each light's radiance, centre and radius, by them (the README). Checked here only by reading it.
the plates' centres and turns, the lights' centres and radii, as the README's table | the shader holds the same numbers: it takes a plate's normal from its turn, and chooses its points on a light from its centre and radius (Step 13). The checks read the picture where these numbers put each light's image in each plate. Checked here only by reading it.
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes. Lesson 115 measured a stride of 12 on meshes of `Common::Vertex3D`: the build took normals and uvs for positions (Lesson 115, Step 6, run b12). Checked here only by reading it.

@checks Still stage 3.

@hint
Lesson 140's Step 10 built the same two bottom levels. `glm::rotate` takes the matrix, an angle in radians and an
axis; `glm::radians` turns degrees into radians. Written `glm::scale(glm::rotate(glm::translate(one, place), angle,
axis), size)`, the scale is applied to the square first, the turn next and the [[move]] last. The trap: scaled after the
turn, the plate's depth would be scaled along z, not along the plate.

@pseudo
kPlateAt, kPlateTilt: the README's four plates; kPlateHalfWidth = 3.2,
kPlateHalfDepth = 0.6; kLightAt, kLightRadius: the four lights;
kFirstLight = 4

BuildScene:
    bottom(mesh, name, out): as Lesson 140's App A
    bottom(MakePlane(2, 1), "square", square_)
    bottom(MakeSphere(1, 64, 32), "ball", ball_)
    add(place, customIndex, blas): AsInstanceDesc, MakeInstance -> records
    for i in 0..3:
        add(scale(rotate(translate(one, kPlateAt[i]), radians(tilt i), x),
                  (kPlateHalfWidth, 1, kPlateHalfDepth)), i, square)
    for i in 0..3:
        add(scale(translate(one, kLightAt[i]), kLightRadius[i]),
            kFirstLight + i, ball)
    any refused: Failed(InvalidArgument)
    scene_ = BuildTopLevel(records, "scene"); log; return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 11.

## Step 11 · The picture, the pipeline, and what each ray meets {think}

@job
Everything a frame needs, and the shader in its first form. `MakePicture`: the width checked against three square
panels, the samples against 0, and an image the shader writes. `MakePipeline`: the set (the picture at binding 0, the
top level at binding 1), the groups, and the compute pipeline from `Shaders/plates.comp` with 8 bytes of push
constants. Each frame pushes the samples and the seed; dispatches; blits the picture onto the target.
`Shaders/plates.comp`, new: its first lines and constants as the README gives them, but for `kPi`, the plates' turns
and roughness and the lights' centres and radii, which later steps add. Each pixel's camera ray, in its panel; what it
meets drawn flat: a light in its radiance, a plate a dim grey, and black where it meets nothing. A width that is not
three times the height, or 0 samples, ends `Setup` with `InvalidArgument`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. With `--window` the target is a
   swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16):
   so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and the frame blits it onto the target, pixel
   for pixel.
2. **One invocation a pixel.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up,
   and `ValidateDispatch` (Step 11 there) checks them against the GPU's limits, which `QueryComputeLimits` (Step 10
   there) reads from the physical device: 768 by 256 is 96 by 32 groups.
3. **Three cameras, one scene.** A pixel's x within its panel, its x less the panel's start, gives all three panels the
   same [[view]]: from (0, 7, 18) towards (0, 1.9, 0.8), above the plates and looking down at them. The camera's
   forward is the way to its target; its right is +x, and its up the cross product of right and forward; the pixel's
   centre from -1 to 1 times the tangent of half the angle of [[view]], 0.25, and y turned so that up is up.
4. **What a ray meets.** As Lesson 140's App A: a query walked with `rayQueryProceedEXT` until it returns false
   ([Lesson 126](lesson:126#step-11), Step 11); nothing committed is -1, else the custom index, and the distance.
5. **A light seen straight on.** The camera sees the lights themselves, each in its radiance, clipped at white: the
   three small ones are white, the large one orange, its (1.12, 0.56, 0.42) clipped to (1, 0.56, 0.42).

@plan
1. `VeachScene.hpp`: the struct `Push`: two `uint32_t`, `samples` and `seed`; private `MakePicture()` and
   `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `trace_` and `groups_`.
2. `VeachScene.cpp`: `kGroup` of `8u`, and a `static_assert` that `Push` is `8u` bytes. `Setup`: two more steps,
   `"picture"` and `"pipeline"`.
3. `MakePicture`: if the width is not three times the height, return `InvalidArgument`; so if `samples_` is 0. Then an
   `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
4. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 1,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set
   with one of each; the set; the picture's view written at 0 in `VK_IMAGE_LAYOUT_GENERAL`, `scene_`'s handle at 1.
5. `DispatchFor()` of the target's size and 8 by 8 by 1 into `groups_`; the limits, `QueryComputeLimits()` of the
   device's `PhysicalHandle()`; if `ValidateDispatch()` of the groups, the local size and the limits lists a problem, return
   `NotSupported` with the first; log the groups and the samples. A `ComputePipelineBuilder()` with `ShaderPath()` of
   `"Shaders/plates.comp"`, the set layout, and a push range for the compute stage of the size of `Push`, into
   `trace_`.
6. `ExecuteIteration`, in place of Step 9's clear: a `Push` of `samples_` and `seed_`; the picture from `UNDEFINED` to
   `GENERAL`; bind the pipeline and the set; push; dispatch `groups_`; the picture to `TRANSFER_SRC_OPTIMAL`; the
   target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the whole picture onto the whole target,
   `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
7. `Shaders/plates.comp`, new: the README's first lines and constants, but for `kPi`, `kPlateTilt`, `kRoughness`,
   `kLightAt` and `kLightRadius`.
8. `Trace()`: given an origin, a direction and a `tmax`, with an `out` distance: `rayQueryInitializeEXT()` with the
   scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the origin, `0.0`, the direction and `tmax`; `rayQueryProceedEXT()` until it
   returns false; nothing committed: the distance `tmax` and `-1`; else the committed distance and the committed
   custom index.
9. `main`: the pixel; outside the image, return. The panel's width, a third of the image's; the panel, the pixel's x
   over it; the screen position of the pixel's centre within its panel; `forward`, `right` and `up`; the direction
   `normalize()` of the README's camera. `Trace()` from `kEye`, `tmax` `100.0`: a light gives its `kLightLight`; a
   plate `kF0` times `0.25`; nothing, black. `imageStore()` of it, each channel clamped to at most 1, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way. Checked here only by reading it.
the set: the picture at binding 0, the top level at binding 1; the push block 8 bytes, `samples` then `seed` | the shader's declarations; `VeachScene::Push` must lay its bytes out the same: the `static_assert` holds its size to 8 bytes, the order, `samples` then `seed`, is yours to keep. Checked here only by reading it.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture where these numbers put the plates and the lights' images. Checked here only by reading it.
every query walked with `rayQueryProceedEXT` until it returns false | a query commits nothing until it is walked. Measured with no `rayQueryProceedEXT`: stage 3 stops, "Every ray query is walked through the scene" (run a20).
what a ray met, from `rayQueryGetIntersectionInstanceCustomIndexEXT` | the custom index is the number the app gave the [[instance]]; its place in the top level is another number, which happens to be the same here because the app adds them in that order, and is not what the README asks. Checked here only by reading it.

@checks

@hint
Lesson 140's Step 11 made its picture, set and blit the same way, with three panels here where it had two halves.
`cross(right, forward)` is the camera's up: right is +x and forward points down into the scene, so it points up and a
little forward. The trap: image rows count down from the top, so the screen's y is turned round for the direction,
`- screen.y`.

@pseudo
MakePicture: width != 3 * height: Failed(InvalidArgument)
             samples_ == 0: Failed(InvalidArgument)
             picture_ = ImageBuilder: target's size, R8G8B8A8_UNORM,
                        STORAGE | TRANSFER_SRC, "picture"

MakePipeline:
    set layout: 0 storage image, 1 acceleration structure (compute)
    allocator of 1 set; set_; write picture view (GENERAL) at 0,
        scene_ at 1
    groups_ = DispatchFor(size, {8, 8, 1})
    limits = QueryComputeLimits(Device().PhysicalHandle())
    ValidateDispatch(groups_, {8, 8, 1}, limits) lists a problem:
        Failed(NotSupported, the first)
    log
    trace_ = ComputePipelineBuilder: "Shaders/plates.comp", the layout,
             push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: push = {samples_, seed_}
    picture UNDEFINED -> GENERAL; bind, set, push, dispatch(groups_);
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST;
    blit, NEAREST; target -> FinalLayout(); submit

plates.comp:
    Trace(o, d, tmax, out t): query, walked; nothing: t = tmax, -1
                              else t = committed t, custom index
    main: pixel; outside: return
        panelWidth = width / 3; panel = x / panelWidth
        screen = ((x - panel * panelWidth, y) + 0.5)
                 / (panelWidth, height) * 2 - 1
        forward = normalize(kTarget - kEye); right = (1, 0, 0)
        up = cross(right, forward)
        view = normalize(forward + screen.x * kTanHalf * right
                         - screen.y * kTanHalf * up)
        first = Trace(kEye, view, 100, t)
        light: kLightLight[first - 4]; plate: kF0 * 0.25; nothing: 0
        imageStore(clamp(estimate, 0, 1), 1)

@mine

@seen Every stage runs now. The three panels show the same scene, flat: the four plates in one dim grey, stepping down towards the camera, the three small lights white and the large one orange above them, black everywhere else. 2 of 8, by accident: "MIS leaves the large light in the sharpest plate smooth" and "MIS leaves the small light in the roughest plate smooth" pass because a flat grey has no grain at all; every mean reads 0.2078 and every spread 0 (`renders/stepregions.out`, every check's value in each step's capture).

## Step 12 · BRDF sampling, with Lesson 39's model {think}

@job
`plates.comp` again: every plate pixel's light estimated by BRDF sampling, in all three panels for now. Each pixel
draws `samples` pairs; each direction of a pair from the plate's GGX lobe: a facet normal `h` with the density
`D(h) cos(theta_h)`, the light's direction `l` the eye's direction [[reflected]] about it, from `OffsetRayOrigin` of the
plate's point, traced. A direction below the plate, or one that meets nothing or a plate, brings nothing; one that
meets light j brings `f x kLightLight[j] x cos(theta)`, `f` Lesson 39's specular BRDF. Each sample is divided by the
lobe's pdf of `l`, `D cos(theta_h) / (4 (v . h))`; a pair is the average of its two; the pixel the sum over the pairs
over `samples`.

@idea
1. **Every pixel its own numbers.** Lesson 139's PCG, ported to GLSL as the README gives it: `PcgHash`, a stream's
   `NextUint` and `NextFloat` from its top 24 bits ([Lesson 139](lesson:139#step-9), Step 9), and `PixelRng`, the
   stream of one pixel ([Lesson 139](lesson:139#step-10), Step 10), given the seed where Lesson 139 gives the frame.
   Every number the pixel needs is drawn from that one stream, in order: the state is passed `inout`.
2. **Off the plate.** A ray that starts exactly on the plate can meet the plate again at once. Lesson 129's
   `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8) [[moves]] it off by a number of float steps; ported to
   GLSL as Lesson 132's apps port it ([Lesson 132](lesson:132#step-12), Step 12). Every ray from a plate starts there.
3. **Lesson 39's model.** `a` is the roughness squared; GGX's `D`, `a^2 / (pi ((n.h)^2 (a^2 - 1) + 1)^2)`; Smith's
   `G`, one factor of `c / (c (1 - k) + k)` for the light and one for the eye, `k = (roughness + 1)^2 / 8`; Schlick's
   `F` of `h . v`; all over `max(0.001, 4 (n.l)(n.v))` ([Lesson 39](lesson:39#step-9), Step 9). A metal, so no diffuse
   part.
4. **Directions from the lobe.** As [Lesson 137](lesson:137#step-12)'s App A (Step 12 there): `cos(theta_h)^2 =
   (1 - u) / (1 + (a^2 - 1) u)` gives facet normals with the density `D cos(theta_h)`; the angle about the normal is a
   whole turn times the next number; `l = reflect(-v, h)`. A small turn of `h` turns `l` twice as far, so the pdf of
   `l` is `D cos(theta_h) / (4 (v . h))`. A direction that falls below the plate brings nothing back, and still counts.
5. **What a sample is.** `g = f x L x cos(theta)` over its pdf, as [Lesson 136](lesson:136#step-1) taught (Step 1
   there). One struct carries `g` and the pdf, so that Steps 13 and 14 can give it the other strategy's pdf too.

@plan
1. `plates.comp`: `kPi`; `kPlateTilt` and `kRoughness` as the README; the README's `PcgHash()`, `NextUint()`,
   `NextFloat()` and `PixelRng()`; Lesson 129's `OffsetRayOrigin()` in GLSL; `AboutNormal()`, Lesson 140's, and
   `Around()`, given a cosine, an angle and the normal, the direction that far from the normal at that angle about it.
2. `D()`, given `n.h` and `a`; `G1()`, given a cosine and the roughness; `Brdf()`, given the normal, `v`, `l` and the
   roughness: the README's formulas, every cosine at least `0.0`.
3. `PdfLobe()`, given the normal, `v`, `l` and the roughness: the half vector `normalize()` of `v` plus `l`; `D()` of
   `n.h` and the roughness squared, times `n.h`, over four times `h.v`, kept from going below a hundred-millionth.
4. The struct `Sample`: a `vec3` `g` and a `float` `pdfLobe`. `FromLobe()`, given the origin, the normal, `v`, the
   roughness and the stream `inout`: `u`; `h` from `Around()` of the README's cosine and a whole turn times the next
   number; `l` the `reflect()` of minus `v` about `h`; the sample with `g` 0 and `PdfLobe()` of `l`. If `n.l` is 0 or
   below, return it. `Trace()` to `100.0`: below `kFirstLight`, return it; else `g` is `Brdf()` times that light's
   `kLightLight` times `n.l`.
5. `Over()`, given `g` and a pdf: `g` over the pdf where the pdf is above 0, else 0.
6. `main`, where a plate was met, in place of the flat grey: the normal from its tilt, `radians()` of `kPlateTilt`;
   its roughness; `v` minus the [[view]]; the origin `OffsetRayOrigin()` of the point and the normal; the stream
   `PixelRng()` of x, y, the width and `push.seed`; a sum from 0. `samples` times: two `FromLobe()` samples, `a` and
   `b`; add half of `Over()` of each by its `pdfLobe`. The estimate is the sum over `samples`.

@rules
the stream `PixelRng(x, y, width, push.seed)`, Lesson 139's PCG as the README gives it, passed `inout` | every pixel must draw its own numbers, and each draw the next: the checks' ranges hold for 21 seeds (Step 6).
every ray from a plate starts at `OffsetRayOrigin(p, n)`, tMin 0 | a ray started on the plate can meet the plate's own triangles. Not measured in this app; Lesson 140's App A, with every ray started at the point itself, lost its ceiling's light (Lesson 140, Step 7, run a11).
Lesson 39's specular model: `a` the roughness squared, both factors of G, the division by `4 (n.l)(n.v)`, the pi in D | measured: with `a` the roughness, the left panel's sharpest plate 0.3247 (run a15); with one factor of G, 0.5319 (a16); without the division by `4 (n.l)(n.v)`, 0.6107 (a17), each failing "BRDF sampling finds the large light in the sharpest plate", whose range is 0.46 to 0.5. D without its pi cancels in this panel, since the pdf uses the same D; the middle panel sees it, 0.2137 (a18).
the lobe's pdf of `l`, `D cos(theta_h) / (4 (v . h))` | measured with the pdf of `h` instead, no division by `4 (v . h)`: the left panel's sharpest plate 0.2122, and "BRDF sampling finds the large light in the sharpest plate" fails (run a19).
a pair is the average of its two samples | each sample alone is a whole estimate; the pair is two. Checked here only by reading it.

@checks

@hint
Lesson 137's App A has `D`, `G1`, `Brdf`, `Around` and the lobe's draw; there one roughness, here one a plate, so they
take it. `reflect(i, n)` is GLSL's mirror of `i` about `n`; given minus `v`, the way from the eye, it gives the way on.
The trap: `D` takes `a`, the roughness squared, but `G1`'s `k` takes the roughness.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
OffsetRayOrigin(p, n): Lesson 129's, in GLSL
Around(c, phi, n) = AboutNormal((cos(phi) s, sin(phi) s, c), n),
                    s = sqrt(max(0, 1 - c * c))
D(nh, a), G1(c, roughness), Brdf(n, v, l, roughness): Lesson 39's
PdfLobe(n, v, l, r): h = normalize(v + l)
                     return D(n.h, r * r) * n.h / max(1e-8, 4 h.v)

struct Sample: g, pdfLobe
FromLobe(origin, n, v, r, inout rng):
    a = r * r; u = NextFloat(rng)
    h = Around(sqrt((1 - u) / (1 + (a * a - 1) * u)), 2 pi NextFloat, n)
    l = reflect(-v, h); s = Sample(0, PdfLobe(n, v, l, r))
    n.l <= 0: return s
    hit = Trace(origin, l, 100, t); hit < kFirstLight: return s
    s.g = Brdf(n, v, l, r) * kLightLight[hit - 4] * n.l; return s
Over(g, p) = p > 0 ? g / p : 0

main, a plate met:
    n = (0, cos(tilt), sin(tilt)); r = kRoughness[first]; v = -view
    origin = OffsetRayOrigin(kEye + t * view, n)
    rng = PixelRng(x, y, width, push.seed); sum = 0
    repeat samples times:
        a = FromLobe(...); b = FromLobe(...)
        sum += 0.5 * (Over(a.g, a.pdfLobe) + Over(b.g, b.pdfLobe))
    estimate = sum / samples

@mine

@seen All three panels are BRDF sampling: the sharp plates show every light's image, the rough plates only the large lights' glows and the small lights' specks. 4 of 8: the large light in the sharpest plate is 0.4800 in the left and right panels, but the middle panel, drawing from the lobe too, is smooth there, 0.0031, and on the roughest plate the right panel finds the smallest light only in specks, 0.0216 (`renders/stepregions.out`).

## Step 13 · Light sampling, in the middle {think}

@job
`plates.comp` again: the middle panel draws its directions towards the lights. `FromLight`: a light chosen uniformly,
`j = min(int(4 u), 3)`; a point uniform over its sphere; from the offset origin the way to it, `d^2`, `d` and `w`;
`cos(theta)` at the plate and `cos(theta')` at the light; nothing if either is 0 or below; a shadow ray along `w` to
`d x (1 - 1e-4)`, and nothing if it meets anything; else `f x kLightLight[j] x cos(theta)`. Its pdf, `PdfLight`, is the
chance of the light times the pdf of the point over the sphere's area, turned into solid angle:
`1 / 4 x d^2 / (cos(theta') 4 pi r^2)`. The middle panel's pairs are two such samples, each over that pdf, averaged.
The left and right panels stay as Step 12 made them.

@idea
1. **Choose a light, then a point on it.** [Lesson 140](lesson:140#step-18)'s App B (Step 18 there) chose one lamp a
   sample with a chance and divided by it; here the four lights send out the same power, so each is chosen with the
   chance 1 / 4.
2. **A point uniform over a sphere.** `z = 1 - 2 u` uniform from -1 to 1 and an angle a whole turn times the next
   number: a band of a sphere has an area in proportion to its height, so points with `z` uniform are uniform over the
   area, `1 / (4 pi r^2)`. The point is the light's centre plus its radius times that unit vector, which is also the
   sphere's outward normal there.
3. **Into solid angle.** [Lesson 140](lesson:140#step-2) (Step 2 there) and maths day [M21](maths:21): a pdf over area
   becomes one over solid angle times `d^2 / cos(theta')`, `theta'` the angle at the light between its normal and the
   way back to the plate.
4. **Half the points are on the far side.** A point on the far half of the sphere faces away from the plate:
   `cos(theta')` is 0 or below, and the sample brings nothing, but it still counts. So does a point the plate faces away
   from, `cos(theta)` 0 or below.
5. **The shadow ray, just short.** [Lesson 129](lesson:129#step-10)'s rule (Step 10 there): from the offset origin to
   `d x (1 - 1e-4)`, so that the light itself, which is in the scene, is not counted as in the way. Here nothing stands
   between a plate and a light, so the ray finds nothing; it is there because it must be (Step 7).

@plan
1. `plates.comp`: `kLightAt` and `kLightRadius` as the README.
2. `PdfLight()`, given the light, the distance squared and the cosine at the light: 0 if that cosine is 0 or below;
   else a quarter of the distance squared over the cosine times four `kPi` times the radius squared.
3. `Sample`: a third member, `float` `pdfLight`. In `FromLobe()` it is `0.0` for now.
4. `FromLight()`, with `FromLobe()`'s parameters: `j`, the smaller of the next number times four, as an `int`, and 3;
   `z`, one less twice the next number; the angle a whole turn times the next; `outward`, the unit vector of `z` and the
   angle; `q`, the light's centre plus its radius times `outward`; `toLight` from the origin to `q`, `d2` its `dot()`
   with itself, `d` its root, `w` it over `d`; `cosTheta` the normal's `dot()` with `w`, `cosLight` `outward`'s with
   minus `w`.
5. The sample with `g` 0, `pdfLobe` `0.0` for now and `PdfLight()` of `j`, `d2` and `cosLight`. If either cosine is 0
   or below, return it. If `Trace()` from the origin along `w` to `d` times one less a ten-thousandth meets anything, return it.
   Else `g` is `Brdf()` of `w` times the light's `kLightLight` times `cosTheta`.
6. `main`: in the pair's loop, the middle panel, `panel` 1, takes two `FromLight()` samples and adds half of `Over()` of
   each by its `pdfLight`; the other panels as before.

@rules
the light chosen with the chance 1 / 4, a point uniform over its sphere, the pdf `1 / 4 x d^2 / (cos(theta') 4 pi r^2)` | Lesson 140, Step 2. Measured in the middle panel, on the near plate under the smallest light, the region of "Light sampling weighs each point on a light by its distance, its cosine and the light's area", whose range is 0.06 to 0.08: the area left out, 0.9765 (run a10); `d` for `d^2`, 0.5703 (a11); the cosine at the light left out, 0.1359 (a12); the chance 1 / 4 left out, 0.0170 (a13).
nothing when `cos(theta)` or `cos(theta')` is 0 or below | a point on the light's far side, or one below the plate, sends nothing to it. Here a shadow ray to a point on the far side meets the light's near side first, so leaving the check out changes nothing a check reads; checked only by reading it.
the shadow ray from `OffsetRayOrigin`, `tmax` `d x (1 - 1e-4)`; the light counted only if it meets nothing | measured with no shadow ray: every check passed, every value the same (run a14). Nothing stands between a plate and a light in this scene; a scene with something in the way needs it, as Lesson 140's App A measured (Lesson 140, Step 7, run a08). Checked here only by reading it.
the middle panel's pairs from the lights, the left panel's from the lobe | measured with the left panel drawing towards the lights: its sharpest plate 0.0503 and its roughest plate's spread 0.0275, and "BRDF sampling seldom finds the small light in the roughest plate" fails (run a08); with the middle panel drawing from the lobe: its sharpest plate's spread 0.0031, and "Light sampling seldom finds the sharpest plate's narrow lobe" fails (run a09).

@checks

@hint
Lesson 140's `LampSeen` is the same sample on a square; here the point is on a sphere and the chance of the light is
in the pdf. `outward` is both where the point is on the unit sphere and the light's normal there. The trap:
`cos(theta')` is the light's normal against the way back to the plate, minus `w`, not `w`.

@pseudo
PdfLight(j, d2, cosLight): cosLight <= 0: return 0
    return 0.25 * d2 / (cosLight * 4 pi r[j]^2)

struct Sample: g, pdfLobe, pdfLight      (FromLobe: pdfLight 0 for now)
FromLight(origin, n, v, r, inout rng):
    j = min(int(NextFloat * 4), 3)
    z = 1 - 2 NextFloat; phi = 2 pi NextFloat; s2 = sqrt(max(0, 1 - z z))
    outward = (s2 cos(phi), z, s2 sin(phi))
    q = kLightAt[j] + kLightRadius[j] * outward
    toLight = q - origin; d2 = dot(toLight, toLight); d = sqrt(d2)
    w = toLight / d; cosTheta = dot(n, w); cosLight = dot(outward, -w)
    s = Sample(0, 0, PdfLight(j, d2, cosLight))
    cosTheta <= 0 or cosLight <= 0: return s
    Trace(origin, w, d * (1 - 1e-4), t) >= 0: return s
    s.g = Brdf(n, v, w, r) * kLightLight[j] * cosTheta; return s

main, the pair's loop:
    panel 1: a = FromLight(...); b = FromLight(...)
             sum += 0.5 * (Over(a.g, a.pdfLight) + Over(b.g, b.pdfLight))
    else: as Step 12

@mine

@seen The middle panel is light sampling now: the rough plates glow under every light, and the sharp plates' large-light images are speckled. 6 of 8: the right panel is still BRDF sampling, so on the roughest plate under the smallest light it reads 0.0216 with a spread of 0.1214; Step 14 makes it MIS.

## Step 14 · MIS on the right: the balance heuristic {think}

@job
`plates.comp` again: the right panel's pairs become MIS. Each pair is one `FromLobe` sample and one `FromLight`
sample; each sample is divided by the sum of both strategies' pdfs, each taken at that sample's own direction; the
two are added, not averaged. For that each sample now carries the other strategy's pdf of its direction too: a lobe
direction that meets light j, the light strategy's pdf of reaching that point, from the distance and the point's
normal; a light direction, the lobe's pdf of it.

@idea
1. **Step 2, in a scene.** A direction either strategy could have drawn is counted by both, and each sample takes only
   its share: its own pdf over the sum of both. The shares add up to 1 at every direction, so the estimate stays
   right; where one pdf is far larger, the strategy that suits that direction gets nearly all the weight.
2. **The other pdf, at the same direction.** A lobe direction that meets light j at the distance `t` met the light's
   [[surface]] at a point whose normal is the way from the light's centre to it: the light strategy's pdf of that
   direction is `PdfLight` of `t^2` and that cosine, the same formula as for its own samples. A light direction `w` has
   the lobe's pdf `PdfLobe` of `w`. A lobe direction that meets no light has a light pdf of 0, and brings nothing
   anyway.
3. **Who carries what.** The figure gives the lobe's share at the centre of each light's image: on the far plate the
   lobe carries every light, even the smallest; on the near plate the light strategy carries the two smallest lights
   and 72% of the third, and the lobe still 80% of the largest.
4. **Added, not averaged.** A single strategy's pair is two whole estimates, so it is halved; MIS's pair is one
   estimate, each sample carrying its share.

@figure plates

@plan
1. `FromLobe()`: where the direction met light j, `q`, the origin plus the distance along `l`; `pdfLight` is
   `PdfLight()` of `j`, the distance squared, and the `dot()` of `q` less the light's centre, made unit length, with
   minus `l`.
2. `FromLight()`: the sample's `pdfLobe` is `PdfLobe()` of the normal, `v`, `w` and the roughness, in place of `0.0`.
3. `main`: in the pair's loop, the left panel, `panel` 0, takes two `FromLobe()` samples, as before; the middle as
   Step 13; the right one `FromLobe()` sample `a` and one `FromLight()` sample `b`, and adds `Over()` of `a.g` by
   `a.pdfLobe` plus `a.pdfLight`, plus `Over()` of `b.g` by `b.pdfLobe` plus `b.pdfLight`.

@rules
each sample over `p_lobe(w) + p_light(w)`, both at its own direction; the pair's two added | Step 2. Measured: both samples over their own pdf, the sharpest plate's spread 0.0743 (run a01); the lobe's sample over its own pdf alone, the roughest plate's spread 0.1032 (a02); the light's alone, the sharpest plate's 0.0750 (a03); the other pdf at the other direction, the sharpest plate 0.4343 (a04); the pair halved, 0.2401 (a05); one of each averaged, each over its own pdf, 0.2587 (a06). Each fails a check of the right panel.
the balance heuristic | Veach's power heuristic, each sample's `g` times its own pdf over the sum of the squares of both pdfs, is right on average too: measured, every check passed, the right panel's spreads 0.0069 and 0.0335 against 0.0078 and 0.0334 (run a07). The README asks for the balance heuristic, which Step 2 explains and App B shows.
the light's pdf of a lobe direction from the point it met: `t^2` and the cosine at that point | the same pdf the light's own samples are divided by, so that the shares add up to 1. The light here is a mesh of 64 by 32, whose faces lie inside the true sphere by at most 0.5% of the radius; the point met is on a face, the light's own samples on the sphere: the two pdfs of one direction differ by that little, and the checks' ranges were measured with it.

@checks

@hint
`a` and `b` already carry everything once each sample has both pdfs: the right panel's line is one statement. The
trap: each denominator is at its own sample's direction, `a`'s two pdfs under `a.g` and `b`'s under `b.g`.

@pseudo
FromLobe, a light met: q = origin + t * l
    s.pdfLight = PdfLight(j, t * t, dot(normalize(q - kLightAt[j]), -l))
FromLight: s = Sample(0, PdfLobe(n, v, w, r), PdfLight(j, d2, cosLight))

main, the pair's loop:
    panel 0: two FromLobe, each over its pdfLobe, halved
    panel 1: two FromLight, each over its pdfLight, halved
    panel 2: a = FromLobe(...); b = FromLight(...)
             sum += Over(a.g, a.pdfLobe + a.pdfLight)
                  + Over(b.g, b.pdfLobe + b.pdfLight)

@mine

@seen All five stages pass, 8 of 8: App A is done. The right panel is right and smooth on all four plates: 0.4801 with a spread of 0.0078 in the sharpest plate, 0.0680 with 0.0334 in the roughest.

## Step 15 · App B: the app, its options, and a device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `SkyWeights.hpp` and `SkyWeights.cpp`. The class
`Apps::SkyWeights` declares two options of its own, `--samples` (pairs of directions a pixel, 32) and `--seed` (141);
makes a device that can dispatch compute; and each frame clears the target to one dark grey and leaves it in the
layout the framework expects.

@idea
1. **The same start as App A.** The class, `main`'s one line, two options declared in the constructor, and one step of
   `Setup`, the device (Step 9).
2. **No ray queries.** The ball is the one thing in the scene, a sphere of radius 1 that the shader meets by its own
   formula, as Lesson 137's App B did; nothing casts a shadow on it. So the device needs no ray tracing: a queue family
   that can draw, which `DeviceFeatureSet` asks for by default and the frame's blit needs, and that can dispatch,
   `ComputeOperations()`.
3. **The frame starts from nothing**, as in Step 9: the target from `UNDEFINED`, cleared, on to its `FinalLayout()`, and
   one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `SkyWeights.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::SkyWeights`.
2. `SkyWeights.hpp`: the class `SkyWeights`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration`, and two `uint32_t` members, `samples_` of `32u` and `seed_` of `141u`.
3. `SkyWeights.cpp`: the constructor passes `"SkyWeights"` and a brief to `App`, then
   `AddOption()` of `"samples"` and of `"seed"`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet` with `ComputeOperations()`, [[moved]] into
   `CreateDevice()`.
5. `ExecuteIteration`: as Step 9's: begin, the target to `TRANSFER_DST_OPTIMAL`, cleared to `0.1f` grey, on to its
   `FinalLayout()`, end, and return what `Submit()` returns.

@rules
the class `Apps::SkyWeights` in `Source/SkyWeights.hpp` and `Source/SkyWeights.cpp`; the options `samples` 32 and `seed` 141 | the README's names (checked here only by reading them); the checks run with the defaults, and all 21 seeds tried passed (Step 6).

@checks Stage 3 first looks for `Source/Shaders/weights.comp`, which Step 16 writes: no check is read until then.

@hint
Step 9's files, without the extensions and features of ray queries, and with the class's own name.

@pseudo
main: return Run<Apps::SkyWeights>(argc, argv)
SkyWeights(): App("SkyWeights", "A ball under a sunset sky: ...")
    AddOption("samples", "Pairs of directions a pixel: ...", samples_)  32
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)  141
Setup: RunSteps("Setup", {"device": DeviceFeatureSet, ComputeOperations(),
                          CreateDevice(move(features))})
ExecuteIteration: as Step 9: clear the target to grey, FinalLayout(), submit

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/weights.comp`, which Step 16 writes.

## Step 16 · The map, its two running sums, and the ball {think}

@job
`MakeMap`, a new step of `Setup`, `"map"`: the sky map and the two tables that draw from it, made on the CPU and put in
three host buffers. Every texel's light, the sky at its centre, and its weight, the light's brightness times
`sin(theta)`; along each row, the running sum of the weights over the row's total; down the rows, the running sum of
the rows' totals over the map's total, and the total. It logs the map's size and total. `MakePicture` and
`MakePipeline` as App A's, with the three buffers at bindings 1 to 3 and the pipeline from `Shaders/weights.comp`.
`Shaders/weights.comp`, new: the README's first lines and constants. Each pixel's camera ray, in its panel; behind the
ball, the left panel shows the map along the ray and the other two black; the ball, for now, the map along its normal
times its albedo, in all three.

@idea
1. **The map, as Lesson 137's.** [Lesson 137](lesson:137#step-14)'s App B (Step 14 there) made the same map: row 0 the
   zenith and row 127 the nadir, each texel the sky at its centre's direction, `theta = pi (row + 0.5) / 128` from the
   zenith and `phi = 2 pi (column + 0.5) / 256` around. The sky: a ground below the horizon, a gradient from the
   horizon's orange to the zenith's blue, and a sun 5 degrees in radius, 10 across, of light 100, 75 and 45
   (`kSunCos`, 0.9962, is the cosine of 5.0 degrees; `renders/mapsums.out` counts its 42 texels).
2. **The weight, and why `sin(theta)`.** A texel's chance should follow the light it holds over the sphere. Texels near
   a pole cover less of the sphere than texels at the horizon, in proportion to `sin(theta)`: so the weight is the
   light's brightness, Rec. 709's `0.2126 r + 0.7152 g + 0.0722 b`, times `sin(theta)`.
3. **Two running sums.** A row is drawn by the running sum of the rows' totals, a column by its own row's running sum,
   each over its total so that it ends at 1 ([Lesson 137](lesson:137#step-15), Step 15 there made them on the GPU
   with Lesson 58's prefix sums; here 128 rows of 256 are a loop on the CPU, run once). The first of the two, the
   running sum of the rows' totals, is the **marginal**: it picks the row. Its last entry is exactly 1: the total over
   itself, in `double`, in the same order.
4. **Three host buffers.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer the CPU writes once,
   with the storage usage; the shader reads them as three storage buffers. The map's `vec4` holds the light in rgb and
   the weight in a; the marginal is 128 floats then the total, which `SkyWeights::Marginal` lays out the same.
5. **The ball by its own formula.** From the eye at (0, 0, 4) along the ray, the ball of radius 1 about the origin is
   met where `b = eye . ray`, `c = eye . eye - 1` and `b^2 - c` is at least 0, at the distance `-b - sqrt(b^2 - c)`;
   the normal is the point met. Lesson 137's App B met it the same way.

@plan
1. `SkyWeights.hpp`: the struct `Push`, two `uint32_t`, `samples` and `seed`; `kMapWidth` of `256u` and `kMapHeight`
   of `128u`, constants of the class, static and constant-evaluated; the struct `Marginal`, a `float` array `cdf` of
   `kMapHeight` and a `float` `total`; private `MakeMap()`, `MakePicture()` and `MakePipeline()`; the members `map_`,
   `rows_`, `marginal_`, optional `Buffer`s, and `picture_`, `setLayout_`, `sets_`, `set_`, `draw_` and `groups_`.
2. `SkyWeights.cpp`, in an unnamed namespace: `kPi`; the README's ground, horizon, zenith, sun, `kSunCos` of
   `0.9962f` and sun's light; `Sky()`, given a direction, as the README; `kGroup` of `8u`; a `static_assert` that
   `Push` is `8u` bytes and one that `Marginal` is 129 floats. `Setup`: three more steps, `"map"`, `"picture"` and
   `"pipeline"`.
3. `MakeMap`: a `vector` of 256 by 128 `glm::vec4`, one of as many floats for the rows, one of 128 `double`s for the
   rows' totals. For each row, `theta`; a running sum from 0; for each column, `phi`, the direction, its light `Sky()`,
   its weight; the texel; the running sum in the row's entry. Then each entry of the row over the row's total, which is
   kept.
4. The marginal: the map's total, the sum of the rows' totals; then, row by row, the running sum of the rows' totals
   over it; and the total.
5. Three `HostBuffer()`s with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`: the texels, `"map"`, into `map_`; the rows,
   `"rows"`, into `rows_`; the one `Marginal`, `"marginal"`, into `marginal_`. Log the map's size and total.
6. `MakePicture`: as App A's. `MakePipeline`: as App A's, but binding 1, 2 and 3 each `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`
   in place of the scene, the allocator with three, each buffer written whole, `VK_WHOLE_SIZE`; the pipeline from
   `"Shaders/weights.comp"`, into `draw_`. `ExecuteIteration`: App A's, with `draw_`.
7. `weights.comp`, new: the README's first lines and constants. `TexelOf()`, given a direction: `theta` its `acos()`
   from y; `phi` `atan()` of z and x, plus a whole turn when below 0; the column and the row, each at most the last.
   `Lookup()`: that texel's light.
8. `main`: the pixel; outside, return. The panel, and `x` within it; the screen position, the ray. If `b` squared less `c` is below
   0: the left panel stores `Lookup()` of the ray, at most 1, the others black; return. Else the normal; for now every
   panel stores `kAlbedo` times `Lookup()` of the normal, at most 1.

@rules
== The map
each texel the sky at its centre, `theta = pi (row + 0.5) / 128`, `phi = 2 pi (column + 0.5) / 256` | the shader's `TexelOf` looks a direction up by the same angles, row 0 at the zenith: the two must agree, or a direction's light and its chance belong to different texels. Checked here only by reading it.
the weight the brightness times `sin(theta)` | a row's texels near a pole cover less of the sphere. A weight without the sine draws the poles too often and is still right on average, since the pdf the shader divides by is the texel's own chance: Lesson 137 measured it pass (Lesson 137, Step 7, run b05).
every row's running sum over the row's total; the rows' running sum over the map's total | the searches look for the first entry above a number from 0 to just under 1, and the pdf takes the chance as the weight over the total. Measured with the rows' sums not over their totals: the map's share on the sunlit side 0.0010, and five checks fail (run b10); the marginal not over the map's total: 0.0627, and two fail (b11).
== The shader
the first lines as the README gives them | the app's set and push constants match the declarations; the three buffers at bindings 1, 2 and 3. Checked here only by reading it.

@checks

@hint
Lesson 137's `rows.comp` has the same `Sky` and the same weight; on the CPU it is two loops, rows outside and columns
inside. Keep the running sums in `double` and store them as `float`: the last entry of every sum is then 1, or within
one float step of it (my code stores each row's sum as a `float` before it divides, and row 53 ends 0.99999994,
`renders/mapsums.out`); the search by halves never looks past the last column, so that does no harm. The
trap: the shader's `TexelOf` and the CPU's texel centres must use the same angles, row 0 at the zenith.

@pseudo
SkyWeights.cpp: Sky(d): ground below 0, mix(horizon, zenith, sqrt(d.y)),
                plus the sun's light where dot(d, sun) > kSunCos
MakeMap:
    for row: theta = pi (row + 0.5) / 128; running = 0
        for column: phi = 2 pi (column + 0.5) / 256
            d = (sin theta cos phi, cos theta, sin theta sin phi)
            light = Sky(d); weight = brightness(light) * sin(theta)
            texels[row][column] = (light, weight)
            running += weight; rows[row][column] = running
        rows[row][...] /= running; rowTotal[row] = running
    total = sum of rowTotal; running = 0
    for row: running += rowTotal[row]; marginal.cdf[row] = running / total
    marginal.total = total
    map_, rows_, marginal_ = HostBuffer(..., STORAGE_BUFFER, name); log
MakePicture, MakePipeline: as App A's; bindings 1..3 storage buffers

weights.comp main:
    panel = pixel.x / panelWidth; x = pixel.x - panel * panelWidth
    ray = normalize((screen.x kTanHalf, -screen.y kTanHalf, -1))
    b = dot(kEye, ray); c = dot(kEye, kEye) - 1
    b * b - c < 0: store panel 0 ? Lookup(ray) : 0; return
    n = normalize(kEye + (-b - sqrt(b * b - c)) * ray)
    store min(kAlbedo * Lookup(n), 1)          (for now)

@mine

@seen Every stage runs now. The left panel shows the sky behind the ball, in the map's bands of colour; on all three, the ball shows the map along its normal: the zenith's blue at its top, the horizon's orange across its middle, the ground below, and the sun only as a white sliver at its left edge. 0 of 6: every mean reads 0.3257, and the sunlit side's spread 0.1366: no random number is drawn yet, so all of it is the map changing across the region (`renders/stepregions.out`).

## Step 17 · Cosine-weighted directions, from Lesson 139's numbers {think}

@job
`weights.comp` again: the ball's light estimated by cosine-weighted directions, in all three panels for now. Each pixel
draws from its stream, `PixelRng` of its x within its panel, its y, the panel's width and the seed, `samples`
directions cosine-weighted about the normal; each brings `kAlbedo / pi x` the map's light along it `x cos(theta)`,
over its pdf `cos(theta) / pi`; the pixel is their average.

@idea
1. **Lesson 139's numbers.** The README's `PcgHash`, `NextUint`, `NextFloat` and `PixelRng`, as App A's (Step 12).
2. **The panel's pixel.** Each panel's pixel draws the stream of the same pixel of the other panels: `x` within the
   panel and the panel's width give the three panels the same streams. Step 19 needs it: its middle and right panels
   take the left panel's estimate apart, and they add up to it only if they are made of the same samples. Each pixel
   still has its own stream, as [Lesson 139](lesson:139#step-5) asks (Step 5 there): no two pixels of a panel share one.
3. **Cosine-weighted directions.** A point of the unit disc, `sqrt(r)` from its centre, lifted onto the hemisphere,
   turned to stand on the normal by Duff and others' basis, as [Lesson 136](lesson:136#step-12)'s App A drew them
   (Step 12 there). Its pdf is `cos(theta) / pi`; for a matte ball, `f = albedo / pi`, so each sample comes to the
   albedo times the light along it.
4. **Where they do badly.** The sun is 5 degrees in radius, 10 across: at most about one cosine direction in 127 finds
   it from the sunlit side ([Lesson 137](lesson:137#step-5), Step 5), so the sunlit side is speckled.

@plan
1. `weights.comp`: the README's `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()`; `AboutNormal()` as App A's;
   `CosineDirection()`, given the normal and the stream `inout`; `PdfCosine()`, given the normal and a direction: the
   cosine, at least 0, over `kPi`; `Over()` as App A's.
2. `main`, after the normal, in place of Step 16's flat ball: the stream `PixelRng()` of `x`, the pixel's y, the
   panel's width and `push.seed`; a sum from 0. `samples` times: `l1` from `CosineDirection()`; `g1`, `kAlbedo` over
   `kPi` times `Lookup()` of `l1` times its cosine, at least 0; add `Over()` of `g1` by `PdfCosine()` of `l1`.
3. Store the sum over `samples`, at most 1, in every panel.

@rules
the stream `PixelRng(x, y, panelWidth, push.seed)`, `x` within the panel | the middle and right panels add up to the left only if their pixels draw the same numbers (Step 19). Measured with the picture's x and width: every check passed, every value within 0.0022 of the app's (run b15): the shares are still right on average, only no longer of the same samples.
every number drawn from the pixel's one stream, in order, the state passed `inout` | Lesson 139, Steps 4 and 5. Measured with the stream started again for every pair: every pair the same numbers, the sunlit side's spread 0.3275 (run b12); with `NextFloat` given the state by value: every number the same, 0.3652 (b13); with every pixel the same stream, 0.0333 (b14); each fails "The sum: little grain, and every pixel its own", whose range is 0.06 to 0.12.

@checks

@hint
App A's generator and `AboutNormal`; `CosineDirection` is Lesson 136's, with `NextFloat` for its numbers.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: as App A's
CosineDirection(n, inout rng): r = NextFloat; phi = 2 pi NextFloat
    q = sqrt(r)
    return AboutNormal((cos(phi) q, sin(phi) q, sqrt(1 - r)), n)
PdfCosine(n, l) = max(dot(n, l), 0) / pi

main, after n:
    rng = PixelRng(x, y, panelWidth, push.seed); sum = 0
    repeat samples times:
        l1 = CosineDirection(n, rng)
        g1 = kAlbedo / pi * Lookup(l1) * max(dot(n, l1), 0)
        sum += Over(g1, PdfCosine(n, l1))
    store min(sum / samples, 1)              (every panel, for now)

@mine

@seen The ball is lit now, in all three panels the same: the sunlit side speckled with the sun's light, found by at most about one cosine direction in 127 (Step 17), the side in shadow smooth. 2 of 6: the side in shadow, 0.2394, and, by accident, "The map's directions bring the sun", since the right panel is the cosine estimate too, 0.3666 there, the same as the sunlit side of the left panel: the three panels are identical at this step (`renders/stepregions.out`).

## Step 18 · Directions from the map's light {think}

@job
`weights.comp` again: each pair now also draws a direction from the map's light. `FindRow`: the first row whose
marginal entry is above a number; `FindColumn`: in that row the first column whose entry is above the next; then a
point inside the texel from two more. `PdfMap`, of any direction: its texel's weight over the total, times 256 x 128,
over `2 pi^2 sin(theta)`. For now each strategy alone, each sample over its own pdf: the middle panel the cosine
estimate, the right panel the map's, the left their average.

@idea
1. **Draw where the light is.** [Lesson 137](lesson:137#step-17)'s App B (Step 17 there): a row by the rows' running
   sum, a column by that row's, a point inside the texel. The chance of a texel is its weight over the total.
2. **A binary search by halves.** The first entry above `u`: start at 0 and try steps of 64, 32, ... 1; at each, if the
   entry at the start plus the step, less one, is not above `u`, every entry up to it is not either, and the start [[moves]]
   on by the step. After the seven steps the start is the first entry above `u`: 64 + 32 + ... + 1 is 127, the last
   row, whose entry is 1 and above every `u`. Columns take eight steps, from 128.
   Lesson 137 wrote the search with a low and a high end meeting; on the course's GPU, in this shader, that form
   ended the run with exit code 139, a segmentation fault while the app ran, at stage 4, with `uint` ends, with `int` ends and
   with the loop kept from unrolling (`renders/searchcrash.sh`, `renders/searchcrash.out`); why was not found. The
   form by halves ran. Both are right, and another GPU should run either; only the form by halves was run here.
3. **From a texel's chance to a pdf over directions.** The chance of a texel, spread over its area of the map, `1 / (256
   x 128)` of it, is the chance times 256 x 128 per unit of the map; a map's area `d(phi) d(theta)` is `sin(theta)
   d(phi) d(theta)` of directions, over a map of `2 pi` by `pi`: so the pdf is the chance times 256 x 128 over
   `2 pi^2 sin(theta)` ([Lesson 137](lesson:137#step-5), Step 5).
4. **Each alone, for now.** The middle panel keeps Step 17's estimate; the right shows the map's alone; the left
   averages the two, each over its own pdf. Each alone is right on average; each is grainy where the other is not.

@plan
1. `weights.comp`: `FindRow()`, given `u`: `low` from 0; for a step from half `kHeight` down to 1, halving: if the
   marginal `cdf` at `low` plus the step less one is not above `u`, `low` [[moves]] on by the step; return `low`.
   `FindColumn()`, given the row and `u`: the same over the row's entries of `rows.cdf`, from half `kWidth`.
2. `MapDirection()`, given the stream `inout`: the row from `FindRow()` of the next number; the column from
   `FindColumn()` of the row and the next; `theta` `kPi` times the row plus the next number over `kHeight`; `phi` a
   whole turn times the column plus the next over `kWidth`; the direction of the two.
3. `PdfMap()`, given a direction: `sinTheta` the root of one less its y squared, at least 0; 0 where it is 0; else the
   alpha of the texel at `TexelOf()` of it over `marginal.total`, times `kWidth` times `kHeight`, over two `kPi`
   squared times `sinTheta`.
4. `main`, in place of Step 17's loop: two sums, `cosineAlone` and `mapAlone`; `samples` times: `l1` from
   `CosineDirection()`, `l2` from `MapDirection()`, their `g1` and `g2`; `cosineAlone` gains `Over()` of `g1` by
   `PdfCosine()` of `l1`, `mapAlone` `Over()` of `g2` by `PdfMap()` of `l2`. Each over `samples`.
5. Store, at most 1: in the left panel half the two added; in the middle `cosineAlone`; on the right `mapAlone`.

@rules
the first row, then column, whose running sum is above the number; the point inside the texel from two more numbers | Lesson 137, Step 17. Measured with the rows' sums not over their totals and with the marginal not over the map's total: the map's share on the sunlit side 0.0010 and 0.0627, and "The map's directions bring the sun" fails (runs b10, b11).
the pdf: the texel's weight over the total, times 256 x 128, over `2 pi^2 sin(theta)`; 0 where the sine is 0 | Lesson 137, Step 5. Measured without the 256 x 128: the sunlit side white, 0 of 6 (run b09). Without the `sin(theta)`: every check passed, the sunlit side 0.6009 against 0.5840 (run b08); Lesson 137's App B, with directions from the map alone, failed its check without it (Lesson 137, Step 7, run b02). Here MIS hides most of it: checked only by reading it.

@checks

@hint
Lesson 137's `picture.comp` has `MapDirection`'s body and the pdf. A loop `for (uint step = kHeight / 2u; step > 0u;
step /= 2u)` runs the steps by halves. The trap: the pdf's `sin(theta)` is the sine of the direction's own theta, not
of its texel's centre.

@pseudo
FindRow(u): low = 0
    for step = 64, 32, ..., 1: if marginal.cdf[low + step - 1] <= u:
                                   low += step
    return low
FindColumn(row, u): the same over rows.cdf[row * 256 + ...], from 128
MapDirection(inout rng): row = FindRow(NextFloat)
    column = FindColumn(row, NextFloat)
    theta = pi (row + NextFloat) / 128
    phi = 2 pi (column + NextFloat) / 256
    return (sin theta cos phi, cos theta, sin theta sin phi)
PdfMap(l): s = sqrt(max(0, 1 - l.y^2)); s <= 0: return 0
    return map.texel[TexelOf(l)].a / total * 256 * 128 / (2 pi^2 s)

main: repeat samples times: l1 = CosineDirection; l2 = MapDirection
          cosineAlone += Over(g1, PdfCosine(n, l1))
          mapAlone    += Over(g2, PdfMap(l2))
      each / samples
      store panel 0: 0.5 (cosineAlone + mapAlone); 1: cosineAlone;
            2: mapAlone

@mine

@seen The right panel is the map's estimate now: its sunlit side bright and only lightly grained; the middle is still the cosine estimate, speckled; the left their average, speckled too. 1 of 6: the side in shadow, 0.2384 (`renders/stepregions.out`). Each alone is right on average before its pixels are stored, and neither is a share: on the sunlit side the right panel reads 0.5844, near the finished app's 0.5840, the middle 0.3694, since its specks clip at 1 pixel by pixel (Step 3).

## Step 19 · The balance heuristic, and the two shares {think}

@job
`weights.comp` again: the pair is weighed by the balance heuristic. The cosine direction's sample is divided by
`p_cos(l1) + p_map(l1)` and goes into the cosine share; the map direction's by `p_cos(l2) + p_map(l2)` and goes into
the map share. Each share over `samples`. The left panel stores the two shares added, the middle the cosine share, the
right the map share.

@idea
1. **Step 2, on a sky.** Each sample takes its own pdf's share of the weight at its own direction: the two shares of any
   one direction add up to 1, so the sum is right.
2. **Who carries what.** Toward the sun, the map's pdf is 14.9 per steradian, 53 to 77 times the cosine's over the
   sunlit region the checks read, and at least 47 times anywhere (`renders/mapsums.out`): a cosine direction that finds
   the sun counts for almost nothing, and the sun's light comes from the map's directions, which find it about every
   third time (its texels hold 0.367 of the map's weight). Toward the dim sky the map's pdf is small and the cosine's carries the light. So the middle panel is the sky's
   light, smooth, and the right panel the sun's, on the sunlit side.
3. **The two shares add up to the left.** They are made of the same samples, the same pixel's stream in each panel
   (Step 17): the middle and the right panels, before each is rounded to 8 bits, add up to the left panel exactly.

@figure shares

@plan
1. `main`, in place of Step 18's two sums: `cosineShare` and `mapShare`; in the loop, `cosineShare` gains `Over()` of
   `g1` by `PdfCosine()` of `l1` plus `PdfMap()` of `l1`, and `mapShare` `Over()` of `g2` by `PdfCosine()` of `l2`
   plus `PdfMap()` of `l2`.
2. Each over `samples`; store, at most 1: in the left panel the two added, in the middle `cosineShare`, on the right
   `mapShare`.

@rules
each sample over `p_cos + p_map` at its own direction; the left panel the two shares added | Step 2. Measured: both over their own pdf, the sunlit side 0.8398 (run b01); the cosine sample alone, the cosine share 0.3694 (b02); the map's alone, the map's share in shadow 0.2374 (b03); the other pdf at the other direction, the side in shadow 0.1771 (b04); the weights swapped, the cosine share 0.2200 (b05); the pair halved, 0.2921 (b06).
the balance heuristic | measured with the power heuristic: the map's share in shadow 0.0284, and "The map's directions bring little to the side in shadow" fails (run b07). It is right on average, but its shares are not the balance heuristic's.

@checks

@hint
Step 18's loop, with each sample's denominator the sum of both pdfs at its own direction. The trap: the left panel
adds the two shares; it does not average them.

@pseudo
main: repeat samples times: l1, l2, g1, g2 as before
          cosineShare += Over(g1, PdfCosine(n, l1) + PdfMap(l1))
          mapShare    += Over(g2, PdfCosine(n, l2) + PdfMap(l2))
      each / samples
      store panel 0: cosineShare + mapShare; 1: cosineShare;
            2: mapShare

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The middle panel is the sky's light, smooth, 0.1852 on the sunlit side; the right is the sun's, 0.3991 there and 0.0576 on the side in shadow; the left, their sum, 0.5840 with a spread of 0.0811.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 141
RunApps.bat 141
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display.
Every picture check is a range that held for 21 seeds and for a store rounded down or up (Step 6); another GPU's
arithmetic should stay inside them, but has not been tried.

Then play: App A with `--samples 512`, and compare the three panels; App B with `--samples 1024`, and watch the two shares.

@box At work
Production path tracers combine BRDF sampling and light sampling at every bounce with MIS, nearly always with the
balance heuristic or Veach's power heuristic, which squares the pdfs and favours the larger one more. The scheme is Eric
Veach and Leonidas Guibas's, from 1995, and App A is drawn after the test scene they showed it with. A renderer that did only one of the
two would be noisy wherever lights are large and [[surfaces]] glossy, or lights small and [[surfaces]] rough; one that
samples an environment map, as App B does, weighs the map's directions against the BRDF's the same way.
@end

# Where this shows up next

- [Lesson 142](lesson:142) is Russian roulette: paths ended at random, and their survivors weighed up.
- [Lesson 143](lesson:143) is refraction, total internal reflection and caustics.
