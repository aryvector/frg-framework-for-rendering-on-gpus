lesson: 133
title: Performance of tracing
emoji: ⏱️
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 132, about ten minutes. A colleague's Hanika shift leaves every point on its facet. Before you open
a hint, say what sign the dot product of a vertex's normal with the line from the vertex to a point has, for a point
below that vertex's tangent plane.

@fixit 132a

# Before you start

@outcome
A way to choose what a frame can afford to trace: a **cost** fitted to timings, a fixed part for each dispatch and a
part for each million rays; what one **option** of an effect costs, its rays at its resolution plus any passes that
trace nothing; and the **choice**, one option an effect, the most quality that fits a budget, found by trying every
combination. Measured first, on the course's GPU: the two shaders Lesson 131, Step 3 measured, its occlusion at 1 to 16 rays a
pixel and its edge-aware [[filter]], timed, fitted, and chosen from, three times over. Then `TraceBudget.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ray's cost is measured, not assumed {background}

How long a frame's rays take depends on the GPU, the scene, the structures and the driver, and no rule of thumb carries
from one GPU to another. What carries is the method. Time each effect's dispatch with timestamps, as Lesson 80 did,
at several ray counts; fit a line through the timings, a **fixed** cost the dispatch pays whatever it traces and a cost
for each million rays; then, for a budget of milliseconds, choose the settings whose predicted costs fit.

The framework's part is the arithmetic: `FitLinearCost` and `PredictMs` for the line, `RaysFor` and `OptionMs` for what one
setting of one effect costs, and `ChooseEffects` for the choice.

## Step 2 · Measured: Lesson 131's passes, timed {background}

The two shaders Lesson 131, Step 3 measured, at 128 by 128 pixels. The trace: a camera ray a pixel and, for the 12,100
pixels whose camera ray hits the floor or the arrow, 1, 2, 4, 8 or 16 occlusion rays; the 4,284 pixels that see the sky
trace none (`renders/hits133.py`, `renders/hits133.out`). Then the edge-aware [[filter]] of radius 4. Each ran between
two timestamps, every setting 15 times, interleaved so that a slow spell touches them all alike, and the median was
kept. The ray counts below are 16,384 pixels times the rays a pixel, the way `RaysFor` (Step 9) counts an option's rays.

`FitLinearCost` and `ChooseEffects` were then run on those medians. They are the code you write in Steps 8 to 10 (the
course's answer to them, built into the program), so their lines below are that code at work, not a measurement of
their own. A separate calculation from the printed medians, by hand-written least squares (`renders/fit133.py`,
`renders/fit133.out`), gives the same line and the same choices in all three runs; its last digits differ a little
(run 1's one ray, 2.366 against 2.365 ms predicted) because the medians are printed rounded to 0.001 ms.

The program is `renders/measure133.cpp`, run by `renders/make.sh`; what it prints is in `renders/make.out`, and the
timings, which differ from run to run, in `renders/timing.out`. It ran with validation layer 1.4.357 on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318). Its own messenger prints each error the layer reports as a `layer:` line
and lets the call go on: run 1 printed none (`make.out`), and run 3 wrote nothing to `renders/words.out`; run 2's
messages were not kept. The three runs were made on 23 November 2026 with nothing else running on the machine.

@terminal renders/make.out 1-7

@terminal renders/timing.out 1-18

@figure line

The five medians lie near a line, not on it: R² 0.9586. R² is the share of the timings' spread about their mean that
the line accounts for: 1 is every point on the line, 0 a line no better than the mean. The line: 1.881 ms fixed, and
29.59 ms for each million rays counted as above; the 8-ray median lies 1.1 ms below it, and the 16-ray one 0.5 ms
above. Counted by the 12,100 pixels that trace them, that is about 40.1 ms a million occlusion rays (`fit133.out`); the choices do not change, because `RaysFor` counts every option's rays the
same way, all 16,384 pixels. The
fixed part is more than a dispatch's own cost: it holds everything that does not grow with the occlusion rays, the
camera ray of each pixel among it.

The options are Lesson 131's, each with a quality of 1 - error / 15: 15 is just above the worst error, 12.7, so every
option's quality lies between 0 and 1 (any such scale would do: the header calls quality "the renderer's own scale").
The errors are against 1,024 rays from Lesson 126 (four
rays, 5.1; sixteen rays, 1.9) and Lesson 131 (one ray, 12.7; one ray filtered, 2.7). The [[filter]] alone took 3.911 ms,
about 1.5 times the one-ray trace's 2.638 ms: so on this GPU, within 6 ms, four rays unfiltered fitted (3.820 ms
predicted) and one ray filtered did not (6.277 ms).

## Step 3 · Measured: three runs {background}

@terminal renders/timing.out 19-54

The same program, three times. The fit [[moved]], 20.68 to 29.59 ms a million rays with R² from 0.9535 to 0.9788, and
the [[filter]], 3.911 to 4.387 ms. In run 2 sixteen rays were predicted at 7.845 ms, and the choice within 8 ms rose to
sixteen rays; in runs 1 and 3, at 9.638 and 8.223 ms, sixteen rays did not fit, and it was one ray filtered. A budget near an option's cost is decided by the noise: median several timings, choose with some room,
and time again on the GPU that will run the frame. These are timings of llvmpipe, a CPU pretending to be a GPU; they
say nothing of another GPU's, only how to measure one.

## Step 4 · The choice: every combination {background}

A frame has several effects, each with its options, off among them; the choice is one option each, the most total
quality whose total cost fits. Taking the best quality a millisecond first looks sensible and is not:

@figure greedy

Each effect's own fixed cost counts: two effects that both trace pay two dispatches, so two cheap effects can cost more
than one dear one. And a pass that traces nothing, a [[filter]], adds its own milliseconds to its option, as Step 2's
[[filter]] did.

## Step 5 · What the framework decides about the fit {background}

- **The line**: least squares through every sample: of all straight lines, the one whose misses (each timing less
  the line at its ray count), squared and added up, come to the least. Rays are counted in millions, so the slope is
  milliseconds a million rays. That line's slope is the samples' covariance over the variance of their ray counts:
  the covariance is the mean of (x less the mean x) times (ms less the mean ms), how the timings move with the ray
  counts; the variance is the mean of (x less the mean x) squared, how spread out the ray counts are. The intercept
  is the mean milliseconds less the slope times the mean rays. No samples, or all at one ray count, cannot fix a slope: empty,
  decided by comparing the ray counts themselves, not by the spread of x, which rounding can leave a hair above 0.
- **A prediction**: the line at a ray count, never below zero, since a noisy fit can have a negative intercept.

## Step 6 · What the framework decides about the options {background}

- **An option's rays**: each axis of the resolution times the option's scale, rounded down, a scale of 0 or below taken
  as 0; their product times the rays a pixel.
- **An option's cost**: the predicted milliseconds of its rays, only if it traces any, plus its extra milliseconds,
  which it pays either way.
- **The choice**: every combination, one option an effect; of those within the budget, the most total quality; equal
  quality to the cheaper, then to the smaller list of indices. An effect with no options, or no combination within the
  budget, gets nothing; no effects at all, an empty list.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/TraceBudget.cpp` (new) | the fit; an option; the choice | 8 to 10 |

