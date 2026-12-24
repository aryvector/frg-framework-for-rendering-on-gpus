lesson: 140
title: Next event estimation
emoji: 💡
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 139, about ten minutes. A colleague's float in [0, 1) comes out exactly 1.0 for the three bit
patterns it tries from 0xFFFFFF80 up, and its bin is one past the end. Before you open a hint, say how many bits a float
holds exactly.

@fixit 139a

# Before you start

@outcome
A path that waits to hit a small lamp by chance rarely does. **Next event estimation** turns it round. At every point
of a path, choose a point on the lamp, ask with a **shadow ray** whether it can be seen, and weigh it by maths day
[M21](maths:21)'s change of measure. Measured first, on the course's GPU, with a program in plain Vulkan: a floor under
a small lamp, 21 times closer to the exact values than **BRDF sampling** for the same 16 samples. Then two apps of
yours on your framework, checked by `RunApps`. App A is a Cornell box with a small lamp in its ceiling, path traced
twice side by side and averaged over frames. The left, by brute force, is speckled white dots; the right, by next
event estimation, a smooth room. App B hangs 64 little coloured lamps over a floor, 48 lit at a time and changing
every frame, kept in a table of recycled slots. Each sample chooses one lamp: uniformly on the left, by its power on
the right.

**Time:** about four hours. Ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A small lamp {background}

This part measures the idea on the simplest scene there is, with a program in plain Vulkan, not in your copy;
`renders/make.out` holds what it printed. Your two apps then take it into a box and under many lamps. The
floor is matte, albedo 0.5, and the only light is a square lamp, side 0.5, emission 8, at height 1 and facing down.
The camera looks straight down at x and z from -1 to 1, from a height of 0.5, below the lamp; each half of the 256 by
128 image shows that same square of floor. For the shadow rays the scene also holds a small **plate** at
height 0.51, x and z from 0.34 to 0.62, between the floor's corner at (1, 1) and the lamp. The cameras start below it
and look down, so it never shows; only its shadow does, black around the corner at (0.98, 0.98).

@figure scene

The light a floor point sends up is `albedo x emission x F`, where `F` is the **form factor**: the share of a
cosine-weighted hemisphere the lamp covers, seen from that point. It has an exact formula for a point and a rectangle,
so every pixel's exact value is known. Without the plate, it is 0.294 at pixel (64, 64), half a pixel from the point
under the lamp's centre; 0.040 at pixel (2, 2); 0.037 in the corners, pixel (0, 0) among them.
Where the plate hides part of the lamp, the exact value is that less the part hidden, summed over the lamp
(`renders/make.out`, lines 11 and 12). It is 0 in the plate's full shadow: nine pixels at a half's corner nearest
the plate, (126, 126) among them. It is darker by more than one step of 8-bit colour in 1,190 pixels, and 0.1345
averaged over a half. The two pixels measured below, (64, 64) and (2, 2) of a half, under the lamp and near the
opposite corner, are out of its shadow.

**BRDF sampling** draws each direction from the BRDF's own shape, as Lesson 137 drew from its glossy lobe. A matte
BRDF's shape is the cosine, so here it is a cosine-weighted bounce, Lesson 134's, which adds the lamp's light only if
it hits the lamp. The chance that it does is `F` itself: 7.35% under the lamp's centre, 1.0% at (2, 2). A hit
brings back `f x L_e x cos(theta) / pdf`, which for cosine-weighted directions is `albedo x emission`, 4; a miss brings
back 0. The average is right, but made of a few 4s among many 0s.

## Step 2 · Choosing a point on the lamp {background}

Next event estimation turns it round: instead of hoping a direction finds the lamp, choose a point on the lamp, uniform
over its area, and look at it.

- **The pdf**: a point uniform over the lamp has `p_A = 1 / area` per unit of area. The estimate needs a pdf per unit of
  solid angle. Maths day [M21](maths:21) converts one into the other: `p_omega = p_A x d^2 / cos(theta')`. `d` is
  the distance to the point, and `theta'` the angle at the lamp between its normal and the way back to the floor.
- **The sample**: `f x L_e x cos(theta) / p_omega`, which is `f x L_e x cos(theta) x cos(theta') x area / d^2`.
- **The shadow ray**: the lamp counts only if nothing is in the way, so a ray query from the floor point towards the
  lamp point, stopped just short of it.
- **Not twice**: the next event has counted all the light the lamp sends to this point. If the path goes on and its
  bounce hits the lamp, that bounce adds nothing.

@figure samples

The program works these out from the formulas, summed over the lamp (lines 3 to 10 of `renders/make.out`). Under the
lamp's centre, one sample of BRDF sampling spreads by 1.04, one of next event estimation by 0.0146, 71 times less.
Every sample lands on the lamp, and only `d` and the two cosines vary, so a sample comes out from 0.252 at the
lamp's corners to 0.318 at its centre. At (2, 2) it is 35 times less:

@terminal renders/make.out 3-10

@figure twice

## Step 3 · Measured: the two halves, and other random numbers {background}

Part 1's shader, not in your copy (Step 13 writes its weight), runs one bounce, 256 by 128, 16 samples a pixel and
then 256. Each half's mean and spread are taken as `RunApps`' checks take a region's, and each half set against
the exact values, pixel by pixel. Everything the program printed is in `renders/make.out`:

@terminal renders/make.out 1-2

@terminal renders/make.out 11-26

@image 140-given.png,140-many.png Left: 16 samples a pixel, as Part 1's shader writes it. Right: 256 samples a pixel. In each, BRDF sampling on the left, next event estimation on the right.

Both halves averaged close to the exact 0.1345: 0.1368 and 0.1345. But at 16 samples the left half was off the exact
values by 0.180 a pixel (root mean square), with 66 pixels white, where four or more of the 16 bounces hit. The
pixel right under the lamp, (64, 64), came out 0, as happens there 29.5% of the time (`renders/make.out`, line 8): 16
bounces and none hit. The right half was off by 0.0084, 21 times closer. Its pixel under the lamp, (192, 64), was
74, against the exact 74.9; in the plate's full shadow, (254, 126), 0, as it must be. With 256 samples the
left half was still off by 0.0454, five times further than the right half at 16.

The validation layer, 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), reported nothing in any run. The
program's own messenger listens to its errors, core checks only (no synchronization validation), and lets every call go
on, so a report would have shown under the case it came from. The exact values alone spread by 0.0666 across the half
(`renders/make.out`, line 4): the real fall-off of light from under the lamp to the corners. Nearly all of the right
half's spread, 0.0671, is that.

Your shaders will not draw this program's random numbers, so a check of a noisy picture is a range, and the range must
hold for any correct shader. A check that read a single pixel would stray far more than one that reads a region. The
same program measured it, with Part 1's shader changed only in where its numbers come from:

