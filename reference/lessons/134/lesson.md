lesson: 134
title: Path tracer scaffolding
emoji: 🔦
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 133, about ten minutes. A colleague's choice never picks the large occlusion. Before you open a
hint, say which occlusion option has the most quality a millisecond, and what that leaves of a 10 ms budget.

@fixit 133a

# Before you start

@outcome
The part of a path tracer that every later lesson keeps: the **camera ray** through a point of each pixel; the **bounce
loop**, what a path brings back from what each of its steps found; the **furnace**, a closed room whose answer is known
exactly, so a random algorithm can be checked against a number, to within a step of rounding; and the **plan** of a
frame, its rays, memory and workgroups. Measured first, on the course's GPU, llvmpipe (Mesa's Vulkan on the CPU, a
software GPU): a first path-traced frame, half furnace and half a lit box, then the same frame at 0 and 1 bounces, and
with six mistakes, one at a time. Then `PathTracer.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A path is a loop {background}

A path tracer follows light backwards. A ray leaves the camera; at the wall it meets, the light that wall gives off is
added to the pixel; then the ray bounces off the wall in a new direction, and the loop goes round, until the ray finds
nothing, the sky, or the bounces run out.

Each wall also takes its share. A wall that [[reflects]] half the light passes on half of whatever the path finds after it,
so the path carries a **throughput**, how much of the light found next still reaches the camera: (1, 1, 1) at the
start, multiplied by each wall's **albedo**, the fraction it [[reflects]], per colour channel.

@figure loop

The bounce count limits the reflections, not the steps: with 0 bounces the camera sees the first wall and nothing it
lights; with 4, a path takes up to 5 steps. The lessons after this one change which way the next ray goes and how what
it brings back is weighted; none of them changes this loop.

## Step 2 · The camera ray {background}

A pinhole camera: every ray starts at the camera's position. The image is a rectangle one unit in front of it, and each
pixel's ray goes through a point of its own square: through its centre, or, with a **jitter** of (0.25, 0.75), a quarter
across and three quarters down.

@figure camera

The field of [[view]] is vertical: the top edge of the image is half of it above the centre. The horizontal one follows
from the image's width over its height, so a wide image sees further to the sides instead of squashing the scene. Row 0
is the top, as images are stored, and column 0 the left.

The caller gives a `forward` and an `up`, and `up` is the world's: when the camera looks down at a floor, it is not at
right angles to `forward`. So the two axes across the image are built from them: `right`, the cross product of forward
and up, made unit length; then the true up, the cross product of right and forward, at right angles to both.

## Step 3 · The furnace: an answer known in advance {background}

Each path goes its own random way, so a path tracer's pixel differs from run to run, and no single pixel can be checked
against a number. Except in a **furnace**: a closed room whose every wall emits the same E and [[reflects]] the same a.
Every step of every path then finds a wall like that, whichever way it went, so every path brings back
E + aE + a²E + ..., the same sum, at every pixel, with no noise at all.

@figure furnace

For n bounces the sum is E (1 - a^(n + 1)) / (1 - a), each channel on its own. A bounce loop whose image matches it
everywhere has its arithmetic right: the order of adding and multiplying, the number of steps, the throughput carried
from one step to the next. Where a is 1 the formula divides 0 by 0; the sum is then E (n + 1).

## Step 4 · Measured: the first frame {background}

One compute shader, `renders/shaders/pathtrace.comp`: one thread a pixel, every step a ray query, as in Lesson 126. The
room is a box from -1 to 1 on every axis, 12 triangles in the order floor, ceiling, left, right, back, front, two a face,
so a hit's face is its primitive index over 2, and each face's normal points into the box. The image is 256 by 128:

- **Left, the furnace**: the camera at the box's centre; every wall emits 0.2 and [[reflects]] (0.8, 0.5, 0.2).
- **Right, a lit box**: the same box, the left wall red, the right green, the rest grey, none emitting; the light is a
  panel under the ceiling, a second bottom level that emits 6 and [[reflects]] nothing. The box is instance 0 with mask
  0x01, the panel instance 1 with mask 0x02, and the furnace traces with mask 0x01, so it never sees the panel.

Each pixel is the average of 64 paths of up to 4 bounces, clamped to 1 and stored in 8 bits. Bounce directions are
**cosine-weighted**: more of them leave near the wall's normal. With that choice, what a matte wall passes on is exactly
its albedo, which is why the loop multiplies by the albedo and nothing else; Lesson 135 works out why. The measurement adds two counters to the shader, of the rays it
traces and of the rays that find nothing, and checks the furnace against the framework's `FurnaceRadiance`
(`renders/measure134.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-19

