lesson: 136
title: Monte Carlo estimation
emoji: 🎲
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 135, about ten minutes. A colleague's uniform estimate comes out half the answer, however many
draws it takes. Before you open a hint, say how much solid angle a hemisphere has.

@fixit 135a

# Before you start

@outcome
An **estimate** is an average of random **samples**; its mean is the mean of one sample, and its **spread**, how far one
pixel strays, is one sample's over the square root of how many there are. Two apps of yours on your framework show it,
and `RunApps` checks both. App A throws **darts** at a square, 4 a pixel a frame, and counts the share inside a quarter
circle, pi / 4; beside it a ball floats over a floor, and every point counts the share of its rays that meet nothing,
how open it is. Both are averaged by hand over 16 frames, with new random numbers every frame, and both converge. App B
is a **poster**: one ball six times under an even sky, estimated with 1, 4, 16, 64 and 256 samples a pixel and then
exactly, each panel's error measured on the GPU by a reduction and drawn as a bar, each bar half the one before.
Measured first, on the course's GPU, with a program in plain Vulkan: a floor whose answer is 1/3 in four bands of 4, 16,
64 and 256 samples, how far its numbers [[move]] with other random numbers, and five mistakes.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An estimate is an average {background}

Lesson 135 estimated an integral by averaging samples, `f x L_i x cos(theta) / pdf` for random directions. Each sample
is a random number with a **mean**, what it comes to on average, and a **spread**, how far one sample strays from that:
its standard deviation.

For a floor of albedo 0.5 under Lesson 135's sky, a uniform sample is `(0.5 / pi) x cos(theta) x cos(theta) x 2 pi`,
which is `cos(theta)^2`, with `cos(theta)` uniform in [0, 1). Its mean is the average of `c^2` for `c` from 0 to 1,
1/3: the exact answer. Its spread is the square root of the average of `c^4`, 1/5, less the mean squared, 1/9:
`sqrt(4 / 45)`, 0.298.

The average of N samples has the same mean, 1/3, at any N: averaging does not [[move]] the answer, so the estimate is
**unbiased**. What averaging changes is the spread.

## Step 2 · Why the noise falls as the square root {background}

Add N independent samples and their spreads do not add; their **variances**, the spreads squared, do: the sum's
variance is N times one sample's. Dividing the sum by N divides its spread by N, so its variance by N squared: the
average's variance is one sample's over N, and its spread one sample's over the square root of N.

@figure sqrtn

So halving the noise takes four times the samples: 0.298 at one sample, 0.149 at 4, 0.0745 at 16, 0.0373 at 64,
0.0186 at 256. Every ray after the first few buys less than the one before. The lessons that follow are mostly about
the other way: making each sample stray less.

## Step 3 · Measured: four bands, and other random numbers {background}

A shader in plain Vulkan (`renders/shaders/shader.comp`): Lesson 135's floor and sky with albedo 0.5, uniform
directions, 256 by 128 in four bands of 64 columns, the first band 4 samples a pixel and each band four times the one
before; each band's mean and spread taken as `RunApps`' checks take them, (r + g + b) / 3 of each pixel and the
standard deviation of a band's pixels (`renders/measure136.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-10

@image 136-given.png The four bands, 4, 16, 64 and 256 samples a pixel, left to right.

Every band's mean came out 1/3 to within 0.001. The spreads, 0.1475, 0.0735, 0.0375 and 0.0189, are within 2% of
0.298 / √N, and each about half the one before. The line `pixel (0, 0) 41; (1, 0) 136` is the red byte, 0 to 255, of
the first two pixels of the top row: two different estimates, as two pixels should be. Step 4 comes back to them.
The line `layer: nothing` is from `measure136.cpp`'s own messenger, which takes the validation layer's errors only
and lets every call go on (it returns `VK_FALSE`): these runs used validation layer 1.4.357 on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318), and it reported no error.

A check of a noisy picture cannot ask for one value: another shader, another seed, even another generator draws other
random numbers, and every value [[moves]] a little. So a check is a range, and the range must hold for any correct
shader. The same program measured how far, with the shader changed only in where its numbers come from: 100 other seed
constants, 100 streams of PCG, the generator Lesson 139 builds, and the shader's own numbers rounded down and up to 8
bits, since the specification lets a GPU return either of the two nearest values (`renders/streams.sh`; every run's
values are in `renders/streams.out`). Against ranges a check might use, 0.32 to 0.35 for each band's mean and, for its spread,
about 11% below and 13% to 16% above 0.298 / √N:

@terminal renders/streams.out 207-211

@terminal renders/streams.out 233-243

Over the 200 streams no band's mean or spread came within 8 standard deviations of either end of its range: 7 on a
GPU that rounds down, where band 1's mean sits 0.002 lower, (0.3333 - 0.0020 - 0.32) / 0.00158 = 7.2 below its end.
Rounding every pixel down or up [[moved]] each band's mean by 0.002, and its spread by at most 0.0001. Pixel (0, 0), the
line before the last, came out from 6 to 192: an estimate of 4 samples is black only if its four `cos(theta)^2` add up
to less than 2/255, a chance of 1.90 in 100,000 on a GPU that rounds to nearest (the last line;
on one that rounds down, below 4/255: 7.6 in 100,000). Step 6 measures other seeds for the two apps' checks.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 11-45

@figure seed

@image 136-noseed.png The pixel left out of the seed: every pixel of a band the same.

| The change | The means | The spreads |
|---|---|---|
| the pixel left out of the seed | 0.1608, 0.2863, 0.3333, 0.3765 | 0 in every band |
| every band 4 samples | 1/3 | about 0.149 in every band |
| the sum divided by N - 1 | 0.4454, 0.3563, 0.3383, 0.3345 | N / (N - 1) wider: 0.1961 at 4 |
| the sum divided by 4 whatever N | 0.3342, then 0.9830, 1, 1 | |
| the seed without its constant | 1/3 | right; pixel (0, 0) black |

- **The pixel left out of the seed**: every pixel draws the same random numbers, so every pixel of a band is the same
  one estimate: no spread at all, and a mean that is one guess, 0.1608 for 4 samples and 0.3765 for 256. Pixels (0, 0)
  and (1, 0) are both 41.
- **N - 1**: dividing a sum of squared differences by N - 1 is the correction for estimating a variance from its own
  samples' mean; it does not belong on a mean. Divided by 3 instead of 4, every 4-sample pixel is 4/3 as bright as it
  should be, 0.444; at 16 samples 16/15 as bright, 0.356; at 64 and 256, 0.3383 and 0.3345, a bias too small to see.
- **Divided by 4 whatever N**: band 2's sum of 16 samples divided by 4 is 4 times too bright, clamped to 1 by the 8 bits
  of the frame.
- **The seed without its constant**: this shader's seed is the hash of three numbers joined by exclusive or: the
  pixel's x times 9781, its y times 6271, and the constant 0x9E3779B9. Without the constant, pixel (0, 0)'s seed is the
  hash of 0, which is 0, and its next number the hash of 0 again: every `cos(theta)` it draws is 0, and the pixel is
  black: `pixel (0, 0) 0`. The hash sends 0, and only 0, to 0: each of its steps can be undone (a shift and an
  exclusive or, or a multiply by an odd number), so no two inputs give the same output, and 0 already gives 0. The
  constant keeps every seed of an image this size off 0 (x times 9781 and y times 6271 stay below 2^22 here, and the
  constant is above 2^31), so no pixel's numbers ever stop.

## Step 5 · Two apps: darts and a shade, and a poster {background}

Steps 1 to 4 measured one estimator on a floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, use what they found: App A to watch two estimates converge, App B to measure the square root law on the GPU.

**App A, darts and a shade.** Both of its halves estimate a **share**: throw something at random many times, count what
lands, divide by the throws. A share is a mean of samples that are each 1 or 0, so Steps 1 and 2 hold for it: a sample
of mean p strays by `sqrt(p (1 - p))`, and the mean of N of them by that over √N.

- The left half is a **dartboard**. A dart is a point (x, y) of the unit square, each from 0 to 1; it lands inside the
  quarter circle of radius 1 when `x * x + y * y < 1`. The quarter circle covers pi / 4 of the square, so the share of
  darts inside is pi / 4, 0.785, on average: four times it is an estimate of pi. Every pixel throws 4 darts a frame of
  its own, and keeps the share of all its darts so far.
