lesson: 129
title: Traced shadow integration
emoji: 🌒
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 128, about ten minutes. A colleague's barrier plan lets the second build start while the first
frame's fragment queries may still be reading the top level. Before you open a hint, say which stages the barrier before
a rebuild must wait for.

@fixit 128a

# Before you start

@outcome
Shadow rays that work at any distance from the origin. The ray's start pushed off the [[surface]] by a number of float
steps (Wächter and Binder's method), and how far that push lifts the start. How far a scene may reach before the lift
swallows a shadow. A shadow ray towards a light, and which lights get a ray when there are more lights than rays.
Measured first, on the CPU and on the course's GPU. Then `ShadowRays.cpp`, in three steps.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Floats are further apart the larger they are {background}

**What it is for.** A shadow ray starts at a point on a [[surface]] and goes towards a light: if it hits something on
the way, the point is in shadow. Lessons 125 and 126 started theirs at the point the camera's ray hit, with a least
distance, `tmin`, of 0.001, so the ray does not count the [[surface]] it starts on. That point is made of floats.

**Where it sits.** A float holds 24 bits of precision. So between one power of two and the next there are always 2²³
floats, whatever the power, and they are spread evenly. The larger the power, the wider apart they are. Measured on
the CPU (`renders/cpu129.cpp`, built and run by `renders/cpu.py`; all it printed is in `renders/cpu.out`; it
builds with your `ShadowRays.cpp`, so yours prints the same once Step 10 is done):

@terminal renders/cpu.out 1-5

@figure spacing

**One coordinate, by numbers.** At 16,384 the next float up is 16,384.001953125: one step is 0.002, twice the `tmin`
of 0.001. A position the GPU works out there is rounded to one of these floats. So it can land up to half a step,
0.001, away from where the maths puts it: as far as `tmin` reaches.

@details Deeper: how a shader rounds
The Vulkan specification (1.4.357, its SPIR-V environment appendix, "Correctly Rounded") gives a shader's sums,
differences and products "rounded so as to be representable in floating-point". They are rounded to the nearest float
only when the shader declares the execution mode RoundingModeRTE, which this lesson's shader does not. A GPU may also
rearrange the arithmetic. The CPU program of Steps 1 and 2 rounds to the nearest: `renders/cpu.out`, part 5, says so.
@end

## Step 2 · Measured on the CPU: rays that hit their own triangle {background}

@figure selfhit

Rounded, a hit point can lie a little behind the [[surface]] it was computed on. A ray leaving from there meets the
[[surface]] again a little way along, and if that is further than `tmin`, the point shadows itself.

The same CPU program counts it, in plain float: 20,000 random triangles about 1 across at each magnitude, a random
point on each, and a ray leaving the [[surface]] from that point with `tmin` 0.001. Rays within about 3 degrees of the
[[surface]] (a dot product with the normal under 0.05) were left out: a grazing ray is another problem. The last column
is the same rays from `OffsetRayOrigin` (Step 8, the course's answer) with `tmin` 0:

@terminal renders/cpu.out 6-11

At 1,024, 43 rays of 20,000 found their own triangle; at 16,384 a fifth of them, at 65,536 two fifths. From the
offset start, none, at any magnitude.

## Step 3 · The offset: a number of float steps {background}

Wächter and Binder ("A Fast and [[Robust]] Method for Avoiding Self-Intersection", Ray Tracing Gems, 2019, chapter 6)
push the start along the [[surface]]'s normal by a number of float **steps**, not by a distance. So the push grows with
the coordinate, as the rounding does.

The steps are counted in the float's 32 bits. Read as a whole number, the bits of a float plus one are the next float
further from zero. One coordinate, 16,384, and its mirror, -16,384:

| The float | Its bits, in hex | One more | 256 more | 256 less |
|---|---|---|---|---|
| 16,384 | `46800000` | 16,384 + 1/512 | 16,384.5 | 16,383.75 |
| -16,384 | `C6800000` | -16,384 - 1/512 | -16,384.5 | -16,383.75 |

Under 16,384 the floats are half as far apart, 1/1024, so 256 less is 0.25 nearer zero, not 0.5. For a positive
coordinate "further from zero" is up; for a negative one it is down. So, to go the way the normal points, the steps are
added to a positive coordinate's bits and taken from a negative one's.

How many: `int32_t(256 × n)` for a normal component `n`, truncated (256 × 0.6 is 153.6: 153 steps). Near zero the
floats are so close that 256 of them push almost nothing: under 1/32 a coordinate gets `n / 65536` instead, added as a
number. The framework keeps the chapter's three constants as `kOffsetOrigin` (1/32), `kOffsetFloatScale` (1/65536) and
`kOffsetIntScale` (256). From the offset start a ray needs no `tmin`: 0.

@figure offset

## Step 4 · Measured on the GPU: the scene far from the origin {background}

Lesson 126's floor, a square 2.6 wide, and its arrow, 0.1 above the floor. A light about ten degrees above the floor,
so the arrow casts a long shadow. A compute shader (`renders/shaders/shadows.comp`) that sends a camera ray, then one
shadow ray, by ray query (Lesson 126). Then the whole scene [[moved]] to 1,024, 16,384 and 65,536 on every
[[axis]], its positions worked out in double and handed to the GPU as floats. The program is
`renders/measure129.cpp`, built and run by `renders/make.py`, on the course's GPU, lavapipe, with the validation
layer; its first line names the device, the layer's version and the compiler. Everything it printed is in
`renders/make.out`. `unlike case 1` counts the pixels whose colour differs from case 1's frame, at the origin:

@terminal renders/make.out 1-27

@image 129-right.png,129-huge-tmin.png Left: at the origin. Right: at 65,536, from the hit point with tmin 0.001.

From the hit point with `tmin` 0.001, at 1,024 the frame was the one at the origin: 727 floor pixels in shadow. At
16,384 two pixels differed. At 65,536 every floor pixel was in shadow, 0 lit. `layer: nothing` means no error reached
the program's messenger, which listens to errors only.

The offset start stopped the self-shadow and cost the shadow. At 1,024 the floor is at 1,023.4, where 256 steps are
0.0156. The start sat that much above the floor. The shadow shifted towards the light, gaining 73 pixels in columns 78
to 81 and losing 132 in columns 82 to 118.

@image 129-right.png,129-near-offset.png Left: at the origin. Right: at 1,024 from the offset start, the shadow a little to the left and thinner.

At 16,384 the floor is at 16,383.4, where 256 steps are 0.25: every start sat above the arrow, 0.1 up, and the shadow
was gone. At 65,536 it was gone too.

@image 129-far-offset.png At 16,384 from the offset start: no shadow at all.

A hardware GPU runs its ray-triangle tests in its own way, and none was measured here: its pixel counts may differ.

## Step 5 · The lift, and relative to the camera {background}

How far the offset pushes a coordinate is its **lift**. Anything nearer the [[surface]] than the lift no longer shadows
it. 256 steps are 256 times the spacing, unless they cross a power of two on the way, where the steps double:

@terminal renders/cpu.out 12-27

@figure lift

Just under 4,096, at 4,095.99, the 256 steps cross into steps twice as wide, and the lift is 0.115. So if an occluder
0.1 above a [[surface]] must still shadow it, every coordinate must stay under 2,048: the largest power of two under
which every coordinate lifts less than 0.1.

Beyond that, the coordinates the GPU sees must be kept small: every position is kept in double on the CPU, and the
camera's position is taken from each before it is made a float. The camera is then the origin, and what it sees is near
it. The same run's ninth case, with 0 pixels unlike case 1:

@terminal renders/make.out 28-30

@image 129-relative.png At 65,536, relative to the camera, from the offset start: the frame at the origin, pixel for pixel.

## Step 6 · What the framework decides {background}

- **The start**: `OffsetRayOrigin(p, n)`, each coordinate by Step 3's rule.
- **The lift**: `OffsetLift(magnitude)`, and `LargestMagnitudeFor(gap)`, the largest power of two under which every
  coordinate lifts less than the gap.
- **The shadow ray**: `MakeShadowRay(p, n, light)`, from the offset start, on the light's side of the [[surface]].
- **The lights**: `ChooseShadowedLights(lights, point, budget)`, the `budget` lights that give the point the most.

**The lights, by numbers.** A scene may have more lights than a frame can afford shadow rays for: each ray is one
more trace at each point shaded. So each point gets a **budget**, a fixed number of shadow rays, and the lights that
get them are chosen at that point, before its rays are traced. A light is scored by how much it gives the point: its
intensity over its squared distance to the point. This is because light from a small source falls off with the
square of the distance (twice as far, a quarter of the light). A light of intensity 10 at 5 away scores 10 / 25 =
0.4; one of intensity 1 at 1 away scores 1 and goes first. A light at the point itself, distance 0,
scores `+infinity`: first, and no division by 0. Equal scores go in index order.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/ShadowRays.cpp` (new) | the offset; the lift; the shadow ray and the lights | 8 to 10 |

The file starts with the module's `Pch.hpp`, then `RayTracing/ShadowRays.hpp`, and its functions go in the namespace
`FRG::RayTracing`. It uses no other module. `ShadowRays.hpp` is given: `Vec3` (a `std::array<float, 3>`), the three
constants, `ShadowRay`, `LightCandidate` and the five functions. Run `TestEngine.bat 129` before writing anything. All
17 tests wait, for five functions:

@terminal sim/step-0.txt 41-53

# Part 3 · Build it

## Step 8 · The offset {think sim=8} `Vec3 OffsetRayOrigin(Vec3 p, Vec3 n) noexcept;`

`OffsetRayOrigin` takes a point `p` on a [[surface]] and the [[surface]]'s unit normal `n`. It returns the start of a
ray leaving that point: `p` pushed off along `n` by Step 3's rule, one coordinate at a time.

```
Vec3 up{0.0f, 0.0f, 1.0f};
Vec3 a = OffsetRayOrigin({16384.0f, 100.0f, 16384.0f}, up);   // a: (16384, 100, 16384.5): z 256 steps of 1/512 up
Vec3 b = OffsetRayOrigin({0.0f, 0.0f, 0.01f}, up);            // b: (0, 0, 0.01 + 1/65536): under 1/32
Vec3 c = OffsetRayOrigin({0.0f, 0.0f, -16384.0f}, up);        // c: (0, 0, -16383.75): 256 steps of 1/1024 up
```

**The contract.** Each coordinate is pushed by its own component of `n`: by `kOffsetFloatScale × n` where its magnitude
is under `kOffsetOrigin`. Otherwise it gets `int32_t(kOffsetIntScale × n)` steps of its bits, added for a coordinate
of 0 or more and taken away for a negative one.

More cases, each the coordinate along `x` with the normal's `x` as given:

| The coordinate | The normal's x | The result | Why |
|---|---|---|---|
| 1,000 | 0.6 | 1,000 + 153/16384 | 153.6 steps truncate to 153; floats there are 1/16384 apart |
| 1/32 | 1 | 1/32 + 2⁻²⁰ | "under" is strict: at 1/32 itself, 256 steps of 2⁻²⁸ |
| -1/32 | -1 | -(1/32 + 2⁻²⁰) | the same, mirrored |
| -0.0 | -1 | -1/65536 | magnitude 0, under 1/32: the fixed amount |
| 65,536 | 0 | 65,536 | a component of 0 pushes nothing |

@byhand
Q: A version rounds `256 × n` to the nearest whole number before converting it. How many steps does the table's first row get?
A: 154, where the answer is 153. The test "Far away, the offset is float steps" expects 153 (`renders/mutations.out`, "offset: rounded").
Q: A version adds the steps to the bits whatever the coordinate's sign. Where does the trace's `c` end up?
A: At -16,384.5: 256 steps of 1/512 further from zero, down, against the normal. The start is behind the [[surface]]; three tests fail ("offset: sign of the coordinate ignored").

**Also required.** The steps are converted to `uint32_t` before they are added to the bits, which are read as a
`uint32_t` too. If your code works out the stepped float for every coordinate before it tests the magnitude, a
coordinate of `-0.0f` (0 times a negative number, as `0.0f * -1.0f` gives) reaches this sum. Its bits are the
smallest `int32_t`, and with a normal component of -1, 256 less than that does not fit an `int32_t`
(`renders/cpu.out`, part 7). A signed sum that does not fit is undefined behaviour in C++; an
unsigned one wraps round. Wherever the signed sum fits, both give the same float, so no test can tell them apart: this
is checked only by reading your code.

**Write** `OffsetRayOrigin`, the first function of the new `ShadowRays.cpp`.

@details Need a reminder? std::bit_cast
`std::bit_cast<uint32_t>(x)`, from `<bit>` (C++20), gives the 32 bits of the float `x` as a `uint32_t`, unchanged;
`std::bit_cast<float>(i)` turns them back. The two types must be the same size.
@end

@nudge
The stepped float and the fixed amount: which one does a coordinate under 1/32 get, and is it wrong to work out both?

@nudge
For `c`, the steps must make the bits of -16,384 smaller. What decides whether you add or take away?

@mine

@seen Five of 17: the offset, among them rays at 16,384 and 65,536 that never meet their own triangle.

## Step 9 · The lift {think sim=9} `float OffsetLift(float magnitude) noexcept;   float LargestMagnitudeFor(float gap) noexcept;`

`OffsetLift` says how far Step 8 pushes one coordinate away from zero, for a normal component of magnitude 1, in
world units (Step 5's lift).
`LargestMagnitudeFor` turns that round: given a gap, the least distance at which an occluder must still cast a
shadow, it says how far from the origin a scene may reach, as a power of two.

```
float a = OffsetLift(1024.0f);          // a: 0.03125, 256 steps of 1/8192
float b = OffsetLift(-16384.0f);        // b: 0.5, as for 16,384
float c = OffsetLift(0.01f);            // c: 1/65536, the fixed amount
float d = OffsetLift(4095.99f);         // d: 0.114990234: the steps cross 4,096 and double
float g = LargestMagnitudeFor(0.1f);    // g: 2048
float h = LargestMagnitudeFor(1e-6f);   // h: 0: 1/65536 is not under 1e-6
```

**The contract.** `OffsetLift(m)` is `kOffsetFloatScale` under `kOffsetOrigin`, else the float 256 steps above `|m|`,
less `|m|`. `LargestMagnitudeFor(gap)` is the largest power of two from `kOffsetOrigin` up, at most 2¹⁰⁰, under
which every magnitude lifts less than `gap`; 0 if `kOffsetFloatScale` is not under `gap`.

| The call | It returns | Why |
|---|---|---|
| `OffsetLift(kOffsetOrigin)` | 2⁻²⁰, about 9.5e-7 | 1/32 is not under 1/32: steps |
| `OffsetLift(std::nextafter(4096.0f, 0.0f))` | 511/4096, about 0.1248 | one step of 2⁻¹², then 255 of 2⁻¹¹ |
| `LargestMagnitudeFor(511.0f / 4096.0f)` | 2,048 | a lift equal to the gap is not under it |
| `LargestMagnitudeFor(2e-5f)` | 0.5 | the doubling starts at 1/32, not at 1 |
| `LargestMagnitudeFor(NaN)` | 0 | a comparison with a NaN is false: "is 1/65536 under the gap?" says no |
| `LargestMagnitudeFor(1e30f)` | 2¹⁰⁰ | the doubling stops once the power reaches 1e30 |

@byhand
Q: A version asks for the lift at twice the power itself, not just under it. What does it return for a gap of 0.125?
A: 2,048, where the answer is 4,096. At 4,096 itself the lift is 0.125, not under the gap, so the loop stops a power early; just under 4,096 it is 0.1248.
Q: A version writes the first test as `if (gap <= kOffsetFloatScale) return 0.0f;`. What does it return for a NaN gap?
A: 1/32. The NaN passes that test (the comparison is false), and the loop's first comparison is false too, so the start is returned.
Q: `LargestMagnitudeFor(0.5f)`?
A: 16,384. Just under 16,384 the lift is 511/1024, under 0.5; just under 32,768 it is 511/512.
Q: From 1/32 up, the lift only grows with the magnitude (the test "The offset's lift grows with the coordinate"). Which magnitude under 4,096 lifts most, and so answers for all of them?
A: The float just under 4,096, `std::nextafter(4096.0f, 0.0f)`: 511/4096, about 0.1248, more than 4,095.99's 0.115. One `OffsetLift` there tells whether every magnitude from 1/32 up to 4,096 lifts less than a gap.

**Also required.** The stop at 1e30 is a chosen cap: without it the loop ends by itself at 2¹²⁷, where twice the
power is infinity and the lift is a NaN (`renders/cpu.out`, part 6). No test asks for a gap that large, so the stop
is checked only by reading your code.

**Write** `OffsetLift` and `LargestMagnitudeFor`.

@details Need a reminder? std::nextafter
`std::nextafter(x, toward)`, from `<cmath>`, is the float next to `x` in the direction of `toward`:
`std::nextafter(4096.0f, 0.0f)` is 4,095.999756, the float just under 4,096.
@end

@nudge
`OffsetLift` does to one coordinate what Step 8 does. Which of Step 8's two cases can you reuse, and with which `n`?

@nudge
In the loop, what must be true before the power may double, and what keeps it from doubling forever?

@mine

@seen Eight of 17: the lift, and the reach for every gap the tests ask.

## Step 10 · The shadow ray, and the lights {think sim=10} `ShadowRay MakeShadowRay(Vec3 p, Vec3 n, Vec3 light) noexcept;   std::vector<uint32_t> ChooseShadowedLights(const std::vector<LightCandidate>& lights, Vec3 point, uint32_t budget);`

`MakeShadowRay` makes the ray from a point on a [[surface]] towards a light, ready for a ray query. The ray holds
its start, unit direction, `tmin` and `tmax`, the greatest distance a hit may be at. `ChooseShadowedLights` says, when
only `budget` shadow rays can be afforded at a point, which lights get them.

```
ShadowRay r = MakeShadowRay({65536.0f, 65536.0f, 65536.0f}, {0.0f, 0.0f, 1.0f}, {65536.0f, 65536.0f, 65546.0f});
// r.origin (65536, 65536, 65538); r.direction (0, 0, 1); r.tmin 0; r.tmax 8 x (1 - 1e-4), 7.9992
ShadowRay s = MakeShadowRay({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -10.0f});
// s.origin (0, 0, -1/65536): the light is behind, so n is turned round; s.direction (0, 0, -1)
std::vector<LightCandidate> lights{{{1, 0, 0}, 1.0f}, {{5, 0, 0}, 10.0f}, {{0, 1, 0}, 4.0f}};
std::vector<uint32_t> chosen = ChooseShadowedLights(lights, {0, 0, 0}, 2);
// scores 1 / 1 = 1, 10 / 25 = 0.4, 4 / 1 = 4; chosen: 2, 0
```

At 65,536 the offset lifts the start by 2, so the light, 10 above `p`, is 8 above the start: the direction and
distance are taken from the start. A two-sided [[surface]], a leaf or a sheet, can be lit from behind, as in `s`.

@figure ray

@figure lights

**The contract.** `MakeShadowRay` turns `n` round when its dot product with `light - p` is below 0, starts at
`OffsetRayOrigin(p, n)`, points at the light from there, and has `tmin` 0 and `tmax` that distance times
`(1.0f - 1e-4f)`. `ChooseShadowedLights` scores each light its intensity over its squared distance to the point,
`+infinity` at a distance of 0, and returns the indices of the `budget` best, largest score first, equal scores in
index order.

`tmax` stops just short of the light, so a bulb or an emissive [[quad]] at the light is not counted as something
in the way. More cases:

| The call | The result | Why |
|---|---|---|
| a light 6 across and 10 up from `r`'s point | direction (0.6, 0, 0.8), `tmax` 10 × (1 - 1e-4) | from the start: 6 across, 8 up |
| a light at (10, 0, 0), in `s`'s [[surface]] plane | start (0, 0, 1/65536), above | a dot product of exactly 0 is not behind |
| a light at the offset start itself | direction `n`, `tmax` 0 | no direction to the light, and no division by 0 |
| intensity 0 at the point and 100 at 5, budget 1 | 1 | a squared distance of 0 scores `+infinity` |
| three lights of intensity 4, all 2 away, budget 2 | 0, 1 | equal scores in index order |
| lights at 3 and 1, budget 8 | 1, 0 | all of them, largest first |
| any lights, budget 0 | nothing | shadows switched off |

@byhand
Q: A version takes the direction and the distance from `p`, not from the start. What is `r.tmax`, and where does the ray end?
A: 10 × (1 - 1e-4), 9.999. From the start at 65,538 it reaches about 65,548, 2 past the light: a bulb at the light would shadow its own light. The test "The direction and the distance are taken from the offset origin" fails.
Q: The light of intensity 0 at the point, scored as intensity over squared distance. What score does it get?
A: 0 / 0, a NaN. A NaN compares false with everything, so it has no place in an order. Scored `+infinity` it comes first.

**Also required.** Equal scores keep their index order on every platform: `std::stable_sort` keeps equal elements in
the order they came, `std::sort` promises no order for them. {os|With MSVC's `std::sort` forty equal lights still come
out in index order, but forty lights of two scores do not|With GCC's `std::sort` neither forty equal lights nor forty
lights of two scores come out in index order} (`renders/cpu.out`, part 8). The test "Equal contributions
go to the lower index" checks both (`renders/mutations.out`, "lights: unstable sort").

**Write** `MakeShadowRay` and `ChooseShadowedLights`.

@details Need a reminder? std::stable_sort with a comparison
`std::stable_sort(v.begin(), v.end(), less)` sorts `v` so that `less(a, b)` puts `a` before `b`, and keeps elements
neither of which goes first in their old order. `less` can be a lambda, `[](const auto& a, const auto& b) { ... }`,
returning true when `a` must go first. It is in `<algorithm>`.
@end

@nudge
Which of `MakeShadowRay`'s numbers must be worked out after the offset, and why not before?

@nudge
What do you sort, so that once sorted you still know each score's light?

@mine

@seen All 17: the rays, the lights, and 64 rays traced on the GPU from one float step under a floor at 65,536.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 129
TestEngine.bat 129 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
Near the origin, the offset is a small fixed amount | near zero
Far away, the offset is float steps: 256 per unit of the normal | far away
A negative coordinate [[moves]] the way the normal points | the sign
The offset point is on the normal's side, at every magnitude | every magnitude
Rays from the offset origin never hit their own triangle | Step 2's rays
The offset's lift grows with the coordinate | the lift
Steps that cross a power of two lift further | across a power
The largest magnitude keeps the lift under the contact distance | how far
A shadow ray points at the light and stops just short of it | the ray
The direction and the distance are taken from the offset origin | from the start
A light behind the [[surface]] gets its origin on the light's side | lit from behind
The shadowed lights are those that contribute most | the lights
Equal contributions go to the lower index | ties
A budget larger than the lights shadows them all, largest first | a large budget
A budget of zero shadows nothing | no budget
A light at the point itself counts as the largest, without dividing by zero | at the point
Shadow rays made at 65,536 find the occluder above, and not the floor they start on | traced

**Done when** all 17 pass, and `TestEngine.bat 129 upto` passes too. On the course's GPU it ends with
`1216 of 1216 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that
lavapipe cannot run. The last test traces 64 of your rays by ray query on the GPU, after checking
each on the CPU: every number finite, `tmin` at least 0 and no larger than `tmax`. It needs a GPU with ray queries;
on another GPU it is skipped, and says why.

**What the tests do not pin**: the steps added as `uint32_t` (Step 8) and the stop at 1e30 (Step 9).

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 34 small changes to the [[reference]] engine's code for this lesson, each breaking one rule
of Steps 8 to 10, and `renders/mutations.out` says which test caught each. Here, with this lesson's 17 tests and the 4
of `TestCraft.cpp`, they caught 32. The other 2 pass every test: they are the two rules above.
@end

@box At work
Large worlds keep positions in double, or in a coarse cell and a float within it, and render relative to the camera, so
what the GPU sees stays near the origin. The offset is then the guard against the rounding that is
left, and its lift is checked against the world's contact distances. When a scene has many more lights than rays, the
choice is made per pixel or per tile. A choice that changes from frame to frame while nothing [[moves]] makes the
shadows flicker. One made, as here, from the lights and the point alone, ties broken by index, gives the same lights
every frame.
@end

# Where this shows up next

- [Lesson 130](lesson:130) is traced reflections.
