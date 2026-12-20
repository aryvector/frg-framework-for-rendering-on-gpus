lesson: 146
title: ReSTIR for direct light
emoji: 🔦
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 145, about ten minutes. A colleague's light picker never chooses the two dimmest of four lights.
Before you open a hint, say what the sum of the powers is when the second light is offered.

@fixit 145a

# Before you start

@outcome
Many lights, few shadow rays. A floor and a box lit by 32 point lights, four shadow rays a pixel. Four ways to choose
where each goes: uniformly, by power, and by Lesson 145's reservoir over 8 or 32 cheap candidates. Each
candidate is weighed by its **unshadowed contribution**, the light it would give with nothing in the way. Choosing by
that, and tracing a shadow ray only to the light kept, is the first half of **ReSTIR**. Measured first in plain Vulkan:
RIS with 32 candidates came out 3.3 times closer to the exact picture than uniform choice, for the same shadow rays.
Then two apps of yours, checked by `RunApps`. App A lights a floor and four balls with 1,024 lights, uniform choice on
the left and a reservoir on the right. App B stores a reservoir a pixel, draws it as a heat-map, and checks every one
on the CPU.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many lights, four shadow rays {background}

This part measures the idea with a program in plain Vulkan (not in your copy; what it printed is in
`renders/make.out`), before your two apps take it to a thousand lights. The floor is matte, albedo 0.5. The box, from
x -0.5 to 0.5, y 0.25 to 0.55 and z -0.35 to 0.35, is held above it. The camera sees its top, and its shadow falls
beside it. 32 point lights, of power 0.09 to 1.40, hang between 1.2 and 2.5 above the floor. A light's
**contribution** to a floor point, if nothing is in the way, is

```
c_k = (albedo / pi) x I_k x cos(theta) / d^2
```

a few multiplications: `I_k` is the light's intensity, `d` the distance to it, and `theta` the angle between the
floor's normal and the way to the light. Whether something is in the way, `V`, takes a **shadow ray**: a ray query, the
expensive part. Every pixel's value is the sum of `c_k x V_k` over all 32; the CPU works it out exactly, testing each
light against the box itself. Each pixel here may trace four shadow rays, so each picks four lights, and the question is
which. Part 1's shader answers it four ways, one band of the picture each:

@figure bands

## Step 2 · Choosing by contribution {background}

Uniform choice wastes most rays on lights that give a point little. Choosing by power is better, but power is the same
everywhere: a bright light far off to the side gives less than a dim one overhead. The best choice would be in
proportion to `c_k` itself at this point, but drawing exactly that needs all 32 `c_k` added up and searched, every
sample. Lesson 145's **resampled importance sampling**, RIS ([Lesson 145](lesson:145#step-2), Step 2), gets close for
less:

- Draw `M` candidate lights the easy way, here uniformly: each light with the chance `p = 1/32`.
- Offer each candidate `x` to a reservoir with the weight `p_hat(x) / p(x)`. The **target** `p_hat` is what you would
  like to draw by, here `c_k`. The reservoir keeps one candidate, `y`, with a chance in proportion to its weight.
- Trace the one shadow ray to `y`, and count its contribution times `W = (sum of the weights) / (M x p_hat(y))`.

@figure pixel

The target leaves out the one thing that matters most in a shadow: whether the light is hidden. That keeps it cheap,
and it is also why RIS cannot be perfect. At the point in the figure, pixel (38, 95) of each band, inside the shadow
beside the box, the light with the largest `c_k` is behind the box. That is arithmetic, worked out by a script from
Part 1's 32 lights and the box, not a run. The pixel is the floor at x = 38.5 / 64 x 2 - 1 = 0.203 and
z = 95.5 / 128 x 2 - 1 = 0.492, as the program maps it.

## Step 3 · Measured: the four bands {background}

Part 1's shader, 256 by 128, four shadow rays a pixel, then 64. Measured:

- each band's mean and spread, taken as `RunApps` takes a check's (brightness, its mean and standard deviation);
- each band against the exact values, root mean square;
- the box's top and the shadow beside it.

@terminal renders/make.out 1-19

@image 146-given.png,146-unshadowed.png Left: as written. Right: the shadow ray left out, every light counted as seen. Bands A to D, left to right; the box's top in the middle of each, its shadow beside it.

All four bands averaged the exact 0.2586 to within 0.0015. Off the exact values, a pixel at a time: uniform 0.1943, by
power 0.1343, RIS of 8 0.0877, RIS of 32 0.0586. The last is 3.3 times closer than uniform and 2.3 times closer than
power, for the same four shadow rays. Part of every band's spread is not noise: the exact values alone spread by
0.0768 across a band, the real fall-off of light. At 64 shadow rays the bands came out 0.0533, 0.0347, 0.0216 and
0.0150 off: the order holds. The validation layer, 1.4.357, on the course's GPU (lavapipe: llvmpipe, a software GPU,
Vulkan 1.4.318), reported no error in any run; the measuring program's messenger hears errors only.

Another correct shader would draw other random numbers, so a check of a noisy picture is a range that must hold for
any of them. The Deeper box below measures that on Part 1's shader, Step 6 on your two apps.

@details Deeper: Part 1's values over 200 other streams, and rounding to 8 bits
The same program measured how far ten values [[move]] when only the random numbers change, each against a trial range
a check of it could be given:

- 100 other seeds of Lesson 139's PCG;
- 100 streams of another generator;
- the reference's own picture with every pixel rounded down and then up to its 8 bits, since the specification lets a
  GPU return either of the two nearest values.

Every run is in `renders/streams.out`:

@terminal renders/streams.out 208-212

@terminal renders/streams.out 337-347

Each line of the second block is one value over the 200 streams: the range it allows, the range the streams' values
covered, and their mean and standard deviation. Then comes how many standard deviations the nearer end of the range is
from that mean. It is given first as measured, then with the mean [[moved]] as far as rounding every pixel down, or
up, [[moved]] it. Once
rounding is counted, every range's nearer end was more than 6.5 standard deviations away, in either set of 100 alone and
in both. Band A's mean averaged 0.2540 over the 200 streams, below the exact 0.2586: a uniform sample counts 32 times
one light, and the few pixels whose four samples average above 1 are stored as 1. Band C's mean [[moved]] over the 200
streams with a standard deviation of 0.0010, and rounding alone [[moved]] it by 0.002.
@end

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 20-54

| The change | What it shows |
|---|---|
| W without M | bands C and D 0.9630 and 0.9927, white where they should be 0.26 |
| candidates weighed by p_hat alone, not p_hat / p | bands C and D 0.0081, 32 times too dark |
| the weight added after the keep test | bands C and D 0.2636 and 0.2621, 2% and 1% too bright |
| no shadow ray | every band about 0.30, the 0.3021 with no shadows; the shadow 0.28 |
| power sampling not normalised | band B 0.0170, 15 times too dark |

- **W without M** and **the weight added after the test** are Lesson 145's mistakes, here in GLSL. The second is small:
  2%, 0.005 in band C, and one render at 4 samples a pixel cannot catch it (the Deeper box below).
- **`p_hat` alone**: the candidates came from `p = 1/32`, and leaving it out makes every weight, and `W`, 32 times too
  small.
- **Power not normalised**: dividing by `I_k` instead of `I_k / 15.13`, the light's probability, leaves the band 15.13
  times too dark.

@details Deeper: why one render does not catch the weight added after the test
Band C's spread, 0.1180, over the square root of 8,192 pixels is 0.0013. Measured over 200 streams, band C's mean
[[moved]] with a standard deviation of 0.0010. Rounding to 8 bits alone may [[move]] it by 0.002 (Step 3). Over 100
streams of the reference's generator, band C's mean with the mistake came out 0.2608 to 0.2658, against 0.2561 to
0.2614 without it (`renders/streams.out`). A range that allows for every correct stream and either rounding lets the
mistake through; App A's run a08 shows it again (Step 7).

The bias is not even across a band: in one window, band D's right 16 columns, rows 24 to 93, it is about 0.008. More
samples would catch it there. In that window, at 256 samples a pixel, every correct render came out 0.2146 to 0.2193
and every render with the mistake 0.2225 to 0.2271, whichever way the pixels were rounded. At 4 samples the two overlap
once either rounding is allowed, 0.2125 to 0.2226 against 0.2203 to 0.2318 (`renders/windows.out`). Lesson 145's
engine test "Each candidate is kept in proportion to its weight" catches the mistake exactly, on the CPU; Lesson 149
measures a bias like it over several renders.
@end

## Step 5 · Two apps: a thousand lights, and a reservoir debug view {background}

