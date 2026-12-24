lesson: 139
title: Random numbers per pixel
emoji: 🎰
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 138, about ten minutes. A colleague's running average gets equal frames right and gets wrong every
run whose frames differ in samples, a frame of 12 after one of 4 among them. Before you open a hint, say what share of
all the samples that frame of 12 holds.

@fixit 138a

# Before you start

@outcome
The random numbers every path tracer lesson draws, done properly:

- **PCG** (a permuted congruential generator, Step 2), a published generator whose state never sticks;
- a **stream** for each pixel, no two the same within a frame, and a new one for every pixel every frame;
- a float in [0, 1) that is never 1.

Measured first: how often the old seed of Lessons 134 to 138's measurements repeated, at 1080p and 4K. Then, on the
course's GPU, PCG written out in GLSL against the old generator and four mistakes, in four bands of one image. Then
`Random.cpp`, in three steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the old numbers got wrong {background}

**What it is for.** A path tracer draws random numbers for every pixel: where in the pixel its ray starts, and which
way each bounce goes. Each pixel needs numbers of its own. So each pixel starts from a number of its own, its **seed**,
and draws every later number from it.

**Where it sits.** The measurement shaders of Lessons 134 to 138, and App 135a, made the seed from the pixel's x and y:
`x * 9781 ^ y * 6271 ^ 0x9E3779B9`. The `^` is exclusive or (XOR): each bit of the result is 1 where the two bits
differ. (The shaders of 134 and 138 XORed in the sample or frame index `* 26699` too.) Each number drawn was the
state hashed again, `state = Hash(state)`. A **hash** turns a 32-bit number into another that looks unrelated to it.

**One seed, by numbers.** Three pixels of a 1920 by 1080 frame:

| Pixel | Its seed, `x * 9781 ^ y * 6271 ^ 0x9E3779B9` |
|---|---|
| (0, 0) | 0x9E3779B9 |
| (198, 0) | 0x9E2AF547 |
| (191, 11) | 0x9E2AF547 |

Pixels (198, 0) and (191, 11) get one seed, so they draw the same numbers, and averaging the two gives no more than
one of them. In a 1080p frame, 99,397 pixels get a seed an earlier pixel already has (Step 3).

The constant is there for pixel (0, 0). That hash sends 0 to 0, so a state of 0 would stay 0 for ever.
Without the constant, Lesson 136 measured pixel (0, 0) black. The apps of Lessons 136 and 137 seeded differently: they
hashed the pixel's index, `y * width + x`, which never repeats within a frame, so their seeds did not repeat.

## Step 2 · PCG {background}

