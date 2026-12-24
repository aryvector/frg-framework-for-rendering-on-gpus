lesson: 149
title: Reservoir validation
emoji: 🩺
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 148, about ten minutes. A colleague's double buffer has every frame reading the results of the
frame two before it. Before you open a hint, say which part of the buffer frame 3 writes, and which part frame 2 wrote.

@fixit 148a

# Before you start

@outcome
Two tools for the questions Lessons 145 to 148 kept asking by hand. **Is every reservoir sane?** `ValidateReservoirs`
checks a buffer read back from the GPU against five rules. **Is the renderer biased?** One render cannot say.
`EstimateBias` takes the means of several renders with different seeds and says how far their average is from the exact
answer, counted in its own uncertainty. `RendersToDetect` says how many renders a bias of a given size needs to show.
Measured first: Lesson 148's Part 1 renderer, six renders, through both tools, then four broken renderers. Then
`ReservoirValidation.cpp`, in three steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two questions about a renderer {background}

A ReSTIR renderer keeps a reservoir for every pixel and passes it on: to its neighbours in the same frame, and to itself
in the next. That makes two kinds of failure.

- **A bad reservoir spreads.** A NaN (not a number: what 0 / 0 gives) as `W`, combined into a neighbour's reservoir,
  can make that neighbour's sum and `W` NaN (Step 5 says when). The next frame carries it on. Step 5 puts one NaN into
  one pixel of one frame: in five renders of six, eight frames later, hundreds more pixels are black.
- **A biased renderer looks fine.** Each render is noisy, and a bias of a percent hides inside the noise. In Lesson 148,
  Step 3, one render put band D at 0.2617, 1.2% above the exact 0.2586; over six seeds every band averaged within 0.4%.
  Whether 1.2% was bias or noise, one render could not say.

## Step 2 · Five rules for a reservoir {background}

A reservoir on the GPU is Lesson 145's `GpuReservoir`, 16 bytes. It holds the light it kept (`sample`), the sum of the
weights it saw (`weightSum`), how many candidates that was (`count`), and the contribution weight `W`
(`contributionWeight`). Five rules say a reservoir is sane:

@figure rules

Each rule points at a different bug upstream. An empty reservoir, all zeros, breaks none: Lesson 145's
`FinalizeReservoir` leaves `W` 0 when nothing was kept, and a pixel can keep nothing.

## Step 3 · Bias, from several renders {background}

A render's band mean differs from the exact value by noise, and perhaps by bias. Noise changes with the seed; bias does
not. So render several times with different seeds and look at the means together:

@figure bias

- Their **spread** says how much one render's mean wanders. As Lesson 136, Step 2 showed, an average of `n` independent
  values wanders by one value's spread over `sqrt(n)`. That is the average's **standard error**.
- **z** is the bias counted in standard errors: `(mean - exact) / standard error`. Past 3, the bias is called
  **significant**. A `z` just past 3 from six renders says: render more before you decide.

Two cases have no spread to divide by: one render, and renders that are all the same. Step 9 deals with both.

@details Deeper: how often noise alone passes 3
If the spread were known exactly, noise alone would put `|z|` past 3 one time in 370: the two tails of the bell curve
past 3 standard deviations. Measured from six renders, the spread is itself uncertain, and noise alone passes 3 about
one time in 33 (Student's t with 5 degrees of freedom). Both are arithmetic, not measured here.
@end

## Step 4 · Measured: Lesson 148's Part 1 renderer, six times {background}

Lesson 148's Part 1 shader (Steps 1 to 4 there: a program in plain Vulkan on Lesson 146's floor, box and 32 lights).
Its push constants gain a seed, `{pass, frame, seed}`, that shifts its random numbers. Six renders, seeds 0 to 5, 8
frames of two passes each. Each band's six means went through `EstimateBias`, and its reservoirs, read back,
through `ValidateReservoirs`. The program, `renders/measure149.cpp`, is in your copy; its shader holds Lesson 148's
answer and is not. What it printed, `renders/make.out`:

@terminal renders/make.out 1-25

- **The means.** Seed 0 is Lesson 148's Step 3 render; the other five put band D between 0.2565 and 0.2593. Every
  band's z is between -0.61 and +1.21: no bias that six renders can see.