Steps 1 to 4 measured 32 lights over one floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take the idea to a thousand lights and look inside the reservoirs. Both are 512 by 256 and trace with ray
queries from a compute shader ([Lesson 126](lesson:126#step-1), Step 1).

**App A, a thousand lights.** A grey floor and four white balls under 1,024 coloured point lights, seen at a slant,
drawn twice side by side, 4 shadow rays a pixel in each half. On the **left** each shadow ray goes to **one light
chosen uniformly**, as [Lesson 140](lesson:140#step-18)'s App B chose a lamp (Step 18 there): next event estimation. On
the **right** it goes to the one light a **reservoir** kept from 32 candidates: Step 2's RIS, with
[Lesson 145](lesson:145#step-8)'s `UpdateReservoir` and `FinalizeReservoir` (Steps 8 and 9 there) ported to GLSL.

@figure ris

**App B, a reservoir debug [[view]].** A floor and three low blocks under 64 lamps, 40 lit at a time, seen from
straight above. The left half **stores** one reservoir a pixel in a buffer, in the form of Lesson 145's `GpuReservoir`
([Lesson 145](lesson:145#step-11), Step 11), and lights the floor through it. The right half draws the same buffer as
a heat-map. The lamps change every frame in a table of recycled slots (Step 16), and the app checks every stored
reservoir on the CPU, with seven tiles for the verdicts (Step 18).

@figure passes

@image 146-reference-a.png,146-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A, and App B after 4 frames.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app was built once against the course's [[reference]] framework and run as `RunApps` runs it, with the
seeds 1 to 20 and with its default, 146. Each region check is read as `RunApps` reads it, and every picture check
is counted as stage 5 counts it. Every run is in `renders/seeds.out`, each value with its check's range:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 44-46

Over the 21 runs every check of each app passed, 6 of 6 and 13 of 13. The nearest any value came to an end of its
range:

- App A's floor beyond the lights, 0.1218 against at least 0.10 (seed 12);
- App B's floor lit through `W`, 0.1752 against at least 0.13 (seed 4).

@details Deeper: every region over the 21 seeds
| App | The region (its check) | Lowest | Highest | Its range |
|---|---|---|---|---|
| A | the right floor's grain | 0.0877 | 0.1097 | at most 0.14 |
| A | the left floor's grain | 0.2193 | 0.2295 | at least 0.17 |
| A | the right floor | 0.3946 | 0.4090 | 0.36 to 0.45 |
| A | the left floor | 0.3206 | 0.3577 | 0.28 to 0.42 |
| A | the floor beyond the lights | 0.1218 | 0.1289 | 0.10 to 0.16 |
| A | the floor in front of the biggest ball | 0.2643 | 0.3219 | at most 0.40 |
| B | the heat-map round fixture 45 | 0.5400 | 0.6199 | 0.45 to 0.8 |
| B | the heat-map between the lamps | 0.1572 | 0.1761 | 0.10 to 0.25 |
| B | the floor lit through `W` | 0.1752 | 0.1832 | 0.13 to 0.24 |
| B | the strip under row 2 | 0.0207 | 0.0233 | at most 0.08 |
| B | the strip under row 5 | 0.2589 | 0.2695 | 0.18 to 0.36 |
@end

The left floor's range is low and wide: a light chosen uniformly counts 1,024 times its contribution, and a pixel
whose few samples add up past 1 is stored as 1, so light is lost. App A's option `--samples` shows it
(`renders/samples.out`):

@terminal renders/samples.out 1-3

With 64 and 256 shadow rays the left floor averages 0.4086 and 0.4022, as the right does, 0.4027 and 0.4050; at 4 the
right still averages 0.4009, the left 0.3473.

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; `renders/appvariants.out`
holds what each run printed: every region check's value, how many pixels differ from the reference's capture, and App
B's log lines about its reservoirs. The framework's messenger logs what the layer reports and lets the call go on. A
mistake stops `RunApps` at **stage 3** (the shader lacks an instruction the spec looks for) or at **stage 4** (the app
ends with an error, or the layer reported something). Or it fails some of **stage 5**'s checks of the picture: App A
has 6, App B 13 (five regions, one pixel and the seven tiles).

One run, a01, App A with no reservoir on the right either:

@terminal renders/appvariants.out 24-41

Four mistakes pass every check, each for a reason said where its code is written (Steps 12, 13 and 18). One of them,
`W` without its guard, is caught only by App B's own checks of the buffer:

@image 146-b04-no-guard.png App B with the guard of `FinalizeReservoir` left out (run b04): the picture is the same as the reference's but for tile 0, red (`renders/b04-piccmp.out`: 676 pixels differ, all in tile 0's 26 by 26). 17,549 of the last frame's reservoirs fail the checks, the first with a NaN, 0 / 0 where no lamp reaches.

Vulkan 1.4.357 does not promise what a shader does with that NaN. Without the execution mode
`SignedZeroInfNanPreserve`, which these shaders do not declare, a shader's arithmetic may be compiled as if no value
were ever a NaN. So another GPU may draw something else.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (146), or an older one the apps use. A run named a..
changes App A, b.. App B. Four runs pass every check: a08, a09, a14 and b17. a15 stops at stage 3; b07, b08 and b16 at
stage 4. In b04, b05 and b09 to b15 App B's checks of its reservoirs turn a tile red; every other run fails checks of
the picture's regions.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 146 | no reservoir on the right either: one light chosen uniformly a shadow ray | stage 5, 4 of 6 | the right floor's grain 0.2185 |
| a02 | 146 | the reservoir on the left too | stage 5, 5 of 6 | the left floor's grain 0.0915 |
| a03 | 146 | the target the light's brightness alone, without `cos(theta) / d^2` | stage 5, 5 of 6 | the right floor's grain 0.1901 |
| a04 | 146 | the sample the target times `W`, not the contribution times `W` | stage 5, 3 of 6 | the right floor white, 1.0000 |
| a05 | 145 | `W` without the count | stage 5, 2 of 6 | the right floor 0.7921 |
| a06 | 145 | each candidate weighed by its target alone, not over its chance | stage 5, 4 of 6 | the right half black, 0.0000 |
| a07 | 145 | the keep test reversed: kept when `u x sum` is above the weight | stage 5, 3 of 6 | the right floor 0.5578 |
| a08 | 145 | the weight added to the sum after the keep test | passes, 6 of 6 | the right floor 0.3969 against 0.4009 |
| a09 | 145 | `W` without the guard: 0 / 0 when nothing was kept | passes, 6 of 6 | the picture the same, pixel for pixel |
| a10 | 140 | the light chosen uniformly not divided by its chance | stage 5, 4 of 6 | the left half black, 0.0001 |
| a11 | 140 | the contribution without `cos(theta)` | stage 5, 3 of 6 | the floor beyond the lights 0.2912 |
| a12 | 140 | `d` where `d^2` belongs | stage 5, 2 of 6 | the floor beyond the lights 0.3725 |
| a13 | 140 | no shadow ray | stage 5, 5 of 6 | the floor in front of the biggest ball 0.5560 |
| a14 | 140 | the shadow ray run on past the light, to 100 | passes, 6 of 6 | the picture the same, pixel for pixel |
| a15 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is run to its end" |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 146 | the target the lamp's brightness alone, without `cos(theta) / d^2` and the falloff | stage 5, 8 of 13 | the heat-map white, 1.0000, round fixture 45 and between the lamps |
| b02 | 146 | each candidate weighed by its target alone, not over its chance | stage 5, 9 of 13 | round fixture 45 0.0267; the floor 0.0222 |
| b03 | 146 | `W` without the count | stage 5, 10 of 13 | the floor 0.9045 |
| b04 | 146 | `W` without the guard | stage 5, 12 of 13 | tile 0 red: 17,549 reservoirs fail, the first a NaN |
| b05 | 41 | the list taken as slots 0 to 39 | stage 5, 9 of 13 | under row 5 0.0340, under row 2 0.2240; tile 0 red |
| b06 | 41 | a lamp put out keeps its slot, and stays in the list | stage 5, 11 of 13 | under row 2 0.2235 |
| b07 | 41 | no `EndFrame` | stage 4 | "the lamp table is full: no slot for lamp 48" |
| b08 | 41 | a table of 40 slots | stage 4 | "the lamp table is full: no slot for lamp 40" |
| b09 | 149 | the checks without `std::isfinite` | stage 5, 12 of 13 | tile 1 red |
| b10 | 149 | the checks without the test below 0 | stage 5, 12 of 13 | tile 2 red |
| b11 | 149 | the lamp tested even when `W` is 0 | stage 5, 12 of 13 | tile 6 red |
| b12 | 149 | the lamp tested only as a slot of the table | stage 5, 12 of 13 | tile 3 red |
| b13 | 149 | the checks without the count's cap | stage 5, 12 of 13 | tile 4 red |
| b14 | 149 | the checks without a `W` with no count | stage 5, 12 of 13 | tile 5 red |
| b15 | 149 | the last frame's reservoirs checked after this frame's lamps change | stage 5, 12 of 13 | tile 0 red: 11,676 fail |
| b16 | 146 | no barrier between the two passes | stage 4 | `WRITE_AFTER_WRITE` hazards, 8 |
| b17 | 149 | no host read barrier before the CPU reads the reservoirs | passes, 13 of 13 | nothing from the layer |
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/146a/Source/` (new) | `main.cpp`, `ThousandLights.hpp`, `ThousandLights.cpp`, `Shaders/lights.comp` | 9 to 13 |
| `Apps/146b/Source/` (new) | `main.cpp`, `ReservoirDebug.hpp`, `ReservoirDebug.cpp`, `Shaders/reservoirs.comp` | 14 to 18 |

Given:

- each app's `README.md`, the whole assignment: what it draws, its options, its checks, its shader's first lines,
  every constant and struct, App A's light formula, App B's lamps and six reservoirs made wrong on purpose;
- `expected.spec`, the checks.

The README's numbers are the contract between the shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both draw their random numbers with
[Lesson 139](lesson:139)'s PCG, ported to GLSL. App A also uses [Lesson 145](lesson:145)'s reservoir and
[Lesson 140](lesson:140)'s next event estimation: a light's contribution, a shadow ray, and a sample divided by the
chance of the light it chose. App B uses:

- [Lesson 41](lesson:41)'s slots in a table, handed out and taken back by `BindlessIndexAllocator`;
- the checks of a reservoir that [Lesson 149](lesson:149) will write into the engine as `ValidateReservoirs`, here
  written by hand in the app.

`RunApps.bat 146` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 146a` runs only App A. Run `RunApps.bat 146a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {quick sim=9}

App A's first form runs:

- three options of its own;
- a device that can build acceleration structures and ask ray queries;
- a frame that clears the whole target to a dark grey until Step 11 draws.

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // a dark grey, until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
uint32_t samples = 4u, candidates = 32u, seed = 146u;                      // --samples, --candidates and --seed
uint32_t targets = samples * candidates;                                   // 128: lights a right-half pixel weighs
```

**The contract.** The constructor declares the options `samples` (4), `candidates` (32) and `seed` (146); `Setup` runs
one step, `"device"`. Each frame clears `whole` of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

The options are the README's table:

- the samples, the shadow rays a pixel in each half;
- the candidates, the lights a reservoir weighs for each of those rays (Step 13);
- the seed, mixed into every pixel's random numbers.

`AddOption` names an option without its dashes, gives it a line of help and the variable it is read into. The
framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17).

The device is the one Lesson 140's App A made ([Lesson 140](lesson:140#step-9), Step 9):

- a `DeviceFeatureSet` with `ComputeOperations()`;
- the extensions `VK_KHR_acceleration_structure`, `VK_KHR_ray_query` and `VK_KHR_deferred_host_operations`, which the
  first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.

Drawing, on by default, stays asked for: Step 11's blit needs a queue that can draw.
`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs the step; a device that cannot be made comes back from
`Setup` as an error, and the run ends with code 1 ([Lesson 37](lesson:37#step-21), Step 21).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::ThousandLights`, final, in `Source/ThousandLights.hpp` and
`Source/ThousandLights.cpp`, `main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of
`Source/`). The checks run with the defaults. Lesson 126 measured a device without
`rayQuery`: the layer reports the shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run
a19). No run here left a transition out, so they are checked only by reading.

**Write** `main.cpp`, `ThousandLights.hpp` and `ThousandLights.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source/Shaders/lights.comp`, which Step 11 writes.

## Step 10 · The scene, and a thousand lights {think sim=10}

`Setup` gains two steps. `"scene"` builds what the rays will meet: a floor and four balls in one top level. `"buffers"`
makes the 1,024 lights, as numbers the shader reads by index. `MakeLight(i)` is the README's formula; the first two
lights, and ball 2 as its transform takes the unit ball:

```
Light first = MakeLight(0u);       // at (0.0663, 1, 0), 0.0663 from the middle: hue 0, red; intensity (0.06, 0, 0)
float brightness = first.brightness;   // 0.012756: 0.2126 x 0.06, the intensity's luminance
Light second = MakeLight(1u);      // turned 137.5 degrees, 0.1148 out: at (-0.0847, 1.4529, 0.0776); (0, 0.06, 0.0175)
size_t bytes = sizeof(Light);      // 32: position and brightness fill the first 16, intensity and padding the second
glm::mat4 ball = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{1.2f, 0.35f, -0.5f}), glm::vec3{0.35f});  // ball 2
glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};    // (1.2, 0.7, -0.5): the unit ball's top, scaled, then moved
glm::vec4 foot = ball * glm::vec4{0.f, -1.f, 0.f, 1.f};  // (1.2, 0, -0.5): the ball stands on the floor
```

The lights hang on a sunflower spiral. Light i is `3 sqrt((i + 0.5) / 1024)` from the middle, turned from the last by
the golden angle, 2.39996 radians. So the square root spreads the 1,024 evenly over the disc of radius 3, and the
golden angle never lines them up in rows. Each light's colour is the hue of its angle, so the lights in one direction
share a colour and the floor under them takes it. A light's intensity is 0.06 times the colour, and its
**brightness** the intensity's luminance, `0.2126 r + 0.7152 g + 0.0722 b`. Step 13's target weighs lights by it.

**The contract.** `"scene"` builds one top level: the floor, `Common::MakePlane(12, 1)`, custom index 0, and ball i of
the README, `Common::MakeSphere(1, 48, 24)` scaled by its radius and [[moved]] to its centre, custom index i, 1 to 4.
`"buffers"` puts the 1,024 lights in a host buffer with storage usage, named `"lights"`, and logs
`1024 lights, B brightness in all`.

@details Deeper: building the meshes, as Lesson 140 did
Each mesh is built as Lesson 140's App A built its own ([Lesson 140](lesson:140#step-10), Step 10):

- its vertices and indices in two `HostBuffer`s with the build-input and device-address usages;
- a `TriangleMeshDesc` of their addresses and counts;
- `ValidateTriangles`, `DescribeTriangles` and `BuildBottomLevel`.

`MakeInstance` makes each record from a
transform, a custom index and a bottom level's address, and `BuildTopLevel` makes the scene. The custom index is how the
shader learns what a ray met: 0 the floor, i ball i, whose centre the shader keeps to find the normal. The lights are
points: not in the scene, so no camera ray meets one, and a shadow ray that reaches one meets nothing.
@end

@byhand
Q: Light 2: its hue, and its colour?
A: Hue 0.7639: its angle, 4.7999, as a share of a turn. The colour (0.5836, 0, 1), purple: 6 x 0.7639 = 4.5836, so red `|4.5836 - 3| - 1`, green `2 - |4.5836 - 2|` clamped to 0, blue `2 - |4.5836 - 4|` clamped to 1.
Q: The scale and the translation swapped, `glm::translate(glm::scale(one, radius), centre)`. Where is ball 2's top?
A: (0.42, 0.4725, -0.175): the centre is scaled by 0.35 too. A product acts on a point from the right, so the scale must be the right-hand matrix. No run here measured it.
Q: A `Light` of 28 bytes, the padding float left out?
A: In std430 a `vec3` starts on a multiple of 16 bytes, so the shader reads 32 bytes a light. It looks for light 1 at byte 32, 4 bytes past where its data starts at byte 28, and every light after it further off. A `static_assert` that a `Light` is 32 bytes stops the build first. No run here measured the picture.

**Also required.** `kLights` is 1,024. The four balls are the README's centres and radii, in its order; every region
check reads the floor where they put things, and the shadow in front of the biggest ball. A mesh `ValidateTriangles`
finds a problem in, or a record `MakeInstance` refuses, returns `InvalidArgument`; a failed build returns as it was. No
run here took those paths or changed the constants, so they are checked only by reading.

**Write** the steps `"scene"` and `"buffers"`, a private `BuildScene()` and `MakeBuffers()`, `kLights`, the struct
`Light`, `MakeLight` and the README's balls in an unnamed namespace, and the members `floor_`, `ball_`, `scene_` and
`lights_`.

@details Need a reminder? static_assert
`static_assert(condition, "message")` is checked while the program is compiled: if the condition is false the build
stops with the message. `static_assert(sizeof(int) == 4, "int is 4 bytes")` costs nothing when the program runs.
@end

@nudge
Read each product from the right. Which acts on the unit ball first, the scale or the [[move]]?

@nudge
Both meshes are built the same way. What can one lambda take, so that it serves both?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene and the lights are first used at Step 11.

## Step 11 · The picture, the pipeline, and what each camera ray meets {think sim=11}

Everything a frame needs, and `Source/Shaders/lights.comp` in its first form: each pixel's camera ray, and what it meets
drawn flat in its albedo. One pixel, (432, 200), in the right half, inside the region the checks read the right floor
by, worked on the CPU (the floor, y = 0, stands in for the query):

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1: one invocation a pixel
glm::vec2 screen = (glm::vec2{176.f, 200.f} + 0.5f) / 256.f * 2.f - 1.f;   // (0.3789, 0.5664): 432 mod 256 = 176
glm::vec3 eye{0.f, 4.2f, 4.6f};                                              // kEye
glm::vec3 forward = glm::normalize(glm::vec3{0.f} - eye);                    // (0, -0.6743, -0.7385): towards kLookAt
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));  // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                   // (0, 0.7385, -0.6743)
glm::vec3 view = glm::normalize(forward + screen.x * 0.68f * right - screen.y * 0.68f * up);  // (0.2338, -0.8698, -0.4344)
float t = -eye.y / view.y;                                                   // 4.8284: where the ray meets the floor
glm::vec3 p = eye + t * view;                                                // (1.1288, 0, 2.5025): the floor the pixel shows
```

`screen` runs from -1 to 1 across a half, from the pixel's x within its half, `x mod 256`: both halves are one
[[view]] of the scene. The ray leaves `kEye` along `forward` plus `screen` times `kTanHalf`, 0.68, the tangent of half
the angle of [[view]], along `right` and `up`; image rows count down, so `screen.y` is subtracted.
`DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up, and `ValidateDispatch`
([Lesson 55](lesson:55#step-11), Step 11) checks them against `QueryComputeLimits`, a problem returned as
`NotSupported`.

**The contract.** `"buffers"` first refuses a width that is not twice the height, and 0 samples or candidates, with
`InvalidArgument`, then makes the picture. A new step `"pipeline"` makes the set (the picture at binding 0, the top
level at 1, the lights at 2), the groups, logged, and the pipeline from `Shaders/lights.comp` with the 16 bytes of
`Push`. Each frame pushes its index, the seed, the samples and the candidates, dispatches, and blits the picture onto
the target.

The picture is the target's size, `R8G8B8A8_UNORM`, storage and transfer-source usage, written in `GENERAL`. A compute
shader writes through a storage image. With `--window` the target is a swapchain image, made with colour-attachment
and transfer usage but no storage usage ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes a picture of
the app's own, and a blit, `VK_FILTER_NEAREST`, puts it on the target pixel for pixel. `Push` is the README's block:
`frame`, `seed`, `samples`, `candidates`. The log line:
`64 x 32 groups of 8 x 8; 4 shadow rays a pixel; 32 candidates for each on the right`.

`lights.comp` starts with the README's first lines and constants. Its `Trace(o, d, tmax, out t)` is the one function
every ray of the app uses: a query from `o` along `d`, opaque, cull mask 0xFF, tMin 0, walked with
`rayQueryProceedEXT` until it returns false ([Lesson 126](lesson:126#step-11), Step 11). Nothing committed gives -1
and `t` = `tmax`, else the committed custom index and distance. `main` traces each pixel's camera ray to 100. Nothing
met is `kSky`; else a `Surface` of the point, its normal (+y on the floor, from `kBalls[hit - 1]`'s centre on a ball)
and its albedo (`kFloorAlbedo` or `kBallAlbedo`), stored flat for now, alpha 1.

@byhand
Q: Pixel (176, 200), in the left half?
A: The same ray: 176 mod 256 is 176, as 432 mod 256 is. Both halves show the same scene.
Q: `screen.y` added, not subtracted?
A: The ray of pixel (432, 200) leans up the picture. It reaches the floor's height only at (2.776, 0, -6.154), past the floor's far edge at z = -6. So the pixel shows the sky where it should show the floor at (1.1288, 0, 2.5025). The picture is upside down. No run here made the change.
Q: The target 500 by 250: how many groups?
A: 63 by 32: `DispatchFor` rounds 500 / 8 = 62.5 up. The last column's invocations fall outside the picture and return.
Q: No `rayQueryProceedEXT`?
A: Stage 3 stops: "Every ray query is run to its end" (run a15).

**Also required.** A `static_assert` that `Push` is 16 bytes: the shader reads the block by those offsets. The set's
three bindings as the README's shader declares them, and a push constant range that holds the block. Each resource
the shader declares must be in the pipeline's layout for its stage (`VUID-VkComputePipelineCreateInfo-layout-07988`)
and with its descriptor type (`VUID-VkComputePipelineCreateInfo-layout-07990`). The push constant block must lie
inside the layout's range for the stage (`VUID-VkComputePipelineCreateInfo-layout-10069`). No run here left one out,
so it is checked only by reading.

**Write**:

- the step `"pipeline"`, `MakePipeline()`, the checks and the picture in `MakeBuffers()`;
- `Push`, `kGroup`, the members `picture_`, `setLayout_`, `sets_`, `set_`, `shade_` and `groups_`;
- the frame in place of Step 9's clear;
- `lights.comp`: the README's first lines, `Trace`, the struct `Surface` of `p`, `n` and `albedo`, and `main`.

@details Need a reminder? glm::cross and glm::normalize
`glm::cross(a, b)` is a vector at right angles to both `a` and `b`; its length is `|a| |b|` times the sine of the angle
between them. `glm::normalize(v)` is `v` over its own length: the same direction, length 1.
@end

@nudge
The picture is written by the shader and then read by the blit. Which layout does each need, and in which order?

@nudge
Which of `Trace`'s two answers tells `main` what it met, and which does it need to find the point?

@mine

@seen Every stage runs now. Both halves show the same scene, flat: the grey floor, 0.5020, its far edge against the dark sky, and the four balls lighter. 1 of 6: "A reservoir's shadow rays leave less grain" passes by accident, since a flat colour has no grain at all.

## Step 12 · One light a shadow ray, chosen uniformly {think sim=12}

`lights.comp`: both halves lit by the 1,024 lights, by next event estimation, one light chosen uniformly a shadow ray.

**The maths, whole.** The light a point gets is a sum over the 1,024 lights: each light's contribution times whether
it is seen, Step 1's `c_k x V_k`, with colour.

- Light k's contribution at a [[surface]] point: `albedo / pi x intensity_k x cos(theta) / d^2`, from the shadow rays'
  origin to the light, `d` its distance and `theta` the angle between the normal and the way to it. Nothing when
  `cos(theta)` is 0 or below: the light is behind the [[surface]]. A point light has no area, so no point to choose on
  it and no second cosine, as Lesson 140's lamps had ([Lesson 140](lesson:140#step-18), Step 18 there).
- One light a sample, chosen uniformly: light `k = min(floor(u x 1024), 1023)` for a number u from 0 to just under 1,
  with the chance `p` = 1 / 1,024. A sample that divides its term by `p` averages the whole sum: each term comes up `p`
  of the time and counts `1 / p` times over. So a light that is seen counts 1,024 times.
- Whether it is seen: the shadow ray, [Lesson 129](lesson:129#step-10)'s (Step 10 there), from
  `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8), the point [[moved]] off its [[surface]] so the ray
  does not meet what it starts on. It goes along `toLight / d`, with `tmax` just short of the light, `d x (1 - 1e-4)`.
  If it meets anything, the sample is 0.