`frg/include/RayTracing/TraceBudget.hpp` is given, with `CostSample`, `LinearCost` and `EffectOption`, all in the
RayTracing module's namespace, `FRG::RayTracing`. Run `TestEngine.bat 133` (Linux: `./TestEngine.sh 133`) before
writing anything. No test passes; 15 wait:

@terminal sim/step-0.txt 3-36

# Part 3 · Build it

## Step 8 · The fit {think} `std::optional<LinearCost> FitLinearCost(const std::vector<CostSample>& samples);   double PredictMs(const LinearCost& cost, double rays) noexcept;`

@job
`FitLinearCost` takes timings, each a number of rays and the milliseconds they took, and returns the straight line
through them that fits best, by least squares (Step 5: the smallest sum of squared misses), as a `LinearCost`: a fixed part in milliseconds and a part for each million rays. It
returns nothing when the timings cannot fix a line. `PredictMs` reads the line at a ray count, never below zero; it
cannot fail, and the header declares it `noexcept`. Both go in the new `TraceBudget.cpp`.

@idea
1. **First: can there be a line at all?** A slope needs at least two different ray counts: timing one setting again
   says how noisy it is, not how the cost grows. So before any arithmetic, compare every sample's ray count with the
   first sample's, exactly, as given. If none differs, or there are no samples, there is no line. Deciding it later,
   by the spread of the counts, goes wrong: 0.1 million is not exact in binary, three timings at 100,000 rays have a
   mean of 0.10000000000000002 million, and their spread comes out 6e-34 instead of 0, so the slope would be noise
   over noise.