**What it is for.** Each pixel needs a seed no other pixel has, and from it as many numbers as its paths draw. PCG,
the permuted congruential generator (Melissa O'Neill, 2014), gives both: a hash that turns a pixel's index into its
seed, and a stream of draws. Jarzynski and Olano, "Hash Functions for GPU Rendering" (Journal of Computer Graphics
Techniques 9(3), 2020), measured many hashes for exactly this use, and PCG's was among the best balances of speed and
quality. The hash is one step of the generator, in two parts:

@figure stream

- **The step**: `state * 747796405 + 2891336453`. A step that multiplies and adds is a *linear congruential
  generator* (LCG). From 0 it goes to 2891336453: no state is stuck. Alone it repeats in its low bits: from state 0,
  its lowest bit goes 1, 0, 1, 0.
- **The permutation**: the state shifted right by 4 plus its own top 4 bits taken as a number, XORed with the state,
  times 277803737; then that word XORed with itself shifted right by 22. The shifts bring the high bits down into the
  low ones.

@details Need a reminder? Shifting right
`v >> n` moves the bits of an unsigned `v` n places toward the low end: the low n bits drop off and zeros come in at
the top. So `v >> 28` of a 32-bit `v` is its top 4 bits as a number from 0 to 15: `0xF0000000u >> 28` is 15.
@end

All of it is worked **in 32 bits**: a `uint32_t` keeps only the low 32 bits of every sum and product, so a result
wraps round at 2^32. Input 0, through `PcgHash`, one step and the permutation:

| What is worked out | For input 0 |
|---|---|
| the step, `0 * 747796405 + 2891336453` | 2891336453 |
| its top 4 bits, `state >> 28` | 10 |
| how far to shift, 4 plus those bits | 14 |
| `(state >> 14) ^ state` | 2891250268 |
| that, times 277803737, in 32 bits | 129708028 |
| `(word >> 22) ^ word`: `PcgHash(0)` | 129708002 |

Every part is **one-to-one**: two different inputs never give one output. That is arithmetic, not a run. A multiply
by an odd number and an added constant can be undone in 32 bits. So can an XOR with a copy of itself shifted right by
4 or more, from the top bits down. The test "The hash never sends two inputs to one output" checks it on 2^20
inputs. A pixel's index is distinct within a frame, so `PcgHash` of it gives each pixel a seed no other pixel has. A
**stream** is a state that [[moves]] on by the step at every draw.

## Step 3 · Measured: repeated seeds, and the four bands {background}

A program in plain Vulkan, `renders/measure139.cpp`, built with the course's compiler, MSVC 19.51, and linked with this
lesson's answer, so its build script is not in your copy. Everything it printed is in `renders/make.out`.

- **On the CPU**: every pixel's seed at 1080p and 4K, the old one against `PixelRng`'s, counted by this lesson's own
  `CountRepeatedSeeds` (Step 10), and how many pixels share an old seed.
- **On the GPU**: `renders/shaders/random.comp`, PCG as the framework defines it, written out in GLSL, fills one 256 by
  128 image, each pixel's value in 8 bits, in four bands of 64 columns, A to D. Printed for each band: its mean and
  spread (Lesson 136, Step 1). Band A is also compared with the CPU's `PixelRng` and `NextFloat`, pixel for pixel, and
  band B with its right neighbour.
- **The GPU** is lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU in software on the CPU, with Vulkan 1.4.318 and
  validation layer 1.4.357.

@figure bands

@terminal renders/make.out 1-5

@terminal renders/make.out 9-18

At 1080p 99,397 pixels, 4.8%, got a seed an earlier pixel already had, and 195,555, 9.4%, share their seed with another
pixel. Up to six pixels share one seed. At 4K 772,811 repeated, and `PixelRng`'s seeds repeated for none. On the GPU
every band came out within 0.003 of 0.5, and every spread within 0.001 of what independent numbers give.

A **correlation** measures how two sets of numbers move together, from -1 to 1. It is 1 when they rise and fall
together, -1 when one rises as the other falls, and near 0 when they are unrelated. Then chance puts it off by about
1 / sqrt(number of pairs). Band B's neighbours correlated 0.013, where chance alone over 8,064 pairs gives about
±0.011 (1 / sqrt(8,064)).

All 8,192 pixels of band A came out as the CPU's numbers rounded to the image's 8 bits. Integer arithmetic in 32 bits
wraps the same way on both, so a CPU test can predict what a shader draws.

The line `layer: nothing` says the program's own messenger heard no error from the validation layer while that case's
image was drawn. The layer ran with its default settings; its version and the device are the last two lines printed:

@terminal renders/make.out 85-86

@details Deeper: the 8-bit match rests on this GPU's rounding
The match also needs this GPU to round to nearest when it stores a float in 8 bits. The specification (Vulkan-Docs
1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point") allows either of the two nearest values and only
says implementations "should" round to nearest, so another GPU may store a value one below. The lesson's GPU test
compares 32-bit integer words, all 36,864 of them, and does not depend on that rounding.
@end

## Step 4 · Measured: the old generator, with and without its constant, and four mistakes {background}

The same image, the shader changed one way at a time:

@terminal renders/make.out 19-72

In cases 2 to 5 and 7, band A's seed is no longer `PixelRng`'s, so its line against the CPU is meant to fail. Its
first two pixels, `pixel (0, 0)` and `(1, 0)` in 8 bits, change with the seed. Case 6 changes band C only.

| The change | What the bands show |
|---|---|
| the old generator (Lessons 134 to 138's measurement shaders) | all four close to what independent numbers give, band D's spread 0.1708 the furthest off (Deeper box below); its fault is the repeated seeds, 154 in this image |
| the same, without its constant | all four within chance, and pixel (0, 0) 0 |
| the frame left out of the seed | band B's spread 0.2895: 64 frames, one number |
| the frame XORed in, not hashed | band B's neighbours correlated 1.000 |
| re-seeded before every draw | band C's spread 0.2868: 64 draws, one number |
| a plain LCG seeded with the pixel index, the frame XORed in unhashed | band D's mean 0.5230: neighbours move together; band B's correlation 1.000 and spread 0.0118 |

The old generator's bands come out close to what independent numbers give: the bands test whether numbers are
independent, and its numbers mostly are. Its faults are the ones Step 1 named: a seed that 4.8% of a 1080p frame
repeats and, without the constant, a stuck pixel.

@details Deeper: why the frame unhashed and the plain LCG fail
With the frame XORed in unhashed, pixel `i` in frame `f` gets the seed pixel `i ^ f` had in frame 0. Over frames 0 to
63, band B's 64 pixels of a row only swap the same 64 streams among themselves, and each pixel and its neighbour came
out correlated 1.000. The plain LCG XORs the frame in unhashed as well, so its band B shows the same correlation; its
spread there, 0.0118, comes from both changes. Without PCG's permutation, a plain step from the pixel index gives
neighbours first numbers 747796405 apart in 32 bits (arithmetic: (i + 1) × a + c - (i × a + c) = a). Band D, whose
mean is 0.5 only if neighbours are independent, came out 0.5230.
@end

@details Deeper: how far chance moves a band
A mean, a spread or a correlation over 8,192 pixels is itself random. On the CPU, in float, every band was worked out
again over 64 blocks of 64 by 128 pixels, the first block being the image itself. The image's numbers came out as the
GPU's to within 0.0001 (the GPU's are rounded to 8 bits). The 64 blocks show how far each number strays by chance, as
their mean ± their deviation:

@terminal renders/make.out 74-84

Every number of the first three cases lies within two deviations of its blocks' mean (the case without the constant
measured against the old generator's blocks), but one. The old generator's band B correlation 0.018 is 1.6 deviations
off (-0.001 ± 0.012), and band A's spread without the constant, 0.2906, 1.5 (0.2886 ± 0.0013). The one beyond two is
the old generator's band D spread, 0.1708 against 0.1666 ± 0.0018. That spread is the old generator's own image block, the largest of its 64 blocks,
and one of `PixelRng`'s 64 blocks reaches it too:

@terminal renders/make.out 6-8
@end

## Step 5 · Where the numbers are drawn {background}

Each pixel draws every number its paths need, the jitter and each bounce's direction, in order from the one stream
`PixelRng` gives it for the frame. Re-seeding inside the pixel repeats them: band C, Step 4.

## Step 6 · What the framework decides {background}

Step 2's hash is published; three choices are the framework's. A draw steps the state first, then returns the
permutation of the new state, so the first draw from a state s is `PcgHash(s)`. A pixel's stream is
`PcgHash((y * width + x) ^ PcgHash(frame))`, the formula the shaders use: the frame's own hash gives every pixel a new
stream every frame, as Lesson 138's running average needs. A repeated seed is one equal to an earlier seed: every seed
after the first of its value counts one.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Random.cpp` (new) | the hash; a stream's draws; a pixel's stream and the repeat count | 8 to 10 |

`PathTracing/Random.hpp` is given, in `frg/include/`, with `Rng`, a struct of one `uint32_t state`, and the six
functions. The new file starts with the module's `Pch.hpp`, then `PathTracing/Random.hpp`; its functions go in the
namespace `FRG::PathTracing`. It uses nothing from another module, so it needs no `using namespace` line. Run
`TestEngine.bat 139` before writing anything. All 11 tests wait, for six functions:

@terminal sim/step-0.txt 29-42

# Part 3 · Build it

## Step 8 · The hash {quick sim=8} `uint32_t PcgHash(uint32_t input) noexcept;`

`PcgHash` is Step 2's hash: one step and the permutation, from any 32-bit input. Steps 9 and 10 build on it, and the
shaders compute the same function, so a CPU test can predict what they draw only if every bit matches.

```
uint32_t a = PcgHash(0u);   // a: 129708002, Step 2's table
uint32_t b = PcgHash(1u);   // b: 2831084092
uint32_t c = PcgHash(2u);   // c: 2055130248
```

**The contract.** `PcgHash` returns Step 2's hash of `input`, the last row of its table, for any 32-bit input, every
value a `uint32_t` that wraps at 2^32.

@byhand
Q: For input 0, how far does the permutation shift the state? Can any input make it shift by 32 or more?
A: 14 places: the state 2891336453's top 4 bits are 10, plus 4. No: the top 4 bits are at most 15, so the shift is at most 19.
Q: A version shifts by `(state >> 27) + 4`, the top 5 bits plus 4. What goes wrong?
A: The shift can reach 35, and C++ leaves shifting a 32-bit value by 32 or more undefined. For input 0 it is 25, and `a` comes out 2690928090, so "PCG's hash is the published one" fails. At Step 10 four more tests fail with it, "The hash never sends two inputs to one output" among them (`renders/mutations.out`, "hash: shift by 27").
Q: A version writes `const auto state = input * 747796405u + 2891336453;`, without the last `u`. What are `a`, `b` and `c`?
A: `a` and `b` are right; `c` is 4267686529. Without its `u`, 2891336453 is too big for an `int` and for a `long` (both 32 bits with cl), so cl makes it a 64-bit `long long`. The product `input * 747796405u` is still 32 bits and wraps. But the sum is worked out in 64 bits, and so are the shifts and the multiply after it. For input 2 the sum is 1495592810 + 2891336453 = 4386929263, past 2^32, where a `uint32_t` would wrap (`renders/literal.out`). For 0 and 1 the sum stays below 2^32. Checking the two published values does not find it; three tests do, once Step 10 is written ("hash: the state in 64 bits").

**Also required.** `PcgHash` is `noexcept`, as the header declares it. Without it cl (MSVC 19.51) refuses the
definition: "error C2382: 'FRG::PathTracing::PcgHash': redefinition; different exception specifications". The `auto`
state of By hand 3 also makes cl warn, twice, on the line that works out `word`, with the flags `TestEngine.bat`
builds with. `TestEngine.bat` prints up to five warnings under its count of them. The second of the two: "warning
C4244: 'initializing': conversion from '__int64' to 'const uint32_t', possible loss of data".

**Write** `PcgHash`, the first function of the new `Random.cpp`.

@details Need a reminder? Unsigned numbers wrap
A number written with a `u` at its end, `5u`, is unsigned. Arithmetic on a `uint32_t` keeps only the low 32 bits of the
result, by the C++ standard: `uint32_t m = 4294967295u; m = m + 1u;` leaves `m` 0. Signed arithmetic that overflows is
undefined instead.
@end

@mine

@seen One of 11: the published values.

## Step 9 · A stream {quick sim=9} `uint32_t NextUint(Rng& rng) noexcept;   float ToUnitFloat(uint32_t bits) noexcept;   float NextFloat(Rng& rng) noexcept;`

A stream, an `Rng`, is one 32-bit `state` that every draw [[moves]] on. `NextUint` steps it and returns 32 random bits.
`ToUnitFloat` turns 32 bits into a float in [0, 1). `NextFloat` is the two together: the stream's next float.

```
Rng rng{0u};                             // rng.state: 0
uint32_t d0 = NextUint(rng);             // d0: 129708002, PcgHash(0)    rng.state: 2891336453
uint32_t d1 = NextUint(rng);             // d1: 582399676                rng.state: 1192405134
float u = NextFloat(rng);                // u: 0.23423576, the third draw, 1006035121, as a float    rng.state: 568162667
float top = ToUnitFloat(0xFFFFFFFFu);    // top: 0.99999994, 1 - 2^-24
float half = ToUnitFloat(0x80000000u);   // half: 0.5
```

**The contract.** `NextUint` makes Step 6's draw: it steps the state, then returns the permutation of the new state.
`ToUnitFloat` returns the top 24 bits times 2^-24, and `NextFloat` returns `ToUnitFloat` of `NextUint`.

Why 24: a float holds 24 significant bits, so every whole number up to 2^24 is exact in it (2^24 + 1 rounds to
2^24), and the largest result is 1 - 2^-24. All 32 bits over 2^32 would round 0xFFFFFFFF up to exactly 1.0, and a
sampling routine that takes `log(1 - u)` or picks bin `u * n` fails on it. The 32 bits near the top, both ways:

| `bits` | `ToUnitFloat(bits)` | `float(bits) * 2^-32` |
|---|---|---|
| 0x00000000 | 0 | 0 |
| 0xFFFFFF7F | 0.99999994 | 0.99999994 |
| 0xFFFFFF80 | 0.99999994 | 1 |
| 0xFFFFFFFF | 0.99999994 | 1 |

@byhand
Q: A version permutes the old state, then steps it. What is `d0`?
A: 0: the permutation of 0 is 0. "Zero is not a trap" fails, and so does the GPU test (`renders/mutations.out`, "next: the old state permuted").
Q: A `NextFloat` returns `ToUnitFloat(PcgHash(rng.state))`: the right first number, but the stream not [[moved]] on. What do two calls from `Rng{0u}` give?
A: The same float twice, 0.030199945, `PcgHash(0)` as a float, and `rng.state` stays 0. "The numbers are evenly spread" and "Draws, neighbours and frames are independent" fail ("float: NextFloat does not advance the stream").

**Also required.** The three are `noexcept`, as the header declares them, the same rule as Step 8's.

**Write** `NextUint`, `ToUnitFloat` and `NextFloat`.

@details Need a reminder? A reference parameter
`Rng& rng` is the caller's own object under another name, not a copy. A change the function makes to `rng.state` is a
change to the caller's `rng`, still there for the next call.
@end

@mine

@seen Four of 11: the hash, zero, the float and the even spread.

## Step 10 · A pixel's stream {think sim=10} `Rng PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) noexcept;   uint64_t CountRepeatedSeeds(std::span<const uint32_t> seeds);`

`PixelRng` gives one pixel its stream for one frame. `CountRepeatedSeeds` gives Step 3's count of repeated seeds.

```
Rng p = PixelRng(3u, 2u, 100u, 5u);        // p.state: 2903713529, PcgHash(203 ^ PcgHash(5))
Rng q = PixelRng(3u, 2u, 100u, 6u);        // q.state: 100456395: the next frame, a new stream
std::vector<uint32_t> seeds{9u, 5u, 3u, 5u, 9u, 8u, 5u};
uint64_t n = CountRepeatedSeeds(seeds);    // n: 3          seeds: still 9 5 3 5 9 8 5
```

Pixel (3, 2) of an image 100 wide is index 2 × 100 + 3 = 203. Of the seven seeds, 5 comes three times and 9 twice: two
5s and one 9 equal an earlier seed.

**The contract.** `PixelRng` returns an `Rng` whose state is Step 6's formula, worked in `uint32_t`.
`CountRepeatedSeeds` returns how many seeds are repeats, as Step 6 counts them, and leaves the caller's seeds as
they were.

More cases:

| The call | The result | Why |
|---|---|---|
| the old seeds of a 1920 by 1080 frame | 99,397 | Step 3's count |
| `PixelRng`'s seeds of a 3840 by 2160 frame | 0 | the indices are distinct, and every part is one-to-one |
| `{5, 5, 5}` | 2 | the two after the first |
| `{5}` | 0 | nothing earlier to equal |
| no seeds at all | 0 | nothing to compare |

@byhand
Q: A version XORs the frame in unhashed, `PcgHash((y * width + x) ^ frame)`. Pixel (3, 2) of the 100-wide image, in frame 1, gets the frame-0 stream of which pixel?
A: Pixel (2, 2), its left neighbour: 203 ^ 1 is 202. Step 4 measured neighbours then correlated 1.000. "A pixel's stream is the formula the shaders use" and the GPU test fail (`renders/mutations.out`, "pixel: the frame unhashed").
Q: A version compares each seed of the sorted copy with the first one, not with the one before. What is `n`?
A: 0: the sorted copy is 3 5 5 5 8 9 9, and no later seed equals 3. "The old seed repeated one pixel in twenty" fails ("repeats: against the first").
Q: A version loops from 0 while `i < seeds.size() - 1`, comparing each seed with the next. What happens with no seeds?
A: `size()` is unsigned, so 0 - 1 wraps to 2^64 - 1, and the loop reads far past the end of the copy. In the mutation run the test crashed: `CRASHED  No seeds, no repeats` ("repeats: to size minus one").
Q: A version sorts the caller's seeds in place, without a copy. What happens?
A: It does not build: the span's elements are `const`. cl stops inside `std::sort` with "error C3892: '_First': assignment to const-qualified variable of type 'const _BidIt'" ("repeats: sorted in place (does not build)").

**Also required.** `PixelRng` is `noexcept` and `CountRepeatedSeeds` is not, as the header declares them: the copy
takes memory, which can run out. The outer `PcgHash` is the shaders' formula. Without it the numbers still pass the
independence test. Only "A pixel's stream is the formula the shaders use" and the GPU test catch it ("pixel: the
index unhashed").

**Write** `PixelRng` and `CountRepeatedSeeds`.

@details Need a reminder? A span of const elements
A `std::span<const uint32_t>` is a [[view]] of elements someone else owns: where they start and how many there are. Its
elements can be read through it and never changed. A `std::vector<uint32_t>` passes as one without being copied.
@end

@nudge
Within one frame, which number do two pixels never share? What must every later operation do with it?

@nudge
The caller's seeds must stay as they were. How do you find the equal ones then, and what does that cost?

@nudge
With no seeds at all, what does the first comparison of your loop read?

@mine

@seen All 11. Under the count, six INFO lines from the framework's log: the GPU test made a device on lavapipe and
built its compute pipeline.

@details Deeper: counting in n log n
Comparing every pair of a 4K frame's 8,294,400 seeds is n squared over 2, about 34 million million comparisons
(arithmetic). With equal seeds put side by side first, by a sort of a copy, one pass compares each seed with the one
before it, and the sort takes about n log n comparisons.
@end

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 139
TestEngine.bat 139 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
PCG's hash is the published one | the constants
Zero is not a trap | zero
The hash never sends two inputs to one output | one-to-one
A float in [0, 1), never 1 | never 1
A pixel's stream is the formula the shaders use | the formula
Every pixel of a 4K frame gets its own stream | 4K
The old seed repeated one pixel in twenty | the old seed
The numbers are evenly spread | evenly spread
Draws, neighbours and frames are independent | independent
The GPU's PCG draws bit for bit what PixelRng and NextUint predict | on the GPU
No seeds, no repeats | none

**Done when** all 11 pass, and `TestEngine.bat 139 upto` passes too. On the course's GPU it ends with
`1269 of 1269 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that
this machine cannot run. The tenth test of this lesson runs a compute shader; on a machine with no Vulkan device it is
skipped, and says why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 23 small changes to the [[reference]] engine's code for this lesson, and
`renders/mutations.out` says which test caught each. The run counts 15 tests: these 11 and 4 from
TestMain.cpp and TestCraft.cpp, the test program's own files, which the mutation program builds in too.
21 changes were caught. {os|The other 2 do not build: `PcgHash` without `noexcept` (error C2382) and the seeds sorted in
place (error C3892).|One does not build: the seeds sorted in
place. The last, `PcgHash` without `noexcept`, passes: GCC builds it with a warning (clang refuses it).} "No seeds, no repeats" is last in its file on purpose. In the run with the loop to `size() - 1` it
crashed. This lesson's other 10 tests had passed before it, and the 4 tests after it were lost.
@end

@box At work
GPU renderers use hashes like PCG's for exactly this, a stream for each pixel from a seed made of the pixel and the
frame, because they are cheap and need no memory per pixel. Where the noise itself matters more than the speed, the
next step is numbers spread more evenly than random ones: Lesson 144's low-discrepancy
sequences.
@end

# Where this shows up next

- [Lesson 140](lesson:140) is next event estimation.