- The right half is a ball of radius 1 floating at height 2 over a floor, traced by ray queries from a compute shader.
  Every point the camera sees sends 4 rays a frame over the hemisphere above it, **cosine-weighted** as in
  [Lesson 131](lesson:131#step-13) (Step 13 there), and counts those that meet nothing: the share is how **open** the
  point is. With cosine-weighted directions each ray already weighs as much as an even sky's light from its direction
  (Lesson 135, Step 2: the cosine cancels), so the plain share is the answer. Two of its answers are known exactly.
  Right under the ball's centre, the ball fills a cone about the normal whose half-angle has the sine 1/2, the radius
  over the distance, and such a cone hides the sine squared, 1/4, of the cosine-weighted hemisphere: the floor there is
  **3/4 open**. Where the ball faces the camera, at its middle, the floor below hides all but a sliver of the lower
  half of its hemisphere: **1/2 open**. Every ray starts from `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8), so the
  floor never meets its own triangle.
- **By hand, over frames.** The app runs 16 frames. Each frame the CPU's generator, `Common::CpuRandom`, gives a new seed;
  every pixel mixes it with a hash of its own index, so no two pixels and no two frames draw the same numbers; and every
  pixel keeps its **running mean** in a float image of its own. Lesson 138 builds accumulation into the framework and
  Lesson 139 random numbers per pixel; here both are done by hand, in a few lines.

@figure darts

**App B, a poster.** Six panels, each the same ball seen straight on under an even sky: 1 from every direction above the
horizon, nothing from below. A point whose normal has the height n.y sees (1 + n.y) / 2 of the sky, cosine-weighted,
so with an albedo of 0.5 it sends back `0.5 x (1 + n.y) / 2`: the exact answer at every pixel. Panels 0 to 4 estimate
it with 1, 4, 16, 64 and 256 uniform directions a pixel, the uniform sample of Step 1; panel 5 draws the exact answer.
Every pixel writes its **squared error**, (estimate - exact)², in light, and a **reduction** in shared memory,
Lesson 58's tree ([Lesson 58](lesson:58#step-12), Step 12), adds up each panel's: the root of their mean is the panel's
error, drawn as a bar under it, with two white marks where 1 / √N puts it from the first. The picture is written
through the sRGB curve of [Lesson 46](lesson:46#step-2) (Step 2 there), as a screen wants; the errors are taken before
it, in light, where the square root law holds.

@figure poster

@image 136-reference-a.png,136-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 256, after 16 frames, and App B, 768 by 320.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`: App A's seeds the CPU's generator, App
B's is mixed into every pixel's numbers. Each finished app, built once against the reference framework and run as
`RunApps` runs it with the seeds 1 to 20 and with its default, each check's region read as the checks read it, its mean
and spread (`renders/seeds.sh`; every run is in `renders/seeds.out`):

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 22-25

@terminal renders/seeds.out 44-45

Over the 21 runs of App A the darts' mean went from 0.7838 to 0.7855, against a range of 0.775 to 0.795, and their
spread from 0.0512 to 0.0521, against at least 0.045 and at most 0.058: sqrt(0.785 x 0.215 / 64) is 0.0513. The floor
under the ball went from 0.7458 to 0.7643 (range 0.73 to 0.78), the ball's front from 0.5020 to 0.5154 (0.48 to 0.535),
the open floor from 0.9730 to 0.9743 (0.96 to 1). App B's exact ball does not depend on the seed; its other regions
stayed inside their ranges in every run, the one-sample grain from 0.3614 to 0.3749 (0.25 to 0.45), and each bar's
column within two pixels' height of the default's.

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`). App A has six picture checks after its shader check; App B ten, and no shader check.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 126 | no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |
| a02 | 136 | a dart inside when x + y < 1 | stage 5, 4 of 6 | the darts' mean 0.5000 |
| a03 | accumulation | the picture shows the frame's estimate | stage 5, 3 of 6 | the darts' spread 0.2033 |
| a04 | accumulation | each new frame weighs one half | stage 5, 4 of 6 | the darts' spread 0.1181 |
| a05 | accumulation | the estimates added, not averaged | stage 5, 2 of 6 | white |
| a06 | `CpuRandom` | a new generator every frame: the same seed | stage 5, 5 of 6 | the darts' spread 0.2032 |
| a07 | per-pixel random | the pixel left out of the state | stage 5, 2 of 6 | the darts' spread 0, mean 0.8118 |
| a08 | per-pixel random | the frame's seed left out of the shader | stage 5, 5 of 6 | the darts' spread 0.2038 |
| a09 | 131 | uniform directions, counted 1 or 0 | stage 5, 5 of 6 | under the ball 0.8703 |
| a10 | 131 | rays only 1 long | stage 5, 4 of 6 | under the ball 1.0000 |
| a11 | 131 | the rays that meet something counted | stage 5, 4 of 6 | under the ball 0.2450 |
| a12 | 129 | rays from the hit point itself | stage 5, 3 of 6 | the open floor 0.6982 |
| a13 | 129 | `OffsetRayOrigin` given the normal turned round | stage 5, 3 of 6 | black |
| a14 | 129 | the floor one square of 1000 | stage 5, 5 of 6 | the open floor 0.9301 |
| a15 | 136 | the ball's normal from the origin | stage 5, 5 of 6 | the ball's front 0.6756 |
| a16 | accumulation | frame k weighed 1 / k | passes, 6 of 6 | |
| a17 | accumulation | no barrier before a frame reads the average | passes, 6 of 6 | |
| a18 | accumulation | the average from `UNDEFINED` every frame | passes, 6 of 6 | |
| a19 | accumulation | frame 0 reads the average too | stage 5, 3 of 6 | the darts' mean 0.8161 |
| a20 | 136 | `--samples` 16 by default | stage 5, 5 of 6 | the darts' spread 0.0258 |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 46 | no sRGB curve anywhere | stage 5, 2 of 10 | the exact ball 0.4549, the background (3, 3, 5) |
| b02 | 46 | the background without the curve | stage 5, 9 of 10 | the background (3, 3, 5) |
| b03 | 46 | the 2.2 shortcut for the curve | stage 5, 9 of 10 | the background (31, 34, 43) |
| b04 | 46 | the errors taken after the curve | stage 5, 9 of 10 | the first bar 0.2781, not 0.2098 |
| b05 | 136 | the uniform pdf written 1 / pi | stage 5, 6 of 10 | 256 samples 0.5131; the bars level off |
| b06 | 136 | the cosine left out of the sample | stage 5, 6 of 10 | 256 samples 0.9081 |
| b07 | 136 | one sample in every panel | stage 5, 5 of 10 | every bar as tall as the first |
| b08 | 136 | the sum divided by 4 whatever the samples | stage 5, 3 of 10 | 256 samples white |
| b09 | 136 | the pixel left out of the state | stage 5, 7 of 10 | the one-sample grain 0.0261 |
| b10 | 58 | no `barrier()` in the tree's loop | stage 5, 7 of 10 | the first bar 0.0729: a race |
| b11 | 58 | the tree's strides from 64 | stage 5, 8 of 10 | every bar 0.71 as tall |
| b12 | 58 | the reduction one group, not one a panel | stage 5, 8 of 10 | only the first bar |
| b13 | 58 | the root left out | stage 5, 7 of 10 | the first bar 0.0440 |
| b14 | 58 | no `barrier()` before the tree | stage 5, 6 of 10 | the exact panel's bar 0.0094 |
| b15 | 58 | no barrier between the balls and the reduction | stage 4 | `READ_AFTER_WRITE hazard` on `[errors]` |
| b16 | 58 | no barrier between the reduction and the bars | stage 4 | `READ_AFTER_WRITE hazard` on `[results]` |

What they show, in short:

- **The averages (a03 to a08, a19).** One frame of 4 darts spreads by 0.205; the mean of 16 frames by a quarter of
  it. Showing the frame's estimate (a03), or averaging 16 frames that drew the same darts (a06, a08), leaves one frame's
  grain, 0.203. A new frame weighed one half (a04) is a mean whose last few frames count most: 0.118, the grain of about
  3 frames. Frame 0 reading the average before anything wrote it (a19) took in what the new image held, and spoiled
  some pixels. At frame 0 the formula gives back the estimate for any ordinary number it reads; only what it cannot
  cancel spoils a pixel: a value that is not a number, or infinite, leaves the pixel not a number for every later
  frame, and a huge one swallows the estimate (worked by hand, not measured). Without the pixel in the state (a07) every pixel threw the same darts: no grain at all, and one guess,
  0.8118, for all.
- **Three that pass (a16 to a18).** Frame k weighed 1 / k drops frame 0 at frame 1, so the picture is the mean of 15
  frames: a spread too close to 16's to tell. The barrier between frames, and the average kept rather than [[moved]] from
  `UNDEFINED`, are what the specification asks for; this GPU showed nothing without them, most likely because the
  framework waits for each frame before the next (no run took that wait away), and validation layer 1.4.357, through
  FRG's messenger, reported nothing. Step 13 says so.
- **The openness (a09 to a15).** Uniform directions counted 1 or 0 weigh the horizon as much as the zenith: under the
  ball 0.8703, not 3/4 (a09). Rays 1 long cannot reach the ball, 1 above the floor (a10). From the hit point itself the
  floor met its own triangles (a12): 0.6982 where it should be 0.973; and with the floor one square of 1000, whose
  corners' coordinates are 500, `OffsetRayOrigin`'s small step near 0 was not enough (a14): 0.9301, with dark lines
  across the floor near the camera.
- **The poster's light (b01 to b04).** Without the curve the exact ball is 0.4549, not 0.704; the 2.2 shortcut parts from
  the curve most near black, where the background is (b03, Lesson 46, Step 2). Errors taken on the stored numbers, after
  the curve, are another quantity: 0.2781 for one sample, not 0.2098 (b04).
- **The poster's reduction (b10 to b16).** Without the `barrier()` in the loop the invocations read entries not yet
  added: this run's first bar came out about a third as tall (0.0729 against 0.2098), so each sum lost about
  seven eighths: a race, whose numbers another run need not repeat (b10).
  Strides from 64 never add the upper half's sums (b11): the error of half the pixels, 0.71 as tall. Without the first
  `barrier()` the tree added sums not yet written, and even the exact panel, every error 0, got a bar (b14). Without
  the barriers between the passes the layer, 1.4.357, reported a read after a write; FRG's messenger let the frame go
  on, and stage 4 failed at the end on the error count (b15, b16).

@image 136-a03-not-averaged.png,136-b07-one-sample-everywhere.png Left: App A showing each frame's estimate, not the running mean (run a03). Right: App B with one sample in every panel (run b07): every bar as tall as the first.

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/136a/Source/` (new) | `main.cpp`, `Converge.hpp`, `Converge.cpp`, `Shaders/converge.comp` | 9 to 13 |
| `Apps/136b/Source/` (new) | `main.cpp`, `Poster.hpp`, `Poster.cpp`, `Shaders/balls.comp`, `Shaders/reduce.comp`, `Shaders/bars.comp` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README gives its shader's first lines: the set, the push constants and the
constants are the contract between the shader and its app, and the numbers the checks read the picture by. App B's
README gives the bindings and the push block its three shaders share, and every constant.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 131](lesson:131) (how open a point is: cosine-weighted rays over its hemisphere, each 1 if it
  meets nothing; here with no radius, so that the ball's answers are exact) and [Lesson 129](lesson:129)
  (`OffsetRayOrigin`, which [[moves]] a ray's start off its [[surface]] by a number of float steps, and why a triangle with
  large coordinates needs more than that). It also does by hand what Lessons 138 and 139 will build: a running mean
  over frames, and random numbers that differ from pixel to pixel and from frame to frame, the frame's seed from
  `Common::CpuRandom`.
- App B uses [Lesson 58](lesson:58) (a reduction: a group's sums in shared memory, halved by a tree, with a `barrier()`
  after every step) and [Lesson 46](lesson:46) (the sRGB curve, and why sums and errors are taken in light, not in the
  numbers stored).

`RunApps 136` runs both apps, App A and then App B, each through the five stages; `RunApps 136a` runs only App A. Run
`RunApps.bat 136a` (Linux: `./RunApps.sh 136a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Converge.hpp` and `Converge.cpp`. The class
`Apps::Converge` declares two options of its own, `--samples` (darts, and occlusion rays, a pixel a frame, 4) and
`--seed` (the seed of the CPU's generator, 136); makes a device that can build acceleration structures and ask ray
queries from compute shaders; and each frame clears the whole target to one dark grey and leaves it in the layout the
framework expects. Its result: a captured frame of one colour. A GPU without one of the three extensions or the three
features is not chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework logs
before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup`, so the variable holds the default
   unless the command line gave another value ([Lesson 37](lesson:37#step-17), Step 17). The throws a pixel a frame
   decide how fast the estimates settle; the seed decides which random numbers they draw, so that a run can be
   repeated exactly, or with other numbers (Step 6).
3. **Three extensions, three features.** As Lesson 126's App A ([Lesson 126](lesson:126#step-8), Step 8):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_query` for the queries, and
   `VK_KHR_deferred_host_operations`, which the first requires; and the features `accelerationStructure`, `rayQuery`
   and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks for a queue family that can dispatch. Drawing (graphics operations), on by default, stays
   asked for: Step 11's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 11 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Converge.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Converge`.
2. `Converge.hpp`: the class `Converge`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members, `samples_` of `4u` and
   `seed_` of `136u`.
3. `Converge.cpp`: the constructor passes the name `"Converge"` and a one-line brief to
   `App`, then calls `AddOption()` twice: `"samples"` into `samples_`, and `"seed"` into `seed_`, each with a line of
   help.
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
the class `Apps::Converge`, derived from `FRG::Framework::App`, in `Source/Converge.hpp` and `Source/Converge.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples`, default 4, and `seed`, default 136 | the checks run with the defaults. With 16 darts a pixel a frame the darts spread like 256 darts, 0.0258, and "Every pixel throws its own darts" fails (run a20, Step 7). The seed's default is not checked: every seed tried passed (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: validation layer 1.4.357, through FRG's messenger, reports the shader's module, and stage 4 fails (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/converge.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 135's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`AddOption` takes the option's name without its dashes, a line of help and the variable. `Require` takes a pointer to
a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the set, so the seven
calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into
`CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Converge>(argc, argv)

Converge(): App("Converge", "Darts for pi, and rays for a ball's shade ...")
    AddOption("samples", "Darts, and occlusion rays, ...", samples_)   4
    AddOption("seed", "The seed of the CPU's generator, ...", seed_)   136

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

## Step 10 · A floor and a ball {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the scene the right half traces. Two meshes, each in a bottom level of
its own: the floor, a square 1000 wide in 100 squares a side, and the ball, a sphere of radius 1. One top level of two
[[instances]]: the floor where it was made, custom index 0; the ball [[moved]] up by 2, custom index 1. It logs the scene
and the top level's size. A mesh the engine finds wrong, or an [[instance]] `MakeInstance` refuses, ends `Setup` with
`InvalidArgument`; a build that fails ends it with the build's error.

@idea
1. **A floor that reaches the horizon.** The ball's front is 1/2 open only if the floor hides the whole lower half of
   its hemisphere. A ray just below the horizon travels far before it comes down: from a height of 2, one that falls 1
   in 250 meets the floor 500 away. So the floor is 1000 wide, and every ray reaches as far as 1000.
2. **In small squares.** Floats are further apart the larger they are ([Lesson 129](lesson:129#step-1), Step 1): the
   two triangles of one square 1000 wide have corners whose coordinates are 500, and the GPU's test of a ray against them is
   that much coarser. Measured with such a floor: rays from just above it met it again, and the open floor near the
   camera came out 0.9301, with dark lines across it (run a14, Step 7). `MakePlane(1000, 100)` cuts it into squares of 10 a side, so that
   the triangles near the ball have corners whose coordinates are within 10.
3. **The bottom levels.** For each mesh, as in Lesson 135's App A: two `HostBuffer`s with the usages a build reads by
   address; `ValidateTriangles` checks the description and `DescribeTriangles` makes the geometry; `BuildBottomLevel`
   ([Lesson 118](lesson:118#step-10), Step 10) builds it, or returns an error. One lambda serves both meshes, given the
   mesh, a name and where to put the result.
4. **Two [[instances]], told apart.** The custom index says what a ray hit: the shader takes the floor's normal straight
   up, and the ball's from its centre. The ball's transform is a translation by (0, 2, 0): `glm::translate`, 16 floats
   column by column, as `MakeInstance` wants them.

@plan
1. In an unnamed namespace in `Converge.cpp`: the custom indices `kFloor` of `0u` and `kBall` of `1u`; `kFloorSize`
   of `1000.f`, `kFloorSquares` of `100u`, and `kBallHeight` of `2.f`.
2. `Converge.hpp`: a private `BuildScene()` returning a result, and three optional `AccelerationStructure` members,
   `floor_`, `ball_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: a lambda given a `Common::Mesh`, a name and an optional structure to fill: its vertices and its
   indices, each in a `HostBuffer()` with the usages
   `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; a `TriangleMeshDesc` of both buffers' `DeviceAddress()`, the vertex
   count, a stride of the size of `Common::Vertex3D`, and the index count; if `ValidateTriangles()` lists a problem,
   return `InvalidArgument` with the name and the first; else return `BuildBottomLevel()` of `DescribeTriangles()` of
   it, named, into the structure given. Any error on the way, returned.
5. Call it for `MakePlane()` of `kFloorSize` and `kFloorSquares`, `"floor"`, into `floor_`; then for `MakeSphere()` of
   `1.f`, `64u` and `32u`, `"ball"`, into `ball_`. A failure, returned.
6. Two records through `MakeInstance()`: the floor, the identity, `kFloor`, `floor_`'s `Address()`; the ball,
   `glm::translate()` by `kBallHeight` up, `kBall`, `ball_`'s `Address()`. A refusal returns `InvalidArgument`.
7. `BuildTopLevel()` of the two records, named `"scene"`, into `scene_`; log the scene and the top level's `Size()`;
   return success.

@rules
the floor `MakePlane(1000, 100)`, custom index 0; the ball `MakeSphere(1, 64, 32)` [[moved]] up by 2, custom index 1 | the shader takes the normal by the custom index, and the checks read the ball's place and the two exact answers it gives (Step 5). Measured with the floor one square of 1000: "The open floor near the camera does not shade itself" fails, 0.9301 (run a14).
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes. Lesson 115 measured a stride of 12 on meshes of `Common::Vertex3D`: the build took normals and uvs for positions (Lesson 115, Step 6, run b12). Checked here only by reading it.

@checks Still stage 3.

@hint
Lesson 135's Step 9 built a bottom level the same way; here there are two meshes, so the lines that build one go into
a lambda. A lambda that returns a `Result<void>` from several places needs its return type written: `-> Result<void>`.
An `AsInstanceDesc` takes the transform as 16 floats, column by column: `glm::value_ptr` gives them in that order.

@pseudo
kFloor = 0, kBall = 1; kFloorSize = 1000, kFloorSquares = 100
kBallHeight = 2

BuildScene:
    bottom(mesh, name, out) -> Result<void>:
        vertices, indices = HostBuffer of each, usages build input read
                            only and shader device address; errors out
        desc: both DeviceAddress()es, the counts, stride 32
        if ValidateTriangles(desc) lists a problem: Failed(InvalidArgument)
        return BuildBottomLevel(DescribeTriangles(desc), name) -> out
    bottom(MakePlane(kFloorSize, kFloorSquares), "floor", floor_)
    bottom(MakeSphere(1, 64, 32), "ball", ball_)
    records:
        floor: identity,                     customIndex kFloor
        ball:  translate(0, kBallHeight, 0), customIndex kBall
        each MakeInstance(...); refused: Failed(InvalidArgument)
    scene_ = BuildTopLevel(records, "scene")
    log "the scene: a floor of 1000 and a ball ..., N bytes"
    return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 11.

## Step 11 · The picture, the pipeline, and one frame's darts {think}

@job
Everything a frame needs, and the shader in its first form. `MakeImages`: an image the shader writes. `MakePipeline`:
the set (the picture at binding 0, the top level at binding 2; binding 1 waits for Step 13), the groups, and the compute
pipeline from `Shaders/converge.comp` with 12 bytes of push constants. Each frame pushes its index, a seed of 0 for now,
and the samples; dispatches; blits the picture onto the target. `Shaders/converge.comp`, new: its first lines as the
README gives them, but for the average's binding and the constants later steps add; one invocation a pixel. On the
left, the pixel's darts: `samples` of them from its own random numbers, and the share inside the quarter circle, drawn
as a grey, with the quarter circle itself drawn over the panel. On the right, the camera's ray through the pixel, walked
to its closest hit: the sky where it meets nothing, and for now white where it meets the floor or the ball. A size the
GPU cannot dispatch ends `Setup` with `NotSupported`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. With `--window` the target is a
   swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16):
   so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and the frame blits it onto the target, pixel
   for pixel, as Lesson 135's App A did.
2. **One invocation a pixel.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups of 8 by 8 up,
   and `ValidateDispatch` (Step 11 there) checks them against the GPU's limits: 512 by 256 is 64 by 32 groups.
3. **A pixel's own numbers.** The state starts as a hash of the pixel's index, y times the width plus x, exclusive-or'd
   with the frame's seed. The index differs from pixel to pixel, and the hash, "lowbias32", is one-to-one (Step 4), so
   no two pixels start from the same state; each number is the state hashed again, its top 24 bits over 2^24, from 0 to
   just under 1. The seed is 0 for now: every frame draws the same numbers, until Step 13.
4. **The darts.** Two numbers a dart, x then y; inside when x * x + y * y < 1. The share is the darts inside over the
   darts thrown: 0, 1/4, 1/2, 3/4 or 1 with 4 darts, and pi / 4 on average (Step 5).
5. **The quarter circle, drawn.** The panel is the unit square, its corner bottom left: a pixel whose centre lies within
   0.75 of a pixel of distance 1 from that corner is drawn orange, over its estimate. It is for the eye; the checks
   read the panel inside the circle.
6. **The camera.** The right half is a square [[view]] from (0, 1.6, 6.5) towards (0, 1, 0), built as Lesson 135's camera:
   `forward`, `right` across it and the world's up, the camera's `up` across those two, the pixel's centre from -1
   to 1. One query, `gl_RayFlagsOpaqueEXT`, walked with `rayQueryProceedEXT` until it returns false; then the committed
   intersection's type.

@plan
1. `Converge.hpp`: the struct `Push`: `uint32_t` `frame`, `frameSeed` and `samples`; private `MakeImages()` and
   `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `estimate_` and `groups_`.
2. `Converge.cpp`: `kGroup` of `8u`, and a `static_assert` that `Push` is `12u` bytes.
3. `Setup`: two more steps, `"images"` and `"pipeline"`.
4. `MakeImages`: an `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
5. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 2,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set
   with one of each; the set allocated; the picture's view written at binding 0 in `VK_IMAGE_LAYOUT_GENERAL`, and
   `scene_`'s handle at binding 2.
6. `DispatchFor()` of the target's size and `kGroup` by `kGroup` by `1u` into `groups_`; if `ValidateDispatch()`, given
   the limits from `Pipelines::QueryComputeLimits()` ([Lesson 55](lesson:55#step-10), Step 10), lists a problem, return `NotSupported` with the first; log the groups and the samples.
7. A `ComputePipelineBuilder()` with the shader at `ShaderPath()` of `"Shaders/converge.comp"`, the set layout, and a
   push-constant range for the compute stage, at `0u`, the size of `Push`; built into `estimate_`.
8. `ExecuteIteration`, in place of Step 9's clear: a `Push` of the frame's `Index()`, `0u` and `samples_`; the picture
   from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the pipeline; `vkCmdBindDescriptorSets()`
   with the set; `vkCmdPushConstants()` of the push; `vkCmdDispatch()` of `groups_`; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
9. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the
   whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
10. `Shaders/converge.comp`, new: the first lines as the README gives them, but for the binding of `average`, `kPi`,
    `kFloor` and `kBallCentre`, which later steps add; `Hash()` and `Random()` as the README gives them.
11. `main`: the pixel from `gl_GlobalInvocationID`; the size from `imageSize()`; an invocation outside it returns. The
    half's width; the pixel is in the darts if its x is below it. The state: `Hash()` of the pixel's index, exclusive
    or the push block's `frameSeed`.
12. The darts: a count from `0u`; `samples` times, x and y from `Random()`, and the count up by one if x times x plus y
    times y is below `1.0`. The estimate is the count over `samples`, as floats. If the pixel's centre, from the bottom
    left corner in panel widths, is within `0.75` over the height of distance `1.0`, it shows `kArc`.
13. The ball's half: `forward`, `right`, `up`, the pixel's centre from -1 to 1 in its half, and the direction, as the
    README gives them. One query, `rayQueryInitializeEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, `kEye`,
    `0.0`, the direction and `1000.0`; `rayQueryProceedEXT()` until it returns false. Nothing committed: `imageStore()`
    of `kSky`, alpha `1.0`, and return. Else, for now, the estimate is `1.0`.
14. `imageStore()` of `kArc` where it shows, else the estimate in red, green and blue, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way.
the set: the picture at binding 0, the top level at binding 2 | the README's first lines; binding 1 is Step 13's average.
the push block: three `uint`s, `frame`, `frameSeed`, `samples`, 12 bytes | the shader's `push_constant` block in the README; `Converge::Push` must lay its bytes out the same, which the `static_assert` holds to.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture at the places these numbers put the ball.
every query walked with `rayQueryProceedEXT` until it returns false | a query commits nothing until it is walked. Measured with no `rayQueryProceedEXT`: stage 3 stops, "Every ray query is walked through the scene" (run a01).
a dart is inside when x * x + y * y < 1, and the estimate is the darts inside over the darts thrown | the quarter circle's share is pi / 4. Measured with x + y < 1: the share of the triangle under the diagonal, 0.5000, and "The darts land inside the quarter circle pi / 4 of the time" fails (run a02).
the state: the hash of the pixel's index, exclusive or the frame's seed | every pixel must throw its own darts. Measured with the frame's seed alone: every pixel the same, spread 0, and "Every pixel throws its own darts" fails (run a07, with Step 13's mean).

@checks

@hint
Lesson 135's Step 10 made its picture, set and blit the same way, and its camera. `Random` takes the state `inout`, so
each call [[moves]] it on: written by value, every dart of a pixel would land in one place. In GLSL `uint(pixel.y)` turns a
signed coordinate into the unsigned one the hash takes. The trap: the quarter circle is drawn from the bottom left
corner, and image rows count down from the top: the y that measures up from the corner is the height less the row.

@pseudo
MakeImages: ImageBuilder: target's size, R8G8B8A8_UNORM,
            STORAGE | TRANSFER_SRC, "picture" -> picture_

MakePipeline:
    set layout: 0 storage image, 2 acceleration structure (compute)
    allocator of 1 set; set_ = Allocate; write picture view (GENERAL)
        at 0, scene_ at 2
    groups_ = DispatchFor({width, height, 1}, {8, 8, 1})
    if ValidateDispatch(groups_, {8, 8, 1}, limits) lists a problem:
        Failed(NotSupported)
    estimate_ = ComputePipelineBuilder: "Shaders/converge.comp",
                the layout, push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: push = {frame.Index(), 0, samples_}
    picture UNDEFINED -> GENERAL; bind, set, push, dispatch(groups_);
    picture -> TRANSFER_SRC; target UNDEFINED -> TRANSFER_DST;
    blit, NEAREST; target -> FinalLayout(); submit

converge.comp main:
    pixel, size; outside: return
    half = size.x / 2; darts = pixel.x < half
    state = Hash(pixel.y * size.x + pixel.x) ^ push.frameSeed
    darts: inside = count of samples darts (Random, Random) with
           x * x + y * y < 1; estimate = inside / samples
           at = (pixel.x + 0.5, size.y - pixel.y - 0.5) / (half, size.y)
           if |length(at) - 1| < 0.75 / size.y: shown = kArc
    ball:  primary through the pixel's centre in its half
           query from kEye, opaque, 0xFF, 0 to 1000, walked
           nothing: imageStore(kSky, 1); return
           for now: estimate = 1
    imageStore(shown if any, else (estimate, estimate, estimate), 1)

@mine

@seen Every stage runs now. On the left, one frame of 4 darts a pixel: each pixel 0, 1/4, 1/2, 3/4 or 1, a coarse grain, spread 0.2038, under the orange quarter circle. On the right the sky, and the floor and the ball white, every point counted wholly open. Three checks pass: the darts' mean, their grain is there, and the open floor, which is white; the floor under the ball and the ball's front are 1.0000, and the darts' grain is one frame's.

## Step 12 · How open each point is {think}

@job
`Shaders/converge.comp` again: Step 11's stand-in, 1 wherever the camera's ray meets something, becomes the share of
`samples` rays from the hit point that meet nothing. The hit point and its normal: straight up on the floor, from the
ball's centre on the ball. The rays start at `OffsetRayOrigin` of the point and the normal, go in directions
cosine-weighted about the normal, and reach as far as 1000.

@idea
1. **The hit point and its normal.** The point is the eye plus the hit distance times the direction. The custom index
   says which [[surface]]: the floor's normal is (0, 1, 0); the ball's is the point less the ball's centre, (0, 2, 0), made
   unit length.
2. **Off the [[surface]] first.** A ray that starts exactly on the floor can meet the floor's own triangle at once, a
   distance of almost 0, and count as blocked. `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8) [[moves]] the
   start along the normal by a number of float steps, so many that the triangle's test cannot see it: in GLSL, as
   Lesson 132's apps port it, the coordinates' bits [[move]] by 256 times the normal, and near 0, where float steps are
   tiny, the coordinates [[move]] by the normal over 65,536.
3. **Directions as the sky's light weighs them.** Cosine-weighted, as in Lesson 131: a point of the unit disc at a
   distance sqrt(r) from its centre, at an angle a whole turn times the next number, lifted onto the hemisphere, then
   turned to stand on the normal (Duff and others' basis, as in Lesson 135's App A). Each ray then stands for an equal
   share of an even sky's light, so each counts 1 or 0, and the share is the answer.
4. **No radius.** Lesson 131's App A stops a ray at 1 (its App B at 0.8), so that only what is near darkens a point. Here every ray reaches
   1000, the floor's edge, so that the two exact answers of Step 5 hold: with a radius of 1 the ball, 1 above the floor
   under it, would hide nothing there.

@plan
1. `Shaders/converge.comp`: the constants `kPi`, `kFloor` and `kBallCentre`, as the README gives them.
2. `OffsetRayOrigin()`, ported from Lesson 129: the normal times `256.0` as whole numbers; each coordinate's bits, as an
   `int`, [[moved]] by that number away from 0 (minus it where the coordinate is below 0), back to a float; each coordinate
   whose size is below `1.0` over `32.0` [[moved]] by the normal's over `65536.0` instead.
3. `AboutNormal()` and `CosineDirection()`, as the README gives them (Lesson 135's App A has the same).
4. `Blocked()` of an origin and a direction: one query with the scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the origin,
   `0.0`, the direction and `1000.0`, walked; true if it committed a triangle.
5. In `main`, in place of Step 11's stand-in: the hit point, `kEye` plus `rayQueryGetIntersectionTEXT()` times the
   direction; on the floor if `rayQueryGetIntersectionInstanceCustomIndexEXT()` is `kFloor`; the normal.
6. The origin, `OffsetRayOrigin()` of the point and the normal; a count from `0u`; `samples` times, up by one unless
   `Blocked()` of the origin and `CosineDirection()` of the normal; the estimate, the count over `samples`.

@rules
the ball's normal from its centre, (0, 2, 0) | measured from the origin: the normal on the ball's front tilts up, the front 0.6756, and "The ball's front, at its middle, is half open" fails (run a15).
every ray from `OffsetRayOrigin` of the point and the normal | measured from the point itself: the floor meets its own triangles, the open floor 0.6982, and three checks fail (run a12); with the normal turned round, into the [[surface]]: every ray blocked, black, and three fail (run a13).
cosine-weighted directions, each ray 1 if it meets nothing, 0 if it meets something | measured with uniform directions, still counted 1 or 0: under the ball 0.8703, not 3/4, and "The floor under the ball is three quarters open" fails (run a09); counting the rays that meet something: 0.2450 there, and two checks fail (run a11).
every ray reaching 1000 | measured at 1: under the ball 1.0000, and two checks fail (run a10).

@checks

@hint
`floatBitsToInt` and `intBitsToFloat` read a float's bits as an `int` and back, a whole `vec3` at a time with `ivec3`.
`rayQueryGetIntersectionInstanceCustomIndexEXT` returns an `int`: compare it with `int(kFloor)`. The trap: the ray's
origin is the [[moved]] point, but the normal and the directions come from the point itself.

@pseudo
OffsetRayOrigin(p, n):
    of = ivec3(256 * n)
    stepped = intBitsToFloat(floatBitsToInt(p) + of, minus of where p < 0)
    each axis: |p| < 1/32 ? p + n / 65536 : stepped
Blocked(o, d): query from o along d, opaque, 0xFF, 0 to 1000, walked;
               return it committed a triangle

main, the ball's half, after the camera's ray:
    p = kEye + rayQueryGetIntersectionTEXT(ray, true) * primary
    floor = custom index == kFloor
    n = floor ? (0, 1, 0) : normalize(p - kBallCentre)
    origin = OffsetRayOrigin(p, n)
    open = count of samples rays not Blocked(origin, CosineDirection(n))
    estimate = open / samples

@mine

@seen The shade appears: the ball dark below, where the floor hides its hemisphere, and its shadow on the floor under it, grainy, 4 rays a pixel. Five checks pass. The darts are still one frame's grain, 0.2038: every frame drew the same numbers, so the last frame is the first again.

## Step 13 · The running mean, and a new seed every frame {think}

@job
Both estimates averaged over the frames, by hand. `MakeImages` makes a second image, the **average**, 32-bit floats,
kept from frame to frame; the set gains it at binding 1. Each frame pushes a new seed, the next number of a
`Common::CpuRandom` made in `Setup` from `--seed`. Frame 0 [[moves]] the average from `UNDEFINED` to `GENERAL`; every later
frame records a barrier first, from the frame before's writes to this frame's reads and writes. The shader keeps each
pixel's running mean: on frame 0 the estimate itself, on frame k the mean before plus (the estimate less it) over k + 1;
it stores the mean in the average and shows it in the picture.

@idea
1. **A running mean.** The mean of k + 1 estimates is the mean of the first k, [[moved]] towards the new one by a (k + 1)th
   of the gap. So each frame needs only the mean so far and how many frames it holds, the push block's `frame`; after
   16 frames each frame weighs 1/16, as in a plain average of all 16. Lesson 138 makes this a part of the framework;
   here it is a few lines of the shader.
2. **In floats, kept between frames.** The picture is 8 bits and rewritten every frame. The mean must keep what 8 bits
   would round away, a sixteenth of a small gap: so it lives in an image of its own, `R32G32B32A32_SFLOAT` (its red
   channel; the shader declares it `rgba32f`), written and read back in `GENERAL`, [[moved]] from `UNDEFINED` on frame 0
   only, since that [[move]] lets the contents go.
3. **A barrier between frames.** Frame k reads what frame k - 1 wrote. A memory barrier from the compute stage's storage
   writes to its storage reads and writes, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25), orders
   them.
4. **New darts every frame.** With the frame's seed still 0, every frame throws the same darts, and their mean is one
   frame's estimate 16 times over: no better than one frame. `Common::CpuRandom` (PCG32, shipped with the framework)
   gives every frame a new 32-bit seed; every pixel mixes it with its own hash, so every pixel and every frame draws new
   numbers. It is made in `Setup`, not in the constructor: the options are read between the two.

@figure mean

@plan
1. `Converge.hpp`: include `Common/CpuRandom.hpp`; a member `random_`, a `Common::CpuRandom`; and `average_`, an
   optional `Image`, beside `picture_`.
2. `Setup`, first: `random_` is a `CpuRandom()` of `seed_`.
3. `MakeImages`: after the picture, an `ImageBuilder()` of the target's size, `VK_FORMAT_R32G32B32A32_SFLOAT`, the usage
   `VK_IMAGE_USAGE_STORAGE_BIT`, named `"average"`, into `average_`.
4. `MakePipeline`: the set layout gains binding 1, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, the allocator two storage images,
   and the writer the average's view at binding 1 in `VK_IMAGE_LAYOUT_GENERAL`.
5. `ExecuteIteration`: the push's seed is `random_`'s `Next()`. On frame 0, the average from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; on any other, `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage and
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`. Then the dispatch, as before.
6. `Shaders/converge.comp`: the declaration of `average` at binding 1, `rgba32f`, as the README gives it.
7. At the end of `main`, in place of Step 11's store: the mean is the estimate; if the push block's `frame` is above
   `0u`, the mean is the red of `imageLoad()` of the average, plus the estimate less it, over `frame` plus one.
   `imageStore()` of the mean, `0.0`, `0.0`, `1.0` in the average; in the picture, `kArc` where it shows, else the mean
   in red, green and blue.

@rules
the mean after frame k: the mean before plus (the estimate less it) over k + 1 | every frame must weigh the same. Measured: each new frame weighing one half, the darts spread 0.1181 (run a04); the estimates added, not averaged: white (run a05); the picture showing the frame's estimate: 0.2033 (run a03). Runs a03 and a04 fail "Sixteen frames are averaged, each with new darts"; a05 fails four other checks. Weighing frame k by 1 / k drops frame 0 at frame 1, the spread of 15 frames, too close to 16's to tell: all six checks pass (run a16). Checked only by reading it.
frame 0 takes its estimate, and reads nothing | the average holds nothing yet. Measured with frame 0 reading it too: what the new image held spoiled some pixels, the darts' mean 0.8161, and three checks fail (run a19). At frame 0 the formula gives back the estimate for any ordinary number it reads; only a value that is not a number, or infinite, survives it, and then stays for every frame (worked by hand).
a new seed every frame, from `random_`, made once in `Setup` | measured with a generator made anew every frame, so every frame the same seed: spread 0.2032, one frame's, and "Sixteen frames are averaged, each with new darts" fails (run a06); the frame's seed left out of the shader, the same, 0.2038 (run a08).
the average `R32G32B32A32_SFLOAT`, [[moved]] from `UNDEFINED` on frame 0 only | the mean must survive from frame to frame. [[Moved]] from `UNDEFINED` every frame, which lets the contents go: this GPU kept them, and all six checks pass (run a18). Checked only by reading it.
a barrier before every frame but the first, compute writes to compute reads and writes | the specification orders one frame's reads after another's writes only through a barrier. Measured without it: all six checks pass, and validation layer 1.4.357, through FRG's messenger, reported nothing (run a17); most likely because the framework waits for each frame's fence before the next, though no run took that wait away. Checked only by reading it.

@checks

@hint
A `CpuRandom` copies: assigning a `Common::CpuRandom` made of `seed_` to `random_` keeps a new one. `frame.Index()` is a
`uint64_t`: the push block's `frame` is a `uint32_t`, so convert it. In GLSL, `imageLoad(average, pixel).r` is the mean
so far. The trap: frame 0 must not read the average, which holds nothing yet.

@pseudo
Setup: random_ = CpuRandom(seed_), then the steps as before
MakeImages: picture as before; ImageBuilder: target's size,
            R32G32B32A32_SFLOAT, STORAGE, "average" -> average_
MakePipeline: binding 1, a storage image, the average's view (GENERAL)

ExecuteIteration:
    push = {frame.Index(), random_.Next(), samples_}
    frame 0: TransitionImage(average, UNDEFINED -> GENERAL)
    else:    RecordMemoryBarrier(cb, COMPUTE, STORAGE_WRITE,
                                 COMPUTE, STORAGE_READ | STORAGE_WRITE)
    then as before

converge.comp, the end of main:
    mean = estimate
    if push.frame > 0:
        before = imageLoad(average, pixel).r
        mean = before + (estimate - before) / (push.frame + 1)
    imageStore(average, pixel, (mean, 0, 0, 1))
    imageStore(picture, pixel, shown if any, else (mean, mean, mean), 1)

@mine

@seen All five stages pass for App A, 6 of 6: sixteen frames of new darts, averaged, the grain a quarter of one frame's, and the shade smooth enough for its checks.

## Step 14 · App B: the app, and a device that can dispatch {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Poster.hpp` and `Poster.cpp`. The class
`Apps::Poster` declares one option of its own, `--seed` (mixed into every pixel's random numbers, 0x9E3779B9); makes a
device that can dispatch; and each frame clears the target to one dark grey and leaves it in the layout the framework
expects. A device that cannot be made comes back from `Setup` as an error.

@idea
1. **Only compute.** App B's balls are worked out, not traced: a ball seen straight on is a disc, and a point of the
   disc gives its normal at once (Step 15). So the device asks only for a queue family that can dispatch:
   `ComputeOperations()`, and no extension.
2. **The same shape as App A.** The class, `main`, one option read into a member before `Setup`, `RunSteps`, and the
   clear of Step 9, a stand-in until Step 15 draws.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Poster.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Poster`.
2. `Poster.hpp`: the class `Poster`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration`, and a `uint32_t` member `seed_` of `0x9E3779B9u`.
3. `Poster.cpp`: the constructor passes `"Poster"` and a one-line brief to `App`, and calls
   `AddOption()` of `"seed"` into `seed_`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`, `ComputeOperations()`, given to
   `CreateDevice()`, [[moved]] in.
5. `ExecuteIteration`: as Step 9's: begin the command buffer; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`,
   cleared to `0.1f` grey, to its `FinalLayout()`; end it; return what `Submit()` returns.

@rules
the class `Apps::Poster` in `Source/Poster.hpp` and `Source/Poster.cpp`; the option `seed`, default 0x9E3779B9 | the README asks for these names; the checks run with the default, and every seed tried passed them (Step 6).

@checks App B's spec has no shader method checks, so stage 3 has nothing to look for: the app runs, and its grey frame is checked.

@hint
Step 9 again, with less: no extension, no feature, one option.

@pseudo
main(argc, argv): return Run<Apps::Poster>(argc, argv)
Poster(): App("Poster", "Noise against samples: ...")
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)
Setup: RunSteps("Setup", { "device": features.ComputeOperations();
                           return CreateDevice(move(features)) })
ExecuteIteration: as Step 9's: the target cleared to (0.1, 0.1, 0.1, 1)

@mine

@seen Every stage runs: App B's spec has no shader method checks, so stage 3 has nothing to look for, and the app clears the target to grey. No check passes: there are no balls yet.

## Step 15 · Six balls, worked out exactly {think}

@job
`MakeResources`: the poster's size checked, the push block filled, and the picture. `MakePipelines`: the set (the
picture at binding 0; bindings 1 and 2 wait for Step 18), the groups, and one compute pipeline from
`Shaders/balls.comp` with 12 bytes of push constants: the width, a panel's width and the seed. Each frame dispatches it
and blits the picture onto the target. `Shaders/balls.comp`, new: one invocation a pixel of the balls' row, as tall as
a panel; six panels across, each a ball seen straight on, of radius 0.4 of the panel; off the ball the background; on
it, for now, the exact answer, `0.5 x (1 + n.y) / 2`, stored as it is. A width that is not six panels, or a height not
more than a panel, ends `Setup` with `InvalidArgument`.

@idea
1. **Six panels.** A panel is a sixth of the width, and as tall as it is wide: 128 at 768 by 320. The rows below the
   balls are the bars' (Step 19). So the width must divide by 6, and the height must leave room under the balls.
2. **A ball without a ray.** Seen straight on, a ball is a disc: the pixel's place in its panel, from the panel's
   centre, over the ball's radius on the screen, is a point (u, v) of the unit disc, v counted up. Inside it, the point
   of the ball in front has the normal (u, v, sqrt(1 - u² - v²)): a unit vector, since u² + v² plus the last squared
   is 1.
3. **The exact answer.** The sky gives 1 from every direction above the horizon. A [[surface]] sees the part of its
   hemisphere above the horizon, and with the cosine weighting the light gives, that part is (1 + n.y) / 2 of the
   whole: all of it facing up, half of it facing sideways, none of it facing down. An albedo of 0.5 sends back half of
   that.
4. **One push block for all three shaders.** The width (the errors' row length, Step 18), the panel's width, and the
   seed: three `uint`s, 12 bytes, made once in `MakeResources` and pushed every frame.

@plan
1. `Poster.hpp`: the struct `Push`: `uint32_t` `width`, `panel` and `seed`; private `MakeResources()` and
   `MakePipelines()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `balls_`, `groups_` and `push_`.
2. `Poster.cpp`: `kPanels` of `6u`, `kGroup` of `8u`, and a `static_assert` that `Push` is `12u` bytes; two more steps
   in `Setup`, `"resources"` and `"pipelines"`.
3. `MakeResources`: if the target's width is not a multiple of `kPanels`, or its height not above the width over
   `kPanels`, return `InvalidArgument`. `push_` is the width, the width over `kPanels`, and `seed_`. The picture: an
   `ImageBuilder()` as App A's, into `picture_`.
4. `MakePipelines`: a set layout of binding 0, a storage image for the compute stage; an allocator of one set; the set;
   the picture's view at binding 0 in `VK_IMAGE_LAYOUT_GENERAL`. `DispatchFor()` and `ValidateDispatch()` as App A's.
   A lambda that builds a compute pipeline from a shader's path with the set layout and the push range into the
   optional it is given; return it for `"Shaders/balls.comp"` into `balls_`.
5. `ExecuteIteration`, in place of the clear: a lambda that binds a pipeline and the set, pushes `push_`, and
   dispatches the groups it is given. The picture to `VK_IMAGE_LAYOUT_GENERAL`; the lambda for `balls_` with
   `groups_`; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the blit onto the target, as App A's.
6. `Shaders/balls.comp`, new: GLSL version 460; local size 8 by 8; the picture at binding 0, `rgba8`, `writeonly`; the
   push block as the README gives it; `kAlbedo`, `kRadius` and `kBackground`.
7. `main`: the pixel and the size; an invocation outside the picture, or in the rows from the panel's height down,
   returns. The panel, x over `panel`; the pixel's `index`, y times `width` plus x.
8. The centre of the panel, half `panel` each way; `uv`, the pixel's centre in its panel less the centre, over `kRadius`
   times `panel`, with y turned round. If its length squared is `1.0` or more: `imageStore()` of `kBackground`, and
   return.
9. The normal, `uv` and the square root of 1 less its length squared; the exact answer, `kAlbedo` times 1 plus the
   normal's y, over 2. For now it is what the pixel shows: `imageStore()` of it in red, green and blue, alpha `1.0`.

@rules
the width a multiple of 6 and the height more than a panel, else `InvalidArgument` | the panels and the bars' rows must fit; the checks read 768 by 320, panels of 128 (the spec's `args`). Checked only by reading it: no run here gives another size.
the ball: radius 0.4 of the panel, centred in it, seen straight on | the checks read regions of each ball at the places these numbers put them.
the exact answer `0.5 x (1 + n.y) / 2` | it is what the estimates must come to, and Step 18 measures the error against it. The exact ball's check reads it through Step 17's curve.

@checks

@hint
In GLSL a `vec2` times `vec2(1.0, -1.0)` turns its y round. `dot(uv, uv)` is the length squared. The trap: `panel` is
a `uint` in the push block and the pixel an `ivec2`: convert before you subtract, or the left of a panel wraps round.

@pseudo
MakeResources:
    width % 6 != 0 or height <= width / 6: Failed(InvalidArgument)
    push_ = {width, width / 6, seed_}; picture_ as App A's
MakePipelines:
    set layout: 0 storage image; allocator; set; picture view (GENERAL)
    groups_ = DispatchFor(...); ValidateDispatch(...)
    make(shader, out): ComputePipelineBuilder: ShaderPath(shader),
                       the layout, push range 0, sizeof(Push) -> out
    return make("Shaders/balls.comp", balls_)
ExecuteIteration: run(pipeline, x, y): bind, set, push_, dispatch x, y
    picture UNDEFINED -> GENERAL; run(balls_, groups_); picture ->
    TRANSFER_SRC; blit onto the target as App A's

balls.comp main:
    pixel, size; pixel.x >= size.x or pixel.y >= panel: return
    p = pixel.x / panel; index = pixel.y * width + pixel.x
    uv = ((pixel.x - p * panel, pixel.y) + 0.5 - panel / 2)
         / (kRadius * panel) * (1, -1)
    off the ball (dot(uv, uv) >= 1): imageStore(kBackground, 1); return
    n = (uv, sqrt(1 - dot(uv, uv)))
    exact = kAlbedo * (1 + n.y) * 0.5
    imageStore((exact, exact, exact), 1)

@mine

@seen Six smooth balls, lit from above, all the exact answer, and dark: stored as light, not through the curve (Step 17). The rows under them are black: no shader writes them yet, and this GPU's new image held zeros. No check passes yet.

## Step 16 · 1 to 256 samples {think}

@job
`Shaders/balls.comp` again: panels 0 to 4 now estimate the answer, with 4 to the power of the panel samples a pixel,
1, 4, 16, 64 and 256; panel 5 keeps the exact answer. Each sample is a direction drawn uniformly over the hemisphere
about the normal, and weighs `(albedo / pi) x Sky(w) x cos(theta) / pdf`, with the pdf 1 / (2 pi); the estimate is the
sum divided by the number of samples. Each pixel's numbers start from the hash of its index, exclusive or the seed.

@idea
1. **The samples a panel.** 4 to the power of the panel is 1 shifted left by twice the panel: four times the samples of
   the panel to the left, so each panel's grain is half its neighbour's (Step 2).
2. **Uniform directions, and their weight.** As Lesson 135's uniform band: the height, the cosine, uniform from 0 to 1,
   an angle around the normal, and the basis that stands it on the normal. Every direction is as likely as every other,
   so the pdf is 1 over the hemisphere's 2 pi; the weight `f x Sky x cos(theta) / pdf` is then `cos(theta)` above the
   horizon and 0 below, and its mean is the exact answer.
3. **The same stream as App A's.** The hash of the pixel's index, exclusive or the seed; each number the state hashed
   again. The seed comes from the command line here, not from a generator: App B draws one frame.

@plan
1. `Shaders/balls.comp`: `kPi`; `Hash()`, `Random()`, `AboutNormal()` and `UniformDirection()`, as the README gives
   them; `Sky()` of a direction, `1.0` if its y is above `0.0`, else `0.0`.
2. In `main`, in place of Step 15's last line: what the pixel shows starts as the exact answer. In panels below 5: the
   samples, `1u` shifted left by twice the panel; the state, `Hash()` of `index`, exclusive or the push block's
   `seed`; a sum from `0.0`; for each sample, a `UniformDirection()` about the normal, and the sum plus `kAlbedo` over
   `kPi`, times `Sky()` of it, times `dot()` of it and the normal, over 1 over 2 `kPi`. What it shows is the sum divided
   by the number of samples.
3. `imageStore()` of what it shows, as before.

@rules
1, 4, 16, 64 and 256 samples, panel 5 exact | the grain checks read panels 0, 2 and 4, and the bars the panels' errors. Measured with one sample in every panel: the 256 samples' mean, two grain checks and two bars fail (run b07); with the sum divided by 4 whatever the panel: seven fail (run b08).
the sample `(kAlbedo / pi) x Sky(w) x cos(theta) / (1 / (2 pi))` | its mean is the exact answer. Measured with the pdf written 1 / pi: 256 samples 0.5131 against 0.703, and four checks fail (run b05); without the cosine: 0.9081, and four fail (run b06).
the state: the hash of the pixel's index, exclusive or the seed | measured with the seed alone: every pixel draws the same numbers, the one-sample grain 0.0261, and the three grain checks fail (run b09).

@checks

@hint
App A's `Hash` and `Random` again; App A's `CosineDirection` becomes `UniformDirection`, the height drawn uniformly,
as the README gives it. The count of samples is a `uint` like the loop's counter: `1u << (2u * uint(panel))`.

@pseudo
Sky(w) = w.y > 0 ? 1 : 0

main, after the exact answer:
    shown = exact
    if p < 5:
        samples = 1 << (2 * p)
        state = Hash(index) ^ push.seed; sum = 0
        for each sample: w = UniformDirection(n, state)
            sum += (kAlbedo / kPi) * Sky(w) * dot(w, n) / (1 / (2 * kPi))
        shown = sum / samples
    imageStore((shown, shown, shown), 1)

@mine

@seen The grain: one sample a pixel on the left, very coarse, fading panel by panel to 256 samples, and the exact ball last. Two checks pass, the two grain checks whose ranges the stored light still meets; the rest wait for the curve and the bars.

## Step 17 · The sRGB curve {quick}

@job
`Shaders/balls.comp` again: every colour it stores, the balls and the background, goes through the sRGB curve first:
`12.92 l` up to 0.0031308, else `1.055 l^(1/2.4) - 0.055`.

@idea
1. **A screen wants the curve.** The picture is `R8G8B8A8_UNORM`, and the target too: what is stored is shown as it is,
   and a screen reads it as sRGB. A number stored without the curve shows far darker than the light it means: half the
   light should be stored as 188 of 255, not 128 ([Lesson 46](lesson:46#step-1), Step 1).
2. **Only at the end.** The estimate, its sum and its error stay in light: the square root law of Step 2 is about light,
   and an average of stored numbers is not the stored number of the average ([Lesson 46](lesson:46#step-4), Step 4).
   The curve is the last thing before `imageStore`.

@plan
1. `Shaders/balls.comp`: `LinearToSrgb()` of a `vec3`: `mix()` of the colour times `12.92` and `1.055` times `pow()` of
   it to `1.0` over `2.4`, less `0.055`, chosen by `greaterThan()` of the colour and `0.0031308`.
2. Both `imageStore()` calls store `LinearToSrgb()` of their colour.

@rules
the curve on everything stored | measured without it anywhere: the exact ball 0.4549, not 0.704, and eight of the ten checks fail (run b01); without it on the background alone: its pixel (3, 3, 5), not (25, 29, 39) (run b02). The 2.2 shortcut, `pow(l, 1 / 2.2)`, stores the background as (31, 34, 43) and fails its check: near black is where the shortcut and the curve part most (run b03, Lesson 46, Step 2).

@checks

@hint
`mix(a, b, c)` with a `bvec3` for `c` takes each channel from `b` where `c` is true. `pow` of a `vec3` works channel by
channel.

@pseudo
LinearToSrgb(l) = mix(l * 12.92, 1.055 * pow(l, 1 / 2.4) - 0.055,
                      greaterThan(l, 0.0031308))
the background: imageStore(LinearToSrgb(kBackground), 1)
a ball:         imageStore(LinearToSrgb((shown, shown, shown)), 1)

@mine

@seen The balls brighten to what a screen should show, and six checks pass. The four checks of the bars read black: the bars are Steps 18 and 19's.

## Step 18 · Every pixel's error, and a reduction a panel {think}

@job
The errors, and their sum a panel. `MakeResources` makes two buffers: the **errors**, one float a pixel of the balls'
row, device local; the **results**, six floats, host visible, zero to begin with. The set gains them at bindings 1 and
2. `balls.comp` writes each pixel's squared error, (shown - exact)² in light, and 0 off the ball. `reduce.comp`, new,
one group of 256 a panel: each invocation sums every 256th pixel of its panel, a tree in shared memory adds the 256
sums, and invocation 0 writes the root of the total over the panel's pixels to the panel's result. A barrier orders the
reduction after the balls; another the results before the CPU, which logs them in `Cleanup`.

@idea
1. **One number a panel.** A panel's error is the root mean square of its pixels' errors: the square root of the mean
   of the squares over the panel's 16,384 pixels, those off the ball 0. For an unbiased estimate it is a spread, as in
   Step 2, and it falls as 1 / √N.
2. **A group a panel, a tree a group.** As Lesson 58 ([Lesson 58](lesson:58#step-12), Step 12): 256 invocations, each
   first summing its own share, every 256th pixel from its own place, 64 of them; the 256 sums into shared memory; a
   `barrier()`; then strides of 128, 64, down to 1, each adding the entry a stride further on, with a `barrier()` after
   every step, outside the `if`; entry 0 holds the panel's sum. The panel's pixels are walked as one list, i from 0 to
   16,383: x is the panel's left column plus i modulo the panel, y is i over the panel.
3. **The order of the passes.** The reduction reads what the balls wrote: a memory barrier between the two dispatches,
   compute writes to compute reads and writes ([Lesson 26](lesson:26#step-25), Step 25). The CPU reads the results
   after the frame: `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), then the frame's fence, which
   the framework waits for, then `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13).

@figure poster

@plan
1. `Poster.hpp`: include `Resources/Buffer.hpp`; the override `Cleanup()`; members `errors_` and `results_`, optional
   `Buffer`s; and `reduce_` beside `balls_`.
2. `MakeResources`: the picture as before; then a `BufferBuilder()` of the width times the panel times the size of a
   `float`, the usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, `DeviceLocal`, named `"errors"`, into `errors_`; then a
   `HostBuffer()` of six zero floats, the same usage, named `"results"`, into `results_`.
3. `MakePipelines`: bindings 1 and 2, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`; the allocator two storage buffers; the
   writer each buffer's `Handle()`, from `0u`, `VK_WHOLE_SIZE`. A second pipeline, `"Shaders/reduce.comp"`, into
   `reduce_`.
4. `ExecuteIteration`, after the balls: `RecordMemoryBarrier()` from compute storage writes to compute storage reads and
   writes; the lambda for `reduce_` with `kPanels` by `1u` groups; `RecordHostReadBarrier()` from compute storage
   writes. Then the picture's [[move]], as before.
5. `Cleanup`: if there are no results, or they are not mapped, return success. `Invalidate()` them, returning a failure;
   copy the six floats out of `MappedData()`; log them; return success.
6. `Shaders/balls.comp`: the errors at binding 1, `std430`, `writeonly`, a `float` array. Off the ball, the pixel's entry
   is `0.0`; on it, the error, what it shows less the exact answer, squared, before the curve.
7. `Shaders/reduce.comp`, new: GLSL version 460; local size 256; the errors at binding 1, `readonly`; the results at
   binding 2, a `float` array `rms`, `writeonly`; the push block; a `shared` array `partial` of 256 floats.
8. `main`: the lane, `gl_LocalInvocationIndex`; the panel, `gl_WorkGroupID`'s x. A sum from `0.0`; for i from the lane
   while below the panel squared, up by `256u`: x and y as the idea says, and the sum plus the errors' entry y times
   `width` plus x. The sum into `partial` at the lane; `barrier()`.
9. A loop, `stride` from `128u` while above `0u`, halved each pass: if the lane is below it, its entry plus the one a
   stride further on; then, outside that `if`, `barrier()`. If the lane is `0u`: the panel's `rms` is `sqrt()` of the
   first entry over the panel squared, as a float.

@rules
the errors in light: (shown - exact)², before the curve | the bars measure the square root law, which holds in light. Measured on the stored numbers, after the curve: the first bar 0.2781, not 0.2098, and "The reduction measures one sample's error" fails (run b04).
a `barrier()` after the sums are written, and after every step of the tree, outside the `if` | each step reads entries other invocations wrote. Measured without the first: the tree added sums not yet written, even the exact panel got a bar, and four checks fail (run b14). Without the one in the loop: the first bar 0.0729, about a third, and three fail (run b10): a race, which another run need not repeat.
strides from 128, halving to 1 | 256 entries need 8 steps. Measured starting at 64: the upper half's sums are never added, every bar 0.71 as tall, and two checks fail (run b11).
one group a panel: `kPanels` groups | measured with one group: only the first bar, and two checks fail (run b12).
the root of the mean | measured without `sqrt`: the mean square, the first bar 0.0440, and three checks fail (run b13).
a memory barrier between the balls and the reduction | measured without it: stage 4 stops, "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer ...[errors], which was previously written by another vkCmdDispatch command" (run b15, layer 1.4.357).
the results read in `Cleanup`, after `RecordHostReadBarrier`, the frame's fence and `Invalidate` | the CPU sees what the GPU wrote only after the barrier and the fence, and, on memory that is not host-coherent, `Invalidate` (Lesson 16). The log line is for you; no check reads it: checked only by reading it.

@checks

@hint
`shared float partial[256];` is Lesson 57's shared memory; `gl_LocalInvocationIndex` numbers the group's invocations
from 0. A `HostBuffer` of a `std::array<float, 6>` of zeros, through `std::span`, is the results. The trap: the
`barrier()` in the loop must be outside the `if`: every invocation of the group must reach every `barrier()`.

@pseudo
MakeResources: picture; errors_ = BufferBuilder: width * panel * 4,
               STORAGE_BUFFER, DeviceLocal, "errors"
               results_ = HostBuffer(six zero floats, STORAGE_BUFFER)
MakePipelines: bindings 1, 2 storage buffers; reduce_ from reduce.comp
ExecuteIteration, after run(balls_, groups_):
    RecordMemoryBarrier(COMPUTE, WRITE -> COMPUTE, READ | WRITE)
    run(reduce_, 6, 1); RecordHostReadBarrier(COMPUTE, WRITE)
Cleanup: Invalidate results_; copy 6 floats; log them

balls.comp: off the ball errors[index] = 0
            on it errors[index] = (shown - exact)^2, before the curve
reduce.comp main (256 lanes, one group a panel):
    sum = 0; for i = lane; i < panel^2; i += 256:
        sum += errors[(i / panel) * width + p * panel + i % panel]
    partial[lane] = sum; barrier()
    for stride = 128; stride > 0; stride >>= 1:
        if lane < stride: partial[lane] += partial[lane + stride]
        barrier()
    lane 0: rms[p] = sqrt(partial[0] / (panel * panel))

@mine

@seen The picture is unchanged, and six checks pass as at Step 17. The run's log, `Apps/136b/Build/run.log`, now has a line with each panel's error, worked out on the GPU: about 0.21, 0.105, 0.053, 0.026, 0.013 and 0, each about half the one before. These are the finished app's numbers (run reference-b, Step 7): Step 18 runs the same balls and reduction, but no run of Step 18 printed its own.

## Step 19 · The bars {think}

@job
`Shaders/bars.comp`, new, and its pipeline: one invocation a pixel below the balls' row. Under each panel a bar 32
pixels wide, standing on the row 8 above the bottom, `round(rms x 800)` pixels tall; for panels 0 to 4, two white
marks 8 pixels wide, 2 pixels either side of it, where panel 0's error over √N puts the bar. Everything else is the
background. A barrier orders the bars after the reduction.

@idea
1. **The reduction made visible.** The results are six numbers in a buffer. The checks read pictures, so the bars draw
   them: a bar's height is its panel's error times 800, so the first, about 0.21, stands about 168 pixels, and each
   panel's bar half its left neighbour's. A check reads a bar's column as a mean: the taller the bar, the brighter the
   column.
2. **The marks: the law, drawn.** Panel 0's error over √N, N the panel's samples: where the bars should stand if the
   square root law holds. The bars meet their marks: the law, measured on the GPU.
3. **One more barrier.** The bars read what the reduction wrote: the same memory barrier, between the two dispatches.

@plan
1. `Poster.hpp`: `bars_` beside `balls_` and `reduce_`.
2. `MakePipelines`: a third pipeline, `"Shaders/bars.comp"`, into `bars_`.
3. `ExecuteIteration`, after the reduction and before `RecordHostReadBarrier()`: the same `RecordMemoryBarrier()`; the
   lambda for `bars_` with `groups_`.
4. `Shaders/bars.comp`, new: GLSL version 460; local size 8 by 8; the picture at binding 0, `rgba8`, `writeonly`; the
   results at binding 2, `readonly`; the push block; `kScale` of `800.0`, `kMargin` of `8`, `kHalfBar` of `16`,
   `kTick` of `8`, and `kBackground`, `kBar` and `kMark` as the README gives them; `LinearToSrgb()`.
5. `main`: the pixel; outside the picture, or in the balls' row, return. The panel; `across`, the column from the
   panel's middle; `base`, the height less `kMargin`; `above`, the base less the row.
6. The bar's height, `round()` of the panel's `rms` times `kScale`, as an `int`; the mark's, `round()` of panel 0's `rms`
   over the square root of 1 shifted left by twice the panel, times `kScale`, as an `int`, for panels below 5, else `-10`, nowhere.
7. The colour: `kBar` where the middle of the pixel, `across` plus `0.5`, is within `kHalfBar` of the middle and
   `above` is from 1 to the bar's height; else `kMark` where it is from `kHalfBar` plus 2 to that plus `kTick` across,
   and `above` is within 1 of the mark's height; else the background. `imageStore()` of it through `LinearToSrgb()`.

@rules
a bar `round(rms x 800)` pixels tall, 32 wide, centred, standing on the row 8 above the bottom | the checks read four columns, 14 either side of the panel's middle (the bars of panels 0, 2 and 4, and panel 5's, where no bar should stand), rows 132 to 311, as a mean: their ranges are those heights.
the marks beside the bars, never on them | a mark on a bar's column would change its mean; no check reads the marks.
the same memory barrier before the bars | measured without it: stage 4 stops, "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer ...[results], which was previously written by another vkCmdDispatch command" (run b16, layer 1.4.357).