2. **Rays in millions.** Each sample's x is its rays divided by a million, so that the slope comes out in milliseconds
   a million rays, the unit `LinearCost` keeps in `msPerMillionRays`.
3. **The two means.** After the check, one pass over the samples: the mean x and the mean milliseconds.
4. **The two sums.** A second pass: for each sample, how far its x is from the mean x; add up that distance squared,
   and that distance times how far its milliseconds are from the mean milliseconds.
5. **The line.** The slope is the second sum over the first: the samples' covariance over the variance of their ray
   counts, Step 5's least squares (the count of samples divides both, so it cancels). The least-squares line passes
   through the point of the means, so the fixed part is the mean milliseconds less the slope times the mean x. The
   figure is Step 2's five medians and their line.
6. **A prediction never below zero.** `PredictMs` reads the line at a ray count, the rays in millions again. A noisy fit
   can have a negative fixed part, and then a few rays would be predicted to take negative time: the prediction is 0
   instead.

@figure line

@plan
1. Create `frg/src/RayTracing/TraceBudget.cpp`. Start it with the module's `Pch.hpp`, then
   `RayTracing/TraceBudget.hpp`, and put every function of this lesson inside the namespace `FRG::RayTracing`. The file
   uses no other module, so it needs no using-namespace line.
2. `FitLinearCost`: go through the samples, and note whether any sample's ray count differs from the first sample's.
   If none does, return `std::nullopt`. (With no samples, none does; read the first sample only inside that loop.)
3. Go through the samples again: add up each one's rays divided by `1e6`, and each one's milliseconds. Divide both sums
   by the number of samples: the two means.
4. Go through them a third time. For each: its rays divided by `1e6`, less the mean of those; add up its square, and
   its product with the sample's milliseconds less their mean.
5. Make a `LinearCost`. Its `msPerMillionRays` is the second sum divided by the first; its `fixedMs` is the mean
   milliseconds less that slope times the mean rays in millions. Return it.
6. `PredictMs`: the cost's `fixedMs`, plus its `msPerMillionRays` times the rays divided by `1e6`. Return that if it is
   above `0.0`, otherwise `0.0`.

@rules
empty when there are no samples, or when every sample's `rays` equals the first sample's, compared exactly, as given | the header: "Empty if there are fewer than two different ray counts: a line through one x is not determined". The slope would be 0 / 0, or, for 0.1 million three times, differences of milliseconds over a spread of 6e-34: noise over noise. The test "One ray count cannot determine a line" gives no samples, two at 2 million, and three at 100,000, and expects nothing each time. No check at all, and a check by the spread of the counts, are each caught (`renders/mutations.out`, "fit: one ray count fits", "fit: one ray count by the spread alone").
the line is least squares through every sample: the slope is the sum over the samples of (x − mean x)(ms − mean ms) over the sum of (x − mean x)², x the rays in millions; the intercept is the mean milliseconds less the slope times the mean x | the header: "The least-squares line through samples". The test "Noisy timings get the least-squares line": of 1, 2 and 4 million rays, the line through the first and last has slope 1.967; the least-squares line fitted to all three, 1.957. The test expects 13.7 / 7 and 0.1, within 1e-9. The slope through the first and last points, and the intercept through the first point, are each caught ("fit: slope through two points", "fit: intercept from the first point").
the rays are counted in millions, `rays / 1e6` | the header: "rays counted in millions"; the slope comes out in milliseconds a million rays, the unit `LinearCost` keeps. The test "Two timings determine the line" expects 2 ms a million rays and 1 ms fixed from 3 ms at 1 million and 7 ms at 3 million. Rays not in millions is caught ("fit: rays not in millions").
`PredictMs` is `fixedMs + msPerMillionRays × rays / 1e6`, or 0 if that is below 0 | the header: "fixedMs + msPerMillionRays x rays / 1e6, never below zero, since a fit through noisy samples can have a negative intercept". The test expects 0 at 0 rays and 1.5 at 2 million for a fixed part of -0.5. A negative prediction, and the rays in thousands, are each caught ("predict: negative allowed", "predict: rays not in millions").

