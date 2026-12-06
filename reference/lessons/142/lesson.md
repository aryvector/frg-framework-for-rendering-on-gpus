lesson: 142
title: Russian roulette
emoji: 🎲
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 141, about ten minutes. A colleague draws three directions from the lobe and one from the light,
and their MIS estimate comes out almost three times the answer under the large light. Before you open a hint, say how
much of the weight three lobe samples get together.

@fixit 141a

# Before you start

@outcome
How a path ends. Stopped after a fixed number of bounces, it leaves light out; given every bounce it could need, it costs
rays no one can afford. **Russian roulette** ends paths at random and divides the survivors' **throughput** by their
chance of surviving: no limit, no light left out, and far fewer rays. Measured first, on the course's GPU, with a
program in plain Vulkan: a furnace, a closed box whose walls all emit and reflect the same, so the exact answer is
known, in four bands: a limit of 4, a limit of 64, roulette from the first bounce, and roulette after 3 sure bounces;
then three mistakes, and what sure bounces buy. Then two apps of yours on your framework, checked by `RunApps`. App A
stands you inside a box of mirrors, where light goes round for dozens of bounces: on the left every path stops after
three walls, on the right Russian roulette lets it go on, every wall lit by multiple importance sampling and the frames
averaged. App B is a poster of the furnace's four bands: their noise, every pixel's standard error, and each band's
time on the GPU.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Where to stop a path {background}

The box runs from -1 to 1 on every axis, the camera at its centre. Every wall emits `E` = 0.1 and [[reflects]] `a` = 0.8 of
what reaches it, so a path brings back 0.1 from the first wall it reaches, 0.1 x 0.8 from the second, 0.1 x 0.8^2 from
the third, and so on for ever: `E / (1 - a)` = 0.5 in all, at every pixel.

The path's **throughput** is what the next wall's light is multiplied by: 1 at the start, times 0.8 at each wall.

@figure walls

A path stopped after 4 bounces has reached 5 walls: `E (1 + a + a^2 + a^3 + a^4)` = 0.336, a third of the light missing,
the same in every pixel. That is **bias**: no number of samples fixes it. Stopped after 64, it is right to six digits,
0.4999997, and costs 65 rays a path, most of them bringing back almost nothing: the 65th wall adds 0.1 x 0.8^64, less
than a millionth.

## Step 2 · Russian roulette {background}

At each wall, after its light is added, draw a random number: with chance 0.2 the path ends; with chance 0.8 it goes on,
and its throughput is divided by 0.8.

@figure roulette

Why it is still right: whatever the rest of the path would bring back, `X` on average, is now 0 with chance 0.2 and
`X / 0.8` with chance 0.8, and `0.8 x X / 0.8` is `X`. Every wall still counts in full on average, with no limit at all.
How long a path runs: it reaches a first wall for sure and each next one with chance 0.8, 5 walls on average, 5 rays.

What it costs: a path's light is now random. Here the division by 0.8 cancels the wall's 0.8 exactly, so the
throughput stays 1 and a path brings back 0.1 for each wall it reaches: 0.1 if it ends at the first, 1.2 if it reaches
twelve. Worked out, the number of walls spreads by `sqrt(0.8) / 0.2` = 4.47, so one path spreads by 0.447 and 16 by
0.112.

**Sure bounces first**: play the roulette only after the first few walls. Band D reaches 4 walls for sure, 0.295 of the
light without any noise, and only the rest is random; there each wall adds 0.1 x 0.8^3 = 0.0512, 0.512 times what it adds
in band C, so the spread is 0.512 times band C's, 0.057, for 3 rays a path more.

## Step 3 · Measured: the four bands {background}

Part 1's shader, `renders/shaders/shader.comp`, 256 by 128, 16 paths a pixel, then 256; each band's mean and spread taken as an
app's region checks take them, and its rays a path from the shader's own counters (`renders/measure142.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-15

@image 142-given.png,142-many.png Left: 16 paths a pixel, as Part 1's shader draws them. Right: 256. Bands A to D, left to right.

Band A came out 0.3373 and band B 0.4980: the 8-bit steps nearest 0.3362 and 0.4999997, 86 and 127 of 255, with no
spread at all. Band C came out 0.5025 at 5.02 rays a path, spread 0.1119, the 0.112 worked out; band D 0.4995 at 7.99
rays, spread 0.0568. With 256 paths both spreads fell four times, 0.0279 and 0.0142, the square root of 16. Band B spent
65 rays a path, 13 times band C's, for an answer no more right. The validation layer (1.4.357, on lavapipe, a software GPU, Vulkan 1.4.318) reported
no error in any run; the program's messenger takes only errors.

These numbers come from one stream of random numbers, and your apps will draw others. Your apps' checks are ranges,
and Step 6 measures how far other numbers, and a GPU that rounds another way, [[move]] what they read.

## Step 4 · Measured: three mistakes, and what sure bounces buy {background}

@terminal renders/make.out 16-45

| The change | Band C | Band D |
|---|---|---|
| the throughput not divided by 0.8 | 0.2780 | 0.3859 |
| divided by 0.2, the chance of ending | 8191 of 8192 pixels white | 8190 of 8192 white |
| the survival test the wrong way round | 0.1247, 1.25 rays a path | 0.3082, 4.25 rays a path |

- **Not divided**: each wall past the first now counts 0.8 x 0.8 of the one before, `0.1 / (1 - 0.64)` = 0.278 in band C.
  The paths that ended are never made up for.
- **Divided by 0.2**: each survivor carries 4 times its share: every wall past the first counts 4 times the one before,
  and the sum never settles. White.
- **The wrong way round**: paths end with 0.8 and survive with 0.2, 1.25 walls on average, and each survivor is divided
  by 0.8, not 0.2: `0.1 / (1 - 0.2)` = 0.125.

@figure sure

What a target noise costs is the rays a path times the spread squared. Every sure bounce paid here: 0.0629 for band C,
0.0258 for 3 sure bounces, 0.0047 for 8. That is this box: every path is the same until the roulette makes it random,
which is why band B has no spread at all. In a real scene the sure bounces' own directions are random too, and a path's
first few bounces carry the most light, which is why renderers start the roulette after a few bounces, not at the first.

## Step 5 · Two apps: a mirror box, and a variance poster {background}

Steps 1 to 4 measured the roulette in a furnace, with a program in plain Vulkan. Now two apps of yours, on your
framework: one where deep bounces are the picture, and one that puts the four ways of ending a path side by side.

**App A, a mirror box.** You stand inside a closed box, -1 to 1 on every axis, whose six walls are metal: five sharp
mirrors and a rough floor, two of the mirrors tinted, gold on the left and blue on the right. A strip of light runs
along each of the box's twelve edges, and a small ball of light hangs inside. Every mirror shows every other, so the
strips and the ball are seen again and again, further and further down a corridor that has no end: light goes round
this box for dozens of bounces, and every wall gives back most of what reaches it. The same camera twice, 512 by 256:

- On the **left**, every path **stops after its third wall**: the first few reflections are there, the deep ones are
  black, and the whole panel is darker than the box is.
- On the **right**, every path **goes on**: three walls sure, then Russian roulette at every wall, with the chance of
  going on taken from the path's own throughput, at most 0.95, as production renderers take it (Step 13).

At every wall a path reaches, the ball's light is found both ways, by a point chosen on the ball and by the direction
the wall's lobe chose, each weighed by the balance heuristic: [Lesson 141](lesson:141#step-14)'s MIS (Step 14 there),
now at every bounce of a path. And the frames are averaged into one picture with your framework's
`NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8): 16 frames of 16 paths a pixel.

**App B, a variance poster.** Part 1's furnace again, with the camera at its centre and the box's walls worked out in
the shader, so that every pixel's exact value is known: 0.5. Four bands of 128 columns, the four ways of Step 3: A
stops after 4 bounces, B after 64, C plays the roulette from the first wall, D after three sure bounces. Under each
band, two more things the poster shows: every pixel's **standard error**, worked out from its own 16 paths as
[Lesson 136](lesson:136#step-2) taught it (Step 2 there), and a **bar**: the band's time on the GPU in the frame before,
measured with your framework's timestamps ([Lesson 80](lesson:80#step-9), Step 9), as a share of the longest band's.

@figure poster

@image 142-reference-a.png,142-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 256, three walls and Russian roulette; App B, 512 by 320, the four bands, their standard errors and their times.

What the two pictures hold, from the finished apps' runs (`renders/appvariants.out`, `renders/times.out`):

- **App A.** At the corridor's far end, beyond the third [[reflection]], the left panel reads 0.0081 and the right 0.3222:
  the light of the fourth bounce and every one after it, which the left panel leaves out. Under the ball, the rough
  floor's glow reads 0.4236 on the left and 0.5785 on the right: deep bounces light the floor too. Each of the 16
  frames is 16 paths a pixel; averaged, the right panel's floor spreads by 0.0766, where one frame's spread by 0.1945
  (Step 13).
- **App B.** The four bands read 0.3373, 0.4980, 0.5001 and 0.5001: bands A and B Part 1's values exactly (Step 3); C
  and D, with other random numbers, 0.5001 both, where Part 1 had 0.5025 and 0.4995. Bands C and D's
  standard errors, times 4, average 0.4226 and 0.2173: each pixel, from its own 16 paths, says its mean strays by about
  0.106 or 0.054, a little below the 0.1128 and 0.0570 the pixels spread by across the bands. A standard error worked
  out from 16 paths is itself a little low on average: the square root of a variance that is right on average comes
  out low on average.
- **The times.** On this GPU, in frame 1, band A took 2.4 to 3.3 ms, band B 27.1 to 33.8, band C 9.9 to 12.3 and
  band D 11.0 to 13.5 (three runs). Band B's 65 walls a path cost the most, as they should. But band C traces 5 walls a
  path on average, as many as band A, and took 3.5 to 4.5 times as long. Why was not measured here; a likely reason is
  that a GPU runs the invocations of a group side by side, and a group's paths take as long as its longest. A
  roulette's cost is measured in time, not only in rays.

## Step 6 · Measured: other seeds {background}

Your shaders will draw other numbers than the finished apps' shaders did. Both apps take a `--seed`, mixed into every
pixel's random numbers. Each finished app, built once against the reference framework and run as `RunApps` runs it
with the seeds 1 to 10 and with its default, 142, each region check read as `RunApps` reads it, and App B's three
bar pixels; then with its default seed and every value stored already rounded down to an 8-bit level, and rounded up,
since the specification says a GPU "should round to nearest", not that it must (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 13-14

@terminal renders/seeds.out 15-17

@terminal renders/seeds.out 38-41

Over the 11 runs of App A every region stayed inside its range: the left panel's far end from 0.0070 to 0.0113 (at
most 0.03), the right panel's from 0.3196 to 0.3266 (0.30 to 0.345), the glow from 0.4236 to 0.4305 on the left (0.41
to 0.445) and from 0.5771 to 0.5843 on the right (0.565 to 0.595), the floor's spread from 0.0766 to 0.0802 (at most
0.1). App B's too: bands A and B the same in every run, 0.3373 and 0.4980, and band A's standard errors 0; band C from
0.5000 to 0.5017 (0.49 to 0.515), its spread from 0.1103 to 0.1133 (0.095 to 0.13); band D from 0.4990 to 0.5005
(0.49 to 0.51), its spread from 0.0568 to 0.0575 (0.045 to 0.07); the standard errors, times 4, from 0.4226 to 0.4255
in band C (0.414 to 0.434) and from 0.2165 to 0.2177 in band D (0.205 to 0.23). In every run of App B the bars came out
the same three colours: band B's to the end, band C's measured, and short of three quarters of band B's.

