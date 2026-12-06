lesson: 53
title: Testing: checking results
emoji: 🎯
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.

# Warm-up

One fixit from Lesson 52, about ten minutes. A colleague's anisotropy test never fails, and has never checked
anything: it is skipped everywhere. Before you open a hint, write down the two questions Lesson 52 asks about a feature, and which one their
skip asks.

@fixit 52a

# Before you start

@outcome
Tests that check a GPU's result against what is known of the right answer, and no more loosely: exactly, for counts;
the nearest code, for a rounded colour; within a bound worked out from the arithmetic, for a float sum. In this lesson you
write four tests of `ImageStats`, three small GPU computations given to you. Measured on the course's GPU: how close
its codes and its sums come to the exact answers, and which planted bugs two loose checks, one code either way and
one percent, let through. Then the judge runs your tests on the correct code and on seven planted bugs.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three kinds of right answer {background}

A test that reads back what the GPU computed must say what counts as right. There are three kinds of answer, and each
asks for its own check:

@figure kinds

- **Exact.** A count, an integer, a bit pattern: the GPU's answer equals the expected one, or it is wrong. One count
  off is a bug, never noise.
- **The nearest.** A colour rounded to an 8-bit code: the right code is the one nearest the exact value, and a test
  can work out the exact value on the CPU, in `double`, and accept only what the rounding allows.
- **Within a bound.** Arithmetic in 32-bit floats: each operation rounds, by an amount the specification limits, so the
  error of a whole computation has a bound that can be worked out, not guessed.

A tolerance is the check's statement of what the code may get wrong. Too tight, and correct code fails on another GPU;
too loose, and a bug passes. This lesson works each tolerance out from the specification and the arithmetic.

## Step 2 · Reading back, and the reference {background}

Each of `ImageStats`'s functions runs one compute shader on the kit's device and reads the result back from a
host-visible buffer, after a barrier that makes the shader's writes visible to the host: the same barrier as Lesson 26,
Step 15's read-back barrier, recorded here as a plain `vkCmdPipelineBarrier` from the compute shader stage to the host.
The buffer is `MemoryUsage::HostCached`, which the framework's allocator takes coherent where the GPU has such memory, as the course's
GPU does, but not coherent where that is all it has; so `ImageStats` flushes its own writes to the buffer and
invalidates it before reading (Lesson 16). On the course's GPU the memory is coherent, and the path where those calls
matter has not been run here. The test then compares what came back with a reference: the same
computation done on the CPU, in `double`, where the rounding of 32-bit floats does not happen. Two rules keep that
comparison fair:

- **The same inputs every run.** Random values, from a fixed seed: a failure can be run again, and a run compared with
  yesterday's. They are made from `std::mt19937`'s own numbers, which the C++ standard fixes, and not through
  `std::uniform_real_distribution`, whose way of making floats each standard library chooses for itself: 24 random
  bits, exactly a float, give the same values with every compiler.
- **The reference is not the code under test.** It is written from the specification, in a different precision, so a
  mistake in the shader is not repeated in the check.

## Step 3 · The nearest code, and the ties {background}

`TonemapToUnorm8`'s shader writes `packUnorm4x8(x / (1 + x))`. GLSL defines `packUnorm4x8`'s conversion as
`round(clamp(c, 0, +1) * 255.0)`, and `round` as the nearest whole number, with a half going "in a direction chosen by
the implementation". So the code must be the one nearest the exact value; only at a half may it go either way. The
course's GPU is lavapipe, Mesa's software GPU, which runs the shaders on the CPU; no hardware GPU was measured. On it,
65536 random values:

@terminal renders/make.out 1-10