@checks

@hint
Return `std::nullopt` for "no line", or a `LinearCost` with its two fields set. After the check, two passes over the
samples are the plainest: the means first, then the two sums. Compare the ray counts with `!=` against the first sample's, before
dividing anything; with no samples there is no first sample, so read it only inside the loop over them.

@pseudo
FitLinearCost(samples):
    if no sample's rays differs from the first sample's rays:
        return empty                        (no samples falls here too)
    meanX = the mean of rays / 1e6; meanY = the mean of milliseconds
    sxx = the sum of (rays / 1e6 - meanX)^2
    sxy = the sum of (rays / 1e6 - meanX) * (milliseconds - meanY)
    slope = sxy / sxx
    return { fixedMs = meanY - slope * meanX,
             msPerMillionRays = slope }

PredictMs(cost, rays):
    ms = fixedMs + msPerMillionRays * rays / 1e6
    return ms if ms > 0, else 0

@mine

@seen

## Step 9 · An option {think} `uint64_t RaysFor(const EffectOption& option, uint32_t width, uint32_t height) noexcept;   double OptionMs(const EffectOption& option, const LinearCost& cost, uint32_t width, uint32_t height) noexcept;`

@job
`RaysFor` counts the rays one option of an effect traces at a resolution: the pixels it traces at its resolution scale,
times its rays a pixel. `OptionMs` predicts what the option costs: its rays through the fitted line, if it traces any,
plus the milliseconds of its passes that trace nothing. Neither can fail; the header declares both `noexcept`.

@idea
1. **A scale that is not above 0 is 0.** A scale is a fraction of each axis: 0 is no pixels, and a negative scale is a
   mistake. It must become 0 before anything else, because −0.5 × 1,920 is −960, and turning a `double` of −1 or below
   into a `uint64_t` is undefined behaviour in C++: its whole part has no unsigned form.
2. **Each axis by itself, rounded down.** A frame has whole pixels, so each axis is scaled and made whole on its own,
   before the two are multiplied: a 1,921-pixel row at half resolution is 960 pixels. Converting a `double` that is not
   below 0 to `uint64_t` drops its fraction, which is rounding down.
3. **Multiply in 64 bits.** The pixels of the two axes times the option's rays a pixel, all as `uint64_t`: three numbers
   that each fit 32 bits can have a product that does not. 65,536 by 65,536 pixels at one ray a pixel is already 2³²,
   which 32 bits wrap to 0.
4. **An option's cost: its rays through the line, only if it traces.** `RaysFor` gives the rays; `PredictMs` (Step 8)
   reads the fitted line at them, as a `double`, never below 0. The line's fixed part belongs to the tracing dispatch,
   and an option that traces no rays runs no such dispatch: its tracing costs 0, not the fixed part.
5. **Plus its extra passes, either way.** `extraMs` is what the option's passes that trace nothing take, a [[filter]]
   say, and it is paid whether the option traces or not: Step 2's [[filter]] counted against the budget on its own.

@figure option

@plan
1. `RaysFor`: the scale is the option's `resolutionScale`, as a `double`, if it is above `0.0f`; otherwise `0.0`.
2. Convert the width to a `double`, multiply it by the scale, and convert the product to `uint64_t`; the same for the
   height.
3. Return the two products times the option's `raysPerPixel`, multiplied as `uint64_t`.
4. `OptionMs`: the option's rays from `RaysFor()`. Its tracing cost is `PredictMs()` of those rays, as a `double`, if
   they are above `0u`, and `0.0` otherwise. Return the tracing cost plus the option's `extraMs`.

