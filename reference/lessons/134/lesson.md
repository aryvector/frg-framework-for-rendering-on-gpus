lesson: 134
title: Path tracer scaffolding
emoji: 🔦
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 133, about ten minutes. A colleague's choice never picks the large occlusion. Before you open a
hint, say which occlusion option has the most quality a millisecond, and what that leaves of a 10 ms budget.

@fixit 133a

# Before you start

@outcome
The part of a path tracer that every later lesson keeps:

- the **camera ray** through a point of each pixel;
- the **bounce loop**, what a path brings back from what each of its steps found;
- the **furnace**, a closed room whose answer is known exactly, so a random algorithm can be checked against a number,
  to within a step of rounding;
- the **plan** of a frame, its rays, memory and workgroups.

Measured first, on the course's GPU, lavapipe (Mesa's Vulkan on the CPU, a software GPU): a first path-traced frame,
half furnace and half a lit box. Then the same frame at 0 and 1 bounces, and with six mistakes, one at a time. Then
`PathTracer.cpp`, in three steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A path is a loop {background}

**What it is for.** A path tracer makes a picture by following light backwards, from the camera into the scene. One
pixel's colour is the average of many such paths.

**Where it sits.** A ray leaves the camera. At the wall it meets, the light that wall gives off is added to the pixel.
Then the ray bounces off the wall in a new direction, and the loop goes round, until the ray finds nothing, the sky, or
the bounces run out.

@figure loop