Each "layer: nothing" is the validation layer's verdict on that case: it reported no error. The runs used validation
layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program's own messenger hears errors only, and
returns VK_FALSE, so a report would not have stopped the call: it would have been printed in place of "nothing". The
program turns on the layer's core checks only, not its synchronization validation, so it says nothing about hazards.

@image 134-frame.png,134-reference.png Left: 64 samples a pixel, as given. Right: 1,024 samples a pixel, the reference the others are measured against.

All 16,384 furnace pixels came out (171, 99, 64), `FurnaceRadiance` to the last of 255 steps, though their paths went
every which way. The lit half at 64 samples has the right brightness, a mean of 0.248 against 0.249 at 1,024,
and is noisy: 23.0 steps of 255 from the reference, as a root mean square.

The rays traced were exactly `PlanPathTracer`'s most, 10,485,760: in a closed box every path ran to its last bounce.
Even a path that found the panel kept bouncing, with a throughput of 0, tracing rays that could add nothing; Lesson 142,
Russian roulette, ends paths before their last bounce.

At 1,024 samples, 3 rays fewer than the plan: one path, of pixel (209, 33) in the lit half, left the closed box at its
second step. That step started at (0.398, 1, -0.99998), just off the back wall by Lesson 129's offset, where its first
step had hit that wall; but at y = 1 exactly, on the ceiling's plane, and its new direction went up. The offset [[moves]] a
point off the wall it hit, not off a second wall that meets it at an edge. One path of 33.6 million.

## Step 5 · Measured: what each mistake does {background}

The same frame, with 0 and 1 bounces, then with the shader changed one way at a time:

@terminal renders/make.out 20-31

@image 134-direct.png,134-one.png Left: 0 bounces, what the camera sees directly. Right: 1 bounce.

At 0 bounces the furnace is E alone, 0.2, 51; the lit box is black but for the panel. At 1 bounce the furnace's green is
0.2 + 0.5 x 0.2 = 0.3, and 0.3 x 255 is 76.5, exactly between two steps. The GPU stored 76 (no furnace pixel matched,
none was more than one step off), and `FurnaceRadiance`'s float rounds to 77. Only the stored byte was read back, not
the GPU's sum. The same arithmetic on the CPU, in float, each step rounded to nearest:

@terminal renders/make.out 75-77

Summed 64 times, 0.3 comes back as 0.29999998, 76.49999 steps, under the half; `FurnaceRadiance`'s 0.30000001 is just
over it. The GPU's 76 agrees with that, but Vulkan does not promise the GPU the same sum. The shader asks for no
rounding mode (no `RoundingModeRTE`), so each add may round up or down; the GPU may add in another order; the division
by the samples may be off by 2.5 units in the last place; and the store to 8 bits may give either of the two nearest
steps: "Implementations should: round to nearest" (Vulkan-Docs 1.4.357, fundamentals.adoc, convertFloatToUint). So on
another GPU a check against the furnace should allow one step at any pixel, not only on a half. On llvmpipe the
furnace needed that step only here, on the half, and at the one pixel whose path left the box (case 8, below).

@terminal renders/make.out 32-74

@image 134-outward.png,134-uniform.png Left: the bounce directions turned the other way. Right: directions uniform over the hemisphere.

| The change | The furnace | The lit half |
|---|---|---|
| none, 4 bounces | all 16,384 exact | mean 0.248; 23.0 from 1,024 samples |
| the loop one step short | (151, 96, 64) | mean 0.234 |
| emission added after the albedo | (137, 49, 13) | black: the panel [[reflects]] nothing, so its own light was multiplied by 0 |
| the throughput carried from one sample to the next | (4, 2, 1) | 0.009; the panel 24, only its first sample seeing it |
| the bounce directions turned the other way | all exact | 0.066, as at 0 bounces |
| uniform directions, still weighted by the albedo alone | 16,383 exact | mean 0.239; 28.1 from 1,024 samples |
| the lit half traced with the furnace's mask | all exact | black: the panel is not in it |

The furnace caught every mistake in the loop's arithmetic, the first three, and none of the others. Turned the other
way, each bounce ray starts just off the wall it hit, on the box's side, and is aimed back at it, so it meets that same
wall again at once (one path of 2.1 million slipped out at an edge instead, case 7 above): in
the furnace every wall is the same, so the answer is too; in the lit box no light arrived after the first wall. Uniform
directions change how often each direction is taken, and the furnace's walls look the same from every direction. The
one furnace pixel off by one there, (102, 106), is the pixel of the path that left at an edge, on the right wall's
plane. The furnace checks how a path's steps are added
up; where the rays go is for the camera's tests, and for the lessons that follow.