@rules
a scale of 0 or below is taken as 0, no pixels | the header: "a scale of 0 or below taken as 0". Turning a `double` of −1 or below into a `uint64_t` is undefined behaviour in C++: its whole part has no unsigned form. The test expects 0 rays for a scale of 0 and of −0.5. A negative scale's magnitude used instead is caught (`renders/mutations.out`, "rays: negative scale kept").
each axis is scaled and rounded down by itself: `uint64_t(double(width) × scale)`, the same for the height | the header: "each axis scaled and rounded down". The test expects 1,036,800 rays for two a pixel at half of 1,920 by 1,080, and the same at half of 1,921 by 1,080. Scaling one axis only, and rounding up, are each caught ("rays: scale once", "rays: rounded up").
the rays are the two axes times `raysPerPixel`, in `uint64_t` | the header: "times its rays per pixel", returned as a `uint64_t`. The tests expect 2,073,600 for one ray a pixel at full 1,920 by 1,080, 0 for 0 rays a pixel, and 4,294,967,296 (2³²) for one ray a pixel at 65,536 by 65,536, which a product in 32 bits wraps to 0. Leaving out the rays a pixel, and the product taken in `uint32_t`, are each caught ("rays: per pixel ignored", "rays: product in 32 bits").
`OptionMs` is `PredictMs` of the rays if there are any, else 0, plus `extraMs` | the header: "PredictMs of its rays if it traces any, plus its extraMs, which it pays either way. The fitted fixed cost is the tracing dispatch's, so an option that traces nothing does not pay it." With 3 ms fixed and 1 ms a million rays at 1,000 by 1,000, the test expects 0 for off, 4 for one ray, 6 for one ray and a 2 ms [[filter]], and 2 for the [[filter]] alone. The fixed cost paid when off, and `extraMs` left out, are each caught ("option: fixed cost when off", "option: extra ignored").

@checks

@hint
`double(width) * scale` keeps the product exact enough, and converting to `uint64_t` drops the fraction, which for a
number of 0 or more is rounding down. `PredictMs` (Step 8) takes the rays as a `double`.

@pseudo
RaysFor(option, width, height):
    scale = option.resolutionScale if it is above 0, else 0
    w = uint64(double(width) * scale)            (rounded down)
    h = uint64(double(height) * scale)
    return w * h * option.raysPerPixel           (all in uint64)

OptionMs(option, cost, width, height):
    rays = RaysFor(option, width, height)
    traced = PredictMs(cost, rays) if rays > 0, else 0
    return traced + option.extraMs

@mine

@seen

## Step 10 · The choice {think} `std::optional<std::vector<uint32_t>> ChooseEffects(const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost, uint32_t width, uint32_t height, double budgetMs);`

@job
Given a frame's effects, each a list of options (off among them, usually), the fitted cost, the resolution and a budget
in milliseconds, choose one option for each effect: the combination with the most total quality whose total cost fits
the budget, as one option index an effect. Return nothing when an effect has no options at all, or when no combination
fits.

@idea
1. **An effect with no options: refuse it first.** An effect must say how it can run, off included. And the counting
   below reads option 0 of every effect, which an effect with no options does not have: checked first, before any of
   it.
2. **Try every combination.** Step 4 showed that the obvious shortcut, the best quality a millisecond first, misses the
   best fit (the first figure). With few effects and few options, the sure way is to try every combination, one option
   index an effect, and keep the best. The first is every index at 0.
3. **A combination's cost and quality: sums over its effects.** Each effect's option adds its quality, and its
   `OptionMs` (Step 9): each effect that traces pays its own fixed cost, so the cost is not one line through all the
   rays together.
4. **Keep it if it fits and is better.** It fits when its cost is at most the budget. It is better than the best so far
   when its total quality is more; at equal quality, when it is cheaper, which leaves time for the rest of the frame;
   at equal quality and cost, when its list of indices is smaller as `std::vector` compares them, the first effect
   deciding first. That makes the answer depend on the options alone, not on the order a loop tries the combinations
   in: the counter reaches {1, 0} before {0, 1} (the second figure), and the rule still answers {0, 1}. The totals are
   sums of `double`s, and the same options summed in another order can differ in the last bit, so each comparison
   allows 1e-9. No test checks that tolerance: every test's totals are exact, and with it set to 0 every test still
   passes (`renders/mutations.out`, "choose: no tolerance (passes)"), so it is checked only by reading it.
