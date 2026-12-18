lesson: 129
title: Traced shadow integration
emoji: 🌒
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 128, about ten minutes. A colleague's barrier plan lets the second build start while the first
frame's fragment queries may still be reading the top level. Before you open a hint, say which stages the barrier before
a rebuild must wait for.

@fixit 128a

# Before you start

@outcome
Shadow rays that work at any distance from the origin: a ray **origin offset** off the [[surface]] by a number of float
steps, Wächter and Binder's method; the **lift** that offset costs, and how far a scene may reach before the lift
swallows the shadow of something just above a [[surface]]; a shadow ray towards a light, from the light's side of the
[[surface]]; and which lights get a ray when there are more than the budget. Measured first: on the CPU, how often a ray hits its own triangle again; on the
course's GPU, Lesson 126's floor and arrow at 1,024, 16,384 and 65,536, from the hit point and from the offset origin,
and relative to the camera. Then `ShadowRays.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Floats are further apart the larger they are {background}

A float has 24 bits of precision, so between one power of two and the next there are always 2²³ floats, whatever the
power. Between 1,024 and 2,048 they are 0.000122 apart; between 16,384 and 32,768, 0.002; from 65,536, 0.0078
(`renders/cpu129.cpp`, its output in `renders/cpu.out`):

@terminal renders/cpu.out 1-5

@figure spacing

Every position a shader computes is rounded to one of these. To which one is not promised: the Vulkan specification
(1.4.357, its SPIR-V environment appendix, "Correctly Rounded") gives a shader's sums, differences and products "rounded
so as to be representable in floating-point", and to the nearest float only when the shader declares the execution mode
RoundingModeRTE, which this lesson's shader does not. A GPU may also rearrange the arithmetic. The CPU program of this
step and the next rounds to the nearest (`renders/cpu.out`, part 5, says so).

Near the origin that rounding is far smaller than anything in the scene. At 16,384 one step is about twice the 0.001
that Lesson 125's shadow rays and Lesson 126's occlusion rays used as their `tmin`, and rounding to the nearest [[moves]]
a coordinate by up to half a step: as much as that `tmin`.

## Step 2 · Measured on the CPU: rays that hit their own triangle {background}

A shadow ray starts at the point the camera's ray hit: a point computed in float, from the ray's origin, direction and
distance, or from a triangle's corners. Rounded, it can lie a little behind the [[surface]] it was computed on, and a ray
leaving from there meets the [[surface]] again, a little way along. If that is further than `tmin`, the point shadows
itself.

@figure selfhit

Measured with a ray-triangle test in plain float: 20,000 random triangles about 1 across at each magnitude, each
somewhere between half and one and a half times the magnitude on every axis, a random point on each, and a ray leaving
the [[surface]], from that point with `tmin` 0.001, and from `OffsetRayOrigin` with `tmin` 0. Rays within about 3
degrees of the [[surface]], a dot product with the normal under 0.05, were left out: a grazing ray is another problem.
The `OffsetRayOrigin` is the course's answer to Step 8 (`renders/cpu129.cpp` is built with `ShadowRays.cpp`); built
with yours, the program should print the same:

@terminal renders/cpu.out 6-11

At 1,024, 43 rays of 20,000 found their own triangle; at 16,384 a fifth of them, at 65,536 two fifths. From the offset
origin, none of these rays at any magnitude.

## Step 3 · The offset: a number of float steps {background}

Wächter and Binder, "A Fast and Robust Method for Avoiding Self-Intersection" (Ray Tracing Gems, 2019, chapter 6), move
the origin along the [[surface]]'s normal by a number of float **steps** rather than by a distance, so the move grows with
the coordinate as the rounding does. A float's 32 bits, read as an integer and increased by one, are the next float away
from zero, for a positive and a negative float alike. So each coordinate [[moves]] by `int(256 × n)` steps, taken from the
bits, with the sign flipped for a negative coordinate so that the move goes the way the normal points.

@figure offset

Near zero the steps are tiny, and 256 of them move almost nothing; under 1/32 the coordinate [[moves]] by `n / 65536`
instead. The chapter's constants are `origin()` 1/32, `float_scale()` 1/65536 and `int_scale()` 256; it says they "were
chosen according to Figure 6-7", its measurements, and "include a small margin of safety". The framework keeps them as
`kOffsetOrigin`, `kOffsetFloatScale` and `kOffsetIntScale`. From the offset origin the ray starts with `tmin` 0.

## Step 4 · Measured on the GPU: the scene far from the origin {background}

Lesson 126's floor, a square 2.6 wide at z -0.6, and its arrow, scaled by 2 and 0.1 above the floor; a light at (-4,
0.3, 0.1), about ten degrees above the floor's centre, so the arrow casts a long shadow; a compute shader with ray
queries (`renders/shaders/shadows.comp`), a camera ray, then one shadow ray. The whole scene then [[moved]] to 1,024,
16,384 and 65,536 on every axis, its positions computed in double and handed to the GPU as floats
(`renders/measure129.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-26

