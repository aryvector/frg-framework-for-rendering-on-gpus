lesson: 137
title: Importance sampling in practice
emoji: 🎯
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then nine steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 136, about ten minutes. A colleague's 4-sample pixels come out a third too bright and the
64-sample ones nearly right. Before you open a hint, say what 4 / 3 of 1/3 is.

@fixit 136a

# Before you start

@outcome
An estimate's average does not care where its directions come from, so long as each sample is divided by the **pdf** it
was really drawn with; its noise does. **Importance sampling** draws directions where the integrand (the thing under
the integral, here `f x L_i x cos(theta)`) is large, so each sample brings back nearly the same. Part 1 works it out
for a glossy floor and measures it in plain Vulkan. Then two apps of yours, checked by `RunApps`: a gold ball drawn
three ways (Step 5), and a ball lit by a sunset sky whose own light chooses the directions.

**Time:** about four hours. Ten minutes of warm-up, fifty of reading with measurements, then nine steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A glossy floor {background}

Lesson 135's floor was matte: it sent the same light every way. This one is glossy: its BRDF is a normalised **Phong
lobe**, `f = rho (n + 2) / (2 pi) x cos(alpha)^n`, alpha the angle between the light's direction and the mirror
direction, with reflectance `rho` 0.25 and exponent `n` 64. A **lobe** is the bulge of directions a BRDF sends most of
its light into. Looking straight down, the mirror direction is the normal, so alpha is theta. The `(n + 2) / (2 pi)`
makes the lobe reflect at most `rho` of the light, however narrow. It reflects exactly `rho` of light arriving along
the normal, since `cos(theta)^(n + 1)` over the hemisphere adds up to `2 pi / (n + 2)`. Of light arriving at a slant,
whose lobe leans over and partly lies below the floor, it reflects less.

Under Lesson 135's sky, whose light from a direction is `cos(theta)`, `f x L_i x cos(theta)` is a constant times
`cos(theta)^66`. The exact answer, its integral, is `rho (n + 2) / (n + 3)`: 0.25 x 66 / 67, 0.2463 at every pixel.

@figure lobe

Half the integrand's peak is gone 8.3 degrees off the normal, and 90% of the light comes from within 15 degrees.
Cosine-weighted directions do not know that: of 16 evenly spaced ones, 1 lands within 15 degrees.

## Step 2 · Drawing directions from the lobe {background}

Any pdf above 0 wherever the integrand is gives the right average if each sample is divided by the pdf
its direction really came from. In Lesson 135's Step 2, a direction chosen twice as often counts half as much; its
Step 3 measured two such pdfs. A pdf that is 0 where the integrand is not 0 never looks there, and its average comes
out short by what it missed. What the pdf changes is the spread. Choose directions where the integrand is large,
and each sample's `f x L_i x cos(theta) / pdf` is nearly the same:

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

A shader in plain Vulkan (`renders/shaders/shader.comp`) draws the glossy floor seen straight down: one bounce, 256 by
128, 256 samples a pixel. The left half's directions are cosine-weighted, the right half's drawn from the lobe. Each
half's mean and spread are taken as `RunApps`' checks take them: (r + g + b) / 3 of each pixel, and the standard
deviation of the half's pixels (`renders/measure137.cpp`). Everything it printed is in
`renders/make.out`. It ran with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318).
The program's own messenger takes the layer's validation errors and lets each call go on; `layer: nothing` means none
came:

@terminal renders/make.out 1-9

@terminal renders/make.out 35-39

@image 137-given.png,137-sixteen.png Left: 256 samples a pixel. Right: 16 samples a pixel. In each, cosine-weighted directions on the left, the lobe's on the right.