- 100 other frames of Lesson 139's `PixelRng`;
- 100 seeds of Lesson 136's generator;
- the program's own numbers rounded down and up to 8 bits, since the specification (1.4.357) only says a conversion
  to 8 bits should round to nearest ([Lesson 49](lesson:49#step-3), Step 3). It lets one return "one of the two
  unsigned binary integer values with exactly b bits which are closest";
- for the plate's pixel, the shader without its shadow ray, in 100 frames.

Every run's values are in `renders/streams.out`. The summary sets each value against a range a check of it could be
given (its "check"), to show how much room such a range would leave. None of them is a check of your apps, which read
regions of their own (Step 6):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 332-348

Over the 200 streams, pixel (192, 64) came out from 72 to 78 and pixel (130, 2) from 9 to 13, each straying about
one step of 8-bit colour between runs (sd 0.97 and 0.76). Their means, 75.0 and 10.4, were more than 4.5 such
steps from either end of the trial ranges 69 to 81 and 5 to 15. Pixel (254, 126), in the plate's full shadow,
was 0 in every run and every rounding: every shadow ray there is blocked, and an estimate of 0 stores 0 whichever
way a GPU rounds. Without a shadow ray it came out 8 to 11 (block D), far outside the trial range 0 to 3. Rounding
down or up [[moved]] each pixel by at most one step and each mean by at most 0.002.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 27-61

| The change | The right half |
|---|---|
| the lamp counted twice: the bounce adds it too | mean 0.2667; (192, 64) 137 |
| the shadow ray all the way to the lamp | mean {os|0.1227; (192, 64) 65|0.1170; (192, 64) 60} |
| cos(theta') left out | mean 0.1616; (130, 2) 18 |
| d where d squared belongs | mean 0.1616; (130, 2) 18 |
| the lamp's area left out | mean 0.5311; 1,285 pixels white |

- **Counted twice**: each sample is a next event and, now and then, a bounce that hits the lamp. Each of the two
  averages the exact value on its own, so together about twice it, 0.2690. Measured 0.2667, with 152 pixels
  white, clipped at 1.
- **The shadow ray to the lamp itself**: a ray that reaches the lamp finds the lamp, and calls the point shadowed.
  Whether the hit at exactly `d` counts falls to rounding; measured, the half lost {os|9% of its light, 0.1227|13% of its light, 0.1170}.
- **cos(theta') left out, or d for d squared**: the same mistake here, because the lamp is at height 1.
  Then `cos(theta')` is `1 / d`, so both leave out one factor of `1 / d`, below 1: the weight comes out too large.
  Under the lamp `d` is near 1 and (192, 64) came out 75, within a step of the exact 74.9, as is the 74 of Part 1's
  shader. Far from it, the pixel (130, 2) came out 18, not 10.
- **The area left out**: `p_A` taken as 1, where the lamp's area is 0.25: everything four times too bright.

Four more changes, and what each did to the halves (`renders/make.out`, the shadow ray's own row among them):

@terminal renders/make.out 62-89

- **No shadow ray**: every point on the lamp counted as seen. Only the plate's shadow can show it: pixel (254, 126) came
  out 9 where it must be 0. Everywhere else nothing stands between the floor and the lamp, and the right half's mean
  came out 0.1363, because the plate's shadow is only 1,190 pixels.
- **The lamp point from one random number**: the points then lie on the lamp's diagonal only, a pdf that is not 1 /
  area. On a lamp this small and square, the diagonal's average comes out close to the square's: the right half
  0.1334, off the exact values by 0.0096 against 0.0084.
- **The floor point not offset**: some rays found the floor they leave, and the right half lost 2% of its light,
  {os|0.1314|0.1320} against 0.1345. How often a ray finds the [[surface]] it leaves differs from scene to scene and from GPU to
  GPU: App A's ceiling, Step 7, lost nearly all its light this way.
- **The bounce left out of the right half**: it adds nothing, so leaving it out changes no estimate's average. Pixel
  (192, 64) still [[moved]], from 74 to 75: without the bounce's two numbers, the next event draws other random
  numbers. It is there for the path that goes on, as App A's paths do, and for the mistake of counting the lamp twice.

## Step 5 · Two apps: a small lamp in a box, and many little lamps {background}

Steps 1 to 4 measured one lamp over one floor. Now two apps of yours, on your framework, take the idea to a whole room
and to many lights.

**App A, a small lamp in a Cornell box.** A box 2 high, its inside x and z from -1 to 1, open at the front:

- a white floor, ceiling and back wall;
- a red wall on the left and a green one on the right;
- a white ball and a blue ball;
- one small square lamp, 0.4 wide, just under the ceiling, facing down.

Two [[views]] of the same box side by side, 512 by 256, each pixel a path traced with ray queries from a compute
shader ([Lesson 126](lesson:126#step-1), Step 1). From the camera's point it takes a cosine-weighted bounce, and from
where that lands another, up to 2 bounces. Each passes on the albedo of the [[surface]] it leaves (Lesson 134's loop,
[Lesson 134](lesson:134#step-1), Step 1).

- On the **left**, **brute force**, Part 1's BRDF sampling: a bounce that hits the lamp's face adds the lamp's light,
  and nothing else does. The lamp covers a small part of the sky of every point, so the left half is white dots on
  black.
- On the **right**, **next event estimation** at every point of the path, before its bounce: a point on the lamp, a
  shadow ray towards it, and Step 2's weight. Then the bounce goes on, adding nothing if it hits the lamp (Step 2).

@figure pathnee

Both halves are averaged over 16 frames in a 32-bit float image, by [Lesson 138](lesson:138#step-1)'s running average
(Step 1 there). The first 4 frames are a **preview**, 1 bounce, direct light only, as a renderer shows something at
once; then the full paths start, and the average must be thrown away ([Lesson 138](lesson:138#step-3), Step 3).

**App B, many little lamps.** A grey floor with three white balls under 64 lamps hung in a grid of 8 by 8, each a
small square facing down, of five colours. One in seven is ten times as bright as the rest. Seen from straight
above, twice side by side, 512 by 256; the lamps, which face down, are drawn as small squares of their colour. 48 are
lit at a time, kept in a table of recycled slots, and every frame one column goes out and another lights up
(Step 17). Each pixel's light is estimated with **one lamp a sample**, chosen **uniformly** on the left and
**in proportion to its power** on the right (Steps 18 and 19).

@image 140-reference-a.png,140-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A after 16 frames, and App B after 4.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app was built once against the course's [[reference]] framework and run as `RunApps` runs it, with the
seeds 1 to 20 and its default, 140. Each region check is read as `RunApps` reads it. Every run is in
`renders/seeds.out`, each value with its check's range:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-25

Over the 21 runs of each app every region stayed inside its range. The nearest any value came to an end of its range,
in plain distance:

- App A's ceiling grain, 0.0380 against at most 0.048;
- App B's strip under column 2, left, 0.1331 and 0.1369 against 0.115 to 0.155.

@details Deeper: every region over the 21 seeds
| App | The region (its check) | Lowest | Highest | Its range |
|---|---|---|---|---|
| A | the floor in front | 0.4666 | 0.4699 | 0.43 to 0.51 |
| A | the back wall's grain | 0.1433 | 0.1460 | at most 0.2 |
| A | the left floor's grain | 0.3964 | 0.4433 | at least 0.3 |
| A | the blue ball's shadow | 0.0175 | 0.0189 | at most 0.08 |
| A | the ceiling | 0.1187 | 0.1225 | 0.105 to 0.14 |
| A | the ceiling's grain | 0.0323 | 0.0380 | at most 0.048 |
| A | the ceiling in front of the lamp | 0.1479 | 0.1519 | 0.12 to 0.18 |
| B | the right region's grain | 0.0991 | 0.1195 | at most 0.15 |
| B | the left region's grain | 0.1979 | 0.2291 | at least 0.17 |
| B | the right region | 0.5105 | 0.5350 | 0.48 to 0.59 |
| B | the left region | 0.4899 | 0.5333 | 0.45 to 0.58 |
| B | the strip under column 2, left | 0.1331 | 0.1369 | 0.115 to 0.155 |
| B | the strip under column 2, right | 0.1337 | 0.1362 | 0.115 to 0.155 |
| B | the strip under column 6 | 0.2856 | 0.2893 | 0.26 to 0.31 |
@end

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`, with every region check's value, passing or not. The framework's messenger logs what the
layer reports and lets the call go on. So a mistake shows in one of three ways:

- **Stage 3** stops: the shader is missing an instruction the spec looks for (App A has one such check, App B none).
- **Stage 4** stops: the app ends with an error, or the layer reported something and the run fails on the count of
  errors.
- **Stage 5** fails some of the checks of the picture (7 for each app), and names them.

One run, a08, App A without its shadow ray:

@terminal renders/appvariants.out 171-184

Two of them, as `RunApps` captured them:

@image 140-a02-brute-force-on-the-right.png,140-b08-list-is-first-slots.png Left: App A with brute force in the right half too (run a02). Right: App B with the list taken as slots 0 to 47 (run b08): column 2's lamps, put out, light the floor, and column 6's are dark.

Four mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (140), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 140 | next event estimation in the left half too | stage 5, 6 of 7 | the left floor's grain 0.0331 |
| a02 | 140 | brute force in the right half too | stage 5, 2 of 7 | the back wall's grain 0.4180, the floor in front 0.2683 |
| a03 | 140 | the lamp counted twice: a bounce that hits it adds its light on the right too | stage 5, 2 of 7 | the floor in front 0.6031 |
| a04 | 140 | the cosine at the lamp left out | stage 5, 3 of 7 | the floor in front 0.5312 |
| a05 | 140 | `d` where `d^2` belongs | stage 5, 3 of 7 | the floor in front 0.9115 |
| a06 | 140 | the lamp's area left out | stage 5, 2 of 7 | the floor in front white |
| a07 | 140 | the two cosines not checked | stage 5, 6 of 7 | the ceiling in front of the lamp 0.0509 |
| a08 | 129 | no shadow ray | stage 5, 6 of 7 | the blue ball's shadow 0.4025 |
| a09 | 129 | the shadow ray run all the way to the point on the lamp | passes, 7 of 7 | every lit region up to {os|0.0006|0.0023} darker |
| a10 | 129 | the shadow ray run as far as every other ray, 100 | stage 5, 4 of 7 | the right half black |
| a11 | 129 | every ray started at the point itself, not `OffsetRayOrigin`'s | stage 5, 5 of 7 | the ceiling {os|0.0044|0.0126} |
| a12 | 138 | no average: the picture is this frame's estimate | stage 5, 5 of 7 | the ceiling's grain 0.1075 |
| a13 | 138 | every frame weighs one half | stage 5, 5 of 7 | the ceiling's grain 0.0625 |
| a14 | 138 | the key without this frame's bounces | stage 5, 5 of 7 | the ceiling 0.0907 |
| a15 | 138 | the reset ignored | passes, 7 of 7 | every value the same |
| a16 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |
| a17 | 138 | no barrier between one frame's writes of the average and the next frame's reads | passes, 7 of 7 | every value the same, and nothing from the layer |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 137 | the right half's lamps chosen uniformly too | stage 5, 6 of 7 | the right region's grain 0.2052 |
| b02 | 137 | chosen by power, but divided by the uniform chance 1 / count | stage 5, 4 of 7 | the right region 0.9994 |
| b03 | 137 | the running totals not divided by the total | stage 5, 4 of 7 | the right region 0.0121 |
| b04 | 140 | the sample not divided by the lamp's chance | stage 5, 1 of 7 | the left region 0.0111 |
| b05 | 140 | the lamp's area left out | stage 5, 1 of 7 | both regions white |
| b06 | 140 | the cosine at the lamp left out | stage 5, 2 of 7 | the left region 0.6724 |
| b07 | 140 | `d` where `d^2` belongs | stage 5, 4 of 7 | the strip under column 2 0.1651 |
| b08 | 41 | the list taken as slots 0 to 47 | stage 5, 3 of 7 | under column 2 0.3302, under column 6 0.1817 |
| b09 | 41 | a lamp put out gives its slot back but stays in the list | stage 5, 5 of 7 | under column 2 0.3134 |
| b10 | 41 | `EndFrame` never called | stage 4 | `OutOfMemory: the lamp table is full: no slot for lamp 7` |
| b11 | 41 | the table sized for the 48 lamps lit at once | stage 4 | `OutOfMemory: the lamp table is full: no slot for lamp 6` |
| b12 | 41 | a slot given back handed out again at once: 0 frames in flight | passes, 7 of 7 | every value the same |
| b13 | 137 | the left half's lamps chosen by power too | stage 5, 6 of 7 | the left region's grain 0.1084 |
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/140a/Source/` (new) | `main.cpp`, `SmallLamp.hpp`, `SmallLamp.cpp`, `Shaders/box.comp` | 9 to 14 |
| `Apps/140b/Source/` (new) | `main.cpp`, `ManyLamps.hpp`, `ManyLamps.cpp`, `Shaders/lamps.comp` | 15 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant. The set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read
the picture by. App B's README also gives the two structs the shader reads, the lamps and the list.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, as
[Lesson 126](lesson:126)'s apps did, and both draw their random numbers with [Lesson 139](lesson:139)'s PCG, ported to
GLSL.

`RunApps.bat 140` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 140a` runs only App A. Run `RunApps.bat 140a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a device that can trace {quick sim=9}

App A's first form runs, with four options, a device that can build acceleration structures and ask ray queries,
and a frame that clears the whole target to a dark grey until Step 11 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // a dark grey, until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** The constructor declares the options `samples` (2), `bounces` (2), `preview_frames` (4) and `seed`
(140); `Setup` runs one step, `"device"`. Each frame clears `whole` of the target to `grey`, leaves it in
`FinalLayout()`, and submits once.

The options are the README's table. `AddOption` names an option without its dashes, gives it a line of help and the
variable it is read into. The framework parses the command line after the constructor and before `Setup`
([Lesson 37](lesson:37#step-17), Step 17). The checks run with the defaults.

The device is the one Lesson 126's apps made ([Lesson 126](lesson:126#step-8), Step 8):

- a `DeviceFeatureSet` with `ComputeOperations()`, a queue family that can dispatch;
- the extensions `VK_KHR_acceleration_structure` for the structures, `VK_KHR_ray_query` for the queries, and
  `VK_KHR_deferred_host_operations`, which the first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

Drawing, on by default, stays asked for: Step 11's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A device that cannot be made comes back from `Setup` as an error, which
the framework logs before it ends the run with code 1 ([Lesson 37](lesson:37#step-21), Step 21). Lesson 126 measured
the device without `rayQuery`: the layer reports the shader's module and stage 4 stops
([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::SmallLamp`, final, in `Source/SmallLamp.hpp` and `Source/SmallLamp.cpp`, `main.cpp`
only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). The seed's default is not checked:
all 21 seeds tried passed (Step 6). No run here left a transition out, so they are checked only by reading.

**Write** `main.cpp`, `SmallLamp.hpp` and `SmallLamp.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 10 · The box: a square and a ball, eight instances {think sim=10}

`Setup` gains a step `"scene"`: two bottom levels, a square 2 wide facing +y (`Common::MakePlane(2, 1)`) and a ball
of radius 1 (`Common::MakeSphere(1, 64, 32)`), and one top level of eight [[instances]]. They are the five walls,
the lamp and the two balls, each the square or the ball under the transform of the README's table, with its custom
index, 0 to 7. The back wall and the lamp, as their transforms take the square:

```
const glm::mat4 one{1.f};
const float turn = glm::half_pi<float>();                      // a quarter turn
glm::mat4 back = glm::rotate(glm::translate(one, {0.f, 1.f, -1.f}), turn, {1.f, 0.f, 0.f});  // the back wall
glm::vec4 normal = back * glm::vec4{0.f, 1.f, 0.f, 0.f};      // (0, 0, 1): the square's +y turned to +z, into the box
glm::vec4 corner = back * glm::vec4{1.f, 0.f, 1.f, 1.f};      // (1, 0, -1): a corner of the square, on the floor at the back
glm::mat4 lamp = glm::scale(glm::translate(one, {0.f, 1.98f, 0.f}), glm::vec3(0.2f));
glm::vec4 lampCorner = lamp * glm::vec4{1.f, 0.f, 1.f, 1.f};  // (0.2, 1.98, 0.2): the lamp 0.4 wide, 0.02 under the ceiling
```

`glm::rotate(m, angle, axis)` returns `m` times a turn, and `glm::translate` and `glm::scale` the same with a [[move]]
and a scale. A product acts on a point from the right, so the turn written last acts first. The square is turned about
its own centre, then [[moved]] into place. `glm::mat4` keeps its 16 floats column by column, and `AsInstanceDesc` takes
them in that order. `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs them into the record's rows.

**The contract.** `"scene"` builds the two bottom levels and one top level of eight records, the README's table in its
order, each with its custom index, and logs `the box: 8 instances, a lamp 0.4 square at height 1.98, a top level of N
bytes`. A mesh `ValidateTriangles` finds a problem in, or a record `MakeInstance` refuses, ends it with
`InvalidArgument`; a failed build is returned as it was.

Each mesh is built as Lesson 126's App A built its plane and sphere ([Lesson 126](lesson:126#step-9), Step 9):

- its vertices and indices in two `HostBuffer`s with the usages build input, read only, and shader device address;
- a `TriangleMeshDesc` of their addresses, the counts and a stride of 32 bytes, `sizeof(Common::Vertex3D)`;
- `ValidateTriangles`;
- `DescribeTriangles`;
- `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10), which builds it and waits, so the buffers can be
  locals.

The shader learns what a ray met from the committed [[instance]]'s
custom index: each wall's normal and colour, the lamp, a ball's centre.

@byhand
Q: The back wall written `glm::translate(glm::rotate(one, turn, x), {0, 1, -1})`, the turn first in the code. Where is its centre?
A: At (0, 1, 1): the [[move]] is turned too. The wall stands across the box's open front, between the camera and everything else.
Q: The ceiling, half a turn about x. Which way does its normal point?
A: (0, -1, 0): down, into the box, at height 2.
Q: The left wall turned a quarter turn about z the other way, `+turn` where the README has minus. What changes in the picture?
A: Nothing: the square lies in the same plane, x = -1, y from 0 to 2; only its own +y points out of the box. The shader takes each wall's normal from its custom index, not from the triangles, and its rays cull no faces. Worked out by arithmetic; no run here made the change.
Q: The lamp scaled by 0.4, a square 0.8 wide?
A: The scene's lamp no longer matches the shader's, which chooses its points from its own constants (Step 13): the two halves see two lamps. No run here made the change: checked only by reading.
Q: A stride of 12, the size of a position alone?
A: The build reads normals and texture coordinates as positions. No run here measured it; Lesson 115 did: the meshes are splinters ([Lesson 115](lesson:115#step-6), Step 6, its run b12).

**Also required.** The custom indices 0 to 7 in the README's order: floor, ceiling, back, left, right, lamp, white ball,
blue ball. The shader's constants say the same; no run here swaps them, so they are checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `square_`, `ball_` and `scene_`, and the constants
`kFloor` to `kSmallBall`, `kLampHeight` and `kLampSide` in an unnamed namespace.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` gives a pointer to the first of a matrix's 16 floats, in the order glm keeps them.
`std::copy_n(from, n, to)` copies `n` elements from `from` onward to `to`, as a loop of `n` assignments would.
@end

@nudge
Read each product from the right. Which of the turn, the scale and the [[move]] acts on the square first?

@nudge
Both meshes are built the same way. What can one lambda take, so that it serves both?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the box is first built at Step 11.

## Step 11 · The picture, the pipeline, and what each ray meets {think sim=11}

Everything a frame needs, and `Source/Shaders/box.comp` in its first form: each pixel's camera ray, and what it meets
drawn flat in its colour. One pixel, (421, 95), in the right half, worked on the CPU (the plane z = -1 stands in for the
query):

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1: one invocation a pixel
glm::vec2 screen = (glm::vec2{165.f, 95.f} + 0.5f) / 256.f * 2.f - 1.f;   // (0.293, -0.254): pixel (421, 95), 421 mod 256 = 165
glm::vec3 view = glm::normalize(glm::vec3{screen.x * 0.42f, -screen.y * 0.42f, -1.f});  // (0.121, 0.105, -0.987)
float t = (-1.f - 3.5f) / view.z;                                         // 4.559: from kEye's z, 3.5, to the back wall's, -1
glm::vec3 hit = glm::vec3{0.f, 1.f, 3.5f} + t * view;                      // (0.554, 1.480, -1): on the back wall
```

The pixel's x within its half, `x mod 256`, gives both halves one [[view]] of the box: from `kEye`,
(0, 1, 3.5), along -z. The pixel's centre runs from -1 to 1 times `kTanHalf`, 0.42, the tangent of half the angle of
[[view]]. Image rows count down from the top, so y is turned round. `DispatchFor` ([Lesson 55](lesson:55#step-9),
Step 9) rounds the groups of 8 by 8 up, and `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks
them against `QueryComputeLimits`.

**The contract.** `"images"` refuses a width that is not twice the height, and 0 samples or bounces, with
`InvalidArgument`, then makes the picture. `"pipeline"` makes the set (the picture at binding 0, the top level at 2),
the groups, logged, and the pipeline from `Shaders/box.comp` with the 24 bytes of `Push`. Each frame pushes its index,
the seed, the samples, the bounces, a weight of 1 and a reset of 1, dispatches, and blits the picture onto the target.

The picture is the target's size, `R8G8B8A8_UNORM`, storage and transfer-source usage, written in `GENERAL`. A
compute shader writes through a storage image. With `--window`, the target is a swapchain image, made for drawing and
copying only ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes a picture of the app's own, and a blit,
`VK_FILTER_NEAREST`, puts it on the target pixel for pixel. Binding 1 waits for Step 14's average. `Push` is the
README's block, `frame`, `seed`, `samples`, `bounces`, a `float` `weight` and `reset`; the weight and the reset matter
from Step 14.

`box.comp` starts with the README's first lines and constants, but for the average's binding, `kPi` and the lamp's
size, which later steps add. Its `Trace(o, d, tmax, out t)` is the one function every ray of the app will use. It
sends a query from `o` along `d`, opaque, cull mask 0xFF, tMin 0, walked with `rayQueryProceedEXT` until it returns
false ([Lesson 126](lesson:126#step-11), Step 11). Nothing committed gives -1 and `t` = `tmax`; else, the committed
custom index and distance. `Describe(index, p)` turns what was met into a `Surface`: the point, its normal into the
box, its albedo, as the README lists them. `main` traces each pixel's camera ray to 100. The lamp is `kLampLight`, a
[[surface]] its albedo, nothing black, stored with each channel at most 1, alpha 1.

@byhand
Q: Pixel (165, 95), in the left half?
A: The same ray: 165 mod 256 is 165, as 421 mod 256 is. Both halves show the same box.
Q: The target 500 by 250: how many groups?
A: 63 by 32: `DispatchFor` rounds 500 / 8 = 62.5 up. The last column's invocations fall outside the picture and return.
Q: `screen.y` not turned round, `+screen.y`?
A: The ray of pixel (421, 95) leans down and meets the back wall at height 0.520, not 1.480: the picture upside down. No run here made the change.
Q: No `rayQueryProceedEXT`?
A: Stage 3 stops: "Every ray query is walked through the scene" (run a16).
Q: The [[surface]] told by `rayQueryGetIntersectionInstanceIdEXT`, its place in the top level?
A: Nothing changes here: the app adds the eight records in custom-index order, so each place is its custom index. The README asks for the custom index; checked only by reading.

**Also required.** A `static_assert` that `Push` is 24 bytes: the shader reads the block by those offsets.

**Write** the steps `"images"` and `"pipeline"`, `MakeImages()` and `MakePipeline()`, `Push`, the members `picture_`,
`setLayout_`, `sets_`, `set_`, `trace_` and `groups_`, the frame in place of Step 9's clear, and `box.comp`.

@details Need a reminder? static_assert and sizeof
`sizeof(T)` is the bytes a `T` takes, padding included. `static_assert(condition, "message")` stops the build with the
message when the condition is false: it costs nothing at run time.
@end

@nudge
The picture is written by the shader and then read by the blit. Which layout does each need, and in which order?

@nudge
Which of `Trace`'s two answers does `main` need for the camera's ray, and which does it need only to find the point?

@mine

@seen Every stage runs now. Both halves show the same box, flat: the red and green walls, the white floor, ceiling and back wall, the blue ball, the white ball (flat white on the white wall, it cannot be told from it), the lamp white, and black only outside. 2 of 7: "Next event estimation leaves little grain" and "Sixteen frames are averaged" pass by accident, since a flat colour has no grain at all; the floor in front is 0.7490, its albedo.

## Step 12 · Paths, by brute force {think sim=12}

`box.comp` again: both halves become path tracers by brute force, the comparison the next event is measured against.
From where the camera's ray landed, a path: up to `bounces` times a cosine-weighted bounce, and the light it carries
home if a bounce meets the lamp. One path, worked on the CPU:

```
glm::vec3 through{1.f};                                    // at the camera's point: all of what reaches it
through *= glm::vec3{0.75f};                               // 0.75: the first bounce leaves the white floor
through *= glm::vec3{0.75f};                               // 0.5625: the second leaves the white back wall
glm::vec3 added = through * glm::vec3{60.f, 54.f, 45.f};   // (33.75, 30.375, 25.3125): the second bounce's ray meets the lamp from below
uint32_t frameArg = 3u + 65536u * 140u;                    // 9175043: frame 3, seed 140
```

`through` is the path's throughput ([Lesson 134](lesson:134#step-1), Step 1), the share it keeps of light that reaches
it: 1 at the camera's point, times each albedo it leaves. A cosine-weighted bounce has the pdf `cos(theta) / pi`, so
a matte [[surface]]'s `f x cos(theta) / pdf` is `albedo / pi x cos(theta) / (cos(theta) / pi)`: the albedo
([Lesson 135](lesson:135#step-2), Step 2). The direction is a point of the unit disc: the square root of a first
number from its centre, at the angle 2 pi times a second. It is lifted onto the hemisphere about +z, then turned to
stand on the normal by Duff and others' basis, as Lesson 136's App A did ([Lesson 136](lesson:136#step-12),
Step 12). The lamp faces down, so a bounce adds its light only if it meets it from below, the direction's y above 0.

Each pixel draws its own numbers, by Lesson 139's PCG as the README gives it in GLSL. `PixelRng(x, y, width, frame)`
gives the stream of one pixel in one frame ([Lesson 139](lesson:139#step-10), Step 10), with the frame argument the
frame's index plus 65,536 times the seed. Every ray from a [[surface]] starts at `OffsetRayOrigin(p, n)`
([Lesson 129](lesson:129#step-8), Step 8), ported to GLSL as Lesson 132's apps port it
([Lesson 132](lesson:132#step-12), Step 12), with tMin 0.

**The contract.** Each pixel whose camera ray met a [[surface]] averages `samples` paths. Up to `bounces` times: a
direction about the normal from the offset origin, the throughput times the albedo, a ray to 100. Nothing met ends
the path. The lamp met from below adds the throughput times `kLampLight` and ends it. Anything else and the path
goes on from there. A camera ray that meets the lamp is still `kLampLight`.

@byhand
Q: A path leaves the red wall, then the white floor, then meets the lamp from below. What does it add?
A: (33.75, 6.075, 4.05): the throughput (0.75, 0.15, 0.12) times 0.75, times (60, 54, 45).
Q: The numbers 0.25 and 0.5 on the floor, normal (0, 1, 0): the direction?
A: (-0.5, 0.866, 0): 0.5 from the disc's centre at half a turn, lifted by the square root of 0.75.
Q: Why the seed times 65,536, and not plus?
A: With `frame + seed`, seed 1's frame 3 and seed 2's frame 2 share a stream. Times 65,536, two seeds below 65,536 share none within 65,536 frames: seed 1's frame 3 would be seed 0's frame 65,539.
Q: Every ray started at the point itself, not `OffsetRayOrigin`'s?
A: The ceiling, lit only by bounces, finds itself again and comes out {os|0.0044|0.0126}: "The ceiling is lit by the walls, and the preview is thrown away" fails, 5 of 7 (run a11). The floor, on this GPU, mostly escaped: the floor in front {os|0.4872|0.4476, still inside its range}.
Q: A bounce from the ceiling meets the lamp from above, the direction's y below 0?
A: It adds nothing: it met the lamp's unlit back. No run here left the test out: checked only by reading.

**Also required.** The stream passed `inout` to every function that draws from it: passed by value, each call would
draw the same number. No run here made the change; checked only by reading.

**Write** in `box.comp`: `kPi`, `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()` as the README gives them,
`OffsetRayOrigin()`, `AboutNormal()`, `CosineDirection()`, and the paths in `main`.

@details Need a reminder? inout in GLSL
A GLSL parameter marked `inout` is copied in when the function is called and copied back when it returns, so the
function's changes reach the caller's variable, as a C++ reference would. A plain parameter is a copy, and its changes
are lost.
@end

@nudge
What does a path need to carry from one bounce to the next, besides where it stands?

@nudge
Which three things can a bounce's ray meet, and which of them end the path?

@mine

@seen Both halves are brute force now, and one frame of 2 paths a pixel: white dots on black where a bounce happened to meet the lamp, the lamp itself white. 2 of 7, by accident: the back wall's region is mostly black, so its grain is small, and the blue ball's shadow is dark because nearly everything is. The floor in front is 0.0210, the ceiling 0.0138.

## Step 13 · Next event estimation, on the right {think sim=13}

`box.comp` again: the right half's paths add a next event at every point, before its bounce, and its bounces no longer
count the lamp.

**The maths, whole.** Step 2's estimate, at a point p with normal n and albedo, inside the box:

- A point on the lamp, uniform over its square: x and z each `-kLampHalf + 2 kLampHalf u`, a number u of its own for
  each, at `kLampHeight`. Its pdf per unit of area is `1 / kLampArea`.
- The way to it from the offset origin: `toLamp`, its squared length `d2`, its length `d`, its direction `w`.
- The two cosines: `cos(theta) = n . w` at the [[surface]], and `cos(theta') = w.y` at the lamp, whose normal is -y;
  the way back, -w, against it. In Part 1 the lamp was above every point and faced it. Here the ceiling around the
  lamp is above the lamp's face, so `cos(theta')` is below 0 there, and a ball's underside faces away from the lamp,
  so `cos(theta)` is below 0. Either 0 or below: the lamp lights nothing there.
- The pdf per unit of solid angle, `d^2 / (cos(theta') x area)`, and the sample, Step 2's:
  `albedo / pi x kLampLight x cos(theta) x cos(theta') x kLampArea / d^2`.
- The shadow ray, [Lesson 129](lesson:129#step-10)'s (Step 10 there): from the offset origin along `w`, tMax
  `d x (1 - 1e-4)`, just short of the lamp (Step 4). If it meets anything, the sample is 0.
- The path adds the sample times its throughput. On the right its bounce then adds nothing if it meets the lamp
  (Step 2). The left half stays Step 12's.

One next event, worked on the CPU (`kPi` and `kLampLight` as the README gives them; the lamp's area 0.16):

```
glm::vec3 p{0.5f, 0.f, 0.5f}, n{0.f, 1.f, 0.f};                          // a point of the floor, facing up
glm::vec3 onLamp{-0.2f + 0.4f * 0.75f, 1.98f, -0.2f + 0.4f * 0.25f};      // (0.1, 1.98, -0.1): from the numbers 0.75 and 0.25
glm::vec3 toLamp = onLamp - p;                                             // (-0.4, 1.98, -0.6)
float d2 = glm::dot(toLamp, toLamp);                                       // 4.4404
float d = std::sqrt(d2);                                                   // 2.107
glm::vec3 w = toLamp / d;                                                  // (-0.190, 0.940, -0.285)
float cosTheta = glm::dot(n, w);                                           // 0.940: at the floor
float cosLamp = w.y;                                                       // 0.940: at the lamp, whose normal is -y
float tmax = d * (1.f - 1e-4f);                                            // 2.1070: the shadow ray stops 0.0002 short
glm::vec3 sample = 0.75f / kPi * kLampLight * cosTheta * cosLamp * 0.16f / d2;  // (0.456, 0.410, 0.342)
```

The trace starts at the point itself; `OffsetRayOrigin` lifts this point by 0.0000153, which changes no digit shown.

@question 0.585 0.001
**Under the lamp.** The floor point (0, 0, 0), the point on the lamp its centre, (0, 1.98, 0). The sample's red?
@hint
Both cosines are 1 and `d` is 1.98.
@worked
0.75 / pi x 60 x 1 x 1 x 0.16 / 1.98^2 = 0.2387 x 60 x 0.16 / 3.9204 = 0.585.
@end

@question 24.5 0.01
**The pdf there.** The same point and lamp point: the pdf per unit of solid angle?
@hint
`d^2 / (cos(theta') x area)`.
@worked
3.9204 / (1 x 0.16) = 24.5. Its inverse, 0.041, is about the solid angle the lamp covers from there.
@end

@question -0.050 0.001
**The ceiling in front of the lamp.** The point (0, 2, 0.5), facing down; its offset origin is 0.0000305 lower; the
point on the lamp (0, 1.98, 0.1). `cos(theta')`?
@hint
`w.y`: how far down the way to the lamp goes, over its length.
@worked
`toLamp` is (0, -0.020, -0.4), its length 0.400: `w.y` = -0.020 / 0.400 = -0.050. Below 0: the point is above the
lamp's face, and the lamp lights nothing there.
@end

@question 2.107 0.001
**d for d squared.** The trace's sample divided by `d` where `d2` belongs: by what factor too bright?
@hint
Dividing by d^2 and by d differ by one factor of d.
@worked
`d`, 2.107: (0.960, 0.864, 0.720). Every lamp point further than 1 away counts too much.
@end

**Write** in `box.comp`: `kLampHalf`, `kLampHeight` and `kLampArea` as the README gives them; `LampSeen()`, given a
`Surface` and the stream, the next event's sample. In `main`: `nee` when the pixel's x is at least half the width,
the next event added on the right before each bounce, and the lamp met by a bounce counted on the left only. Its edge
cases: either cosine 0 or below gives 0; the shadow ray from the offset origin, not the point, and its `tmax` short of
`d`, not 100. `LampSeen` draws two numbers, so it takes the stream `inout`.

@byhand
Q: Next event estimation in the left half too?
A: The left floor's grain falls to 0.0331: "Brute force finds the lamp only by chance" fails, 6 of 7 (run a01).
Q: Brute force in the right half too?
A: The back wall's grain is 0.4180 where the next event leaves 0.1459, and the floor in front, its bright pixels clipped at 1, 0.2683 against 0.4673: 2 of 7 (run a02, pictured in Step 7).
Q: The lamp counted twice: a bounce that meets it adds its light on the right too?
A: The floor in front 0.6031: "The floor in front is lit by next event estimation", 0.43 to 0.51, fails, 2 of 7 (run a03).
Q: The cosine at the lamp left out? `d` for `d^2`? The area left out?
A: The floor in front 0.5312, 3 of 7 (run a04); 0.9115, 3 of 7 (run a05); white, 2 of 7 (run a06). The cosine at the lamp matters least on the floor below it, where it is near 1.
Q: The two cosines not checked?
A: The ceiling in front of the lamp, above its face, gets negative light from it: 0.0509 where it should be 0.1504. "Only points the lamp faces are lit by it" fails, 6 of 7 (run a07).
Q: No shadow ray?
A: The blue ball's shadow is gone: 0.4025 (run a08, in Step 7).
Q: The shadow ray's `tmax` 100, as every other ray's?
A: Every shadow ray meets the lamp: the right half black, 4 of 7 (run a10).
Q: The shadow ray run all the way to `d`?
A: All five stages pass: a few rays found the lamp on this GPU, and every lit region came out up to {os|0.0006|0.0023} darker (run a09), where Part 1's half lost {os|9%|13%} (Step 4). How many find it is the GPU's rounding, so the rule stands, checked only by reading.

@nudge
The lamp's normal is -y. Which component of `w` is then the cosine at the lamp, and what sign must it have?

@nudge
On the right, a bounce that meets the lamp still ends the path. What does it add, and why?

@mine

@seen The right half is the room: lit walls and floor, red and green light on the balls and the floor beside the walls, the balls' shadows, and grain, one frame of 2 paths a pixel. The left half is still white dots. 5 of 7: the left floor's grain is 0.1611, one frame's few dots, and the ceiling's grain 0.1075; Step 14 averages the frames.

## Step 14 · The average, and the preview thrown away {think sim=14}

The frames are averaged in a 32-bit float image, by [Lesson 138](lesson:138#step-1)'s running average (Step 1 there):
each frame [[moves]] the average towards its estimate by its share, `average + (estimate - average) x weight`. The
weight comes from your framework's `NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8), which also says
when to start over. The first frames, worked on the CPU:

```
PathTracing::AccumulationState accumulated;                                  // nothing averaged yet
PathTracing::AccumulationKey asked;                                          // what the picture is
asked.extent = {512u, 256u};                                                 // the target's size
asked.maxBounces = 1u;                                                       // a preview frame: 1 bounce
PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);  // reset, weight 1
step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);           // no reset, weight 0.5: 2 samples of 4
asked.maxBounces = 2u;                                                       // the full paths
step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);           // reset: the key changed; weight 1
```

The key says what the picture is. The preview frames, those before `--preview_frames`, trace 1 bounce: direct light
only, a darker picture, not a noisier one. When the full paths start, the bounces in the key change,
`AccumulationStillValid` says no ([Lesson 138](lesson:138#step-8), Step 8), and the average starts over. The ceiling,
lit only by bounced light, is black in the preview: kept in the average, it would stay a quarter too dark.

Every frame reads what the frame before wrote. Frame 0 takes the average from `UNDEFINED`, whatever it held; every
later frame needs a barrier from the compute shader's storage writes to its storage reads and writes,
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25). The first frame of an average replaces it: the
weight is then 1, but `before + (estimate - before) x 1` is the estimate only when `before` is a small finite number.

**The contract.** `"images"` also makes the average, the target's size, `R32G32B32A32_SFLOAT`, storage, at binding 1.
Each frame's bounces are 1 before `--preview_frames` and `--bounces` after. Its key, of the target's extent and those
bounces, gives the push's weight and reset. A reset is logged as `frame K: the average starts over, B bounce(s)`.
`box.comp` stores the average, the estimate on a reset, and the average, clamped, in the picture.

@byhand
Q: A run of 16 frames, 4 of preview: the weight of frame 15?
A: 1/12: the average started over at frame 4, so frame 15 brings 2 samples of the 24 since.
Q: The key's bounces always `bounces_`, never this frame's?
A: The average never starts over: the 4 black preview frames stay in the ceiling's average, 0.0907, three quarters of 0.1209. "The ceiling is lit by the walls, and the preview is thrown away" fails, 5 of 7 (run a14).
Q: No average: the picture is this frame's estimate? Every frame weighing one half?
A: The ceiling's grain 0.1075, three times the averaged 0.0343 (run a12); 0.0625 (run a13). "Sixteen frames are averaged" fails, 5 of 7.
Q: The reset ignored: the average read and [[moved]] by the weight 1, as on any other frame?
A: All five stages pass, every value the same (run a15): the fresh image held small finite numbers here. From `UNDEFINED` it may hold anything: `before` 1e8 rounds the estimate 0.5 away to 0, and a NaN stays NaN. Checked only by reading.
Q: No barrier between one frame's writes and the next frame's reads?
A: All five stages pass, every value the same. The layer, 1.4.357, logged nothing, with the synchronization checks your framework turns on by default (`--sync_validation`, [Lesson 37](lesson:37#step-14), Step 14). Run a17's block in `renders/appvariants.out` holds no ERROR or WARNING line, as b10's holds its error. The layer is silent because the framework waits for each frame's fence before the next frame begins ([Lesson 37](lesson:37#step-19), Step 19), so no two frames' work overlap. Checked only by reading.

**Also required.** The average in 32-bit floats: an 8-bit history stops getting better and drifts
([Lesson 138](lesson:138#step-5), Step 5). The key's camera and scene version stay at their defaults: nothing here
[[moves]].

**Write** the average, `average_` and `accumulated_`; binding 1 in the set; the bounces, the key, the push and the
barrier in `ExecuteIteration`; and in `box.comp` the binding of `average` and the running average.

@nudge
Which of the two, the option `bounces_` or this frame's bounces, says what this frame's picture is?

@nudge
On frame 0 there is no earlier write to wait for. What does the average need instead?

@mine

@seen All five stages pass, 7 of 7: App A is done. The left half is speckled after 16 frames, the right half smooth.

## Step 15 · App B: the app, and a device that can trace {quick sim=15}

App B's first form: App A's three files as they stood after Step 9, the class `ManyLamps`, two options, `samples`
(64, lamps chosen a pixel) and `seed` (140), and the same clear to `grey`.

**The contract.** `Setup` runs App A's `"device"`. Each frame clears the whole target to `grey`, leaves it in
`FinalLayout()`, and submits once.

App B asks ray queries for its camera rays and shadow rays, so it needs the same device; its blit, the same queue that
can draw.

**Also required.** The class `Apps::ManyLamps`, final, in `Source/ManyLamps.hpp` and `Source/ManyLamps.cpp`,
`main.cpp` only running it. All 21 seeds tried passed (Step 6).

**Write** `main.cpp`, `ManyLamps.hpp` and `ManyLamps.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/lamps.comp`, which Step 16 writes.

## Step 16 · The floor, three balls, and the view from above {think sim=16}

`BuildScene`, `MakeBuffers` (for now only the picture), `MakePipeline` and `Shaders/lamps.comp` in its first form: each
pixel looks straight down at its point of the floor and draws what it meets flat. One pixel, worked on the CPU:

```
glm::vec2 at = ((glm::vec2{80.f, 128.f} + 0.5f) / 256.f * 2.f - 1.f) * 2.f;  // (-0.742, 0.008): pixel (80, 128), under column 2
glm::vec3 eye{at.x, 5.f, at.y};                                            // 5 above that point of the floor
float pixelWidth = 4.f / 256.f;                                            // 0.015625: the floor one pixel covers
```

Each half sees x and z from -2 to 2 (`kHalfView`), so the columns of lamps, 0.5 apart, are 32 pixels apart. The
checks' regions are places on the floor: the strips under columns 2 and 6, and the floor near the bright lamp of
fixture 45. The lamps are not in the scene: no ray of this app needs to meet one. The camera looks down on them from
above, where they are unlit, and the shadow rays stop short of them; a lamp in the scene would stand in the way of
other lamps' shadow rays.

**The contract.** `"scene"` builds the floor, `MakePlane(8, 1)`, custom index 0, and the ball, `MakeSphere(1, 48, 24)`,
scaled to 0.2 at the README's three places, custom indices 1 to 3. `"buffers"` checks the size and samples as App A
and makes the picture. `"pipeline"` makes the set (the picture at 0, the scene at 1), the groups and the pipeline with
the 20 bytes of `Push`. Each frame pushes its index, the seed, the samples, a count of 0 and a total of 0, dispatches
and blits.

`lamps.comp` starts with the README's first lines and constants, but for the struct `Lamp`, the table, the list and
`kPi`, and has App A's `Trace`. Its `main`: `at`, then a ray from (at.x, 5, at.y) straight down, tMax 10. Nothing met
gives black; else the point, its normal (+y for the floor, from `kBalls[index - 1]` for a ball) and its
albedo, stored flat for now.

@byhand
Q: Column 6's centre line, x = 1.25: which edge between pixels of the left half lies under it?
A: The edge between 207 and 208: (1.25 / 2 + 1) / 2 x 256 = 208. In the right half, the edge between 463 and 464; the check's strip, 454 to 474, is round it.
Q: Ball 1, at (-1, 0.2, 0.5): where in the left half is its top?
A: Where four pixels meet, 63 and 64 across, 159 and 160 down. For x, (-1 / 2 + 1) / 2 x 256 = 64 and for y, (0.5 / 2 + 1) / 2 x 256 = 160, each the edge between two pixels.
Q: The lamps added to the scene?
A: Each camera ray would meet a lamp's unlit back, and each lamp would block other lamps' shadow rays: a different picture from the one the checks were measured on. No run here made the change: checked only by reading.

**Also required.** A `static_assert` that `Push` is 20 bytes; `kBalls` in the app as in the shader.

**Write** the steps `"scene"`, `"buffers"` and `"pipeline"` with their functions, `Push`, the members, the frame in
place of Step 15's clear, and `lamps.comp`.

@nudge
The ray goes straight down. What is the hit point, given `eye` and `t`?

@nudge
Step 10's two lambdas and Step 11's set and blit: which of them change, and how?

@mine

@seen Every stage runs now. Both halves show the grey floor and the three white balls from above, flat. 1 of 7: "Lamps chosen by power leave less grain" passes by accident, since a flat colour has none.

## Step 17 · The lamps' table: slots handed out and taken back {think sim=17}

The lamps, and the table the shader reads them from, by [Lesson 41](lesson:41#step-1)'s idea (Step 1 there). The
shader reads a lamp by its **slot** in one table, bound once, and a list tells it which slots hold the lamps lit now.
Lesson 41's `BindlessIndexAllocator` decides the slots
([Lesson 41](lesson:41#step-2), Step 2; the three functions are its Steps 9 to 11):

- `Acquire` gives a free slot, or nothing when there is none.
- `Release` gives one back, and says false if it was not handed out.
- `EndFrame`, once a frame after its last `Release`, lets a slot given back be handed out again once the frames in
  flight have passed.

The first two frames, worked on the CPU:

```
Descriptors::BindlessIndexAllocator slots{56u, 1u};      // 56 slots; one given back waits 1 frame
std::vector<uint32_t> held;
for (uint32_t i = 0u; i < 48u; ++i)
    held.push_back(*slots.Acquire());                    // frame 0: columns 0 to 5 hold slots 0 to 47
slots.EndFrame();
uint32_t givenBack = 0u;
for (uint32_t i = 0u; i < 8u; ++i)
    givenBack += slots.Release(held[i]) ? 1u : 0u;       // frame 1: column 0 out, its 8 slots given back
std::optional<uint32_t> next = slots.Acquire();          // 48: column 6's first lamp, a slot never used
uint32_t waiting = slots.Pending();                      // 8: slots 0 to 7 wait until frame 1 ends
```

Your framework keeps one frame in flight ([Lesson 37](lesson:37#step-19), Step 19), so the allocator is told 1. The
table holds the lamps lit plus those changed in a frame times 1: 48 + 8 = 56 ([Lesson 41](lesson:41#step-5), Step 5).
The schedule: frame 0 lights columns 0 to 5; every later frame k puts out column `(k - 1) mod 8`, then lights column
`(k + 5) mod 8`.

@figure slots

**The contract.** `slots_` is `BindlessIndexAllocator(kLit + kChanged x 1, 1)`. `LightColumn` gives each of a column's
8 lamps a slot and writes the README's lamp into the table there. `DarkenColumn` gives each slot back. `WriteList`
writes every lit fixture's slot, in order, and the running total of their weights over the total. Each frame follows
the schedule, writes the list, logs `frame K: 48 lamps lit, P slots waiting`, pushes the count and the total, and after
its `Submit` calls `EndFrame`.

A lamp with no slot to take ends the frame with `OutOfMemory`, `the lamp table is full: no slot for lamp F`; a slot
`Release` refuses, with `InvalidArgument`. The table, `slots_.Capacity()` zeroed `Lamp`s, and the list, one
`LightList`, are host buffers with storage usage, at bindings 2 and 3, logged as `a lamp table of 56 slots for 48
lamps lit and 8 changed a frame`. The CPU writes both through their mappings, so it flushes them
([Lesson 16](lesson:16#step-13), Step 13). A lamp put out leaves its bytes in its slot. Nothing reads them, since the
list no longer names the slot. `lamps.comp` reads the table and the list. A pixel right under a lit lamp's square
shows the lamp's light over its largest channel.

@byhand
Q: Frame 2 puts out column 1 and lights column 7. Which slots does column 7 take?
A: 0 to 7: column 0's, given back in frame 1 and free since frame 1's `EndFrame`. Frame 3's column 0 takes 8 to 15.
Q: The table sized for the 48 lamps lit at once?
A: Frame 1 finds no slot for lamp 6, column 6's first: `OutOfMemory`, and stage 4 stops (run b11).
Q: `EndFrame` never called?
A: No slot given back is handed out again: frame 1 takes 48 to 55, the last never used, and frame 2 finds no slot for lamp 7 (run b10).
Q: The list taken as slots 0 to 47?
A: On the last frame it names slots 16 to 23, column 2's, put out, and leaves out 48 to 55, column 6's. The strip under column 2 comes out 0.3302, under column 6 0.1817. "The lamps put out are out" and "The lamps lit in recycled slots shine" fail, 3 of 7 (run b08, pictured in Step 7).
Q: A lamp put out gives its slot back but stays in the list?
A: Column 2 still shines: 0.3134, 5 of 7 (run b09).
Q: 0 frames in flight: a slot given back handed out again at once?
A: All five stages pass, every value the same (run b12): this framework waits for every frame, so no frame still reads a slot handed out again. With frames overlapping, Lesson 41, Step 3 measured frames drawing the next frame's texture; checked here only by reading.

**Also required.** `static_assert`s that `Lamp` is 32 bytes and `LightList` 512, the sizes of the README's structs.
The flush: this GPU's host memory is coherent, so nothing here shows a missing flush; checked only by reading.

**Write** `kFixtures`, `kLit`, `kChanged` and `kNone`, `Lamp`, `LightList`, `FixtureLamp()`, `LightColumn()`,
`DarkenColumn()` and `WriteList()`, and the members `table_`, `list_`, `slots_` and `slotOf_`. Add the buffers in
`"buffers"`, bindings 2 and 3, the frame's schedule, and in `lamps.comp` the table, the list and the lamps drawn.

@details Need a reminder? std::optional
`std::optional<uint32_t>` holds a `uint32_t` or nothing. It converts to `true` when it holds one, and `*opt` reads the
value; reading an empty one is undefined, so test it first.
@end

@nudge
A lamp's slot is whatever `Acquire` gave it. Where must the app keep it, so that the list and `DarkenColumn` can
find it?

@nudge
`EndFrame` lets the slots given back this frame start their wait. Before or after this frame's last `Release` must
it run?

@mine

@seen The lamps appear over the flat floor: 48 small squares in their colours, columns 1 and 2 empty, put out in frames 2 and 3. The finished app's log says 48 lamps lit and 8 slots waiting from frame 1 on (`renders/reference-b.log`). Still 1 of 7: the floor is not lit yet.

## Step 18 · One lamp a sample, chosen uniformly {think sim=18}

`lamps.comp`: each pixel's light by next event estimation, one lamp a sample, in both halves.

**The maths, whole.** The light at a point is the sum over the lit lamps of App A's next event, one lamp each. A
sample that chooses one lamp, with the chance `p`, and divides its next event by `p` averages that sum: each lamp's
term comes up `p` of the time and counts `1 / p` times over.

- Uniformly, `p` is `1 / count`: the entry `min(floor(u x count), count - 1)` of the list, for a number u from 0 to
  just under 1. The `min` keeps a u that rounds up to 1 inside the list.
- The lamp is `table.lamp[list.slot[entry]]`. Inside it, a point uniform over its square: x and z each the centre's
  plus `(2u - 1) x halfSide`, a number u of its own for each. The pdf is `1 / area`, with `area` four times the half
  side squared, 0.01 for every lamp here.
- The next event, as Step 13: from `OffsetRayOrigin(p, n)`, `d`, `w`, the two cosines (nothing if either is 0 or
  below), the shadow ray to `d x (1 - 1e-4)`, and `albedo / pi x light x cos(theta) x cos(theta') x area / d^2`, now
  over the chance as well.
- The pixel is the sum over `samples`, divided by `samples`, each channel at most 1.

@figure choose

One sample, worked on the CPU, at the point under pixel (148, 192), in the region near the bright lamp of fixture 45,
on the last frame. Lamp 45's light, (120, 90, 54), is from the README's formula:

```
uint32_t count = 48u;                                                  // lamps in the list
float u = 0.7f;                                                        // the sample's first number
uint32_t entry = std::min(uint32_t(u * float(count)), count - 1u);     // 33: lamp 45, in the last frame's list
float chance = 1.f / float(count);                                     // 0.0208: 1 in 48
glm::vec3 p{0.3203125f, 0.f, 1.0078125f};                              // pixel (148, 192)'s point of the floor
glm::vec3 onLamp{0.75f, 0.55f, 0.75f};                                 // lamp 45's centre: from the numbers 0.5 and 0.5
glm::vec3 toLamp = onLamp - p;                                         // (0.430, 0.55, -0.258)
float d2 = glm::dot(toLamp, toLamp);                                   // 0.5536
float cosBoth = toLamp.y / std::sqrt(d2);                              // 0.739: the floor's cosine and the lamp's, alike here
glm::vec3 sample = 0.6f / kPi * glm::vec3{120.f, 90.f, 54.f} * cosBoth * cosBoth * 0.01f / d2;  // (0.226, 0.170, 0.102)
glm::vec3 counted = sample / chance;                                   // (10.86, 8.14, 4.89): 48 times over
```

@question 47 0
**The last entry.** u = 0.99999994, the largest float below 1, with 48 lamps: which entry?
@hint
`floor(u x count)`, then the `min`.
@worked
u x 48 is 47.9999971, which a float holds as 47.9999962: its floor is 47, the last lamp. A GPU that rounded the
product up to 48 would name an entry past the list; the `min` makes it 47 either way.
@end

@question 0.01 0
**The area.** A lamp of half side 0.05: its area?
@hint
Four times the half side squared.
@worked
4 x 0.0025 = 0.01. Left out, every sample is 100 times too large.
@end

@question 10.86 0.01
**One sample, counted.** The trace's sample from lamp 45, divided by the uniform chance: its red?
@hint
0.226 over 1 / 48.
@worked
0.2262 x 48 = 10.86. A pixel near the bright lamp gets this 1 time in 48 and little the other 47: the grain that Step 19
takes away.
@end

**Write** in `lamps.comp`: `kPi`, Lesson 139's PCG and `OffsetRayOrigin()` as in App A, and `Choose()`. Given a
number and an `out` chance, it gives the slot of the entry chosen uniformly. In `main`, the samples, in place of
Step 16's flat colour.
Its edge cases: the `min` on the entry; a sample whose cosines or shadow ray give nothing goes on to the next
(`continue`); every sample divided by its own lamp's chance.

@byhand
Q: The sample not divided by the lamp's chance?
A: Every sample 48 times too small: the left region 0.0111 where it should be 0.5215. "Each lamp's light is weighed by its area and its cosines" fails, 1 of 7 (run b04).
Q: The area left out? The cosine at the lamp left out?
A: Both regions white, 1 of 7 (run b05); the left region 0.6724, 2 of 7 (run b06).
Q: `d` where `d^2` belongs?
A: Lamps further away count too much: the strip under the dark column 2, lit only by them, comes out 0.1651, and "Light falls off with the distance squared" fails, 4 of 7 (run b07).

@nudge
App A's `LampSeen` is most of the loop. Which of its numbers now come from the table, and what is new at its end?

@nudge
`Choose` gives a slot, not an entry. Where does the shader find the lamp's centre and light from it?

@mine

@seen Both halves are lit by the lamps, one chosen uniformly a sample: pools of coloured light, the brightest round the bright lamps, the balls' shadows, and the dark band under columns 1 and 2. 6 of 7: near the bright lamp of fixture 45 the right half's grain is 0.2052, about as grainy as the left half's region, 0.2243 (run b01 is this state: `renders/appvariants.out`), until Step 19.

## Step 19 · Lamps chosen by their power, on the right {think sim=19}

`lamps.comp`: the right half chooses its lamps in proportion to their power, as [Lesson 137](lesson:137#step-17) drew
a texel in proportion to its light (Step 17 there).

**The maths, whole.** Each lamp's **weight** is its power as the choice weighs it: its brightness,
`0.2126 r + 0.7152 g + 0.0722 b` of its light, times its area. The CPU writes, each frame, the running total of the
lit lamps' weights over their total, `cdf`, ending at exactly 1, and the total itself as `push.total` (Step 17).

- A number u from 0 to just under 1 falls in one step of the running total: the first entry whose `cdf` is above u.
  That entry's lamp is chosen, and the step's width, its weight over the total, is its chance.
- The first entry above u is found by a binary search. `lo` starts at 0, `hi` at the last entry. While `lo` is
  below `hi`, `mid` is their mean rounded down. If u is below `cdf[mid]`, `hi` becomes `mid`, else `lo` becomes
  `mid + 1`. Each pass
  halves the range, so 48 entries take at most 6.
- Divided by its own chance, a bright lamp, chosen often, counts little each time; a dim one, chosen rarely, much. Every
  lamp's term is still averaged once over: the two halves agree on the mean, and differ in grain.

The search, worked on the CPU, on a list of four:

```
float weight[4] = {1.f, 2.f, 6.f, 1.f};    // four lamps' weights, total 10
float cdf[4] = {0.1f, 0.3f, 0.9f, 1.f};    // their running total over the total
float u = 0.35f;                           // the sample's first number
uint32_t lo = 0u, hi = 3u;                 // the whole list
while (lo < hi)
{
    uint32_t mid = (lo + hi) / 2u;         // 1, then 2
    if (u < cdf[mid])
        hi = mid;                          // 0.35 < 0.9: hi 2
    else
        lo = mid + 1u;                     // 0.35 >= 0.3: lo 2
}
float chance = weight[lo] / 10.f;          // 0.6: the third lamp, its weight over the total
```

@question 2 0
**Exactly on a step.** The same list, u = 0.3. Which entry?
@hint
The first entry whose `cdf` is above u: is 0.3 above 0.3?
@worked
Entry 2: `cdf[1]` is 0.3, not above it. Entry 1 covers u from 0.1 up to just under 0.3, its width 0.2, its chance.
@end

@question 0.1137 0.0001
**The bright lamp's chance.** On the last frame, lamp 45's weight is 0.938 and the total 8.25. Its chance by power?
@hint
Its weight over the total.
@worked
0.938 / 8.25 = 0.1137: about 5 times 1 / 48. In the list it is entry 33, its step from 0.6094 to 0.7231: u = 0.7
chooses it by power too.
@end

@question 1.99 0.01
**The same sample, by power.** Step 18's sample from lamp 45, red 0.226, divided by that chance?
@hint
0.2262 over 0.1137.
@worked
1.99, where uniformly it was 10.86: a pixel near the bright lamp gets about this much often, not ten times it rarely.
@end

@question 6 0
**The search's passes.** At most how many passes for the 48 entries?
@hint
Each pass at least halves the entries left; how many halvings bring 48 to 1?
@worked
6: 48, 24, 12, 6, 3, 2, 1. Some numbers take 5.
@end

**Write** in `lamps.comp`: `Choose()`, given whether to choose by power, uniformly as before or by the search, the
chance the lamp's `weight` over `push.total`. In `main`, `byPower` when the pixel's x is at least half the width.
Its edge cases: the chance read from the table's lamp at the slot of entry `lo`, and u exactly on a step goes to the
next entry. The last `cdf` is 1, so every u below 1 finds an entry.

@byhand
Q: The right half's lamps chosen uniformly too?
A: Its grain 0.2052: "Lamps chosen by power leave less grain" fails, 6 of 7 (run b01).
Q: Chosen by power, but divided by `1 / count`?
A: The bright lamp, chosen far more often than 1 time in 48, counts each time as if it were that rare: the region near it 0.9994, nearly white, 4 of 7 (run b02).
Q: The running totals not divided by the total?
A: They end at 8.25, and every u below 1 falls in one of the first five entries: fixtures 0, 3, 4, 5 and 6 of row 0, far from the region. The region comes out 0.0121, 4 of 7 (run b03).
Q: The left half's lamps chosen by power too?
A: Its grain 0.1084: "Lamps chosen uniformly leave more grain" fails, 6 of 7 (run b13).

@nudge
At the end of the search `lo` and `hi` are equal. Which of the two `cdf` comparisons sent each pass there?

@nudge
The chance by power is not `1 / count`. Which two numbers, one from the table and one from the push, make it?

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The right half's grain near the bright lamp is 0.0992, the left's 0.2243.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 140
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours, on lavapipe. Every picture check is a range that held for 21 seeds
(Step 6); no run here used another GPU, whose arithmetic and rounding should stay inside them.

Then play: App A with `--frames 256`, or `--preview_frames 0`; App B with `--samples 8` or `--samples 512`, or with
`--frames 9`, by which every column has been out once.

@box At work
Production path tracers do next event estimation at every bounce, usually for one light chosen at random from
many, as App B does, often by power and nearness together. Where the lamp is large or the [[surface]] glossy, BRDF
sampling can be the better of the two, and renderers then weigh both together: multiple importance sampling,
Lesson 141. With thousands of lights, choosing one well becomes the problem itself: ReSTIR, Lesson 146.
@end

# Where this shows up next

- [Lesson 141](lesson:141) is multiple importance sampling: next event estimation and BRDF sampling weighed together.
- [Lesson 146](lesson:146) is ReSTIR for direct light: choosing among thousands of lights by reusing good choices.
