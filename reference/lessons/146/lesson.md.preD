lesson: 146
title: ReSTIR for direct light
emoji: 🔦
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 145, about ten minutes. A colleague's light picker never chooses the two dimmest of four lights.
Before you open a hint, say what the sum of the powers is when the second light is offered.

@fixit 145a

# Before you start

@outcome
Many lights, few shadow rays. A floor and a box lit by 32 point lights, every pixel allowed four shadow rays, and four
ways to choose where each one goes: uniformly, by power, and by Lesson 145's reservoir over 8 or 32 cheap candidates,
each weighed by its **unshadowed contribution**. That last is the heart of **ReSTIR**. Measured first, with a program in
plain Vulkan: every pixel's exact value worked out on the CPU, RIS with 32 candidates came out 3.3 times closer than
uniform choice for the same shadow rays. Then two apps of yours on your framework, checked by `RunApps`. App A hangs
1,024 coloured lights over a floor and four balls, and spends 4 shadow rays a pixel twice side by side: on lights chosen
uniformly on the left, grainy, and on the lights a reservoir kept on the right, smooth. App B stores a reservoir for
every pixel, lights its floor through them, draws the same buffer as a heat-map, and checks every reservoir by hand,
seven tiles of verdicts, while its lamps go out and light up in a table of recycled slots.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many lights, four shadow rays {background}

The floor is matte, albedo 0.5; the box, from x -0.5 to 0.5, y 0.25 to 0.55 and z -0.35 to 0.35, is held above it, its
top seen by the camera and its shadow cast beside it. 32 point lights, of power 0.09 to 1.40, hang between 1.2 and 2.5
above the floor. A light's **contribution** to a floor point, if nothing is in the way, is

```
c_k = (albedo / pi) x I_k x cos(theta) / d^2
```

a few multiplications. Whether something is in the way, `V`, takes a **shadow ray**: a ray query, the expensive part.
Every pixel's value is the sum of `c_k x V_k` over all 32; the CPU works it out exactly, testing each light against the
box itself. Each pixel here may trace four shadow rays, so each picks four lights, and the question is which. Part
1's shader, a program in plain Vulkan (`renders/shaders/shader.comp`), answers it four ways, one band of the picture each:

@figure bands

## Step 2 · Choosing by contribution {background}

Uniform choice wastes most rays on lights that give a point little. Choosing by power is better, but power is the same
everywhere: a bright light far off to the side gives less than a dim one overhead. The best choice would be in
proportion to `c_k` itself at this point. Drawing exactly that would need all 32 `c_k` added up and searched, every
sample; Lesson 145's RIS gets close for less: draw `M` lights uniformly, offer each to a reservoir with weight `c_k / (1 /
32)`, the target `c_k` over the pdf it was drawn with, keep one, and weigh its shadow ray with `W`.

@figure pixel

The target leaves out the one thing that matters most in a shadow: whether the light is hidden. That is what keeps it
cheap, and it is also why RIS cannot be perfect: at the point in the figure, pixel (38, 95) of each band, inside the
shadow beside the box, the light with the largest `c_k` is behind the box.

## Step 3 · Measured: the four bands, and other random numbers {background}

Part 1's shader, 256 by 128, four shadow rays a pixel, then 64; each band's mean and spread taken as `RunApps` takes a
check's (brightness, its mean and standard deviation), each band against the exact values, root mean square,
and the box's top and the shadow beside it (`renders/measure146.cpp`, run by `renders/make.sh`; everything it printed is
in `renders/make.out`):

@terminal renders/make.out 1-19

@image 146-given.png,146-unshadowed.png Left: as written. Right: the shadow ray left out, every light counted as seen. Bands A to D, left to right; the box's top in the middle of each, its shadow beside it.

All four bands averaged the exact 0.2586 to within 0.0015. Off the exact values, a pixel at a time: uniform 0.1943, by
power 0.1343, RIS of 8 0.0877, RIS of 32 0.0586, 3.3 times closer than uniform and 2.3 times closer than power, for the
same four shadow rays. Part of every band's spread is not noise: the exact values alone spread by 0.0768 across a band,
the real fall-off of light. At 64 shadow rays the bands came out 0.0533, 0.0347, 0.0216 and 0.0150 off: the order holds.
The validation layer, 1.4.357, on the course's GPU (lavapipe: llvmpipe, a software GPU, Vulkan 1.4.318), reported no
error in any run; the measuring program's messenger hears errors only.

Another shader, as correct, would not draw the same random numbers: its seed, even the order it draws them in, may be
another. So a check of a noisy picture is a range, and the range must hold for any correct shader. The same program
measured how far ten such values [[move]], each against the range this lesson's earlier single app allowed it in its check, when only the random numbers change: 100 other seeds of Lesson 139's PCG, 100 streams of another
generator, and the reference's own picture with every pixel rounded down and then up to its 8 bits, since the
specification lets a GPU return either of the two nearest values (`renders/streams.sh`; every run is in
`renders/streams.out`):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 337-347

Each line of the second block is one value over the 200 streams: the range it allows, the range the streams' values
covered, their mean and standard deviation, and how many standard deviations the nearer end of the range is from that
mean, first as measured and then with the mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it. Once rounding
is counted, every range's nearer end was more than 6.5 standard deviations away, in either set of 100 alone and in both. Band A's mean averaged 0.2540 over the 200 streams, below the exact 0.2586, and came out above it in only
3: a uniform sample counts 32 times one light, and the few pixels whose four samples average above 1 are stored as 1. Band
C's mean [[moved]] from stream to stream with a standard deviation of 0.0010, and rounding alone [[moved]] it by 0.002: Step 4
comes back to that, and Step 6 tries other seeds on the two apps' checks.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 20-54

| The change | What it shows |
|---|---|
| W without M | bands C and D 0.9630 and 0.9927, white where they should be 0.26 |
| candidates weighed by p_hat alone, not p_hat / p | bands C and D 0.0081, 32 times too dark |
| the weight added after the keep test | bands C and D 0.2636 and 0.2621, 2% and 1% too bright |
| no shadow ray | every band about 0.30, the 0.3021 with no shadows; the shadow 0.28 |
| power sampling not normalised | band B 0.0170, 15 times too dark |

- **W without M** and **the weight added after the test** are Lesson 145's mistakes, here in GLSL. The second is small,
  2%, 0.005 in band C. Band C's spread, 0.1180, over the square root of 8,192 is 0.0013; measured over 200 streams, band
  C's mean [[moved]] with a standard deviation of 0.0010, and rounding to 8 bits alone may [[move]] it by 0.002 (Step 3). So one
  render at 4 samples a pixel cannot catch this mistake: over 100 streams, band C's mean with the mistake came out
  0.2608 to 0.2658, against 0.2561 to 0.2614 without it (`renders/streams.out`). A range that allows for every correct
  stream and either rounding lets the mistake through; App A's run a08 shows it again (Step 7). The bias is not even across a band: in
  one window, band D's right 16 columns, rows 24 to 93, it is about 0.008. More samples would catch it there: in
  that window, at 256 samples a pixel, every correct render came out 0.2146 to 0.2193 and every render with the mistake
  0.2225 to 0.2271, whichever way the pixels were rounded; at 4 samples the two overlap once either rounding is
  allowed, 0.2125 to 0.2226 against 0.2203 to 0.2318 (`renders/windows.sh`, `renders/windows.out`). Part 1's shader renders 4 samples, so it does not. Lesson 145's engine test "Each candidate is kept in
  proportion to its weight" catches the mistake exactly, on the CPU; Lesson 149 measures a bias like it over several
  renders.
- **`p_hat` alone**: the candidates came from `p = 1/32`, and leaving it out makes every weight, and `W`, 32 times too
  small.
- **No shadow ray**: the box casts no shadow, and every band averages the unshadowed 0.3021.
- **Power not normalised**: dividing by `I_k` instead of `I_k / 15.13`, the light's probability, leaves the band 15.13
  times too dark.

## Step 5 · Two apps: a thousand lights, and a reservoir debug view {background}

Steps 1 to 4 measured 32 lights over one floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, take the idea to a thousand lights and look inside the reservoirs.

**App A, a thousand lights.** A grey floor and four white balls under 1,024 coloured point lights, hung on a sunflower
spiral over a disc of radius 3, each light's colour the hue of its direction: the floor becomes a
wheel of colour, and each ball casts soft shadows of many colours. Two [[views]] of the same scene side by side, 512 by
256, seen at a slant, each pixel traced with ray queries from a compute shader ([Lesson 126](lesson:126#step-1),
Step 1). Both halves spend the same 4 shadow rays a pixel.

- On the **left**, each shadow ray goes to **one light chosen uniformly**, the chance 1 / 1,024, as
  [Lesson 140](lesson:140#step-18)'s App B chose a lamp (Step 18 there): next event estimation, the light's
  contribution divided by its chance.
- On the **right**, Step 2's **resampled importance sampling**: 32 candidate lights drawn uniformly, each offered to a
  **reservoir** with the weight `p_hat / p`, its target over its chance; the reservoir keeps one; only that one gets
  the shadow ray, and its contribution is weighed by `W`. The reservoir is [Lesson 145](lesson:145#step-8)'s
  `UpdateReservoir` and `FinalizeReservoir` (Steps 8 and 9 there), ported to GLSL as Lesson 139's generator was.

@figure ris

**App B, a reservoir debug [[view]].** A floor and three low blocks under 64 little lamps in a grid of 8 by 8, 40 lit at a
time, seen from straight above, 512 by 256. Each lamp is a coloured point that lights nothing further than 0.8 away;
one in seven is two and a half times as bright as the rest. Every pixel of the left half keeps one lamp in a reservoir,
32 candidates from the lit lamps, and **stores** the reservoir, 16 bytes in the form of Lesson 145's `GpuReservoir`
([Lesson 145](lesson:145#step-11), Step 11), in a buffer. The left half is the floor lit through those reservoirs,
one shadow ray a pixel. The right half is a **debug [[view]]** of the same buffer: a heat-map of each reservoir's
`weightSum / count`, its own estimate of all the light that could reach its point, and dark blue where it kept nothing.

The lamps live in a table of slots that the shader reads by index, handed out and taken back by
[Lesson 41](lesson:41#step-1)'s `BindlessIndexAllocator` (Step 1 there: an index in place of a binding); every frame
one row goes out and another lights up, and a slot given back waits a frame before it is given out again
([Lesson 41](lesson:41#step-2), Step 2). A reservoir keeps a lamp's slot. So after each frame the app reads the
buffer back and **checks every reservoir by hand**: the five rules Lesson 149 will write into the engine, with one made
stricter, since a slot must hold a lamp lit when the reservoir was made. Seven tiles show the verdicts, the first on
the last frame's 65,536 reservoirs and six on reservoirs made wrong on purpose, which the checks must catch.

@figure passes

@image 146-reference-a.png,146-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A, and App B after 4 frames.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`, mixed into every pixel's random numbers.
Each finished app, built once against the reference framework and run as `RunApps` runs it with the seeds 1 to 20 and
with its default, 146, each region check read as `RunApps` reads it (`renders/seeds.sh`; every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 44-46

Over the 21 runs of App A every check passed, 6 of 6, each region inside its range: the right floor's grain from
0.0877 to 0.1097 (at most 0.14), the left floor's from 0.2193 to 0.2295 (at least 0.17); the right floor from 0.3946 to
0.4090 (0.36 to 0.45), the left floor from 0.3206 to 0.3577 (0.28 to 0.42); the floor beyond the lights from 0.1218 to
0.1289 (0.10 to 0.16); the floor in front of the biggest ball from 0.2643 to 0.3219 (at most 0.40). App B's too, 13 of
13, its pixel checks and tiles with them: round fixture 45 from 0.5400 to 0.6199 (0.45 to 0.8), between the lamps from
0.1572 to 0.1761 (0.10 to 0.25); the floor lit through `W` from 0.1752 to 0.1832 (0.13 to 0.24); the strip under row 2
from 0.0207 to 0.0233 (at most 0.08), under row 5 from 0.2589 to 0.2695 (0.18 to 0.36).

The left floor's range is low and wide for a reason. A light chosen uniformly counts 1,024 times its contribution, and
a pixel whose few samples add up past 1 is stored as 1: the light above 1 is lost. App A's own option `--samples`
shows it: the same app with 4, 64 and 256 shadow rays a pixel (`renders/samples.sh`, `renders/samples.out`):

@terminal renders/samples.out 1-3

With 64 and 256 the left floor averages 0.4086 and 0.4022, as the right floor does, 0.4027 and 0.4050: both halves
estimate the same light. At 4 the right half still averages 0.4009, the left 0.3473. The grain falls with the rays in
both halves, the right always below the left.

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not, how many pixels differ from the
reference's capture, and App B's log lines about its reservoirs). App A has one shader method check
and six picture checks, App B one shader method check and thirteen picture checks.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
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
| b17 | 149 | no host read barrier before the CPU reads the reservoirs | passes, 13 of 13 | |

