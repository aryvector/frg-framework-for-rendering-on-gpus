lesson: 139
title: Random numbers per pixel
emoji: 🎰
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 138, about ten minutes. A colleague's running average gets equal frames right and gets wrong every
run whose frames differ in samples, a frame of 12 after one of 4 among them. Before you open a hint, say what share of
all the samples that frame of 12 holds.

@fixit 138a

# Before you start

@outcome
The random numbers every path tracer lesson draws, done properly: **PCG** (a permuted congruential generator, Step 2), a
published generator whose state never sticks; a **stream** for each pixel, no two the same within a frame, and a new one
for every pixel every frame; and a float in [0, 1) that is never 1. Measured first: how often the old seed of Lessons 134
to 138's measurements repeated, at 1080p and 4K, and, on the course's GPU (lavapipe, a GPU in software), PCG as the
framework defines it, written out in GLSL, in four bands, one testing a single number's spread and three a kind of
independence each, against the old generator, with and without its constant, and four mistakes. Then `Random.cpp`, in
three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the old numbers got wrong {background}

The measurement shaders of Lessons 134 to 138, and App 135a, seeded each pixel with `Hash(x * 9781 ^ y * 6271 ^
0x9E3779B9)` (134's and 138's XORed in the sample's or the frame's index `* 26699` too), and drew each number by hashing
the state again. The hash sends 0, and
only 0, to 0, so a state of 0 would stay 0 for ever; the constant keeps every seed of those images off 0, and without it
Lesson 136 measured pixel (0, 0) black. What the constant cannot fix is that two different pixels can get the same seed,
because `x * 9781 ^ y * 6271` can come out the same for two pixels. Two pixels with one seed draw the same numbers: their
noise is one noise, and averaging over them averages nothing. The apps of Lessons 136 and 137 seeded differently: they
hashed the pixel's index, `y * width + x`, which never repeats within a frame, so their seeds did not repeat. For them
PCG's gain is the generator: one published formula, and a step with no fixed point.

## Step 2 · PCG {background}

