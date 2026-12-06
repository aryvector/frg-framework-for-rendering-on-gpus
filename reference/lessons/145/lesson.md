lesson: 145
title: Reservoir storage
emoji: 🪣
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 144, about ten minutes. A colleague's Sobol points all lie on the left edge of the square, while
their y are right. Before you open a hint, say what `ReverseBits(1)` must be.

@fixit 144a

# Before you start

@outcome
The structure ReSTIR is built on: a **reservoir**, which watches a stream of candidates and keeps one, each in
proportion to its weight, in four numbers of memory; **resampled importance sampling** (RIS), which uses it to pick one
sample of many cheap ones and shade only that; and **combining** two reservoirs as if one had seen all their
candidates, which is how pixels and frames will share them. Measured first: RIS on the CPU, from 1 candidate (a plain
sample) to 32, and the framework's reservoir, written again in GLSL for this measurement, on the course's GPU, lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318), every pixel predicted on the CPU to within one step of 8-bit
colour, with four mistakes. Then
`Reservoir.cpp`, in four steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One of many, in four numbers {background}

A light picked in proportion to its power, a direction picked in proportion to how much it might bring: choosing one of
many by weight usually means storing them all, adding up the weights, and searching. A **reservoir** does it in one pass
and constant memory. Each candidate is **offered**: its weight is added to the running sum, and the newcomer replaces the
kept one with its weight over the sum so far.

@figure stream

Why that comes out fair: a candidate offered when the sum reaches `S_k` is kept then with `w / S_k`, and survives each
later offer when the newcomer is not kept, with the old sum over the new, `S_k / S_(k+1)`, and so on. The product
telescopes to `w / S`, its weight over the final sum, whenever it was offered.

The reservoir holds four numbers: the kept candidate, its target value (Step 2), the sum of the weights and the count
of candidates seen. A fifth, the contribution weight `W` (Step 2), is worked out from them at the end (Step 9).

## Step 2 · Resampled importance sampling {background}

Lesson 137 drew directions from a pdf that followed the integrand. When no such pdf can be drawn from, but a cheap
**target** `p_hat` that follows it roughly can be evaluated, RIS does the next best thing: draw `M` candidates from an
easy pdf `p`, offer each with weight `p_hat / p`, keep one, `y`, and weigh it with the **contribution weight**

```
W = (the sum of the weights) / (M x p_hat(y))
```

so that `f(y) x W` averages the integral of `f`, whatever `M` is, as long as `p_hat` is above 0 wherever `f` is: a
candidate whose target is 0 can never be kept.

@figure ris

The point is what each part costs. In a renderer `p_hat` is the light's contribution without its shadow ray; `f` is it
with one. Every candidate costs a little; only the kept one is shaded, one shadow ray however many candidates.

## Step 3 · Measured on the CPU: by the number of candidates {background}

The integral of `x^2` over [0, 1], 1/3, with candidates uniform on [0, 1) and target `x`; 1,000,000 estimates each, with
the framework's reservoir (`renders/measure145.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-8

Every count averaged 1/3. One plain sample spread by 0.2981, the exact `sqrt(1/5 - 1/9)`; 8 candidates by 0.1527, about
half of that, and 32 by 0.1273. The spread approaches 0.118 as the candidates grow: with endless candidates `y` follows `p_hat = x` exactly,
the estimate is `y / 2`, and that is how much `y / 2` spreads. A target closer to `f` would go lower.

## Step 4 · Combining two reservoirs {background}

A reservoir that has finished can itself be offered to another, as one candidate standing for all of its own. Its
weight is `p_hat(y) x W x M`: for the same pixel, `p_hat(y) x W x M` is the sum of the weights it saw (up to rounding),
so the combined sum is the sum of all the candidates. The count goes up by its `M`, not by 1. For another pixel the
combine is close, not exact: Lesson 148 measures where it is biased.

@figure combine

`p_hat` is always the receiving pixel's: a neighbour's sample is worth what it is worth here, not where it came from.
Measured, two reservoirs of 4 combined spread by 0.1525 where one of 8 spread by 0.1527: the same estimate. This is
what lets a pixel use its neighbours' candidates and last frame's, from Lesson 148 on.

