lesson: 144
title: Low-discrepancy sequences
emoji: 🔢
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 143, about ten minutes. A colleague's refraction gets every ray going into the glass right and
sends the one coming out at 20 degrees back in, at the right angle. Before you open a hint, say which way the outward
normal points for a ray inside the glass.

@fixit 143a

# Before you start

@outcome
Points that cover the square more evenly than chance. The first 2^k points of the **Sobol sequence** put exactly one
point in every cell of every grid of 2^k cells. **Owen scrambling** gives every pixel its own such set without losing
that. Measured first: the error of the quarter disc's area from 16 to 4,096 points, random against scrambled Sobol.
Then, on the course's GPU, the framework's functions in GLSL, in four bands, every pixel predicted on the CPU, and four
mistakes. Then `LowDiscrepancy.cpp`, in four steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Random points clump {background}

**What it is for.** Every estimate since Lesson 135 averages a function at random points.
[Lesson 136](lesson:136#step-2), Step 2, showed how slowly its noise falls: the average's spread is one sample's spread
over the square root of N, the number of points, so four times the points only halve it. Part of that noise is luck in
where the points land.

**Where it sits.** The test this lesson uses is the simplest there is: the area of the **quarter disc**, the part of the
unit square where `x^2 + y^2 < 1`. Its area is pi / 4 = 0.7854, and a set of points estimates it as the share of them
that falls inside.

**One set, by numbers.** On the left, Lesson 139's 16 random points for pixel (0, 0), over a grid of 4 x 4 cells (the
other two sets are Steps 2 and 4's):

@figure points

They leave 5 of the 16 cells empty, put 3 points in one and 2 in three others.

## Step 2 · The Sobol sequence {background}

**A fraction in 32 bits.** This lesson keeps each coordinate as the 32 bits of a fraction: a `uint32_t` read as itself
over 2^32. Its top bit is worth one half, the next a quarter, and so on: 0x80000000 is 1/2, 0x40000000 is 1/4 and
0xC0000000 is 3/4. Lesson 139's `ToUnitFloat` turns such a word into a float (Step 10 shows it again).

**Stratified.** The Sobol sequence places its points so that clumps cannot form. Its first 2^k points are
**stratified**: in every grid of 2^k equal cells, `2^a` columns by `2^(k - a)` rows, each cell holds exactly one point.
For 16 points that is five grids at once: 1 x 16, 2 x 8, 4 x 4, 8 x 2 and 16 x 1, columns by rows.

Each point has two coordinates, its **dimensions**, each made its own way:

- **Dimension 0**, x, is the index with its 32 bits reversed, read as a fraction.
- **Dimension 1**, y, is the XOR of one **direction number** for each set bit of the index. Direction number 0 is
  0x80000000, one half; each next one is the last XORed with itself shifted right by one (every bit moved one place
  down, a 0 in at the top). (`^`, XOR, sets a bit where the two bits differ: [Lesson 139](lesson:139#step-1), Step 1.)

The first four points:

| Index | In binary | Dimension 0: the bits reversed | Dimension 1 | The point |
|---|---|---|---|---|
| 0 | 0 | 0 | 0: no bit set | (0, 0) |
| 1 | 1 | 0x80000000 | 0x80000000: direction number 0 | (1/2, 1/2) |
| 2 | 10 | 0x40000000 | 0xC0000000: direction number 1 | (1/4, 3/4) |
| 3 | 11 | 0xC0000000 | 0x40000000: 0x80000000 ^ 0xC0000000 | (3/4, 1/4) |

The four put one point in each quarter of the square, and one in each column of the 4 x 1 grid and each row of the
1 x 4. Each new point lands in a cell the ones before it left empty. The middle square of Step 1's figure is the first
16.

## Step 3 · Measured: the error, by the number of points {background}

A program in plain Vulkan, `measure144.cpp`, built with the course's compiler, MSVC 19.51, and linked with this
lesson's answer. It and its build script hold parts of the answer, so they are not in your copy; everything it printed
is in `renders/make.out`. First, on the
CPU: for 4,096 pixels, each with its own random points and its own scrambled Sobol points (Step 4), the quarter disc's
area at 16 to 4,096 points. Each row gives the **root mean square** error: the square root of the average, over the
4,096 pixels, of the error squared, the error being the estimate less pi / 4.

@terminal renders/make.out 1-6

@figure error

Random points halved their error for every four times the points: 0.1049, 0.0518, 0.0259, 0.0131, 0.0065, Lesson 136's
square root. Scrambled Sobol points cut theirs by about 2.8 times for every four times: 0.0575, 0.0191, 0.0068, 0.0025,
0.0009. At 16 points Sobol was 1.8 times closer; at 4,096, 7 times (arithmetic on these rows).

@details Deeper: why about 2.8 times
A rate of `N^(-3/4)` gives 4^(3/4) = 2.83 for four times the points (arithmetic). It is the rate D. P. Mitchell gives
for stratified points over a function with a smooth edge in it (Consequences of stratified sampling in graphics,
SIGGRAPH 1996): a variance falling as N^(-3/2), so an error falling as N^(-3/4). The quarter disc is such a function:
1 inside the curve, 0 outside. The rate is the paper's; this lesson measured only the rows above.
@end

## Step 4 · One set for every pixel is one error {background}

Unscrambled, the Sobol points are the same in every pixel. The first 16 put 13 inside the quarter disc, 0.8125, in every
pixel, where the answer is 0.7854: the last column of Step 3's rows. There is no noise left to average away. The error
has become a pattern, the same in every pixel. Each pixel needs its own points, still stratified.

**Owen scrambling** gives it them. Picture a fraction's bits as a tree: the top bit chooses a half, the next a quarter
within it, and so on. So each half, quarter or eighth is a node whose two branches are its own two halves. Owen's
scramble flips, at random, whether each node's two branches are swapped. Every point under a node [[moves]] alike, so a
set with one point in every half, quarter and eighth still has one. Burley, "Practical Hash-based Owen Scrambling"
(Journal of Computer Graphics Techniques 9(4), 2020), makes those random choices with a hash, a function that mixes
bits as Lesson 139's `PcgHash` does. The hash has four parts (Step 10 says why each is there):

@figure scramble

The **seed** chooses the scramble: a different one for every pixel and dimension, `PcgHash(2 * index + 1)` for x and
`PcgHash(2 * index + 2)` for y, where `index` is the pixel's `y * width + x` and `PcgHash` is Lesson 139's hash.

## Step 5 · Measured on the GPU: four bands, four mistakes {background}

The same program runs a compute shader, `sobol.comp`: the framework's functions written in GLSL, with GLSL's
`bitfieldReverse` for `ReverseBits`. The shader is not in your copy either, because it holds the answer. Each pixel of
a 256 by 128 image estimates the quarter disc from its points, in four bands of 64 columns:

- A: 16 random points.
- B: the first 16 Sobol points, unscrambled.
- C: 16 scrambled.
- D: 64 random.

Each band's mean and spread are those of [Lesson 136](lesson:136#step-1), Step 1. The GPU is lavapipe, a GPU in
software on the CPU; the program's last two lines name it and the validation layer it ran with:

@terminal renders/make.out 43-44

@terminal renders/make.out 7-14

@image 144-given.png Bands A to D, left to right: 16 random, 16 Sobol unscrambled, 16 scrambled, 64 random.

All 32,768 pixels were what the framework's functions predicted on the CPU. Band B was 207 of 255 in every pixel,
13 / 16 to the nearest step: no spread, and wrong by 0.0264 everywhere. Band C spread by 0.0579 where band A's 16 random
points spread by 0.1028. Band D needed 64 random points to come out about as close, 0.0515: C's 16 did the work of
about 50 (arithmetic: 16 times (0.1028 / 0.0579) squared).

@details Deeper: what the CPU's prediction rests on
The points are integer arithmetic and one exact conversion to float. The inside test, `x * x + y * y < 1`, is in float,
and the CPU does it the same way: two products and a sum, each rounded on its own, no fused multiply-add. The 8-bit
store, which Vulkan lets round to either of the two nearest steps, rounds to the nearest here. On a GPU that fused the
inside test, rounded one of its two products or its sum the other way, or rounded the store the other way, a pixel
could move by one step. Vulkan 1.4.357's SPIR-V appendix leaves the rounding direction to the implementation unless the
shader declares `RoundingModeRTE`, and `sobol.comp` does not. No other GPU was run here.
@end

The same image, the shader changed one way at a time:

@terminal renders/make.out 15-42

| Case | The change | What happened in band C |
|---|---|---|
| 2 | the same seeds for every pixel | one scramble for all: one set again, 13 of 16 inside in every pixel |
| 3 | the scramble's first bit reversal missing | the 16 points collapse onto one: each pixel 0 or 1 |
| 4 | dimension 1 with `v >>= 1` | dimension 1 a plain reversal too: a wider spread than band A's random points |
| 5 | an odd constant in the permutation, Step 4's four mixes | two different fractions can come out equal: every point inside |

The line `layer: nothing` says the program's own messenger heard no error from the validation layer, run with its
default checks, while that case's image was drawn. The messenger collects errors only and lets each call go on.

@details Deeper: why each change does what it does
In the changed runs the CPU still predicts with the unchanged functions, so "pixels not as the CPU predicts" counts the
pixels each change [[moved]], of 32,768. Bands A and D do not use the changed functions. Cases 3 and 5 [[moved]] all
8,192 pixels of band C. Case 2 [[moved]] 4,696 of them; the others already had the value the shared seeds give, 207.
Case 4 [[moved]] all 8,192 of band B, to 191 where 207 was predicted, and 7,213 of band C.

- **No first reversal**: 16 points differ only in their top 4 bits; below those all 16 are 0. Adding the seed and the
  four mixes change a bit only by the bits below it (Step 10, "Why the reversals"). So the low 28 bits come out the same
  for all 16, whatever the seed. The reversal at the end makes those 28 shared bits the fraction's top 28: all 16 land
  on one point, inside the quarter disc or not. Band C came out 0 or 1 a pixel.
- **`v >>= 1`**: each direction number is then a single bit, and dimension 1 is the bit reversal again, the same as
  dimension 0. Unscrambled, every point is on the diagonal: band B 191 of 255. Scrambled, x and y get different seeds
  and differ, but the two dimensions are stratified alike. The 4 points in one quarter of x are the 4 in one quarter of
  y. So the 16 points crowd 4 to a cell in 4 of the 16 cells of the 4 x 4 grid (`renders/bandc_v1.out`, three pixels'
  points worked out on the CPU).
- **An odd constant**: bit 0 of `x * odd` is bit 0 of `x`, so `x ^ (x * odd)` always has bit 0 clear. Every result is
  also shared by at least two values, `x` and `x + 2^31`: both 0 and 2^31 give 0. Of all 2^32 inputs only 158,987,689
  different results came out (`renders/odd.c`, `renders/odd.out`, every input tried on the CPU). The even mixes after
  it keep bit 0 clear, and the reversal at the end makes bit 0 the fraction's top bit. Every coordinate is then below
  one half, so `x^2 + y^2` is below one half too, inside the quarter disc: 1 in every pixel.
@end

## Step 6 · What the framework decides {background}

Each decision is in the contract of the step that writes it:

- Step 8: the bits reversed and dimension 0.
- Step 9: dimension 1, with direction number 0 `1u << 31`.
- Step 10: the scramble's four constants, their order, and `ToUnitFloat` for a point's floats.
- Step 11: the grids a stratified set fills.

All of it is `uint32_t` arithmetic, wrapping in 32 bits, except the floats.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/LowDiscrepancy.cpp` (new) | the bits reversed; dimension 1; the scramble; the stratification test | 8 to 11 |

`PathTracing/LowDiscrepancy.hpp` is given, in `frg/include/`, with `Point2`, an `std::array<float, 2>`, x first, and the
six functions. The new file starts with the module's `Pch.hpp`, then `PathTracing/LowDiscrepancy.hpp` and, for
`ToUnitFloat`, [Lesson 139](lesson:139)'s `PathTracing/Random.hpp`. Its functions go in the namespace
`FRG::PathTracing`; it needs no `using namespace` line. Run `TestEngine.bat 144` before writing anything. All 9 tests
wait, for six functions:

@terminal sim/step-0.txt 4-28

# Part 3 · Build it

## Step 8 · Bits reversed {quick sim=8} `uint32_t ReverseBits(uint32_t x) noexcept;   uint32_t SobolDimension0(uint32_t i) noexcept;`

`ReverseBits` turns a 32-bit word end to end. `SobolDimension0` is Step 2's dimension 0, the first coordinate of every
Sobol point.

```
uint32_t a = ReverseBits(1u);             // a: 0x80000000: bit 0 became bit 31
uint32_t b = ReverseBits(0x12345678u);    // b: 0x1E6A2C48
uint32_t c = ReverseBits(b);              // c: 0x12345678: reversed twice, back
uint32_t d = SobolDimension0(3u);         // d: 0xC0000000, three quarters: 3 is 11 in binary
```

**The contract.** `ReverseBits` returns `x` with each bit k [[moved]] to bit 31 - k. `SobolDimension0(i)` returns
`ReverseBits(i)`.

The test's own note allows a loop over the 32 bits, one at a time; swapping groups of bits does it in five rounds.

@byhand
Q: A version swaps groups of bits but never swaps the two 16-bit halves. What is `a`?
A: 0x00008000: each 16-bit half is reversed on its own, so bit 0 lands on bit 15. The two halves must change places too. Seven tests fail (`renders/mutations.out`, "reverse: halves not swapped").
Q: A `SobolDimension0` returns the index itself. What is `d`?
A: 3, the fraction 3 / 2^32, next to 0 where three quarters was due. "The first points of the Sobol sequence" fails, and five more tests with it ("dimension 0: the index itself").

**Also required.** Both are `noexcept`, as the header declares them: integer arithmetic cannot throw. Without it cl
(MSVC 19.51) refuses the definition: "error C2382: 'FRG::PathTracing::ReverseBits': redefinition; different exception
specifications".

**Write** `ReverseBits` and `SobolDimension0`, the first functions of the new `LowDiscrepancy.cpp`.

@details Need a reminder? Masks and shifts
`x & m` keeps the bits of `x` where the mask `m` has a 1 and clears the rest: `0x12345678u & 0x0000FFFFu` is 0x5678.
`a | b` sets a bit where either word has it. On a `uint32_t`, `x << n` and `x >> n` move every bit n places, push n bits
out of the word at one end and bring zeros in at the other.
@end

@nudge
Swapping the two 16-bit halves puts each half in the other's place, but leaves the bits inside each half in their old
order. What would you swap inside each half?

@nudge
One mask selects every other group of a width at once. Which mask picks every other single bit?

@mine

@seen One of 9: bits reversed. "The first points of the Sobol sequence" needs dimension 1 as well: Step 9.

## Step 9 · Dimension 1 {quick sim=9} `uint32_t SobolDimension1(uint32_t i) noexcept;`

`SobolDimension1` is Step 2's dimension 1: the second coordinate of every Sobol point.

```
uint32_t a = SobolDimension1(1u);   // a: 0x80000000, one half: direction number 0
uint32_t b = SobolDimension1(2u);   // b: 0xC0000000, three quarters: direction number 1
uint32_t c = SobolDimension1(3u);   // c: 0x40000000, a quarter: 0x80000000 ^ 0xC0000000
uint32_t d = SobolDimension1(6u);   // d: 0x60000000, 3/8: direction numbers 1 and 2
```

6 is 110 in binary: bits 1 and 2 are set, so `d` is direction number 1 XOR direction number 2. The first four:

| k | Direction number k | As a fraction in binary |
|---|---|---|
| 0 | 0x80000000 | 0.1 |
| 1 | 0xC0000000 | 0.11 |
| 2 | 0xA0000000 | 0.101 |
| 3 | 0xF0000000 | 0.1111 |

**The contract.** `SobolDimension1(i)` returns the XOR of direction number k for every bit k of `i` that is set, bit 0
the lowest, worked in `uint32_t`; with no bit set, 0. Direction number k belongs to bit k whether or not that bit is
set. Direction number 0 is `1u << 31`, a `uint32_t`; each next one is the last XORed with itself shifted right by one.

@byhand
Q: A version ORs each direction number into the result instead of XORing it. What is `c`?
A: 0xC0000000, three quarters: OR keeps the bit 0x80000000 and 0xC0000000 share, where XOR cancels it. "The first points of the Sobol sequence" wants a quarter; six tests fail (`renders/mutations.out`, "dimension 1: OR, not XOR").
Q: A version keeps the direction number in `auto v = 1 << 31;`. What is direction number 1, and `c`?
A: 0x40000000, and `c` 0xC0000000. `1 << 31` is an `int`, the most negative one, and shifting a negative `int` right brings in ones at the top, so `v ^ (v >> 1)` loses the top bit. Measured with MSVC 19.51 (`renders/shift.out`); kept in a `uint32_t`, even `1 << 31` gives 0xC0000000. Six tests fail ("dimension 1: v an int (1 << 31)").
Q: A version makes the next direction number with `v >>= 1`. What is `b`?
A: 0x40000000, a quarter: each direction number is then a single bit, and dimension 1 is dimension 0 again. Step 5's case 4 put every unscrambled point on the diagonal. Six tests fail ("dimension 1: v >>= 1").
Q: A version never shifts `i` inside the loop. What does `TestEngine.bat 144` show?
A: No test fails: the loop never ends for an `i` other than 0, and the run never finishes. In Step 9's state the run showed its compiler line and {os|`building with cl...`|`building with g++...`}, then nothing for 60 seconds, when it was ended (`renders/hang9.out`). With every function written, the run showed the lesson's title line and nothing more for 60 seconds (`renders/mutations.out`, "dimension 1: i never shifted (hangs)"). A run that stops like that is a loop to look at first.

**Also required.** `noexcept`, as the header declares it, the same rule as Step 8's.

**Write** `SobolDimension1`.

@details Need a reminder? XOR
`a ^ b` sets each bit where exactly one of `a` and `b` has it: `0b1100 ^ 0b1010` is `0b0110`. XORing in the same value
twice gives back what you started with.
@end

@nudge
Which bit of `i` do you look at first, and what [[moves]] the next bit into its place?

@nudge
When must the loop end, and what makes sure it gets there?

@mine

@seen Three of 9: bits reversed, the first points, and the same error in every pixel unscrambled.

## Step 10 · The scramble {think sim=10} `uint32_t OwenScramble(uint32_t x, uint32_t seed) noexcept;   Point2 ScrambledSobol(uint32_t i, uint32_t seedX, uint32_t seedY) noexcept;`

`OwenScramble` is Step 4's scramble: the seed chooses which one. `ScrambledSobol` is point `i` of a Sobol set scrambled
for one pixel, each dimension with its own seed.

`ToUnitFloat` is [Lesson 139](lesson:139#step-9)'s, Step 9, in `Random.hpp`. It keeps the top 24 bits of a 32-bit word
and scales them by 2^-24, so its float is in [0, 1) and never 1. Every whole number up to 2^24 is exact in a float (it
keeps 24 significant bits), so nothing is rounded: `ToUnitFloat(0xC0000000u)` is 0.75.

```
uint32_t a = OwenScramble(0xC0000000u, 99u);   // a: 0x72AA57B7
uint32_t b = OwenScramble(0xC0FFFFFFu, 99u);   // b: 0x726E8510: the same top 8 bits as a
uint32_t c = OwenScramble(0xC0000000u, 1u);    // c: 0x299B783B: another seed, another scramble
Point2 p = ScrambledSobol(1u, 11u, 22u);        // p: {0.23003531, 0.79984844}
```

0xC0000000 and 0xC0FFFFFF agree in their top 8 bits: they lie in one 256th of the unit interval. Scrambled with one
seed, they still agree there, in 0x72: they [[move]] together. That is what keeps a stratified set stratified.

**Why the reversals.** The four constants are Burley's, and every one is even. Adding carries only upwards, and so does
multiplying by an even number. In `x * c`, each bit comes only from the bits of `x` below it, and an even `c` puts
nothing of a bit into that same bit. So after adding the seed and the four mixes, whether a bit flipped depends only on
the seed and the bits below it. In a fraction that is the wrong way round: the strata are its top bits. `ReverseBits`
first makes the top bit bit 0, so "below" is "above"; `ReverseBits` again at the end turns the fraction back.

**The contract.** `OwenScramble(x, seed)` reverses `x`, adds `seed`, XORs in the value times 0x6c50b47c, then
0xb82f1e52, 0xc7afe638 and 0x8d22f6e6, and reverses back, all in `uint32_t`. `ScrambledSobol(i, seedX, seedY)` is x
`ToUnitFloat(OwenScramble(SobolDimension0(i), seedX))`, y the same with `SobolDimension1` and `seedY`.

@byhand
Q: A version leaves out the first reversal. 0x80000000 and 0x80001234 agree in their top 19 bits; scrambled with seed 99 by the answer they come out 0x2FA48ABD and 0x2FA49EF1, still 19. Do the version's two outputs still agree in their top 19 bits, and in how many must they agree?
A: No. Unreversed, the lowest bit in which the two differ is bit 2 (0x1234 is 1001000110100 in binary), and the seed's carry and the mixes can carry that difference into any higher bit. Bits 0 and 1 are equal and stay equal, and the reversal at the end makes them the top 2: the run gave 0xEC2F687B and 0xCDD5B14F, which agree in their top 2 bits only. "Owen scrambling keeps the strata", the 256-point test and the GPU test fail (`renders/mutations.out`, "scramble: no reversal first"); Step 5's case 3.
Q: A version mixes with 0x6c50b47d, odd, in place of 0x6c50b47c. Do `OwenScramble(0u, 99u)` and `OwenScramble(1u, 99u)` still differ?
A: No. Reversed and with the seed added, 0 and 1 are 99 and 99 + 2^31: they differ only in bit 31. An odd constant times 2^31 is 2^31 in 32 bits, so the two products also differ only in bit 31, and `x ^ (x * c)` comes out the same for both. The run gave 0x2A4B7F76 for both: two fractions sent to one, so a scrambled set can hold two equal points. "Owen scrambling is one-to-one", which scrambles 65,536 fractions and counts repeats with Lesson 139's `CountRepeatedSeeds`, fails, and three more tests ("scramble: an odd constant"); Step 5's case 5.
Q: A version never adds the seed. What are `a` and `c`?
A: Both 0xEB8E6301, the scramble with seed 0: every seed gives the same set, and every pixel the same points again. The strata test, which wants seeds 11, 22 and 33, 44 to give different sets, and the GPU test fail ("scramble: the seed not added").

**Also required.** Both are `noexcept`, as the header declares them, the same rule as Step 8's. The order matters, and
only the GPU test checks it. Two constants swapped, or the seed XORed in after the mixes instead of added first, fails
that test alone ("scramble: two constants swapped", "scramble: the seed XORed after"). On a machine with no Vulkan
device, where it is skipped, the order is checked only by reading your code. The whole scramble worked in `uint64_t`
and cut back to 32 bits at the end passes every test, as it should. Carries only go up, so the low 32 bits are the
same ("scramble: in 64 bits (passes)").

**Write** `OwenScramble` and `ScrambledSobol`.

@nudge
The mixes can only spread a bit's effect towards higher bits. Which end of the fraction must they reach, and how do you
put it at the low end first?

@nudge
`x ^= x * c` uses `x` twice. Which value of `x` does the product take?

@nudge
`Point2` is two floats in braces, x first. Where does each of the two seeds go?

@mine

@seen Six of 9. The strata test, "Every power-of-two prefix is stratified" and the GPU test also ask Step 11's
`IsStratified`.

## Step 11 · Stratified? {think sim=11} `bool IsStratified(std::span<const Point2> points);`

`IsStratified` says whether a set of points is stratified, as Step 2 defines it. The tests ask it of Sobol sets, of
random ones and of sets made to fail; the GPU test asks it of the points the GPU made.

```
std::vector<Point2> grid;                                        // grid: 16 points, one at each 4 x 4 cell's centre
for (int j = 0; j < 4; ++j)
    for (int i = 0; i < 4; ++i) grid.push_back({(i + 0.5f) / 4.0f, (j + 0.5f) / 4.0f});
bool a = IsStratified(grid);                                     // a: false
std::vector<Point2> sobol;                                       // sobol: 16 scrambled Sobol points
for (uint32_t i = 0; i < 16u; ++i) sobol.push_back(ScrambledSobol(i, 11u, 22u));
bool b = IsStratified(sobol);                                    // b: true
bool c = IsStratified(std::span<const Point2>(sobol).first(12u));   // c: false: the first 12; not a power of two
bool d = IsStratified(std::vector<Point2>{});                    // d: false: an empty vector, no points
```

The regular grid, grid by grid:

| a | Columns by rows | Cells its 16 points use |
|---|---|---|
| 0 | 1 x 16 | 4 |
| 1 | 2 x 8 | 8 |
| 2 | 4 x 4 | 16 |
| 3 | 8 x 2 | 8 |
| 4 | 16 x 1 | 4 |

Only the square grid has a point in every cell, so `a` is false. A point's cell in a grid is its column, x times the
number of columns rounded down, and its row, y times the number of rows rounded down. 16 points in 16 cells hold one
each exactly when no two share a cell.

**The contract.** `IsStratified` returns `true` when the count is 2^k and, for every `a` from 0 to k, the grid of 2^a
columns by 2^(k - a) rows has exactly one point in each cell. Otherwise `false`, for no points too. It reads
the points and leaves them as they were.

More cases, each one the test's:

| The points | The result | Why |
|---|---|---|
| the first 16, and the first 256, unscrambled Sobol points | `true` | Step 2 |
| 16 of Lesson 139's random points, from `PcgHash(115)` | `false` | Step 1's clumps |
| 4 points, all at (0.1, 0.1) | `false` | one cell holds all four |
| the 16 unscrambled Sobol points, one [[moved]] to another's x in its eighth-wide column | `false` | only the 16 x 1 grid, the last, has a cell with two |

@byhand
Q: A version tests only `n & (n - 1)`, which is 0 for a power of two. What is `d`?
A: `true`: 0 & (0 - 1) is 0 as well, and with no points every grid uses as many cells as there are points, 0. "Every power-of-two prefix is stratified" fails (`renders/mutations.out`, "stratified: no points").
Q: A version's loop runs while `a < k`. Which row of the table above goes wrong?
A: The last: the set with one point [[moved]] passes every grid but the 16 x 1, which is the one left out, so it comes out `true` ("stratified: the last grid skipped").
Q: A version keys a cell as `column << 32 | row` with `column` a `uint32_t`. What happens?
A: Shifting a 32-bit value by 32 or more is undefined in C++, and cl (MSVC 19.51) warns: "warning C4293: '<<': shift count negative or too big, undefined behavior". TestEngine does not print it; it is in `frg/build/build.log`. What the code then does is not defined. With the count in a variable, at no optimisation, the x64 shift takes the count modulo 32 and shifts by 0. The 16 cells of a 4 x 4 grid gave 4 keys, not 16 (`renders/shift32.out`), so `b` would be `false`. The answer's column is a `uint64_t` before it is shifted.
Q: A version rounds a point's column and row to the nearest whole number instead of down. What is `b`?
A: `false`. Rounded to the nearest, column c holds the x from (c - 0.5) / 16 to (c + 0.5) / 16 in the 16 x 1 grid. Every cell is shifted by half a cell, and a 17th column, 16, appears at the right edge. Two points one cell apart can land in one shifted cell. Three tests fail ("stratified: cells rounded, not floored").

**Also required.** `IsStratified` is not `noexcept`, as the header declares it: the set of cells takes memory, which can
run out. With `noexcept` added, cl refuses the definition with error C2382, as in Step 8 ("stratified: noexcept added
(does not build)").

**Write** `IsStratified`.

@details Need a reminder? std::span and std::set
A `std::span<const Point2>` views points held elsewhere without copying them ([Lesson 139](lesson:139#step-10), Step
10): a `std::vector<Point2>` passes as one, and `.first(n)` is the span of its first n points. A `std::set<uint64_t>`
keeps each value once, in order: inserting 5, 3 and 5 leaves {3, 5}, its `size()` 2.
@end

@nudge
How do you tell a power of two from its bits, and what does that test say about 0?

@nudge
A cell is a column and a row. How do you make one number of the two that no other cell of the grid shares?

@nudge
After the points of one grid are in, how do you know whether two of them shared a cell, without comparing every pair?

@mine

@seen All 9. Under the count, six INFO lines from the framework's log: the GPU test made a device on lavapipe and
built its compute pipeline.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
TestEngine.bat 144
TestEngine.bat 144 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
Bits reversed, end to end | end to end
The first points of the Sobol sequence | the first points
Every power-of-two prefix is stratified | stratified
Owen scrambling keeps the strata | the strata
Owen scrambling is one-to-one | one-to-one
A scrambled point is each dimension scrambled with its own seed | its own seed
Unscrambled, every pixel makes the same error | the same error
At 256 points, scrambled Sobol errs less than half as much as random | at 256 points
The GPU's Sobol points are bit for bit what your functions predict | on the GPU

**Done when** all 9 pass, and `TestEngine.bat 144 upto` passes too. On the course's GPU it ends with
`1278 of 1278 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that this
machine cannot run. The last test of this lesson runs a compute shader; on a machine with no Vulkan device it is
skipped, and says why. If it says that some of the 16,640 points differ, the fault is in Steps 8 to 10, not in
`IsStratified`.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 28 small changes to the [[reference]] engine's code for this lesson, and
`renders/mutations.out` says which test caught each. The run counts 13 tests: these 9 and 4 from TestMain.cpp and
TestCraft.cpp, the test program's own files, which the mutation program builds in too. 24 changes were caught. {os|2 do not
build: `ReverseBits` without `noexcept` and `IsStratified` with it (error C2382). 1 passes|1 does not
build: `IsStratified` with `noexcept`. `ReverseBits` without it passes: GCC builds it with a warning (clang refuses it). 1 more passes} every test, as it should: the
scramble worked in 64 bits. And 1 hangs the run: `SobolDimension1`'s loop never shifting `i` (Step 9).
@end

@box At work
A path tracer can draw its samples from scrambled low-discrepancy sequences: about the cost of random numbers, and
less noise. Each bounce uses further dimensions, beyond the two built here, and the scrambling is
what keeps one pixel's pattern from showing in the next.
@end

# Where this shows up next

- [Lesson 145](lesson:145) is reservoir storage.
- [Lesson 148](lesson:148)'s App B takes each pixel's 16 neighbours from the first 16 points of this lesson's scrambled
  Sobol set, each pixel with seeds of its own.