Every one of the 65536 is the nearest (line 2), and the largest distance from the exact value is just under a half
(line 3). The value 1, at exposure 1 (lines 5 to 10 are run at exposure 1), gives exactly 127.5 and became 128 (line
8): a tie, gone up to 128, which is also the even code, so one tie cannot tell the two ways apart. Seven values have an
exact code within 0.0001 of a half (line 4): there the shader's own float arithmetic, not the rounding, decides. The
specification's precision table bounds it: adds and multiplies are "Correctly rounded" (the exact result, rounded to a
float: Step 4 says which way), a division within 2.5 ULP for a divisor from 2^-126 to 2^126 (or 0), with no bound given
outside that range. A ULP, a unit in the last place, is the gap between a float and the next one up. A few ULP of a
value under 256 is under a thousandth of a code, so the check is "within 0.5 of the exact value, plus a few ULP of
it".

@figure nearest

That is narrower than the rule for what an image store or a clear writes, Vulkan's conversion to a normalized value,
which promises only "one of the two ... values ... closest" (Lesson 49, Step 5 measured a clear, and why either of two
roundings is allowed there). Lesson 49, Step 5 then allowed one step either way of its own rounded reference, which is
simpler, and looser than either rule: it admits a third code, the one beyond the two around the exact value. The tight
form of Vulkan's rule is "one of the two codes around f × 255"; of `packUnorm4x8`'s, "the nearest, or either at a
half".

## Step 4 · A bound from arithmetic {background}

`MeanOnGpu`'s shader adds the values one at a time, in order, in 32-bit floats, then divides by the count. The
precision table calls an add "Correctly rounded": the exact sum, rounded to a float. To the nearest float only if the
shader declares the `RoundingModeRTE` execution mode; otherwise the specification leaves the direction to the GPU,
"either the floating-point value closest to and no less than x or the value closest to and no greater than x". This
shader declares no rounding mode: its only execution mode is its workgroup size (the last two lines below). So each add
is off by less than one ULP of its result, either way, and one ULP of a float is at most 2u of its value, with
u = 2^-24. Rounded to the nearest, it would be half a ULP, at most u, and the bound half as large; a test built on that
is not promised to pass on a GPU that rounds toward zero.

The sum of n values is then off by at most (n - 1) × 2u times the sum of their sizes, |x|, to first order: leaving out
the terms in u², which are far smaller. Kept in, they make the bound (n - 1) 2u / (1 - (n - 1) 2u) times the sum of the
sizes, larger by a factor of 1 + 3.0e-5 at 256 values, which the tests leave out. The division adds 2.5 ULP, at most 5u.
Measured on the course's GPU, for 256, 4096 and 65536 values (the error and the bound as fractions of the exact mean):

@terminal renders/make.out 11-15

The error is far inside the bound every time. But look at the last column: a mean divided by n - 1 instead of n is off by
about 1 / n, and at 4096 values the bound is twice that, so the bug would pass. A test can only see a bug whose error is
larger than what it allows: at 256 values the bound is about 127 times smaller than 1 / n, so the test uses 256.

## Step 5 · When a tolerance hides a bug {background}

The same four tests, with two checks loosened the way they often are: a code may be one either way of the rounded
exact value, and a mean may be within one percent. The judge, on the planted bugs:

@terminal renders/loose.txt 14-32