## Step 6 · What the framework decides {background}

- **The camera ray**: right is the unit cross product of forward and up, the true up the cross product of right and
  forward; the top edge at half the vertical field above the centre; across, times the width over the height; row 0 at
  the top; through the point of the pixel the jitter gives, (0.5, 0.5) unless asked; the direction unit length.
- **The bounce loop**: at most maxBounces + 1 steps; a miss adds the throughput times the sky and ends the path; a hit
  adds the throughput times its emission, then multiplies the throughput by its albedo; every colour channel on its own.
- **The furnace**: E (1 - a^(n + 1)) / (1 - a) a channel, and E (n + 1) where a is exactly 1.
- **The plan**: the rays a frame traces at most, counted in 64 bits; 16 bytes a pixel to accumulate into; the
  workgroups for one thread a pixel, by Lesson 55's `DispatchFor`.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/PathTracer.cpp` (new) | the camera ray; the bounce loop and the furnace; the plan | 8 to 10 |

`PathTracer.hpp` is given, with `PathCamera`, `Ray`, `Bounce` and `PathTracerPlan`. Run `TestEngine.bat 134` (Linux:
`./TestEngine.sh 134`) before writing anything. No test passes; 16 wait:

@terminal sim/step-0.txt 3-38

# Part 3 · Build it

## Step 8 · The camera ray {think} `Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX = 0.5f, float jitterY = 0.5f) noexcept;`

@job
`CameraRay` gives the ray a pinhole camera sends through one point of one pixel: pixel (`x`, `y`) of an image `extent`
in size, at the point of that pixel the jitter names, (0.5, 0.5) its centre unless the caller asks for another. The
`Ray` it returns starts at the camera's `position` and has a unit-length direction. It is arithmetic on floats and
cannot fail. It goes in the new `PathTracer.cpp`, which starts with five small [[helpers]] on `Vec3` in an unnamed
namespace, `Add`, `Scale` (by a float), `Multiply` (channel by channel), `Cross` and `Normalize`, that the rest of the
file uses.

@idea
1. **Five [[helpers]] first.** `Vec3` is Lesson 129's, from `ShadowRays.hpp`: three floats in a `std::array`, with no
   arithmetic of its own. Everything below adds vectors, scales one by a number, takes a cross product and makes a
   vector unit length; Step 9 also multiplies colours channel by channel. Five one-line functions in an unnamed namespace
   do it, and belong to this file alone.
2. **The camera's own two axes.** The caller's `up` is the world's, and leans away from the image when the camera looks
   down (Step 2), so it cannot be the image's up. Right is the cross product of `forward` and `up`: a cross product is at
   right angles to both its vectors, and the order of the two decides which way it points. When `up` leans, the cross
   product is shorter than 1, its length the sine of the angle between them, so it is made unit length. The true up is
   then the cross product of right and `forward`, at right angles to both, and already unit length, because those two
   are unit length and at right angles.
3. **How far the image reaches.** The image is a rectangle one unit ahead. The field of [[view]] runs from its top edge
   to its bottom edge, so the top edge is half of it above the centre: the image reaches tan(fov / 2) up, and as far
   down. `std::tan` takes radians, and the field is given in degrees.
4. **Where the pixel's point is on the image.** Two numbers say it. Across, `u`: -1 at the left edge of column 0, 1 at
   the right edge of the last column, with the column plus `jitterX` saying where between them; then times
   tan(fov / 2), and times the width over the height, because the field is vertical and a wide image sees further to
   the sides. Down, `v`: 1 at the top edge of row 0, -1 at the bottom edge of the last row, row 0 being the top as
   images are stored; then times tan(fov / 2). The `extent`'s width and height are whole numbers, so each is made a
   float before any division.
5. **The ray.** It starts at the camera's `position`, the pinhole every ray passes through, and goes through the point
   forward plus `u` of right plus `v` of the true up, made unit length: every distance and cosine taken from it later
   assumes unit length. The figure shows both [[views]].

@figure camera

