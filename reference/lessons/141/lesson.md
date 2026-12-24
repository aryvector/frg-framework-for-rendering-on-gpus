lesson: 141
title: Multiple importance sampling
emoji: ⚖️
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 140, about ten minutes. A colleague's next event estimate is right under the lamp, but two
corners the lamp lights alike come out 5.8% too bright and 5.4% too dark. Before you open a hint, say where on the lamp
its points can land.

@fixit 140a

# Before you start

@outcome
Two ways to draw a direction, each good where the other is bad: from the BRDF's lobe, as in Lesson 137, and from the
light, as in Lesson 140. **Multiple importance sampling** (MIS) draws one direction each way and weighs both with the
**balance heuristic**: each sample over the sum of both pdfs at its own direction. Measured first, on the course's GPU
(lavapipe, a software GPU), with a program in plain Vulkan: a glossy floor under a small sun and under a large light.
Each single strategy fails once there, and MIS never does. Then two apps of yours on your framework, checked by
`RunApps`. App A follows Eric Veach's test scene: four metal plates, sharp to rough, under four round lights, small to
large, seen three times side by side, by BRDF sampling, by light sampling, and by MIS. App B takes MIS apart: a white
ball under a sunset sky, its estimate on the left, and beside it, from the same numbers, what each strategy brought.

**Time:** about four hours. Ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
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
region's spread, the standard deviation of its pixels' brightness, is all noise.

@figure rows

- **Top**: a 5-degree sun, `L_e` 40, over a broad lobe, `n` 4: exact 0.4523. The light is the sharp part. A direction
  from the lobe lands in the sun 1.9% of the time, and then brings back about 24: `f x L_e x cos(theta) / pdf` is
  `0.5 x 6 / 5 x 40 x cos(theta)` for the lobe's directions.
- **Bottom**: a 60-degree light, `L_e` 1, over a sharp lobe, `n` 256: exact 0.5. The BRDF is the sharp part. A direction
  from the light is uniform over a cone of 60 degrees. It brings back `64.5 x cos(theta)^257`: above 1 only within
  10.3 degrees of the normal, for 3.2% of the light's directions, and up to 64.5 there.

Steps 1 to 4 and their figures work some numbers out by hand: 1.9%, 10.3 degrees, the pdfs and shares of Step 2,
54.3%, 12.2% and 263. `renders/worked.py` works them out again; its output is `renders/worked.out`.

Each strategy is right on average in both rows. [Lesson 135](lesson:135#step-3) measured two pdfs, uniform and
cosine-weighted, that both were (Step 3 there), and so is any pdf above 0 wherever the light can arrive. But each is
quiet only where its own pdf follows the sharp part.

## Step 2 · Both at once: the balance heuristic {background}

Draw one direction from the lobe and one from the light. Divide each sample's `g = f x L_i x cos(theta)` not by the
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
0.80. The light's share is 0.98. A lobe direction that hits the sun brings back 0.440 to 0.448, not 24 (worked out at
the end of `renders/make.out`, shown in Step 4). In the bottom row the lobe's pdf at the top of the lobe is 40.9, the
light's 0.318:

@figure weights

## Step 3 · Measured: the six cells {background}

Part 1's shader, `renders/shaders/shader.comp`, at 384 by 256, 16 pairs a pixel, 32 rays, then 64 pairs. Each cell
gives its mean and spread, taken as `RunApps`' checks take a region's, its pixels at white and at black, and its root
mean square off the exact value. Everything `renders/measure141.cpp` printed is in `renders/make.out`:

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
Every run was made under the validation layer 1.4.357 on lavapipe (llvmpipe, LLVM 21.1.7; Vulkan 1.4.318), as the
last line of `renders/make.out` records. The program's own messenger takes the layer's errors of the validation kind
and lets each call go on; `layer: nothing` under a run means none came, and none came in any run.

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
  the exact value plus the other's share. On top, the lobe's sample alone adds the light's share, 0.4439: 0.4523 +
  0.4439 = 0.896 worked out, before the clip at 1; 0.5901 measured, after it (the clip of the first bullet). The
  light's alone adds the lobe's share, 0.0084: 0.4601 against 0.4523 + 0.0084 = 0.4607. The shares are worked out by
  integrating them over the cone (`renders/measure141.cpp`; shown below the list).
- **The other pdf at the other direction**: at a direction the two weights no longer add up to 1: wrong on top, 0.4556,
  and more than twice as noisy below, 0.0550 against 0.0234.
- **The light's pdf over the hemisphere**: 263 times too small, `1 / (1 - cos 5 degrees)`. The top row is white in
  both columns that use it.
