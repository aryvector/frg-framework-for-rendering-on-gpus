lesson: 49
title: Formats and their rules
emoji: 🔢
kind: Engine
time: about two hours: ten minutes of warm-up, forty minutes for Steps 1 to 8 (what a texel's bytes mean, measured on the course's GPU), then five build steps. Step 8 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 48, about ten minutes. A colleague fills a 3D image of fog a slice at a time, and all of it lands
in one slice: before you open a hint, say how many layers a 3D image has.

@fixit 48a

# Before you start

@outcome
What the bytes of a texel mean, in any format: where each component sits, what a normalized number is, how the small
floats are made. Measured on the course's GPU: how it rounds a float into bytes when it clears an image, and what a
shader reads from bytes the CPU wrote. Your FRG gains `Formats.hpp`'s nine functions, which read and write one texel of
122 of the 215 formats the given table describes. 11 tests; 3 need a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty minutes for Steps 1 to 8 (what a texel's bytes mean, measured
on the course's GPU), then five build steps. Step 8 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A format names its bytes {background}

**What it is for.** An image is a grid of texels, and its format says what one texel's bytes hold (Lesson 26). A test
that reads an image back gets bytes; to check them it must know what they mean. A texture uploaded from the CPU is
bytes too, written by the same rules.

**Where it sits.** `VK_FORMAT_R8G8B8A8_UNORM` is a sentence: four components, red, green, blue and alpha, 8 bits each,
each an unsigned normalized number (Step 3). The Vulkan registry, `vk.xml`, says the same of every format in a form a
program can read. The framework's `FormatTable.hpp` is made from it and given: each format's bytes, its packing and its
components, as a `FormatInfo`. A few of them:

@terminal renders/make.out 1-13

**One format, by numbers.** `B10G11R11_UFLOAT_PACK32`: 4 bytes, one 32-bit word ("packed 32"), three components of 10,
11 and 11 bits, each a small unsigned float (Step 4).

A {{texel block|texel-block|texel block,texel blocks|The bytes one texel takes in an uncompressed format, or one block of texels in a compressed one: 4 bytes for R8G8B8A8, 8 bytes for a 4 by 4 block of BC1.}}
is the specification's name for one texel's bytes, or a compressed block's ([Lesson 51](lesson:51)). Every quotation on
this page is from the Vulkan specification, version 1.4.357, the version of the SDK installed here.

## Step 2 · Where each component sits {background}

**What it is for.** B8G8R8A8 and R8G8B8A8 hold the same four numbers in different places. Read one as the other, and
red and blue swap.

**Where it sits.** Two rules place the components. Not packed: "the first component specified in the name of the
format is in the lowest memory addresses and the last component specified is in the highest memory addresses". Packed,
a name ending in `_PACKnn`: "the first component specified in the name of the format is in the most-significant bits
and the last component specified is in the least-significant bits of the underlying type".

@figure layout

**Two formats, by numbers.** B8G8R8A8's byte 0 is blue. A2B10G10R10's red is its last component, so it is in the
lowest bits: "a 10-bit R component in bits 0..9". A packed word, and a component of more than one byte, is stored "by
the host endianness", the CPU's own byte order. The x86-64 CPU here is little-endian: the lowest byte of a number comes
first in memory, so the word 0xFF123456 is stored as the bytes 56 34 12 FF (Step 11's trace reads them back). An X in a
name is unused bits, where the name puts it. X8_D24's X comes first, so its depth is the low 24 bits of 32. R10X6's X
comes last, so its red is the top 10 bits of 16.

## Step 3 · Normalized numbers {background}

**What it is for.** A colour component runs from 0 to 1, a direction's from -1 to 1. Eight bits cannot hold a fraction,
so a format stores an integer and reads it as a fraction of its largest value.

**Where it sits.** A {{normalized number|normalized-number|normalized number,normalized numbers,UNORM,SNORM|An integer read as a fraction of its largest value: UNORM c of b bits is c / (2^b - 1), from 0 to 1; SNORM is max(c / (2^(b-1) - 1), -1), from -1 to 1.}}
is such an integer. UNORM (unsigned) c of b bits reads as c / (2^b - 1). SNORM (signed) reads as max(c / (2^(b-1) - 1),
-1.0):

@figure normalized

**One number, by numbers.** The conversions of this lesson, at their edges:

@terminal renders/make.out 14-16

An 8-bit SNORM is a signed integer, -128 to 127: one more number below 0 than above it. The code -128 is past -1,
and "implementations must clamp it to -1.0", so -128 and -127 both read -1. The other way, a float to UNORM bytes, is
convertFloatToUint(f × (2^b - 1), b), which "returns one of the two unsigned binary integer values with exactly b bits
which are closest to the floating-point value r". "Implementations should round to nearest": should, not must. So a
GPU may take the other of the two nearest, and a test of the bytes a GPU wrote allows one step (Step 5).

## Step 4 · Small floats {background}

**What it is for.** HDR (high dynamic range) colour holds light brighter than a screen's white, so it runs past 1 and
needs a float; a 32-bit float per component is a lot of memory. A small float keeps a float's shape in fewer bits.

**Where it sits.** A float is a number in binary scientific notation: 5 is 101 in binary, 1.01 × 2^2. Its *exponent*
is the power of two, the 2 of 2^2. Its *mantissa* is the binary digits after the point, the 01 of 1.01.
`R16_SFLOAT` is a half float: a sign bit, 5 bits of exponent, 10 of mantissa. `B10G11R11_UFLOAT_PACK32` fits three
floats in 32 bits by dropping the sign: 11 bits each for red and green (6 of mantissa), 10 for blue (5). All three
keep 5 exponent bits, stored biased by 15: the stored field is the power of two plus 15.

@figure floats

**One number, by numbers.**

@terminal renders/make.out 17-18

0x3C00 is the bits 0 01111 0000000000: sign 0, exponent field 15, so the power 15 - 15 = 0, and mantissa 0. A
*normal* number's mantissa is stored without its leading 1, which is always there: reading puts that "hidden 1" back,
so 10 stored bits give 1.mantissa, and 0x3C00 is 1.0 × 2^0, 1.

Two exponent fields are kept for other numbers. Field 0 has no hidden 1: the number is 0.mantissa × 2^-14, a
*denormal*. 0x0001, mantissa 1 (2^-10 after the point), is 2^-10 × 2^-14 = 2^-24, the smallest. Denormals fill the gap
below the smallest normal number, 2^-14 (0x0400), in even steps of 2^-24. Field 31, all ones, with mantissa 0 is
*infinity*: 0x7C00. Field 31 with any other mantissa is a *NaN*, "not a number", what 0 / 0 gives: 0x7E00. The
largest finite half float is 65504, 0x7BFF; the next would be 65536. A half float holds about three decimal digits:
0.1 reads back as 0.09997559.

## Step 5 · Measured: what the GPU writes {background}

**What it is for.** A test that compares the GPU's bytes with the CPU's needs to know how far apart a correct GPU can
be.

**Where it sits.** `vkCmdClearColorImage` sets every texel of an image to one colour, given as floats for a format that
is not an integer one ([Lesson 102](lesson:102) fills an app's target with it). The GPU converts the floats into the
image's bytes. Every measured run here is on the course's GPU, lavapipe from Mesa, `llvmpipe (LLVM 21.1.7, 256
bits)`, on Windows 11; no hardware GPU was measured.

**2000 floats, by numbers.** A 1 by 1 image cleared to 2000 random floats, one after another, each copied out and
compared with this lesson's conversions. The floats run from 0 to 1 for UNORM and from -1 to 1 for SNORM. For the half
float, a coin toss picks 0 to 1 or -70000 to 70000 for each, so some lie past the largest half float. The counts
are this one draw's (`std::mt19937`, seed 49, in `renders/measure49.cpp`):

@terminal renders/make.out 19-33

For R8_UNORM and R8_SNORM the GPU and `FloatToUnorm` or `FloatToSnorm` (Step 9) agree on every one; for R16_UNORM on
{os|all but 1, a step apart|all but 3, each a step apart}. For both UNORM formats one rule gives every byte the GPU wrote: the product worked in `float`,
then rounded to the nearest, a tie to the even number. This lesson's rule works in `double` and rounds a half up. Both
are allowed. At the floats nearest each half step of R8_UNORM, the `float` product is exactly k + 0.5, a tie, and the
two rules take different sides: they agree on 128 of the 255.

The half floats differ in 1040 of 2000, by one step, the GPU's nearer 0 every time. That is allowed: "The rounding mode
is not defined". 67 of them are 65520 or more from 0, where `FloatToSmallFloat` (Step 10) gives infinity and the GPU
kept 65504. That is also allowed: "Finite values whose magnitude is larger than that of any representable finite value
may be rounded either to the closest representable finite value or to the appropriately signed infinity". So a check
of a GPU's bytes allows one step for each normalized and floating-point component. The tests also allow one step of
the code for SRGB (Step 6 says why) and none for an integer. No run above clears those. The tests' GPU clear test
(Step 14) clears `R8G8B8A8_SRGB` and four integer formats with these allowances, and passes on this GPU
(`renders/mutations.out`, its first line).

## Step 6 · Measured: what a shader reads {background}

**What it is for.** The other direction: bytes the CPU wrote, read by a shader as numbers.

**Where it sits.** A compute shader reads one texel with `texelFetch`, which takes integer texel coordinates and uses
no filter (Lesson 27), and writes what it read into a buffer.

**256 bytes, by numbers.**

@terminal renders/make.out 34-38

A missing component reads as 0, and a missing alpha as 1. Of R8_UNORM's 256 numbers, 130 read as exactly the float
`UnormToFloat` (Step 9) gives, and the rest at most 0.00000006 away, about one step of a float near 1. The
specification gives no precision for that conversion. For floating-point computation outside shaders it asks that
"individual results of floating-point operations are accurate to about 1 part in 10^5", and the tests take that bound
for what a shader reads. The sRGB curve is looser on this GPU: its red reads at most 0.0012 from the exact curve, 0.35
of the step to the nearer neighbouring code. So for SRGB a check allows one step of the code.

## Step 7 · Depth, stencil, and what this lesson leaves out {background}

**What it is for.** A test of a depth test reads a depth image back. And some formats have no texel this lesson can
read: the functions refuse them, with the reason.

**Where it sits.** An image is used through an *aspect*: colour, depth or stencil (Lesson 26, Step 5). A copy of a
depth image to a buffer [[moves]] one aspect at a time: "data in the buffer is assumed to be laid out as separate planes
rather than interleaved". Each aspect is copied in a format of its own, by the specification's "Depth/Stencil Aspect
Copy" table. `D16_UNORM` is two bytes, `D32_SFLOAT` four. A 24-bit depth is copied as `X8_D24_UNORM_PACK32`: four
bytes, the depth in the low 24 bits.

**One depth, by numbers.** A D24 image cleared to 0.25 and copied out:

@terminal renders/make.out 39-41

0.25 × (2^24 - 1) is 4194303.75; the GPU stored 0x400000, 4194304, the nearest. `D24_UNORM_S8_UINT` holds depth and
stencil together, so a copy never gives one texel of both: by the same table its stencil is copied as `S8_UINT`, one
byte, and its depth as `X8_D24_UNORM_PACK32`.

So the lesson's functions refuse six kinds of format, each with its reason:

| Refused | Why |
|---|---|
| depth and stencil together | a copy gives one aspect at a time; the refusal names each aspect's copy format |
| compressed, such as `BC1_RGB_UNORM_BLOCK` | decoded a block at a time ([Lesson 51](lesson:51)) |
| `E5B9G9R9_UFLOAT_PACK32` | its three components share one exponent |
| `R16G16_S10_5_NV` | fixed point: "the next 10 bits specify the integer value, and the last 5 bits represent the fractional value" |
| `R10X6_UNORM_PACK16` and its kin | the table does not say where their unused bits sit |
| 64-bit integers, such as `R64_UINT` | a `double` cannot hold every one exactly |

The table calls `R16G16_S10_5_NV`'s components SINT (Going deeper says why), so read as an integer its 1.0, stored as
32, would read 32. The YCbCr formats with chroma subsampling or planes are not in the table.

*SRGB* is UNORM bytes holding the sRGB encoding of light ([Lesson 46](lesson:46), Step 1: half the light is stored as
188 of 255). Decoded, its R, G and B are light; its alpha is never encoded.

# Part 2 · Where the code goes

## Step 8 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/Formats.cpp` (new) | the nine functions of `Formats.hpp` | 9 to 13 |

`Formats.hpp` is given, with `TexelValue`. So is `FormatTable.hpp`, with `FormatInfo`, `FormatComponent`,
`NumericFormat` (what a component's bits mean, one of nine kinds: `Unorm`, `Snorm`, `Uscaled`, `Sscaled`, `Uint`,
`Sint`, `Ufloat`, `Sfloat` and `Srgb`; Step 12 says what each holds), `FindFormat` and
`AllFormats`. Both are in `namespace FRG::Formats`. The new file starts as `frg/src/README.md` shows: the module's
`Pch.hpp`, the file's own header and the headers it uses, a `using namespace` line for `FRG::Core` (for `Result`,
`Error` and `NameOf`), then its definitions inside `namespace FRG::Formats`.

Run `TestEngine.bat 49` from the `frg` folder before writing anything. All 11 tests wait (the first two shown):

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 29-45

# Part 3 · Build it

## Step 9 · Normalized numbers {quick sim=9} `float UnormToFloat(uint32_t value, uint32_t bits) noexcept;   uint32_t FloatToUnorm(float value, uint32_t bits) noexcept;   float SnormToFloat(int32_t value, uint32_t bits) noexcept;   int32_t FloatToSnorm(float value, uint32_t bits) noexcept;`

Step 3's conversions, both ways, for a normalized number of `bits` bits:

```
float a = UnormToFloat(128u, 8u);              // a: 0.501960814, 128 / 255
float b = UnormToFloat(65535u, 16u);           // b: 1, the largest of 16 bits
uint32_t c = FloatToUnorm(0.5f, 8u);           // c: 128: 0.5 x 255 is 127.5, a half rounded up
uint32_t d = FloatToUnorm(2.0f, 8u);           // d: 255: 2.0 is clamped to 1 first
float e = SnormToFloat(-128, 8u);              // e: -1, as for -127
int32_t f = FloatToSnorm(-1.0f, 8u);           // f: -127, never -128
int32_t g = FloatToSnorm(-0.5f, 8u);           // g: -64: -63.5, a half away from 0
uint32_t h = FloatToUnorm(std::nanf(""), 8u);  // h: 0: a NaN is written as 0
```

**The contract.** Reading divides by the largest number, 2^bits - 1 (SNORM: 2^(bits-1) - 1, and no less than -1).
Writing clamps, multiplies by that largest number and rounds to the nearest, a half up (SNORM: away from 0); a NaN is 0.

Further cases:

| Call | Result |
|---|---|
| `UnormToFloat(3u, 2u)` | 1: 3 is the largest of 2 bits |
| `UnormToFloat(4294967295u, 32u)` | 1: 2^32 - 1, worked out in 64 bits |
| `FloatToUnorm(-0.25f, 8u)`, `FloatToUnorm(1.0f, 10u)` | 0 (clamped), 1023 |
| `SnormToFloat(-32768, 16u)`, `SnormToFloat(127, 8u)` | -1, 1 |
| `FloatToSnorm(-2.0f, 8u)`, `FloatToSnorm(0.5f, 8u)`, `FloatToSnorm(std::nanf(""), 8u)` | -127 (clamped), 64, 0 |
| every 8- and 10-bit UNORM c, and every 8-bit SNORM c from -127 to 127 | written back from its float, it is c again |

@byhand
Q: A version of `UnormToFloat` that divides by 2^bits. What is `UnormToFloat(255u, 8u)`?
A: 0.99609375, 255 / 256: the largest number no longer reads as 1.
Q: A version of `FloatToUnorm` that converts the product to `uint32_t` without rounding. What is `c` in the trace?
A: 127: the conversion cuts 127.5 down.
Q: A version of `FloatToSnorm` that multiplies by 2^(bits-1). What are `f`, and `FloatToSnorm(1.0f, 8u)`?
A: -128, the code that also reads -1; and 128, which is not an 8-bit SNORM at all.
Q: A version of `SnormToFloat` without the "no less than -1". What is `e`?
A: -1.00787, -128 / 127: a read past -1.

**Also required.** Without the NaN checks, the NaN reaches a conversion to an integer, which C++ leaves undefined.
Built as `TestEngine.bat` builds (MSVC 19.51), `FloatToSnorm` then gives -2147483648, and the SNORM test fails;
`FloatToUnorm` gives 0 anyway, so its check is checked only by reading it (`renders/mutations.out`).

**Write** the four functions (Step 8 says where).

@details Need a reminder? std::clamp, std::floor, std::isnan, and a shift's width
`std::clamp(v, lo, hi)` is `v` held between `lo` and `hi`; all three must be of one type, so `std::clamp(x, 0.0, 1.0)`
wants a `double` `x`. `std::floor(x)` is the largest whole number not above `x`. `std::isnan(x)` is true for a NaN, and
`std::nanf("")` makes one. A shift must be by less than its type's width: `1u << 32` is undefined, `1u` being 32 bits.
@end

@nudge
2^32 - 1 is not a `float`. Which type holds it exactly, and which type must the 1 be that you shift?

@nudge
"A half away from 0" for a negative product: how can the rounding of a positive number serve both signs?

@mine

@seen Two: the UNORM test and the SNORM test, with every 8- and 10-bit number written back from its float.

## Step 10 · Small floats {think sim=10} `float SmallFloatToFloat(uint32_t bits, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;   uint32_t FloatToSmallFloat(float value, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;`

Step 4's small floats, both ways. The widths are arguments: half floats are (5, 10, true), B10G11R11's 11-bit floats
(5, 6, false) and its 10-bit ones (5, 5, false). The sign bit, when there is one, sits above the exponent, which sits
above the mantissa.

```
float one = SmallFloatToFloat(0x3C00u, 5u, 10u, true);       // one: 1: exponent 15, the bias, and mantissa 0
float tiny = SmallFloatToFloat(0x0001u, 5u, 10u, true);      // tiny: 2^-24, about 5.96e-08: a denormal
uint32_t tenth = FloatToSmallFloat(0.1f, 5u, 10u, true);     // tenth: 0x2E66, which reads back as 0.09997559
uint32_t top = FloatToSmallFloat(65519.0f, 5u, 10u, true);   // top: 0x7BFF, 65504, the largest finite half float
uint32_t over = FloatToSmallFloat(65520.0f, 5u, 10u, true);  // over: 0x7C00, infinity: a tie, gone to the even 65536
uint32_t below = FloatToSmallFloat(-1.0f, 5u, 6u, false);    // below: 0: an 11-bit float has no sign
```

**The bias.** With e exponent bits, the bias is 2^(e-1) - 1: 15 for all three formats. A normal number is
(1 + mantissa / 2^m) × 2^(field - bias); field 0 is a denormal, mantissa / 2^m × 2^(1 - bias).

**Rounding, and the carry.** A mantissa rounds to the nearest of its 2^m steps, a tie to the even one, IEEE's default
rule. 65520 is 1.11111111111 in binary times 2^15: its mantissa is 1023.5 steps, a tie, and the even neighbour is 1024,
which does not fit in 10 bits. 1024 steps is the whole of the next 1, so the number carries into the exponent: it is
1.0 × 2^16. Here that power is past the largest finite number, so the answer is infinity.

**The contract.** Reading follows Step 4: denormal, normal, infinity or NaN by the exponent field, then the sign.
Writing rounds to the nearest, a tie to even; too large is infinity, too small a denormal or 0, NaN stays NaN; without a
sign, a negative value (and -0) is 0.

Further cases, half floats (5, 10, true) unless named:

| Call | Result |
|---|---|
| reading 0xC000, 0x7BFF, 0x0400 | -2, 65504, 2^-14 (the smallest normal) |
| reading 0x7C00, 0x7E00, 0x8000 | infinity, NaN, -0 (its sign kept) |
| reading 0x3C0 and 0x7BF as (5, 6, false); 0x1E0 and 0x3DF as (5, 5, false) | 1 and 65024; 1 and 64512 |
| writing 2^-25, 3 × 2^-25 | 0x0000, 0x0002: each a tie, gone to the even step |
| writing 2^-14 - 2^-25 | 0x0400: rounded up to the smallest normal |
| writing 1 + 2^-11, 1 + 3 × 2^-11 | 0x3C00, 0x3C02: ties, to the even mantissa |
| writing infinity, -infinity, -0, -2 | 0x7C00, 0xFC00, 0x8000, 0xC000 |
| writing a NaN | bits that read back as a NaN |
| writing 1e9 as (5, 5, false) | 0x3E0, its infinity |
| every half float and every 11-bit float but the NaNs | written back from its float, it is its own bits again |

@byhand
Q: A version whose bias is 2^(e-1), 16. What does `one` read?
A: 0.5: every number reads half its value.
Q: A version that reads an exponent field of 0 with the hidden 1. What is `tiny`?
A: (1 + 2^-10) × 2^-14, about 6.11e-05, not 2^-24.
Q: A version that cuts the mantissa at 2^m - 1, so nothing carries. What is `over`?
A: 0x7BFF, 65504: the tie never reaches infinity.
Q: A version that rounds the mantissa down with `std::floor`. What is 1 + 3 × 2^-11 written?
A: 0x3C01, where the even neighbour is 0x3C02.
Q: A version that sets the sign bit when `value < 0.0f`. What is -0 written?
A: 0x0000: -0 is not below 0, so its sign is lost.

**Write** `SmallFloatToFloat` and `FloatToSmallFloat`.

@details Need a reminder? std::frexp, std::ldexp, std::nearbyint, std::signbit
`std::frexp(a, &p)` gives a fraction in [0.5, 1) and sets `p` so that `a` is the fraction × 2^p. `std::ldexp(x, n)` is
`x` × 2^n. `std::nearbyint(x)` rounds to the nearest whole number, a tie to the even one, unless the program changes
the rounding mode. `std::signbit(x)` is true for -0 and a negative NaN, which `x < 0` is not.
@end

@nudge
What do half floats and the 11- and 10-bit floats have in common, and which two numbers does every case need first?

@nudge
`std::frexp` gives 65520 as 0.999755859375 × 2^16. Which exponent field is that, and how many steps of 2^-10 is its
mantissa?

@nudge
After the carry, which exponent fields mean the value was too large? Below 2^-14, how many steps of 2^-24 is the
value?

@mine

@seen Four: the small floats read and written; every half float and every 11-bit float but the NaNs comes back as its
own bits.

## Step 11 · The components of a texel {quick sim=11} `std::array<uint64_t, 4> ExtractComponents(const FormatInfo& format, std::span<const std::byte> texel) noexcept;`

`ExtractComponents` takes one texel's bytes apart by Step 2's rules, and gives each component's raw bits, in the order
of the format's name. What the bits mean is Step 12's. `FindFormat` (given) gives a pointer to a format's
`FormatInfo`, or null when the table lacks the format; the `*` in front of it reads the `FormatInfo` it points to. Its
`packedBits` is the word's width (0 when not packed), `componentCount` how many of its four `components` are used, each
with its `bits`, and `blockBytes` the bytes of one texel:

```
const std::byte bgra[4] = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
std::array<uint64_t, 4> c = ExtractComponents(*FindFormat(VK_FORMAT_B8G8R8A8_UNORM), bgra);
    // c: 1, 2, 3, 4: B, G, R, A, in the name's order
const std::byte word[4] = {std::byte{0x56}, std::byte{0x34}, std::byte{0x12}, std::byte{0xFF}};   // 0xFF123456, low byte first
std::array<uint64_t, 4> d = ExtractComponents(*FindFormat(VK_FORMAT_X8_D24_UNORM_PACK32), word);
    // d: 0x123456, 0, 0, 0: the depth is the low 24 bits; the X byte, 0xFF, is not read
```

@figure extract_walk

**The contract.** Packed: the first `packedBits / 8` bytes, little-endian, are the word; the last component is its
lowest bits. Not packed: each component's own `bits / 8` bytes, little-endian, one after another in name order.

Further cases:

| Format | Bytes or word | Result |
|---|---|---|
| `R8G8B8A8_UNORM` | bytes 1 2 3 4 | 1, 2, 3, 4 |
| `A2B10G10R10_UNORM_PACK32` | the word 0xC0100BE8: A 3, B 1, G 2, R 1000 | 3, 1, 2, 1000 |
| `R5G6B5_UNORM_PACK16` | the word 0xF8A7: R 31, G 5, B 7 | 31, 5, 7, 0 |
| `R16G16_UINT` | bytes 34 12 78 56 | 0x1234, 0x5678, 0, 0 |
| `R32_UINT` | bytes FF FF FF FF | 0xFFFFFFFF |
| `BC1_RGB_UNORM_BLOCK`, or `B8G8R8A8_UNORM` given only 3 bytes | anything | 0, 0, 0, 0: nothing is read |

@byhand
Q: A version that reads a packed word from its first component, in the low bits, up. The A2B10G10R10 row?
A: 0, 762, 256, 768: every component cut from the wrong bits.
Q: A version that reads each number's bytes big-endian, the first byte highest. The R16G16_UINT row?
A: 0x3412, 0x7856.
Q: A version that does not move on past each component's bytes. The same row?
A: 0x1234 twice.

**Also required.** The last row's zeros, which no test asks for: `DecodeTexel` refuses both cases before it calls this
function. A version without that check passes every test (`renders/mutations.out`): checked only by reading it.

**Write** `ExtractComponents`.

@details Need a reminder? std::byte and std::span
A `std::byte` is a byte that is not a number; `std::to_integer<uint8_t>(b)` gives its value. A
`std::span<const std::byte>` [[views]] bytes something else owns: an array turns into one by itself, and `texel[i]` and
`texel.size()` read it.
@end

@nudge
What is the largest component, in bits, and what does a mask of that many ones need that `(1 << bits) - 1` cannot give?

@mine

@seen Five: the new test reads seven formats, from B8G8R8A8's bytes in name order to X8_D24's low 24 bits.

## Step 12 · A texel, decoded {think sim=12} `Result<TexelValue> DecodeTexel(VkFormat format, std::span<const std::byte> texel);`

`DecodeTexel` turns one texel's bytes into a `TexelValue`: four `double`s, `rgba`, in R, G, B, A order whatever the
format's own order, as a shader reads them (Step 6). A `Result` holds either the value or an `Error` with a code and a
detail ([Lesson 10](lesson:10)): `t->rgba` reads the value, `t.GetError()` the error.

```
const std::byte blue[4] = {std::byte{255}, std::byte{0}, std::byte{0}, std::byte{255}};
Result<TexelValue> t = DecodeTexel(VK_FORMAT_B8G8R8A8_UNORM, blue);   // t->rgba: 0, 0, 1, 1: the first byte is blue
const std::byte grey[1] = {std::byte{51}};
Result<TexelValue> r = DecodeTexel(VK_FORMAT_R8_UNORM, grey);         // r->rgba: 0.2, 0, 0, 1: no G or B, alpha 1
const std::byte half[2] = {std::byte{0x00}, std::byte{0x3C}};
Result<TexelValue> h = DecodeTexel(VK_FORMAT_R16_SFLOAT, half);       // h->rgba: 1, 0, 0, 1: the bits 0x3C00
Result<TexelValue> s = DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, blue);
    // s: NotSupported, "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: a copy moves one aspect at a time
    // (depth as VK_FORMAT_X8_D24_UNORM_PACK32, stencil as VK_FORMAT_S8_UINT)"
```

Step 11 gives the raw bits; each component's `NumericFormat` says what they mean: Step 3's and Step 4's rules, worked
in `double`, and Lesson 46's curve. Three more ideas.

**Scaled numbers.** USCALED and SSCALED bits are whole numbers read as that number in floating point, not as a
fraction: `R8_USCALED`'s byte 200 reads 200.0, where `R8_UNORM`'s reads 200 / 255.

**Sign extension.** SNORM, SSCALED and SINT bits are signed integers of their own width, their top bit the sign:
0xFF of 8 bits is -1. Held in a `uint64_t`, the bits above them are 0, and 0xFF reads 255. *Sign extension* copies the
sign bit into every bit above it: 0xFF of 8 bits becomes 64 ones, which as an `int64_t` is -1. 0x7F stays 127.

**The slot of a name.** Each number goes to `rgba` by its component's name letter, never its position: R, G, B, A to
0, 1, 2, 3, and depth (D) and stencil (S) to 0, one aspect at a time. A component the format lacks keeps `TexelValue`'s
default: 0, and 1 for alpha.

**The contract.** One texel of `blockBytes` bytes, decoded by kind into the slot of each component's name, worked in
`double`. Step 7's six kinds and formats the table lacks are `NotSupported`, naming the format and why; bytes that are
not one texel are `InvalidArgument`.

Further cases, every kind:

| Format | Bytes or word | `rgba` |
|---|---|---|
| `R8G8B8A8_SRGB` | 188 188 188 128 | 0.5029, 0.5029, 0.5029 (light), 128 / 255 (alpha, not decoded) |
| `R8_SNORM` | 0x81, 0x80, 0x7F | -1, -1, 1 |
| `R16_SINT`, `R8_SSCALED` | FF FF; FE | -1; -2 |
| `R8_USCALED` | 200 | 200 |
| `R32_UINT` | FF FF FF FF | 4294967295 |
| `R32_SFLOAT` | the bytes of `0.1f` | `double(0.1f)`, 0.100000001490116... |
| `B10G11R11_UFLOAT_PACK32` | the word 0x781E03C0: three 1.0s | 1, 1, 1, 1 |
| `D16_UNORM`; `X8_D24_UNORM_PACK32`; `S8_UINT` | FF FF; the word 0xFF000000; 200 | 1; 0 (the X byte is not depth); 200, each in `rgba[0]` |
| `R64_SFLOAT` | eight 0s | 0, 0, 0, 1: a 64-bit float is covered |

The refusals, each `NotSupported`, with the answer's detail for each. The tests read only the code, that the detail
names the format, and the X8_D24 name in `D24_UNORM_S8_UINT`'s; the rest of each detail is yours to word, checked only
by reading it.

| Format | Detail |
|---|---|
| `BC1_RGB_UNORM_BLOCK` | `VK_FORMAT_BC1_RGB_UNORM_BLOCK is compressed: it is decoded a block at a time, not a texel (Lesson 51)` |
| `E5B9G9R9_UFLOAT_PACK32` | `VK_FORMAT_E5B9G9R9_UFLOAT_PACK32 shares one exponent between its components, which this does not decode` |
| `R16G16_S10_5_NV` | `VK_FORMAT_R16G16_S10_5_NV is fixed point, its last 5 bits a fraction, which this does not decode` |
| `R10X6_UNORM_PACK16` | `VK_FORMAT_R10X6_UNORM_PACK16 pads its components with unused bits, whose place the format table does not hold (a YCbCr format), which this does not decode` |
| `R64_UINT` | `VK_FORMAT_R64_UINT has 64-bit integers, and a double cannot hold every one exactly` |
| `D32_SFLOAT_S8_UINT` | `VK_FORMAT_D32_SFLOAT_S8_UINT holds depth and stencil: a copy moves one aspect at a time (depth as VK_FORMAT_D32_SFLOAT, stencil as VK_FORMAT_S8_UINT)` |
| `UNDEFINED`, `G8_B8R8_2PLANE_420_UNORM` (not in the table) | `the format table has no VK_FORMAT_UNDEFINED`, `the format table has no VK_FORMAT_G8_B8R8_2PLANE_420_UNORM` |

A 16-bit depth is copied as `VK_FORMAT_D16_UNORM`, which a `D16_UNORM_S8_UINT` refusal names. `R8G8B8A8_UNORM` given 3
bytes, or 5, is `InvalidArgument`: `VK_FORMAT_R8G8B8A8_UNORM has 4 bytes a texel, not 3` (`5`). Names come
from `FormatInfo::name`, or, for a format the table lacks, from `NameOf` (`Core/VkNames.hpp`, given), the name of any
`VkFormat`.

@byhand
Q: A version whose loop runs over all four entries of `components`, not `componentCount`. What is `r`?
A: `rgba[0]` is a NaN. The three unused entries are UNORM components of 0 bits, whose largest number is 0, so 0 / 0.
Their name, 0, is not G, B or A, so each lands in slot 0, over the 0.2 (`renders/worked.out`).
Q: A version that decodes UNORM through Step 9's `UnormToFloat`. What is `r->rgba[0]`?
A: 0.20000000298023224, `float(0.2)` made a `double`: not 0.2, and the test compares exactly.
Q: A version without sign extension. `R16_SINT`'s FF FF?
A: 65535.
Q: A version that does not refuse `R16G16_S10_5_NV`. The bytes 20 00 20 00, two 1.0s in its fixed point?
A: 32, 32, 0, 1: the table's SINT reads 1.0 as 32.
Q: A version that takes any X in the name for padding. `X8_D24_UNORM_PACK32`?
A: Refused as `NotSupported`, though its depth decodes; the decoding and depth tests fail (`renders/mutations.out`).
Q: A version that places each number by its position. What is `t`?
A: 1, 0, 0, 1: blue read as red.

**Write** `DecodeTexel`.

@details Need a reminder? std::optional, std::bit_cast, and an arithmetic shift
`std::optional<Error>` holds an `Error` or nothing; `if (auto e = f())` tests it, and `*e` is the error.
`std::bit_cast<float>(uint32_t{...})` reads the same 32 bits as a `float`. Since C++20, `>>` on a negative `int64_t`
copies the sign bit into the bits it frees.
@end

@nudge
Step 13 refuses exactly the same formats. Where can the checks live so that both functions use them, and what should
they give for a format that is covered?

@nudge
What in `R10X6_UNORM_PACK16`'s name tells it from `X8_D24_UNORM_PACK32`'s?

@nudge
A component of `bits` bits sits in the low bits of a `uint64_t`. Which two shifts put its sign bit at bit 63 and bring
it back, copying it as they go?

@mine

@seen Seven: every kind of component decoded into the slot of its name, and each depth format the GPU can use read back
(the test needs one at least). The refusals' test waits for Step 13: it asks `EncodeTexel` to refuse too.

## Step 13 · A texel, encoded {quick sim=13} `Result<std::vector<std::byte>> EncodeTexel(VkFormat format, const TexelValue& value);`

`EncodeTexel` is `DecodeTexel` backwards: it makes one texel's bytes from a `TexelValue`. Its `Result` holds the bytes,
and `*b` reads them, as `t->rgba` read a value in Step 12. Lesson 50's warm-up clears an image to this red:

```
TexelValue red;                                   // red.rgba: 0, 0, 0, 1
red.rgba = {1.0, 0.1, 0.05, 1.0};                 // the red of a warning light
Result<std::vector<std::byte>> b = EncodeTexel(VK_FORMAT_B8G8R8A8_UNORM, red);   // *b: 13 26 255 255: blue first
TexelValue big;
big.rgba[0] = 300.0;                              // big.rgba: 300, 0, 0, 1
Result<std::vector<std::byte>> u = EncodeTexel(VK_FORMAT_R8_UINT, big);   // *u: 255: clamped, not wrapped round to 44
Result<std::vector<std::byte>> s = EncodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, big);   // s: the error DecodeTexel gives
```

**The contract.** The same refusals as Step 12. Each component is taken from the slot of its name and converted back:

- normalized as Step 9 writes them (SRGB's R, G and B through Lesson 46's curve first, its alpha not);
- integers rounded to the nearest whole number and clamped to their range;
- small floats as Step 10 writes them;
- a 32-bit float as the value made a `float`, a 64-bit one as the `double`.

Then each is put where Step 11 reads it, in `blockBytes` bytes that start as zeros.

Further cases:

| Format | `rgba` | Bytes |
|---|---|---|
| `R8_SINT`; `R8_UINT` | -300; -5 | 0x80 (-128); 0 |
| `R8_UNORM` | 0.5 | 128 |
| `R8_SNORM` | -1 | 0x81 (-127) |
| `R8G8B8A8_SRGB` | 0.5, 0.5, 0.5, 0.5 | 188 188 188 128: half the light is 188; alpha 0.5 is 127.5, a half up |
| `X8_D24_UNORM_PACK32` | depth 1 | FF FF FF 00: the bits no component has are 0 |
| `A2B10G10R10_SNORM_PACK32` | -1, 0, 0, 1 | 01 02 00 40: the word 0x40000201, R -511 as 10 bits, A 1 at bit 30 |
| every format of Step 12's refusals | anything | the error `DecodeTexel` gives |
| every one of the 122 covered formats | random texels, decoded; not those holding a NaN or SNORM's most negative number, which have other bytes for the same value (Steps 3 and 4) | encoded again, the same bytes, once the bits no component has are set to 0 |

The tests check only that `EncodeTexel` fails for each refused format; that its error is `DecodeTexel`'s is checked
only by reading it.

@byhand
Q: A version that puts each component in the word without cutting it to its bits. The `A2B10G10R10_SNORM_PACK32` row?
A: 01 FE FF FF: -511 held in 64 bits has every bit above its own set, and those ones above bit 9 cover G, B and A. So a
packed component is cut to its own bits before it is shifted into the word.
Q: A version that takes each number by position, not by name. What is `*b`?
A: 255 26 13 255: red written in blue's byte, the fixit's mistake turned round.
Q: A version that clamps `R8_UINT` at 0 only. What is `*u`?
A: 44: 300 is 0x12C, and its low byte is kept.

**Also required.** A NaN is written as 0 for the normalized and integer kinds, and a normalized value out of range is
clamped, as in Step 9. No test encodes either, and a version without UNORM's NaN check passes every test
(`renders/mutations.out`): checked only by reading it.

**Write** `EncodeTexel`.

@nudge
Step 12's refusals, and the reverse of each kind: which of Steps 9 and 10's functions, or their rules, does each kind
use?

@mine

@seen All eleven: every covered format round trips through random texels (but a NaN or SNORM's most negative number,
which have other bytes for the same value); integers out of range are clamped; the GPU's
clears match `EncodeTexel` to a step; a shader reads what `DecodeTexel` says; and each depth format the GPU can use (one
at least) reads back as the 0.25 it was cleared to.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 49
TestEngine.bat 49 upto
```

@tests
UnormToFloat and FloatToUnorm map 0 to 2^b - 1 onto 0 to 1, and round trip | the UNORM rule, a half up
SnormToFloat and FloatToSnorm keep -1 to 1; the most negative reads as -1 | the SNORM rule
SmallFloatToFloat reads half floats and the 10- and 11-bit floats | exponent, mantissa, denormals, infinity, NaN
FloatToSmallFloat rounds to nearest, ties to even; half floats round trip | the rounding, and every value
ExtractComponents reads packed words top down, other formats by their bytes | where each component sits
DecodeTexel reads each kind of component, in R, G, B, A order | every kind, by name
DecodeTexel and EncodeTexel refuse what they do not cover, saying why | the refusals
EncodeTexel writes what DecodeTexel reads, for every format it covers | the two directions, one rule
What the GPU writes clearing an image is what EncodeTexel gives, to one step | against the GPU's writes
What a shader reads from EncodeTexel's bytes is what DecodeTexel says | against the GPU's reads
A depth image's bytes are what DecodeTexel says, for D16, X8_D24 and D32 | depth, an aspect at a time

**Done when** all 11 pass, and `TestEngine.bat 49 upto` passes too. The last three need a GPU; on a machine without one
they are skipped, and say so. A format the GPU cannot clear or sample is left out of those tests; the clear and sample
tests still need ten formats each, the depth test one.

@details Deeper: how the tests themselves were tested
53 wrong versions of the reference engine's code for this lesson were run, each with one mistake against a rule of
Steps 9 to 13, through `TestEngine.bat 49` (`renders/mutations.py`, `renders/mutations.out`). 50 of them fail at least
one of the 11 tests. 3 pass all 11, and the steps say so where they belong:

- a `FloatToUnorm` without its NaN check (Step 9);
- an `EncodeTexel` without UNORM's NaN check (Step 13);
- an `ExtractComponents` without its guard for a short or compressed texel (Step 11).
@end

@box At work
A test that compares pixels needs two things from this lesson:

- the bytes of the reference, written by the same rules the GPU reads;
- a tolerance that is the format's own: one step for normalized and floating-point components, one step of the code
  for SRGB and none for integers (Steps 5 and 6).

A wider tolerance hides bugs; a tighter one fails on a correct GPU that rounds the other way. [Lesson 53](lesson:53)
is about choosing tolerances.
@end

# Going deeper

@details Why SNORM has two minus ones
With b bits, a signed integer runs from -2^(b-1) to 2^(b-1) - 1: one more number below 0 than above it. Dividing by
2^(b-1) - 1 makes 1 and 0 exact, and leaves the lowest number just below -1. The codes used, -127 to 127 of 8 bits, are
symmetric, so v and -v are written as c and -c. The code -128 is left over, and reading it as -1 keeps every read in
[-1, 1].
The cost is one wasted code.
@end

@details The table and the registry
`FormatTable.hpp` was generated from an older registry, of Vulkan 1.3: its 215 formats are exactly that registry's
formats less the YCbCr ones with chroma subsampling or planes. The registry of the SDK installed here, 1.4.357, has
261 formats without them: 212 of the table's under the same name, 3 under new names, and 46 the table lacks. The older
registry calls `R16G16_S10_5_NV`'s components SINT, and so does the table; 1.4.357 renames the format
`R16G16_SFIXED5_NV`, with SFIXED5 components. The three renamed formats keep their old names in 1.4.357 as aliases, so
the table still compiles with the SDK here. `renders/registry.out` compares the table with both registries.
@end

# Where this shows up next

- [Lesson 50](lesson:50) asks the device what it can do with each format before using it.
- [Lesson 51](lesson:51) is compressed formats, read a block at a time.
