lesson: 149
title: Reservoir validation
emoji: 🩺
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 148, about ten minutes. A colleague's double buffer has every frame reading the results of the
frame two before it. Before you open a hint, say which part of the buffer frame 3 writes, and which part frame 2 wrote.

@fixit 148a

# Before you start

@outcome
Two tools for the questions Lessons 145 to 148 kept asking by hand. **Is every reservoir sane?** `ValidateReservoirs`
checks a buffer read back from the GPU against five rules: nothing NaN or infinite, nothing negative, no light that does
not exist, no count past its cap, no weight standing for no candidates. **Is the renderer biased?** One render cannot
say; `EstimateBias` takes the means of several renders with different seeds and says how many **standard errors** their
average is from the exact answer, and `RendersToDetect` how many renders a bias of a given size needs to show. Measured
first: Lesson 148's Part 1 renderer, six renders, through both tools, then four broken renderers. Then
`ReservoirValidation.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two questions about a renderer {background}

A ReSTIR renderer keeps a reservoir for every pixel and passes it on: to its neighbours in the same frame, and to itself
in the next. That makes two kinds of failure.

- **A bad reservoir spreads.** A reservoir whose `W` is NaN, combined into a neighbour's, makes that neighbour's sum NaN
  and its `W` with it, and the next frame carries it on. Step 5 puts one NaN into one pixel of one frame; by the end of
  the eight frames, in five renders of six, it is a black patch of hundreds of pixels, and in the buffer, over a thousand
  reservoirs that break a rule.
- **A biased renderer looks fine.** Each render is noisy, and a bias of a percent hides inside the noise. In Lesson 148,
  Step 3, one render of Part 1's four bands put band D at 0.2617, 1.2% above the exact 0.2586; over six seeds every band
  averaged within 0.4%. Whether 1.2% was bias or noise, one render could not say.

This lesson makes each question a function of the framework, and measures both on Lesson 148's Part 1 renderer.

## Step 2 · Five rules for a reservoir {background}

A reservoir on the GPU is Lesson 145's `GpuReservoir`, 16 bytes: the light it kept, the sum of the weights it saw, how
many candidates that was, and the contribution weight `W`. Five rules say a reservoir is sane:

@figure rules

Each rule points at a different bug upstream, so each is counted on its own. A reservoir that breaks two rules is still
one reservoir to look at, so it counts once in `bad`; and the first bad index is kept, because the first one is where
to start reading. An empty reservoir, all zeros, breaks no rule: Lesson 145's `FinalizeReservoir` leaves `W` 0 when
nothing was kept, and a pixel can keep nothing.

## Step 3 · Bias, from several renders {background}

A render's band mean differs from the exact value by noise, and perhaps by bias. Noise changes with the seed; bias does
not. So render several times with different seeds and look at the means together:

@figure bias

- Their **spread** says how much one render's mean wanders. As Lesson 136, Step 2 showed, an average of `n` independent
  values wanders by one value's spread over `sqrt(n)`: that is the average's **standard error**.
- **z** is the bias in standard errors: `(mean - exact) / standard error`. Past 3 the bias is called **significant**.
  If the spread were known exactly, noise alone would put `|z|` past 3 one time in 370. Measured from six renders, the
  spread is itself uncertain, and noise alone does it about one time in 33: a `z` just past 3 from six renders is a
  reason to render more, not a verdict. Step 5 breaks the renderer four ways: two came out far past it (z +178 to
  +315; and -43 to minus infinity), a single NaN came to -4.37, and one stayed inside the noise.

Two cases have no spread to divide by. With one render there is nothing to measure a spread with: the standard error is
infinite and nothing is significant. With every render identical, a renderer with no randomness, the spread is 0 and any
bias at all is infinitely many standard errors. "Identical" needs care in floating point: three renders of 0.8 average to
0.8 plus a rounding crumb, their spread comes out about 1e-16, and z came out 1.4 out of nothing. So a standard error or
a bias within 1e-12 of the mean's size counts as 0.

## Step 4 · Measured: Lesson 148's Part 1 renderer, six times {background}

`renders/shaders/validate.comp` is the shader of Lesson 148's Part 1 (Steps 1 to 4 there: a program in plain Vulkan on
Lesson 146's floor, box and 32 lights, not either of Lesson 148's two apps) with a seed added to its push constants,
`{pass, frame, seed}`, the seed shifting the random numbers; seed 0 is Lesson 148's Step 3 render exactly. Six renders,
seeds 0 to 5, each 8 frames of two passes; after each, the image and all three parts of the reservoir buffer read back; then each band's six means
through the framework's `EstimateBias` against the exact mean, and each band's reservoirs through `ValidateReservoirs`
(`renders/measure149.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-25

