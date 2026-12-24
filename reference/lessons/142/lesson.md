lesson: 142
title: Russian roulette
emoji: 🎲
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 141, about ten minutes. A colleague draws three directions from the lobe and one from the light,
and their MIS estimate comes out almost three times the answer under the large light. Before you open a hint, say how
much of the weight three lobe samples get together.

@fixit 141a

# Before you start

@outcome
How a path ends. Stopped after a fixed number of bounces, it leaves light out; given every bounce it could need, it
costs rays no one can afford. **Russian roulette** ends paths at random and divides the survivors' throughput by their
chance of surviving: no limit, no light left out, and far fewer rays. Measured first, on the course's GPU, with a
program in plain Vulkan: a furnace in four bands, A to D. A furnace is a closed box whose walls all emit and reflect
the same, so the exact answer is known. Band A stops every path after 4 bounces, B after 64, C plays the roulette from
the first wall, and D after 3 sure bounces. Then three mistakes. Then two apps of yours on your framework, checked by
`RunApps`. App A stands you inside a box of mirrors, where light goes round for dozens of bounces. On the left every
path stops after three walls; on the right Russian roulette lets it go on. Every wall is lit by multiple importance
sampling; the frames are averaged. App B is a poster of the furnace's four bands: their noise, every pixel's
standard error, and each band's time on the GPU.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Where to stop a path {background}

