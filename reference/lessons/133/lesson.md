lesson: 133
title: Performance of tracing
emoji: ⏱️
kind: Engine
shape: 4
time: about an hour and a half: ten minutes of warm-up, twenty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 132, about ten minutes. A colleague's Hanika shift leaves every point on its facet. Before you
open a hint, say what sign the dot product of a vertex's normal with the line from the vertex to a point has, for a
point below that vertex's tangent plane.

@fixit 132a

# Before you start

@outcome
A way to choose what a frame can afford to trace: a **cost** fitted to timings, what one **option** of an effect costs,
and the **choice**. It is one option an effect, the most quality that fits a budget. Measured first, on the course's
GPU: Lesson 131's occlusion at 1 to 16 rays a pixel and its edge-aware [[filter]], timed, fitted and chosen from, three
times over. Then `TraceBudget.cpp`, in three steps.

**Time:** about an hour and a half. Ten minutes of warm-up, twenty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ray's cost is measured, not assumed {background}

**What it is for.** A frame has a budget of milliseconds: 16.7 at 60 frames a second. A renderer with traced effects,
Lesson 131's occlusion or Lesson 129's shadows, must choose a setting for each that fits: one ray a pixel or sixteen,
with a [[filter]] after it or without.

**Where it sits.** Three pieces of arithmetic, one build step each:

| Piece | It takes | It gives | Step |
|---|---|---|---|
| the fit, `FitLinearCost` | timings: rays, and the milliseconds they took | a line: a fixed cost, and a cost a million rays | 8 |
| an option, `RaysFor` and `OptionMs` | one setting of one effect, and the line | its rays, and its predicted milliseconds | 9 |
| the choice, `ChooseEffects` | every effect's settings, the line, a budget | one setting an effect | 10 |

The timings come from timestamps around each effect's dispatch, as Lesson 80 measured them. What a ray costs depends on
the GPU, the scene and the driver; what carries from one GPU to another is the method of measuring it.

## Step 2 · Measured: Lesson 131's passes, timed {background}