## Step 5 · Measured on the GPU: four bands, four mistakes {background}

`renders/shaders/reservoir.comp`: the framework's reservoir, written again in GLSL for this measurement, run on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318) with validation layer 1.4.357; each pixel of a 256 by 128 image in four bands of 64
columns, drawing its numbers with Lesson 139's `PixelRng` in the same order as the C++, so the framework predicts every
pixel to within one step: A, one of four candidates of weights 1, 2, 3, 4, shown as `(kept + 0.5) / 4`; B, RIS with 8 candidates; C, one
plain sample; D, two reservoirs of 4 combined.

@terminal renders/make.out 9-21

@image 145-given.png Bands A to D, left to right: one of four kept; RIS of 8; one plain sample; 4 and 4 combined.

Band A kept each candidate 9.6%, 20.2%, 30.2% and 40.1% of the time, its weight's share; bands B and D spread by 0.1524
and 0.1505 against band C's 0.2963. One pixel of 32,768 came out a step from the CPU's prediction: (137, 124), in band
C, whose value times 255 is 254.500008 on the CPU, worked out in double, 0.000008 past the edge between 254 and 255.
The store to the 8-bit image multiplies by 255 in float, where the CPU's value gives exactly 254.5, a tie: Vulkan lets
that conversion return either neighbour (Vulkan-Docs 1.4.357, "Conversion From Floating-Point to Normalized
Fixed-Point"). The product `x` times `x` may also round either way (Step 6). Both are allowed; the shader's float was not read
back, so which one gave 254 was not measured. None came out further.

@terminal renders/make.out 22-53

| The change | What it shows |
|---|---|
| the weight added after the keep test | band A kept 0%, 0%, 33.2%, 66.8%; mean 0.7911 |
| W without M | band B 0.9651, eight times too bright; band D 0.9980, thirty-two times; both clipped |
| a combine without the other's M in its weight | band D 0.0840: a quarter of 1/3 |
| the combined count not summed | band D 0.8892: four times too bright, clipped |

- **The weight after the test**: the newcomer meets a sum without itself. Candidates 0 to 3 have weights 1 to 4.
  Candidate 0 meets a sum of 0 and is always kept; candidate 1 meets 1 and is kept whenever `u x 1 < 2`: always; so is candidate 2, `u x 3 < 3`. Only the last is a real choice.
- **W without M**: `W` is the sum over `M p_hat`, and without the `M` the estimate is `M` times too large: band B, 8
  times. In band D each reservoir of 4 is four times too heavy when combined, and the combined one is finalised without
  its 8: 32 times.
- **The other's M left out**: each reservoir offered weighs a quarter of the weights it saw, so the combined sum is a
  quarter of what it should be, and `W` with it.
- **The count not summed**: two combines count 2, not 8, and `W` is four times too large.

Validation layer 1.4.357 reported no error in any of the five runs, to `measure145.cpp`'s own messenger, which asks for
errors only, with the layer's default checks, and returns `VK_FALSE` (the layer reports and the call goes on);
synchronization validation was not turned on.

## Step 6 · What the framework decides {background}

- **Offering**: the weight added to the sum and the count up by one; then kept, sample and target, when `u x sum <
  weight`. A multiplication, not `u < weight / sum`. Vulkan lets a GPU's division be 2.5 units in the last place off
  (2.5 steps between neighbouring floats from the exact quotient), and requires a multiplication to be correctly
  rounded (the exact product, rounded to a neighbouring float). Which neighbour is the implementation's choice unless
  the shader declares `RoundingModeRTE` (round to nearest, ties to even, as the CPU does), and neither the test's shader
  nor `reservoir.comp` declares it. So the GPU's product is the CPU's or one step from it, its quotient up to 2.5 steps
  from the exact one: the multiplication is the one that can agree. Measured here on lavapipe only, where every choice
  agreed.
- **W**: the sum over `count x targetPdf`; 0 when nothing was kept, count 0 or target 0.
- **Combining**: offer the other's sample with weight `targetPdfHere x W x count` and target `targetPdfHere`; then the
  count is the two counts added.
- **On the GPU**: 16 bytes a pixel, the sample, the sum, the count and `W`; the target is recomputed when needed. Two
  buffers a frame, this frame's and last frame's, sizes in 64 bits.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Reservoir.cpp` (new) | offering; the contribution weight; combining; the GPU's form and the plan | 8 to 11 |

`Reservoir.hpp` is given, with `Reservoir`, `GpuReservoir` and `ReservoirPlan`. Run `TestEngine.bat 145` (Linux:
`./TestEngine.sh 145`) before writing anything. No test passes; 10 wait:

@terminal sim/step-0.txt 3-26

# Part 3 · Build it

## Step 8 · Offer one {think} `bool UpdateReservoir(Reservoir& reservoir, uint32_t candidate, float weight, float targetPdf, float u) noexcept;`

@job
Offer one candidate to a reservoir. `UpdateReservoir` takes the reservoir, the candidate (an index), its resampling
weight, its target value `p_hat`, and `u`, a uniform random number in [0, 1). It records the candidate in the count and in
the running sum, keeps it or not, and returns which. It goes in a new file,
`frg/src/PathTracing/Reservoir.cpp`, inside `namespace FRG::PathTracing`; nothing in it can fail.

@idea
1. **Count it, and add its weight to the sum.** Every candidate offered has been seen, kept or not: the count goes up by
   one, and the weight goes into the running sum. The sum must hold the newcomer's weight before the keep test, because
   the newcomer's chance is its weight over everything offered so far, itself included (Step 1). Measured against a sum
   without itself, the first two candidates of Step 5's band A were always replaced, and kept 0% of the time.
2. **The keep test, as a multiplication.** The question is "is `u` below the weight over the sum?". Asked as a division,
   two GPUs may answer it differently: Vulkan lets a GPU's division be up to 2.5 units in the last place off, but
   requires its multiplication to be correctly rounded: the exact product, rounded to a neighbouring float. So ask the
   same question multiplied out, "is `u` times the sum below the weight?": a GPU's product is the CPU's, or one step
   from it where the shader leaves the rounding direction to the GPU (Step 6). On lavapipe every choice agreed. The comparison is strict: a weight of 0
   can never pass it, not even with `u` 0.
3. **Keep the sample and its target together.** When the newcomer passes, it becomes the kept sample, and its target
   value comes with it: `FinalizeReservoir` (Step 9) divides by the kept candidate's target, not by the last one offered.
4. **Say which.** Return whether it was kept. `CombineReservoirs` (Step 10) offers a whole reservoir through this same
   function and passes its answer on.

The figure is four offers, and the chance each candidate has of being the one kept at the end.

@figure stream

@plan
1. Make the new file `Reservoir.cpp` in the sources' PathTracing folder, its definitions inside the module's namespace
   (Step 7).
2. `UpdateReservoir`: add the weight to the reservoir's sum of weights, and add one to its count.
3. Then the keep test, with the new sum: `u` times the sum, strictly less than the weight.
4. If it passes, put the candidate in the reservoir's sample and the target value given in its target, and return
   `true`.
5. Otherwise return `false`, and leave the sample and the target as they were.

@rules
the weight is added to `weightSum` before the keep test (the count may go up anywhere: the keep test does not read it) | the newcomer's chance is its weight over everything offered, itself included (Step 1). Tested before the sum, Step 5's band A kept candidates 0 and 1 never (0%, 0%, 33.2%, 66.8%). The test "Each candidate is kept in proportion to its weight" offers weights 1, 2, 3 and 4 in 100,000 streams and expects each kept close to 10%, 20%, 30% and 40% of the time (doctest's `Approx(...).epsilon(0.03)`, which allows about 0.03 to 0.04 either way). The mutation "update: the sum after the test" fails it and three more tests (`renders/mutations.out`).
`count` goes up by 1 whether or not the candidate is kept | M counts the candidates seen, not the ones kept: `FinalizeReservoir` divides by it (Step 9), and the header's "What must hold" says so ("whatever happens"). The first test offers a weightless candidate that is not kept and expects `count` 2 after it; the count left out fails it and three more tests ("update: the count not kept").
keep when `u * weightSum < weight`, a multiplication | Vulkan lets a GPU's division be 2.5 units in the last place off, and requires a multiplication to be correctly rounded (the table "Precision of Core SPIR-V Instructions" in the Vulkan-Docs source of 1.4.357: `OpFDiv` 2.5 ULP, `OpFMul` "Correctly rounded"). So the GPU's product is the CPU's, or one step from it (Step 6): the multiplication is the one that can choose alike. The test "The keep test is a multiplication, as the GPU's must be" offers a case where the two differ on the CPU: 0.28125 already summed, a weight of 1 and `u` = 13094412 / 2^24; the product, 0.99999994, is below 1 and the candidate must be kept, while 1 / 1.28125 rounds to `u` itself and `u < u` is false. It then expects `sample` 9 and `weightSum` 1.28125. A division fails it, and only it ("update: a division"): the GPU test still passes, because its given shader multiplies and in its 4,096 streams the CPU's division happened to choose as the multiplication does. Only lavapipe was run here.
`<`, not `<=` | a weight of 0 must never be kept, not even with `u` 0, where `0 <= 0` would keep it (the header: "A weight of 0 is never kept"). The first test offers weight 0 with `u` 0 and expects `false` and the old sample; with `<=` it fails, and so does "A reservoir that kept nothing adds only its count" ("update: <= in the test").
when kept, both `sample` and `targetPdf` take the newcomer's values; when not, neither changes | `FinalizeReservoir` divides by the kept candidate's target, not the last one offered. With the target left out, four tests fail, the GPU test among them ("update: the target not kept").
returns `true` when the candidate was kept, `false` when not | the first test checks both answers: the first candidate (weight 2, `u` 0.999) is kept, with `sample` 7, `count` 1 and `weightSum` 2; the weightless one is not. A function that always answers `true` fails it, and "A reservoir that kept nothing adds only its count" too ("update: always reports kept").
`noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: without it, the code does not build ("update: noexcept left off (does not build)"; measured with GCC: the C++ standard requires every declaration to have a compatible exception specification; MSVC was not run here). Two additions, a multiplication and a comparison cannot throw.

@checks

@hint
Only the four fields of `Reservoir` in `PathTracing/Reservoir.hpp` are involved: `sample`, `targetPdf`, `weightSum` and
`count`. The function is two updates, one `if`, and two returns. The trap is the order of the sum and the test: add the
weight to the sum first, then test against the new sum. With a fresh reservoir the sum is 0, so the first candidate with a weight above 0 meets
`u x weight < weight`, true for any `u` below 1: it is always kept, as the header says.

@pseudo
UpdateReservoir(reservoir, candidate, weight, targetPdf, u):
    weightSum += weight
    count += 1
    if u * weightSum < weight:
        sample = candidate
        targetPdf = the targetPdf given
        return true
    return false

@mine

@seen

## Step 9 · The contribution weight {quick} `void FinalizeReservoir(Reservoir& reservoir) noexcept;`

@job
Once every candidate has been offered, `FinalizeReservoir` sets the reservoir's `contributionWeight`, the `W` of Step 2,
from the sum of the weights, the count and the kept candidate's target. `f(y) x W` is then the estimate. When nothing
was kept there is nothing to divide by, and `W` is 0. It returns nothing and cannot fail.

@idea
1. **The formula of Step 2.** `W` is the sum of the weights over the count times the kept target:
   `(the sum of the weights) / (M x p_hat(y))`. Every number in it is already in the reservoir: `UpdateReservoir`
   (Step 8) kept the sum, the count, and the target that came with the kept sample.
2. **Nothing kept, nothing to divide by.** A count of 0, or a kept target of 0, would make the division infinite or not
   a number (0 / 0 is not a number). Such a reservoir gives no estimate, so its `W` is 0, and `f(y) x 0` adds nothing. A
   count of 0 with a target above 0 never comes out of `UpdateReservoir`, but a reservoir filled by hand, or read back
   from a buffer, can be one: both halves of the check are needed.
3. **Only `W` changes.** The sample, the sum and the count are what `W` is made from, and they stay as they are:
   `CombineReservoirs` (Step 10) and the GPU's form (Step 11) still read them.
4. **Once, at the end.** `W` means something only when every candidate has been offered, so the caller finalises once,
   after the last candidate or reservoir. That is why Step 10 does not finalise.

The figure is the whole path from candidates to estimate.

@figure ris

@plan
1. `FinalizeReservoir`: if the reservoir's count is `0u`, or its target is not above `0.0f`, set its contribution
   weight to `0.0f`.
2. Otherwise set the contribution weight to the sum of the weights divided by the product of the count (made a `float`)
   and the target.
3. Change nothing else in the reservoir.

@rules
`contributionWeight` is `weightSum / (float(count) * targetPdf)` | Step 2's `W`. The test "The contribution weight, and nothing kept" finalises a reservoir with sum 4, count 8 and target 0.5, and expects 1. Without the count, Step 5's band B came out eight times too bright, and five tests fail ("finalize: W without M"); the formula turned upside down, `M x p_hat / sum`, fails three, the GPU test among them ("finalize: M times the target over the sum"). The test "Resampled importance sampling is unbiased, and cheap where it counts" checks the whole estimate: 8 uniform candidates with target `x`, weight `x`, 200,000 times, for the integral of `x^2` over [0, 1], a mean of 1/3 (doctest's `epsilon(0.01)`, about 0.013 either way), a spread of about 0.152 (`epsilon(0.05)`, about 0.058 either way), and one plain sample spreading more than 1.8 times as much.
`contributionWeight` is 0 when `count` is 0 or `targetPdf` is not above 0 | nothing was kept, so there is no target to divide by: no estimate, not infinity or NaN (the header says so). The same test finalises an empty reservoir and one with count 3 and target 0, and expects exactly 0 from both; without the check both come out NaN (0 / 0: "finalize: no guard"). It also finalises one with a target of 0.5 and count 0, which `UpdateReservoir` never makes, but code that fills a `Reservoir` by hand could, and expects 0: with the target half of the check alone it comes out NaN, 0 / (0 x 0.5) ("finalize: no count guard").
nothing but `contributionWeight` changes | the GPU test compares your sample, sum and count after finalising with the GPU's, to the bit. A finalise that also clears the sum fails it ("finalize: the sum cleared as well").
with Step 8, your reservoir chooses and weighs as the GPU's does | the test "The GPU keeps exactly the candidates your reservoir keeps" runs a given compute shader with the reservoir in GLSL: 4,096 streams of 8 candidates, `x` uniform on [0, 1) with weight and target `x`. Every stream must keep the candidate yours keeps, with the same sum to the bit and the same count, and a `W` within a millionth of your `W`'s size: a GPU's division may be 2.5 units in the last place off. The multiplication in Step 8's keep test is why the choices can agree (Step 6); on lavapipe, the only GPU run here, they did. The sum to the bit rests on the GPU rounding each add as the CPU does: an add is correctly rounded, but without `RoundingModeRTE`, which the test's shader does not declare, the direction is the implementation's (Vulkan-Docs 1.4.357, the SPIR-V environment's precision table), so on another GPU a sum one step off would fail this test.
`noexcept`, as the header declares it | as in Step 8: a definition without it does not compile. One comparison and one guarded division cannot throw.

@checks The GPU test starts passing here, though this step writes no GPU code: its shader is given, and it needs only your Steps 8 and 9.

@hint
One assignment: a condition with `?:`, or an `if` and an `else`. `count` is a `uint32_t`; `float(count)` makes its
conversion to a float visible where it happens. "Not above 0" is `<= 0.0f`.

@pseudo
FinalizeReservoir(reservoir):
    if count == 0 or targetPdf <= 0:
        contributionWeight = 0
    else:
        contributionWeight = weightSum / (float(count) * targetPdf)

@mine

@seen

## Step 10 · Combine {think} `bool CombineReservoirs(Reservoir& into, const Reservoir& other, float targetPdfHere, float u) noexcept;`

@job
Merge a finalised reservoir, `other`, into `into`, as if `into` had seen all of `other`'s candidates itself.
`targetPdfHere` is `p_hat` of `other`'s kept sample, evaluated for `into`'s pixel; `u` is a uniform random number in
[0, 1). The result is `into` with `other`'s sample perhaps kept, and its count grown by all of `other`'s candidates. It
returns whether `other`'s sample was kept, and does not finalise.

@idea
1. **Remember the count.** The offer below will change `into`'s count, so its count from before is noted first.
2. **The other reservoir, as one candidate.** A finished reservoir can be offered to another as one candidate that
   stands for all of its own (Step 4). Its weight is `p_hat x W x M`: for its own pixel that is the sum of the weights it
   saw (up to rounding), so the combined sum is the sum of all the candidates. The `p_hat` is this pixel's, `targetPdfHere`,
   in the weight and as the target kept with the sample: a neighbour's own `p_hat` says how much it wanted the sample,
   not how much this pixel does.
3. **Offer it as Step 8 offers.** `UpdateReservoir` (Step 8) adds the weight to the sum, counts one, keeps the sample
   or not with the caller's `u`, and says whether it kept it. The same keep test means the CPU and the GPU can choose alike (Step 6), though a GPU may also
   multiply the weight's three factors in another order (the shader does not mark them precise), so its weight may
   differ in the last place.
   A reservoir that kept nothing has a `W` of 0, so its weight is 0, and Step 8's strict test never keeps it.
4. **Put the count right.** `UpdateReservoir` counted one candidate; `other` stood for its whole count. So `into`'s count
   becomes the count noted in item 1 plus `other`'s count.
5. **Return, unfinished.** Return what `UpdateReservoir` said. Do not finalise: more reservoirs may follow, and the
   caller finalises once, after the last (Step 9).

The figure is two reservoirs of 4 becoming one of 8.

@figure combine

@plan
1. `CombineReservoirs`: note the count of `into` before anything changes it.
2. Work out the offer's weight: `targetPdfHere` times the other reservoir's contribution weight times its count (made a
   `float`).
3. Call `UpdateReservoir` on `into` with the other reservoir's sample, that weight, `targetPdfHere` as the target, and
   the caller's `u`; keep what it returns.
4. Set the count of `into` to the count noted in item 1 plus the other reservoir's count.
5. Return what `UpdateReservoir` returned. Do not call `FinalizeReservoir()`.

@rules
the offer's weight is `targetPdfHere * other.contributionWeight * float(other.count)` | for its own pixel `p_hat x W x M` is the sum of the weights `other` saw (Step 4), so the combined sum is the sum of all the candidates; the header's "What must hold" gives this weight. Without the count, Step 5's band D came out 0.0840, a quarter of 1/3, and two tests fail ("combine: without the other M"). The test "Another pixel's reservoir is weighed by this pixel's target" finalises a reservoir with target 2, sum 6 and count 3 (its `W` is 1), offers it where `p_hat` is 0.5 with `u` 0, and expects `true` and a `weightSum` of exactly 1.5.
the target passed on is `targetPdfHere`, for the weight and the kept target alike; never `other.targetPdf` | a neighbour's `p_hat` says how much it wanted the sample, not how much this pixel does. The same test expects the kept target to be 0.5. With `other.targetPdf` in the weight only that test fails ("combine: the other target"), and with it as the kept target, the same ("combine: the other target kept").
the offer is `UpdateReservoir`'s, with the caller's `u` | the header: "offered to `into` as `UpdateReservoir` takes a candidate". The same keep test, so the CPU and the GPU can choose alike (Step 6), and a kept sample brings its target with it. The test "A reservoir that kept nothing adds only its count" combines a good reservoir (sample 5, count 3), then one with count 4 and nothing kept, with `u` 0: it expects `false`, the sample still 5. A fixed `u` of 0.5 in place of the caller's fails "Two reservoirs combined behave like one that saw everything" ("combine: not the caller's u (0.5)").
afterwards `into.count` is its count from before the offer plus `other.count` | `UpdateReservoir` counted one; `other` stood for its whole count. Not summed, Step 5's band D came out 0.8892, four times too bright, and three tests fail ("combine: the count not summed"). The test "Two reservoirs combined behave like one that saw everything" combines two RIS reservoirs of 4 into an empty one 200,000 times and checks the count is 8 every time, the average 1/3 and the spread about 0.152 (one reservoir of 8 spreads so); "A reservoir that kept nothing adds only its count" expects 3 + 4 = 7.
returns what `UpdateReservoir` returned | the caller may want to know whose sample it now holds; "Another pixel's reservoir is weighed by this pixel's target" expects `true` and "A reservoir that kept nothing adds only its count" expects `false`; a combine that always answers `true` fails the second ("combine: always reports kept").
no `FinalizeReservoir` here | the header: "Nothing is finalised here: finalise afterwards, once everything has been merged". More reservoirs may follow, and the caller finalises once, after the last. Checked only by reading it: a finalise here sets a `W` the caller's own finalise later replaces, so no test can see it ("combine: finalises into (passes)").
`noexcept`, as the header declares it | as in Step 8: a definition without it does not compile. Arithmetic and Step 8's function, which is `noexcept` itself, cannot throw.

@checks

@hint
Remember `into.count` before you call `UpdateReservoir`, because the call changes it. `other` is a `const Reservoir&`:
you read its `sample`, `contributionWeight` and `count`, and never its `targetPdf`. The weight's `count` is a
`uint32_t`, so make it a `float` before multiplying.

@pseudo
CombineReservoirs(into, other, targetPdfHere, u):
    before = into.count
    weight = targetPdfHere * other.contributionWeight
             * float(other.count)
    kept = UpdateReservoir(into, other.sample, weight,
                           targetPdfHere, u)
    into.count = before + other.count      (the call counted 1)
    return kept

@mine

@seen

## Step 11 · The GPU's form {quick} `GpuReservoir ToGpu(const Reservoir& reservoir) noexcept;   ReservoirPlan PlanReservoirBuffers(VkExtent2D extent) noexcept;`

@job
Two small functions for the GPU's side (Step 6). `ToGpu` gives the 16 bytes a pixel the GPU stores: a `GpuReservoir`
with the reservoir's sample, sum, count and `W`; the target is left behind. `PlanReservoirBuffers` says what a frame's
reservoir buffers cost for an image of `extent`: the bytes of one buffer, how many buffers, and the bytes of all of
them. Neither can fail.

@idea
1. **Four numbers, in the header's order.** `ToGpu` copies the sample, the sum, the count and `W` into a `GpuReservoir`,
   whose [[layout]] the header fixes to match the GLSL struct of four 32-bit members that later shaders declare (Lesson
   148's apps write it as `struct StoredReservoir { uint light; float weightSum; uint count; float W; }`), at offsets
   0, 4, 8 and 12: 16 bytes, one `uvec4`'s worth. The target stays behind: four numbers, not five, and the GPU
   recomputes it from the sample when it needs it.
2. **One buffer: a reservoir per pixel.** Its size is width x height x 16 bytes. The trap is the type the product is
   worked out in: a width and a height are 32-bit numbers, and their product times 16 can pass the largest 32-bit
   number (a 65,536 by 65,536 image needs 2^36 bytes). The multiplication must already be 64-bit when it starts, not converted after
   it has wrapped round (Step 6: sizes in 64 bits).
3. **Two buffers a frame.** This frame's and last frame's: temporal reuse (Lesson 148: last frame's reservoirs, used again) reads one while writing the other. A default
   `ReservoirPlan` already says 2; the total is one buffer's bytes times that.

@plan
1. `ToGpu`: return a `GpuReservoir` holding the reservoir's sample, sum of weights, count and contribution weight, in
   the order the header declares its fields.
2. `PlanReservoirBuffers`: start from a default `ReservoirPlan`; its buffer count is already `2u`.
3. Set its bytes per buffer to the extent's width, made a `uint64_t` before anything is multiplied, times the height,
   times the size of a `GpuReservoir`.
4. Set its total to the bytes per buffer times its buffer count, and return it.

@rules
`ToGpu` puts `sample`, `weightSum`, `count` and `contributionWeight` into the `GpuReservoir` fields of the same names | braces fill `GpuReservoir`'s fields in the order it declares them, the order the GLSL struct declares its four members. The test "Sixteen bytes on the GPU, two buffers a frame" converts a reservoir with sample 9, sum 3, count 12 and `W` 1.5, and checks each of the four; it also checks the header's offsets, 4 for the sum and 12 for `W`. The sum and `W` swapped fail it ("gpu: W and the sum swapped").
`bytesPerBuffer` is width x height x `sizeof(GpuReservoir)`, worked out in 64 bits | the header: "sizes in 64 bits". 1920 by 1080 is 33,177,600 bytes, which the test checks; 65,536 by 65,536 is 68,719,476,736 bytes, past 32 bits, and the test checks that too. Done in 32 bits it fails ("plan: 32 bits").
`buffers` stays 2, the header's default, and `totalBytes` is `bytesPerBuffer` x `buffers` | temporal reuse reads last frame's buffer while writing this frame's: 33,177,600 bytes each at 1080p. The test expects 2 buffers and 66,355,200 bytes in all; a total of one buffer fails it ("plan: one buffer").
both `noexcept`, as the header declares them | as in Step 8: a definition without it does not compile. A copy and three multiplications cannot throw.

@checks

@hint
`ToGpu` can be one `return` with the four values in braces, in the header's order. In `PlanReservoirBuffers`, start from a
default `ReservoirPlan` (its `buffers` is already 2), and make the first operand 64-bit, `uint64_t(extent.width)`, so the
whole product is: `uint64_t(width * height)` converts a product that has already wrapped. `sizeof(GpuReservoir)` is 16;
the header's `static_assert` says so.

@pseudo
ToGpu(reservoir):
    return { sample, weightSum, count, contributionWeight }
           (the order GpuReservoir declares them)

PlanReservoirBuffers(extent):
    plan = a default ReservoirPlan             (buffers = 2)
    plan.bytesPerBuffer = uint64_t(width) * height
                          * sizeof(GpuReservoir)
    plan.totalBytes = plan.bytesPerBuffer * plan.buffers
    return plan

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 145)
TestEngine.bat 145
REM this lesson and every one before it
TestEngine.bat 145 upto
```

@tests
The first candidate is always kept, a weightless one never | the first
The keep test is a multiplication, as the GPU's must be | a multiplication
Each candidate is kept in proportion to its weight | in proportion
The contribution weight, and nothing kept | W
Resampled importance sampling is unbiased, and cheap where it counts | RIS
Two reservoirs combined behave like one that saw everything | combined
Another pixel's reservoir is weighed by this pixel's target | this pixel's target
A reservoir that kept nothing adds only its count | kept nothing
Sixteen bytes on the GPU, two buffers a frame | 16 bytes
The GPU keeps exactly the candidates your reservoir keeps | on the GPU

**Done when** all 10 pass, and `TestEngine.bat 145 upto` passes too. The last test runs a compute shader on the GPU.

Of 22 small changes to the reference implementation's code for this lesson (`renders/mutations.py`,
`renders/mutations.out`), 20 were caught by these tests and 1 was refused by the compiler. The last changes nothing a test
can see: it breaks Step 10's rule that nothing is finalised there, which is checked only by reading it.

@box At work
ReSTIR, in the 2020 paper and in the renderers built on it since, keeps a reservoir like this one for every pixel: candidates
from the lights, resampled with a target that leaves out the shadow ray, combined across neighbours and frames, and
one shadow ray for the sample that survives. Lesson 146 builds the first part of it.
@end

# Where this shows up next

- [Lesson 146](lesson:146) is ReSTIR for direct light.
