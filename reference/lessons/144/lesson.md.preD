lesson: 144
title: Low-discrepancy sequences
emoji: 🔢
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 143, about ten minutes. A colleague's refraction gets every ray going into the glass right and
sends the one coming out at 20 degrees back in, at the right angle. Before you open a hint, say which way the outward normal points
for a ray inside the glass.

@fixit 143a

# Before you start

@outcome
Points that cover the square more evenly than chance: the **Sobol sequence**, whose first 2^k points put exactly one
point in every cell of every grid of 2^k cells, and **Owen scrambling**, which gives every pixel its own such set
without losing that. Measured first: the error of the quarter disc's area from 16 to 4,096 points, random against
scrambled Sobol, and on the course's GPU the framework's functions in GLSL, in four bands, every pixel predicted on the
CPU, with four mistakes. Then `LowDiscrepancy.cpp`, in four steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Random points clump {background}

Every estimate since Lesson 135 averages a function at random points. Its error is one sample's spread, sigma, over the square
root of N, Lesson 136's law, and the reason is easy to see: 16 random points in a square leave gaps in some places and clumps in others.

The test this lesson uses is the simplest there is: the area of the **quarter disc** `x^2 + y^2 < 1` in the unit
square, pi / 4 = 0.7854, estimated as the share of the points that fall inside it.

@figure points

Lesson 139's 16 random points for pixel (0, 0) leave 5 of the 4 x 4 cells empty and put 3 points in one of them.

## Step 2 · The Sobol sequence {background}

The Sobol sequence places its points so that this cannot happen. Its first 2^k points are **stratified**: in every grid
of 2^k equal rectangles, `2^a` columns by `2^(k - a)` rows, each cell holds exactly one point. For 16 points that is five
grids at once, 16 x 1, 8 x 2, 4 x 4, 2 x 8 and 1 x 16. Each new point lands in a cell of the finer grids that the ones
before it left empty.

- **Dimension 0** is the index with its bits reversed, read as a fraction: 1 is binary 1, reversed 0.1, one half; 2 is
  10, reversed 0.01, a quarter; 3 is 11, reversed 0.11, three quarters. This is the **van der Corput** sequence.
- **Dimension 1** XORs together one **direction number** for each set bit of the index. The first is one half, `1u << 31`
  as a fraction; each next one is the last XORed with itself shifted right by one: 0.1, 0.11, 0.101, 0.1111 in binary.
  It gives 0, 1/2, 3/4, 1/4, 5/8, 1/8 and on.

Both are 32 bits of a fraction, an unsigned integer over 2^32, made a float from their top 24 bits by Lesson 139's
`ToUnitFloat`.

## Step 3 · Measured: the error, by the number of points {background}

On the CPU, for 4,096 pixels, each pixel's own random points and its own scrambled Sobol points (Step 4), the quarter
disc's area at 16 to 4,096 points, root mean square off pi / 4 (`renders/measure144.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-6

@figure error