The box runs from -1 to 1 in x, y and z, the camera at its centre. Every wall emits `E` = 0.1 and [[reflects]] `a` = 0.8
of what reaches it. So a path brings back 0.1 from the first wall, 0.1 x 0.8 from the second, 0.1 x 0.8^2 from the
third, and so on for ever. In all, `E / (1 - a)` = 0.5, at every pixel. It is the furnace of [Lesson
134](lesson:134#step-3) (Step 3 there): a scene whose exact answer is known.

The path's throughput ([Lesson 134](lesson:134#step-1), Step 1) is what the next wall's light is multiplied by: 1 at
the start, times 0.8 at each wall.

@figure walls

Band A's paths, stopped after 4 bounces, have each reached 5 walls: `E (1 + a + a^2 + a^3 + a^4)` = 0.336, a third of
the light missing, the same in every pixel. That is **bias**: no number of samples fixes it. Band B's, stopped after 64,
are right to six digits, 0.4999997, and cost 65 rays a path, most of them bringing back almost nothing: the 65th wall
adds 0.1 x 0.8^64, less than a millionth.

## Step 2 · Russian roulette {background}

@figure roulette

At each wall, after its light is added, draw a random number: with chance 0.2 the path ends; with chance 0.8 it goes on,
and its throughput is divided by 0.8.

Why it is still right: whatever the rest of the path would bring back, `X` on average, is now 0 with chance 0.2 and
`X / 0.8` with chance 0.8, and `0.8 x X / 0.8` is `X`. Every wall still counts in full on average, with no limit.
How long a path runs: it reaches a first wall for sure and each next one with chance 0.8, 5 walls on average, 5 rays.

What it costs: a path's light is now random. Here the division by 0.8 cancels the wall's 0.8 exactly, so the throughput
stays 1 and a path brings back 0.1 for each wall it reaches, however many. A random number's spread is its standard
deviation, how far one sample strays from the mean ([Lesson 136](lesson:136#step-1), Step 1). Worked out, the number of
walls spreads by `sqrt(0.8) / 0.2` = 4.47, so one path spreads by 0.447 and a mean of 16 paths by 0.112.

**Sure bounces first**: play the roulette only after the first few walls. Band D reaches 4 walls for sure, 0.295 of the
light without any noise, and only the rest is random. There each wall adds 0.1 x 0.8^3 = 0.0512, 0.512 times what it
adds in band C. So the spread is 0.512 times band C's, 0.057, for 3 rays a path more.

@figure sure

The figure's numbers were measured by Step 3's program (`renders/make.out`, its runs 1, 6 and 7). In a real scene the
sure bounces' own directions are random too. A path's first few bounces carry the most light, which is why renderers
start the roulette after a few bounces, not at the first.

## Step 3 · Measured: the four bands {background}

Part 1's shader, `renders/shaders/shader.comp`, 256 by 128, 16 paths a pixel, then 256. Each band's mean and spread
are taken as an app's region checks take them, and its rays a path from the shader's own counters
(`renders/measure142.cpp`; everything its run printed is in `renders/make.out`):

@terminal renders/make.out 1-15

@image 142-given.png,142-many.png Left: 16 paths a pixel, as Part 1's shader draws them. Right: 256. Bands A to D, left to right.

Band A came out 0.3373 and band B 0.4980: the 8-bit steps nearest 0.3362 and 0.4999997, 86 and 127 of 255, with no
spread. Band C came out 0.5025 at 5.02 rays a path, spread 0.1119, the 0.112 worked out; band D 0.4995 at 7.99
rays, spread 0.0568. With 256 paths both spreads fell four times, 0.0279 and 0.0142, the square root of 16. Band B spent
65 rays a path, 13 times band C's, for an answer no more right on average. The validation layer, 1.4.357, reported no
error in any run (the last line of `renders/make.out` names the layer and the GPU); the program's messenger takes only
errors.

These numbers come from one stream of random numbers, and your apps will draw others. Your apps' checks are ranges,
and Step 6 measures how far other numbers, and a GPU that rounds another way, [[move]] what they read.

## Step 4 · Measured: three mistakes {background}

@terminal renders/make.out 16-33

| The change | Band C | Band D |
|---|---|---|
| the throughput not divided by 0.8 | 0.2780 | 0.3859 |
| divided by 0.2, the chance of ending | 8191 of 8192 pixels white | 8190 of 8192 white |
| the survival test the wrong way round | 0.1247, 1.25 rays a path | 0.3082, 4.25 rays a path |

- **Not divided**: each wall past the first now counts 0.8 x 0.8 of the one before, `0.1 / (1 - 0.64)` = 0.278 in band
  C. The paths that ended are never made up for.
- **Divided by 0.2**: a path that goes on carries 4 times its share. A wall is reached with chance 0.8, so on average
  each wall counts 0.8 x 4 = 3.2 times the one before, and the sum never settles. White.
- **The wrong way round**: paths end with 0.8 and survive with 0.2, 1.25 walls on average, and each survivor is divided
  by 0.8, not 0.2: `0.1 / (1 - 0.2)` = 0.125.

## Step 5 · Two apps: a mirror box, and a variance poster {background}

Steps 1 to 4 measured the roulette in a furnace, with a program in plain Vulkan. Now two apps of yours, on your
framework: one where deep bounces are the picture, and one that puts the four ways of ending a path side by side.

**App A, a mirror box.** You stand inside a closed box, -1 to 1 in x, y and z, whose six walls are metal: five sharp
mirrors and a rough floor. Two of the mirrors are tinted, gold on the left and blue on the right. A strip of light
runs along each of the box's twelve edges, and a small ball of light hangs inside. Every mirror shows every other, so
the strips and the ball are seen again and again, further and further down a corridor that has no end. Light goes
round this box for dozens of bounces, and every wall gives back most of what reaches it. The same camera twice, 512
by 256:

- On the left, every path stops after its third wall: the first few reflections are there, the deep ones are black, and
  the whole panel is darker than the box is.
- On the right, every path goes on: three walls sure, then Russian roulette at every wall. The chance of going on is
  taken from the path's own throughput, at most 0.95, as production renderers take it (Step 13).

At every wall a path reaches, the ball's light is found both ways: by a point chosen on the ball and by the direction
the wall's lobe chose. Each is weighed by the balance heuristic, [Lesson 141](lesson:141#step-14)'s MIS (Step 14
there), now at every bounce of a path. And the frames are averaged into one picture with your framework's
`NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8): 16 frames of 16 paths a pixel.

**App B, a variance poster.** Part 1's furnace again, with the camera at its centre and the box's walls worked out in
the shader, so every pixel's exact value is known: 0.5. Four bands of 128 columns, Part 1's bands A to D. Under
each band, two more things. One is every pixel's **standard error**: how far that pixel's mean of 16 paths
is likely to be from the right value, worked out from those 16 paths alone (Step 18 teaches it). The other is a
**bar**: the band's time on the GPU in the frame before, measured with your framework's timestamps
([Lesson 80](lesson:80#step-9), Step 9), as a share of the longest band's.

@figure poster

@image 142-reference-a.png,142-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 256, three walls and Russian roulette; App B, 512 by 320, the four bands, their standard errors and their times.

@details Deeper: what the two pictures read
From the finished apps' runs, in `renders/appvariants.out`:

- **App A.** At the corridor's far end, beyond the third [[reflection]], the left panel reads 0.0081 and the right
  0.3222: the light of the fourth bounce and every one after it, which the left panel leaves out. Under the ball, the
  rough floor's glow reads 0.4236 on the left and 0.5785 on the right: deep bounces light the floor too. Each of the 16
  frames is 16 paths a pixel; averaged, the right panel's floor spreads by 0.0766, where one frame's spread by 0.1945
  (Step 13).
- **App B.** The four bands read 0.3373, 0.4980, 0.5001 and 0.5001: bands A and B Part 1's values exactly (Step 3); C
  and D, with other random numbers, 0.5001 both, where Part 1 had 0.5025 and 0.4995. Bands C and D's standard errors,
  times 4, average 0.4226 and 0.2173: Step 18's By hand reads them.
@end

## Step 6 · Measured: other seeds {background}

Your shaders will draw other numbers than the finished apps' shaders did. Both apps take a `--seed`, mixed into every
pixel's random numbers. Each finished app was built once against the course's [[reference]] framework and run as
`RunApps` runs it, with the seeds 1 to 10 and with its default, 142. Each region check was read as `RunApps` reads it,
and App B's three bar pixels too. Then each ran with its default seed and every value stored already rounded down to
an 8-bit level, and rounded up. This is because the specification says a GPU "should round to nearest", not that it
must (Vulkan-Docs 1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point").
[Lesson 138](lesson:138#step-5), Step 5, keeps that text in its spec.txt. Every run, each value with its check's
range, is in `renders/seeds.out`:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 13-14

@terminal renders/seeds.out 15-17

@terminal renders/seeds.out 38-41

Over the 11 runs every region of both apps stayed inside its range. App B's three bar pixels came out the same in
every run. Band B's bar lit to its end. Band C's lit at its start, orange, a time that was measured, and dark three
quarters of the way along. Rounded down or up, every mean [[moved]] by at most 0.0040, one 8-bit level, no spread
[[moved]], and every check passed.

@details Deeper: every range, over the 11 runs
App A:

- the left panel's far end from 0.0070 to 0.0113 (at most 0.03)
- the right panel's from 0.3196 to 0.3266 (0.30 to 0.345)
- the glow from 0.4236 to 0.4305 on the left (0.41 to 0.445) and from 0.5771 to 0.5843 on the right (0.565 to 0.595)
- the floor's spread from 0.0766 to 0.0802 (at most 0.1).

App B:

- bands A and B the same in every run, 0.3373 and 0.4980, and band A's standard errors 0
- band C from 0.5000 to 0.5017 (0.49 to 0.515), its spread from 0.1103 to 0.1133 (0.095 to 0.13)
- band D from 0.4990 to 0.5005 (0.49 to 0.51), its spread from 0.0568 to 0.0575 (0.045 to 0.07)
- the standard errors, times 4, from 0.4226 to 0.4255 in band C (0.414 to 0.434) and from 0.2165 to 0.2177 in band D
  (0.205 to 0.23).

Rounded: band A, 0.33616 exactly, is 85.7 levels, 86 to the nearest and 85 down; band A's standard errors, rounded up,
came out 0.0039, a level above 0, inside their range. The bar pixels, rounded up, came out one level higher in red and
blue, (243, 153, 39) for (242, 153, 38), with green the same; the dark pixel, 21 for 20 in all three. The range that
reads band C's standard errors, 0.414 to 0.434, is one of the narrowest, 0.02 wide: Step 18's By hand says what it tells
apart.
@end

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`, with every region check's value, passing or not. A mistake here
shows in one of three ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for (run a21).
- **Stage 4** stops: the validation layer reports an error while the app runs (runs a17, b11 and b17).
- **Stage 5** fails some of the checks of the picture (5 for App A, 12 for App B), and names them.

One run, a01, App A with the roulette's survivors not divided by their chance:

@terminal renders/appvariants.out 18-34

Two of them, as `RunApps` captured them:

@image 142-a01-not-divided.png,142-b05-limit-kept.png Left: App A with the roulette's survivors not divided by their chance (run a01): the right panel's deep reflections fade, and its floor is dimmer. Right: App B with bands C and D still ended at band B's limit (run b05): no noise and no standard error in any band.

Three changes pass every check, each for a reason said where its code is written:

- the roulette from the first wall, with no sure walls (a04)
- the ball's pdf with `d` where `d^2` belongs (a12)
- no barrier between one frame's average and the next (a18).

The By-hand answers name the runs; the tables have all of them.

@details Deeper: every run, by lesson
The topic is each run's `Topic:` line in `renders/appvariants.out`. It names the lesson its mistake belongs to: this
one (142) or an older one the apps use. Or it names the part of the app that is only this app's (the box, the bands).
A run named a.. changes App A, b.. App B. In App A's table, "the far end" is the corridor's far end, beyond the third
[[reflection]], in the right panel unless the left is named. There "the glow" is the rough floor's glow under the
ball, left and right, and "the floor's spread" is what the fifth check reads.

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
| a17 | 138 | the average: `NextAccumulationFrame` called twice a frame | stage 4, 1 error | the average never taken from `UNDEFINED` |
| a18 | 138 | the average: no barrier before a frame reads the frame before's | passes, 5 of 5 | every value the same |
| a19 | the box | the floor and the ceiling swapped in the corners' order | stage 5, 2 of 5 | the glow 0.0000, the far end 0.2737 |
| a20 | the box | the floor's corners across it, not round it | stage 5, 3 of 5 | the glow 0.3881 and 0.5208 |
| a21 | 126 | no `rayQueryProceedEXT` | stage 3, 0 of 1 | "Every ray query is walked through the scene" fails |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 142 | the roulette: a path that goes on not divided by 0.8 | stage 5, 6 of 12 | band C 0.2779, band D 0.3863 |
| b02 | 142 | divided by 0.2, the chance of ending | stage 5, {os|6|5} of 12 | bands C and D white |
| b03 | 142 | the test the wrong way round | stage 5, 6 of 12 | band C 0.1248, band D 0.3083 |
| b04 | 142 | band D with 1 sure bounce, not 3 | stage 5, 10 of 12 | band D's spread 0.0896, its standard errors 0.3398 |
| b05 | 142 | bands C and D still ended at band B's limit, with no roulette | stage 5, {os|8|7} of 12 | bands C and D 0.4980, with no spread and no standard error{os||; band C's bar too long} |
| b06 | 136 | the pixel's estimate: its paths added, not averaged | stage 5, 6 of 12 | every band white |
| b07 | 136 | the standard error: the paths' spread, not over the square root of n | stage 5, 10 of 12 | band C's standard errors 0.9888, band D's 0.8035 |
| b08 | 136 | the variance over n, not n - 1 | stage 5, 11 of 12 | band C's standard errors 0.4092 |
| b09 | 136 | the variance: the squares without the mean taken off | stage 5, 9 of 12 | band A's standard errors 0.3490 |
| b10 | 136 | every path of a pixel the same numbers | stage 5, 6 of 12 | band C 0.4487, its spread 0.3075, no standard error |
| b11 | 80 | the timer's queries never reset | stage 4, 10 errors | "query not reset" |
| b12 | 80 | band C's region never ended | stage 5, 10 of 12 | band C's bar red |
| b13 | 80 | each band's `End` recorded before its `Begin` | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b14 | 80 | the region of the four bands together never written | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b15 | 80 | all four bands timed in band A's region | stage 5, 9 of 12 | bands B's and C's bars red (the two read) |
| b16 | 80 | each time over the shortest band's, not the longest | stage 5, 11 of 12 | every bar to the end |
| b17 | the bands | no barrier between one band and the next | stage 4, 9 errors | "WRITE_AFTER_WRITE hazard detected" |
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/142a/Source/` (new) | `main.cpp`, `MirrorBox.hpp`, `MirrorBox.cpp`, `Shaders/mirrors.comp` | 9 to 14 |
| `Apps/142b/Source/` (new) | `main.cpp`, `VariancePoster.hpp`, `VariancePoster.cpp`, `Shaders/poster.comp` | 15 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant. The set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read the
picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. App A uses [Lesson 141](lesson:141)'s multiple importance
sampling at every wall and [Lesson 138](lesson:138)'s running average of the frames. App B uses
[Lesson 136](lesson:136)'s estimates and their spread, and [Lesson 80](lesson:80)'s timestamps. Both draw their random
numbers with [Lesson 139](lesson:139)'s PCG, ported to GLSL. App A traces with ray queries from a compute shader, as
[Lesson 126](lesson:126)'s apps did; App B works its box out without tracing.

`RunApps.bat 142` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 142a` runs only App A. Run `RunApps.bat 142a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {quick sim=9}

App A's first form runs: two options of its own, a device that can build acceleration structures and ask ray queries,
and a frame. The frame clears the whole target to a dark grey until Step 11 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
uint32_t samples = 16u, seed = 142u;                                       // the two options' defaults
uint32_t paths = 16u * samples;                                            // 256 a pixel: the checks run 16 frames
```

**The contract.** The constructor declares `--samples` (16) and `--seed` (142); `Setup` runs one step, `"device"`,
Lesson 141's device made with `CreateDevice`. Each frame clears `whole` of the target to `grey`, leaves it in
`FinalLayout()`, and submits once.

`AddOption` names an option without its dashes, a line of help and the member it is read into; the framework parses
the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). The samples set
the work of a frame. The seed is mixed into every pixel's random numbers, so a run can be repeated exactly, or
with other numbers (Step 6).

The device is the one Lesson 141's App A made ([Lesson 141](lesson:141#step-9), Step 9):

- a `DeviceFeatureSet` with `ComputeOperations()`
- the extensions `VK_KHR_acceleration_structure` for the structures, `VK_KHR_ray_query` for the queries, and
  `VK_KHR_deferred_host_operations`, which the first requires
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

Drawing, on by default, stays asked for: Step 11's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A GPU without one of them is not chosen. A device that cannot be made
comes back from `Setup` as an error. The framework logs it before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21). Lesson 126 measured a device without `rayQuery`: the layer reports at the
shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::MirrorBox`, final, in `Source/MirrorBox.hpp` and `Source/MirrorBox.cpp`,
`main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No
run here changed them, so they are checked only by reading.

**Write** `main.cpp`, `MirrorBox.hpp` and `MirrorBox.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source/Shaders/mirrors.comp`, which Step 11 writes.

## Step 10 · The box and the ball: two instances {think sim=10}

`Setup` gains a step `"scene"`, which builds what the rays will meet: two bottom levels, the box and a ball, and one
top level of two [[instances]]. The box is made here from its 24 corners, four a face, the faces in the figure's
order:

@figure box

One face's two triangles, and the ball's transform:

```
glm::vec3 c[4]{{0.f, 0.f, 0.f}, {2.f, 0.f, 0.f}, {2.f, 0.f, 2.f}, {0.f, 0.f, 2.f}};  // a square of side 2, its corners in order round it
glm::vec3 first = glm::cross(c[1] - c[0], c[2] - c[0]);    // (0, -4, 0): corners 0, 1, 2; a triangle's area is half that length, 2
glm::vec3 second = glm::cross(c[2] - c[0], c[3] - c[0]);   // (0, -4, 0): corners 0, 2, 3; 2 more: the square's whole area, 4
int face = 7 / 2;                                          // 3: triangle 7 is the second triangle of face 3, the right wall
const glm::mat4 one{1.f};
glm::mat4 ball = glm::scale(glm::translate(one, glm::vec3{0.3f, 0.45f, -0.35f}), glm::vec3{0.18f});  // the scale acts first
glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (0.3, 0.63, -0.35): 0.18 above the light's centre
```

The shader needs each wall's normal, colour and roughness, and the cheapest way to know which wall a ray met is the
order of the triangles. A hit reports its primitive index, its triangle's place in the geometry. With two triangles a
face and the faces in a fixed order, that index over 2 is the face, and the shader keeps its tables in the same order.

A face's four corners go round it, and its two triangles are corners 0, 1, 2 and 0, 2, 3 of the four. They share the
diagonal from corner 0 to corner 2 and nothing else. So their areas add up to the face's, and the two cross products
point the same way. A matrix product acts on a point from the right: the ball is scaled to the light's radius first
and taken to the light's centre last.

**The contract.** `"scene"` builds two bottom levels: the box from the README's 24 corners and the ball,
`Common::MakeSphere(1, 32, 16)`. It builds one top level of two records: the box as it is, the ball scaled by 0.18 and
taken to (0.3, 0.45, -0.35).

Each mesh is built as Lesson 141's App A built its square and ball ([Lesson 141](lesson:141#step-10), Step 10):

- its vertices and indices in two `HostBuffer`s with the usages build input, read only, and shader device address
- a `TriangleMeshDesc` of their addresses, the counts and a stride of 32 bytes, `sizeof(Common::Vertex3D)`
- `ValidateTriangles`, `DescribeTriangles` and `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10).

One lambda serves both meshes. `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) makes each record, and
`BuildTopLevel` (Lesson 118, Step 10 too) the top level. The shader tells the ball from the box by the committed
[[instance]]'s custom index, and holds the same centre and radius, to choose points on the ball (Step 12).