Rounded down or up, every mean [[moved]] by at most 0.0040, one 8-bit level (band A, 0.33616 exactly, is 85.7 levels:
86 to the nearest, 85 down), and no spread [[moved]] at all; band A's standard errors, rounded up, came out 0.0039, a
level above 0, inside their range; every check passed. The range that reads band C's standard errors, 0.414 to 0.434, is one of the narrowest, 0.02
wide: it is what tells n - 1 from n, whose 0.4092 lies 0.005 below it (Step 7, run b08).

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). App A has one shader method check
and five picture checks, App B twelve picture checks. In App A, "the far end" is the corridor's far end, beyond the
third [[reflection]] (the second check), "the glow" the rough floor's glow under the ball, left and right (the third and
fourth), and "the floor's spread" the fifth check's.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 142 | the roulette: a path that goes on not divided by its chance | stage 5, 3 of 5 | the far end 0.1104, the right glow 0.4658 |
| a02 | 142 | divided by the chance of ending, not of going on | stage 5, 3 of 5 | the right panel white: the far end and the glow 1.0000 |
| a03 | 142 | the test the wrong way round: ended when the number is below the chance | stage 5, 3 of 5 | the far end 0.0385, the right glow 0.5398 |
| a04 | 142 | the roulette from the first wall, with no sure walls | passes, 5 of 5 | the far end 0.3222, the floor's spread 0.0823 |
| a05 | 142 | the left panel plays the roulette too | stage 5, 3 of 5 | the left panel's far end 0.3232, its glow 0.5786 |
| a06 | 142 | the right panel stops after three walls too | stage 5, 3 of 5 | the far end 0.0103, the right glow 0.4299 |
| a07 | 141 | MIS left out: both ways counted in full, each over its own pdf | stage 5, 1 of 5 | the glow 0.4891 and 0.6438, the floor's spread 0.1201 |
| a08 | 141 | MIS: the point on the ball over its own pdf alone | stage 5, 2 of 5 | the glow 0.4641 and 0.6175 |
| a09 | 141 | MIS: the lobe's direction that meets the ball counted in full | stage 5, 3 of 5 | the glow 0.4504 and 0.6076 |
| a10 | 141 | MIS: the point on the ball left out | stage 5, 3 of 5 | the glow 0.4009 and 0.5533 |
| a11 | 141 | MIS: the lobe's direction that meets the ball left out | stage 5, 2 of 5 | the glow 0.0808 and 0.1761, the far end 0.2057 |
| a12 | 141 | the ball's pdf with `d` where `d^2` belongs | passes, 5 of 5 | the glow 0.4296 and 0.5863 |
| a13 | 138 | the average: every frame given the weight 1 | stage 5, 1 of 5 | the floor's spread 0.1977, the far end 0.2908 |
| a14 | 138 | the average: every frame the same random numbers | stage 5, 1 of 5 | the floor's spread 0.1945 |
| a15 | 138 | the average: the key's scene version set to the frame's number | stage 5, 1 of 5 | every value as a13's: the floor's spread 0.1977 |
| a16 | 138 | the average: the update the wrong way round, `estimate + (average - estimate) x weight` | stage 5, 1 of 5 | the floor's spread 0.1882 |
| a17 | 138 | the average: `NextAccumulationFrame` called twice a frame | stage 4 | the average never taken from `UNDEFINED` |
| a18 | 138 | the average: no barrier before a frame reads the frame before's | passes, 5 of 5 | every value the same |
| a19 | the box | the floor and the ceiling swapped in the corners' order | stage 5, 2 of 5 | the glow 0.0000, the far end 0.2737 |
| a20 | the box | the floor's corners across it, not round it | stage 5, 3 of 5 | the glow 0.3881 and 0.5208 |
| a21 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 142 | the roulette: a path that goes on not divided by 0.8 | stage 5, 6 of 12 | band C 0.2779, band D 0.3863 |
| b02 | 142 | divided by 0.2, the chance of ending | stage 5, 6 of 12 | bands C and D white |
| b03 | 142 | the test the wrong way round | stage 5, 6 of 12 | band C 0.1248, band D 0.3083 |
| b04 | 142 | band D with 1 sure bounce, not 3 | stage 5, 10 of 12 | band D's spread 0.0896, its standard errors 0.3398 |
| b05 | 142 | bands C and D still ended at band B's limit, with no roulette | stage 5, 8 of 12 | bands C and D 0.4980, with no spread and no standard error |
| b06 | 136 | the pixel's estimate: its paths added, not averaged | stage 5, 6 of 12 | every band white |
| b07 | 136 | the standard error: the paths' spread, not over the square root of n | stage 5, 10 of 12 | band C's standard errors 0.9888, band D's 0.8035 |
| b08 | 136 | the variance over n, not n - 1 | stage 5, 11 of 12 | band C's standard errors 0.4092 |
| b09 | 136 | the variance: the squares without the mean taken off | stage 5, 9 of 12 | band A's standard errors 0.3490 |
| b10 | 136 | every path of a pixel the same numbers | stage 5, 6 of 12 | band C 0.4487, its spread 0.3075, no standard error |
| b11 | 80 | the timer's queries never reset | stage 4 | "query not reset" |
| b12 | 80 | band C's region never ended | stage 5, 10 of 12 | band C's bar red |
| b13 | 80 | each band's `End` recorded before its `Begin` | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b14 | 80 | the region of the four bands together never written | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b15 | 80 | all four bands timed in band A's region | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b16 | 80 | each time over the shortest band's, not the longest | stage 5, 11 of 12 | every bar to the end |
| b17 | the bands | no barrier between one band and the next | stage 4 | "WRITE_AFTER_WRITE hazard detected" |

What they show, in short:

- **The roulette (a01 to a06, b01 to b05).** Each mistake Part 1 measured in the furnace (Step 4) does the same in the
  mirror box: not divided, the deep light is too dim; divided by the chance of ending, it never settles and the
  picture is white; the wrong way round, paths end at once. The left panel playing too, or the right panel stopping
  too, leaves nothing to compare. Band D with one sure bounce is right on average but noisier, as Step 4 measured.
- **Sure walls in App A (a04).** With the chance taken from the throughput, a path's first walls are played for with
  the largest channel of a throughput that one wall has probably lowered only to about 0.9, since the walls' colours
  have a largest channel of 0.9 to 0.95 (README; not measured): few paths end there, and the far end came out 0.3222 with or without the three sure walls, the
  floor's spread 0.0823 against 0.0766. The sure walls are a rule all the same, checked only by reading it: they keep
  the right panel's first three walls exactly the left panel's, which is what makes the two panels a comparison.
- **MIS (a07 to a12).** Counted in full, each way finds the ball's light by itself, and the two together count it twice
  where both reach it: the rough floor's glow under the ball is where both do. Left out, one way's share is missing.
  The lobe's direction is almost the only way the sharp mirrors find the ball, so without it (a11) every [[reflection]] of the
  ball goes dark. The ball's pdf with `d` for `d^2` (a12) [[moved]] the glow by 0.006 and 0.008, inside both ranges. A
  rule all the same, checked only by reading it.
- **The average (a13 to a18).** The weight 1, the same numbers every frame, a key that changes every frame, or the
  update the wrong way round: each leaves the picture one frame's worth of paths, or close to it, and the floor spreads
  two and a half times as much. Called twice a frame (a17), `NextAccumulationFrame` reports frame 0 as no reset, so the
  average is never taken from `UNDEFINED`, and the layer (1.4.357) reports it: "expects VkImage ...[average] ... to
  be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED"; FRG's messenger lets
  the call through, the framework ends the run with exit code 1, and stage 4 stops. The barrier between
  frames (a18) changes nothing here: the layer reported nothing, and the framework waits for each frame's fence before
  the next is recorded. Why the layer says nothing was not measured. Checked only by reading it.
- **The box (a19, a20).** Swapped, the floor takes the ceiling's table row: a sharp mirror whose normal points out of
  the box, so every path from it ends at once, and the floor is black. Corners across a face leave a gap that rays
  escape through.
- **The standard error (b06 to b10).** Without the square root of n it is the spread of one path, not of their mean,
  4 times too large, and stored nearly white, 0.9888; without the mean taken off, band A, whose paths are all alike, shows an error it does not have.
  Over n, it is `sqrt(15 / 16)` of what it should be, 0.4092 against 0.4226. Every path of a pixel the same numbers
  makes its 16 paths one path 16 times: no error seen inside the pixel, and nearly three times the spread across the
  band, 0.3075 against 0.1128.
- **The timer (b11 to b16).** Never reset, the timestamps are reported by the layer (1.4.357): "query not reset. After
  query pool creation, each query must be reset (with vkCmdResetQueryPool or vkResetQueryPool) before it is used",
  10 reports, its default limit for one message. FRG's messenger lets the calls through, and the framework ends the
  run with exit code 1 on the layer's error count: stage 4. A region never ended, or ended before it began, or with no region of the four together to check
  it against, is not a time, and its bar is red. Shares over the shortest band's time are all 1 or more.
- **The barrier between bands (b17).** The four bands write different pixels, but the synchronization layer sees one
  image written by two dispatches with nothing between them: "WRITE_AFTER_WRITE hazard detected", stage 4.

@image 142-a01-not-divided.png,142-b05-limit-kept.png Left: App A with the roulette's survivors not divided by their chance (run a01): the right panel's deep reflections fade, and its floor is dimmer. Right: App B with bands C and D still ended at band B's limit (run b05): no noise and no standard error in any band.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/142a/Source/` (new) | `main.cpp`, `MirrorBox.hpp`, `MirrorBox.cpp`, `Shaders/mirrors.comp` | 9 to 14 |
| `Apps/142b/Source/` (new) | `main.cpp`, `VariancePoster.hpp`, `VariancePoster.cpp`, `Shaders/poster.comp` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant: the set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read the
picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 141](lesson:141) (multiple importance sampling: at every wall, a point on the ball and a direction
  from the wall's lobe, each over the sum of both pdfs) and [Lesson 138](lesson:138) (the running average of the
  frames, its weight and its reset from `NextAccumulationFrame`).