Jarzynski and Olano, "Hash Functions for GPU Rendering" (Journal of Computer Graphics Techniques 9(3), 2020), measured
many hashes for exactly this use, and PCG's was among the best balances of speed and quality. PCG is the permuted
congruential generator (Melissa O'Neill, 2014); the hash is one step of it. It has two parts:

@figure stream

- **The step**: `state * 747796405 + 2891336453`, in 32 bits: a linear congruential generator (LCG), a step that
  multiplies and adds. Its multiplier is odd, so the step is one-to-one, and
  from 0 it goes to 2891336453: no state is stuck.
- **The permutation**: the state shifted right by (4 + its own top 4 bits) and XORed with itself, multiplied by
  277803737, then XORed with itself shifted right by 22. The step's low bits alone would repeat with short periods; the
  permutation mixes the high bits into them.

`PcgHash` is one step and the permutation, from any input; `NextUint` steps a stream's state and returns the permutation
of the new one. Every part is one-to-one on 32 bits, so `PcgHash` never sends two inputs to one output: a pixel's index,
distinct within a frame, gives it a seed no other pixel has. XORed first with the frame's own hash, every pixel gets a new
stream every frame (it can be a stream another pixel had in another frame: Step 10).

A float in [0, 1) takes the top 24 bits, all a float holds exactly, times 2^-24: the largest is 1 - 2^-24. All 32 bits
over 2^32 would round 0xFFFFFFFF up to exactly 1.0, and a sampling routine that takes `log(1 - u)` or picks bin `u * n`
fails on it.

## Step 3 · Measured: repeated seeds, and the four bands {background}

Measured by `renders/measure139.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`.

- **On the CPU**: every pixel's seed at 1080p and 4K, the old one against `PixelRng`'s, counted by this lesson's own
  `CountRepeatedSeeds` (the answer to Step 10), and how many pixels share an old seed.
- **On the GPU**: `renders/shaders/random.comp`, PCG as the framework defines it, written out in GLSL, fills one 256 by
  128 image, each pixel's value in 8 bits (the same in red, green and blue), in four bands of 64 columns, A to D. Printed
  for each band: its mean and spread. Band A is also compared with the CPU's `PixelRng` and `NextFloat` rounded to the
  same 8 bits, pixel for pixel, and band B with its right neighbour.
- **The GPU** is lavapipe (llvmpipe, a GPU in software on the CPU; Vulkan 1.4.318), with validation layer 1.4.357.

@figure bands

@terminal renders/make.out 1-5

@terminal renders/make.out 9-18

At 1080p 99,397 pixels, 4.8%, got a seed an earlier pixel already had, and 195,555, 9.4%, share their seed with another
pixel, up to six pixels one seed; at 4K 772,811 repeated; `PixelRng`'s seeds repeated for none. On the GPU every band
came out within 0.003 of 0.5, and every spread within 0.001 of what independent numbers give.

A correlation measures how two sets of numbers move together, from -1 to 1: 0 when they have nothing to do with each
other, 1 when they rise and fall together, -1 when one rises as the other falls. For unrelated random numbers it comes
out near 0, off by about 1 / sqrt(number of pairs) by chance. Band B's neighbours correlated 0.013, where chance alone
over 8,064 pairs gives about ±0.011 (1 / sqrt(8,064)).

All 8,192 pixels of band A came out as the CPU's numbers rounded to the image's 8 bits: integer arithmetic in 32 bits
wraps the same way on both, so a CPU test can predict what a shader draws. The 8-bit match also rests on this GPU
rounding to nearest when it stores a float in 8 bits. The specification (Vulkan-Docs 1.4.357, "Conversion From
Floating-Point to Normalized Fixed-Point") allows either of the two nearest values and only says implementations should
round to nearest, so another GPU may store a value one below. The lesson's GPU test compares 32-bit integer words, all
36,864 of them, and does not depend on that rounding.

The line `layer: nothing` comes from `measure139.cpp`'s own messenger, which hears the layer's errors of the validation
type and returns `VK_FALSE`, so the layer reports and the call goes on. It heard no error while that case's image was
drawn. The layer ran with its default settings (synchronization validation off); its version and the device are the last
two lines `make.sh` printed:

@terminal renders/make.out 85-86

## Step 4 · Measured: the old generator, with and without its constant, and four mistakes {background}

@terminal renders/make.out 19-72

| The change | What the bands show |
|---|---|
| the old generator (Lessons 134 to 138's measurement shaders) | all four within chance; its fault is the repeated seeds: 154 in this image, too few to move a band |
| the same, without its constant | all four within chance, and pixel (0, 0) 0 |
| the frame left out of the seed | band B's spread 0.2895: 64 frames, one number |
| the frame XORed in, not hashed | band B's neighbours correlated 1.000 |
| re-seeded before every draw | band C's spread 0.2868: 64 draws, one number |
| a plain LCG seeded with the pixel index, the frame XORed in unhashed | band D's mean 0.5230: neighbours move together; band B's correlation 1.000 (case 5's cause) and spread 0.0118 (case 5's cause and the LCG's together) |

The old generator passes every band: the bands test whether numbers are independent, and its numbers mostly are.
"Within chance" is measured too: a mean, a spread or a correlation over 8,192 pixels is itself random. On the CPU, in
float, every band was worked out again over 64 blocks of 64 by 128 pixels, the first block being the image itself. The
image's numbers came out as the GPU's to within 0.0001 (the GPU's are rounded to 8 bits), and the 64 blocks show how far each number strays by
chance, as their mean ± their deviation:

@terminal renders/make.out 74-84

Every number of cases 1 to 3 above lies within two deviations of its blocks' mean (case 3, without the constant,
measured against the old generator's blocks), but one. The old generator's band B correlation 0.018 is 1.6 deviations off (-0.001 ±
0.012), and band A's spread without the constant, 0.2906, 1.5 (0.2886 ± 0.0013). The one beyond two is the old
generator's band D spread, 0.1708 against 0.1666 ± 0.0018: it is its image's own block, the largest of its 64, and one
of `PixelRng`'s 64 blocks reaches it too:

@terminal renders/make.out 6-8

Its faults are the ones Step 1 named: a seed that 4.8% of a 1080p frame repeats and, without the constant, a stuck
pixel. Without PCG's permutation, a plain step from the pixel index gives neighbours numbers a fixed distance apart, and
band D, whose mean is 0.5 only if neighbours are independent, came out 0.5230. With the frame XORed in unhashed, pixel
`i` in frame `f` gets the seed pixel `i ^ f` had in frame 0: over frames 0 to 63, band B's 64 pixels of a row only swap
the same 64 streams among themselves, and each pixel and its neighbour came out correlated 1.000. Case 7 XORs the frame in
unhashed as well, so its band B shows case 5's correlation 1.000; its band B spread, 0.0118, comes from both changes.

## Step 5 · Where the numbers are drawn {background}

Each pixel gets its stream once, from `PixelRng(x, y, width, frame)`; every number its paths need, the jitter, each
bounce's direction, is drawn from that one stream in order. A new frame gets new streams through the frame's hash, as
Lesson 138's running average needs; re-seeding inside the pixel restarts the stream and repeats its numbers, which band C
measured.

## Step 6 · What the framework decides {background}

- **The hash**: `state = input * 747796405 + 2891336453`; `word = ((state >> ((state >> 28) + 4)) ^ state) * 277803737`;
  `(word >> 22) ^ word`. All in 32 bits, wrapping.
- **A draw**: step the state first, then return the permutation of the new state.
- **A float**: `(bits >> 8) * 2^-24`.
- **A pixel's stream**: `PcgHash((y * width + x) ^ PcgHash(frame))`.
- **Repeated seeds**: sorted, each seed equal to the one before counts once; no seeds, or one, have none.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Random.cpp` (new) | the hash; a stream's draws; a pixel's stream and the repeat count | 8 to 10 |

`PathTracing/Random.hpp` is given, with `Rng`. The new file's definitions go inside `namespace FRG::PathTracing`, the
module's namespace; it uses nothing from another module, so it needs no `using namespace` line. Run `TestEngine.bat 139`
(Linux: `./TestEngine.sh 139`) before writing anything. No test passes; 11 wait:

@terminal sim/step-0.txt 3-28

# Part 3 · Build it

## Step 8 · The hash {quick} `uint32_t PcgHash(uint32_t input) noexcept;`

@job
`PcgHash` is PCG's hash: from any 32-bit input, one step of PCG's generator and then its output permutation (Step 2),
returning 32 bits. Every value in it is a `uint32_t`, and every sum and product wraps round at 2^32. It cannot fail. It
goes in the new `Random.cpp`.

@idea
1. **The step: multiply, then add.** The input times 747796405, plus 2891336453, in 32 bits. The multiplier is odd, so
   no two inputs give one result: the step is one-to-one. The added constant is what makes 0 harmless: 0 goes to
   2891336453, where the old hash sent 0 to 0 for ever (Step 1).
2. **The permutation: a shift the state chooses itself.** The state's own top 4 bits, plus 4, say how far to shift it
   right, 4 to 19 places; the shifted state is XORed with the state and the result multiplied by 277803737. This is
   what mixes the high bits into the low ones, which the step alone leaves with short repeats (Step 2). It loses
   nothing: the shift is at least 4, so the top 4 bits come through the XOR untouched, they say how far it shifted, and
   the XOR can be undone; the multiplier is odd, so the multiply can be undone too.
3. **A last mix.** The word XORed with itself shifted right by 22 mixes the high bits down once more. It can be undone
   as well (the top 22 bits come through untouched), so the whole hash stays one-to-one: two different inputs never
   give one output. Step 10 builds a seed per pixel on exactly that.
4. **Bit for bit, in 32 bits.** There is nothing to invent: the numbers are the published ones, and the shaders compute
   the same function, so a CPU test can predict what they draw only if every bit matches. `uint32_t` wraps at 2^32 as
   GLSL's `uint` does.

@figure stream

@plan
1. Make the new file `Random.cpp` in the sources' PathTracing folder, its definitions inside the module's namespace
   (Step 7).
2. `PcgHash`: work out the state, the input times `747796405u` plus `2891336453u`, and keep it in a `uint32_t`, so that
   it wraps at 2^32.
3. Work out the word, also a `uint32_t`: the state's top four bits (the state shifted right by `28u`) plus `4u` is how
   far to shift the state right; XOR that shifted state with the state, and multiply the result by `277803737u`.
4. Return the word XORed with the word shifted right by `22u`.

@rules
the step is the input times 747796405 plus 2891336453 | the published constants. The test "PCG's hash is the published one" expects `PcgHash(0)` to be 129708002 and `PcgHash(1)` 2831084092. Another multiplier is caught (`renders/mutations.out`, "hash: another multiplier"), and so is the step without its added constant ("hash: no increment").
the permutation shifts the state right by its top 4 bits plus 4, XORs, and multiplies by 277803737 | the published permutation, and the reason the hash is one-to-one (station 2). Shifting by `(state >> 27) + 4` in place of `(state >> 28) + 4` is caught ("hash: shift by 27"): it shifts by up to 35, and C++ leaves shifting a 32-bit value by 32 or more undefined; measured with g++, the hash then sends two inputs to one output, and "The hash never sends two inputs to one output" fails (it runs at Step 10, which writes the counting).
then the word XORed with itself shifted right by 22 is returned | the last mix of the published hash. Returning the word without it is caught ("hash: no final shift").
`uint32_t` throughout, every operation wrapping at 2^32 | as GLSL's `uint` does: Step 10's GPU test compares the shader's numbers with yours, bit for bit. Unsigned arithmetic in C++ wraps by definition. With g++, a state declared `auto`, with 2891336453 written without its `u`, is 64 bits wide and does not wrap: caught ("hash: the state in 64 bits (auto, no u)"). That follows the C++ standard's rule for a decimal number without a suffix (`int`, else `long`, else `long long`, the first that holds it). MSVC instead gives 2891336453 a 32-bit unsigned type (Microsoft's page on compiler warning C4146), so there the same line happens to wrap; it was not compiled with MSVC here. Write the `u` either way.
`noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: without it, the code does not build ("hash: noexcept left off (does not build)"). Arithmetic on integers cannot throw.

@checks

@hint
Write every constant with a `u`, and give `state` and `word` the type `uint32_t`, not `auto`. 2891336453 is too big for
an `int`, so without its `u` g++ makes it a 64-bit number, and the sum with it is worked out in 64 bits: an `auto` state
is then 64 bits wide and does not wrap at 2^32. (MSVC, by Microsoft's documentation, makes it a 32-bit unsigned number
instead; not compiled with MSVC here.) Measured with g++ here (`renders/literal.cpp`, its output in
`renders/literal.out`): with `state` and `word` both `auto` and the `u` left off, `PcgHash(0)` came out 2442273762, not
129708002. With only `state` `auto`, `PcgHash(0)` and `PcgHash(1)` still came out right, so a quick check of the two
published values does not show it; three of the lesson's tests do (`renders/mutations.out`).

@pseudo
state = input * 747796405 + 2891336453       (uint32, wrapping)
word  = ((state >> ((state >> 28) + 4)) ^ state) * 277803737
return (word >> 22) ^ word

@mine

@seen

## Step 9 · A stream {quick} `uint32_t NextUint(Rng& rng) noexcept;   float ToUnitFloat(uint32_t bits) noexcept;   float NextFloat(Rng& rng) noexcept;`

@job
A stream, an `Rng`, is one 32-bit state that every draw [[moves]] on. `NextUint` [[moves]] it one step and returns 32 random
bits. `ToUnitFloat` turns 32 bits into a float in [0, 1), never 1. `NextFloat` is the two together: the next random
float of the stream. None of them can fail.

@idea
1. **Step the stream's state, and keep it.** The `Rng` comes by reference, so the step changes the caller's stream: its
   state becomes the state times 747796405 plus 2891336453, the step of `PcgHash` (Step 8). Only this plain step is
   ever stored, so the state is a sequence with no fixed point: from 0 it goes to 2891336453, and on.
2. **Permute the new state on its way out.** The draw is the new state sent through Step 8's permutation, the same
   numbers in the same order; the permuted word is returned and never stored back. Stepping first and then permuting
   is exactly what `PcgHash` (Step 8) does to its input, so the first draw from a state s is `PcgHash` of s, as the
   header promises.
3. **A float keeps 24 bits.** A `float` holds 24 bits exactly. `ToUnitFloat` keeps the top 24 of the 32 and scales them
   by 2^-24: the largest result is 1 - 2^-24, never 1. All 32 bits over 2^32 would round the largest values up to 1.0
   (Step 2), and a sampling routine that takes `log(1 - u)` or picks bin `u * n` fails on it.
4. **`NextFloat` joins the two.** `NextUint` (this step) gives the next 32 bits of the stream; `ToUnitFloat` (this step)
   turns them into the float.

@plan
1. `NextUint`: replace the stream's state with the state times `747796405u` plus `2891336453u`.
2. Permute the new state exactly as `PcgHash` permutes its state (Step 8): shift it right by its top four bits plus
   `4u`, XOR with the state, multiply by `277803737u`, then XOR the word with itself shifted right by `22u`. Return
   that, and do not store it in the state.
3. `ToUnitFloat`: shift the bits right by `8u`, keeping the top 24; turn that into a `float` and multiply it by 2^-24,
   one over `16777216.0f`.
4. `NextFloat`: return `ToUnitFloat` of what `NextUint` draws from the stream.

@rules
`NextUint` [[moves]] the state to the state times 747796405 plus 2891336453, then returns the permutation of the new state | the header's order: the first draw from a state s is `PcgHash(s)`. The test "Zero is not a trap" draws 129708002, 582399676 and 1006035121 from state 0 and expects a state other than 0 after them. Permuting the old state is caught (`renders/mutations.out`, "next: the old state permuted"), and so are returning the state itself ("next: the state itself") and another added constant ("next: another increment").
the permutation is Step 8's, the same numbers in the same order | the shader's `NextUint` is the same function: Step 10's GPU test compares its second and third words with yours. Shifting by the state's top 5 bits in place of its top 4, a shift of up to 35 that C++ leaves undefined for a 32-bit value, is caught ("next: shift by 27").
`ToUnitFloat` is the top 24 bits times 2^-24 | all a float holds exactly; the largest is 1 - 2^-24. The test "A float in [0, 1), never 1" expects 0xFFFFFFFF to give less than 1, and exactly 0.99999994; 0 to give 0; and 0x80000000 one half. All 32 bits over 2^32 is caught ("float: bits over 2^32"), and so are 23 bits ("float: 23 bits") and 24 bits scaled by 2^-23 ("float: scaled by 2^-23").
`NextFloat` is `ToUnitFloat` of `NextUint` of the stream | the header's definition. The test "The numbers are evenly spread" draws a million floats into 64 bins and expects none outside [0, 1), and a chi-square sum over the bins under 110, about 63 being what uniform numbers give: for each bin, its count minus the 15,625 expected, squared, over 15,625, added up over the 64 bins (the test's own formula). A `NextFloat` that hashes the state without [[moving]] the stream on draws one number for ever: caught ("float: NextFloat does not advance the stream").
all three `noexcept`, as the header declares them | as Step 8's: a definition whose exception specification differs from its declaration's does not compile. Arithmetic on integers cannot throw.

@checks

@hint
`Rng` is passed by reference: the step changes the caller's stream. `PcgHash` itself steps first, so `PcgHash` of the
new state would be a step too far; but `PcgHash` of the old state is the same 32 bits as the permutation of the new one,
if you would rather reuse it. `float(bits >> 8)` is exact, the value being below 2^24, and `1.0f / 16777216.0f` is
2^-24, exact too.

@pseudo
NextUint(rng):
    rng.state = rng.state * 747796405 + 2891336453
    word = ((rng.state >> ((rng.state >> 28) + 4)) ^ rng.state)
           * 277803737
    return (word >> 22) ^ word

ToUnitFloat(bits):  return float(bits >> 8) * (1 / 16777216)
NextFloat(rng):     return ToUnitFloat(NextUint(rng))

@mine

@seen

## Step 10 · A pixel's stream {think} `Rng PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) noexcept;   uint64_t CountRepeatedSeeds(std::span<const uint32_t> seeds);`

@job
`PixelRng` gives the stream of one pixel, (`x`, `y`) of an image `width` wide, in one `frame`: an `Rng` whose state no
other pixel of that frame has, and which differs from frame to frame. `CountRepeatedSeeds` counts how many of a list of
seeds equal an earlier one in the list: 0 for no seeds or one, 2 for three equal seeds. It reads the caller's seeds and
leaves them as they were. `PixelRng` cannot fail; `CountRepeatedSeeds` needs memory for a copy.

@idea
1. **A number no other pixel has: its index.** Row `y` times the width, plus `x`, counts the pixels in reading order:
   within one frame no two pixels share it. Everything after this keeps it distinct, so the seeds end up distinct too.
2. **A value for the whole frame, hashed.** `PcgHash` (Step 8) of the frame number gives a 32-bit value that jumps about
   from frame to frame. Each index is XORed with it: XOR with one value is one-to-one, so the indices stay distinct, and
   each pixel gets a new stream each frame. Hashed, the stream a pixel gets in a new frame was, in frame 0, a pixel far away, or
   none in the image; unhashed, frame 1 would only swap neighbours' streams, and Step 4 measured neighbours then
   correlated 1.000.
3. **Hash once more.** `PcgHash` (Step 8) of that XOR is the seed: one-to-one, so still distinct, and the formula the
   shaders use, so the GPU test can predict every bit they draw. The `Rng` holds it as its state.
4. **To count repeats, a sorted copy.** Equal seeds are easy to count once they sit side by side, and sorting puts them
   there: n log n, where comparing every pair would be n squared over 2, 34 million million pairs at 4K. The caller's
   seeds come as a read-only [[view]], a span of `const` elements, which cannot be sorted in place: sort a copy.
5. **Each seed equal to the one before counts once.** Walk the sorted copy from its second seed, comparing each with the
   one before: three equal seeds count 2, the two after the first. With no seeds, or one, the walk never starts, and
   the count is 0.

The first figure is how the bands test the streams; the second is the counting, on seven seeds.

@figure bands

@figure repeats

@plan
1. `PixelRng`: work out the pixel's index, `y` times the width plus `x`, in `uint32_t`.
2. Hash the frame number with `PcgHash`, XOR the index with that, and hash the result with `PcgHash` again.
3. Return an `Rng` whose state is that seed.
4. `CountRepeatedSeeds`: copy the seeds into a `std::vector` of `uint32_t`, and sort the copy with `std::sort`.
5. Start a count of `0u`. For each position from the second to the last, add one to the count when the seed there equals
   the seed just before it.
6. Return the count.

@rules
the state is `PcgHash((y * width + x) ^ PcgHash(frame))` | the header's formula, the one the shaders use, so that a CPU test can predict what they draw. The test "A pixel's stream is the formula the shaders use" expects pixel (3, 2) of a 100-wide image in frame 5, index 203, to be `PcgHash(203 ^ PcgHash(5))`, 2903713529. The GPU test computes it in GLSL for every pixel of a 64 by 64 image in frames 0 to 2, with each stream's first two words, and compares all 36,864 words with your `PixelRng` and `NextUint`. x and y swapped are caught (`renders/mutations.out`, "pixel: x and y swapped").
the index `y * width + x`, worked out in `uint32_t` | it is distinct within a frame, so with `PcgHash` one-to-one no two pixels share a seed: the test "Every pixel of a 4K frame gets its own stream" counts the repeats among 3,840 by 2,160 seeds and expects 0. The old measurement shaders' mix of x and y in its place is caught ("pixel: the old seed's mix as the index").
the frame hashed before the XOR | Step 4: the frame left out, band B stayed at one number's spread, 0.2895; XORed in unhashed, frame `f` gave pixel `i` the stream pixel `i ^ f` had in frame 0, and band B's neighbours came out correlated 1.000. Hashed, frame `f` gives pixel `i` the frame-0 stream of pixel `i ^ PcgHash(f) ^ PcgHash(0)`, and for frames 1 to 4096 that pixel is 6,905 or more away in the index (`renders/make.out` line 73): never one of its eight neighbours in an image up to 6,903 pixels wide (4K is 3,840), where a neighbour is at most the width plus 1 away. The frame unhashed is caught ("pixel: the frame unhashed").
neighbours, frames and draws come out independent | Lesson 136's sigma / sqrt(N) assumes it. The test "Draws, neighbours and frames are independent" measures three correlations over 200,000 numbers each, of consecutive draws of one stream, of neighbouring pixels' first draws, and of one pixel's first draws in frames 0 and 1, and expects each within 0.01 of 0. The formula above, and Step 9's stream, pass it; the frame left out of the seed gives a pixel the same first draw in every frame, and is caught ("pixel: the frame left out").
the outer `PcgHash` too | it is the contract the shaders keep. The formula test's own note says so, and records a measurement made for it: seeding with the index unhashed showed no correlation between neighbours either, PCG's output permutation hiding it; but the numbers differ from the shader's. The mutation run agrees: with the index unhashed, "Draws, neighbours and frames are independent" still passes, and it is caught only by the formula test and the GPU test ("pixel: the index unhashed").
`CountRepeatedSeeds` sorts a copy, then counts each seed equal to the one before it | equal seeds end up side by side. The test "The old seed repeated one pixel in twenty" expects 99,397 for the old seeds at 1080p, 2 for three equal seeds and 0 for one seed. Unsorted is caught ("repeats: not sorted"), and so is comparing with the first seed instead of the one before ("repeats: against the first").
the copy | the caller's seeds stay as they were: the parameter is a read-only [[view]], and a span of `const` elements cannot be sorted in place: sorting the span itself does not build ("repeats: sorted in place (does not build)").
the comparing loop does not run when there are no seeds | the answer is then 0. Starting at element 1 and comparing each element with the one before it is the simple way; any loop that stops before it reads past the end is as right. A loop to `size() - 1` wraps round to 2^64 - 1 when the span is empty, and reads far past the end: the test "No seeds, no repeats" passes no seeds at all, and such a loop is caught ("repeats: to size minus one").
`PixelRng` is `noexcept` and `CountRepeatedSeeds` is not, as the header declares them | as Step 8's: a definition whose exception specification differs from its declaration's does not compile. `PixelRng` is arithmetic on integers, which cannot throw; `CountRepeatedSeeds`'s copy takes memory, which can run out.

@checks A loop to `size() - 1` crashes the run at "No seeds, no repeats" (measured, `renders/mutations.out`); it is the last test of the lesson on purpose, so no other test of this lesson is lost. The GPU test runs a compute shader; without a Vulkan device it is reported as skipped.

@hint
`std::vector<uint32_t>` has a constructor from two iterators, `seeds.begin()` and `seeds.end()`, and `std::sort` sorts
it. Keep the index arithmetic in `uint32_t`, as the shader's `uint` keeps it. `Rng` is a struct of one `state`, so
`Rng{...}` makes one.

@pseudo
PixelRng(x, y, width, frame):
    return Rng{ PcgHash((y * width + x) ^ PcgHash(frame)) }

CountRepeatedSeeds(seeds):
    sorted = a copy of seeds in a std::vector, then sorted
    repeated = 0
    for i from 1, while i < sorted.size():
        if sorted[i] == sorted[i - 1]: repeated += 1
    return repeated

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 139)
TestEngine.bat 139
REM this lesson and every one before it
TestEngine.bat 139 upto
```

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

**Done when** all 11 pass, and `TestEngine.bat 139 upto` passes too. The tenth test runs a compute shader on the GPU. The
last test is last on purpose: a loop to `size() - 1` crashes on an empty span, and a crash ends the run on Linux, so
no test of this lesson is left to lose.

Of 23 small changes to the reference implementation's code for this lesson, 21 were caught by these tests and the other
2 were refused by the compiler (the maintainer's `renders/mutations.py` and `renders/mutations.out`). That file counts
15 tests: this lesson's 11, and TestCraft's 4, linked into the same run. The crash at "No seeds, no repeats" leaves 10 of
15 passing: this lesson's other 10, with TestCraft's 4, run after it, lost.

@box At work
GPU renderers use hashes like PCG's for exactly this, a stream a pixel from a seed made of the pixel and the frame, because
they are cheap and need no memory per pixel. Where the noise itself matters more than the speed, the next step is not a
better random number but numbers spread more evenly than random ones: Lesson 144's low-discrepancy sequences.
@end

# Where this shows up next

- [Lesson 140](lesson:140) is next event estimation.