@image 129-right.png,129-huge-tmin.png Left: at the origin. Right: at 65,536, from the hit point with tmin 0.001.

At the origin both rays gave the same frame: 727 floor pixels in shadow. From the hit point with `tmin` 0.001, the
frame at 1,024 was the same; at 16,384 two pixels differed, one of them a floor pixel newly in shadow; at 65,536 every
pixel of the floor was in shadow, 0 lit. The validation layer (1.4.357, its core checks; GPU-assisted validation off)
reported no error in any of the nine cases, the "layer: nothing" lines: the program's messenger listens for errors only,
and returns `VK_FALSE`. Every ray was a valid ray, as the shader makes them: finite, `tmin` 0.001 or 0, `tmax` above it.
The shadow was wrong; the ray was not.

The course's GPU here is Mesa's software GPU, lavapipe (llvmpipe; Vulkan 1.4.318). A hardware GPU runs its
ray-triangle tests in its own way, and none was measured here: its pixel counts may differ from these.

The offset origin never shadowed its own [[surface]], but it cost the shadow. At 1,024 the floor's coordinate is 1,023.4,
and 256 steps there are 0.0156: the origin started that much above the floor, and the shadow [[moved]] towards the light,
on the left: 73 pixels gained at its left end, in columns 78 to 81, and 132 lost from its edges further right, in
columns 82 to 118.

@image 129-right.png,129-near-offset.png Left: at the origin. Right: at 1,024 from the offset origin, the shadow a little to the left and thinner.

At 16,384 the floor is at 16,383.4, where 256 steps are 0.25: every origin started above the arrow, 0.1 up, and the
shadow was gone. At 65,536 the floor is at 65,535.4, and its 256 steps cross 65,536 into steps twice as wide: a lift of
about 1.4, and no shadow either.

@image 129-far-offset.png At 16,384 from the offset origin: no shadow at all.

## Step 5 · The lift, and relative to the camera {background}

How far the offset [[moves]] a coordinate is its **lift**, and anything nearer the [[surface]] than the lift no longer shadows
it. 256 steps are 256 times the spacing, unless they cross a power of two on the way, where the steps double. The
table is `OffsetLift` and `LargestMagnitudeFor` as the course's answer to Step 9 prints them (`renders/cpu129.cpp`);
yours should print the same:

@terminal renders/cpu.out 12-27

@figure lift

So the largest power of two under which every coordinate lifts less than a gap is how far a scene may reach, if an
occluder that gap above a [[surface]] must still shadow it: 2,048 for a gap of 0.1. Not 4,096: just under 4,096, at
4,095.99, the 256 steps cross into steps twice as wide, and the lift is 0.115.

Beyond that, the coordinates the GPU sees must be kept small: every position is kept in double on the CPU, and the
camera's position is subtracted from each before it is made a float, so the camera is the origin and what it sees is
near it. The same run's ninth case, under the same layer and the same messenger:

@terminal renders/make.out 27-29

@image 129-relative.png At 65,536, relative to the camera, from the offset origin: the frame at the origin, pixel for pixel.

## Step 6 · What the framework decides {background}

- **The origin**: `OffsetRayOrigin(p, n)`, each coordinate by Step 3's rule, the chapter's constants.
- **The lift**: `OffsetLift(magnitude)`, for a normal component of 1, away from zero: `kOffsetFloatScale` under 1/32,
  otherwise the float 256 steps up less the magnitude, counted across a power of two. `LargestMagnitudeFor(gap)`: the
  largest power of two under which every magnitude lifts less than the gap, at most 2¹⁰⁰ (it stops doubling at 1e30,
  a chosen cap); zero if `kOffsetFloatScale` is not under the gap.
- **The shadow ray**: `MakeShadowRay(p, n, light)`. The normal is flipped if the light is behind the [[surface]], so the
  origin goes to the light's side. The direction and the distance are taken from the offset origin to the light; `tmin`
  0; `tmax` the distance times (1 - 1e-4), so geometry at the light itself, a bulb or an emissive [[quad]], does not shadow
  it.