- App B uses [Lesson 136](lesson:136) (an estimate is a mean; the variance of its samples, over n - 1; the standard
  error, over the square root of n) and [Lesson 80](lesson:80) (timestamps around each band's dispatch, read a frame
  later, checked by `ValidateTimings`).

Both draw their random numbers with Lesson 139's PCG, ported to GLSL. App A traces with ray queries from a compute
shader, as [Lesson 126](lesson:126)'s apps did, and starts every ray from a wall at Lesson 129's `OffsetRayOrigin`;
App B works its box out without tracing. `RunApps 142` runs both apps, App A and then App B, each through the five
stages; `RunApps 142a` runs only App A. Run `RunApps.bat 142a` (Linux: `./RunApps.sh 142a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `MirrorBox.hpp` and `MirrorBox.cpp`. The class
`Apps::MirrorBox` declares two options of its own, `--samples` (paths a pixel in each frame, 16) and `--seed` (mixed
into every pixel's random numbers, 142); makes a device that can build acceleration structures and ask ray queries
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
   Step 17). The samples decide the work of a frame; the seed decides which random numbers are drawn, so that a run can
   be repeated exactly, or with other numbers (Step 6).
3. **Three extensions, three features.** As [Lesson 141](lesson:141#step-9)'s App A (Step 9 there):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_query` for the queries, and
   `VK_KHR_deferred_host_operations`, which the first requires; and the features `accelerationStructure`, `rayQuery`
   and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks for a queue family that can also dispatch; one that draws is asked for by default,
   and the blit needs it.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 11 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `MirrorBox.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::MirrorBox`.
2. `MirrorBox.hpp`: the class `MirrorBox`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members: `samples_` of `16u` and
   `seed_` of `142u`.
3. `MirrorBox.cpp`: the constructor passes the name `"MirrorBox"` and a one-line brief to
   `App`, then calls `AddOption()` twice: `"samples"` and `"seed"`, each into its member, each with a line of help.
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
the class `Apps::MirrorBox`, derived from `FRG::Framework::App`, in `Source/MirrorBox.hpp` and `Source/MirrorBox.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 16 and `seed` 142 | the checks run with the defaults, and their ranges were measured with them. The seed's default is not checked: all 11 seeds tried passed (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/mirrors.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 141's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`AddOption` takes the option's name without its dashes, a line of help and the variable. `Require` takes a pointer to
a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the set, so the calls
chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into
`CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::MirrorBox>(argc, argv)

MirrorBox(): App("MirrorBox", "Deep bounces in a mirror box: ...")
    AddOption("samples", "Paths a pixel in each frame", samples_)  16
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)  142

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

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source/Shaders/mirrors.comp`, which Step 11 writes.

## Step 10 · The box and the ball: two instances {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the scene the shader traces. Two meshes, each in a bottom level of its
own: the box, made here from its 24 corners in the figure's order, and a ball of radius 1, `Common::MakeSphere`. One
top level of two [[instances]]: the box as it is, custom index 0, and the ball scaled to the light's radius, 0.18, and
[[moved]] to its centre, (0.3, 0.45, -0.35), custom index 1. It logs the scene and the top level's size. A mesh the
engine finds wrong, or an [[instance]] `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails
ends it with the build's error.

@idea
1. **Which wall a ray met.** The shader needs each wall's normal, colour and roughness, and the cheapest way to know
   which wall a ray met is the order of the triangles. A hit reports its primitive index, its triangle's place in the
   geometry. With two triangles a face and the faces in a fixed order, that index over 2 is the face, and the shader
   keeps its own tables in the same order (the figure).
2. **Corners round each face.** Each face's four corners go round it, and its two triangles are corners 0, 1, 2 and
   0, 2, 3 of the four: together they cover the face. Corners taken across it, the two triangles overlap and leave a
   gap, and rays leave the box through it.
3. **The ball, once.** The light is the ball scaled by 0.18 and [[moved]] to its centre: `glm::translate` then
   `glm::scale` in the code, so the scale is applied first. The shader tells the ball from the box by the committed
   [[instance]]'s custom index, 1 for the ball, and holds the same centre and radius, to choose points on it.