@byhand
Q: The floor's four corners listed across it, (0, 0), (2, 0), (0, 2), (2, 2) on the trace's square, with the same indices. What do the two triangles cover?
A: Three quarters of the face. Both hold the quarter beside one edge, and neither holds the quarter beside the edge opposite: a gap, and rays leave the box through it. The glow reads 0.3881 and 0.5208, and both "MIS lights the floor under the ball" checks fail (run a20, 3 of 5). The build takes such triangles without a word.
Q: The floor and the ceiling swapped in the corners' order?
A: The floor takes the ceiling's row of the shader's tables: a sharp mirror whose normal points out of the box, so every path from it ends at once. The glow reads 0.0000 left and right, the far end 0.2737 (run a19, 2 of 5).
Q: The scale and the translation swapped, `glm::translate(glm::scale(one, glm::vec3{0.18f}), kLightAt)`?
A: The translation is scaled too: the ball's centre lands at (0.054, 0.081, -0.063), 0.18 of the way, while the shader chooses its points on a ball at (0.3, 0.45, -0.35). No run here measured it: checked only by reading.
Q: A stride of 12, the size of a position alone?
A: The build reads normals and texture coordinates as positions. No run here measured it; Lesson 115 did: the meshes are splinters ([Lesson 115](lesson:115#step-6), Step 6, its run b12).

**Also required.** One `Common::Vertex3D` a corner, and the indices 4f + 0, 1, 2 and 4f + 0, 2, 3 for face f. The custom
indices, 0 for the box and 1 for the ball, and the ball's centre and radius as the README gives them. `InvalidArgument`
for a mesh `ValidateTriangles` finds a problem in or a record `MakeInstance` refuses; a failed build returned as it was.
The README's log line. No run here changed any of these: checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `box_`, `ball_` and `scene_`, and in the unnamed
namespace `kCorners`, `kLightAt` and `kLightRadius`.

@details Need a reminder? A lambda that uses the variables around it
`[&](const Common::Mesh& mesh, const char* name) { ... }` is a function written inside a function. `[&]` lets its body
use the variables of the function around it, as they are, not copies: so one lambda can build two meshes with the
same device. It lives no longer than the call that made it, so it must not be kept after that call returns.
@end

@nudge
Read the product from the right. Which matrix acts on the ball first, and which last?

@nudge
Draw a square and number its corners round it. Which two triangles do corners 0, 1, 2 and 0, 2, 3 make?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 11.

## Step 11 · The picture, the pipeline, and what each ray meets {think sim=11}

`Setup` gains the steps `"pictures"` and `"pipeline"`, each frame runs `mirrors.comp` and blits its picture onto the
target, and `mirrors.comp`, new, draws what each camera ray meets, flat. At 512 by 256, the camera's ray through pixel
(396, 222) of the right panel, down to the floor:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});            // 64 x 32 x 1 groups
int panel = 396 / 256;                                                                               // 1: pixel (396, 222) is in the right panel
glm::vec2 screen = (glm::vec2{396.f - 256.f, 222.f} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;  // (0.098, 0.738)
glm::vec3 d = glm::normalize(glm::vec3{screen.x * 1.f, -screen.y * 1.f, -1.f});                     // (0.078, -0.592, -0.802): ahead and down
float t = (-1.f - -0.1f) / d.y;                                                                      // 1.52: to the floor, y = -1, from the eye's y, -0.1
glm::vec3 p = glm::vec3{0.f, -0.1f, 0.92f} + t * d;                                                  // (0.119, -1, -0.299): on the floor, near the point under the ball
glm::vec3 shown = 1.f - glm::exp(-0.25f * glm::vec3{0.9f});                                          // 0.2015 a channel: the floor, flat
```

A panel is half the width, 256 pixels. A pixel's x less its panel's start gives both panels the same [[view]]: from
`kEye`, (0, -0.1, 0.92), just inside the front wall, along -z towards the back wall. The angle of [[view]] is 90
degrees, so the tangent of its half, `kTanHalf`, is 1. The screen runs from -1 to 1 across the panel, and its y is
turned, since image rows count down from the top. The trace works the floor out by hand, because this ray's wall is
plain to see: it goes down, and reaches y = -1 after 1.52, long before the back wall, 2.39 away along it. The shader
does not work it out: it asks the scene.

What a ray meets is found as Lesson 141's App A found it: a query walked with `rayQueryProceedEXT` until it returns
false ([Lesson 126](lesson:126#step-11), Step 11). Nothing committed is -1, else the committed [[instance]]'s custom
index, with the distance and the committed primitive index, whose half is the face (Step 10).

A point on a wall is on an edge's strip when two of its coordinates are within `kStrip`, 0.03, of 1 in size. One is 1
already, since the point is on a face; a second near 1 means a second face is near. The strips are the box's own
light: they glow, and every mirror shows them again.

The ball's light is up to 14, far above 1, so the picture shows `1 - exp(-x)` of each channel: 0 stays black, 1
becomes 0.63, the ball is white, and nothing is cut off flat.

**The contract.** `"pictures"` makes the picture, and `"pipeline"` the set, the groups and the pipeline from
`Shaders/mirrors.comp`; each frame dispatches, and blits the picture onto the whole target. `mirrors.comp` stores, for
each pixel, `1 - exp(-x)` of what its ray meets: the ball its `kLightLight`; a wall `kStripLight` on a strip, else `kF0`
of its face times 0.25; nothing, black.

A compute shader writes through a storage image. With `--window` the target is a swapchain image, made for drawing and
copying only ([Lesson 37](lesson:37#step-16), Step 16): so the shader writes a picture of its own and a blit copies it,
pixel for pixel. One invocation a pixel: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8
by 8 up; `ValidateDispatch` (Step 11 there) checks them against the limits `QueryComputeLimits` (Step 10 there) reads
from the physical device. The push block's last two members, `frame` and `weight`, get their meaning in Step 14.

@byhand
Q: Pixel (140, 222)?
A: The left panel, 0, at x 140 within it, as pixel (396, 222) is at 396 - 256 = 140 within the right: the same `screen` and the same ray. Both panels see the same box.
Q: At this step the two checks of the floor under the ball read 0.2000, and the two of the corridor's far end 0.2039. Why those numbers?
A: The floor's `kF0`, 0.9, times 0.25 is shown as 0.2015, stored as the byte 51, and 51 / 255 is 0.2000. The far end is the back wall, 0.92: shown as 0.2055, the byte 52, 0.2039 (`renders/stepregions.out`). A panel's centre pixel looks at the back wall at (0.008, -0.108, -1).
Q: Is the floor's point (0.98, -1, 0.5) on a strip? And (0.96, -1, 0.5)?
A: The first is: y is 1 in size and x at least 0.97. The second is not: only y is within 0.03 of a face.
Q: The ball and a strip, as the picture shows them?
A: The ball's `kLightLight`, (14, 12.6, 9.8), is shown white, the byte 255 in every channel. A strip's `kStripLight`, (0.6, 1.2, 2.0), is shown as (0.451, 0.699, 0.865), a light blue.
Q: No `rayQueryProceedEXT`?
A: Stage 3 stops: the check "Every ray query is walked through the scene" fails with "OpRayQueryProceedKHR does not appear in the compiled shader" (run a21, 0 of 1). A query commits nothing until it is walked.
Q: `--samples 0`, or `--width 512 --height 512`?
A: `Setup` fails at `"pictures"` with `InvalidArgument`, and the run ends with code 1 before any frame. No run here gave either: checked only by reading.

**Also required.** The README's section on the pictures, the pipeline and the frame has each call in its order. At this
step the set has no binding 1 and `mirrors.comp` declares none (they wait for Step 14's average), and the push constants
are `{samples, seed, 0, 1.f}`. The picture's image is named `"picture"`. Groups that `ValidateDispatch` finds a problem
in end `"pipeline"` with `NotSupported` and the first problem. The blit is `VK_FILTER_NEAREST`. The push block's 16
bytes, `samples`, `seed`, `frame`, then `weight`, as the shader declares them: a `static_assert` holds the size, and the
order is yours to keep. What a ray met from `rayQueryGetIntersectionInstanceCustomIndexEXT`, and its face from
`rayQueryGetIntersectionPrimitiveIndexEXT` over 2. Every query opaque, cull mask `0xFF`, from 0 to 100, as the README
has it. Checked only by reading.

**Write** the steps `"pictures"` and `"pipeline"`, `MakePictures()`, `MakePipeline()`, the struct `Push`, the members
they fill, the frame's dispatch and blit in place of Step 9's clear, and `Shaders/mirrors.comp` with `Trace`,
`OnStrip` and `main`.

@details Need a reminder? GLSL's abs and step, a component at a time
`abs(v)` of a `vec3` is a `vec3` of the three sizes. `step(edge, v)` is a `vec3` too: 1.0 in each component where `v`
is at least `edge`, 0.0 where it is not. So the three components of `step(vec3(0.97), abs(p))` add up to the number of
coordinates of `p` that are at least 0.97 in size.
@end

@nudge
Image rows count down from the top. Which sign does the screen's y need in the direction?

@nudge
What do you take away from a pixel's x to get its x within its panel?

@mine

@seen Every stage runs now. Both panels show the same box, flat: the walls at a quarter of their colour, the left gold and the right blue, the strips along every edge, the ball white; no [[reflection]] yet. 1 of 5, by accident: "Sixteen frames averaged leave the floor smooth" passes with a spread of 0.0383, below its 0.1; the far end reads 0.2039 in both panels, the glow 0.2000 (`renders/stepregions.out`, every check's value in each step's capture).

## Step 12 · One wall, lit both ways: multiple importance sampling {think sim=12}

`mirrors.comp` again: every pixel's light is estimated by `samples` paths that each end at their first wall, in both
panels for now. At that wall the ball's light is found both ways, as Lesson 141's right panel found its lights
([Lesson 141](lesson:141#step-14), Step 14). One way is a point chosen on the ball, the other a direction drawn from
the wall's lobe. Each is over the sum of both pdfs at its own direction. Step 11's floor point, and the point of the
ball that faces it (`Brdf` and `PdfLobe` are the README's formulas, in C++; `kPi` is pi):

```
glm::vec3 n{0.f, 1.f, 0.f}, f0{0.9f, 0.9f, 0.9f};                   // the floor's row of the tables; its roughness is 0.4
glm::vec3 p{0.119f, -1.f, -0.299f}, v{-0.078f, 0.592f, 0.802f};     // Step 11's point, and the way back to the eye
glm::vec3 centre{0.3f, 0.45f, -0.35f};                              // the ball, radius 0.18
glm::vec3 outward = glm::normalize(p - centre);                     // from the centre to the point of the ball that faces p
glm::vec3 toLight = centre + 0.18f * outward - p;
float d2 = glm::dot(toLight, toLight);                              // 1.644: d is 1.282
glm::vec3 w = toLight / std::sqrt(d2);                              // (0.124, 0.992, -0.035): nearly straight up
float cosTheta = glm::dot(n, w), cosLight = glm::dot(outward, -w);  // 0.992 at the floor, 1 at the ball
float pLight = d2 / (cosLight * 4.f * kPi * 0.18f * 0.18f);         // 4.04: d^2 over the ball's area, 0.407
float pLobe = PdfLobe(n, v, w, 0.4f);                               // 0.047: the rough floor's lobe seldom points there
glm::vec3 fromLight = Brdf(n, v, w, f0, 0.4f) * glm::vec3{14.f, 12.6f, 9.8f} * cosTheta / (pLight + pLobe);  // (0.203, 0.183, 0.142)
float lightShare = pLight / (pLight + pLobe);                       // 0.989: the point on the ball carries this direction
glm::vec3 throughput = Brdf(n, v, w, f0, 0.4f) * cosTheta / pLobe;  // (1.27, 1.27, 1.27): what the path carries on, had the lobe drawn w
glm::vec3 fromLobe = throughput * glm::vec3{14.f, 12.6f, 9.8f} * (pLobe / (pLobe + pLight));  // (0.203, 0.183, 0.142): the same light, by the lobe's route
```

From the rough floor the ball is a small target. The light's way gives this direction a pdf of 4.04; the floor's lobe
gives it 0.047, so a draw from the lobe meets the ball seldom. Whichever way found it, the same light comes back,
(0.203, 0.183, 0.142). The point on the ball carries 0.989 of this direction's weight and the lobe 0.011. The two
shares add up to 1, so the direction is counted once. On the sharp mirrors it is the other way round: the lobe carries
nearly all of it (By hand).

**The contract.** The pixel is the sum of `samples` paths' radiance over `samples`, stored as `1 - exp(-x)`. A path is
the README's "A path" and "At each wall", in their order and by their formulas, as far as the lobe's ray. (`FromLight`
is its "The ball, from a point on it".) For now the path ends there, whatever that ray met. Step 13 lets it go on.

Every number a pixel needs comes from its own stream: Lesson 139's PCG ported to GLSL by you, `uint` wrapping as
`uint32_t` does. The port is `PcgHash`, and a stream's `NextUint` and `NextFloat` from its top 24 bits
([Lesson 139](lesson:139#step-9), Step 9). `PixelRng(x, y, width, PcgHash(push.seed) + push.frame)` gives the stream
of one pixel ([Lesson 139](lesson:139#step-10), Step 10), made once, the state passed `inout`.

Every ray from a wall starts at `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8), the point taken
off its wall by a number of float steps. So the ray does not meet the wall it starts on. Lesson 132's apps port it to
GLSL ([Lesson 132](lesson:132#step-12), Step 12). The wall's BRDF is [Lesson 39](lesson:39#step-9)'s specular model
(Step 9 there) with the face's colour and roughness: 0.4 for the floor, a broad glossy lobe; 0.06 for the other five,
nearly mirrors. The lobe's direction and its pdf, `D(n.h) (n.h) / (4 (h.v))`, are Lesson 141's
([Lesson 141](lesson:141#step-12), Step 12). So is the point on the ball and its pdf,
`d^2 / (cos(theta') 4 pi r^2)` ([Lesson 141](lesson:141#step-13), Step 13), here with one light and so no chance of
choosing it.

Lesson 141's light samples traced a shadow ray. Here the box is convex and the ball is the only thing in it. A point
on the side of the ball that faces the wall, `cos(theta')` above 0, is always in sight. A point on the far side is
skipped by that same test. So there is no shadow ray.

@byhand
Q: Both ways counted in full, each over its own pdf alone?
A: A direction both ways can reach is counted twice. The glow reads 0.4891 and 0.6438, where the checks allow 0.41 to 0.445 and 0.565 to 0.595, and the floor's spread 0.1201 (run a07, 1 of 5). At the trace's point the light's way alone would already bring (0.205, 0.185, 0.144).
Q: Only the point on the ball over its own pdf alone? Only the lobe's direction that meets the ball counted in full?
A: The glow 0.4641 and 0.6175 (run a08, 2 of 5); 0.4504 and 0.6076 (run a09, 3 of 5). Each counts part of the light twice.
Q: The point on the ball left out? The lobe's direction that meets the ball left out?
A: Without the point, the glow 0.4009 and 0.5533 (run a10, 3 of 5): the floor loses most of the ball's light. Without the lobe's direction, 0.0808 and 0.1761, and the far end 0.2057 (run a11, 2 of 5): every image of the ball in the mirrors goes dark.
Q: The pixel that looks at the ball's image in the back wall meets the wall at (0.224, 0.311, -1), 0.489 from the ball along the mirror direction, with `n.v` = 0.9715. The two pdfs of that direction, and the lobe's share?
A: The lobe's, at its peak: `D(1) / (4 n.v)` = 24561 / 3.886 = 6320. The light's, with the ball's area to four places: 0.489^2 / 0.4072 = 0.587. The lobe's share is 0.9999: a sharp mirror finds the ball almost only through its lobe.
Q: `d` where `d^2` belongs in the light's pdf?
A: At the trace's point `d` is 1.282, so the pdf is 1.282 times too small. The glow reads 0.4296 and 0.5863, inside both ranges: every check passes (run a12). Checked only by reading.
Q: Every ray from the wall's point itself, not from `OffsetRayOrigin`?
A: Not measured in this app. Lesson 140's App A, its rays so started, lost its ceiling's light ([Lesson 140](lesson:140#step-7), Step 7, run a11). Checked only by reading.
Q: A point drawn on the ball's far side?
A: `cos(theta')` is 0 or below, `FromLight` returns black, and the sample still counts: the sum is over `samples` whatever each path brought.

**Also required.** Each light is multiplied by the throughput as it is added. `FromLight` is black if either cosine is 0
or below. A lobe's direction with `n.l` at 0 or below ends the path. The ball met straight from the camera brings its
`kLightLight` and ends the path. The stream is made once a pixel, before the paths, and every number is drawn from it in
order. No run of App A changed these (run a14 changes the frame the stream is given): checked only by reading.

**Write** in `mirrors.comp`:

- `kPi`
- `kNormal`, `kRoughness`, `kLightAt`, `kLightRadius` and `kMostWalls` as the README gives them
- `PcgHash`, `NextUint`, `NextFloat` and `PixelRng`
- `OffsetRayOrigin`
- `AboutNormal`, Lesson 141's
- `D`, `G1`, `Brdf`, `PdfLobe` and `PdfLight`
- `FromLight`
- in `main` the paths, in place of Step 11's one ray, each in a loop over walls that Step 13 will let go round.

@details Need a reminder? GLSL's inout
A GLSL function gets a copy of each argument. `inout` copies the value in at the call and back out at the return, so
the caller's variable changes: `float NextFloat(inout uint rng)` advances the caller's stream. Without it every call
would start from the same state and return the same number.
@end

@nudge
The lobe's sample that meets the ball: the throughput already holds `f cos / PdfLobe`. What is left to multiply by, so
that the sample is over the sum of both pdfs?

@nudge
The light's pdf of the lobe's direction needs a distance and a cosine at the ball. Which point of the ball gives them?

@mine

@seen Both panels show one wall's light: the strips, the ball, its image in the back wall, and a faint glow on the floor under it; the mirrors show nothing else, since a path ends at its first wall. 2 of 5: the left panel's far end, 0.0000, and the floor's spread, 0.0575; but the right panel's far end is black too, and the glow only 0.0376 and 0.0366.

## Step 13 · Deep bounces: three walls, or Russian roulette {think sim=13}

`mirrors.comp` again: paths go on from wall to wall, and each panel ends them its own way. The right panel's deep
reflections, and the checks that read them, need this step.

**The maths, whole.** Step 12's path ended at its first wall. Now the lobe's direction that met a wall is the path's
next step: its origin is the offset point, its direction `l`, and the loop meets that wall at its next turn. The
throughput already holds every wall's `f cos / pdf` so far, so the next wall's light is weighed by the path that
brought it there.

On the left, every path ends after its third wall: light that took four bounces or more to reach the eye is never
counted. That is bias, as Step 1's band A.

On the right, a path's first three walls are sure, and from the third wall on each next wall is played for. After a
wall's light is added and the lobe's ray has met the next wall, the path draws a number `u`. The path has a chance
`p` of going on: if `u` is below `p` it goes on, and its throughput is divided by `p`; else it ends. Step 2's reason
holds for any `p` above 0.

The chance `p`: in Part 1's furnace every wall [[reflects]] 0.8, and the chance was 0.8. Here a wall gives back from
0.45 to 0.95 of a colour head on, and more at a glancing angle. So the path's own throughput says what it still
carries: `p = min(max(r, g, b), 0.95)`, its largest channel, at most 0.95. A path whose throughput has fallen low
brings little, and is let go more often; a survivor's largest channel is back at 1. The cap is there because a
throughput can be above 1, as Step 12's 1.27 was: without it such a path would be sure to go on.

`kMostWalls`, 256, is a guard: the most walls a path may reach. With `p` at most 0.95, a path reaches it from its
third wall with a chance below 0.95^253, about 2 in a million.

Say a path's three sure walls were the gold wall, the blue wall and the ceiling, and each gave back just its `kF0`,
as a sharp mirror nearly does head on:

```
glm::vec3 throughput = glm::vec3{0.95f, 0.75f, 0.45f} * glm::vec3{0.5f, 0.75f, 0.95f} * glm::vec3{0.9f};  // (0.428, 0.506, 0.385): the gold wall, the blue wall, the ceiling: each kF0
float survive = throughput.g;                              // 0.506: its largest channel, and below the cap, 0.95
glm::vec3 after = throughput / survive;                    // (0.844, 1, 0.760): what a path that goes on carries
glm::vec3 average = survive * after;                       // (0.428, 0.506, 0.385): survivors times their chance, the throughput before
```

@question 0.6 0
**A chance.** A path's throughput is (0.2, 0.6, 0.3). Its chance of going on?
@hint
The largest channel, unless that is above the cap.
@worked
0.6: the largest of the three, and below 0.95.
@end

@question 0.95 0
**The cap.** A path's throughput is (1.3, 1.1, 0.9). Its chance of going on?
@hint
Compare the largest channel with 0.95.
@worked
0.95: the largest channel, 1.3, is above the cap. A survivor carries (1.37, 1.16, 0.95): its largest channel, 1.37, is
still above 1.
@end

@question 0.333 0.001
**A survivor.** The path of (0.2, 0.6, 0.3) goes on. Its red channel afterwards?
@hint
The whole throughput is divided by the chance.
@worked
0.2 / 0.6 = 0.333; the green is 1 and the blue 0.5.
@end

@question 12 0
**How long.** Three sure walls, then a chance of 0.9 at every wall. How many walls does a path reach on average?
@hint
The fourth wall is reached with the chance 0.9, the fifth with 0.9 x 0.9, and so on: add them to the three.
@worked
`3 + 0.9 / (1 - 0.9)` = 3 + 9 = 12. At the cap, 0.95, it is 3 + 19 = 22.
@end

**Write** in `mirrors.comp`: `kSureWalls` as the README gives it, and the left panel's stop, the right panel's
roulette, and the path's next origin and direction. These go in the loop over walls, after the lobe's ray has met the
next wall and in place of Step 12's last line. The code's edge cases:

- walls are counted from 1, and the left panel's path ends when the wall just lit was its third
- the roulette is played in the right panel only, at the third wall and every wall after it
- a number equal to the chance ends the path
- the chance is never above 0.95
- a path that ended in one of Step 12's ways, its lobe's direction below the wall or the ball met, has ended before
  the roulette is reached.

@byhand
Q: A path that goes on, not divided by its chance?
A: The paths that ended are never made up for: the far end reads 0.1104 where 0.3222 belongs, and the right glow 0.4658 (run a01, 3 of 5).
Q: Divided by the chance of ending, `1 - p`?
A: At the trace's wall a survivor would carry 1.02 times its share; at the cap, 0.95 over 0.05, 19 times. The sum never settles: the right panel is white, its far end and glow 1.0000 (run a02, 3 of 5).
Q: The test the wrong way round, the path ended when `u` is below `p`?
A: Most paths end at their third wall, and the few that go on are divided by the wrong chance: the far end 0.0385, the right glow 0.5398 (run a03, 3 of 5).
Q: The left panel plays the roulette too? The right panel stops after three walls too?
A: The left panel's far end reads 0.3232 and its glow 0.5786, and "The left panel stops every path after its third wall" fails (run a05, 3 of 5). The right panel's far end reads 0.0103 and its glow 0.4299 (run a06, 3 of 5). Either way there is nothing left to compare.
Q: The roulette from the first wall, with no sure walls?
A: Every check passes: the far end 0.3222 again, the floor's spread 0.0823 against 0.0766 (run a04, 5 of 5). Right on average, and a little noisier. The sure walls are a rule all the same: they keep the right panel's first three walls exactly the left panel's, so that the two differ only in what comes after. Checked only by reading.
Q: Three white mirrors head on, 0.92 each: the chance at the third wall?
A: 0.92 x 0.92 x 0.92 = 0.779.
Q: The cap left out?
A: A path whose throughput is 1 or more in a channel always goes on, since `u` is below 1, until `kMostWalls` ends it. No run here measured it: checked only by reading.

@nudge
After the division, what is the survivor's largest channel?

@nudge
The left panel and the right panel both look at the same wall counter. Which test does each make with it?

@mine

@seen The corridor is there. On the left, three reflections deep and then black; on the right, the strips and the ball go on into the distance, grainy. 1 of 5: the left panel's far end, 0.0044. Every frame still draws frame 0's numbers and replaces the last, so the right panel is one frame of 16 paths: its floor spreads by 0.1945, its far end reads 0.2854 and the glow 0.3630 and 0.5034, all three below their ranges (`renders/stepregions.out`). Step 14 averages the frames.

## Step 14 · Sixteen frames, averaged {think sim=14}

The frames are averaged. `"pictures"` also makes the **average**, an image that keeps every pixel's running mean from
frame to frame. Each frame asks your framework's `NextAccumulationFrame` for its weight, and `mirrors.comp` takes the
average towards the frame's estimate by that weight. Three frames of 16 paths a pixel, and one pixel's average:

```
PathTracing::AccumulationState state;
PathTracing::AccumulationKey picture;                      // the camera, the extent, the sure walls: the same every frame
picture.extent = {512u, 256u};
picture.maxBounces = 3u;
PathTracing::AccumulationStep first = PathTracing::NextAccumulationFrame(state, picture, 16u);   // a reset, weight 1: frame 0 is the average
PathTracing::AccumulationStep second = PathTracing::NextAccumulationFrame(state, picture, 16u);  // no reset, weight 0.5: 16 of 32 paths
PathTracing::AccumulationStep third = PathTracing::NextAccumulationFrame(state, picture, 16u);   // weight 0.3333: 16 of 48
float average = 0.4f;                                      // a pixel after frame 0, say
average = average + (0.8f - average) * second.weight;      // 0.6: frame 1's estimate, 0.8, counts a half
average = average + (0.3f - average) * third.weight;       // 0.5: the mean of 0.4, 0.8 and 0.3
```

After N frames of s paths the noise is `sigma / sqrt(N s)`, still falling ([Lesson 138](lesson:138#step-1), Step 1):
16 frames of 16 paths are 256 paths a pixel, a quarter of one frame's noise. `NextAccumulationFrame`
([Lesson 138](lesson:138#step-8), Step 8) keeps the frames and samples so far in the state. It gives the new frame's
share, its samples over all samples so far. It starts over when the key is not the one it was given last, as
[Lesson 140](lesson:140#step-14)'s App A used it (Step 14 there). The key says what the picture is
([Lesson 138](lesson:138#step-3), Step 3): the camera, the extent, and the bounces the picture is made with, here the
three sure walls. None of them changes in this app, so the average starts over only at frame 0.

The frame's index is pushed, and `PixelRng` takes `PcgHash` of the seed plus it: every frame draws numbers of its own.
A reset has the weight 1; the shader then takes its estimate as the average outright, and does not read an image whose
contents are undefined.

**The contract.** `"pictures"` also makes the average, the target's size, `R32G32B32A32_SFLOAT`, storage usage, at
binding 1. Each frame's key, of the README's camera, the target's extent and 3 bounces, gives the push constants'
weight, and a reset or a barrier for the average. `mirrors.comp` takes the average towards the paths' estimate by that
weight, stores it, and stores `1 - exp(-average)` in the picture.

@byhand
Q: Frame 15's weight?
A: 16 / 256 = 0.0625: the sixteenth frame is a sixteenth of the paths.
Q: Every frame given the weight 1?
A: Each frame replaces the last, and the picture is one frame's 16 paths: the floor's spread 0.1977, the far end 0.2908 (run a13, 1 of 5).
Q: Frame 0 pushed in every frame?
A: Every frame draws the same numbers, and 16 copies of one frame average to that frame: the floor's spread 0.1945, Step 13's (run a14, 1 of 5).
Q: The key's scene version set to the frame's number?
A: Every frame is a reset with the weight 1: every value as run a13's (run a15, 1 of 5).
Q: The update the wrong way round, `estimate + (average - estimate) x weight`?
A: At frame 15 the last frame counts 15 / 16 and the 15 before it a sixteenth: the floor's spread 0.1882 (run a16, 1 of 5).
Q: `NextAccumulationFrame` called twice a frame, and the second answer used?
A: Frame 0's second answer is no reset, with the weight 0.5, so the average is never taken from `UNDEFINED` and the shader reads it. The layer (1.4.357) reports at the submit that the command buffer "expects VkImage 0x1c000000001c[average] (subresource: aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, mipLevel = 0, arrayLayer = 0) to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (the handle is that run's). FRG's messenger lets the call through; the framework counts the layer's error and ends the run with code 1, and stage 4 stops (run a17).
Q: No barrier between one frame's writes of the average and the next frame's reads?
A: Every value the same, every check passing, and the layer (1.4.357, under FRG's messenger) reports nothing (run a18, 5 of 5): the framework waits for each frame's fence before the next is recorded. Why the layer says nothing was not measured. Checked only by reading.
Q: The check's spread fell from 0.1945 to 0.0766, two and a half times, not four. Why?
A: Not measured here. The region also holds the floor's own shading under the ball, which is not noise and does not fall, and the picture's curve; either may be why.

**Also required.** `NextAccumulationFrame` is called once a frame, with the app's `AccumulationState`, the key and the
samples (By hand has what twice does); the frame's `Index()` is pushed as `frame`. On the step's `reset` the average
goes from `UNDEFINED` to `GENERAL`. On every other frame a memory barrier (`RecordMemoryBarrier`,
[Lesson 26](lesson:26#step-25), Step 25) goes from the compute shader's storage writes to its storage reads and
writes. It makes the last frame's average visible to this one. With `push.weight` below 1 the shader reads the old
average from the image; else it does not read it. The image is named `"average"`. The average is in 32-bit floats: an
8-bit image would round each frame's small step away. No run here changed the format. Checked only by reading.

**Write**:

- the average's image and its binding
- in `ExecuteIteration` the key, the step, the push constants and the reset or the barrier
- the members `average_` and `accumulated_`
- `kEye`, `kLookAt`, `kFieldOfView` and `kSureWalls` in the unnamed namespace
- in `mirrors.comp` binding 1 and the update, in place of Step 12's store.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` gives a pointer to the first of a matrix's 16 floats, in the order glm keeps them.
`std::copy_n(from, n, to)` copies `n` elements from `from` onward to `to`, as a loop of `n` assignments would.
@end

@nudge
Which frame must not read the average's image, and what tells the shader that it is that frame?

@nudge
`NextAccumulationFrame` both reads the state and takes it on a frame. How often may a frame call it?

@mine

@seen All five stages pass, 5 of 5: App A is done. Sixteen frames averaged: the right panel's floor spreads by 0.0766, where one frame's spread by 0.1945; the far end reads 0.3222 on the right and 0.0081 on the left; the glow 0.4236 and 0.5785.

## Step 15 · App B: the app, its options, and a device that can dispatch {quick sim=15}

App B's first form: App A's three files as they stood after Step 9, the class renamed `VariancePoster`, its brief its
own, and the device without ray tracing. App B's box is Part 1's furnace, seen from its centre. From inside a box the
wall a ray meets is worked out in a few lines of the shader (Step 16). So nothing is built and nothing is traced.

**The contract.** The constructor declares `--samples` (16) and `--seed` (142); `Setup` runs one step, `"device"`: a
`DeviceFeatureSet` with `ComputeOperations()` made with `CreateDevice`. Each frame clears the target to Step 9's grey,
leaves it in `FinalLayout()`, and submits once.

**Also required.** The class `Apps::VariancePoster`, final, in `Source/VariancePoster.hpp` and
`Source/VariancePoster.cpp` (the README's names); drawing stays asked for, as in Step 9, for the blit. Checked only by
reading.

**Write** `main.cpp`, `VariancePoster.hpp` and `VariancePoster.cpp`.

@mine

@seen The framework and the app build and run, with no message from the validation layer. Stage 3 has nothing to check for App B, whose spec names no shader; stage 5 reads Step 15's dark grey, 0.1020 in every region: 0 of 12.

## Step 16 · The poster: four bands, two of them by fixed limits {think sim=16}

`Setup` gains the steps `"picture"` and `"pipeline"`. Each frame dispatches `poster.comp` four times, once a band, and
blits its picture onto the target. `poster.comp`, new, fills the top 128 rows of each band with the mean of `samples`
paths in the furnace. For now band A ends its paths at wall 4, band B at wall 64, and bands C and D as band
B. A path through the centre of place (100, 20) of a band, to its first wall and on to a second (`Wall` is this
step's function, in C++):

```
glm::vec3 d = glm::normalize(glm::vec3{(100.f + 0.5f) / 128.f - 0.5f, 0.5f - (20.f + 0.5f) / 128.f, -1.f});  // place (100, 20), its centre: (0.261, 0.311, -0.914)
glm::vec3 n;
glm::vec3 first = Wall(glm::vec3{0.f}, d, n);                    // (0.285, 0.340, -1): the back wall, 1.094 away; n is (0, 0, 1), into the box
glm::vec3 second = Wall(first, glm::vec3{0.6f, 0.f, 0.8f}, n);   // (1, 0.340, -0.047): the right wall, 1.191 on; n is (-1, 0, 0)
float bandA = 0.1f * (1.f + 0.8f + 0.64f + 0.512f + 0.4096f);    // 0.3362: walls 0 to 4, whichever walls they are
float stored = std::round(bandA * 255.f) / 255.f;                // 0.3373: 85.7 of 255, stored as 86
```

From a point inside the box along a direction `d`, the face ahead in each of x, y and z is at +1 or at -1. The sign of
`d` there decides which. Its distance is `|(±1 - p) / d|`, and the nearest of the three is the wall met. Its normal
points back into the box. The second direction above has a 0 in it: the distance in y is infinite, and never the
nearest.

Every wall adds `kEmit`, 0.1, times the throughput, and then multiplies the throughput by `kAlbedo`, 0.8. Each next
direction is drawn about the wall's normal with the density `cos(theta) / pi` ([Lesson 135](lesson:135#step-2),
Step 2): then `f cos(theta) / pdf` is the albedo itself. So a path that ends at wall 4 brings back 0.3362 whatever its
directions were, and band A has no noise: Step 1's sum.

Each band is its own way of ending a path, and Step 19 times each band on its own. So the frame dispatches the same
pipeline four times, 16 by 40 groups each, and the push constants say which band. The four dispatches write different
pixels of one picture, but the synchronization layer does not track which pixels a shader writes: it sees two
dispatches writing one image with nothing between them. A barrier from the compute shader's storage writes to its
storage writes after each band (`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25) orders them.

**The contract.** `"picture"` makes the picture, and `"pipeline"` the set, one band's groups and the pipeline from
`Shaders/poster.comp`. Each frame dispatches four times, band b with the push constants
`{b, samples, seed, the frame's index, 0.f, 0u}` and the barrier after it, then blits as App A. In rows 0 to 127
`poster.comp` stores the mean of `samples` of the README's paths, grey, alpha 1; in every other row (0.08, 0.08, 0.08).

@byhand
Q: Band B's sum, and what is stored?
A: `0.1 (1 - 0.8^65) / 0.2` = 0.4999997, a hair under 127.5 of 255: stored as 127, 0.4980.
Q: Band A ended a wall early, at wall 3, or a wall late, at wall 5?
A: 0.2952 or 0.3689, both outside band A's range, 0.325 to 0.35. Not run here: worked out by Step 1's sum. Walls count from 0, so "after 4 bounces" is wall 4, the fifth wall.
Q: The pixel's paths added, not averaged?
A: 16 x 0.336 = 5.4, stored as white: every band is white (run b06, 6 of 12).
Q: The pixel's stream started again for every path?
A: Nothing shows at this step: every path of bands A and B brings the same light whatever its numbers. With Step 17's roulette a pixel's 16 paths are one path 16 times: band C reads 0.4487, its spread 0.3075 (run b10, 6 of 12).
Q: No barrier between one band and the next?
A: The layer (1.4.357) reports at each later dispatch: "WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkImageView 0xa000000000a, which was previously written by another vkCmdDispatch command." (the handle is that run's), 9 times in the run's 3 frames. FRG's messenger lets the calls through, the picture comes out the same, and the framework ends the run with code 1 on the layer's errors: stage 4 stops (run b17).
Q: What do the checks of the standard errors and the bars read at this step?
A: The dark grey, 0.08, stored as the byte 20: 0.0784. One of them passes by accident: "Band C's bar ends before three quarters of band B's" reads one pixel, and asks only that it be dark (`renders/stepregions.out`).

**Also required.** The README has each call of `Setup` and of the frame in its order, and the path; the timer waits for
Step 19, and `kSure` and `kSurvive` for Step 17. `"picture"` returns `InvalidArgument` unless the target is 512 by 320
and the samples at least 2; a problem `ValidateDispatch` finds ends `"pipeline"` with `NotSupported`. The limit is
tested after the wall's light is added. The push block's 24 bytes, `band`, `samples`, `seed`, `frame`, `share`, then
`timed`, as the shader declares them: a `static_assert` holds the size, and the order is yours to keep. Checked only by
reading.

**Write**:

- the steps `"picture"` and `"pipeline"`, `MakePicture()`, `MakePipeline()`, the struct `Push`, the members they fill
- the frame's four dispatches and its blit, in place of Step 15's clear
- `Shaders/poster.comp`, with Lesson 139's four functions, `AboutNormal`, `Wall`, `Path` and `main`.

@details Need a reminder? GLSL's out
A GLSL function returns one value. A parameter marked `out` is a second way back: the function writes it, and the
caller's variable holds what was written when the call returns. `vec3 Wall(vec3 p, vec3 d, out vec3 n)` returns the
point and hands back the normal.
@end

@nudge
Walls are counted from 0. After 4 bounces, which wall has a path just reached?

@nudge
For each of x, y and z, which face is ahead of the point: what decides between +1 and -1?

@mine

@seen The poster's top row is there: band A 0.3373, band B 0.4980, and bands C and D, ended at band B's limit for now, 0.4980 too, all four smooth; the rows below are dark grey. 5 of 12: the four means, and, by accident, "Band C's bar ends before three quarters of band B's", whose pixel is the dark grey. Bands C and D have no noise, 0.0000, where the roulette's belongs.

## Step 17 · Russian roulette in bands C and D {think sim=17}

`poster.comp` again: bands C and D stop ending their paths at band B's limit and play Russian roulette, as Part 1's
shader did.

**The maths, whole.** Step 2's rule, in the box whose exact answer is known. At each wall from `kSure` of the band
on, after the wall's light is added and the throughput multiplied by 0.8, the path draws a number. At or above
`kSurvive`, 0.8, the path ends; below it the path goes on, and its throughput is divided by 0.8. Band C plays from
wall 0. Band D plays from wall 3, after three sure bounces.

The chance is a constant here. Every wall [[reflects]] 0.8. So a chance taken from the throughput, as App A takes it
(Step 13), would also be 0.8 at every wall but one: band D's first played wall. There the throughput is 0.41. The
constant says it outright, and is what Part 1 measured.

Nothing else ends a path: no limit stands beside the roulette, only the README's guard, `kMostWalls`, 4096.

Step 2's sums, as the shader's numbers:

```
float albedo = 0.8f, survive = 0.8f;
float carried = albedo / survive;                          // 1: a path that goes on carries what it carried before the wall
float threeWalls = 3.f * 0.1f * carried;                   // 0.3: a band C path that ends at its third wall, 0.1 from each
float walls = 1.f / (1.f - survive);                       // 5: the first wall, then each next one with the chance 0.8
float meanC = 0.1f * walls;                                // 0.5: right on average, with no limit
float sure = 0.1f * (1.f + 0.8f + 0.64f + 0.512f);         // 0.2952: band D's walls 0 to 3, the same for every path
float each = 0.1f * 0.512f * carried;                      // 0.0512: what each wall after them adds
float meanD = sure + each * survive / (1.f - survive);     // 0.5: 4 more walls on average
```

@question 1.2 0.001
**A long path.** A band C path reaches twelve walls. What does it bring back?
@hint
Its throughput is 1 at every wall.
@worked
12 x 0.1 = 1.2, more than twice the right answer. Such paths are rare, and they are the noise: a mean of 16 paths
spreads by 0.112 (Step 2).
@end

@question 0.3976 0.0001
**Band D, six walls.** A band D path ends at its sixth wall. What does it bring back?
@hint
Four sure walls, then two more at 0.0512 each.
@worked
0.2952 + 2 x 0.0512 = 0.3976.
@end

@question 8 0
**Band D's length.** How many walls does a band D path reach on average?
@hint
Four are sure. After the fourth, each next wall is reached with 0.8 of the chance of the one before.
@worked
`4 + 0.8 / (1 - 0.8)` = 4 + 4 = 8. Part 1 measured 7.99 rays a path (Step 3).
@end

@question 0.2952 0.0001
**Band D, the least.** What is the least a band D path can bring back?
@hint
Its first played wall is wall 3, and a wall's light is added before the roulette is played.
@worked
0.2952: walls 0 to 3 count whatever number is drawn at wall 3. Band C's least is 0.1, its first wall.
@end

**Write** in `poster.comp`: `kSure` and `kSurvive` as the README gives them, and in `Path`, in place of Step 16's
stand-in for bands C and D, the roulette. Its edge cases:

- the wall's light is added and the throughput multiplied by `kAlbedo` before the roulette is played, so the wall a
  path has reached counts in full
- band D's walls 0 to 2 are not played for, and its wall 3 is
- a number equal to `kSurvive` ends the path
- bands A and B end as they did
- no limit but `kMostWalls` ends a path of band C or D.

@byhand
Q: The paths that go on not divided by 0.8: what do the two bands read?
A: Band C 0.2779 and band D 0.3863, and both "right on average" checks fail (run b01, 6 of 12).
Q: Divided by 0.2, the chance of ending?
A: Step 4's sum that never settles, each wall 3.2 times the one before on average: bands C and D are white (run b02, {os|6 of 12|5 of 12: band C's bar, its time as a share of band B's, came out too long as well}).
Q: The test the wrong way round?
A: Band C 0.1248 and band D 0.3083 (run b03, 6 of 12).
Q: Band D with 1 sure bounce, not 3?
A: Still right on average, and noisier: its spread 0.0896 where "Band D's three sure bounces halve the noise" allows 0.045 to 0.07, its standard errors 0.3398 (run b04, 10 of 12).
Q: Band B's limit kept in bands C and D, with no roulette?
A: Step 16's picture: bands C and D 0.4980 with no spread and no standard error (run b05, {os|8 of 12|7 of 12: band C's bar, its time as a share of band B's, came out too long as well}).
Q: A limit of 64 kept beside the roulette?
A: It would cut a path only with the chance 0.8^64, about 6 in 10 million. No run here measured it: checked only by reading.
Q: The roulette played before the wall's light is added?
A: The wall a path has reached would count only for the paths that go on. No run here measured it: checked only by reading.

@nudge
After the division, what is band C's throughput?

@nudge
Band D's three sure bounces take it to which wall, counted from 0?

@mine

@seen Bands C and D are grainy now, band D half as much as band C: spreads 0.1128 and 0.0570, both means 0.5001. 7 of 12: the standard errors (Step 18) and the bars (Step 19) are still dark grey.

## Step 18 · Every pixel's standard error, from its own paths {think sim=18}

`poster.comp` again: each pixel of the top rows also works out how far its own mean is likely to be off, and stores
it 128 rows below.

**The maths, whole.** Part 1 measured band C's spread across its pixels, 0.112: how far one pixel's mean of 16 paths
strays from 0.5. A real scene has no band of equal pixels to measure that across, and no exact answer to compare
with. But each pixel can say it alone, from its own paths.

A pixel's n paths are n samples of one random number. That number's variance, its spread squared
([Lesson 136](lesson:136#step-2), Step 2), can be estimated from the samples themselves: the sum of their squared
differences from their own mean, over n - 1. Over n - 1, not n: the samples' own mean sits closer to them than the
true mean does, so the sum comes out a little small. Dividing by n - 1 makes up for it (Lesson 136 names this
correction in its Step 4). One pass over the paths is enough, with two sums: the sum of squared differences is
`squares - n x mean^2`, where `squares` is the sum of each path's light squared.

The mean of n samples strays by one sample's spread over the square root of n (Lesson 136, Step 2). So the pixel's
**standard error** is `sqrt(variance / n)`: an estimate, from the pixel's own paths, of how far its mean is likely to
be from the right value.

In bands A and B every path brings the same light, and the variance is 0 on paper. In floats `squares - n x mean^2`
can come out a hair below 0, so the variance is kept at least 0 before its square root is taken.

The standard error is stored 4 times larger: 0.11 would be a dark grey, hard to read, and 4 times it is below 1 on
average in every band. In band C a few pixels whose paths ran long reach 1 and are stored white: 45 of the 16384 in the
finished app's capture (`renders/bars.out`).

```
float x[4]{0.1f, 0.2f, 0.6f, 0.3f};                        // four paths' light (the app takes 16)
float sum = x[0] + x[1] + x[2] + x[3];                     // 1.2
float squares = x[0] * x[0] + x[1] * x[1] + x[2] * x[2] + x[3] * x[3];  // 0.5
float n = 4.f, mean = sum / n;                             // 0.3
float variance = (squares - n * mean * mean) / (n - 1.f);  // 0.0467: 0.14 over 3
float error = std::sqrt(variance / n);                     // 0.108: how far a mean of four such paths strays
float stored = 4.f * error;                                // 0.432: the grey 128 rows below
```

@question 0 0
**All alike.** Band A's 16 paths each bring 0.336. The pixel's standard error?
@hint
What is each path's difference from the mean?
@worked
0: every path is the mean, so the variance is 0.
@end

@question 0.0516 0.0001
**Two kinds.** Of a pixel's 16 paths, 8 bring 0.1 and 8 bring 0.5. Its standard error?
@hint
The mean is 0.3, and `squares` is 8 x 0.01 + 8 x 0.25.
@worked
`squares` = 2.08; less 16 x 0.09 = 1.44 leaves 0.64; over 15, the variance is 0.0427; over 16, 0.00267, whose square
root is 0.0516.
@end

@question 0.968 0.001
**Over n.** The variance divided by n where n - 1 belongs, with n = 16. By what factor does the standard error change?
@hint
The variance changes by 15 / 16.
@worked
`sqrt(15 / 16)` = 0.968. By hand has what the app then reads.
@end

@question 0.5 0
**Four times the paths.** With `--samples 64` in place of 16, by what factor does a pixel's standard error change, on
average?
@hint
The variance of one path does not change; n does.
@worked
`sqrt(16 / 64)` = 0.5: four times the paths halve it.
@end

**Write** in `poster.comp`, in the top rows:

- the sum of squares beside the sum
- the variance and the standard error
- the mean stored at the pixel as before
- 4 times the standard error, grey, alpha 1, at the pixel 128 rows below.

Its edge cases:

- the variance is at least 0
- rows 128 to 255 are written by the invocations 128 rows above them, so an invocation in those rows writes nothing
- rows 256 and below stay (0.08, 0.08, 0.08).

@byhand
Q: The paths' spread stored, without the division by n?
A: The spread of one path, not of the mean: 4 times too large. Band C's read 0.9888, nearly white, and band D's 0.8035 (run b07, 10 of 12).
Q: The squares without the mean taken off?
A: Band A, whose paths are all alike, shows an error it does not have: 0.3490 (run b09, 9 of 12).
Q: Every path of a pixel given the same numbers?
A: The pixel's 16 paths are one path 16 times: no error is seen inside the pixel, and the band spreads by 0.3075 where 0.1128 belongs; band C reads 0.4487 (run b10, 6 of 12). A standard error counts on the samples being drawn apart.
Q: The middle rows read 0.4226 and 0.2173 in bands C and D. As standard errors?
A: Over 4: 0.106 and 0.054, a little below the 0.1128 and 0.0570 the pixels spread by across the bands. The square root of a variance that is right on average comes out low on average.
Q: The range of band C's standard errors is 0.414 to 0.434. Does it tell n from n - 1?
A: Yes: over n they read 0.4092, 0.968 of 0.4226 and 0.005 below the range (run b08, 11 of 12). It held for 11 seeds, 0.4226 to 0.4255 (Step 6).

@nudge
Which two sums does one pass over the paths need?

@nudge
Which invocation writes the pixel at row 128 + y of a band?

@mine

@seen The middle row shows each pixel's standard error, 4 times: black under bands A and B, grainy grey under C, darker under D, 0.4226 and 0.2173. 10 of 12: the bars are still dark grey.

## Step 19 · Each band timed on the GPU, and its bar {think sim=19}

`Setup` gains a step `"timer"`, each frame times each band's dispatch on the GPU, and `poster.comp` draws each band's
time in the frame before as a bar. One run's times in frame 1, from `renders/times.out`, and band C's bar:

```
double whole = 478400.0 + 4582100.0 + 1653400.0 + 1821700.0;   // 8535600 ns: the four bands in frame 1; region 4 holds them all
std::vector<std::string> fine = Profiling::ValidateTimings({{"band C", 1653400.0}}, whole);    // empty: a time, inside region 4's
std::vector<std::string> none = Profiling::ValidateTimings({{"band C", 0.0}}, whole);          // one problem: 0 ns is not a time
std::vector<std::string> over = Profiling::ValidateTimings({{"band C", 2.0 * whole}}, whole);  // one problem: longer than region 4
float share = float(1653400.0 / 4582100.0);                    // 0.361: band C's time over band B's, the longest
float length = share * 112.f;                                  // 40.4: the bar covers x - 8 from 0 to 40, 41 pixels
bool dark = !(float(92 - 8) < share * 112.f);                  // true: x = 92, three quarters along, is past the bar's end
```

`GpuTimer` ([Lesson 80](lesson:80#step-9), Step 9) holds two queries a region: `Begin` writes a timestamp, and `End`
another once the work before it is done. Its queries are reset in the command buffer before they are written, every
frame. A timestamp exists only once the GPU has run the work. The framework waits for each frame's fence before the
next frame starts. So at the start of frame k, frame k - 1's times are there. `Read`
([Lesson 80](lesson:80#step-10), Step 10) returns each region's nanoseconds, or nothing for a region not written.

A region never ended, or ended before it began, is not a time. `ValidateTimings` ([Lesson 80](lesson:80#step-11),
Step 11) flags a region at or below 0 ns, or longer than the frame that holds it; here region 4, the four bands
together, is that frame. In the trace the four bands' sum stands in for region 4's time, which is at least that.

A time in milliseconds is this machine's; another GPU takes another time. So the bar shows each band's time over the
longest band's, and band B's runs to the end.

Frame 0 has no times to show. And in frame 0 of all three runs band A, the pipeline's first dispatch, took 16.5 to
18.9 ms, longer than band B's 4.6. Lesson 80 measured a pipeline's first dispatch taking longer too
([Lesson 80](lesson:80#step-4), Step 4), and on what was not looked into. So the spec runs 3 frames: the capture is
frame 2, whose bars show frame 1's times.

**The contract.** `"timer"` makes a `GpuTimer` of 5 regions: region b for band b, region 4 for the four together. From
frame 1 on, a frame first reads the frame before's times. Each band's share is its time over the longest that counts
as a time. A band with none gets the share 1 and `timed` 0. `poster.comp` draws each band's bar in rows 256 to 319, as
long as its share of 112 pixels: orange when `timed` is 1, red when it is 0.

@byhand
Q: Band A's share and band D's, from the trace's times, and their bars?
A: 0.4784 / 4.5821 = 0.104, 12 pixels; 1.8217 / 4.5821 = 0.398, 45 pixels.
Q: Band B's bar, and the pixel "Band B took the longest: its bar runs to the end" reads?
A: The share is 1, so the bar is lit from x = 8 to x = 119 of its band. The check reads pixel (243, 288), x = 115 of band B: orange, the bytes (242, 153, 38).
Q: Which pixel does "Band C's bar ends before three quarters of band B's" read?
A: (348, 288): x = 92 of band C, 84 along the bar, three quarters of 112. It is lit only for a share above 0.75; at 0.361 it is the dark grey, the byte 20.
Q: The timer's queries never reset?
A: The layer (1.4.357) reports each timestamp's write: "query not reset. After query pool creation, each query must be reset (with vkCmdResetQueryPool or vkResetQueryPool) before it is used. Queries must also be reset between uses.", 10 times, its default limit for one message. FRG's messenger lets the calls through, and the framework ends the run with code 1 on the layer's errors: stage 4 stops (run b11).
Q: Band C's region never ended?
A: It has no time, so its share is 1 and `timed` 0: its bar is red, and runs to the end. The check "Band C's time was measured: its bar is orange" reads the bar's first pixel, (264, 288), and fails. So does "Band C's bar ends before three quarters of band B's" (run b12, 10 of 12).
Q: Each band's `End` recorded before its `Begin`? Region 4 never written? All four bands timed in band A's region?
A: Each leaves no band with a time that counts: the bars of bands B and C, the two the checks read, are red (runs b13, b14 and b15, each 9 of 12).
Q: Each time over the shortest band's, not the longest?
A: Every share is 1 or more, and every bar runs to the end: "Band C's bar ends before three quarters of band B's" fails (run b16, 11 of 12).
Q: Frame 0's times in the capture?
A: Band A's 16.5 ms would be the longest: band B's share 0.277, its bar 32 pixels, dark at the pixel its check reads. Not run here: worked out from `renders/times.out`.

**Also required.** The README has each call of the frame in its order, the log lines, and the bar's rows, start and
colours. A band's time counts as a time when it and region 4's are there and `ValidateTimings` of the band's name and
time, inside region 4's, is empty (By hand: runs b12 to b15). And, checked only by reading:

- `"timer"` first reads `QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) of the device's
  `PhysicalHandle()` and its graphics queue's family, and makes the timer with `GpuTimer::Create`
- a failure of either, or of `Read()`, is returned.

The times are read at the start of the next frame, before the timer's `Reset` is recorded: the next frame's reset
throws them away (Lesson 80, Step 10).

**Write** the step `"timer"`, `MakeTimer()` and `ReadTimes()`, the members `timer_`, `share_` and `timed_`, the
regions round the four dispatches, the push constants' last two members, and the bar in `poster.comp`.

@details Need a reminder? std::optional
A `std::optional<double>` holds a `double` or nothing. Test it before you use it: `if (time)` is true when it holds a
value, and `*time` is that value. `GpuTimer::Read` returns one for each region: nothing for a region whose two
timestamps were not both written.
@end

@nudge
The bands are regions 0 to 3. Which region holds all four, and how many regions does the timer need?

@nudge
Which band's share is exactly 1, and why?

@mine

@seen All five stages pass, 12 of 12: App B is done, and with it both apps. The bars show frame 1's times: band B's the longest, running to the end, 112 pixels; band A's short, 12; band C's 42, a little over a third of band B's, and band D's 47, about two fifths, on this GPU in this capture (`renders/bars.out` counts them in the picture).

@details Deeper: what the four times say
From three runs of the finished App B (`renders/times.out`). On this GPU, in frame 1, band A took 0.46 to 0.48 ms, band
B 4.58 to 4.86, band C 1.65 to 1.67 and band D 1.82 to 2.01. Band B's 65 walls a path cost the most, as they should. But
band C traces 5 walls a path on average, as many as band A, and took more than three times as long: 3.5 to 3.6 times in
these runs. Why was not measured here; a likely reason is that a GPU runs the invocations of a group side by side, and a
group's paths take as long as its longest.
@end

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 142
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe,
with the course's [[reference]] framework in place of yours. Every picture check is a range that held for 11 seeds and
for a store rounded down or up (Step 6); another GPU's arithmetic should stay inside them, but no run here used
another GPU. App B's bars are this GPU's times. On a GPU that overlaps its work, two regions may overlap, and their
sum is more than the time they took (Lesson 80, Step 4). So a bar may come out longer than its band took.

Then play: App A with `--frames 64`, and watch the right panel's grain fall; App B with `--samples 64`, and watch bands
C and D grow smoother and their standard errors halve.

@box At work
Production path tracers play Russian roulette after a few bounces, usually with a survival chance taken from the path's
throughput, as App A does. That way a path carrying little light is likely to end, and one carrying a lot is likely to
go on. The rule is the same as in the furnace: whatever the chance, the survivors are divided by it. A roulette's cost
is measured in time, not only in rays: App B's band C took about three and a half times band A's time for as many
walls a path (Step 19's Deeper box).
@end

# Where this shows up next

- [Lesson 143](lesson:143) is refraction, total internal [[reflection]] and caustics.