@plan
1. Make `PathTracer.cpp`, the file Step 7 names. Start it with the module's `Pch.hpp`, then
   `PathTracing/PathTracer.hpp`, as every `.cpp` of FRG does (frg/src/README.md). Put its definitions inside the module's namespace,
   `FRG::PathTracing`, and above that namespace one using-namespace line for each of the two modules it uses:
   `FRG::RayTracing` (for `Vec3`) and `FRG::Pipelines` (for Step 10's `DispatchSize`).
2. Open an unnamed namespace and write the five [[helpers]], each taking `Vec3` values and returning one: `Add`, `Scale`
   (each channel times a float), `Multiply` (channel by channel), `Cross` (the cross product) and `Normalize` (the
   vector scaled by 1 over its length, with `std::sqrt`).
3. In `CameraRay`, right: `Cross` of the camera's forward and its up, then `Normalize`.
4. The true up: `Cross` of right and the camera's forward.
5. The reach: `std::tan` of the vertical field of [[view]] turned into radians and halved (times pi, over 360).
6. Across: the column plus the jitter's x, over the width, doubled, minus 1; then times the reach and times the width
   over the height. Down: the row plus the jitter's y, over the height, doubled, taken from 1; then times the reach.
   Turn the column, the row, the width and the height into floats first.
7. Return a `Ray` from the camera's position, whose direction is `Normalize` of the camera's forward plus right scaled
   by the across number plus the true up scaled by the down number (`Add` and `Scale`).
8. Define it `noexcept`, as the header declares it.

@rules
the ray starts at the camera's `position` | every ray of a pinhole camera starts at its one point. The test "The centre of the image looks straight ahead" puts the camera at (1, 2, 3) and checks the origin; a ray from (0, 0, 0) failed it (`renders/mutations.out`, "camera: from the origin").
right is a unit vector at right angles to `forward` and to `up`, pointing to the image's right: forward (0, 0, -1) with up (0, 1, 0) gives (1, 0, 0) | a cross product is at right angles to both its vectors, and their order decides which way it points. The other way round, column 0 lands on the right, and the true up, made from it, points down: the tests "The top edge is half the field of [[view]] above the centre", "Row 0 is the top of the image" (which checks column 0 is the left) and "A wide image looks wider, not squashed" all failed (`renders/mutations.out`, "camera: right the other way").
right is made unit length | when `up` leans, the cross product is shorter than 1, its length the sine of the angle between `forward` and `up`. Not made unit length, both axes come out short, so the image would see too narrow a field; the test "An up vector that leans still gives a square basis" failed (`renders/mutations.out`, "camera: right not normalised").
the true up is a unit vector at right angles to right and to `forward`, made from those two, never `up` itself | Step 2: `up` is the world's, and leans when the camera looks down. The test "An up vector that leans still gives a square basis" looks 45 degrees down; with `up` as given, it failed (`renders/mutations.out`, "camera: up as given").
the image, one unit ahead, reaches tan(fov / 2) above and below its centre, fov being `verticalFovDegrees`, in degrees | the field of [[view]] is the angle from the top edge to the bottom edge, so each half is fov / 2, and `std::tan` takes radians (degrees × pi / 180). The test "The top edge is half the field of [[view]] above the centre" expects 25 degrees for a field of 50; with the tangent of the whole field, four tests failed, the GPU test among them (`renders/mutations.out`).
across, the pixel's point runs from -1 at the left edge of column 0 to 1 at the right edge of the last column; then times tan(fov / 2), and times the width over the height | the header: "the field of [[view]] is vertical, and the horizontal one follows from the width over the height", so the width over the height scales the across offset only. The test "A wide image looks wider, not squashed" sees atan 2, 63.4 degrees, to the right of a 2:1 image with a field of 90, where a squashed image would see 45; without the width over the height, it failed (`renders/mutations.out`).
down, the point runs from 1 at the top edge of row 0 to -1 at the bottom edge of the last row; then times tan(fov / 2) | the header: "Row 0 is the top of the image", as images are stored. The test "Row 0 is the top of the image" checks row 0 looks up and the last row down; with row 0 at the bottom, it failed, and the top-edge test with it (`renders/mutations.out`).
where in its pixel the point lies is the jitter: 0 the pixel's left or top edge, 1 its right or bottom edge, (0.5, 0.5) its centre by default | the header's contract. The tests "The top edge is half the field of [[view]] above the centre", at jitter (0, 0), and "A wide image looks wider, not squashed", at (1, 0), aim at a pixel's edge; with `jitterX` ignored (0.5 in its place), both failed, and "An up vector that leans still gives a square basis" with them (`renders/mutations.out`).
every division by the width or the height, and the width over the height, is done in floating point | `extent`'s fields are `uint32_t`, and in integers 1920 / 1080 is 1: a 16:9 image would then see no further to the sides than up and down, against the header's "the horizontal one follows from the width over the height". Every test whose answer depends on the width over the height uses a square image or one exactly 2:1, where integer division happens to give the right number; with the width over the height worked out in integers, every test passed (`renders/mutations.out`, "camera: aspect in integers"): checked only by reading it.
the direction is `forward` plus the two offsets along right and the true up, made unit length | the header: "The direction is unit length"; a ray query's distances, and every cosine taken from the direction later, assume it. The test "Every direction is unit length" checks 12 rays of a 13 by 7 image; not made unit length, it failed (`renders/mutations.out`).
`noexcept`, as the header declares it | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build (`renders/mutations.out`, "camera: noexcept left out"). Arithmetic on floats cannot fail.

@checks The GPU test traces your camera rays too, but it also folds the paths with Step 9's `PathRadiance`, so it passes there.

@hint
`Vec3` is `std::array<float, 3>`, so the [[helpers]] build their results with braces; `std::tan` and `std::sqrt` do the
rest. Keep pi as a float, `3.14159265358979f`. The trap is integer division: `extent.width` and `extent.height` are
`uint32_t`, and `extent.width / extent.height` on its own is 1 for 1920 by 1080. Turn each into a float before dividing.
No test catches that one: every test whose answer depends on the width over the height uses a square image or one
exactly 2:1, so it is checked only by reading it.

@pseudo
helpers, in an unnamed namespace, each channel by channel:
    Add(a, b), Scale(a, s), Multiply(a, b)
    Cross(a, b)
    Normalize(a) = Scale(a, 1 / the length of a)

CameraRay(camera, x, y, extent, jitterX, jitterY):
    right  = Normalize(Cross(camera.forward, camera.up))
    trueUp = Cross(right, camera.forward)
    t = tan(camera.verticalFovDegrees * pi / 360)
    u = (2 (x + jitterX) / width - 1) * t * width / height
    v = (1 - 2 (y + jitterY) / height) * t
        (every one of them in float)
    return { camera.position,
             Normalize(forward + u * right + v * trueUp) }

@mine

@seen

## Step 9 · The bounce loop and the furnace {think} `RayTracing::Vec3 PathRadiance(std::span<const Bounce> steps, RayTracing::Vec3 sky, uint32_t maxBounces) noexcept;   RayTracing::Vec3 FurnaceRadiance(RayTracing::Vec3 emission, RayTracing::Vec3 albedo, uint32_t maxBounces) noexcept;`

@job
`PathRadiance` says what one path brings back to the camera, given what each of its `steps` found (a `Bounce`: a wall,
with what it emits and what it [[reflects]], or a miss), the colour of the `sky`, and how many times the path may bounce.
`FurnaceRadiance` gives the same answer in closed form for a furnace (Step 3): every wall emitting `emission` and
reflecting `albedo`, for a path of `maxBounces` bounces. Both return a colour, a `Vec3`, and cannot fail; but the steps
given may be fewer than the bounces allow, even none, or more, and may go on after a miss. The two are one step
because one test, "The bounce loop agrees with the furnace, for any albedo and depth", needs both.

@idea
1. **Two running colours.** The throughput, how much of what is found next still reaches the camera, starts at
   (1, 1, 1): nothing has dimmed it yet. The radiance, what the path has brought back, starts at (0, 0, 0): nothing has
   been found yet.
2. **How many steps count.** Step 0 is what the camera ray found, and each bounce adds one, so at most maxBounces + 1
   steps count (Step 1). The steps given may be fewer, even none, and a step that is not there cannot be read: the
   count is the smaller of the two. It is worked out in `size_t`: maxBounces + 1 in 32 bits wraps round to 0 at the
   largest `uint32_t`.
3. **A miss: the sky, and the end.** The ray found nothing, so what it brings is the sky, seen through every wall before
   it: the throughput times the sky is added, and the path is over. Steps after it, which a caller filling a
   fixed-size array may leave, found nothing that reached the camera.
4. **A wall: add first, then dim.** The wall's own light is added, times the throughput; then the throughput is
   multiplied by the wall's albedo, for whatever is found after it. In this order because a wall's light reaches the
   camera through the walls before it, not through itself. Every colour channel on its own, with Step 8's `Add` and
   `Multiply`: a red wall passes on red.
5. **The furnace on paper.** In a furnace every step finds the same wall, so step k adds a^k E, and the path brings back
   E + aE + ... + a^n E, a geometric series: E (1 - a^(n + 1)) / (1 - a), each channel on its own. n + 1 is worked out
   in float, for the same wrap as in station 2 (exact for every `maxBounces` below 16,777,216, 2^24). Where a channel's
   albedo is exactly 1 the formula divides 0 by 0; every step then adds E undimmed, so the answer is E (n + 1). The
   figure has the loop, and one test's numbers through it.

@figure loop

@plan
1. In `PathRadiance`, start the throughput at (1, 1, 1) and the radiance at (0, 0, 0).
2. The count: the smaller (`std::min`) of the number of steps given and maxBounces plus 1, with maxBounces turned into
   a `size_t` before the 1 is added.
3. Go through that many steps in order. At a step that is not a hit, add the throughput times the sky to the radiance
   (`Multiply`, then `Add`) and leave the loop.
4. At a hit, add the throughput times the step's emission to the radiance; then multiply the throughput by the step's
   albedo, channel by channel.
5. Return the radiance.
6. In `FurnaceRadiance`, the number of steps: maxBounces turned into a `float`, plus 1.
7. For each of the three channels: if the albedo is exactly `1.0f`, the emission times the number of steps; otherwise
   the emission times 1 minus the albedo raised to the number of steps (`std::pow`), over 1 minus the albedo. Return
   the three.
8. Define both `noexcept`, as the header declares them.

@rules
the throughput starts at (1, 1, 1), the radiance at (0, 0, 0) | whatever is found first reaches the camera in full, and nothing has been found yet. Started at a half, the throughput halved every answer, and the tests caught it (`renders/mutations.out`, "path: throughput starts at a half"). The radiance's start has no mutation: it is checked only by reading it.
at most maxBounces + 1 steps count | the header: "at most maxBounces + 1 steps count, and 0 bounces is what the camera sees directly". The test "0 bounces is what the camera sees directly" gives three walls, each emitting 1 and reflecting 0.5, and expects 1, 1.5 and 1.75 at 0, 1 and 2 bounces; one step short, it failed, and so did "The bounce loop agrees with the furnace, for any albedo and depth" and the GPU test (`renders/mutations.out`). One step short, Step 5's furnace came out (151, 96, 64).
never more steps than the path was given | the test "A miss brings back the sky, times what survived" passes a path of no steps, and expects (0, 0, 0): nothing, not even the sky. A loop that reads the first step of an empty span reads through a null pointer: on Linux that call runs in a child process, and a crash there fails this test, with the test's own message "PathRadiance of a path with no steps crashed, signal ...". Measured: with the size check left out, the child process died of signal 11 and this test failed with that message (`renders/mutations.out`, "path: no size check", built with g++ at -O0; the run's whole output is `renders/no-size-check.out`; the runner also builds the four craft tests, so its counts are of 20, not 16); reading through a null pointer is undefined, so another compiler or optimisation level may fail it another way. On Windows the call runs in the test itself, and a crash stops the run (not run on Windows here).
the count is worked out in `size_t`: maxBounces is widened before the 1 is added | added in 32 bits, a `maxBounces` of 4,294,967,295 would wrap round to 0 steps. No test asks `PathRadiance` for that many bounces: with the 1 added in 32 bits, every test passed (`renders/mutations.out`, "path: count in 32 bits"), so this one is checked only by reading it.
a miss adds the throughput times the sky, and ends the path | the header: "A miss adds the throughput times sky and ends the path", and "Steps after the first miss do not count". The test "A miss brings back the sky, times what survived" expects the sky (0.2, 0.4, 0.8) alone, and (1.1, 1.2, 1.4) after a wall that emits 1 and [[reflects]] 0.5. The test "Nothing after a miss counts" puts a wall emitting 100 after the miss: a caller that fills a fixed-size array leaves steps after it, and they must add nothing. A miss that adds nothing, a sky not weighted and a loop that goes on after a miss were each caught (`renders/mutations.out`).
a wall adds the throughput times its emission, then the throughput becomes the throughput times its albedo | the header's order. Step 5: with the emission added after the albedo, the furnace came out (137, 49, 13), and the lit box black, the panel reflecting nothing; in the tests, four failed (`renders/mutations.out`, "path: emission after the albedo").
every colour channel on its own | the header: "per channel". Throughput is a colour, not a number: a red wall's light stays red. The test "Each colour channel travels on its own" sends a sky of 2 past a wall reflecting (1, 0.5, 0) and expects (2, 1, 0); a throughput of one number failed it (`renders/mutations.out`).
`FurnaceRadiance` is E (1 - a^(n + 1)) / (1 - a) for each channel, n being `maxBounces` | the header's formula: Step 3's series, E + aE + ... + a^n E, summed. The test "The furnace has an exact answer" checks it at 5, 2 and 3 bounces, and "The bounce loop agrees with the furnace, for any albedo and depth" compares it with `PathRadiance` on n + 1 equal walls, for albedos from 0 to 1 and 0, 1, 4 and 16 bounces; one power short, four tests failed (`renders/mutations.out`).
where a channel's albedo is exactly 1, that channel is E (n + 1) | the header: "E (n + 1) where a is 1, at which the formula would divide 0 by 0"; every step returns E, undimmed. The test "A furnace that [[reflects]] everything still has an answer" gives albedo (1, 1, 0.5) and E 0.5 at 3 bounces and expects (2, 2, 0.9375), and a finite number. With E n in place of E (n + 1), and with no case for an albedo of 1, it failed, and so did "The bounce loop agrees with the furnace, for any albedo and depth" (`renders/mutations.out`, "furnace: albedo 1 as n", "furnace: no albedo 1 case").
n + 1 is worked out in float: maxBounces is made a float before the 1 is added | the same wrap: maxBounces + 1 in 32 bits is 0 at 4,294,967,295, a to the power 0 is 1, and the answer 0. The test "The furnace has an exact answer" asks for 4,294,967,295 bounces with E 1 and a 0.5, where the answer is E / (1 - a), 2; added in 32 bits, it failed (`renders/mutations.out`, "furnace: steps in 32 bits").
both `noexcept`, as the header declares them | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build: measured for `PathRadiance` (`renders/mutations.out`, "path: noexcept left out"); `FurnaceRadiance` follows the same language rule. A loop over numbers, and a formula, cannot fail.