Every topic's checks fail for its own mistakes: Lesson 146's for a01 to a04 and b01 to b03, Lesson 145's for a05 to
a07, Lesson 140's for a10 to a13, Lesson 41's for b05 to b08, and the checks written by hand for b04, b05 and b09 to
b15. Four pass, each said where its rule is (Steps 12, 13 and 18):

- **a08**, the weight added after the keep test: the right floor came out 0.3969 against 0.4009, inside the 0.3946 to
  0.4090 the correct app covered over 21 seeds (Step 6). One render at 4 shadow rays cannot show the bias Step 4 measured.
- **a09** and **b04**, `W` without its guard: on the course's GPU the 0 / 0 came out a NaN, and a NaN is not above 0, so
  every test of `W > 0` in the shaders skipped it and both pictures stayed right. Vulkan 1.4.357 promises neither:
  without the execution mode `SignedZeroInfNanPreserve`, which these shaders do not declare, a shader's arithmetic may
  be compiled as if no value were ever a NaN, so another GPU may draw something else. One more reason for the guard. Only App B's checks on the buffer find it: tile 0 red, the picture otherwise the same.
- **a14**: the lights are points and not in the scene, so a shadow ray run on past one meets nothing more.
- **b17**: the course's GPU has one memory type, host-coherent (`renders/memory.out`), and layer 1.4.357 reported
  nothing through the framework's messenger: no run here can show this barrier missing.

@image 146-b04-no-guard.png App B with the guard of `FinalizeReservoir` left out (run b04): the picture is the same as the reference's but for tile 0, red. 17,549 of the last frame's reservoirs fail the checks, the first with a NaN, 0 / 0 where no lamp reaches; only the checks on the buffer saw it.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/146a/Source/` (new) | `main.cpp`, `ThousandLights.hpp`, `ThousandLights.cpp`, `Shaders/lights.comp` | 9 to 13 |
| `Apps/146b/Source/` (new) | `main.cpp`, `ReservoirDebug.hpp`, `ReservoirDebug.cpp`, `Shaders/reservoirs.comp` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each README gives its shader's first lines and every constant: the set, the push
constants and the scene's numbers are the contract between the shader and its app, and the numbers the checks read the
picture by. App A's README also gives the formula of its 1,024 lights; App B's the lamps, the structs the shader reads
and the six reservoirs made wrong on purpose.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, as
[Lesson 126](lesson:126)'s apps did, and both draw their random numbers with [Lesson 139](lesson:139)'s PCG, ported to
GLSL. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 145](lesson:145) (the reservoir: `UpdateReservoir`, which adds a candidate's weight to the sum and
  keeps it when `u x sum < weight`, and `FinalizeReservoir`, which gives `W`) and [Lesson 140](lesson:140) (next event
  estimation: a light's contribution, `cos(theta) / d^2`, a shadow ray, and a sample divided by the chance of the light
  it chose).
- App B uses [Lesson 41](lesson:41) (slots in a table, handed out and taken back by `BindlessIndexAllocator`, a slot
  given back waiting for the frames in flight) and the checks of a reservoir that [Lesson 149](lesson:149) will write
  into the engine as `ValidateReservoirs`: here written by hand, in the app, before that lesson.

`RunApps 146` runs both apps, App A and then App B, each through the five stages; `RunApps 146a` runs only App A.
Run `RunApps.bat 146a` (Linux: `./RunApps.sh 146a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `ThousandLights.hpp` and `ThousandLights.cpp`. The
class `Apps::ThousandLights` declares three options of its own, `--samples` (shadow rays a pixel in each half, 4),
`--candidates` (lights a reservoir weighs for each shadow ray, 32) and `--seed` (mixed into every pixel's random
numbers, 146); makes a device that can build acceleration structures and ask ray queries from compute shaders; and each
frame clears the whole target to one dark grey and leaves it in the layout the framework expects. A GPU without one of
the three extensions or the three features is not chosen, and a device that cannot be made comes back from `Setup` as an
error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Three options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The samples are the budget of shadow rays, the same in both halves; the candidates how many lights a
   reservoir weighs for each of them (Step 13); the seed which random numbers are drawn (Step 6).