- The pixel is the sum over `samples`, divided by `samples`, each channel at most 1.
- The numbers: Lesson 139's PCG as the README gives it in GLSL, `PixelRng(x, y, width, frame)`, one stream a pixel
  ([Lesson 139](lesson:139#step-10), Step 10), with the frame argument the frame's index plus 65,536 times the seed.

One sample, worked on the CPU, at Step 11's point of the floor (`MakeLight` as Step 10's; `kPi` as the README gives it):

```
glm::vec3 p{1.1288f, 0.f, 2.5025f}, n{0.f, 1.f, 0.f};                  // Step 11's point of the floor, facing up
float u = 0.7805f;                                                     // the sample's number
uint32_t k = std::min(uint32_t(u * 1024.f), 1023u);                    // 799: 0.7805 x 1024 = 799.2
Light light = MakeLight(k);                                            // at (0.9629, 1.0884, 2.4697); (0.0513, 0.06, 0)
glm::vec3 toLight = glm::make_vec3(light.position) - p;                // (-0.1659, 1.0884, -0.0328)
float d2 = glm::dot(toLight, toLight);                                 // 1.2131
float cosTheta = glm::dot(n, toLight) / std::sqrt(d2);                 // 0.9881
glm::vec3 c = 0.5f / kPi * glm::make_vec3(light.intensity) * cosTheta / d2;  // (0.00665, 0.00778, 0)
glm::vec3 counted = c * 1024.f;                                        // (6.810, 7.965, 0): over its chance, 1 / 1024
```

The trace starts at the point itself; the shader starts at `OffsetRayOrigin`'s, 0.0000153 higher, which [[moves]] each
number shown by less than 0.0003.
`glm::make_vec3(a)` makes a `glm::vec3` of a `float[3]`'s three numbers.

@question 1023 0
**The last light.** u = 0.99999994, the largest float below 1: which light?
@hint
`floor(u x 1024)`, then the `min`.
@worked
u x 1024 is 1023.99994, exactly, since 1024 is a power of two: its floor is 1023, the last light. `NextFloat` never
gives 1; the `min` is a guard, so that a u of exactly 1 would still name light 1023, not one past the end.
@end

@question 0.9881 0.0001
**The cosine.** Light 799 seen from the trace's point: `cos(theta)`?
@hint
The way to the light's y, over its length, since the normal is +y.
@worked
1.088367 / sqrt(1.213131) = 1.088367 / 1.101422 = 0.9881: the light is nearly straight above the point.
@end

@question 7.965 0.01
**One sample, counted.** The trace's sample from light 799, divided by the uniform chance: its green?
@hint
0.00778 over 1 / 1024.
@worked
0.5 / pi x 0.06 x 0.9881 / 1.2131 = 0.00778, times 1024: 7.965. The light right above the point comes up 1 time in
1,024 and counts this much; the far lights come up nearly every time and count little.
@end

@question 1.1013 0.0001
**The shadow ray's reach.** Its `tmax` for light 799?
@hint
`d x (1 - 1e-4)`, with `d` the square root of `d2`.
@worked
1.1014 x 0.9999 = 1.1013: the ray stops 0.00011 short of the light.
@end

**Write** in `lights.comp`:

- `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()` as the README gives them;
- `OffsetRayOrigin()` in GLSL, a fourth member of `Surface`, `origin`;
- `Unshadowed(s, k)`, light k's contribution;
- `Visible(s, k)`, its shadow ray;
- in `main`, in place of the flat colour, the samples.

Its edge cases:

- the `min` on the light's index;
- `cos(theta)` 0 or below gives nothing, and no shadow ray is traced for nothing;
- the shadow ray from the origin, not the point, and its `tmax` short of the light, not 100;
- every seen sample counted 1,024 times;
- the sum over `samples` clamped to at most 1.

@byhand
Q: In the finished app, the left half's sample not divided by its chance, the 1,024 left out?
A: The left half black, its floor 0.0001: "A light chosen uniformly counts 1,024 times" fails, 4 of 6 (run a10).
Q: The contribution without `cos(theta)`? With `d` where `d^2` belongs?
A: The floor beyond the lights 0.2912 (run a11, 3 of 6); 0.3725 (run a12, 2 of 6): "Light falls off with cos(theta) over d squared" fails each time.
Q: No shadow ray?
A: The floor in front of the biggest ball 0.5560: "The balls cast shadows" fails, 5 of 6 (run a13).
Q: The shadow ray run on past the light, to 100?
A: All five stages pass, the picture the same pixel for pixel (run a14): the lights are points and not in the scene, so a ray run on past one meets nothing more. Checked only by reading; Lesson 140's lamp was in the scene, and there a shadow ray run to 100 met it every time (its Step 13).
Q: The trace's sample is one of a pixel's 4. If the other three see nothing, what is stored?
A: (1, 1, 0): the sum over 4 is (1.70, 1.99, 0), and each channel is clamped to 1. The light above 1 is lost: that is why the left floor averages less than the right (Step 6).

@nudge
`Unshadowed` and `Visible` both need the way to the light. Does it start from the point, or from the origin?

@nudge
A light behind the [[surface]] gives nothing. What should the loop skip then, besides adding?

@mine

@seen Both halves are lit by the 1,024 lights, one chosen uniformly a shadow ray, and look alike: a wheel of colour, grainy, and the balls' soft shadows. 4 of 6: the right floor's grain is 0.2185 and its mean 0.3311, as grainy as the left half, until Step 13.

## Step 13 · The reservoir, on the right {think sim=13}

`lights.comp` again: the right half chooses each shadow ray's light by resampled importance sampling. The left half
stays Step 12's.

**The maths, whole.** Step 2's RIS ([Lesson 145](lesson:145#step-2), Step 2), for one shadow ray of a right-half pixel:

- The **target** of light k at the point, `p_hat`: what the light would give it with no shadow, as one number,
  `brightness_k x max(cos(theta), 0) / d^2`. That is Step 12's contribution as a luminance, without `albedo / pi`: that
  factor is the same for every light at this point, and a target need only be in proportion, since `W` divides it out
  again. No shadow ray: that keeps a candidate cheap.
- `candidates` times: a light drawn uniformly, as on the left, with the chance `p` = 1 / 1,024, offered with the weight
  `p_hat / p`, `target x 1024`.
- Each offer is Lesson 145's `UpdateReservoir` ([Lesson 145](lesson:145#step-8), Step 8): the weight added to
  `weightSum` and 1 to `count` first. Then the candidate is kept, with its target, when `u x weightSum < weight`, for a
  number u of its own.
- Then `FinalizeReservoir` ([Lesson 145](lesson:145#step-9), Step 9): `W = weightSum / (count x target kept)`, and 0
  when the count is 0 or the target kept is 0 or below.
- One shadow ray, to the light kept. If it is seen, the sample is its contribution, Step 12's `Unshadowed`, times `W`.
  `c x V x W` estimates the light at the point without bias (Lesson 145, Step 2), and the same shadow rays as the left
  half leave far less grain.

One reservoir of four candidates, worked on the CPU at Step 12's point. `Target(p, k)` and `Unshadowed(p, k)` are this
page's [[helpers]], light k's target and contribution there; `PathTracing::UpdateReservoir` and `FinalizeReservoir` are
Lesson 145's, which your shader ports:

```
PathTracing::Reservoir res{};                                  // empty: nothing kept, sum 0, count 0
float t512 = Target(p, 512u);                                  // 0.000368: far off, at a slant
PathTracing::UpdateReservoir(res, 512u, t512 * 1024.f, t512, 0.f);  // weight 0.3770, sum 0.3770: the first is always kept
float t799 = Target(p, 799u);                                  // 0.04384: Step 12's light, nearly straight above
PathTracing::UpdateReservoir(res, 799u, t799 * 1024.f, t799, 0.5f);  // weight 44.89, sum 45.27: 0.5 x 45.27 < 44.89, kept
float t256 = Target(p, 256u);                                  // 0.000204
PathTracing::UpdateReservoir(res, 256u, t256 * 1024.f, t256, 0.5f);  // weight 0.2085, sum 45.48: not kept
float t768 = Target(p, 768u);                                  // 0.002211
PathTracing::UpdateReservoir(res, 768u, t768 * 1024.f, t768, 0.5f);  // weight 2.264, sum 47.74: not kept
PathTracing::FinalizeReservoir(res);                           // kept 799, count 4: W = 47.74 / (4 x 0.04384) = 272.3
glm::vec3 sample = Unshadowed(p, res.sample) * res.contributionWeight;  // (1.811, 2.118, 0): light 799, seen, times W
```

@question 44.89 0.01
**The weight.** Light 799's weight when it is offered?
@hint
Its target over its chance, 1 / 1024.
@worked
0.04384 x 1024 = 44.89. The far light 512 weighs 0.377: 119 times less, and kept 119 times less often.
@end

@question 272.3 0.1
**W.** The trace's reservoir after `FinalizeReservoir`?
@hint
The sum over the count times the target kept.
@worked
47.74 / (4 x 0.04384) = 47.74 / 0.17535 = 272.3.
@end

@question 1.900 0.002
**The sample's luminance.** `0.2126 r + 0.7152 g + 0.0722 b` of the trace's sample?
@hint
The sample's red is 1.811 and its green 2.118.
@worked
0.2126 x 1.811 + 0.7152 x 2.118 = 0.385 + 1.515 = 1.900. It is also `albedo / pi x weightSum / count`, 0.15915 x
11.93: the kept light's luminance times `W` is its target over the target, times the mean weight. Had light 768 been
kept, `W` would be 5,397 and the luminance still 1.900. Only the colour, and the shadow ray, depend on the light kept.
@end

@question 1089 1
**W without the count.** The same reservoir, `W = weightSum / target kept`?
@hint
The count is 4.
@worked
47.74 / 0.04384 = 1,089, four times too large: every right-half sample 4 times too bright at 4 candidates, 32 times at
the app's 32, clamped at 1 (run a05).
@end

**Write** in `lights.comp`:

- the struct `Reservoir` of `kept`, `targetPdf`, `weightSum`, `count` and `contributionWeight` (GLSL keeps `sample`
  as a word of its own);
- `UpdateReservoir()`, given the reservoir `inout`, the candidate, its weight, its target and u, returning whether it
  kept it;
- `FinalizeReservoir()`;
- `Target(s, k)`;
- in `main` `reservoir`, whether the pixel's x is at least half the width, and for it each shadow ray's light from a
  reservoir of zeros.

Its edge cases:

- the weight added to the sum before the keep test;
- each candidate's number, then its keep test's number, drawn one after the other as the README says;
- `W` 0 when nothing was kept, and the shadow ray only for `W` above 0;
- the sample the kept light's contribution times `W`, not its target times `W`.

@byhand
Q: Each candidate weighed by its target alone, the 1,024 left out?
A: Every weight, and `W`, 1,024 times too small: the right half black, 0.0000. "The reservoir's W weighs the light it kept" fails, 4 of 6 (run a06).
Q: The keep test reversed, kept when `u x sum` is above the weight?
A: The right floor 0.5578, 3 of 6 (run a07).
Q: The target the light's brightness alone, without `cos(theta) / d^2`?
A: Still unbiased before a pixel is clamped at 1, but blind to where the light is. The right floor's grain is 0.1901 where the reservoir leaves 0.0932, and "A reservoir's shadow rays leave less grain" fails, 5 of 6 (run a03).
Q: The sample the kept light's target times `W`?
A: Target times `W` is the mean weight, 11.93 in the trace: the right floor white, 1.0000, 3 of 6 (run a04).
Q: The weight added to the sum after the keep test?
A: All five stages pass: the right floor 0.3969 against 0.4009, inside the 0.3946 to 0.4090 of the correct app's 21 seeds (Step 6), so one render does not show Step 4's bias (run a08). No check of App A catches it; Lesson 145's engine test "Each candidate is kept in proportion to its weight" does.
Q: `W` without its guard?
A: A reservoir that kept nothing divides 0 by 0, a NaN, which is not above 0. No shadow ray is traced, and the picture is the same, pixel for pixel (run a09; Step 7 says why another GPU may differ). No check of App A catches it; App B's checks do (Step 18).
Q: The reservoir in the left half too?
A: The left floor's grain 0.0915: "Lights chosen uniformly leave more grain" fails, 5 of 6 (run a02).

@details Need a reminder? inout in GLSL
A GLSL parameter marked `inout` is copied in when the function is called and copied back when it returns, so the
function's changes reach the caller's variable, as a C++ [[reference]] would. A plain parameter is a copy, and its
changes are lost.
@end

@nudge
The keep test asks whether `u x weightSum` is below the weight. Which sum: before this candidate is added, or after?

@nudge
The first candidate offered to an empty reservoir: what does its test compare, and can it fail?

@mine

@seen All five stages pass, 6 of 6: App A is done. The right half is smooth where the left is grainy: the right floor's grain 0.0932, the left's 0.2245, for the same 4 shadow rays a pixel.

## Step 14 · App B: the app, its options, and a device that can trace {quick sim=14}

App B's first form: App A's three files as they stood after Step 9, the class `ReservoirDebug`, two options,
`candidates` (32, lamps a reservoir weighs) and `seed` (146), and the same clear to `grey`.

**The contract.** `Setup` runs App A's `"device"`. Each frame clears the whole target to `grey`, leaves it in
`FinalLayout()`, and submits once.

App B asks ray queries for its camera rays and shadow rays, so it needs the same device; its blit, the same queue that
can draw.

**Also required.** The class `Apps::ReservoirDebug`, final, in `Source/ReservoirDebug.hpp` and
`Source/ReservoirDebug.cpp`, `main.cpp` only running it.

**Write** `main.cpp`, `ReservoirDebug.hpp` and `ReservoirDebug.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/reservoirs.comp`, which Step 15 writes.

## Step 15 · The floor, three blocks, the buffers, and the view from above {think sim=15}

`BuildScene`, `MakeBuffers`, `MakePipeline` and `Shaders/reservoirs.comp` in its first form: each pixel looks straight
down at its point of the floor and draws what it meets flat. The three buffers the later steps fill are made now. One
pixel, and the buffers' sizes, worked on the CPU:

```
glm::vec2 at = ((glm::vec2{176.f, 176.f} + 0.5f) / 256.f * 2.f - 1.f) * 2.f;  // (0.7578, 0.7578): pixel (176, 176)
glm::vec3 eye{at.x, 5.f, at.y};                                            // 5 above that point of the floor
uint32_t index = 176u * 256u + 176u;                                       // 45232: its reservoir, row by row in the left half
size_t reservoirs = size_t(256u) * 256u;                                   // 65536: one a pixel of the left half
size_t bytes = reservoirs * sizeof(PathTracing::GpuReservoir);             // 1048576: 16 bytes each, 1 MiB
Descriptors::BindlessIndexAllocator slots{40u + 8u * 1u, 1u};              // 48 slots: 40 lit, 8 changed a frame, 1 in flight
size_t tableBytes = slots.Capacity() * size_t(32u);                        // 1536: one 32-byte Lamp a slot
```

Each half sees x and z from -2 to 2 (`kHalfView`), a ray from height 5 straight down through the pixel's centre. So
the checks' regions are places on the floor: the strips under rows 2 and 5 of lamps, and the floor round the bright
lamp of fixture 45, which hangs over (0.75, 0.75) (Step 16). Every [[surface]] seen faces up, the floor and the
blocks' tops, so the normal is +y everywhere.

**The contract.** `"scene"` builds the floor, `Common::MakePlane(8, 1)`, custom index 0, and the block,
`Common::MakeCube(1)`, scaled by (0.3, 0.2, 0.3) at the README's three places, custom indices 1 to 3. `"buffers"` checks
the size and the candidates as App A's, makes the picture as App A's, and three host buffers with storage usage, all
zeros:

- the lamp table, `slots_.Capacity()` `Lamp`s;
- the list, one `LightList`;
- the reservoirs, one `PathTracing::GpuReservoir` a pixel of the left half, row by row.

It logs `a lamp table of 48 slots; 65536 reservoirs of 16 bytes`. `"pipeline"` makes the set (the picture at 0, the
scene at 1, the table, list and reservoirs at 2 to 4), the groups, logged, and the pipeline from
`Shaders/reservoirs.comp` with the 24 bytes of `Push`. Each frame pushes its index, the seed, a count of 0, the
candidates, pass 0 and no tiles, dispatches, and blits.

The table holds a lamp a slot: 48 slots, the 40 lamps lit plus the 8 changed a frame times the 1 frame in flight, as
[Lesson 41](lesson:41#step-5) sizes a table (Step 5 there). `slots_`, the `BindlessIndexAllocator` member made with
those numbers, says the size. The list holds the slots of the lamps lit (Step 16). The reservoirs are Lesson 145's
`GpuReservoir`, 16 bytes ([Lesson 145](lesson:145#step-11), Step 11): the same struct in C++, from the engine's header,
and in GLSL as the README's `StoredReservoir`. So the CPU can read what the shader wrote (Step 18).

`reservoirs.comp` starts with the README's first lines and constants and has App A's `Trace`. Its `main`: the pixel in
its half, `at`, then a ray from (at.x, 5, at.y) straight down, `tmax` 10; the albedo of what it met, `kFloorAlbedo` or
`kBlockAlbedo`, stored flat for now. The bottom levels and [[instances]] are App A's Step 10, the picture, the set, the
pipeline and the blit its Step 11.

@byhand
Q: Pixel (432, 176), in the right half?
A: The same point of the floor, (0.7578, 0.7578), and the same index, 45232: in Step 17, pass 1 reads there what pass 0 wrote for pixel (176, 176).
Q: Block 2, at (-1, 0.1, 1), 0.3 wide: which pixels of the left half see its top?
A: Columns 54 to 73 and rows 182 to 201: x from -1.15 to -0.85 is `(x / 2 + 1) / 2 x 256` from 54.4 to 73.6, less the half pixel to a centre; the same for z. 20 by 20 pixels: 0.3 of the 4 a half sees is 19.2 pixels.
Q: The reservoirs made for the whole picture, 512 by 256?
A: 131,072 of them, 2 MiB, and the second half never written. Nothing here reads past 65,536, so nothing would show: checked only by reading.

**Also required.** `static_assert`s that `Lamp` is 32 bytes, `LightList` 256, `Push` 24 and `GpuReservoir` 16, the
sizes of the README's structs. The floor custom index 0 and the blocks 1 to 3 at the README's places, 0.2 high: the
lamps hang from 0.4 up, above every block. Checked only by reading.

**Write**:

- the steps `"scene"`, `"buffers"` and `"pipeline"`;
- `BuildScene()`, `MakeBuffers()` and `MakePipeline()`;
- `kFixtures`, `kLit` and `kChanged`, the structs `Lamp`, `LightList` and `Push` as the README gives them, `kGroup`
  and `kBlocks`;
- the members `floor_`, `block_`, `scene_`, `picture_`, `table_`, `list_`, `reservoirs_`, `slots_`, `setLayout_`,
  `sets_`, `set_`, `shade_` and `groups_`;
- the frame in place of Step 14's clear;
- `reservoirs.comp`.

@details Need a reminder? A std::vector of n values
`std::vector<T> v(n)` holds `n` elements, each value-initialised: every number of a plain struct of numbers is 0.
`std::span<const T>(v)` then views them as one block of `v.size()` elements, without copying.
@end

@nudge
The ray goes straight down from `eye`. Given `t`, what is the point it met?

@nudge
Which of App A's Step 10 and Step 11 pieces carry over unchanged, and which need a binding or a size of their own?

@mine

@seen Every stage runs now. Both halves show the grey floor and the three blocks from above, flat. 1 of 13: "The heat-map is hottest round a bright lamp" passes by accident, since the flat floor there is 0.6, inside its range.

## Step 16 · The lamps' table: slots handed out and taken back {think sim=16}

The lamps, and the table the shader reads them from. [Lesson 41](lesson:41#step-1)'s idea (Step 1 there): the shader
reads a lamp by its **slot** in one table, bound once. A list tells it which slots hold the lamps lit now. Lamps come
and go without a new set or a new pipeline. Lesson 41's `BindlessIndexAllocator` decides the slots
([Lesson 41](lesson:41#step-2), Step 2; the three functions are its Steps 9 to 11):

- `Acquire` gives a free slot, or nothing when there is none;
- `Release` gives one back, and says false if it was not handed out;
- `EndFrame`, once a frame after its last `Release`, lets a slot given back be handed out again once the frames in
  flight have passed.

The first two frames, worked on the CPU:

```
Descriptors::BindlessIndexAllocator slots{48u, 1u};      // 48 slots; one given back waits 1 frame
std::vector<uint32_t> held;
for (uint32_t f = 0u; f < 40u; ++f)
    held.push_back(*slots.Acquire());                    // frame 0: rows 0 to 4 hold slots 0 to 39
slots.EndFrame();
uint32_t givenBack = 0u;
for (uint32_t f = 0u; f < 8u; ++f)
    givenBack += slots.Release(held[f]) ? 1u : 0u;       // frame 1: row 0 out, its 8 slots given back
std::optional<uint32_t> next = slots.Acquire();          // 40: row 5's first lamp, a slot never used
uint32_t waiting = slots.Pending();                      // 8: slots 0 to 7 wait until frame 1 ends
Lamp bright = FixtureLamp(45u);                          // row 5, column 5: over (0.75, 0.75), (0.75, 0.6375, 0.45)
```

Your framework waits for every frame before the next ([Lesson 37](lesson:37#step-19), Step 19), so 1 frame in flight.
A slot released in frame k is free again in frame k + 1. In frame 1, row 0's slots wait, and row 5 takes the 8 spare
slots, 40 to 47. The schedule: frame 0 lights rows 0 to 4; every later frame k puts out row `(k - 1) mod 8`, then
lights row `(k + 4) mod 8`. `FixtureLamp(f)` is the README's lamp of fixture f, row `f / 8` and column `f mod 8`:
one in seven, f mod 7 = 3, is 0.75 times its colour, the rest 0.3.

@figure slots

**The contract.** `LightRow(row)` gives each of the row's 8 lamps a slot and writes its `FixtureLamp` into the table
there, keeping the slot beside the fixture. `DarkenRow(row)` gives each slot back and forgets it. `WriteList` writes
every lit fixture's slot, in fixture order, flushes the table and the list, and returns the count. Each frame follows
the schedule, writes the list, logs `frame K: 40 lamps lit, P slots waiting`, pushes the count, and after its `Submit`
calls `EndFrame`.

A lamp with no slot to take ends the frame with `OutOfMemory`, `the lamp table is full: no slot for lamp F`; a slot
`Release` refuses, with `InvalidArgument`. The CPU writes the table and the list through their mappings, so it flushes
them ([Lesson 16](lesson:16#step-13), Step 13). The list is made from the fixtures, not from slot numbers. After a few
frames the lit lamps' slots are not 0 to 39, and the slots of rows put out still hold their old lamps, since nothing
clears them. `reservoirs.comp` reads the table and the list: a pixel within `kMarker` of a lit lamp's x and z shows the
lamp's intensity over its largest channel.

@byhand
Q: Frame 2 puts out row 1 and lights row 6. Which slots does row 6 take?
A: 0 to 7: row 0's, given back in frame 1 and free since frame 1's `EndFrame`. Frame 3's row 7 takes 8 to 15.
Q: A table of 40 slots?
A: Frame 1 finds no slot for lamp 40, row 5's first: `OutOfMemory`, "the lamp table is full: no slot for lamp 40", and stage 4 stops (run b08).
Q: `EndFrame` never called?
A: No slot given back is handed out again: frame 1 takes 40 to 47, and frame 2 finds no slot for lamp 48, row 6's first (run b07).
Q: The list taken as slots 0 to 39?
A: Row 5, in slots 40 to 47, is dark: the strip under it 0.0340, and "The lamps lit in fresh slots shine" fails. Row 2's old slots shine: the strip under row 2 0.2240, and "The lamps put out are out" fails; 9 of 13 (run b05).
Q: A lamp put out keeps its slot, and stays in the list?
A: It is still in the table, and shines: the strip under row 2 0.2235, "The lamps put out are out" fails, 11 of 13 (run b06).

**Also required.** `kNone`, `~0u`, for a fixture with no slot. The flush: this GPU's host memory is coherent
(`renders/memory.out`), so nothing here shows a missing flush; checked only by reading.

**Write**:

- `kNone`, `kRows`, `FixtureLamp()`, `LightRow()`, `DarkenRow()` and `WriteList()`;
- the member `slotOf_` (a `std::array` of `kFixtures` slots, filled with `kNone` in the constructor);
- the frame's schedule, the log line and the count in the push;
- `EndFrame()` after the submit;
- in `reservoirs.comp`, the lamps drawn.

@details Need a reminder? std::optional
`std::optional<uint32_t>` holds a `uint32_t` or nothing. It converts to `true` when it holds one, and `*opt` reads the
value; reading an empty one is undefined, so test it first.
@end

@nudge
A lamp's slot is whatever `Acquire` gave it. Where must the app keep it, so that the list and `DarkenRow` can find it?

@nudge
`EndFrame` lets the slots given back this frame start their wait. Before or after this frame's last `Release` must it
run?

@mine

@seen The lamps appear over the flat floor, in both halves: 40 dots in their colours, rows 3 to 7; rows 0 to 2 were put out in frames 1 to 3. The log says 40 lamps lit in every frame, 0 slots waiting in frame 0 and 8 from frame 1 on (the finished app's lines are in `renders/frame0.out`). Still 1 of 13: the floor is not lit yet.

## Step 17 · One reservoir a pixel, and the heat-map {think sim=17}

`reservoirs.comp`, in two passes, and in the app a barrier between them.

**The maths, whole.** App A's RIS, over the lit lamps, kept in a buffer and looked at.

- A lamp's light at a point facing up, from the shadow rays' origin: `albedo / pi x intensity x cos(theta) / d^2 x
  falloff`. The **falloff** is `x^2`, with `x = clamp(1 - (d / range)^4, 0, 1)`: 1 near the lamp, smoothly 0 at its
  range, 0.8. The target is the same without `albedo / pi`, as a luminance: `brightness x max(cos(theta), 0) / d^2 x
  falloff`. A lamp out of reach has the target 0 and is never kept.
- **Pass 0**, the left half: a reservoir of zeros. `candidates` times, while the list's count is above 0, an entry is
  drawn uniformly, `min(floor(u x count), count - 1)`; its slot, its target, offered with the weight `target x count`,
  the chance being `1 / count`. Finalized as App A's. Stored at the pixel's index, `row x 256 + column`, as the
  README's `StoredReservoir`: (the slot kept, the sum, the count, `W`). The floor lit through it: if `W` is above 0
  and the lamp kept is seen, its light times `W`, else black; then the lamps' dots as before.
- Where no lit lamp reaches, every target is 0, nothing is kept, and the guard makes `W` 0.
- **Pass 1**, the right half: the reservoir at the same index, drawn as `Heat(weightSum / count / kHeatScale)` if its
  `W` is above 0, else `kEmpty`, dark blue. `weightSum / count` is the mean of the candidates' weights: the reservoir's
  own estimate of all the light that could reach the point, in the target's units. `Heat(v)` is the README's ramp,
  black, red, yellow, white, its brightness `v`; `kHeatScale`, 4, is the estimate shown as white.
- The app dispatches twice, pushing pass 0 and then pass 1, with a barrier between. Pass 1 reads what pass 0 wrote.
  The barrier is [Lesson 26](lesson:26#step-25)'s `RecordMemoryBarrier` (Step 25 there), from the compute shader's
  storage writes to its storage reads and writes.

Lamp 45, the bright one, seen from Step 15's point under pixel (176, 176), with 40 lamps lit (`Lamp` and
`FixtureLamp` as Step 16's):

```
glm::vec3 origin{0.7578f, 0.f, 0.7578f};                                // Step 15's point, round fixture 45
Lamp lamp = FixtureLamp(45u);                                           // at (0.75, 0.4, 0.75), range 0.8, brightness 0.6479
glm::vec3 toLamp = glm::make_vec3(lamp.position) - origin;              // (-0.0078, 0.4, -0.0078)
float d = glm::length(toLamp);                                          // 0.4002
float x = std::clamp(1.f - std::pow(d / lamp.range, 4.f), 0.f, 1.f);    // 0.9374
float falloff = x * x;                                                  // 0.8787
float target = lamp.brightness * (toLamp.y / d) / (d * d) * falloff;    // 3.554
float weight = target * 40.f;                                           // 142.2: over its chance, 1 / 40
float missed = std::pow(39.f / 40.f, 32.f);                             // 0.4448: none of 32 candidates is lamp 45
```

@question 0.8789 0.0001
**The falloff.** A lamp exactly 0.4 away, half its range?
@hint
`(d / range)^4` is 0.5 to the fourth.
@worked
1 - 0.0625 = 0.9375, squared: 0.87890625. At 0.6 it is 0.4673, and from 0.8 on, 0.
@end

@question 142.2 0.1
**The weight.** The trace's lamp 45, offered from a list of 40?
@hint
Its target over its chance.
@worked
3.554 x 40 = 142.2.
@end

@question 0.555 0.001
**The speckle.** The chance that a reservoir of 32 candidates sees lamp 45 at all?
@hint
One less the chance that each of 32 draws misses it.
@worked
1 - 0.4448 = 0.555. A reservoir that missed the bright lamp sees far less light: round a bright lamp the heat-map is
speckled white and dark, one pixel to the next. That speckle is what reuse smooths out (Lesson 148): a pixel borrows
its neighbours' candidates.
@end

@question 0.5 0
**The ramp.** `Heat(v)` for an estimate of 2, `kHeatScale` 4: the brightness?
@hint
`v` is 2 / 4; `Heat` is `clamp((3v, 3v - 1, 3v - 2), 0, 1)`.
@worked
`v` = 0.5: (1, 0.5, 0), orange, whose brightness, the mean of the three, is 0.5.
@end

**Write** in `ReservoirDebug.cpp`: `Sync/Sync.hpp`, and after the first dispatch the barrier, the push's `pass` 1,
pushed again, and the second dispatch. In `reservoirs.comp`:

- Lesson 139's four functions;
- `OffsetRayOrigin()`;
- the struct `Reservoir` with `UpdateReservoir()` and `FinalizeReservoir()` as App A's;
- `Falloff()`, `Unshadowed()` and `Target()` for a point facing up;
- `Visible()`;
- `Heat()` as the README gives it;
- in `main` the two passes.

Its edge cases:

- a pixel whose half is not this pass's returns at once;
- no candidate is drawn when the count is 0;
- every pixel of the left half stores its reservoir, an empty one too, every frame;
- the shadow ray only where the camera's ray met something and `W` is above 0;
- `kEmpty` where `W` is 0.

@byhand
Q: Each candidate weighed by its target alone, not times the count?
A: The heat-map round fixture 45 0.0267 and between the lamps 0.0070, the floor 0.0222, the strip under row 5 0.0407: four checks fail, 9 of 13 (run b02).
Q: The target the lamp's brightness alone, without `cos(theta) / d^2` and the falloff?
A: Every lamp wanted everywhere: the heat-map white even where no lamp reaches. "A reservoir that kept nothing is drawn as nothing" and both heat-map checks fail, 8 of 13 (run b01).
Q: `W` without the count?
A: The floor 0.9045, and "The floor is lit through W" fails, 10 of 13 (run b03). The heat-map uses `W` only to ask whether it is above 0, so it stays right.
Q: `W` without its guard?
A: Where no lamp reaches, `W` is 0 / 0, a NaN, not above 0. Both halves drew what they drew with the guard, pixel for pixel but tile 0 of Step 18, 12 of 13 (run b04, pictured in Step 7).
Q: No barrier between the passes?
A: The validation layer, 1.4.357, reports a `WRITE_AFTER_WRITE` hazard at the second dispatch, on the picture and on the reservoirs, every frame. The framework's messenger lets each dispatch go on, and the picture is captured all the same. Stage 4 fails on the 8 errors counted at the end (run b16). The shader holds a store to both, whichever pass runs it. With the setting `syncval_shader_accesses_heuristic` your framework turns on, the layer goes by the stores a shader holds, not by the pixels a pass writes ([Lesson 68](lesson:68#step-4), Step 4).

**Also required.** Every pixel of the left half writes its reservoir every frame, since pass 1 and the CPU read the
whole buffer. A reservoir not written would be the last frame's, for lamps that may have gone out. Checked only by
reading.

@nudge
Pass 1 reads what pass 0 wrote for its pixel. Which number must both work out the same way, and from what?

@nudge
Where no lamp reaches, what does each candidate's target come out, and what must `W` be?

@mine

@seen The left half is the floor lit through the reservoirs, one shadow ray a pixel: pools of colour round the lamps, white round the bright ones, and black at the top, where rows 0 to 2 are out. The right half is the heat-map of the same buffer: white and speckled round the bright lamps, red between, dark blue at the top. 6 of 13: every check but the seven tiles, which are not drawn yet.

## Step 18 · Every reservoir checked, by hand {think sim=18}

Step 17's guard, left out, gave a NaN wherever no lamp reaches, and both halves looked right. A renderer that reuses
reservoirs would carry it to the neighbours and the next frame (Lesson 148). It is cheaper to find in the buffer than in
a picture: Lesson 149's five rules for a reservoir ([Lesson 149](lesson:149#step-2), Step 2 there), written here by hand
in the app. Why a NaN hides, and how the seven verdicts travel to the shader:

```
float nan = std::numeric_limits<float>::quiet_NaN();   // 0 / 0: a W without its guard
bool above = nan > 0.f;                                // false: a NaN is above nothing
bool below = nan < 0.f;                                // false: and below nothing
bool finite = std::isfinite(nan);                      // false: only std::isfinite finds it
uint32_t bits = 0u;
bits |= 1u << (2u * 0u);                               // tile 0 passed: bits 0 and 1 hold 1
bits |= 2u << (2u * 3u);                               // tile 3 failed: bits 6 and 7 hold 2
uint32_t state = (bits >> (2u * 3u)) & 3u;            // 2: what pass 1 reads for tile 3, and draws red
```

**The contract.** `Problems(r, lit, cap)` gives a reservoir's problems, a bit each, as the README's table:

- `kNotFinite` when `W` or the sum is not finite;
- `kNegative` when either is below 0;
- `kLampNotLit` when `W` is above 0 and its slot is past `lit`'s end or not lit;
- `kCountOverCap` when the count is above `cap`;
- `kWeightWithoutCount` when `W` is above 0 with a count of 0.

`CheckReservoirs(frame)`, first thing in every frame, returns the tiles, 0 at frame 0. From frame 1 on:

- tiles 1 to 6 from the README's six reservoirs made on purpose, 1 when `Problems` gives exactly the problems listed
  and 2 otherwise;
- tile 0 from the last frame's reservoirs, 1 when none has a problem.

It logs
`frame K's 65536 reservoirs checked: B with a problem` and, when B is not 0, `the first, reservoir I, problems P`. The
tiles go in the push; after the second dispatch, `RecordHostReadBarrier` from the compute shader's storage writes.
Pass 1 draws the seven tiles along the bottom of the right half, as the README places them.

**One rule made stricter.** Lesson 149 asks whether the light is a light at all, its index below the count. Here a
reservoir keeps a slot, and a slot can be in the table and hold a lamp put out: the check asks whether the slot held a
lamp lit when the reservoir was made. So the reservoirs of frame k are checked at the start of frame k + 1, before its
lamps change. By then the framework has waited for frame k's fence, and its lamps are still the lit ones. Frame 0 has
no lamp lit and no reservoir yet: nothing is checked, and every tile stays grey.

**The checks, tried on wrong reservoirs.** A check that tests nothing passes on a correct app too. So the checks are
also tried on six reservoirs, five made wrong one way each and one empty and healthy. Each is built
from the first lit slot or the first slot with no lit lamp (found with `std::find`). Each must get exactly its own
problem, the empty one none.

**The CPU reads what the GPU wrote.** [Lesson 26](lesson:26#step-15)'s `RecordHostReadBarrier` (Step 15 there) orders
the shader's writes before the host's reads. The barrier, then the fence and the wait on it, make them visible to the
host ([Lesson 16](lesson:16#step-4), Step 4). `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) is needed besides
when the memory is not coherent. Then a `std::span` over `MappedData()`, 65,536
`GpuReservoir`s, is read like an array.

@byhand
Q: The checks without `std::isfinite`, only the tests below 0?
A: Tile 1's NaN passes every test: tile 1 red, 12 of 13 (run b09).
Q: Without the test below 0?
A: Tile 2 red (run b10).
Q: The lamp tested even when `W` is 0?
A: The empty reservoir, whose slot holds no lit lamp, is called `kLampNotLit`: tile 6 red (run b11).
Q: The lamp tested only as a slot of the table, `sample` below 48, as Lesson 149's rule?
A: A slot of a lamp put out gets through: tile 3 red (run b12).
Q: Without the cap? Without the test of a `W` with no count?
A: Tile 4 red (run b13); tile 5 red (run b14).
Q: The last frame's reservoirs checked after this frame's lamps change?
A: 11,676 of frame 2's reservoirs fail, the first for a lamp gone out since, and tile 0 is red (run b15). Step 17's guard left out: 17,549 fail, the first a NaN (run b04); the list taken as slots 0 to 39: 11,822 (run b05).
Q: The six tried in frame 0 too, one frame run?
A: Tiles 4 and 5 come out red in an app otherwise right (`renders/frame0.out`): with no lamp lit, the first lit slot is past the table's end, so those two reservoirs are called `kLampNotLit` as well. `RunApps` captures frame 3, so none of its checks sees frame 0.
Q: No host read barrier?
A: Every check passes, and layer 1.4.357 reports nothing (run b17): the course's GPU has one memory type, host-coherent (`renders/memory.out`), so no run here can show it missing. Checked only by reading.

**Write**:

- the enum `Problem` of the README's five bits;
- the public static `Problems()`, given a `GpuReservoir`, a `std::span` of `bool` and the cap;
- `kSlots`;
- `CheckReservoirs()`, returning a `Result` of a `uint32_t`;
- in `ExecuteIteration` the checks first and the tiles in the push, and the host read barrier;
- in `reservoirs.comp`, pass 1, the tiles.

@details Need a reminder? std::find
`std::find(first, last, value)` returns an iterator to the first element equal to `value` between `first` and `last`,
or `last` when there is none. Take `begin()` from it and you have its index; `last` gives the size.
@end

@nudge
A NaN compared with anything gives false. Which of your five tests let one through, and which one catches it?

@nudge
The reservoirs of frame k name the lamps lit in frame k. Must they be checked before or after this frame's
`DarkenRow`?

@mine

@seen All five stages pass, 13 of 13. Seven green tiles; the log says the 65,536 reservoirs of frames 0, 1 and 2 were checked, each time 0 with a problem (`renders/frame0.out`).

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 146
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours, on lavapipe. Every picture check is a range that held for 21 seeds
(Step 6); no run here used another GPU, whose arithmetic and rounding should stay inside them.

Then play: App A with `--samples 64` (Step 6 measured it) or `--candidates 4`; App B with `--candidates 4`, or with
`--frames 9`, by which every row has been out once.

@box At work
This is the first half of ReSTIR, Bitterli et al., 2020: candidates resampled by their unshadowed contribution, one
shadow ray for the one kept. The second half reuses reservoirs across neighbouring pixels and across frames. So each
pixel's choice is in effect made over hundreds of candidates for the price of a few. That is why App B stores its
reservoirs, and why a renderer checks them. Lessons 147 and 148 build up to the reuse; Lesson 149 writes the checks
into the engine.
@end

# Where this shows up next

- [Lesson 147](lesson:147) is reprojection and its failures.
- [Lesson 148](lesson:148) reuses reservoirs across frames and neighbours.
- [Lesson 149](lesson:149) validates reservoirs and measures bias.