Both halves came out right: 0.2461 and 0.2470, the second 63 of 255, the nearest step to 0.2463 x 255 = 62.8. A
half's spread is the standard deviation of its pixels, Lesson 136's spread ([Lesson 136](lesson:136#step-1), Step 1).
An average of 256 samples spreads by one sample's spread over the square root of 256, 16
([Lesson 136](lesson:136#step-2), Step 2). The cosine half spreads by 0.0618, the 0.985 / 16 = 0.0616 predicted. The
lobe half spreads by 0.0003, because its pixels are 63 nearly everywhere: the 0.00046 predicted is about a tenth of
one step of 8-bit colour, 0.12 of 1/255. At 16 samples a pixel the lobe half, spread 0.0021, is still quieter than
the cosine half at 256. The spread of a patch of a picture's pixels is its **grain**: a noisy estimate looks grainy.

A check of a noisy picture cannot ask for one value: another shader, another seed, even another generator draws other
random numbers, and every value [[moves]] a little. So a check is a range that must hold for any correct shader.
The same program measured how far, with the shader changed only in where its numbers come from: 100 other seed
constants and 100 streams of PCG, the generator Lesson 139 builds. Separately, it rounded each pixel's colour down and
up to 8 bits, since the specification (Vulkan-Docs 1.4.357) lets a GPU return either of the two nearest values. The
specification, though, says implementations should round to nearest (every run's values are in
`renders/streams.out`). Against ranges a check might use, 0.238 to 0.256 and 0.05 to 0.075 for the cosine half's mean
and spread, 0.240 to 0.249 and at most 0.004 for the lobe half's:

@terminal renders/streams.out 207-211

@terminal renders/streams.out 223-228

Every run of a correct shader stayed well inside those ranges, rounded down and up included.

@details Deeper: how far inside
Over the 200 streams the cosine half's mean and spread stayed 16.5 and 33.2 standard deviations inside those ranges.
On a GPU that rounds down the mean is 0.2441, about 12 of those standard deviations inside (worked out from
`streams.out`'s sd: (0.2441 - 0.238) / 0.0005 = 12.2). The lobe half's mean came out 0.2470 in every run, and its
spread 0.0003 or 0.0004: nearly every pixel 63 whatever the numbers. Rounded down, the lobe half is 62 nearly
everywhere, 0.2433, still inside 0.240 to 0.249.
@end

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
averages about 4, 17 times the answer: white. Without `(n + 1) / (2 pi)`, the pdf is about 10 times too small: white.
Normalised with n, every sample is 65 / 64 too large, 1.6%, and a range catches it only because this half is so quiet
that its range can be tight: 0.240 to 0.249. Without the cosine term, a sample is `rho (n + 2) / (n + 1) x cos(theta)`,
whose average is 0.25, 64 of 255: 0.2510. In the cosine half the same change gives `8.25 x cos(theta)^64`, whose
average is 0.25 too: 0.2498 measured, inside that half's looser range. And cosine-weighted directions in both halves
are right on average; only the spread shows they are not the lobe's.

Two of those mistakes are only one step of 8-bit colour, and the specification lets a GPU round a colour to either of
its two nearest steps. The same program, each pixel rounded down, then up:

@terminal renders/make.out 40-54

@terminal renders/make.out 77-91

A correct shader stays inside 0.240 to 0.249 on all three roundings. Two of the mistakes fall inside it on a GPU that
rounds down. So a check of a mistake one step of colour wide is a check that some GPU passes: the apps' checks look
for mistakes many steps wide.

@details Deeper: the three roundings
A correct shader's lobe half is 62, 0.2433, rounded down, 63, 0.2470, to the nearest, and 0.2472 rounded up. The lobe
pdf normalised with n and the cosine term left out fall outside on a GPU that rounds to the nearest or up. They fall
inside only on one that rounds down: there they are 63, 0.2472 and 0.2471, the very step a right shader gives
elsewhere. So no range can tell them apart on every GPU. This GPU looks like one that rounds to the nearest. Pixel
(192, 64), whose exact value is 62.8, came out 63, where the run rounded down in the shader gave 62 (`make.out`, lines
8 and 43). The
other two roundings were made in the shader, not measured on such a GPU.
@end

## Step 5 · Two apps: a gold ball three ways, and a sunset sky {background}

Steps 1 to 4 measured one lobe on a floor, with a program in plain Vulkan. Now two apps of yours, on your framework,
take the idea to a ball: App A to a glossy metal under a sky, App B to light from a map.

**App A, a gold ball three ways.** One gold ball, three times side by side, 768 by 256, under a sky with a sun. Every
pixel on the ball averages 64 samples of `f x L x cos(theta) / pdf`, as [Lesson 136](lesson:136#step-1) (Step 1 there)
taught. Here `f` is the microfacet BRDF of [Lesson 39](lesson:39#step-9) (Step 9 there), for a metal with no diffuse
part: D from GGX, G from Smith, F from Schlick, divided by 4 cos cos. Only where the directions come from differs:

- **uniform** over the hemisphere on the left, pdf `1 / (2 pi)`;
- **cosine-weighted** in the middle, pdf `cos(theta) / pi`;
- drawn from the ball's own **GGX lobe** on the right. A facet normal is drawn where GGX's D puts the facets; the
  light's direction is the eye's [[reflected]] about it (Step 12 works it out).

All three panels have the same answer and cost the same; their grain falls from left to right.

**App B, a ball under a sunset sky.** Light from every direction, as in [Lesson 40](lesson:40#step-1) (Step 1 there),
here held in an **environment map**. It is 256 by 128 texels, row 0 the zenith and row 127 the nadir, each texel the
light from its direction. Lesson 40 looked a cube map up by a direction ([Step 2](lesson:40#step-2)); this map is a
latitude-longitude rectangle. The sky is a gradient at sunset and a small sun 12 degrees above the horizon, 42 texels
that hold 0.367 of the map's light. A white ball under it, diffuse, sends back `albedo / pi` times the light arriving,
gathered over its hemisphere with the cosine: Lesson 40's irradiance ([Step 3](lesson:40#step-3)).

- On the left the ball is estimated with cosine-weighted directions. They seldom find the sun's few texels, so a
  pixel's 64 samples catch it mostly once or not at all: speckles (Step 16 works out how seldom).
- On the right with directions drawn **in proportion to the map's light**: 37 of every 100 go to the sun
  (`renders/share.out`). Steps 14, 15 and 17 build the table they are drawn from, with Lesson 58's prefix sums.

On the shaded side the sun is behind the [[surface]]. About two thirds of a pixel's samples from the map fall behind
it and add nothing (0.2345 / 0.7376, about 0.32 of them, count: arithmetic on run b07, Step 7). So that side is
grainier than cosine-weighted, though no check reads it: in the finished App B's picture its spread is 0.0531 where the
left ball's is 0.0145, nearly the sunlit side's 0.0611 (`renders/shaded.out`). Lesson 141 mixes the two ways so
each does what it is good at.

@image 137-reference-a.png,137-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, and App B, 512 by 512.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app was built once against the [[reference]] framework and run as `RunApps` runs it, with the seeds 1 to
20 and its default, 137. Each region check was read as `RunApps` reads it (every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-25

Over the 21 runs of each app every region stayed inside its range.

@details Deeper: each region over the 21 runs
Over the 21 runs of App A every region stayed inside its range. In the right panel the grain went from 0.0083 to
0.0165 (at most 0.025), the highlight from 0.8685 to 0.8766 (0.85 to 0.90) and the rim from 0.1943 to 0.2033 (0.185
to 0.215). The middle panel's mean went from 0.1549 to 0.1639 (0.145 to 0.18). The left panel's mean went from 0.1562
to 0.1694 (0.145 to 0.185) and its grain from 0.0656 to 0.0755 (at least 0.05). The middle and left panels' means
below the centre agree, as two unbiased estimates of one integral must (the right panel's region there checks its
grain, not its mean). The left panel's mean wanders further, since its samples stray most. App B's map, strips and top
rows use no random numbers, so the seed cannot change them; the seed runs read the region checks only, and the top
rows came out 0.2675 in every run. Its balls stayed inside. The cosine-weighted shaded side went from 0.2342 to 0.2373
(0.22 to 0.25). The grain of the map's sunlit side went from 0.0565 to 0.0648 (at most 0.10) and its mean from 0.5780
to 0.5932 (0.55 to 0.62). The map's shaded side went from 0.2275 to 0.2415 (0.21 to 0.26).
@end

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework
and the validation layer 1.4.357 on lavapipe. Each mistake is a patch in `renders/variants/`; what each run
printed is in `renders/appvariants.out`, with every region check's value, passing or not. Each run's messenger is the
framework's own, which logs what the layer reports and lets the call go on. Neither app's spec names a shader, so stage
3 has nothing to look for, and a mistake shows in one of two ways:

- **Stage 4** stops: the layer reported something, the app ran on to its end, and the run fails on the count of
  errors.
- **Stage 5** fails some of the checks of the picture (6 for App A, 10 for App B), and names them.

One run, a01, the right panel cosine-weighted as the middle one:

@terminal renders/appvariants.out 17-32

The same run as `RunApps` captured it, and App B's like it, the right ball cosine-weighted as the left one (run b01):

@image 137-a01-lobe-panel-cosine.png,137-b01-map-panel-cosine.png Left: App A with the right panel cosine-weighted too (run a01). Right: App B with the right ball cosine-weighted too (run b01).

Six mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (137), or an older one the apps use (136 and 39 in App
A, 58 and 40 in App B). A run named a.. changes App A, b.. App B.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 137 | the right panel cosine-weighted, as the middle one | stage 5, 4 of 6 | the right panel's grain 0.0527, its highlight 0.7605 |
| a02 | 137 | the lobe's pdf without its `4 (v . h)`: the pdf of h | stage 5, 4 of 6 | the highlight 0.3978, the rim 0.1266 |
| a03 | 137 | the lobe's directions divided by the cosine pdf | stage 5, 4 of 6 | the highlight and the rim white |
| a04 | 137 | the lobe drawn with a where a squared belongs | stage 5, 3 of 6 | the highlight 0.5168, the grain 0.0333, the rim 0.2424 |
| a05 | 137 | the facet normal h taken as the light's direction | stage 5, 3 of 6 | the rim 0.0215, the highlight 0.7890, the grain 0.2005 |
| a06 | 136 | the uniform pdf written 1 / pi | stage 5, 4 of 6 | the left panel 0.0827, half its 0.1655 |
| a07 | 136 | the cosine-weighted pdf written 1 / pi | stage 5, 5 of 6 | the middle panel 0.1298 |
| a08 | 136 | the pixel left out of the seed | stage 5, 3 of 6 | the left panel's grain 0.0076 |
| a09 | 136 | the sample without its cos(theta) | stage 5, 1 of 6 | the rim 0.5520 |
| a10 | 136 | divided by the samples that counted, not all 64 | stage 5, 5 of 6 | the rim 0.2223 |
| a11 | 39 | no G | stage 5, 5 of 6 | the rim 0.4046 |
| a12 | 39 | F held at F0 | passes, 6 of 6 | the rim 0.1899 |
| a13 | 39 | GGX with a = roughness, in D and in the draw | stage 5, 2 of 6 | the highlight 0.5168, the left panel's grain 0.0218 |
| a14 | 39 | the BRDF not divided by 4 cos cos | stage 5, 1 of 6 | the middle panel 0.4389 |
| a15 | 137 | no guard on the pdf | passes, 6 of 6 | every value the same |
| b01 | 137 | the right ball cosine-weighted, as the left one | stage 5, 8 of 10 | the sunlit side's grain 0.3259, its mean 0.4553 |
| b02 | 137 | the pdf over directions without its sin(theta) | stage 5, 8 of 10 | the sunlit side 0.6546 |
| b03 | 137 | the pdf without the 256 x 128 of the texel's area | stage 5, 8 of 10 | the right ball white |
| b04 | 137 | the texel's weight not over the map's total | stage 5, 8 of 10 | the right ball black |
| b05 | 137 | the weights without sin(theta) | passes, 10 of 10 | the sunlit side 0.5905, its grain 0.0751 |
| b06 | 137 | every direction at its texel's centre | passes, 10 of 10 | the sunlit side 0.5963 |
| b07 | 137 | divided by the samples that counted, not all 64 | stage 5, 8 of 10 | the shaded side 0.7376 |
| b08 | 58 | no `barrier()` after a round's reads, in the rows | stage 5, 6 of 10 | both checks of the sun row's strip, and the right ball white: a race |
| b09 | 58 | no `barrier()` after a round's writes, in the rows | stage 5, 9 of 10 | the sunlit side 0.2172: a race |
| b10 | 58 | no `barrier()` before the first round | passes, 10 of 10 | every value the same |
| b11 | 58 | an exclusive sum | passes, 10 of 10 | the sunlit side 0.5943 |
| b12 | 58 | the rows' sums not divided by the row's total | stage 5, 6 of 10 | both checks of the sun row's strip; the right ball's two means, 0.0001 and 0.7167 |
| b13 | 58 | the rows' rounds stop at distance 64 | stage 5, 9 of 10 | the sunlit side 0.2172 |
| b14 | 58 | no barrier between the rows and the marginal | stage 4 | `WRITE_AFTER_WRITE hazard` on `[marginal]` |
| b15 | 58 | no barrier between the marginal and the picture | stage 4 | `READ_AFTER_WRITE hazard` on `[marginal]` |
| b16 | 40 | the diffuse BRDF `albedo`, not `albedo / pi` | stage 5, 7 of 10 | the shaded side 0.7367 |
| b17 | 40 | the map looked up with theta from the nadir | stage 5, 8 of 10 | the sunlit side 0.2639 |
| b18 | 40 | the map made with row 0 at the nadir | stage 5, 8 of 10 | the top rows 0.1699, the sun's pixel not white |
| b19 | 40 | the map looked up with `atan(d.x, d.z)` | stage 5, 9 of 10 | the sunlit side 0.2395 |
| b20 | 58 | no `barrier()` after a round's reads, in the marginal | stage 5, 7 of 10 | "The rows' prefix sum climbs from 0 to 1", and the right ball white: a race |
| b21 | 58 | the marginal's sums not divided by the total | stage 5, 6 of 10 | both checks of the rows' strip; the right ball dark, 0.0346 |
| b22 | 58 | the marginal's rounds stop at distance 32 | stage 5, 8 of 10 | the sunlit side 0.0724 |

Every check of both apps fails for at least one mistake aimed at it. Six runs show this GPU's answer to what Vulkan
leaves undefined: a `barrier()` left out inside a shader (b08, b09, b10, b20), and two dispatches with no barrier
between them (b14, b15). In b14 and b15 the layer reports the hazard, and the regions came out as the [[reference]]'s.
Another GPU may answer otherwise.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/137a/Source/` (new) | `main.cpp`, `Glossy.hpp`, `Glossy.cpp`, `Shaders/glossy.comp` | 9 to 12 |
| `Apps/137b/Source/` (new) | `main.cpp`, `SkyLight.hpp`, `SkyLight.cpp`, `Shaders/rows.comp`, `Shaders/marginal.comp`, `Shaders/picture.comp` | 13 to 17 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). App A's README gives its shader's first lines and every constant. The set, the push
constants, the camera, the ball and the sky are the contract between the shader and its app, and the numbers the checks
read the picture by. App B's README gives the bindings and the push block its three shaders share, and the sky.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Neither app traces a ray: each ball is a sphere worked
out in the shader, so the device needs only compute. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 136](lesson:136) (an estimate as an average of samples, each divided by its pdf; uniform and
  cosine-weighted directions; every pixel its own random numbers). It also uses [Lesson 39](lesson:39) (the
  microfacet BRDF: D, G, F and the division by 4 cos cos).
- App B uses [Lesson 40](lesson:40) (light from everywhere, looked up by a direction, and a diffuse [[surface]]'s light
  gathered over its hemisphere, times `albedo / pi`). It also uses [Lesson 58](lesson:58): a prefix sum in shared
  memory, in rounds, with a `barrier()` after the reads and one after the writes of every round. And two levels, here
  two dispatches with a barrier between.

`RunApps.bat 137` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 137a` runs only App A. Run `RunApps.bat 137a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device {quick sim=9}

App A's first form runs: the class with two options of its own, a device that can dispatch, and a frame that clears
the whole target to a dark grey until Step 10 draws.

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // 26 of 255 in each channel, once captured
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** The constructor declares the options `samples` (directions a pixel, 64) and `seed` (mixed into every
pixel's random numbers, 137). `Setup` runs one step, `"device"`. Each frame clears `whole` of the target to `grey`,
leaves it in `FinalLayout()`, and submits once.

The framework owns the command line, the log, the device, the target and the frame loop. `main.cpp` hands the class to
`FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
([Lesson 37](lesson:37#step-21), Step 21). `AddOption` names an option and the variable it is read into; the parsing
happens after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). `RunSteps` runs each
named step and logs the one that fails ([Lesson 37](lesson:37#step-11), Step 11).

The device: a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()`, a queue family
that can dispatch, given to `CreateDevice`. The ball is a sphere worked out in the shader, so no extension and no
feature. Drawing, on by default, stays asked for: Step 10's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A device that cannot be made comes back from `Setup` as an error, which
the framework logs before it ends the run with code 1.

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::Glossy`, final, in `Source/Glossy.hpp` and `Source/Glossy.cpp`, `main.cpp` only
running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). The checks run with the options'
defaults; the seed's default is not checked: all 21 seeds tried passed all six checks (Step 6). One `Submit` a frame:
a second is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits
once" (`Framework/App.hpp`). No run here left a transition out or submitted twice, so they are checked only by reading.

**Write** `main.cpp`, `Glossy.hpp` and `Glossy.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen Every stage runs: the spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. 1 of 6: an even grey has no grain at all, so "The lobe's directions leave little grain" passes by accident.

## Step 10 · The picture, the pipeline, and a mirror of gold {think sim=10}

`Setup` gains two steps, `"picture"` and `"pipeline"`, and the frame dispatches `Shaders/glossy.comp`, new, in a first
form. One invocation a pixel finds its panel, its camera ray and where the ray meets the ball, and for now draws the
ball as a perfect mirror of gold. Pixel (612, 92), in the right panel, where the checks read the highlight:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});  // 96 x 32 x 1
int panel = 612 / 256;                                                    // 2: a panel is a third of 768
glm::vec2 screen = (glm::vec2{612.f - panel * 256.f, 92.f} + 0.5f) / 256.f * 2.f - 1.f;  // (-0.215, -0.277)
glm::vec3 ray = glm::normalize(glm::vec3{screen.x * 0.32f, -screen.y * 0.32f, -1.f});    // (-0.068, 0.088, -0.994)
glm::vec3 eye{0.f, 0.f, 4.f};                                             // kEye
float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;               // -3.975 and 15: b * b - c is 0.801, a hit
glm::vec3 n = glm::normalize(eye + (-b - std::sqrt(b * b - c)) * ray);    // (-0.210, 0.272, 0.939): up and to the left
glm::vec3 mirror = glm::reflect(ray, n);                                  // (-0.445, 0.574, 0.687)
float toSun = glm::dot(mirror, glm::normalize(glm::vec3{-0.45f, 0.55f, 0.70f}));  // 0.9996: above kSunCos, 0.985
```

The screen's y is negated in the ray, so the row counts down the picture and the ray's y up. A ray `kEye + t d` meets
the sphere of radius 1 about the origin where `t^2 + 2 t b + c = 0`: no hit when `b * b - c` is below 0, else the
nearer root, `-b - sqrt(b * b - c)`. At that point the normal is the point itself (the radius is 1), and v, towards the
eye, is the ray turned round. This pixel's mirror direction is inside the sun.

**The contract.** `"picture"` returns `InvalidArgument` if the target's width is not three times its height or
`samples_` is 0, then makes the **picture**: the target's size, `R8G8B8A8_UNORM`, storage and transfer-source usage,
named `"picture"`. `"pipeline"` makes:

- a set layout of one storage image at binding 0 for the compute stage;
- one set with the picture's view written in `GENERAL`;
- `groups` as above, checked by `ValidateDispatch` (`NotSupported` with its first problem);
- a log line `X x Y groups of 8 x 8; N directions a pixel`;
- the compute pipeline of `Shaders/glossy.comp` with an 8-byte push-constant range, the struct `Push` of `samples`
  and `seed`.

Each frame: the picture from `UNDEFINED` to `GENERAL`, the pipeline, the set, the push constants, the dispatch, the
picture to `TRANSFER_SRC_OPTIMAL`. The target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the whole picture
blitted onto it with `VK_FILTER_NEAREST`, the target to `FinalLayout()`; one submit. `glossy.comp`: one invocation a
pixel; an invocation outside the image returns. A ray that misses shows the sky in its direction.
One that hits shows, for now, the sky at `reflect(ray, n)` times `kF0`; each channel at most 1, alpha 1.

A compute shader writes through a storage image. With `--window` the target is a swapchain image, made for drawing
and copying only ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes a picture of the app's own, and the
frame blits it onto the target, pixel for pixel. The tools, all built before:

- `ImageBuilder()` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) describes the picture; `Build` returns a
  `Core::Result<Image>`.
- `DescriptorSetLayoutBuilder()` ([Lesson 30](lesson:30#step-11), Steps 11 and 14) returns the layout.
  `DescriptorAllocatorBuilder()` (Step 17 there) returns an allocator, whose `Allocate` (Step 18 there) returns the
  set. `DescriptorWriter()` ([Lesson 31](lesson:31#step-11), Steps 11 and 13) writes it with `WriteImage` and
  `Update`.
- `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up. `ValidateDispatch` (Step 11
  there) checks them against the `ComputeLimits` that `QueryComputeLimits()` of `Device().PhysicalHandle()` returns
  (Step 10 there), and lists the problems, none when the dispatch fits.
- `ComputePipelineBuilder()` (Step 13 there) builds the pipeline, with the shader at `ShaderPath()`
  ([Lesson 37](lesson:37#step-13), Step 13), the path inside the app's `Source` folder.

@byhand
Q: Pixel (700, 10), near the right panel's top corner?
A: Its ray, (0.144, 0.279, -0.950), misses: `b * b - c` is -0.575. The pixel is the sky in that direction, the gradient about halfway from the horizon's colour to the zenith's: (0.657, 0.748, 0.926).
Q: Pixel (640, 178), below the ball's centre? The checks read a region at this place in each panel.
A: The mirror direction is (0.008, -0.798, 0.603), below the horizon: the ground, (0.30, 0.24, 0.18), times `kF0`, (0.300, 0.170, 0.052). The estimates of Steps 11 and 12 give nearly that there too, so the two means pass by accident. A mirror has no grain, so the right panel's grain check passes too: 3 of 6.
Q: `reflect(v, n)` in place of `reflect(ray, n)`?
A: The mirror direction turns round: it points into the ball, (0.445, -0.574, -0.687) at pixel (612, 92), and that pixel shows the ground, not the sun. No run here measured it; this form is gone by Step 11. Checked only by reading.

**Also required.** The width three times the height, and the panels square: the checks read the same region of each
panel at 768 by 256. The push block two `uint`s, `samples` then `seed`, as the README's `push_constant` block: a
`static_assert` holds `Push` to 8 bytes; the order is yours to keep. `glossy.comp`'s first lines and constants as the
README gives them, but for `kPi` and `kRoughness`, which Step 11 adds. With `--window` the blit puts the picture on a
swapchain image: Step 18's window runs show it.

**Write** the steps `"picture"` and `"pipeline"`, private `MakePicture()` and `MakePipeline()`, the members, `Push`,
`kPanels` and `kGroup` in the unnamed namespace, the frame, and `Shaders/glossy.comp`.

@details Need a reminder? static_assert
`static_assert(condition, "message");` is checked by the compiler: when the condition is false, the build stops and
prints the message. It costs nothing when the program runs, so it suits facts about sizes, such as `sizeof` of a struct.
@end

@nudge
The row number grows down the picture, and a ray's y grows up. Where in the ray's direction does that sign go?

@nudge
GLSL's `reflect(i, n)` takes the direction coming in. Is that the ray, or v?

@mine

@seen Three gold mirrors, the same in each panel: the sky's gradient above, the ground below, the sun a small white disc up and to the left. 3 of 6.

## Step 11 · Lesson 39's model, and the estimate two ways {think sim=11}

`Shaders/glossy.comp` again: each pixel on the ball becomes a Monte Carlo estimate, 64 directions about its normal,
uniform in the left panel and cosine-weighted in the other two for now. Step 12 gives the right panel the lobe's.

**The maths, whole.** The estimate is Lesson 136's ([Lesson 136](lesson:136#step-1), Step 1): the average over the
`samples` directions l of `f(l) x Sky(l) x cos(theta) / pdf(l)`, theta the angle between l and n, the pdf the one l
was drawn with.

- **A pixel's own numbers**, as Lesson 136's App A ([Lesson 136](lesson:136#step-11), Step 11). The state starts as
  `Hash` of the pixel's index, y times the width plus x, exclusive-or'd with the seed. Each number is the state hashed
  again, its top 24 bits over 2^24, from 0 to just under 1.
- **A direction about the normal.** "cos(theta) c, angle phi" is `(cos(phi) s, sin(phi) s, c)` about +z, with
  `s = sqrt(1 - c^2)`, turned onto n by Duff and others' basis (the README's lines, as Lesson 136's App A).
- **Uniform:** cos(theta) the first number, phi 2 pi times the second. Equal heights of a hemisphere hold equal areas,
  so every direction is alike, pdf `1 / (2 pi)` ([Lesson 135](lesson:135#step-2), Step 2).
- **Cosine-weighted:** cos(theta) the square root of 1 less the first number, phi as before, pdf `cos(theta) / pi`.
- **Lesson 39's model, a metal** ([Lesson 39](lesson:39#step-9), Step 9, with no diffuse part): h the unit vector
  halfway between v and l; `a = roughness^2`; GGX's `D = a^2 / (pi ((n.h)^2 (a^2 - 1) + 1)^2)`. Smith's
  `G = G1(n.l) G1(n.v)`, `G1(c) = c / (c (1 - k) + k)`, `k = (roughness + 1)^2 / 8`. Schlick's
  `F = F0 + (1 - F0)(1 - h.v)^5` with the coloured F0; `f = D G F / max(0.001, 4 (n.l)(n.v))`, every cosine kept from
  going below 0.
- **Every sample counts.** A direction below the [[surface]] brings no light and is still one of the 64: the estimate
  is the sum over all of them, over `samples`.

One sample of pixel (128, 178), in the left panel, below the ball's centre, worked on the CPU. `Hash`, `Random`, `Sky`
and `Brdf` are the README's functions in C++, and `Around(c, phi, n)` the direction "cos(theta) c, angle phi" about n:

```
glm::vec3 n{0.0038f, -0.3887f, 0.9214f}, v{-0.0012f, 0.1253f, 0.9921f};  // the pixel's normal and v, as Step 10 finds them
uint32_t state = Hash(178u * 768u + 128u) ^ 137u;     // 3723628730: pixel 136832's own start
float u1 = Random(state), u2 = Random(state);         // 0.5058 and 0.4914
glm::vec3 l = Around(u1, 2.f * kPi * u2, n);          // (-0.859, -0.155, 0.487): cos(theta) 0.506, far from the mirror direction
float pdf = 1.f / (2.f * kPi);                        // 0.159
glm::vec3 f = Brdf(n, v, l);                          // (0.016, 0.011, 0.005): the lobe sends little this way
glm::vec3 sample = f * Sky(l) * glm::dot(n, l) / pdf; // (0.015, 0.009, 0.003): the ground's light, faintly
```

The light this pixel estimates is close to (0.28, 0.16, 0.05) (400,000 such samples, worked the same way). Most
uniform directions bring back far less than that, and the few near the mirror direction far more. That spread is the
left panel's grain.

@question 0.159 0.001
**The uniform pdf.** Every direction of the hemisphere alike: the pdf?
@hint
The hemisphere has 2 pi of solid angle.
@worked
1 / (2 pi) = 0.159.
@end

@question 0.255 0.001
**A cosine-weighted direction.** Its cos(theta) is 0.8: its pdf?
@hint
cos(theta) / pi.
@worked
0.8 / pi = 0.255.
@end

@question 21.2 0.05
**The top of the lobe.** D at n . h = 1, roughness 0.35?
@hint
a is 0.35 squared, 0.1225; at n . h = 1 the bracket is a^2.
@worked
D = a^2 / (pi a^4) = 1 / (pi a^2) = 1 / (pi x 0.0150) = 21.2.
@end

@question 0.814 0.001
**Smith's factor.** G1 at a cosine of 0.5?
@hint
k = 1.35^2 / 8 = 0.2278.
@worked
0.5 / (0.5 x 0.7722 + 0.2278) = 0.5 / 0.6139 = 0.814.
@end

@question 136832 0
**The pixel's start.** The index the state of pixel (128, 178) is made from, at 768 wide?
@hint
y times the width plus x.
@worked
178 x 768 + 128 = 136832.
@end

**Write** in `glossy.comp`: `kPi` and `kRoughness`, `Hash` and `Random` as the README gives them (`Random` takes the
state `inout`), the basis, `D`, `G1` and `Brdf`, then the estimate in place of the mirror. Its edge cases:

- each sample draws its two numbers in the README's order, the cosine's first;
- a sample whose `n . l` is 0 or below, or whose pdf is 0 or below, adds nothing and still counts;
- the sum is divided by `push.samples`, not by the samples that added light;
- every cosine in `Brdf` kept from going below 0, and its division by at least 0.001;
- each channel stored at most 1.

The right panel cosine-weighted, as the middle one, until Step 12.

@byhand
Q: The uniform pdf written 1 / pi?
A: Every left-panel sample is half what it should be: the left panel 0.0827, half its 0.1655, and "Uniform samples are divided by 1 / (2 pi)" fails, 4 of 6 (run a06).
Q: The cosine-weighted pdf written 1 / pi?
A: Each sample keeps a cos(theta) too many: the middle panel 0.1298, and "Cosine-weighted samples are divided by cos(theta) / pi" fails, 5 of 6 (run a07).
Q: The state made from the seed alone, `Hash(push.seed)`?
A: Every pixel of a panel draws the same 64 directions: no grain, and one error everywhere. The left panel's spread is 0.0076, and "Every pixel draws its own directions" fails, 3 of 6 (run a08).
Q: The sample without its cos(theta)?
A: The rim, where the cosines are small, comes out 0.5520: 1 of 6 (run a09).
Q: Divided by the samples that counted, not all 64?
A: The average is then of the directions above the [[surface]] alone, a different question. The rim, where many fall below, comes out 0.2223, and "The ball's rim keeps Lesson 39's G" fails, 5 of 6 (run a10).
Q: G left out?
A: At the rim the division by 4 cos cos is by a small number, and nothing holds it back: the rim 0.4046, 5 of 6 (run a11).
Q: F held at F0?
A: All six pass, the rim 0.1899 inside its range (run a12): gold's F0 is already 1.00 in red and 0.71 in green, so Fresnel's rise towards white changes the rim by about 0.01. Checked only by reading.
Q: The BRDF not divided by 4 cos cos?
A: Every sample far too bright: the middle panel 0.4389, 1 of 6 (run a14).

@nudge
Each way turns the first number into cos(theta) and the second into the angle. Which way takes a square root, and why?

@nudge
A sample below the [[surface]]: what does it add to the sum, and what does it change in the count?

@mine

@seen Three grainy gold balls, the sun's highlight a speckled patch in each; the left panel the grainiest. 4 of 6: the right panel's two checks wait for Step 12.

## Step 12 · Directions from the lobe {think sim=12}

`Shaders/glossy.comp` again: the right panel, panel 2, now draws its directions from the ball's own GGX lobe, each
with that lobe's pdf, while the other two stay as they are. Without it the right panel's grain check fails.

**The maths, whole.**

@figure ggx

- **A facet normal first.** GGX describes where the facets face, not where the light goes. The draw takes a facet
  normal h at the angle theta_h from n with the density `D(h) cos(theta_h)`: `cos(theta_h)^2 = (1 - u) / (1 +
  (a^2 - 1) u)` for a uniform u, the angle around n 2 pi times the next number. Near u = 0, h is along n; as u grows h
  leans further, how fast set by a: a narrow lobe for a small a.
- **Then the light's direction.** A mirror facet facing h sends light from `l = reflect(-v, h)` to the eye.
- **The pdf of l, not of h.** A small turn of h turns l twice as far, so a patch of facet normals becomes a patch of
  light directions `4 (v . h)` times larger. The pdf of l is `D(h) cos(theta_h) / (4 (v . h))`, the 4 (v . h) kept from
  going below 1e-8.
- **What is left.** `f cos(theta) / pdf` comes to `F G (v . h) / ((n . v)(n . h))`: D, the steep part, is gone, and
  what is left changes slowly from one sample to the next.

The pixel at the same place in the right panel, (640, 178), with Step 11's n and v, worked on the CPU (`D` the
README's, in C++):

```
uint32_t state = Hash(178u * 768u + 640u) ^ 137u;    // 202628102
float u = Random(state), u2 = Random(state);         // 0.2096 and 0.3711
float a = 0.35f * 0.35f;                             // 0.1225: kRoughness squared
glm::vec3 h = Around(std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u)), 2.f * kPi * u2, n);  // cos(theta_h) 0.9980
glm::vec3 l = glm::reflect(-v, h);                   // (-0.069, -0.739, 0.670): n . l 0.905
float nh = glm::dot(n, h), hv = glm::dot(h, v);      // 0.9980 and 0.8868
float pdf = D(nh) * nh / std::max(1e-8f, 4.f * hv);  // 3.758: D is 13.36
glm::vec3 sample = Brdf(n, v, l) * Sky(l) * glm::dot(n, l) / pdf;  // (0.290, 0.165, 0.051)
```

Drawn as the middle panel draws, the same two numbers give a sample of (0.029, 0.017, 0.005) here. Drawn from the
lobe, this sample is the light from l times `F G (v . h) / ((n . v)(n . h))`, here (0.968, 0.688, 0.281), so the right
panel is nearly smooth.

@question 1 0
**u = 0.** cos(theta_h)?
@hint
Put u = 0 in the formula.
@worked
sqrt(1 / 1) = 1: h is n itself.
@end

@question 0.993 0.001
**u = 0.5.** cos(theta_h)?
@hint
1 + (a^2 - 1) u with a^2 = 0.0150.
@worked
sqrt(0.5 / 0.5075) = 0.993: theta_h is 7.0 degrees.
@end

@question 13.97 0.05
**Straight on.** Where v is n, u = 0.5: the angle between l and n, in degrees?
@hint
[[Reflected]] about h, l lies as far on the other side of h as v.
@worked
Twice theta_h: 2 x 6.98 = 13.97 degrees.
@end

@question 0.25 0
**h's pdf, l's pdf.** Where h . v is 1, the pdf of l over the pdf of h?
@hint
The pdf of l is the pdf of h over 4 (v . h).
@worked
1 / 4 = 0.25.
@end

@question 0.97 0.005
**What is left.** In the trace, the sample's red over the sky's red there, 0.30?
@hint
The ground's light is (0.30, 0.24, 0.18).
@worked
0.290 / 0.30 = 0.97: F G (v . h) / ((n . v)(n . h)) in red, 0.968 before the sample was rounded.
@end

**Write** in `glossy.comp`: `a`, `kRoughness` squared, before the loop; panel 1 alone keeps the cosine-weighted draw,
and panel 2 draws from the lobe. Its edge cases:

- the two numbers in the README's order, u first;
- l from `reflect(-v, h)`, since GLSL's `reflect` takes the incoming direction;
- the pdf of l, with its `max(1e-8, 4 (h . v))`, both cosines kept from going below 0;
- a sample below the [[surface]] still counts, as in Step 11.

@byhand
Q: The right panel cosine-weighted, as Step 11 left it?
A: Right on average away from the sun, and far noisier: the grain 0.0527 where the lobe's leaves 0.0122. At the highlight a pixel whose few samples catch the sun is stored at most 1 and loses the rest. That is most likely why that region is 0.7605, below its range (no run measured it unclamped): 4 of 6 (run a01, pictured in Step 7).
Q: The pdf of h, `D(nh) * nh`, without the 4 (v . h)?
A: Every sample is 4 (v . h) times too small: the highlight 0.3978, 4 of 6 (run a02).
Q: The lobe's directions divided by the cosine pdf?
A: The highlight and the rim white, 4 of 6 (run a03).
Q: The draw with a where a squared belongs, the pdf left as it is?
A: The draw is a wider lobe than the pdf's: the highlight 0.5168, the grain 0.0333, 3 of 6 (run a04).
Q: a = roughness, not its square, in D and in the draw alike?
A: The estimate is then right for a wider lobe: the highlight 0.5168 again, 2 of 6 (run a13). The right panel is the same as a04's to four places. In a04 the draw is that same wider lobe, and since D cancels between the BRDF and the pdf, the samples come to the same numbers.
Q: l taken as h itself?
A: The light then comes from the facet's own direction, not its mirror: the rim 0.0215, the highlight 0.7890, 3 of 6 (run a05).
Q: The guard on the pdf left out?
A: All six pass, every value the same (run a15): with these draws no pdf comes out 0. Checked only by reading.

@nudge
`reflect(i, n)` wants the direction coming in. v points from the ball to the eye: which way does the light travel?

@nudge
The pdf divides the sample that was drawn. Which density was l drawn with, and which was h?

@mine

@seen The right ball turns smooth and glossy, the sun's highlight a soft round glow, with the same 64 samples as its grainy neighbours. App A passes all five stages, 6 of 6.

## Step 13 · App B: the app, and a device {quick sim=13}

App B's first form: Step 9's three files again, the class renamed `SkyLight`, and the same grey until Step 14 draws.

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};   // Step 9's grey: the stand-in until there is a picture
```

**The contract.** The constructor declares `samples` (directions a pixel of each ball, 64) and `seed` (137).
`Setup` runs Step 9's `"device"`. Each frame clears the whole target to `grey`, leaves it in `FinalLayout()`, and
submits once.

The map, its sums and the balls are all compute shaders, and the ball is worked out, not traced: the same device.

**Also required.** The class `Apps::SkyLight`, final, in `Source/SkyLight.hpp` and `Source/SkyLight.cpp`, `main.cpp`
only running it. The checks run with the defaults: with all 21 seeds tried, the five region checks passed, and the
other five read no random numbers (Step 6).

**Write** `main.cpp`, `SkyLight.hpp` and `SkyLight.cpp`.

@mine

@seen Every stage runs, and the grey frame is checked. 1 of 10: an even grey has no grain, so "The map's own directions leave little grain on the sunlit side" passes by accident.

## Step 14 · The buffers, the map, and the picture {think sim=14}

`Setup` gains the steps `"resources"` and `"pipelines"`: the picture and three storage buffers the GPU alone uses,
one set for every shader of the app, and two pipelines. Each frame runs `Shaders/rows.comp`, new, as one group a row,
each invocation one texel of the map, its light and weight. Then, after a barrier, `Shaders/picture.comp`, new,
draws the map across the top of the picture. The sizes, and texel (115, 55), worked on the CPU (the trace's
Sunset is App B's `Sky` in C++):

```
VkDeviceSize texels = VkDeviceSize{256u} * 128u;                    // 32768
VkDeviceSize mapBytes = texels * 4u * sizeof(float);                // 524288: one vec4 a texel
VkDeviceSize rowsBytes = texels * sizeof(float);                    // 131072: one float a texel
VkDeviceSize marginalBytes = (2u * 128u + 1u) * sizeof(float);      // 1028: 128 totals, 128 sums, the total
float theta = kPi * (55 + 0.5f) / 128.f, phi = 2.f * kPi * (115 + 0.5f) / 256.f;  // 78.0 and 162.4 degrees
glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};  // (-0.933, 0.207, 0.295)
glm::vec3 light = Sunset(d);                                        // (100.6, 75.4, 45.4): inside the sun
float weight = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f}) * std::sin(theta);  // 76.9
```

Texel (c, r) is the sky in the direction theta = pi (r + 0.5) / 128 from the zenith and phi = 2 pi (c + 0.5) / 256
around. Row 0 is at the zenith. The **weight** is the light's brightness times sin(theta): a texel near a pole
covers less of the sphere than one at the horizon, and Step 17 draws texels in proportion to the light they bring.

**The contract.** `"resources"` returns `InvalidArgument` unless the target is 512 by 512 and `samples_` is above 0.
Then it makes App A's picture and three buffers with `BufferBuilder`, storage-buffer usage,
`GpuMemory::MemoryUsage::DeviceLocal`: `"map"` of `mapBytes`, `"rows"` of `rowsBytes`, `"marginal"` of
`marginalBytes`. `"pipelines"` makes one set layout and one set for all three shaders: the picture at binding 0, the
map, the rows and the marginal at 1, 2 and 3, each buffer written whole. Also the picture's groups as App A's, the
log line `a map of 256 x 128 texels; N directions a pixel of each ball`, and the pipelines of `Shaders/rows.comp` and
`Shaders/picture.comp`, each with App A's 8-byte push range. Each frame: `rows.comp` as 128 by 1 groups; a memory
barrier from the compute shader's storage writes to its storage reads and writes. The picture from `UNDEFINED` to
`GENERAL`, `picture.comp`, the picture to `TRANSFER_SRC_OPTIMAL`; App A's blit; one submit. `rows.comp` (local size
256; the map at binding 1, `writeonly`): the column is the invocation's x in its group, the row the group's x. It
writes texel `row x 256 + column`, the light in rgb, the weight in a. `picture.comp` (local size 8 by 8; the map
`readonly`): rows 0 to 255 of the picture show texel (x / 2, y / 2), each channel at most 1; for now black below.

A plain storage buffer, row after row, is enough for the map: every read is of one whole texel, with no filtering,
unlike Lesson 40's cube map, which a sampler reads ([Lesson 40](lesson:40#step-2), Step 2). The buffers are written and
read only by shaders, so they live in device-local memory: `BufferBuilder` as [Lesson 15](lesson:15#step-10), Step 10
made it, `WriteBuffer` as [Lesson 31](lesson:31#step-11), Step 11. Two dispatches in one command buffer may overlap
unless a barrier orders them: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25).

@byhand
Q: Texel (0, 0), at the zenith: its light and its weight?
A: The zenith's light, (0.100, 0.200, 0.500), brightness 0.200, times sin(theta), 0.0123: a weight of 0.0025. A texel at the pole covers little of the sphere.
Q: Which texel does pixel (230, 111) show, where the checks look for the sun?
A: (115, 55), half the pixel's x and y: the texel of the trace, inside the sun's disc, so white.
Q: The map made from the nadir up, row 0 at the bottom of the sky?
A: The ground shows across the top: the top rows 0.1699, the sun's pixel not white. "The map's top rows are the zenith" and "The map has the sun where its direction puts it" fail, 8 of 10 (run b18).

**Also required.** The buffers' [[layout]] and the bindings as the README gives them: every shader of the app reads them
so. The barrier between the passes: without it the layer reports a hazard (Step 15 measures it, runs b14 and b15).

**Write** the steps `"resources"` and `"pipelines"`, private `MakeResources()` and `MakePipelines()`, `Push`, the
members, `kMapWidth`, `kMapHeight` and `kGroup`, the frame, `Shaders/rows.comp` and `Shaders/picture.comp`.

@details Need a reminder? A lambda that uses the function's locals
`auto buffer = [&](VkDeviceSize bytes, const char* name) { ... };` makes a small function inside another. The `[&]`
lets its body use the enclosing function's variables by [[reference]], so three calls of it can share one builder chain
that differs only in its arguments.
@end

@nudge
In `rows.comp`, which built-in names the column, and which the row, when a row is one group?

@nudge
Row 0 is the top of the picture and the zenith. Does theta grow or fall with the row?

@mine

@seen The sunset sky across the top, the sun a small white disc left of the middle, the ground below the horizon; black under it. 3 of 10.

## Step 15 · The prefix sums {think sim=15}

`rows.comp` again: after its texel each group works out its row's prefix sum of the weights in shared memory, over the
row's total. `Shaders/marginal.comp`, new: one group does the same over the 128 row totals. `picture.comp` draws the
two sums as strips under the map.

**The maths, whole.**

- **A table to draw from.** Entry k of a row's inclusive prefix sum is the sum of the weights of texels 0 to k. Over
  the row's total it climbs from near 0 to exactly 1. Each texel owns the step from the entry before it to its own, a
  step as tall as its share of the row. A uniform number u falls in texel k's step with exactly that chance. Step 17
  searches the table.
- **Lesson 58's rounds** ([Lesson 58](lesson:58#step-4), Step 4). At distance 1, 2, 4 ... each invocation adds the
  running total that far to its left; after the round at distance d each entry holds the sum of the 2d entries ending
  at it. A `barrier()` after the weights are written. In every round, one after the reads (no invocation may overwrite
  an entry another has not read yet) and one after the writes (the next round reads this round's totals).
- **Two levels.** The rows' totals meet only after every group has finished, and nothing in one dispatch lets a group
  wait for another ([Lesson 58](lesson:58#step-6), Step 6). So a second dispatch, `marginal.comp`, sums the 128 totals
  the same way after a barrier; the picture reads both after another. The rows' totals and their prefix sum are the
  **marginal**: Step 17 draws a row from it.
- **Over the last entry.** Each entry over the total, the last entry, ends the table at 1.
- **The strips.** Rows 256 to 271: the marginal's sum, 4 pixels an entry, times (0.6, 0.9, 1.0); rows 272 to 287: row
  55's, the sun's, 2 pixels an entry, times (1.0, 0.75, 0.4).

@figure mapdraw

Eight weights, the fifth one a sun, summed the same way on the CPU. `Round(running, d)` is one round in C++, each entry
adding the one d to its left as it was before the round, or 0 where there is none:

```
std::array<float, 8> running{1.f, 1.f, 1.f, 1.f, 9.f, 1.f, 1.f, 1.f};  // eight texels' weights
Round(running, 1);                // 1 2 2 2 10 10 2 2: each plus its left neighbour
Round(running, 2);                // 1 2 3 4 12 12 12 12
Round(running, 4);                // 1 2 3 4 13 14 15 16: entry k is the sum of texels 0 to k
float total = running[7];         // 16
float step4 = running[4] / total; // 0.8125: texel 4 owns the step from 0.25 to 0.8125, 9 of 16
```

@question 8 0
**A row's rounds.** Distances 1, 2, 4 ... below 256: how many rounds?
@hint
Doubling from 1 until 256.
@worked
1, 2, 4, 8, 16, 32, 64, 128: eight.
@end

@question 7 0
**The marginal's rounds.** The same below 128?
@hint
One fewer.
@worked
1 to 64: seven.
@end

@question 4 0
**A number in the table.** u = 0.5 in the eight entries of the trace, over 16: which texel?
@hint
The first entry above 0.5.
@worked
0.0625, 0.125, 0.1875, 0.25, then 0.8125: texel 4.
@end

@question 0.5625 0
**Its chance.** The chance that a uniform u picks texel 4?
@hint
The height of its step.
@worked
0.8125 - 0.25 = 0.5625, 9 / 16: its weight over the total.
@end

**Write**:

- in `rows.comp`, the rows and the marginal as the README gives them, both `writeonly`, a `shared` array of 256, and
  the sum after the texel;
- `marginal.comp` (local size 128, the marginal read and written, its own `shared` array of 128);
- in `picture.comp`, the two buffers `readonly`, `kSunRow` and `kBallsTop`, and the strips.

Its edge cases:

- every `barrier()` outside any `if`, so every invocation of the group reaches it;
- the `add` read before the round's first `barrier()` and added after it;
- an invocation with no entry that far to its left adds 0;
- each entry over the last one;
- invocation 0 alone writes the total, `rowTotal[r]` in `rows.comp` and `total` in `marginal.comp`.

**And in C++.** One more pipeline, `rowTotals_`, from `"Shaders/marginal.comp"`; each frame runs it as one group
between `rows.comp` and the picture, with Step 14's barrier before it and the same barrier again after it.

@byhand
Q: No `barrier()` after a round's reads, in `rows.comp`?
A: An invocation can overwrite an entry its neighbour has not read yet: a data race. Here both checks of the sun row's strip fail and the right ball comes out white, 6 of 10 (run b08). In `marginal.comp`, "The rows' prefix sum climbs from 0 to 1" fails, 7 of 10 (run b20). Another run, or another GPU, need not repeat these numbers.
Q: No `barrier()` after a round's writes, in `rows.comp`?
A: The sunlit side 0.2172, 9 of 10 (run b09). On lavapipe it acted exactly like rounds that stop at 64 (run b13, the same numbers), though it is still a race.
Q: No `barrier()` before the first round?
A: All ten pass, every value the same as the [[reference]]'s (run b10): on this GPU every weight happened to be written before any read. It is still a data race: checked only by reading.
Q: The rows' rounds stop at distance 64, or the marginal's at 32?
A: They add only the nearest 128 or 64 entries, and the table's steps are no longer the weights: the sunlit side 0.2172, 9 of 10 (run b13); 0.0724, 8 of 10 (run b22).
Q: The rows' entries not divided by the row's total, or the marginal's by the map's?
A: The table runs to the total, and a number below 1 never reaches most of it. Both checks of the sun row's strip fail, 6 of 10 (run b12); both of the rows' strip, 6 of 10 (run b21).
Q: An exclusive sum, each entry without its own weight?
A: All ten pass, the sunlit side 0.5943 (run b11). The table is one texel late: each texel is drawn with its left neighbour's chance, a row's texel 0 never, its last texel with two shares. That is wrong only where neighbours differ, at the sun's edge and at phi = 0, where they are nearly equal. Checked only by reading.
Q: No barrier between `rows.comp` and `marginal.comp`?
A: Stage 4 stops. The layer 1.4.357 reports, through the framework's own messenger, which lets the call go on: "vkCmdDispatch(): WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer 0xd000000000d[marginal], which was previously written by another vkCmdDispatch command." The regions came out as the [[reference]]'s; the framework then fails the run at its end, "The validation layer reported 1 error(s)" (run b14). The handle is this run's and may differ in yours.
Q: No barrier between `marginal.comp` and the picture?
A: Stage 4 again: "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xd000000000d[marginal], which was previously written by another vkCmdDispatch command." (run b15).

@nudge
In one round, which must every invocation finish first: reading its neighbour's entry, or writing its own?

@nudge
After the last round, which entry holds the row's total?

@mine

@seen Two strips under the map: the rows' sum, dark until the sun's rows and then a jump to blue-white; the sun row's, dark until the sun's texels and then a jump to orange. 7 of 10.

## Step 16 · The ball under the map, cosine-weighted {think sim=16}

`picture.comp` again: under the strips, the white ball twice, two panels of 256 by 224, each pixel on it an estimate
with 64 cosine-weighted directions. Step 17 gives the right ball the map's directions.

**The maths, whole.**

- **The map looked up by a direction**, the inverse of Step 14's texel direction: `theta = acos(d.y)`,
  `phi = atan(d.z, d.x)`, plus 2 pi when below 0; the column `phi / (2 pi) x 256`, the row `theta / pi x 128`, each
  kept to its last. Lesson 40 looked a cube map up by a direction ([Lesson 40](lesson:40#step-2), Step 2); a
  latitude-longitude map is looked up by these two angles.
- **What a diffuse ball sends.** Lesson 40's irradiance ([Lesson 40](lesson:40#step-3), Step 3): the light from every
  direction of the hemisphere times its cosine, added up; a diffuse [[surface]] sends `albedo / pi` of it to every
  direction. A cosine-weighted sample is `(albedo / pi) L cos(theta) / (cos(theta) / pi)`, which is `albedo x L`: the
  cosine cancels.
- **The camera,** App A's, in a panel 256 wide and 224 tall: the screen's x stretched by 256 / 224 so the ball
  stays round. A ray that misses shows the map in its direction.
- **Speckles.** The sun's 42 texels cover 0.0247 steradians; a cosine-weighted direction lands in them with a chance
  of at most 0.0079, 1 in 127 (`renders/share.out`, worked out with numpy). A pixel's 64 samples catch the sun mostly
  once or not at all, and one that does is far brighter than its neighbours.

The sun's own direction looked up, on the CPU:

```
glm::vec3 d = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});  // towards the sun: (-0.928, 0.206, 0.309)
float theta = std::acos(d.y);                                    // 1.363: 78.1 degrees from the zenith
float phi = std::atan2(d.z, d.x);                                // 2.820: 161.6 degrees, already above 0
uint32_t column = std::min(uint32_t(phi / (2.f * kPi) * 256.f), 255u);  // 114
uint32_t row = std::min(uint32_t(theta / kPi * 128.f), 127u);           // 55: texel 55 x 256 + 114 = 14194
glm::vec3 ground{0.20f, 0.17f, 0.14f};                           // the light of a texel below the horizon
glm::vec3 sample = glm::vec3{0.8f} / kPi * ground * 0.5f / (0.5f / kPi);  // (0.16, 0.136, 0.112): albedo x L
```

(`std::atan2(y, x)` is GLSL's `atan(y, x)`; the last line is one cosine-weighted sample, cos(theta) 0.5, of a texel of
ground.)

@question 16448 0
**Straight ahead.** The texel index of the direction (0, 0, 1)?
@hint
theta is pi / 2 and phi is pi / 2.
@worked
Row 0.5 x 128 = 64, column 0.25 x 256 = 64: 64 x 256 + 64 = 16448.
@end

@question 0.16 0.001
**A sample of the ground.** Albedo 0.8, a cosine-weighted direction to a texel whose red is 0.2: the sample's red?
@hint
The cosine cancels against the pdf.
@worked
0.8 x 0.2 = 0.16, whatever the cosine.
@end

@question 1.143 0.001
**The stretch.** The screen's x is stretched by?
@hint
The panel's width over its height.
@worked
256 / 224 = 1.143.
@end

**Write** in `picture.comp`: the push block as the README gives it, `kPi`, `kEye`, `kTanHalf` and `kAlbedo`, `Hash`
and `Random` as App A's, `TexelOf` and `Lookup` of a direction, the basis, then the two balls. Its edge cases:

- `atan` with the y first;
- phi below 0 raised by 2 pi;
- `acos` of d.y kept from -1 to 1;
- the column and the row each at most their last;
- a ray that misses stores the map in its direction, each channel at most 1;
- a sample whose `n . l` is 0 or below, or whose pdf is not above 0, adds nothing and still counts;
- the sum over `samples`, each channel at most 1.

Both balls cosine-weighted for now.

@byhand
Q: The diffuse BRDF `albedo`, not `albedo / pi`?
A: Every sample is pi times too bright: the shaded side 0.7367, pi times its 0.2345, and "The ball's shaded side is the sky's light times albedo / pi" fails, 7 of 10 (run b16).
Q: theta measured from the nadir in the look-up?
A: The light comes from the wrong half of the sky: the sunlit side 0.2639, 8 of 10 (run b17).
Q: `atan(d.x, d.z)`?
A: The light comes from the wrong side: the sunlit side 0.2395, 9 of 10 (run b19).
Q: The right ball cosine-weighted, as this step leaves it?
A: Speckled where the sun lights it: its grain 0.3259, and "The map's own directions leave little grain on the sunlit side" fails (run b01, pictured in Step 7).

@nudge
The look-up must undo Step 14's direction [[axis]] for [[axis]]. Which of d's three numbers holds cos(theta)?

@nudge
For a cosine-weighted sample, what is left of `(albedo / pi) L cos(theta) / pdf`?

@mine

@seen Two balls under the sky, both speckled on the side towards the sun, where a few pixels' samples caught it. 8 of 10: the right ball's two checks wait for Step 17.

## Step 17 · Directions from the map's light {think sim=17}

`picture.comp` again: the right ball now draws its directions from the map's light, each with its own pdf, while the
left ball stays cosine-weighted. Without it the right ball's grain check fails.

**The maths, whole.**

- **Searching the table.** A uniform number u falls in one step of a prefix sum: the first entry above u. A binary
  search finds it: keep a low and a high end, look at the middle, and keep the half that holds the first entry above u.
- **A row, then a column.** The marginal's sum draws a row with the chance of its total over the map's; that row's
  own sum draws a column with the chance of its weight over the row's total. Together: a texel with the chance of its
  weight over the map's total.
- **A point inside the texel.** Two more numbers place the direction anywhere in it, theta from `pi row / 128` to
  `pi (row + 1) / 128`, phi likewise, so every direction can be drawn, not only the texels' centres.
- **The pdf over directions.** The chance of a texel is its weight over the total. Spread over its area of the map,
  1 / (256 x 128) of it, that is the weight over the total times 256 x 128. Over the map phi runs across 2 pi and
  theta down pi, and a direction's `d(omega)` is `sin(theta) d(phi) d(theta)`. So a unit of the map's area is
  `2 pi^2 sin(theta)` of directions. The pdf over directions is the weight over the total, times 256 x 128, over
  `2 pi^2 sin(theta)`, with the direction's own theta.

The map, its weights and both prefix sums worked on the CPU in doubles by the formulas of `rows.comp` and
`marginal.comp`. `FindRow` and `FindColumn` are the two searches in C++, `weights` the map's weights and `total` their
sum, 8786:

```
uint32_t row = FindRow(0.5f);               // 55: the marginal's sum passes 0.5 there, 0.436 at row 54, 0.519 at 55
uint32_t column = FindColumn(row, 0.5f);    // 115: row 55's sum passes 0.5 there, 0.492 at 114, 0.598 at 115
float theta = kPi * (row + 0.5f) / 128.f;   // 1.362: the texel's centre, inside the sun
float weight = weights[row * 256u + column];  // 76.9
float pdf = weight / total * 256.f * 128.f / (2.f * kPi * kPi * std::sin(theta));  // 14.85
```

A cosine-weighted direction's pdf is at most 1 / pi, 0.318. So the map's draw picks this direction at least 46 times
as often, and divides each of those samples by a pdf as much larger. The sun's samples then bring back nearly the
same every time: the sunlit side's grain is 0.0611 where the right ball, cosine-weighted, has 0.3259.

@question 7 0
**The looks.** How many looks does `FindRow` take among 128 rows?
@hint
Each look halves the rows still in play.
@worked
128, 64, 32, 16, 8, 4, 2, then 1: seven.
@end

@question 55 0
**The row.** `FindRow(0.5)`?
@hint
The trace's comment gives the sums at rows 54 and 55.
@worked
Row 55: the first whose entry, 0.519, is above 0.5.
@end

@question 14.85 0.05
**The sun's pdf.** At the centre of texel (115, 55)?
@hint
76.9 / 8786 x 32768 / (2 pi^2 sin(78.0 degrees)).
@worked
76.9 / 8786 x 32768 = 286.8; 2 pi^2 x 0.978 = 19.31; 286.8 / 19.31 = 14.85.
@end

@question 0.033 0.001
**A plain texel.** The pdf at the centre of texel (64, 64), ground at the horizon, weight 0.174?
@hint
sin(theta) is nearly 1 there.
@worked
0.174 / 8786 x 32768 / (2 pi^2 x 1.000) = 0.033.
@end

**Write** in `picture.comp`: `FindRow` and `FindColumn`, and the right ball's draw and pdf. Its edge cases:

- the row's number first, then the column's, then the two inside the texel, theta's first;
- each search over `kHeight` or `kWidth` entries, low from 0 and high the last;
- the pdf with the `sin(theta)` of the direction just drawn, not of the texel's centre;
- a pdf not above 0 adds nothing and still counts, as Step 16's.

@byhand
Q: The pdf without its `sin(theta)`?
A: The sunlit side 0.6546, 8 of 10 (run b02).
Q: Without the 256 x 128?
A: The right ball white, 8 of 10 (run b03).
Q: The weight not over the map's total?
A: The right ball black, 8 of 10 (run b04).
Q: Divided by the samples that counted?
A: On the shaded side about two thirds of the map's directions fall behind the [[surface]], the sun's among them, and add nothing. Averaged over the third that count, the shaded side is 0.7376, three times its 0.2345, 8 of 10 (run b07).
Q: Every direction at its texel's centre?
A: All ten pass, the sunlit side 0.5963 where the app gives 0.5920 (run b06). The directions then come from 32,768 points only, which no check here can see: checked only by reading.
Q: The weights made without `sin(theta)` in Step 14?
A: All ten pass, the sunlit side 0.5905 and its grain 0.0751 (run b05). The pdf is worked out from the same weights, so the estimate stays right; only more directions go to the poles, where a texel is small. Checked only by reading.

@nudge
Two numbers choose the texel. What do the other two numbers of a sample choose?

@nudge
Which theta goes into the pdf's sine: the texel's centre, or the direction's?

@mine

@seen The right ball turns smooth on its sunlit side, lit from the left, its shaded side still grainy, nearly as grainy as the sunlit side, since about two thirds of its samples fall behind the [[surface]]. App B passes all five stages, 10 of 10.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 137
```

**Done when** both apps pass all five stages: App A 6 of 6, App B 10 of 10. Each step's What you see now comes from
`RunApps` run here with the course's [[reference]] framework in place of yours. In a window, `RunApps.bat 137a window` and
`RunApps.bat 137b window`. Both finished apps ran so here, each capture checked against its spec, and each run printed
`validation errors: 0` (`renders/window.out`). The framework's messenger, as in Step 7, logs and counts what the layer
reports.

@terminal renders/window.out

Their checks are ranges, measured with 21 seeds (Step 6). No run here used another GPU.

@box At work
Production path tracers draw their bounce directions from the [[material]]'s own lobe, or from a shape close to it, so
each sample brings back nearly the same. For [[materials]] with several lobes they choose one lobe at random
first. Environment maps are often drawn from with App B's two levels of prefix sums. PBRT (4th edition, Section A.5.5,
"Piecewise-Constant 2D Distributions") draws a row from the marginal, then a column from that row's own distribution,
and names environment maps as a use. Where the lobe is narrow and the light is small, or the light is behind the
[[surface]], one way alone does badly. Lessons 140 and 141 take that up, drawing from the lights and mixing the two
ways.
@end

# Where this shows up next

- [Lesson 138](lesson:138) is accumulation buffers.
- [Lesson 141](lesson:141) mixes directions drawn from the BRDF and from the light, each weighed so neither's
  worst cases show.