- **The means.** Seed 0 is Lesson 148's Step 3 render: band D 0.2617. The other five put band D between 0.2565 and 0.2593.
  Every band's z came out between -0.61 and +1.21: no bias that six renders can see.
- **The reservoirs.** 3 parts x 8,192 pixels x 6 renders is 147,456 reservoirs a band, and not one broke a rule. The
  cap, 672, is the most a final reservoir can stand for: its own 8 candidates plus a history capped at 160 is 168, and
  three neighbours of 168 each make 4 x 168.
- **The renders a bias needs.** One render's band mean wanders by 0.0014 to 0.0023, so with a 1% bias, 0.0026, z would
  reach 3 on average after 3 to 8 renders, and with a 0.1% bias after 257 to 724. On average: at that count a bias of
  that size comes out significant about one time in two, or a little more, so render more to be sure of finding it.

The validation layer, 1.4.357 with its default checks (synchronization validation not turned on), reported no error in
any run: `layer: nothing` is the measuring program's own messenger, which listens for errors only and lets every call
go on. Every number here, and in Step 5, was measured on the course's GPU, lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318). Vulkan (specification 1.4.357) lets a shader assume that no value is NaN or infinite unless the shader
declares `SignedZeroInfNanPreserve`, which these do not, so on another GPU the same arithmetic may come out otherwise.

## Step 5 · Measured: four broken renderers {background}

The same six renders, the shader changed one way at a time:

@terminal renders/make.out 26-66

And one NaN: the given shader, but frame 0's candidate reservoir at pixel (224, 64), in band D, given a NaN `W` before
it is stored:

@terminal renders/make.out 67-85

@image 149-given.png,149-nan.png Seed 1, the last of 8 frames. Left: as given. Right: one NaN W at pixel (224, 64) in frame 0. Bands A to D, left to right.

@figure tools

- **The combined count not summed.** Every reservoir obeys every rule: the counts are small, the weights finite and
  positive. But the reusing bands came out about 0.85 against 0.2586, z from +178 to +315; band A, which combines
  nothing, is untouched. Only the bias sees it.
- **W's sign wrong.** Band A's pixels all went black in every render: six identical means of 0, a standard error of 0,
  and z minus infinity, the case Step 3 set aside, happening for real. Band B came out 0.2158, not black: a negative `W`
  offered to a neighbour makes a negative sum, and a negative sum divided again with the wrong sign is positive. Its
  picture is 17% too dark, z -43. Every reservoir in A to C, and all but 493 in
  D, broke the rule `negative`.
- **The history cap left out.** In band C a reservoir gains 8 candidates a frame, 64 after 8 frames: the cap of 160
  never comes into it, and band C did not change. In band D each frame also combines three neighbours, so the counts
  multiply: 8,272 in the first bad reservoir, and 147,417 of 147,456 past 672. The bias stayed within the noise, z
  +1.22: in a scene where nothing changes, old candidates are as good as new ones. The cap is there for scenes that
  change, so that a light which [[moved]] is not outvoted by hundreds of frames of history, and only the reservoirs show
  it is gone.
- **One NaN.** A NaN `W` offered to a reservoir that has already kept a light makes its sum NaN; nothing can be kept
  after that, since `u x NaN < weight` is false, and its `W`, the NaN sum over a real target, is NaN too. The pixel
  itself combines its own reservoir first, keeps nothing, and Lesson 145's rule leaves its `W` 0. So the NaN spreads
  only through a neighbour that draws that pixel in frame 0 having already kept a light; a neighbour that has kept
  nothing ends the frame with `W` 0, as the pixel did. In render 0, at the end, no reservoir held a NaN; in the other
  five, 1,110 to 2,168 of band D's 24,576 did, and 588 to 991 more of its pixels came out black than as given.
  `firstBad` pointed at render 1, pixel (211, 42): the first bad reservoir in the buffer's order, render by render,
  then part by part of the buffer (here the candidates), then row by row, 22 rows above the pixel the NaN began at. It
  is where to start reading, not the origin. z, -4.37, saw it too: in band D, renders 1 to 5 came out darker by 0.034 to
  0.057, each by its own amount, and render 0 by 0.0001.

