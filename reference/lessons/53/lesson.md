lesson: 53
title: Testing: checking results
emoji: 🎯
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.
shape: 4

# Warm-up

One fixit from Lesson 52, about ten minutes. A colleague's two anisotropy tests never fail, and one of them has never
checked anything: it is skipped on every GPU. Before you open a hint, write down the two questions Lesson 52 asks about
a feature, and which one their skip asks.

@fixit 52a

# Before you start

@outcome
Tests that check a GPU's result against what is known of the right answer, and no more loosely. They check counts
exactly, a rounded colour against the nearest code, and a float sum within a bound worked out from the arithmetic. You
write four tests of `ImageStats`, three small GPU computations given to you. Then the judge runs your tests on the
correct code and on seven planted bugs.

**Time:** about two hours (ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged).

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three kinds of right answer {background}

@figure kinds

A test that reads back what the GPU computed must say what counts as right. There are three kinds of answer:

- **Exact.** A count, an integer, a bit pattern. One off is a bug, never noise.
- **The nearest.** A colour rounded to an 8-bit code. The test works out the exact value on the CPU and accepts only
  the codes the rounding allows.
- **Within a bound.** Arithmetic in 32-bit floats. Each operation rounds, by an amount the specification limits, so the
  error of a whole computation has a bound that can be worked out.

A {{tolerance|tolerance|tolerance,tolerances|How far from the expected value a check still accepts a result.}} is how
far from the expected value a check still accepts a result. Too tight, and correct code fails on another GPU; too
loose, and a bug passes. This lesson works each tolerance out.

## Step 2 · Reading back, and the reference {background}

**Where it sits.** Each of `ImageStats`'s three functions runs one *compute shader* ([Lesson 30](lesson:30#step-1)
ran one; Lesson 55 builds them). A compute shader runs on its own, not as part of a draw, once for each item of work.
It writes into a buffer the CPU can map, and a barrier from the compute shader stage to the host makes those writes
visible to the CPU's reads: [Lesson 26](lesson:26#step-15), Step 15's read-back barrier. Then the function copies the
result out.

The test compares that result with a
{{reference|reference|reference,references|The same computation done another way, on the CPU and in higher precision, whose result a test compares with the code under test.}}:
the same computation done on the CPU, in `double`, where the rounding of 32-bit floats does not happen. Two rules keep
that comparison fair:

- **The same inputs every run.** Random values from a fixed seed, so a failure can be run again. They are made from
  `std::mt19937`'s own 32-bit numbers, which the C++ standard fixes for each seed, and not through
  `std::uniform_real_distribution`, whose way of making floats each standard library chooses for itself.
- **The reference is not the code under test.** It is written from the specification, in another precision, so a
  mistake in the shader is not repeated in the check.

@details Deeper: the flush and the invalidate
The result buffer is `MemoryUsage::HostCached`. For it the framework's allocator takes the first memory type that is
host visible, cached and coherent; failing that, one visible and cached but not coherent; failing that, one visible and
coherent. This GPU has one memory type, with every one of those flags (vulkaninfo):

@terminal renders/make.out 16-17

