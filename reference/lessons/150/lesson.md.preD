lesson: 150
title: ReSTIR for indirect light
emoji: 🪞
kind: Shader
time: about four hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 149, about ten minutes. A colleague's test for a finite number lets a NaN through. Before you open
a hint, say what `NaN > 1.0f` gives, and what `NaN < 1.0f` gives.

@fixit 149a

# Before you start

@outcome
ReSTIR for light that has bounced once. A reservoir now keeps a **sample point**, where a bounce landed, and the light
leaving it; reusing a neighbour's point means seeing it from here, and the solid angle it covers changes, by the
**Jacobian**. Measured first, with a program in plain Vulkan: a matte floor under a ceiling panel whose light is known,
every pixel's exact value worked out on the CPU, four ways of reuse, twenty renders through Lesson 149's
`EstimateBias`, and four mistakes. Then two apps of yours on your framework, checked by `RunApps`. App A, **the room**:
a red wall, a green wall and a box under one lamp, whose ceiling gets only light that bounced; three panels show the
lamp alone ([Lesson 146](lesson:146)'s reservoir of points on the lamp), one bounce with no reuse (its point's light
found by [Lesson 141](lesson:141)'s MIS), and the same bounce reused from last frame and from neighbours. App B, **the
check**: the same light in a room with a glass ball ([Lesson 143](lesson:143)'s refraction), found by ReSTIR and by a
slow reference, their difference block by block, and the reservoirs read back and checked by
[Lesson 149](lesson:149)'s `ValidateReservoirs`.

**Time:** about four hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir of points {background}

Lessons 146 and 148 chose among lights, each a fixed point with a known power. Indirect light has no list: it comes
from wherever a bounce lands. Here the floor, albedo 0.5, lies under a ceiling panel 0.3 above it, from -1.5 to 1.5 in
x and z, whose leaving radiance is given: 0.16 where x < 0, 0.48 where x >= 0. Each pixel looks straight down from just
under the panel, so the floor sees only the panel's light: one bounce.

@figure bounce

Each frame, each pixel traces one cosine-weighted bounce. A bounce that hits the panel is a candidate with weight
`p_hat / pdf`, which comes to `albedo x L`, 0.08 or 0.24; a bounce that misses is a candidate too, with weight 0, so
the reservoir starts with a count of 1, the one bounce, before the bounce is traced. The reservoir keeps the point and
its radiance in place of a light index, so it grows to 32 bytes. Part 1's shader (`renders/shaders/shader.comp`, the
old single app's) keeps this reservoir:

```
struct Res { vec4 pointL; float weightSum; uint count; float W; float pad; };
```

## Step 2 · Another pixel's point, seen from here {background}

Temporal reuse is Lesson 148's: the same pixel, the same floor point, last frame's point seen from the same place. A
neighbour's point is different. The neighbour found it with its own bounce, so its weight is in the neighbour's solid
angle; seen from here the same point covers another one.

@figure jacobian

The **Jacobian** `J` converts one into the other, and multiplies the neighbour's weight: `p_hat here x W x M x J`. In
general `J` holds a ratio of cosines too; under a panel parallel to the floor the cosine ratio is `d_there / d_here`
as well, so `J = (d_there / d_here)^3`, and a point nearer to this pixel than to the neighbour looks larger from here,
`J > 1`; a farther one smaller. Band D leaves `J` out on purpose, so that its effect can be measured.

## Step 3 · Measured: the exact values, and four bands {background}

Every pixel's exact value is `(albedo / pi)` times each half's radiance times the cosine-weighted solid angle that
half fills in the pixel's [[view]] (the integral of the cosine over it, at most pi), worked out exactly by Lambert's
formula for a polygon. Then Part 1's shader, 8 frames of two passes, four bands of 64 by 128 pixels, each band's mean
and spread taken as `RunApps`' checks take them (`renders/measure150.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out`):

@terminal renders/make.out 1-13

@image 150-given.png,150-nojacobian.png Left: Part 1's shader, the last of 8 frames. Right: band C without the Jacobian. Bands A to D, left to right.

- **The exact values.** Lambert's formula and a sum over 2,000 x 2,000 small cells of each half agree to six digits at
  pixel (0, 0). The band's mean is 0.1510; its pixels run from 0.0718, at a corner over the dim half, to 0.2234 over
  the bright one.
- **Band A**, one plain bounce, came out 0.1499, not 0.1510. Its pixels take only three values: 0, which is exact, and
  the two that rounding [[moves]], 0.08 and 0.24. The 8-bit image stores 0.08 as 20 of 255, 2.0% low, and 0.24 as 61,
  0.3% low. With so few values the rounding never averages out: the expected mean in 8 bits is 0.14991. The renderer
  is right; the image format is not exact.
- **Band B**, temporal, came out 0.1511 and 0.0213 off the exact values a pixel, nearly three times closer than band
  A's 0.0606.
- **Band C**, with the Jacobian, came out 0.1497, but 0.0595 off a pixel: no better than one plain bounce.
- **Band D**, without it, came out 0.1342 and 0.0248 off a pixel: smooth, and too dark.

The validation layer, 1.4.357, reported nothing; the program does not turn on synchronization validation. These
numbers, and Step 4's, were measured on the course's GPU, lavapipe, and not on another: there the last digits may
differ, since its `cos`, `sin`, `sqrt` and division need not round as lavapipe's do.

## Step 4 · Measured: twenty renders, four mistakes, and a cap {background}

One render cannot say whether 0.1497 is right; Lesson 149's tool can. Twenty renders, each seed's random numbers 100
frames on, each band's 20 means through `EstimateBias` against the exact mean:

@terminal renders/make.out 14-20

- Band A: -0.8%, z -7.86, significant; against its 8-bit expectation, 0.14991, z -0.33. The bias is the image's.
- Band B: -0.1%, z -1.79; band C: +0.4%, z +0.88: no bias twenty renders can see.
- Band D: -11.5%, z -109.

The Jacobian is a trade. With it, spatial reuse is right on average and as noisy as no reuse at all; without it, it is
quiet and 11.5% too dark. Temporal reuse, which reconnects nothing, is both right and quiet here. Without `J`, each
neighbour's point is weighed as though this pixel saw it at the neighbour's solid angle: points nearer here are
weighed too little, farther ones too much, and here the two did not cancel.

Then Part 1's shader changed one way at a time:

@terminal renders/make.out 21-44

| The change | Bands B to D | What it shows |
|---|---|---|
| band C without the Jacobian | C 0.1346, spread 0.0502 | band D's result |
| the Jacobian upside down | C 0.2566 | 70% too bright |
| the combined count not summed | all 0 | the count stays 0, so `W` is 0 |
| a bounce that misses not counted | B 0.1594, C 0.1583 | too few candidates counted: too bright |

- **Upside down**: the neighbour's weight should be multiplied by `J`; multiplied by `1 / J` instead, it is off by a
  factor of `1 / J^2`, right only where `J` is 1. Band C came out 0.2566 against 0.1510, 70% too bright.
- **Not summed**: each combine starts from a count of 0 and adds nothing, and `W` is 0: Finalize gives a reservoir
  with a count of 0 a `W` of 0.
- **A miss not counted**: a bounce that misses is a candidate of weight 0. Left out of the count, `M` is too small,
  and `W = sum / (M x p_hat)` too large: band B 5.5% too bright. Band A does not notice: with one candidate, a hit's
  `W` is the same whether the miss counts or not.

And one change that the means hardly show. Last frame's reservoir has its count cut to at most 20 before it is
combined. Without that cap:

@terminal renders/make.out 45-51

Bands A and B did not change: band B's count grows by 1 a frame, the one bounce, and after 8 frames it is at most 8.
Bands C and D changed in 14,227 pixels: each spatial combine adds up to three neighbours' counts to the pixel's own,
and the next frame's temporal combine takes that sum as last frame's count, so there the cap binds. A history whose
count is that large outweighs this frame's one bounce almost entirely. Band C's mean [[moved]] from 0.1497 to 0.1523 and
its spread from 0.0847 to 0.0957; band D's mean from 0.1342 to 0.1307. App A, below, keeps the cap, and there leaving
it out shows (Step 6).

## Step 5 · Two apps: the room, and the check {background}

Steps 1 to 4 measured the technique on one floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take it into a room, where bounced light is most of what there is to see, and then check it.

**App A, the room.** A small room, open at the front: a white floor, ceiling and back wall, a red wall on the left, a
green one on the right, and a white box, lit by one square lamp hanging under the ceiling and facing down. The ceiling
gets none of the lamp's light: all of its light has bounced once, off the floor and the walls, and so has the red and
green that the white walls pick up near the corners. Each pixel traces with ray queries from a compute shader, in two
passes a frame, 16 frames. Three panels of the same [[view]], 768 by 256:

- **left, the lamp alone**: 8 points on the lamp offered to a reservoir, one kept, one shadow ray, as
  [Lesson 146](lesson:146#step-13)'s App A chose a light (Step 13 there);
- **middle, plus one bounce, no reuse**: a cosine-weighted bounce, and the light leaving the point where it lands,
  found two ways at once, a point on the lamp and a cosine-weighted direction, weighed by the balance heuristic, as
  [Lesson 141](lesson:141#step-14)'s App A weighed them (Step 14 there);
- **right, plus the same bounce, reused**: the bounce's reservoir combined with this pixel's from last frame, then
  with 3 neighbours', each neighbour's weight times `J`.

@figure room

**App B, the check.** The same kind of room with no box, and a glass ball in front, through which the camera sees the
room upside down: each camera ray is bent where it crosses the ball's [[surface]], by
[Lesson 143](lesson:143#step-12)'s law (Step 12 there). The picture is the bounced light alone, found two ways. On the
left, ReSTIR, as App A's right panel. In the middle, a **reference**: 8 plain bounces a pixel a frame, no reuse,
averaged over all 32 frames, 256 bounces a pixel in the end: slow, simple, and with nothing to get wrong in reuse. On
the right, the **difference**, block by block: each 8 by 8 block shows ReSTIR's mean over the frames less the
reference's, on grey. Where ReSTIR is right on average the panel is grey; where it is biased, it is not. And along the
bottom, five tiles: at the start of each frame the app reads last frame's reservoirs back and runs
[Lesson 149](lesson:149#step-8)'s `ValidateReservoirs` on them (Step 8 there), one tile for each of its five rules.

@figure check

@image 150-reference-a.png,150-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, after 16 frames, and App B, 768 by 256, after 32.

## Step 6 · Measured: other seeds, and what each mistake looks like {background}

A check of a noisy picture is a range, and a range must hold for any correct app, not only for one stream of random
numbers. Both apps take a `--seed`. Each finished app, built once against the reference framework and run as `RunApps`
runs it with the seeds 1 to 10, each region check read as `RunApps` reads it (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, App A 8 of 8 and App B 6 of 6, each region inside its range. App A:
the right panel's ceiling spread from 0.0309 to 0.0361 (at most 0.045) and averaged 0.2418 to 0.2464 (0.235 to 0.26);
the middle panel's ceiling spread from 0.1637 to 0.1742 (at least 0.12) and averaged 0.1662 to 0.1738 (0.15 to 0.19);
the green wall 0.2779 to 0.2788 (0.27 to 0.29); the floor in the left panel 0.4420 to 0.4438 (0.42 to 0.47); left of
the box 0.0076 to 0.0100 (at most 0.03); the back wall 0.4276 to 0.4316 (0.41 to 0.45). App B: the middle of the
difference panel from 0.4926 to 0.5046 (0.486 to 0.516), the narrowest margin of all, since a bias the check must see
is not much larger than one run's noise there; the reference's spread 0.0426 to 0.0432 (at most 0.06); the ball's edge
0.4360 to 0.4387 (0.40 to 0.47); the three tiles green for every seed.

Then each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every check's value, passing or not). App A has eight picture checks, App B six.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 150 | no temporal reuse: last frame's reservoir never combined | stage 5, 6 of 8 | the right panel's ceiling spreads by 0.1007; 0.2251 |
| a02 | 150 | no spatial reuse: no neighbour taken in | stage 5, 7 of 8 | the right panel's ceiling spreads by 0.0552 |
| a03 | 150 | a neighbour's weight not multiplied by the Jacobian | passes, 8 of 8 | the right panel's ceiling 0.2508; App B sees it (b01) |
| a04 | 150 | the Jacobian upside down: here and there swapped | stage 5, 6 of 8 | the right panel's ceiling 0.2702, spread 0.0511 |
| a05 | 150 | the combined count not summed | stage 5, 5 of 8 | the right panel's ceiling black, 0.0000 |
| a06 | 150 | a bounce that meets no wall not counted | stage 5, 7 of 8 | the right panel's ceiling 0.3013 |
| a07 | 150 | an offer adding 1 to the count, as Lesson 145's `UpdateReservoir` does | stage 5, 4 of 8 | the ceiling 0.1238 on the right, 0.1227 in the middle |
| a08 | 150 | the bounce's candidate weighed by its target, not its target over its pdf | stage 5, 3 of 8 | the ceiling 0.1246 on the right, 0.0826 in the middle |
| a09 | 150 | neighbours on another [[surface]] not left out | passes, 8 of 8 | the right panel's ceiling 0.2453; App B sees it (b05) |
| a10 | 150 | the stored count not capped at 20 | stage 5, 6 of 8 | the back wall 0.5220; the green wall 0.2947 |
| a11 | 150 | the middle panel shaded with the reused reservoir too | stage 5, 6 of 8 | the middle panel's ceiling spreads by 0.0302 |
| a12 | 146 | a point on the lamp weighed by its target alone, not its target over its pdf | stage 5, 5 of 8 | the floor in the left panel 0.8341 |
| a13 | 146 | the lamp reservoir's `W` without the count | stage 5, 5 of 8 | the floor in the left panel 0.9884 |
| a14 | 146 | no shadow ray for the lamp point kept | stage 5, 7 of 8 | left of the box 0.2044 |
| a15 | 146 | the keep test reversed: kept when `u x sum` is above the weight | passes, 8 of 8 | the floor 0.4427, the box's shadow 0.0115 |
| a16 | 141 | no MIS weights: both of the bounce point's samples counted in full | stage 5, 4 of 8 | the green wall 0.3005; the right panel's ceiling 0.3430 |
| a17 | 141 | the lamp's pdf per unit of area, `1 / area`, not per solid angle | stage 5, 3 of 8 | the middle panel's ceiling 0.3064 |
| a18 | 141 | a cosine-weighted direction that meets the lamp not counted | passes, 8 of 8 | the right panel's ceiling 0.2403 |
| a19 | 141 | each sample weighed by the other's share of the pdfs | stage 5, 5 of 8 | the middle panel's ceiling 0.0362 |
| a20 | 150 | no barrier between the two passes | stage 4 | `WRITE_AFTER_WRITE` hazards on the picture, the [[surfaces]] and the reservoirs |
| a21 | 146, 150 | the shadow and visibility rays to the point's full distance | stage 5, 6 of 8 | the right panel's ceiling 0.2028, spread 0.0987 |
| b01 | 150 | a neighbour's weight not multiplied by the Jacobian | stage 5, 5 of 6 | the difference 0.4800: too dark |
| b02 | 150 | the Jacobian upside down | stage 5, 5 of 6 | the difference 0.6385 |
| b03 | 150 | the combined count not summed | stage 5, 5 of 6 | the difference 0.1511: ReSTIR black |
| b04 | 150 | the stored count not capped at 20 | stage 5, 4 of 6 | tile 3 red; the difference 1.0000 |
| b05 | 150 | neighbours on another [[surface]] not left out | stage 5, 5 of 6 | the difference 0.4264 |
| b06 | 150 | the reference not summed over the frames: this frame's bounces alone | stage 5, 5 of 6 | the reference spreads by 0.0800 |
| b07 | 150 | the reference's bounces not multiplied by the albedo here | stage 5, 3 of 6 | the difference 0.2468; the reference spreads by 0.0725 |
| b08 | 149 | `W` without its guard: 0 / 0 where nothing was kept | stage 5, 4 of 6 | tile 0 red; the difference 0.1528 |
| b09 | 149 | the side of the room stored one too high | stage 5, 5 of 6 | tile 2 red |
| b10 | 149 | `ValidateReservoirs` given 4 sides, the last side's index, not 5 | stage 5, 5 of 6 | tile 2 red |
| b11 | 149 | `ValidateReservoirs` given a cap of 19, not 20 | stage 5, 5 of 6 | tile 3 red |
| b12 | 149 | part 0 checked, pass 0's, not the part last frame's results went to | stage 5, 5 of 6 | tile 3 red |
| b13 | 149 | the part this frame will write checked, not the part last frame wrote | passes, 6 of 6 | every tile green |
| b14 | 149 | no barrier from the shader's writes to the host's reads | passes, 6 of 6 | every tile green |
| b15 | 143 | the ratio of the indices upside down | stage 5, 5 of 6 | the ball's right edge 0.2410 |
| b16 | 143 | the normal not turned to the side the ray comes from, on the way out | stage 5, 5 of 6 | the ball's right edge 0.0000 |
| b17 | 143 | the ray not bent: straight on through the glass | stage 5, 5 of 6 | the ball's right edge 0.3671 |
| b18 | 150 | no barrier between the two passes | stage 4 | `WRITE_AFTER_WRITE` hazards on the headers, the sample points, the picture, the [[surfaces]] and the sums |

Every topic's checks fail for its own mistakes: Lesson 150's for a01, a02, a04 to a08, a10, a11, a21, b01 to b07, and
a20 and b18 at stage 4; Lesson 146's for a12 to a14; Lesson 141's for a16, a17 and a19; Lesson 149's for b08 to b12;
Lesson 143's for b15 to b17. Six pass, each said where its rule is (Steps 11, 12, 14 and 20):

- **a03 and a09**, the Jacobian left out, or neighbours on another [[surface]] taken: App A's checks cannot see them.
  Its ceiling [[moved]] from 0.2460 to 0.2508 and 0.2453, inside the noise of one picture. App B's comparison sees both,
  b01 and b05: that is what a reference is for. Without the Jacobian the difference came out 0.4800 where 10 seeds of
  the right app gave 0.4926 to 0.5046 (above).
- **a15**, the keep test reversed: on this floor every point of the lamp brings nearly the same light, so keeping the
  wrong one costs little: the floor 0.4427 against 0.4442.
- **a18**, the direction that meets the lamp not counted: next to the lamp's point sample it brings little here, the
  ceiling 0.2403 against 0.2460, since nothing in the room is close enough to the lamp for it to look large.
- **b13**, the part this frame will write checked: it holds frame f - 2's results, which are as healthy as frame f -
  1's. The tiles check the wrong frame, and no picture can tell.
- **b14**, no barrier before the host reads: the framework waits on every frame's fence, lavapipe's memory is
  coherent and its work runs in order, and the layer, 1.4.357 with the framework's settings, said nothing.

**The mean of a noisy picture bends.** a16, both of the bounce point's samples counted in full, doubles the light
leaving every bounce's point on average, yet the middle panel's ceiling [[moved]] only from 0.1681 to 0.1742, while the
right panel's went from 0.2460 to 0.3430. In the middle panel the extra light comes as a few bright specks, each cut to
white by the clamp before it can raise the mean; reuse spreads it over many pixels. The same bend is why the middle
panel's ceiling averages 0.1681 and the right panel's 0.2460 for the same light: a pixel is written raised to the power
1 / 2.2, and the mean of a power of noisy values is lower than the power of their mean. Each check's range was
measured on its own panel.

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/150a/Source/` (new) | `main.cpp`, `BounceRoom.hpp`, `BounceRoom.cpp`, `Shaders/room.comp` | 8 to 14 |
| `Apps/150b/Source/` (new) | `main.cpp`, `ReferenceCheck.hpp`, `ReferenceCheck.cpp`, `Shaders/check.comp` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its room, its numbers, its options, its checks)
and `expected.spec` (the checks). Each README gives its shader's first lines: the set's bindings, the reservoirs as
they are stored and the push constants are the contract between the shader and its app. Each README also gives the
order in which every random number is drawn, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, in two
passes a frame, as [Lesson 148](lesson:148)'s App B did, and both port Lesson 145's reservoir to GLSL, now keeping a
point and the light leaving it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 146](lesson:146) (the lamp's light by resampled importance sampling: points on the lamp offered
  to a reservoir, each weighed by its target over its pdf, one shadow ray for the one kept) and
  [Lesson 141](lesson:141) (the light leaving a bounce's point, from a point on the lamp and a cosine-weighted
  direction, each weighed by the balance heuristic).
- App B uses [Lesson 149](lesson:149) (`ValidateReservoirs` on the reservoirs read back, its five rules drawn as five
  tiles) and [Lesson 143](lesson:143) (Snell's law: the camera's rays bent through a glass ball).

`RunApps 150` runs both apps, App A and then App B, each through the five stages; `RunApps 150a` runs only App A. Run
`RunApps.bat 150a` (Linux: `./RunApps.sh 150a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `BounceRoom.hpp` and `BounceRoom.cpp`. The class
`Apps::BounceRoom` declares three options of its own, `--seed` (mixed into every pixel's random numbers, 150),
`--candidates` (points on the lamp each pixel's reservoir is offered, 8) and `--neighbours` (neighbours each pixel
takes in, 3); makes a device that can build acceleration structures and ask ray queries from compute shaders; and each
frame clears the whole target to one dark grey and leaves it in the layout the framework expects. A GPU without one of
the three extensions or the three features is not chosen, and a device that cannot be made comes back from `Setup` as
an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Three options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The seed decides which random numbers are drawn; the candidates how many points on the lamp a pixel
   weighs for its direct light (Step 11); the neighbours how many other pixels' reservoirs it takes in (Step 14).
3. **Three extensions, three features**, as [Lesson 148](lesson:148#step-8)'s App A (Step 8 there):
   `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the first
   requires; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`. A
   `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) holds the asks; `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   a dark grey, a stand-in until Step 10 draws, and it goes on to its `FinalLayout()`. One command buffer, begun,
   recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `BounceRoom.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::BounceRoom`.
2. `BounceRoom.hpp`: the class `BounceRoom`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and three `uint32_t` members: `seed_` of `150u`,
   `candidates_` of `8u` and `neighbours_` of `3u`.
3. `BounceRoom.cpp`: the constructor passes the name `"BounceRoom"` and a one-line brief
   to `App`, then calls `AddOption()` three times: `"seed"`, `"candidates"` and `"neighbours"`, each into its member,
   each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`, each of its own features struct; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `0.1f` in red, green and blue and `1.f` in alpha; move it on to its `FinalLayout()`;
   end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::BounceRoom`, derived from `FRG::Framework::App`, in `Source/BounceRoom.hpp` and `Source/BounceRoom.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `seed` 150, `candidates` 8 and `neighbours` 3 | the checks run with the defaults, and their ranges were measured with them; seeds 1 to 10 passed too (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`, registry 1.4.357); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks The spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. One check passes by accident: grey has no grain, and "Reuse quiets the ceiling" asks for little.

@hint
Lesson 148's App A started the same way, with other options. `AddOption` takes the option's name without its dashes,
a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::BounceRoom>(argc, argv)

BounceRoom(): App("BounceRoom", "A room lit by one lamp: ...")
    AddOption("seed", "Mixed into every pixel's ...", seed_)          150
    AddOption("candidates", "Points on the lamp ...", candidates_)      8
    AddOption("neighbours", "Neighbours each pixel ...", neighbours_)   3

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; ComputeOperations()
              three RequireExtension, three Require
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, (0.1, 0.1, 0.1, 1), the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 8. The grey is 0.1020 everywhere.

## Step 9 · The room: seven instances of two shapes, and the buffers {quick}

@job
`BounceRoom.cpp` again, and the header: two steps more in `Setup`, `"scene"` and `"buffers"`. The scene: the room in
one top-level acceleration structure, seven [[instances]] of two bottom levels, a square and a cube, each placed by the
README's transform and told apart by its custom index: 0 the floor, 1 the ceiling, 2 the back wall, 3 the red wall, 4
the green wall, 5 the box, 6 the lamp. The buffers: the reservoirs, three parts of one 48-byte reservoir a pixel of the
[[view]], and the [[surfaces]], one 48-byte `Surface` a pixel, both device-local storage buffers. A build that fails, or a
mesh that `ValidateTriangles` refuses, ends `Setup` with its error. Nothing is drawn yet: the target stays grey.

@idea
1. **Two shapes make the whole room.** Every wall, the floor, the ceiling and the lamp are one square,
   `Common::MakePlane(1, 1)`, scaled, turned and placed by an [[instance]]'s transform; the box is
   `Common::MakeCube(1)`, stretched to 0.6 by 1.2 by 0.6. Two bottom levels, made as
   [Lesson 148](lesson:148#step-9)'s App A made its two (Step 9 there): the vertices and indices in host buffers with
   the build-input and device-address usages, `DescribeTriangles`, `BuildBottomLevel` ([Lesson 118](lesson:118#step-10),
   Step 10), which returns the structure or an error.
2. **A transform from four columns.** An [[instance]]'s transform is column-major: its first three columns say where
   the square's x, y and z axes go, the fourth where its middle goes. The square lies in x and z; its y axis is only
   the way it faces, so a wall's y column is its normal, of length 1. A small function `Columns` builds the matrix from
   the four, so that the table in the README can be copied as it stands. `MakeInstance` packs each, or refuses one
   whose values do not fit.
3. **The custom index says what a ray met.** The shader gets it back with every hit, and a table indexed by it gives
   the normal and the colour. The box's six faces need six normals: `Common::MakeCube` makes two triangles a face, in
   the order `+x, -x, +y, -y, +z, -z`, so the face is the triangle's index over 2.
4. **Three parts of reservoirs, and the [[surfaces]].** Frame f's results go to part `1 + f % 2` and frame f reads last
   frame's from the other; part 0 holds this frame's reservoirs between the two passes (Step 13 says why it takes
   three). A reservoir is 48 bytes: the point and the sum, the normal and the count, the light and `W`, a `vec3` and a
   4-byte number three times, as std430 packs them. The [[surfaces]] carry what pass 0 found at each pixel to pass 1, which
   reads its neighbours'.

@plan
1. `BounceRoom.hpp`: the declarations of `BuildScene()` and `MakeBuffers()`; members: three optional
   `AccelerationStructure`s, `square_`, `cube_` and `scene_`, and two optional `Buffer`s, `reservoirs_` and
   `surfaces_`.
2. `BounceRoom.cpp`: in an unnamed namespace, `kReservoirBytes` and `kSurfaceBytes`, both `48u`, and `Columns()`,
   given the three axes and the place as `glm::vec3`, a `glm::mat4` whose columns are the axes with w 0 and the place
   with w 1.
3. `Setup`: after `"device"`, the steps `"scene"`, which returns `BuildScene()`, and `"buffers"`, which returns
   `MakeBuffers()`.
4. `BuildScene()`: a lambda that makes one bottom level from a mesh, a name and the optional to fill: the vertices and
   the indices in host buffers, their device addresses, a `TriangleMeshDesc`; return the first problem of
   `ValidateTriangles()` as `InvalidArgument`; `DescribeTriangles()`, then `BuildBottomLevel()` with the setup pool and
   the functions, [[moved]] into the optional. Call it for `MakePlane()` of `1.f` and `1u`, named `"square"`, and
   `MakeCube()` of `1.f`, named `"cube"`; return any failure.
5. The seven [[instances]], each `MakeInstance()` of its transform from `Columns()`, its custom index and its bottom
   level's address, in the README's table's order. A refused one is `InvalidArgument`. Return `BuildTopLevel()` of
   them, named `"room"`, [[moved]] into `scene_`.
6. `MakeBuffers()`: the pixels, the height times the height; a `BufferBuilder()` of three times the pixels times
   `kReservoirBytes`, storage usage, `MemoryUsage::DeviceLocal`, named `"reservoirs"`; another of the pixels times
   `kSurfaceBytes`, named `"surfaces"`; log the parts, the reservoirs and the [[surfaces]]; return success.

@rules
the seven [[instances]] with the README's transforms and custom indices | the shader tells what a ray met by the custom index and takes its normal and colour from a table: a wall with another index is drawn with another wall's normal and colour, and every check reads a place on the picture.
48 bytes a reservoir and a [[surface]], three parts of reservoirs | the README's shader declares them so; std430 starts a `vec3` on 16 bytes, so each `vec3` and the 4-byte number after it fill 16.

@checks Still the grey frame: the same one, by accident.

@hint
Lesson 148's App A built its scene the same way: the lambda that makes a bottom level can be copied as it is. The
lamp's y column is (0, -1, 0) and the ceiling's too: the squares face down.

@pseudo
Columns(x, y, z, at): mat4((x, 0), (y, 0), (z, 0), (at, 1))

BuildScene:
    bottom(mesh, name, out): host buffers of vertices and indices,
        their addresses, desc; problems -> InvalidArgument
        BuildBottomLevel(DescribeTriangles(desc)) -> out
    bottom(MakePlane(1, 1), "square"); bottom(MakeCube(1), "cube")
    for each row of the README's table:
        MakeInstance(Columns(x, y, z, place), custom index, its blas)
        refused -> InvalidArgument
    return BuildTopLevel(instances, "room") -> scene_

MakeBuffers: pixels = h * h
    reservoirs_ = BufferBuilder(3 * pixels * 48, STORAGE, DeviceLocal)
    surfaces_   = BufferBuilder(pixels * 48, STORAGE, DeviceLocal)
    log; return Ok()

@mine

@seen Still grey, 1 of 8: the room and the buffers are made, and nothing reads them yet. The log says `3 parts of 65536 reservoirs of 48 bytes; 65536 surfaces`.

## Step 10 · The picture, the pipeline, two passes, and what each ray meets {think}

@job
App A draws at last. `MakeBuffers` adds the picture, an `R8G8B8A8_UNORM` image of the target's size with storage and
transfer-source usage; a new step `"pipeline"` makes the set layout of bindings 0 to 3, one set, the groups and the
compute pipeline of `Shaders/room.comp` with 20 bytes of push constants. Each frame runs two passes, each its push
constants and a dispatch with a barrier after it, and blits the picture onto the target. `room.comp`, new, traces one
camera ray a pixel of the [[view]] in pass 0 and stores what it met in the [[surfaces]]; the left and middle panels show
its colour, flat, and pass 1 shows what pass 0 stored in the right panel. A target whose width is not three times its
height, or `--candidates 0`, ends `Setup` with `InvalidArgument`.

@idea
1. **Three panels, one [[view]].** The picture is 768 by 256, three squares side by side, and every pixel of the
   left square is one invocation: it writes its own pixel in the panels `size` and `2 size` to the right.
   `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) of the height by the height in groups of 8 by 8 gives 32 by
   32 groups, which `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks against the device's limits.
2. **The window's target has no storage usage.** With `--window` the target is a swapchain's image, not made for
   `imageStore` (the offscreen target is, but the app runs with both), so the shader writes an image of the app's own,
   and `vkCmdBlitImage` copies it onto the target, pixel for pixel ([Lesson 37](lesson:37#step-16), Step 16).
3. **Two passes, one shader.** Spatial reuse (Step 14) needs every pixel's pass 0 to be done before any pixel reads a
   neighbour's, and only a dispatch boundary with a barrier gives that. The push constants say which pass it is, the
   frame, the seed, the candidates and the neighbours: five `uint`s, 20 bytes, pushed before each dispatch. After each
   dispatch, and first in the frame, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the compute
   shader's storage writes to its storage reads and writes.
4. **The camera's ray, and what it met.** A fixed camera at `(0, 1, 3.4)`, looking down -z through the room's open
   front: the ray through the pixel's centre has the direction `(ndc.x x 0.42, -ndc.y x 0.42, -1)`, normalised.
   `Trace` runs one ray query to its end and returns the custom index of what it met, or -1, how far, and the triangle;
   `HitAt` turns that into a point, a normal and a colour from the tables.
5. **What pass 0 leaves for pass 1.** Pass 1 cannot trace the camera ray again for every neighbour it reads, so pass 0
   stores each pixel's point, its normal and what it is in the [[surfaces]]; the sky and the lamp store a point of w 0 and
   the colour to show. For now the third `vec4` is the colour, flat; from Step 11 it is the lamp's light.

@plan
1. `BounceRoom.hpp`: the struct `Push`, final: five `uint32_t`, `pass`, `frame`, `seed`, `candidates` and
   `neighbours`; `MakePipeline()`; members: the optional `Image` `picture_`; the set layout, the descriptor allocator,
   the set, the pipeline and the groups.
2. `BounceRoom.cpp`: `kGroup`, `8u`; the `static_assert` that a `Push` is 20 bytes. `Setup`: the step `"pipeline"`,
   which returns `MakePipeline()`.
3. `MakeBuffers()`, first: the width three times the height, and `candidates_` not 0, else `InvalidArgument`; the
   picture with `ImageBuilder()`, the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source usage,
   named `"picture"`.
4. `MakePipeline()`: the set layout, compute stage: 0 a storage image, 1 an acceleration structure, 2 and 3 storage
   buffers; the allocator, one set; allocate it; write the picture's view in `VK_IMAGE_LAYOUT_GENERAL` (0), the scene
   (1), the reservoirs (2) and the [[surfaces]] (3), each buffer whole. The groups: `DispatchFor()` of the height by the
   height in groups of `kGroup` by `kGroup`; the device's limits from `QueryComputeLimits()` of the device's
   `PhysicalHandle()`; the first problem of `ValidateDispatch()` of the groups, the local size and the limits is
   `NotSupported`; log the
   groups, the candidates and the neighbours. Return the `ComputePipelineBuilder()` of `ShaderPath()` of
   `"Shaders/room.comp"` with the set layout and a push-constant range of the compute stage, 0 to the size of a
   `Push`, built into `shade_`.
5. `ExecuteIteration`, in place of the clear: the barrier; the picture from `UNDEFINED` to `GENERAL`; bind the
   pipeline and the set; for pass 0 and 1: a `Push` of the pass, the frame's index, `seed_`, `candidates_` and
   `neighbours_`, `vkCmdPushConstants()`, the dispatch, the barrier. Then the picture to `TRANSFER_SRC_OPTIMAL`, the
   target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, one `VkImageBlit` of the whole picture, the target to its
   `FinalLayout()`.
6. `room.comp`: the README's first lines, without the reservoirs for now; `kPi`, `kTanHalf` `0.42`, `kEye`; `kBox` `5` and `kLamp` `6`; the tables of
   normals and albedos by custom index and `kFaces`, the cube's six normals; the lamp's `kLampHalf`, `kLampY`,
   `kLampArea` and `kLe`. `Trace()`, as idea 4, with the triangle through `rayQueryGetIntersectionPrimitiveIndexEXT()`;
   the struct `Hit` and `HitAt()`; `Put()`, a colour clamped to 0 to 1 and raised to the power 1 over 2.2, into the picture.
7. `main`: the pixel; `size` the picture's height; an invocation outside the [[view]] returns; the index. Pass 0: the
   camera's ray; the sky (black) or the lamp (`kLe`) stores a `Surface` of zeros with that colour and is shown in the
   left and middle panels; else `HitAt()`, its colour stored with the point and normal (w the custom index) and shown
   in both panels. Pass 1: the right panel shows the stored colour.

@rules
the picture `R8G8B8A8_UNORM`, storage and transfer source, blitted onto the target | with `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16), and the blit reads the picture as a transfer source: without the usage, "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdBlitImage-srcImage-00219`, registry 1.4.357).
the set's bindings 0 to 3 and the push constants as the README's shader declares them, the picture in `GENERAL` | the shader's declarations are the contract; a storage image is read and written in `GENERAL`.
a barrier after each dispatch, from the compute shader's storage writes to its storage reads and writes | pass 1 reads what pass 0 wrote at other pixels. Measured without the barrier between the passes: `WRITE_AFTER_WRITE` hazards on the picture, the [[surfaces]] and the reservoirs, and stage 4 stops (Step 6, run a20). The barrier first in the frame: last frame's pass 1 wrote the part this frame reads; checked only by reading it, as Lesson 148's (Lesson 148, Step 6, run a15).
the camera at `(0, 1, 3.4)`, the ray `(ndc.x x 0.42, -ndc.y x 0.42, -1)` through the pixel's centre | every check reads a place on the picture: they were measured with this camera.
each point's colour, normal and custom index from the tables; the box's normal face `primitive / 2`, in `MakeCube`'s order | the README's colours: the checks read brightness, and a wall of another colour is another brightness. `Common::MakeCube` makes each face's two triangles one after the other, `+x, -x, +y, -y, +z, -z` (`Common/Shapes.hpp`).

@checks One, by accident: a flat picture has no grain.

@hint
Lesson 148's App A wrote the same picture, set and blit, and Lesson 148's App B the same two passes with a barrier
after each. The trap is the dispatch's size: the [[view]] is the height by the height, not the target, which is three
times wider.

@pseudo
MakeBuffers: width != 3 x height or candidates 0 -> InvalidArgument
    picture_ = ImageBuilder(width x height, R8G8B8A8, STORAGE | SRC)
MakePipeline: layout 0 image, 1 scene, 2 and 3 buffers; one set
    groups_ = DispatchFor((h, h, 1), (8, 8, 1))
    ValidateDispatch(groups_, (8, 8, 1), QueryComputeLimits(...))
    shade_ = ComputePipelineBuilder("Shaders/room.comp", layout,
                                    push range 0..sizeof(Push))
ExecuteIteration: barrier; picture UNDEFINED -> GENERAL; bind
    for pass in 0, 1: push {pass, frame, seed, candidates,
                            neighbours}; dispatch groups_; barrier
    picture -> TRANSFER_SRC; target -> TRANSFER_DST; blit
    target -> FinalLayout()
room.comp main: pixel; size = height; outside -> return
    pass 0: d = normalize(ndc.x * 0.42, -ndc.y * 0.42, -1)
        what = Trace(kEye, d, 100, t, primitive)
        sky or lamp: store zeros, shown; Put left, middle; return
        h = HitAt(...); store (p, 1), (n, what), (albedo, 0)
        Put left, middle: albedo
    pass 1: Put right: surfaces[index].direct

@mine

@seen The three panels show the same room, flat: the white floor, back wall and ceiling, 0.8627, the red wall and the green, the lamp white and the night outside black. The box is there, white on white, and cannot be told from the back wall yet. 1 of 8, by accident.

## Step 11 · The lamp's light: a reservoir of points on it {think}

@job
`room.comp`: light. At each point the camera sees, 8 points on the lamp are offered to a reservoir, each weighed by
its target over its pdf; one is kept, and one shadow ray towards it says whether its light arrives, weighed by `W`.
That is the lamp's light, the left panel; for now the middle and right panels show it too, since the light that
bounced is not found yet. The [[surfaces]] now carry the lamp's light, for pass 1. Each pixel draws its random numbers
from a stream of its own.

@idea
1. **A stream for every pixel, pass and frame.** `PixelRng(x, y, size, frame x 2 + pass + 65536 x seed)`
   ([Lesson 139](lesson:139#step-10), Step 10): the pixel's index hashed with the rest, so no two pixels share a
   stream, and no pass or frame repeats another. From Step 13 this frame's bounce is combined with last frame's: if
   both were the same bounce, the history would add nothing new.
2. **The lamp is a square: a point on it is two numbers.** `((2a - 1) x 0.25, 1.98, (2b - 1) x 0.25)`, every point as
   likely as any other, so its pdf is `1 / area`, 4.
3. **Resampled importance sampling, as Lesson 146's App A** ([Lesson 146](lesson:146#step-13), Step 13): each point
   offered with the weight `target / pdf`, the target `Luminance(Le) x cos x cos' / d^2`, the light it would bring if
   nothing were in the way (cos at the point, cos' at the lamp, which faces down). The reservoir keeps one point in
   proportion to its weight, and `W = sum / (count x target kept)` ([Lesson 145](lesson:145#step-9), Step 9). A lamp
   point behind the [[surface]], or any point of the lamp for a [[surface]] above it, has a target of 0 and is never
   kept.
4. **One shadow ray**, from `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8), towards the kept point,
   stopping just short of it, since the point lies on the lamp. Seen: `albedo / pi x Le x cos x cos' / d^2 x W`; hidden,
   or `W` 0: black. The box's shadow is where these rays meet the box.

@plan
1. `room.comp`: `Luminance()`, `0.2126` red, `0.7152` green and `0.0722` blue; `PcgHash()`, `NextUint()`,
   `NextFloat()` and `PixelRng()`, Lesson 139's in GLSL; `OffsetRayOrigin()`, Lesson 129's; `Visible()`, given an
   origin and a point: one `Trace()` towards it to 1 less a ten-thousandth of its distance, true when it meets nothing.
2. `LampPoint()`, given the stream: two `NextFloat()`, a and b, idea 2's point. `Geometry()`, given an origin, a normal
   and a lamp point: cos at the origin times cos at the lamp over the distance squared, each cosine 0 when not above 0.
3. The struct `LampPick`: `vec3` `y`, `float` `targetPdf`, `weightSum`, `uint` `count`, `float` `W`. `Direct()`,
   given a hit, its origin and the stream: a pick of zeros; `candidates` times: a lamp point, its target
   `Luminance()` of `kLe` times `Geometry()`, its weight the target times `kLampArea`, then u, the next `NextFloat()`;
   the sum grows by the weight and the count by 1; the point and its target kept when u times the sum is below the
   weight. Then `W`, 0 when the count is 0 or the target kept is not above 0. If `W` is above 0 and `Visible()`,
   return the albedo over `kPi` times `kLe` times `Geometry()` of the kept point times `W`; else black.
4. `main`: `rng`, `PixelRng()` of the pixel, `size`, and the frame times 2 plus the pass plus 65536 times the seed.
   Pass 0, after `HitAt()`: the origin `OffsetRayOrigin()` of the point and normal; `direct`, `Direct()`; stored in the
   [[surface]] and shown in the left and middle panels in place of the colour.

@rules
`PixelRng(x, y, size, frame x 2 + pass + 65536 x seed)`, and the numbers in the README's order | the checks' ranges were measured with these numbers, and seeds 1 to 10 passed (Step 6).
each lamp point weighed by `target x 0.25`, the target `Luminance(Le) x cos x cos' / d^2` | Lesson 146's RIS: its target over its pdf, `1 / area`. Measured, weighed by its target alone: the floor in front 0.8341 where 0.4442 is right, and "The lamp's own light on the floor" fails (Step 6, run a12).
`W = sum / (count x target kept)`, 0 when nothing was kept | Lesson 145's `FinalizeReservoir`. Measured without the count: the floor 0.9884, and the same check fails (run a13).
kept when `u x sum < weight`, the sum already grown | Lesson 145's test. Reversed, `u x sum > weight`, every check passed: the floor 0.4427, the box's shadow 0.0115 (run a15). On this floor every point of the lamp brings nearly the same light, so keeping the wrong one costs little; checked only by reading it.
one shadow ray for the kept point, from `OffsetRayOrigin(p, n)`, to `(1 - 1e-4)` of its distance | without it the box casts no shadow: 0.2044 left of the box, where 0.0100 is right, and "The box casts its shadow" fails (run a14).

@checks "The lamp's own light on the floor" and "The box casts its shadow". "Reuse quiets the ceiling" still passes by accident: the ceiling is black.

@hint
Everything here is Lesson 146's App A, Step 13, with points on a square in place of lights from a list: a point's pdf
is 1 over the area, so its weight is its target times the area. GLSL keeps `sample` as a word of its own: call the
kept point `y`.

@pseudo
LampPoint(rng): a, b = NextFloat, NextFloat
    return ((2a - 1) * 0.25, 1.98, (2b - 1) * 0.25)
Geometry(o, n, y): d = y - o; l = length(d)
    return max(dot(n, d) / l, 0) * max(d.y / l, 0) / (l * l)
Direct(h, o, rng): pick = zeros
    repeat candidates: y = LampPoint(rng)
        target = Luminance(kLe) * Geometry(o, h.n, y)
        weight = target * kLampArea; u = NextFloat(rng)
        sum += weight; count += 1
        if u * sum < weight: keep y, target
    W = count 0 or target kept <= 0 ? 0 : sum / (count * target kept)
    W > 0 and Visible(o, y) ? albedo / pi * kLe * Geometry * W : 0
main: rng = PixelRng(x, y, size, frame * 2 + pass + 65536 * seed)
    pass 0, a point: o = OffsetRayOrigin(p, n); direct = Direct(...)
        store it; Put left, middle: direct

@mine

@seen The room is lit by the lamp, the same in all three panels: the floor in front 0.4442, the box's soft-edged shadow to its left, 0.0100, the red and green walls; the ceiling black, 0.0000, since the lamp faces down. 3 of 8.
## Step 12 · One bounce, and the light leaving where it lands {think}

@job
`room.comp`: the light that bounced, the lesson's topic, with no reuse yet. In pass 0 each pixel traces one
cosine-weighted bounce; where it lands on the room, not on the lamp, the light leaving that point towards the pixel is
found two ways at once and weighed by the balance heuristic. The point, its normal and that light are offered to a
fresh reservoir of one candidate, stored at part 0 and shaded in the middle panel. Pass 1 reads the pixel's reservoir
back, combines it into an empty one, and shades it with one visibility ray in the right panel: for now the same light
as the middle.

@idea
1. **A reservoir of points.** As in Step 1, the reservoir keeps a sample point, where a bounce landed, its normal, and
   the light leaving it towards the pixel; the target `p_hat` is that light's luminance times the cosine at the pixel's
   point, `Luminance(L) x cos`. The bounce's direction is cosine-weighted, pdf `cos / pi`, so its weight
   `p_hat / pdf` is `Luminance(L) x pi`.
2. **The bounce is one candidate, wherever it lands.** The fresh reservoir counts 1 before the bounce is traced. A
   bounce that leaves through the open front, or meets the lamp, offers nothing: its weight is 0 (the lamp's own light
   is the left panel's, and counted twice it would be too bright). Measured, a bounce that meets no wall not counted:
   the ceiling 0.3013, too bright (Step 6, run a06). So the offer here only adds the weight; the count is set where
   candidates are counted, unlike Lesson 145's `UpdateReservoir`.
3. **The light leaving the bounce's point, two ways.** A point on the lamp, with a shadow ray, is good where the lamp
   looks small; a cosine-weighted direction that happens to meet the lamp is good where it looks large, close by.
   [Lesson 141](lesson:141#step-14)'s balance heuristic (Step 14 there) weighs each by its pdf over the sum of both, so
   neither's bad cases count much. Both pdfs must be per solid angle: the lamp point's is `d^2 / (cos' x area)`, the
   direction's `cos / pi` ([Lesson 141](lesson:141#step-13), Step 13 there converts the one into the other).
4. **Pass 1, for now one combine.** Lesson 145's combine ([Lesson 145](lesson:145#step-10), Step 10): another
   reservoir's point offered as one candidate with the weight `target here x W x M`, then the counts added; here with a
   factor `J` too, 1 until Step 14. Combined into an empty reservoir and finalised, the pixel's own reservoir comes out
   with the same `W`: the right panel equals the middle until Steps 13 and 14 add what is new. Its light is
   `albedo / pi x L x cos x W`, if one visibility ray finds nothing between the pixel's point and the sample point.

@plan
1. `room.comp`: the README's `StoredReservoir` and its buffer, binding 2. `CosineDirection()`, given a normal and the
   stream: r, then phi, `2.0` times `kPi` times the next number; two axes across the normal; the direction
   the cosine of phi times the square root of r along one, the sine of phi times it along the other, the square root of 1 less r
   along the normal, normalised.
2. `Bounced()`, given the bounce's hit, its origin and the stream: a sum of black. A lamp point; its direction and
   distance; cos at the point and cos' at the lamp; if both are above 0 and `Visible()`: `pdfLamp`, the distance
   squared over cos' times `kLampArea`, and `pdfCosine`, cos over `kPi`; add the albedo over `kPi` times `kLe` times cos
   over `pdfLamp` times `pdfLamp` over the two pdfs' sum. Then `CosineDirection()`; if `Trace()` of it to `10.0` meets
   `kLamp` and the direction's y is above 0: the two pdfs at that distance, and add the albedo over `kPi` times `kLe`
   times its cos over `pdfCosine` times `pdfCosine` over their sum. Return the sum.
3. The struct `Reservoir`: `vec3` `point`, `normal` and `radiance`, `float` `targetPdf`, `weightSum`, `uint`
   `count`, `float` `W`; `Empty()`, all zeros; `Stored()`, a `StoredReservoir` of it. `Offer()`: the sum grows by the
   weight; when u times the sum is below the weight, the point, normal, light and target are kept. `Finalize()`: `W`,
   0 when the count is 0 or the target kept is not above 0. `Combine()`, given a stored reservoir, the target here, a
   Jacobian and u: `Offer()` of its point with the target here times its `W` times its count times the Jacobian; then
   its count added. `Target()`, given a point, a normal, a sample point and its light: `Luminance()` of the light times
   the cosine towards it, 0 when not above 0. `Shade()`, given a hit and a reservoir: black when `W` is not above 0;
   else the albedo over `kPi` times its light times the cosine towards its point times `W`.
4. Pass 0, after `Direct()`: `fresh`, `Empty()` with a count of `1u`; a `CosineDirection()`; `Trace()` to `10.0`; if
   it met something that is not `kLamp`: `HitAt()`, `Bounced()` from its own origin, and `Offer()` of the point,
   normal and light with the weight `Luminance()` of the light times `kPi`, its `Target()` and u `0.0`. `Finalize()`;
   store it at part 0, the pixel's index. The middle panel: `direct` plus `Shade()` of `fresh`. The sky and the lamp
   store `Empty()` there.
5. Pass 1: the stored [[surface]]; the sky and the lamp show their colour on the right and return. Else the hit from the
   [[surface]] (albedo from the table by its custom index); `merged`, `Empty()`; the pixel's part 0 reservoir combined in
   with its `Target()` (0 when its `W` is not above 0), `1.0` and the next number; `Finalize()`; if its `W` is above 0
   and `Visible()` from `OffsetRayOrigin()` of the point, `Shade()` of it. The right panel: the stored direct light
   plus that.

@rules
the fresh reservoir's count 1 before the bounce is traced, and an offer that adds only the weight | a bounce that meets no wall, or the lamp, is a candidate of weight 0. Measured, not counted: the ceiling 0.3013 where 0.2460 is right, "Reuse keeps the ceiling's brightness" fails (Step 6, run a06); with an offer that adds 1 to the count as `UpdateReservoir` does, 0.1238 (run a07).
the bounce's weight `Luminance(L) x pi`, its target `Luminance(L) x cos` | `p_hat / pdf` with the pdf `cos / pi`. Measured, weighed by its target alone: the ceiling 0.1246 in the right panel and 0.0826 in the middle (run a08).
each of the two samples at the bounce's point weighed by its pdf over the sum of both, both pdfs per solid angle | Lesson 141's balance heuristic. Measured, each weighed by the other's share: the middle ceiling 0.0362 where 0.1681 is right, "Each of the bounce point's two samples weighed by the balance heuristic" fails (run a19); the lamp's pdf as `1 / area`, not per solid angle: 0.3064 (run a17); both counted in full, with no weights: the green wall 0.3005 where 0.2788 is right, "The bounce point's light is counted once" fails (run a16).
the direction that meets the lamp counted only from below, its y above 0 | the lamp sends light down only. Left out altogether, the direction's sample, every check passed: the ceiling 0.2403 (run a18); next to the lamp's point sample it brings little here, since nothing in the room is close enough to the lamp for it to look large. Checked only by reading it.
the combine's weight `target here x W x M x J`, then the counts added | Lesson 145's `CombineReservoirs`, with `J`. Not summed, every reservoir counts 0 and its `W` is 0: the right panel's ceiling black, 0.0000 (run a05).
the visibility ray to `(1 - 1e-4)` of the distance | the sample point lies on a wall. To the full distance, the ray meets that wall and many points count as hidden: the ceiling 0.2028, and "Reuse quiets the ceiling" fails, 0.0987 (run a21).

@checks "Without reuse the middle panel stays grainy", "Each of the bounce point's two samples weighed by the balance heuristic", "The bounce point's light is counted once" and "A stored reservoir counts at most 20 candidates" (no result is stored in a frame's part yet, so the cap is not what makes this pass). "Reuse quiets the ceiling" fails now that the ceiling has light, and waits for reuse.

@hint
Lesson 141's App A, Step 14, weighed its two samples the same way; here the BRDF is matte, so its lobe's draw is the
cosine-weighted one. The trap is the count: the fresh reservoir counts 1 whatever the bounce met, and `Offer` must not
add to it.

@pseudo
Bounced(h, o, rng): sum = 0; y = LampPoint(rng); d = y - o
    cosH = dot(h.n, d) / |d|; cosL = d.y / |d|
    if cosH > 0 and cosL > 0 and Visible(o, y):
        pL = |d|^2 / (cosL * area); pC = cosH / pi
        sum += albedo / pi * kLe * cosH / pL * pL / (pL + pC)
    w = CosineDirection(h.n, rng)
    if Trace(o, w, 10, t) is kLamp and w.y > 0:
        pL = t * t / (w.y * area); pC = dot(h.n, w) / pi
        sum += albedo / pi * kLe * dot(h.n, w) / pC * pC / (pL + pC)
    return sum
Offer(r, point, normal, L, weight, target, u): r.sum += weight
    if u * r.sum < weight: keep point, normal, L, target
Combine(into, s, targetHere, J, u):
    Offer(into, s..., targetHere * s.W * s.count * J, targetHere, u)
    into.count += s.count
pass 0: fresh = Empty(); fresh.count = 1; w = CosineDirection
    if Trace(o, w, 10) meets a wall, not the lamp: h2 = HitAt(...)
        L = Bounced(h2, OffsetRayOrigin(h2.p, h2.n), rng)
        Offer(fresh, h2.p, h2.n, L, Luminance(L) * pi, Target, 0)
    Finalize(fresh); res[index] = Stored(fresh)
    Put middle: direct + Shade(h, fresh)
pass 1: merged = Empty(); Combine(merged, res[index], its target,
                                  1, NextFloat(rng)); Finalize
    W > 0 and Visible: Put right: direct + Shade(h, merged)

@mine

@seen The ceiling is lit at last, by light that bounced: grainy, spreading by 0.1718 in the middle panel and the right alike, and averaging 0.1681; the white walls pick up red and green near the corners. 6 of 8: the right panel's two checks wait for reuse.

## Step 13 · Last frame's reservoir, and the cap {think}

@job
Temporal reuse. From frame 1 on, pass 0 combines the fresh reservoir with this pixel's result from last frame, read
from last frame's part, and stores the combined one at part 0. Pass 1 now also stores its result, its count cut to at
most 20, in this frame's part, for the next frame to read. The camera never [[moves]], so last frame's point at this
pixel is this frame's: no reprojection, and no Jacobian.

@idea
1. **Three parts, and why.** Frame f's results go to part `1 + f % 2`; frame f reads last frame's from part
   `1 + (f + 1) % 2`, which frame f - 1 wrote; part 0 holds this frame's reservoirs between the passes, for pass 1 to
   read its neighbours'. A pixel's pass 1 reads other pixels' part 0 while writing its own result: if the result went
   to part 0 too, a neighbour could read it already combined, or not yet, by chance of who ran first. Lesson 148's apps
   took turns the same way ([Lesson 148](lesson:148#step-12), Step 12 there).
2. **The combine, twice.** Into an empty reservoir: the fresh one, with its own target, then last frame's, with its
   point's target here; then `Finalize`. The same pixel looks at the same point both frames, so the point covers the
   same solid angle: `J` is 1. The two `Combine` calls each draw their u from the stream, in that order.
3. **The cap.** Each frame a reservoir takes in last frame's count and, in Step 14, three neighbours': its count can
   grow up to fourfold a frame. A history counting thousands of candidates would outweigh this frame's one bounce for
   good, so before a result is stored its count is cut to 20; `W` was worked out before, so the reservoir's light is
   unchanged, only how much it weighs next time. Measured without it: the back wall in the right panel 0.5220 where
   0.4306 is right (Step 6, run a10). App B reads the counts back and checks them against the same 20.
4. **Frame 0 has no last frame.** Nothing has been written to the result parts yet: the combine with last frame's
   happens only from frame 1 on.

@figure frame

@plan
1. `room.comp`: `kCap`, `20u`. `main`: `pixels`, the size squared; `current`, `pixels` times 1 plus the frame mod 2;
   `previous`, `pixels` times 1 plus the frame plus 1 mod 2.
2. Pass 0, after `Finalize()` of `fresh`: `merged`, a copy of `fresh`; from frame 1 on: `merged` set to `Empty()`;
   `Combine()` of `Stored()` of `fresh` with its own target, `1.0` and the next number; then the reservoir at
   `previous` plus the index, with its `Target()` here (0 when its `W` is not above 0), `1.0` and the next number;
   `Finalize()`. Store `merged` at part 0 in place of `fresh`.
3. Pass 1, after the visibility ray: the count cut to the smaller of itself and `kCap`; store it at `current` plus the
   index. The sky and the lamp store `Empty()` there.

@rules
frame f's results in part `1 + f % 2`, last frame's read from part `1 + (f + 1) % 2`, part 0 between the passes | pass 1 reads its neighbours' part 0 while it writes its own result; part 0 must not change under it. The order of the parts is the README's.
from frame 1 on, the fresh reservoir combined first, then last frame's, each with its own u | Measured with no temporal reuse at all: the right panel's ceiling spreads by 0.1007 where 0.0334 is right, and "Reuse quiets the ceiling" fails (Step 6, run a01).
the count cut to 20 before a result is stored | so that old light cannot outweigh new for ever. Measured without the cap: the back wall 0.5220, and "A stored reservoir counts at most 20 candidates" fails (run a10).

@checks "Reuse keeps the ceiling's brightness".

@hint
The same pixel and the same camera every frame: last frame's point needs no reprojection and no `J`. The trap: cut the
count after `Finalize`, so that `W` is the uncut one, and before the store.

@pseudo
current = pixels * (1 + frame % 2)
previous = pixels * (1 + (frame + 1) % 2)
pass 0, after Finalize(fresh):
    merged = fresh
    if frame > 0: merged = Empty()
        Combine(merged, Stored(fresh), fresh.targetPdf, 1, NextFloat)
        old = res[previous + index]
        Combine(merged, old, old.W > 0 ? Target(h, old) : 0, 1, NextFloat)
        Finalize(merged)
    res[index] = Stored(merged)
pass 1, after the visibility ray:
    merged.count = min(merged.count, 20); res[current + index] = merged
    sky or lamp: res[current + index] = Empty()

@mine

@seen The right panel's ceiling is smoother than the middle's, 0.0552 against 0.1718, and brighter on average, 0.2433, as Step 6 says a less noisy panel is. 7 of 8: "Reuse quiets the ceiling" wants at most 0.045, and waits for the neighbours.

## Step 14 · Three neighbours, and the Jacobian {think}

@job
Spatial reuse, and the Jacobian, the lesson's technique. In pass 1 each pixel takes in, after its own reservoir, 3
neighbours' from part 0, each a random pixel within 10 in x and y. A neighbour is left out when it is outside the
[[view]], is the pixel itself, saw the sky or the lamp, or is on another [[surface]]: facing another way, or off the
pixel's plane. A neighbour's point was found from the neighbour's point on the room: its weight is multiplied by the
Jacobian, which turns the solid angle it covers seen from there into the one it covers seen from here.

@idea
1. **Whose point it is.** The combine is Step 12's; what is new is that the point was found from somewhere else. Seen
   from the neighbour, nearer or farther, at another angle, it covered one solid angle; seen from here, another, and
   the weight the neighbour gave it was in its own (Step 2). `J` is the ratio: the cosines at the sample point, between
   its normal and the line to each, and the squares of the distances, there against here. That is why the reservoir
   keeps the point's normal, and why pass 0 stored every pixel's point: `J` needs the neighbour's.
2. **Only the same [[surface]].** A neighbour on the box, seen from a pixel on the floor, found its point over another
   hemisphere: its candidates are not candidates here. The pixel takes a neighbour only when their normals agree (dot
   at least 0.9) and the neighbour's point lies within 0.05 of the pixel's plane, as
   [Lesson 148](lesson:148#step-17)'s App B kept to its own height (Step 17 there). Measured here, left out: App A's
   checks did not see it (the ceiling 0.2453), and App B's comparison did (Step 6, run b05).
3. **Three random neighbours**, each two numbers for its place and a third for its combine: 21 places across, -10
   to 10. A neighbour outside the [[view]] or equal to the pixel is skipped, and still uses its three numbers.
4. **Then the cap and the store**, as Step 13: the result that next frame reads has taken in three neighbours this
   frame, which is what makes the cap bind.

@figure jacobian

@plan
1. `room.comp`: `kRadius`, `10`. `Jacobian()`, given here, there, the sample point and its normal: a, here less the
   point, and b, there less the point; the cosine towards each, the absolute dot of the normal and it over its length;
   0 when the one towards there is 0, else the cosine here over the cosine there, times b's length squared over a's.
2. Pass 1, after the pixel's own `Combine()`: `neighbours` times: q, the pixel plus the integer part of the next number
   times 21, less 10, in x, then the same in y; u, the next number. Skip q outside the [[view]] or equal to the pixel;
   read its [[surface]]; skip it when its point's w is 0, when the dot of its normal and the pixel's is below `0.9`, or
   when the absolute dot of the pixel's normal and the neighbour's point less the pixel's is above `0.05`.
3. Its part 0 reservoir; a target of 0 and a Jacobian of 1; when its `W` is above 0, its `Target()` here and
   `Jacobian()` of the pixel's point, the neighbour's point, its sample point and that point's normal. `Combine()` with
   both and u. Then `Finalize()`, as before.

@rules
`J = (cos at s towards here / cos at s towards there) x (|there - s|^2 / |here - s|^2)`, multiplying a neighbour's weight | Step 2: the solid angle the point covers seen from here over the one seen from there. Measured upside down, here and there swapped: the right panel's ceiling 0.2702 where 0.2460 is right, and its spread 0.0511 (Step 6, run a04). Left out, App A's checks passed, the ceiling 0.2508; App B's comparison failed (run b01).
the pixel's own reservoir combined first, without `J` | here and there are the same point, and the README's order of the random numbers puts its u first. Checked only by reading it.
a neighbour only on the same [[surface]]: normals' dot at least 0.9, within 0.05 of the plane | its candidates were drawn over another hemisphere. Measured without the test: App B's difference panel 0.4264 where 0.5036 is right (run b05).
3 neighbours within 10 pixels, two numbers for the place and one for the combine | the README's order: the checks were measured with these numbers. With no neighbours at all, the ceiling spreads by 0.0552, and "Reuse quiets the ceiling" fails (run a02).

@checks "Reuse quiets the ceiling": the last of App A's eight.

@hint
`distance` or a difference's `dot` with itself gives the squares. GLSL compares two `ivec2`s with `==`, and `continue`
skips a neighbour. The trap: `J` takes the neighbour's point on the room, from the [[surfaces]], not the pixel's.

@pseudo
Jacobian(here, there, s, ns): a = here - s; b = there - s
    cosHere = |dot(ns, a)| / |a|; cosThere = |dot(ns, b)| / |b|
    return cosThere > 0 ? cosHere / cosThere * dot(b, b) / dot(a, a) : 0
pass 1, after the own Combine:
    repeat neighbours:
        q = pixel + (int(NextFloat * 21) - 10, int(NextFloat * 21) - 10)
        u = NextFloat(rng)
        q outside, or q == pixel: continue
        there = surfaces[q]; none, dot(n) < 0.9, off the plane: continue
        o = res[q]; target = 0; J = 1
        if o.W > 0: target = Target(h, o); J = Jacobian(p, there.p, o)
        Combine(merged, o, target, J, u)
    Finalize(merged)

@mine

@seen All five stages pass, 8 of 8: App A is done. For the same one bounce a pixel a frame, the right panel's ceiling spreads by 0.0334, the middle's by 0.1718.
## Step 15 · App B: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `ReferenceCheck.hpp` and `ReferenceCheck.cpp`.
The class `Apps::ReferenceCheck` declares three options, `--seed` (150), `--neighbours` (3) and `--samples` (the
reference's bounces a pixel a frame, 8); makes the same device as App A's; and each frame clears the target to one
dark grey.

@idea
1. **App A's first step again**, with App B's names and options (Step 8): the class and `main`, the options declared
   in the constructor, `RunSteps` with one step, `"device"`, and the grey frame.
2. **The samples are the reference's price.** Each pixel spends one bounce a frame on ReSTIR, and `--samples` more on
   the reference: 8 a frame, 256 over the 32 frames the checks run. The reference is slow on purpose: it has nothing
   to get wrong in reuse, because it reuses nothing.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `ReferenceCheck.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::ReferenceCheck`.
2. `ReferenceCheck.hpp`: the class `ReferenceCheck`, final, in the namespace `Apps`, derived from
   `FRG::Framework::App`, with a constructor, `Setup` and `ExecuteIteration`, and three `uint32_t` members: `seed_` of
   `150u`, `neighbours_` of `3u` and `samples_` of `8u`.
3. `ReferenceCheck.cpp`: the constructor passes `"ReferenceCheck"` and a one-line
   brief to `App`, then `AddOption()` for `"seed"`, `"neighbours"` and `"samples"`.
4. `Setup` and `ExecuteIteration`: as App A's at Step 8.

@rules
the class `Apps::ReferenceCheck` in `Source/ReferenceCheck.hpp` and `Source/ReferenceCheck.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/`, and the README asks for these names.
the options `seed` 150, `neighbours` 3 and `samples` 8 | the checks run with the defaults, and their ranges were measured with them; seeds 1 to 10 passed too (Step 6).
the three extensions and the three features | as App A's (Step 8).

@checks The spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. One check passes by accident, "The reference is smooth": grey has no grain.

@hint
Copy App A's Step 8 and change the names. Nothing here is new: the step is there so that App B runs from its first
line on.

@pseudo
main(argc, argv): return Run<Apps::ReferenceCheck>(argc, argv)

ReferenceCheck(): App("ReferenceCheck", "ReSTIR for indirect ...")
    AddOption("seed", ..., seed_)               150
    AddOption("neighbours", ..., neighbours_)     3
    AddOption("samples", ..., samples_)           8

Setup, ExecuteIteration: as App A's, Step 8

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 6.

## Step 16 · The room, the buffers, the pipeline, drawn flat {think}

@job
App B's room and everything its frames use, in one step, since App A has shown each piece. The scene: one bottom
level, the square, and six [[instances]], App A's walls, floor, ceiling and lamp with no box, the lamp custom index
`ReferenceCheck::kSurfaces`, 5. The buffers: the picture; the reservoirs in two halves, the **headers**, Lesson 145's
`GpuReservoir` a pixel a part in host-cached memory, and the **sample points**, 48 bytes a pixel a part,
device-local; the [[surfaces]], 32 bytes a pixel; the running sums, 32 bytes a pixel. The set of six bindings, the
pipeline with 44 bytes of push constants, the two passes. `check.comp`, new, traces one camera ray a pixel in pass 0
and stores what it met; pass 1 shows its colour, flat, in the left and middle panels, and grey on the right. A height
that is not a multiple of 8 ends `Setup` with `InvalidArgument`, as do a width that is not three times the height and
`--samples 0`.

@idea
1. **A header the CPU can read.** Step 20 reads every reservoir back and gives it to Lesson 149's `ValidateReservoirs`,
   which takes a span of Lesson 145's `GpuReservoir` ([Lesson 145](lesson:145#step-11), Step 11): 16 bytes, the sample,
   the sum, the count and `W`. So the reservoir is split in two: that header, whose sample is now the side of the room
   the point lies on, 0 to 4, in a buffer the CPU reads; and the point, its normal and its light beside it, in one
   only the GPU reads. `MemoryUsage::HostCached` is the memory made for reading back.
2. **Five sides, and the lamp after them.** A sample point lies on the floor, the ceiling or a wall, never on the
   lamp: the lamp's custom index is the count of sides, `kSurfaces`, 5, so that "a point on a side" is "an index
   below 5", which is what `ValidateReservoirs` asks of a light index.
3. **Each 8 by 8 group will be one block** of the difference panel (Step 19), so the height must be a multiple of 8:
   then every group is whole, and every invocation of a group reaches the same `barrier()`.
4. **The push constants** carry, besides App A's, the reference's samples, and what Step 20 found in the reservoirs:
   `checked`, and five counts. 44 bytes; a `static_assert` keeps the C++ struct at that.
5. **Drawn flat**, as App A's Step 10: pass 0 stores each pixel's point, normal and custom index (the sky and the
   lamp a point of w 0, the sky's custom index -1); pass 1 shows the colour in the left and middle panels, the lamp white and the sky black, and grey on
   the right.

@plan
1. `ReferenceCheck.hpp`: the struct `Push`, final: six `uint32_t`, `pass`, `frame`, `seed`, `neighbours`, `samples`,
   `checked`, then `problems` of 5; `kSurfaces`, a static `uint32_t` of `5u`; `BuildScene()`, `MakeBuffers()`,
   `MakePipeline()`; members: `square_` and `scene_`, `picture_`, four optional `Buffer`s `headers_`,
   `samplePoints_`, `surfaces_` and `sums_`, and the set layout, allocator, set, pipeline and groups.
2. `ReferenceCheck.cpp`: `kGroup` `8u`, `kSampleBytes` `48u`, `kSurfaceBytes` `32u`, `kSumBytes` `32u`; the
   `static_assert`s that a `Push` is 44 bytes and a `GpuReservoir` 16; `Columns()`, as App A's.
3. `BuildScene()`: the square's bottom level, as App A's lambda did; six [[instances]] of it, App A's transforms, the
   lamp with the custom index `kSurfaces`; `BuildTopLevel()`, named `"room"`.
4. `MakeBuffers()`: the width three times the height, the height a multiple of `kGroup`, and `samples_` not 0, else
   `InvalidArgument`. The picture. A small lambda making a storage buffer of a size, a memory usage and a name: the headers, three
   times the pixels times the size of a `GpuReservoir`, `MemoryUsage::HostCached`; the sample points, three times the
   pixels times `kSampleBytes`; the [[surfaces]]; the sums, each device-local. Log them.
5. `MakePipeline()`: as App A's (`QueryComputeLimits()` and `ValidateDispatch()` too), with six bindings, 2 to 5 storage buffers (the headers, the sample points, the
   [[surfaces]], the sums), `"Shaders/check.comp"` and a push range of the size of a `Push`.
6. `ExecuteIteration`: a `Push` of 0, the frame's index, `seed_`, `neighbours_`, `samples_`, 0 and five zeros; the
   frame as App A's, setting the push's pass before each dispatch.
7. `check.comp`: the README's first lines, without the reservoirs and the sums for now; `kTanHalf`, `kEye`, `kShown`
   `3.0`; `kLamp` `5` and the tables of six; the lamp's numbers; `Trace()` without the triangle, `Hit`, `HitAt()`;
   `Primary()`, given the pixel, the size and a hit to fill: App A's camera ray, the custom index it met or -1;
   `Put()`, the colour times `kShown`, clamped, raised to the power 1 over 2.2.
8. `main`: pass 0 stores each pixel's [[surface]] (the sky and the lamp a point of w 0, the normal's w the custom index).
   Pass 1: the sky and the lamp shown black or white in the left and middle panels; a point's colour with
   `imageStore()` in both; grey 0.5 on the right.

@rules
the headers Lesson 145's `GpuReservoir`, 16 bytes, in host-cached memory, the sample points beside them | `ValidateReservoirs` takes a span of `GpuReservoir` (`PathTracing/ReservoirValidation.hpp`), and the CPU reads the headers.
the lamp's custom index 5, the count of sides | a sample point on the lamp would break the rule "the light is a light", which `ValidateReservoirs` checks as an index below the count it is given.
the height a multiple of 8 | every 8 by 8 group must be whole: GLSL allows a compute shader's `barrier()` only where every invocation of the group reaches it (Step 19).
the set's six bindings and 44 bytes of push constants as the README's shader declares them | the contract.

@checks "ReSTIR agrees with the reference", by accident: the right panel is grey, 0.5020. "The reference is smooth" fails now: the flat middle panel has the red wall's edge in that region.

@hint
App A's Steps 9 and 10, with one shape in place of two and four buffers in place of two. The flat colour is written
with `imageStore` directly: `Put` multiplies by 3 for the dim bounced light, and the flat colours would come out white.

@pseudo
Push: pass, frame, seed, neighbours, samples, checked, problems[5]   44
BuildScene: square = bottom level of MakePlane(1, 1)
    six instances, App A's transforms; the lamp's custom index 5
    scene_ = BuildTopLevel(..., "room")
MakeBuffers: width != 3 x height, height % 8 != 0, samples 0
             -> InvalidArgument; picture_ as App A's
    buffer(bytes, memory, name) = BufferBuilder(STORAGE, memory)
    headers_      = buffer(3 * pixels * 16, HostCached, "headers")
    samplePoints_ = buffer(3 * pixels * 48, DeviceLocal, ...)
    surfaces_     = buffer(pixels * 32, ...); sums_ = (pixels * 32, ...)
MakePipeline: bindings 0 image, 1 scene, 2..5 buffers; push 44
ExecuteIteration: push = {0, frame, seed, neighbours, samples, 0, 0s}
    App A's frame; push.pass = pass before each push and dispatch
check.comp: pass 0: what = Primary(pixel, size, h); store surface
    pass 1: none: Put black or white left and middle
            else imageStore(albedo) left and middle
            imageStore(grey 0.5) right

@mine

@seen The room drawn flat in the left and middle panels, the lamp white and the night black; the right panel grey. 1 of 6, by accident. The log says `3 parts of 65536 reservoirs: headers of 16 bytes, sample points of 48; the running sums`.

## Step 17 · The glass ball: Snell's law {think}

@job
`check.comp`: the camera's ray is bent by a glass ball. The ball is not in the scene: the shader meets it by solving
for it, centre `(0.3, 0.52, 0.2)`, radius 0.5, index of refraction 1.5, and only camera rays do. `Primary` follows the
camera's path: whenever the ball's [[surface]] is nearer than what the ray meets in the room, the ray is bent there, and
goes on, up to 8 times; the first point of the room it meets is the pixel's. Through the ball the room is seen upside
down.

@idea
1. **Where a ray meets a sphere.** The points `o + t d` at the radius from the centre solve a quadratic in t; with
   `oc = o - centre` and d of length 1, `t = -b -+ sqrt(b^2 - c)`, `b = dot(oc, d)`, `c = dot(oc, oc) - r^2`. The
   nearer root beyond a hair, 1e-4, is where the ray meets the ball next: from outside the first root, from inside the
   second.
2. **Snell's law**, [Lesson 143](lesson:143#step-12)'s (Step 12 there): GLSL's `refract(d, n, eta)` bends d at a
   [[surface]] whose normal n faces the ray, eta the index the ray leaves over the one it enters. Going in, the normal is
   the sphere's and eta `1 / 1.5`; coming out, the normal turned round and eta `1.5`. When `refract` gives nothing, the
   light cannot leave: total internal [[reflection]], `reflect`.
3. **Step off the [[surface]].** The new ray starts 1e-4 past the crossing on the side it goes to, so that it does not meet
   the same crossing again.
4. **Only camera rays.** Bounces and shadow rays go through the scene alone, so the ball casts no shadow and bounces
   pass through it. Both ways App B finds the light use the same camera path, so the comparison is fair; a renderer
   that let bounces meet the glass would need Lesson 143's caustics too.

@plan
1. `check.comp`: `kBall`, a `vec4` of the centre and the radius, and `kEta`, `1.5`. `Ball()`, given an origin and a
   direction: idea 1's roots; -1 when there are none or neither is beyond a ten-thousandth.
2. `Primary()` in place of the straight ray: o the eye and d the camera's direction; up to 8 times: `Trace()` of the
   room to `100.0`, and `Ball()`; if the ball is met first: the point, the sphere's normal there, whether the ray is
   going in (its dot with the normal below 0), the normal facing the ray, eta; `refract()`; if that is the zero vector,
   d becomes `reflect()` of it and o the point plus the facing normal times a ten-thousandth; else d the bent ray, normalised, and
   o the point less the facing normal times a ten-thousandth; go round again. Else fill the hit if the room was met, and return
   what was met. After 8, return -1.

@rules
the ratio `1 / 1.5` going in and `1.5` coming out, the normal facing the ray | `refract` takes the incident index over the transmitted one and a normal against the ray. Measured upside down: the ball's right edge in the reference 0.2410 where 0.4379 is right (Step 6, run b15); the normal not turned on the way out: 0.0000 (run b16); "The glass bends the camera's rays" fails in both.
the ray bent at every crossing, up to 8 | straight on through, the ball shows what lies behind it, unbent: its right edge 0.3671, and the same check fails (run b17).
the new ray 1e-4 past the crossing on the side it goes to | started on the [[surface]], the next `Ball()` could meet the same crossing again.

@checks Nothing new: the middle panel is still flat, and at the ball's right edge it shows the same white as before, 0.7216.

@hint
GLSL's `refract` returns `vec3(0.0)` for total internal [[reflection]]. Inside the ball the ray meets the far side: the
second root. The trap: turn the normal to face the ray before `refract`, and pick eta by the side, not once.

@pseudo
Ball(o, d): oc = o - c; b = dot(oc, d); disc = b * b - (dot(oc, oc) - r * r)
    disc < 0: return -1; s = sqrt(disc)
    return -b - s > 1e-4 ? -b - s : -b + s > 1e-4 ? -b + s : -1
Primary(pixel, size, out h): o = kEye; d = the camera's direction
    repeat 8: what = Trace(o, d, 100, t); tb = Ball(o, d)
        if tb > 0 and tb < t: p = o + tb * d; n = (p - c) / r
            in = dot(d, n) < 0; f = in ? n : -n; eta = in ? 1 / 1.5 : 1.5
            bent = refract(d, f, eta)
            bent == 0: d = reflect(d, f); o = p + f * 1e-4
            else: d = normalize(bent); o = p - f * 1e-4
            continue
        if what >= 0: h = HitAt(o + t * d, what)
        return what
    return -1

@mine

@seen The ball shows only as a thin rim of red and green, where its bent rays meet the side walls; inside it the white floor, back wall and ceiling look, flat, as the room around it does. 1 of 6: the ball shows what it bends in the light, from Step 18 on.
## Step 18 · ReSTIR, as App A's, with the reservoir in two halves {think}

@job
`check.comp`: the left panel shows the light that bounced once, found by ReSTIR exactly as App A's right panel finds
it, with the reservoir stored in two halves: the header, with the side of the room its point lies on, and the sample
point. Pass 0: the fresh bounce and last frame's; pass 1: the pixel's own and 3 neighbours', with the Jacobian, one
visibility ray, the count cut to 20, stored in this frame's part. The light leaving a bounce's point is found here with
one point on the lamp and one shadow ray, no MIS: the reference of Step 19 will use the same.

@idea
1. **App A's Steps 12 to 14, again.** The same reservoir, offers, combines and Jacobian; the same three parts; the same
   neighbours and the same test of the [[surface]]. What changes is where a reservoir is kept: `Store` writes its
   header and its sample point at the same index of their two buffers, and a combine reads both.
2. **The side of the room is the header's sample.** A bounce that lands on side k keeps k with its point, so the CPU,
   reading only the headers, can ask whether every kept point lies on a side (Step 20).
3. **One estimate of the light leaving a point, shared.** The difference panel will show where ReSTIR and the reference
   disagree. If they found the light at a bounce's point in different ways, the panel would show that difference too;
   with one function for both, only the reuse differs. One point on the lamp and a shadow ray is unbiased, and it is
   enough: MIS was App A's.
4. **The left panel**: this frame's estimate, times 3, since the bounced light alone is dim.

@plan
1. `check.comp`: the README's `Header` and `SamplePoint` and their buffers, bindings 2 and 3; `kCap` `20u` and
   `kRadius` `10`; `Luminance()`, the PCG functions, `OffsetRayOrigin()`, `Visible()` and `CosineDirection()`, as App
   A's. `Bounced()`: one lamp point, its cosines, black when either is not above 0 or `Visible()` is false; else the
   albedo over `kPi` times `kLe` times both cosines over the distance squared times `kLampArea`.
2. App A's `Reservoir`, with a `uint` `surface` after the normal; `Empty()`; `HeaderOf()` and `PointOf()`, its two
   halves; `Store()`, given an index, writing both. `Offer()` also keeps the [[surface]]. `Combine()` takes a header and a
   sample point. `Target()`, `TargetOf()` (a stored reservoir's target here, 0 when its `W` is not above 0),
   `Jacobian()` and `Shade()`, as App A's.
3. `main`: `pixels`, `current`, `previous` and `rng`, as App A's. Pass 0: the sky and the lamp also store `Empty()`
   at the index; a point: App A's fresh reservoir, the bounce's side its custom index; temporal reuse from frame 1 on;
   `Store()` at the index.
4. Pass 1: a variable `restir`, black; the sky and the lamp store `Empty()` at `current` plus the index; a point: App
   A's spatial reuse, `Finalize()`, the visibility ray and `Shade()` into `restir`, the count cut to `kCap`,
   `Store()` at `current` plus the index. `Put()` of `restir` in the left panel in place of the flat colour.

@rules
the header's sample the side the point lies on, 0 to 4 | Step 20 checks it against the five sides. Measured one too high: tile 2 red, and "Tile 2: every reservoir's point lies on a side of the room" fails (Step 6, run b09).
`W` 0 when the count is 0 or the target kept is not above 0 | a bounce that met nothing leaves a sum of 0 and no target: without the guard, `W` is 0 / 0, NaN. Measured: tile 0 red, and the middle of the difference panel 0.1528 where 0.5036 is right (run b08).
the count cut to 20 before the store | Measured without it: tile 3 red, and the middle of the difference panel 1.0000, every block cut to white (run b04).
one lamp point and one shadow ray for the light leaving a point, the same function as the reference's | so that the comparison sees only the reuse.

@checks Nothing new: the checks read the middle and right panels, still flat and grey.

@hint
Copy App A's shader's reservoir part and change `Stored` into two halves. The trap: `Combine` must read the header and
the sample point of the same index, and `Store` write both.

@pseudo
Store(at, r): headers[at] = (r.surface, r.weightSum, r.count, r.W)
    samplePoints[at] = (r.point, r.normal, r.radiance)
Combine(into, header, point, targetHere, J, u):
    Offer(into, point..., header.surface,
          targetHere * header.W * header.count * J, targetHere, u)
    into.count += header.count
Bounced(h, o, rng): y = a lamp point; cosH, cosL
    cosH <= 0 or cosL <= 0 or not Visible(o, y): return 0
    return albedo / pi * kLe * cosH * cosL / d^2 * area
pass 0: App A's fresh reservoir and temporal reuse; Store(index, r)
pass 1: App A's spatial reuse with J; Finalize
    restir = W > 0 and Visible ? Shade(h, merged) : 0
    merged.count = min(merged.count, 20); Store(current + index, merged)
    Put(left, restir)

@mine

@seen The left panel shows the light that bounced, grainy, the room upside down inside the ball; the middle panel is still flat, the right grey. 1 of 6.

## Step 19 · The reference, and the difference {think}

@job
`check.comp`: the middle panel is the reference, the right panel the difference. In pass 0 each pixel traces
`samples` plain bounces, 8, adds their light and their number to its running sum, and in pass 1 shows the sum over the
number: the mean over every frame so far. ReSTIR's estimates are summed over the frames as well. The right panel shows,
for each 8 by 8 block, grey 0.5 plus 4 times the difference as the panels show it: the block's mean of ReSTIR's means
less its mean of the reference's.

@idea
1. **The reference: many plain bounces, averaged.** Each bounce is cosine-weighted, so its light at the pixel is
   `albedo x L`: the BRDF's `albedo / pi` and the cosine cancel the pdf `cos / pi`. 8 a frame for 32 frames, 256 a
   pixel. Slow and simple: there is no reservoir to get wrong.
2. **Compare means, not pictures.** One ReSTIR frame is noisy, and a single pixel's difference from the reference is
   mostly that noise. A bias is what stays when the noise is averaged away, as Lesson 149 averaged renders
   ([Lesson 149](lesson:149#step-3), Step 3): so ReSTIR's estimates are summed over the frames too, and the difference
   is of the two means.
3. **A block at a time, in shared memory.** Each 8 by 8 group is one block. Every invocation writes its two means into
   two arrays of 64 shared by its group, waits at `barrier()`, then sums all 64: every pixel of the block shows the
   block's difference. A shared array and the [[barrier]] that makes the group's writes visible to it are
   [Lesson 57](lesson:57#step-3)'s (Steps 1 and 3 there). The [[barrier]] must be reached by every invocation of the
   group: pass 1's branches for the sky and for a point both fall through to it.
4. **Grey where they agree.** 0.5 plus 4 times 3 times the difference of the means, clamped: ReSTIR brighter shows
   lighter, darker shows darker. "ReSTIR agrees with the reference" reads the mean of the middle of this panel.

@plan
1. `check.comp`: the README's `Sums` and its buffer, binding 5; two shared arrays of 64 `vec3`, `blockRestir` and
   `blockExact`; `kDiff`, `4.0`.
2. Pass 0, after the store: a sum of black; `samples` times: a `CosineDirection()`; if `Trace()` of it to `10.0`
   meets a side, `HitAt()` there, and add the albedo here times `Bounced()` from its own origin. The running sum: on
   frame 0 nothing, else the stored one; add the sum and the number of samples; store it.
3. Pass 1: `restirMean` and `exact`, black, beside `restir`. For a point, after the store: ReSTIR's running sum, on
   frame 0 nothing, plus `restir` and 1; store it; `restirMean` its colour over its count; `exact` the reference's
   colour over its count. `Put()` of `exact` in the middle panel.
4. After both branches: each array at `gl_LocalInvocationIndex` gets its mean; `barrier()`; the two sums over the 64;
   the right panel's colour, 0.5 plus `kDiff` times `kShown` times the difference of the sums over 64, clamped, written
   with `imageStore()`.

@rules
the reference's bounce `albedo x L`, summed with its number over every frame | the cosine and the pdf cancel. Measured without the albedo: the difference panel 0.2468, and "ReSTIR agrees with the reference" fails (Step 6, run b07); this frame's bounces alone: the reference spreads by 0.0800 where 0.0431 is right, and "The reference is smooth" fails (run b06).
ReSTIR's estimates summed over the frames, and the difference of the two means | one frame's noise would hide a bias the checks must see: measured over 10 seeds, the middle of the panel from 0.4926 to 0.5046, and without the Jacobian 0.4800 (Step 6).
every invocation of a group reaches the `barrier()` | GLSL allows a compute shader's `barrier()` only in uniform control flow: every invocation of the group must reach it, and the height's test in Step 16 keeps every group whole. Checked only by reading it.

@checks "The reference is smooth" and "The glass bends the camera's rays"; "ReSTIR agrees with the reference" now for real, 0.5036.

@hint
Lesson 57's App A blurred a tile through shared memory the same way: write, `barrier()`, read. The trap: the sky's
pixels are in the blocks too; give them 0 for both means, and let them reach `barrier()`.

@pseudo
shared vec3 blockRestir[64], blockExact[64]
pass 0, after Store: sum = 0
    repeat samples: w = CosineDirection(h.n, rng)
        meets a side: sum += albedo * Bounced(hk, its origin, rng)
    sums[index].reference = (frame 0 ? 0 : old) + (sum, samples)
pass 1, a point, after Store:
    sums[index].restir = (frame 0 ? 0 : old) + (restir, 1)
    restirMean = .rgb / .w; exact = reference.rgb / reference.w
    Put(middle, exact)
both: blockRestir[local] = restirMean; blockExact[local] = exact
    barrier(); a = sum of blockRestir; b = sum of blockExact
    imageStore(right, clamp(0.5 + 4 * 3 * (a - b) / 64))

@mine

@seen The middle panel is the reference, smooth, 0.0431 on the back wall; the right panel is grey with a light mottle, its middle 0.5036; the ball's edge 0.4379. 3 of 6: the tiles' squares show the difference, until Step 20 draws them.

## Step 20 · The reservoirs read back, and Lesson 149's five rules {think}

@job
`ReferenceCheck.cpp` and `check.comp`. At the start of every frame from frame 1 on, the app reads back the headers of
the part last frame's results went to, all 65,536, and gives them to Lesson 149's `ValidateReservoirs` with the five
sides and the cap of 20; the five counts go into the push constants. Each frame ends with a barrier from the shader's
writes to the host's reads. Five tiles along the bottom of the difference panel show the five rules: grey on frame 0,
then green where no reservoir broke the rule and red where one did.

@idea
1. **What the CPU may read, and when.** The framework waited on last frame's fence before this frame began, so last
   frame's work is done. A fence makes the work complete, not its writes visible to the host: a barrier from the
   compute shader's storage writes to `VK_PIPELINE_STAGE_2_HOST_BIT` and `VK_ACCESS_2_HOST_READ_BIT`, at the end of
   each frame, does that; and `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) makes memory that is not coherent
   show the device's writes. Measured without the barrier: every check passed, the layer said nothing (run b14); this
   GPU's memory is coherent and its work runs in order. Checked only by reading it.
2. **The part last frame wrote.** Frame f - 1's results are in part `1 + (f - 1) % 2`. Part 0 holds pass 0's
   reservoirs, whose counts reach 21 (a capped history and the fresh bounce): checking it reports counts over the cap
   that no stored result has (run b12). The part this frame will write holds frame f - 2's: checking it passes every
   tile and checks the wrong frame (run b13), a mistake no picture can see; checked only by reading it.
3. **Lesson 149's rules, as its function counts them** ([Lesson 149](lesson:149#step-8), Step 8 there): `W` or the
   sum not finite; either below 0; `W` above 0 with a light index not below the count given, here a side not below 5;
   a count above the cap given, 20; `W` above 0 with a count of 0. The function returns a `ReservoirHealth` with each
   count; the five go into the push constants, and `checked` becomes 1.
4. **Tiles the checks can read.** A count is not in the picture; a tile is. Tile k is a 24 by 24 square at
   `(8 + 32k, 224)` of the right panel: grey `(0.4, 0.4, 0.4)` while nothing is checked, green `(0.1, 0.75, 0.25)` for
   a count of 0, red `(0.9, 0.12, 0.1)` otherwise. The tiles show frame f - 1's reservoirs in frame f's picture.

@plan
1. `ReferenceCheck.hpp`: `kCap`, a static `uint32_t` of `20u`; `CheckReservoirs()`, given the frame's index and the
   push to fill. `ReferenceCheck.cpp`: include `PathTracing/ReservoirValidation.hpp`.
2. `CheckReservoirs()`: on frame 0 return success. Else `Invalidate()` the headers, returning its failure; the part,
   1 plus the frame less 1 mod 2; a span of `GpuReservoir` from `MappedData()` plus the part times the pixels, the
   pixels long; `ValidateReservoirs()` of it, `kSurfaces` and `kCap`. The five counts in `ReservoirHealth`'s order,
   each at most `UINT32_MAX`, into the push's `problems`; `checked` 1. Log the frame, the checked and the bad; when not
   `Healthy()`, the first bad and each count. Return success.
3. `ExecuteIteration`: after making the push, `CheckReservoirs()` of the frame's index and the push, returning its
   failure. After the passes: `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_HOST_BIT`, `VK_ACCESS_2_HOST_READ_BIT`.
4. `check.comp`, after the difference: the pixel's place less `8` and `224`; inside the five tiles (24 tall, the x
   below 160 and its remainder by 32 below 24): rule, the x over 32; the colour, grey before `checked`, then green or
   red by that rule's count, in place of the difference.

@rules
the part `1 + (f - 1) % 2`, every pixel's header, with 5 sides and a cap of 20 | the part last frame's results went to. Measured with part 0: tile 3 red, "Tile 3" fails (Step 6, run b12); with 4 sides, the last side's index: tile 2 red (run b10); with a cap of 19: tile 3 red (run b11).
the counts into `problems` in `ReservoirHealth`'s order: `notFinite`, `negative`, `lightOutOfRange`, `countOverCap`, `weightWithoutCount` | the README's tile order; the checks read tiles 0, 2 and 3.
`Invalidate` before the read, and a barrier from the shader's writes to the host's reads at the end of each frame | Vulkan's rule for host reads of device writes. Without the barrier, every check passed here (run b14): checked only by reading it.
the tiles at `(8 + 32k, 224)`, 24 by 24, in the three colours | the checks read one pixel of each, at its middle.

@checks "Tile 0", "Tile 2" and "Tile 3": the last of App B's six.

@hint
`ValidateReservoirs` is Lesson 149's function, given a span: point it at the right part with `MappedData()` plus an
offset in reservoirs, not bytes. The trap: on frame 0 nothing has been written yet, so check nothing.

@pseudo
CheckReservoirs(frame, push): frame 0: return Ok()
    headers_->Invalidate()
    part = 1 + (frame - 1) % 2
    all = span(MappedData() as GpuReservoir* + part * pixels, pixels)
    health = ValidateReservoirs(all, kSurfaces, kCap)
    push.problems = health's five counts; push.checked = 1; log
ExecuteIteration: push = {...}; CheckReservoirs(index, push)
    the two passes, as before
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE -> HOST, HOST_READ)
check.comp: tile = (pixel.x - 8, pixel.y - 224)
    inside a tile: rule = tile.x / 32
        shown = checked 0 ? grey : problems[rule] 0 ? green : red

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The five tiles are green: the log's last check reads `frame 30: 65536 reservoirs checked, 0 bad`; the log names the frame whose results were checked, and the 32nd frame, index 31, checks frame 30's.

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 150
RunApps.bat 150
```

**Done when** all five stages pass for both apps: App A 8 of 8, App B 6 of 6. `RunApps` was run here on Linux, with
the course's GPU, lavapipe, through the app simulation (`sim/final.txt`). No window has been opened here (the machine
has no display), and the apps have not been run on Windows or on a hardware GPU.

@box At work
ReSTIR GI, the 2021 paper that brought reservoirs to indirect light, keeps exactly this: a sample point and the light
leaving it, reused in time and in space, with the Jacobian for every reconnection. It goes further where this lesson
stops: the points are anywhere in the scene and the paths may bounce again; neighbours are judged by depth and normal,
as both apps' plane test does; and the combines are weighed so that they stay unbiased where a neighbour's point cannot
be seen from here, which App B's room, empty but for the lamp, seldom asks. Checking against a reference, as App B does, is how such a
renderer is trusted: the picture can look right and still be biased. Lesson 151's denoiser takes over where reuse
leaves noise.
@end

# Where this shows up next

- [Lesson 151](lesson:151) is the denoiser pass.