- **The reservoirs.** 147,456 a band (3 parts x 8,192 pixels x 6 renders), and not one broke a rule. The cap, 672, is
  the most a final reservoir can stand for. Its own 8 candidates plus a history capped at 160 is 168, and it combines
  three neighbours of up to 168 each, 4 x 168 in all.
- **The renders a bias needs.** With a 1% bias, 0.0026, z reaches 3 on average after 3 to 8 renders; with a 0.1% bias,
  after 257 to 724. "On average": z's noise is as likely to put it below 3 as above. So at that count, a bias of that
  size comes out significant about one time in two (arithmetic, for a spread known exactly).

The program ran on the course's GPU, lavapipe (a software GPU), with the validation layer of the Vulkan SDK 1.4.357
(make.out does not print the layer's version). `layer: nothing` is the program's own messenger: it takes errors only,
lets every call go on, and heard none.

## Step 5 · Measured: four broken renderers {background}

The same six renders, the shader changed one way at a time:

- the count after a combine not summed (Lesson 148, Step 4's first change, which leaves out
  `into.count = before + other.count`, so each combine counts 1);
- `W` finalised with its sign turned round;
- the history's count no longer capped at 160 before it is combined.

@terminal renders/make.out 26-66

And one NaN. The given shader, but frame 0's candidate reservoir at pixel (224, 64), in band D, given a NaN `W` before
it is stored:

@terminal renders/make.out 67-85

@image 149-given.png,149-nan.png Seed 1, the last of 8 frames. Left: as given. Right: one NaN W at pixel (224, 64) in frame 0. Bands A to D, left to right.

@figure tools

- **The combined count not summed.** Every reservoir obeys every rule, yet bands B to D came out about 0.85 against
  0.2586, z +178 to +315. Only the bias sees it.
- **W's sign wrong.** Band A went black in every render: six identical means of 0, no spread, and z minus infinity, one
  of Step 3's two cases, for real. Band B came out 0.2158, 17% too dark, z -43. Every reservoir in A to C, and all but
  493 in D, broke the rule `negative`.
- **The history cap left out.** In band D, 147,417 reservoirs of 147,456 stood for more than 672 candidates. The bias
  stayed within the noise, z +1.22: where nothing in the scene changes, old candidates are as good as new ones. Only
  the reservoirs show it.
- **One NaN.** In five renders of six, 1,110 to 2,168 of band D's 24,576 reservoirs ended NaN, and 588 to 991 more
  of its pixels black than as given; z, -4.37, saw it too. `firstBad` pointed at render 1, pixel (211, 42), 22 rows
  above the pixel the NaN began at: where to start reading, not where the fault began.

@details Deeper: how each broken renderer went wrong
The shader combines and finalises as Lesson 145's `CombineReservoirs` and `FinalizeReservoir` do, line for line.

**W's sign wrong**, band B: a negative `W` offered to a neighbour makes a negative sum. A negative sum divided again
with the wrong sign is positive, so band B is too dark but not black.

**The history cap left out.** In band C a reservoir gains 8 candidates a frame, 64 after 8 frames: the cap of 160 never
comes into it, and band C did not change. In band D each frame also combines up to three neighbours, so the most a
reservoir can stand for grows more than fourfold a frame: 8,272 in the first bad reservoir. The cap is there for scenes
that change, so that a light which [[moved]] is not outvoted by hundreds of frames of history.

**One NaN.** A NaN `W` offered to a reservoir that has already kept a light makes its sum NaN. Nothing can be kept after
that, since `u x NaN < weight` is false. Its `W`, the NaN sum over a real target, is NaN too. The pixel itself
combines its own reservoir first, keeps nothing, and Lesson 145's rule leaves its `W` 0. So the NaN spreads only through
a neighbour that draws that pixel in frame 0 having already kept a light. In render 0 no reservoir held a NaN at the
end, and band D came out darker by 0.0001; renders 1 to 5, by 0.034 to 0.057, each by its own amount. `firstBad` is the
first bad reservoir in the buffer's order: render by render, then part by part, then row by row.
@end

## Step 6 · What the framework decides {background}

Steps 1 to 5 come down to three questions, each answered by one function of the framework:

- Is every reservoir sane?
- How far is the average of several renders from the exact answer?
- How many renders does a bias of a given size need?

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/ReservoirValidation.cpp` (new) | the five rules; the bias as z; the renders a bias needs | 8 to 10 |

The file starts with the module's `Pch.hpp`, then `PathTracing/ReservoirValidation.hpp`, and its functions go in the
namespace `FRG::PathTracing`. `ReservoirValidation.hpp` is given, with the two structs the functions return. Run
`TestEngine.bat 149` before writing anything. All 8 tests wait, for three functions:

@terminal sim/step-0.txt 23-31

# Part 3 · Build it

## Step 8 · Every reservoir {think sim=8} `ReservoirHealth ValidateReservoirs(std::span<const GpuReservoir> reservoirs, uint32_t lightCount, uint32_t countCap);`

`ValidateReservoirs` checks every reservoir of a buffer read back from the GPU against Step 2's five rules, for a scene
of `lightCount` lights and a history cap of `countCap`. `reservoirs` is a `std::span`: a [[view]] of the caller's array,
read with `size()` and `[i]` as a vector is.

It returns a report, a `ReservoirHealth` (in the header). Its fields: `checked`, the five rules' counts (`notFinite`,
`negative`, `lightOutOfRange`, `countOverCap`, `weightWithoutCount`), `bad`, the reservoirs that broke at least one,
and `firstBad`, the index of the first of those. A default `ReservoirHealth` has every count 0 and `firstBad`
`UINT64_MAX`, the largest `uint64_t`, meaning "none".

```
const float nan = std::numeric_limits<float>::quiet_NaN();   // nan: a NaN, as a broken shader stores one
std::vector<GpuReservoir> rs{{3, 1.5f, 8, 0.4f},             // rs[0]: light 3, sum 1.5, count 8, W 0.4: sane
                             {0, 0.0f, 0, 0.0f},             // rs[1]: all zeros, a pixel that kept nothing: sane
                             {1, 1.0f, 4, nan},              // rs[2]: W NaN
                             {50, -1.0f, 500, 0.5f}};        // rs[3]: light 50, sum -1, count 500, W 0.5
ReservoirHealth h = ValidateReservoirs(rs, 32, 160);         // h: checked 4, notFinite 1, negative 1,
                                                             //    lightOutOfRange 1, countOverCap 1, bad 2, firstBad 2
```

`rs[3]` broke three rules and counts once in `bad`. `rs[2]`'s NaN breaks only the first rule: the light is asked about
only while `W` is above 0, and so is a count of 0; a NaN is not above 0. The cap is asked whatever `W` is.

**The contract.** Each rule of Step 2's figure that a reservoir breaks adds 1 to that rule's count. A reservoir that
broke any adds 1 to `bad` once; the first such sets `firstBad`. Every reservoir adds 1 to `checked`.

More cases, each a reservoir alone, against 32 lights and a cap of 160:

| The reservoir (light, sum, count, W) | What it counts | Why |
|---|---|---|
| `{0xFFFFFFFF, 0, 0, 0}` | nothing | `W` 0: the light may be anything; some renderers mark "kept nothing" so |
| `{31, 2, 160, 1.2}` | nothing | light 31 is the last of 32; a count of exactly the cap is allowed |
| `{32, 1, 4, 0.5}` | `lightOutOfRange` | 32 lights are 0 to 31 |
| `{1, inf, 4, 0.5}` | `notFinite` | the sum is asked too |
| `{40, 1, 0, -0.5}` | `negative`, only | the light and a count of 0 matter only while `W` is above 0 |
| `{1, 1, 999, 0}` | `countOverCap` | a count past the cap means the cap was not applied, whatever was kept |
| `{1, 1, 0, 0.5}` | `weightWithoutCount` | a weight that stands for no candidates |

@byhand
Q: A version asks "not finite" as `W > 1e30f || weightSum > 1e30f`. What does it report for `rs`?
A: `notFinite` 0, `bad` 1, `firstBad` 3: every comparison with a NaN is false, so `rs[2]` passes as sane. The tests "Each problem is found, and counted" and "Faults the GPU itself makes are found" fail (`renders/mutations.out`, "validate: NaN by comparison").
Q: A version sets `firstBad` for every bad reservoir. What is `h.firstBad`?
A: 3, the last bad one. The same two tests fail ("validate: the last bad remembered").
Q: A version asks about the light whatever `W` is. What does it count for `{0xFFFFFFFF, 0, 0, 0}`?
A: `lightOutOfRange` 1 and `bad` 1: an empty reservoir reported as a fault. "A sane buffer is healthy, empty reservoirs included" fails, and so does "Each problem is found, and counted" ("validate: light checked without W").
Q: A version counts a count of the cap or more as over it. What does it count for `{31, 2, 160, 1.2}`?
A: `countOverCap` 1: the most a reservoir may stand for, reported as a fault. "A sane buffer is healthy, empty reservoirs included" fails ("validate: >= cap").

**Write** `ValidateReservoirs`, the first function of the new `ReservoirValidation.cpp`.

@details Need a reminder? std::isfinite
`std::isfinite(x)`, from `<cmath>`, is true for an ordinary number and false for a NaN and for either infinity. A NaN
compares false with everything: `nan < 0`, `nan > 0` and `nan == nan` are all false.
@end

@nudge
A NaN `W`: which of your five questions can see it, if each is asked with `<` or `>`?

@nudge
A reservoir breaks three rules. How many times may it reach `bad`, and how do you tell whether it is the first?

@mine

@seen Four of 8: the three tests of hand-made buffers, and the GPU test, whose 1,024 reservoirs a compute shader wrote in eight kinds, six of them faults, breaking five rules.

## Step 9 · The bias, as z {think sim=9} `BiasEstimate EstimateBias(std::span<const double> renderMeans, double exact, double threshold = 3.0);`

`EstimateBias` takes one band's means from several renders, each with its own seed, and the exact answer, and says
whether the renderer is biased, by Step 3's method. It returns a `BiasEstimate` (in the header): `renders`, `mean`, the
mean of the means, `standardError`, `bias`, the mean less `exact`, `z`, and `significant`. A default one has every
number 0 and `significant` false.

One estimate, by numbers: five renders' means against an exact 1.0. Their mean is 1.1, so the bias is 0.1.

| The means | 1.10 | 1.12 | 1.08 | 1.11 | 1.09 | |
|---|---|---|---|---|---|---|
| less the mean, 1.1 | 0 | 0.02 | -0.02 | 0.01 | -0.01 | |
| squared | 0 | 0.0004 | 0.0004 | 0.0001 | 0.0001 | sum 0.001 |

The spread divides the sum by one less than the number of means, 4: 0.00025, whose square root is 0.0158. The
standard error is that over the square root of 5: 0.0070711. z is 0.1 / 0.0070711, 14.142.

```
std::vector<double> means{1.10, 1.12, 1.08, 1.11, 1.09};   // five renders' means of one band
BiasEstimate e = EstimateBias(means, 1.0);                  // e: renders 5, mean 1.1, standardError 0.0070711,
                                                            //    bias 0.1, z 14.142, significant
BiasEstimate f = EstimateBias(means, 1.2);                  // f: bias -0.1, z -14.142, significant: too dark
BiasEstimate g = EstimateBias(means, 1.0, 20.0);            // g: z 14.142, not significant: not past 20
```

**The contract.** With fewer than two means, `standardError` is infinite and `z` 0; otherwise `standardError` is the
spread (over `n - 1`) over `sqrt(n)`, `z` is `bias / standardError`, signed, and `significant` is `|z| > threshold`.

More cases. The first is rounding: three renders of 0.8 average to 0.8000000000000002 in `double`, and their standard
error, about 8e-17, makes z 1.4 out of nothing. So a standard error within `tiny`, 1e-12 times the larger of 1 and
`|mean|`, counts as none: then `z` is 0 if `|bias|` is within `tiny` too, else infinite with the bias's sign.

| The means, against `exact` | The result | Why |
|---|---|---|
| none, against 1.0 | `standardError` infinite, `z` 0, not significant | nothing to average |
| `{1.5}`, against 1.0 | `mean` 1.5, `bias` 0.5, `standardError` infinite, `z` 0, not significant | one render has no spread |
| `{0.8, 0.8, 0.8}`, against 0.8 | `z` 0, not significant | no spread, and no bias past the crumb |
| `{0.8, 0.8, 0.8}`, against 0.7 | `z` infinity, significant | no spread, and a real bias |
| `{0.8, 0.8, 0.8}`, against 0.9 | `z` minus infinity, significant | too dark, as `W`'s sign wrong was in Step 5 |
| three of 987,654.3, against 987,654.3 | `z` 0 | a standard error of about 8e-11: crumbs grow with the values |
| `{1, 3}`, against -1 | `z` exactly 3, not significant | on the threshold is not past it |
| `{1, 2, 3, 4, 5}`, against 3 | `standardError` 0.7071, `z` 0, not significant | noisy, but not biased |

@byhand
Q: A version divides the summed squares by `n`, not `n - 1`. What standard error does it give for means 1 to 5?
A: 0.6325, where the test "An unbiased renderer: renders scatter around the answer" expects 0.7071. That test and the biased one fail (`renders/mutations.out`, "bias: divide by n").
Q: A version counts only a standard error of exactly 0 as no spread. What is `z` for three renders of 0.8 against 0.8?
A: 1.4: the bias's crumb, 1.1e-16, over the standard error's, 7.9e-17. "One render cannot show bias; identical renders are a special case" fails ("bias: no [[tolerance]] for crumbs").
Q: A version decides `significant` by `z > threshold`. Is `f` significant?
A: No: -14.142 is not above 3, and a renderer 14 standard errors too dark passes. "A biased renderer: renders agree with each other, not with the answer" fails ("bias: the sign of z kept").

**Also required.** `mean` and `bias` are set for one render too. No test reads them then, and a version that sets them
after the one-render return passed every test ("bias: no bias for one render (passes)"). So this is checked only by
reading your code.

**Write** `EstimateBias`.

@details Need a reminder? Infinity in a double
`std::numeric_limits<double>::infinity()`, from `<limits>`, is a `double` holding infinity; times `-1.0` it is minus
infinity. It compares as you would expect: infinity is above every number, and its `std::fabs` is infinity again.
@end

@nudge
For one render, which numbers can you still work out, and which would divide by 0?

@nudge
`renderMeans.size()` is a `size_t`, which cannot go below 0. What is `size() - 1` for no means at all?

@nudge
Three equal means: is your standard error exactly 0? What happens to `z` if it is not?

@mine

@seen Seven of 8: the unbiased and biased renderers, and the special cases.

## Step 10 · The renders a bias needs {think sim=10} `uint32_t RendersToDetect(double bias, double perRenderSpread, double threshold = 3.0) noexcept;`

`RendersToDetect` says how many renders a bias of a given size needs before it shows, one render's mean spreading by
`perRenderSpread`. It turns Step 9 round: with `n` renders the standard error is the spread over `sqrt(n)`, so `z` is
`|bias| x sqrt(n) / spread`. That reaches the threshold when `n` is `(threshold x spread / |bias|)^2`. This page calls
that number, before any rounding, `needed`.

```
uint32_t a = RendersToDetect(0.001, 0.002);     // a: 36: (3 x 0.002 / 0.001)^2
uint32_t b = RendersToDetect(-0.001, 0.002);    // b: 36: the bias's size counts, not its sign
uint32_t c = RendersToDetect(0.0008, 0.0022);   // c: 69: needed is 68.0625, rounded up
uint32_t d = RendersToDetect(0.005, 0.001);     // d: 2: needed is 0.36, but one render has no spread
uint32_t e = RendersToDetect(0.0, 0.1);         // e: UINT32_MAX: a bias of 0 never shows
uint32_t f = RendersToDetect(0.001, 100.0);     // f: UINT32_MAX: needed is 9e10, past 32 bits
uint32_t g = RendersToDetect(0.001, 0.05);      // g: 22500
```

`g` sits on a boundary. On paper `needed` is 22,500 exactly; in `double` it lands a hair above:

| Worked in `double` | On paper | In `double` |
|---|---|---|
| `(3 x 0.05 / 0.001)^2` | 22,500 | 22,500.000000000007, whose next whole number up is 22,501 |

So a count of renders is enough when it is at least `needed x (1 - 1e-12)`: the allowance steps over a rounding crumb,
and over nothing larger.

**The contract.** For a bias of 0, or a `needed` of 4,294,967,295 or more, `RendersToDetect` returns `UINT32_MAX`;
otherwise the fewest renders, at least 2, that are enough for `needed`.

@byhand
Q: A version returns `needed` rounded up, as it is. What is `g`?
A: 22,501, one render too many. The test "How many renders a bias needs to show" fails (`renders/mutations.out`, "renders: no step back").
Q: A version returns at least 1, not 2. What is `d`?
A: 1. The same test expects 2 ("renders: at least 1").
Q: A version leaves out the check for a bias of 0. What is `e`?
A: `UINT32_MAX` all the same: 0.3 / 0 is infinity, and infinity is past the 32-bit check. The check is for a bias of 0 with a spread of 0; see Also required below.

**Also required.** The 32-bit check comes before `needed` is made a `uint32_t`. Converting a `double` that is negative,
NaN, or 4,294,967,296 and up to a `uint32_t` is undefined behaviour. Without the check, the test failed here:
"renders: no 32-bit guard". A bias of 0 with a spread of 0 makes `needed` 0 / 0, a NaN, which no comparison catches;
only the check for a bias of 0 keeps it out. No test asks that, nor for two renders taken off the rounded-up count
(taking at most one passed every test: "renders: if, not while (passes)"), so both are checked only by reading your
code. The definition repeats the header's `noexcept`: without it cl (MSVC 19.51) refuses it, "error C2382:
'FRG::PathTracing::RendersToDetect': redefinition; different exception specifications".

**Write** `RendersToDetect`.

@details Need a reminder? A double made an integer
`uint32_t(x)` drops the fraction of a `double`: `uint32_t(68.9)` is 68. `std::ceil(x)`, from `<cmath>`, is the next
whole number up, still a `double`.
@end

@nudge
Is 22,499 renders already enough for `g`? Which comparison with `needed` tells you, allowing for the crumb?

@nudge
Before you make `needed` a `uint32_t`, which values must already have been dealt with?

@nudge
For `d`, `needed` is under 1. What does Step 9 say about one render?

@mine

@seen All 8.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 149
TestEngine.bat 149 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
A sane buffer is healthy, empty reservoirs included | an empty reservoir, and a marked light with W 0, are not faults
Each problem is found, and counted | each rule counted on its own, the boundary at 32 lights, and the light and a count of 0 only while W > 0
A reservoir with several problems counts once | `bad` counts reservoirs, not rules
An unbiased renderer: renders scatter around the answer | the standard error, with n - 1
A biased renderer: renders agree with each other, not with the answer | z, its sign kept, and the threshold: past it, not on it
One render cannot show bias; identical renders are a special case | no renders, one render, rounding crumbs at any size, and minus infinity
How many renders a bias needs to show | the count, stepped back, at least 2, and past 32 bits
Faults the GPU itself makes are found | a NaN and an infinity the GPU stored, found as the CPU's

**Done when** all 8 pass, and `TestEngine.bat 149 upto` passes too. On the course's GPU it ends with
`1296 of 1296 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that
lavapipe cannot run, or that are not tested on Windows. The last test of this lesson runs a compute shader on the
course's GPU.

@details Deeper: why the GPU test writes its NaN as bits
Vulkan lets a shader that does not declare `SignedZeroInfNanPreserve` assume that no value is NaN or infinite, so a
0 / 0 in a shader need not give a NaN. The test's shader writes the NaN and the infinity as their bits instead. Step
5's one NaN is written as bits too. But the combine that spreads it may still assume there is none, so on another GPU
it may spread otherwise (not measured: lavapipe is the only GPU here).
@end

@details Deeper: what the tests catch
Of 32 small changes to the [[reference]] code for this lesson (`renders/mutations.py`, its output
`renders/mutations.out`), 29 were caught by these tests (its counts of 12 tests are these 8 and 4 from `TestMain.cpp`
and `TestCraft.cpp`). One {os|does not compile|passes, since GCC builds it with a warning (clang refuses it)}: `noexcept` left off `RendersToDetect` ({os|error C2382, Step 10|Step 10}). Two {os||more }pass,
each said above to be checked only by reading: the bias set after the one-render return, and at most one render
taken off the rounded-up count.
@end

@box At work
Production renderers ship debug modes that do what `ValidateReservoirs` does, on the GPU: counters of NaNs and values
out of range, and a [[view]] that paints the bad pixels. And bias is shown the way `EstimateBias` shows it: against a
[[reference]] rendered to convergence, because one noisy image hides it. Lesson 151's denoiser removes noise by
averaging each pixel with its neighbours, and some detail with it: a bias made on purpose, whose size `EstimateBias`
could measure.
@end

# Where this shows up next

- [Lesson 150](lesson:150) is ReSTIR for indirect light.