Random points halved their error for every four times the points: 0.1049, 0.0518, 0.0259, 0.0131, 0.0065, Lesson 136's
square root. Scrambled Sobol points cut theirs by about 2.8 times for every four times: 0.0575, 0.0191, 0.0068, 0.0025,
0.0009, close to `N^(-3/4)`, the rate stratified points are known to give a function with one smooth edge in it
(D. P. Mitchell, "Consequences of stratified sampling in graphics", SIGGRAPH 1996, pages 277-280: pixels with "smooth
areas delimited by a few edges" showed a variance falling as N^(-3/2), an error as N^(-3/4)). At 16 points
Sobol was 1.8 times closer; at 4,096, 7 times.

## Step 4 · One set for every pixel is one error {background}

Unscrambled, the Sobol points are the same in every pixel: the first 16 put 13 inside the quarter disc, 0.8125, in every
pixel, where the answer is 0.7854. There is no noise left to average away: the error has become a pattern, the same in
every pixel. Each pixel needs its own points, just as stratified.

**Owen scrambling** does that. Picture the fraction's bits as a tree: the top bit chooses a half, the next a quarter
within it, and so on. Owen's scramble flips, at random, whether each node's two branches are swapped, and every point
under a node [[moves]] alike, so a set with one point in every half, quarter and eighth still has one. Burley, "Practical
Hash-based Owen Scrambling" (Journal of Computer Graphics Techniques 9(4), 2020), does it with a hash:

@figure scramble

The four constants (Step 6) are Burley's, from the Laine-Karras permutation; what matters is that every one is even. The seed
chooses the scramble: a different seed for every pixel and dimension, `PcgHash(2 * index + 1)` for x and `PcgHash(2 *
index + 2)` for y.

## Step 5 · Measured on the GPU: four bands, four mistakes {background}

`renders/shaders/sobol.comp`: the framework's functions in GLSL, `bitfieldReverse` for `ReverseBits`, each pixel of a 256 by
128 image estimating the quarter disc from its points in four bands of 64 columns: A, 16 random; B, the first 16 Sobol
points, unscrambled; C, 16 scrambled; D, 64 random. The points are integer arithmetic and one exact conversion to
float; the inside test, `x * x + y * y < 1`, is in float, and the CPU does it the same way, two roundings and no fused
multiply-add; the 8-bit store, which Vulkan lets round to either of the two nearest steps, rounds to the nearest here. So
the framework's own functions on the CPU predict each pixel. On a GPU that fused the inside test, rounded one of its two products or its sum the
other way (Vulkan 1.4.357's SPIR-V appendix leaves the rounding direction to the implementation unless the shader
declares `RoundingModeRTE`, and `sobol.comp` does not), or rounded the store the other way, a pixel could move by one
step; no other GPU was run here.

@terminal renders/make.out 7-14

@image 144-given.png Bands A to D, left to right: 16 random, 16 Sobol unscrambled, 16 scrambled, 64 random.

All 32,768 pixels were what the CPU predicted. Band B was 207 of 255 in every pixel, 13 / 16 to the nearest step, no
spread and wrong by 0.0264 everywhere. Band C spread by 0.0579 where band A's 16 random points spread by 0.1028, and band
D needed 64 random points to come out about as close, 0.0515: C's 16 did the work of about 50.

@terminal renders/make.out 15-42

| The change | Band C | What happened |
|---|---|---|
| the same seeds for every pixel | 0.8118, spread 0 | one scramble for all: one set again, 13 of 16 inside |
| the scramble's first bit reversal missing | spread 0.4115, pixels 0 or 1 | the 16 points collapse onto one |
| dimension 1 with `v >>= 1` | spread 0.1435 | dimension 1 is a plain reversal too: unscrambled, x equals y; scrambled, 4 points in each of only 4 cells of the 4 x 4 grid: worse than random |
| an odd constant in the permutation | 1.0000 everywhere | the scramble no longer one-to-one: every point inside |

In the changed runs the CPU still predicts with the unchanged functions, so "pixels not as the CPU predicts" counts the
pixels each change [[moved]], of 32,768. Bands A and D do not use the changed functions. Cases 3 and 5 [[moved]] all 8,192
pixels of band C. Case 2 [[moved]] 4,696 of band C's 8,192; the others already had the value the shared seeds give, 207.
Case 4 [[moved]] all 8,192 of band B, 191 where 207 was predicted, and 7,213 of band C.

- **The same seeds**: band C became one fixed set, like band B: every pixel the same value.
- **No first reversal**: 16 points differ only in their top 4 bits; below those all 16 are 0. Adding the seed and the
  permutation change a bit only by the bits below it, so the low 28 bits come out the same for all 16, whatever the
  seed. The reversal at the end then makes those 28 shared bits the fraction's top 28: all 16 land on one point, inside
  the quarter disc or not. Band C came out 0 or 1 a pixel.
- **`v >>= 1`**: each direction number is then a single bit, and dimension 1 is the bit reversal again, the same as
  dimension 0. Unscrambled, every point is on the diagonal: band B 191 of 255. Scrambled, x and y get different seeds
  and differ, but the two dimensions are stratified alike: the 4 points in one quarter of x are the 4 in one quarter
  of y, so the 16 points crowd 4 to a cell in 4 of the 16 cells of the 4 x 4 grid (`renders/bandc_v1.py`,
  `renders/bandc_v1.out`, three pixels' seeds on the CPU): band C spread 0.1435.
- **An odd constant**: bit 0 of `x * odd` is bit 0 of `x`, so `x ^ (x * odd)` always has bit 0 clear, and every
  result is shared by at least two values, `x` and `x + 2^31`: 0 and 2^31 both give 0. Of all 2^32 inputs only
  158,987,689 different results came out (`renders/odd.c`, `renders/odd.out`, every input tried on the CPU). The even steps after it keep bit 0 clear, and the reversal at the end
  makes bit 0 the fraction's top bit: every coordinate is below one half, so `x^2 + y^2` is below one half too, inside
  the quarter disc: 1 in every pixel.

The validation layer, 1.4.357 with its default checks (synchronization validation not turned on), reported no error to
the measuring program's messenger, which collects errors only and lets each call go on, in any of the five runs, on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318): each case's last line is `layer: nothing`.

## Step 6 · What the framework decides {background}

- **ReverseBits**: the 32 bits end to end; bit 0 becomes bit 31.
- **Dimension 0**: `ReverseBits(i)`.
- **Dimension 1**: `result` 0, `v` `1u << 31`; for each bit of `i`, lowest first: set, `result ^= v`; then `v ^= v >> 1`.
- **The scramble**: reverse; `x += seed`, then `x ^= x * c` for `c` 0x6c50b47c, 0xb82f1e52, 0xc7afe638 and 0x8d22f6e6 in turn,
  wrapping in 32 bits; reverse back.
- **A scrambled point**: both dimensions scrambled, each with its own seed, made floats by `ToUnitFloat`.
- **Stratified**: a count that is a power of two, 2^k, and for every `a` from 0 to `k`, the grid of `2^a` columns by
  `2^(k - a)` rows with one point in every cell.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/LowDiscrepancy.cpp` (new) | the bits reversed; dimension 1; the scramble; the stratification test | 8 to 11 |

`PathTracing/LowDiscrepancy.hpp` is given, with `Point2`. The new file's definitions go inside
`namespace FRG::PathTracing`, the module's namespace. It uses `ToUnitFloat` from [Lesson 139](lesson:139)'s
`PathTracing/Random.hpp`, in the same module, so it needs no `using namespace` line. Run `TestEngine.bat 144` (Linux:
`./TestEngine.sh 144`) before writing anything. No test passes; 9 wait:

@terminal sim/step-0.txt 3-24

# Part 3 · Build it

## Step 8 · Bits reversed {quick} `uint32_t ReverseBits(uint32_t x) noexcept;   uint32_t SobolDimension0(uint32_t i) noexcept;`

@job
`ReverseBits` returns `x` with its 32 bits in the opposite order: bit 0 becomes bit 31, bit 1 bit 30, and bit 31 bit 0.
`SobolDimension0` is the Sobol sequence's first dimension at index `i`, as the 32 bits of a fraction: the index
reversed, the van der Corput sequence of Step 2. Neither can fail. Both go in the new `LowDiscrepancy.cpp`.

@idea
1. **Not one bit at a time.** A loop that [[moves]] each of the 32 bits to its place gives the same result, and the
   test's own note allows it; it just takes 32 rounds. Swapping groups takes five.
2. **Swap neighbours, then wider and wider groups.** First swap each pair of neighbouring bits, then each pair of
   neighbouring 2-bit groups, then of 4-bit groups, then of bytes, and last the two 16-bit halves. Each swap reverses
   the order inside groups twice as wide as the last, so after all five the whole word is reversed, and none of the five
   can be left out.
3. **A mask picks every other group.** One swap takes the groups a mask selects and [[moves]] them up by the group's
   width, [[moves]] the others down by it, and puts the two together with OR. `x` is a `uint32_t`, as the header has
   it, so a right shift brings in zeros and no bit is copied where it does not belong. The halves need no mask: a
   16-bit shift each way pushes the rest out of the word.
4. **Dimension 0 is the reversal.** Read as a fraction, the reversed index puts index 1 at one half, 2 at a quarter and
   3 at three quarters: each new point lands in the largest gap the ones before it left (Step 2). `ReverseBits`, just
   written, is all it needs.

@plan
1. Make the new file `LowDiscrepancy.cpp` in the sources' PathTracing folder, its definitions inside the module's
   namespace (Step 7).
2. `ReverseBits`, the first swap: shift `x` right by one and keep the bits the mask `0x55555555u` selects; take the bits
   that mask selects from `x` and shift them left by one; OR the two together into `x`.
3. The same three times more, each with its own shift and mask: `2u` and `0x33333333u`, `4u` and `0x0F0F0F0Fu`, `8u`
   and `0x00FF00FFu`.
4. Return the halves swapped: `x` shifted right by `16u`, ORed with `x` shifted left by `16u`.
5. `SobolDimension0`: return `ReverseBits` of the index.

@rules
the 32 bits end to end: bit k becomes bit 31 - k | the header's definition. The test "Bits reversed, end to end" expects 1 to give 0x80000000, 0xF to give 0xF0000000, 0x12345678 to give 0x1E6A2C48, and 0xDEADBEEF reversed twice to come back.
all five swaps, the halves included, in any order | each swap reverses the order at one width only (station 2). Without the halves each 16-bit half is reversed on its own, and 1 becomes 0x00008000, not 0x80000000: caught, seven tests failing (`renders/mutations.out`, "reverse: halves not swapped"); without the swap of single bits, five ("reverse: no swap of single bits").
`SobolDimension0(i)` is `ReverseBits(i)` | the header's definition, Step 2's van der Corput sequence, 0, 1/2, 1/4, 3/4, 1/8 and on. The test "The first points of the Sobol sequence" compares the first 8 with those fractions exactly; the index itself in its place is caught ("dimension 0: the index itself"). The GPU's `bitfieldReverse` is the same function: the GPU test (it passes at Step 11) compares the two.
`noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: without it, the code does not build ("reverse: noexcept left off (does not build)"). Arithmetic on integers cannot throw.

@checks The test "The first points of the Sobol sequence" checks dimension 1 as well, so it passes at Step 9.

@hint
Each swap takes the groups a mask selects, [[moves]] them up by the group's width, [[moves]] the others down by it, and puts
the two together with `|`. The masks select every other group: 0x55555555 single bits, 0x33333333 pairs, 0x0F0F0F0F
nibbles, 0x00FF00FF bytes. The halves need no mask: a 16-bit shift each way pushes the rest out of the word.

@pseudo
ReverseBits(x):
    swap neighbouring bits:
        x = ((x >> 1) & 0x55555555) | ((x & 0x55555555) << 1)
    swap pairs:    the same with 2 and 0x33333333
    swap nibbles:  the same with 4 and 0x0F0F0F0F
    swap bytes:    the same with 8 and 0x00FF00FF
    swap halves:   return (x >> 16) | (x << 16)

SobolDimension0(i):  return ReverseBits(i)

@mine

@seen

## Step 9 · Dimension 1 {quick} `uint32_t SobolDimension1(uint32_t i) noexcept;`

@job
`SobolDimension1` is the Sobol sequence's second dimension at index `i`, as the 32 bits of a fraction: 0, 1/2, 3/4,
1/4, 5/8, 1/8 and on (Step 2). It is the XOR of one direction number for each bit of `i` that is set. It cannot fail.

@idea
1. **One direction number for each bit, lowest bit first.** The header's "What must hold": the XOR of direction number
   k over the set bits k of `i`, bit 0 the lowest. So walk through `i`'s bits from bit 0, holding the current direction
   number, which starts at one half, the fraction with only its top bit set (Step 2).
2. **A set bit XORs it in.** Two direction numbers that share a bit must cancel there: index 3 has bits 0 and 1 set, and
   one half, 0.1 in binary, XOR three quarters, 0.11, is a quarter, 0.01. OR would keep the shared bit.
3. **The next direction number, at every bit.** The current one XORed with itself shifted right by one (Step 2), made
   every time round, set bit or not: direction number k belongs to bit k, whether or not that bit is set.
4. **The stop: `i` shifted every time round.** The walk ends when no set bits are left, when `i` reaches 0, and it gets
   there only because `i` is shifted right on every pass. `i` is a copy, so shifting it changes nothing for the caller.
5. **Unscrambled, one set for every pixel.** With dimension 0 (Step 8) and dimension 1 made floats by `ToUnitFloat`
   ([Lesson 139](lesson:139), a float in [0, 1)), the first 16 points put 13 inside the quarter disc, 0.8125 against
   0.7854, in every pixel that uses them (Step 4). The test "Unscrambled, every pixel makes the same error" expects
   exactly that; nothing more is written for it, and Step 10's scramble is what fixes it.

The figure is the loop, and index 6 through it.

@figure dim1

@plan
1. `SobolDimension1`: start the result at `0u`, and the direction number, a `uint32_t`, at one half, `0x80000000u`.
2. Loop while the index is not `0u`. Inside: if the index's lowest bit is set, XOR the direction number into the result.
3. Every time round, set bit or not: shift the index right by one, and replace the direction number with itself XORed
   with itself shifted right by one.
4. When the index has reached `0u`, return the result.

@rules
the result starts at 0, the direction number at one half, `1u << 31` | the header's "What must hold": v_0 = 1 << 31. Started at `1u << 30`, a quarter, it is caught, six tests failing (`renders/mutations.out`, "dimension 1: v starts at 1 << 30").
the direction number is a `uint32_t`, unsigned | `1 << 31` without the `u` is an `int`, the most negative one, and a right shift of a negative `int` brings in ones, not zeros. Measured with g++ 13 -std=c++20 here (`renders/shift.cpp`, `renders/shift.out`): with `auto v = 1 << 31`, the second direction number, `v ^ (v >> 1)`, came out 0x40000000 instead of 0xc0000000, and `SobolDimension1(3)` 0xc0000000, three quarters, where the test "The first points of the Sobol sequence" wants a quarter. An `int` direction number is caught, six tests failing ("dimension 1: v an int (1 << 31)"). Stored in a `uint32_t`, even `1 << 31` becomes 0x80000000 and gives the quarter; `1u << 31` is right either way.
the bits of `i` are taken lowest first | the header: "bit 0 the lowest". Bit 0 brings in the first direction number, bit 1 the second, and so on; taken highest first, bit 31 would bring in the first, and that is caught ("dimension 1: bits taken highest first").
a set bit XORs the direction number into the result, never ORs it | the header's XOR: two direction numbers that share a bit must cancel there, and the test "The first points of the Sobol sequence" wants 3 to give 1/4, 0.1 XOR 0.11 in binary. OR is caught, six tests failing ("dimension 1: OR, not XOR").
the next direction number is `v ^ (v >> 1)`, made at every bit, set or not | the header: v_(k+1) = v_k ^ (v_k >> 1). Step 5: with `v >>= 1` instead, dimension 1 was a plain bit reversal, the same as dimension 0, and every point fell on the diagonal. The test expects 0, 1/2, 3/4, 1/4, 5/8, 1/8, 3/8, 7/8 for the first 8, exactly; `v >>= 1` is caught ("dimension 1: v >>= 1").
`i` is shifted right by one every time round, and the loop ends when it reaches 0 | left out, the loop never ends, and no test can fail. Measured twice on Linux, each run killed once its tests had run for 60 seconds. In Step 9's own state (`renders/hang9.py`, `renders/hang9.out`), three functions are still missing, so TestEngine runs each test in a process of its own and prints the results only when every one has ended: `./TestEngine.sh 144` printed `building...` and nothing more. With every function written, the test program built with g++ at -O0 and run directly, not test by test (`renders/hang.py`, `renders/hang.out`), it printed the lesson's title line and nothing more. A loop that never ends and does nothing a program can see is undefined in C++, so with optimisation a compiler may do something else; not measured.
`noexcept`, as the header declares it | as Step 8's: a definition whose exception specification differs from its declaration's does not compile. Arithmetic on integers cannot throw.

@checks A loop that never ends hangs the run: if `TestEngine.bat 144` (Linux: `./TestEngine.sh 144`) prints its building line (`building...` on Linux, `building with` and the compiler's name on Windows) and then nothing (once every function is written, the lesson's title and then nothing), look first at the shift of `i`. Measured only on Linux (Step 9's rule).

@hint
A `for` loop can carry both changes, `i` shifted and `v` made new, in its third part, with `i != 0` as its
condition; `i & 1` is the lowest bit. Since `i` is a copy, shifting it changes nothing for the caller. Give `v` the
type `uint32_t` and write `1u << 31`: the rules have what `auto` and a plain `1` do.

@pseudo
result = 0, v = 1u << 31 (uint32, one half)
while i is not 0:
    if the lowest bit of i is set: result = result XOR v
    i = i >> 1
    v = v XOR (v >> 1)
return result

@mine

@seen

## Step 10 · The scramble {think} `uint32_t OwenScramble(uint32_t x, uint32_t seed) noexcept;   Point2 ScrambledSobol(uint32_t i, uint32_t seedX, uint32_t seedY) noexcept;`

@job
`OwenScramble` scrambles a 32-bit fraction `x` the way Owen's scramble does (Step 4), with a hash, as Burley's paper
does it: the `seed` chooses which scramble, and the result is the scrambled fraction. `ScrambledSobol` gives point `i`
of a 2D Sobol set scrambled for one pixel: each dimension scrambled with its own seed, `seedX` and `seedY`, and made a
float by Lesson 139's `ToUnitFloat`. Neither can fail.

@idea
1. **What Owen's scramble may do.** It may flip a bit of the fraction only according to the seed and the bits above
   it, so that points sharing a stratum, which share their top bits, [[move]] alike and still share one (Step 4).
2. **What integer arithmetic does.** A carry only reaches upwards, and so does a product with an even number: in the
   value times an even constant, each bit comes only from the bits below it. So after adding the seed, or XORing in the
   value times an even constant, whether a bit flipped depends only on the seed and the bits below it. That is the
   wrong way round for a fraction.
3. **Turn the fraction over, mix, turn it back.** `ReverseBits` (Step 8) makes the fraction's top bit bit 0, so "below"
   is now "above". Mix with arithmetic that only reaches upwards: add the seed, then four times XOR in the value times
   one of Burley's constants. Then `ReverseBits` again, to turn it back. The figure is that sandwich.
4. **Every constant even.** An even constant puts nothing of a bit into that same bit, so XORing in the value times it
   can be undone from bit 0 upwards: the scramble stays one-to-one. With an odd one, bit 0 of the value and of the
   product are equal, the XOR always clears bit 0, and every result is shared by at least two values (Step 5).
5. **32 bits, wrapping.** The header says so, as GLSL's `uint` does. Wider arithmetic would give the same low 32 bits,
   since everything here carries only upwards; `uint32_t` is simply the plain way.
6. **A point: two dimensions, two seeds.** `SobolDimension0` (Step 8) and `SobolDimension1` (Step 9) give the two
   fractions; each is scrambled with its own seed, so x and y are scrambled differently; `ToUnitFloat`
   ([Lesson 139](lesson:139), in `Random.hpp`) makes each a float in [0, 1).

@figure scramble

@plan
1. `OwenScramble`: reverse the fraction's bits with `ReverseBits`.
2. Add the seed to it, in `uint32_t`, wrapping.
3. Four times, in this order, XOR the value with the value times a constant: `0x6c50b47cu`, then `0xb82f1e52u`, then
   `0xc7afe638u`, then `0x8d22f6e6u`.
4. Return the value reversed back with `ReverseBits`.
5. `ScrambledSobol`: x is `ToUnitFloat` of `OwenScramble` of `SobolDimension0` of the index, with the x seed; y is the
   same with `SobolDimension1` and the y seed. Return the two as a `Point2`, x first.

@rules
reverse; add the seed; XOR in `x` times 0x6c50b47c, then 0xb82f1e52, then 0xc7afe638, then 0x8d22f6e6; reverse back | the header's "What must hold", Burley's constants, from the Laine-Karras permutation (Step 4), in that order: the GPU test (it passes at Step 11) compares the shader's numbers with yours, bit for bit. Two constants swapped is caught by that test alone (`renders/mutations.out`, "scramble: two constants swapped": only the GPU test failed), so without a Vulkan device, where the GPU test is skipped, the order of the constants is checked only by reading it.
the reversal first | the permutation flips a bit according to the bits below it; reversed, those are the fraction's bits above it. Step 5: without it, the 16 points of a pixel collapsed onto one, and band C came out 0 or 1. Without either reversal, the strata test (Step 11), the 256-point test and the GPU test failed ("scramble: no reversal first", "scramble: no reversal after").
every constant even | an even constant puts nothing of a bit into that same bit, so each bit still depends only on the bits below it, and the scramble stays one-to-one. Step 5: with one odd constant, band C was 1 everywhere. The test "Owen scrambling is one-to-one" scrambles 65,536 fractions `i << 16` with seed 99 and expects no two alike, counted by Lesson 139's `CountRepeatedSeeds`; the odd constant is caught ("scramble: an odd constant").
the seed is added, before the multiplications | the header's order. The seed chooses the scramble; adding carries only upwards, so it keeps the strata too, and every seed gives a different set: the strata test (Step 11) wants seeds 11, 22 and seeds 33, 44 to give different sets, and the seed not added at all is caught ("scramble: the seed not added"). XORed in after the multiplications instead, only the GPU test failed ("scramble: the seed XORed after"), so without a Vulkan device, where the GPU test is skipped, the order is checked only by reading it.
`uint32_t` arithmetic, every product and sum wrapping at 2^32 | the header's "all wrapping in 32 bits", as GLSL's `uint` does. Wider arithmetic gives the same low 32 bits, since adding, multiplying and XOR only carry upwards and `ReverseBits` takes a `uint32_t`: the whole permutation in 64 bits passes every test ("scramble: in 64 bits (passes)"), so this is checked only by reading it.
`ScrambledSobol(i, seedX, seedY)` is x `ToUnitFloat(OwenScramble(SobolDimension0(i), seedX))`, y `ToUnitFloat(OwenScramble(SobolDimension1(i), seedY))` | the header's definition. The test "A scrambled point is each dimension scrambled with its own seed" compares both coordinates of the first 16 points, with seeds 11 and 22, exactly. One seed for both would scramble x and y alike, where the shader gives each its own: caught ("point: one seed for both"), and so is dimension 0 used twice ("point: dimension 0 twice").
fractions that share their top bits still share them, scrambled | the header's "What must hold"; Step 4: that is what keeps a stratified set stratified. The strata test scrambles 256 fractions that differ in their top 8 bits, each with lower bits of 0 and with three other lower parts, and expects the top 8 bits to come out the same for all four; then that 16 and 256 scrambled Sobol points are still stratified, which needs Step 11. The rules above pass it; without the first reversal it fails.
the scramble beats random points | the test "At 256 points, scrambled Sobol errs less than half as much as random" scrambles 256 points for each of 64 pixels, with the seeds `PcgHash(2 * pixel + 1)` and `PcgHash(2 * pixel + 2)` of Step 4, and expects a root mean square error under 0.012, random points' above 0.017, and the first less than half the second. Nothing more is written for it: the rules above pass it, and an odd constant fails it.
both `noexcept`, as the header declares them | as Step 8's: a definition whose exception specification differs from its declaration's does not compile. Arithmetic on integers cannot throw.

@checks The strata test, "Owen scrambling keeps the strata", and the GPU test, "The GPU's Sobol points are bit for bit what your functions predict", also ask Step 11's `IsStratified`, so they pass there. The GPU test is the only one that checks the order of the constants and that the seed is added first: a mistake there shows only at Step 11.

@hint
`ReverseBits` is Step 8's; `ToUnitFloat` is Lesson 139's, in `Random.hpp`. `x ^= x * c` is one of the four mixes.
`Point2` is `std::array<float, 2>`, so the point is two floats in braces, x first.

@pseudo
OwenScramble(x, seed):
    x = ReverseBits(x)
    x = x + seed                           (uint32, wrapping)
    x = x XOR (x * 0x6c50b47c)
    x = x XOR (x * 0xb82f1e52)
    x = x XOR (x * 0xc7afe638)
    x = x XOR (x * 0x8d22f6e6)
    return ReverseBits(x)

ScrambledSobol(i, seedX, seedY):
    return { ToUnitFloat(OwenScramble(SobolDimension0(i), seedX)),
             ToUnitFloat(OwenScramble(SobolDimension1(i), seedY)) }

@mine

@seen

## Step 11 · Stratified? {think} `bool IsStratified(std::span<const Point2> points);`

@job
`IsStratified` says whether a set of points in the unit square is stratified (Step 2): their count is a power of two,
2^k, and for every `a` from 0 to k, the grid of 2^a columns by 2^(k - a) rows has exactly one point in every cell. Any
other count, 0 included, is not stratified: `false`. It reads the points and leaves them as they were.

@idea
1. **Only a power of two can be stratified.** The header: any other count is `false`. A count n is a power of two
   exactly when n AND n - 1 is 0, but that is true of 0 as well, and with no points the set of cells used holds 0, as many
   as the points: every grid would pass. No points needs a check of its own.
2. **k, the power.** How many times 1 must be doubled to reach n: 16 points give k = 4, five grids.
3. **Every grid, from all rows to all columns.** For each `a` from 0 to k, k included, the grid of 2^a columns by
   2^(k - a) rows: 1 column of n rows first, n columns of 1 row last. Every one of them must pass.
4. **A point's cell: its column and its row.** The column is x times the number of columns, rounded down; the row is y
   times the number of rows, rounded down. A power of two times a float is exact, so no rounding [[moves]] a point into
   the next cell. That holds in `float` and in `double`; the answer works in `double` by choice.
5. **n points in n cells, one each, exactly when no two share.** Put every point's cell into a set, which keeps each
   cell once; if the set ends up with other than n cells (it can only be fewer), two points shared one,
   and the answer is `false`.
6. **Every grid passed: `true`.** Only after the last grid, never sooner.

The figure is the decision.

@figure stratified

@plan
1. `IsStratified`: take the number of points. If it is `0u`, or not a power of two, return `false`.
2. Find k: how many times `1u` must be doubled to reach the number of points.
3. For each `a` from `0u` to k, k included, make an empty `std::set` of `uint64_t`.
4. For each point, work out its column, x times 2 to the power `a`, rounded down, and its row, y times 2 to the power k
   minus `a`, rounded down; put the two into the set as one number, the column, as a `uint64_t`, in the top 32 bits and
   the row in the low 32.
5. After the points, if the set does not hold as many cells as there are points (it can only hold fewer), return
   `false`.
6. When every grid has passed, return `true`.

@rules
a count that is not a power of two is `false`, 0 included | the header's definition. `n & (n - 1)` is 0 for every power of two, and for 0 as well: with no points the set of cells used holds 0, as many as the points, so every grid passes and without a check of its own an empty set would come out stratified. The test "Every power-of-two prefix is stratified" passes 12 Sobol points, and none at all, and expects `false` for both; any count let through is caught (`renders/mutations.out`, "stratified: any count"), and so is no points let through ("stratified: no points").
every grid, for `a` from 0 to k, k itself included | the header: "for every a from 0 to k". The last grid, 2^k columns by 1 row, is the one the test's nearly-Sobol set fails: 16 Sobol points with one [[moved]] into the sixteenth-wide column of another point in its own eighth-wide column. A regular 4 by 4 grid of points passes the square grid and fails every other one, where only 4 columns or 4 rows are used: the test expects `false` for it. Squares only is caught ("stratified: squares only"), and so is the last grid skipped ("stratified: the last grid skipped").
columns from x, 2^a of them; rows from y, 2^(k - a) | the header's grids, from all rows to all columns. With 2^a rows as well as 2^a columns, three tests failed ("stratified: rows from a").
a point's column is the floor of x × 2^a, its row the floor of y × 2^(k - a) | a cell of the grid holds the points from its left edge up to, not including, its right edge: rounded down. A power of two times a float is exact, so each point's cell is its own: no rounding [[moves]] it into the next. Rounded to the nearest instead is caught ("stratified: cells rounded, not floored").
the column a `uint64_t` before it is shifted by 32 | shifting a 32-bit value by 32 or more is undefined in C++; on x86 the count is taken modulo 32, so it shifts by 0. Measured with g++ 13 at -O0 (`renders/shift32.cpp`, `renders/shift32.out`): from a `uint32_t` column the 4 by 4 grid's 16 cells became 4 keys, from a `uint64_t` one 16. No mutation of the answer was run for this.
fewer cells than points means two shared one: `false` | the header's "exactly one point in each cell": n points in n cells, one each, exactly when no two share; four points at one place are `false` in the test. A shared cell let through is caught ("stratified: a shared cell not noticed").
after every grid has passed: `true` | the test expects `true` for 16 and 256 Sobol points, and `false` for 16 of Lesson 139's random ones. `true` returned after the first grid is caught ("stratified: true after the first grid").
not `noexcept`, as the header declares it | as Step 8's: a definition whose exception specification differs from its declaration's does not compile, and that holds this way round too: with `noexcept` added, the code does not build ("stratified: noexcept added (does not build)"). The set of cells takes memory, which can run out.

@checks The GPU test runs a compute shader; without a Vulkan device it is reported as skipped. It compares 16,640 points, bit for bit, with your functions, and asks `IsStratified` of the GPU's own 256 points for one pixel. If it says that some of the 16,640 points differ ("... of 16,640 points differ"), the fault is in Steps 8 to 10 (OwenScramble's constants, the seed's place), not in `IsStratified`.

@hint
A `std::set<uint64_t>` keeps each value once; one number a cell, `column << 32 | row` with `column` a `uint64_t`, is enough,
every column and row being below 2^32. k is how many times 1 must be doubled to reach n. `double(1u << a)` is 2^a.

@pseudo
n = the number of points
if n is 0, or n & (n - 1) is not 0: return false
k = the power of two: 2^k == n
for a from 0 to k, k included:
    cells = an empty set
    for each point p:
        column = floor(double(p[0]) * 2^a)
        row    = floor(double(p[1]) * 2^(k - a))
        insert (column << 32) | row into cells
    if cells holds other than n: return false   (fewer: two shared one)
return true

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 144)
TestEngine.bat 144
REM this lesson and every one before it
TestEngine.bat 144 upto
```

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

**Done when** all 9 pass, and `TestEngine.bat 144 upto` passes too. The last test runs a compute shader on the GPU.

Of 27 small changes to the reference implementation's code for this lesson, 24 were caught by these tests, 2, a
`noexcept` left off and one added, were refused by the compiler, and 1, the scramble worked out in 64 bits, passed them all, as it should: it gives the same bits
(the maintainer's `renders/mutations.py` and `renders/mutations.out`). One more, `SobolDimension1`'s loop never shifting
`i`, does not fail a test: it hangs the run (Step 9, `renders/hang9.out` and `renders/hang.out`).

@box At work
Production path tracers draw their samples from scrambled low-discrepancy sequences for exactly this: about the cost of
random numbers and less noise. Each bounce uses further dimensions, beyond the two built here, and the
scrambling is what keeps one pixel's pattern from showing in the next.
@end

# Where this shows up next

- [Lesson 145](lesson:145) is reservoir storage.
- [Lesson 148](lesson:148)'s App B takes each pixel's 16 neighbours from the first 16 points of this lesson's scrambled
  Sobol set, each pixel with seeds of its own.