`ImageStats` still flushes its own writes to the buffer and invalidates it before reading
([Lesson 16](lesson:16#step-1)), because on a GPU of the second kind those two calls matter. Here the memory is
coherent, so that path has not been run.
@end

## Step 3 · The nearest code, and the ties {background}

A *tone map* turns a brightness, which can be any size from 0 up, into a number from 0 to 1 that fits a colour code.
`TonemapToUnorm8`'s is x / (1 + x): 0 gives 0, 1 gives a half, and a large x comes close to 1. The *exposure* is a
factor each value is multiplied by first, as a camera's exposure makes a picture lighter. The value 2 at exposure 1.5
is x = 3, and 3 / 4 of 255 is 191.25.

@figure nearest

The shader writes `packUnorm4x8(vec4(x / (1.0 + x), 0.0, 0.0, 0.0))` and keeps the first component's 8-bit code. GLSL
defines `packUnorm4x8`'s conversion as `round(clamp(c, 0, +1) * 255.0)`, and `round` as the nearest whole number,
except that "The fraction 0.5 will round in a direction chosen by the implementation". A value exactly halfway between
two codes is a *tie*. So the right code is the nearest, and only at a tie may it go either way.

The course's GPU is lavapipe, Mesa's software GPU, `llvmpipe (LLVM 21.1.7, 256 bits)`, on Windows 11; no hardware GPU
was measured. A plain Vulkan program gave it 65536 random values from 0 to 8, at exposure 1.5, then five chosen values
at exposure 1. The program is not in your copy, because it makes its values the way your test will. Its output
(`renders/make.out`):

@terminal renders/make.out 1-10

All 65536 got the nearest code (line 2). The value 1 at exposure 1 is exactly 127.5, a tie, and became
128 (line 8). Seven values have an exact code within 0.0001 of a half (line 4): there the shader's own float arithmetic
decides which side it falls.

That arithmetic is bounded by the precision table of the Vulkan specification (1.4.357, "Precision of Core SPIR-V
Instructions"), which counts in ULP. A
{{ULP|ulp|ULP,ULPs|A unit in the last place: the gap between a float and the next float up. For a float from 128 to 256 it is 2^-16.}}
is the gap between a float and the next float up: for a float from 128 to 256 it is 2^-16. An add and a multiply are
"Correctly rounded": the exact result, rounded to a float. A division is within 2.5 ULP for a divisor from 2^-126 to
2^126 (or 0), and has no bound outside that range. A few ULP of a code under 256 is under a thousandth of a code. So
the check is "within 0.5 of the exact value, plus a few ULP of it".

@details Deeper: why not one code either way
Vulkan's own conversion to a normalized number, used by a clear or an image store, promises less than `packUnorm4x8`.
That conversion gives "one of the two unsigned binary integer values with exactly b bits which are closest to the
floating-point value r" (specification 1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point").
[Lesson 49](lesson:49#step-5), Step 5 measured a clear, and its checks allow one step for each normalized component.
One step either way of a rounded reference is looser than either rule: it also accepts the code beyond the two around
the exact value.
@end

## Step 4 · A bound from arithmetic {background}

`MeanOnGpu`'s shader adds the values one at a time, in order, in 32-bit floats, then divides by the count. Each add is
"Correctly rounded". Rounded which way? To the nearest float only if the shader declares the `RoundingModeRTE`
execution mode (a SPIR-V setting for the whole shader). Otherwise the specification allows "either the floating-point
value closest to and no less than x or the value closest to and no greater than x". This shader's only execution mode
is its workgroup size, 1: one invocation does all the adding (the last two lines below). So each add may be off by up
to one ULP of its result, either way.

One ULP of a float is at most 2u of its value, with u = 2^-24. The sum of n values is then off by at most
(n - 1) × 2u times the sum of their sizes, Σ|x|, leaving out the terms in u², which are far smaller. The division adds
2.5 ULP, at most 5u.

One mean by hand: 1, 2, 3 and 4, so n = 4 and Σ|x| = 10. The three adds give 3, 6 and 10, each at most Σ|x|. So each
is off by at most 2u × 10, and the sum by 3 × 2u × 10 = 60u: 15u of the mean, once divided by 4. The division adds at
most 5u of the mean 2.5, 12.5u. In all 27.5u, about 1.64e-6 (arithmetic). This GPU gives exactly 2.5 (Step 10): the
bound is what a GPU may do, not what this one does.

The same program measured three means (the error and the bound as fractions of the exact mean):

@terminal renders/make.out 11-15

The error is far inside the bound every time. The last column: a mean divided by n - 1 instead of n is off by
about 1 / n. At 4096 values the bound is twice 1 / n, so that bug would pass. At 256 values the bound is about 127
times smaller than 1 / n. A test can see only a bug whose error is larger than what it allows, so the test uses 256.

@details Deeper: the terms in u²
Kept in, they make the bound (n - 1) 2u / (1 - (n - 1) 2u) times Σ|x|: larger by a factor of 1 + 3.0e-5 at 256
values (arithmetic). The tests leave it out. Rounded to the nearest, each add would be off by at most u, and the adds'
part of the bound would halve. A test built on that half is not promised to pass on a GPU that rounds toward zero.
@end

## Step 5 · When a tolerance hides a bug {background}

In Part 3 you write four tests: the nearest code, the ends, the mean, and the histogram. The judge (Step 7) runs them on
the correct code and on seven planted bugs, each a small change to one of the three shaders. For each bug it says
whether a test failed on it. Here are the four tests with two checks loosened the way they often are: a code may be one
either way of the rounded exact value, and a mean may be within one percent. The judge, on the planted bugs
(`renders/judged.out`, "loose"):

@terminal renders/judged.out 5-31

Three bugs go through. Bug 01 truncates every code instead of rounding it, so a code whose exact value has a fraction of
a half or more comes out one too low: one code either way allows it. Bug 03 divides by 255 instead of 256 (0.39
percent off, Step 4's 1 / n), and bug 04 leaves the last value out of the sum. Both are inside one percent. Checks like
these are often chosen so that a test "is not flaky"; neither was worked out, and each hides a real bug.

## Step 6 · The ends are exact {background}

Some values have no rounding at all. Vulkan's conversion: "if f is equal to 0.0 or 1.0, then c must be assigned 0 or
2^b - 1", and `round` agrees. In Step 3's run, 0 and 1e-30 gave 0, and 1e30, so large that x / (1 + x) is 1 in a
float, gave 255 (lines 6, 7 and 10). A test of the ends needs no tolerance.

Random values from 0 to 8 never reach the top. At exposure 1.5 they reach x = 12, code 235 (12 / 13 × 255 = 235.4).
Code 255 needs x / (1 + x) of 254.5 / 255 or more, which is x of 509 or more (arithmetic). The large value also stays
below 2^126: 1e30 is about 2^100.

@details Deeper: why not 3e38
Past 2^126, 1 + x is a divisor the precision table does not bound (Step 3). This GPU still gave 255 for 3e38. The
reciprocal 1 / (1 + x) is then about 3.3e-39, and so below the smallest normal float, 1.18e-38 (arithmetic). But
another GPU that divides through a reciprocal may replace it by 0, and write code 0. No GPU here does that: checked
only by reading.
@end

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing\53-checking-results\`:

| File | What it is |
|---|---|
| `subject\ImageStats.hpp` | the three functions and what each promises: your tests check those promises, and no more |
| `subject\ImageStats.cpp`, `ImageStatsSpirv.hpp` | the code and its shaders, with each shader's GLSL above it. Given; you do not change them |
| `MyTests.cpp` | yours: four tests, each with its title, why it matters, a hint, and an empty body |
| `judge.txt`, `planted\` | one world, this GPU, and seven bugs, each one shader replaced. Read them after the judge has named them |

Keep the titles: the judge's report and this page name the tests by them.

@figure judge_tests

Every test here is a GPU test, with the frame of [Lesson 52](lesson:52#step-7), Step 7. `FRG_REQUIRE_GPU()` skips the
test where there is no GPU at all. A `FRG::Test::ValidationWatch` counts the validation errors from where it is made,
and `FRG_CHECK_NO_VALIDATION_ERRORS` fails the test if there were any. `FRG::Test::MakeKit()` gives a kit, your device,
allocator and command pool, held by a `std::unique_ptr`. Made inside a block, it is destroyed before the watch is read,
so an error reported when the device is destroyed is counted too:

```
FRG_TEST("title", "why", "hint")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        // the test's work, with *kit
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
```

Inside, `CHECK(condition)` records a failure and goes on; `CHECK_MESSAGE(condition, message)` prints a message too;
`REQUIRE_MESSAGE` and `REQUIRE` end the test where they fail. `ImageStats` calls your framework, so the judge runs only
once `TestEngine.bat 51` has passed. As shipped, every test is empty. From the course folder:

```
JudgeTests.bat 53
```

@terminal sim/step-0.txt 4-25

No problem on the correct code: none of these tests needs something a device may lack, so passing everywhere is right
for them. But an empty test passes on every bug too, so none of the seven is caught.

# Part 3 · Write the tests

## Step 8 · The nearest code {think sim=8}

"TonemapToUnorm8 writes the code nearest the exact one" checks Step 3's rule on many values. `TonemapToUnorm8`
(`ImageStats.hpp`) takes the kit, the values and the exposure, and returns a `Result` holding one code for each value:

```
std::vector<float> some = {0.0f, 0.25f, 1.0f, 2.0f, 8.0f};
Result<std::vector<uint8_t>> got = TonemapToUnorm8(*kit, some, 1.5f);
    // got: 0, 70, 153, 191, 235. Exactly: 0, 69.55, 153, 191.25, 235.38
```

"Exactly" is r = x / (1 + x) × 255, with x = value × exposure, worked out in `double`: the reference of Step 2. Each
code is within 0.5 of its r.

**The contract.** The test takes 65536 values from 0 to 8, made from a fixed seed, at an exposure that is not 1. It
fails unless every code is within 0.5 of its r, plus a slack of a few ULP of r. It fails once, saying how many codes
are wrong and naming the first: its value, its code and its r.

Further cases, the same five values, measured on this GPU:

| Version | Exposure 1.5 | Exposure 1 |
|---|---|---|
| correct | 0, 70, 153, 191, 235 | 0, 51, 128, 170, 227 |
| bug 01, truncates | 0, **69**, 153, 191, 235 | 0, 51, **127**, 170, **226** |
| bug 02, the exposure after the curve | 0, **76**, **191**, **255**, **255** | 0, 51, 128, 170, 227: the same as correct |

The slack is r × 8 × 2^-23. One ULP of a float near r is r × 2^-24 or more, up to r × 2^-23, so the slack is at least
8 ULP of r.

@details Deeper: why 8 ULP is enough
The shader multiplies, adds and divides, and `packUnorm4x8` multiplies by 255, which the precision table does not
list: taken as one more multiply. To first order that is 2u + 2u + 5u + 2u = 11u of r (Step 4's u, 2^-24); the slack
is 16u of r.
@end

@byhand
Q: The check "within one code of std::round(r)" instead. Which planted bug goes through?
A: Bug 01. Truncating gives a code at most one below the nearest, always inside one code either way. Measured: `renders/judged.out`, "loose", bug 01 NOT CAUGHT.
Q: The test at exposure 1 instead of 1.5. What does the judge say about bug 02?
A: NOT CAUGHT (`renders/judged.out`, "exposure1"). Bug 02 multiplies the curve by the exposure; at exposure 1 that changes nothing, as the table's last column shows.
Q: For the value 8 at exposure 1.5, r = 235.38. How large is the slack, in codes?
A: 235.38 × 8 × 2^-23 = 0.000224 of a code (arithmetic). A float near 235 has a ULP of 2^-16, so this is 14.7 ULP.
Q: The check `code == std::lround(r)`, with no slack. Does the judge pass it?
A: Yes: PASS (`renders/judged.out`, "lround"). On this GPU every code is the nearest and none of the 65536 is a tie (Step 3, line 2). On a GPU whose float arithmetic sends a value within the slack of a half the other way, the check fails correct code. The judge has one GPU and cannot see that: checked only by reading.

**Also required.**

- The test stops (`REQUIRE_MESSAGE`, `REQUIRE`) unless the codes came back, as many as the values: checked only by
  reading, since the subject never fails here.
- The message prints each code as a number.

@details Deeper: why stop there
Reading the value of a `Result` that holds an error is a bug ([Lesson 10](lesson:10)), and reading past the end of the
codes is undefined, so the checks after them must not run.
@end

**Write** the test in `MyTests.cpp`.

@details Need a reminder? Random numbers that repeat, and a float written in hexadecimal
`std::mt19937 rng(53u);` (header `<random>`) makes a generator from the seed 53; each `rng()` gives its next 32-bit
number, the same sequence for that seed with every compiler. `0x1p-3f` is a float literal in hexadecimal: 1 times
2^-3, exactly 0.125. A `uint8_t` written to a message with `<<` prints as a character: `int(code)` prints the number.
@end

@nudge
Two small functions above the tests, in an unnamed namespace, keep this test short. One makes the values; what does
the other work out? Which of the two does Step 10 use again?

@nudge
A float has 24 bits of precision. How many bits of `rng()`'s 32 can become a float from 0 to 1 exactly, and what do
you multiply them by?

@nudge
65536 failed checks say less than one. What do you count in the loop, what do you remember, and what does the one
check after the loop say?

@mine

@seen

## Step 9 · The ends {quick sim=9}

"TonemapToUnorm8 writes 0 and 255 exactly at the ends" checks Step 6's rule, which Step 8's values never reach:

```
std::vector<float> far = {0.0f, 1e-30f, 1.0f, 100.0f, 1e30f};
Result<std::vector<uint8_t>> atOne = TonemapToUnorm8(*kit, far, 1.0f);   // 0, 0, 128, 252, 255
```

**The contract.** At exposure 1, the values 0, 1e-30 and 1e30 must give the codes 0, 0 and 255, exactly, each
checked on its own so that a failure names which end.

Further cases, the same five values: bug 07, which holds the curve just below 1, gives 0, 0, 128, 252, **254**; bug
01 gives 0, 0, **127**, 252, 255. Only a value whose code should be 255 shows bug 07, and none
of Step 8's values is one. 3e38 is no better top end than 1e30: it is past 2^126 (Step 6's Deeper box).

**Also required.** The test stops unless the codes came back, as in Step 8. Comparing `int(code)` makes a failure print
a number.

**Write** the test.

@mine

@seen

## Step 10 · A bound worked out {think sim=10}

"MeanOnGpu is as close as a sum in order can be" checks Step 4's bound. `MeanOnGpu` (`ImageStats.hpp`) returns the
mean in a `Result<float>`:

```
std::vector<float> four = {1.0f, 2.0f, 3.0f, 4.0f};
Result<float> average = MeanOnGpu(*kit, four);   // 2.5
```

**The contract.** The test takes 256 values from 0 to 8, made by Step 8's function from a fixed seed. It fails unless
the GPU's mean is within (n - 1) × 2u × Σ|x| / n + 2.5 × 2u × |exact| of the exact mean, u = 2^-24, worked out each
run. Its message names the GPU's mean, the exact mean and the bound.

Further cases, the same four values, measured on this GPU: bug 03 gives 3.33333325 (10 / 3 as a float), and bug 04
gives 1.5 (6 / 4, the last value left out). No values at all is an `InvalidArgument` error, "the mean of no values".

The exact mean here has no rounding. Each value is k × 2^-21 with k below 2^24, so a sum of 256 of them needs at most
32 bits, which a `double` holds, and dividing by 256 is exact.

@byhand
Q: The bound for 256 values all equal to 1, in units of u? Compare it with Step 4's run at 256 values.
A: 255 × 2u × 256 / 256 + 2.5 × 2u × 1 = 510u + 5u = 515u, about 3.07e-5 (arithmetic): the bound on the 256-value line of Step 4's run. With every value positive, Σ|x| / n is the mean, so the bound as a fraction of the mean is (n - 1) × 2u + 5u, whatever the values.
Q: The same test on 4096 values. Is bug 03 caught?
A: No: at 4096 values the bound is twice 1 / n (Step 4). Bug 04 hides too: its error, the last value / 4096, is under 8 / 4096 = 0.00195, and with seed 54 the bound is 0.00196 (arithmetic). The judge says bugs 03 and 04 NOT CAUGHT (`renders/judged.out`, "n4096").
Q: Bug 04 is off by the last value / 256. With seed 209, the last value is 0.019. Is bug 04 caught?
A: No. The bound is 0.000125 here, so bug 04's error hides under it when the last value is under 256 × 0.000125, 0.0319 (`renders/seeds.out`, line 3: arithmetic, on the CPU). The judge says bug 04 NOT CAUGHT with seed 209 (`renders/judged.out`, "seed209"). With seed 54 the last value is 0.970, and bug 04's error is 31.2 times the bound. Of seeds 1 to 100000, 408 (1 in 245) hide bug 04 (the same arithmetic, line 4).
Q: Why the sum of sizes, Σ|x|, and not the size of the sum?
A: With values of both signs the sum can be near 0 while each add still rounds by up to 2u of its own result. All the values here are positive, so the two are equal and the judge cannot tell them apart: checked only by reading.

**Also required.** The test stops unless the mean came back. Use seed 54: some seeds hide bug 04.

**Write** the test.

@nudge
Two sums in `double` from one loop over the values. Which two, and which one does the bound use?

@nudge
The bound has two parts. Which comes from the adds, and which from the one division?

@mine

@seen

## Step 11 · Counts are exact {quick sim=11}

"HistogramOnGpu counts every code exactly" checks Step 1's first kind. A *histogram* counts how often each value
occurs, in one counter per value; each counter is a *bin*. `HistogramOnGpu` (`ImageStats.hpp`) has 256 bins, and bin c
counts the codes equal to c:

```
std::vector<uint8_t> few = {0, 255, 255, 7};
Result<std::array<uint32_t, 256>> counted = HistogramOnGpu(*kit, few);
    // counted: bin 0 holds 1, bin 7 1, bin 255 2; the other 253 bins 0
```

**The contract.** The input holds every code from 0 to 255, code c (c % 7) + 1 times, 1018 codes in all. The test
fails unless bin c holds exactly (c % 7) + 1, with one `CHECK_MESSAGE` for each bin naming the code, what its bin held
and what it should hold.

Further cases, measured on this GPU: on `few`, bug 05 (the last code not counted) leaves bin 7 at 0. Bug 06 (255
counted as 254) puts 2 in bin 254 and 0 in bin 255. The test with codes 0 to 254 only lets bug 06 through
(`renders/judged.out`, "no255"): bug 06 is right on every input without a 255.

Codes 1 apart have different counts, so a swap of neighbouring bins would show. Codes 7 apart have the same count (bins
0 and 7 both 1), so a swap of those would not. No planted bug swaps bins: checked only by reading.

**Also required.** The test stops unless the bins came back.

**Write** the test.

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
JudgeTests.bat 53
```

@tests
TonemapToUnorm8 writes the code nearest the exact one | the nearest; bugs 01, 02
TonemapToUnorm8 writes 0 and 255 exactly at the ends | exact at the ends; bug 07
MeanOnGpu is as close as a sum in order can be | a bound; bugs 03, 04
HistogramOnGpu counts every code exactly | exact; bugs 05, 06

**Done when** the judge says PASS. The bounds here are the arithmetic as the specification limits it, not as this GPU
happens to do it, so a GPU that rounds differently within those limits passes too. The judge cannot tell a check that
is too tight: it has one world, this GPU, and planted bugs only.

@box At work
A larger test suite meets the same question for every result it reads back. Each tolerance in it can be worked out as
this lesson's are, from the precision table and the conversion rules, and then tried against a bug it must still
catch, as the judge does here.
@end

# Going deeper

@details A planted bug that changed nothing
An early version of planted bug 04 added the values in 16-bit floats, through `unpackHalf2x16(packHalf2x16(...))`, and
its means came out the same as the correct ones (that version was not run again here). Rebuilt for this page, a mean
shader whose running sum goes through a 16-bit float after every add (`renders/halfmean.comp`) ran beside the
subject's own mean shader, on this GPU:

@terminal renders/halfmean.out 1-11

The SPIR-V the GPU was given still holds both instructions (lines 2 and 3). Kept in 16 bits, a sum of 256 values
(1063.387 here) would move in steps of 0.5 from 512 and of 1 from 1024. A sum of 65536 values (261961.144) cannot
be held at all: the largest 16-bit float is 65504 (arithmetic). {os|Yet the means came out with the same errors as the
correct ones: the round trip had no effect on them. Where it went was not looked into. A planted bug must be checked to
change the result before it judges tests; this one was replaced.|On Linux it shows: the three means of `halfmean.comp` are each further off than
the bound, the last by 0.937 of its value. On Windows, with an older lavapipe, the same shader's means came out with
the same errors as the correct ones: there the round trip had no effect, and where it went was not looked into. A
planted bug must be checked to change the result before it judges tests; this one was replaced.}
@end

# Where this shows up next

- [Lesson 54](lesson:54) sweeps tests over formats, sizes, layers and levels, and the edge cases this lesson's Step 6
  began.