- **The lobe's pdf with n**: 257 / 256 too large in the bottom row, 0.5020 where 0.5 belongs, less than one step of
  8-bit colour. In the top row, where n is 4, every BRDF sample is 5 / 4 too large: that cell's spread grew from 0.4137
  to 0.4752. At Lesson 137's exponent, 64, it is 65 / 64, 1.6%, a single step of 8-bit colour. There a range of 0.240
  to 0.249 sees it on a GPU that rounds a stored colour to the nearest step or up, not on one that rounds down
  ([Lesson 137](lesson:137#step-4), Step 4).

The shares, worked out, with the bottom row's: there the lobe's sample alone adds the light's 0.0187, 0.5 + 0.0187 =
0.5187, measured 0.5189.

@terminal renders/make.out 85-88

## Step 5 · Two apps: Veach's plates, and the weights seen {background}

Steps 1 to 4 measured one floor under one light, with a program in plain Vulkan. Now two apps of yours, on your
framework, take MIS to a whole scene, then take it apart.

**App A, Veach's plates.** After the scene Eric Veach and Leonidas Guibas drew in 1995 to show MIS. It has glossy
plates, one behind the other, from sharp to rough. Above and behind them is a row of round lights, from small to
large. Here there are four of each. The plates are metal, sharp at the back and rough at the front. The four lights
send out the same power, so the small ones are bright and the large ones dim. Each plate shows each light's image: on
the sharp plates a small light is a bright dot and a large one a disc; on the rough plates each light is a broad glow.
The plates are [Lesson 39](lesson:39#step-9)'s microfacet model (Step 9 there), metal, with no diffuse part. Three
panels of the same camera, 768 by 256, 32 pairs of directions a pixel, each pair two rays:

- On the **left**, **BRDF sampling**: both directions of a pair drawn from the plate's GGX lobe, as
  [Lesson 137](lesson:137#step-12)'s App A drew them (Step 12 there).
- In the **middle**, **light sampling**: both directions towards a point on a light, as
  [Lesson 140](lesson:140#step-2) chose a point on its lamp (Step 2 there), with a shadow ray.
- On the **right**, **MIS**: one direction of each kind, each over the sum of both pdfs at its own direction.

Which strategy carries a highlight depends on the plate and the light. At the centre of each light's image in each
plate: the lobe's pdf and the light strategy's pdf of the direction to the light, and the lobe's share. The figure
itself works them out from the scene's numbers (`diagrams.py`):

@figure plates

So the left panel is right on the sharp plates and speckled on the rough ones, where one lobe direction in thousands
finds the small lights' images. The middle panel is the other way round. The right panel is right on all four.

**App B, the weights seen.** [Lesson 137](lesson:137#step-5)'s App B (Step 5 there): a white ball under a sunset sky
held in a map of 256 by 128 texels. A small sun 12 degrees above the horizon holds 0.367 of the map's light. That
lesson estimated the ball once with cosine-weighted directions and once with directions drawn from the map's light,
and found each better on one side. Here each pixel draws a pair, one of each, weighed by the balance heuristic. The
picture shows three panels of the same ball, from the same random numbers, pixel for pixel:

- on the left, the estimate;
- in the middle, only what the cosine-weighted directions brought, each times its weight;
- on the right, only what the map's directions brought.

The middle and the right add up to the left.

@figure shares

@image 141-reference-a.png,141-reference-b.png The two finished apps, as `RunApps` captures them, each 768 by 256: App A, BRDF sampling, light sampling and MIS; App B, the estimate, the cosine directions' share and the map's share.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app was built once against the course's [[reference]] framework. It ran as `RunApps` runs it with the
seeds 1 to 20 and with its default, 141, each region check read as `RunApps` reads it. The specification
(Vulkan-Docs 1.4.357) says a GPU "should round to nearest", not that it must. So each app then ran with its default
seed and every pixel stored already rounded down to an 8-bit level, and rounded up. Every run, each value with its
check's range, is in `renders/seeds.out`:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-27

@terminal renders/seeds.out 47-48

Over the 21 runs of App A every region stayed inside its range. In the sharpest plate under the largest light:

- the left panel from 0.4797 to 0.4801 (0.46 to 0.5);
- the middle panel's spread from 0.1228 to 0.1993 (at least 0.06);
- the right panel from 0.4792 to 0.4807 (0.46 to 0.5) and its spread from 0.0072 to 0.0084 (at most 0.03).

In the roughest plate under the smallest light:

- the left panel's spread from 0.0782 to 0.1562 (at least 0.045);
- the middle panel from 0.0662 to 0.0694 and the right from 0.0664 to 0.0704 (0.06 to 0.08);
- the right's spread from 0.0317 to 0.0372 (at most 0.06).

App B's regions too:

- the sunlit side from 0.5774 to 0.5862 (0.55 to 0.62) and its spread from 0.0780 to 0.0840 (0.06 to 0.12);
- the side in shadow from 0.2388 to 0.2416 (0.22 to 0.26);
- the cosine share from 0.1842 to 0.1860 (0.16 to 0.21);
- the map's share on the sunlit side from 0.3928 to 0.4022 (0.36 to 0.44) and on the side in shadow from 0.0573 to
  0.0591 (0.04 to 0.08).

Rounded down or up, every mean [[moved]] by at most 0.0021, about half a step of 8-bit colour, and every spread by at
most 0.0005; every check passed.

The ranges that read a speckled panel are wide, because specks come and go with the numbers: the left panel's spread
in the roughest plate went from 0.0782 to 0.1562 over the 21 seeds. Each such range ends where the right strategy's
quiet region would be: a panel drawing with the other strategy spreads by 0.0031 or 0.0275 there (Step 7).

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`, with every region check's value, passing or not. A mistake here
shows in one of two ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for (run a20).
- **Stage 5** fails some of the checks of the picture (8 for App A, 6 for App B), and names them.

No run here stopped at stage 4: no mistake made the layer report anything. One run, a06, App A with MIS left out, one
sample of each kind averaged, each over its own pdf:

@terminal renders/appvariants.out 107-129

Two of them, as `RunApps` captured them:

@image 141-a06-mis-left-out.png,141-b05-weights-swapped.png Left: App A with MIS left out, one sample of each averaged, each over its own pdf (run a06): the right panel speckled where either single strategy is. Right: App B with the weights swapped (run b05): the cosine directions now carry the sun, in specks.

Four changes pass every check, each for a reason said where its code is written:

- the power heuristic (a07);
- no shadow ray (a14);
- the map's pdf without `sin(theta)` (b08);
- each pixel's stream taken from its place in the whole picture (b15).

The By-hand answers name the runs; the tables have all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (141), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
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

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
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
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/141a/Source/` (new) | `main.cpp`, `VeachScene.hpp`, `VeachScene.cpp`, `Shaders/plates.comp` | 9 to 14 |
| `Apps/141b/Source/` (new) | `main.cpp`, `SkyWeights.hpp`, `SkyWeights.cpp`, `Shaders/weights.comp` | 15 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. Each README gives its shader's first lines and every constant. The set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read
the picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. App A uses [Lesson 140](lesson:140)'s light sampling and
[Lesson 39](lesson:39)'s microfacet BRDF, whose lobe it draws from as [Lesson 137](lesson:137) did. App B uses
[Lesson 137](lesson:137)'s directions drawn from a map's light and [Lesson 139](lesson:139)'s streams of random
numbers. App A traces with ray queries from a compute shader, as [Lesson 126](lesson:126)'s apps did.

`RunApps.bat 141` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 141a` runs only App A. Run `RunApps.bat 141a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {quick sim=9}

App A's first form runs:

- two options of its own;
- a device that can build acceleration structures and ask ray queries;
- a frame that clears the whole target to a dark grey until Step 11 draws.

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
uint32_t samples = 32u, seed = 141u;                                       // the two options' defaults
uint32_t rays = 2u * samples;                                              // 64: each pair is two rays from a plate
```

**The contract.** The constructor declares `--samples` (32) and `--seed` (141); `Setup` runs one step, `"device"`,
Lesson 140's device made with `CreateDevice`. Each frame clears `whole` of the target to `grey`, leaves it in
`FinalLayout()`, and submits once.

`AddOption` names an option without its dashes, a line of help and the member it is read into; the framework parses
the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). The samples set
the work of a frame. The seed is mixed into every pixel's random numbers, so that a run can be repeated exactly, or
with other numbers (Step 6).

The device is the one Lesson 140's App A made ([Lesson 140](lesson:140#step-9), Step 9):

- a `DeviceFeatureSet` with `ComputeOperations()`;
- the extensions `VK_KHR_acceleration_structure` for the structures, `VK_KHR_ray_query` for the queries, and
  `VK_KHR_deferred_host_operations`, which the first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

Drawing, on by default, stays asked for: Step 11's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A GPU without one of them is not chosen. A device that cannot be made
comes back from `Setup` as an error, which the framework logs before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21). Lesson 126 measured a device without `rayQuery`: the layer reports at the
shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::VeachScene`, final, in `Source/VeachScene.hpp` and `Source/VeachScene.cpp`,
`main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No
run here changed them, so they are checked only by reading.

**Write** `main.cpp`, `VeachScene.hpp` and `VeachScene.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 10 · The plates and the lights: eight instances {think sim=10}

`Setup` gains a step `"scene"`, which builds what the rays will meet: two bottom levels, a square and a ball, and one
top level of eight [[instances]]. These are the four plates, custom indices 0 to 3, far to near, and the four lights,
4 to 7, small to large, as the README's table gives them. The far plate and the largest light, as their transforms
take the square and the ball:

```
const glm::mat4 one{1.f};
glm::mat4 plate = glm::scale(glm::rotate(glm::translate(one, glm::vec3{0.f, 2.f, -1.4f}), glm::radians(20.3f),
                                         glm::vec3{1.f, 0.f, 0.f}), glm::vec3{3.2f, 1.f, 0.6f});  // the far plate
glm::vec4 corner = plate * glm::vec4{1.f, 0.f, 1.f, 1.f};  // (3.2, 1.79, -0.837): the square's corner on the camera's side
glm::vec4 normal = plate * glm::vec4{0.f, 1.f, 0.f, 0.f};  // (0, 0.938, 0.347): (0, cos, sin) of 20.3 degrees
glm::mat4 light = glm::scale(glm::translate(one, glm::vec3{3.f, 5.f, -3.5f}), glm::vec3{0.9f});  // the largest light
glm::vec4 top = light * glm::vec4{0.f, 1.f, 0.f, 1.f};     // (3, 5.9, -3.5): the ball's top, 0.9 above its centre
```

A matrix product acts on a point from the right: the square is scaled to 6.4 by 1.2 first, turned next, and [[moved]]
to its centre last. A turn about x by a positive angle takes +y towards +z, the camera's side, so a plate's normal is
(0, cos, sin) of its turn. Each turn makes its plate face half-way between the camera and the row of lights, so that
every light's image lands across the middle of every plate. `glm::mat4` keeps its 16 floats column by column, and
`AsInstanceDesc` takes them in that order: `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs them into
the record's rows.

**The contract.** `"scene"` builds one bottom level of `Common::MakePlane(2, 1)`, the square, one of
`Common::MakeSphere(1, 64, 32)`, the ball, and one top level of eight records:

- plate i, the square with its transform and custom index i;
- light i, the ball scaled by its radius, [[moved]] to its centre, with custom index 4 + i.

It keeps the three structures as members, logs `the scene: 8 instances, 4 plates and 4 lights, a top level of N
bytes`, and returns `InvalidArgument` for a mesh `ValidateTriangles` finds a problem in or a record `MakeInstance`
refuses, and a failed build as it was.

Each mesh is built as Lesson 140's App A built its square and ball ([Lesson 140](lesson:140#step-10), Step 10):

- its vertices and indices in two `HostBuffer`s with the usages build input, read only, and shader device address;
- a `TriangleMeshDesc` of their addresses, the counts and a stride of 32 bytes, `sizeof(Common::Vertex3D)`;
- `ValidateTriangles`;
- `DescribeTriangles`;
- `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10).

The shader learns what a ray met from the custom index: below 4 a plate, 4 or more a light. The lights are in the
scene, so a direction from a plate's lobe finds a light by meeting it, and the camera sees them.

@byhand
Q: The far plate's other corner, the square's (-1, 0, -1)?
A: (-3.2, 2.21, -1.96): the turn lifts the plate's far edge 0.21 above its centre, as it lowers the near edge 0.21 below it.
Q: The turn and the scale swapped, `glm::rotate(glm::scale(glm::translate(one, centre), size), angle, x)`: the square turned first, then scaled. Where does the far plate's corner (1, 0, 1) go?
A: (3.2, 1.65, -0.837): 0.14 lower, and the plate now faces 31.7 degrees towards the camera, not 20.3, while the shader shades it with the normal of 20.3. No run here measured it: checked only by reading.
Q: A stride of 12, the size of a position alone?
A: The build reads normals and texture coordinates as positions. No run here measured it; Lesson 115 did: the meshes are splinters ([Lesson 115](lesson:115), its run b12).

**Also required.** The custom indices as the README's table: the shader looks up each plate's normal and roughness,
and each light's radiance, centre and radius, by them. No run here changed them: checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `square_`, `ball_` and `scene_`, and the README's
table as constants in the unnamed namespace.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` gives a pointer to the first of a matrix's 16 floats, in the order glm keeps them.
`std::copy_n(from, n, to)` copies `n` elements from `from` onward to `to`, as a loop of `n` assignments would.
@end

@nudge
Read the product from the right. Which matrix acts on the square first, and which last?

@nudge
The custom index and the place in the top level are two numbers. Which one does the shader read?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 11. The line it logs is the README's; `RunApps` keeps the app's own log in `Apps\141a\Output\RunApps`, and no check reads it.

## Step 11 · The picture, the pipeline, and what each ray meets {think sim=11}

`Setup` gains the steps `"picture"` and `"pipeline"`, each frame runs `plates.comp` and blits its picture onto the
target, and `plates.comp`, new, draws what each camera ray meets, flat. At 768 by 256, the camera's ray through pixel
(192, 109) of the left panel:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});      // 96 x 32 x 1 groups
glm::vec3 forward = glm::normalize(glm::vec3{0.f, 1.9f, 0.8f} - glm::vec3{0.f, 7.f, 18.f});  // (0, -0.284, -0.959)
glm::vec3 up = glm::cross(glm::vec3{1.f, 0.f, 0.f}, forward);                                // (0, 0.959, -0.284)
glm::vec2 screen = (glm::vec2{192.f, 109.f} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;  // (0.504, -0.145)
glm::vec3 view = glm::normalize(forward + screen.x * 0.25f * glm::vec3{1.f, 0.f, 0.f} - screen.y * 0.25f * up);  // (0.125, -0.248, -0.961)
```

A panel is a third of the width, 256 pixels. A pixel's x less its panel's start gives the three panels the same
[[view]], from `kEye` (0, 7, 18) towards `kTarget` (0, 1.9, 0.8), above the plates and looking down at them. The
camera's right is +x and its up the cross product of right and forward. The screen runs from -1 to 1 across the
panel, times `kTanHalf`, 0.25. Its y is turned, since image rows count down from the top.

**The contract.** `"picture"` returns `InvalidArgument` if the width is not three times the height, or for 0 samples;
else makes an image of the target's size, `R8G8B8A8_UNORM`, storage and transfer-source usage, named `"picture"`.
`"pipeline"` makes the set (the picture at binding 0 in `GENERAL`, the top level at binding 1) and the groups, checked
by `ValidateDispatch` (`NotSupported` with its first problem). It logs `X x Y groups of 8 x 8; N pairs of directions a
pixel` and makes the compute pipeline from `Shaders/plates.comp` with 8 bytes of push constants. Each frame:

- the picture from `UNDEFINED` to `GENERAL`;
- the pipeline, the set, the push constants `{samples, seed}`, the dispatch;
- the picture to `TRANSFER_SRC_OPTIMAL`;
- the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`;
- a `VK_FILTER_NEAREST` blit of the whole picture onto the whole target;
- the target to `FinalLayout()`;
- one `Submit`.

`plates.comp` starts with the README's first lines and constants, and stores for each pixel what its ray meets: a
light its `kLightLight`, a plate `kF0` times 0.25, nothing black, each channel at most 1.

A compute shader writes through a storage image. With `--window` the target is a swapchain image, made for drawing and
copying only ([Lesson 37](lesson:37#step-16), Step 16): so the shader writes a picture of its own and a blit copies it,
pixel for pixel. One invocation a pixel: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8
by 8 up; `ValidateDispatch` (Step 11 there) checks them against the limits `QueryComputeLimits` (Step 10 there) reads
from the physical device. What a ray meets is found as Lesson 140's App A found it: a query walked with
`rayQueryProceedEXT` until it returns false ([Lesson 126](lesson:126#step-11), Step 11). Nothing committed is -1, else
the committed [[instance]]'s custom index, with the distance.

@byhand
Q: Pixel (704, 109)?
A: The right panel, 2, at x 704 - 512 = 192 within it: the same `screen` and the same ray as pixel (192, 109). Every panel sees the same scene.
Q: Where does that ray meet the scene?
A: The far plate, at distance 20.2, at (2.52, 2.00, -1.40): 2.52 to the right of its centre, below the largest light at x = 3. Step 12 follows it on.
Q: At this step every region the checks read comes out 0.2078. Why that number?
A: `kF0` times 0.25 is (0.2125, 0.2125, 0.2), stored as the bytes 54, 54 and 51. A check reads a pixel's brightness as (r + g + b) / 3 / 255, 159 / 765 = 0.2078. Two checks pass by accident: a spread of at most 0.03 and one of at most 0.06 hold for a flat grey (`renders/stepregions.out`).
Q: No `rayQueryProceedEXT`?
A: Stage 3 stops: "Every ray query is walked through the scene" (run a20). A query commits nothing until it is walked.
Q: `--samples 0`, or `--width 512 --height 256`?
A: `Setup` fails at `"picture"` with `InvalidArgument`, and the run ends with code 1 before any frame. No run here gave either: checked only by reading.
Q: The largest light, seen straight from the camera?
A: Its `kLightLight`, (1.12, 0.56, 0.42), stored at most 1 a channel: (1, 0.56, 0.42), orange. The three smaller lights are white.

**Also required.** The push block's 8 bytes, `samples` then `seed`, as the shader declares them: a `static_assert`
holds the size, and the order is yours to keep. What a ray met from `rayQueryGetIntersectionInstanceCustomIndexEXT`,
not from the [[instance]]'s place in the top level, which happens to be the same number here. Checked only by reading.

**Write** the steps `"picture"` and `"pipeline"`, `MakePicture()`, `MakePipeline()`, the struct `Push`, the members
they fill, the frame's dispatch and blit in place of Step 9's clear, and `Shaders/plates.comp`.

@details Need a reminder? static_assert and sizeof
`static_assert(condition, "message")` is checked by the compiler: if the condition is false, the build stops with the
message. `sizeof(T)` is the number of bytes a `T` takes, so `static_assert(sizeof(Push) == 8u, "...")` holds a struct
to the size a shader expects.
@end

@nudge
Image rows count down from the top. Which sign does the screen's y need in the direction?

@nudge
What do you take away from a pixel's x to get its x within its panel?

@mine

@seen Every stage runs now. The three panels show the same scene, flat: the four plates in one dim grey, stepping down towards the camera, the three small lights white and the large one orange above them, black everywhere else. 2 of 8, by accident: "MIS leaves the large light in the sharpest plate smooth" and "MIS leaves the small light in the roughest plate smooth" pass because a flat grey has no grain at all; every mean reads 0.2078 and every spread 0 (`renders/stepregions.out`, every check's value in each step's capture).

## Step 12 · BRDF sampling, with Lesson 39's model {think sim=12}

`plates.comp` again: every plate pixel's light, estimated by BRDF sampling, in all three panels for now.

**The maths, whole.** Every number a pixel needs comes from its own stream:

- Lesson 139's PCG ported to GLSL as the README gives it (`PcgHash`, and a stream's `NextUint` and `NextFloat`,
  [Lesson 139](lesson:139#step-9), Step 9);
- the stream `PixelRng(x, y, width, push.seed)` of one pixel ([Lesson 139](lesson:139#step-10), Step 10), made once;
- every number drawn from it in order, the state passed `inout`.

Every ray from a plate starts at `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8). It is the point
[[moved]] off its plate by a number of float steps, so that the ray does not meet the plate it starts on. Lesson 132's
apps port it to GLSL ([Lesson 132](lesson:132#step-12), Step 12).

[Lesson 39](lesson:39#step-9)'s specular model (Step 9 there) is the plate's BRDF, a metal with no diffuse part:

- `a` is the roughness squared;
- GGX's `D(n.h) = a^2 / (pi ((n.h)^2 (a^2 - 1) + 1)^2)`;
- Smith's `G`, one factor `c / (c (1 - k) + k)` for the light and one for the eye, with `k = (roughness + 1)^2 / 8`;
- Schlick's `F` of `h . v`;
- `f = D G F / max(0.001, 4 (n.l)(n.v))`.

A direction from the lobe, as [Lesson 137](lesson:137#step-12)'s App A drew it (Step 12 there):

- from the next number `u`, a facet normal `h` at `cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u))` from the normal,
  at a whole turn times the next number about it;
- then `l = reflect(-v, h)`, the way from the eye mirrored about `h`.

Facet normals come with the
density `D cos(theta_h)`, and the pdf of `l` is that over `4 (v . h)`: `D(n.h) (n.h) / (4 (v . h))`. Measured from
`v`, an `h` at the angle `alpha` puts `l` at `2 alpha`, about the same axis. So a small patch of `h`,
`sin(alpha) d(alpha) d(phi)`, becomes `sin(2 alpha) 2 d(alpha) d(phi)`, which is `4 cos(alpha)` times as large, and
`cos(alpha)` is `v . h`.

A sample is `g = f x L x cos(theta)` over its pdf ([Lesson 136](lesson:136#step-1), Step 1): a direction below the
plate, or one that meets nothing or a plate, brings nothing, and still counts. A pair is the average of its two
samples; the pixel is the sum over the pairs over `samples`.

Step 11's pixel (192, 109), with its first number 0, which gives the lobe's peak, `h` = `n` (`D` and `Brdf` are the
README's formulas, in C++; `v` is Step 11's ray to four places):

```
float roughness = 0.06f, a = roughness * roughness;   // the far plate: a = 0.0036
glm::vec3 n{0.f, std::cos(glm::radians(20.3f)), std::sin(glm::radians(20.3f))};  // (0, 0.938, 0.347)
glm::vec3 v = -glm::normalize(glm::vec3{0.1249f, -0.2475f, -0.9608f});          // the way back to the eye: Step 11's ray, reversed
glm::vec3 l = glm::reflect(-v, n);                     // (0.125, 0.813, -0.568): u = 0 gives h = n
glm::vec3 h = glm::normalize(v + l);                   // n again, to a float's step
float pdf = D(glm::dot(n, h), a) * glm::dot(n, h) / (4.f * glm::dot(h, v));  // 10858 worked exactly: D(1) is 24561, v . h is 0.565
glm::vec3 g = Brdf(n, v, l, roughness) * glm::vec3{1.12f, 0.56f, 0.42f} * glm::dot(n, l);  // it meets the largest light
glm::vec3 brought = g / pdf;                           // (0.778, 0.389, 0.275): brightness 0.481
```

In `float` the peak is not worked exactly: the bracket `(n.h)^2 (a^2 - 1) + 1` takes a number near 1 from 1 and leaves
0.000013, and floats near 1 are 0.00000006 apart. `D` comes out 24659 at `n.h` exactly 1 and 24211 at 0.99999994, the
float just below it, not 24561, and the pdf is off 10858 with it. `Brdf` takes the same `n.h` the same way, so the
error cancels in what the sample brings back.

From the plate's point that direction meets the largest light near its centre. One sample brings back a brightness of
0.481: the 0.4800 that "BRDF sampling finds the large light in the sharpest plate" reads in the finished
app.

@question 24561 1
**The peak of D.** The far plate's `D` at `n.h` = 1?
@hint
At `n.h` = 1 the bracket is `a^2`, and `a` is 0.0036.
@worked
`D = a^2 / (pi a^4) = 1 / (pi a^2) = 1 / (pi x 0.00001296) = 24561`. The sharper the plate, the taller its peak.
@end

@question 0.987 0.001
**A draw on the near plate.** Roughness 0.4 and `u` = 0.5: `cos(theta_h)`?
@hint
`a` is 0.16, so `a^2` is 0.0256.
@worked
`sqrt(0.5 / (1 + (0.0256 - 1) x 0.5)) = sqrt(0.5 / 0.5128) = 0.987`: about 9 degrees from the normal. On the far plate
the same `u` gives 0.99999.
@end

@question 1 0
**D twice.** In `brought`, `D` is in `f` and in the pdf. If `D` lost its pi in both, by what factor would `brought`
change?
@hint
Write `brought` as `f x L x cos / pdf` and look for `D` above and below.
@worked
1: `D` is above and below, and cancels. BRDF sampling cannot see a `D` without its pi; light sampling, which divides by
a pdf without `D`, can.
@end

@question 0.245 0.001
**Smith's k.** `k` for the near plate, roughness 0.4?
@hint
`k` takes the roughness itself, not `a`.
@worked
`(0.4 + 1)^2 / 8 = 1.96 / 8 = 0.245`.
@end

**Write** in `plates.comp`:

- `kPi`, `kPlateTilt` and `kRoughness` as the README gives them;
- `PcgHash`, `NextUint`, `NextFloat` and `PixelRng`;
- `OffsetRayOrigin`;
- `AboutNormal`, Lesson 140's, and `Around`, given a cosine, an angle and the normal;
- `D`, `G1`, `Brdf` and `PdfLobe`;
- a struct `Sample` of `g` and `pdfLobe`;
- `FromLobe`, one sample;
- `Over(g, pdf)`;
- in `main`, for a plate met, the pairs in place of the flat grey.

Its edge cases:

- a direction with `n.l` at or below 0 brings nothing and still counts;
- a ray that meets nothing, or a plate, brings nothing;
- a pdf of 0 adds nothing;
- `h . v` is kept from 0 by at least `1e-8`;
- every cosine in `Brdf` at least 0;
- the stream is made once a pixel, before the pairs.

@byhand
Q: `a` taken as the roughness, not its square?
A: The sharp plates' lobes spread far wider. The left panel's sharpest plate reads 0.3247. "BRDF sampling finds the large light in the sharpest plate", whose range is 0.46 to 0.5, fails (run a15, 3 of 8).
Q: `G` with the eye's factor only?
A: Too bright: 0.5319 there, and 0.0886 in the middle panel's roughest plate against 0.068 (run a16).
Q: No division by `4 (n.l)(n.v)`?
A: Every sample scaled by `4 (n.l)(n.v)`: the sharpest plate brighter, 0.6107, the middle panel's roughest darker, 0.0545 (run a17).
Q: `D` without its pi?
A: The left panel cannot see it, as worked out above; the middle panel's roughest plate comes out 0.2137, pi times too bright (run a18).
Q: The pdf of `h`, without the division by `4 (v . h)`?
A: The left panel's sharpest plate 0.2122 where 0.4800 belongs (run a19).
Q: Every ray from the plate's point itself, not from `OffsetRayOrigin`?
A: Not measured in this app. Lesson 140's App A, its rays so started, lost its ceiling's light ([Lesson 140](lesson:140#step-7), Step 7, run a11). Checked only by reading.

@nudge
Which of `D`'s arguments is the roughness squared, and which of `G1`'s is the roughness itself?

@nudge
`reflect(i, n)` mirrors `i` about `n`. Which way must `i` point for the result to leave the plate?

@mine

@seen All three panels are BRDF sampling: the sharp plates show every light's image, the rough plates only the large lights' glows and the small lights' specks. 4 of 8: the large light in the sharpest plate is 0.4800 in the left and right panels, but the middle panel, drawing from the lobe too, is smooth there, 0.0031, and on the roughest plate the right panel finds the smallest light only in specks, 0.0216 (`renders/stepregions.out`).

## Step 13 · Light sampling, in the middle {think sim=13}

`plates.comp` again: the middle panel draws its directions towards the lights; the left and right panels stay as
Step 12 made them.

**The maths, whole.** First a light: the four send out the same power, so each is chosen with the chance 1 / 4,
`j = min(int(4 u), 3)`. [Lesson 140](lesson:140#step-18)'s App B (Step 18 there) chose one lamp a sample the same way,
and divided by its chance.

Then a point uniform over that light's sphere: `z = 1 - 2 u` uniform from -1 to 1, and an angle a whole turn times the
next number. A band of a sphere has an area in proportion to its height, so points with `z` uniform are uniform over
the area, with the pdf `1 / (4 pi r^2)` over it. The unit vector of `z` and the angle is `outward`; the point is the
light's centre plus its radius times `outward`, which is also the sphere's normal there.

Then into solid angle ([Lesson 140](lesson:140#step-2), Step 2, and maths day [M21](maths:21)): a pdf over area becomes
one over directions times `d^2 / cos(theta')`. `d` is the distance and `theta'` the angle at the light between its
normal and the way back to the plate. So the strategy's pdf of its direction is
`1 / 4 x d^2 / (cos(theta') 4 pi r^2)`.

A point on the far half of the sphere faces away from the plate: `cos(theta')` is 0 or below, and the sample brings
nothing, but it still counts. So does a point the plate faces away from, `cos(theta)` 0 or below. Last, the shadow ray
([Lesson 129](lesson:129#step-10), Step 10): from the offset origin to `d x (1 - 1e-4)`, just short, so that the light,
which is in the scene, is not itself in the way. If it meets nothing, the sample is `f x L x cos(theta)`.

From the near plate's centre to the point of the smallest light that faces it:

```
glm::vec3 origin{0.f, 0.65f, 4.6f};                    // the near plate's centre
glm::vec3 centre{-3.f, 5.f, -3.5f};                    // the smallest light, radius 0.03
glm::vec3 outward = -glm::normalize(centre - origin);  // the point of its sphere that faces the plate
glm::vec3 q = centre + 0.03f * outward;
glm::vec3 toLight = q - origin;
float d2 = glm::dot(toLight, toLight);                 // 92.95: d is 9.64
glm::vec3 w = toLight / std::sqrt(d2);
float cosLight = glm::dot(outward, -w);                // 1: the point faces the plate straight on
float pdf = 0.25f * d2 / (cosLight * 4.f * kPi * 0.03f * 0.03f);  // 2055: a quarter of d^2 over the light's area, 0.0113
```

@question 2 0
**Which light.** The first number `u` is 0.6. Which light, `j`?
@hint
`int` drops the fraction.
@worked
`int(2.4)` is 2: light 2, of radius 0.3.
@end

@question 1.89 0.01
**The largest light.** From the same origin, the largest light's point that faces it is 8.77 away. Its pdf?
@hint
The radius is 0.9; `cos(theta')` is 1 again.
@worked
`0.25 x 76.93 / (4 pi x 0.81) = 19.23 / 10.18 = 1.89`: 1087 times smaller than the smallest light's 2055. The same
chance is spread over 900 times the area, and `d^2` is 1.21 times smaller, 76.93 against 92.95.
@end

@question 0.25 0
**The top of a light.** What share of the points drawn on a sphere have `z` above 0.5?
@hint
`z = 1 - 2 u`, and `u` is spread evenly from 0 to 1.
@worked
`z > 0.5` when `u < 0.25`: a quarter. The cap above 0.5 is a quarter of the sphere's height, and so of its area.
@end

@question 21.4 0.05
**The same power.** The smallest light's `kLightLight` is (1071, 630, 189). Its r + g + b, times its area?
@hint
The area is `4 pi r^2`, with `r` 0.03.
@worked
`1890 x 4 pi x 0.0009 = 1890 x 0.01131 = 21.4`. The largest: `(1.12 + 0.56 + 0.42) x 4 pi x 0.81 = 2.1 x 10.18 = 21.4`.
Each light sends out the same, which is why each is chosen with the same chance.
@end

**Write** in `plates.comp`:

- `kLightAt` and `kLightRadius` as the README gives them;
- `PdfLight(j, d2, cosLight)`;
- a third member of `Sample`, `pdfLight`, 0 in `FromLobe` for now;
- `FromLight`, with `FromLobe`'s parameters;
- in `main`, the middle panel's pairs from two `FromLight` samples, each over its `pdfLight`, halved, while the other
  panels keep Step 12's.

Its edge cases:

- `PdfLight` is 0 where `cos(theta')` is 0 or below;
- a sample with either cosine at or below 0 brings nothing and still counts;
- `cos(theta')` takes `outward` against minus `w`;
- the shadow ray starts at the offset origin and stops at `d x (1 - 1e-4)`, and any hit before that leaves the sample
  at nothing.

@byhand
Q: The light's area left out of its pdf?
A: The middle panel's roughest plate comes out 0.9765, nearly white. "Light sampling weighs each point on a light by its distance, its cosine and the light's area", whose range is 0.06 to 0.08, fails (run a10).
Q: `d` where `d^2` belongs?
A: 0.5703 there (run a11).
Q: The cosine at the light left out?
A: 0.1359 there (run a12).
Q: The chance 1 / 4 left out?
A: Every light sample four times too small: 0.0170 (run a13).
Q: No shadow ray?
A: Every check passes, every value the same (run a14): nothing stands between a plate and a light in this scene. A scene with something in the way needs it, as Lesson 140's App A measured ([Lesson 140](lesson:140#step-7), Step 7, run a08). Checked only by reading.
Q: The middle panel left drawing from the lobe, as Step 12 made it?
A: Its sharpest plate is smooth, a spread of 0.0031, and "Light sampling seldom finds the sharpest plate's narrow lobe" fails (run a09): that check is the comparison, and needs the other strategy there.
Q: No check of `cos(theta')`?
A: A shadow ray to a point on the far side meets the light's near side first, so the sample still brings nothing, and no check changes. Checked only by reading.

@nudge
`cos(theta')` compares the light's normal with which way: from the plate to the light, or back?

@nudge
Where must the shadow ray stop, and why not at `d` itself?

@mine

@seen The middle panel is light sampling now: the rough plates glow under every light, and the sharp plates' large-light images are speckled. 6 of 8: the right panel is still BRDF sampling, so on the roughest plate under the smallest light it reads 0.0216 with a spread of 0.1214; Step 14 makes it MIS.

## Step 14 · MIS on the right: the balance heuristic {think sim=14}

`plates.comp` again: the right panel's pairs become MIS.

**The maths, whole.** Step 2, in a scene. Each pair is one `FromLobe` sample and one `FromLight` sample; each `g` is
divided by `p_lobe(w) + p_light(w)`, both taken at that sample's own direction `w`; the two are added.

So each sample now carries the other strategy's pdf of its own direction too. A lobe direction that meets light j at
the distance `t` met the light's [[surface]] at a point whose normal is the way from the light's centre to it. The
light strategy's pdf of that direction is `PdfLight` of `t^2` and that cosine, the same formula as for its own
samples. A lobe direction that meets no light has a light pdf of 0, and brings nothing anyway. A light direction `w`
has the lobe's pdf `PdfLobe(n, v, w)`.

Added, not averaged: a single strategy's pair is two whole estimates, so it is halved; MIS's pair is one estimate,
each sample carrying its share.

Step 12's direction, and Step 13's, under MIS:

```
float pLobe = 10858.f;                                            // Step 12: the far plate's lobe, at its peak
float t = 2.79f;                                                  // where that direction meets the largest light
float pLight = 0.25f * t * t / (1.f * 4.f * kPi * 0.9f * 0.9f);   // 0.191: the light strategy's pdf of it
float lobeShare = pLobe / (pLobe + pLight);                       // 0.99998: the lobe carries it
float pLightNear = 2055.f, pLobeNear = 0.224f;                    // Step 13: the near plate to the smallest light
float lightShare = pLightNear / (pLightNear + pLobeNear);         // 0.99989: the light strategy carries it
```

The figure in Step 5 gives the lobe's share at the centre of each light's image. On the far plate the lobe carries
every light, 97% of even the smallest. On the near plate the light strategy carries the two smallest lights and 72%
of the third, and the lobe still 80% of the largest.

@question 0.75 0
**A share.** A lobe sample whose direction has `p_lobe` 3 and `p_light` 1: what share of what it would bring alone does
it count?
@hint
Alone it is `g / 3`; under MIS `g / (3 + 1)`.
@worked
`(g / 4) / (g / 3) = 3 / 4`. Its own pdf over the sum.
@end

@question 0.5 0.001
**What it adds.** The same sample with `g` = 2?
@hint
Over the sum of both pdfs.
@worked
`2 / (3 + 1) = 0.5`.
@end

@question 0.9 0.001
**Veach's power heuristic.** It squares the pdfs before it divides: `p_lobe^2 / (p_lobe^2 + p_light^2)`. For 3 and 1?
@hint
9 over 9 + 1.
@worked
`9 / 10 = 0.9`, where the balance heuristic gives 0.75: it favours the larger pdf more.
@end

**Write** in `plates.comp`:

- in `FromLobe`, where the direction met light j, its `pdfLight` from the point met;
- in `FromLight`, its `pdfLobe` in place of 0;
- in `main`, the left panel two `FromLobe` samples as before, the middle as Step 13, and the right one of each, each
  over both its pdfs, the two added.

Its edge cases:

- each denominator holds the two pdfs of its own sample, never the other sample's;
- the light's pdf of a lobe direction takes `t^2` and the cosine at the point met, `normalize(q - kLightAt[j])`
  against minus `l`;
- a sum of 0 adds nothing;
- MIS's pair is not halved.

@byhand
Q: Both samples added, each over its own pdf?
A: Twice the value on average, clipped at 1: the right panel's sharpest plate spreads by 0.0743, its roughest by 0.1032, 4 of 8 (run a01).
Q: The lobe's sample over its own pdf alone?
A: The lobe's specks come back where the lobe does badly: the roughest plate 0.0813 with a spread of 0.1032 (run a02).
Q: The light's sample over its own pdf alone?
A: The light's specks come back in the sharpest plate: a spread of 0.0750 against 0.0078 (run a03).
Q: The other pdf taken at the other sample's direction?
A: The two weights of a direction no longer add up to 1: the sharpest plate 0.4343, the roughest plate's spread 0.0965 (run a04).
Q: MIS's pair halved?
A: Half as bright: 0.2401 in the sharpest plate, 0.0340 in the roughest (run a05).
Q: No MIS: one sample of each, averaged, each over its own pdf?
A: Right on average, with both strategies' specks: the sharpest plate 0.2587 with a spread of 0.0922, 4 of 8 (run a06, pictured in Step 7).
Q: The power heuristic in place of the balance heuristic?
A: Every check passes, the right panel's spreads 0.0069 and 0.0335 against the balance heuristic's 0.0078 and 0.0334 (run a07): it is right on average too. The README asks for the balance heuristic, which Step 2 explains and App B shows.

**Also required.** The light here is a mesh of 64 by 32 faces, while the light strategy's points lie on the true
sphere. So the two pdfs of one direction differ a little, and the checks' ranges were measured with that.

@nudge
Which two pdfs go under `a.g`, and at whose direction is each taken?

@nudge
A single strategy's pair is halved. Why is MIS's pair not?

@mine

@seen All five stages pass, 8 of 8: App A is done. The right panel is right and smooth on all four plates: 0.4801 with a spread of 0.0078 in the sharpest plate, 0.0680 with 0.0334 in the roughest.

## Step 15 · App B: the app, its options, and a device {quick sim=15}

App B's first form: App A's three files as they stood after Step 9, the class renamed `SkyWeights`, its brief its own,
and the device without ray tracing. The ball is the one thing in the scene, a sphere the shader meets by its own
formula, as Lesson 137's App B did, and nothing casts a shadow on it.

**The contract.** The constructor declares `--samples` (32) and `--seed` (141); `Setup` runs one step, `"device"`: a
`DeviceFeatureSet` with `ComputeOperations()` made with `CreateDevice`. Each frame clears the target to Step 9's grey,
leaves it in `FinalLayout()`, and submits once.

**Also required.** The class `Apps::SkyWeights`, final, in `Source/SkyWeights.hpp` and `Source/SkyWeights.cpp`
(the README's names); drawing stays asked for, as in Step 9, for the blit. Checked only by reading.

**Write** `main.cpp`, `SkyWeights.hpp` and `SkyWeights.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/weights.comp`, which Step 16 writes.

## Step 16 · The map, its two running sums, and the ball {think sim=16}

`Setup` gains the step `"map"`: the sky map and the two tables that draw from it, made once on the CPU and put in three
host buffers; then `"picture"` and `"pipeline"` as App A's. `weights.comp`, new, shows the ball lit by the map along
its normal, for now. The map is [Lesson 137](lesson:137#step-14)'s (Step 14 there): row 0 the zenith and row 127 the
nadir, each texel the sky at its centre's direction. The texel holding the sun's centre, and the ball met by the ray
through the middle of a panel:

```
float theta = kPi * (55.f + 0.5f) / 128.f;             // row 55: 78.0 degrees from the zenith
float phi = 2.f * kPi * (114.f + 0.5f) / 256.f;        // column 114: 161.0 degrees around
glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};  // (-0.925, 0.207, 0.318)
glm::vec3 light = Sky(d);                              // (100.6, 75.4, 45.4): the sun's (100, 75, 45) and the sky's
float weight = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f}) * std::sin(theta);  // 76.9
glm::vec3 eye{0.f, 0.f, 4.f}, ray{0.f, 0.f, -1.f};
float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;  // b -4, c 15: b^2 - c is 1, at least 0, so the ray meets
glm::vec3 point = eye + (-b - std::sqrt(b * b - c)) * ray;   // (0, 0, 1): 3 along the ray, also the normal there
```

`Sky` is the README's sky in C++: the ground below the horizon, a mix from the horizon's orange to the zenith's blue,
and the sun, 5 degrees in radius. `kSunCos`, 0.9962, is the cosine of 5.0 degrees; `renders/mapsums.out` counts the
sun's 42 texels. A texel's weight is its brightness, by the weights of Rec. 709 (the HD video colour standard),
`0.2126 r + 0.7152 g + 0.0722 b`, times `sin(theta)`:
texels near a pole cover less of the sphere, in proportion to `sin(theta)`, so their chance must be smaller.

Then two running sums, each over its own total so that it ends at 1:

- along each row, the running sum of its weights, which draws a column;
- down the rows, the running sum of the rows' totals, the **marginal**, which draws a row.

[Lesson 137](lesson:137#step-15) (Step 15 there) made them on the GPU with prefix sums; here 128 rows of 256 are a loop
on the CPU, run once. Kept in `double` and stored as `float`, the marginal's last entry is exactly 1: the total over
itself, in the same order (`renders/mapsums.out`).

**The contract.** `"map"` makes:

- 256 by 128 texels, each a `glm::vec4` of its light and its weight;
- 256 by 128 floats, each row's running sum over that row's total;
- a `Marginal` of 128 floats, the rows' running sum over the map's total, then the total.

It puts them in three host buffers of storage usage, `"map"`, `"rows"` and `"marginal"`, and
logs `a map of 256 x 128 texels, total weight W`. `"picture"` and `"pipeline"` are App A's, with bindings 1, 2 and 3
storage buffers, each written whole, and the pipeline from `Shaders/weights.comp`. `weights.comp` starts with the
README's first lines. It looks the map up by a direction (`TexelOf`, `Lookup`). Behind the ball the left panel shows
the map along the ray and the other two black. On the ball every panel shows `kAlbedo` times the map along its normal,
at most 1, for now.

@byhand
Q: A row of four texels with the weights 1, 3, 0 and 4: its running sums over its total?
A: 0.125, 0.5, 0.5 and 1. The texel of weight 0 adds nothing: its entry is the one before it, so no number draws it.
Q: The rows' sums not divided by their totals?
A: The first entries run from 0.0021 to 0.6280. In the sun's rows the running sum passes 1 by column 2, while the sun is at columns 111 to 118 (`renders/mapsums.out`). The map's share on the sunlit side is 0.0010, 1 of 6 (run b10).
Q: The marginal not divided by the map's total?
A: Its entries are 0.6296, 2.5195, ..., up to 8786.2, so a number from 0 to 1 draws row 0 or 1, at the zenith. The map's share on the sunlit side is 0.0627, 4 of 6 (run b11).
Q: The weight without `sin(theta)`?
A: More draws go to the poles, and the estimate stays right on average, since the pdf the shader divides by is the texel's own chance. Lesson 137 measured it pass ([Lesson 137](lesson:137#step-7), Step 7, run b05). No run here: checked only by reading.
Q: Pixel (64, 120) of a panel: where does its ray meet the ball?
A: At (-0.498, 0.059, 0.865), which is also the normal there: on the ball's left, the side facing the sun, whose direction has x -0.93.

**Also required.** `TexelOf` uses the same angles as the CPU's texel centres, row 0 at the zenith: `theta` from +y by
`acos`, `phi` by `atan(z, x)` plus a whole turn when below 0. Each index is at most the last. Else a direction's light
and its chance belong to different texels. `static_assert`s hold `Push` to 8 bytes and `Marginal` to 129 floats.
Checked only by reading.

**Write** the steps `"map"`, `"picture"` and `"pipeline"`, `MakeMap()`, `MakePicture()`, `MakePipeline()`, the structs
`Push` and `Marginal`, `kMapWidth` and `kMapHeight`, the members they fill, App A's frame with this pipeline, and
`Shaders/weights.comp`.

@details Need a reminder? static constexpr members
`static constexpr uint32_t kMapWidth = 256u;` inside a class is one value for the whole class, known to the compiler,
so it can size an array: `float cdf[kMapHeight];`. Code outside the class names it `SkyWeights::kMapWidth`.
@end

@nudge
Row 0 is the zenith. Which angle does a row give, and which a column?

@nudge
Two running sums, each over its own total: which total divides a row's entries, and which the marginal's?

@mine

@seen Every stage runs now. The left panel shows the sky behind the ball, in the map's bands of colour; on all three, the ball shows the map along its normal: the zenith's blue at its top, the horizon's orange across its middle, the ground below, and the sun only as a white sliver at its left edge. 0 of 6: every mean reads 0.3257, and the sunlit side's spread 0.1366: no random number is drawn yet, so all of it is the map changing across the region (`renders/stepregions.out`).

## Step 17 · Cosine-weighted directions, from Lesson 139's numbers {think sim=17}

`weights.comp` again: the ball's light estimated by cosine-weighted directions, in all three panels for now. Each pixel
draws from the stream of its place in its panel, so the same pixel of the three panels draws the same numbers. Pixel
(64, 120) of the left panel and pixel (320, 120) of the middle one (`PixelRng`, `NextFloat` and `CosineDirection` are
the shader's, in C++):

```
uint32_t left = PixelRng(64u, 120u, 256u, 141u);            // 1522181264: x 64 in its panel, y 120, the panel's width, the seed
uint32_t middle = PixelRng(320u - 256u, 120u, 256u, 141u);  // 1522181264: x 320 less its panel's start, the same stream
glm::vec3 n{-0.498f, 0.059f, 0.865f};                       // the ball's normal there (Step 16)
glm::vec3 l1 = CosineDirection(n, left);                    // (0.573, 0.577, 0.582): from the numbers 0.936 and 0.096
glm::vec3 l2 = CosineDirection(n, middle);                  // (0.573, 0.577, 0.582): the same direction
float pdf = std::max(glm::dot(n, l1), 0.f) / kPi;          // 0.080: its cosine, 0.253, over pi
```

**The contract.** Each pixel makes its stream once, `PixelRng(x, y, panelWidth, push.seed)` with `x` within its panel.
`samples` times it draws a cosine-weighted direction `l1`, whose `g1` is `kAlbedo / pi x` the map's light along it `x
max(n.l1, 0)`, and adds `g1` over `PdfCosine(n, l1)`. Every panel stores the sum over `samples`, at most 1.

The direction is [Lesson 136](lesson:136#step-12)'s (Step 12 there): from the next two numbers `r` and a whole turn
times the next, the point `(cos(phi) sqrt(r), sin(phi) sqrt(r), sqrt(1 - r))` about +z, stood on the normal by
`AboutNormal`, App A's. Its pdf is `cos(theta) / pi`, so for a matte ball each sample comes to the albedo times the
light along it. The sun is 10 degrees across: at most about one cosine direction in 127 finds it from the sunlit side
([Lesson 137](lesson:137#step-5), Step 5), so the sunlit side is speckled.

@byhand
Q: What does one cosine sample bring, `g1` over its pdf, for the light `L` along it?
A: `(0.8 / pi x L x cos) / (cos / pi) = 0.8 x L`: the albedo times the light.
Q: The stream started again for every pair?
A: Every pair draws the same numbers, so 32 pairs are one pair. The sunlit side's spread is 0.3275, and "The sum: little grain, and every pixel its own", whose range is 0.06 to 0.12, fails (run b12).
Q: `NextFloat` given the state by value, not `inout`?
A: The state never advances, and every number is the same: a spread of 0.3652 (run b13).
Q: Every pixel the same stream?
A: Every pixel the same error, and no grain: a spread of 0.0333, below the range's 0.06 (run b14).
Q: The stream of the pixel's place in the whole picture, not in its panel?
A: Every check passes, every value within 0.0022 of the app's (run b15): the shares are still right on average, only no longer made of the same samples. The README asks for the panel's place, which Step 19 needs.

**Also required.** Every number drawn from the pixel's one stream, in order ([Lesson 139](lesson:139#step-5), Step 5):
no two pixels of a panel share a stream.

**Write** in `weights.comp`: `PcgHash`, `NextUint`, `NextFloat`, `PixelRng` and `AboutNormal`, as App A's;
`CosineDirection(n, rng)`; `PdfCosine(n, l)`; `Over`; and in `main`, after the normal, the pairs' loop in place of
Step 16's flat ball.

@nudge
Which `x` and which width give the three panels the same streams?

@nudge
Each `NextFloat` advances the state. What must the parameter's qualifier be, so that the caller sees the new state?

@mine

@seen The ball is lit now, in all three panels the same: the sunlit side speckled with the sun's light, the side in shadow smooth. 2 of 6: the side in shadow, 0.2394, and, by accident, "The map's directions bring the sun", since the right panel is the cosine estimate too, 0.3666 there, the same as the sunlit side of the left panel: the three panels are identical at this step (`renders/stepregions.out`).

## Step 18 · Directions from the map's light {think sim=18}

`weights.comp` again: each pair now also draws a direction from the map's light. For now each strategy alone, each
sample over its own pdf: the middle panel the cosine estimate, the right panel the map's, the left their average.

**The maths, whole.** As [Lesson 137](lesson:137#step-17)'s App B drew them (Step 17 there):

- a row, the first whose marginal entry is above the next number;
- in that row a column, the first whose entry is above the next;
- then a point inside the texel from two more, `theta = pi (row + u) / 128` and `phi = 2 pi (column + u') / 256`.

The chance of a texel is its weight over the map's total.

The search for the first entry above `u` goes by halves: start at 0 and try steps of 64, 32, ... 1; at each, if the
entry at the start plus the step, less one, is not above `u`, every entry up to it is not either, and the start
[[moves]] on by the step. After the seven steps the start is the first entry above `u`: 64 + 32 + ... + 1 is 127, the
last row, whose entry is 1 and above every `u`. Columns take eight steps, from 128. Lesson 137 wrote the search with a
low and a high end meeting. {os|On the course's GPU, in this shader, that form ended the run at stage 4 with exit code
-1073741819, 0xC0000005, an access violation. It crashed with `uint` ends, with `int` ends and with the loop kept from
unrolling (`renders/searchcrash.out`); why was not found. Read on paper, both find the same entry; only the form by
halves ran here.|Here, in this shader, that form passes every check too, 6 of 6: with `uint` ends, with `int` ends
and with the loop kept from unrolling (`renders/searchcrash.out`). In the Windows recording, with an older lavapipe, all
three crashed the app at stage 4; why was not found. The form by halves ran on both.}

The pdf of a direction is over directions, per steradian (the unit of solid angle; the whole sphere is `4 pi`). The
texel's chance spread over its area of the map, `1 / (256 x 128)` of it, is the chance times 256 x 128 per unit of the
map. A piece `d(phi) d(theta)` of the map is `sin(theta) d(phi) d(theta)` of directions, and the map is `2 pi` by
`pi`. So the pdf is the chance times 256 x 128 over
`2 pi^2 sin(theta)` ([Lesson 137](lesson:137#step-5), Step 5), with `sin(theta)` of the direction itself, and 0 where
that sine is 0.

The search on eight entries, and the pdf towards the sun's centre (`FirstAbove(cdf, u)` is the search on the CPU, the
first entry above `u`):

```
std::array<float, 8> cdf{0.1f, 0.2f, 0.2f, 0.7f, 0.75f, 0.8f, 0.9f, 1.f};  // eight texels' running sums, over their total
uint32_t first = FirstAbove(cdf, 0.5f);   // 3: entries 0 to 2 are 0.2 or less, entry 3 is 0.7
uint32_t never = FirstAbove(cdf, 0.2f);   // 3: texel 2, of chance 0, is never drawn
float chance = 76.91f / 8786.2f;          // the sun's centre texel, (114, 55): its weight over the map's total
float pdf = chance * 256.f * 128.f / (2.f * kPi * kPi * std::sin(glm::radians(78.1f)));  // 14.85 per steradian
```

@question 5 0
**The search.** `FirstAbove(cdf, 0.75f)` for the same eight entries?
@hint
"Above" means greater than, not equal.
@worked
Entry 4 is 0.75, not above 0.75; entry 5 is 0.8: 5.
@end

@question 0.0507 0.0001
**An even texel.** A texel of chance 1 / 32768 at the horizon, where `sin(theta)` is 1: its pdf?
@hint
The chance times 32768 is 1.
@worked
`1 / (2 pi^2) = 0.0507` per steradian.
@end

@question 0.367 0.001
**How often the sun.** The sun's 42 texels hold 0.3673 of the map's weight (`renders/mapsums.out`). With what chance
does a map direction land in the sun?
@hint
A texel's chance is its weight over the total.
@worked
0.367: about every third map direction, against at most one cosine direction in 127.
@end

@question 7 0
**The steps.** How many steps does the search by halves take over the 128 rows?
@hint
64, 32, ... down to 1.
@worked
64, 32, 16, 8, 4, 2, 1: seven.
@end

**Write** in `weights.comp`:

- `FindRow(u)`, `FindColumn(row, u)`, `MapDirection(rng)` and `PdfMap(l)`;
- in `main`, in place of Step 17's loop, two sums, `cosineAlone` and `mapAlone`, each sample over its own pdf, each
  over `samples`;
- the left panel stores half the two added, the middle `cosineAlone`, the right `mapAlone`, at most 1.

Its edge cases:

- a number is always below 1, so the last row's entry, 1, is always above it;
- a row's last entry may be one float step below 1 (row 53 ends 0.99999994, `renders/mapsums.out`), and the search by
  halves never looks past the last column, so that does no harm;
- `PdfMap` takes `sin(theta)` of the direction itself, not of its texel's centre, and is 0 where it is 0.

@byhand
Q: The pdf without its 256 x 128?
A: The map's pdf 32,768 times too small: the sunlit side white, 0 of 6 (run b09).
Q: The pdf without `sin(theta)`?
A: Every check passes, the sunlit side 0.6009 against 0.5840 (run b08): this sky's light is near the horizon, where the sine is near 1, and under MIS much of the error is weighed away. Lesson 137's App B, with directions from the map alone, failed its check without it ([Lesson 137](lesson:137#step-7), Step 7, run b02). Checked only by reading.
Q: What do the panels read at this step, on the sunlit side?
A: The right panel, the map's estimate, 0.5844, near the finished app's 0.5840; the middle, the cosine estimate, 0.3694, since its specks clip at 1 pixel by pixel (Step 3). Each alone is right on average before its pixels are stored; neither is a share yet (`renders/stepregions.out`).

@nudge
For 128 rows, which entry is the furthest the search by halves ever reads?

@nudge
`sin(theta)` in the pdf: of the texel's centre, or of the direction drawn?

@mine

@seen The right panel is the map's estimate now: its sunlit side bright and only lightly grained; the middle is still the cosine estimate, speckled; the left their average, speckled too. 1 of 6: the side in shadow, 0.2384 (`renders/stepregions.out`).

## Step 19 · The balance heuristic, and the two shares {think sim=19}

`weights.comp` again: the pair is weighed by the balance heuristic, and the two shares shown apart. This is Step 2 on a
sky.

**The maths, whole.** The cosine direction's sample is divided by `p_cos(l1) + p_map(l1)` and goes into the cosine
share; the map direction's by `p_cos(l2) + p_map(l2)` and goes into the map share; each share over `samples`. The two
weights of any one direction add up to 1, so the sum of the shares is right. The left panel stores the sum, the middle
the cosine share, the right the map share. They are made of the same samples, the same pixel's stream in each panel
(Step 17). Before each panel clips its channels at 1 and rounds them to 8 bits, the middle and the right add up to the
left.

Who carries what: towards the sun the map's pdf is far larger than the cosine's. So a cosine direction that finds the
sun counts for almost nothing, and the sun's light comes from the map's directions. Towards the dim sky the map's pdf
is small and the cosine's carries the light. At pixel (64, 120) on the sunlit side:

```
glm::vec3 n{-0.498f, 0.059f, 0.865f};                  // pixel (64, 120)'s normal
glm::vec3 sun = glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f});
float pCos = std::max(glm::dot(n, sun), 0.f) / kPi;    // 0.236: the cosine strategy's pdf towards the sun
float pMap = 14.85f;                                   // the map's, Step 18
float mapShare = pMap / (pMap + pCos);                 // 0.984: a map direction to the sun counts nearly in full
float cosShare = pCos / (pMap + pCos);                 // 0.016: a cosine direction that finds the sun, hardly at all
```

Over the sunlit region the checks read, the map's pdf towards the sun is 53 to 77 times the cosine's, and at least 47
times anywhere (`renders/mapsums.out`). So the middle panel is the sky's light, smooth, and the right panel the sun's,
on the sunlit side.

@figure shares

@question 0.5843 0.0001
**The sum.** On the sunlit side the middle panel reads 0.1852 and the right 0.3991. What should the left read?
@hint
The left is the two shares added.
@worked
0.5843. It reads 0.5840: each panel clips its own pixels at 1 and rounds them to 8 bits before the check reads them.
Where the sum passes 1 in a channel, only the left panel loses the excess.
@end

@question 1 0
**Two weights.** `mapShare + cosShare`?
@hint
The same two pdfs over the same sum.
@worked
1, at every direction: why the sum stays right.
@end

@question 63 1
**How much larger.** `pMap / pCos` at pixel (64, 120)?
@hint
14.85 over 0.236.
@worked
63: the median of the sunlit region's 1536 lit pixels, which run from 53 to 77 (`renders/mapsums.out`).
@end

**Write** in `weights.comp`, in place of Step 18's two sums: `cosineShare` and `mapShare`, each sample over the sum of
both pdfs at its own direction, each over `samples`. The left panel stores the two added, the middle `cosineShare`,
the right `mapShare`, at most 1. Its edge cases: both pdfs of a sample at its own direction; the left panel adds the
shares, it does not average them; a sum of pdfs of 0 adds nothing.

@byhand
Q: Both samples added, each over its own pdf?
A: The sunlit side 0.8398, 1 of 6 (run b01).
Q: The cosine sample over its own pdf alone?
A: The sun's specks come back in the middle panel: the cosine share 0.3694, the sunlit side's spread 0.1561 (run b02).
Q: The map's sample over its own pdf alone?
A: The map's share on the side in shadow 0.2374 (run b03).
Q: The other pdf taken at the other sample's direction?
A: The side in shadow 0.1771 (run b04).
Q: Each sample weighed by the other strategy's share?
A: The weights still add up to 1, so before each pixel is stored the estimate is right on average. But now the cosine directions carry the sun, a few of them, hugely. The middle panel is all specks, the cosine share 0.2200 and the map's 0.1855 (run b05, pictured in Step 7). A speck clips at 1 pixel by pixel (Step 3), so the sunlit side reads 0.3737, not 0.5840: clipping is the reason the sums give, and no run measured it unclipped.
Q: The pair halved?
A: The sunlit side 0.2921, 0 of 6 (run b06).
Q: The power heuristic?
A: The map's share on the side in shadow falls from 0.0576 to 0.0284, and "The map's directions bring little to the side in shadow" fails (run b07). It is right on average, but its shares are not the balance heuristic's.

@nudge
Which two pdfs divide `g2`, and at which direction is each taken?

@nudge
The left panel shows the estimate. Do the two shares add, or average?

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The middle panel is the sky's light, smooth, 0.1852 on the sunlit side; the right is the sun's, 0.3991 there and 0.0576 on the side in shadow; the left, their sum, 0.5840 with a spread of 0.0811.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 141
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe,
with the course's [[reference]] framework in place of yours. Every picture check is a range that held for 21 seeds and
for a store rounded down or up (Step 6); another GPU's arithmetic should stay inside them, but no run here used
another GPU.

Then play: App A with `--samples 512`, and compare the three panels; App B with `--samples 1024`, and watch the two
shares.

@box At work
A path tracer can combine BRDF sampling and light sampling at every bounce with MIS. The scheme is Eric Veach and
Leonidas Guibas's, from 1995, with both the balance heuristic and the power heuristic, which squares the pdfs and
favours the larger one more. App A is drawn after the test scene they showed it with. A renderer that did only one of
the two would be noisy wherever lights are large and [[surfaces]] glossy, or lights small and [[surfaces]] rough. A
renderer that samples an environment map, as App B does, weighs the map's directions against the BRDF's the same way.
@end

# Where this shows up next

- [Lesson 142](lesson:142) is Russian roulette: paths ended at random, and their survivors weighed up.
- [Lesson 143](lesson:143) is refraction, total internal reflection and caustics.