The two shaders Lesson 131, Step 3 measured, at 128 by 128 pixels. The trace pass shoots a camera ray a pixel. Then
1, 2, 4, 8 or 16 occlusion rays for each pixel whose camera ray hits the floor or the arrow, 12,100 of the 16,384
(arithmetic, `renders/hits133.out`, the floor's outline seen from the eye). The other 4,284 see the sky and trace none.
Then the edge-aware [[filter]] of radius 4.

A program (not in your copy: built from the answer's code and Lesson 131's shaders) timed each setting 15 times and
kept the median ([Lesson 77](lesson:77#step-5): the middle one of the fifteen, sorted). It took the timings in turns,
every setting once, then every setting again, so a slow spell touches them all alike. Then it ran the course's answer
to Steps 8 to 10 on those medians. The first of three runs, made on 18 December 2026 on lavapipe, the course's GPU
(`llvmpipe (LLVM 21.1.7, 256 bits)`, a CPU doing a GPU's work):

@terminal renders/make.out 1-7

@terminal renders/timing.out 1-19 linux same

Only the second submission of each setting's commands is timed; the line in brackets is the first, at one ray a pixel
(Deeper, below). The program ran under validation layer 1.4.357, with a messenger that prints each error the layer
reports: none (`renders/words.out` is empty). How much the layer adds to these times was not measured.

@figure line

One new word: **R²**, how well a line fits. It is the share of the timings' spread about their mean that the line
accounts for: 1 is every point on the line, 0 a line no better than the mean. Here 0.9998: the five medians lie on a
line of 0.188 ms fixed, whatever the rays, and 4.07 ms for each million rays.

- The rays are counted as `RaysFor` (Step 9) counts them, 16,384 pixels times the rays a pixel, though the sky's pixels
  trace none. Counted by the 12,100 pixels that trace, the slope is 5.50 ms a million (`renders/fit133.out`, from its
  own slope of 4.06); the choices do not change, because every option is counted the same way.
- The [[filter]] alone took 0.840 ms, about 3.3 times the one-ray trace (arithmetic). So within 0.8 ms four rays fitted
  (0.454 ms predicted) and one ray filtered (1.095 ms) did not.
- `renders/fit133.py` fits the printed medians again without the answer's code and makes the same choices in all three
  runs (`renders/fit133.out`). Its lines and predictions differ in the last printed digit (run 1's slope 4.06 against
  4.07, one ray 0.254 against 0.255 ms), because the medians it reads are printed rounded.

@linux
The run shown is the Windows one, and this lesson's arithmetic uses its numbers. On Linux, on the same machine, the line was
0.108 ms fixed and 3.83 ms a million rays, R² 0.9998, and the [[filter]] took 0.467 ms. Every option cost less, so each
budget bought more: one ray within 0.2 ms, four rays within 0.4, one ray filtered within 0.8, sixteen within 1.2.
@end

@details Deeper: the timed dispatch is the second
Each setting's commands were submitted twice, and only the second submission was timed. The first dispatch of a new
pipeline took 65.343 ms (the line in brackets), about 250 times the one-ray trace (arithmetic).
[Lesson 80](lesson:80#step-4), Step 4 found the same: time lavapipe spends once, at a pipeline's first dispatch. Timed,
it swamps the rays. Before the second submission was added, the program, with budgets of 2 to 16 ms, got medians of 46
to 65 ms whatever the rays. Its R² was 0.0635 to 0.0881, its slope negative (`renders/timing-nowarmup.out`).
@end

## Step 3 · Measured: three runs {background}

@terminal renders/timing.out 20-57 linux same

The same program, three times. The line [[moved]], 3.58 to 4.07 ms a million rays, R² 0.9973 to 0.9998; the [[filter]],
0.822 to 0.887 ms. Within 1.2 ms, runs 1 and 2 chose one ray filtered: sixteen rays were predicted at 1.254 and 1.238
ms. In run 3 sixteen rays were predicted at 1.128 ms, fitted, and were chosen. A budget near an option's cost is decided
by noise: take the median of several timings, choose with room to spare, and time again on the GPU that will run the
frame. These are lavapipe's timings: another GPU's are measured on that GPU.

@linux
On Linux the three runs made the same choices: 3.83 to 3.98 ms a million rays, R² 0.9998 to 0.9999, the [[filter]] 0.467 to
0.491 ms. No option's cost lay as near a budget as the sixteen rays' did on Windows.
@end

## Step 4 · The choice: every combination {background}

A frame has several effects, each with its options, off among them. The choice is one option each: the most total
quality whose total cost fits. Taking the best quality a millisecond first, effect by effect, can end with less:

@figure greedy

## Step 5 · Least squares, by numbers {background}

The fit is **least squares**: of all straight lines, the one whose misses (each timing less the line at its ray count),
squared and added up, come to the least. Its slope and its fixed part come from two sums. Three timings, the ones the
test "Noisy timings get the least-squares line" uses, x the rays in millions:

| x | ms | x − mean x | ms − mean ms | the two multiplied | (x − mean x)² |
|---|---|---|---|---|---|
| 1 | 2.0 | −1.333 | −2.667 | 3.556 | 1.778 |
| 2 | 4.1 | −0.333 | −0.567 | 0.189 | 0.111 |
| 4 | 7.9 | 1.667 | 3.233 | 5.389 | 2.778 |
| mean 2.333 | mean 4.667 | | | sum 9.133 | sum 4.667 |

The slope is the first sum over the second: 9.133 / 4.667 = 1.957 ms a million rays. The line passes through the point
of the means, so the fixed part is 4.667 − 1.957 × 2.333 = 0.1 ms. The line through the first and last timings alone
would have slope 1.967: least squares uses every timing. (All of it arithmetic.)

A slope needs two different ray counts at least: timing one setting twice says how noisy it is, not how the cost grows.

## Step 6 · An option's cost, by numbers {background}

An **option** is one way to run one effect: its rays a pixel, its resolution scale (a fraction of each [[axis]]), the
milliseconds of its passes that trace nothing (`extraMs`), and its quality. Step 2's five, on run 1's line:

| Option | Rays a pixel | Rays at 128 by 128 | `extraMs` | Predicted | Quality |
|---|---|---|---|---|---|
| off | 0 | 0 | 0 | 0 | 0 |
| one ray | 1 | 16,384 | 0 | 0.255 ms | 0.153 |
| four rays | 4 | 65,536 | 0 | 0.454 ms | 0.660 |
| one ray, filtered | 1 | 16,384 | 0.840 ms | 1.095 ms | 0.820 |
| sixteen rays | 16 | 262,144 | 0 | 1.254 ms | 0.873 |

One option followed through, one ray filtered: 16,384 rays are 0.016384 million; the line gives 0.188 + 4.07 × 0.016384
= 0.255 ms; the [[filter]]'s 0.840 ms is added, 1.095 ms. Off traces no rays and runs no tracing dispatch, so it pays
nothing, not even the fixed 0.188 ms.

The quality is 1 − error / 15, the error against 1,024 rays from [Lesson 126](lesson:126#step-2), Step 2 (four rays 5.1,
sixteen 1.9) and [Lesson 131](lesson:131#step-3), Step 3 (one ray 12.7, one ray filtered 2.7). 15 is above the worst
error, 12.7, so every quality lies between 0 and 1; any such scale would do (`TraceBudget.hpp` calls quality "the
renderer's own scale").

With two effects, each that traces pays its own fixed part, a dispatch each: two cheap effects can cost more than
one dear one.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/TraceBudget.cpp` (new) | the fit; an option; the choice | 8 to 10 |

Given: `frg/include/RayTracing/TraceBudget.hpp`, with `CostSample` (`rays`, `milliseconds`), `LinearCost` (`fixedMs`,
`msPerMillionRays`) and `EffectOption` (`name`, `raysPerPixel`, `resolutionScale`, `extraMs`, `quality`, in that
order), all in the namespace `FRG::RayTracing`. Start the new file with the module's `Pch.hpp`, then
`RayTracing/TraceBudget.hpp`. Run `TestEngine.bat 133` before writing anything. No test passes; 15 wait:

@terminal sim/step-0.txt 4-49

# Part 3 · Build it

## Step 8 · The fit {think sim=8} `std::optional<LinearCost> FitLinearCost(const std::vector<CostSample>& samples);   double PredictMs(const LinearCost& cost, double rays) noexcept;`

`FitLinearCost` takes timings and returns Step 5's least-squares line through them, or nothing when they cannot fix
one. `PredictMs` reads a line at a ray count.

```
std::vector<CostSample> two{{1e6, 3.0}, {3e6, 7.0}};      // 1 and 3 million rays, in 3 and 7 ms
std::optional<LinearCost> a = FitLinearCost(two);       // a: fixedMs 1, msPerMillionRays 2
std::vector<CostSample> noisy{{1e6, 2.0}, {2e6, 4.1}, {4e6, 7.9}};
std::optional<LinearCost> b = FitLinearCost(noisy);     // b: fixedMs 0.1, msPerMillionRays 1.957 (13.7 / 7)
std::vector<CostSample> same{{2e6, 4.0}, {2e6, 4.4}};
std::optional<LinearCost> c = FitLinearCost(same);      // c: empty: one ray count, timed twice
double p = PredictMs(*b, 3e6);                          // p: 5.971: 0.1 + 1.957 x 3
double q = PredictMs(LinearCost{-0.5, 1.0}, 0.0);       // q: 0, not -0.5
```

**The contract.** `FitLinearCost` is empty when the samples hold fewer than two different ray counts; otherwise it is
Step 5's line, x being `rays / 1e6`. `PredictMs` is `fixedMs + msPerMillionRays × rays / 1e6`, or 0
where that is below 0.

| The call | It returns | Why |
|---|---|---|
| `FitLinearCost({})` | empty | no samples: no ray count differs |
| `FitLinearCost({{1e5, 4.0}, {1e5, 4.1}, {1e5, 4.2}})` | empty | one ray count, 100,000, timed three times |
| `PredictMs(LinearCost{-0.5, 1.0}, 2e6)` | 1.5 | −0.5 + 2, above 0: kept |

@byhand
Q: A version decides "no line" after the means, by whether the sum of (x − mean x)² is 0. What does it return for the table's second row?
A: A line, where there is none. 0.1 is not exact in binary: the mean of three x of 0.1 comes out 0.10000000000000002, so the sum is about 6e-34, not 0, and the slope is noise divided by it.
Q: Run 1's line from Step 2: 0.188 ms fixed, 4.07 a million rays. What does `PredictMs` give for eight rays a pixel, 131,072 rays?
A: About 0.721 ms: 0.188 + 4.07 × 0.131072. Step 2's median at eight rays was 0.728 ms: the line misses it by 0.007 ms.
Q: A version returns the sum without the check against 0. What is `q`?
A: −0.5: no rays, predicted to take negative time.

**Also required.** `FitLinearCost({})` reads no sample: there is none.

**Write** `frg/src/RayTracing/TraceBudget.cpp`, with the namespace, `FitLinearCost` and `PredictMs`.

@details Need a reminder? std::optional
`std::optional<LinearCost>` holds a `LinearCost` or nothing. `return std::nullopt;` returns nothing, and returning a
`LinearCost` wraps it. The caller asks `a.has_value()` and reads `a->fixedMs` or `*a`. Lesson 06's `SelectBestDevice`
returns one.
@end

@nudge
Before any arithmetic: what must be true of the ray counts for a slope to exist, and how do you find out without
reading a sample that may not be there?

@nudge
Step 5's table: what must you know before you can fill in its third and fourth columns? How many passes over the
samples does that make?

@mine

@seen

## Step 9 · An option {think sim=9} `uint64_t RaysFor(const EffectOption& option, uint32_t width, uint32_t height) noexcept;   double OptionMs(const EffectOption& option, const LinearCost& cost, uint32_t width, uint32_t height) noexcept;`

`RaysFor` counts the rays one option traces at a resolution. `OptionMs` predicts what the option costs, Step 6's sum.

```
EffectOption half{"half", 2u, 0.5f, 0.0, 1.0};       // 2 rays a pixel at half scale, no extra pass, quality 1
uint64_t a = RaysFor(half, 1920u, 1080u);            // a: 1,036,800: 960 x 540 pixels x 2
uint64_t b = RaysFor(half, 1921u, 1080u);            // b: 1,036,800: 960.5 rounds down to 960
LinearCost line{3.0, 1.0};                           // 3 ms fixed, 1 ms a million rays
EffectOption filtered{"filtered", 1u, 1.0f, 2.0, 1.0};
double c = OptionMs(filtered, line, 1000u, 1000u);   // c: 6: a million rays, 3 + 1, and the 2 ms extra
EffectOption filterOnly{"filter only", 0u, 1.0f, 2.0, 1.0};
double d = OptionMs(filterOnly, line, 1000u, 1000u); // d: 2: no rays, so no fixed cost; the 2 ms extra
```

**The contract.** `RaysFor` is each [[axis]] scaled and rounded down, multiplied together and by `raysPerPixel`; 0 for
a scale of 0 or below. `OptionMs` is Step 6's sum for the option: what its rays cost on the line, plus `extraMs`.

| The call | It returns | Why |
|---|---|---|
| `RaysFor`, 4 rays a pixel at scale 0, 1,920 by 1,080 | 0 | no pixels |
| the same at scale −0.5 | 0 | taken as 0 |
| 1 ray a pixel at scale 1, 1,920 by 1,080 | 2,073,600 | every pixel |
| 0 rays a pixel at scale 1, 1,920 by 1,080 | 0 | an option that traces nothing |
| 1 ray a pixel at scale 1, 65,536 by 65,536 | 4,294,967,296 (2³²) | multiplied in 64 bits |
| `OptionMs` of 0 rays a pixel, no extra, on `line` at 1,000 by 1,000 | 0 | no rays: no fixed part |
| `OptionMs` of 1 ray a pixel, no extra, on `line` at 1,000 by 1,000 | 4 | 3 + 1 |

@figure option

@byhand
Q: A version multiplies as `uint32_t(w) * uint32_t(h) * option.raysPerPixel`. What does it return for the 65,536 row?
A: 0: 2³² does not fit in 32 bits, and the product wraps to 0.
Q: A version returns `PredictMs` of the rays plus `extraMs`, without asking whether there are rays. What is `d`?
A: 5: the fixed 3 ms, paid by an option that runs no tracing dispatch, and the 2.
Q: Four rays a pixel at a scale of 0.3, at 128 by 128, no extra pass, on run 1's line. What does `OptionMs` return?
A: About 0.2115 ms: 128 × 0.3 is 38.4, rounded down to 38; 38 × 38 × 4 is 5,776 rays; 0.188 + 4.07 × 0.005776.

**Write** `RaysFor` and `OptionMs`.

@details Need a reminder? A double converted to an integer
`uint64_t(960.5)` is 960, and `uint64_t(0.7)` is 0: the conversion drops the fraction, which for a number of 0 or
more rounds down.
@end

@nudge
Turning a `double` of −1 or below into an unsigned integer is undefined behaviour in C++. What must the scale be,
then, before it meets the width?

@nudge
Which of the three numbers you multiply must already be 64 bits wide when the multiplication starts?

@mine

@seen

## Step 10 · The choice {think sim=10} `std::optional<std::vector<uint32_t>> ChooseEffects(const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost, uint32_t width, uint32_t height, double budgetMs);`

`ChooseEffects` takes a frame's effects, each a list of options, the line, the resolution and a budget, and returns one
option index an effect: Step 4's best combination.

```
std::vector<std::vector<EffectOption>> effects{
    {{"off", 0u, 1.0f, 0.0, 0.0}, {"small", 2u, 1.0f, 0.0, 3.0}, {"large", 8u, 1.0f, 0.0, 9.0}},   // occlusion
    {{"off", 0u, 1.0f, 0.0, 0.0}, {"shadows", 2u, 1.0f, 0.0, 1.0}}};                            // shadows
LinearCost line{0.0, 1.0};   // at 1,000 by 1,000, an option's rays a pixel are its milliseconds
std::optional<std::vector<uint32_t>> a = ChooseEffects(effects, line, 1000u, 1000u, 10.0);
// a: {2, 1}: large and shadows, 10 ms, quality 10
std::optional<std::vector<uint32_t>> b = ChooseEffects(effects, line, 1000u, 1000u, 0.0);
// b: {0, 0}: only the two offs fit
std::optional<std::vector<uint32_t>> c = ChooseEffects(effects, LinearCost{3.0, 1.0}, 1000u, 1000u, 7.0);
// c: {1, 0}: small alone, 5 ms; small and shadows would be 10, each paying the 3 ms fixed
```

Every combination is tried, in the order a counter counts, the first effect's index turning fastest:

@figure counter

**The contract.** Empty if any effect has no options. Otherwise, of every combination whose summed `OptionMs` is at most
`budgetMs`, the most summed quality; equal quality to the cheaper; equal both to the smaller list as `std::vector`
compares them; empty if none fits.

| The call | It returns | Why |
|---|---|---|
| two effects, the second with no options | empty | refused before anything else |
| one effect with one option of 4 ms, within 3 ms | empty | none fits |
| no effects at all, within 0 ms | `{}`, an empty list | the one combination, of nothing, costs 0 and fits |
| no effects at all, within −1 ms | empty | not even that fits |
| the example's `effects` and `line`, within 100 ms | `{2, 1}` | room to spare: each effect's best |
| one effect, options of 4 and 2 ms, both quality 2, within 10 ms | `{1}` | equal quality: the cheaper |
| one effect, two options alike, within 10 ms | `{0}` | equal both: the smaller list |

@byhand
Q: A version takes, effect by effect, the option of the most quality a millisecond that still fits. What is `a`?
A: {1, 1}, quality 4 in 4 ms: small occlusion's 1.5 a millisecond beats large's 1.125, and the shadows then fit. Step 4's figure.
Q: Two effects, each off or an option of 2 ms and quality 1, within 3 ms: either alone fits, at the same cost and quality. What does `ChooseEffects` return, and what does a version that keeps the later of equals (`at > best`) return?
A: {0, 1}, the smaller list; the version, {1, 0}. The counter tries {1, 0} first, and the order of trying must not decide.
Q: Step 3's run 3: 0.188 ms fixed, 3.58 a million rays, the [[filter]] 0.822 ms. Which of Step 6's options is chosen within 1.1 ms?
A: One ray filtered, index 3: predicted at 1.068 ms in run 3's terminal, it fits; sixteen rays' 1.128 does not; of what fits, its quality, 0.820, is the most.
Q: A version returns the best list whether or not a combination fitted. What does it return for the table's second row?
A: An empty list, `{}`: "nothing to run", where the answer is "nothing fits".

**Also required.** Refuse an effect with no options before the loop: the loop reads option 0 of every effect. Without
that check the test "An effect with no options, or no combination that fits, is refused" crashes. It prints doctest's
words for an access violation (exception 0xC0000005), "SIGSEGV - Segmentation violation signal"
(`renders/mutations.out`, "choose: empty effect allowed"). A counter whose carry never [[moves]] on to the next index
never ends, and neither does the test run ("choose: the carry never [[moves]] on", stopped after 120 seconds). The sums
are compared with a tolerance of 1e-9, since the same options summed in another order can differ in the last bit. Every
test's totals are exact, and with a tolerance of 0 every test still passes ("choose: no tolerance (passes)"). So the
tolerance is checked only by reading your code.

**Write** `ChooseEffects`.

@details Need a reminder? Two vectors compared
`a < b` on two `std::vector<uint32_t>` compares them element by element, the first difference deciding:
`{0, 1} < {1, 0}`, since 0 is less than 1 at index 0.
@end

@nudge
What tells you, after the loop, that something fitted, given that the best list may rightly be empty?

@nudge
When the carry runs past the last effect, has the last combination been judged yet? Where in the loop must the step
to the next combination go?

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson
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

**Done when** all 15 pass, and `TestEngine.bat 133 upto` passes too. Here, with the course's answer, `upto` gave
1,231 of 1,231 passing, and 7 GPU tests skipped that the course's GPU cannot run.

Of 27 small changes to the [[reference]] implementation's code for this lesson, 25 fail a test, one makes the run never
end (the carry), and one passes: the tolerance, checked only by reading (`renders/mutations.py`,
`renders/mutations.out`; its counts are of 19 tests: these 15 and the 4 of `frg/tests/TestCraft.cpp`, built with
them).

@box At work
A renderer can keep a per-GPU table of costs, measured on each target with timestamps around every pass, and choose
quality settings from it, again at run time as the frame's other work changes. The choice is made with room to
spare, and the costs are measured again when drivers, scenes or the structures change, because Step 3's noise is there
on every GPU.
@end

# Where this shows up next

- [Lesson 134](lesson:134) is path tracer scaffolding.