3. **Three extensions, three features**, as [Lesson 140](lesson:140#step-9)'s App A (Step 9 there):
   `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the first
   requires; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
   `ComputeOperations` asks that the queue family can also dispatch; drawing, asked for by default, stays asked for,
   and Step 11's blit needs it. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   a dark grey, a stand-in until Step 11 draws, and it goes on to its `FinalLayout()`. One command buffer, begun,
   recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `ThousandLights.hpp`; `main` returns what `FRG::Framework::Run` gives
   for `Apps::ThousandLights`.
2. `ThousandLights.hpp`: the class `ThousandLights`, final, in the namespace `Apps`, derived from
   `FRG::Framework::App`, with a constructor, the two overrides `Setup` and `ExecuteIteration`, and three `uint32_t`
   members: `samples_` of `4u`, `candidates_` of `32u` and `seed_` of `146u`.
3. `ThousandLights.cpp`: the constructor passes the name `"ThousandLights"` and a
   one-line brief to `App`, then calls `AddOption()` three times: `"samples"`, `"candidates"` and `"seed"`, each into its
   member, each with a line of help.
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
the class `Apps::ThousandLights`, derived from `FRG::Framework::App`, in `Source/ThousandLights.hpp` and `Source/ThousandLights.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 4, `candidates` 32 and `seed` 146 | the checks run with the defaults, and their ranges were measured with them; all 21 seeds tried passed (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame; `Submit` refuses a second call in a frame, and a frame with none is an error (the header).

@checks Stage 3 first looks for `Source/Shaders/lights.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 140's App A started the same way, with other options. `AddOption` takes the option's name without its dashes,
a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::ThousandLights>(argc, argv)

ThousandLights(): App("ThousandLights", "A floor under 1,024 lights: ...")
    AddOption("samples", "Shadow rays a pixel, ...", samples_)       4
    AddOption("candidates", "Lights a reservoir weighs ...", ...)   32
    AddOption("seed", "Mixed into every pixel's ...", seed_)       146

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

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source/Shaders/lights.comp`, which Step 11 writes.

## Step 10 · The scene, and a thousand lights {think}

@job
`BuildScene`: two bottom levels, the floor `MakePlane(12, 1)` and the ball `MakeSphere(1, 48, 24)`; five [[instances]],
the floor as it is, custom index 0, and the ball scaled and [[moved]] to each of the README's four balls, custom indices
1 to 4; the top level. `MakeBuffers`: the 1,024 lights, made by `MakeLight` from the README's formula, in a host
buffer for the shader to read; logged with their brightness added up. A bottom level or the top level that fails comes
back from `Setup` as its error; so does a buffer that cannot be made. The frame still clears to grey.

@idea
1. **The lights are not in the scene.** A light is a point: no camera ray can meet it, and a shadow ray stops just short
   of it (Step 12). So the top level holds the floor and the balls only, and the lights are numbers in a buffer, read
   by index: the shader's `lights.light[k]`.
2. **A sunflower of lights.** Light i sits at radius `3 sqrt((i + 0.5) / 1024)`, turned from the light before by the
   golden angle: the square root spreads them evenly over the disc, and the golden angle never lines them up in rows.
   Its colour is the hue of its angle, so the lights in one direction share a colour and the floor under them takes it.
3. **32 bytes a light.** `position` then `brightness`, `intensity` then `padding`: std430, the [[layout]] of the shader's
   buffer, starts a `vec3` on 16 bytes, so each `vec3` is followed by a `float` that fills its 16. A `static_assert`
   holds the C++ struct to the shader's 32. `brightness` is the luminance of the intensity: the target needs only that
   (Step 13).
4. **The bottom levels and [[instances]] as Lesson 140's.** The same two lambdas: a mesh into a bottom level, through
   `HostBuffer` ([Lesson 15](lesson:15)), `DescribeTriangles` and `BuildBottomLevel`; an [[instance]] from a `glm`
   matrix, copied column by column into `AsInstanceDesc` and made by `MakeInstance`
   ([Lesson 140](lesson:140#step-10), Step 10).

@plan
1. `ThousandLights.hpp`: `kLights` of `1024u`; the struct `Light`: `float` `position` of three, `brightness`,
   `intensity` of three, `padding`; private `BuildScene()` and `MakeBuffers()`; the members `floor_`, `ball_`, `scene_`
   and `lights_`.
2. `ThousandLights.cpp`, in an unnamed namespace: a `static_assert` that `Light` is `32u` bytes; `kBalls`, the four
   balls as `glm::vec4`, centre and radius; `MakeLight()`, given i: the radius, angle, height and hue of the README,
   the colour from the hue, the intensity `0.06f` times the colour, the brightness its luminance.
3. `Setup`: two more steps, `"scene"` and `"buffers"`.
4. `BuildScene`: Lesson 140's two lambdas; `MakePlane()` of `12.f` and `1u` into `floor_`, `MakeSphere()` of `1.f`,
   `48u` and `24u` into `ball_`; the floor with the identity and custom index `0u`; each ball `glm::scale()` by its
   radius of `glm::translate()` to its centre, custom index one more than its place in `kBalls`; `BuildTopLevel()` into
   `scene_`.
5. `MakeBuffers`: a `std::vector` of `MakeLight()` for i from 0 to 1023, their brightness added up;
   `Resources::HostBuffer()` of it, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"lights"`, into `lights_`; log
   the count and the total brightness.

@rules
the floor custom index 0 and the balls 1 to 4 at the README's centres and radii; the lights not in the scene | the shader takes a ball's centre as `kBalls[index - 1]` for its normal; the checks read the floor where these numbers put it, and the shadow in front of the biggest ball. Checked only by reading it.
each light 32 bytes, in the README's order | the shader reads `Light` in std430, a `vec3` and a `float` to each 16 bytes; another order or size reads every light after the first from the wrong bytes. Checked by the `static_assert` at build time.
the lights by the README's formula, intensity `0.06` times the colour | every region check's value comes from these lights; the ranges were measured with them (Step 6).

@checks Still stage 3.

@hint
Lesson 140's `BuildScene` is most of it, with one mesh fewer. The colour from a hue is three clamped broken lines,
the README's formula. The total brightness is only logged: nothing reads it.

@pseudo
kBalls = {(-1.3, 0.45, 0.3, 0.45), (1.2, 0.35, -0.5, 0.35),
          (0.2, 0.3, 1.4, 0.3), (-0.1, 0.4, -1.5, 0.4)}
MakeLight(i): radius = 3 sqrt((i + 0.5) / 1024); angle = 2.39996323 i
    height = 1 + 0.6 fract(0.7548777 i); hue = fract(angle / 2 pi)
    colour = clamp((|6h - 3| - 1, 2 - |6h - 2|, 2 - |6h - 4|), 0, 1)
    position (radius cos angle, height, radius sin angle)
    intensity 0.06 colour; brightness its luminance
BuildScene: floor = MakePlane(12, 1); ball = MakeSphere(1, 48, 24)
    add(identity, 0, floor)
    for i in 0..3: add(scale(translate(one, kBalls[i].xyz), kBalls[i].w),
                       1 + i, ball)
    scene_ = BuildTopLevel(records, "scene")
MakeBuffers: lights = MakeLight(0..1023); total += brightness
    lights_ = HostBuffer(lights, STORAGE_BUFFER, "lights")
    log "1024 lights, <total> brightness in all"

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene and the lights are first used at Step 11.

## Step 11 · The picture, the pipeline, and what each camera ray meets {think}

@job
`MakeBuffers` also checks the size (the width twice the height) and the options (`--samples` and `--candidates` at
least 1), each refused with `InvalidArgument`, and makes the picture: the target's size, `R8G8B8A8_UNORM`, storage and
transfer source. `MakePipeline`: the set, the picture at binding 0, the top level at 1, the lights at 2; the groups; the
pipeline from `Shaders/lights.comp` with 16 bytes of push constants. Each frame pushes its index, the seed, the samples
and the candidates; dispatches; blits the picture onto the target. `Shaders/lights.comp`, new: the README's first lines
and constants; each half's camera; what each camera ray meets, drawn flat in its albedo, and the sky where it meets
nothing.

@idea
1. **A picture of the app's own.** With `--window` the target cannot be written by a compute shader: it is a
   swapchain's `B8G8R8A8_UNORM` image, made without storage usage ([Lesson 37](lesson:37#step-16), Step 16; the
   offscreen target has storage usage, but the app runs with both).
   So the shader writes a storage image of the app's, in `GENERAL`, and a
   blit copies it onto the target, pixel for pixel.
2. **One set, one pipeline.** The picture, the scene and the lights at bindings 0, 1 and 2 for the compute stage;
   `DispatchFor` the target's size in groups of 8 by 8 ([Lesson 55](lesson:55)), checked by `ValidateDispatch`.
3. **Two cameras, one scene.** Each half's pixel gives `screen`, from -1 to 1 across its half; the ray leaves `kEye`
   along `forward` plus `screen` times `kTanHalf` along `right` and `up`. `Trace` asks one query: the custom index it
   committed and how far, or -1. The normal is +y on the floor and from the ball's centre on a ball.

@plan
1. `ThousandLights.hpp`: the struct `Push`: `uint32_t` `frame`, `seed`, `samples`, `candidates`; private
   `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `shade_` and `groups_`.
2. `ThousandLights.cpp`: `kGroup` of `8u`, a `static_assert` that `Push` is `16u` bytes; `Setup`: a fourth step,
   `"pipeline"`.
3. `MakeBuffers`, first: the two checks, each returning `Failed()` with `ErrorCode::InvalidArgument`; the picture by
   `Resources::ImageBuilder()`, its extent the target's, `VK_FORMAT_R8G8B8A8_UNORM`, usage
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, into `picture_`.
4. `MakePipeline`: the set layout of binding 0 a storage image, 1 an acceleration structure, 2 a storage buffer, all for
   the compute stage; an allocator of one set of one of each; the set; `DescriptorWriter()` of the picture's view in
   `VK_IMAGE_LAYOUT_GENERAL`, the scene's handle and the lights' buffer.
5. The groups, `DispatchFor()` of the target's size in groups of `kGroup` by `kGroup`; `ValidateDispatch()`, given the device's `QueryComputeLimits()`, its
   first problem returned as `NotSupported`; log the groups, the samples and the candidates; the pipeline by
   `ComputePipelineBuilder()` from `ShaderPath()` of `"Shaders/lights.comp"`, the set layout, one push range of the size
   of `Push`, into `shade_`.
6. `ExecuteIteration`, in place of the clear: a `Push` of the frame's `Index()`, `seed_`, `samples_` and `candidates_`;
   the picture from `UNDEFINED` to `GENERAL`; bind the pipeline and the set; `vkCmdPushConstants()`;
   `vkCmdDispatch()` of the groups; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to
   `TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the whole picture onto the whole target, `VK_FILTER_NEAREST`; the target
   to its `FinalLayout()`.
7. `lights.comp`: the README's first lines and constants; `Trace()`, as Lesson 140's; the struct `Surface` of `p`, `n`
   and `albedo`.
8. `main`: the pixel; outside the image, return. The half's width; `screen`; `forward`, `right`, `up` and the ray's
   direction as the README says. `Trace()` from `kEye`, `tmax` of `100.0`; nothing: `kSky`, and return. Else the
   [[surface]]'s point, normal and albedo; for now `imageStore()` of the albedo.

@rules
the picture `R8G8B8A8_UNORM`, storage and transfer source, blitted onto the target | the shader declares it `rgba8`, and with `--window` the target is a swapchain image, made without storage usage (Lesson 37, Step 16).
the set's three bindings and 16 bytes of push constants, as the README's shader declares them | the pipeline's [[layout]] must hold every binding and push constant the shader uses (`VUID-VkComputePipelineCreateInfo-layout-07988`, in the registries of 1.4.357 and 1.3.275). No run of these apps leaves one out: checked only by reading it.
each half its own camera on the same scene, from `kEye` towards `kLookAt` with `kTanHalf` | the checks read both halves at the same places: the grain and the floor's mean are read in the right half 256 columns from where they are read in the left. Checked only by reading it.

@checks The second passes by accident here, a flat colour having no grain: it fails again at Step 12 and passes for good at Step 13.

@hint
Lesson 140's `MakePipeline` and blit are the shape, with other bindings: here the scene is at binding 1, where Lesson
140 kept its average image, and the lights are at 2. The
camera is three cross products and one normalize; `screen.y` is subtracted, since rows go down and `up` goes up.

@pseudo
MakeBuffers, first: width == 2 height, samples and candidates >= 1,
    else InvalidArgument; picture_ = ImageBuilder(target's size,
    R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC, "picture")
MakePipeline: bindings 0 image, 1 scene, 2 buffer; one set, written
    groups = DispatchFor(size, 8 x 8); ValidateDispatch; log
    shade_ = pipeline "Shaders/lights.comp", push sizeof(Push)
ExecuteIteration: push = {Index(), seed_, samples_, candidates_}
    picture UNDEFINED -> GENERAL; bind, push, dispatch
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST; blit
    target -> FinalLayout(); end; submit

lights.comp main:
    screen = ((x mod half, y) + 0.5) / (half, height) * 2 - 1
    forward = normalize(kLookAt - kEye)
    right = normalize(cross(forward, (0, 1, 0))); up = cross(right, forward)
    view = normalize(forward + screen.x kTanHalf right
                     - screen.y kTanHalf up)
    hit = Trace(kEye, view, 100, t); nothing: kSky; return
    s.p = kEye + t view; s.n = floor ? +y : normalize(p - ball's centre)
    s.albedo = floor ? kFloorAlbedo : kBallAlbedo
    imageStore(s.albedo, 1)            (for now)

@mine

@seen Every stage runs now. Both halves show the same scene, flat: the grey floor, 0.5020, its far edge against the dark sky, and the four balls lighter. 1 of 6: "A reservoir's shadow rays leave less grain" passes by accident, since a flat colour has no grain at all.

## Step 12 · One light a shadow ray, chosen uniformly {think}

@job
`lights.comp`: each pixel's light by next event estimation, in both halves, one light a shadow ray. `samples` times: a
light chosen uniformly, `min(floor(u x 1024), 1023)`; its contribution `albedo / pi x intensity x cos(theta) / d^2`,
nothing if `cos(theta)` is 0 or below; if that is not nothing and a shadow ray to the light meets nothing, add it
times 1,024. The pixel is the sum over `samples`, each channel at most 1.

@idea
1. **The light at a point is a sum over 1,024 lights.** Each light's term is its contribution times whether it can be
   seen: Step 1's `c_k x V_k`, with colour. Lesson 140's next event estimation, for a point light: no point to choose
   on the light, so no area and no second cosine; `cos(theta)` at the [[surface]] and `1 / d^2`.
2. **One light, divided by its chance.** A sample that picks a light with the chance p and divides its term by p
   averages the whole sum: each term comes up p of the time and counts `1 / p` times over. Uniformly, p is 1 / 1,024:
   a light that is seen counts 1,024 times.
3. **The shadow ray**, [Lesson 129](lesson:129#step-10)'s (Step 10 there): from `OffsetRayOrigin` of the point
   ([Lesson 129](lesson:129#step-8), Step 8), so it does not meet the [[surface]] it leaves, along `d / |d|`, and
   `tmax` just short of the light, `|d| x (1 - 1e-4)`.
4. **The random numbers**, Lesson 139's PCG in GLSL ([Lesson 139](lesson:139#step-10), Steps 8 to 10): one stream a
   pixel, from `PixelRng` of its x, y, the width, and the frame mixed with the seed.

@plan
1. `lights.comp`: `PcgHash()`, `NextUint()`, `NextFloat()` and `PixelRng()`, Lesson 139's four in GLSL;
   `OffsetRayOrigin()`, Lesson 129's, in GLSL; a fourth member of `Surface`, `origin`.
2. `Unshadowed()`, given the [[surface]] and k: `toLight`, the light's position less the origin; `d2`, its length
   squared; `cosTheta`, the normal's `dot()` with `toLight` over `sqrt()` of `d2`; 0 or below: return nothing; else the
   albedo over `kPi` times the light's intensity times `cosTheta`, over `d2`.
3. `Visible()`, given the [[surface]] and k: `toLight`, its length `d`; return whether `Trace()` from the origin along
   `toLight` over `d`, `tmax` of `d` times one less `0.0001`, meets nothing.
4. `main`, in place of the flat colour: the origin, `OffsetRayOrigin()` of the point and normal; the stream,
   `PixelRng()` of the pixel, the width, and the frame plus `65536u` times the seed; a sum from 0.
5. `samples` times: k, the smaller of `NextFloat()` times 1024, as a `uint`, and 1023; `c` the `Unshadowed()` of k; if
   `c` is not nothing and `Visible()`, add `c` times 1024.
6. `imageStore()` of the sum over `samples`, clamped to at most 1.

@rules
the sample divided by its light's chance: times 1,024 | measured with the 1,024 left out: the left floor 0.0001, black, and "A light chosen uniformly counts 1,024 times" fails (run a10).
the contribution `albedo / pi x intensity x cos(theta) / d^2` | measured without `cos(theta)`: the floor beyond the lights 0.2912; with `d` for `d^2` 0.3725; "Light falls off with cos(theta) over d squared" fails each time (runs a11, a12).
a shadow ray for every light counted, from `OffsetRayOrigin` | measured with none: the floor in front of the biggest ball 0.5560, and "The balls cast shadows" fails (run a13). The offset is checked only by reading it.
`tmax` just short of the light | the light is a point and not in the scene, so a ray run on past it, to 100, meets nothing more: the picture the same, pixel for pixel (run a14). Checked only by reading it; Lesson 140's lamp was in the scene, and there it mattered.

@checks

@hint
Lesson 140's `LampSeen` is the shape, with less to it: a point light has no area to choose a point in and no cosine of
its own. `c != vec3(0.0)` skips the shadow ray for a light behind the [[surface]].

@pseudo
Unshadowed(s, k): toLight = light[k].position - s.origin; d2 = dot
    cosTheta = dot(s.n, toLight) / sqrt(d2); <= 0: return 0
    return s.albedo / kPi * light[k].intensity * cosTheta / d2
Visible(s, k): toLight; d = length
    return Trace(s.origin, toLight / d, d * (1 - 1e-4)) < 0

main, after the surface:
    s.origin = OffsetRayOrigin(s.p, s.n)
    rng = PixelRng(x, y, width, frame + 65536 seed); sum = 0
    repeat samples times:
        k = min(uint(NextFloat(rng) * 1024), 1023)
        c = Unshadowed(s, k)
        if c != 0 and Visible(s, k): sum += c * 1024
    imageStore(clamp(sum / samples, 0, 1), 1)

@mine

@seen Both halves are lit by the 1,024 lights, one chosen uniformly a shadow ray, and look alike: a wheel of colour, grainy, and the balls' soft shadows. 4 of 6: the right floor's grain is 0.2185 and its mean 0.3311, the left half's numbers, until Step 13.

## Step 13 · The reservoir, on the right {think}

@job
`lights.comp`: the right half chooses each shadow ray's light by resampled importance sampling. Lesson 145's
`UpdateReservoir` and `FinalizeReservoir` in GLSL, on a struct `Reservoir`; `Target`, a light's target at the point.
For each shadow ray in the right half: a reservoir, empty; `candidates` times, a light drawn uniformly and offered with
the weight `target x 1024`; finalised; if `W` is above 0 and the kept light is seen, add its contribution times `W`.
The left half is Step 12's.

@idea
1. **Choose by what a light gives here.** A uniform choice wastes most shadow rays on lights far away or off to the
   side. Choosing in proportion to each light's contribution would waste none, but needs all 1,024 added up for every
   ray. RIS gets close for the price of a few multiplications a candidate (Step 2): draw M lights uniformly, weigh each
   by its target over its chance, `p_hat / p`, keep one in proportion to its weight.
2. **The target** is what a light gives the point with no shadow: `brightness x cos(theta) / d^2`, the luminance of
   Step 12's contribution without `albedo / pi`. That factor is the same for every light at this point, and a target
   need only be in proportion: `W` divides it out again. No shadow ray: that is what keeps a candidate cheap.
3. **The reservoir**, Lesson 145's in GLSL ([Lesson 145](lesson:145#step-8), Step 8): the weight added to the sum and
   the count first, then the candidate kept when `u x sum < weight`, a multiplication, which every GPU rounds alike.
   Then `FinalizeReservoir` ([Lesson 145](lesson:145#step-9), Step 9): `W = sum / (count x target kept)`, and 0 when
   nothing was kept. `sample` is a word GLSL keeps for itself, so the kept light is `kept`.
4. **One shadow ray, for the light kept**, weighed by `W`: `c x V x W` is an unbiased estimate of the light at the
   point (Lesson 145, Step 2). Same rays as the left half, far less grain.

@figure ris

@plan
1. `lights.comp`: the struct `Reservoir`: `uint` `kept`, `float` `targetPdf`, `weightSum`, `uint` `count`, `float`
   `contributionWeight`; `UpdateReservoir()`, given it `inout`, the candidate, the weight, the target and u: the weight
   added to the sum, the count one more; if u times the sum is below the weight, keep the candidate and its target and
   return `true`; else `false`. `FinalizeReservoir()`, given it `inout`: `W` the sum over the count times the target, or
   0 when the count is 0 or the target 0 or below.
2. `Target()`, given the [[surface]] and k: `toLight`, `d2`; the light's brightness times the larger of 0 and the cosine,
   over `d2`.
3. `main`: `reservoir`, whether the pixel's x is at least the half's width.
4. In the loop, the left half: Step 12's sample, then `continue`.
5. The right half: a `Reservoir` of zeros; `candidates` times: k drawn as on the left, its `Target()`, then
   `UpdateReservoir()` of k, the target times 1024, the target and the next `NextFloat()`. Then `FinalizeReservoir()`;
   if `W` is above 0 and `Visible()` of the kept light, add `Unshadowed()` of it times `W`.

@rules
each candidate weighed by its target over its chance: `target x 1024` | measured with the target alone: every weight, and `W`, 1,024 times too small, the right floor 0.0000; "The reservoir's W weighs the light it kept" fails (run a06).
the weight added to the sum first, then kept when `u x sum < weight` | measured with the test reversed, kept when `u x sum` is above the weight: the right floor 0.5578, and the check fails (run a07). With the weight added after the test, Step 4's bias: here the right floor came out 0.3969 against 0.4009, inside the 0.3946 to 0.4090 of the correct app's 21 seeds (Step 6), so one render does not show it, and every check passes (run a08). Checked here only by reading it; Lesson 145's engine test "Each candidate is kept in proportion to its weight" catches it.
`W = sum / (count x target kept)`, 0 when nothing was kept | measured without the count: the right floor 0.7921, and the check fails (run a05). Without the guard, a reservoir that kept nothing divides 0 by 0, a NaN on the course's GPU; a NaN is not above 0 either, so the test before the shadow ray skipped it, and the picture came out the same, pixel for pixel (run a09); another GPU need not treat a NaN so (Step 7). Checked here only by reading it; App B's checks catch it (Step 18).
the target the light's brightness times `cos(theta) / d^2` | measured with the brightness alone: still unbiased before a pixel is clamped at 1, but blind to where the light is; the right floor's grain 0.1901 and its mean 0.3694, lower as the left half's is (Step 6), and "A reservoir's shadow rays leave less grain" fails (run a03).
the sample the kept light's contribution times `W`, not its target times `W` | measured with the target: the right floor white, 1.0000 (run a04).
the reservoir on the right only | measured with it on the left too: the left floor's grain 0.0915, and "Lights chosen uniformly leave more grain" fails (run a02); with no reservoir on the right, its grain 0.2185 (run a01).

@checks

@hint
Lesson 145's two functions are four lines each; `inout` is GLSL's reference. The trap is the order inside
`UpdateReservoir`: the sum first, then the test. Draw the candidate's own number and its keep test's number one after
the other, as the README says.

@pseudo
UpdateReservoir(inout r, candidate, weight, targetPdf, u):
    r.weightSum += weight; r.count += 1
    if u * r.weightSum < weight: r.kept = candidate
        r.targetPdf = targetPdf; return true
    return false
FinalizeReservoir(inout r): r.contributionWeight =
    count == 0 or targetPdf <= 0 ? 0 : weightSum / (count * targetPdf)
Target(s, k): brightness * max(cos(theta), 0) / d2

main: reservoir = x >= half
    in the loop, left: Step 12's sample; continue
    right: r = zeros
        repeat candidates times: k = uniform; t = Target(s, k)
            UpdateReservoir(r, k, t * 1024, t, NextFloat(rng))
        FinalizeReservoir(r)
        if W > 0 and Visible(s, r.kept):
            sum += Unshadowed(s, r.kept) * W

@mine

@seen All five stages pass, 6 of 6: App A is done. The right half is smooth where the left is grainy: the right floor's grain 0.0932, the left's 0.2245, for the same 4 shadow rays a pixel.

## Step 14 · App B: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `ReservoirDebug.hpp` and `ReservoirDebug.cpp`. The
class `Apps::ReservoirDebug` declares two options of its own, `--candidates` (lamps a reservoir weighs, 32) and
`--seed` (mixed into every pixel's random numbers, 146); makes the same device as App A's Step 9; and each frame clears
the target to one dark grey and leaves it in the layout the framework expects.

@idea
1. **The same start as App A.** The class, `main`'s one line, two options declared in the constructor, and one step of
   `Setup`, the device: the three extensions and three features of ray queries (Step 9).
2. **The frame starts from nothing**, as in Step 9: the target from `UNDEFINED`, cleared, on to its `FinalLayout()`, and
   one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `ReservoirDebug.hpp`; `main` returns what `FRG::Framework::Run` gives
   for `Apps::ReservoirDebug`.
2. `ReservoirDebug.hpp`: the class `ReservoirDebug`, final, in the namespace `Apps`, derived from
   `FRG::Framework::App`, with a constructor, `Setup`, `ExecuteIteration`, and two `uint32_t` members, `candidates_` of
   `32u` and `seed_` of `146u`.
3. `ReservoirDebug.cpp`: the constructor passes `"ReservoirDebug"` and a brief to
   `App`, then `AddOption()` of `"candidates"` and of `"seed"`.
4. `Setup`: `RunSteps()` of one step, `"device"`, as Step 9's.
5. `ExecuteIteration`: as Step 9's: begin, the target to `TRANSFER_DST_OPTIMAL`, cleared to `0.1f` grey, on to its
   `FinalLayout()`, end, and return what `Submit()` returns.

@rules
the class `Apps::ReservoirDebug` in `Source/ReservoirDebug.hpp` and `Source/ReservoirDebug.cpp`; the options `candidates` 32 and `seed` 146 | the README's names; the checks run with the defaults, and all 21 seeds tried passed (Step 6).
the three extensions and the three features | the shader asks ray queries for its camera rays and shadow rays, as in Step 9.

@checks Stage 3 first looks for `Source/Shaders/reservoirs.comp`, which Step 15 writes: no check is read until then.

@hint
Step 9's files, with two options in place of three and the class's own name.

@pseudo
main: return Run<Apps::ReservoirDebug>(argc, argv)
ReservoirDebug(): App("ReservoirDebug", "64 little lamps, ...")
    AddOption("candidates", "Lamps a reservoir weighs", candidates_)   32
    AddOption("seed", "Mixed into every pixel's ...", seed_)          146
Setup: RunSteps("Setup", {"device": as Step 9})
ExecuteIteration: as Step 9: clear the target to grey, FinalLayout(), submit

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source/Shaders/reservoirs.comp`, which Step 15 writes.

## Step 15 · The floor, three blocks, the buffers, and the view from above {think}

@job
`BuildScene`: two bottom levels, the floor `MakePlane(8, 1)` and the block `MakeCube(1)`; four [[instances]], the floor
as it is, custom index 0, and the cube scaled by (0.3, 0.2, 0.3) and [[moved]] to the README's three places, custom
indices 1 to 3; the top level. `MakeBuffers`: the checks of size and options, the picture as App A's, and three host
buffers, all empty for now: the lamp table, 48 `Lamp`s; the list, one `LightList`; the reservoirs, one
`PathTracing::GpuReservoir` for each pixel of the left half. `MakePipeline`: the set of five bindings, the groups, the
pipeline from `Shaders/reservoirs.comp` with 24 bytes of push constants. Each frame pushes its index, the seed, a count
of 0, the candidates, pass 0 and no tiles; dispatches; blits. `Shaders/reservoirs.comp`, new: the README's first lines
and constants and `Trace`; each pixel looks straight down at its point of the floor, x and z from -2 to 2 in each half,
and draws what it meets flat, in its albedo.

@idea
1. **The lamps are not in the scene**, as App A's lights: points, met by no ray. The top level holds the floor and the
   blocks, and the lamps live in a table the shader reads by index (Step 16).
2. **Three buffers, made now and filled later.** The table holds a lamp a slot: 48 slots, the 40 lamps lit plus the 8
   changed a frame times the 1 frame in flight, as [Lesson 41](lesson:41#step-5) sizes a table (Step 5 there); the
   `BindlessIndexAllocator` member, made with those numbers, says the size. The list holds the slots of the lamps lit.
   The reservoirs are 16 bytes a pixel, Lesson 145's `GpuReservoir`: the same struct in C++, from the engine's header,
   and in GLSL, so the CPU can read what the shader wrote (Step 18). A `static_assert` holds each struct to the
   shader's size.
3. **A [[view]] from straight above.** Each half's pixel is a point (x, z) of the floor, its centre from -2 to 2: a ray
   from height 5 straight down. Every [[surface]] seen faces up, the floor and the blocks' tops, so the normal is +y
   everywhere.
4. **The rest is App A's**: the bottom levels and [[instances]] as Step 10, the picture, the set, the pipeline and the
   blit as Step 11. For now there is one pass, and it draws both halves.

@plan
1. `ReservoirDebug.hpp`: `kFixtures` of `64u`, `kLit` of `40u`, `kChanged` of `8u`; the structs `Lamp`, `LightList` and
   `Push` as the README gives them; private `BuildScene()`, `MakeBuffers()`, `MakePipeline()`; the members `floor_`,
   `block_`, `scene_`, `picture_`, `table_`, `list_`, `reservoirs_`, `slots_` (a `BindlessIndexAllocator` of `kLit` plus
   `kChanged` times one, and one frame in flight), `setLayout_`, `sets_`, `set_`, `shade_`, `groups_`.
2. `ReservoirDebug.cpp`: `kGroup` of `8u`; four `static_assert`s: `Lamp` `32u` bytes, `LightList` `256u`, `Push`
   `24u`, `GpuReservoir` `16u`; `kBlocks`, the three centres. `Setup`: `"scene"`, `"buffers"`, `"pipeline"`.
3. `BuildScene`: Step 10's lambdas; `MakePlane()` of `8.f` and `1u`, `MakeCube()` of `1.f`; the floor, custom index
   `0u`; each block `glm::scale()` by `0.3f`, `0.2f`, `0.3f` of `glm::translate()` to its centre, custom index one
   more than its place; `BuildTopLevel()`.
4. `MakeBuffers`: the width twice the height, and `candidates_` not 0, else `InvalidArgument`; the picture as Step 11's;
   `HostBuffer()` of `slots_.Capacity()` empty lamps into `table_`, of one empty `LightList` into `list_`, of half the
   width times the height empty `GpuReservoir`s into `reservoirs_`, each `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`; log the
   table's slots and the reservoirs.
5. `MakePipeline`: bindings 0 a storage image, 1 an acceleration structure, 2 to 4 storage buffers; one set of them,
   written: the picture, the scene, the table, the list, the reservoirs. The groups as Step 11's, logged; the pipeline
   from `"Shaders/reservoirs.comp"` with a push range of the size of `Push`.
6. `ExecuteIteration`, in place of the clear: a `Push` of the frame's `Index()`, `seed_`, `0u`, `candidates_`, `0u` and
   `0u`; the picture to `GENERAL`, bind, push, dispatch, the picture to `TRANSFER_SRC_OPTIMAL`, the blit, the target to
   its `FinalLayout()`.
7. `reservoirs.comp`: the README's first lines and constants; `Trace()`, as App A's. `main`: the pixel; outside,
   return. `local`, the pixel in its half; `at`, its point of the floor. `Trace()` from (at.x, `5.0`, at.y) straight
   down, `tmax` `10.0`; the albedo of what it met; `imageStore()` of it.

@rules
the floor custom index 0 and the blocks 1 to 3 at the README's places, 0.2 high | the checks read the floor where these numbers put it; the lamps hang from 0.4 up, above every block. Checked only by reading it.
the table 48 slots, `BindlessIndexAllocator(48, 1)` | the 40 lit and the 8 changed a frame times 1 frame in flight: measured with 40 slots, the second frame finds none for row 5, "the lamp table is full: no slot for lamp 40", and stage 4 stops (run b08).
the reservoirs Lesson 145's 16 bytes, in C++ `PathTracing::GpuReservoir` and in GLSL the README's `StoredReservoir`, one for each pixel of the left half, row by row | pass 1 and the CPU read what pass 0 wrote by the same index and the same [[layout]]; the `static_assert` holds the size; the index is checked only by reading it.
each half x and z from -2 to 2, from straight above | the checks' regions are places on this floor: the strips under rows 2 and 5, the floor round fixture 45. Checked only by reading it.

@checks The second passes by accident here, the flat floor's 0.6 lying inside its range: Step 17 is the step it checks.

@hint
Step 10's `BuildScene` and Step 11's `MakePipeline` are most of it. The [[view]] needs no camera: `at` is the pixel's
point of the floor, and the ray goes straight down from above it.

@pseudo
BuildScene: floor = MakePlane(8, 1); block = MakeCube(1)
    add(identity, 0, floor); for i in 0..2:
        add(scale(translate(one, kBlocks[i]), (0.3, 0.2, 0.3)), 1 + i,
            block)
MakeBuffers: the checks; picture_ as Step 11's
    table_ = HostBuffer(slots_.Capacity() Lamps); list_ = one LightList
    reservoirs_ = HostBuffer(width / 2 x height GpuReservoirs)
MakePipeline: bindings 0 image, 1 scene, 2 3 4 storage buffers;
    groups; pipeline "Shaders/reservoirs.comp", push sizeof(Push)
ExecuteIteration: push = {Index(), seed_, 0, candidates_, 0, 0}
    dispatch; blit

reservoirs.comp main:
    local = (x mod half, y)
    at = ((local + 0.5) / (half, height) * 2 - 1) * kHalfView
    hit = Trace((at.x, 5, at.y), (0, -1, 0), 10, t)
    albedo = floor ? kFloorAlbedo : kBlockAlbedo
    imageStore(albedo, 1)          (for now)

@mine

@seen Every stage runs now. Both halves show the grey floor and the three blocks from above, flat. 1 of 13: "The heat-map is hottest round a bright lamp" passes by accident, since the flat floor there is 0.6, inside its range.

## Step 16 · The lamps' table: slots handed out and taken back {think}

@job
The lamps, in the table, by slot. `FixtureLamp` makes fixture f's lamp from the README's formula. `LightRow` lights
a row: for each of its 8 fixtures, `Acquire` a slot (none: `OutOfMemory`, "the lamp table is full: no slot for lamp
F"), write the lamp into the table at that slot, keep the slot beside the fixture. `DarkenRow` puts a row out:
`Release` each slot (refused: `InvalidArgument`) and forget it. `WriteList` writes every lit fixture's slot, in
fixture order, flushes the table and the list, and returns the count. Each frame: frame 0 lights rows 0 to 4, every
later frame k puts out row `(k - 1) mod 8` and lights row `(k + 4) mod 8`; the list; a log line; the count in the push
constants; after the submit, `EndFrame`. The shader draws each lit lamp as a dot of its colour.

@idea
1. **An index in place of a binding.** The shader reads lamps by their slot in one buffer, [Lesson 41](lesson:41#step-1)'s
   idea (Step 1 there): lamps come and go without a new set or a new pipeline, and the shader reads only the lit ones,
   through the list.
2. **A slot waits before it is reused.** A slot given back may still be read by a frame in flight, so
   `BindlessIndexAllocator` gives it out again only after `EndFrame` has been called for those frames
   ([Lesson 41](lesson:41#step-2), Step 2). Here the framework waits for every frame before the next
   ([Lesson 37](lesson:37#step-19), Step 19), so 1 frame in flight: a slot released in frame k is free again in frame
   k + 1. That is why the table has 8 slots to spare: in frame 1, row 0's slots wait, and row 5 takes 40 to 47, which
   no lamp has had; in frame 2 row 6 takes row 0's old slots.
3. **The list is made from the fixtures, not from slot numbers.** After a few frames the lit lamps' slots are not 0
   to 39: row 5 sits in 40 to 47, and the slots of rows put out still hold their old lamps, since nothing clears them.
   Only the slots kept beside the lit fixtures are right.

@figure slots

@plan
1. `ReservoirDebug.hpp`: `kNone` of `~0u`; private `LightRow()`, `DarkenRow()` and `WriteList()`, which returns a
   `Result` of a `uint32_t`; the member `slotOf_`, a `std::array` of `kFixtures` slots.
2. `ReservoirDebug.cpp`: `kRows` of `8u`; `FixtureLamp()` as the README gives it. The constructor fills `slotOf_` with
   `kNone`.
3. `LightRow()`, for each fixture of the row: `Acquire()`; none: `Failed()` with `ErrorCode::OutOfMemory`. Write the
   lamp into `table_` at the slot times the size of `Lamp`; keep the slot in `slotOf_`.
4. `DarkenRow()`, for each fixture of the row: `Release()` its slot; refused: `Failed()` with
   `ErrorCode::InvalidArgument`. Set its slot to `kNone`.
5. `WriteList()`: a `LightList`; every fixture whose slot is not `kNone`, its slot next; write it into `list_`;
   `Flush()` the table and the list; return the count.
6. `ExecuteIteration`, first: k, the frame's `Index()`; the rows as the job says; `WriteList()`; log the count and
   `Pending()`; the push's count is the count. After the submit, `EndFrame()`, then return success.
7. `reservoirs.comp`: after the albedo, for each of the list's first `count` lamps: if `distance()` from `at` to its x
   and z is below `kMarker`, the pixel is its intensity over its largest channel.

@rules
`EndFrame` once a frame, after the submit | measured without it: no slot given back ever comes free, and the third frame finds the table full, "no slot for lamp 48"; stage 4 stops (run b07).
the list built every frame from the lit fixtures' slots | measured with the list taken as slots 0 to 39: row 5, in slots 40 to 47, is dark, the strip under it 0.0340, and "The lamps lit in fresh slots shine" fails; row 2's old slots shine, the strip under row 2 0.2240, and "The lamps put out are out" fails (run b05).
a slot forgotten when it is given back | measured with the fixture keeping its old slot: the lamp put out stays in the list, still in the table, and shines; the strip under row 2 0.2235, and "The lamps put out are out" fails (run b06).

@checks

@hint
Lesson 140's App B ran the same table by columns (Lesson 140, Step 17); here a row is fixtures `8 r` to `8 r + 7`.
`Write` takes bytes and an offset; `std::as_bytes` of a one-element `std::span` gives the bytes.

@pseudo
LightRow(row): for f in 8 row .. 8 row + 7:
    slot = slots_.Acquire(); none: OutOfMemory "the lamp table is full..."
    table_.Write(bytes of FixtureLamp(f), slot * sizeof(Lamp))
    slotOf_[f] = slot
DarkenRow(row): for f: Release(slotOf_[f]) else InvalidArgument
    slotOf_[f] = kNone
WriteList: list.slot[count++] = slotOf_[f] for every lit f
    write; flush table and list; return count
ExecuteIteration: k = Index()
    k == 0: LightRow(0..4); else DarkenRow((k - 1) mod 8),
        LightRow((k + 4) mod 8)
    count = WriteList(); log; push.count = count
    ... submit; slots_.EndFrame(); return Ok
reservoirs.comp: a lit lamp within kMarker of at: its colour

@mine

@seen The lamps appear over the flat floor, in both halves: 40 dots in their colours, rows 3 to 7; rows 0 to 2 were put out in frames 1 to 3. The log says 40 lamps lit in every frame, 0 slots waiting in frame 0 and 8 from frame 1 on (the finished app's lines are in `renders/frame0.out`). Still 1 of 13: the floor is not lit yet.

## Step 17 · One reservoir a pixel, and the heat-map {think}

@job
`reservoirs.comp`, in two passes. Pass 0, the left half: for each pixel, Lesson 145's reservoir over `candidates`
lamps drawn uniformly from the list, each weighed by its target over its chance, `1 / count`; stored in the buffer at
the pixel's index as (the slot kept, the sum, the count, `W`); one shadow ray to the lamp kept, its light times `W`.
Pass 1, the right half: the reservoir at the same index, drawn as `Heat(weightSum / count / kHeatScale)`, or `kEmpty`
when `W` is 0. The app dispatches twice, with a barrier between, pushing pass 0 and then pass 1.

@idea
1. **The same RIS as App A**, over the lit lamps: the candidates' chance is `1 / count`, so each weight is
   `target x count`. A lamp's light here has a falloff, 1 near it, smoothly 0 at its range: the target has it too, so a
   lamp out of reach is never kept. Where no lit lamp reaches, every target is 0, nothing is kept, and `W` must be 0.
2. **The reservoir is kept.** Pass 0 writes it to the buffer, 16 bytes; pass 1 reads it back by the same index. That is
   what a renderer that reuses reservoirs does (Lesson 148): the reservoir outlives its pass. And what is stored can be
   looked at.
3. **What the heat-map shows.** `weightSum / count` is the mean of the candidates' weights: the reservoir's own estimate
   of all the light that could reach the point, in the target's units. `W` is that over the kept lamp's target, and
   the pixel is the kept lamp's light times `W`: the reservoir's estimate, carried by one lamp and one shadow ray. Hot
   round a bright lamp, cool between lamps, dark blue where nothing was kept. Round a bright lamp it is speckled white
   and dark: 32 candidates drawn from 40 lamps include a given lamp only 1 - (39 / 40)^32, 55.5%, of the time, and a
   reservoir that missed the bright lamp sees far less light. That speckle, one pixel to the next, is what reuse
   smooths out (Lesson 148): a pixel borrows its neighbours' candidates.
4. **A barrier between the passes.** Pass 1 reads what pass 0 wrote: [Lesson 26](lesson:26#step-25)'s
   `RecordMemoryBarrier` (Step 25 there), from the compute shader's storage writes to its storage reads and writes.

@figure passes

@plan
1. `ReservoirDebug.cpp`: include `Sync/Sync.hpp`. `ExecuteIteration`, after the first dispatch: the barrier from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage with
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; the push's `pass` `1u`, pushed
   again; the second dispatch.
2. `reservoirs.comp`: Lesson 139's four functions, Lesson 129's `OffsetRayOrigin()`, and the struct `Reservoir` with
   `UpdateReservoir()` and `FinalizeReservoir()`, as App A's.
3. `Falloff()`, given d and the range: x, 1 less d over the range to the fourth, clamped to 0 to 1; return x squared.
4. `Unshadowed()` and `Target()`, given the origin and a slot, as App A's for a normal straight up, each times
   `Falloff()`; `Visible()` as App A's; `Heat()` as the README gives it.
5. `main`: `left`, the pixel's x below the half's width; if `left` and pass 0 disagree, return. `index`, the row times
   the half's width plus the column in the half.
6. Pass 1: the reservoir at `index`; `W` above 0: `Heat()` of the sum over the count over `kHeatScale`; else `kEmpty`;
   `imageStore()`, return.
7. Pass 0, after the albedo: the origin, `OffsetRayOrigin()` of the point and +y; the stream; a `Reservoir` of zeros;
   `candidates` times while the count is above 0: an entry of the list, the smaller of a `NextFloat()` times the count
   and the count less one; its slot; `UpdateReservoir()` of the slot, its target times the count, the target and the
   next `NextFloat()`. `FinalizeReservoir()`; store it at `index` as a `StoredReservoir`.
8. The colour: if `W` is above 0 and `Visible()` of the kept slot, its `Unshadowed()` times `W`, else black; then the
   lamps' dots as before.

@rules
each candidate weighed by its target times `count` | measured with the target alone: the heat-map round fixture 45 0.0267 and between the lamps 0.0070, the floor 0.0222, the strip under row 5 0.0407; four checks fail (run b02).
the target with `cos(theta) / d^2` and the falloff | measured with the lamp's brightness alone: every lamp wanted everywhere, the heat-map white even where no lamp reaches, the pixel at the top white; "A reservoir that kept nothing is drawn as nothing" and both heat-map checks fail (run b01).
`W = sum / (count x target kept)` | measured without the count: the floor 0.9045, and "The floor is lit through W" fails (run b03). The heat-map does not use `W` but for whether it is above 0, so it stays right.
`W` 0 when nothing was kept: the guard | measured without it: where no lamp reaches `W` is 0 / 0, a NaN on the course's GPU; not above 0, so both halves drew what they drew with the guard, pixel for pixel but tile 0 of Step 18, and only Step 18's checks found it (run b04). Another GPU need not treat a NaN so (Step 7).
every pixel of the left half writes its reservoir, every frame | pass 1 and the CPU read the whole buffer; a reservoir not written would be the last frame's, for lamps that may have gone out. Checked only by reading it.
the barrier between the passes, its destination reads and writes | measured without it: the validation layer (1.4.357) reports a `WRITE_AFTER_WRITE` hazard at the second dispatch, on the picture and on the reservoirs, twice a frame; the framework's messenger lets each dispatch go on, the picture is captured all the same, and stage 4 fails on the 8 errors counted at the end (run b16). The shader holds a store to both, whichever pass runs it, and the layer, with the setting `syncval_shader_accesses_heuristic` that the framework turns on, goes by the stores a shader holds, not by the pixels a pass writes ([Lesson 68](lesson:68#step-4), Step 4 there): so the barrier makes pass 0's writes finish before pass 1's reads and writes.

@checks "The heat-map is hottest round a bright lamp" has passed by accident since Step 15; from this step on it passes for what it checks.

@hint
App A's Step 13 is most of the shader: the light comes from the table by slot, and the chance is `1 / count`. The
`StoredReservoir` takes the four numbers in its own order: kept, sum, count, `W`.

@pseudo
main: left = x < half; if left != (pass == 0): return
    index = y * half + local.x
    pass 1: r = reservoirs[index]
        colour = W > 0 ? Heat(weightSum / count / kHeatScale) : kEmpty
        imageStore; return
    pass 0, after the albedo:
        origin = OffsetRayOrigin(p, +y); rng = PixelRng(...)
        r = zeros; repeat candidates times (count > 0):
            s = list.slot[min(uint(u * count), count - 1)]
            t = Target(origin, s)
            UpdateReservoir(r, s, t * count, t, NextFloat(rng))
        FinalizeReservoir(r); reservoirs[index] = (kept, sum, count, W)
        colour = W > 0 and Visible(origin, kept) ?
                 Unshadowed(origin, albedo, kept) * W : 0
        the lamps' dots; imageStore
ExecuteIteration: dispatch pass 0; RecordMemoryBarrier(write ->
    read, write); push.pass = 1; push; dispatch

@mine

@seen The left half is the floor lit through the reservoirs, one shadow ray a pixel: pools of colour round the lamps, white round the bright ones, and black at the top, where rows 0 to 2 are out. The right half is the heat-map of the same buffer: white and speckled round the bright lamps, red between, dark blue at the top. 6 of 13: every check but the seven tiles, which are not drawn yet.

## Step 18 · Every reservoir checked, by hand {think}

@job
`Problems` gives a reservoir's problems, a bit each: `kNotFinite`, `kNegative`, `kLampNotLit`, `kCountOverCap`,
`kWeightWithoutCount`, as the README's table says. `CheckReservoirs`, at the start of every frame, before the lamps
change. Frame 0 has no lamp lit and no reservoir yet: nothing is checked, and every tile stays grey. From frame 1 on:
which slots hold a lit lamp; the checks tried on the README's six reservoirs made on purpose, tiles 1 to 6 green when
each gets exactly its problems; the last frame's reservoirs read back, `Invalidate` and the buffer's mapped memory,
every one checked, tile 0 green when none has a problem; logged. The tiles go in the push
constants, two bits each, and pass 1 draws them along the bottom of the right half. After the second dispatch, a host
read barrier, so the CPU may read the reservoirs.

@idea
1. **A NaN does not show.** Step 17's guard, left out, gave a NaN wherever no lamp reaches, and both halves looked right:
   on the course's GPU a NaN is not above 0, so the shader's own tests skipped it (Step 7 says what Vulkan leaves open). A renderer that reuses reservoirs would carry it to the
   neighbours and the next frame (Lesson 148). It is cheaper to find in the buffer than in a picture: Lesson 149's
   five rules for a reservoir ([Lesson 149](lesson:149#step-2), Step 2 there), written by hand here.
2. **One rule made stricter.** Lesson 149 asks whether the light is a light at all, its index below the count. Here a
   reservoir keeps a slot, and a slot can be in the table and hold a lamp put out: the check asks whether the slot held a
   lamp lit when the reservoir was made. So the reservoirs of frame k are checked at the start of frame k + 1, before
   its lamps change: the framework has waited for frame k's fence, and its lamps are still the lit ones.
3. **A check must be checked.** On a correct app every check passes, whatever it tests: a check that tests nothing
   passes too. So the checks are also tried on six reservoirs made wrong one way each, and on one empty and healthy:
   each must get exactly its own problem, the empty one none.
4. **The CPU reads what the GPU wrote.** [Lesson 26](lesson:26#step-15)'s `RecordHostReadBarrier` (Step 15 there)
   makes the shader's writes visible to the host after the fence; `Invalidate` ([Lesson 16](lesson:16#step-13),
   Step 13) makes them visible to the CPU's reads when the memory is not coherent.

@plan
1. `ReservoirDebug.hpp`: the enum `Problem` of the README's five bits; the public static `Problems()`, given a reservoir,
   a `std::span` of `bool` and the cap; private `CheckReservoirs()`, given the frame, returning a `Result` of a
   `uint32_t`.
2. `ReservoirDebug.cpp`: `kSlots` of `kLit` plus `kChanged` times one. `Problems()`: a bit for each rule, as the
   README's table: `std::isfinite()` of `W` and of the sum; either below 0; `W` above 0 and the slot not in the span or
   not lit; the count above the cap; `W` above 0 with a count of 0.
3. `CheckReservoirs()`: at frame 0 return `0u`, no tile checked. Else a `std::array` of `kSlots` `bool`s, true at each lit fixture's slot; the first lit slot and the
   first slot not lit, by `std::find()`.
4. The six reservoirs of the README's table, and their problems as it says; for each, its tile, i plus one, is one
   when `Problems()` gives exactly those, two otherwise, at bits two times the tile.
5. `Invalidate()` the reservoirs; a `std::span` of `GpuReservoir` over
   `MappedData()`, half the width times the height of them; count those with a problem, keep the first; log the count,
   and the first when there is one; tile 0 one when none, two otherwise.
6. `ExecuteIteration`, first of all: `CheckReservoirs()` of the frame's index into the tiles; the push's `tiles`. After
   the second dispatch: `RecordHostReadBarrier()` from the compute shader's storage writes.
7. `reservoirs.comp`, pass 1, first: a pixel of the tiles, rows from 30 above the bottom to 4 above it, tile the column less 8,
   over 34, of 7, and its first 26 columns of 34, is its tile's colour as the README gives it; return.

@rules
nothing checked in frame 0, every tile grey | no lamp is lit yet, so there is no first lit slot to make the six reservoirs from. Measured with the six tried in frame 0 too, one frame run: tiles 4 and 5 came out red in an app otherwise right (`renders/frame0.out`); their reservoirs then name a slot past the table's end, and are called `kLampNotLit` as well. `RunApps` captures frame 3, so none of its checks sees frame 0.
the check of `W` and the sum by `std::isfinite` | a NaN is below nothing and above nothing: a test of below 0 lets it through. Measured without it: tile 1 red (run b09).
below 0, `W` or the sum | measured without it: tile 2 red (run b10).
the lamp tested only when `W` is above 0 | a reservoir that kept nothing has no lamp to be wrong about. Measured tested always: the empty reservoir called `kLampNotLit`, tile 6 red (run b11).
the slot tested for a lit lamp, not only for a place in the table | Lesson 149's rule, a slot below the table's size, lets a slot of a lamp put out through. Measured: tile 3 red (run b12).
the count tested against the cap, and `W` against a count of 0 | measured without either: tile 4 red, tile 5 red (runs b13, b14).
the last frame's reservoirs checked before this frame's lamps change | measured after: 11,676 of frame 2's reservoirs fail, the first for a lamp gone out since, and tile 0 is red (run b15). The guard of Step 17 left out: 17,549 fail, the first a NaN, and tile 0 is red though the picture is right (run b04); the list taken as slots 0 to 39: 11,822 fail (run b05).
the host read barrier after the dispatches | the CPU reads the reservoirs after the fence, and the barrier makes the shader's writes visible to it. Measured without it: every check passes and layer 1.4.357 reports nothing (run b17); the course's GPU has one memory type, host-coherent (`renders/memory.out`), so no run here can show it missing. Checked only by reading it.

@checks

@hint
`Problems` is five `if`s, one per row of the README's table. The tiles are a `uint32_t` built with `|=` and shifts: tile
i's two bits are `state << (2 * i)`. A NaN of `float` is `std::numeric_limits<float>::quiet_NaN()`.

@pseudo
Problems(r, lit, cap): p = 0
    !isfinite(W) or !isfinite(sum): p |= kNotFinite
    W < 0 or sum < 0: p |= kNegative
    W > 0 and (slot >= lit.size() or !lit[slot]): p |= kLampNotLit
    count > cap: p |= kCountOverCap
    W > 0 and count == 0: p |= kWeightWithoutCount
CheckReservoirs(frame): frame 0: return 0     (no lamp lit yet)
    lit[slotOf_[f]] = true for every lit f
    planted = the README's six; expected = their problems
    tiles |= (Problems(planted[i]) == expected[i] ? 1 : 2) << 2(i + 1)
    Invalidate; all = span over MappedData(); bad = count with p != 0
    log; return tiles | (bad == 0 ? 1 : 2)
ExecuteIteration: tiles = CheckReservoirs(Index()) first
    push.tiles = tiles; after pass 1: RecordHostReadBarrier(compute,
    storage write)
reservoirs.comp pass 1: a tile's pixel: its colour from push.tiles

@mine

@seen All five stages pass, 13 of 13: App B is done, and with it both apps. Seven green tiles; the log says the 65,536 reservoirs of frames 0, 1 and 2 were checked, each time 0 with a problem (`renders/frame0.out`).

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 146
RunApps.bat 146
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The earlier app of this lesson, one program in
plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10 November, and passed; these two apps have not been.
Every picture check is a range that held for 21 seeds (Step 6); another GPU's arithmetic and rounding should stay inside
them, but has not been tried.

@box At work
This is the first half of ReSTIR, Bitterli et al., 2020: candidates resampled by their unshadowed contribution, one
shadow ray for the one kept. The second half reuses reservoirs across neighbouring pixels and across frames, so each
pixel's choice is in effect made over hundreds of candidates for the price of a few: that is why App B stores its
reservoirs, and why a renderer checks them. Lessons 147 and 148 build up to the reuse; Lesson 149 writes the checks
into the engine.
@end

# Where this shows up next

- [Lesson 147](lesson:147) is reprojection and its failures.
- [Lesson 148](lesson:148) reuses reservoirs across frames and neighbours.
- [Lesson 149](lesson:149) validates reservoirs and measures bias.
