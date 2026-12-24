lesson: 150
title: ReSTIR for indirect light
emoji: 🪞
kind: Shader
time: about four hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 149, about ten minutes. A colleague's test for a finite number lets a NaN through. Before you open
a hint, say what `NaN > 1.0f` gives, and what `NaN < 1.0f` gives.

@fixit 149a

# Before you start

@outcome
ReSTIR for light that has bounced once. A reservoir now keeps a **sample point**, where a bounce landed, and the light
leaving it; reusing a neighbour's point means seeing it from here, and the solid angle it covers changes, by the
**Jacobian**. Measured first, with a program in plain Vulkan: a matte floor under a ceiling panel whose light is known,
every pixel's exact value worked out on the CPU. It measures four ways of reuse, twenty renders through Lesson 149's
`EstimateBias`, and four mistakes. Then two apps of yours on your framework, checked by `RunApps`. App A, **the room**:
a red wall, a green wall and a box under one lamp, whose ceiling gets only light that bounced. Three panels show the
lamp alone ([Lesson 146](lesson:146)'s reservoir of points on the lamp) and one bounce with no reuse (its point's light
found by [Lesson 141](lesson:141)'s MIS). The third, the same bounce reused from last frame and from neighbours.
App B, **the check**: the same light in a room with a glass ball ([Lesson 143](lesson:143)'s refraction), found by
ReSTIR and by a slow reference, and their difference block by block. It reads the reservoirs back and checks them with
[Lesson 149](lesson:149)'s `ValidateReservoirs`.

**Time:** about four hours. Ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir of points {background}

Lessons 146 and 148 chose among lights, each a fixed point with a known power. Indirect light has no list: it comes
from wherever a bounce lands. Here the floor, albedo 0.5, lies under a ceiling panel 0.3 above it, from -1.5 to 1.5 in
x and z. The panel's leaving radiance is given: 0.16 where x < 0, 0.48 where x >= 0. Each pixel looks straight down
from just under the panel, so the floor sees only the panel's light: one bounce.

@figure bounce

Each frame, each pixel traces one cosine-weighted bounce. A bounce that hits the panel is a candidate with weight
`p_hat / pdf`, which comes to `albedo x L`, 0.08 or 0.24. A bounce that misses is a candidate too, with weight 0. So
the reservoir starts with a count of 1, the one bounce, before the bounce is traced. The reservoir keeps the point and
its radiance in place of a light index, so it grows to 32 bytes. Part 1's shader (`renders/shaders/shader.comp`) keeps
this reservoir as a struct, `Res`, of five members in this order: `vec4 pointL` (the sample point and its radiance),
`float weightSum`, `uint count`, `float W` and `float pad`.

## Step 2 · Another pixel's point, seen from here {background}

Temporal reuse is Lesson 148's: the same pixel, the same floor point, last frame's point seen from the same place. A
neighbour's point is different. The neighbour found it with its own bounce, so its weight is in the neighbour's solid
angle; seen from here the same point covers another one.

@figure jacobian

The **Jacobian** `J` converts one into the other, and multiplies the neighbour's weight: `p_hat here x W x M x J`. In
general `J` holds a ratio of cosines too. Under a panel parallel to the floor the cosine ratio is `d_there / d_here`
as well, so `J = (d_there / d_here)^3`. A point nearer to this pixel than to the neighbour looks larger from here,
`J > 1`; a farther one smaller. Band D leaves `J` out on purpose, so its effect can be measured.

## Step 3 · Measured: the exact values, and four bands {background}

Every pixel's exact value is `(albedo / pi)` times each half's radiance times the cosine-weighted solid angle that half
fills in the pixel's [[view]] (the integral of the cosine over it, at most pi). Lambert's formula gives that integral
for a flat polygon exactly, with no sampling. Then Part 1's shader, 8 frames of two passes, four bands of 64 by 128
pixels, each band's mean and spread taken as `RunApps`' checks take them (`renders/measure150.cpp`; everything it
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
- **Band B**, temporal, came out 0.1511 and 0.0213 off the exact values a pixel (the root mean square of the pixels'
  differences, here and below), nearly three times closer than band A's 0.0606.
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
- Band B -0.1%, z -1.79, and band C +0.4%, z +0.88: no bias twenty renders can see.
- Band D: -11.5%, z -109.

The Jacobian is a trade. With it, spatial reuse is right on average and as noisy as no reuse; without it, it is
quiet and 11.5% too dark. Temporal reuse, which reconnects nothing, is right and quiet here. Without `J`, each
neighbour's point is weighed as though this pixel saw it at the neighbour's solid angle. Points nearer here are
weighed too little, farther ones too much, and here the two did not cancel.

Then Part 1's shader changed one way at a time:

@terminal renders/make.out 21-44

- **Without the Jacobian**, band C comes out as band D does, 0.1346 against 0.1342.
- **Upside down**: the neighbour's weight should be multiplied by `J`; multiplied by `1 / J` instead, it is off by a
  factor of `1 / J^2`, right only where `J` is 1. Band C's 0.2566 is 70% above the exact 0.1510.
- **Not summed**: each combine starts from a count of 0 and adds nothing, and Finalize gives a reservoir with a count of
  0 a `W` of 0: bands B to D are black.
- **A miss not counted**: a bounce that misses is a candidate of weight 0. Left out of the count, `M` is too small, and
  `W = sum / (M x p_hat)` too large: band B is 5.5% too bright. Band A does not notice: with one candidate, a hit's `W`
  is the same whether the miss counts or not.

And one change that the means hardly show. Part 1's shader cuts last frame's count to at most 20 before it combines it
(the apps cut theirs before they store it, Step 13). Without that cap:

@terminal renders/make.out 45-51

Bands A and B did not change: band B's count grows by 1 a frame, the one bounce, and after 8 frames it is at most 8.
Bands C and D changed in 14,227 pixels. Each spatial combine adds up to three neighbours' counts to the pixel's own,
and the next frame's temporal combine takes that sum as last frame's count. So there the cap binds. A history whose
count is that large outweighs this frame's one bounce almost entirely. Band C's mean [[moved]] from 0.1497 to 0.1523 and
its spread from 0.0847 to 0.0957; band D's mean from 0.1342 to 0.1307. App A, below, keeps the cap, and there leaving
it out shows (Step 6).

## Step 5 · Two apps: the room, and the check {background}

Steps 1 to 4 measured the technique on one floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take it into a room, where bounced light is most of what there is to see, and then check it.

**App A, the room.** A small room, open at the front: a white floor, ceiling and back wall, a red wall on the left, a
green one on the right, and a white box. One square lamp lights it from under the ceiling, facing down. The ceiling
gets none of the lamp's light: all of its light has bounced once, off the floor and the walls. So has the red and
green that the white walls pick up near the corners. Each pixel traces with ray queries from a compute shader, in two
passes a frame, 16 frames. Three panels of the same [[view]], 768 by 256:

- **left, the lamp alone**: 8 points on the lamp offered to a reservoir, one kept, one shadow ray, as
  [Lesson 146](lesson:146#step-13)'s App A chose a light (Step 13 there);
- **middle, plus one bounce, no reuse**: a cosine-weighted bounce, and the light leaving the point where it lands.
  That light is found two ways at once, a point on the lamp and a cosine-weighted direction, weighed by the balance
  heuristic, as [Lesson 141](lesson:141#step-14)'s App A weighed them (Step 14 there);
- **right, plus the same bounce, reused**: the bounce's reservoir combined with this pixel's from last frame, then
  with 3 neighbours', each neighbour's weight times `J`.

@figure room

**App B, the check.** The same kind of room with no box, and a glass ball in front, through which the camera sees the
room upside down. Each camera ray is bent where it crosses the ball's [[surface]], by
[Lesson 143](lesson:143#step-12)'s law (Step 12 there). The picture is the bounced light alone, found two ways. On the
left, ReSTIR, as App A's right panel. In the middle, a **reference**: 8 plain bounces a pixel a frame, no reuse,
averaged over all 32 frames, 256 bounces a pixel in the end. Slow, simple, and with nothing to get wrong in reuse. On
the right, the **difference**, block by block: each 8 by 8 block shows ReSTIR's mean over the frames less the
reference's, on grey. Where ReSTIR is right on average the panel is grey; where it is biased, it is not. Along the
bottom, five tiles. At the start of each frame the app reads last frame's reservoirs back and runs
[Lesson 149](lesson:149#step-8)'s `ValidateReservoirs` on them (Step 8 there), one tile for each of its five rules.

@figure check

@image 150-reference-a.png,150-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, after 16 frames, and App B, 768 by 256, after 32.

## Step 6 · Measured: other seeds, and what each mistake looks like {background}

A check of a noisy picture is a range, and a range must hold for any correct app, not only one stream of random
numbers. Both apps take a `--seed`. Each finished app was built once against the course's [[reference]] framework and
run as `RunApps` runs it with the seeds 1 to 10, each region check read as `RunApps` reads it. Every run is in
`renders/seeds.out`, each value with its check's range:

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, App A 8 of 8 and App B 6 of 6, each region inside its range. The
narrowest margin of all is App B's: the middle of the difference panel ran from 0.4926 to 0.5046 in a range of 0.486 to
0.516. It is narrow since a bias the check must see is not much larger than one run's noise there.

@details Deeper: each check's values over the ten seeds
App A: the right panel's ceiling spread from 0.0309 to 0.0361 (at most 0.045) and averaged 0.2418 to 0.2464 (0.235 to
0.26). The middle panel's ceiling spread from 0.1637 to 0.1742 (at least 0.12) and averaged 0.1662 to 0.1738 (0.15 to
0.19). The green wall 0.2779 to 0.2788 (0.27 to 0.29); the floor in the left panel 0.4420 to 0.4438 (0.42 to 0.47). Left
of the box 0.0076 to 0.0100 (at most 0.03); the back wall 0.4276 to 0.4316 (0.41 to 0.45). App B: the reference's spread
0.0426 to 0.0432 (at most 0.06); the ball's edge 0.4360 to 0.4387 (0.40 to 0.47); the three tiles green for every seed.
@end

Then each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`, with every check's value, passing or not. App A has eight picture
checks, App B six. A mistake here shows in one of two ways:

- **Stage 4** stops: the validation layer reports an error while the app runs (runs a20 and b18, no barrier between
  the two passes).
- **Stage 5** fails some of the checks of the picture, and names them.

No run stopped at stage 3: neither spec names a shader instruction to look for. One run, b01, App B with a
neighbour's weight not multiplied by the Jacobian:

@terminal renders/appvariants.out 369-381

Every lesson's checks fail for its own mistakes:

- Lesson 150's for a01, a02, a04 to a08, a10, a11, a21, b01 to b07, and a20 and b18 at stage 4;
- Lesson 146's for a12 to a14;
- Lesson 141's for a16, a17 and a19;
- Lesson 149's for b08 to b12;
- Lesson 143's for b15 to b17.

Six runs pass every check, and are wrong all the same: a03, a09, a15, a18, b13 and b14.
Each is explained where its rule is, in a By-hand answer of Step 11, 12, 14 or 20. App A's checks cannot see a03 and
a09, the Jacobian left out and neighbours on another [[surface]] taken; App B's comparison sees both, as its runs b01
and b05. The table at the end of this step lists every run.

**The mean of a noisy picture bends.** a16, both of the bounce point's samples counted in full, doubles the light
leaving every bounce's point on average. Yet the middle panel's ceiling [[moved]] only from 0.1681 to 0.1742, while the
right panel's went from 0.2460 to 0.3430. The finished app's two panels are two estimates of the same light, by design,
and their ceilings average 0.1681 and 0.2460. No run here measured the cause apart. The likely one is `Put`. It cuts a
bright speck to white before the speck can raise the mean. It writes each pixel raised to the power 1 / 2.2, and the
mean of that power of noisy values is below the power of their mean (arithmetic). Reuse spreads the same light over many
pixels, so less of it is lost. Each check's range was measured on its own panel.

@details Deeper: every run, by lesson
The topic is the lesson each mistake belongs to: this lesson's (150), or an older one the apps use. A run named a..
changes App A, b.. App B. The last column is the step whose By-hand answer says what the run showed; every check's value
in every run is in `renders/appvariants.out`.

| Run | Topic | The mistake | Where `RunApps` stops | Its By-hand answer |
|---|---|---|---|---|
| a01 | 150 | no temporal reuse: last frame's reservoir never combined | stage 5, 6 of 8 | Step 13 |
| a02 | 150 | no spatial reuse: no neighbour taken in | stage 5, 7 of 8 | Step 14 |
| a03 | 150 | a neighbour's weight not multiplied by the Jacobian | passes, 8 of 8 | Step 14 |
| a04 | 150 | the Jacobian upside down: here and there swapped | stage 5, 6 of 8 | Step 14 |
| a05 | 150 | the combined count not summed | stage 5, 5 of 8 | Step 12 |
| a06 | 150 | a bounce that meets no wall not counted | stage 5, 7 of 8 | Step 12 |
| a07 | 150 | an offer adding 1 to the count, as Lesson 145's `UpdateReservoir` does | stage 5, 4 of 8 | Step 12 |
| a08 | 150 | the bounce's candidate weighed by its target, not its target over its pdf | stage 5, 3 of 8 | Step 12 |
| a09 | 150 | neighbours on another [[surface]] not left out | passes, 8 of 8 | Step 14 |
| a10 | 150 | the stored count not capped at 20 | stage 5, 6 of 8 | Step 13 |
| a11 | 150 | the middle panel shaded with the reused reservoir too | stage 5, 6 of 8 | Step 13 |
| a12 | 146 | a point on the lamp weighed by its target alone, not its target over its pdf | stage 5, 5 of 8 | Step 11 |
| a13 | 146 | the lamp reservoir's `W` without the count | stage 5, 5 of 8 | Step 11 |
| a14 | 146 | no shadow ray for the lamp point kept | stage 5, 7 of 8 | Step 11 |
| a15 | 146 | the keep test reversed: kept when `u x sum` is above the weight | passes, 8 of 8 | Step 11 |
| a16 | 141 | no MIS weights: both of the bounce point's samples counted in full | stage 5, 4 of 8 | Step 12 |
| a17 | 141 | the lamp's pdf per unit of area, `1 / area`, not per solid angle | stage 5, 3 of 8 | Step 12 |
| a18 | 141 | a cosine-weighted direction that meets the lamp not counted | passes, 8 of 8 | Step 12 |
| a19 | 141 | each sample weighed by the other's share of the pdfs | stage 5, 5 of 8 | Step 12 |
| a20 | 150 | no barrier between the two passes | stage 4 | Step 10 |
| a21 | 146, 150 | the shadow and visibility rays to the point's full distance | stage 5, {os|6|5} of 8 | Step 12 |
| b01 | 150 | a neighbour's weight not multiplied by the Jacobian | stage 5, 5 of 6 | Step 14 |
| b02 | 150 | the Jacobian upside down | stage 5, 5 of 6 | Step 14 |
| b03 | 150 | the combined count not summed | stage 5, 5 of 6 | Step 18 |
| b04 | 150 | the stored count not capped at 20 | stage 5, 4 of 6 | Step 18 |
| b05 | 150 | neighbours on another [[surface]] not left out | stage 5, 5 of 6 | Step 14 |
| b06 | 150 | the reference not summed over the frames: this frame's bounces alone | stage 5, 5 of 6 | Step 19 |
| b07 | 150 | the reference's bounces not multiplied by the albedo here | stage 5, 3 of 6 | Step 19 |
| b08 | 149 | `W` without its guard: 0 / 0 where nothing was kept | stage 5, 4 of 6 | Step 18 |
| b09 | 149 | the side of the room stored one too high | stage 5, 5 of 6 | Step 18 |
| b10 | 149 | `ValidateReservoirs` given 4 sides, the last side's index, not 5 | stage 5, 5 of 6 | Step 20 |
| b11 | 149 | `ValidateReservoirs` given a cap of 19, not 20 | stage 5, 5 of 6 | Step 20 |
| b12 | 149 | part 0 checked, pass 0's, not the part last frame's results went to | stage 5, 5 of 6 | Step 20 |
| b13 | 149 | the part this frame will write checked, not the part last frame wrote | passes, 6 of 6 | Step 20 |
| b14 | 149 | no barrier from the shader's writes to the host's reads | passes, 6 of 6 | Step 20 |
| b15 | 143 | the ratio of the indices upside down | stage 5, 5 of 6 | Step 17 |
| b16 | 143 | the normal not turned to the side the ray comes from, on the way out | stage 5, 5 of 6 | Step 17 |
| b17 | 143 | the ray not bent: straight on through the glass | stage 5, 5 of 6 | Step 17 |
| b18 | 150 | no barrier between the two passes | stage 4 | none: as a20 (Step 10), with `WRITE_AFTER_WRITE` hazards on the headers, the sample points, the picture, the [[surfaces]] and the sums |
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/150a/Source/` (new) | `main.cpp`, `BounceRoom.hpp`, `BounceRoom.cpp`, `Shaders/room.comp` | 8 to 14 |
| `Apps/150b/Source/` (new) | `main.cpp`, `ReferenceCheck.hpp`, `ReferenceCheck.cpp`, `Shaders/check.comp` | 15 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its room, its numbers, its options, its checks),
and `expected.spec` (the checks). Each README gives its shader's first lines: the set's bindings, the reservoirs as
they are stored and the push constants are the contract between the shader and its app. Each README also gives the
order in which every random number is drawn, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, in two
passes a frame, as [Lesson 148](lesson:148)'s App B did. Both port Lesson 145's reservoir to GLSL, now keeping a point
and the light leaving it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 146](lesson:146) for the lamp's light by resampled importance sampling: lamp points offered to
  a reservoir, each weighed by its target over its pdf, one shadow ray for the one kept. It uses
  [Lesson 141](lesson:141) for the light leaving a bounce's point, from a point on the lamp and a cosine-weighted
  direction, each weighed by the balance heuristic.
- App B uses [Lesson 149](lesson:149) (`ValidateReservoirs` on the reservoirs read back, its five rules drawn as five
  tiles) and [Lesson 143](lesson:143) (Snell's law: the camera's rays bent through a glass ball).

`RunApps.bat 150` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 150a` runs only App A. Run `RunApps.bat 150a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick sim=8}

App A's first form runs, with three options of its own and a device that can build acceleration structures and ask
ray queries from a compute shader. Its frame clears the whole target to a dark grey until Step 10 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
uint32_t seed = 150u, candidates = 8u, neighbours = 3u;                    // the three options' defaults
long stored = std::lround(0.1f * 255.f);                                   // 26: a check reads the grey as 26 / 255, 0.1020
```

**The contract.** The constructor declares the README's three options, with the defaults above; `Setup` runs one step,
`"device"`. Each frame clears `whole` of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

`main.cpp` hands the class to `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21). `AddOption` names an
option without its dashes, a line of help and the member it is read into ([Lesson 37](lesson:37#step-17), Step 17). The
device is the one Lesson 148's App A made ([Lesson 148](lesson:148#step-8), Step 8 there): a `DeviceFeatureSet`
([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()`, the README's three extensions and its three
features, made with `CreateDevice`. A GPU without one of the six is not chosen. Lesson 126 measured a device without
`rayQuery`: the layer reports at the shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run
a19).

The target is in `UNDEFINED` at the start of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
takes it to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be
VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL",
`VUID-vkCmdClearColorImage-imageLayout-01394`, registry 1.4.357). After the clear it takes it to `FinalLayout()`, the
layout the framework reads it from.

**Also required.** The class `Apps::BounceRoom`, final, derived from `FRG::Framework::App`, in `Source/BounceRoom.hpp`
and `Source/BounceRoom.cpp`, `main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of
`Source/`). One `Submit` a frame. A step that fails ends `Setup` with its error, which `RunSteps` logs
([Lesson 37](lesson:37#step-11), Step 11). No run here changed them, so they are checked only by reading.

**Write** `main.cpp`, `BounceRoom.hpp` and `BounceRoom.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into `CreateDevice`.
@end

@mine

@seen All five stages run: the spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. The grey is 0.1020 everywhere, and 1 of 8 passes by accident: grey has no grain, and "Reuse quiets the ceiling" asks for little.

## Step 9 · The room: seven instances of two shapes, and the buffers {think sim=9}

`Setup` gains two steps, `"scene"` and `"buffers"`. The scene is the room, in one top-level acceleration structure:
seven [[instances]] of two bottom levels, a square and a cube, each placed by the README's transform and told apart by
its custom index. The buffers are the reservoirs and the [[surfaces]]. Nothing is drawn yet: the target stays grey.
Two rows of the README's table, and the buffers' sizes for the 768 by 256 the checks run at:

```
glm::mat4 backWall = Columns({2.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 2.f, 0.f}, {0.f, 1.f, -1.f});   // custom index 2
glm::vec4 corner = backWall * glm::vec4{0.5f, 0.f, 0.5f, 1.f};   // (1, 2, -1): the square's corner, at the room's top right
glm::vec4 facing = backWall * glm::vec4{0.f, 1.f, 0.f, 0.f};     // (0, 0, 1): the square's y axis, towards the camera
glm::mat4 lamp = Columns({0.5f, 0.f, 0.f}, {0.f, -1.f, 0.f}, {0.f, 0.f, 0.5f}, {0.f, 1.98f, 0.f});   // custom index 6
glm::vec4 edge = lamp * glm::vec4{0.5f, 0.f, 0.5f, 1.f};         // (0.25, 1.98, 0.25): 0.5 across, just under the ceiling
uint32_t pixels = 256u * 256u;                                   // 65536: one reservoir a pixel of the view
uint32_t reservoirBytes = 3u * pixels * 48u;                     // 9437184: three parts of 48-byte reservoirs
```

**The contract.** `BuildScene()` makes a square, a cube and one top level of the README's seven [[instances]], each with
its row's transform and custom index. `MakeBuffers()` makes the README's two device-local storage buffers.

**A transform from four columns.** An [[instance]]'s transform is column-major: its first three columns say where
the square's x, y and z [[axes]] go, the fourth where its middle goes. `Common::MakePlane(1, 1)` lies in x and z, from
-0.5 to 0.5; its y [[axis]] is only the way it faces, so a wall's y column is its normal, of length 1. `Columns` builds
the matrix from the four, so that the README's table can be copied as it stands. The box is the cube, stretched to
0.6 by 1.2 by 0.6.

**The custom index says what a ray met.** The shader gets it back with every hit, and a table indexed by it gives the
normal and the colour. The box's six faces need six normals: `Common::MakeCube` makes two triangles a face, in the
order `+x, -x, +y, -y, +z, -z`, so the face is the triangle's index over 2.

**Three parts of reservoirs.** Frame f's results go to part `1 + f % 2`, frame f reads last frame's from the other,
and part 0 holds this frame's reservoirs between the two passes (Step 13 says why it takes three). A reservoir is 48
bytes: the point and the sum, the normal and the count, the light and `W`, three times a `vec3` and a 4-byte number,
which std430 packs into 16 bytes each. The [[surfaces]] carry what pass 0 found at each pixel to pass 1, which reads
its neighbours'.

@byhand
Q: The red wall's row: the [[axes]] (0, 0, 2), (1, 0, 0) and (0, 2, 0), placed at (-1, 1, 0). Where does the square's corner (0.5, 0, 0.5) go, and which way does the wall face?
A: To (-1, 2, 1), the top of the wall at the room's open front. It faces (1, 0, 0), into the room.
Q: A ray meets triangle 9 of the box. Which face is that?
A: 9 / 2 is 4 in whole numbers: the fifth of `+x, -x, +y, -y, +z, -z`, the face towards the camera, normal (0, 0, 1).
Q: The picture is 768 by 256. How many reservoirs are in one part?
A: 65,536: one a pixel of the [[view]], 256 by 256, not one a pixel of the picture, which has 196,608. The three panels show the same 65,536 pixels three ways.

**Also required.** The README's seven transforms and custom indices: a wall with another index is drawn with another
wall's normal and colour, and every check reads a place on the picture. 48 bytes a reservoir and a [[surface]], as the
README's shader declares them. A mesh that `ValidateTriangles` refuses, or an [[instance]] that `MakeInstance` refuses,
ends `Setup` with `InvalidArgument`; a build that fails, with its own error. No run here changed them, so they are
checked only by reading.

**Write** `Columns`, given the three [[axes]] and the place as `glm::vec3`; `BuildScene()` and `MakeBuffers()`, with the
members they fill; and the two new steps of `Setup`. Each bottom level is built as [Lesson 148](lesson:148#step-9)'s App
A built its two (Step 9 there), with `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10).

@details Need a reminder? A glm::mat4 from four columns
`glm::mat4(c0, c1, c2, c3)` takes four `glm::vec4`s and makes them the matrix's columns, left to right.
`glm::vec4(v, 0.f)` extends a `glm::vec3` with a fourth number: 0 for a direction, which a transform's place must not
move, 1 for a point.
@end

@nudge
The lamp and the ceiling both face down. Which column of each row says so?

@nudge
Lesson 148's App A built its scene the same way. Which part of its `BuildScene` can be copied as it is?

@mine

@seen Still grey, 1 of 8: the room and the buffers are made, and nothing reads them yet. The README names the line this step logs, `3 parts of 65536 reservoirs of 48 bytes; 65536 surfaces`; `RunApps` keeps what the app prints in `Apps\150a\Build\run.log`.

## Step 10 · The picture, the pipeline, two passes, and what each ray meets {think sim=10}

App A draws at last: a picture of its own, a compute pipeline of `Shaders/room.comp`, two passes a frame, and a
blit onto the target. `room.comp`, new, traces one camera ray a pixel of the [[view]] and shows what it met, flat, in
all three panels. The dispatch, and the ray through pixel (150, 230):

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1: the view's groups
glm::vec2 ndc = (glm::vec2{150.f, 230.f} + 0.5f) / 256.f * 2.f - 1.f;            // (0.176, 0.801): pixel (150, 230)'s centre
glm::vec3 d = glm::normalize(glm::vec3{ndc.x * 0.42f, -ndc.y * 0.42f, -1.f});    // (0.070, -0.318, -0.946): right, down, in
float t = (0.f - 1.f) / d.y;                                                     // 3.14: from the eye, y = 1, down to the floor
glm::vec3 p = glm::vec3{0.f, 1.f, 3.4f} + t * d;                                 // (0.220, 0, 0.427): in front of the box
float shown = std::pow(0.72f, 1.f / 2.2f);                                       // 0.861: the floor's white, as Put writes it
long stored = std::lround(shown * 255.f);                                        // 220: a check reads it as 220 / 255, 0.8627
```

**The contract.** `Setup` gains the picture and a step, `"pipeline"`: the README's set, the groups and the compute
pipeline of `Shaders/room.comp`. Each frame is the README's: two dispatches with their barriers, then one blit.

**Three panels, one [[view]].** The picture is 768 by 256, three squares side by side. Every pixel of the left square
is one invocation: it writes its own pixel and the two at `size` and `2 size` to the right. `DispatchFor`
([Lesson 55](lesson:55#step-9), Step 9) of the height by the height in groups of 8 by 8 gives the 32 by 32 groups.
`ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks them against the device's limits from
`QueryComputeLimits`; a problem there is `NotSupported`.

**A picture of the app's own.** With `--window` the target is a swapchain's image, which has no storage usage
([Lesson 37](lesson:37#step-16), Step 16). So the shader writes an image of the app's own with `imageStore`, in
`GENERAL`, and `vkCmdBlitImage` copies it onto the target, pixel for pixel. The blit reads the picture as a transfer
source: without that usage, "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set"
(`VUID-vkCmdBlitImage-srcImage-00219`, registry 1.4.357).

**Two passes, one shader.** Spatial reuse (Step 14) needs every pixel's pass 0 to be done before any pixel reads a
neighbour's, and only a dispatch boundary with a barrier gives that. The push constants say which pass it is, then
the frame, the seed, the candidates and the neighbours: five `uint`s, pushed before each dispatch. After each
dispatch, and first in the frame, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the compute
shader's storage writes to its storage reads and writes.

**What a ray met.** `Trace` runs one ray query to its end and returns the custom index of what it met, or -1, how far,
and the triangle (`rayQueryGetIntersectionPrimitiveIndexEXT`). `HitAt` turns that into a point, a normal and a colour
from the tables. Pass 1 cannot trace the camera's ray again for every neighbour it reads. So pass 0 stores each pixel's
point (w 1), its normal (w the custom index) and, for now, its colour. Pass 0 shows that colour in the left and middle
panels, pass 1 in the right. The sky, black, and the lamp, its light `kLe`, the README's `Le`, store a `Surface` of
zeros with that colour. `Put` writes a colour clamped to 0 to 1 and raised to the power 1 / 2.2.

@byhand
Q: Pixel (92, 163): what does its ray meet?
A: The box, custom index 5, in triangle 8: face 8 / 2 = 4, the +z face, at (-0.402, 0.598, -0.05). The box's centre is at z = -0.35 and it is 0.6 deep, so its front is at -0.05.
Q: No barrier between the two passes?
A: Stage 4 stops: the layer reports `WRITE_AFTER_WRITE` hazards on the picture, the [[surfaces]] and the reservoirs (Step 6, run a20). Every region of that run's picture has the finished app's value: only the layer can tell.
Q: No barrier first in the frame?
A: Not measured in this app. Last frame's pass 1 wrote the part this frame reads; Lesson 148 measured its own app without it, and every check passed ([Lesson 148](lesson:148#step-6), Step 6, its run a15). Checked only by reading.
Q: The dispatch sized by the picture, 768 by 256?
A: 96 by 32 groups, three times the work: two of every three invocations are outside the [[view]], and must return before they write anything. Not measured; checked only by reading.

**Also required.** `Push`, five `uint32_t` in the README's order, 20 bytes, kept so by a `static_assert`. The camera's
two numbers: every check reads a place on the picture, and they were measured with this camera. The tables' normals and
colours by custom index, and the box's normal by `primitive / 2` in `MakeCube`'s order (`Common/Shapes.hpp`). An
invocation outside the [[view]] returns first. The README's two refusals in `MakeBuffers()`, a width that is not three
times the height and `--candidates 0`, each `InvalidArgument`, and `NotSupported` for a dispatch the device cannot take.
No run here changed them, so they are checked only by reading.

**Write** the struct `Push`, `MakePipeline()` and the members it fills; the picture, in `MakeBuffers()`; the frame, in
place of the clear. In `room.comp`: the README's first lines, without the reservoirs for now; its numbers as constants
and tables, the lamp's light `kLe`; `Trace`, the struct `Hit`, `HitAt` and `Put`; `main`, with its two passes.

@details Need a reminder? static_assert and sizeof
`static_assert(sizeof(Push) == 20, "...")` is checked when the file is compiled: if a member is added or its type
changes, the build stops with the message, not a frame with the wrong push constants. `sizeof` counts padding too,
so five `uint32_t` in a row are exactly 20 bytes, and a `bool` among them would not be.
@end

@nudge
The [[view]] is the height by the height. Which size does the dispatch cover, and which does the blit?

@nudge
Which layout must the picture be in while the shader writes it, and which while the blit reads it?

@mine

@seen The three panels show the same room, flat: the white floor, back wall and ceiling, 0.8627, the red wall and the green, the lamp white and the night outside black. The box is there, white on white, and cannot be told from the back wall yet. 1 of 8, by accident: a flat picture has no grain.

## Step 11 · The lamp's light: a reservoir of points on it {think sim=11}

`room.comp`: light. At each point the camera sees, 8 points on the lamp are offered to a reservoir, each weighed by
its target over its pdf. One is kept, and one shadow ray towards it says whether its light arrives, weighed by `W`.
This is Lesson 146's resampled importance sampling ([Lesson 146](lesson:146#step-13), Step 13 there), with points on
a square in place of lights from a list. It is the left panel; for now the middle and right panels show it too. The
first point offered at Step 10's pixel (`Luminance` and `kLe` are the README's, in C++):

```
glm::vec3 o{0.2195f, 0.f, 0.4267f}, n{0.f, 1.f, 0.f};                    // Step 10's point on the floor, and its normal
float a = 0.0588f, b = 0.8701f;                                          // pixel (150, 230)'s first two numbers, frame 0
glm::vec3 y{(2.f * a - 1.f) * 0.25f, 1.98f, (2.f * b - 1.f) * 0.25f};    // (-0.221, 1.98, 0.185): a point on the lamp
glm::vec3 toLamp = y - o;
float d2 = glm::dot(toLamp, toLamp);                                     // 4.17: the point is 2.04 away
float cosHere = glm::dot(n, toLamp) / std::sqrt(d2);                     // 0.969; the lamp faces down: its cosine is the same
float target = Luminance(kLe) * cosHere * cosHere / d2;                  // 3.30: Luminance(kLe) is 14.64
float weight = target * 0.25f;                                           // 0.824: the target over the pdf, 1 / area = 4
```

All eight, in the order the stream gives them. Each takes three numbers, `a` and `b` for the point and then `u`, and
is kept when `u` times the sum, already grown, is below its weight:

| Point | Weight | `u` | The sum | `u` x the sum | Kept |
|---|---|---|---|---|---|
| 1 | 0.824 | 0.068 | 0.824 | 0.056 | yes |
| 2 | 0.764 | 0.094 | 1.589 | 0.149 | yes |
| 3 | 0.794 | 0.728 | 2.382 | 1.735 | no |
| 4 | 0.858 | 0.534 | 3.240 | 1.730 | no |
| 5 | 0.780 | 0.080 | 4.020 | 0.320 | yes |
| 6 | 0.857 | 0.083 | 4.877 | 0.403 | yes |
| 7 | 0.787 | 0.190 | 5.664 | 1.074 | no |
| 8 | 0.830 | 0.238 | 6.494 | 1.547 | no |

The sixth point stays, with a target of 3.428. `W = 6.494 / (8 x 3.428) = 0.2368`. Its shadow ray meets nothing, so
the pixel's light is `albedo / pi x kLe x 0.2342 x W`, the 0.2342 being the kept point's `cos x cos' / d^2`:
(0.203, 0.184, 0.153), which `Put` stores as 124 118 108, a brightness of 0.4575.

**The contract.** `Direct` offers `candidates` points on the lamp to a reservoir, as the table does, and returns the
light of the point kept: `albedo / pi x kLe x cos x cos' / d^2 x W` if a shadow ray reaches it, else black.

**A stream for every pixel, pass and frame.** `PixelRng` hashes the pixel's index with the rest
([Lesson 139](lesson:139#step-10), Step 10), so no two pixels share a stream, and no pass or frame repeats another.
From Step 13 this frame's bounce is combined with last frame's: if both were the same bounce, the history would add
nothing new.

**The target and the pdf.** Every point of the lamp is as likely as any other, so a point's pdf is `1 / area`, 4, and
its weight, the target over the pdf, is the target times the area. The target is the light the point would bring if
nothing were in the way: cos at the pixel's point, cos' at the lamp, which faces down. Each counts as 0 when it is not
above 0. `W` is Lesson 145's ([Lesson 145](lesson:145#step-9), Step 9), and 0 when nothing was kept.

**One shadow ray**, from `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8) towards the kept point, to `1

- 1e-4` of its distance, since the point lies on the lamp. The box's shadow is where these rays meet the box. Pass 0
stores the light in the `Surface`, in place of Step 10's flat colour.

@byhand
Q: Each point weighed by its target alone, not its target times 0.25?
A: Every weight is 4 times as large, and so are the sum and `W`: this pixel 0.8601. Over the floor in front 0.8341 where 0.4442 is right, and "The lamp's own light on the floor" fails (Step 6, run a12, 5 of 8).
Q: `W` as the sum over the target kept, without the count?
A: 8 times as large: this pixel white. The floor 0.9884, and the same check fails (run a13, 5 of 8).
Q: The keep test reversed, `u x sum > weight`?
A: Every check passed: the floor 0.4427, the box's shadow 0.0115 (run a15). The eight targets above run from 3.06 to 3.43: on this floor every point of the lamp brings nearly the same light, so keeping the wrong one costs little. Checked only by reading.
Q: No shadow ray for the kept point?
A: The box casts no shadow: 0.2044 left of the box where 0.0100 is right, and "The box casts its shadow" fails (run a14, 7 of 8).
Q: A pixel on the ceiling: what is its `W`?
A: 0. The lamp hangs at y = 1.98, below the ceiling, and faces down: cos' is 0 for every point, every target is 0, nothing is kept, and the pixel is black. The ceiling gets no light until Step 12.

**Also required.** The stream's four arguments and the README's order of the numbers: the checks' ranges were
measured with them, and seeds 1 to 10 passed (Step 6). No run here changed them, so they are checked only by reading.

**Write** in `room.comp`:

- `Luminance`;
- `PcgHash`, `NextUint`, `NextFloat` and `PixelRng`, Lesson 139's in GLSL ([Lesson 139](lesson:139#step-9), Step 9);
- `OffsetRayOrigin`, Lesson 129's;
- `Visible`, `LampPoint` and `Geometry`, the `cos x cos' / d^2` of a point and a lamp point;
- the struct `LampPick` and `Direct`;
- and in `main` the stream, made once.

GLSL keeps `sample` as a word of its own: call the kept point `y`.

@details Need a reminder? inout in GLSL
A GLSL function's parameter is a copy unless it is marked: `inout uint rng` copies the stream's state in, and copies
it back when the function returns. `NextFloat` must take the stream so, or every call returns the same number.
@end

@nudge
A point's pdf is 1 over the lamp's area. What is its weight, the target over the pdf, in terms of the area?

@nudge
In the table, is `u` multiplied by the sum before the point's weight is added, or after?

@mine

@seen The room is lit by the lamp, the same in all three panels: the floor in front 0.4442, the box's soft-edged shadow to its left, 0.0100, the red and green walls; the ceiling black, 0.0000. 3 of 8: "The lamp's own light on the floor" and "The box casts its shadow" pass now, and "Reuse quiets the ceiling" still passes by accident.

## Step 12 · One bounce, and the light leaving where it lands {think sim=12}

`room.comp`: the light that bounced, the lesson's topic, with no reuse yet. In pass 0 each pixel traces one
cosine-weighted bounce and keeps where it landed in a fresh reservoir, shaded in the middle panel. Pass 1 reads the
pixel's reservoir back and shades it in the right panel: for now the same light as the middle.

**The maths, whole.** The reservoir keeps a **sample point** `s`, where a bounce landed, the normal there, and the
light `L` leaving `s` towards the pixel's point `p`. Its target `p_hat` is `Luminance(L) x cos`, the cosine at `p`
between its normal and the way to `s`. The bounce's direction is cosine-weighted
([Lesson 131](lesson:131#step-13), Step 13), pdf `cos / pi`, so its weight `p_hat / pdf` is `Luminance(L) x pi`.

The bounce is one candidate, wherever it lands: the fresh reservoir counts 1 before the bounce is traced. A bounce that
leaves through the open front, or meets the lamp, offers nothing, a weight of 0, since the lamp's own light is the left
panel's. A bounce that brought it too would add it a second time (no run here does that; checked only by reading).
So `Offer` here only adds the weight and keeps the point when `u x sum < weight`; the count is set where candidates are
counted, unlike Lesson 145's `UpdateReservoir` ([Lesson 145](lesson:145#step-8), Step 8). `Finalize` gives `W = sum /
(count x target kept)`, 0 when the count is 0 or the target kept is not above 0. The pixel's bounced light is `albedo /
pi x L x cos x W`.

The light leaving `s` is found two ways at once, as [Lesson 141](lesson:141#step-14)'s App A found a plate's (Step 14
there). A point on the lamp, with a shadow ray, is good where the lamp looks small; a cosine-weighted direction that
happens to meet the lamp is good where it looks large, close by. The balance heuristic weighs each sample by its pdf
over the sum of both. Both pdfs must be per solid angle, per steradian, the unit of solid angle. The lamp point's is
`d^2 / (cos' x area)` ([Lesson 141](lesson:141#step-13), Step 13 there turns 1 / area into it), the direction's
`cos / pi`. Each sample is `albedo / pi x kLe x cos / pdf`, times its share; the direction counts only when
it meets the lamp from below, its y above 0, since the lamp sends light down only.

Pass 1 combines, as Lesson 145's `CombineReservoirs` ([Lesson 145](lesson:145#step-10), Step 10): another
reservoir's point is offered as one candidate with the weight `target here x W x M x J`, `M` its count, and then the
counts are added. `J` is 1 until Step 14. Combined into an empty reservoir and finalised, the pixel's own reservoir
comes out with the same `W`. One visibility ray, from `OffsetRayOrigin(p, n)` to `1 - 1e-4` of the distance to `s`,
says whether the light counts.

Pixel (128, 15) looks at the ceiling. In frame 0 its bounce lands on the green wall, at `s` = (1, 1.342, 0.234).
First the light leaving `s`:

```
float cosHere = 0.8120f, cosLamp = 0.5832f, d2 = 1.1958f;    // at s towards a lamp point, at the lamp, the distance squared
float pdfLamp = d2 / (cosLamp * 0.25f);                      // 8.20 a steradian: 1 / area, 4, as s sees it
float pdfCosine = cosHere / kPi;                             // 0.258: what a cosine-weighted direction gives that way
float share = pdfLamp / (pdfLamp + pdfCosine);               // 0.969: the lamp point's share
glm::vec3 f = glm::vec3{0.12f, 0.55f, 0.15f} / kPi;          // the green wall's BRDF, albedo / pi
glm::vec3 L = f * kLe * cosHere / pdfLamp * share;           // (0.0587, 0.2436, 0.0550); the direction met no lamp
```

Then the pixel's fresh reservoir:

```
glm::vec3 p{0.0044f, 2.f, 0.6910f}, n{0.f, -1.f, 0.f};       // pixel (128, 15)'s point on the ceiling, facing down
glm::vec3 s{1.f, 1.3423f, 0.2341f};                          // where its bounce landed, on the green wall
glm::vec3 L{0.0587f, 0.2436f, 0.0550f};                      // the light leaving s towards p
float cosP = glm::dot(n, glm::normalize(s - p));             // 0.515
float target = Luminance(L) * cosP;                          // 0.0982: p_hat
float weight = Luminance(L) * kPi;                           // 0.599: p_hat over the pdf, cosP / pi
float W = weight / (1.f * target);                           // 6.10: the sum over count x target kept, pi / cosP
glm::vec3 light = glm::vec3{0.72f} / kPi * L * cosP * W;     // (0.042, 0.175, 0.040): albedo x L, whatever cosP was
```

`Put` stores that light as 61 116 59: a green speck on a ceiling the lamp does not light.

@question 0.314 0.001
**A grey light.** A bounce's point sends back a light of 0.1 in red, green and blue. What is the candidate's weight?
@hint
`Luminance` of a grey is the grey: its three factors add up to 1.
@worked
`Luminance(L) x pi = 0.1 x 3.1416 = 0.314`. The cosine is not in it: it was in the target and in the pdf, and
cancelled.
@end

@question 6.283 0.001
**W at 60 degrees.** A fresh reservoir kept a bounce that left `p` at 60 degrees from the normal. What is its `W`?
@hint
One candidate: the sum is the weight, and the count is 1.
@worked
`W = Luminance(L) x pi / (1 x Luminance(L) x cos) = pi / cos = 3.1416 / 0.5 = 6.283`. `W` is 1 over the pdf of the
direction kept: a bounce near the horizon was unlikely, and weighs more.
@end

@question 1 0
**A bounce into the night.** A bounce leaves through the room's open front and meets nothing. What is the fresh
reservoir's count?
@hint
When is the count set: before the bounce is traced, or when it lands?
@worked
The count is 1: the bounce was drawn, so it is a candidate; its weight is 0, nothing is kept, and `Finalize` gives a `W`
of 0. Left out of the count, the pixels that do keep a point would weigh too much (Step 4).
@end

@question 0.144 0.001
**What the pixel shows.** A fresh reservoir on a white wall, albedo 0.72, kept a point whose light is 0.2 in each
channel. What does shading it give, in each channel?
@hint
Write `albedo / pi x L x cos x W` with `W = pi / cos`.
@worked
`0.72 / pi x 0.2 x cos x pi / cos = 0.72 x 0.2 = 0.144`: the albedo times the light, whatever the cosine was. Step 19's
reference uses the same fact.
@end

@question 0.4 0.001
**A share.** At a bounce's point the lamp point's pdf is 0.2 a steradian and the cosine-weighted pdf towards it is
0.3. What is the lamp point's share?
@hint
Its own pdf over the sum of both.
@worked
`0.2 / (0.2 + 0.3) = 0.4`. Here the lamp looks large, and the direction's sample would get the larger share when it
meets the lamp.
@end

**Write** in `room.comp`:

- the README's `StoredReservoir` and its buffer, binding 2;
- `CosineDirection`, given a normal and the stream;
- `Bounced`, given the bounce's hit, its origin and the stream, the light leaving it;
- the struct `Reservoir`, with `Empty`, `Stored`, `Offer`, `Finalize`, `Combine`, `Target` and `Shade`;
- in pass 0, after `Direct`, the fresh reservoir, stored at part 0 at the pixel's index, and the middle panel, the
  lamp's light plus `Shade` of it;
- in pass 1 the pixel's part 0 reservoir combined into an empty one, finalised, and shaded in the right panel if its
  point is visible.

Its edge cases:

- the fresh count is 1 whatever the bounce met;
- a bounce that meets nothing within 10, or the lamp, offers nothing;
- the fresh offer's `u` is 0 and draws no number;
- a cosine not above 0 gives a target of 0, and a lamp point behind either [[surface]] no sample;
- a stored `W` not above 0 gives a target of 0 in a combine, and `Shade` black;
- the sky and the lamp store an empty reservoir and show their own colour on the right.

@byhand
Q: A bounce that meets no wall not counted: the count set to 1 only on a hit?
A: Too bright. Measured on the finished app: the right panel's ceiling 0.3013 where 0.2460 is right, and "Reuse keeps the ceiling's brightness" fails (Step 6, run a06, 7 of 8).
Q: `Offer` adding 1 to the count, as `UpdateReservoir` does?
A: A bounce that lands counts 2, and its `W` is halved, 3.05 at pixel (128, 15): the ceiling 0.1238 on the right and 0.1227 in the middle (run a07, 4 of 8).
Q: The candidate weighed by its target, not its target over its pdf?
A: `W` comes out 1 for every bounce that lands, where `pi / cos` belongs, 6.10 above: the ceiling 0.1246 on the right, 0.0826 in the middle (run a08, 3 of 8).
Q: The lamp's pdf at `s` left as 1 / area, 4?
A: At the `s` above 8.20 belongs, and the sample comes out about twice too large: the middle panel's ceiling 0.3064 where 0.1681 is right (run a17, 3 of 8).
Q: Each sample weighed by the other's share?
A: The lamp point's sample above gets 0.031 where 0.969 belongs: the middle panel's ceiling 0.0362 (run a19, 5 of 8).
Q: Both samples counted in full, no shares?
A: The green wall 0.3005 where 0.2788 is right, "The bounce point's light is counted once" fails, and the right panel's ceiling is 0.3430 (run a16, 4 of 8).
Q: The direction's sample left out altogether?
A: Every check passed, the ceiling 0.2403 (run a18): nothing in the room is close enough to the lamp for it to look large, so next to the lamp point's sample the direction brings little. Checked only by reading.
Q: The combine's count not summed?
A: Every combined reservoir counts 0, and `Finalize` gives a `W` of 0: the right panel's ceiling black, 0.0000 (run a05, 5 of 8).
Q: The visibility ray to the point's full distance?
A: It meets the wall the point lies on, and many points count as hidden: the ceiling {os|0.2028|0.1853}, and "Reuse quiets the ceiling" fails with {os|0.0987 (run a21, 6 of 8)|0.1097 (run a21, 5 of 8)}.

@nudge
The fresh reservoir counts 1 whatever the bounce met. Which function must then leave the count alone?

@nudge
Lesson 141's App A weighed two samples at a plate the same way. Which of its two pdfs was per area before it was
converted?

@mine

@seen The ceiling is lit at last, by light that bounced: grainy, spreading by 0.1718 in the middle panel and the right alike, and averaging 0.1681; the white walls pick up red and green near the corners. 6 of 8: "Reuse quiets the ceiling" fails now that the ceiling has light, and waits for reuse with "Reuse keeps the ceiling's brightness". "A stored reservoir counts at most 20 candidates" passes before any cap is written: no result is stored for a next frame yet.

## Step 13 · Last frame's reservoir, and the cap {think sim=13}

Temporal reuse. From frame 1 on, pass 0 combines the fresh reservoir with this pixel's result from last frame. Pass 1
now stores its result, its count cut to at most 20, for the next frame to read.

**The maths, whole.** The reservoirs are in three parts. Frame f's results go to part `1 + f % 2`; frame f reads last
frame's from part `1 + (f + 1) % 2`, which frame f - 1 wrote; part 0 holds this frame's reservoirs between the
passes. A pixel's pass 1 reads other pixels' part 0 while it writes its own result. If the result went to part 0 too,
a neighbour could read it already combined, or not yet, by chance of who ran first. Lesson 148's apps took turns the
same way ([Lesson 148](lesson:148#step-12), Step 12 there).

@figure frame

The combine, twice, into an empty reservoir: first the fresh one, with its own target, then last frame's, with its
point's target here; then `Finalize`. The camera never [[moves]], so last frame's point at this pixel was found from
this frame's `p`: no reprojection, and it covers the same solid angle, so `J` is 1. Each combine draws its `u` from
the stream, in that order. Frame 0 has no last frame: nothing has been written to the result parts yet, and the
combined reservoir is the fresh one.

Each frame a reservoir takes in last frame's count and, from Step 14, three neighbours'. Its count can grow fourfold a
frame, and so large a history outweighs this frame's one bounce (Step 4 measured it). So before a result is stored its
count is cut to `kCap`, 20. `W` was worked out before the cut, so the reservoir's light is unchanged; only how much it
weighs next time is.

Pixel (128, 15) again, in frame 1. Its new bounce also lands on the green wall, lower down, with a target of 0.0505 and
a `W` of 4.19; `fresh` is that reservoir, and `old` is Step 12's, as frame 0 stored it. The functions are Step 12's, in
C++:

- `Empty()` is a reservoir that holds nothing;
- `Stored(r)` is `r` as the buffer keeps it;
- `Combine(into, other, target, J, u)` takes the stored reservoir `other` into `into` as one candidate, given its
  point's target here, the Jacobian and the random number of its keep test;
- `Finalize` works out `W`.

```
Reservoir combined = Empty();
Combine(combined, Stored(fresh), 0.0505f, 1.f, 0.247f);   // this frame's bounce first: 0.0505 x 4.19 x 1 = 0.211, kept
Combine(combined, old, 0.0982f, 1.f, 0.281f);             // then last frame's: 0.0982 x 6.10 x 1 = 0.599; 0.281 x 0.811 < 0.599, kept
Finalize(combined);                                       // the sum 0.811, the count 2: W = 0.811 / (2 x 0.0982) = 4.13
combined.count = std::min(combined.count, 20u);           // 2: the cap does not bind yet
```

The ceiling's pixel now holds a point chosen from two bounces, weighed for a count of 2.

@question 2 0
**Whose turn.** Which part does frame 7 write its results to?
@hint
`1 + f % 2`.
@worked
`1 + 7 % 2 = 2`. Odd frames write part 2, even frames part 1.
@end

@question 1 0
**And reads.** Which part does frame 7 read last frame's results from?
@hint
The part frame 6 wrote.
@worked
`1 + (7 + 1) % 2 = 1`, which is `1 + 6 % 2`: the part frame 6 wrote.
@end

@question 16 0
**How far the count gets.** In this step's app, with no neighbours yet, what count does a pixel store after frame
15, the last of the 16 the checks run?
@hint
Each frame adds the fresh reservoir's 1 to last frame's count.
@worked
16: frame 0 stores 1, and each frame after adds 1. The cap of 20 does not bind in this step's app; with Step 14's
neighbours it binds from the third frame.
@end

@question 2 0.001
**W after a combine.** A combined reservoir has a sum of 0.9 and a count of 3, and kept a point whose target here is
0.15. What is its `W`?
@hint
The sum over the count times the target kept.
@worked
`0.9 / (3 x 0.15) = 2`.
@end

**Write** in `room.comp`:

- `kCap`;
- in `main`, `pixels`, the size squared, and where this frame's part and last frame's start;
- in pass 0, after `Finalize` of the fresh reservoir, the combined one, stored at part 0 in place of the fresh one;
- in pass 1, after the visibility ray, the cut and the store at this frame's part.

Its edge cases:

- on frame 0 the combined reservoir is the fresh one, and no `u` is drawn;
- last frame's `W` not above 0 gives a target of 0, and its count is still added;
- the middle panel still shades the fresh reservoir, not the combined one;
- the count is cut after `Finalize`, and before the store;
- the sky and the lamp store an empty reservoir at this frame's part too.

@byhand
Q: No temporal reuse at all?
A: Measured on the finished app, the right panel's ceiling spreads by 0.1007 where 0.0334 is right, and averages 0.2251. "Reuse quiets the ceiling" and "Reuse keeps the ceiling's brightness" fail (Step 6, run a01, 6 of 8).
Q: The middle panel shaded with the combined reservoir too?
A: It is smooth where the check wants grain, 0.0302, and averages 0.2466: "Without reuse the middle panel stays grainy" fails (run a11, 6 of 8).
Q: The stored count not cut?
A: The back wall in the right panel 0.5220 where 0.4306 is right, and "A stored reservoir counts at most 20 candidates" fails (run a10, 6 of 8). App B reads the counts back and checks them against the same 20.
Q: The count cut before `Finalize`?
A: `W` would divide by 20 where the true count belongs: with a count of 84, 4.2 times too large. Not measured; checked only by reading.

@nudge
Frame 0 has no last frame. What must the part that pass 1 reads hold then?

@nudge
After `Finalize`, which of a reservoir's numbers still uses the count?

@mine

@seen The right panel's ceiling is smoother than the middle's, 0.0552 against 0.1718, and brighter on average, 0.2433 (Step 6 gives the likely cause). 7 of 8: "Reuse keeps the ceiling's brightness" passes now; "Reuse quiets the ceiling" wants at most 0.045, and waits for the neighbours.

## Step 14 · Three neighbours, and the Jacobian {think sim=14}

Spatial reuse, and the Jacobian, the lesson's technique. In pass 1 each pixel takes in, after its own reservoir, 3
neighbours' from part 0.

**The maths, whole.** The combine is Step 12's; what is new is that the point was found from somewhere else. Seen
from the neighbour's point on the room, nearer or farther, at another angle, the sample point covered one solid
angle. Seen from here it covers another, and the weight the neighbour gave it was in its own (Step 2). `J` is the
ratio. With `a = here - s` and `b = there - s`, `s` the sample point and `ns` its normal (the figure's `d_here` is
`|a|`, its `d_there` `|b|`):

`J = (cos at s towards here / cos at s towards there) x (|b|^2 / |a|^2)`

Each cosine is the absolute value of `ns`'s dot with the line, over the line's length; `J` is 0 when the cosine
towards there is 0. That is why the reservoir keeps the point's normal, and why pass 0 stored every pixel's point:
`J` needs the neighbour's. The pixel's own reservoir is combined first, with a `J` of 1: here and there are the same
point.

@figure jacobian

A neighbour is a random pixel within 10 in x and y: two numbers for its place, each giving `int(number x 21) - 10`, and
a third for its combine. A neighbour outside the [[view]], or equal to the pixel, is skipped, and still uses its three
numbers. One that saw the sky or the lamp is skipped too, and so is one on another [[surface]]. Its bounces left towards
the directions above that [[surface]], not this one: its candidates are not candidates here. The pixel takes a
neighbour only when their normals' dot is at least 0.9 and the neighbour's point lies within 0.05 of the pixel's plane.
[Lesson 148](lesson:148#step-17)'s App B kept to its own height the same way (Step 17 there). Then `Finalize`, the
visibility ray, the cut and the store, as Step 13: the result that next frame reads has taken in three neighbours this
frame, which is what makes the cap bind.

Pixel (128, 15) in frame 0. Its third neighbour is pixel (125, 11), a few pixels away on the ceiling, whose
bounce landed on the red wall; its target seen from here is 0.0253, its `W` 7.24 and its count 1:

```
glm::vec3 here{0.0044f, 2.f, 0.6910f}, there{-0.0215f, 2.f, 0.7840f};   // pixel (128, 15)'s point, and neighbour (125, 11)'s
glm::vec3 s{-1.f, 1.5127f, 0.5254f}, ns{1.f, 0.f, 0.f};                 // the neighbour's sample point, on the red wall
glm::vec3 a = here - s, b = there - s;
float cosHere = std::abs(glm::dot(ns, a)) / glm::length(a);             // 0.890: the point seen from here, 1.129 away
float cosThere = std::abs(glm::dot(ns, b)) / glm::length(b);            // 0.871: seen from there, 1.123 away
float J = cosHere / cosThere * glm::dot(b, b) / glm::dot(a, a);         // 1.012: 1.022 x 0.991
float weight = 0.0253f * 7.24f * 1.f * J;                               // 0.185: the target here x its W x its count x J
```

Seen from here the point is a little farther away and a little more face-on than from there: the two almost
cancel.

@question 10 0
**A neighbour's place.** The stream gives 0.99 for a neighbour's x. How many pixels to the right is it?
@hint
`int(number x 21) - 10`, and `int` cuts the fraction off.
@worked
`int(20.79) - 10 = 20 - 10 = 10`. The 21 places run from -10 to 10, each as likely as any other.
@end

@question 1.692 0.002
**Near a wall.** A pixel's point is at (0, 2, -0.8) and its neighbour's at (0, 2, -0.5). The neighbour's sample point
is (0, 1.7, -1), on the back wall, normal (0, 0, 1). What is `J`?
@hint
`a = (0, 0.3, 0.2)` and `b = (0, 0.3, 0.5)`: their squared lengths are 0.13 and 0.34.
@worked
The cosine towards here is `0.2 / sqrt(0.13) = 0.555`, towards there `0.5 / sqrt(0.34) = 0.857`. `J = 0.555 / 0.857 x
0.34 / 0.13 = 1.692`. The pixel is nearer the point than its neighbour is, so the point looks larger from here, even
though it is seen more from the side.
@end

@question 0.591 0.002
**The other way.** The same two pixels and the same point, but now the point is the pixel's and the neighbour takes
it: here and there change places. What is `J`?
@hint
Each ratio turns upside down.
@worked
`1 / 1.692 = 0.591`. A shader with here and there swapped multiplies by this where 1.692 belongs: off by `1 / J^2`
(Step 4).
@end

@question 1.2 0.001
**Off the plane.** A pixel sees the floor, and its neighbour the top of the box. Both normals are (0, 1, 0), so the
first test passes. How far from the pixel's plane is the neighbour's point?
@hint
The box stands on the floor and is 1.2 tall.
@worked
1.2: the absolute dot of the pixel's normal with the neighbour's point less the pixel's. It is above 0.05, so the
neighbour is left out. Its bounces left from 1.2 higher, and saw another room.
@end

@question 84 0
**Why the cap binds.** With every neighbour taken, a pixel stores a count of 4 after frame 0 and 20 after frame 1.
In frame 2, what is its count before the cut?
@hint
Pass 0 adds the fresh 1 to last frame's count; pass 1 adds three neighbours' part 0 counts, each the same.
@worked
Pass 0: `20 + 1 = 21`. Pass 1: `4 x 21 = 84`, cut to 20. With no cap the counts would run 4, 20, 84, 340 and on, to
5,726,623,060 after the 16th frame, more than a `uint` holds.
@end

**Write** in `room.comp`: `kRadius`; `Jacobian`, given here, there, the sample point and its normal; and in pass 1,
after the pixel's own `Combine`, the neighbours. Its edge cases:

- a neighbour outside the [[view]] or equal to the pixel is skipped after its three numbers are drawn;
- a neighbour whose stored point has a w of 0 saw the sky or the lamp;
- the two tests of the [[surface]];
- a neighbour's `W` not above 0 gives a target of 0 and a `J` of 1, and its count is still added;
- `J` takes the neighbour's point on the room, from the [[surfaces]], not the pixel's.

@byhand
Q: Two of pixel (128, 15)'s three neighbours hold a `W` of 0: their bounces brought nothing. Are they left out?
A: No. Each is a candidate here of weight 0, and its count is added. The count is 4, the sum 0.599 + 0.185 = 0.784, and `W` = 0.784 / (4 x 0.0253) = 7.76, with the red wall's point kept.
Q: No neighbour taken in?
A: The right panel's ceiling spreads by 0.0552, Step 13's value, and "Reuse quiets the ceiling" fails (Step 6, run a02, 7 of 8).
Q: The Jacobian upside down, here and there swapped?
A: The right panel's ceiling 0.2702 where 0.2460 is right, and its spread 0.0511: both of its checks fail (run a04, 6 of 8). In App B the difference panel comes out 0.6385 where 0.5036 is right (run b02).
Q: A neighbour's weight not multiplied by `J` at all?
A: App A's checks cannot see it: the ceiling 0.2508, inside one picture's noise (run a03, 8 of 8). App B's comparison can: its difference panel 0.4800, below the 0.4926 to 0.5046 that 10 seeds of the right app gave (run b01).
Q: Neighbours on another [[surface]] not left out?
A: App A passes again, the ceiling 0.2453 (run a09); App B's difference panel 0.4264, too dark (run b05).

@nudge
`J` takes four points and directions. Which of them comes from the [[surfaces]], and which from the reservoir?

@nudge
GLSL compares two `ivec2`s with `==`, and `continue` skips to the next neighbour. What must be drawn before the
`continue`?

@mine

@seen All five stages pass, 8 of 8: App A is done. For the same one bounce a pixel a frame, the right panel's ceiling spreads by 0.0334, the middle's by 0.1718.

## Step 15 · App B: the app, its options, and a device that can trace {quick sim=15}

App B's first form runs, as App A's did at Step 8: the class and `main`, three options, the same device, and the
grey frame.

**The contract.** The constructor declares the README's three options: `--seed`, `--neighbours` and `--samples`, the
reference's bounces a pixel a frame. `Setup` and the frame are App A's at Step 8: the device, and the grey clear.

**Also required.** The class `Apps::ReferenceCheck`, final, in `Source/ReferenceCheck.hpp` and
`Source/ReferenceCheck.cpp`, `main.cpp` only running it (the README's names). The three defaults, 150, 3 and 8: the
checks' ranges were measured with them, and seeds 1 to 10 passed too (Step 6). No run here changed them, so they are
checked only by reading.

**Write** `main.cpp`, `ReferenceCheck.hpp` and `ReferenceCheck.cpp`: App A's Step 8, with App B's names and options.

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 6. "The reference is smooth" passes by accident: grey has no grain.

## Step 16 · The room, the buffers, the pipeline, drawn flat {think sim=16}

App B's room and everything its frames use, in one step, since App A has shown each piece: the scene, four buffers, the
set of six bindings, the pipeline, the two passes, and `check.comp`, new. It draws the room flat in the left and middle
panels and grey, 0.5, in the right. The sizes, for the 768 by 256 the checks run at:

```
uint32_t pixels = 256u * 256u;                                                        // 65536
uint32_t headerBytes = 3u * pixels * uint32_t(sizeof(PathTracing::GpuReservoir));     // 3145728: three parts of 16-byte headers
uint32_t pointBytes = 3u * pixels * 48u;                                              // 9437184: the sample points beside them
uint32_t pushBytes = 6u * 4u + 5u * 4u;                                               // 44: six uints, then problems[5]
bool wholeGroups = 256u % 8u == 0u;                                                   // true: every 8 by 8 group is whole
float flat = std::min(3.f * 0.72f, 1.f);                                              // 1: Put would show the white walls white
long grey = std::lround(0.5f * 255.f);                                                // 128: the right panel, read as 0.5020
```

**The contract.** `Setup` makes the README's room of six [[instances]], the picture, four storage buffers, the set of
six bindings and the pipeline of `Shaders/check.comp`. Each frame is App A's, and `check.comp` draws the room flat.

**A header the CPU can read.** Step 20 reads every reservoir back and gives it to Lesson 149's `ValidateReservoirs`,
which takes a span of `GpuReservoir` ([Lesson 145](lesson:145#step-11), Step 11): the sample, the sum, the count and
`W`. So the reservoir is split in two. That header, whose sample is now the side of the room the point lies on, 0 to
4, goes in a buffer the CPU reads. The point, its normal and its light go beside it, in one only the GPU reads.
`MemoryUsage::HostCached` is the memory made for reading back.

**Five sides, and the lamp after them.** A sample point lies on the floor, the ceiling or a wall, never on the lamp. The
lamp's custom index is the count of sides, `ReferenceCheck::kSurfaces`, 5, so "a point on a side" is "an index
below 5", which is what `ValidateReservoirs` asks of a light index.

**Whole groups.** Each 8 by 8 group will be one block of the difference panel (Step 19), where every invocation of a
group must reach the same `barrier()`: the height must be a multiple of 8.

**The push constants** carry, besides App A's, the reference's samples and what Step 20 will find in the reservoirs:
`pass`, `frame`, `seed`, `neighbours`, `samples`, `checked`, then `problems`, five counts. For now `checked` and the
five are 0.

@byhand
Q: Why is the flat colour written with `imageStore`, not with `Put`?
A: App B's `Put` multiplies by `kShown`, 3, for the dim bounced light: the white walls' 0.72 would be cut to 1, and the red and green walls' brightest channel too.
Q: A target of 750 by 250?
A: `Setup` ends with `InvalidArgument`: 250 is not a multiple of 8, and the last row of groups would hang over the picture's edge. Checked only by reading.
Q: What does "ReSTIR agrees with the reference" read now?
A: The right panel's grey: 0.5 is stored as 128, read as 0.5020, inside 0.486 to 0.516. It passes by accident until Step 19 draws the difference.

**Also required.** `static_assert`s that a `Push` is 44 bytes and a `GpuReservoir` 16. The set's six bindings as the
README's shader declares them, and its sizes: 32 bytes a [[surface]] and 32 a running sum. The README's three refusals
in `MakeBuffers()`: a width that is not three times the height, a height that is not a multiple of 8, and `--samples 0`,
each `InvalidArgument`. No run here changed them, so they are checked only by reading.

**Write** in `ReferenceCheck.hpp`: the struct `Push`; `kSurfaces`, a static `uint32_t` of 5; `BuildScene()`,
`MakeBuffers()` and `MakePipeline()`; the members. In `ReferenceCheck.cpp`: those three, as App A's, and the frame. In
`check.comp`:

- the README's first lines, without the reservoirs and the sums for now;
- its numbers as constants, `kShown` the 3 that `Put` multiplies by;
- `Trace`, `Hit` and `HitAt`;
- `Primary`, given the pixel, the size and a hit to fill, which returns the custom index the camera's ray met, or -1;
- `Put`; `main`.

In pass 0 the sky and the lamp store a point of w 0, and every pixel the custom index in the normal's w, -1 for the sky.

@details Need a reminder? Memory the CPU reads
`MemoryUsage::DeviceLocal` memory is the GPU's own: fast for the shader, and not mapped. `MemoryUsage::HostCached`
is mapped and cached on the CPU's side, which makes reading thousands of values back fast; `MappedData()` is its
address. Step 20 uses it.
@end

@nudge
App A's Steps 9 and 10, with one shape in place of two and four buffers in place of two. Which of App A's seven rows
is not in App B's table?

@nudge
Which of the four buffers must the CPU be able to read?

@mine

@seen The room drawn flat in the left and middle panels, the lamp white and the night black; the right panel grey, 0.5020. 1 of 6, by accident: "ReSTIR agrees with the reference". "The reference is smooth" fails now: the flat middle panel has the red wall's edge in its region, a spread of 0.2006. The README names the line this step logs, `3 parts of 65536 reservoirs: headers of 16 bytes, sample points of 48; the running sums`; what the app prints is in `Apps\150b\Build\run.log`.

## Step 17 · The glass ball: Snell's law {think sim=17}

`check.comp`: the camera's ray is bent by a glass ball. The ball is not in the scene: the shader meets it by solving
for it, centre `(0.3, 0.52, 0.2)`, radius 0.5, index of refraction 1.5, and only camera rays do. The law is
[Lesson 143](lesson:143#step-12)'s (Step 12 there). The ray through pixel (188, 170), near the ball's right edge, in
C++ (`Ball` is this step's function; `glm::refract` is GLSL's `refract`):

```
glm::vec3 o{0.f, 1.f, 3.4f}, d{0.1929f, -0.1355f, -0.9718f};           // the camera's ray through pixel (188, 170)
float tb = Ball(o, d);                                                 // 2.858: the nearer root; the back wall is 4.53 away
glm::vec3 p = o + tb * d;                                              // (0.551, 0.613, 0.622)
glm::vec3 n = (p - glm::vec3{0.3f, 0.52f, 0.2f}) / 0.5f;               // (0.503, 0.185, 0.844): the sphere's normal there
bool entering = glm::dot(d, n) < 0.f;                                  // true: against the normal, 41.5 degrees from it
glm::vec3 inside = glm::normalize(glm::refract(d, n, 1.f / 1.5f));     // (-0.072, -0.164, -0.984): 26.2 degrees from it
o = p - n * 1e-4f;                                                     // a hair inside: the side the ray goes to
float across = Ball(o, inside);                                        // 0.897: the first root is behind now, so the second
glm::vec3 p2 = o + across * inside;                                    // (0.487, 0.465, -0.260)
glm::vec3 n2 = (p2 - glm::vec3{0.3f, 0.52f, 0.2f}) / 0.5f;             // (0.375, -0.109, -0.921): along the ray, so it leaves
glm::vec3 outside = glm::normalize(glm::refract(inside, -n2, 1.5f));   // (-0.331, -0.181, -0.926): normal turned, ratio turned
```

From there the ray meets the back wall at (0.223, 0.321, -1). Straight on, it would have met it at (0.873, 0.386,
-1).

**The contract.** `Ball`, given an origin and a direction of length 1, returns how far along the ray the ball's
[[surface]] is, or -1. `Primary` bends the camera's ray at each crossing of the ball, as the trace does, and returns
what it then meets in the room; after 8 crossings, -1.

**Where a ray meets a sphere.** The points `o + t d` at the radius from the centre solve a quadratic in t. With `oc = o

- centre`, `b = dot(oc, d)` and `c = dot(oc, oc) - r^2`, the roots are `-b - sqrt(b^2 - c)` and `-b + sqrt(b^2 - c)`;
there are none when `b^2 - c` is below 0. `Ball` returns the first root if it is beyond `1e-4`, else the second if that
is, else -1: from outside the first, from inside the second. `Primary` bends the ray only where the ball is nearer than
the room.

**Snell's law.** GLSL's `refract(d, n, eta)` bends d at a [[surface]] whose normal n faces the ray, eta the index the
ray leaves over the one it enters. When it returns `vec3(0.0)` the light cannot leave: total internal [[reflection]],
and the ray is `reflect`ed.

**Only camera rays.** Bounces and shadow rays go through the scene alone, and the ball is not in it. By the README's
design it casts no shadow, and bounces pass through it (no check reads either; checked only by reading). Both ways App B
finds the light use the same camera path, so the comparison is fair; a renderer that let bounces meet the glass would
need Lesson 143's caustics too.

@byhand
Q: The ratio upside down, `1.5` going in?
A: The ray above ends on the green wall, at (1, 0.653, 0.593). Measured on the finished app: the ball's right edge in the reference 0.2410 where 0.4379 is right, and "The glass bends the camera's rays" fails (Step 6, run b15, 5 of 6).
Q: The normal not turned to face the ray on the way out?
A: `refract` is given a normal along the ray, and the ray never leaves: 8 crossings, then -1, drawn as sky. The edge 0.0000, and the same check fails (run b16).
Q: The ray not bent at all?
A: The ball shows what lies behind it: the edge 0.3671, and the same check fails (run b17).
Q: Can the `reflect` branch run for a camera ray?
A: Not for this ball. Light inside glass of index 1.5 cannot leave beyond 41.8 degrees from the normal. A ray that came in from outside is at most that far from the normal inside, and meets the far side at the same angle, 26.2 degrees both times above. The branch is there for a ray that starts inside. Checked only by reading.
Q: The new ray started on the [[surface]], with no step of `1e-4`?
A: The next `Ball` could return the same crossing again, at a distance near 0 that rounding puts on either side of `1e-4`. Not measured; checked only by reading.

**Also required.** Up to 8 crossings, the README's number. No run here changed it, so it is checked only by reading.

**Write** in `check.comp`: `kBall`, a `vec4` of the centre and the radius, and `kEta`; `Ball`; and `Primary`, with
its loop in place of the one straight ray.

@details Need a reminder? refract and reflect in GLSL
`refract(I, N, eta)` takes the incident direction `I` and a normal `N`, both of length 1, with `N` on the side `I`
comes from. `eta` is the index of the side `I` is in over the index of the side it enters. It returns the bent
direction, or a vector of zeros when there is none. `reflect(I, N)` mirrors `I` about `N`.
@end

@nudge
Inside the ball, which way does the sphere's normal point, compared with the ray? Which way must `refract`'s normal
point?

@nudge
From a point a hair inside the ball, which of the two roots is the far side?

@mine

@seen The ball shows only as a thin rim of red and green, where its bent rays meet the side walls; inside it the white floor, back wall and ceiling look, flat, as the room around it does. 1 of 6, as before: the middle panel is still flat, and at the ball's right edge it shows 0.7216. The ball shows what it bends in the light, from Step 18 on.

## Step 18 · ReSTIR, as App A's, with the reservoir in two halves {think sim=18}

`check.comp`: the left panel shows the light that bounced once, found by ReSTIR exactly as App A's right panel finds
it, Steps 12 to 14, with the reservoir stored in two halves. Pixel (60, 100) looks at the back wall; in frame 0 its
bounce lands on the green wall, and this is what pass 0 stores:

```
glm::vec3 p{-0.9745f, 1.3970f, -1.f}, n{0.f, 0.f, 1.f};              // pixel (60, 100)'s point, on the back wall
glm::vec3 s{1.f, 1.0430f, 0.6361f};                                  // its bounce landed on the green wall: side 4
glm::vec3 L{0.0387f, 0.1606f, 0.0362f};                              // the light leaving s: one lamp point, one shadow ray
float target = Luminance(L) * glm::dot(n, glm::normalize(s - p));    // 0.0794
float weightSum = Luminance(L) * kPi;                                // 0.395
PathTracing::GpuReservoir header{4u, weightSum, 1u, weightSum / (1.f * target)};   // the side, the sum, the count, W: 4.97
uint32_t index = 100u * 256u + 60u;                                  // 25660: the same place in the headers and the sample points
```

**The contract.** `Store`, given an index and a reservoir, writes its header and its sample point at the same index of
their two buffers, and a combine reads both. The two passes are App A's of Steps 12 to 14; the left panel shows `Put` of
this frame's estimate.

**The side of the room is the header's sample.** A bounce that lands on side k keeps k with its point, so the CPU,
reading only the headers, can ask whether every kept point lies on a side (Step 20).

**One estimate of the light leaving a point, shared.** The difference panel will show where ReSTIR and the reference
disagree. If they found the light at a bounce's point in different ways, the panel would show that difference too; with
one function for both, `Bounced`, only the reuse differs. It takes one point on the lamp and one shadow ray: `albedo /
pi x kLe x cos x cos' / d^2` times the lamp's area, black when either cosine is not above 0 or the point is hidden. That
is unbiased, and it is enough: MIS was App A's.

**Times 3.** `Put` multiplies by `kShown`, since the bounced light alone is dim.

@byhand
Q: The side stored one too high?
A: The green wall's points are stored as 5, which is not a side. Measured on the finished app: tile 2 red, and "Tile 2: every reservoir's point lies on a side of the room" fails (Step 6, run b09, 5 of 6).
Q: `W` without its guard, the sum over count x target even when nothing was kept?
A: A bounce that met nothing leaves a sum of 0 and a target of 0: 0 / 0, NaN. Tile 0 red, and the middle of the difference panel 0.1528 where 0.5036 is right (run b08, 4 of 6).
Q: The stored count not cut to 20?
A: Tile 3 red, and the middle of the difference panel 1.0000, every block cut to white (run b04, 4 of 6).
Q: The combine's count not summed?
A: ReSTIR's panel is black, and the difference panel shows the reference alone, taken from grey: 0.1511 (run b03, 5 of 6).

**Also required.** `Combine` reads the header and the sample point of the same index. The sky and the lamp store an
empty reservoir, at part 0 in pass 0 and at this frame's part in pass 1. No run here changed them, so they are checked
only by reading.

**Write** in `check.comp`:

- the README's `Header` and `SamplePoint` and their buffers, bindings 2 and 3;
- `kCap` and `kRadius`;
- App A's functions as they are, but `Bounced` as above, `Reservoir` with a `uint` `surface`, which `Offer` keeps
  too, and `Combine` given a header and a sample point;
- `Store`;
- `TargetOf`, a stored reservoir's target here, 0 when its `W` is not above 0;
- and in `main` the two passes, with `Put` of the estimate in the left panel in place of the flat colour.

@details Need a reminder? Two buffers, one index
The header at index i and the sample point at index i are one reservoir. Part k of either buffer starts at
`k x pixels`, so a pixel's reservoir in part k is at `k x pixels + y x size + x` in both.
@end

@nudge
Which of `Reservoir`'s numbers go into the header, and which into the sample point? Where does the target kept go?

@nudge
A bounce's custom index is 0 to 4 when it lands on the room. What does pass 0 do with a bounce that meets the lamp,
5?

@mine

@seen The left panel shows the light that bounced, grainy, the room upside down inside the ball; the middle panel is still flat, the right grey. 1 of 6: the checks read the middle and right panels.

## Step 19 · The reference, and the difference {think sim=19}

`check.comp`: the middle panel becomes the reference, the right panel the difference.

**The maths, whole.** The reference is many plain bounces, averaged. Each bounce is cosine-weighted, so its light at the
pixel is `albedo x L`: the BRDF's `albedo / pi` and the cosine cancel the pdf `cos / pi`, as Step 12 worked out. `L` is
Step 18's `Bounced` at the point where the bounce lands; a bounce that meets no side brings nothing, and still counts.
In pass 0 each pixel traces `samples` bounces, 8, and adds their light and their number to its running sum; pass 1 shows
the sum over the number, the mean over every frame so far.

Compare means, not pictures. One ReSTIR frame is noisy, and a single pixel's difference from the reference is mostly
that noise. A bias is what stays when the noise is averaged away, as Lesson 149 averaged renders
([Lesson 149](lesson:149#step-3), Step 3). So ReSTIR's estimates are summed over the frames too, one a frame, and the
difference is of the two means.

A block at a time, in shared memory. Each 8 by 8 group is one block. Every invocation writes its two means into two
arrays of 64 shared by its group, waits at `barrier()`, then sums all 64: every pixel of the block shows the block's
difference. A shared array and the [[barrier]] that makes the group's writes visible to it are
[Lesson 57](lesson:57#step-3)'s (Steps 1 and 3 there). GLSL allows a compute shader's `barrier()` only where every
invocation of the group reaches it. Pass 1's branches for the sky and for a point both fall through to it, and Step
16's test of the height keeps every group whole.

Grey where they agree: the right panel shows `0.5 + kDiff x kShown x (ReSTIR's mean - the reference's)`, `kDiff` 4,
each the block's sum over 64, clamped and written with `imageStore`. ReSTIR brighter shows lighter, darker shows
darker. "ReSTIR agrees with the reference" reads the mean of the middle of this panel.

Pixel (60, 100) again:

```
glm::vec3 sum{0.2973f, 0.1245f, 0.0989f};                    // pixel (60, 100), frame 0: 8 bounces, each albedo x L; 6 met a side
glm::vec3 mean0 = sum / 8.f;                                 // (0.0372, 0.0156, 0.0124): the two that met nothing count too
glm::vec3 mean31{0.0475f, 0.0239f, 0.0144f};                 // after 32 frames: the running sum over its 256 bounces
glm::vec3 shown = glm::pow(glm::clamp(3.f * mean31, 0.f, 1.f), glm::vec3{1.f / 2.2f});   // Put: times 3, clamped, the power
long red = std::lround(shown.r * 255.f);                     // 105: the capture's pixel (316, 100) is 105 77 61
float grey = 0.5f + 4.f * 3.f * 0.002f;                      // 0.524: a block whose ReSTIR mean is 0.002 above the reference's
```

@question 256 0
**The reference's price.** How many bounces has each pixel's reference averaged after the 32 frames the checks run?
@hint
`--samples` a frame.
@worked
`8 x 32 = 256`, against ReSTIR's 32, one a frame.
@end

@question 0.036 0.0005
**One bounce.** A pixel on a white wall, albedo 0.72, traces a bounce whose point sends back 0.05. What does that
bounce add to the pixel's sum, in each channel?
@hint
The cosine and the pdf have cancelled already.
@worked
`0.72 x 0.05 = 0.036`.
@end

@question 0.476 0.0005
**A dark block.** In one block ReSTIR's mean is 0.002 below the reference's. What grey does the block show?
@hint
`0.5 + 4 x 3 x` the difference.
@worked
`0.5 + 12 x (-0.002) = 0.476`: below the check's range, which starts at 0.486, if the whole region were like it.
@end

@question 0.00133 0.00001
**What the check lets through.** "ReSTIR agrees with the reference" passes from 0.486 to 0.516. How far above the
reference's mean may ReSTIR's be, over the region, and still pass?
@hint
Take the grey from the upper end, and undo the 12.
@worked
`(0.516 - 0.5) / 12 = 0.00133`. Ten seeds of the right app
stayed between 0.4926 and 0.5046 (Step 6), and without the Jacobian the panel came out 0.4800.
@end

**Write** in `check.comp`:

- the README's `Sums` and its buffer, binding 5;
- two shared arrays of 64 `vec3`, `blockRestir` and `blockExact`;
- `kDiff`;
- in pass 0, after the store, the reference's bounces and its running sum;
- in pass 1, for a point, ReSTIR's running sum, the two means, and `Put` of the reference's in the middle panel;
- after both branches, the two arrays at `gl_LocalInvocationIndex`, `barrier()`, the two sums, and the right panel.

Its edge cases:

- on frame 0 a running sum starts from nothing, since the buffer holds whatever was there;
- a bounce that meets the lamp or nothing adds no light and is still in the number;
- the sky's and the lamp's pixels are in the blocks too, with 0 for both means, and reach `barrier()`;
- the reference's bounces are drawn after the two `u`s of temporal reuse, in the README's order.

@byhand
Q: The reference's bounces not multiplied by the albedo here?
A: On a white wall the reference comes out 1 / 0.72 = 1.39 times too bright, and ReSTIR looks too dark beside it. Measured: the difference panel 0.2468, and three checks fail (Step 6, run b07, 3 of 6).
Q: The reference showing this frame's 8 bounces alone, not the running sum?
A: It spreads by 0.0800 where 0.0431 is right, and "The reference is smooth" fails (run b06, 5 of 6).
Q: ReSTIR's estimates not summed over the frames, the difference taken from this frame's alone?
A: One frame's noise would hide a bias the check must see. Not measured; checked only by reading.
Q: The sky's pixels returning before `barrier()`?
A: Not every invocation of their groups would reach it, which GLSL does not allow: what the other invocations then read is not defined. Not measured; checked only by reading.

@nudge
Lesson 57's App A blurred a tile through shared memory: write, `barrier()`, read. Which invocations of a group must
write before any reads?

@nudge
Which two numbers does a running sum need, so that its mean can be shown at any frame?

@mine

@seen The middle panel is the reference, smooth, 0.0431 on the back wall; the right panel is grey with a light mottle, its middle 0.5036; the ball's edge 0.4379. 3 of 6: "The reference is smooth" and "The glass bends the camera's rays" pass, and "ReSTIR agrees with the reference" now for real. The three tile checks read the difference panel's mottle (`renders/stepregions.out`) until Step 20 draws the tiles.

## Step 20 · The reservoirs read back, and Lesson 149's five rules {think sim=20}

`ReferenceCheck.cpp` and `check.comp`. At the start of every frame from frame 1 on, the app reads back the headers
that last frame stored, all 65,536. It gives them to Lesson 149's `ValidateReservoirs`
([Lesson 149](lesson:149#step-8), Step 8 there) with the five sides and the cap of 20. Five tiles along the bottom of
the difference panel show its five rules. Four headers made by hand, two of them wrong; the part that the 32nd
frame checks; and the tile that one of the checks' pixels lies in:

```
std::array<PathTracing::GpuReservoir, 4> headers{{{2u, 1.5f, 20u, 0.4f},    // healthy: the back wall, a count at the cap
                                                  {5u, 1.f, 3u, 0.2f},      // a side of 5 with a W above 0: not a side
                                                  {0u, 0.f, 21u, 0.f},      // a count above the cap
                                                  {1u, 0.f, 1u, 0.f}}};     // healthy: a bounce that brought nothing
PathTracing::ReservoirHealth health = PathTracing::ValidateReservoirs(headers, 5u, 20u);   // 2 bad of 4: rules 2 and 3
uint32_t part = 1u + (31u - 1u) % 2u;                        // 1: frame 31 checks the part that frame 30 wrote
int tile = (596 - 512 - 8) / 32;                             // 2: the check's pixel (596, 236) lies in rule 2's tile
```

**The contract.** From frame 1 on, `CheckReservoirs` gives the headers that last frame stored to `ValidateReservoirs`
and puts its five counts into the push's `problems`, with `checked` 1. `check.comp` shows count k as tile k.

**The five rules, as the function counts them,** in `ReservoirHealth`'s order:

- `notFinite`, `W` or the sum not finite;
- `negative`, either below 0;
- `lightOutOfRange`, `W` above 0 with a light index not below the count given, here a side not below 5;
- `countOverCap`, a count above the cap given;
- `weightWithoutCount`, `W` above 0 with a count of 0.

**What the CPU may read, and when.** The framework waited on last frame's fence before this frame began, so last frame's
work is done. A fence makes the work complete, not its writes visible to the host. A barrier at the end of each frame,
from the compute shader's storage writes to `VK_PIPELINE_STAGE_2_HOST_BIT` with `VK_ACCESS_2_HOST_READ_BIT`, does that
([Lesson 16](lesson:16#step-4), Step 4). `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) makes memory that is
not coherent show the device's writes. The headers to check are the part `1 + (frame - 1) % 2` of the mapped buffer,
from `MappedData()`.

**Tiles the checks can read.** A count is not in the picture; a tile is. Tile k is the README's 24 by 24 square at `(8 +
32k, 224)` of the right panel, in place of the difference: grey while `checked` is 0, green when rule k's count is 0,
red otherwise. The tiles show frame f - 1's reservoirs in frame f's picture, and the checks read one pixel at the middle
of tiles 0, 2 and 3.

@byhand
Q: Part 0 checked, not the part last frame's results went to?
A: Part 0 holds pass 0's reservoirs, whose counts reach 21, a capped history and the fresh bounce. Tile 3 is red, and "Tile 3: no reservoir counts more than 20 candidates" fails (Step 6, run b12, 5 of 6).
Q: The part this frame will write, `1 + frame % 2`?
A: It holds frame f - 2's results, which are as healthy as frame f - 1's: every tile green, 6 of 6 (run b13). The tiles check the wrong frame, and no picture can tell. Checked only by reading.
Q: `ValidateReservoirs` given 4, the last side's index?
A: Every point on the green wall, side 4, is "not a side": tile 2 red (run b10, 5 of 6).
Q: A cap of 19?
A: Every stored count of 20 is above it: tile 3 red (run b11, 5 of 6).
Q: No barrier from the shader's writes to the host's reads?
A: Every check passed, and the layer, 1.4.357 with the framework's settings, said nothing (run b14, 6 of 6). The framework waits on every frame's fence, so the work is done before the read. Why lavapipe shows the writes without the barrier was not measured; it is a CPU device whose memory is the host's own, the likely reason. The barrier is Vulkan's rule for a host read of a device's writes. Checked only by reading.

**Also required.** `Invalidate` before the read, its failure returned. Nothing checked on frame 0, when nothing has been
written. Each count goes into the push as a `uint32_t`, at most `UINT32_MAX`. The tiles' place, size and three colours,
the README's: the checks read one pixel of each, against the green. No run here changed them, so they are checked only
by reading.

**Write** in `ReferenceCheck.hpp`: `kCap`, a static `uint32_t` of 20, and `CheckReservoirs`, given the frame's index and
the push to fill. In `ReferenceCheck.cpp`: include `PathTracing/ReservoirValidation.hpp`; `CheckReservoirs`, which also
logs the README's line; its call, after the push is made, and the barrier in `ExecuteIteration`. In `check.comp`, after
the difference: the tiles.

@details Need a reminder? A span over part of a mapped buffer
`std::span<const T>(pointer, count)` names `count` values starting at `pointer`; it copies nothing. Adding to a
pointer to `T` steps by whole `T`s: `first + part * pixels` is `part x pixels` reservoirs on, not that many bytes.
@end

@nudge
The README's log line names the frame whose results were checked. In frame 31, which frame is that, and which part holds
it?

@nudge
On frame 0, what would the headers hold if they were read?

@mine

@seen All five stages pass, 6 of 6: App B is done, and with it both apps. The five tiles are green. The 32nd frame, index 31, checks frame 30's results, so the last line the README has the app log is `frame 30: 65536 reservoirs checked, 0 bad`; run b18 in `renders/appvariants.out`, which stops at stage 4, shows that line as the app prints it.

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 150
```

**Done when** all five stages pass for both apps: App A 8 of 8, App B 6 of 6. Each step's What you see now comes from
`RunApps` run here, on lavapipe, with the course's [[reference]] framework in place of yours. Every picture check is a
range that held for 10 seeds (Step 6); another GPU's arithmetic should stay inside them, but no run here used another
GPU.

@box At work
ReSTIR GI, the 2021 paper that brought reservoirs to indirect light, keeps exactly this: a sample point and the light
leaving it, reused in time and in space, with the Jacobian for every reconnection. It goes further where this lesson
stops. The points are anywhere in the scene, and the paths may bounce again. Neighbours are judged by depth and normal,
as both apps' plane test does. The combines are weighed to stay unbiased where a neighbour's point cannot be seen from
here, which App B's room, empty but for the lamp, seldom asks. Checking against a reference, as App B
does, is how such a renderer is trusted: the picture can look right and still be biased. Lesson 151's denoiser takes
over where reuse leaves noise.
@end

# Where this shows up next

- [Lesson 151](lesson:151) is the denoiser pass.