## Step 6 · What the framework decides {background}

- **ValidateReservoirs** checks the five rules of Step 2 for each reservoir, `W` being its `contributionWeight` and its
  light its `sample`; the light index matters only while `W` is above 0. Each rule broken is counted, the reservoir
  once in `bad`, and the first bad index kept; with none, `firstBad` stays `UINT64_MAX`.
- **EstimateBias** returns the number of renders, the mean of their means, the standard error (the spread with `n - 1`,
  over `sqrt(n)`), the bias, z, and whether `|z|` is past the threshold, 3 unless given.
- **RendersToDetect** returns the fewest renders at which a bias's z is expected to reach the threshold: the ceiling of
  `(threshold x spread / |bias|)^2`, stepped back over a rounding crumb (Step 10), at least 2, and `UINT32_MAX` for a
  bias of 0 or a count past 32 bits.

@figure detect

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/ReservoirValidation.cpp` (new) | the five rules; the bias as z; the renders a bias needs | 8 to 10 |

`ReservoirValidation.hpp` is given, with `ReservoirHealth` and `BiasEstimate`. Run `TestEngine.bat 149` (Linux:
`./TestEngine.sh 149`) before writing anything. No test passes; 8 wait:

@terminal sim/step-0.txt 3-22

# Part 3 · Build it

## Step 8 · Every reservoir {think} `ReservoirHealth ValidateReservoirs(std::span<const GpuReservoir> reservoirs, uint32_t lightCount, uint32_t countCap);`

@job
Check every reservoir of a buffer read back from the GPU against the five rules of Step 2, for a scene of `lightCount`
lights and a history cap of `countCap`. `ValidateReservoirs` returns a `ReservoirHealth`: how many reservoirs it
checked, how many broke each rule, how many broke at least one (`bad`), and the index of the first of those
(`firstBad`, `UINT64_MAX` when there is none). It is a report, not an error: nothing in it can fail. It goes in a new
file, `frg/src/PathTracing/ReservoirValidation.cpp`, inside `namespace FRG::PathTracing`.

@idea
1. **Start from a default report.** A default `ReservoirHealth` has every count 0 and `firstBad` already `UINT64_MAX`,
   so a buffer with nothing wrong in it, or nothing at all, is already reported healthy.
2. **Five questions, each counted on its own.** For each reservoir, `W` being its `contributionWeight` and its light its
   `sample`, each rule of Step 2 is asked and counted separately, because each points at a different bug upstream.
3. **"Is it a number at all?" needs a function.** NaN compares false with everything, so `W < 0` and `W > 0` both miss
   it, and so does a test against a large number. `std::isfinite` is made for the question: true only for a number that
   is neither NaN nor infinite. Both the weight and the sum are asked.
4. **The light, and a count of 0, only while `W` is above 0.** A reservoir that kept nothing has `W` 0, and its light
   index means nothing: some renderers mark it 0xFFFFFFFF. A negative `W` is already a fault of its own. So the light
   index and a count of 0 are questioned only while `W` is above 0, strictly. A count past the cap is different: it
   means the cap was not applied upstream, whatever the reservoir kept, so it is a fault whatever `W` is.
5. **One yes-or-no per reservoir.** Beside the five counts, one flag, "did it break anything?", decides `bad` and
   `firstBad`: a reservoir that breaks three rules is still one reservoir to look at, and the first bad one is where to
   start reading (Step 5). While `bad` is still 0, the reservoir in hand is the first.
6. **Every reservoir is counted as checked**, bad or not.

The figure is the five rules.

@figure rules

@plan
1. Make the new file `ReservoirValidation.cpp` in the sources' PathTracing folder, its definitions inside the module's
   namespace (Step 7).
2. `ValidateReservoirs`: start from a default `ReservoirHealth`.
3. For each reservoir, by its index: set a flag, "broke something", to false. Then ask the five questions of items 4
   to 8; each that is true adds one to its own count and sets the flag.
4. Not finite: the contribution weight or the sum of weights fails `std::isfinite`.
5. Negative: either of them is below `0.0f`.
6. Light out of range: the contribution weight is above `0.0f` and the sample is at or past `lightCount`.
7. Count over cap: the count is above `countCap`.
8. Weight without count: the contribution weight is above `0.0f` and the count is `0u`.
9. If the flag is set: when the report's `bad` is still `0u`, put this index in `firstBad`; then add one to `bad`.
10. Add one to `checked`, whatever happened. After the last reservoir, return the report.

@rules
`notFinite`: `W` or `weightSum` is NaN or infinite, tested with `std::isfinite` | NaN compares false with everything, so `W < 0` and `W > 0` both miss it, and so does a test against a large number (`W > 1e30f`): that version fails "Each problem is found, and counted" and "Faults the GPU itself makes are found" ("validate: NaN by comparison", `renders/mutations.out`). Step 5's single NaN `W` spread to over a thousand reservoirs.
both numbers are tested for `notFinite` | the header: "notFinite if W or weightSum is not finite". An infinite sum with a sane `W` is a fault too: "Each problem is found, and counted" holds a NaN `W` and an infinite sum, and expects `notFinite` 2. Testing `W` alone fails it and the GPU test ("validate: only W tested for finite").
`negative`: `W` below 0, or `weightSum` below 0 | Step 5: `W`'s sign wrong turned every reservoir of bands A to C negative. The test "A reservoir with several problems counts once" has a sum of -1 with a positive `W`, and expects `negative` 1: testing `W` alone fails only that test ("validate: weightSum not tested negative").
`lightOutOfRange`: `W` above 0, and `sample` at or past `lightCount` | with 32 lights, index 32 is the first that is not a light: the test checks 31 (fine) and 32 (out of range, and then `firstBad` is 0); `> lightCount` fails it ("validate: <= lightCount").
the light, and a count of 0, are questioned only while `W > 0`, not while `W != 0` | the header: "while W is 0 the light index may be anything". A reservoir that kept nothing may mark its light 0xFFFFFFFF: "A sane buffer is healthy, empty reservoirs included" holds `{0xFFFFFFFF, 0, 0, 0}` and expects it healthy; asking about the light whatever `W` is fails it and "Each problem is found, and counted" ("validate: light checked without W"). And a negative `W` with a light past the end and no count breaks one rule, `negative`: "Each problem is found, and counted" expects `lightOutOfRange` 0 and `weightWithoutCount` 0 for it, and `W != 0` fails that test ("validate: light out of range for W != 0", "validate: no count for W != 0").
`countOverCap`: `count` above `countCap`, not at it, for every reservoir, whatever its `W` | a count of exactly the cap is allowed; it is the most a reservoir may stand for, as 672 was in Step 4. "A sane buffer is healthy, empty reservoirs included" holds 160 of 160 and expects it healthy; `>=` fails it ("validate: >= cap"). The header asks for `countOverCap` when `count > countCap`, with no condition on `W`: a count past the cap means the cap was not applied upstream (Step 5, the history cap left out), whatever the reservoir kept. "Each problem is found, and counted" holds a count of 999 with `W` 0.5 among seven reservoirs, then one alone with `W` 0, and expects `countOverCap` 1 each time; asking only while `W > 0` fails it ("validate: cap only while W > 0").
`weightWithoutCount`: `W` above 0 with `count` 0 | a weight that stands for no candidates. An empty reservoir, all zeros, is not one: `W` is 0 (Step 2). "Each problem is found, and counted" holds `W` 0.5 with count 0 and expects `weightWithoutCount` 1; leaving this rule out fails it and the GPU test ("validate: weight without count not checked", `renders/mutations.out`).
`bad` counts reservoirs, once each, however many rules they broke | `bad` is reservoirs to look at, not rules broken: "A reservoir with several problems counts once" breaks `negative`, `lightOutOfRange` and `countOverCap` and expects `bad` 1, and "Each problem is found, and counted" expects 6 bad of 7. Counting it once per rule broken fails three tests ("validate: bad counted per problem").
`firstBad` is the index of the first bad reservoir; with none it stays `UINT64_MAX` | Step 5: the first bad reservoir is where to start reading. "Each problem is found, and counted" expects 1, its first faulty entry, and remembering the last instead fails it and the GPU test ("validate: the last bad remembered"); "A sane buffer is healthy, empty reservoirs included" expects `UINT64_MAX`.
`checked` is the number of reservoirs | the header: "checked counts every reservoir". The sane-buffer test expects 4, the GPU test 1,024; leaving the count out fails both ("validate: checked not counted", `renders/mutations.out`).
the same counts for reservoirs the GPU wrote | the GPU test runs a shader that writes 1,024 reservoirs of eight kinds, a reservoir's kind its index mod 8: healthy, a NaN `W`, an infinite sum, a negative `W`, a light past the 32, a count past the cap of 168, a weight with no count, and empty. It expects `notFinite` 256 (two kinds), 128 for each other rule, `bad` 768 and `firstBad` 1. The shader writes the NaN and the infinity as their bits: Vulkan lets a shader without `SignedZeroInfNanPreserve` assume there are none (Step 4), and an AMD Radeon RX 9070 XT made 0 / 0 finite (a run of 9 November, not made here; its output is not kept).

@checks

@hint
`std::isfinite` (in `<cmath>`) is true only for a number that is neither NaN nor infinite. Start from a default
`ReservoirHealth`: every count 0 and `firstBad` already `UINT64_MAX`. In the loop, keep one `bool` for "this reservoir
broke something", and look at `health.bad` before you add to it: while it is still 0, this is the first. The loop index is
a `size_t`; `firstBad` is a `uint64_t`, which takes it.

@pseudo
ValidateReservoirs(reservoirs, lightCount, countCap):
    (W is r.contributionWeight, the sum r.weightSum)
    health = a default ReservoirHealth       (firstBad = UINT64_MAX)
    for each index i, r = reservoirs[i]:
        bad = false
        if W or weightSum is not finite (std::isfinite):
            notFinite += 1; bad = true
        if W < 0 or weightSum < 0:
            negative += 1; bad = true
        if W > 0 and r.sample >= lightCount:
            lightOutOfRange += 1; bad = true
        if r.count > countCap:
            countOverCap += 1; bad = true
        if W > 0 and r.count == 0:
            weightWithoutCount += 1; bad = true
        if bad:
            if health.bad == 0: health.firstBad = i
            health.bad += 1
        health.checked += 1
    return health

@mine

@seen

## Step 9 · The bias, as z {think} `BiasEstimate EstimateBias(std::span<const double> renderMeans, double exact, double threshold = 3.0);`

@job
Say whether a renderer is biased, from the means of several renders with different seeds and the exact answer.
`EstimateBias` returns a `BiasEstimate`: the number of renders, the mean of their means, its standard error, the bias
(that mean less `exact`), `z` (the bias in standard errors) and whether `|z|` is past `threshold`, 3 unless given. With
fewer than two renders there is no standard error: it is infinite, and nothing is significant. Nothing in it can fail.

@idea
Step 3 is the method: noise changes with the seed and bias does not, so the renders' own spread says how far their
average may wander by noise alone, and `z` says how many of those wanderings the bias is. The work comes in an order:

1. **Count the renders.** `renders` is the number of means, in every case, whatever follows.
2. **No renders: stop.** There is nothing to average and no spread: the standard error is infinite, and everything else
   stays as a default `BiasEstimate` starts it, mean, bias and `z` 0, not significant.
3. **The mean and the bias.** The mean of the means, and the bias, that mean less the exact answer. One render still
   has both.
4. **One render: stop.** One render has no spread to measure against: the standard error is infinite, `z` stays 0, and
   nothing is significant. Both early stops come before the spread, whose division by `n - 1` would be by 0 for one
   render, and for none would wrap round.
5. **The standard error.** The means' spread, the sample standard deviation, which divides the summed squares by
   `n - 1` (the header's "What must hold"), then over `sqrt(n)`: the average of `n` renders wanders by one render's
   spread over `sqrt(n)` (Step 3).
6. **A crumb is not a spread.** Renders that are all equal still leave a crumb of rounding, about 1e-16 for three
   renders of 0.8, and dividing by a crumb makes a `z` out of nothing (Step 3). Crumbs grow with the values, so the
   tolerance, `tiny`, is 1e-12 times the larger of 1 and the mean's size. A standard error within it is no spread: then
   `z` is 0 if the bias is within `tiny` too, and otherwise infinite with the bias's sign. Any other standard error
   gives `z` as the bias over it, its sign kept: too dark is as wrong as too bright.
7. **Significant: past the threshold.** The size of `z`, so the sign does not decide it, strictly above the threshold:
   on it is not past it.

The figure is that order.

@figure estimate

@plan
1. `EstimateBias`: start from a default `BiasEstimate`, and set its render count to the number of means.
2. If there are none, set the standard error to `std::numeric_limits<double>::infinity()` and return the estimate.
3. Add up the means and divide by their number (made a `double`): that is the mean. The bias is the mean less `exact`.
4. If there is only one, set the standard error to infinity and return the estimate.
5. Add up the square of each mean less the mean; divide by the number less one, take the square root, and divide that
   by the square root of the number: the standard error.
6. Work out `tiny`: 1e-12 times the larger of `1.0` and the mean's size (`std::fabs`). If the standard error is at most
   `tiny`, `z` is `0.0` when the bias's size is at most `tiny` too, and otherwise infinity times `1.0` or `-1.0`, the
   bias's sign. Otherwise `z` is the bias divided by the standard error.
7. Set significant to whether the size of `z` is strictly above `threshold`, and return the estimate.

@rules
`renders` is the number of means, in every case | the unbiased test expects 5 for five means; leaving it unset fails that test ("bias: renders not counted", `renders/mutations.out`).
no renders: `standardError` infinite, everything else as it starts (mean, bias and `z` 0, not significant) | the header: "with none, mean and bias are 0 as well". There is nothing to average. The test "One render cannot show bias; identical renders are a special case" checks the infinity and that it is not significant; leaving the standard error 0 fails it ("bias: no renders, no infinity").
`mean` is the sum over the number; `bias` is `mean - exact`, set before the one-render check | one render still has a mean and a bias, only no spread to weigh them with. No test reads them for one render, so this is checked only by reading it ("bias: no bias for one render (passes)").
one render: `standardError` infinite, `z` 0, not significant | the header: "With fewer than 2 renders there is no standard error: infinite, never significant, z = 0". The same test checks all three; leaving the standard error 0 fails it ("bias: one render, no infinity").
`standardError` is the square root of the summed squares of (each mean less `mean`) over `n - 1`, then over `sqrt(n)` | `n - 1`: the test "An unbiased renderer: renders scatter around the answer" gives means 1 to 5 and expects 0.7071, which dividing by `n` would make 0.6325. Over `sqrt(n)`: the standard error is the average's spread, not one render's (Step 3). Each mistake fails that test and the biased one ("bias: divide by n", "bias: no square root of n").
a standard error within `tiny`, `1e-12 * std::max(1.0, |mean|)`, is no spread: then `z` is 0 if `|bias|` is within `tiny` too, else infinite with the bias's sign | three renders of 0.8 give a standard error of about 8e-17 and z 1.4 from nothing. Three of 987,654.3 have a standard error of about 8e-11, past 1e-12 but not past 1e-12 of the mean's size, so `tiny` must grow with the mean. The test expects `z` 0 for both against their own value, an infinite `z`, significant, against 0.7, and exactly minus infinity against 0.9: too dark, as `W`'s sign wrong was in Step 5. No tolerance, an absolute `tiny`, or an infinity without its sign each fail that test ("bias: no tolerance for crumbs", "bias: an absolute tiny", "bias: infinity without its sign").
otherwise `z` is `bias / standardError`, its sign kept | too dark is as wrong as too bright. The test "A biased renderer: renders agree with each other, not with the answer" expects 14.142 for means 1.10, 1.12, 1.08, 1.11, 1.09 against 1.0 (standard error 0.0070711, bias 0.1), and -14.142 against 1.2; a `z` without its sign fails it ("bias: z unsigned").
`significant` is `|z| > threshold`, strictly | -14.1 counts, so the sign must not decide it; and on the threshold is not past it: means 1 and 3 against -1 give a bias of 3 and a standard error of exactly 1, `z` exactly 3, not significant. With a threshold of 20, 14.1 is not significant. The same test checks all three ("bias: the sign of z kept", "bias: significant on the threshold").

@checks

@hint
`std::numeric_limits<double>::infinity()` is the infinity; multiplied by 1.0 or -1.0 it has the bias's sign. Two passes
over the means: the first for the mean, the second for the squares, which need the mean. `std::sqrt`, `std::fabs` and
`std::max(1.0, ...)` do the rest; the number of means is a `size_t`, so make it a `double` before you divide by it. And
`size() - 1` wraps round for no means and is 0 for one, so use it only after both early returns.

@pseudo
EstimateBias(renderMeans, exact, threshold):
    e = a default BiasEstimate;  e.renders = the number of means, n
    if n == 0: e.standardError = infinity; return e
    e.mean = (the sum of the means) / n
    e.bias = e.mean - exact
    if n < 2: e.standardError = infinity; return e
          (z stays 0, significant false)
    squares = the sum over the means of (m - e.mean)^2
    e.standardError = sqrt(squares / (n - 1)) / sqrt(n)
    tiny = 1e-12 * max(1, |e.mean|)
    if e.standardError <= tiny:
        e.z = 0 if |e.bias| <= tiny,
              else infinity times the sign of e.bias
    else:
        e.z = e.bias / e.standardError
    e.significant = |e.z| > threshold
    return e

@mine

@seen

## Step 10 · The renders a bias needs {quick} `uint32_t RendersToDetect(double bias, double perRenderSpread, double threshold = 3.0) noexcept;`

@job
Say how many renders a bias of a given size needs before it shows: the fewest at which its `z` is expected to reach
`threshold`, one render's mean spreading by `perRenderSpread`. `RendersToDetect` returns at least 2, and `UINT32_MAX`
when no count will do: a bias of 0, or a count too large for 32 bits. It cannot fail.

@idea
1. **A bias of 0 never shows.** No number of renders makes it significant, so the answer is `UINT32_MAX` at once.
2. **Solve for the count.** With `n` renders the standard error is the spread over `sqrt(n)`, so `z` is
   `|bias| x sqrt(n) / spread`. Set that equal to the threshold and solve: `n` is the square of
   `threshold x spread / |bias|` (Step 6). Call it `needed`, the count on paper. The bias's size, not its sign: a bias
   of -0.001 needs as many renders as +0.001.
3. **Too many for 32 bits.** A `needed` of 4,294,967,295 or more does not fit the answer: `UINT32_MAX`, decided before
   converting, because C++ leaves converting a `double` that does not fit to a `uint32_t` undefined.
4. **Round up, then step back over a crumb.** The count is `needed` rounded up. But rounding up a number which is
   whole on paper can add one: floating point can leave a crumb above it. So step back while one render fewer already
   reaches `needed`, allowing a relative 1e-12. Lesson 138, Step 10 met the same trap in `FramesToReach`.
5. **At least 2.** One render has no standard error, and Step 9 never calls it significant.

The figure has the example.

@figure detect

@plan
1. `RendersToDetect`: if the bias is `0.0`, return `UINT32_MAX`.
2. Work out the ratio, `threshold` times the spread over the bias's size (`std::fabs`), and `needed`, the ratio times
   itself.
3. If `needed` is at least `4294967295.0`, return `UINT32_MAX`.
4. Round `needed` up with `std::ceil` and make it a `uint32_t`: the count.
5. While the count is above `2u` and the count less one, made a `double`, is at least `needed` times (1 less 1e-12),
   take one off the count.
6. Return the larger of the count and `2u`.

@rules
a bias of 0 is `UINT32_MAX` | the header: "A bias of 0 needs infinitely many". No number of renders shows it; the test "How many renders a bias needs to show" asks for bias 0 against a spread of 0.1 and expects `UINT32_MAX`; returning 2 for it fails that test ("renders: a bias of 0 needs 2", `renders/mutations.out`).
the count is the square of `threshold * perRenderSpread / |bias|`, the bias's sign dropped | `z` grows with the square root of the renders, so the renders grow with the square of the ratio. A bias of -0.001 needs the same 36 renders, against a spread of 0.002, as +0.001; a signed square, ratio x |ratio|, fails the test ("renders: the sign kept").
`needed`, the count on paper, of 4,294,967,295 or more is `UINT32_MAX`, checked before converting it | a bias of 0.001 against a spread of 100 needs 9e10 renders, past 32 bits, and the test expects `UINT32_MAX`; C++ leaves converting a `double` that does not fit to a `uint32_t` undefined. Without the check the test failed here, built with GCC at -O0 ("renders: no 32-bit guard"); since the conversion is undefined, another compiler may do anything, so the check is required, not only tested.
the ceiling, then a step back while `n > 2` and `n - 1` is at least `needed`, the count on paper, times `1 - 1e-12` | the header: "Step back while one render fewer already suffices, allowing a relative 1e-12". Bias 0.001 and spread 0.05 need 22,500 renders on paper; in double the square is 22,500.000000000007, whose ceiling is 22,501. The test expects 22,500; with no step back it fails ("renders: no step back"). The allowance is relative, 1e-12, so a real fraction is not stepped over: 0.0008 against 0.0022 is 68.0625, and the test expects 69. No test needs two renders taken off, so the loop, rather than a single step back, is checked only by reading it ("renders: if, not while (passes)").
at least 2 | one render has no standard error: Step 9 never calls it significant. Lesson 146's 2% bias, 0.005 against a spread of about 0.001 (Lesson 146, Step 4: band C's mean [[moved]] by 0.0010 from stream to stream), needs 0.36 on paper, and the test expects 2; "at least 1" fails it ("renders: at least 1").
`noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: GCC refused it, "has a different exception specifier" ("renders: noexcept left off (does not build)"); MSVC's wording was not checked here. Arithmetic on doubles, guarded, cannot throw.

