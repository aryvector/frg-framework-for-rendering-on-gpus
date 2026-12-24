lesson: 145
title: Reservoir storage
emoji: 🪣
kind: Engine
shape: 4
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 144, about ten minutes. A colleague's Sobol points all lie on the left edge of the square, while
their y are right. Before you open a hint, say what `ReverseBits(1)` must be.

@fixit 144a

# Before you start

@outcome
The structure ReSTIR is built on:

- a **reservoir**, which watches a stream of candidates and keeps one, each in proportion to its weight, in four
  numbers of memory (three to choose, and the kept candidate's target, which Step 2 adds);
- **resampled importance sampling** (RIS), which uses it to pick one sample of many cheap ones and shade only that;
- **combining** two reservoirs as if one had seen all their candidates.

Measured first: RIS on the CPU, from 1 candidate to 32; then, on the course's GPU, the framework's reservoir in GLSL,
in four bands, every pixel predicted on the CPU, and four mistakes. Then `Reservoir.cpp`, in four steps.

**Time:** about two and a half hours. Ten minutes of warm-up, forty of reading with measurements, then four steps,
each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One of many, in three numbers {background}

**What it is for.** A renderer often has to choose one thing of many by weight: one light of a thousand, in proportion
to its power. So the one shadow ray it can afford goes where most light is. The plain way stores every weight,
adds them up, and searches the running total. A **reservoir** chooses in one pass and in constant memory: it sees each
**candidate** once and then forgets it.

**Where it sits.** Each candidate is **offered** to the reservoir: its weight is added to a running sum, and then the
newcomer replaces the kept candidate with a chance of its weight over that sum.

**One stream, by numbers.** Four candidates, of weights 1, 2, 3 and 4, offered in that order:

@figure stream

Candidate 0 is kept at its offer for certain. It then survives candidate 1's offer with a chance of 1/3, because the
newcomer is kept with 2/3; then candidate 2's with 3/6 and candidate 3's with 6/10. Each survival is the old sum over
the new one, so the product cancels down to the candidate's weight over the final sum: 1/10. The same holds for every
candidate, whenever it was offered.

For this the reservoir needs three numbers: the kept candidate, the sum of the weights, and the count of candidates
seen. Step 2 adds a fourth.

## Step 2 · Resampled importance sampling {background}

**What it is for.** An **estimate** ([Lesson 136](lesson:136#step-1), Step 1) averages random samples of a function `f`.
It is **unbiased** when its mean, what it comes to on average, is the integral of `f`; its **spread** is how far one
sample strays from that mean. [Lesson 137](lesson:137#step-2), Step 2, drew its samples from a **pdf**, a function that
says how likely each value is to be drawn, and divided each sample by it. A pdf shaped like `f` gives a small spread.
Often no such pdf can be drawn from. A light's contribution, with its shadow, is known only once a ray has been traced.

**Where it sits.** RIS needs a cheap **target**, written `p_hat`: a guess that follows `f` roughly and can be
evaluated anywhere. In the example below `f` is `x^2` and the target is `x`, so a candidate at 0.8 has target 0.8. RIS
draws `M` candidates from an easy pdf `p` and offers each to a reservoir with weight `p_hat / p`; with `p` 1
everywhere, the candidate at 0.8 weighs 0.8. The reservoir keeps one, `y`, and its target `p_hat(y)`: the fourth
number it holds. The **contribution weight** `W` = (the sum of the weights) / (`M` times `p_hat(y)`) is worked out
from those four at the end. The estimate is `f(y)` times `W`.

@figure ris

**One estimate, by numbers.** `f` is `x^2` on [0, 1], `p` is 1 everywhere, the target is `x`, and `M` is 2. The
candidates are 0.2 and 0.8, so the weights are 0.2 and 0.8 and their sum is 1.

| Kept `y` | Chance | `W` = 1 / (2 times `p_hat(y)`) | `f(y)` times `W` |
|---|---|---|---|
| 0.8 | 0.8 | 0.625 | 0.64 times 0.625 = 0.4 |
| 0.2 | 0.2 | 2.5 | 0.04 times 2.5 = 0.1 |

Over the choice, the estimate averages 0.8 times 0.4 + 0.2 times 0.1 = 0.34: the plain average of `f` at the two
candidates, (0.04 + 0.64) / 2. With `p` 1 everywhere that holds for any candidates, and averaged over all the
candidates `p` can draw, the plain average of `f` is its integral. Step 3 measures it for 1 to 32 candidates. It needs
`p_hat` above 0 wherever `f` is: a candidate whose target is 0 has weight 0 and can never be kept.

In a renderer `p_hat` is a light's contribution without its shadow ray, and `f` is
it with one. Every candidate costs a little; only the kept one is shaded, with one shadow ray however many candidates.

## Step 3 · Measured on the CPU: by the number of candidates {background}

A program in plain Vulkan, `renders/measure145.cpp`, built with the course's compiler, MSVC 19.51, and linked with this
lesson's answer, so its build script is not in your copy. Everything it printed is in `renders/make.out`. First, on the
CPU, with the framework's reservoir: Step 2's integral, 1/3, estimated 1,000,000 times for each number of candidates.

@terminal renders/make.out 1-8

Every count averaged 1/3. One plain sample spread by 0.2981, the `sqrt(1/5 - 1/9)` of Lesson 136's Step 1; 8
candidates spread by 0.1527, about half of that, and 32 by 0.1273. Each doubling helps less than the last.

@details Deeper: the floor at 0.118
With endless candidates the kept `y` is drawn exactly in proportion to `p_hat = x`: from the pdf `2x`, which is `x`
made to add up to 1 over [0, 1]. `W` is then `1 / (2y)`, so the estimate is `y^2 / (2y) = y / 2`. Its mean is 1/3 and
its spread `sqrt(1/8 - 1/9)` = 0.118 (arithmetic). No number of candidates with this target spreads less.
@end

## Step 4 · Combining two reservoirs {background}

**What it is for.** Neighbouring pixels see nearly the same lights, and so does one pixel from one frame to the next.
If a pixel could use its neighbours' candidates, and last frame's, it would choose from many more at almost no cost.

**Where it sits.** A reservoir that has finished can be offered to another as one candidate that stands for all of its
own. Its weight is `p_hat(y) x W x M`. For the pixel it came from, that is the sum of the weights it saw, up to
rounding, because `W` is that sum over `M x p_hat(y)`. Its count goes in whole: the combined count grows by its `M`, not
by 1.

@figure combine

**One combine, by numbers.** A reservoir kept a sample with target 2, saw 3 candidates and summed their weights to 6, so
its `W` is 6 / (3 x 2) = 1. Offered back to its own pixel, it weighs 2 x 1 x 3 = 6, its own sum. Offered to a
neighbour where the same sample's `p_hat` is 0.5, it weighs 0.5 x 1 x 3 = 1.5. `p_hat` is always the receiving pixel's.
For another pixel the combine is close, not exact: [Lesson 148](lesson:148#step-3), Step 3, says where it is biased,
and its App B measures it.

Measured on the CPU (the last line of Step 3's output), two reservoirs of 4, combined, spread by 0.1525, where one of
8 spread by 0.1527: the same estimate.

## Step 5 · Measured on the GPU: four bands, four mistakes {background}

The same program runs a compute shader, `reservoir.comp`: the framework's reservoir written out in GLSL, for this
measurement only. It holds this lesson's answer in GLSL, so it is not in your copy. Each pixel of a 256 by 128 image
draws its numbers with [Lesson 139](lesson:139#step-10)'s `PixelRng`, in the same order as the C++. Four bands of 64
columns:

- A, one of four candidates of weights 1, 2, 3 and 4, shown as `(kept + 0.5) / 4`;
- B, Step 2's RIS with 8 candidates;
- C, one plain sample;
- D, two reservoirs of 4 combined.

The GPU is lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU in software on the CPU, under validation layer
1.4.357, the one installed here (`renders/mutations.out` names it on its first line).

@terminal renders/make.out 9-21

@image 145-given.png Bands A to D, left to right: one of four kept; RIS of 8; one plain sample; 4 and 4 combined.

Band A kept each candidate 9.6%, 20.2%, 30.2% and 40.1% of the time: its weight's share. Bands B and D spread by
0.1524 and 0.1505, band C by 0.2963. Every pixel but one was what the framework's functions predicted on the CPU, and
that one was a single step off.

@details Deeper: the one pixel a step off
Pixel (137, 124), in band C, is one plain sample `x` squared. Its value times 255 is 254.500008 on the CPU, worked out
in double: just past the middle between 254 and 255, so the CPU predicts 255. The shader's store to the 8-bit image
multiplies by 255 in float, where the same value gives exactly 254.5, a tie. Vulkan lets that conversion return
either neighbour (Vulkan-Docs 1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point"). The product `x`
times `x` may also round either way (Step 6's Deeper box). Both are allowed. The shader's float was not read back, so
which one gave 254 was not measured. No pixel came out further.
@end

The same image, the shader changed one way at a time:

@terminal renders/make.out 22-53

| Case | The change | Where it shows |
|---|---|---|
| 2 | the weight added after the keep test | band A: candidates 0 and 1 never kept |
| 3 | `W` without `M` | bands B and D far too bright, clipped |
| 4 | a combine without the other's `M` in its weight | band D a quarter as bright |
| 5 | the combined count not summed | band D four times too bright, clipped |

The line `layer: nothing` says the program's own messenger heard no error from the validation layer, run with its
default checks, while that case's image was drawn. The messenger collects errors only and lets each call go on.
Synchronization validation was not turned on.

@details Deeper: why each change does what it does
- **The weight after the test**: the newcomer meets a sum without itself. Candidate 0 meets a sum of 0 and is always
  kept; candidate 1 meets 1 and is kept whenever `u x 1 < 2`, which is always; so is candidate 2, `u x 3 < 3`. Only
  candidate 3 is a real choice, `u x 6 < 4`: two times in three.
- **`W` without `M`**: `W` is the sum over `M x p_hat`, and without the `M` the estimate is `M` times too large, in band
  B 8 times. In band D each reservoir of 4 is four times too heavy when combined, and the combined one is finalised
  without its 8: 32 times.
- **The other's `M` left out**: each reservoir offered weighs a quarter of the weights it saw, so the combined sum is a
  quarter of what it should be, and `W` with it.
- **The count not summed**: two combines count 2, not 8, and `W` is four times too large.
@end

## Step 6 · What the framework decides {background}

Steps 8 to 11 give each function's rule in its contract. One choice in them needs its reason first: the keep test is
`u x sum < weight`, a multiplication, not `u < weight / sum`, so that a GPU's test can agree with the CPU's (the Deeper
box below).

@details Deeper: why a multiplication, not a division
Vulkan lets a GPU's division be 2.5 units in the last place off: 2.5 steps between neighbouring floats from the exact
quotient. It requires a multiplication to be correctly rounded: the exact product, rounded to a neighbouring float (the
table "Precision of Core SPIR-V Instructions", Vulkan-Docs 1.4.357: `OpFDiv` 2.5 ULP, `OpFMul` "Correctly rounded").
Which neighbour is the implementation's choice unless the shader declares `RoundingModeRTE` (round to nearest, ties to
even, as the CPU does), and neither the test's shader nor `reservoir.comp` declares it. So the GPU's product is the
CPU's or one step from it, its quotient up to 2.5 steps from the exact one: the multiplication is the one that can
agree. Measured here on lavapipe only, where every choice agreed.
@end

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Reservoir.cpp` (new) | offering; the contribution weight; combining; the GPU's form and the plan | 8 to 11 |

`PathTracing/Reservoir.hpp` is given, in `frg/include/`, with `Reservoir`, `GpuReservoir` and `ReservoirPlan`.
`Reservoir`'s five fields, in the order the header declares them:

| Field | Type | What it holds | In a new `Reservoir r;` |
|---|---|---|---|
| `sample` | `uint32_t` | the kept candidate's number | 0 |
| `targetPdf` | `float` | `p_hat` of the kept candidate | 0 |
| `weightSum` | `float` | the sum of the weights offered | 0 |
| `count` | `uint32_t` | `M`: how many candidates it has seen | 0 |
| `contributionWeight` | `float` | `W`, once finalised | 0 |

Braces fill them in that order: `Reservoir{3u, 0.5f, 4.0f, 8u, 0.0f}` holds sample 3, target 0.5, sum 4, count 8 and
`W` 0. The new file starts with the module's `Pch.hpp`, then `PathTracing/Reservoir.hpp`; its functions go in the
namespace `FRG::PathTracing`. Run `TestEngine.bat 145` before writing anything. All 10 tests wait, for five functions:

@terminal sim/step-0.txt 4-27

# Part 3 · Build it

## Step 8 · Offer one {think sim=8} `bool UpdateReservoir(Reservoir& reservoir, uint32_t candidate, float weight, float targetPdf, float u) noexcept;`

`UpdateReservoir` is Step 1's offer. It takes the reservoir, the candidate's number, its weight, its target value and
`u`, a uniform random number in [0, 1), and says whether it kept the candidate.

```
Reservoir r;                                         // r: sample 0, targetPdf 0, weightSum 0, count 0
bool a = UpdateReservoir(r, 7u, 2.0f, 1.0f, 0.999f); // a: true;  r: sample 7, targetPdf 1, weightSum 2, count 1
bool b = UpdateReservoir(r, 8u, 0.0f, 1.0f, 0.0f);   // b: false; r: sample 7, targetPdf 1, weightSum 2, count 2
bool c = UpdateReservoir(r, 3u, 6.0f, 0.5f, 0.5f);   // c: true;  r: sample 3, targetPdf 0.5, weightSum 8, count 3
bool d = UpdateReservoir(r, 4u, 2.0f, 0.25f, 0.5f);  // d: false; r: sample 3, targetPdf 0.5, weightSum 10, count 4
```

`c` was kept because 0.5 x 8 = 4 is below its weight, 6; `d` was not, because 0.5 x 10 = 5 is not below 2. `b`, a
candidate of weight 0, was counted but never kept, even with `u` 0.

**The contract.** `UpdateReservoir` adds the weight to `weightSum` and 1 to `count`, whatever happens. Then it keeps the
candidate, as `sample` with its `targetPdf`, exactly when `u` times the new sum is below the weight, and returns whether
it did.

Two more cases, each a test's:

| The offer | The result | Why |
|---|---|---|
| to `Reservoir{3u, 1.0f, 0.28125f, 1u, 0.0f}`: candidate 9, weight 1, target 1, `u` = 13094412 / 2^24 | `true`; sample 9, sum 1.28125 | `u` x 1.28125 is 0.99999994, below 1. As a division, 1 / 1.28125 rounds to `u` itself, and `u < u` is false |
| weights 1, 2, 3 and 4, in 100,000 streams | each kept close to 10%, 20%, 30% and 40% of the time | Step 1 |

@byhand
Q: A version tests `u` against the sum before adding the weight to it. Offered weights 1, 2, 3 and 4, which candidates can still be kept at the end?
A: Only candidates 2 and 3. Candidate 1 meets a sum of 1, and `u x 1 < 2` always holds, so candidate 0 is always replaced; candidate 2 meets 3, and `u x 3 < 3` always holds too, so candidate 1 is always replaced. Only candidate 3 is a choice, `u x 6 < 4`. Step 5's case 2 kept them 0%, 0%, 33.2% and 66.8%. Four tests fail (`renders/mutations.out`, "update: the sum after the test").
Q: A version keeps with `<=` in place of `<`. What are `b` and `r.sample` after it?
A: `true` and 8: 0 x 2 is 0, not below the weight 0 but equal to it, so a weightless candidate is kept. "The first candidate is always kept, a weightless one never" fails, and "A reservoir that kept nothing adds only its count" ("update: <= in the test").
Q: A version sets `sample` when it keeps but never sets `targetPdf`. What is `r.targetPdf` after `c`?
A: 0, as in a new reservoir. Step 9 divides by the kept candidate's target, so it finds no target and gives `W` 0, although a candidate was kept. Four tests fail, the GPU test among them ("update: the target not kept").
Q: A version keeps when `u < weight / weightSum`. What does the first further case give?
A: `false`: the quotient rounds to `u` itself. Only "The keep test is a multiplication, as the GPU's must be" fails ("update: a division"). The GPU test still passes: its given shader multiplies, and in its 4,096 streams the CPU's division happened to choose as the multiplication does. Only lavapipe was run here.

**Also required.** `noexcept`, as the header declares it: two additions, a multiplication and a comparison cannot
throw. Without it cl (MSVC 19.51) refuses the definition: "error C2382: 'FRG::PathTracing::UpdateReservoir':
redefinition; different exception specifications".

**Write** `UpdateReservoir`, the first function of the new `Reservoir.cpp`.

@details Need a reminder? A reference parameter
`Reservoir& reservoir` is a reference: another name for the caller's own object, not a copy. Whatever the function
changes through `reservoir`, the caller sees in `r` afterwards. A `const` reference, as in Step 10, can only be read.
@end

@nudge
The newcomer's chance must be its weight over everything offered so far. Does "everything" include the newcomer?

@nudge
A candidate of weight 0, offered with `u` 0: which comparison keeps it out?

@mine

@seen Three of 10: the first three tests. The other seven also need `FinalizeReservoir`, Step 9, or later steps.

## Step 9 · The contribution weight {quick sim=9} `void FinalizeReservoir(Reservoir& reservoir) noexcept;`

`FinalizeReservoir` sets `contributionWeight`, Step 2's `W`, once every candidate has been offered. Every number it
needs is already in the reservoir.

```
Reservoir r{3u, 0.5f, 4.0f, 8u, 0.0f}; // r: sample 3, targetPdf 0.5, weightSum 4, count 8, contributionWeight 0
FinalizeReservoir(r);                  // r.contributionWeight: 1, which is 4 / (8 x 0.5); the rest as it was
Reservoir empty;                       // empty: every field 0
FinalizeReservoir(empty);              // empty.contributionWeight: 0: nothing was kept
```

**The contract.** `contributionWeight` becomes `weightSum / (count x targetPdf)`, the count made a `float`, or 0 when
`count` is 0 or `targetPdf` is not above 0. Nothing else in the reservoir changes.

Two more cases, each the test's:

| The reservoir | `W` | Why |
|---|---|---|
| `Reservoir{1u, 0.0f, 0.0f, 3u, 0.0f}` | 0 | nothing kept: 0 / (3 x 0) would be NaN, not a number |
| `Reservoir{1u, 0.5f, 0.0f, 0u, 0.0f}` | 0 | count 0: 0 / (0 x 0.5) is NaN too. `UpdateReservoir` never makes one, but a reservoir filled by hand, or read back from a buffer, can be |

@byhand
Q: A version leaves out the count: `W = weightSum / targetPdf`. What is `r`'s `W`?
A: 8, eight times too large: Step 5's case 3, where band B came out 0.9651. Five tests fail (`renders/mutations.out`, "finalize: W without M").
Q: A version with no check at all. What is `empty`'s `W`?
A: NaN, 0 / 0. "The contribution weight, and nothing kept" fails ("finalize: no guard").
Q: A version checks only the target. Which row of the table goes wrong?
A: The second: NaN, where 0 was due ("finalize: no count guard").

**Also required.** `noexcept`, as in Step 8: one comparison and one guarded division cannot throw. A finalise that also
clears the sum fails only the GPU test, which compares your sum after finalising with the GPU's ("finalize: the sum
cleared as well"). On a machine with no Vulkan device, where that test is skipped, this is checked only by reading.

**Write** `FinalizeReservoir`.

@details Need a reminder? The conditional operator
`c ? a : b` is `a` when `c` is true and `b` when it is false, in one expression: `int sign = x < 0 ? -1 : 1;`. An `if`
with an `else` does the same in two statements.
@end

@nudge
A reservoir can give no estimate in two ways. Which two fields tell you so?

@mine

@seen Six of 10. The GPU test passes too: its shader is given, and it needs only your Steps 8 and 9.

## Step 10 · Combine {think sim=10} `bool CombineReservoirs(Reservoir& into, const Reservoir& other, float targetPdfHere, float u) noexcept;`

`CombineReservoirs` is Step 4's combine: it offers a finalised reservoir, `other`, to `into`, as one candidate that
stands for all of `other`'s. `targetPdfHere` is `p_hat` of `other`'s kept sample at `into`'s pixel; `u` is a uniform
random number in [0, 1).

```
Reservoir other{1u, 2.0f, 6.0f, 3u, 0.0f};                  // other: sample 1, targetPdf 2, weightSum 6, count 3
FinalizeReservoir(other);                                   // other.contributionWeight: 1, which is 6 / (3 x 2)
Reservoir into;                                             // into: every field 0
bool kept = CombineReservoirs(into, other, 0.5f, 0.0f);     // kept: true; into: sample 1, targetPdf 0.5, weightSum 1.5, count 3
Reservoir nothing{0u, 0.0f, 0.0f, 4u, 0.0f};                // nothing: count 4, nothing kept, contributionWeight 0
bool again = CombineReservoirs(into, nothing, 1.0f, 0.0f);  // again: false; into: sample 1, weightSum 1.5, count 7
```

`other` was offered with weight 0.5 x 1 x 3 = 1.5 and target 0.5, this pixel's. `nothing` weighs 1 x 0 x 4 = 0, so
Step 8's strict test never keeps it, but its 4 candidates were seen, and they count: 3 + 4 = 7.

**The contract.** `CombineReservoirs` offers `other.sample` to `into` as `UpdateReservoir` offers a candidate, with
weight `targetPdfHere` x `other.contributionWeight` x `other.count`, target `targetPdfHere` and the caller's `u`. Then
`into.count` is its count from before plus `other.count`; it returns whether the sample was kept, and finalises nothing.

One more case, the test's: two RIS reservoirs of 4 combined into an empty one, 200,000 times, each with its own
target. The count is 8 every time, the average 1/3 and the spread about 0.152, as one reservoir of 8 (Step 4).

@byhand
Q: A version leaves `other.count` out of the weight. What is `into.weightSum` after `kept`?
A: 0.5, a third of 1.5: each reservoir weighs as one candidate, not as all it saw. Step 5's case 4, band D 0.0840. Two tests fail (`renders/mutations.out`, "combine: without the other M").
Q: A version weighs with `other.targetPdf` in place of `targetPdfHere`. What is `into.weightSum` after `kept`?
A: 6, 2 x 1 x 3: how much the neighbour wanted the sample, not how much this pixel does. "Another pixel's reservoir is weighed by this pixel's target" fails ("combine: the other target"). Keeping `other.targetPdf` as the target fails the same test: `into.targetPdf` 2 where 0.5 was due ("combine: the other target kept").
Q: A version never puts the count right. What is `into.count` after `kept`, and after `again`?
A: 1, then 2: `UpdateReservoir` counted one candidate each time. Step 5's case 5, band D 0.8892, four times too bright. Three tests fail ("combine: the count not summed").
Q: A version calls `FinalizeReservoir(into)` before it returns. Which test sees it?
A: None. `into.contributionWeight` is 1 after `kept`, where it was 0, but the caller finalises once after the last combine, and that replaces it. Every test passes ("combine: finalises into (passes)"): this rule is checked only by reading your code.

**Also required.** `noexcept`, as in Step 8: arithmetic and Step 8's function, `noexcept` itself, cannot throw. The
offer uses the caller's `u`: a fixed 0.5 in its place fails "Two reservoirs combined behave like one that saw
everything" ("combine: not the caller's u (0.5)"). A combine that always answers `true` fails "A reservoir that kept
nothing adds only its count" ("combine: always reports kept").

**Write** `CombineReservoirs`.

@details Need a reminder? Converting an integer to a float
`float(n)` gives the float nearest the integer `n`: `float(3u)` is 3.0. Written out, it shows where the conversion
happens; every whole number up to 2^24 is exact in a float.
@end

@nudge
`UpdateReservoir` changes `into.count`. What do you need to keep before you call it?

@nudge
Three numbers make the offer's weight. Which `p_hat` is one of them: the one `other` kept, or this pixel's?

@mine

@seen Nine of 10. "Sixteen bytes on the GPU, two buffers a frame" waits for `ToGpu` and `PlanReservoirBuffers`, Step 11.

## Step 11 · The GPU's form {quick sim=11} `GpuReservoir ToGpu(const Reservoir& reservoir) noexcept;   ReservoirPlan PlanReservoirBuffers(VkExtent2D extent) noexcept;`

`ToGpu` gives the 16 bytes a pixel the GPU stores. `PlanReservoirBuffers` says what a frame's reservoir
buffers cost for an image of `extent`. The header gives both structs:

| Struct | Field | Type | Offset, or default |
|---|---|---|---|
| `GpuReservoir` | `sample` | `uint32_t` | offset 0 |
| | `weightSum` | `float` | offset 4 |
| | `count` | `uint32_t` | offset 8 |
| | `contributionWeight` | `float` | offset 12 |
| `ReservoirPlan` | `bytesPerBuffer` | `uint64_t` | 0 |
| | `buffers` | `uint32_t` | 2: this frame's and last frame's |
| | `totalBytes` | `uint64_t` | 0 |

`GpuReservoir`'s order is the GLSL struct's that later shaders declare: [Lesson 148](lesson:148)'s apps write it as
`struct StoredReservoir { uint light; float weightSum; uint count; float W; }`. The target stays behind: the GPU works
it out again from the sample. So the GPU's four numbers are not the reservoir's four: `W` takes the target's place.

```
GpuReservoir g = ToGpu(Reservoir{9u, 0.25f, 3.0f, 12u, 1.5f}); // g: sample 9, weightSum 3, count 12, contributionWeight 1.5
ReservoirPlan p = PlanReservoirBuffers({1920u, 1080u});       // p: bytesPerBuffer 33177600, buffers 2, totalBytes 66355200
ReservoirPlan big = PlanReservoirBuffers({65536u, 65536u});   // big.bytesPerBuffer: 68719476736, which is 2^36
```

**The contract.** `ToGpu` copies `sample`, `weightSum`, `count` and `contributionWeight` into the `GpuReservoir`
fields of the same names. `PlanReservoirBuffers` gives `bytesPerBuffer` width x height x 16, worked out in 64 bits,
`buffers` 2, and `totalBytes` the two multiplied.

@byhand
Q: A version works the bytes out as `extent.width * extent.height * sizeof(GpuReservoir)`. What is `big.bytesPerBuffer`?
A: 0. `extent.width * extent.height` is two `uint32_t` multiplied, so it is worked out in 32 bits: 2^32 wraps to 0 before `sizeof` makes anything 64-bit. "Sixteen bytes on the GPU, two buffers a frame" fails (`renders/mutations.out`, "plan: 32 bits").
Q: A version sets `totalBytes` to one buffer's bytes. What is `p.totalBytes`?
A: 33,177,600, half of what two buffers take. The same test fails ("plan: one buffer").
Q: A version swaps the sum and `W` in `ToGpu`. What is `g.weightSum`?
A: 1.5. The test checks all four fields ("gpu: W and the sum swapped"), and a shader reading the buffer would take `W` for the sum.

**Also required.** Both `noexcept`, as the header declares them, the same rule as Step 8's.

**Write** `ToGpu` and `PlanReservoirBuffers`.

@details Need a reminder? Unsigned arithmetic wraps
A `uint32_t` result keeps only the low 32 bits of the true one: 4,294,967,295 + 1 comes out 0. Before an operation,
both sides are made one type, the wider one, so a `uint64_t` times a `uint32_t` is worked out in 64 bits.
@end

@mine

@seen All 10. Under the count, six INFO lines from the framework's log: the GPU test made a device on lavapipe and
built its compute pipeline.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
TestEngine.bat 145
TestEngine.bat 145 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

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

**Done when** all 10 pass, and `TestEngine.bat 145 upto` passes too. On the course's GPU it ends with
`1288 of 1288 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that this
machine cannot run. The last test of this lesson runs a compute shader; on a machine with no Vulkan device it is
skipped, and says why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 22 small changes to the [[reference]] engine's code for this lesson, and
`renders/mutations.out` says which test caught each. The run counts 14 tests: these 10 and 4 from TestMain.cpp and
TestCraft.cpp, the test program's own files, which the mutation program builds in too. 20 changes were caught. {os|1 does
not build: `UpdateReservoir` without `noexcept` (error C2382). 1 passes|1 passes
because GCC builds it with a warning (clang refuses it): `UpdateReservoir` without `noexcept`. 1 more passes} every test, as it should: the finalise inside
the combine (Step 10), checked only by reading.
@end

@box At work
ReSTIR, in the 2020 paper and in the renderers built on it since, keeps a reservoir like this one for every pixel:

- candidates from the lights, resampled with a target that leaves out the shadow ray;
- combined across neighbours and frames;
- one shadow ray for the sample that survives.

Lesson 146 builds the first part of it.
@end

# Where this shows up next

- [Lesson 146](lesson:146) is ReSTIR for direct light.