@checks The GPU test needs a GPU with ray queries; elsewhere it is reported as skipped, and says why.

@hint
`std::min<size_t>` takes the smaller count; a `for` loop with a `break` at the first miss does the rest. `Add` and
`Multiply`, Step 8's [[helpers]], carry the colours. `std::pow` raises the albedo to the power. The trap is the one the
rules name twice: `maxBounces + 1u` is worked out in 32 bits before anything widens it.

@pseudo
PathRadiance(steps, sky, maxBounces):
    throughput = (1, 1, 1), radiance = (0, 0, 0)
    count = the smaller of steps.size() and size_t(maxBounces) + 1
    for each of the first count steps:
        if it is a miss:
            radiance = radiance + throughput * sky
            stop
        radiance = radiance + throughput * its emission
        throughput = throughput * its albedo
    return radiance
        (every * here is channel by channel: Multiply)

FurnaceRadiance(emission, albedo, maxBounces):
    steps = float(maxBounces) + 1
    for each channel k:
        if albedo[k] == 1:  r[k] = emission[k] * steps
        else:  r[k] = emission[k] * (1 - pow(albedo[k], steps))
                      / (1 - albedo[k])
    return r

@mine

@seen

## Step 10 · The plan of a frame {quick} `PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, Pipelines::DispatchSize local) noexcept;`

