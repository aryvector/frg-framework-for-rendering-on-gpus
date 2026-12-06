lesson: 140
title: Next event estimation
emoji: 💡
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 139, about ten minutes. A colleague's float in [0, 1) comes out exactly 1.0 for the three bit
patterns it tries from 0xFFFFFF80 up, and its bin is one past the end. Before you open a hint, say how many bits a float holds exactly.

@fixit 139a

# Before you start

@outcome
A path that waits to hit a small lamp by chance rarely does. **Next event estimation** turns it round: at every point of
a path, choose a point on the lamp, ask with a **shadow ray** whether it can be seen, and weigh it by maths day
[M21](maths:21)'s change of measure. Measured first, on the course's GPU, with a program in plain Vulkan: a floor under
a small lamp, 21 times closer to the exact values than **BRDF sampling** for the same 16 samples. Then two apps of
yours on your framework, checked by `RunApps`. App A is a Cornell box with a small lamp in its ceiling, path traced
twice side by side and averaged over frames: speckled white dots by brute force on the left, a smooth room by next event
estimation on the right. App B hangs 64 little coloured lamps over a floor, 48 lit at a time and changing every frame,
kept in a table of recycled slots; each sample chooses one lamp, uniformly on the left and by its power on the right.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A small lamp {background}

This part measures the idea on the simplest scene there is, with a program in plain Vulkan (`renders/measure140.cpp`),
before your two apps take it into a box and under many lamps. The floor is matte, albedo 0.5, and the only light is a square lamp, side 0.5, emission 8, at height 1 and facing down.
The camera looks straight down at x and z from -1 to 1, from a height of 0.5, below the lamp; each half of the 256 by
128 image shows that same square of floor. One more thing is in the scene, for the shadow rays: a small **plate** at
height 0.51, x and z from 0.34 to 0.62, between the floor's corner at (1, 1) and the lamp. The cameras start below it and
look down, so it never shows; only its shadow does, black around the corner at (0.98, 0.98).

@figure scene

The light a floor point sends up is `albedo x emission x F`, where `F` is the **form factor**: the share of a
cosine-weighted hemisphere the lamp covers, seen from that point. It has an exact formula for a point and a rectangle,
so every pixel's exact value is known: 0.294 at pixel (64, 64), half a pixel from the point under the lamp's centre, 0.040 at pixel (2, 2), and 0.037 in
the corners, pixel (0, 0) among them (without the plate).
Where the plate hides part of the lamp, the exact value is that less the part hidden, summed over the lamp
(`renders/measure140.cpp`; `renders/make.out`, lines 11 and 12): 0 in its full shadow, nine pixels at a half's corner
nearest the plate, (126, 126) among them, and darker by more than one step of 8-bit colour in 1,190 pixels; 0.1345 averaged over
a half. The two pixels measured below, (64, 64) and (2, 2) of a half, under
the lamp and near the opposite corner, are out of its shadow.

**BRDF sampling** draws each direction from the BRDF's own shape, as Lesson 137 drew from its glossy lobe; a matte
BRDF's shape is the cosine, so here that is a cosine-weighted bounce, Lesson 134's, and it adds the lamp's light only if
the bounce hits the lamp. The chance that it does is `F` itself: 7.3% under the lamp's centre, 1.0% at (2, 2). A hit brings back
`f x L_e x cos(theta) / pdf`, which for cosine-weighted directions is `albedo x emission`, 4; a miss brings back 0. The
average is right, but it is made of a few 4s among many 0s.

## Step 2 · Choosing a point on the lamp {background}

Next event estimation turns it round: instead of hoping a direction finds the lamp, choose a point on the lamp, uniform
over its area, and look at it.

- **The pdf**: a point uniform over the lamp has `p_A = 1 / area` per unit of area. The estimate needs a pdf per unit of
  solid angle, and maths day [M21](maths:21) converts one into the other: `p_omega = p_A x d^2 / cos(theta')`, `d` the
  distance to the point and `theta'` the angle at the lamp between its normal and the way back to the floor.
- **The sample**: `f x L_e x cos(theta) / p_omega`, which is `f x L_e x cos(theta) x cos(theta') x area / d^2`.
- **The shadow ray**: the lamp counts only if nothing is in the way, so a ray query from the floor point towards the
  lamp point, stopped just short of it.
- **Not twice**: the next event has counted all the light the lamp sends to this point. If the path goes on and its
  bounce hits the lamp, that bounce adds nothing.

@figure samples

Worked out from the formulas (`renders/measure140.cpp` sums them over the lamp; lines 3 to 10 of `renders/make.out`),
under the lamp's centre one sample of BRDF sampling spreads by 1.04 and one of next event estimation by 0.0146, 71 times
less: every sample lands on the lamp, and only `d` and the two cosines vary, from 0.252 at the lamp's corners to 0.318 at
its centre. At (2, 2) it is 35 times less:

@terminal renders/make.out 3-10

@figure twice

## Step 3 · Measured: the two halves, and other random numbers {background}