@checks

@hint
`std::fabs`, then `std::ceil` for the rounding up, then a `while` loop for the step back, comparing `double(n - 1u)`
with `needed`, the count on paper. `std::max(n, 2u)` at the end gives the minimum of 2. `UINT32_MAX` is in `<cstdint>`.

@pseudo
RendersToDetect(bias, perRenderSpread, threshold):
    if bias == 0: return UINT32_MAX
    ratio = threshold * perRenderSpread / |bias|
    needed = ratio * ratio
    if needed >= 4294967295.0: return UINT32_MAX
    n = ceil(needed), as a uint32_t
    while n > 2 and n - 1 >= needed * (1 - 1e-12):
        n -= 1                 (22,500.000000000007 is 22,500)
    return the larger of n and 2

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 149)
TestEngine.bat 149
REM this lesson and every one before it
TestEngine.bat 149 upto
```

@tests
A sane buffer is healthy, empty reservoirs included | an empty reservoir, and a marked light with W 0, are not faults
Each problem is found, and counted | each rule counted on its own, the boundary at 32 lights, and the light and a count of 0 only while W > 0
A reservoir with several problems counts once | `bad` counts reservoirs, not rules
An unbiased renderer: renders scatter around the answer | the standard error, with n - 1
A biased renderer: renders agree with each other, not with the answer | z, its sign kept, and the threshold: past it, not on it
One render cannot show bias; identical renders are a special case | no renders, one render, rounding crumbs at any size, and minus infinity
How many renders a bias needs to show | the count, stepped back, at least 2, and past 32 bits
Faults the GPU itself makes are found | a NaN and an infinity the GPU stored, found as the CPU's

**Done when** all 8 pass, and `TestEngine.bat 149 upto` passes too. The last test runs a compute shader on the GPU; it was
run here on lavapipe. Its first version made the NaN by 0 / 0 and the infinity by an overflow, and on an AMD Radeon
RX 9070 XT (9 November; that run was not made here, and its output is not kept) 0 / 0 came out finite, as Vulkan allows a shader that does not declare
`SignedZeroInfNanPreserve` (Step 4); so the shader now writes both as their bits.

Of 32 small changes to the reference implementation's code for this lesson (`renders/mutations.py`,
`renders/mutations.out`), 29 were caught by these tests and 1 was refused by the compiler. The other 2 change nothing a
test can see: they break the two rules checked only by reading them, the bias set before Step 9's one-render return and
Step 10's step back as a loop.

@box At work
Production renderers ship debug modes that do what `ValidateReservoirs` does, on the GPU: counters of NaNs and values out
of range, and a [[view]] that paints the bad pixels. And bias is shown the way `EstimateBias` shows it: against a
reference rendered to convergence, because one noisy image hides it. Lesson 151's denoiser removes noise by averaging
each pixel with its neighbours, and some detail with it: a bias made on purpose, whose size `EstimateBias` could
measure.
@end

# Where this shows up next

- [Lesson 150](lesson:150) is ReSTIR for indirect light.
