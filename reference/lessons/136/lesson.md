lesson: 136
title: Monte Carlo estimation
emoji: 🎲
kind: Shader
shape: 4
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 135, about ten minutes. A colleague's uniform estimate comes out half the answer, however many
draws it takes. Before you open a hint, say how much solid angle a hemisphere has.

@fixit 135a

# Before you start

@outcome
An **estimate** is an average of random **samples**. Its mean is the mean of one sample. Its **spread**, how far one
pixel strays, is one sample's over the square root of how many there are. Two apps of yours on your framework show it,
and `RunApps` checks both. App A throws **darts** at a square, 4 a pixel a frame, and counts the share inside a quarter
circle, pi / 4. Beside it a ball floats over a floor, and every point counts the share of its rays that meet nothing,
how open it is. Both are averaged by hand over 16 frames, with new random numbers every frame, and both converge. App B
is a **poster**: one ball six times under an even sky, estimated with 1, 4, 16, 64 and 256 samples a pixel and then
exactly. Each panel's error is measured on the GPU by a reduction and drawn as a bar, each bar half the one before.
Measured first, on the course's GPU, with a program in plain Vulkan: a floor whose answer is 1/3, in four bands of 4,
16, 64 and 256 samples. Also how far its numbers [[move]] with other random numbers, and five mistakes.

**Time:** about four hours. Ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An estimate is an average {background}

Lesson 135 estimated an integral by averaging samples, `f x L_i x cos(theta) / pdf` for random directions. Each sample
is a random number with a **mean**, what it comes to on average, and a **spread**, how far one sample strays from that:
its standard deviation.

Take a floor of albedo 0.5 (Lesson 135's had 0.75) under Lesson 135's sky, whose radiance from a direction is that
direction's `cos(theta)`. A uniform sample is f, `0.5 / pi`, times L_i, `cos(theta)`, times the cosine term,
`cos(theta)`, over the pdf, `1 / (2 pi)`: `(0.5 / pi) x cos(theta) x cos(theta) x 2 pi`, which is `cos(theta)^2`, with
`cos(theta)` uniform in [0, 1). Its mean is the average of `c^2` for `c` from 0 to 1,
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
0.0186 at 256. The lessons that follow are mostly about the other way: making each sample stray less.

## Step 3 · Measured: four bands, and other random numbers {background}

A shader run from a program in plain Vulkan, built with the course's compiler, MSVC 19.51. Lesson 135's floor and sky
with albedo 0.5 and uniform directions, 256 by 128, in four bands of 64 columns. The first band 4 samples a pixel,
each band four times the one before. Each band's mean and spread taken as `RunApps`' checks take them: (r + g + b) / 3
of each pixel, and the standard deviation of a band's pixels. The shader holds part of Step 16's code, so it and its
program are not in your copy. Everything the program printed is in `renders/make.out`:

@terminal renders/make.out 1-10

@image 136-given.png The four bands, 4, 16, 64 and 256 samples a pixel, left to right.

Every band's mean came out 1/3 to within 0.001. The spreads, 0.1475, 0.0735, 0.0375 and 0.0189, are within 2% of
0.298 / √N, and each about half the one before. The line `pixel (0, 0) 41; (1, 0) 136` is the red byte, 0 to 255, of
the first two pixels of the top row: two different estimates, as two pixels should be. Step 4 comes back to them.
The line `layer: nothing` is from the program's own messenger, which takes the validation layer's errors only
and lets every call go on (it returns `VK_FALSE`): the layer reported no error. The program ran on the course's
setup: validation layer 1.4.357, on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318).

A check of a noisy picture cannot ask for one value: another shader, another seed, even another generator draws other
random numbers, and every value [[moves]] a little. So a check is a range, and the range must hold for any correct
shader. The same program measured how far, and no band's mean or spread came near the ends of the ranges a check might
use.

@details Deeper: how far the numbers moved
The shader was changed only in where its numbers come from:

- 100 other seed constants;
- 100 streams of PCG, the generator Lesson 139 builds;
- the shader's own numbers rounded down and up to 8 bits, since the specification lets a GPU return either of the two
  nearest values.

Every run's values are in `renders/streams.out`. Against ranges a check might use, 0.32 to 0.35 for each band's mean
and, for its spread, about 11% below and 13% to 16% above 0.298 / √N:

@terminal renders/streams.out 207-211

@terminal renders/streams.out 233-243

Over the 200 streams on this GPU no band's mean or spread came within 8 standard deviations of either end of its
range: the nearest, band 1's mean, was 8.4 away. Were every pixel rounded down, band 1's mean would sit 0.002 lower:
(0.3333 - 0.0020 - 0.32) / 0.00158 = 7.2 standard deviations from its end, arithmetic on those runs.
Rounding every pixel down or up [[moved]] each band's mean by 0.002, and its spread by at most 0.0001. Pixel (0, 0)
came out from 6 to 192. An estimate of 4 samples is black only if its four `cos(theta)^2` add up to less than 2/255.
The chance is 1.90 in 100,000 on a GPU that rounds to nearest (the last line). On one that rounds down, below 4/255:
7.6 in 100,000.
@end

Step 6 measures other seeds for the two apps' checks.

## Step 4 · Measured: five mistakes {background}

The same program, with its shader changed one way at a time:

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

Two of these the apps rest on: without the pixel in its numbers, every pixel is one and the same estimate; and an
average divided by anything but N is biased.

@details Deeper: what each change did
- **The pixel left out of the seed**: every pixel draws the same random numbers, so every pixel of a band is the same
  one estimate. The band has no spread at all, and its mean is one guess, 0.1608 for 4 samples and 0.3765 for 256.
  Pixels (0, 0) and (1, 0) are both 41.
- **N - 1**: dividing a sum of squared differences by N - 1 is the correction for estimating a variance from its own
  samples' mean; it does not belong on a mean. Divided by 3 instead of 4, every 4-sample pixel is 4/3 as bright as it
  should be, 0.444. At 16 samples it is 16/15 as bright, 0.356. At 64 and 256 the means are 0.3383 and 0.3345, a bias
  too small to see.
- **Divided by 4 whatever N**: band 2's sum of 16 samples divided by 4 is 4 times too bright, clamped to 1 by the 8 bits
  of the frame.
- **The seed without its constant**: this shader's seed is the hash of three numbers joined by exclusive or. They
  are the pixel's x times 9781, its y times 6271, and the constant 0x9E3779B9. Without the constant, pixel (0, 0)'s
  seed is the hash of 0, which is 0, and its next number the hash of 0 again. Every `cos(theta)` it draws is 0, and
  the pixel is black: `pixel (0, 0) 0`.
@end

@details Deeper: why the hash sends only 0 to 0
Each of the hash's steps can be undone (a shift and an exclusive or, or a multiply by an odd number), so no two inputs
give the same output, and 0 already gives 0. The constant keeps every seed of an image this size off 0 (x times 9781
and y times 6271 stay below 2^22 here, and the constant is above 2^31), so no pixel's numbers ever stop.
@end

## Step 5 · Two apps: darts and a shade, and a poster {background}

Steps 1 to 4 measured one estimator on a floor, with a program in plain Vulkan. Now two apps of yours, on your
framework, use what they found: App A to watch two estimates converge, App B to measure the square root law on the GPU.

**App A, darts and a shade.** Both of its halves estimate a **share**: throw something at random many times, count what
lands, divide by the throws. A share is a mean of samples each 1 or 0, so Steps 1 and 2 hold for it. A sample of mean p
strays by `sqrt(p (1 - p))`, and the mean of N of them by that over √N.

- The left half is a **dartboard**. A dart is a point (x, y) of the unit square, each from 0 to 1; it lands inside the
  quarter circle of radius 1 when `x * x + y * y < 1`. The quarter circle covers pi / 4 of the square, so the share of
  darts inside is pi / 4, 0.785, on average: four times it is an estimate of pi. Every pixel throws 4 darts a frame of
  its own, and keeps the share of all its darts so far.