Three bugs go through. Bug 01 truncates every code instead of rounding it, so every code whose exact value has a
fraction of a half or more comes out one too low: one code either way allows it. Bugs 03 and 04 are each a fraction of a percent off at 256 values, one dividing by 255
instead of 256 (0.39 percent, Step 4's 1 / n), one leaving the last value out of the sum: inside one percent. Both
checks are tolerances chosen so that a test "is not flaky"; neither was worked out, and each hides a real bug.

## Step 6 · The ends are exact {background}

Some values have no rounding at all. Vulkan's conversion says so of 0 and 1: "if f is equal to 0.0 or 1.0, then c must
be assigned 0 or 2^b - 1", and `round` agrees. Lines 6, 7 and 10 above: 0 and a value too small to matter give 0, and one
so large that x / (1 + x) is 1 in a float gives 255. A test of the ends needs no tolerance, and it catches what random
values from 0 to 8 never reach: at exposure 1.5 they reach x = 12 at most, code 235 (12 / 13 × 255 = 235.4), and 255
needs x / (1 + x) of 254.5 / 255 or more, x of 509 or more. The large value stays below 2^126 (1e30 is about 2^100):
past it, 1 + x is a divisor the precision table does not bound (Step 3), and a GPU that divides through a reciprocal
may [[flush]] 1 / (1 + x) to 0 and write code 0.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing/53-checking-results/`:

- `subject/ImageStats.hpp`: the three functions and what each promises. Read it: its promises are what your tests
  check, and no more. `ImageStats.cpp` and `ImageStatsSpirv.hpp`: the code and its shaders, with the GLSL above each.
- `MyTests.cpp`: yours. Four tests, each with its title, why it matters, and a hint, and an empty body. Keep the
  titles as they are: the judge's report and this page name the tests by them.
- `judge.txt` and `planted/`: one world, this GPU, and seven bugs, each one shader replaced. Read them after the judge has
  named them.

@figure judge_tests

As shipped, every test is empty, so every test passes, and the judge says what that misses:

```
REM Linux: ./JudgeTests.sh 53
JudgeTests.bat 53
```

@terminal sim/step-0.txt 6-12

@terminal sim/step-0.txt 14-24

No problem on the correct code: none of these tests needs something a device may lack, so passing everywhere is right
for them. But an empty test passes on every bug too, so none of the seven is caught.

# Part 3 · Write the tests

## Step 8 · The nearest code {think}

@job
Write "TonemapToUnorm8 writes the code nearest the exact one" in `MyTests.cpp`. It tonemaps many values on the GPU at
one exposure, works out on the CPU the exact value each code was rounded from, and checks that every code is the
nearest one, allowing only what `packUnorm4x8`'s definition allows (Step 3) and no more. When codes are wrong, it
fails once, saying how many and naming the first: its value, its code, and the exact value.

@idea
1. **The frame of a GPU test.** The same frame as Lesson 52, Step 8. `FRG_REQUIRE_GPU()` records the test as skipped
   and returns where there is no GPU at all, which never happens under the judge. A `FRG::Test::ValidationWatch` counts
   the validation errors from the moment it is made. `FRG::Test::MakeKit()` (GpuKit.hpp, given) gives a kit, your
   device, allocator and command pool, held by a `std::unique_ptr`; made inside a block, it is destroyed before
   `FRG_CHECK_NO_VALIDATION_ERRORS` reads the watch, so an error reported when the device is destroyed is counted too.
2. **Many values, the same every run.** Many values reach every fraction of a code, so a rounding mistake shows
   wherever it is: 65536 of them, from 0 to 8. They come from a `std::mt19937` with a fixed seed, so a failure can be
   run again; and from its own numbers, which the C++ standard fixes, so they are the same with every compiler (Step
   2): 24 of its bits times 2^-24 are exactly a float in [0, 1). A small function above the tests makes them: Step 10
   uses it again.
3. **An exposure that is not 1.** A shader that applies the exposure after the curve instead of before it (bug 02)
   multiplies the curve by the exposure. Multiplying by 1 changes nothing, so at exposure 1 the two shaders write the
   same codes and the bug passes. At 1.5 they differ.
4. **The GPU's codes.** `TonemapToUnorm8` (ImageStats.hpp) runs the shader and gives back a `Result` holding one code
   for each value, or an error. Reading the value of a `Result` that holds an error is a bug (Result.hpp, Lesson 10), and
   reading past the end of the codes is undefined, so the test stops first if there are no codes, or too few.
5. **The exact value each code was rounded from.** r = x / (1 + x) × 255, with x = value × exposure, worked out in
   `double`, from the header's formula and not from the shader's code: double's 53 bits make the reference's own
   rounding about 10^-13 of a code, so the check measures the shader and not itself, and a mistake in the shader is not
   repeated in the check (Step 2). A second small function works out r.
6. **A distance from r, not a code either way.** The nearest code is within 0.5 of r: Step 3's figure is that window.
   The shader's own float arithmetic can move r by a few ULP of it, so the window grows by a sliver, the slack, on each
   side; where r is within the slack of a half, both codes around it pass, as `round` allows. One code either way would
   let a truncating shader through (bug 01, Step 5).
7. **Count, then report once.** Count the codes outside the window and remember the first; at the end, one check that
   the count is 0, whose message says how many and shows the first. One message with an example says more than 65536
   failed checks.

@plan
1. Above the tests, in an unnamed namespace, write a function that makes a number of values from 0 up to a largest,
   from a seed: a `std::mt19937` made with the seed; each value is its next number shifted right by 8 bits (24 bits
   left), made a `float`, times 2^-24, times the largest.
2. Beside it, a function that gives r for a value and an exposure: the value times the exposure, each made a `double`,
   is x; return x over 1 plus x, times 255.
3. In the test's body, first `FRG_REQUIRE_GPU()`, then a `FRG::Test::ValidationWatch`, then a block for the rest of
   the work, and after the block `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.
4. In the block, make the kit with `FRG::Test::MakeKit()`. Make 65536 values up to 8 with the seed `53u`. Call
   `TonemapToUnorm8` with the kit, the values and the exposure `1.5f`.
5. `REQUIRE_MESSAGE` that the result holds codes, with the error's detail as the message; then `REQUIRE` that there
   are as many codes as values.
6. For each value, work out its r, and the slack, r times 8 times 2^-23. If the distance between its code and r is more
   than 0.5 plus the slack, count it as wrong, and if it is the first, remember its index.
7. After the loop, one `CHECK_MESSAGE` that the count of wrong codes is 0. Its message: how many, of how many, then
   the first wrong one's value, its code (made an `int`, or the stream prints a character) and its r.

@rules
`FRG_REQUIRE_GPU()` first, a `FRG::Test::ValidationWatch` next, the kit inside a block, `FRG_CHECK_NO_VALIDATION_ERRORS` last | `judge.txt` names one world, this GPU, and no "needs" line, so the judge expects every test to pass there, and counts a skip or a failure on the correct code as a problem. The watch made first and checked last is GpuSupport.hpp's rule: "A GPU test makes one first, and checks it last". No planted bug causes a validation error, so the watch is checked only by reading it.
the exposure is not 1 (mine is 1.5) | bug 02 multiplies the curve by the exposure instead of the value; at exposure 1 it writes the same codes as the correct shader, and passes. This follows from the arithmetic (multiplying by 1 is exact); the judge's run shows bug 02 caught at 1.5 (What you see now).
the test stops (`REQUIRE_MESSAGE`, `REQUIRE`) unless the codes came back, as many as the values | Result.hpp: reading the value of a `Result` that holds an error is a bug; reading past the end of the codes is undefined. The subject never fails under the judge, so this is checked only by reading it.
a code is wrong when its distance from r is more than 0.5 plus a slack of at least 8 ULP of r (r × 8 × 2^-23; r × 2^-23 is one ULP of a float near r, or more) | GLSL defines `packUnorm4x8` as `round(clamp(c, 0, +1) * 255.0)`, the nearest code, a half either way (Step 3). The shader's own arithmetic changes r a little first: the specification's precision table bounds its multiply and its add to under 1 ULP each, at most 2u of the result (u = 2^-24, Step 4), and its division to 2.5 ULP, at most 5u; neither of its tables lists `packUnorm4x8`, whose ×255 GLSL defines as a float multiply, taken here as one more ULP, 2u. Together at most 11u of r, to first order; the slack, r × 8 × 2^-23, is 16u of r, and still under a thousandth of a code. 0.5, not 1: one code either way lets bug 01, the truncating shader, through (Step 5's loose run); 0.5 catches it (What you see now).
not `code == std::lround(r)` | it would pass this judge, because every code here is the nearest and none is a tie (Step 3, line 2); but on a GPU whose float arithmetic sends a value within the slack of a half the other way, it fails correct code, which the specification allows. The judge has one GPU and planted bugs only, so it cannot tell a check that is too tight (Step 12): checked only by reading it.

@checks

@hint
`TonemapToUnorm8(*kit, values, exposure)` takes a `std::span<const float>` (a `std::vector<float>` converts to it)
and returns a `Result<std::vector<uint8_t>>`. `0x1p-24f` is a hexadecimal float literal, exactly 2^-24, and `0x1p-23`
a double. A `uint8_t` written to a message stream prints as a character: write `int(code)`. Two small functions
above the tests, in an unnamed namespace, keep the test short: one that makes the values from a seed, which Step 10
uses again, and one that works out r.

@pseudo
Values(count, most, seed):
    rng = std::mt19937(seed)
    count values, each float(rng() >> 8) * 0x1p-24f * most

ExactCode(value, exposure):
    x = double(value) * double(exposure)
    return x / (1 + x) * 255

test "TonemapToUnorm8 writes the code nearest ...":
    FRG_REQUIRE_GPU(); watch = a ValidationWatch
    in a block:
        kit = MakeKit()
        values = Values(65536, 8, 53)
        codes = TonemapToUnorm8(kit, values, 1.5)
        REQUIRE_MESSAGE codes, with the error's detail
        REQUIRE codes' size == values' size
        wrong = 0, first = 0
        for each i:
            r = ExactCode(values[i], 1.5)
            slack = r * 8 * 0x1p-23
            if |codes[i] - r| > 0.5 + slack:
                if wrong is 0: first = i
                wrong += 1
        CHECK_MESSAGE wrong == 0: "<wrong> of <count> codes are not
            the nearest; the first: <value> x 1.5 gave <code>,
            exactly <r>"
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen

## Step 9 · The ends {quick}

@job
Write "TonemapToUnorm8 writes 0 and 255 exactly at the ends": three values whose curve is 0, as good as 0, and 1 in a
float, tonemapped at exposure 1. Their codes must be 0, 0 and 255, exactly, each checked on its own.

@idea
1. **The frame of Step 8.** The same start and end: a GPU test, a watch, the kit in a block.
2. **Values of their own.** Step 8's random values do not reach the top: at exposure 1.5 they give code 235 at most
   (Step 6), so a shader that never writes 255 passes Step 8. The ends need values chosen for them.
3. **As near the ends as the curve gets.** 0, whose curve is 0; 1e-30, whose curve is so small that its code is 0
   too; and 1e30, so large that x / (1 + x) is 1 in a float. A shader that clamps, scales or offsets wrongly shows
   there. Exposure 1 leaves the values as they are.
4. **Large, but not too large.** 1 + x must stay below 2^126, where the specification's precision table bounds the
   division (Step 6): 1e30 is about 2^100. Past it (3e38, say), correct code could write 0 on another GPU.
5. **No tolerance.** At 0 and 1 nothing is rounded (Step 6), so the check is plain equality, one check for each value:
   a failure then names which end. `TonemapToUnorm8` (ImageStats.hpp) gives the codes, in a `Result`, as in Step 8.

@plan
1. The frame of Step 8: `FRG_REQUIRE_GPU()`, a watch, a block making the kit, and the watch checked after the block.
2. In the block, make a vector of three floats: 0, 10^-30 and 10^30 (written as float literals: the hint shows how).
3. Call `TonemapToUnorm8` with the kit, those three values and the exposure `1.0f`; `REQUIRE_MESSAGE` that the result
   holds codes, with the error's detail as the message.
4. Three `CHECK`s, one for each code, each made an `int` so that a failure prints a number: the first is `0`, the
   second `0`, the third `255`.

@rules
the frame of Step 8, and the test stops unless the codes came back | Step 8's rules for the frame and for the result, for the same reasons: the judge expects the test to pass on this GPU, and reading a failed `Result` is a bug. The answer leaves out Step 8's count check (as many codes as values): the header promises one code for each value, and Step 8's test checks the count; add it if you want the three reads guarded too.
a value whose curve is 1 in a float, its code compared with 255 exactly | Vulkan's conversion: "if f is equal to 0.0 or 1.0, then c must be assigned 0 or 2^b - 1", and `round(1.0 * 255.0)` is 255 (Step 6). Bug 07 holds the curve just below 1, so it never writes 255; a test sees that only with a value whose code should be 255, which none of Step 8's values is (235 at most), and this check catches it (What you see now). Measured on the course's GPU: 1e30 gives 255 (Step 3's run, line 10).
that value below 2^126 (1e30, not 3e38) | the specification's precision table bounds a division only for a divisor from 2^-126 to 2^126 (Step 3): past it, correct code could write 0 on another GPU. The judge has one GPU and cannot tell a check that is too tight (Step 12): checked only by reading it.
values whose curve is 0 (0, and 1e-30), their codes compared with 0 exactly | the same rule of Vulkan's at 0; measured on the course's GPU: codes 0 and 0 (Step 3's run, lines 6 and 7). No planted bug changes the bottom end, so this is checked only by reading it.

@checks

@hint
Three values in a `std::vector<float>`: write them as float literals, `1e-30f` and `1e30f`. Compare `int(code)` with
the number, so that a failure prints a number and not a character.

@pseudo
test "TonemapToUnorm8 writes 0 and 255 exactly at the ends":
    the frame of Step 8
    ends = { 0, 1e-30, 1e30 }
    codes = TonemapToUnorm8(kit, ends, 1)
    REQUIRE_MESSAGE codes, with the error's detail
    CHECK int(codes[0]) == 0
    CHECK int(codes[1]) == 0
    CHECK int(codes[2]) == 255

@mine

@seen

## Step 10 · A bound worked out {think}

@job
Write "MeanOnGpu is as close as a sum in order can be": 256 values from a fixed seed, their exact mean worked out on
the CPU, and the GPU's mean, which must be within the bound Step 4 works out for a sum in order and one division, and
no further. A failure names the GPU's mean, the exact one and the bound.

@idea
1. **The frame of Step 8, and its values.** The same start and end; the values from Step 8's function, with a seed of
   their own.
2. **Few values, so a small bug is large.** A mean divided by n − 1 (bug 03) is off by about 1 / n. The bound grows with
   n, and 1 / n shrinks: at 256 values the bound is about 127 times smaller than 1 / n, at 4096 it is twice 1 / n
   (Step 4's three runs). So 256.
3. **A last value that is not near 0.** A sum that leaves the last value out (bug 04) is off by that value / n. The
   bound sees it only when the last value is well above n times the bound, about 0.031 here; with most seeds it is, but
   not with all of them (seed 54's last value is 0.970).
4. **The exact mean, with no rounding.** Add the values in `double`, and their sizes, |x|, beside them. Here the sum is
   exact: each value is k × 2^-21 with k below 2^24, so a sum of 256 of them needs at most 32 bits, which a double
   holds, and dividing by 256 is exact too.
5. **The bound, computed each run.** Not chosen: (n − 1) × 2u times the sum of the sizes, over n, for the adds, plus
   the division's 2.5 ULP, at most 5u, with u = 2^-24 (Step 4). Then the check is exactly as loose as the arithmetic can make correct
   code, and no looser. It is in sizes, not in the sum: for values of both signs the sum can be small while the error is
   not.
6. **The GPU's mean, and one check.** `MeanOnGpu` (ImageStats.hpp) gives the mean in a `Result`, or an error. One check
   that it is within the bound of the exact mean, whose message names all three numbers.

@plan
1. The frame of Step 8.
2. In the block, make 256 values up to 8 with Step 8's function and the seed `54u`.
3. Two `double`s from 0: the exact sum and the sum of sizes. For each value, add it to the first, and its absolute value
   to the second.
4. Divide the exact sum by the count, n: that is the exact mean.
5. The bound: n − 1, times 2u (u = 2^-24), times the sum of sizes, divided by n; plus 2.5 times 2u times the absolute
   value of the exact mean.
6. Call `MeanOnGpu` with the kit and the values; `REQUIRE_MESSAGE` that the result holds a mean, with the error's
   detail as the message.
7. One `CHECK_MESSAGE` that the distance between the GPU's mean and the exact mean is no more than the bound; its
   message: the GPU's mean, the exact mean and the bound.

@rules
the frame of Step 8, and the test stops unless the mean came back | Step 8's rules for the frame and for the result, for the same reasons.
256 values | at 256 values the bound is about 127 times smaller than the 1 / n of a mean divided by n − 1 (bug 03), so the bug can be seen; at 4096 it is twice 1 / n, and the bug passes (Step 4's run). The judge catches bug 03 with 256 (What you see now).
the last of the 256 values is well above n × bound, about 0.031 here; use my seed, 54 | bug 04 is off by the last value / 256, so the bound sees it only when that value is above about 256 × bound: 0.0311 for seed 54, 0.0326 for seed 53. With seed 54 the last value is 0.970, and bug 04's error 31 times the bound; with 53 it is 4.56, 140 times. Of seeds 1 to 100000, 408 (about 1 in 245) make a last value below it, and with one of those bug 04 is not caught by a test that looks right. Measured on the CPU, from the values and the bound alone (the GPU's own rounding left out), in this lesson's renders/seeds.out; the judge catches bug 04 with seed 54 (What you see now).
the GPU's mean is within (n − 1) × 2u × sizes / n + 2.5 × 2u × |exact| of the exact mean, u = 2^-24, sizes = Σ|x| | the bound of a sum in order (Step 4): each add is "Correctly rounded" in the specification's precision table, and the shader declares no `RoundingModeRTE`, so the GPU may round it either way: off by less than one ULP of its result, at most 2u, since one ULP of a float is at most 2u of its value. The division is within 2.5 ULP, so at most 5u. With the terms in u² kept, the bound is larger by a factor of 1 + 3.0e-5 at 256 values, which the test leaves out (Step 4). A computed bound and nothing looser: one percent lets bugs 03 and 04 through (Step 5's loose run); this bound catches both (What you see now). None of the values here is negative, so the sum and the sizes are the same and the judge cannot tell them apart: the sizes are checked only by reading it.

@checks

@hint
`MeanOnGpu(*kit, values)` returns a `Result<float>`. Add in `double`: `exact += x` with `exact` a `double` converts
each float exactly. `0x1p-24` is 2^-24 as a double, and `std::abs` takes the size of a `double`.

@pseudo
test "MeanOnGpu is as close as a sum in order can be":
    the frame of Step 8
    values = Values(256, 8, 54)
    exact = 0, sizes = 0                       (doubles)
    for each x: exact += x; sizes += |x|
    n = 256; exact = exact / n
    u = 0x1p-24
    bound = (n - 1) * 2 * u * sizes / n + 2.5 * 2 * u * |exact|
    mean = MeanOnGpu(kit, values)
    REQUIRE_MESSAGE mean, with the error's detail
    CHECK_MESSAGE |mean - exact| <= bound: "the GPU's mean <mean>,
        exactly <exact>, allowed <bound>"

@mine

@seen

## Step 11 · Counts are exact {quick}

@job
Write "HistogramOnGpu counts every code exactly": a list of codes in which you know how many of each there are,
counted on the GPU into 256 bins. Every bin must hold exactly its count; a wrong bin is named, with what it held and
what it should have.

@idea
1. **The frame of Step 8.** The same start and end.
2. **Every code, the edges too.** Codes 0 to 255, every one of them: a mistake at an edge bin only shows if the edge has
   codes in it.
3. **A count you know, different from its neighbours'.** Code c, (c % 7) + 1 times. A code counted in the wrong bin,
   or not counted, or counted twice, changes a number the test knows; and because neighbouring counts differ, two bins
   that swapped their codes would show too, which with the same count everywhere they would not.
4. **The GPU's counts, and no tolerance.** `HistogramOnGpu` (ImageStats.hpp) gives the 256 bins in a `Result`, or an
   error. Counts are integers: each bin is compared exactly, one check for each, whose message names the code.

@plan
1. The frame of Step 8.
2. In the block, make an empty vector of 8-bit codes. For each code c from 0 to 255, append c to it (c % 7) + 1 times.
3. Call `HistogramOnGpu` with the kit and the codes; `REQUIRE_MESSAGE` that the result holds bins, with the error's
   detail as the message.
4. For each code c from 0 to 255, one `CHECK_MESSAGE` that bin c holds exactly (c % 7) + 1; its message: the code,
   what its bin held, and what it should have held.

@rules
the frame of Step 8, and the test stops unless the bins came back | Step 8's rules for the frame and for the result, for the same reasons.
every code from 0 to 255 is in the input, 0 and 255 too | a histogram that counts 255 as 254 (bug 06) is right for every list without a 255. The judge catches bug 06 with it (What you see now).
each bin is compared with its count exactly, one `CHECK_MESSAGE` for each, naming the code, its count and the expected count | the header: "how many of the codes are each of 0 to 255: integers, so exactly". A histogram that leaves the last code of the input uncounted (bug 05) is one short in a single bin, which only an exact count sees; the judge catches it (What you see now).

@checks

@hint
`HistogramOnGpu(*kit, codes)` takes a `std::span<const uint8_t>` and returns a `Result<std::array<uint32_t, 256>>`.
Two loops make the input: for each c, push `uint8_t(c)` (c % 7) + 1 times.

@pseudo
test "HistogramOnGpu counts every code exactly":
    the frame of Step 8
    codes = empty
    for c from 0 to 255:
        append c, (c % 7) + 1 times
    bins = HistogramOnGpu(kit, codes)
    REQUIRE_MESSAGE bins, with the error's detail
    for c from 0 to 255:
        CHECK_MESSAGE bins[c] == (c % 7) + 1:
            "code <c>: <bins[c]>, not <(c % 7) + 1>"

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
REM Linux: ./JudgeTests.sh 53
JudgeTests.bat 53
```

@tests
TonemapToUnorm8 writes the code nearest the exact one | the nearest; bugs 01, 02
TonemapToUnorm8 writes 0 and 255 exactly at the ends | exact at the ends; bug 07
MeanOnGpu is as close as a sum in order can be | a bound; bugs 03, 04
HistogramOnGpu counts every code exactly | exact; bugs 05, 06

**Done when** the judge says PASS. The bounds here are the arithmetic as the specification limits it, not as the
course's GPU happens to do it; a GPU that rounds differently within those limits (toward zero, say) passes too, which is the point of working them out. The judge cannot
tell a check that is too tight: it has one world, this GPU, and planted bugs only. A check of `code == std::lround(r)`,
with no slack, passes it, because every code here is the nearest and none is a tie (Step 3, line 2); on a GPU whose
float arithmetic sends a value within the slack of a half the other way, it would fail correct code. Only the reasoning
of Steps 3 and 4 keeps a check from being too tight. JudgeTests was run here on Linux; on Windows, `JudgeTests.bat` has been run only on a course whose framework was still empty, where it stops before your tests (10 November).

@box At work
Conformance tests are written this way: the Vulkan conformance suite checks each shader operation against the precision
table, and a format conversion against the conversion rules, with a threshold derived for each. The question to ask of
every tolerance in a test: where does this number come from, and which bug would it let through?
@end

# Going deeper

@details A planted bug that changed nothing
An early version of planted bug 04 added the values in 16-bit floats, through `unpackHalf2x16(packHalf2x16(...))`. On
the course's GPU its means came out the same as the correct ones. Rebuilt for this page, a mean shader whose running sum
goes through a 16-bit float after every add (`halfmean.comp`), beside the subject's `mean.comp`:

@terminal renders/halfmean.out 1-11

The SPIR-V the GPU was given still holds both instructions. Kept in 16 bits, a sum of 256 values (1063.387 here, the
exact sum each line shows) would move in steps of 0.5 from 512 and of 1 from 1024, and a sum of 65536 values (261961.144)
cannot be held at all: the largest 16-bit float is 65504.
The means came out with the same errors as the correct ones, so the round trip never ran: the driver's own compiler
dropped it. A planted bug must be checked to change the result before it is used to judge tests; this one was replaced
by the one above.
@end

# Where this shows up next

- [Lesson 54](lesson:54) sweeps tests over formats, sizes, layers and levels, and the edge cases this lesson's Step 6 began.