4. **The bottom levels.** As [Lesson 141](lesson:141#step-10)'s App A (Step 10 there): for each mesh two `HostBuffer`s
   with the usages a build reads by address; `ValidateTriangles` checks the description and `DescribeTriangles` makes
   the geometry; `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds it, or returns an error. One
   lambda serves both meshes; `BuildTopLevel` (Step 10 there too) builds the top level from the two records.

@figure box

@plan
1. In an unnamed namespace in `MirrorBox.cpp`: `kCorners`, an array of 24 `glm::vec3`, the README's corners: for each
   face in the figure's order, its four corners in order round it; `kLightAt`, the ball's centre, and `kLightRadius`
   of `0.18f`.
2. `MirrorBox.hpp`: a private `BuildScene()` returning a result, and three optional `AccelerationStructure` members,
   `box_`, `ball_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: Lesson 141's lambda, given a mesh, a name and an optional structure to fill.
5. A `Common::Mesh` named `box`: a `Vertex3D` for each corner, its position the corner; for each face f from 0 to 5,
   the indices `4f` plus 0, 1, 2, 0, 2 and 3. Call the lambda for it, `"box"`, into `box_`, then for `MakeSphere()` of
   `1.f`, `32u` and `16u`, `"ball"`, into `ball_`. A failure, returned.
6. A second lambda, given a matrix, a custom index and a bottom level, that fills an `AsInstanceDesc`, calls
   `MakeInstance()` and keeps the record; it says whether `MakeInstance` gave one. Add the identity with `0u` and the
   box, then `glm::scale()` by `kLightRadius` of `glm::translate()` to `kLightAt`, with `1u` and the ball. If either
   is refused, return `InvalidArgument`.
7. `BuildTopLevel()` of the records, named `"scene"`, into `scene_`; log the box's triangles and the top level's
   `Size()`; return success.

@rules
the faces in the order floor, ceiling, left, right, back, front | the shader takes a face's normal, colour and roughness from its tables at the primitive index over 2. Measured with the floor and the ceiling swapped: the floor takes the ceiling's row, a sharp mirror whose normal points out of the box, and every path from it ends at once: the glow 0.0000 left and right, the far end 0.2737, three checks failing (Step 7, run a19).
each face's corners in order round it, indices `4f` + 0, 1, 2 and `4f` + 0, 2, 3 | measured with the floor's corners across it: the two triangles overlap and leave a gap, and rays escape through it: the glow 0.3881 and 0.5208, both "MIS lights the floor under the ball" checks failing (Step 7, run a20).
the box custom index 0 and the ball 1, the ball's centre and radius as the README | the shader tells the ball from a wall by the custom index, and chooses its points on the ball from the same centre and radius (Step 12).
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes. Lesson 115 measured a stride of 12 on meshes of `Common::Vertex3D`: the build took normals and uvs for positions (Lesson 115, Step 6, run b12). Checked here only by reading it.

@checks Still stage 3.

@hint
Lesson 141's Step 10 built its bottom levels with the same lambda. `Common::Vertex3D{corner}` makes a vertex whose
position is the corner. The trap: corners listed across a face, not round it, still make two triangles, and the build
takes them without a word; only the picture shows the gap.

@pseudo
kCorners: 24 corners, four a face, round it, the faces in the order
    floor, ceiling, left, right, back, front
kLightAt = (0.3, 0.45, -0.35); kLightRadius = 0.18

BuildScene:
    bottom(mesh, name, out): as Lesson 141's App A
    box: a Vertex3D for each corner; for f in 0..5:
        indices 4f + 0, 1, 2, 0, 2, 3
    bottom(box, "box", box_); bottom(MakeSphere(1, 32, 16), "ball", ball_)
    add(place, customIndex, blas): AsInstanceDesc, MakeInstance -> records
    add(one, 0, box); add(scale(translate(one, kLightAt), kLightRadius),
                          1, ball)
    any refused: Failed(InvalidArgument)
    scene_ = BuildTopLevel(records, "scene"); log; return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 11.

## Step 11 · The picture, the pipeline, and what each ray meets {think}

@job
Everything a frame needs, and the shader in its first form. `MakePictures`: the width checked against two square
panels, the samples against 0, and an image the shader writes. `MakePipeline`: the set (the picture at binding 0, the
top level at binding 2; binding 1 is for Step 14's average), the groups, and the compute pipeline from
`Shaders/mirrors.comp` with 16 bytes of push constants. Each frame pushes the samples, the seed, frame 0 and the
weight 1 (Step 14 gives the last two their meaning); dispatches; blits the picture onto the target.
`Shaders/mirrors.comp`, new: its first lines and the README's constants for the camera, the colours, the strips and
the light's radiance. Each pixel's camera ray, in its panel, through the pixel's centre; what it meets drawn flat: the
ball in its light, a strip in its light, a wall at a quarter of its colour. A width that is not twice the height, or 0
samples, ends `Setup` with `InvalidArgument`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. With `--window` the target is a
   swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16):
   so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and the frame blits it onto the target, pixel
   for pixel.
2. **One invocation a pixel.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up,
   and `ValidateDispatch` (Step 11 there) checks them against the GPU's limits: 512 by 256 is 64 by 32 groups.
3. **Two cameras, one box.** A pixel's x within its panel, its x less the panel's start, gives both panels the same
   [[view]]: from (0, -0.1, 0.92), just inside the front wall, looking along -z at the back wall. The angle of [[view]]
   is 90 degrees, so the tangent of its half is 1; the pixel's centre from -1 to 1, and y turned so that up is up.
4. **What a ray meets.** As Lesson 141's App A: a query walked with `rayQueryProceedEXT` until it returns false
   ([Lesson 126](lesson:126#step-11), Step 11); nothing committed is -1, else the custom index, and the distance and
   the committed primitive index.
5. **The strips.** A point on a wall is on an edge's strip when two of its coordinates are within 0.03 of 1 in size:
   one is 1 already, since the point is on a face; a second near 1 means a second face is near. The strips are the
   box's own light: they glow, and every mirror shows them again.
6. **Shown, not clipped.** The ball's light is up to 14, far above 1. The picture shows `1 - exp(-x)` of each
   channel: 0 stays black, 1 becomes 0.63, the ball white, and nothing is cut off flat.

@plan
1. `MirrorBox.hpp`: the struct `Push`: three `uint32_t`, `samples`, `seed` and `frame`, and a `float`, `weight`;
   private `MakePictures()` and `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `trace_` and
   `groups_`.
2. `MirrorBox.cpp`: `kGroup` of `8u`, and a `static_assert` that `Push` is `16u` bytes. `Setup`: two more steps,
   `"pictures"` and `"pipeline"`.
3. `MakePictures`: if the width is not twice the height, return `InvalidArgument`; so if `samples_` is 0. Then an
   `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
4. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 2,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set
   with one of each; the set; the picture's view written at 0 in `VK_IMAGE_LAYOUT_GENERAL`, `scene_`'s handle at 2.
5. `DispatchFor()` of the target's size and 8 by 8 by 1 into `groups_`; `QueryComputeLimits()` of the device's
   `PhysicalHandle()` ([Lesson 55](lesson:55#step-10), Step 10); if `ValidateDispatch()` of the groups, the local size
   and those limits lists a problem, return
   `NotSupported` with the first; log the groups and the samples. A `ComputePipelineBuilder()` with `ShaderPath()` of
   `"Shaders/mirrors.comp"`, the set layout, and a push range for the compute stage of the size of `Push`, into
   `trace_`.
6. `ExecuteIteration`, in place of Step 9's clear: a `Push` of `samples_`, `seed_`, `0u` and `1.f`; the picture from
   `UNDEFINED` to `GENERAL`; bind the pipeline and the set; push; dispatch `groups_`; the picture to
   `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the whole
   picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
7. `Shaders/mirrors.comp`, new: the README's first lines, without binding 1; `kEye`, `kTanHalf`, `kF0`, `kStrip`,
   `kStripLight` and `kLightLight` as the README.
8. `Trace()`: given an origin, a direction and a `tmax`, with `out` a distance and a primitive:
   `rayQueryInitializeEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the origin, `0.0`, the direction and
   `tmax`; `rayQueryProceedEXT()` until it returns false; nothing committed: the distance `tmax`, the primitive `-1`,
   and `-1`; else the committed distance, the committed primitive index and the committed custom index.
9. `OnStrip()`, given a point: `step()` of `1.0` less `kStrip` and the point's `abs()`, one for each coordinate near a
   face; true when they add up to 2 or more.
10. `main`: the pixel; outside the image, return. The panel's width, half the image's; the panel, the pixel's x over
   it; the screen position of the pixel's centre within its panel; the direction `normalize()` of the screen's x times
   `kTanHalf`, minus its y times `kTanHalf`, and `-1.0`. `Trace()` from `kEye` to `100.0`: the ball gives
   `kLightLight`; a wall `kStripLight` on a strip, else `kF0` of its face times `0.25`; nothing, black.
   `imageStore()` of `1.0` less `exp()` of minus it, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way. Checked only by reading it: no variant changes the format, the usages or the blit.
the set: the picture at binding 0, the top level at binding 2; the push block 16 bytes, `samples`, `seed`, `frame`, `weight` | the shader's declarations; `MirrorBox::Push` must lay its bytes out the same, which the `static_assert` holds to.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture where these numbers put the walls, the strips and the ball.
every query walked with `rayQueryProceedEXT` until it returns false | a query commits nothing until it is walked. Measured with no `rayQueryProceedEXT`: stage 3 stops, "Every ray query is walked through the scene" (run a21).
what a ray met, from `rayQueryGetIntersectionInstanceCustomIndexEXT`; which face, from `rayQueryGetIntersectionPrimitiveIndexEXT` over 2 | the custom index is the number the app gave the [[instance]]; the primitive index is the triangle's place in the box's geometry, and two triangles make a face (Step 10).

@checks

@hint
Lesson 141's Step 11 made its picture, set and blit the same way, with three panels where this has two. GLSL's
`step(edge, x)` is 1 where `x` is at least `edge`, a component at a time. The trap: image rows count down from the top,
so the screen's y is turned round for the direction, `- screen.y`.

@pseudo
MakePictures: width != 2 * height: Failed(InvalidArgument)
              samples_ == 0: Failed(InvalidArgument)
              picture_ = ImageBuilder: target's size, R8G8B8A8_UNORM,
                         STORAGE | TRANSFER_SRC, "picture"

MakePipeline:
    set layout: 0 storage image, 2 acceleration structure (compute)
    allocator of 1 set; set_; write picture view (GENERAL) at 0,
        scene_ at 2
    groups_ = DispatchFor(size, {8, 8, 1})
    limits = QueryComputeLimits(physical device)
    ValidateDispatch(groups_, {8, 8, 1}, limits); log
    trace_ = ComputePipelineBuilder: "Shaders/mirrors.comp", the layout,
             push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: push = {samples_, seed_, 0, 1}
    picture UNDEFINED -> GENERAL; bind, set, push, dispatch(groups_);
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST;
    blit, NEAREST; target -> FinalLayout(); submit

mirrors.comp:
    Trace(o, d, tmax, out t, out primitive): query, walked;
        nothing: t = tmax, primitive = -1, -1
        else t, primitive = the committed ones; the custom index
    OnStrip(p): near = step(1 - kStrip, abs(p)); near.x + .y + .z >= 2
    main: pixel; outside: return
        panelWidth = width / 2; panel = x / panelWidth
        screen = ((x - panel * panelWidth, y) + 0.5)
                 / (panelWidth, height) * 2 - 1
        d = normalize(screen.x * kTanHalf, -screen.y * kTanHalf, -1)
        hit = Trace(kEye, d, 100, t, primitive)
        ball: kLightLight; wall: OnStrip ? kStripLight
                                         : 0.25 * kF0[primitive / 2]
        imageStore(1 - exp(-shown), 1)

@mine

@seen Every stage runs now. Both panels show the same box, flat: the walls at a quarter of their colour, the left gold and the right blue, the strips along every edge, the ball white; no [[reflection]] yet. 1 of 5, by accident: "Sixteen frames averaged leave the floor smooth" passes because a flat floor has no grain, 0.0383; the far end reads 0.2039 in both panels, the glow 0.2000.

## Step 12 · One wall, lit both ways: multiple importance sampling {think}

@job
`mirrors.comp` again: every pixel's light estimated by `samples` paths that each end at their first wall, in both
panels for now. A path is a camera ray through a random point of the pixel. The ball met straight on brings its light.
At the wall it meets: the strip's light if the point is on one; the ball's light found by a point chosen on the ball;
and a direction drawn from the wall's lobe, traced, which brings the ball's light if it meets the ball. The two ways of
finding the ball are weighed by the balance heuristic, each over the sum of both pdfs at its own direction. The pixel is
the paths' sum over `samples`.

@idea
1. **Every pixel its own numbers.** Lesson 139's PCG ([Lesson 139](lesson:139#step-8), Steps 8 to 10), ported
   to GLSL by you, `uint` wrapping as `uint32_t` does (the README names it and gives no lines): `PcgHash`, a stream's
   `NextUint` and `NextFloat` from its top 24 bits ([Lesson 139](lesson:139#step-9), Step 9), and `PixelRng`, the
   stream of one pixel ([Lesson 139](lesson:139#step-10), Step 10), given `PcgHash` of the seed plus the frame where
   Lesson 139 gives the frame. Every number the pixel needs is drawn from that one stream, in order: the state is
   passed `inout`.
2. **Off the wall.** A ray that starts exactly on a wall can meet the wall again at once. Lesson 129's
   `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8) [[moves]] it off by a number of float steps; ported to
   GLSL as Lesson 132's apps port it ([Lesson 132](lesson:132#step-12), Step 12). Every ray from a wall starts there.
3. **Lesson 39's model, a wall at a time.** `a` is the roughness squared; GGX's `D`; Smith's `G`, one factor for the
   light and one for the eye, `k = (roughness + 1)^2 / 8`; Schlick's `F` of the face's colour; all over
   `max(0.001, 4 (n.l)(n.v))` ([Lesson 39](lesson:39#step-9), Step 9). The floor's roughness is 0.4, a broad glossy
   lobe; the other five walls' 0.06, nearly mirrors.
4. **Two ways to find the ball.** From the lobe, as [Lesson 141](lesson:141#step-12)'s App A drew it (Step 12 there): a
   facet normal from `D cos(theta_h)`, `l` the eye's direction [[reflected]] about it, the pdf `D cos(theta_h) /
   (4 (v . h))`. From the light, as its middle panel did (Step 13 there): a point uniform over the ball's area, its pdf
   over area `1 / (4 pi r^2)` turned into solid angle by `d^2 / cos(theta')`. Each is right alone; a sharp mirror finds
   the ball almost only through its lobe, the rough floor far better from the ball.
5. **Weighed together.** As [Lesson 141](lesson:141#step-14)'s right panel (Step 14 there): each sample over the sum of
   both pdfs at its own direction, the balance heuristic. The lobe's sample that meets the ball needs the light's pdf
   of the point it met, from its distance `t` and the ball's normal there.
6. **No shadow ray.** Lesson 140's light samples traced a ray to the point chosen. Here the box is convex and the ball
   the only thing in it: a point on the side of the ball that faces the wall, `cos(theta')` above 0, is always in
   sight. A point on the far side is skipped by that same test.

@plan
1. `mirrors.comp`: `kPi`; `kNormal` and `kRoughness` as the README; `kLightAt` and `kLightRadius`; `kMostWalls` of
   `256`; Lesson 139's `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()` (Steps 8 to 10), ported to GLSL, `uint` wrapping as `uint32_t` does; Lesson 129's `OffsetRayOrigin()` in
   GLSL; `AboutNormal()`, Lesson 141's.
2. `D()`, given `n.h` and `a`; `G1()`, given a cosine and the roughness; `Brdf()`, given the normal, `v`, `l`, the
   face's colour and the roughness: the README's formulas, every cosine at least `0.0`.
3. `PdfLobe()`, given the normal, `v`, `l` and the roughness: the half vector `normalize()` of `v` plus `l`; `D()` of
   `n.h` and the roughness squared, times `n.h`, over four times `h.v`, that product kept at least a hundred-millionth.
   `PdfLight()`, given `d2` and the ball's cosine: 0 if the cosine is 0 or below, else `d2` over the cosine times four
   pi times the radius squared.
4. `FromLight()`, given the origin, the normal, `v`, the colour, the roughness and the stream `inout`: the README's
   point on the ball; `d2` and the unit direction `w`; the two cosines; either 0 or below, return black. Else
   `Brdf()` times `kLightLight` times `n.w` over `PdfLight()` plus `PdfLobe()` of `w`.
5. `main`, in place of Step 11's one ray: the stream `PixelRng()` of x, y, the width and `PcgHash()` of `push.seed`
   plus `push.frame`; a sum from 0. `samples` times: the camera ray through the pixel's corner plus two new numbers;
   radiance 0, throughput 1; `Trace()` from `kEye`; the ball: its light.
6. A loop over walls from 1 while the ray met the box and the wall is at most `kMostWalls`: the face, its normal,
   colour and roughness; `v` minus the direction; the point and its `OffsetRayOrigin()`; the strip's light if
   `OnStrip()`; plus the throughput times `FromLight()`.
7. The lobe's direction: `u` and an angle of a whole turn times the next number; `h` from the README's cosine through
   `AboutNormal()`; `l` the `reflect()` of minus `v` about `h`; `n.l` 0 or below, leave the loop. Else the throughput
   times `Brdf()` times `n.l` over `PdfLobe()`; `Trace()` along `l`; the ball met: plus the throughput times
   `kLightLight` times the lobe's pdf over the lobe's plus `PdfLight()` of `t` squared and the ball's cosine at the
   point met; leave the loop. For now, leave the loop here either way: Step 13 lets the path go on.
8. Each path's radiance added to the sum; the estimate the sum over `samples`; `imageStore()` of `1.0` less `exp()` of
   minus it.

@rules
the stream `PixelRng(x, y, width, PcgHash(push.seed) + push.frame)`, Lesson 139's PCG (Steps 8 to 10) ported to GLSL, passed `inout` | every pixel must draw its own numbers, and each draw the next: the checks' ranges hold for 11 seeds (Step 6). Checked only by reading it: no App A variant changes the stream (a14 is the frame not pushed).
every ray from a wall starts at `OffsetRayOrigin(p, n)`, tMin 0 | a ray started on the wall can meet the wall's own triangles. Not measured in this app; Lesson 140's App A, with every ray started at the point itself, lost its ceiling's light (Lesson 140, Step 7, run a11).
each of the two samples over the sum of both pdfs at its own direction | measured: both counted in full, each over its own pdf, the glow 0.4891 and 0.6438 (run a07); the point on the ball over its own pdf alone, 0.4641 and 0.6175 (a08); the lobe's direction that meets the ball counted in full, 0.4504 and 0.6076 (a09); the point on the ball left out, 0.4009 and 0.5533 (a10); the lobe's direction left out, 0.0808 and 0.1761 (a11). Each fails both "MIS lights the floor under the ball" checks, whose ranges are 0.41 to 0.445 and 0.565 to 0.595.
the light's pdf `d^2 / (cos(theta') 4 pi r^2)` | a point uniform over the ball has the pdf `1 / (4 pi r^2)` over its area, and `d^2 / cos(theta')` turns that into solid angle (Lesson 140, Step 2). Measured with `d` for `d^2`: the glow 0.4296 and 0.5863, inside both ranges (run a12). Checked only by reading it.
no shadow ray | the box is convex and the ball the only thing in it, so nothing stands between a wall and a point on the ball's near side. Lesson 140's rule stands where anything else could be in the way.

@checks

@hint
Lesson 141's App A has `D`, `G1`, `Brdf`, `PdfLobe`, `PdfLight` and both draws; there the roughness was a plate's,
here a face's, and the colour a constant, here a face's. `reflect(i, n)` is GLSL's mirror of `i` about `n`. The trap:
the lobe's sample that meets the ball divides by `pdfLobe + PdfLight(...)`, but the throughput it is multiplied by
already holds `f cos / pdfLobe`: so its weight is `pdfLobe / (pdfLobe + pdfLight)`, the share, not a second division.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
OffsetRayOrigin(p, n): Lesson 129's, in GLSL; AboutNormal: Lesson 141's
D, G1, Brdf(n, v, l, f0, r): Lesson 39's; PdfLobe: Lesson 141's
PdfLight(d2, c) = c <= 0 ? 0 : d2 / (c * 4 pi r^2)
FromLight(origin, n, v, f0, r, inout rng):
    q on the ball, uniform; d2, w; cn = n.w, cq = o.(-w)
    cn <= 0 or cq <= 0: return 0
    return Brdf(n, v, w, f0, r) * kLightLight * cn
           / (PdfLight(d2, cq) + PdfLobe(n, v, w, r))

main: rng = PixelRng(x, y, width, PcgHash(seed) + frame); sum = 0
    repeat samples times:
        d through the pixel at (u, u'); radiance = 0; throughput = 1
        hit = Trace(kEye, d, ...); ball: radiance = kLightLight
        for wall = 1 while hit is the box, wall <= kMostWalls:
            n, f0, r of the face; v = -d; p; origin = Offset(p, n)
            OnStrip(p): radiance += throughput * kStripLight
            radiance += throughput * FromLight(origin, n, v, f0, r)
            l = reflect(-v, h from the lobe); n.l <= 0: leave
            pL = PdfLobe(n, v, l, r)
            throughput *= Brdf(n, v, l, f0, r) * n.l / pL
            hit = Trace(origin, l, ...)
            ball: radiance += throughput * kLightLight * pL
                              / (pL + PdfLight(t * t, cos at q)); leave
            leave                       (Step 13 goes on)
        sum += radiance
    imageStore(1 - exp(-sum / samples), 1)

@mine

@seen Both panels show one wall's light: the strips, the ball, its one [[reflection]] in the back wall, and a faint glow on the floor under it; every mirror is black, since a path ends at its first wall. 2 of 5: the left panel's far end, 0.0000, and the floor's spread, 0.0575; but the right panel's far end is black too, and the glow only 0.0376 and 0.0366.

## Step 13 · Deep bounces: three walls, or Russian roulette {think}

@job
`mirrors.comp` again: paths go on from wall to wall. After the lobe's ray has met the next wall, the left panel's path
ends if this was its third wall; the right panel's path, from its third wall on, plays Russian roulette for the next:
it goes on with the chance of its throughput's largest channel, at most 0.95, and a path that goes on has its
throughput divided by that chance. Every path that goes on starts its next wall from where the lobe's ray met it. This
is the step that teaches the topic: the right panel's deep reflections, and the checks that read them, need it.

@idea
1. **The loop goes round.** Step 12's path stopped at its first wall. Now the lobe's direction that met a wall is the
   path's next step: its origin is the offset point, its direction `l`, and the loop meets that wall at its next turn.
   The throughput already holds every wall's `f cos / pdf` so far, so the next wall's light is weighed by the path that
   brought it there.
2. **Three walls, then stop: the left.** The left panel ends every path after its third wall: light that took four
   bounces or more to reach the eye is never counted. The deep reflections in the mirrors are black, and the picture is
   darker everywhere than the box is: bias, as Step 1's band A.
3. **Three walls sure, then the roulette: the right.** Part 1's rule (Step 2): what the rest of a path would bring is
   0 with the chance of ending and `X / p` with the chance `p` of going on, which averages `X`. Here `p` is the
   throughput's largest channel: a path whose throughput has fallen low brings little, and is let go more often; at
   most 0.95, so no path is sure to go on for ever. The first three walls are sure, as band D's were.
4. **Why the throughput, not 0.8.** In Part 1's furnace every wall [[reflects]] 0.8, so the chance 0.8 was the obvious
   one. Here a wall gives back from 0.45 to 0.95 of a colour head on, more at a glancing angle; with the throughput as
   the chance, a survivor's throughput comes back to 1 or a little more in its largest channel at every roulette, and
   the paths that go on all weigh about the same.
5. **A guard.** `kMostWalls`, 256, is the most a path may run. With `p` at most 0.95, a path reaches it from its third
   wall with a chance below 0.95^253, about 2 in a million.

@plan
1. `mirrors.comp`: `kSureWalls` of `3`.
2. In the loop over walls, in place of Step 12's last line: if the panel is 0 and the wall is `kSureWalls`, leave the
   loop.
3. If the panel is 1 and the wall is at least `kSureWalls`: the chance of going on, the `max()` of the throughput's
   three channels, then the `min()` of that and `0.95`. If the next number is at or above it, leave the loop. Else
   divide the throughput by it.
4. The path goes on: its origin is this wall's offset origin, its direction `l`.

@rules
on the left, the path ends after wall 3 | the left panel is the comparison: the far end, beyond the third [[reflection]], averages 0.0081 there. Measured with the left panel playing the roulette too: 0.3232, and "The left panel stops every path after its third wall" fails (run a05).
on the right, from wall 3 on: the chance the throughput's largest channel, at most 0.95; a new number at or above it ends the path; a path that goes on divided by it | measured: not divided by the chance, the far end 0.1104 (run a01); divided by the chance of ending, white (a02); ended when the number is below the chance, 0.0385 (a03); the right panel stopped after three walls too, 0.0103 (a06). Each fails "Russian roulette keeps the deep reflections, at their right brightness", whose range is 0.30 to 0.345. The cap at 0.95 is checked only by reading it.
three sure walls before the roulette | they make the right panel's first three walls exactly the left panel's, so that the two panels differ only in what comes after. Measured with the roulette from the first wall: the far end 0.3222 and the floor's spread 0.0823, every check passing (run a04): a chance taken from the throughput is probably about 0.9 at the first walls, since the walls' colours have a largest channel of 0.9 to 0.95 (README; not measured), so few paths end there. Checked only by reading it.

@checks

@hint
Part 1's Step 2 and its figure are the whole rule; Step 4 measured its three mistakes in the furnace. The trap: the
roulette's chance is a number the path is divided by, so it must never be 0: here it is the largest channel of a
throughput that only a wall can lower, and a wall's `f cos / pdf` is above 0 for every direction above the wall.

@pseudo
kSureWalls = 3

in the loop over walls, after the lobe's ray has met the next wall:
    panel 0 and wall == kSureWalls: leave
    panel 1 and wall >= kSureWalls:
        p = min(max(throughput.r, throughput.g, throughput.b), 0.95)
        NextFloat(rng) >= p: leave
        throughput /= p
    o = origin; d = l

@mine

@seen The corridor is there. On the left, three reflections deep and then black; on the right, the strips and the ball go on into the distance, grainy. 1 of 5: the left panel's far end, 0.0044. Every frame still draws frame 0's numbers and replaces the last, so the right panel is one frame of 16 paths: its floor spreads by 0.1945, and through the picture's curve, `1 - exp(-x)`, which bends down, the grain lowers every mean (the far end 0.2854, the glow 0.3630 and 0.5034). Step 14 averages the frames.

## Step 14 · Sixteen frames, averaged {think}

@job
The frames are averaged. `MakePictures` also makes the **average**, the target's size, `R32G32B32A32_SFLOAT`, storage;
the set gains binding 1, the average. Each frame: an `AccumulationKey` of the camera, the target's extent and the
three sure walls; `NextAccumulationFrame` with the app's `AccumulationState` and the samples gives the frame's weight
and whether the average starts over. The push carries the frame's index and the weight. The average goes from
`UNDEFINED` to `GENERAL` on a reset, and on every other frame a memory barrier makes the last frame's writes visible to
this one. `mirrors.comp`: the estimate is the average when the weight is 1, else the average [[moves]] towards it by
the weight; the average is stored in its image, and `1 - exp(-average)` in the picture.

@idea
1. **A running average.** After N frames of s paths the noise is `sigma / sqrt(N s)`, still falling
   ([Lesson 138](lesson:138#step-1), Step 1): each frame [[moves]] the average towards its estimate by its share,
   `average + (estimate - average) x weight`, in 32-bit floats. 16 frames of 16 paths are 256 paths a pixel, a quarter
   of one frame's noise. The check's spread falls by less, 0.1945 to 0.0766 (Step 5), probably because it also holds
   the floor's own shading under the ball, which is not noise and does not fall, and the tone curve (not measured).
2. **The weight, from your framework.** `NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8) keeps the
   frames and samples so far, gives the new frame's share, its samples over all the samples so far, and starts over when
   the key is no longer valid, as [Lesson 140](lesson:140#step-14)'s App A used it (Step 14 there).
3. **The key says what the picture is.** The camera, as a [[view]]-projection matrix; the extent; and the bounces the
   picture is made with, here the three sure walls. None of them changes in this app, so the average starts over only
   at frame 0; the key is what would throw it away if one did ([Lesson 138](lesson:138#step-3), Step 3).
4. **New numbers every frame.** The frame's index is pushed, and `PixelRng` takes `PcgHash` of the seed plus it: every
   frame draws numbers of its own. The same numbers every frame would average 16 copies of one frame.
5. **From one frame to the next.** Every frame reads what the frame before wrote. A reset takes the image from
   `UNDEFINED`, whatever it held; every other frame needs a barrier from the compute shader's storage writes to its
   reads and writes, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25).
6. **A reset replaces.** The first frame of an average has the weight 1; the shader takes its estimate as the average
   outright and does not read an image whose contents are undefined.

@plan
1. `MirrorBox.hpp`: the average in `average_`, beside `picture_`, and an `AccumulationState` `accumulated_`.
2. `MirrorBox.cpp`: `kEye` and `kLookAt` as the README's camera, `kFieldOfView` of `90.f` and `kSureWalls` of `3u`.
3. `MakePictures`: after the picture, an `ImageBuilder()` of the target's size, `VK_FORMAT_R32G32B32A32_SFLOAT`,
   `VK_IMAGE_USAGE_STORAGE_BIT`, named `"average"`, into `average_`.
4. `MakePipeline`: the set layout with binding 1, a storage image, too; the allocator with two storage images; the
   average's view written at binding 1 in `GENERAL`.
5. `ExecuteIteration`: an `AccumulationKey`: its `viewProjection` the 16 floats of `glm::perspective()` of
   `glm::radians()` of `kFieldOfView`, `1.f`, `0.01f` and `10.f`, times `glm::lookAt()` of `kEye`, `kLookAt` and +y;
   its `extent` the target's; its `maxBounces` `kSureWalls`. `NextAccumulationFrame()` of `accumulated_`, the key and
   `samples_`. The push: `samples_`, `seed_`, the frame's `Index()` and the step's `weight`.
6. On the step's `reset`, the average from `UNDEFINED` to `GENERAL` with `TransitionImage()`; else
   `RecordMemoryBarrier()` from the compute shader's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its reads and writes.
7. `mirrors.comp`: binding 1, the README's `average`. After the paths: the estimate; if `push.weight` is below 1, the
   average `imageLoad()` from the image, plus the estimate less it, times the weight; else the estimate. Store it in
   the average; the picture `1.0` less `exp()` of minus it.

@rules
the weight from `NextAccumulationFrame`, and the average updated by it | measured with every frame given the weight 1: the floor's spread 0.1977, and "Sixteen frames averaged leave the floor smooth", whose range ends at 0.1, fails with three more (run a13). Called twice a frame, frame 0 is no reset, the average is never taken from `UNDEFINED`, and stage 4 stops (run a17).
the frame's index pushed, and in every pixel's stream | measured with frame 0 pushed every frame: every frame the same numbers, the floor's spread 0.1945 (run a14).
the key: the camera, the extent, the sure walls; nothing that changes from frame to frame | measured with the key's scene version set to the frame's number: every frame a reset, every value the same as run a13's (run a15).
the update `average + (estimate - average) x weight` | measured the wrong way round, `estimate + (average - estimate) x weight`: the floor's spread 0.1882 (run a16).
the barrier between one frame's writes and the next frame's reads and writes | a frame reads what the frame before wrote. Measured without it: every value the same, every check passing, the layer reporting nothing (run a18); the framework waits for each frame's fence before the next is recorded. Why the layer says nothing was not measured. Checked only by reading it.

@checks

@hint
Lesson 140's Step 14 did the same with its own key; `glm::value_ptr` gives a matrix's 16 floats column by column, and
`std::copy_n` puts them in the key. The trap: `NextAccumulationFrame` both reads and [[moves]] the state on; call it
once a frame, and only once.

@pseudo
MakePictures: ...; average_ = ImageBuilder: target's size,
                              R32G32B32A32_SFLOAT, STORAGE, "average"
MakePipeline: binding 1 storage image; 2 storage images in the allocator;
              write average view (GENERAL) at 1

ExecuteIteration:
    key.viewProjection = perspective(radians(90), 1, 0.01, 10)
                         * lookAt(kEye, kLookAt, +y)
    key.extent = target's; key.maxBounces = kSureWalls
    step = NextAccumulationFrame(accumulated_, key, samples_)
    push = {samples_, seed_, frame.Index(), step.weight}
    step.reset: average UNDEFINED -> GENERAL
    else: RecordMemoryBarrier(COMPUTE, STORAGE_WRITE,
                              COMPUTE, STORAGE_READ | STORAGE_WRITE)

mirrors.comp, after the paths:
    estimate = sum / samples; after = estimate
    weight < 1: after = average + (estimate - average) * weight
    store after in average; picture = 1 - exp(-after)

@mine

@seen All five stages pass, 5 of 5: App A is done. Sixteen frames averaged: the right panel's floor spreads by 0.0766, where one frame's spread by 0.1945; the far end 0.3222 on the right and 0.0081 on the left; the glow 0.4236 and 0.5785.

## Step 15 · App B: the app, its options, and a device that can dispatch {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `VariancePoster.hpp` and `VariancePoster.cpp`.
The class `Apps::VariancePoster` declares `--samples` (paths a pixel, 16) and `--seed` (142); makes a device with
no extension and no feature, whose queue draws (on by default, and needed by the blit) and also dispatches; and each frame clears the target to a dark grey, as Step 9 did. A device that
cannot be made comes back from `Setup` as an error.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `FRG::Framework::App`, two options declared in
   the constructor, a `RunSteps` of named steps in `Setup` (Step 9).
2. **No acceleration structure.** App B's box is the furnace of Part 1, -1 to 1 on every axis, with the camera at its
   centre. From inside a box the wall a ray meets is worked out in a few lines of the shader (Step 16), so the device
   needs no extension and no feature; a queue that draws (on by default, and needed by the blit) and that also
   dispatches, `ComputeOperations()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `VariancePoster.hpp`; `main` returns what `FRG::Framework::Run` gives
   for `Apps::VariancePoster`.
2. `VariancePoster.hpp`: the class `VariancePoster`, final, in the namespace `Apps`, derived from
   `FRG::Framework::App`, with a constructor, `Setup` and `ExecuteIteration`, and two `uint32_t` members: `samples_` of
   `16u` and `seed_` of `142u`.
3. `VariancePoster.cpp`: the constructor passes `"VariancePoster"` and a brief, and
   adds the options `"samples"` and `"seed"`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet` with `ComputeOperations()`, [[moved]] into
   `CreateDevice()`.
5. `ExecuteIteration`: Step 9's clear of the target to `0.1f`, its two transitions, and the frame's `Submit()`.

@rules
the class `Apps::VariancePoster` in `Source/VariancePoster.hpp` and `Source/VariancePoster.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` (stage 2), and the README asks for these names.
the options `samples` 16 and `seed` 142 | the checks run with the defaults: Part 1 measured the four bands at 16 paths a pixel (Step 3), and the ranges held for 11 seeds (Step 6).

@checks Stage 3 has no shader method checks for this app. Stage 5 reads the grey clear: no check passes until Step 16.

@hint
Step 9 is the model: the same constructor, `Setup` and clear, with one step in `Setup` and no extension.

@pseudo
main(argc, argv): return Run<Apps::VariancePoster>(argc, argv)

VariancePoster(): App("VariancePoster", "Four ways to end a path ...")
    AddOption("samples", "Paths a pixel", samples_)                  16
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)  142

Setup: return RunSteps("Setup", { "device": features.ComputeOperations();
                                  return CreateDevice(move(features)) })
ExecuteIteration(frame): Step 9's grey clear; submit

@mine

@seen The framework and the app build and run, with no message from the validation layer. Stage 3 has nothing to check for App B, whose spec names no shader; stage 5 reads Step 15's dark grey, 0.1020 in every region: 0 of 12.

## Step 16 · The poster: four bands, two of them by fixed limits {think}

@job
`MakePicture`: the target checked to be 512 by 320 and the samples to be at least 2, and an image the shader writes.
`MakePipeline`: the set (the picture at binding 0), the groups of one band, 128 by 320, and the compute pipeline from
`Shaders/poster.comp` with 24 bytes of push constants. Each frame dispatches the shader four times, once a band, each
with its own push constants, a barrier after each; then blits the picture onto the target. `Shaders/poster.comp`,
new: one invocation for each place in a band; in the top 128 rows, the mean of `samples` paths in the furnace, each from
the box's centre through a random point of its pixel, wall to wall, each wall adding its 0.1 times the throughput and
then multiplying the throughput by 0.8. Band A ends its paths at wall 4, band B at wall 64, and for now bands C and D
as band B. The rows below are dark grey.

@idea
1. **One dispatch a band.** Each band is its own way of ending a path, and Step 19 times each band on its own. So the
   frame dispatches the same pipeline four times, 16 by 40 groups each, and the push constants say which band: the
   shader adds the band times 128 to x to find its pixel.
2. **A barrier between bands.** The four dispatches write different pixels of one picture, but the synchronization
   layer sees two dispatches writing one image with nothing between them as a hazard: it does not track which pixels a
   shader writes. A barrier from the compute shader's storage writes to its storage writes after each band
   (`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25) orders them; without it stage 4 stops (Step 7,
   run b17).
3. **The furnace, worked out.** Part 1's box: every wall emits 0.1 and [[reflects]] 0.8, so every pixel is worth
   `0.1 / (1 - 0.8)` = 0.5 (Step 1). From a point inside the box along a direction `d`, the face ahead on each axis is
   at +1 or -1, depending on the sign of `d` on that axis; its distance is `(±1 - p) / d`, and the nearest of the three
   is the wall met. Its normal points back into the box. A 0 in `d` gives an infinite distance on that axis, which
   is never the nearest: the absolute value keeps it positive.
4. **Cosine-weighted directions.** Each next direction is drawn about the wall's normal with the density `cos(theta) /
   pi` ([Lesson 135](lesson:135#step-2), Step 2): then `f cos(theta) / pdf` is the albedo itself, and the throughput is
   simply multiplied by 0.8 at each wall.
5. **The pixel is an average.** `samples` paths, their light added and divided by their number: an estimate whose mean
   is the pixel's value ([Lesson 136](lesson:136#step-1), Step 1).

@figure poster

@plan
1. `VariancePoster.hpp`: the struct `Push`: four `uint32_t`, `band`, `samples`, `seed` and `frame`, a `float`
   `share` and a `uint32_t` `timed`; private `MakePicture()` and `MakePipeline()`; the members `picture_`,
   `setLayout_`, `sets_`, `set_`, `poster_` and `groups_`.
2. `VariancePoster.cpp`: `kBands` of `4u`, `kBandWidth` of `128u`, `kWidth` of `512u`, `kHeight` of `320u`, `kGroup`
   of `8u`; a `static_assert` that `Push` is `24u` bytes. `Setup`: two more steps, `"picture"` and `"pipeline"`.
3. `MakePicture`: a target that is not `kWidth` by `kHeight`, or `samples_` below 2: `InvalidArgument`. Then an
   `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source, `"picture"`.
4. `MakePipeline`: a set layout of binding 0, a storage image for the compute stage; an allocator of one set with one
   storage image; the set; the picture's view written at 0 in `GENERAL`. `DispatchFor()` of `kBandWidth` by the
   target's height by 1 in groups of 8 by 8 by 1, checked by `ValidateDispatch()` against `QueryComputeLimits()` of the device's `PhysicalHandle()`; logged. The pipeline from
   `"Shaders/poster.comp"`, the [[layout]] and a push range of the size of `Push`.
5. `ExecuteIteration`, in place of Step 15's clear: the picture from `UNDEFINED` to `GENERAL`; bind the pipeline and
   the set. For each band b: a `Push` of b, `samples_`, `seed_`, the frame's `Index()`, `0.f` and `0u`; push it;
   dispatch `groups_`; `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same. Then the picture to `TRANSFER_SRC_OPTIMAL`, the blit onto the
   target, the target to its `FinalLayout()`, as App A.
6. `Shaders/poster.comp`, new: the README's first lines and constants, but `kSure` and `kSurvive`, which Step 17 adds;
   Lesson 139's four functions and `AboutNormal()`, as App A has them.
7. `Wall()`, given a point and a direction, with an `out` normal: `ahead`, for each axis `1.0` where the direction is
   at least 0 and `-1.0` where it is not; the distances, `abs()` of `ahead` less the point over the direction; the
   nearest; the normal minus `ahead` on the nearest's axis; the point plus the nearest times the direction.
8. `Path()`, given the place in the band, the band and the stream `inout`: from the box's centre along the README's
   direction; radiance 0, throughput 1. For each wall from 0 below `kMostWalls`: `Wall()`; radiance plus throughput
   times `kEmit`; throughput times `kAlbedo`; bands 0 and 1 end at `kLimit` of their band, bands 2 and 3 for now at
   `kLimit` of band 1; then a cosine-weighted direction about the normal from two new numbers. Return the radiance.
9. `main`: the band; the place; outside the band, return; the pixel. In the top `kRows` rows: the stream `PixelRng()`
   of the pixel, the width and `PcgHash()` of the seed plus the frame; `samples` paths added; the mean stored, grey,
   alpha 1. Any other row: `0.08` grey.

@rules
== The app
the target 512 by 320; one dispatch a band of 128 by 320 invocations, `Push` 24 bytes | the poster's [[layout]] and the checks' regions are fixed (the README), and `VariancePoster::Push` must lay its bytes out as the shader's block, which the `static_assert` holds to.
a barrier after each band, compute storage writes to compute storage writes | the synchronization layer (1.4.357) sees one image written by two dispatches with nothing between them: measured without the barrier, "WRITE_AFTER_WRITE hazard detected", and stage 4 stops (run b17).
== The shader
the furnace: every wall's light `kEmit` times the throughput, then the throughput times `kAlbedo`; cosine-weighted directions | then every path is worth `0.1 + 0.1 x 0.8 + ...`, whatever its directions, and the exact answer is known (Step 1).
band A ends its paths at wall 4, band B at wall 64, counted from 0 | Step 1: band A comes out 0.336 everywhere, 0.3373 as stored, and band B 0.5 to six digits, 0.4980 as stored. Their checks fail for a pixel that is not a mean: the paths added, not averaged, make every band white (run b06). Ending one wall early or late was not run: by Step 1's sum it gives 0.2952 or 0.3689, outside band A's range, 0.325 to 0.35.
each pixel its own stream, every path drawing on from it | measured with the stream started again for every path: band C 0.4487, its spread 0.3075 (run b10).

@checks

@hint
Part 1's `renders/shaders/shader.comp` has the same bands and paths, with ray queries where this works the wall out.
The trap: the limit is checked after the wall's light is added, and walls are counted from 0, so "after 4 bounces" is
wall 4, the fifth wall: `0.1 (1 + 0.8 + ... + 0.8^4)`, 0.336.

@pseudo
MakePicture: size != 512 x 320 or samples_ < 2: Failed(InvalidArgument)
             picture_ = ImageBuilder: size, R8G8B8A8_UNORM, STORAGE |
                        TRANSFER_SRC, "picture"
MakePipeline: set layout 0 storage image; set; write picture (GENERAL)
    groups_ = DispatchFor({128, height, 1}, {8, 8, 1})
    Validate against QueryComputeLimits(physical device); log
    poster_ = ComputePipelineBuilder("Shaders/poster.comp", push 24 bytes)
ExecuteIteration: picture UNDEFINED -> GENERAL; bind, set
    for b in 0..3: push {b, samples_, seed_, frame, 0, 0}; dispatch
                   RecordMemoryBarrier(COMPUTE, STORAGE_WRITE,
                                       COMPUTE, STORAGE_WRITE)
    picture -> TRANSFER_SRC; blit onto the target; submit

poster.comp:
    Wall(p, d, out n): ahead = sign of d, 0 counted as +1
        t = abs((ahead - p) / d); near = min(t); n = -ahead on its axis
        return p + near * d
    Path(at, band, inout rng): p = 0; d through the pixel at (u, u')
        for wall = 0 while wall < kMostWalls:
            p = Wall(p, d, n); radiance += throughput * kEmit
            throughput *= kAlbedo
            band < 2: wall == kLimit[band]: leave
            else:     wall == kLimit[1]: leave    (Step 17: roulette)
            d = cosine-weighted about n, from two numbers
    main: pixel = (band * 128 + at.x, at.y)
        rows below 128: rng = PixelRng(pixel, width, PcgHash(seed) + frame)
                        mean = sum of samples paths / samples; store
        other rows: 0.08

@mine

@seen The poster's top row is there: band A 0.3373, band B 0.4980, and bands C and D, ended at band B's limit for now, 0.4980 too, all four smooth; the rows below are dark grey. 5 of 12: the four means, and, by accident, "Band C's bar ends before three quarters of band B's", whose pixel is the dark grey. Bands C and D have no noise, 0.0000, where the roulette's belongs.

## Step 17 · Russian roulette in bands C and D {think}

@job
`poster.comp` again: bands C and D stop ending their paths at band B's limit and play Russian roulette instead, as
Part 1's shader did. At each wall from `kSure` of the band on, after its light is added and its throughput multiplied
by 0.8, a new number at or above `kSurvive`, 0.8, ends the path; a path that goes on has its throughput divided by 0.8.
Band C plays from wall 0, band D from wall 3, after three sure bounces. This is the lesson's topic again, in the box
whose exact answer is known.

@idea
1. **Part 1's rule.** Whatever the rest of a path would bring, `X` on average, is now 0 with the chance 0.2 and
   `X / 0.8` with the chance 0.8, which averages `X` (Step 2). No limit, no light left out on average.
2. **The chance here is a constant.** Every wall [[reflects]] 0.8, so a chance taken from the throughput would also be
   0.8 here (in band D, 0.41 at its first roulette and then 0.8); the constant 0.8 says this outright and is what Part 1
   measured. 0.8 at every wall keeps a path's
   throughput at 1 after each division: every surviving path brings 0.1 for each wall it reaches, and its light is
   only as random as its length.
3. **Sure bounces first.** Band D's first three walls are sure: 0.1 x (1 + 0.8 + 0.8^2 + 0.8^3) = 0.295 of the light
   comes back with no noise at all, and the roulette only plays for the rest. Part 1 measured half band C's spread for
   three rays more (Step 3).

@figure roulette

@plan
1. `poster.comp`: `kSure`, the first wall each band plays for, 0 for C and 3 for D; `kSurvive` of `0.8`.
2. In `Path()`, in place of Step 16's stand-in for bands 2 and 3: from wall `kSure` of the band on, if the next number
   is at or above `kSurvive`, leave the loop; else divide the throughput by `kSurvive`.

@rules
the roulette after the wall's light is added and its throughput multiplied by 0.8 | the wall the path has reached counts in full; only what comes after it is a gamble (Step 2). Checked only by reading it.
a new number at or above 0.8 ends the path; a path that goes on divided by 0.8 | measured: not divided, band C 0.2779 and band D 0.3863 (run b01); divided by 0.2, white (b02); the wrong way round, 0.1248 and 0.3083 (b03). Each fails both bands' "right on average" checks.
band D's roulette from wall 3 | band D's three sure bounces halve its spread. Measured with 1: 0.0896, and "Band D's three sure bounces halve the noise", 0.045 to 0.07, fails (run b04).
no limit beside the roulette, only the 4096-wall guard | the roulette alone ends the paths. Measured with band B's limit kept in place of the roulette: no spread at all in bands C and D, 0.0000 (run b05). A limit of 64 kept beside the roulette would cut a path only with the chance 0.8^64, about 6 in 10 million; not measured.

@checks

@hint
Part 1's Step 4 measured the three ways to get this wrong, with the values they gave. The trap: walls count from 0, so
band D's three sure bounces bring it to wall 3, and the roulette is played from wall 3 on, for the fourth bounce.

@pseudo
kSure = (0, 0, 0, 3); kSurvive = 0.8

in Path's loop, after the wall's light and throughput *= kAlbedo:
    band >= 2 and wall >= kSure[band]:
        NextFloat(rng) >= kSurvive: leave
        throughput /= kSurvive

@mine

@seen Bands C and D are grainy now, band D half as much as band C: spreads 0.1128 and 0.0570, both means 0.5001. 7 of 12: the standard errors (Step 18) and the bars (Step 19) are still dark grey.

## Step 18 · Every pixel's standard error, from its own paths {think}

@job
`poster.comp` again: each pixel of the top rows also adds up the squares of its paths' light. With them, the paths'
variance, `(squares - n x mean^2) / (n - 1)`, at least 0; the standard error of the mean, the square root of the
variance over n; and 4 times it stored as a grey in the pixel 128 rows below.

@idea
1. **What the spread of a band says.** Part 1 measured band C's spread across its pixels, 0.112: how far one pixel's
   mean of 16 paths strays from 0.5. In a real scene there is no band of equal pixels to measure that across, and no
   exact answer to compare with.
2. **Each pixel can say it alone.** Its 16 paths are 16 samples of one random number; their variance, worked out from
   the samples themselves, estimates that number's variance. Over n - 1, not n: the samples' own mean sits closer to
   them than the true mean does, and dividing by n - 1 makes up for it ([Lesson 136](lesson:136#step-4), Step 4).
3. **The mean's error is smaller.** The mean of n samples strays by one sample's spread over the square root of n
   ([Lesson 136](lesson:136#step-2), Step 2): the standard error, `sqrt(variance / n)`. So the middle rows should
   agree with the spreads Part 1 measured across the bands: about 0.11 in band C, 0.057 in band D, and 0 in A and B,
   whose paths all bring back the same light.
4. **Times 4.** A standard error of 0.11 is a dark grey; 4 times it is easy to read, and below 1 on average in every band; in
   band C a few dozen pixels whose paths ran long reach 1 and are clipped (45 of 16384 in the reference picture).

@plan
1. `poster.comp`, in the top rows: a sum of squares beside the sum; each path's light `x`, added to both, `x` times `x`
   to the squares.
2. `n` the samples as a float; the mean the sum over `n`; the variance the `max()` of `0.0` and the squares less `n`
   times the mean squared, over `n` less 1; the error the `sqrt()` of the variance over `n`.
3. Store the mean at the pixel, as before; store 4 times the error, grey, alpha 1, at the pixel plus 128 rows.
4. The rows from 256 down stay `0.08` grey; the rows from 128 to 255 are written by the invocations above them, so an
   invocation there writes nothing.

@rules
the variance over n - 1, the squares less n times the mean squared, at least 0 | [Lesson 136](lesson:136#step-4), Step 4. Measured over n: band C's standard errors 0.4092, and their check, 0.414 to 0.434, fails (run b08); without the mean taken off, band A's 0.3490 (b09).
the standard error the square root of the variance over n | measured without the square root of n: band C's 0.9888, band D's 0.8035 (run b07).
stored 4 times larger, 128 rows below its pixel | the checks read the middle rows as 4 times the standard error (the README).

@checks

@hint
Lesson 136's Step 2 has the square root, and its Step 4 the n - 1. `max(0.0, ...)` keeps a variance that rounding made
a hair below 0 from giving `sqrt` a negative number: bands A and B's paths are all equal, and their variance is 0 on
paper.

@pseudo
rows below 128:
    sum = 0; squares = 0
    repeat samples times: x = Path(...); sum += x; squares += x * x
    n = samples; mean = sum / n
    variance = max(0, (squares - n * mean * mean) / (n - 1))
    error = sqrt(variance / n)
    store mean at the pixel; 4 * error at the pixel + (0, 128)
rows from 256: 0.08

@mine

@seen The middle row shows each pixel's standard error, 4 times: black under bands A and B, grainy grey under C, darker under D, 0.4226 and 0.2173. 10 of 12: the bars are still dark grey.

## Step 19 · Each band timed on the GPU, and its bar {think}

@job
`MakeTimer`, a new step of `Setup`, `"timer"`: the timestamps' properties of the graphics queue's family, logged, and a
`GpuTimer` of 5 regions. Each frame records the timer's reset, region 4's begin, then each band's begin and end around
its dispatch, then region 4's end. From frame 1 on, `ReadTimes` first reads the frame before's times: each band's is a
time when it and region 4's came back and `ValidateTimings` finds nothing wrong with it inside region 4's; its share is
its time over the longest band's that is a time. Both are pushed with the band. `poster.comp` draws the bar: rows 16 to
47 of the bottom 64, from x = 8, the share times 112 pixels long, orange for a time, red for none.

@idea
1. **A timer of regions.** `GpuTimer` ([Lesson 80](lesson:80#step-9), Step 9) holds two queries a region: `Begin`
   writes a timestamp at the top of the pipe, `End` at the bottom, after the work before it. Its queries are reset in
   the command buffer before they are written, every frame (Step 9 there).
2. **Read a frame late.** A timestamp exists only once the GPU has run the work. The framework waits for each frame's
   fence before the next frame starts, so at the start of frame k, frame k - 1's times are there: `Read`
   ([Lesson 80](lesson:80#step-10), Step 10) returns each region's nanoseconds, or nothing for a region not written.
   Frame 0 has no times to show; the capture is frame 2, whose bars show frame 1's.
3. **A time, or not.** A region never ended, or ended before it began, is not a time. `ValidateTimings`
   ([Lesson 80](lesson:80#step-11), Step 11) flags a region at or below 0 ns, or longer than the frame that holds it:
   region 4, the four bands together, is that frame.
4. **The bars are shares.** A time in milliseconds is this machine's; another GPU takes another time. The bar shows
   each band's time over the longest band's, so its length says how the bands compare: band B's runs to the end.
5. **What the times say.** Band B traces 65 walls a path; band A 5; bands C and D 5 and 8 on average. Measured in three runs of the finished app (`renders/times.sh`, `renders/times.out`): in frame 1, band A took 2.4 to 3.3 ms, band B 27.1 to 33.8, band C 9.9 to 12.3, band D 11.0 to 13.5. And in frame 0 of the first run, band A took 35.9 ms, longer than band B: why the first frame's first band can take so long was not measured here. That is why the capture is frame 2, whose bars show frame 1's times.

@plan
1. `VariancePoster.hpp`: private `MakeTimer()` and `ReadTimes()`; the members `timer_`, an optional `GpuTimer`;
   `share_`, four floats; and `timed_`, four `uint32_t`.
2. `VariancePoster.cpp`: `kWhole` of `kBands`, the region of the four together, and `kBandName`, the letters A to D.
   `Setup`: a fourth step, `"timer"`, which returns `MakeTimer()`.
3. `MakeTimer`: `QueryTimestampProperties()` of the device's `PhysicalHandle()` and its `GraphicsQueue()`'s
   `FamilyIndex()`; a failure, returned; log the period and the valid bits; `GpuTimer::Create()` of the device, 5
   regions and the properties, into `timer_`.
4. `ReadTimes`: `Read()`; a failure, returned. Region 4's time. For each band: whether it is a time, its own time and
   region 4's both there and `ValidateTimings()` of the band's name and time, inside region 4's, empty; the longest of
   those; log the band's time in milliseconds, or that it has none, or that it is not a time. Then each band's share:
   its time over the longest if it is a time, else `1.f`.
5. `ExecuteIteration`: from frame 1 on, `ReadTimes()` first; a failure, returned. After binding the set: the timer's
   `Reset()`, then `Begin()` of region 4. In each band: `Begin()` of the band before its push, `End()` of the band after
   its dispatch, before the barrier; the push carries `share_` and `timed_` of the band. After the four: `End()` of
   region 4.
6. `poster.comp`, in the bottom 64 rows: the row within them; in the bar when the row is from 16 to 47, x at least 8,
   and x less 8 below the share times `112.0`; the bar orange, `0.95`, `0.6` and `0.15`, when `timed` is 1, red, `0.85`, `0.1` and
   `0.1`, when it is 0; everything else `0.08`.

@rules
the queries reset in the command buffer before they are written, every frame | a query must be reset before every write (Lesson 80, Step 4). Measured without: the layer (1.4.357) reports the timestamps, "query not reset" (10 reports, its default limit for one message); FRG's messenger lets the calls through, and the framework ends the run with exit code 1: stage 4 (run b11).
each band's region begun before its dispatch and ended after it; region 4 around all four | measured: band C's region never ended, its bar red (run b12); each `End` before its `Begin`, bands B's and C's bars red (b13); region 4 never written, the same (b14); all four bands in band A's region, the same (b15): the runs read only those two bars.
a band's time a time only when `ValidateTimings` finds nothing wrong with it inside region 4's | a region never ended, or ended before it began, is not a time, and `ValidateTimings` flags a region longer than the frame that holds it (Lesson 80, Step 11). The bar's colour shows it: runs b12 to b15.
the share over the longest band's time | measured over the shortest: every bar runs to the end, and "Band C's bar ends before three quarters of band B's" fails (run b16).
the times read at the start of the next frame, before the timer is reset | the queries are written when the GPU runs the frame; the framework waits for the frame's fence before the next one starts, and the next frame's `Reset` would throw them away (Lesson 80, Step 10). Checked only by reading it.

@checks

@hint
Lesson 127's App A read its timer the same way, at the start of the next frame. `GpuTimer::Read` returns a vector of
`std::optional<double>`: test each before you use it. The trap: the four bands' regions are 0 to 3, so the region of
the whole frame is 4, and the timer needs 5.

@pseudo
MakeTimer: props = QueryTimestampProperties(physical, graphics family)
           log; timer_ = GpuTimer::Create(device, 5, props)
ReadTimes: times = timer_->Read(); whole = times[4]; longest = 0
    for b in 0..3: timed_[b] = times[b] and whole and
                   ValidateTimings({name, times[b]}, whole) is empty
                   timed: longest = max(longest, times[b]); log
    for b: share_[b] = timed_[b] ? times[b] / longest : 1
ExecuteIteration: frame > 0: ReadTimes()
    ...; timer_->Reset(cb); timer_->Begin(cb, 4)
    for b: timer_->Begin(cb, b); push {..., share_[b], timed_[b]}
           dispatch; timer_->End(cb, b); barrier
    timer_->End(cb, 4); ...

poster.comp, rows from 256: row = y - 256
    inBar = 16 <= row < 48 and x >= 8 and x - 8 < share * 112
    inBar: timed ? orange : red; else 0.08

@mine

@seen All five stages pass, 12 of 12: App B is done, and with it both apps. The bars show frame 1's times: band B's the longest, running to the end; band A's short; band C's about two fifths of band B's and band D's a little under a half, on this GPU (Step 5).

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 142
RunApps.bat 142
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The earlier app of this lesson, one program in
plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10 November, and passed, as reported by the learner (that run's
output was not kept); these two apps have not been.
Every picture check is a range that held for 11 seeds and for a store rounded down or up (Step 6); another GPU's
arithmetic should stay inside them, but has not been tried. App B's bars are this GPU's times: on a GPU that runs
dispatches side by side, a band's region may begin before the band before it has ended (Lesson 80, Step 4), and its
bar may come out longer than the band took; the barrier between the bands keeps one band's shader from starting before
the last one's has finished.

Then play: App A with `--frames 64`, and watch the right panel's grain fall; App B with `--samples 64`, and watch bands
C and D grow smoother and their standard errors halve.

@box At work
Production path tracers play Russian roulette after a few bounces, usually with a survival chance taken from the path's
throughput, as App A does, so that a path carrying little light is likely to end and one carrying a lot is likely to go
on. The rule is the same as in the furnace: whatever the chance, the survivors are divided by it. A path's cost on a
GPU is not only its rays: App B's band C traces as many walls a path as band A, on average, and took 3.5 to 4.5 times
as long in three runs on this GPU (Step 5): the roulette's cost is measured in time, as App B measures it, and not in rays alone.
@end

# Where this shows up next

- [Lesson 143](lesson:143) is refraction, total internal [[reflection]] and caustics.