- The right half is a ball of radius 1 floating at height 2 over a floor, traced by ray queries from a compute shader.
  Every point the camera sees sends 4 rays a frame over the hemisphere above it, **cosine-weighted** as in
  [Lesson 131](lesson:131#step-13) (Step 13 there). The point counts those that meet nothing: the share is how
  **open** the point is. Two of its answers are known exactly, and Step 12 works them out: the floor right under the
  ball is **3/4 open**, and the ball's front, at its middle, **1/2 open**.
- **By hand, over frames.** The app runs 16 frames, each with new random numbers, and every pixel keeps the mean of
  its estimates so far (Step 13). Lesson 138 builds accumulation into the framework and Lesson 139 random numbers per
  pixel; here both are done by hand, in a few lines.

@figure darts

**App B, a poster.** Six panels, each the same ball seen straight on under an even sky: 1 from every direction above
the horizon, nothing from below. Panels 0 to 4 estimate the light the ball sends back with 1, 4, 16, 64 and 256 uniform
directions a pixel, the uniform sample of Step 1; panel 5 draws the exact answer. Each panel's error, measured on the
GPU (Step 18), is drawn as a bar under it, with two white marks where 1 / √N puts it from the first. The picture is
written through the sRGB curve of [Lesson 46](lesson:46#step-2) (Step 2 there), as a screen wants.

@figure poster

@image 136-reference-a.png,136-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 256, after 16 frames, and App B, 768 by 320.

## Step 6 · Measured: other seeds {background}

Step 3 said a check of a noisy picture is a range. Both apps take a `--seed`: App A's seeds the CPU's generator, App
B's is mixed into every pixel's numbers. Each finished app, built once against the course's [[reference]] framework,
was run as `RunApps` runs it with the seeds 1 to 20 and with its default. Each check's region was read as the checks
read it, its mean and spread (every run is in `renders/seeds.out`). An app's header line lists its regions in
expected.spec's order, each by its corners, x0 y0 x1 y1; each row is one seed, then each region's mean and spread,
parted by `|`:

@terminal renders/seeds.out 1-3

@terminal renders/seeds.out 22-25

@terminal renders/seeds.out 44-44

Every one of the 42 runs stayed inside the range of every region its app's checks read: the nearest any value
came to an end was 0.0035, the 256-sample grain (`renders/seedranges.out`, from `renders/seedranges.py`).

@details Deeper: each region's values over the 21 runs
Over the 21 runs of App A the darts' mean went from 0.7838 to 0.7855, against a range of 0.775 to 0.795. Their
spread went from 0.0512 to 0.0521, against at least 0.045 and at most 0.058: sqrt(0.785 x 0.215 / 64) is 0.0513.
The floor under the ball went from 0.7458 to 0.7643 (range 0.73 to 0.78), the ball's front from 0.5020 to 0.5154
(0.48 to 0.535), the open floor from 0.9730 to 0.9743 (0.96 to 1). App B's exact ball does not depend on the seed; its
other regions stayed inside their ranges in every run, the one-sample grain from 0.3614 to 0.3749 (0.25 to 0.45).
@end

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework
(`renders/appvariants.out` holds every run; the mistakes are `renders/variants/*.patch`). A mistake shows in one of
three ways. Stage 3 stops when the shader lacks an instruction the spec looks for: App A has one such check, App B
none. Stage 4 fails when the validation layer reported an error during the run: FRG's messenger lets the frame go on,
and the run fails at its end on the count. Stage 5 counts the picture checks that pass: 6 for App A, 10 for App B.
{os|Three|Four} of App A's mistakes pass every check, and are wrong all the same. Each build step quotes the runs of its own
mistakes in its By hand.

@image 136-a03-not-averaged.png,136-b07-one-sample-everywhere.png Left: App A showing each frame's estimate, not the mean of the frames so far (run a03). Right: App B with one sample in every panel (run b07): every bar as tall as the first.

@details Deeper: every run, by step
| Run | Step | The mistake | Where `RunApps` stops |
|---|---|---|---|
| a01 | 11 | no `rayQueryProceedEXT` | stage 3 |
| a02 | 11 | a dart inside when x + y < 1 | stage 5, 4 of 6 |
| a03 | 13 | the picture shows the frame's estimate | stage 5, 3 of 6 |
| a04 | 13 | each new frame weighs one half | stage 5, 4 of 6 |
| a05 | 13 | the estimates added, not averaged | stage 5, 2 of 6 |
| a06 | 13 | a new generator every frame: the same seed | stage 5, 5 of 6 |
| a07 | 11 | the pixel left out of the state | stage 5, 2 of 6 |
| a08 | 13 | the frame's seed left out of the shader | stage 5, 5 of 6 |
| a09 | 12 | uniform directions, counted 1 or 0 | stage 5, 5 of 6 |
| a10 | 12 | rays only 1 long | stage 5, 4 of 6 |
| a11 | 12 | the rays that meet something counted | stage 5, 4 of 6 |
| a12 | 12 | rays from the hit point itself | stage 5, 3 of 6 |
| a13 | 12 | `OffsetRayOrigin` given the normal turned round | stage 5, 3 of 6 |
| a14 | 10 | the floor one square of 1000 | stage 5, 5 of 6 |
| a15 | 12 | the ball's normal from the origin | stage 5, 5 of 6 |
| a16 | 13 | frame k weighed 1 / k | passes, 6 of 6 |
| a17 | 13 | no barrier before a frame reads the average | passes, 6 of 6 |
| a18 | 13 | the average from `UNDEFINED` every frame | passes, 6 of 6 |
| a19 | 13 | frame 0 reads the average too | {os|stage 5, 3 of 6|passes, 6 of 6} |
| a20 | 9 | `--samples` 16 by default | stage 5, 5 of 6 |

| Run | Step | The mistake | Where `RunApps` stops |
|---|---|---|---|
| b01 | 17 | no sRGB curve anywhere | stage 5, 2 of 10 |
| b02 | 17 | the background without the curve | stage 5, 9 of 10 |
| b03 | 17 | the 2.2 shortcut for the curve | stage 5, 9 of 10 |
| b04 | 18 | the errors taken after the curve | stage 5, 9 of 10 |
| b05 | 16 | the uniform pdf written 1 / pi | stage 5, 6 of 10 |
| b06 | 16 | the cosine left out of the sample | stage 5, 6 of 10 |
| b07 | 16 | one sample in every panel | stage 5, 5 of 10 |
| b08 | 16 | the sum divided by 4 whatever the samples | stage 5, 3 of 10 |
| b09 | 16 | the pixel left out of the state | stage 5, 7 of 10 |
| b10 | 18 | no `barrier()` in the tree's loop | stage 5, 7 of 10 |
| b11 | 18 | the tree's strides from 64 | stage 5, 8 of 10 |
| b12 | 18 | the reduction one group, not one a panel | stage 5, 8 of 10 |
| b13 | 18 | the root left out | stage 5, 7 of 10 |
| b14 | 18 | no `barrier()` before the tree | stage 5, {os|7|6} of 10 |
| b15 | 18 | no barrier between the balls and the reduction | stage 4 |
| b16 | 19 | no barrier between the reduction and the bars | stage 4 |
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/136a/Source/` (new) | `main.cpp`, `Converge.hpp`, `Converge.cpp`, `Shaders/converge.comp` | 9 to 13 |
| `Apps/136b/Source/` (new) | `main.cpp`, `Poster.hpp`, `Poster.cpp`, `Shaders/balls.comp`, `Shaders/reduce.comp`, `Shaders/bars.comp` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). App A's README gives its shader's first lines: the set, the push constants and the
constants are the contract between the shader and its app, and the numbers the checks read the picture by. App B's
README gives the bindings and the push block its three shaders share, and every constant.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it.

`RunApps.bat 136` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 136a` runs only App A. Run `RunApps.bat 136a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its options, and a device that can trace {think sim=9}

App A's three C++ files in a first form that runs: `main.cpp`, `Converge.hpp` and `Converge.cpp`. The class
`Apps::Converge` reads two options of its own, makes a device that can trace, and clears each frame to one dark grey
until Step 11 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                          // bytes 26, 26, 26: a stand-in until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** The constructor names the app `"Converge"` and declares `--samples` (darts, and occlusion rays, a
pixel a frame; 4) and `--seed` (the CPU generator's seed; 136). `Setup` runs one step, `"device"`, and each frame clears
`whole` of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

An option is declared in the constructor with `AddOption`: its name without the dashes, a line of help, and the member
it is read into. The framework parses the command line after the constructor and before `Setup`
([Lesson 37](lesson:37#step-17), Step 17), so the member holds its default unless the command line gave another value.
The throws decide how fast the estimates settle; the seed decides which random numbers they draw, so a run can be
repeated exactly, or with other numbers (Step 6).

The device is the one Lesson 126's apps made ([Lesson 126](lesson:126#step-8), Step 8): a `DeviceFeatureSet` with
the queue, extensions and features the README lists; `bufferDeviceAddress` because a build reads its inputs by address.
Drawing, on by default, stays asked for: Step 11's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A GPU without them is not chosen. A device that cannot be made
comes back from `Setup` as an error, which the framework logs before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21).

The target is in `UNDEFINED` at the start of every frame. A clear writes only in some layouts ("imageLayout must be
VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL",
`VUID-vkCmdClearColorImage-imageLayout-01394`). A transition ([Lesson 26](lesson:26#step-14), Step 14) takes the
target there, and after the clear on to the layout the framework captures it from.

@byhand
Q: `--samples` given 16 as its default?
A: After 16 frames every pixel holds 256 darts, and their spread falls to 0.0258, below the 0.045 that "Every pixel throws its own darts" asks for: 5 of 6 (run a20). The checks run with the defaults.
Q: The device made without `rayQuery`?
A: Lesson 126 measured it: the layer reports the shader's module, and stage 4 stops ([Lesson 126](lesson:126#step-8), Step 8, its run a19).
Q: `--seed` given another default?
A: The checks still pass: 21 seeds were run, and every one passed every check (Step 6).

**Also required.** The class `Apps::Converge`, final, in `Source/Converge.hpp` and `Source/Converge.cpp`, `main.cpp`
only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). No run here left a transition out,
so they are checked only by reading.

**Write** `main.cpp`, `Converge.hpp` and `Converge.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
The framework reads the command line between two of your functions. Which must declare the options, and which may use
their values?

@nudge
The target arrives in `UNDEFINED`. Which layout does the clear need, and which does the framework capture from?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 10 · A floor and a ball {think sim=10}

`Setup` gains a step `"scene"`, which builds what the right half's rays will meet: two bottom levels, the floor and the
ball, and one top level of two [[instances]]. The floor's mesh, and the ball's transform:

```
Common::Mesh floor = Common::MakePlane(1000.f, 100u);   // 10201 vertices, 60000 indices: 20000 triangles, squares of 10
glm::mat4 lift = glm::translate(glm::mat4(1.f), glm::vec3{0.f, 2.f, 0.f});  // the ball's transform: up by 2
glm::vec4 lowest = lift * glm::vec4{0.f, -1.f, 0.f, 1.f};    // (0, 1, 0): the ball's lowest point, 1 above the floor
const float* columns = glm::value_ptr(lift);                 // columns[13] is 2: the move, in the last column
```

**The contract.** `"scene"` builds one bottom level of `Common::MakePlane(1000, 100)` and one of
`Common::MakeSphere(1, 64, 32)`, and one top level of two records: the floor untransformed, custom index 0, then the
ball lifted by 2, custom index 1. It keeps the three structures as members, logs
`the scene: a floor of 1000 and a ball of radius 1 at height 2, a top level of N bytes`, returns `InvalidArgument` for a
mesh `ValidateTriangles` finds a problem in or a record `MakeInstance` refuses, and a failed build's error as it was.

Each mesh is built as Lesson 126's App A built its plane and sphere ([Lesson 126](lesson:126#step-9), Step 9), in the
order the README gives. `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds and waits, so the buffers
can be locals. `glm::mat4` keeps its 16 floats column by column, and
`AsInstanceDesc` takes them in that order. The custom index says which [[surface]] a ray hit: Step 12's shader takes the
floor's normal straight up and the ball's from its centre.

The floor is that wide because the ball's front is 1/2 open only if the floor hides the whole lower half of its
hemisphere, out to the horizon (Step 12). It is cut into small squares because floats are further apart the larger
they are ([Lesson 129](lesson:129#step-1), Step 1). The GPU's test of a ray against a triangle whose corners lie at 500
is that much coarser than against one whose corners lie within 10.

@byhand
Q: A ray leaves a point 2 above the floor and falls 1 for every 250 it travels. How far away does it meet the floor?
A: 500, as far as the floor's edge reaches from its centre: a ray that falls less steeply misses the floor.
Q: The floor one square of 1000, `MakePlane(1000, 1)`?
A: Its two triangles have corners at 500, where floats are 3.05e-5 apart against 9.5e-7 at 10, 32 times coarser. Rays from just above the floor met it again: the open floor near the camera came out 0.9301, below the 0.96 its check needs, with dark lines across it, 5 of 6 (run a14).
Q: A stride of 12, the size of a position alone?
A: The build reads normals and texture coordinates as positions. No run here measured it; Lesson 115 did: the meshes are splinters ([Lesson 115](lesson:115#step-17), Step 17, its run b12).

**Also required.** The ball's sphere `MakeSphere(1, 64, 32)`: radius 1, as the checks' exact answers assume (Step 12).

**Write** the step `"scene"`, a private `BuildScene()`, the members `floor_`, `ball_` and `scene_`, and the constants
`kFloor`, `kBall`, `kFloorSize`, `kFloorSquares` and `kBallHeight` in an unnamed namespace.

@details Need a reminder? A lambda's return type
A lambda's return type is worked out from its `return` statements. When they return different types, an error in one
place and a `Result<void>` in another, write the type after the parameters: `[&](int n) -> Result<void> { ... }`.
@end

@nudge
The two meshes are built the same way. What must the one piece of code be told, to build either?

@nudge
Which of the two records is [[moved]], and which number tells the shader which one a ray met?

@mine

@seen Still stage 3: the shader is Step 11's. The new step first runs at Step 11; its log line is then in `Apps/136a/Output/RunApps/Converge.log`.

## Step 11 · The picture, the pipeline, and one frame's darts {think sim=11}

`Source/Shaders/converge.comp`, new, and in `Converge` the picture, the set, the pipeline and a frame that runs it. On
the left the shader throws each pixel's darts; on the right it finds what each pixel sees.

**The app's half.** As Lesson 135's App A ([Lesson 135](lesson:135#step-10), Step 10): a compute shader writes a
**picture** of its own, `R8G8B8A8_UNORM`, the target's size, with storage and transfer-source usage. Each frame
blits it onto the target, pixel for pixel. With `--window` the target is a swapchain image, which has no storage usage
([Lesson 37](lesson:37#step-16), Step 16). One set layout for the compute stage: binding 0 the picture, a storage
image, in `GENERAL`; binding 2 the top level; binding 1 waits for Step 13. One invocation a pixel, in groups of 8 by 8:
`DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups up, and `ValidateDispatch` (Step 11 there),
given `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10), checks them. The push constants are three
`uint32_t`s, 12 bytes: the frame's index, the frame's seed (0 for now) and `samples`.

**The contract.** `"images"` makes the picture; `"pipeline"` makes the set, the groups and the pipeline, returns
`NotSupported` with the first problem `ValidateDispatch` lists, and logs
`64 x 32 groups of 8 x 8; 4 darts and rays a pixel a frame` at the checks' size. Each frame pushes `Push`, dispatches,
and blits the picture onto the target, left in `FinalLayout()`.

**The maths, whole.** A pixel's numbers: its **state** starts as `Hash` of its index, y times the width plus x,
exclusive or the frame's seed. `Hash` is the README's "lowbias32", one-to-one (Step 4), so no two pixels start from the
same state. Each number, `Random(state)`, is the state hashed again, its top 24 bits over 2^24: from 0 to just under 1.

A dart is two numbers, x then y; it lands inside when `x * x + y * y < 1`. The pixel's estimate is the darts inside over
the darts thrown: 0, 1/4, 1/2, 3/4 or 1 with 4 darts, and pi / 4 on average (Step 5). The panel is the unit square with
its corner bottom left. A pixel whose centre lies within 0.75 / height of distance 1 from that corner is drawn `kArc`,
orange, over its estimate, for the eye.

The right half's camera is Lesson 135's pinhole: `forward` from `kEye` to `kLookAt`, `right` and `up` across it, the
pixel's centre from -1 to 1 in its half, and a ray through it. One query, opaque, walked with `rayQueryProceedEXT` to
the end. A ray that commits nothing shows `kSky`.

One pixel of the darts' half, at 512 by 256, on any frame for now:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1
uint32_t state = Hash(200u * 512u + 100u) ^ 0u;   // 295822358: pixel (100, 200), the frame's seed 0 for now
float x = Random(state), y = Random(state);       // (0.8765, 0.3546): the pixel's first dart
bool inside = x * x + y * y < 1.f;                // true: 0.894, below 1
```

Its other three darts land inside too: 4 of 4, an estimate of 1. With the seed 0 on every frame, every frame throws
the same four darts.

@question 0.85 0.001
**One dart.** The numbers 0.6 and 0.7, x then y. What is `x * x + y * y`?
@hint
Square each, and add.
@worked
0.36 + 0.49 = 0.85: below 1, so the dart lands inside the quarter circle.
@end

@question 1 0
**Pixel (0, 0).** With the frame's seed 0, what is this pixel's estimate?
@hint
Its index is 0. What does each step of the hash do to 0?
@worked
The state is `Hash(0) ^ 0`, and `Hash(0)` is 0: a shift of 0 is 0, and 0 times anything is 0. Every number it draws is
0, every dart lands on the corner, inside: 4 of 4, 1. (The pixel lies on the arc, so it shows orange all the same.)
@end

@question 0.205 0.001
**One frame's grain.** A pixel's estimate from 4 darts, each inside with the chance p = 0.785. Its spread?
@hint
One dart strays by `sqrt(p (1 - p))`; a mean of N by that over √N.
@worked
`sqrt(0.785 x 0.215 / 4)` = 0.205.
@end

**Write** `converge.comp`: the README's first lines and constants, less the declaration of `average`, `kPi`, `kFloor`
and `kBallCentre`, which later steps add; `Hash` and `Random`; then `main`. Its edge cases:

- an invocation outside the image returns;
- the left half is x below half the width;
- `Random` takes the state `inout`;
- the arc's y counts up from the bottom, the height less the row;
- the index is a `uint`, so convert the pixel's signed coordinates;
- a camera ray that commits nothing stores `kSky` and returns;
- one that meets something counts, for now, as wholly open, 1.

And in `Converge`: the steps `"images"` and `"pipeline"`, with `MakeImages()` and `MakePipeline()`; the struct
`Push`; the members; and the frame's dispatch and blit in place of the clear.

@byhand
Q: A dart counted inside when `x + y < 1`?
A: That is the triangle under the diagonal, half the square: the darts' mean 0.5000, and their grain 0.0606, above the 0.058 allowed, 4 of 6 (run a02).
Q: No `rayQueryProceedEXT`?
A: Stage 3 stops: "Every ray query is walked through the scene". `OpRayQueryProceedKHR` does not appear in the compiled shader (run a01). A query commits nothing until it is walked.
Q: The state the frame's seed alone, without the pixel's hash?
A: Every pixel throws the same darts. Measured with Step 13's mean in place: no grain at all, 0, and one guess, 0.8118, for every pixel, 2 of 6 (run a07).
Q: A size the GPU cannot dispatch?
A: `ValidateDispatch` lists a problem and `Setup` returns `NotSupported` with it. Checked only by reading: no run here gives such a size.

**Also required.** `Converge::Push` laid out as the shader's `push_constant` block, three `uint32_t`s in its order,
12 bytes: hold it with a `static_assert`. A wrong [[layout]] shows only as wrong numbers.

@details Need a reminder? static_assert
`static_assert(condition, "message");` is checked by the compiler: if the condition is false, the build stops with the
message. `sizeof(T)` is the bytes an object of type `T` takes.
@end

@nudge
The arc is measured from the panel's bottom left corner, but image rows count down from the top. Which y measures up?

@nudge
`Random` changes the state it is given. Where would every dart of a pixel land if each call got a copy?

@mine

@seen Every stage runs now. On the left, one frame of 4 darts a pixel: each pixel 0, 1/4, 1/2, 3/4 or 1, a coarse grain, spread 0.2038, under the orange quarter circle. On the right the sky, and the floor and the ball white, every point counted wholly open. Three checks pass: the darts' mean, their grain is there, and the open floor, which is white; the floor under the ball and the ball's front are 1.0000, and the darts' grain is one frame's.

## Step 12 · How open each point is {think sim=12}

`converge.comp` again: Step 11's stand-in, 1 wherever the camera's ray meets something, becomes the share of `samples`
rays from the hit point that meet nothing.

**The maths, whole.** The hit point is `kEye` plus the hit distance times the ray's direction. Its normal: straight up
on the floor (custom index `kFloor`), and on the ball the point less the ball's centre, (0, 2, 0), made unit length.

The rays start at `OffsetRayOrigin` ([Lesson 129](lesson:129#step-8), Step 8) of the point and the normal. A ray that
starts exactly on the floor can meet the floor's own triangle at a distance of almost 0, and count as blocked. In GLSL,
as Lesson 132's apps port it, each coordinate's bits, read as an integer, [[move]] by the whole part of 256 times the
normal's component (153 for 0.6). So the point moves along the normal. A coordinate whose size is below 1/32, where
float steps are tiny, [[moves]] by the normal's over 65,536 instead.

The directions are cosine-weighted, as in [Lesson 131](lesson:131#step-13) (Step 13 there). Each draws r, the next
number, and an angle, a whole turn times the one after. The point `(cos φ sqrt(r), sin φ sqrt(r), sqrt(1 - r))` about
+z is turned to stand on the normal by Duff and others' basis (as Lesson 135's App A). With cosine-weighted directions
each ray already weighs as much as an even sky's light from its direction ([Lesson 135](lesson:135#step-2), Step 2:
the cosine cancels). So each counts 1 if it meets nothing within 1000, 0 if it meets something, and the share is the
answer. The rays have
no radius: they reach 1000, past the floor's edge, 500 away, so two answers are exact.

Right under the ball's centre, the ball fills a cone about the normal; a cone of half-angle a holds sin² a of the
cosine-weighted directions:

```
float height = 2.f, radius = 1.f;          // the ball's centre above the point under it, and its radius
float sinHalf = radius / height;           // 0.5: the ball fills a cone about the normal, half-angle 30 degrees
float hidden = sinHalf * sinHalf;          // 0.25: such a cone holds sin² of the cosine-weighted directions
float open = 1.f - hidden;                 // 0.75: the floor under the ball is three quarters open
RayTracing::Vec3 origin = RayTracing::OffsetRayOrigin({0.5f, 0.f, 3.f}, {0.f, 1.f, 0.f});  // (0.5, 0.0000153, 3)
```

The last line is a floor point near the camera. Its y, 0, is below 1/32, so it [[moves]] up by 1/65,536; 0.5 and 3
[[move]] by 0 steps, the normal's x and z being 0. Where the ball faces the camera, at its middle, the normal is level.
The floor, reaching to the horizon, hides the lower half of its hemisphere, and nothing hides the upper half. So the
ball's front is 1/2 open.

@question 0.9375 0.0001
**A higher ball.** A ball of radius 1 whose centre is 4 above a floor point. How open is the point?
@hint
The sine of the cone's half-angle is the radius over the distance.
@worked
sin a = 1/4, so the ball hides (1/4)² = 1/16 of the cosine-weighted directions: 1 - 1/16 = 0.9375 open.
@end

@question 0.8 0.0001
**One direction's height.** The first number drawn for a direction, r, is 0.36. How far up the normal does the
direction lean?
@hint
The third coordinate of the point about +z.
@worked
`sqrt(1 - 0.36)` = 0.8, whatever the angle: the angle only turns the direction about the normal.
@end

@question 0.0000153 0.0000001
**The offset on the floor.** A floor point's y is 0, its normal (0, 1, 0). What is the origin's y?
@hint
Is 0 below 1/32?
@worked
Yes, so y [[moves]] by the normal's y over 65,536: 1/65,536 = 0.0000153.
@end

**Write** in `converge.comp`:

- `kPi`, `kFloor` and `kBallCentre` as the README gives them;
- `OffsetRayOrigin`, ported from Lesson 129;
- `AboutNormal` and `CosineDirection` as the README gives them;
- a function that tells whether one ray meets anything;
- in `main`, the hit point, its normal, and the estimate.

Its edge cases:

- the custom index comes back as an `int`, so compare it with `int(kFloor)`;
- the rays start at the [[moved]] origin, but the normal and the directions come from the point itself;
- a coordinate below 0 [[moves]] its bits the other way;
- every ray is a query of its own, walked to the end, reaching 1000;
- the darts' half is unchanged.

@byhand
Q: The ball's normal taken from the origin, `normalize(p)`?
A: On the ball's front it tilts up, towards the open sky: the front comes out 0.6756, and "The ball's front, at its middle, is half open" fails, 5 of 6 (run a15).
Q: The rays started from the hit point itself?
A: The floor meets its own triangles: under the ball 0.4444, the ball's front 0.3256, the open floor 0.6982 where it should be 0.973, 3 of 6 (run a12).
Q: `OffsetRayOrigin` given the normal turned round?
A: Every origin [[moves]] into its [[surface]], and every ray is blocked: black, 0.0000 in all three regions of the shade, 3 of 6 (run a13).
Q: Uniform directions, still counted 1 or 0?
A: The horizon then weighs as much as the zenith: under the ball 0.8703, not 3/4, 5 of 6 (run a09).
Q: The rays that meet something counted?
A: The share blocked, not open: under the ball 0.2450, the open floor 0.0267, 4 of 6 (run a11).
Q: Rays only 1 long, Lesson 131's radius?
A: The ball, 1 above the floor under it, is out of reach: under the ball 1.0000, the front 0.9995, 4 of 6 (run a10).

@nudge
The ray's origin is the [[moved]] point. Which point do the normal and the directions come from?

@nudge
Which number tells the floor from the ball, and of which type does the query give it?

@mine

@seen The shade appears: the ball dark below, where the floor hides its hemisphere, and its shadow on the floor under it, grainy, 4 rays a pixel. Five checks pass. The darts are still one frame's grain: every frame drew the same numbers, so the last frame is the first again.

## Step 13 · The running mean, and a new seed every frame {think sim=13}

Both estimates averaged over the frames, by hand: a float image that keeps each pixel's mean from frame to frame, and
a new seed every frame.

**The maths, whole.** A pixel's **running mean** is the mean of its estimates so far. The mean of k + 1 estimates is the
mean of the first k, [[moved]] towards the new one by a (k + 1)th of the gap: `mean + (estimate - mean) / (k + 1)`. So
each frame needs only the mean so far and the frame's index, the push block's `frame`; on frame 0 the mean is the
estimate itself, and nothing is read. After 16 frames each frame weighs 1/16, as in a plain average of all 16, and the
spread is one frame's over √16, a quarter.

Three frames of one pixel:

```
float mean = 0.75f;                      // frame 0: the mean is its estimate, 3 of 4 darts inside
mean = mean + (0.5f - mean) / 2.f;       // frame 1 estimates 0.5: 0.625, the mean of the two
mean = mean + (1.f - mean) / 3.f;        // frame 2 estimates 1: 0.75, the mean of the three
Common::CpuRandom random(136u);          // made once, in Setup, from --seed
uint32_t seed0 = random.Next();          // frame 0's seed
uint32_t seed1 = random.Next();          // frame 1's seed: another number
```

The mean averages new darts only if every frame draws new numbers: with the seed 0 on every frame, the mean of 16
frames is one frame's estimate 16 times over. `Common::CpuRandom` (PCG32, shipped with the framework) gives each frame
a new 32-bit seed, which every pixel mixes with its own hash. It is made in `Setup`, not in the constructor: the
options are read between the two.

The mean lives in a second image, the **average**: `R32G32B32A32_SFLOAT`, the target's size, storage usage, its red
channel the mean (the shader declares it `rgba32f`). The picture's 8 bits would round away a sixteenth of a small gap,
and the picture is rewritten every frame. The average is written and read in `GENERAL`, [[moved]] from `UNDEFINED` on
frame 0 only, since that [[move]] lets the contents go. Frame k reads what frame k - 1 wrote: before every frame but the
first, a memory barrier from the compute shader's storage writes to its storage reads and writes,
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25).

**The contract.** `Setup` makes `random_` from `--seed`, and `MakeImages` the average after the picture; the set gains
binding 1, the average in `GENERAL`. Each frame takes its seed from `random_.Next()`, and before its dispatch moves the
average from `UNDEFINED` to `GENERAL` on frame 0, or records the barrier on any other.

@figure mean

@question 0.6875 0.0001
**Frame 3.** After frame 2 the mean is 0.75. Frame 3 estimates 0.5. The mean after frame 3?
@hint
Frame 3 is the fourth: the gap is divided by 4.
@worked
0.75 + (0.5 - 0.75) / 4 = 0.6875: the mean of 0.75, 0.5, 1 and 0.5.
@end

@question 0.118 0.001
**Each new frame one half.** The mean written `(mean + estimate) / 2` from frame 1 on. One frame spreads by 0.2054.
What does the mean spread by, after many frames?
@hint
The newest frame weighs 1/2, the one before 1/4, then 1/8: add the squares of the weights.
@worked
1/4 + 1/16 + 1/64 + ... = 1/3 of one frame's variance, so 0.2054 / √3 = 0.118: the grain of about 3 frames, not 16.
@end

**Write** in `Converge`: the member `random_`; the image `average_`; binding 1 of the set, a storage image, and the
allocator's second storage image; and in the frame, the seed, the transition and the barrier. In `converge.comp`: the
README's declaration of `average` at binding 1, and at the end of `main` the running mean, stored in the average and
shown in the picture. Its edge cases: frame 0 reads nothing; `frame.Index()` is a `uint64_t` and `Push::frame` a
`uint32_t`; the arc still shows over the mean; a sky pixel averages nothing.

@byhand
Q: The picture showing the frame's estimate, the mean kept but not shown?
A: One frame's grain: the darts' spread 0.2033, and "Sixteen frames are averaged, each with new darts" fails, with two checks of the shade, 3 of 6 (run a03, pictured in Step 7).
Q: Each new frame weighing one half?
A: 0.1181, as the question worked: the same check fails, and the floor under the ball, 0.7841, 4 of 6 (run a04).
Q: The estimates added, not averaged?
A: Every mean grows past 1: white, 2 of 6 (run a05).
Q: A generator made anew every frame, from the same seed?
A: Every frame gets the same seed and draws the same darts: 0.2032, one frame's grain, 5 of 6 (run a06). The frame's seed left out of the shader does the same: 0.2038 (run a08).
Q: Frame 0 reading the average too?
A: {os|It took in what the new image held and spoiled some pixels: the darts' mean 0.8161, 3 of 6 (run a19).|It takes in what the new image held, which nothing defines. Here every check passes, 6 of 6 (run a19). In the Windows recording some pixels were spoiled: the darts' mean 0.8161, 3 of 6.} At frame 0 the formula gives back the estimate exactly from a small number such as 123, but not from a large one: from 1e9 it gives 0. A value that is not a number, or infinite, gives not a number, which stays for every later frame (arithmetic in float, not measured in the app).
Q: Frame k weighed by 1 / k, not 1 / (k + 1)?
A: At frame 1 the gap is divided by 1, and frame 0 is dropped: the mean of 15 frames, a grain too close to 16's to tell. All six checks pass (run a16): checked only by reading.

**Also required.** The barrier before every frame but the first, and the average [[moved]] from `UNDEFINED` on frame 0
only: the specification asks for both. Without either, all six checks passed here, and validation layer 1.4.357,
through FRG's messenger, reported nothing (runs a17 and a18). Most likely because the framework waits for each frame's
fence before the next, though no run took that wait away. Checked only by reading.

@nudge
On frame 0, what is in the average, and what must the mean be?

@nudge
Where must the generator be made so that its seed is the command line's, and so that it is made only once?

@mine

@seen All five stages pass for App A, 6 of 6: sixteen frames of new darts, averaged, the grain a quarter of one frame's, and the shade smooth enough for its checks.

## Step 14 · App B: the app, and a device that can dispatch {quick sim=14}

App B's three C++ files in a first form that runs: `main.cpp`, `Poster.hpp` and `Poster.cpp`. Its balls are worked
out, not traced, so the device needs no extension. Its one option, `--seed`, is mixed into every pixel's numbers:

```
uint32_t seed = 0x9E3779B9u;   // 2654435769: the default of --seed, Step 4's constant
```

**The contract.** The class `Apps::Poster`, named `"Poster"`, declares `--seed`, default `0x9E3779B9`. `Setup` runs one
step, `"device"`, a `DeviceFeatureSet` with `ComputeOperations()` given to `CreateDevice`; each frame is Step 9's grey
clear.

**Write** `main.cpp`, `Poster.hpp` and `Poster.cpp`.

@mine

@seen Every stage runs: App B's spec has no shader method checks, so stage 3 has nothing to look for, and the app clears the target to grey. No check passes: there are no balls yet.

## Step 15 · Six balls, worked out exactly {think sim=15}

`Source/Shaders/balls.comp`, new, and in `Poster` the picture, the set, the groups and the pipeline. Six panels across,
each a ball seen straight on, and on every ball, for now, the exact answer: the number the estimates of Step 16 must
come to. One pixel near the top of panel 0, at 768 by 320:

```
uint32_t panel = 768u / 6u;                                    // 128: a panel's width, and the balls' row's height
glm::vec2 uv = (glm::vec2{64.f, 20.f} + 0.5f - 64.f) / (0.4f * 128.f) * glm::vec2{1.f, -1.f};  // (0.0098, 0.8496): near the top
glm::vec3 n{uv, std::sqrt(1.f - glm::dot(uv, uv))};            // (0.0098, 0.8496, 0.5273): of length 1
float exact = 0.5f * (1.f + n.y) * 0.5f;                       // 0.4624: the albedo times (1 + n.y) / 2
```

**The contract.** `"resources"` refuses a target whose width is not six panels or whose height is not more than a
panel (`InvalidArgument`), fills the push block, and makes the picture as App A's. `"pipelines"` makes the set, the
groups and `balls.comp`'s pipeline. Each frame dispatches it and blits the picture onto the target.

A ball seen straight on is a disc. The pixel's place in its panel, from the panel's centre, over the ball's radius on
the screen, `kRadius` (0.4) of the panel, is a point (u, v) of the unit disc, v counted up. Off the disc, the
background. On it, the point of the ball in front has the normal (u, v, sqrt(1 - u² - v²)): a unit vector, since u² +
v² plus the last squared is 1. The sky gives 1 from every direction above the horizon. With the cosine weighting the
light gives, a [[surface]] sees (1 + n.y) / 2 of a whole sky: all of it facing up, half facing sideways, none facing
down. An albedo of 0.5 sends back half of that.

The push block is the README's, three `uint`s, 12 bytes: the width (the errors' row length, Step 18), the panel's
width, and the seed; made once in `"resources"` and pushed every frame. The set has the picture at binding 0; bindings
1 and 2 wait for Step 18. A panel is a sixth of the width and as tall as it is wide; the rows below the balls are the
bars' (Step 19).

@byhand
Q: Pixel (2, 2)?
A: Its (u, v) is far outside the unit disc: the background.
Q: The ball's centre, its top, its bottom: their exact answers?
A: 0.25, 0.5 and 0: n.y is 0, 1 and -1.
Q: A target 770 wide?
A: 770 is not a multiple of 6: `Setup` returns `InvalidArgument`. Checked only by reading: the checks run at 768 by 320, panels of 128 (the spec's `args`).
Q: The same pixel row, x 192, in panel 1?
A: The same (u, v), (0.0098, 0.8496): the panel's left, 128, is taken off first.

**Also required.** The ball's radius, 0.4 of the panel, centred in it: the checks read regions of each ball at the
places these numbers put them.

**Write** the steps `"resources"` and `"pipelines"` with `MakeResources()` and `MakePipelines()`, the struct `Push`,
the members, `kPanels` and `kGroup`, and the frame's dispatch and blit in place of the clear. And `balls.comp`: GLSL
460, local size 8 by 8, the picture at binding 0 `rgba8 writeonly`, the README's push block, `kAlbedo`, `kRadius` and
`kBackground`. One invocation a pixel of the balls' row, storing the exact answer as it is.

@details Need a reminder? A lambda that uses the function's locals
`auto run = [&](const Pipelines::Pipeline& p, uint32_t x, uint32_t y) { ... };` is a small function written inside
another; `[&]` lets its body use the enclosing function's locals. Calling it for each pipeline records the same
commands for each.
@end

@nudge
`panel` is a `uint` in the push block and the pixel an `ivec2`. What happens to `x - p * panel` if the subtraction is
done in `uint`?

@nudge
Which rows does `balls.comp` own, and what must an invocation below them do?

@mine

@seen Six smooth balls, lit from above, all the exact answer, and dark: stored as light, not through the curve (Step 17). The rows under them are black: no shader writes them yet, and this GPU's new image held zeros. No check passes yet.

## Step 16 · 1 to 256 samples {think sim=16}

`balls.comp` again: panels 0 to 4 now estimate the answer with 1, 4, 16, 64 and 256 samples a pixel; panel 5 keeps the
exact answer.

**The maths, whole.** A sample is a direction w drawn uniformly over the hemisphere about the normal, as Lesson 135's
uniform band ([Lesson 135](lesson:135#step-12), Step 12). The cosine c is uniform from 0 to 1, an angle a whole turn
times the next number. `(cos φ s, sin φ s, c)`, with `s = sqrt(max(0, 1 - c²))`, is turned to stand on the normal.
Every direction is as likely as every other, so the pdf is 1 over the hemisphere's 2 pi. The sample is
`f x Sky(w) x cos(theta) / pdf`, with f = `kAlbedo / pi` and `Sky(w)` 1 above the horizon, 0 below. With an albedo of
0.5 it is the cosine itself above the horizon, 0 below, and its mean is the exact answer. The estimate is the sum over
the number of samples, 4 to the power of the panel, `1 << (2 x panel)`; each panel's grain half its left neighbour's
(Step 2). Each pixel's numbers start from `Hash` of its index, exclusive or the push block's seed, as App A's: App B
draws one frame, so the seed comes from the command line.

```
uint32_t samples = 1u << (2u * 3u);                            // 64: panel 3, four times panel 2's 16
float c = 0.6f;                                                // a direction 0.6 up the normal, above the horizon
float sample = (0.5f / kPi) * 1.f * c / (1.f / (2.f * kPi));   // 0.6: with an albedo of 0.5, the weight is the cosine
```

@question 0.289 0.001
**One sample at the top.** At the ball's top the normal is (0, 1, 0): every direction is above the horizon, and the
sample is c, uniform from 0 to 1. Its spread?
@hint
The mean of c² less the mean of c, squared.
@worked
1/3 - 1/4 = 1/12, and its root is 0.289. The mean, 1/2, is the exact answer there.
@end

@question 0.0722 0.0001
**Sixteen at the top.** The same pixel in panel 2?
@hint
Panel 2 takes 16 samples.
@worked
0.289 / √16 = 0.0722: a quarter of one sample's.
@end

@question 0.3 0.0001
**The pdf written 1 / pi.** The sample of the direction above, c = 0.6?
@hint
Dividing by 1 / pi instead of 1 / (2 pi).
@worked
`(0.5 / pi) x 0.6 x pi` = 0.3: every sample halved, so every estimate is half the light.
@end

**Write** in `balls.comp`: `kPi`, `Hash`, `Random`, `AboutNormal` and `UniformDirection` as the README gives them,
`Sky`, and in `main` the estimate in place of the exact answer for panels below 5. Its edge cases: the count is a
`uint`, as the loop's counter; the cosine is `dot(w, n)`; panel 5 shows the exact answer and draws nothing.

@byhand
Q: The pdf written 1 / pi?
A: Half the light: 256 samples 0.5131 against the exact ball's 0.704, and the bars level off, 0.146, 0.112, then about 0.10 from 16 samples on; 6 of 10 (run b05).
Q: The cosine left out?
A: Every direction above the horizon counts 1: 256 samples 0.9081, 6 of 10 (run b06).
Q: One sample in every panel?
A: Every panel's grain is the first's, and every bar as tall as the first, 5 of 10 (run b07, pictured in Step 7).
Q: The sum divided by 4 whatever the panel?
A: Panel 0 a quarter as bright, panel 1 right, panels 2 to 4 four to 64 times too bright, white or nearly; 3 of 10 (run b08).
Q: The state the seed alone, without the pixel's hash?
A: Every pixel draws the same directions: only the ball's shading is left, the one-sample grain 0.0261, and the three grain checks fail, 7 of 10 (run b09).

@nudge
With an albedo of 0.5 and a pdf of 1 / (2 pi), what does the whole sample come to?

@nudge
How many samples does panel 4 take, and how do you write that from the panel's number?

@mine

@seen The grain: one sample a pixel on the left, very coarse, fading panel by panel to 256 samples, and the exact ball last. Two checks pass, the two grain checks whose ranges the stored light still meets; the rest wait for the curve and the bars.

## Step 17 · The sRGB curve {quick sim=17}

`balls.comp` again: every colour it stores, the balls and the background, goes through Lesson 46's sRGB curve first
([Lesson 46](lesson:46#step-2), Step 2). The picture is `R8G8B8A8_UNORM`, and a screen reads what is stored as sRGB: a
number stored without the curve shows far darker than the light it means.

```
float l = 0.010f;                                              // the background's red, in light
float stored = l > 0.0031308f ? 1.055f * std::pow(l, 1.f / 2.4f) - 0.055f : 12.92f * l;  // 0.0999: byte 25
float shortcut = std::pow(l, 1.f / 2.2f);                      // 0.1233: byte 31, the 2.2 shortcut
```

**The contract.** `LinearToSrgb` is Lesson 46's curve, the trace's `stored`, channel by channel.
Both `imageStore`s store their colour through it, and nothing else changes: the estimates stay in light.

@byhand
Q: No curve anywhere?
A: The exact ball 0.4549, not 0.704, the background (3, 3, 5), and eight of the ten checks fail, 2 of 10 (run b01).
Q: The curve on the balls, but not on the background?
A: The background pixel (3, 3, 5), not (25, 29, 39), 9 of 10 (run b02).
Q: The 2.2 shortcut?
A: The background (31, 34, 43), outside the 2 its check allows: near black is where the shortcut and the curve part most (run b03, [Lesson 46](lesson:46#step-2), Step 2).

**Write** `LinearToSrgb` in `balls.comp`, and both stores through it.

@mine

@seen The balls brighten to what a screen should show, and six checks pass. The four checks of the bars read black: the bars are Steps 18 and 19's.

## Step 18 · Every pixel's error, and a reduction a panel {think sim=18}

`balls.comp` writes each pixel's error, and a new shader, `reduce.comp`, sums each panel's on the GPU.

**The maths, whole.** A panel's error is the **root mean square** of its pixels' errors: the square root of the mean of
their **squared errors**, (estimate - exact)², over the panel's 16,384 pixels, those off the ball 0. For an unbiased
estimate it is a spread, as in Step 2, so it falls as 1 / √N. The errors are taken in light, before the curve: the
square root law is about light, and an average of stored numbers is not the stored number of the average ([Lesson
46](lesson:46#step-4), Step 4).

The sum is a **reduction**, Lesson 58's tree in shared memory ([Lesson 58](lesson:58#step-12), Step 12): one group of
256 invocations a panel. Each first sums its own share, every 256th pixel from its own place, 64 of them. The 256 sums
go into a `shared` array; a `barrier()`; then strides of 128, 64, down to 1. Each invocation below the stride adds the
entry a stride further on, with a `barrier()` after every step, outside the `if`. Entry 0 then holds the panel's sum,
and invocation 0 writes the root of it over the panel's pixels. The panel's pixels are walked as one list, i from 0 to
16,383: x is the panel's left column plus i modulo the panel, y is i over the panel.

```
uint32_t panel = 128u, pixels = panel * panel;      // 16384 pixels in a panel, those off the ball 0
uint32_t each = pixels / 256u;                      // 64: what each of the group's 256 invocations sums
uint32_t i = 300u, p = 2u;                          // pixel 300 of panel 2
uint32_t x = p * panel + i % panel, y = i / panel;  // (300, 2): column 256 + 44, row 2
float rms = std::sqrt(721.14f / float(pixels));     // 0.2098: the measured error; its squares sum to 721.14
```

The passes' order: the reduction reads what `balls.comp` wrote, so a memory barrier from compute storage writes to
compute storage reads and writes goes between the two dispatches ([Lesson 26](lesson:26#step-25), Step 25). The CPU
reads the results after the frame: `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), then the frame's
fence, which the framework waits for, then `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13).

**The contract.** `"resources"` also makes the errors and the results, and `"pipelines"` the reduction's pipeline,
with bindings 1 and 2 in the set. Each frame dispatches the balls, the barrier, the reduction, one group a panel, then
`RecordHostReadBarrier`; `Cleanup` logs `the error of each panel: E0 E1 E2 E3 E4 E5`.

@question 8 0
**The tree's steps.** How many steps take 256 entries down to one?
@hint
Count the strides from 128, halving to 1.
@worked
128, 64, 32, 16, 8, 4, 2, 1: 8 steps, each with its `barrier()`.
@end

@question 44 0
**Who sums pixel 300.** Which invocation of panel 2's group adds pixel 300 into its sum?
@hint
Invocation k sums pixels k, k + 256, k + 512, ...
@worked
300 = 44 + 256: invocation 44.
@end

@question 0.05245 0.0001
**The law.** Panel 0's error is 0.2098. Panel 2 takes 16 samples a pixel. Its error, by the square root law?
@hint
Over the square root of the samples.
@worked
0.2098 / √16 = 0.05245. The GPU measured 0.0526 (`renders/appvariants.out`, the run [[reference]]-b).
@end

**Write** in `Poster`:

- the **errors**, a storage buffer of one `float` a pixel of the balls' row, `DeviceLocal`;
- the **results**, a `HostBuffer` of six zero floats, storage usage;
- bindings 1 and 2, storage buffers;
- the pipeline of `reduce.comp`;
- in the frame, after the balls, the barrier, the reduction over `kPanels` groups, and `RecordHostReadBarrier` from
  compute storage writes;
- `Cleanup`, which invalidates the results and logs them.

In `balls.comp`: the errors at binding 1, each pixel's squared error, 0
off the ball. And `reduce.comp`, new: GLSL 460, local size 256, the errors `readonly` at binding 1, the results, a
`float` array `rms`, `writeonly` at binding 2, the README's push block. Its edge cases: the group's panel is
`gl_WorkGroupID.x`; every invocation reaches every `barrier()`; only invocation 0 writes.

@byhand
Q: The errors taken after the curve, on the stored numbers?
A: Another quantity: the first bar 0.2781, not 0.2098, and "The reduction measures one sample's error" fails, 9 of 10 (run b04).
Q: No `barrier()` in the tree's loop?
A: Invocations read entries not yet added: this run's first bar came out 0.0729, about a third as tall, so each sum lost about seven eighths; 7 of 10 (run b10). A race: another run need not repeat its numbers.
Q: Strides from 64?
A: The upper half's sums are never added: the error of half the pixels, every bar 0.71 as tall, 8 of 10 (run b11).
Q: The reduction dispatched as one group?
A: Only panel 0 is summed: only the first bar, 8 of 10 (run b12).
Q: The root left out?
A: The mean square: the first bar 0.0440, 7 of 10 (run b13).
Q: No `barrier()` before the tree?
A: The tree added entries not yet written, whatever shared memory held. {os|Here every panel's result came out not a number, `-nan` in the log, and no bar was drawn at all, 7 of 10 (run b14).|Here the first four panels' errors came out about 0.71 of what they are, the fifth 0.0207, not 0.0132, and the exact panel's 0.1477, not 0: 6 of 10 (run b14). In the Windows recording every panel's result was not a number, and no bar was drawn at all.} A race too: another run need not repeat it.
Q: No barrier between the balls and the reduction?
A: Stage 4 fails. The layer, 1.4.357, reports "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xb000000000b[errors], which was previously written by another vkCmdDispatch command. No sufficient synchronization is present to ensure that a read (VK_ACCESS_2_SHADER_STORAGE_READ_BIT) at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT does not conflict with a prior write (VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT) at the same stage." (its handle, `0xb000000000b`, can differ from run to run); FRG's messenger lets the frame go on, and the run fails at its end on the count (run b15).

**Also required.** The results read in `Cleanup`, after `RecordHostReadBarrier`, the frame's fence and `Invalidate`.
The CPU sees what the GPU wrote only after the barrier and the fence, and, on memory that is not host-coherent,
`Invalidate` (Lesson 16). No check reads the log line: checked only by reading.

@details Need a reminder? std::array and std::span
`std::array<float, 6> zeros{};` is six floats, each 0. `std::span<const float>(zeros)` [[views]] them without copying: a
pointer and a count, the form `HostBuffer` takes its data in.
@end

@nudge
An invocation that skips the `if` in a step of the tree: must it still wait at the `barrier()`?

@nudge
Which panel is a group summing, and where in the errors does pixel i of that panel sit?

@mine

@seen The picture is unchanged, and six checks pass as at Step 17. The run's log, `Apps/136b/Output/RunApps/Poster.log`, now has a line with each panel's error, worked out on the GPU: about 0.21, 0.105, 0.053, 0.026, 0.013 and 0, each about half the one before. These are the finished app's numbers (run reference-b, Step 7): Step 18 runs the same balls and reduction, but no run of Step 18 printed its own.

## Step 19 · The bars {think sim=19}

`Source/Shaders/bars.comp`, new, and its pipeline: the results drawn under the balls, so the checks, which read
pictures, can read the reduction. Panel 0's bar, and panel 2's marks:

```
int bar = int(std::round(0.2098f * 800.f));                    // 168: panel 0's bar, in pixels
int mark = int(std::round(0.2098f / std::sqrt(16.f) * 800.f)); // 42: panel 2's marks, where 1 / √16 puts its bar
int top = (320 - 8) - bar;                                     // 144: the row of panel 0's bar's top
```

**The contract.** One invocation a pixel below the balls' row. Under each panel a bar 32 pixels wide, centred,
standing on the row 8 above the bottom, `round(rms x 800)` pixels tall. For panels 0 to 4, two white marks 8 pixels
wide, 2 pixels either side of the bar, within 1 row of where panel 0's error over √N puts it. Everything else the
background; every colour through the curve.

The bars meet their marks when the square root law holds, measured on the GPU. A check
reads a bar's column as a mean, so the taller the bar, the brighter the column; the marks sit beside the bars, never on
them, so no mark changes a column's mean. The bars read what the reduction wrote: the same memory barrier goes
between the two dispatches.

@byhand
Q: Panel 4's bar and marks?
A: The bar `round(0.013216815 x 800)` = 11 pixels, the marks at `round(0.2098 / 16 x 800)` = 10: within the row either way the marks reach.
Q: Panel 5, the exact one?
A: No marks, which are drawn for panels 0 to 4 only, and a bar of 0 pixels: its error is 0. Its column reads the background, 0.1216, inside the 0.11 to 0.13 its check wants.
Q: No barrier between the reduction and the bars?
A: Stage 4 fails. The layer, 1.4.357, reports "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xc000000000c[results], which was previously written by another vkCmdDispatch command. No sufficient synchronization is present to ensure that a read (VK_ACCESS_2_SHADER_STORAGE_READ_BIT) at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT does not conflict with a prior write (VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT) at the same stage." (its handle can differ from run to run; run b16).

**Also required.** The marks beside the bars, never on them: no check reads the marks, so they are checked only by
reading.

**Write** `bars.comp`: GLSL 460, local size 8 by 8, the picture at binding 0 `rgba8 writeonly`, the results `readonly`
at binding 2, the README's push block and constants, `LinearToSrgb`. Its pipeline too, and in the frame, after the
reduction and before `RecordHostReadBarrier`, the barrier and its dispatch over `groups_`.

@nudge
`round` returns a float. What do you compare a row count with?

@nudge
A pixel's column measured from the panel's middle is `across`. Which columns does a bar 32 wide cover, and which do
its marks?

@mine

@seen All five stages pass for App B, 10 of 10: under each ball its bar, each half the one before and standing at its marks, and no bar under the exact ball.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 136
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe,
with the course's [[reference]] framework in place of yours. No run here used a hardware GPU: every picture check is a
range that held for 21 seeds (Step 6); another GPU's arithmetic and rounding should stay inside them, but has not been
tried.

Then play. App A, built once, run as `RunApps` runs it with only `--frames` changed; the darts' region of the checks,
its mean, four times that, an estimate of pi, and its spread against `sqrt(0.785 x 0.215 / darts)`
(`renders/play.out`):

@terminal renders/play.out

Every 4 times the frames, half the spread, each within 3% of the prediction: 0.2032 at 1 frame, 0.0131 at 256. The
mean of 16,384 pixels hardly [[moves]]: four times it, an estimate of pi, came out 3.1381 to 3.1409, read from pixels
of 8 bits, each rounded to a 255th.

@box At work
Path tracers are judged by the noise they reach in a given time, and 1 / √N sets it. A render twice as clean
costs four times the rays, unless each sample strays less. Renderers measure their noise the way App B does, against
a reference rendered with far more samples. An adaptive one stops sampling a pixel once its estimated spread is
small enough, and keeps sampling the pixels still noisy.
@end

# Where this shows up next

- [Lesson 137](lesson:137) is importance sampling in practice: the same estimates with directions drawn where the light
  is, each sample straying less.
- [Lesson 138](lesson:138) builds App A's running mean into the framework, and [Lesson 139](lesson:139) its random
  numbers per pixel.