@job
Before any buffer is made, say what a frame of path tracing costs and needs. `PlanPathTracer` takes the image's size,
the samples a pixel, the most bounces, and the workgroup size, and returns a `PathTracerPlan`: the three inputs it was
made for, the most rays the frame can trace, the bytes of the image the frame accumulates into, and the workgroups that
give one thread a pixel. It cannot fail.

@idea
1. **What it was made for.** The extent, the samples a pixel and the most bounces go into the plan as given, so a plan
   read later says which frame it describes.
2. **The worst frame's rays.** Every sample of every pixel is one path, and a path traces at most one ray a step, for
   at most maxBounces + 1 steps. Their product, width × height × samples × (maxBounces + 1), is the worst frame, which
   is what a budget needs: Step 4 counted a closed box tracing exactly that many.
3. **In 64 bits from the first multiplication.** An 8K frame at 64 samples and 8 bounces is 19,110,297,600 rays, more
   than four times what 32 bits hold. C++ multiplies two `uint32_t` in 32 bits and keeps only the low 32 bits of the
   answer; once the first number is 64 bits, every number multiplied into it is widened too. A bracket is worked out on
   its own, before the multiplication sees it, so maxBounces + 1 needs widening inside it as well.
4. **The bytes to accumulate into.** One RGBA32F texel a pixel, the header says: four 32-bit floats, 16 bytes, also
   counted in 64 bits.