5. **"Found" is kept apart from the best.** A flag says whether any combination fitted yet. The best list cannot say it
   by being empty: with no effects at all, the one combination is the empty list, and it fits a budget of 0.
6. **The next combination is counting.** Add one to the first effect's index. If it runs past that effect's options, it
   goes back to 0 and carries one into the next effect, as a counter's digits do (the second figure). When the carry
   runs past the last effect, every combination has been tried, and the loop ends.
7. **The answer.** If no combination fitted, nothing; otherwise the best combination.

@figure greedy

@figure counter

@plan
1. `ChooseEffects`: if any effect has no options, return `std::nullopt`.
2. Make the first combination: one index for each effect, all `0u`. Make an empty best combination, a flag saying that
   nothing is found yet, the best quality and the best milliseconds, both `0.0`, and a tolerance of one billionth.
3. Then, over and over: add up, over the effects, the quality of the option the combination names, and its
   `OptionMs()`.
4. If those milliseconds are at most the budget plus the tolerance, and either nothing is found yet, or the quality is
   more than the best quality by more than the tolerance, or the two qualities are within the tolerance and the
   milliseconds less than the best by more than the tolerance, or the qualities and the milliseconds are both within
   the tolerance and the combination is smaller than the best as `std::vector` compares them: keep the combination as
   the best, with its quality and its milliseconds, and note that one is found.
5. Step to the next combination: from the first effect, add one to its index; while an index reaches its effect's
   number of options, set it back to `0u` and go on to add one to the next effect's. When that runs past the last
   effect, leave the loop.
6. After the loop: if nothing was found, return `std::nullopt`; otherwise return the best combination.

@rules
an effect with no options is refused, before anything else | the header: "Empty if an effect has no options". Without the check, the loop would read option 0 of an effect that has none. The test gives two effects, the second empty, and expects nothing. Leaving the check out is caught (`renders/mutations.out`, "choose: empty effect allowed").
every combination is tried, one option index an effect | the header: "Tries every combination". Step 4: the best ratio first ended at quality 4 where large occlusion and shadows fitted for 10. The test expects options 2 and 1 there. The best ratio first, each effect in turn taking its option of the most quality a millisecond that still fits, fails that test, among others (`renders/mutations.out`, "choose: best ratio first"). Keeping the combination with the most total quality a millisecond, and trying the first effect's options only, are each caught too ("choose: best total ratio", "choose: first effect only").
a combination's cost is the sum of its options' `OptionMs` (Step 9), and its quality the sum of their qualities | the header: "the most total quality whose total OptionMs fits". Each effect that traces pays its own fixed cost: with 3 ms fixed and two effects of one ray each, the pair costs 8 ms, not 5, and within 7 ms the test expects only the better one, options 1 and 0. One fixed cost for the whole frame is caught ("choose: one fixed cost a frame").
a combination fits when its cost is at most the budget | the header: "fits within budgetMs". The test's large occlusion and shadows cost exactly the budget, 10 ms, and must fit; with a budget of 0 only the off options fit, and the test expects 0 and 0. A budget overrun allowed is caught ("choose: over budget allowed").
of those that fit: the most total quality; equal quality to the cheaper; equal both, to the smaller list of indices as `std::vector` compares them, the first effect deciding first | the header: "equal quality to the cheaper, then to the smaller index list, the first effect deciding first". The test expects the cheaper of two equal options, the first of two identical ones, and, of options 1 and 0 against 0 and 1, which cost and give the same, 0 and 1. Equal quality not going to the cheaper, ties not going to the smaller list, and the last of equals kept, are each caught ("choose: equal quality not to the cheaper", "choose: ties not to the smaller list", "choose: last of equals").
whether a combination was found is kept apart from the combination | the header: "No effects at all is an empty list, which fits any budget not below 0". The test "No effects at all is an empty choice, and it fits" expects an empty list for a budget of 0, and nothing for a budget of −1. Found taken from an empty list is caught ("choose: found by the list").
none fits: nothing | the header: "Empty ... if no combination fits". If nothing fits, no off option and the cheapest setting over budget, there is no honest answer: the test gives one option of 4 ms and a budget of 3, and expects nothing. The best list returned anyway, empty, is caught ("choose: none fits, an empty list").
the loop ends after the last combination | the counter stops when the carry runs past the last effect; a counter that never carries, or never stops, loops for ever. On Linux the test that called it fails after 10 seconds, saying "ChooseEffects did not return within 10 seconds: an endless loop." A carry that never [[moves]] on is caught that way (`renders/mutations.out`, "choose: the carry never [[moves]] on").