Part 1's shader, `renders/shaders/shader.comp`: one bounce, 256 by 128, 16 samples a pixel and
then 256; each half's mean and spread taken as `RunApps`' checks take a region's, and each half against the exact values,
pixel by pixel (`renders/measure140.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-2

@terminal renders/make.out 11-26

@image 140-given.png,140-many.png Left: 16 samples a pixel, as Part 1's shader writes it. Right: 256 samples a pixel. In each, BRDF sampling on the left, next event estimation on the right.

Both halves averaged close to the exact 0.1345: 0.1368 and 0.1345. But at 16 samples the left half was off the exact values by
0.180 a pixel (root mean square), with 66 pixels white, where four or more of the 16 bounces hit; the pixel right under
the lamp, (64, 64), came out 0, as happens there 29.5% of the time (`renders/make.out`, line 8): 16 bounces and none hit. The right half was off by 0.0084,
21 times closer, and its pixel under the lamp, (192, 64), was 74, against the exact 74.9; in the plate's full shadow,
(254, 126), it was 0, as it must be. With 256 samples the left half was still off by 0.0454, five times further than
the right half at 16.

The validation layer, 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), reported nothing in any run: the
program's own messenger listens to its errors, core checks only (no synchronization validation), and lets every call go
on, so a report would have shown under the case it came from. The right half's spread, 0.0671, is not noise: the exact values alone
spread by 0.0666 across the half (`renders/make.out`, line 4), the real fall-off of light from under the lamp to the corners.

Your shaders will not draw this program's random numbers, so a check of a noisy picture is a range, and the range must
hold for any correct shader. A check that read a single pixel would stray far more than one that reads a region. The same
program measured it, with Part 1's shader changed only in where its numbers come from: 100 other frames of
Lesson 139's `PixelRng`, 100 seeds of Lesson 136's generator, and the program's own numbers rounded down and up to 8
bits, since the specification lets a GPU return either of the two nearest values; and, for the plate's pixel, the
shader without its shadow ray in 100 frames (`renders/streams.sh`; every run's values are in `renders/streams.out`).
The summary sets each value against a range a check of it could be given (its "check"), to show how much room such a
range would leave. None of them is a check of your apps, which read regions of their own (Step 6):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 332-348

Over the 200 streams pixel (192, 64) came out from 72 to 78 and pixel (130, 2) from 9 to 13, each straying about one
step of 8-bit colour from run to run (sd 0.97 and 0.76), with their means, 75.0 and 10.4, more than 4.5 such steps from
either end of the trial ranges 69 to 81 and 5 to 15. Pixel (254, 126), in the plate's full shadow, was 0 in
every run and every rounding: every shadow ray there is blocked, and an estimate of 0 stores 0 whichever way a GPU
rounds. Without a shadow ray it came out 8 to 11 (block D), far outside the trial range 0 to 3. Rounding down or up [[moved]] each pixel by at most one step
and each mean by at most 0.002.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 27-61

| The change | The right half |
|---|---|
| the lamp counted twice: the bounce adds it too | mean 0.2667; (192, 64) 137 |
| the shadow ray all the way to the lamp | mean 0.1227; (192, 64) 65 |
| cos(theta') left out | mean 0.1616; (130, 2) 18 |
| d where d squared belongs | mean 0.1616; (130, 2) 18 |
| the lamp's area left out | mean 0.5311; 1,285 pixels white |

- **Counted twice**: each sample is a next event and, now and then, a bounce that hits the lamp, and each of the two
  averages the exact value on its own: together, about twice it, 0.2690. Measured 0.2667, with 152 pixels white, clipped
  at 1.
- **The shadow ray to the lamp itself**: a ray that reaches the lamp finds the lamp, and calls the point shadowed.
  Whether the hit at exactly `d` counts falls to rounding; measured, the half lost 9% of its light, 0.1227.
- **cos(theta') left out, or d for d squared**: the same mistake here, because the lamp is at height 1: `cos(theta')` is
  `1 / d`, so both leave out one factor of `1 / d`, which is below 1: the weight comes out too large. Under the lamp `d` is near 1 and (192, 64) came out 75, within a step of the exact 74.9, as Part 1's shader's 74 is; far
  from it the pixel (130, 2) came out 18, not 10.
- **The area left out**: `p_A` taken as 1, where the lamp's area is 0.25: everything four times too bright.


Four more changes, and what each did to the halves (`renders/make.out`, the shadow ray's own row among them):

@terminal renders/make.out 62-89

- **No shadow ray**: every point on the lamp counted as seen. Only the plate's shadow can show it: pixel (254, 126) came
  out 9 where it must be 0. Everywhere else nothing stands between the floor and the lamp, and the right half's mean
  came out 0.1363, because the plate's shadow is only 1,190 pixels.
- **The lamp point from one random number**: the points then lie on the lamp's diagonal only, a pdf that is not 1 /
  area; on a lamp this small and square the diagonal's average comes out close to the square's: the right half 0.1334,
  off the exact values by 0.0096 against 0.0084.
- **The floor point not offset**: some rays found the floor they leave, and the right half lost 2% of its light,
  0.1314 against 0.1345. How often a ray finds the [[surface]] it leaves differs from scene to scene and from GPU to
  GPU: App A's ceiling, Step 7, lost nearly all its light this way.
- **The bounce left out of the right half**: it adds nothing, so leaving it out changes no estimate's average. Pixel (192, 64) still [[moved]], from 74 to 75: without
  the bounce's two numbers, the next event draws other random numbers. It is
  there for the path that goes on, as App A's paths do, and for the mistake of counting the lamp twice.

## Step 5 · Two apps: a small lamp in a box, and many little lamps {background}

Steps 1 to 4 measured one lamp over one floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take the idea to a whole room and to many lights.

**App A, a small lamp in a Cornell box.** A box 2 high, its inside x and z from -1 to 1, open at the front: a white
floor, ceiling and back wall, a red wall on the left and a green one on the right, a white ball and a blue ball, and one
small square lamp, 0.4 wide, just under the ceiling, facing down. Two [[views]] of the same box side by side, 512 by 256,
each pixel a path traced with ray queries from a compute shader ([Lesson 126](lesson:126#step-1), Step 1): from the
camera's point, a cosine-weighted bounce, and from where it lands another, up to 2 bounces, each passing on the
albedo of the [[surface]] it leaves (Lesson 134's loop, [Lesson 134](lesson:134#step-1), Step 1).

- On the **left**, **brute force**: a bounce that hits the lamp's face adds the lamp's light, and nothing else does.
  The lamp covers a small part of the sky of every point, so the left half is white dots on black.
- On the **right**, **next event estimation** at every point of the path, before its bounce: a point on the lamp, a
  **shadow ray** towards it, and Step 2's weight, `f x L_e x cos(theta) x cos(theta') x area / d^2`. Then the bounce
  goes on, and if it hits the lamp it adds nothing: the next event counted that light already.

@figure pathnee

The shadow ray is [Lesson 129](lesson:129#step-10)'s (Step 10 there): it starts at `OffsetRayOrigin` of the point and
stops at the distance times (1 - 1e-4), just short of the lamp, since the lamp is in the scene and a ray that reached it
would find it. Here, unlike Part 1, the cosines can be below 0: the ceiling around the lamp is above the lamp's face, and
the lamp lights nothing there. Both halves are averaged over 16 frames in a 32-bit float image, by
[Lesson 138](lesson:138#step-1)'s running average (Step 1 there): the weight of each frame from your framework's
`NextAccumulationFrame`. The first 4 frames are a **preview**, 1 bounce, direct light only, as a renderer shows something
at once; then the full paths start, the bounces in the accumulation key change, and the average must be thrown away
([Lesson 138](lesson:138#step-3), Step 3).

**App B, many little lamps.** A grey floor with three white balls under 64 lamps hung in a grid of 8 by 8, each a small
square facing down, of five colours; one in seven is ten times as bright as the rest. 48 are lit at a time. Seen from
straight above, twice side by side, 512 by 256; the lamps, which face down, are drawn as small squares of their colour.
Every pixel's light is estimated with **one lamp a sample**: a lamp chosen from the list of lit ones, a point on it, a
shadow ray, and the sample divided by both chances, the lamp's and the point's.

- On the **left** the lamp is chosen **uniformly**, each with the chance 1 / 48.
- On the **right** it is chosen **in proportion to its power**, as [Lesson 137](lesson:137#step-17) drew a texel in
  proportion to its light (Step 17 there): a running total of the lamps' weights, over the total, and the first entry
  above a uniform number, found by a binary search. The chance of a lamp is its weight over the total.

@figure choose

The lamps live in a **table of slots** that the shader reads by index: [Lesson 41](lesson:41#step-1)'s idea (Step 1
there), an index in place of a binding, with a buffer of lamps for the table. Every frame one column of lamps goes out
and another lights up; the lamps put out give their slots back, the lamps lit take slots, and Lesson 41's
`BindlessIndexAllocator` decides which: a slot given back waits for the frames in flight before it is given out again
([Lesson 41](lesson:41#step-2), Step 2), and the table holds the lamps lit plus those changed in a frame times the frames
in flight ([Lesson 41](lesson:41#step-5), Step 5). Each frame the app writes the list of the lit lamps' slots.

@figure slots

@image 140-reference-a.png,140-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A after 16 frames, and App B after 4.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app, built once against the reference framework and run as `RunApps` runs it with the seeds 1 to 20 and
with its default, 140, each region check read as `RunApps` reads it (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 23-25

Over the 21 runs of App A every region stayed inside its range: the floor in front from 0.4666 to 0.4699 (0.43 to
0.51), the back wall's grain from 0.1433 to 0.1460 (at most 0.2), the left floor's from 0.3964 to 0.4433 (at least
0.3), the blue ball's shadow from 0.0175 to 0.0189 (at most 0.08), the ceiling from 0.1187 to 0.1225 (0.105 to 0.14)
and its grain from 0.0323 to 0.0380 (at most 0.048), the ceiling in front of the lamp from 0.1479 to 0.1519 (0.12 to
0.18). App B's too: the right region's grain from 0.0991 to 0.1195 (at most 0.15) and the left's from 0.1979 to 0.2291
(at least 0.17); their means from 0.5105 to 0.5350 (0.48 to 0.59) and from 0.4899 to 0.5333 (0.45 to 0.58); the strip
under column 2 from 0.1331 to 0.1369 on the left and from 0.1337 to 0.1362 on the right (0.115 to 0.155); under
column 6 from 0.2856 to 0.2893 (0.26 to 0.31).

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). App A has one shader method check
and seven picture checks, App B seven picture checks.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 140 | next event estimation in the left half too | stage 5, 6 of 7 | the left floor's grain 0.0331 |
| a02 | 140 | brute force in the right half too | stage 5, 2 of 7 | the back wall's grain 0.4180, the floor in front 0.2683 |
| a03 | 140 | the lamp counted twice: a bounce that hits it adds its light on the right too | stage 5, 2 of 7 | the floor in front 0.6031 |
| a04 | 140 | the cosine at the lamp left out | stage 5, 3 of 7 | the floor in front 0.5312 |
| a05 | 140 | `d` where `d^2` belongs | stage 5, 3 of 7 | the floor in front 0.9115 |
| a06 | 140 | the lamp's area left out | stage 5, 2 of 7 | the floor in front white |
| a07 | 140 | the two cosines not checked | stage 5, 6 of 7 | the ceiling in front of the lamp 0.0509 |
| a08 | 129 | no shadow ray | stage 5, 6 of 7 | the blue ball's shadow 0.4025 |
| a09 | 129 | the shadow ray run all the way to the point on the lamp | passes, 7 of 7 | every lit region up to 0.0006 darker |
| a10 | 129 | the shadow ray run as far as every other ray, 100 | stage 5, 4 of 7 | the right half black |
| a11 | 129 | every ray started at the point itself, not `OffsetRayOrigin`'s | stage 5, 5 of 7 | the ceiling 0.0044 |
| a12 | 138 | no average: the picture is this frame's estimate | stage 5, 5 of 7 | the ceiling's grain 0.1075 |
| a13 | 138 | every frame weighs one half | stage 5, 5 of 7 | the ceiling's grain 0.0625 |
| a14 | 138 | the key without this frame's bounces | stage 5, 5 of 7 | the ceiling 0.0907 |
| a15 | 138 | the reset ignored | passes, 7 of 7 | every value the same |
| a16 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |
| a17 | 138 | no barrier between one frame's writes of the average and the next frame's reads | passes, 7 of 7 | every value the same, and nothing from the layer |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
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

What they show, in short:

- **The next event (a01 to a07).** Brute force on the right leaves the back wall's grain 0.4180, where the next event
  leaves 0.1459, and the floor in front, its bright pixels clipped at 1, comes out 0.2683, far
  below the next event's 0.4673. Counted twice, the lamp lights the floor in front 0.6031. Each part of the weight is
  needed; the cosine at the lamp matters least on the floor below it, where it is near 1, and still [[moves]] the floor in
  front from 0.4673 to 0.5312. With the cosines unchecked, the ceiling in front of the lamp, above its face, gets
  negative light from it: 0.0509 where it should be 0.1504.
- **The shadow ray (a08 to a11).** Without one, the blue ball's shadow is gone. Run to 100, every shadow ray meets the
  lamp. Run exactly to the point on the lamp, a few rays found the lamp on this GPU: every lit region came out up to 0.0006
  darker, too little for any check (run a09), where Part 1's program lost 9% of its light that way (Step 4). How many
  find it is the GPU's rounding, so the rule stands, checked only by reading it. Started at the point itself, rays found their own [[surface]] again: the
  ceiling, lit only by bounces, came out 0.0044 (the floor, on this GPU, mostly escaped: the floor in front 0.4872).
- **The average (a12 to a15, a17).** One frame alone leaves three times the ceiling's grain; a fixed weight of one half
  leaves nearly twice it. Without the bounces in the key, the 4 black preview frames stay in the ceiling's average:
  0.0907, three quarters of 0.1209. Two pass: the reset ignored, since the weight at a reset is 1, and `before + (estimate - before) x 1`
  is the estimate whenever `before` is a small finite number, as the fresh image held here (from `UNDEFINED` it may
  hold anything, Step 14); and no barrier between frames, since the framework waits for each frame's fence before the next
  frame begins ([Lesson 37](lesson:37#step-19), Step 19), so no two frames' work overlap and the layer, 1.4.357, saw
  nothing. Both are rules all the same, checked only by reading them.
- **The choice of lamp (b01 to b03, b13).** By power on the right, the region near the bright lamp of fixture 45
  spreads by 0.0992; uniformly, 0.2052. Divided by `1 / count` though chosen by power, the bright lamp, chosen far more often than 1 time in 48,
  counts each time as if it were that rare: white. Running totals not divided by the total end far above 1 (8.25 in the
  last frame), and every number falls in one of the first five entries, the lamps of row 0, far from the region: 0.0121.
- **The lamp's weight (b04 to b07).** Without the lamp's chance every sample is 48 times too small; without the area,
  100 times too large; without `d^2`, lamps further away count too much, and the strip under the dark columns,
  lit only by them, comes out 0.1651.
- **The slots (b08 to b12).** The list must name the slots the lamps really hold: taken as 0 to 47, it names column 2's
  slots, given back, and leaves out column 6's, 48 to 55, never used before frame 1. Without `EndFrame`, or with a
  table of 48, a lamp finds no slot and the run ends at stage 4. With 0 frames in flight every slot given back is
  handed out at once, which is safe here only because the framework waits for every frame.

@image 140-a02-brute-force-on-the-right.png,140-b08-list-is-first-slots.png Left: App A with brute force in the right half too (run a02). Right: App B with the list taken as slots 0 to 47 (run b08): column 2's lamps, put out, light the floor, and column 6's are dark.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/140a/Source/` (new) | `main.cpp`, `SmallLamp.hpp`, `SmallLamp.cpp`, `Shaders/box.comp` | 9 to 14 |
| `Apps/140b/Source/` (new) | `main.cpp`, `ManyLamps.hpp`, `ManyLamps.cpp`, `Shaders/lamps.comp` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant: the set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read the
picture by. App B's README also gives the two structs the shader reads, the lamps and the list.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 129](lesson:129) (the shadow ray: `OffsetRayOrigin`, which [[moves]] a ray's start off its
  [[surface]] by a number of float steps, and a `tmax` just short of the light) and [Lesson 138](lesson:138) (the
  running average over frames, its weight from `NextAccumulationFrame`, and the key that throws it away when the
  picture asked for changes).
- App B uses [Lesson 41](lesson:41) (slots in a table, handed out and taken back by `BindlessIndexAllocator`, a slot
  given back waiting for the frames in flight) and [Lesson 137](lesson:137) (drawing in proportion to a weight, by a
  running total and a binary search, and dividing by the chance of what was drawn).

Both trace with ray queries from a compute shader, as [Lesson 126](lesson:126)'s apps did, and both draw their random
numbers with [Lesson 139](lesson:139)'s PCG, ported to GLSL. `RunApps 140` runs both apps, App A and then App B, each
through the five stages; `RunApps 140a` runs only App A. Run `RunApps.bat 140a` (Linux: `./RunApps.sh 140a`) before
writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `SmallLamp.hpp` and `SmallLamp.cpp`. The class
`Apps::SmallLamp` declares four options of its own, `--samples` (paths a pixel a frame, 2), `--bounces` (bounces a path
at most, 2), `--preview_frames` (the first frames, drawn with direct light only, 4) and `--seed` (mixed into every
pixel's random numbers, 140); makes a device that can build acceleration structures and ask ray queries from compute
shaders; and each frame clears the whole target to one dark grey and leaves it in the layout the framework expects. A
GPU without one of the three extensions or the three features is not chosen, and a device that cannot be made comes back
from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Four options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The samples and bounces decide the work of a frame; the preview frames how long the quick picture lasts
   (Step 14); the seed which random numbers are drawn, so that a run can be repeated exactly, or with other numbers
   (Step 6).
3. **Three extensions, three features.** As Lesson 126's App A ([Lesson 126](lesson:126#step-8), Step 8):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_query` for the queries, and
   `VK_KHR_deferred_host_operations`, which the first requires; and the features `accelerationStructure`, `rayQuery`
   and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks that the queue family can also dispatch; drawing (graphics operations), on by
   default, stays asked for, and Step 11's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 11 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `SmallLamp.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::SmallLamp`.
2. `SmallLamp.hpp`: the class `SmallLamp`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and four `uint32_t` members: `samples_` of `2u`,
   `bounces_` of `2u`, `previewFrames_` of `4u` and `seed_` of `140u`.
3. `SmallLamp.cpp`: the constructor passes the name `"SmallLamp"` and a one-line brief to
   `App`, then calls `AddOption()` four times: `"samples"`, `"bounces"`, `"preview_frames"` and `"seed"`, each into its
   member, each with a line of help.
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
the class `Apps::SmallLamp`, derived from `FRG::Framework::App`, in `Source/SmallLamp.hpp` and `Source/SmallLamp.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 2, `bounces` 2, `preview_frames` 4 and `seed` 140 | the checks run with the defaults, and their ranges were measured with them. The seed's default is not checked: all 21 seeds tried passed (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module; FRG's messenger lets the call go on, and the run fails at its end on the error count, so stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/box.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 136's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`AddOption` takes the option's name without its dashes, a line of help and the variable. `Require` takes a pointer to
a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the set, so the calls
chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into
`CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::SmallLamp>(argc, argv)

SmallLamp(): App("SmallLamp", "A Cornell box with a small lamp: ...")
    AddOption("samples", "Paths a pixel a frame", samples_)        2
    AddOption("bounces", "Bounces a path at most, ...", bounces_)  2
    AddOption("preview_frames", "...", previewFrames_)            4
    AddOption("seed", "Mixed into every pixel's ...", seed_)      140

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

## Step 10 · The box: a square and a ball, eight instances {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the box the shader traces. Two meshes, each in a bottom level of its
own: a square 2 wide facing +y, and a ball of radius 1. One top level of eight [[instances]], each the square or the
ball under a transform of its own and with a custom index of its own: the five walls, the lamp, and the two balls, as
the README's table gives them. It logs the box and the top level's size. A mesh the engine finds wrong, or an
[[instance]] `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails ends it with the build's
error.

@idea
1. **One square, six times.** The floor, the ceiling, the three walls and the lamp are all flat squares; one bottom
   level holds one, and each [[instance]] turns, scales and [[moves]] it into place. A square made in the xz plane faces +y: the
   floor as it is; the ceiling turned half a turn about x; the back wall a quarter turn about x, so +y becomes +z; the
   side walls a quarter turn about z, one each way; the lamp scaled by 0.2, a square 0.4 wide, at height 1.98.
2. **One ball, twice.** `MakeSphere(1, 64, 32)`, scaled to 0.45 and 0.3 and [[moved]] to rest on the floor.
3. **Told apart by the custom index.** The shader learns what a ray met from the committed [[instance]]'s custom index,
   0 to 7: each wall's normal and colour, the lamp, a ball's centre. The lamp's number matters most: brute force and
   the next event both need to know a hit is the lamp.
4. **The bottom levels.** For each mesh, as in Lesson 136's App A: two `HostBuffer`s with the usages a build reads by
   address; `ValidateTriangles` checks the description and `DescribeTriangles` makes the geometry; `BuildBottomLevel`
   ([Lesson 118](lesson:118#step-10), Step 10) builds it, or returns an error. One lambda serves both meshes.
5. **The transforms.** `glm::translate`, `glm::rotate` and `glm::scale` build each matrix, translation first in the
   code, so that it is applied last; `MakeInstance` takes its 16 floats column by column, as `glm::value_ptr` gives them.

@plan
1. In an unnamed namespace in `SmallLamp.cpp`: the custom indices `kFloor` to `kSmallBall`, `0u` to `7u` in the
   README's order; `kLampHeight` of `1.98f` and `kLampSide` of `0.4f`.
2. `SmallLamp.hpp`: a private `BuildScene()` returning a result, and three optional `AccelerationStructure` members,
   `square_`, `ball_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: the lambda of Lesson 136's App A, given a mesh, a name and an optional structure to fill. Call it for
   `MakePlane()` of `2.f` and `1u`, `"square"`, into `square_`, then for `MakeSphere()` of `1.f`, `64u` and `32u`,
   `"ball"`, into `ball_`. A failure, returned.
5. A second lambda, given a matrix, a custom index and a bottom level, that fills an `AsInstanceDesc`, calls
   `MakeInstance()` and keeps the record; it says whether `MakeInstance` gave one.
6. Call it eight times, in the README's order, with the README's transforms; if any refuses, return `InvalidArgument`.
7. `BuildTopLevel()` of the records, named `"scene"`, into `scene_`; log the count, the lamp's side and height, and
   the top level's `Size()`; return success.

@rules
the custom indices 0 to 7: floor, ceiling, back, left, right, lamp, white ball, blue ball | the shader's constants say the same (the README), and it takes each [[surface]]'s normal and colour, and the lamp, by them. No run here swaps them: checked only by reading it.
the lamp 0.4 wide at height 1.98, the two balls at the README's places | the shader chooses its points on the lamp from its own numbers (Step 13): the two must agree, or the two halves see two lamps. The checks read the picture where these numbers put the floor, the ceiling and the blue ball's shadow. No run here [[moves]] them: checked only by reading it.
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes. Lesson 115 measured a stride of 12 on meshes of `Common::Vertex3D`: the build took normals and uvs for positions (Lesson 115, Step 6, run b12). Checked here only by reading it.

@checks Still stage 3.

@hint
Lesson 136's Step 10 built two bottom levels the same way. `glm::rotate` takes the matrix, an angle in radians and an
axis; `glm::half_pi<float>()` is a quarter turn. Written `glm::rotate(glm::translate(one, place), angle, axis)`, the
turn is applied to the square first and the [[move]] after. The trap: the order. `glm::translate(glm::rotate(one, angle, axis), place)` turns the wall
about the origin after [[moving]] it: the back wall lands at z = 1, across the box's open front, between the camera and
everything else.

@pseudo
kFloor..kSmallBall = 0..7; kLampHeight = 1.98; kLampSide = 0.4

BuildScene:
    bottom(mesh, name, out): as Lesson 136's App A
    bottom(MakePlane(2, 1), "square", square_)
    bottom(MakeSphere(1, 64, 32), "ball", ball_)
    add(place, customIndex, blas): AsInstanceDesc, MakeInstance -> records
    add(one, kFloor, square)
    add(rotate(translate(one, (0, 2, 0)), pi, x), kCeiling, square)
    add(rotate(translate(one, (0, 1, -1)), pi / 2, x), kBack, square)
    add(rotate(translate(one, (-1, 1, 0)), -pi / 2, z), kLeft, square)
    add(rotate(translate(one, (1, 1, 0)), pi / 2, z), kRight, square)
    add(scale(translate(one, (0, kLampHeight, 0)), kLampSide / 2),
        kLamp, square)
    add(scale(translate(one, (-0.4, 0.45, -0.35)), 0.45), kBigBall, ball)
    add(scale(translate(one, (0.45, 0.3, 0.35)), 0.3), kSmallBall, ball)
    any refused: Failed(InvalidArgument)
    scene_ = BuildTopLevel(records, "scene"); log; return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the box is first built at Step 11.

## Step 11 · The picture, the pipeline, and what each ray meets {think}

@job
Everything a frame needs, and the shader in its first form. `MakeImages`: the width checked against two square [[views]],
the samples and bounces against 0, and an image the shader writes. `MakePipeline`: the set (the picture at binding 0,
the top level at binding 2; binding 1 waits for Step 14's average), the groups, and the compute pipeline from
`Shaders/box.comp` with 24 bytes of push constants. Each frame pushes the frame's index, the seed, the samples, the
bounces, a weight of 1 and a reset of 1 for now; dispatches; blits the picture onto the target. `Shaders/box.comp`,
new: its first lines and constants as the README gives them, but for the average's binding, `kPi` and the lamp's size,
which later steps add. Each pixel's camera ray, in its half; what it meets drawn flat in its colour: the walls, the
balls, the lamp white, and black where it leaves through the open front. A width that is not twice the height, or 0
samples or bounces, ends `Setup` with `InvalidArgument`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. With `--window` the target is a
   swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16):
   so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and the frame blits it onto the target, pixel
   for pixel.
2. **One invocation a pixel.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up,
   and `ValidateDispatch` (Step 11 there) checks them against the GPU's limits: 512 by 256 is 64 by 32 groups.
3. **Two cameras, one box.** A pixel's x within its half, `x mod 256`, gives both halves the same [[view]]: from (0, 1, 3.5)
   along -z, the pixel's centre from -1 to 1 times the tangent of half the angle of [[view]], 0.42, and y turned so that
   up is up.
4. **What a ray meets.** One function every ray of the app will use: a query walked with `rayQueryProceedEXT` until it
   returns false ([Lesson 126](lesson:126#step-11), Step 11); nothing committed is -1, else the custom index, and the
   distance. A second turns an index and a point into a [[surface]]: its normal, into the box, and its albedo.
5. **The push block, whole.** The app and the shader agree on 24 bytes now, though the weight and the reset only matter
   at Step 14: the frame's index, the seed, the samples, the bounces, a float weight, a reset flag.

@plan
1. `SmallLamp.hpp`: the struct `Push`: four `uint32_t` `frame`, `seed`, `samples`, `bounces`, a `float` `weight` and a
   `uint32_t` `reset`; private `MakeImages()` and `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`,
   `set_`, `trace_` and `groups_`.
2. `SmallLamp.cpp`: `kGroup` of `8u`, and a `static_assert` that `Push` is `24u` bytes. `Setup`: two more steps,
   `"images"` and `"pipeline"`.
3. `MakeImages`: if the width is not twice the height, return `InvalidArgument`; so if `samples_` or `bounces_` is 0.
   Then an `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages `VK_IMAGE_USAGE_STORAGE_BIT`
   and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
4. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 2,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set
   with one of each; the set; the picture's view written at 0 in `VK_IMAGE_LAYOUT_GENERAL`, `scene_`'s handle at 2.
5. `DispatchFor()` of the target's size and 8 by 8 by 1 into `groups_`; if `ValidateDispatch()` of the groups, the local
   size and the device's `QueryComputeLimits()` ([Lesson 55](lesson:55#step-10), Step 10) lists a problem, return
   `NotSupported` with the first; log the groups, samples, bounces and preview frames. A `ComputePipelineBuilder()` with
   `ShaderPath()` of `"Shaders/box.comp"`, the set layout, and a push range for the compute stage of the size of
   `Push`, into `trace_`.
6. `ExecuteIteration`, in place of Step 9's clear: a `Push` of the frame's `Index()`, `seed_`, `samples_`, `bounces_`,
   `1.f` and `1u`; the picture from `UNDEFINED` to `GENERAL`; bind the pipeline and the set; push; dispatch `groups_`;
   the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of
   the whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
7. `Shaders/box.comp`, new: the README's first lines and constants, but for the binding of `average`, `kPi`,
   `kLampHalf`, `kLampHeight` and `kLampArea`.
8. `Trace()`: given an origin, a direction and a `tmax`, with an `out` distance: `rayQueryInitializeEXT()` with the
   scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the origin, `0.0`, the direction and `tmax`; `rayQueryProceedEXT()` until
   it returns false; nothing committed: the distance `tmax` and `-1`; else the committed distance and the committed
   custom index.
9. The struct `Surface`, a point, a normal and an albedo, and `Describe()`, given an index and a point: the README's
   normal and colour for each wall, and for a ball its colour and the point less its centre, made unit length.
10. `main`: the pixel; outside the image, return. The half's width; the screen position of the pixel's centre within
    its half; the direction `normalize()` of the README's camera. `Trace()` from `kEye`, `tmax` `100.0`: the lamp
    gives `kLampLight`; anything else `Describe()`'s albedo; nothing, black. `imageStore()` of it, each channel
    clamped to at most 1, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way. The blit needs a queue family that can draw (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`): the device's graphics operations, on by default, keep it (Step 9). Checked only by reading it.
the set: the picture at binding 0, the top level at binding 2; the push block 24 bytes in the README's order | the shader's declarations; `SmallLamp::Push` must lay its bytes out the same, which the `static_assert` holds to. Binding 1 is Step 14's average.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture where these numbers put the box.
every query walked with `rayQueryProceedEXT` until it returns false | a query commits nothing until it is walked. Measured with no `rayQueryProceedEXT`: stage 3 stops, "Every ray query is walked through the scene" (run a16).
what a ray met, from `rayQueryGetIntersectionInstanceCustomIndexEXT` | the custom index is the number the app gave the [[instance]]; its place in the top level is another number, which happens to be the same here because the app adds them in that order, and is not what the README asks. Nothing here can catch the swap: checked only by reading it.

@checks "Next event estimation leaves little grain" and "Sixteen frames are averaged" pass here by accident: a flat colour has no grain. "Sixteen frames are averaged" fails again at Step 12 and passes for good at Step 14.

@hint
Lesson 136's Step 11 made its picture, set and blit the same way. A GLSL `switch` on the index fits `Describe`; a
`struct` is built by its name, `Surface(p, n, albedo)`. The trap: image rows count down from the top, so the screen's
y is turned round for the direction, `-screen.y`.

@pseudo
MakeImages: width != 2 * height: Failed(InvalidArgument)
            samples_ == 0 or bounces_ == 0: Failed(InvalidArgument)
            picture_ = ImageBuilder: target's size, R8G8B8A8_UNORM,
                       STORAGE | TRANSFER_SRC, "picture"

MakePipeline:
    set layout: 0 storage image, 2 acceleration structure (compute)
    allocator of 1 set; set_; write picture view (GENERAL) at 0,
        scene_ at 2
    groups_ = DispatchFor(size, {8, 8, 1})
    limits = QueryComputeLimits(physical device)
    ValidateDispatch(groups_, {8, 8, 1}, limits); log
    trace_ = ComputePipelineBuilder: "Shaders/box.comp", the layout,
             push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: push = {frame.Index(), seed_, samples_, bounces_, 1, 1}
    picture UNDEFINED -> GENERAL; bind, set, push, dispatch(groups_);
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST;
    blit, NEAREST; target -> FinalLayout(); submit

box.comp:
    Trace(o, d, tmax, out t): query, walked; nothing: t = tmax, -1
                              else t = committed t, custom index
    Describe(index, p): Surface(p, the normal, the colour)
    main: pixel; outside: return
        screen = ((x mod half, y) + 0.5) / (half, height) * 2 - 1
        view = normalize((screen.x * kTanHalf, -screen.y * kTanHalf, -1))
        first = Trace(kEye, view, 100, t)
        lamp: kLampLight; nothing: 0; else Describe(first, ...).albedo
        imageStore(clamp(estimate, 0, 1), 1)

@mine

@seen Every stage runs now. Both halves show the same box, flat: the red and green walls, the white floor, ceiling and back wall, the blue ball, the white ball (flat white on the white wall, it cannot be told from it), the lamp white, and black only outside. 2 of 7: "Next event estimation leaves little grain" and "Sixteen frames are averaged" pass by accident, since a flat colour has no grain at all; the floor in front is 0.7490, its albedo.

## Step 12 · Paths, by brute force {think}

@job
`box.comp` again: both halves become path tracers by brute force. Each pixel traces `samples` paths from the camera's
point: up to `bounces` times, a cosine-weighted bounce about the [[surface]]'s normal, from `OffsetRayOrigin` of the
point; the path's throughput times the albedo it leaves; a bounce that meets nothing ends the path; one that meets the
lamp's face from below adds the throughput times the lamp's light and ends it; anything else and the path goes on from
there. The pixel is the paths' average. A camera ray that meets the lamp is still the lamp's light.

@idea
1. **Every pixel its own numbers.** Lesson 139's PCG, ported to GLSL as the README gives it: `PcgHash`, a stream's
   `NextUint` and `NextFloat` from its top 24 bits ([Lesson 139](lesson:139#step-9), Step 9), and `PixelRng`, the
   stream of one pixel in one frame ([Lesson 139](lesson:139#step-10), Step 10). The frame argument is the frame's index
   plus 65,536 times the seed, so two seeds below 65,536 never share a frame's streams within 65,536 frames.
2. **Off the [[surface]].** A ray that starts exactly on the point it leaves can meet that [[surface]] again at once.
   Lesson 129's `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8) [[moves]] it off by a number of float steps;
   ported to GLSL as Lesson 132's apps port it ([Lesson 132](lesson:132#step-12), Step 12). Every ray from a [[surface]]
   starts there, with tMin 0.
3. **A cosine-weighted bounce.** A point of the unit disc, `sqrt(r)` from its centre, lifted onto the hemisphere: its
   pdf is `cos(theta) / pi`, so `f x cos(theta) / pdf` for a matte [[surface]], `albedo / pi`, is the albedo
   ([Lesson 135](lesson:135#step-2), Step 2). The direction about +z is turned to stand on the normal by Duff and others'
   basis, as Lesson 136's App A did.
4. **The path, a loop.** The throughput is what the path keeps of light that reaches it here: 1 at the camera's point,
   times each albedo it leaves. A bounce that meets the lamp brings the lamp's light times the throughput, but only if
   it comes from below: the lamp shines downwards.

@plan
1. `box.comp`: `kPi`; the README's `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()`; Lesson 129's
   `OffsetRayOrigin()` in GLSL; `AboutNormal()` and `CosineDirection()`, which takes the normal and the stream.
2. `main`: after the camera ray, the stream, `PixelRng()` of the pixel, the width, and the frame plus `65536u` times
   the seed.
3. Where the camera ray met a [[surface]]: a sum from 0; `samples` times, a path from that [[surface]] with a
   throughput of 1: up to `bounces` times, the origin `OffsetRayOrigin()` of the point and normal; a direction from
   `CosineDirection()`; the throughput times the albedo; `Trace()` to `100.0`.
4. Nothing met: the path ends. The lamp met: if the direction's y is above 0, add the throughput times `kLampLight`;
   the path ends. Else the path goes on from `Describe()` of what it met, at the origin plus the distance along the
   direction.
5. The estimate is the sum over `samples`; stored as before.

@rules
the stream `PixelRng(x, y, width, frame + 65536 x seed)`, Lesson 139's PCG as the README gives it | every pixel must draw its own numbers, and every frame new ones (Step 14 averages them). The checks' ranges hold for 21 seeds (Step 6).
every ray from a [[surface]] starts at `OffsetRayOrigin(p, n)`, tMin 0 | measured with every ray started at the point itself: the ceiling, lit only by bounces, found itself again and came out 0.0044, and "The ceiling is lit by the walls, and the preview is thrown away" fails (run a11).
a cosine-weighted bounce, and the throughput times the albedo | `f x cos(theta) / pdf` is `albedo / pi x cos(theta) / (cos(theta) / pi)`: the albedo. The checks' ranges were measured with this estimator. No run here changes the bounce's distribution: checked only by reading it.
the lamp counted only when a bounce meets it from below, the direction's y above 0 | the lamp faces down; seen from above it is its unlit back. A bounce from the ceiling that meets the lamp from above adds nothing. No run here leaves the test out: checked only by reading it.

@checks "The blue ball casts a shadow" passes by accident: nearly everything is dark. "Sixteen frames are averaged", which passed by accident at Step 11, fails now: one frame of paths leaves the ceiling's grain 0.1165; Step 14 makes it pass.

@hint
Lesson 136's App A has `AboutNormal` and `CosineDirection` (with its own random numbers: here they come from
`NextFloat`). `OffsetRayOrigin` works on the bits of a float: `floatBitsToInt` and `intBitsToFloat`. The trap: `rng` is
passed `inout` to every function that draws from it; passed by value, every call would draw the same number.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
OffsetRayOrigin(p, n): Lesson 129's, in GLSL
CosineDirection(n, inout rng): r, phi = 2 pi u; q = sqrt(r)
    AboutNormal((cos(phi) q, sin(phi) q, sqrt(1 - r)), n)

main, after the camera ray:
    rng = PixelRng(x, y, width, push.frame + 65536 * push.seed)
    first is a surface: start = Describe(first, kEye + t * view)
        sum = 0
        repeat samples times:
            here = start; through = 1
            repeat up to bounces times:
                origin = OffsetRayOrigin(here.p, here.n)
                d = CosineDirection(here.n, rng); through *= albedo
                next = Trace(origin, d, 100, t)
                nothing: stop
                lamp: if d.y > 0: sum += through * kLampLight; stop
                here = Describe(next, origin + t * d)
        estimate = sum / samples

@mine

@seen Both halves are brute force now, and one frame of 2 paths a pixel: white dots on black where a bounce happened to meet the lamp, the lamp itself white. 2 of 7, by accident: the back wall's region is mostly black, so its grain is small, and the blue ball's shadow is dark because nearly everything is. The floor in front is 0.0210, the ceiling 0.0138.

## Step 13 · Next event estimation, on the right {think}

@job
`box.comp` again: the right half's paths add a next event at every point, before its bounce, and its bounces no longer
count the lamp. `LampSeen`: a point chosen uniformly on the lamp, two numbers of its own; the way to it from
`OffsetRayOrigin` of the point, its length `d` and direction `w`; `cos(theta)` at the [[surface]] and `cos(theta')` at the
lamp; nothing if either is 0 or below; a shadow ray along `w` to `d x (1 - 1e-4)`, and nothing if it meets anything;
else `albedo / pi x kLampLight x cos(theta) x cos(theta') x kLampArea / d^2`. The path adds it times its throughput.
The left half is Step 12's brute force, unchanged.

@idea
1. **Choose the light, not the direction.** Step 2: a point uniform over the lamp has the pdf `1 / area`; turned into
   solid angle, maths day [M21](maths:21)'s change of measure, it is `d^2 / (cos(theta') x area)`. The sample,
   `f x L_e x cos(theta) / pdf`, is the weight above.
2. **The lamp's numbers, in the shader.** The point is chosen from `kLampHalf` and `kLampHeight`, not from the
   geometry: they must be the app's lamp (Step 10). Its normal is -y, so `cos(theta')` is the y of `w`, the direction
   from the [[surface]] up to the lamp.
3. **Both cosines, checked.** In Part 1 the lamp was above every point and faced it. Here the ceiling around the lamp is
   above the lamp's face: `cos(theta')` is below 0 there, and the lamp lights nothing. A [[surface]] facing away from the
   point on the lamp, a ball's underside, has `cos(theta)` below 0.
4. **The shadow ray, just short.** [Lesson 129](lesson:129#step-10)'s rule (Step 10 there): from the offset origin, to
   the distance times (1 - 1e-4), so that the lamp itself, which is in the scene, is not counted as in the way.
5. **Not twice.** The next event at a point has counted all the light the lamp sends there. If the bounce from that
   point meets the lamp, that light is part of what was counted: on the right it adds nothing.

@figure twice

@plan
1. `box.comp`: `kLampHalf` of `0.2`, `kLampHeight` of `1.98`, `kLampArea` four times `kLampHalf` squared.
2. `LampSeen()`, given a `Surface` and the stream: a point on the lamp, its x and its z each minus `kLampHalf` plus
   twice `kLampHalf` times a `NextFloat()`, at `kLampHeight`; the origin `OffsetRayOrigin()` of the point and normal;
   `toLamp`, `d2` its `dot()` with itself, `d` its square root, `w` it over `d`.
3. `cosTheta` the normal's `dot()` with `w`; `cosLamp` the y of `w`. If either is 0 or below, return black.
4. `Trace()` from the origin along `w` to `d` times one less `0.0001`: if it meets anything, return black. Else return the
   albedo over `kPi`, times `kLampLight`, `cosTheta`, `cosLamp` and `kLampArea`, over `d2`.
5. `main`: the pixel is in the right half, `nee`, if its x is at least half the width. In the path's loop, before the
   bounce: if `nee`, add the throughput times `LampSeen()` of where the path stands.
6. Where a bounce meets the lamp: add its light only if not `nee`, and from below.

@rules
the lamp's numbers in the shader: x and z from -0.2 to 0.2, height 1.98, facing down, `kLampLight` | the app's lamp (Step 10): the two halves must see one lamp. The checks' values were measured with them.
a point uniform over the lamp, x and z each from a number of its own; the weight `albedo / pi x L x cos(theta) x cos(theta') x area / d^2` | Step 2. Measured: the cosine at the lamp left out, the floor in front 0.5312; `d` for `d^2`, 0.9115; the area left out, 1.0000; each fails "The floor in front is lit by next event estimation", whose range is 0.43 to 0.51 (runs a04, a05, a06).
nothing when `cos(theta)` or `cos(theta')` is 0 or below | measured with the cosines unchecked: the ceiling in front of the lamp, above its face, came out 0.0509, the lamp adding negative light there; "Only points the lamp faces are lit by it" fails (run a07).
the shadow ray from `OffsetRayOrigin`, `tmax` `d x (1 - 1e-4)`; the lamp counted only if it meets nothing | measured with no shadow ray: the floor behind the blue ball 0.4025, and "The blue ball casts a shadow" fails (run a08). With `tmax` 100, every shadow ray meets the lamp: the right half black, 0.0000 (run a10). Run all the way to `d`, a few rays found the lamp on this GPU: every lit region came out up to 0.0006 darker, and every check passed (run a09), where Part 1's half lost 9% (Step 4); how many find it is the GPU's rounding, so it is checked here only by reading it.
on the right, a bounce that meets the lamp adds nothing | measured with the lamp counted twice: the floor in front 0.6031, "The floor in front is lit by next event estimation" fails (run a03).
the next event on the right only | measured with next event estimation in both halves: the left floor's grain 0.0331, and "Brute force finds the lamp only by chance" fails (run a01); with brute force in both, the right back wall's grain 0.4180 and "Next event estimation leaves little grain" fails (run a02).

@checks

@hint
The weight is Part 1's, with the albedo and normal of the [[surface]] the path stands on. `LampSeen` draws two numbers,
so it takes the stream `inout`. The trap: the shadow ray's `tmax` is not the 100 every other ray uses: run that far,
it meets the lamp itself, and the right half is black.

@pseudo
kLampHalf = 0.2, kLampHeight = 1.98, kLampArea = 4 * kLampHalf^2

LampSeen(s, inout rng):
    onLamp = (-kLampHalf + 2 * kLampHalf * NextFloat(rng), kLampHeight,
              -kLampHalf + 2 * kLampHalf * NextFloat(rng))
    origin = OffsetRayOrigin(s.p, s.n); toLamp = onLamp - origin
    d2 = dot(toLamp, toLamp); d = sqrt(d2); w = toLamp / d
    cosTheta = dot(s.n, w); cosLamp = w.y
    either <= 0: return 0
    Trace(origin, w, d * (1 - 1e-4), t) meets anything: return 0
    return s.albedo / kPi * kLampLight * cosTheta * cosLamp
           * kLampArea / d2

main: nee = x >= half
    in the path's loop, first: if nee: sum += through * LampSeen(here, rng)
    the lamp met: if not nee and d.y > 0: sum += through * kLampLight

@mine

@seen The right half is the room: lit walls and floor, red and green light on the balls and the floor beside the walls, the balls' shadows, and grain, one frame of 2 paths a pixel. The left half is still white dots. 5 of 7: the left floor's grain is 0.1611, one frame's few dots, and the ceiling's grain 0.1075; Step 14 averages the frames.

## Step 14 · The average, and the preview thrown away {think}

@job
The frames are averaged. `MakeImages` also makes the **average**, the target's size, `R32G32B32A32_SFLOAT`, storage;
the set gains binding 1, the average. Each frame: its bounces, 1 for the first `previewFrames_` frames and `bounces_`
after; an `AccumulationKey` of the target's extent and those bounces; `NextAccumulationFrame` with the app's
`AccumulationState` and the samples gives the weight and whether the average starts over, which is logged. The push
carries the bounces, the weight and the reset. The average goes from `UNDEFINED` to `GENERAL` on frame 0, and on every
later frame a memory barrier makes the last frame's writes visible to this one. `box.comp`: the estimate replaces the
average when `reset` is 1, else the average [[moves]] towards it by `weight`; the average is stored in its image and,
clamped, in the picture.

@idea
1. **A running average.** After N frames of s samples the noise is `sigma / sqrt(N s)`, still falling
   ([Lesson 138](lesson:138#step-1), Step 1): each frame [[moves]] the average towards its estimate by its share,
   `average + (estimate - average) x weight`, in 32-bit floats.
2. **The weight, from your framework.** `NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8) keeps the
   frames and samples so far, gives the new frame's share, its samples over all the samples so far, and starts over when
   the key is no longer valid.
3. **The key says what the picture is.** The preview frames trace 1 bounce: direct light only, a darker picture, not a
   noisier one. When the full paths start, the bounces in the key change, `AccumulationStillValid` says no
   ([Lesson 138](lesson:138#step-3), Step 3), and the average starts over. The ceiling, lit only by bounced light, is
   black in the preview: kept in the average, it would stay a quarter too dark.
4. **From one frame to the next.** Every frame reads what the frame before wrote. Frame 0 takes the image from
   `UNDEFINED`, whatever it held; every later frame needs a barrier from the compute shader's storage writes to its
   reads and writes, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25).
5. **A reset replaces.** The first frame of an average has the weight 1, but `before + (estimate - before) x 1` is the
   estimate only when `before` is a small finite number, and an image from `UNDEFINED` may hold anything. The reset flag
   replaces the average outright, without reading it.

@plan
1. `SmallLamp.hpp`: the average in `average_`, beside `picture_`, and an `AccumulationState` `accumulated_`.
2. `MakeImages`: after the picture, an `ImageBuilder()` of the target's size, `VK_FORMAT_R32G32B32A32_SFLOAT`,
   `VK_IMAGE_USAGE_STORAGE_BIT`, named `"average"`, into `average_`.
3. `MakePipeline`: the set layout with binding 1, a storage image, too; the allocator with two storage images; the
   average's view written at binding 1 in `GENERAL`.
4. `ExecuteIteration`: this frame's bounces, `1u` while the frame's index is below `previewFrames_`, else `bounces_`.
   An `AccumulationKey` with `extent` the target's size and `maxBounces` those bounces; `NextAccumulationFrame()` of
   `accumulated_`, the key and `samples_`. The push: the frame's index, `seed_`, `samples_`, the bounces, the step's
   `weight`, and `1u` if the step's `reset`, else `0u`. On a reset, log the frame and the bounces.
5. On frame 0, the average from `UNDEFINED` to `GENERAL`; on every later frame, `RecordMemoryBarrier()` from the
   compute shader's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its read and write.
6. `box.comp`: the binding of `average`, `rgba32f`. After the estimate: the mean is the estimate; if `reset` is 0, the
   mean is the average read with `imageLoad()` plus the estimate less it, times `weight`. `imageStore()` the mean into
   the average, and, clamped, into the picture.

@rules
the average `R32G32B32A32_SFLOAT`, read and written by the shader in `GENERAL` | Lesson 138, Step 5: an 8-bit history stops getting better and drifts. The shader declares it `rgba32f` (the README).
the weight and the reset from `NextAccumulationFrame`, the key's `maxBounces` this frame's bounces | measured with the key's bounces always `bounces_`: the preview is never thrown away, the ceiling 0.0907, and "The ceiling is lit by the walls, and the preview is thrown away" fails (run a14). With the picture this frame's estimate alone, the ceiling's grain 0.1075; with every frame weighing one half, 0.0625: "Sixteen frames are averaged" fails (runs a12, a13).
the average from `UNDEFINED` on frame 0; a memory barrier, compute shader storage writes to reads and writes, on every later frame | each frame reads what the last wrote. Measured without the barrier: every check passed, every value the same, and the layer, 1.4.357, with synchronization validation on, reported nothing (run a17): the framework waits for each frame's fence before the next frame begins (Lesson 37, Step 19). Checked only by reading it.
a reset replaces the average without reading it | measured with the reset ignored: every check passed, every value the same (run a15): the weight at a reset is 1, so `before + (estimate - before) x 1` is the estimate whenever `before` is a small finite number, as the fresh image held here. An image from `UNDEFINED` may hold anything: a large value rounds the estimate away (`before` 1e8 gives 0), an infinity or a NaN gives NaN. Checked only by reading it.

@checks

@hint
Lesson 136's App A kept its running mean by hand in the same kind of image and barrier; here the weight comes from
`NextAccumulationFrame`, so the shader only applies it. The key's other fields, the camera and the scene's version,
stay at their defaults: nothing here [[moves]]. The trap: put this frame's bounces in the key, not the option.

@pseudo
MakeImages: ... then average_ = ImageBuilder: target's size,
            R32G32B32A32_SFLOAT, STORAGE, "average"
MakePipeline: binding 1 storage image too; 2 storage images;
              write average view (GENERAL) at 1

ExecuteIteration:
    bounces = frame.Index() < previewFrames_ ? 1 : bounces_
    key.extent = target's size; key.maxBounces = bounces
    step = NextAccumulationFrame(accumulated_, key, samples_)
    push = {Index(), seed_, samples_, bounces, step.weight, step.reset}
    step.reset: log "frame K: the average starts over, B bounces"
    frame 0: average UNDEFINED -> GENERAL
    else: RecordMemoryBarrier(compute, storage write ->
                              compute, storage read | write)
    then as before

box.comp, after the estimate:
    mean = estimate
    if push.reset == 0:
        before = imageLoad(average, pixel).rgb
        mean = before + (estimate - before) * push.weight
    imageStore(average, mean); imageStore(picture, clamp(mean, 0, 1))

@mine

@seen All five stages pass, 7 of 7: App A is done. The left half is speckled after 16 frames, the right half smooth.

## Step 15 · App B: the app, and a device that can trace {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `ManyLamps.hpp` and `ManyLamps.cpp`. The class
`Apps::ManyLamps` declares two options of its own, `--samples` (lamps chosen a pixel, 64) and `--seed` (mixed into
every pixel's random numbers, 140); makes the same device as App A's Step 9; and each frame clears the target to one
dark grey and leaves it in the layout the framework expects.

@idea
1. **The same start as App A.** The class, `main`'s one line, two options declared in the constructor, and one step of
   `Setup`, the device: the three extensions and three features of ray queries, and a queue family that can draw, for
   the blit, and dispatch (Step 9).
2. **The frame starts from nothing**, as in Step 9: the target from `UNDEFINED`, cleared, on to its `FinalLayout()`, and
   one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `ManyLamps.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::ManyLamps`.
2. `ManyLamps.hpp`: the class `ManyLamps`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration`, and two `uint32_t` members, `samples_` of `64u` and `seed_` of `140u`.
3. `ManyLamps.cpp`: the constructor passes `"ManyLamps"` and a brief to `App`, then
   `AddOption()` of `"samples"` and of `"seed"`.
4. `Setup`: `RunSteps()` of one step, `"device"`, as Step 9's.
5. `ExecuteIteration`: as Step 9's: begin, the target to `TRANSFER_DST_OPTIMAL`, cleared to `0.1f` grey, on to its
   `FinalLayout()`, end, and return what `Submit()` returns.

@rules
the class `Apps::ManyLamps` in `Source/ManyLamps.hpp` and `Source/ManyLamps.cpp`; the options `samples` 64 and `seed` 140 | the README's names; the checks run with the defaults, and all 21 seeds tried passed (Step 6).
the three extensions and the three features | the shader asks ray queries for its camera rays and shadow rays, as in Step 9.

@checks Stage 3 first looks for `Source/Shaders/lamps.comp`, which Step 16 writes: no check is read until then.

@hint
Step 9's files, with two options in place of four and the class's own name.

@pseudo
main: return Run<Apps::ManyLamps>(argc, argv)
ManyLamps(): App("ManyLamps", "A floor under 64 little lamps: ...")
    AddOption("samples", "Lamps chosen a pixel", samples_)            64
    AddOption("seed", "Mixed into every pixel's random numbers", seed_) 140
Setup: RunSteps("Setup", {"device": as Step 9})
ExecuteIteration: as Step 9: clear the target to grey, FinalLayout(), submit

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/lamps.comp`, which Step 16 writes.

## Step 16 · The floor, three balls, and the view from above {think}

@job
`BuildScene`: two bottom levels, the floor `MakePlane(8, 1)` and the ball `MakeSphere(1, 48, 24)`; four [[instances]], the
floor as it is, custom index 0, and the ball scaled to 0.2 at the README's three places, custom indices 1 to 3; the top
level. `MakeBuffers`, for now only the picture, with the width and samples checked as in App A. `MakePipeline`: the
set, the picture at binding 0 and the top level at 1; the groups; the pipeline from `Shaders/lamps.comp` with 20 bytes
of push constants. Each frame pushes its index, the seed, the samples, and a count and total of 0 for now; dispatches;
blits. `Shaders/lamps.comp`, new: the README's first lines and constants, but for the table and the list, and `kPi`.
Each pixel looks straight down at its point of the floor, x and z from -2 to 2 in each half; what it meets is drawn flat
in its albedo, and black where it meets nothing.

@idea
1. **The lamps are not in the scene.** No ray of this app needs to meet a lamp: the camera looks down on them from
   above, where they are unlit, and the shadow rays stop short of them. So the top level holds the floor and the balls
   only, and the lamps live in a table the shader reads (Step 17).
2. **A [[view]] from straight above.** Each half's pixel is a point (x, z) of the floor, its centre from -2 to 2: a ray
   from height 5 straight down. Every pixel of a half is 4 / 256 of the floor wide, so the check regions are places on
   the floor: a column of lamps every 0.5, 32 pixels.
3. **The rest is App A's.** The bottom levels and [[instances]] as Step 10, the picture, set, pipeline and blit as Step 11,
   `Trace` as App A's.

@plan
1. `ManyLamps.hpp`: the struct `Push`: `uint32_t` `frame`, `seed`, `samples`, `count` and a `float` `total`; private
   `BuildScene()`, `MakeBuffers()` and `MakePipeline()`; the members `floor_`, `ball_`, `scene_`, `picture_`,
   `setLayout_`, `sets_`, `set_`, `shade_` and `groups_`.
2. `ManyLamps.cpp`: `kGroup` of `8u`, a `static_assert` that `Push` is `20u` bytes, and `kBalls`, the three centres.
   `Setup`: three more steps, `"scene"`, `"buffers"` and `"pipeline"`.
3. `BuildScene`: Step 10's two lambdas; `MakePlane()` of `8.f` and `1u` into `floor_`, `MakeSphere()` of `1.f`, `48u`
   and `24u` into `ball_`; the floor with the identity and custom index `0u`; each ball `glm::scale()` by `0.2f` of
   `glm::translate()` to its centre, custom index one more than its place in `kBalls`; `BuildTopLevel()` into `scene_`.
4. `MakeBuffers`: the checks of Step 11 (twice the height; `samples_` not 0), and the picture as Step 11's.
5. `MakePipeline`: the set layout of binding 0, a storage image, and 1, an acceleration structure; the allocator, the
   set, the picture at 0 and the scene at 1; the groups as Step 11's, logged with the samples; the pipeline from
   `"Shaders/lamps.comp"` with a push range of the size of `Push`, into `shade_`.
6. `ExecuteIteration`, in place of the clear: a `Push` of the frame's `Index()`, `seed_`, `samples_`, `0u` and `0.f`;
   the dispatch and the blit as Step 11's.
7. `lamps.comp`: the README's first lines and constants, but for the struct `Lamp`, the two buffers and `kPi`; App A's
   `Trace()`.
8. `main`: the pixel; outside, return. `at`, its point of the floor: the pixel's centre in its half, from -1 to 1, times
   `kHalfView`. `Trace()` from (at.x, `5.0`, at.y) straight down, `tmax` `10.0`. Nothing: black, and return. Else the
   point, its normal (+y for the floor, from the ball's centre for a ball) and its albedo; for now `imageStore()` of the
   albedo.

@rules
the floor custom index 0, the balls 1 to 3 at the README's places; the lamps not in the scene | the shader takes a ball's centre as `kBalls[index - 1]`; the checks read the floor where these numbers put it. A lamp in the scene would be met by the camera rays from above, and would stand in the way of other lamps' shadow rays: a different picture from the one the checks were measured on. Not measured: checked only by reading it.
each half x and z from -2 to 2, from straight above | the checks' regions are places on this floor: the strips under columns 2 and 6, and the floor near the bright lamp of fixture 45. No run here [[moves]] them: checked only by reading it.

@checks "Lamps chosen by power leave less grain" passes here by accident: a flat colour has no grain. It fails at Step 18, when the floor is lit but both halves still choose uniformly, and passes for good at Step 19.

@hint
Step 10's `BuildScene` and Step 11's `MakePipeline` are most of it. The [[view]] needs no camera matrix: `at` is the
pixel's point of the floor, and the ray goes straight down from above it.

@pseudo
BuildScene: floor = MakePlane(8, 1); ball = MakeSphere(1, 48, 24)
    add(identity, 0, floor); for i in 0..2:
        add(scale(translate(one, kBalls[i]), 0.2), 1 + i, ball)
    scene_ = BuildTopLevel(records, "scene")
MakeBuffers: the checks; picture_ as Step 11's
MakePipeline: bindings 0 storage image, 1 acceleration structure;
              groups, pipeline "Shaders/lamps.comp", push sizeof(Push)
ExecuteIteration: push = {Index(), seed_, samples_, 0, 0}; dispatch; blit

lamps.comp main:
    at = (((x mod half, y) + 0.5) / (half, height) * 2 - 1) * kHalfView
    eye = (at.x, 5, at.y)
    hit = Trace(eye, (0, -1, 0), 10, t)
    nothing: black; return
    p = eye - (0, t, 0); n = floor ? +y : normalize(p - kBalls[hit - 1])
    albedo = floor ? kFloorAlbedo : kBallAlbedo
    imageStore(albedo, 1)          (for now)

@mine

@seen Every stage runs now. Both halves show the grey floor and the three white balls from above, flat. 1 of 7: "Lamps chosen by power leave less grain" passes by accident, since a flat colour has none.

## Step 17 · The lamps' table: slots handed out and taken back {think}

@job
The lamps, and the table the shader reads them from. `ManyLamps.hpp`: the counts `kFixtures` (64), `kLit` (48),
`kChanged` (8) and `kNone`; the structs `Lamp` and `LightList` as the README gives them; the buffers `table_` and
`list_`; the allocator `slots_`, `BindlessIndexAllocator(kLit + kChanged x 1, 1)`, and `slotOf_`, each fixture's slot or
`kNone`. `MakeBuffers` makes the table, 56 lamps, and the list, one `LightList`, both host buffers of storage, and logs
the table's size; the set gains them at bindings 2 and 3. `LightColumn` gives each of a column's 8 lamps a slot and
writes it into the table there; `DarkenColumn` gives each one's slot back; `WriteList` writes every lit lamp's slot and
the running total of their weights. Each frame follows the README's schedule, writes the list, logs the lamps lit and
the slots waiting, pushes the count and the total, and after its `Submit` calls `EndFrame`. `lamps.comp`: the table and
the list; a pixel right under a lit lamp's square shows the lamp's colour. A lamp with no slot to take ends the frame
with `OutOfMemory`, `the lamp table is full: no slot for lamp F`.

@idea
1. **An index instead of a binding.** [Lesson 41](lesson:41#step-1)'s idea (Step 1 there): the shader reads a lamp by
   its slot in one table, bound once, and the list tells it which slots hold the lamps lit now. A lamp put out leaves
   its slot's bytes where they were; nothing reads them, since the list no longer names the slot.
2. **Slots handed out and taken back.** `Acquire` gives a free slot, or nothing when there is none; `Release` gives one
   back and says false if it was not handed out; `EndFrame`, once a frame after the frame's last `Release`, lets a slot
   given back be handed out again once the frames in flight have passed ([Lesson 41](lesson:41#step-2), Step 2). Slots
   given back are handed out before slots never used (Lesson 41, Step 9).
3. **One frame in flight.** Your framework keeps one frame in flight ([Lesson 37](lesson:37#step-19), Step 19), and
   the allocator is told so, as Lesson 41's rule asks: a slot given back in frame N may be handed out at N + 1. The
   framework waits for each frame's fence before the next begins, so here even 0 would be safe (run b12); with frames
   overlapping it would not ([Lesson 41](lesson:41#step-3), Step 3). The allocator is made with 1 frame in flight, and the table holds the lamps lit plus those changed in a frame times 1:
   48 + 8 = 56 ([Lesson 41](lesson:41#step-5), Step 5).
4. **The schedule.** Frame 0 lights columns 0 to 5. Every later frame k puts out column `(k - 1) mod 8` and lights
   column `(k + 5) mod 8`. The figure shows the slots: column 6 takes the slots never used, 48 to 55; from frame 2 on,
   each column lit takes the 8 slots given back the frame before.
5. **The list, every frame.** The lit fixtures in order, each its slot, and the running total of the lamps' weights
   over the total, for Step 19. The CPU writes both buffers through their mappings, so it flushes them
   ([Lesson 16](lesson:16#step-13), Step 13).

@figure slots

@plan
1. `ManyLamps.hpp`: the four counts as constants of the class, static and constant-evaluated; `Lamp` and `LightList` as the README; private
   `LightColumn()` and `DarkenColumn()` given a column, and `WriteList()` returning a `float` result and giving the
   count through a reference; `table_` and `list_`, optional `Buffer`s; `slots_`, a `BindlessIndexAllocator` of
   `kLit` plus `kChanged` times 1 slots and `1u` frame in flight; `slotOf_`, an array of `kFixtures` slots.
2. `ManyLamps.cpp`: `kColumns` of `8u`; `static_assert`s that `Lamp` is `32u` bytes and `LightList` `512u`;
   `FixtureLamp()`, given a fixture, the README's lamp. The constructor fills `slotOf_` with `kNone`.
3. `MakeBuffers`: after the picture, a `HostBuffer()` of `slots_.Capacity()` zeroed `Lamp`s, usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"lamp table"`, into `table_`; one of one zeroed `LightList`,
   `"light list"`, into `list_`; log the table's slots.
4. `MakePipeline`: bindings 2 and 3, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`; the allocator with two storage buffers; each
   buffer written whole, `VK_WHOLE_SIZE`, at its binding.
5. `LightColumn`: for each fixture of the column, `slots_.Acquire()`; none: return `OutOfMemory` with the message;
   `table_`'s `Write()` of its `FixtureLamp()` at the slot times the size of a `Lamp`; keep the slot in `slotOf_`.
   `DarkenColumn`: for each fixture of the column, `slots_.Release()` of its slot; false: return `InvalidArgument`;
   its slot `kNone`.
6. `WriteList`: for every fixture with a slot, in order, add its weight to the total, put its slot and the total in the
   list; then every running total over the total; `Write()` the list; `Flush()` both buffers; return the total.
7. `ExecuteIteration`, first: frame 0 lights columns 0 to 5; frame k after puts out column k less 1, modulo 8, and lights
   column k plus 5, modulo 8; any error, returned. `WriteList()`; log the frame, the count and `slots_.Pending()`; the push
   with the count and the total. After `Submit()`: its error returned; else `slots_.EndFrame()`, and success.
8. `lamps.comp`: the struct `Lamp`, the table and the list as the README gives them. In `main`, before the camera ray:
   for each of the `count` lamps of the list, if `at` is within its half side of its centre in x and in z, store its
   light over its largest channel and return.

@rules
`BindlessIndexAllocator(56, 1)`: 48 lit, plus 8 changed a frame times 1 frame in flight | Lesson 41, Step 5's size. Measured with 48 slots: frame 1 finds no slot for lamp 6, `OutOfMemory`, and stage 4 stops (run b11).
`EndFrame` once a frame, after the frame's last `Release` | measured with no `EndFrame`: no slot given back is handed out again, frame 2 finds no slot for lamp 7, and stage 4 stops (run b10).
the list built every frame from the slots `Acquire` gave the lit lamps | measured with the list taken as slots 0 to 47: on the last frame it names slots 16 to 23, column 2's, put out, and leaves out 48 to 55, column 6's: the strip under column 2 0.3302, under column 6 0.1817; "The lamps put out are out" and "The lamps lit in recycled slots shine" fail (run b08). With a lamp put out kept in the list, column 2 0.3134 (run b09).
1 frame in flight, the framework's own count | Lesson 41's rule: a slot given back may be handed out only after the frames in flight. Measured with 0: every check passed, every value the same (run b12): this framework waits for every frame, so no frame still reads a slot handed out again at once. With frames overlapping, Lesson 41, Step 3 measured frames drawing the next frame's texture; checked here only by reading it.
the buffers flushed after the CPU's writes | Lesson 16: memory that is not coherent needs it. This GPU's host memory is coherent, so nothing here shows a missing flush; checked only by reading it.

@checks

@hint
Lesson 41's class does the bookkeeping: `Acquire` returns a `std::optional<uint32_t>`, and `Release` a `bool` that
must be used. The table is written one lamp at a time with `Write`'s offset in bytes. The trap: a lamp's slot is
whatever `Acquire` gave it, not its fixture's number nor its place in the list: keep it beside the fixture.

@pseudo
slots_ = BindlessIndexAllocator(kLit + kChanged * 1, 1); slotOf_ all kNone

LightColumn(c): for f = c, c + 8, ... < 64:
    slot = slots_.Acquire(); none: Failed(OutOfMemory, "the lamp table
        is full: no slot for lamp f")
    table_.Write(FixtureLamp(f), at slot * sizeof(Lamp)); slotOf_[f] = slot
DarkenColumn(c): for f = c, c + 8, ...:
    Release(slotOf_[f]) false: Failed(InvalidArgument); slotOf_[f] = kNone
WriteList(out count): for f in 0..63 with a slot:
    total += weight(f); slot[count] = slotOf_[f]; cdf[count] = total
    count += 1
    cdf[i] /= total for every i; Write the list; Flush both
ExecuteIteration: k = Index()
    k == 0: LightColumn(0..5)
    else: DarkenColumn((k - 1) % 8); LightColumn((k + 5) % 8)
    total = WriteList(count); log; push = {k, seed_, samples_, count, total}
    ... record, submit; then slots_.EndFrame()

lamps.comp main, first: for i < push.count:
    lamp = table.lamp[list.slot[i]]
    |at - lamp.centre.xz| < halfSide in both: store light / max; return

@mine

@seen The lamps appear over the flat floor: 48 small squares in their colours, columns 1 and 2 empty, put out in frames 2 and 3. The log says 48 lamps lit and 8 slots waiting from frame 1 on (the finished app's log, `renders/reference-b.log`). Still 1 of 7: the floor is not lit yet.

## Step 18 · One lamp a sample, chosen uniformly {think}

@job
`lamps.comp`: each pixel's light by next event estimation, one lamp a sample, in both halves. `samples` times: a lamp
chosen uniformly from the list by `Choose`, entry `min(floor(u x count), count - 1)` with the chance `1 / count`; a point
on it, x and z each from a number of its own; from `OffsetRayOrigin` of the point, `d`, `w`, `cos(theta)` and
`cos(theta')`; nothing if either cosine is 0 or below or a shadow ray along `w` to `d x (1 - 1e-4)` meets anything; else
`albedo / pi x light x cos(theta) x cos(theta') x area / d^2 / chance`. The pixel is the sum over `samples`, clamped.

@idea
1. **One lamp a sample.** The light at a point is the sum over the 48 lamps of App A's next event, one lamp each. A
   sample that picks one lamp, with the chance p, and divides by p, averages that sum: each lamp's term comes up p of
   the time and counts 1 / p times over. Uniformly, p is `1 / 48`.
2. **Then the point, as in App A.** Inside the chosen lamp, a point uniform over its square, the pdf `1 / area`, turned
   into solid angle as Step 2: the weight is Part 1's, with this lamp's light, size and place, over its chance.
3. **The same random numbers as App A**, Lesson 139's `PixelRng`, and Lesson 129's `OffsetRayOrigin` for the shadow
   rays, which start at the point and stop short of the lamp.

@figure choose

@plan
1. `lamps.comp`: `kPi`; the README's `PcgHash()`, `NextUint()`, `NextFloat()`, `PixelRng()`; `OffsetRayOrigin()`.
2. `Choose()`, given a number and an `out` chance: the chance `1.0` over `count`; return the list's slot at the
   smaller of the number times `count`, as a `uint`, and `count` less one.
3. `main`, in place of Step 16's flat colour: the origin, `OffsetRayOrigin()` of the point and normal; the stream as
   App A's; a sum from 0.
4. `samples` times: the lamp of the table at `Choose()` of `NextFloat()`; a point on it, its x and z each the
   centre's plus twice a `NextFloat()` less one, times its half side, at its height; its area, four times the half side
   squared; `toLamp`, `d2`, `d`, `w`; `cosTheta` the normal's `dot()` with `w`, `cosLamp` the y of `w`.
5. If either cosine is 0 or below, or `Trace()` from the origin along `w` to `d` times one less `0.0001` meets anything, go
   on to the next sample; else add the albedo over `kPi` times the lamp's light, `cosTheta`, `cosLamp` and the area,
   over `d2` and over the chance.
6. `imageStore()` of the sum over `samples`, clamped to at most 1.

@rules
each sample divided by its lamp's chance, `1 / count` | measured with the chance left out: the floor near the bright lamp 0.0111, and "Each lamp's light is weighed by its area and its cosines" fails (run b04).
the point's weight, `albedo / pi x light x cos(theta) x cos(theta') x area / d^2` | measured: the area left out, the region white, 1.0000 (run b05); the cosine at the lamp left out, 0.6724 (run b06), each failing "Each lamp's light is weighed by its area and its cosines"; `d` for `d^2`, the strip under column 2, lit by lamps further away, 0.1651: "Light falls off with the distance squared" fails (run b07).

@checks "Lamps chosen by power leave less grain", which passed by accident since Step 16, fails now: the right half still chooses uniformly, and its region's grain is 0.2052. Step 19 makes it pass.

@hint
App A's `LampSeen` is most of the loop: the lamp's numbers come from the table instead of constants, and the weight is
divided by the lamp's chance. `continue` skips to the next sample.

@pseudo
Choose(u, out chance): chance = 1 / count
    return list.slot[min(uint(u * count), count - 1)]

main, after the point, its normal and albedo:
    origin = OffsetRayOrigin(p, n); rng = PixelRng(...); sum = 0
    repeat samples times:
        lamp = table.lamp[Choose(NextFloat(rng), chance)]
        a = 2 NextFloat(rng) - 1; b = 2 NextFloat(rng) - 1
        onLamp = lamp.centre + (a halfSide, 0, b halfSide)
        area = 4 halfSide^2; toLamp, d2, d, w
        cosTheta = dot(n, w); cosLamp = w.y
        either <= 0, or Trace(origin, w, d * (1 - 1e-4)) meets: next
        sum += albedo / pi * lamp.light * cosTheta * cosLamp
               * area / d2 / chance
    imageStore(clamp(sum / samples, 0, 1), 1)

@mine

@seen Both halves are lit by the lamps, one chosen uniformly a sample: pools of coloured light, the brightest round the bright lamps, the balls' shadows, and the dark band under columns 1 and 2. 6 of 7: near the bright lamp of fixture 45 the right half's grain is 0.2052, about as grainy as the left half's region (0.2243), until Step 19.

## Step 19 · Lamps chosen by their power, on the right {think}

@job
`lamps.comp`: the right half chooses its lamps by power. `Choose` takes whether to: uniformly as before, or the first
entry of the list whose running total `cdf` is above the number, found by a binary search, with the chance of that
lamp's `weight` over `push.total`. The pixel is in the right half when its x is at least half the width.

@idea
1. **Draw where the light is.** Lesson 137 drew directions in proportion to a map's light by a prefix sum and a search
   ([Lesson 137](lesson:137#step-17), Step 17). Here the table has 48 entries: the running total of the lamps' weights,
   their brightness times their area, over the total, made by the CPU each frame (Step 17).
2. **The first entry above u.** A number u from 0 to just under 1 falls in one step of the running total; that step's
   lamp is chosen, and its width is its weight over the total: its chance. A binary search halves the range until one
   entry is left: 6 steps for 48.
3. **Divided by its own chance.** A bright lamp is chosen often and each time counts little; a dim one rarely, and
   counts much. Every lamp's term is still averaged once over: the two halves agree on the mean, and differ in grain.
   Near the bright lamp of fixture 45, chosen uniformly only 1 time in 48, the left half's samples stray far more.

@plan
1. `Choose()`: a `bool` `byPower` before the chance. If not `byPower`, as before. Else `lo` of `0u` and `hi` of
   `count` less one; while `lo` is below `hi`: `mid` their mean, rounded down; if the number is below the list's `cdf` at
   `mid`, `hi` is `mid`, else `lo` is one more than `mid`. The chance is the weight of the table's lamp at the list's slot at `lo`,
   over `push.total`; return that slot.
2. `main`: `byPower` if the pixel's x is at least half the width; pass it to `Choose()`.

@rules
the first entry whose `cdf` is above u, its chance the lamp's weight over the total | measured with the right half divided by `1 / count` though it chooses by power: the bright lamp counted too often, the region near it white, 0.9994, and "Lamps chosen by power are divided by their own chance" fails (run b02). With the running totals not divided by the total (8.25 in the last frame), every u falls in one of the first five entries, the lamps of row 0, far from the region: 0.0121 (run b03).
by power on the right, uniformly on the left | measured with the right half uniform too: its grain 0.2052, and "Lamps chosen by power leave less grain" fails (run b01); with the left half by power too, the left region's grain 0.1084 and "Lamps chosen uniformly leave more grain" fails (run b13).

@checks

@hint
Lesson 137's search over a row's prefix sum is the same loop. The list's `cdf` ends at exactly 1, the total over the
total, so every number below 1 finds an entry.

@pseudo
Choose(u, byPower, out chance):
    not byPower: as before
    lo = 0; hi = count - 1
    while lo < hi:
        mid = (lo + hi) / 2
        if u < list.cdf[mid]: hi = mid else: lo = mid + 1
    chance = table.lamp[list.slot[lo]].weight / push.total
    return list.slot[lo]

main: byPower = x >= half; lamp = table.lamp[Choose(u, byPower, chance)]

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The right half's grain near the bright lamp is 0.0992, the left's 0.2243.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 140
RunApps.bat 140
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display.
Every picture check is a range that held for 21 seeds (Step 6); another GPU's arithmetic and rounding should stay inside
them, but has not been tried.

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