- **The lights**: `ChooseShadowedLights(lights, point, budget)`. Each light scores its intensity over its distance
  squared, a light at the point itself the most; the budget's worth with the largest scores, largest first, equal ones in
  index order.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/ShadowRays.cpp` (new) | the offset; the lift; the shadow ray and the lights | 8 to 10 |

`frg/include/RayTracing/ShadowRays.hpp` is given, with `Vec3`, the three constants, `ShadowRay`, `LightCandidate` and
what each function returns, all in the RayTracing module's namespace, `FRG::RayTracing`. Run `TestEngine.bat 129` (Linux: `./TestEngine.sh 129`) before writing
anything. No test passes; 17 wait:

@terminal sim/step-0.txt 3-40

# Part 3 · Build it

## Step 8 · The offset {think} `Vec3 OffsetRayOrigin(Vec3 p, Vec3 n) noexcept;`

@job
Given a point `p` on a [[surface]] and the [[surface]]'s unit normal `n`, return the point a shadow ray should start
from: `p` [[moved]] off the [[surface]], the way `n` points, by Wächter and Binder's rule (Step 3), so that no rounding
leaves it behind the [[surface]] at any distance from the origin. Each coordinate is [[moved]] on its own. Nothing can
fail: the header declares it `noexcept`. It goes in the new `ShadowRays.cpp`, the first function of this lesson.

@idea
1. **The rounding grows, so the [[move]] must grow.** Every position a shader computes is rounded to a float, and
   floats are further apart the larger they are (Step 1): 0.000122 apart at 1,024, 0.0078 at 65,536. A fixed
   distance such as a `tmin` of 0.001 clears the rounding at one magnitude and not at another: at 16,384 a fifth of
   Step 2's rays hit their own triangle. So the [[move]] is counted in floats, not in world units.
2. **How many floats: 256 for each unit of the normal.** For each coordinate, the number of steps is `kOffsetIntScale`
   (256) times the normal's component on that axis, made a whole number by converting it to `int32_t`. That conversion
   truncates: a component of 0.6 gives 153.6, so 153 steps, not the 154 that rounding would give. A component of 0
   gives 0 steps, and the coordinate stays where it is.
3. **The float's bits count the floats.** A float's 32 bits, read as an integer, plus one, are the next float further
   from zero, for a positive and a negative float alike. So adding the steps to a coordinate's bits [[moves]] it that many
   floats, whatever its size. `std::bit_cast` (C++20) reads the bits as a `uint32_t`, and turns them back, without the
   undefined behaviour of a pointer cast. Unsigned, because the sum must be free to wrap round. The bits of `-0.0f`,
   which is what 0 times a negative number gives, are the smallest `int32_t` there is; 256 less than that does not fit
   an `int32_t`, and a signed sum that does not fit is undefined behaviour, where an unsigned one wraps
   (`renders/ub129.cpp`, `renders/ub.out`). So the steps, a signed count, are converted to `uint32_t` before they are
   added.
4. **A negative coordinate: subtract.** "Further from zero" is downwards for a negative coordinate, the opposite of a
   normal that points up. So the steps are added to a positive coordinate's bits and subtracted from a negative one's:
   then the [[move]] goes the way the normal points in both cases.
5. **Near zero: a fixed amount instead.** Under `kOffsetOrigin` (1/32), floats are so close together that 256 of them
   [[move]] almost nothing, while the point's error comes from the larger numbers it was computed from. There the
   coordinate gets `kOffsetFloatScale` (1/65536) times the normal's component, added as an ordinary number. The figure
   shows the two cases: near zero, and from 1/32.
6. **Only the origin.** The function returns the [[moved]] point, nothing else. The ray that starts there needs no
   `tmin` of its own: Step 10 gives it 0.

@figure offset

@plan
1. Create `frg/src/RayTracing/ShadowRays.cpp`. Start it with the module's `Pch.hpp`, then `RayTracing/ShadowRays.hpp`,
   and put every function of this lesson inside the namespace `FRG::RayTracing`. The file uses no other module, so it
   needs no using-namespace line.
2. `OffsetRayOrigin`: make a result point, then do items 3 to 5 of this list for each coordinate, by its index from `0`
   to `2`.
3. Work out the number of steps: `kOffsetIntScale` times the normal's component at that index, converted to `int32_t`.
4. Work out the stepped float: the coordinate's bits as a `uint32_t` (`std::bit_cast`), plus the steps when the
   coordinate is not below `0.0f`, or plus the steps negated when it is, the steps converted to `uint32_t` in both
   cases; the sum turned back into a float with `std::bit_cast`.
5. If the coordinate's magnitude (`std::fabs`) is under `kOffsetOrigin`, the result's coordinate is the coordinate plus
   `kOffsetFloatScale` times the normal's component; otherwise it is the stepped float.
6. Return the result point.

@rules
each coordinate is [[moved]] by the same rule, on its own | the header: "Each coordinate [[moves]] by int(kOffsetIntScale x n) steps", its own component of the normal. The test "Far away, the offset is float steps" [[moves]] (16,384, 100, 65,536) along (0, 0, 1) and expects 16,384 and 100 back unchanged. Stepping every axis by the third component is caught (`renders/mutations.out`, "offset: z's steps on every axis").
a coordinate whose magnitude is under `kOffsetOrigin` (1/32) [[moves]] by `kOffsetFloatScale × n` (1/65536 for each unit of the normal), added as a number | the header: "where its magnitude is under kOffsetOrigin, by kOffsetFloatScale x n". Near zero the error is not the point's own: it comes from the larger numbers the point was computed from. The chapter: "The floating-point exponent of the ray direction components will differ greatly from the exponents of the components of the intersection point; therefore, offsetting using the fixed integer ε is not a viable option". The test expects 0.01 to become `0.01f + kOffsetFloatScale`. The two cases swapped, the normal left out of the fixed amount, and float steps everywhere are each caught ("offset: branches swapped", "offset: near branch without n", "offset: always steps").
"under" is strict: at exactly 1/32 (and -1/32) the steps are used | the header's "under". The test checks both, expecting 256 steps from each. The fixed amount at 1/32 itself is caught ("offset: at kOffsetOrigin still fixed").
elsewhere the coordinate [[moves]] by `int32_t(kOffsetIntScale × n)` steps of its bits: added for a positive coordinate, subtracted for a negative one | the header: "int(kOffsetIntScale x n) steps of its float's bit pattern, which is away from zero when n points away from zero". From the point with `tmin` 0.001, a fifth of Step 2's rays at 16,384 hit their own triangle; from 256 steps along the normal, none. The test expects -16,384 with a normal of +1 to [[move]] up, to the float whose bits are its bits less 256, nearer zero. The conversion truncates: the test's 0.6 at 1,000 expects 153 steps, where rounding would give 154. The sign ignored, 128 steps, and rounding are each caught ("offset: sign of the coordinate ignored", "offset: 128 steps", "offset: rounded").
the steps are added to the bits as `uint32_t`, never as `int32_t` | The bits of `-0.0f` less 256 do not fit an `int32_t`: undefined behaviour in a signed sum, a defined wrap in an unsigned one. Built with `-fsanitize=undefined`, which stops a program at any undefined behaviour, `renders/ub129.cpp` asks for the offset of `-0.0f` along a normal of -1, and of a NaN, and runs to its last line (`renders/ub.out`). No test can check this: wherever the signed sum fits, both sums give the same float, and where it does not, the signed one promises no result to compare. The signed sum passes every test ("offset: the sum as int32_t (passes)"): checked only by reading it.

@checks

@hint
`std::bit_cast<uint32_t>(x)` gives a float's 32 bits as an unsigned integer, and `std::bit_cast<float>(i)` turns them back
(`<bit>`, C++20). `std::fabs` gives the magnitude. A `Vec3` is a `std::array<float, 3>`, indexed `p[k]`. Work out the
number of steps once per coordinate, then choose between the two results.

@pseudo
for each coordinate k of 0, 1, 2:
    steps = int32(kOffsetIntScale * n[k])    (truncated: 153.6 -> 153)
    bits = p[k]'s 32 bits, as a uint32
    stepped = the float whose bits are bits + uint32(steps),
              or bits + uint32(-steps) when p[k] < 0
    if |p[k]| < kOffsetOrigin:
        r[k] = p[k] + kOffsetFloatScale * n[k]
    else:
        r[k] = stepped
return r

@mine

@seen

## Step 9 · The lift {think} `float OffsetLift(float magnitude) noexcept;   float LargestMagnitudeFor(float gap) noexcept;`

@job
`OffsetLift` says how far Step 8's offset [[moves]] one coordinate of a given magnitude, for a normal component of 1, in
world units: anything nearer the [[surface]] than that no longer shadows it (Step 5). `LargestMagnitudeFor` turns that
round: given a gap, the smallest distance at which an occluder must still cast a shadow, it returns how far from the
origin a scene may reach, as a power of two, before its coordinates must be taken relative to the camera; 0 if no
magnitude will do. Neither can fail: the header declares both `noexcept`.

@idea
1. **The lift is the offset, measured.** Do what Step 8 does to a coordinate, for a normal component of 1, and subtract
   where it started. A negative coordinate [[moved]] away from zero goes the same distance as a positive one, so the
   lift starts from the magnitude's absolute value.
2. **Near zero, the fixed amount.** Under `kOffsetOrigin`, Step 8 adds `kOffsetFloatScale` times 1: that is the lift.
3. **Count the steps through the bits.** From `kOffsetOrigin` on, add 256 to the magnitude's bits, as Step 8 does, turn
   them back into a float, and subtract the magnitude. Not 256 times the spacing at the magnitude: where the 256 steps
   cross a power of two, the rest of them are twice as wide. At 4,095.99 the lift is 0.115, where 256 times the spacing
   says 0.0625 (Step 5). The bits count each step wherever it lands.
4. **Under a power of two, the worst is just under it.** From 1/32 up, the lift only grows, rising steeply over the
   last 256 floats under each power of two (the figure). So among the magnitudes from 1/32 up to a power of two, the
   one just under the power lifts the most: `std::nextafter` towards 0 gives that float. One call of `OffsetLift` there
   answers for every magnitude from 1/32 up to it. Not for the magnitudes under 1/32: they lift `kOffsetFloatScale`,
   1.53e-5: more than the lift at 1/32 itself, 9.5e-7, and more than the lift just under 1/16, 1/8, 1/4 and 1/2, the
   last 1.523e-5 (`renders/cpu.out`, part 5). Station 5 checks that one amount.
5. **Refuse a gap no magnitude keeps.** Every range under a power of two holds the magnitudes under 1/32, and they lift
   exactly `kOffsetFloatScale`. So if `kOffsetFloatScale` is not under the gap, no power of two will do: return 0. Asked as "is it under the gap?" and then negated, a NaN gap is refused too, because
   every comparison with a NaN is false. Asked as "is the gap at most `kOffsetFloatScale`?", a NaN would slip past.
6. **Double while it still holds.** Start at `kOffsetOrigin`, and double the power for as long as the lift just under
   the next power is under the gap. Stop doubling once the power reaches 1e30, as the header promises, so the answer is
   at most 2^100. That is a chosen cap, not a guard: without it
   the loop stops by itself at 2^127, where twice the power is infinity, the float just under it is the largest float,
   and the lift there is NaN, so the comparison is false. For a gap of 1e30 it would return 2^114 (`renders/cpu.out`,
   part 6).

@figure lift

@plan
1. `OffsetLift`: take the magnitude's absolute value with `std::fabs`.
2. If that is under `kOffsetOrigin`, return `kOffsetFloatScale`.
3. Otherwise: its bits as a `uint32_t` with `std::bit_cast`, plus `kOffsetIntScale` converted to `uint32_t`, turned
   back into a float; return that float less the absolute value.
4. `LargestMagnitudeFor`: ask whether `kOffsetFloatScale` is under the gap; if not, return `0.0f`.
5. Start a power of two at `kOffsetOrigin`.
6. While the power is under `1e30f` and `OffsetLift()` of the float just under twice the power (`std::nextafter()`
   towards `0.0f`) is under the gap, double the power.
7. Return the power.

@rules
`OffsetLift` takes the magnitude's absolute value | the header: the lift is how far a coordinate [[moves]] "away from zero", the same distance for a negative coordinate. The test expects 0.5 for -16,384 as for 16,384. The sign kept is caught (`renders/mutations.out`, "lift: sign kept").
under `kOffsetOrigin` it is `kOffsetFloatScale`; from `kOffsetOrigin` on, the float whose bits are the magnitude's plus `uint32_t(kOffsetIntScale)`, less the magnitude | the header: "kOffsetFloatScale under kOffsetOrigin; otherwise the distance of 256 float steps up from the magnitude". The tests expect 0.03125 at 1,024, 0.25 at 16,383.4, 0.5 at 16,384, 2 at 65,536, `kOffsetFloatScale` at 0.01, and at 1/32 itself 256 steps of 2^-28, not 1/65536. A lift of 0 near the origin, and the fixed amount at 1/32 itself, are each caught ("lift: zero near the origin", "lift: at kOffsetOrigin still fixed").
the steps are counted from the bits, never as 256 times the spacing | the header: the lift "grows where the steps cross a power of two: ... 0.115 at 4,095.99". At the float just under 4,096 it is 511/4,096, about 0.1248, which the test expects, with 0.0625 at 2,048. 256 times the spacing is caught ("lift: 256 times the spacing").
`LargestMagnitudeFor` returns 0 when `kOffsetFloatScale` is not under the gap, a NaN gap among them | the header: "Zero if kOffsetFloatScale is not under the gap, a NaN gap among them". The tests expect 0 for 1e-6 and for a NaN. No zero test at all, and a zero test that lets a NaN through, are each caught ("largest: no zero for a tiny gap", "largest: a NaN gap not refused").
otherwise it is the largest power of two, from `kOffsetOrigin` up, under which every magnitude lifts less than the gap, tried just under each power | the header: "The largest power of two P such that every coordinate of magnitude under P lifts less than gap". 2,048 for a gap of 0.1: Step 4 showed at 16,384 a lift of 0.25 putting every origin above an arrow 0.1 over the floor, and the shadow gone. The tests expect 2,048 for 0.1, 16,384 for 0.5 and 65,536 for 2, and, for the gaps 0.01, 0.1, 0.3 and 1, a lift under the gap just under the answer and not under it just under twice the answer. Trying the lift at the power itself, not just under it, is caught ("largest: lift at the power, not under it"). The start at `kOffsetOrigin` changes the answer only for gaps between 1/65536 and about 0.00003: the test asks for a gap of 0.00002 and expects 0.5, where a start at 1 says 1. A start at 1 is caught ("largest: starts at 1").
"under the gap" is strict | the header's "less than gap": a lift equal to the gap no longer keeps an occluder at that gap. The test asks for a gap of exactly 511/4,096, the lift just under 4,096, and expects 2,048. A lift equal to the gap allowed is caught ("largest: equal to the gap allowed").
the doubling stops once the power reaches 1e30, so the answer is at most 2^100 | the header's promise: "at most 2^100, where the doubling stops". A chosen cap: without it the loop stops by itself at 2^127, where twice the power is infinity (`renders/cpu.out`, part 6). No test asks for a gap that large, and the loop without its stop passes every test ("largest: no stop at 1e30 (passes)"): checked only by reading it.

@checks

@hint
`std::nextafter(x, 0.0f)` is the float just under `x`, towards zero. The bit trick is Step 8's: `std::bit_cast` to
`uint32_t`, add, and back. The trap is the zero test: written as `gap <= kOffsetFloatScale`, a NaN gap slips past it,
and the loop, whose comparison with a NaN is false at once, returns 1/32; written as `!(kOffsetFloatScale < gap)`,
it returns 0.

@pseudo
OffsetLift(magnitude):
    m = |magnitude|
    if m < kOffsetOrigin: return kOffsetFloatScale
    up = the float whose bits are m's bits + uint32(kOffsetIntScale)
    return up - m

LargestMagnitudeFor(gap):
    if not (kOffsetFloatScale < gap): return 0          (a NaN too)
    p = kOffsetOrigin
    while p < 1e30 and OffsetLift(the float just under 2p) < gap:
        p = 2p
    return p

@mine

@seen

## Step 10 · The shadow ray, and the lights {think} `ShadowRay MakeShadowRay(Vec3 p, Vec3 n, Vec3 light) noexcept;   std::vector<uint32_t> ChooseShadowedLights(const std::vector<LightCandidate>& lights, Vec3 point, uint32_t budget);`

@job
`MakeShadowRay` makes the ray from a point `p` on a [[surface]] with unit normal `n` towards a light: its origin, its
unit direction, its `tmin` and its `tmax`, ready for a ray query. `ChooseShadowedLights` answers, when only `budget`
shadow rays can be afforded at a point, which lights get them: their indices, the lights that matter most at that
point first. Neither can fail; the header declares `MakeShadowRay` `noexcept`.

@idea
1. **The light's side first.** The ray must start on the side of the [[surface]] the light is on: a two-sided
   [[surface]], a leaf or a sheet, can be lit from behind. The dot product of the normal with the way to the light
   (`light − p`) says which side the light is on: below 0, it is behind, and the normal is turned round. Exactly 0 is a
   light in the [[surface]]'s plane, not behind it.
2. **The origin: Step 8's offset.** `OffsetRayOrigin` (Step 8) gives `p` [[moved]] off the [[surface]] along that
   normal: the point the ray starts from.
3. **Direction and distance from the origin, not from `p`.** The offset [[moved]] the origin: by 2 at 65,536. A light 10
   above `p` is 8 above the origin, and a ray 10 long from there would reach 2 past the light. So the way to the light is
   taken again, from the origin; its length (`std::sqrt`) is the distance, and the way divided by it the unit
   direction. This is the trap of the step.
4. **A light at the origin itself.** There the distance is 0: there is no direction to the light, and dividing by 0
   would give NaNs, which a ray query must never be given. The normal is the direction, and the ray is 0 long.
5. **From `tmin` 0 to just short of the light.** `tmin` is 0: the offset already cleared the [[surface]]. `tmax` is the
   distance times (1 − 1e-4), so that geometry at the light itself, a bulb or an emissive [[quad]], is not counted as
   something between the point and the light.
6. **The lights: a score each.** What a light gives a point falls with the square of its distance: intensity over
   distance squared. A light at the point itself, distance squared 0, scores `+infinity` whatever its intensity: no
   division by 0, and no NaN from 0 over 0.
7. **Rank them, stably, and keep the budget.** Pairs of score and index, sorted largest score first by
   `std::stable_sort`, which keeps equal scores in their order, so equal lights go in index order on every platform:
   `std::sort` may order them however its algorithm happens to. The first `budget` indices are the answer, or all of
   them when there are fewer lights. The figures are the two cases of the ray, and the three lights of the test "The
   shadowed lights are those that contribute most", scored as Step 6 says.

@figure ray

@figure lights

@plan
1. `MakeShadowRay`: work out the way from the point to the light, the light less the point. If its dot product with
   the normal is below `0.0f`, negate the normal.
2. Make a `ShadowRay`. Its origin is `OffsetRayOrigin()` of the point and that normal.
3. Work out the way from the origin to the light, and its length with `std::sqrt`.
4. If the length is above `0.0f`, the direction is the way divided by its length; otherwise it is the normal.
5. Set the ray's `tmin` to `0.0f`, and its `tmax` to the length times one less a ten-thousandth (`1.0f` less
   `0.0001f`), worked out in float.
6. Return the ray.
7. `ChooseShadowedLights`: make an empty list of pairs, each a score and a light's index (a `std::pair` of a `float`
   and a `uint32_t`).
8. For each light, by index: work out its squared distance to the point. Its score is its intensity divided by that
   when it is above `0.0f`, and infinity (`std::numeric_limits`) otherwise. Add the score and the index to the list.
9. Sort the list with `std::stable_sort`, a pair going first when its score is the larger.
10. Return the indices of the first pairs of the list, as many as the budget, or all of them when there are fewer.

@rules
== The ray
the normal is negated when it points away from the light, its dot product with `light − p` below 0; a light in the [[surface]]'s plane, a dot product of exactly 0, is not behind it | the header: "its origin offset to the light's side of the [[surface]] (the normal flipped when the light is behind it)". Offset the other way, the origin is on the wrong side and the ray meets the [[surface]] at once. The test lights a [[surface]] from behind and expects the origin below it and the direction down; a light in the plane, and the origin above. Never flipping, and flipping for a light in the plane, are each caught (`renders/mutations.out`, "ray: never flipped", "ray: flipped for a light in the plane").
the origin is `OffsetRayOrigin(p, n)`, with that normal | the header: "its origin offset". The test expects the origin at 65,538 for a point at 65,536, and the traced test expects no ray to meet the floor it starts on. The point itself as the origin is caught ("ray: origin not offset").
the direction is from the origin to the light, normalised, and the distance its length | the header: "its direction, from that origin to the light, normalised". The test expects, at 65,536, the direction's z exactly 1 and a `tmax` of 8 times (1 − 1e-4), and, for a light 6 across and 10 up from `p`, the direction (0.6, 0, 0.8) of 6 across and 8 up from the origin. The direction from `p`, the direction from `p` with the distance from the origin, and a direction not normalised are each caught ("ray: direction from p", "ray: direction from p, distance from the origin", "ray: direction not normalised").
a light at the origin itself gives the normal as the direction and a `tmax` of 0 | the header: "or the normal if the light is at the origin". A ray query's direction must not hold a NaN (VUID-RuntimeSpirv-OpRayQueryInitializeKHR-06351). The test puts the light exactly at the offset origin. Dividing by the distance anyway is caught ("ray: no normal at distance 0").
`tmin` is 0 | the header: "tmin 0"; the offset already [[moved]] the origin off the [[surface]] (Step 8). The test expects 0. A `tmin` of 0.001 is caught ("ray: tmin 0.001").
`tmax` is the distance times `(1.0f - 1e-4f)`, in float | the header: "tmax the distance times (1 - 1e-4), just short of the light, so geometry at the light itself does not count". The test compares it exactly with `8.0f * (1.0f - 1e-4f)` and `10.0f * (1.0f - 1e-4f)`. The whole distance is caught ("ray: tmax the whole distance").
== The lights
each light scores its intensity over its squared distance to the point | the header: "those with the largest intensity / distance squared". With three lights and two rays, the test expects intensity 4 at distance 1 and 1 at distance 1 (indices 2, 0), not 10 at distance 5 (score 0.4). The distance not squared is caught ("lights: distance not squared").
a squared distance of 0 scores `+infinity`, whatever the intensity | the header: "A light at the point itself counts as the largest, whatever its intensity". The test puts a light of intensity 0 at the point beside one of 100, and expects it alone for a budget of 1. A score of 0 there is caught ("lights: at the point scores 0").
largest score first, and equal scores in index order, on every platform | the header: "largest first, equal ones in index order". The test expects 0, 1 of three equal lights, and all forty of forty equal lights in index order. Smallest first is caught ("lights: smallest first"), and so is `std::sort` in place of `std::stable_sort`, on the course's machine ("lights: unstable sort").
the result is the first `budget` indices, or all of them when there are fewer lights | the header: "the indices of those with the largest" score, when "only budget rays can be afforded". A budget of 0 is an empty list, shadows switched off; a budget of 8 for two lights is both, largest first, as the tests expect. The budget ignored, and one index past it, are each caught ("lights: budget ignored", "lights: one past the budget").

@checks The last test traces 64 of your rays on the GPU, from one float step under a floor at 65,536. It first checks each ray on the CPU, every number finite, `tmin` at least 0 and no larger than `tmax`, and traces nothing if one is not. It needs a GPU with ray queries; elsewhere it is skipped, and says why.

@hint
`std::sqrt` gives the length. `std::numeric_limits<float>::infinity()` is the score for a light at the point. A
`std::vector` of `std::pair<float, uint32_t>`, score and index, sorted by `std::stable_sort` with a comparison that
puts the larger score first, gives the order. The trap is the direction: take it from the offset origin, not from `p`.

@pseudo
MakeShadowRay(p, n, light):
    if dot(n, light - p) < 0: n = -n                  (lit from behind)
    origin = OffsetRayOrigin(p, n)
    d = light - origin; distance = length of d
    direction = d / distance if distance > 0, else n
    return { origin, direction, tmin = 0,
             tmax = distance * (1.0f - 1e-4f) }

ChooseShadowedLights(lights, point, budget):
    scored = empty list of (score, index)
    for each light i:
        d2 = the squared distance from point to its position
        score = intensity / d2 if d2 > 0, else +infinity
        add (score, i)
    stable sort scored, the larger score first
    return the indices of the first min(budget, count) entries

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 129)
TestEngine.bat 129
REM this lesson and every one before it
TestEngine.bat 129 upto
```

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
The direction and the distance are taken from the offset origin | from the origin
A light behind the [[surface]] gets its origin on the light's side | lit from behind
The shadowed lights are those that contribute most | the lights
Equal contributions go to the lower index | ties
A budget larger than the lights shadows them all, largest first | a large budget
A budget of zero shadows nothing | no budget
A light at the point itself counts as the largest, without dividing by zero | at the point
Shadow rays made at 65,536 find the occluder above, and not the floor they start on | traced

**Done when** all 17 pass, and `TestEngine.bat 129 upto` passes too. The last traces your rays on the GPU, and needs a
GPU with ray queries; elsewhere it is skipped, and says why.

Of 34 small changes to the reference implementation's code for this lesson, 32 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). The two that passed are the two the rules say are checked only by
reading them: the steps added to the bits as an `int32_t` (Step 8), and where `LargestMagnitudeFor`'s doubling stops
(Step 9).

@box At work
Large worlds keep positions in double, or in a coarse cell and a float within it, and render relative to the camera, so
what the GPU sees stays near the origin; Step 5 measured why. The offset is then the guard against the rounding that is
left, and its lift is checked against the world's contact distances. When a scene has many more lights than rays, the
choice is made per pixel or per tile. A choice that changes from frame to frame while nothing [[moves]] makes the shadows
flicker; one made, as here, from the lights and the point alone, ties broken by index, gives the same lights every
frame.
@end

# Where this shows up next

- [Lesson 130](lesson:130) is traced reflections.