5. **The workgroups.** `DispatchFor` ([Lesson 55](lesson:55#step-9)) gives the workgroups along each axis for a problem
   of a given size in groups of a given size, rounding up, so every pixel gets a thread; the problem is the image's
   width by its height by 1.

@plan
1. Make a `PathTracerPlan` and copy the extent, the samples a pixel and the most bounces into it.
2. The most rays: the width, turned into a `uint64_t` first, times the height, times the samples a pixel, times
   maxBounces turned into a `uint64_t` plus 1.
3. The bytes to accumulate into: the width, turned into a `uint64_t` first, times the height, times `16u`.
4. The groups: `DispatchFor` with a problem of the width, the height and `1u`, and the workgroup size given.
5. Return the plan. Define it `noexcept`, as the header declares it.

@rules
`extent`, `samplesPerPixel` and `maxBounces` are copied into the plan | the plan says what it was made for. No test reads them back: with none of the three copied, every test passed (`renders/mutations.out`, "plan: inputs not copied"), so this is checked only by reading it.
`maxRaysPerFrame` is the most rays the frame can trace: a path for every sample of every pixel, each of maxBounces + 1 rays | the header: "width x height x samples x (maxBounces + 1)". Each path traces at most one ray a step: Step 4 counted exactly the plan's 10,485,760. The test "A frame's plan: rays, memory and workgroups" expects 33,177,600 for 1920 by 1080 at 4 samples and 3 bounces; one ray a path, the bounces without the 1, and the samples left out each failed it (`renders/mutations.out`).
counted in 64 bits from the first multiplication on, maxBounces + 1 included | the header: "counted in 64 bits". The test "A large frame's ray count needs 64 bits": 7,680 by 4,320 at 64 samples and 8 bounces is 19,110,297,600 rays, more than four times what 32 bits hold; counted in 32 bits, it failed (`renders/mutations.out`, "plan: rays in 32 bits"). Widened after the last multiplication, the product has already wrapped. The bracket, maxBounces + 1, is added up before any multiplication sees it, so it is widened on its own, or 4,294,967,295 bounces wrap round to 0; no test asks for that many (with the bracket in 32 bits, every test passed: `renders/mutations.out`, "plan: bounces + 1 in 32 bits"), so that part is checked only by reading it.
`accumulationBytes` is 16 bytes for every pixel, counted in 64 bits | the header: "one RGBA32F texel a pixel, 16 bytes, for the running sums". A running sum of many frames needs more than 8 bits a channel: [Lesson 138](lesson:138#step-5) keeps its running average in a 32-bit float image, and measures an 8-bit one failing. The tests expect 33,177,600 at 1920 by 1080 and 530,841,600 at 7,680 by 4,320; 4 bytes a pixel failed both (`renders/mutations.out`). Both are below 2^32, so a count in 32 bits passes them (`renders/mutations.out`, "plan: bytes in 32 bits"): no test reaches 4 GiB (16,384 by 16,384 would), and the 64 bits are checked only by reading it.
`groups` is `DispatchFor` of the width, the height and 1, in groups of `local` | the header: "the groups, DispatchFor({width, height, 1}, local)". [Lesson 55](lesson:55#step-9): it rounds up, so every pixel gets a thread. The test expects 240 by 135 by 1 for 1920 by 1080 in groups of 8 by 8, and 63 by 1 for 1,001 by 7 in groups of 16 by 16; a group a pixel, and groups rounded down, each failed it (`renders/mutations.out`).
`noexcept`, as the header declares it | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build (`renders/mutations.out`, "plan: noexcept left out"). Arithmetic on integers cannot fail.

@checks

@hint
`DispatchFor` and `DispatchSize` are Lesson 55's, in `Compute.hpp`. Start each product with `uint64_t(extent.width)`:
C++ then widens every number multiplied into it. A bracket is worked out first, on its own, so widen
`maxBounces` inside it as well: `uint64_t(maxBounces) + 1`.

@pseudo
plan.extent, plan.samplesPerPixel, plan.maxBounces = the inputs
plan.maxRaysPerFrame  = uint64(width) * height * samplesPerPixel
                        * (uint64(maxBounces) + 1)
plan.accumulationBytes = uint64(width) * height * 16
plan.groups = DispatchFor({ width, height, 1 }, local)
return plan

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 134)
TestEngine.bat 134
REM this lesson and every one before it
TestEngine.bat 134 upto
```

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

**Done when** all 16 pass, and `TestEngine.bat 134 upto` passes too. The last test traces on the GPU, so it runs on a
GPU with ray queries; elsewhere it is skipped, and says why.

Of 39 small changes to the reference code for this lesson (`renders/mutations.py`, its output `renders/mutations.out`),
31 were caught by these tests (the runner also builds the four craft tests, so its counts are of 20, not 16). Three do
not compile, as the rules say: `noexcept` left out of `CameraRay`, `PathRadiance` and `PlanPathTracer`. Five pass, each
a rule said to be checked only by reading it: the width over the height in integers, `PathRadiance`'s count in 32 bits,
the inputs not copied into the plan, the plan's maxBounces + 1 in 32 bits, and its bytes in 32 bits.

@box At work
Renderer developers call a check like Step 3's a white furnace test: an object under light that is the same from every
direction, which, if it [[reflects]] everything, vanishes into its background. A missing factor of 2 or of pi, or a material
that gains or loses light, shows at once, before any picture is judged by eye; in a noisy picture it can hide for a long
time.
@end

# Where this shows up next

- [Lesson 135](lesson:135) is the rendering equation, term by term.