@checks

@hint
`abs(across + 0.5)` measures from the middle line, so a bar of 32 pixels is 16 either side. `round` returns a float:
`int()` it.

@pseudo
main (8 x 8, below the balls' row):
    p = pixel.x / panel; across = pixel.x - p * panel - panel / 2
    base = size.y - kMargin; above = base - pixel.y
    bar  = int(round(rms[p] * kScale))
    mark = p < 5 ? int(round(rms[0] / sqrt(1 << (2 * p)) * kScale)) : -10
    colour = kBackground
    if |across + 0.5| < kHalfBar and 1 <= above <= bar: colour = kBar
    else if kHalfBar + 2 <= |across + 0.5| < kHalfBar + 2 + kTick
            and |above - mark| <= 1: colour = kMark
    imageStore(LinearToSrgb(colour), 1)

@mine

@seen All five stages pass for App B, 10 of 10: under each ball its bar, each half the one before and standing at its marks, and no bar under the exact ball.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 136
RunApps.bat 136
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The earlier app of this lesson, one program in
plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10 November, and passed; these two apps have not been.
Every picture check is a range that held for 21 seeds (Step 6); another GPU's arithmetic and rounding should stay
inside them, but has not been tried.

Then play. App A, built once, run as `RunApps` runs it with only `--frames` changed; the darts' region of the checks,
its mean, four times that, an estimate of pi, and its spread against `sqrt(0.785 x 0.215 / darts)`
(`renders/play.sh`):

@terminal renders/play.out

Every 4 times the frames, half the spread, each within 3% of the prediction: 0.2032 at 1 frame, 0.0131 at 256. The
mean of 16,384 pixels hardly [[moves]]: four times it, an estimate of pi, came out 3.1381 to 3.1409, read from pixels
of 8 bits, each rounded to a 255th.

@box At work
Path tracers are judged by the noise they reach in a given time, and 1 / √N is the law every one of them fights: a
render that is twice as clean costs four times the rays, unless each sample strays less. Renderers measure their noise
the way App B does, against a reference rendered with far more samples, and many stop sampling a pixel once its
estimated spread is small enough, and keep sampling the pixels that are still noisy.
@end

# Where this shows up next

- [Lesson 137](lesson:137) is importance sampling in practice: the same estimates with directions drawn where the light
  is, each sample straying less.
- [Lesson 138](lesson:138) builds App A's running mean into the framework, and [Lesson 139](lesson:139) its random
  numbers per pixel.