Each wall also takes its share. Its **albedo** is the fraction of the arriving light it sends back, per colour channel
([Lesson 35](lesson:35#step-2) defines it). A wall that [[reflects]] half passes on half of whatever the path finds
after it. So the path carries a **throughput**: how much of the light found next still reaches the camera. It starts at
(1, 1, 1), and each wall multiplies it by its albedo.

**One path, by numbers.** Three walls, each emitting 1 and reflecting 0.5, as in the figure. Step 0 adds 1 × 1; the
throughput becomes 0.5. Step 1 adds 0.5 × 1, 1.5 so far; the throughput becomes 0.25. Step 2 adds 0.25, 1.75.

The bounce count limits the reflections, not the steps: with 0 bounces the camera sees the first wall and nothing it
lights; with 4, a path takes up to 5 steps. The lessons after this one change which way the next ray goes and how what
it brings back is weighted; none of them changes this loop.

## Step 2 · The camera ray {background}

**What it is for.** Each path starts with a camera ray: it decides which part of the scene a pixel shows.

**Where it sits.** A pinhole camera: every ray starts at the camera's position. The image is a rectangle one unit in
front of it. Each pixel's ray goes through a point of its own square: through its centre, or, with a **jitter** of
(0.25, 0.75), a quarter across and three quarters down.

@figure camera

The field of [[view]] is vertical: the top edge of the image is half of it above the centre. The horizontal one follows
from the image's width over its height, so a wide image sees further to the sides instead of squashing the scene. Row 0
is the top, as images are stored, and column 0 the left.

The caller gives a `forward` and an `up`, and `up` is the world's: when the camera looks down at a floor, it is not at
right angles to `forward`. So the two [[axes]] across the image are built from them, with the **cross product**. The
cross product of two vectors is a third at right angles to both; swapping the two turns it round. Of (a0, a1, a2) and
(b0, b1, b2) it is (a1 b2 - a2 b1, a2 b0 - a0 b2, a0 b1 - a1 b0). Forward (0, 0, -1) and up (0, 1, 0) give (1, 0, 0).
That is `right`, made unit length. The true up is then the cross product of right and forward, at right angles to
both.

**One pixel, by numbers.** Two numbers place a point on the image: `u` across, -1 at the left edge and 1 at the right,
and `v` down, 1 at the top edge and -1 at the bottom. Pixel (2, 0) of the figure's 4 by 2 image, through its centre:
u = 2 × (2 + 0.5) / 4 - 1 = 0.25. Its v = 1 - 2 × (0 + 0.5) / 2 = 0.5. At a field of 90 degrees the top edge is
tan(45 degrees) = 1 above the centre, and across, u is also multiplied by the width over the height, 2. So the ray goes
along forward + 0.5 × right + 0.5 × up = (0.5, 0.5, -1), made unit length (0.408, 0.408, -0.816).

## Step 3 · The furnace: an answer known in advance {background}

Each path goes its own random way, so a path tracer's pixel differs from run to run, and no single pixel can be checked
against a number. Except in a **furnace**: a closed room whose every wall emits the same E and [[reflects]] the same a.
Every step of every path then finds a wall like that, whichever way it went. So every path brings back
E + aE + a²E + ..., the same sum at every pixel, with no noise.

@figure furnace

For n bounces the sum is E (1 - a^(n + 1)) / (1 - a), each channel on its own. Step 1's path, E 1 and a 0.5 at 2
bounces, is 1 × (1 - 0.125) / 0.5 = 1.75. A bounce loop whose image matches it everywhere has its arithmetic right: the
order of adding and multiplying, the number of steps, the throughput carried from one step to the next. Where a is 1 the
formula divides 0 by 0; the sum is then E (n + 1).

## Step 4 · Measured: the first frame {background}

One compute shader, `renders/shaders/pathtrace.comp`: one thread a pixel, every step a ray query, as in
[Lesson 126](lesson:126). The room is a box from -1 to 1 on every [[axis]], 12 triangles in the order floor, ceiling,
left, right, back, front, two a face, each face's normal pointing into the box. A ray query reports the **primitive
index** of the triangle it hit, its place in that order ([Lesson 116](lesson:116#step-9) reads it the same way), so a
hit's face is its primitive index over 2. The image is 256 by 128 (the pictures below are shown at twice that size):

- **Left, the furnace**: the camera at the box's centre; every wall emits 0.2 and [[reflects]] (0.8, 0.5, 0.2).
- **Right, a lit box**: the same box, the left wall red, the right green, the rest grey, none emitting; the light is a
  panel under the ceiling that emits 6 and [[reflects]] nothing.

The panel is a second **bottom level**, a structure holding geometry of its own ([Lesson 114](lesson:114#step-1)). Each
instance of a bottom level carries an 8-bit **mask**, each ray a cull mask, and a ray hits only an instance whose mask
shares a bit with its cull mask ([Lesson 115](lesson:115#step-1)). The box is instance 0 with mask 0x01, the panel
instance 1 with mask 0x02, and the furnace's rays carry the cull mask 0x01, so they never see the panel.

Each pixel is the average of 64 paths of up to 4 bounces, clamped to 1 and stored in 8 bits a colour channel, 0 to
255, so one step is 1/255. Bounce directions are **cosine-weighted**: more of them leave near the wall's normal.
With that choice, what a matte wall passes on is exactly its albedo, which is why the loop multiplies by the albedo and
nothing else; Lesson 135 works out why. The measurement adds two counters to the shader, numbers it adds 1 to as it
goes: one for each ray it traces, one for each ray that finds nothing. It also checks the furnace against the
framework's `FurnaceRadiance` (`renders/measure134.cpp`, built with cl, MSVC 19.51; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-19

Each "layer: nothing" is the validation layer's verdict on that case: it reported no error. The layer is the SDK's,
1.4.357, the version vulkaninfo gives on this machine (`renders/mutations.out`, first line). The program's own
**messenger**, the callback the layer reports through ([Lesson 10](lesson:10#step-9)), hears errors only. It returns
VK_FALSE, so a report would not have stopped the call: it would have been printed in place of "nothing". The program
turns on the layer's core checks only, not its synchronization validation, the part that reports two accesses nothing
orders ([Lesson 26](lesson:26#step-2)), so it says nothing about hazards.

@image 134-frame.png,134-reference.png Left: 64 samples a pixel, as given. Right: 1,024 samples a pixel, the frame the others are measured against.

All 16,384 furnace pixels came out (171, 99, 64), `FurnaceRadiance` to the last of 255 steps, though their paths went
every which way. The lit half at 64 samples has the right brightness, a mean of 0.248 against 0.249 at 1,024. It is
noisy, 23.0 steps of 255 from the [[reference]] as a root mean square: each pixel's difference in each channel squared,
the squares averaged, then the square root of the average.

The rays traced were exactly `PlanPathTracer`'s most, 10,485,760: in a closed box every path ran to its last bounce.
Even a path that found the panel kept bouncing, with a throughput of 0, tracing rays that could add nothing; Lesson 142,
Russian roulette, ends paths before their last bounce.

@details Deeper: the one path of 33.6 million that left the box
{os||On Linux three paths left the box, not one. Two of them, of pixels (124, 106) and (163, 56), left at their fifth and
last step, so no ray was missing because of them. The third is the one below.}
At 1,024 samples, 3 rays fewer than the plan: one path, of pixel (209, 33) in the lit half, left the closed box at its
second step. That step started at (0.398, 1, -0.99998), just off the back wall by Lesson 129's offset, where its first
step had hit that wall. But it was at y = 1 exactly, on the ceiling's plane, and its new direction went up. The offset
[[moves]] a point off the wall it hit, not off a second wall that meets it at an edge.
@end

## Step 5 · Measured: what each mistake does {background}

The same frame, with 0 and 1 bounces, then with the shader changed one way at a time:

@terminal renders/make.out 20-31

@image 134-direct.png,134-one.png Left: 0 bounces, what the camera sees directly. Right: 1 bounce.

At 0 bounces the furnace is E alone, 0.2, 51; the lit box is black but for the panel. At 1 bounce the furnace's green is
0.2 + 0.5 × 0.2 = 0.3, and 0.3 × 255 is 76.5, exactly between two steps. The GPU stored 76 (no furnace pixel matched,
none was more than one step off), and `FurnaceRadiance`'s float rounds to 77.

@details Deeper: why 76, and what another GPU may store
Only the stored byte was read back, not the GPU's sum. The same arithmetic on the CPU, in float, each step rounded to
nearest:

@terminal renders/make.out 75-77

Summed 64 times, 0.3 comes back as 0.29999998, 76.49999 steps, under the half; `FurnaceRadiance`'s 0.30000001 is just
over it. The GPU's 76 agrees with that, but Vulkan does not promise the GPU the same sum. The shader declares no
rounding mode (no `RoundingModeRTE`, the execution mode that asks for round to nearest, ties to even). So each add is
rounded to a float but not promised to the nearest ([Lesson 129](lesson:129#step-1), its Deeper box). The GPU may add
in another order. The division by the samples may be off by 2.5 units in the last place (Vulkan-Docs 1.4.357,
appendices/spirvenv.adoc, the table "Precision of Core SPIR-V Instructions", OpFDiv). The store to 8 bits may give
either of the two nearest steps: "Implementations should: round to nearest" (fundamentals.adoc, convertFloatToUint).
So on another GPU a check against the furnace should allow one step at any pixel, not only where the exact answer sits
on a half. On lavapipe the furnace needed that step only at 1 bounce, where 76.5 sits on the half{os|, and at the one
pixel whose path left the box (case 8, below)|}.
@end

@terminal renders/make.out 32-74

@image 134-outward.png,134-uniform.png Left: the bounce directions turned the other way. Right: directions uniform over the hemisphere.

| The change | The furnace (pixel (64, 64) where not all exact) | The lit half |
|---|---|---|
| none, 4 bounces | all 16,384 exact | mean 0.248; 23.0 from 1,024 samples |
| the loop one step short | (151, 96, 64) | mean 0.234 |
| emission added after the albedo | (137, 49, 13) | black: the panel [[reflects]] nothing, so its own light was multiplied by 0 |
| the throughput carried from one sample to the next | (4, 2, 1) | 0.009; the panel 24, only its first sample seeing it |
| the bounce directions turned the other way | all exact | 0.066, as at 0 bounces |
| uniform directions, still weighted by the albedo alone | {os|16,383|all} exact | mean 0.239; 28.1 from 1,024 samples |
| the lit half traced with the furnace's mask | all exact | black: the panel is not in it |

The furnace caught every mistake in the loop's arithmetic, the first three, and none of the others. Turned the other
way, each bounce ray starts just off the wall it hit, on the box's side, and is aimed back at it. So it meets that
same wall again at once (one path of 2.1 million slipped out at an edge instead, case 7). In the furnace every wall is
the same, so the answer is too. In the lit box no light arrived after the first wall. Uniform directions change how
often each direction is taken, and the furnace's walls look the same from every direction.{os| Its one pixel off by one,
(102, 106), is the pixel of a path that left the box at an edge, as in Step 4.|} The furnace checks how a path's steps
are added up; where the rays go is for the camera's tests, and for the lessons that follow.

## Step 6 · What the framework decides {background}

Four decisions, each the contract of a step of Part 3:

- the camera ray of Step 2 (Step 8);
- the bounce loop of Step 1 and the furnace's sum of Step 3 (Step 9);
- the plan of a frame, its rays, memory and workgroups (Step 10).

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/PathTracer.cpp` (new) | the camera ray; the bounce loop and the furnace; the plan | 8 to 10 |

The file starts with the module's `Pch.hpp`, then `PathTracing/PathTracer.hpp`, and its functions go in the namespace
`FRG::PathTracing`. It uses two other modules: `FRG::RayTracing` for `Vec3` (Lesson 129's, three floats in a
`std::array`, with no arithmetic of its own) and `FRG::Pipelines` for Step 10's `DispatchSize`. `PathTracer.hpp` is
given, with `PathCamera`, `Ray`, `Bounce` and `PathTracerPlan`. Run `TestEngine.bat 134` before writing anything. All
16 tests wait, for four functions:

@terminal sim/step-0.txt 39-50

# Part 3 · Build it

## Step 8 · The camera ray {think sim=8} `Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX = 0.5f, float jitterY = 0.5f) noexcept;`

`CameraRay` gives the ray a pinhole camera sends through one point of one pixel. A `PathCamera` holds a `position`, a
`forward`, the world's `up` and `verticalFovDegrees`; a `Ray`, an `origin` and a `direction`. The step also starts
`PathTracer.cpp` with five small [[helpers]] on `Vec3`, which the rest of the file uses: `Add`, `Scale` (by a float),
`Multiply` (channel by channel), `Cross` and `Normalize`.

Step 2's `u` and `v` place the pixel's point on the image: `u` -1 at the left edge of column 0, `v` 1 at the top edge
of row 0.

```
PathCamera camera;                                         // at (0, 0, 0), looking along (0, 0, -1), up (0, 1, 0)
camera.verticalFovDegrees = 90.0f;                         // tan(90 / 2) is 1: the image reaches 1 up and 1 down
Ray a = CameraRay(camera, 1u, 1u, {3u, 3u});               // a: from (0, 0, 0) along (0, 0, -1): the centre pixel
Ray b = CameraRay(camera, 1u, 0u, {3u, 3u}, 0.5f, 0.0f);   // b: along (0, 0.707, -0.707): the top edge, u 0, v 1
Ray c = CameraRay(camera, 3u, 0u, {4u, 2u}, 1.0f, 1.0f);   // c: along (0.894, 0, -0.447): u 1 x tan 1 x aspect 2 = 2, v 0
```

**The contract.** The ray starts at `position` and goes, made unit length, through forward + u × tan(fov / 2) ×
width / height × right + v × tan(fov / 2) × trueUp at the point (`x` + `jitterX`, `y` + `jitterY`). Right and
trueUp are built as in Step 2.

More cases, each one test's:

| The camera and the call | The ray | Why |
|---|---|---|
| at (1, 2, 3); the centre pixel of 101 by 61 | from (1, 2, 3) along (0, 0, -1) | every ray starts at the pinhole |
| a field of 50; pixel (1, 0) of 2 by 2, jitter (0, 0) | 25 degrees above forward | the top edge is half the field |
| looking 45 degrees down, up (0, 1, 0), a field of 60: the centre pixel of 101 by 101; pixel (1, 0) of 2 by 2, jitter (0, 0); pixel (0, 1) | along forward; 30 degrees from forward; y -0.612, forward's y / √(1 + tan² 30°) | right and the true up rebuilt from the leaning `up`, each unit length |
| pixels (5, 0), (5, 9) and (0, 5) of 10 by 10 | up, down, and left | row 0 is the top, column 0 the left |
| any pixel, any jitter | length 1 | made unit length |

@byhand
Q: A version makes right as the cross product of up and forward. Where do the trace's `b` and `c` point?
A: `b` along (0, -0.707, -0.707), down; `c` along (-0.894, 0, -0.447), left. Swapped, right points left, and the true up made from it points down. Three tests fail (`renders/mutations.out`, "camera: right the other way").
Q: A version takes the tangent of the whole field, degrees × pi / 180, not half of it. At a field of 50, how far above forward is the top edge?
A: 50 degrees, where the test "The top edge is half the field of [[view]] above the centre" expects 25. Four tests fail, the GPU test among them ("camera: tan of the whole field").
Q: `extent.width / extent.height` with no floats, for 1920 by 1080?
A: 1: integer division drops the 0.78. A 16:9 image would then see no further to the sides than up and down. Every test whose answer depends on the width over the height uses a square image or one exactly 2:1, where the integer answer is right. So every test passes ("camera: aspect in integers (passes)"): this is checked only by reading your code.
Q: A version takes `Cross(forward, up)` as right and never makes it unit length. Looking 45 degrees down with up (0, 1, 0), how long is that right, and what is the y of pixel (0, 1) of 2 by 2, jitter (0, 0), at a field of 60?
A: Step 2's formula gives (0.707, 0, 0): 0.707 long, where 1 is needed, so the image is narrowed to 0.707 of its width. The left edge's ray then leans further down, y -0.655, where the table's row expects -0.612: "An up vector that leans still gives a square basis" fails, alone (`renders/mutations.out`, "camera: right not normalised").

**Also required.** `noexcept` on the definition, as the header declares it: without it cl (MSVC 19.51) refuses the file
with `error C2382: 'FRG::PathTracing::CameraRay': redefinition; different exception specifications`
(`renders/mutations.out`, "camera: noexcept left out"). The five [[helpers]] belong to this file alone.

**Write** the five [[helpers]] and `CameraRay`, in the new `PathTracer.cpp`.

@details Need a reminder? The unnamed namespace
`namespace { ... }` with no name makes what is inside it visible in this `.cpp` file only. Two files can then each have
their own `Add` without the linker seeing two definitions. `std::tan` and `std::sqrt` are in `<cmath>`; `std::tan` takes
radians.
@end

@nudge
`extent.width` and `extent.height` are `uint32_t`. Where in your `u` and `v` could a division drop its fraction?

@nudge
Which of the two [[axes]] can you not take from the caller as it is, and why is the other one already unit length?

@mine

@seen Six of 16: the camera's tests.

## Step 9 · The bounce loop and the furnace {think sim=9} `RayTracing::Vec3 PathRadiance(std::span<const Bounce> steps, RayTracing::Vec3 sky, uint32_t maxBounces) noexcept;   RayTracing::Vec3 FurnaceRadiance(RayTracing::Vec3 emission, RayTracing::Vec3 albedo, uint32_t maxBounces) noexcept;`

`PathRadiance` says what one path brings back to the camera, given what each of its steps found. `FurnaceRadiance`
gives Step 3's answer in closed form. They are one step because one test, "The bounce loop agrees with the furnace, for
any albedo and depth", needs both.

One new type: a `Bounce` is what one step found. `hit` says whether it found a wall; `emission` is the light that wall
gives off, and `albedo` the fraction it [[reflects]], each a `Vec3`, one number a colour channel.

```
std::vector<Bounce> path{{true, {1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}},   // step 0: a wall, emits 1, reflects half
                         {false, {}, {}}};                                 // step 1: a miss
Vec3 a = PathRadiance(path, {0.2f, 0.4f, 0.8f}, 4u);               // a: (1.1, 1.2, 1.4): 1, then the sky times 0.5
Vec3 b = PathRadiance(path, {0.2f, 0.4f, 0.8f}, 0u);               // b: (1, 1, 1): 0 bounces, step 0 alone
Vec3 f = FurnaceRadiance({0.2f, 0.2f, 0.2f}, {0.8f, 0.5f, 0.2f}, 4u);   // f: (0.6723, 0.3875, 0.2499): Step 4's
Vec3 g = FurnaceRadiance({0.5f, 0.5f, 0.5f}, {1.0f, 1.0f, 0.5f}, 3u);   // g: (2, 2, 0.9375): albedo 1, E (n + 1)
```

**The contract.** `PathRadiance` starts with throughput (1, 1, 1) and radiance (0, 0, 0). It reads at most the smaller
of `steps.size()` and maxBounces + 1 steps, in order. A miss adds throughput × sky and ends the path. A hit adds
throughput × emission, then multiplies the throughput by the albedo, channel by channel. `FurnaceRadiance` is
E (1 - a^(n + 1)) / (1 - a) a channel, n being `maxBounces`, and E (n + 1) where that channel's albedo is exactly 1.

More cases, each one test's:

| The call | It returns | Why |
|---|---|---|
| `PathRadiance` of no steps at all, sky 1 | (0, 0, 0) | nothing was found, not even the sky: no step can be read |
| a miss at step 0, sky (0.2, 0.4, 0.8) | (0.2, 0.4, 0.8) | the sky, nothing yet dimmed it |
| a wall emitting 0 and reflecting 1, a miss, then a wall emitting 100; sky 0.5, 8 bounces | (0.5, 0.5, 0.5) | a caller filling a fixed-size array leaves steps after a miss; they add nothing |
| Step 1's three walls, sky 9, at 0, 1, 2 bounces | 1, 1.5, 1.75 | at most maxBounces + 1 steps; no miss, so no sky |
| a wall reflecting (1, 0.5, 0), then a miss; sky 2 | (2, 1, 0) | each channel on its own: a red wall passes on red |
| `FurnaceRadiance` of E 1, a 0.5, 4,294,967,295 bounces | (2, 2, 2) | a^(n + 1) is 0, so E / (1 - a): n + 1 worked out in float |

@byhand
Q: A version adds the emission after it multiplies the throughput by the albedo. What is the trace's `b`?
A: (0.5, 0.5, 0.5): the wall's own light dimmed by the wall itself. In Step 5's frame that mistake gave the furnace (137, 49, 13); four tests fail (`renders/mutations.out`, "path: emission after the albedo").
Q: A version counts maxBounces + 1 steps and never asks how many steps were given. What happens to the path of no steps?
A: It reads `steps[0]` of an empty span, through a null pointer. Measured here, the test "A miss brings back the sky, times what survived" is reported `CRASHED` with `SIGSEGV - Segmentation violation signal` (doctest's name for Windows' access violation, 0xC0000005). The run stops there: `6 of 20 passing.   13 not run: the run stopped at the crash.` (`renders/no-size-check.out`; the runner also builds the four craft tests, so it counts 20). Reading through a null pointer is undefined behaviour, so another build may fail another way.
Q: A version has no case for an albedo of exactly 1. What is the trace's `g`?
A: (NaN, NaN, 0.9375): (1 - 1⁴) / (1 - 1) is 0 / 0. The test "A furnace that [[reflects]] everything still has an answer" fails, and so does the loop-and-furnace test ("furnace: no albedo 1 case").
Q: `size_t(maxBounces + 1u)` for the count: what does the trace's `path` bring back at 4,294,967,295 bounces?
A: (0, 0, 0): the 1 is added in 32 bits, which wrap round to 0 steps; widened first, it is `a`, (1.1, 1.2, 1.4). No test asks for that many bounces, so every test passes ("path: count in 32 bits (passes)"): checked only by reading your code. `FurnaceRadiance`'s n + 1 is tested at that count, and fails in 32 bits ("furnace: steps in 32 bits").

**Also required.** Both definitions `noexcept`, as the header declares them: cl refuses `PathRadiance` without it
with error C2382 ("path: noexcept left out"); `FurnaceRadiance` needs it by the same rule, not measured for that one.

**Write** `PathRadiance` and `FurnaceRadiance`.

@details Need a reminder? std::span
`std::span<const Bounce>` is a [[view]] of `Bounce`s kept somewhere else, a `std::vector` for instance: it holds a
pointer to the first and a count, and copies nothing. `steps.size()` is the count and `steps[i]` the i-th. A span made
from nothing, `std::span<const Bounce>{}`, has size 0 and a null pointer.
@end

@nudge
Two numbers limit how many steps your loop may read. Which, and which wins?

@nudge
At a wall, which of your two running colours changes first, and what goes wrong the other way round?

@mine

@seen 14 of 16: the loop and the furnace, and the GPU test, which traces your camera rays in a closed box and an open
one and folds each path with your `PathRadiance`.

## Step 10 · The plan of a frame {think sim=10} `PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, Pipelines::DispatchSize local) noexcept;`

`PlanPathTracer` says what a frame costs and needs before any buffer is made. Its groups come from `DispatchFor`
([Lesson 55](lesson:55#step-9)): the workgroups along each [[axis]] for a problem of a given size in groups of a given
size, rounded up, so `DispatchFor({1000u, 1u, 1u}, {64u, 1u, 1u})` is 16 by 1 by 1. `local` is the workgroup size
the shader declares: Step 4's, `layout(local_size_x = 8, local_size_y = 8) in;`, is 8 by 8 by 1.

```
PathTracerPlan p = PlanPathTracer({256u, 128u}, 64u, 4u, {8u, 8u, 1u});
// p.maxRaysPerFrame 10,485,760: 256 x 128 x 64 x 5; p.accumulationBytes 524,288: 16 a pixel
// p.groups 32 x 16 x 1: 256 / 8 by 128 / 8
PathTracerPlan big = PlanPathTracer({7680u, 4320u}, 64u, 8u, {8u, 8u, 1u});
// big.maxRaysPerFrame 19,110,297,600: more than four times 2^32
```

**The contract.** The plan keeps `extent`, `samplesPerPixel` and `maxBounces`. Its rays are width × height × samples ×
(maxBounces + 1) and its bytes width × height × 16, both counted in 64 bits. Its groups are
`DispatchFor({width, height, 1}, local)`.

Each sample of each pixel is one path, of at most maxBounces + 1 rays: Step 4's closed box traced exactly `p`'s
10,485,760. The 16 bytes are one RGBA32F texel a pixel, four 32-bit floats for the running sums. The tests also expect
33,177,600 rays and 33,177,600 bytes for 1920 by 1080 at 4 samples and 3 bounces, and 63 by 1 groups for 1,001 by 7 in
groups of 16 by 16.

@byhand
Q: A version writes the rays as `extent.width * extent.height * samplesPerPixel * (maxBounces + 1u)`. What is `big.maxRaysPerFrame`?
A: 1,930,428,416: every product is worked out in 32 bits, which keep only 19,110,297,600 less 4 × 2^32. The test "A large frame's ray count needs 64 bits" fails ("plan: rays in 32 bits").
Q: The bytes counted in 32 bits: what does 16,384 by 16,384 give?
A: 0, where 64 bits give 4,294,967,296, 4 GiB. The tests' largest is 530,841,600 bytes, under 2^32, so every test passes ("plan: bytes in 32 bits (passes)"): checked only by reading your code.
Q: The rays widened, but the bracket written `uint64_t(maxBounces + 1u)`. What are the rays of a 2 by 1 image, one sample a pixel, at 4,294,967,295 bounces?
A: 0, where the answer is 8,589,934,592: the bracket is worked out on its own, in 32 bits, before the product sees it. No test asks for that many bounces ("plan: bounces + 1 in 32 bits (passes)"): checked only by reading your code.

**Also required.** The three inputs copied into the plan, so a plan read later says which frame it describes. No test
reads them back ("plan: inputs not copied (passes)"), so this is checked only by reading your code. `noexcept`, as the
header declares it (cl: error C2382, "plan: noexcept left out").

**Write** `PlanPathTracer`.

@details Need a reminder? Integer widths
A `uint32_t` keeps only the low 32 bits of a result. In `a * b` both sides are first brought to the wider of their two
types: `uint64_t(a) * b` multiplies in 64 bits, while `uint64_t(a * b)` widens a product already worked out, and cut, in
32. `uint64_t` is in `<cstdint>`.
@end

@nudge
`extent.width`, `extent.height`, `samplesPerPixel` and `maxBounces` are all `uint32_t`. In your products, where is the
first operation that could pass 2^32?

@mine

@seen All 16.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 134
TestEngine.bat 134 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
The centre of the image looks straight ahead | the centre
The top edge is half the field of [[view]] above the centre | the top edge
Row 0 is the top of the image | row 0
A wide image looks wider, not squashed | the aspect
An up vector that leans still gives a square basis | a leaning up
Every direction is unit length | unit length
A miss brings back the sky, times what survived | a miss
Nothing after a miss counts | after a miss
0 bounces is what the camera sees directly | 0 bounces
Each colour channel travels on its own | per channel
The furnace has an exact answer | the furnace
A furnace that [[reflects]] everything still has an answer | albedo 1
The bounce loop agrees with the furnace, for any albedo and depth | loop and furnace
A frame's plan: rays, memory and workgroups | the plan
A large frame's ray count needs 64 bits | 64 bits
Paths traced on the GPU fold to what the GPU added up, and in the furnace to FurnaceRadiance | on the GPU

**Done when** all 16 pass, and `TestEngine.bat 134 upto` passes too. On the course's GPU it ends with
`1247 of 1247 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that
lavapipe cannot run. The last test traces 128 of your camera rays by ray query on the GPU; it needs a GPU with ray
queries, and on another GPU it is skipped, and says why.

**What the tests do not pin**: the width over the height in floats (Step 8), the count in 64 bits (Step 9), and the
plan's inputs, its bracket and its bytes in 64 bits (Step 10).

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 39 small changes to the [[reference]] engine's code for this lesson, each breaking one rule
of Steps 8 to 10, and `renders/mutations.out` says which test caught each. Here, with this lesson's 16 tests and the 4
of `TestCraft.cpp`, they caught 31. Three {os|do not compile|pass, since GCC builds them with a warning (clang refuses them)}: `noexcept` left out of `CameraRay`, `PathRadiance` and
`PlanPathTracer`. The other 5 pass every test; they are marked "(passes)", and each is a rule this page calls checked
only by reading.
@end

@box At work
Renderer developers call a check like Step 3's a white furnace test: an object under light that is the same from every
direction, which, if it [[reflects]] everything, vanishes into its background. A missing factor of 2 or of pi, or a
[[material]] that gains or loses light, shows at once, before any picture is judged by eye. In a noisy picture it can
hide for a long time.
@end

# Where this shows up next

- [Lesson 135](lesson:135) is the rendering equation, term by term.