@checks The tests run `ChooseEffects` in a child process on Linux, so a crash (an effect with no options, indexed anyway) or an endless loop (a counter that never carries) fails the test that called it, with a message, after 10 seconds for a loop, and the tests after it still run. In `renders/mutations.out`, the empty effect allowed fails with "ChooseEffects crashed, signal 11", and the carry that never [[moves]] on with "ChooseEffects did not return within 10 seconds". On Windows it runs in the test process, and such a mistake would stop the run (not run on Windows here).

@hint
`std::vector<uint32_t> at(effects.size(), 0u)` is the first combination; `at < best` compares two such lists the way
the rule wants. Keep a `bool found`, the best quality and the best milliseconds beside `best`. `std::fabs` measures
how far apart two totals are. Returning `best` from a function that returns `std::optional<std::vector<uint32_t>>`
wraps it; `std::nullopt` is nothing.

@pseudo
if any effect has no options: return nothing
at = one index for each effect, all 0
best = empty; found = false; bestQuality = 0; bestMs = 0
loop:
    quality = the sum of effects[k][at[k]].quality over every k
    ms = the sum of OptionMs(effects[k][at[k]], cost, width, height)
    sameQ = |quality - bestQuality| <= 1e-9
    sameMs = |ms - bestMs| <= 1e-9
    if ms <= budgetMs + 1e-9 and (not found
            or quality > bestQuality + 1e-9
            or (sameQ and ms < bestMs - 1e-9)
            or (sameQ and sameMs and at < best)):
        best = at; bestQuality = quality; bestMs = ms; found = true
    the next combination, the first index fastest:
        k = 0
        while k < the number of effects:
            add 1 to at[k]
            if at[k] < the number of effects[k]'s options: leave the while
            at[k] = 0; k = k + 1                          (carry)
        if k == the number of effects: leave the loop  (all tried)
if not found: return nothing
return best

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 133)
TestEngine.bat 133
REM this lesson and every one before it
TestEngine.bat 133 upto
```

@tests
Two timings determine the line | two timings
Noisy timings get the least-squares line | least squares
One ray count cannot determine a line | one ray count
A prediction is never negative | never negative
Rays follow resolution and rays per pixel | the rays
A resolution scale of 0 or below traces nothing | no pixels
An option pays its rays, its fixed cost if it traces, and its extra passes | an option's cost
With room to spare, every effect gets its best option | room to spare
With no time at all, everything is off | no time
The best combination, not the best ratio first | every combination
Each running effect pays its own fixed cost | a fixed cost each
Equal quality goes to the cheaper option, then the earlier | ties
An effect with no options, or no combination that fits, is refused | refused
No effects at all is an empty choice, and it fits | nothing to choose
A [[filter]]'s own cost counts against the budget | extra passes

**Done when** all 15 pass, and `TestEngine.bat 133 upto` passes too.

Of 27 small changes to the reference implementation's code for this lesson, 26 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). The one that passed is Step 10's tolerance of 1e-9, which no test
checks (Step 10's idea 4): it is checked only by reading it.

@box At work
Many renderers keep a per-GPU table of costs, measured on each target with timestamps around every pass, and choose quality
settings from it, often again at run time as the frame's other work changes. The choice is made with room to spare, and
the costs are re-measured when drivers, scenes or the structures change, because Step 3's noise is there on every GPU.
@end

# Where this shows up next

- [Lesson 134](lesson:134) is path tracer scaffolding.
