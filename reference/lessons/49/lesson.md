lesson: 49
title: Formats and their rules
emoji: 🔢
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

# Warm-up

One fixit from Lesson 48, about ten minutes. A colleague fills a 3D image of fog a slice at a time, and all of it lands
in one slice: before you open a hint, say how many layers a 3D image has.

@fixit 48a

# Before you start

@outcome
What the bytes of a texel mean, in every format a texel can have: where each component sits, what a normalized number
is, how a half float and the 10- and 11-bit floats are made, and what depth formats hold. Measured on the course's
GPU: how it rounds a float into UNORM, SNORM and half-float bytes when it clears an image, beside this lesson's own
conversions, and what a shader reads from bytes the CPU wrote. The framework gains `Formats.hpp`'s nine functions: the
conversions both ways, a texel's components taken out of its bytes, and a whole texel decoded to numbers and encoded
back, for 122 of the 215 formats in `FormatTable.hpp`. The table is made from the registry of the Vulkan 1.3.275
headers: its 249 formats, less its 34 YCbCr formats with chroma subsampling or planes. (The 1.4.357 registry has 297, 261
of them without chroma subsampling or planes: the table's 215, three of them under new names, and 46 added since, which
the table does not have.) 11 tests, 3 of which need a GPU.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A format names its bytes {background}

`VK_FORMAT_R8G8B8A8_UNORM` is a sentence: four components, red, green, blue and alpha, eight bits each, each an
unsigned normalized number. The Vulkan registry (`vk.xml`, shipped with the Vulkan headers) says the same of every
format in a form a program can read, and the framework's `FormatTable.hpp` is made from it, given: each format's
bytes, its packing and its components. A few of them:

@terminal renders/make.out 1-13

A {{texel block|texel-block|texel block,texel blocks|The bytes one texel takes in an uncompressed format, or one block of texels in a compressed one: 4 bytes for R8G8B8A8, 8 bytes for a 4 by 4 block of BC1.}}
is the specification's name for one texel's bytes, or a compressed block's (Lesson 51). The name says almost everything; the
rest of this lesson is how to read it.

## Step 2 · Where each component sits {background}

Two rules from the specification place the components. For formats that are not packed: "the first component
specified in the name of the format is in the lowest memory addresses and the last component specified is in the
highest memory addresses". For packed ones, whose name ends in `_PACKnn`: "the first component specified in the name of
the format is in the most-significant bits and the last component specified is in the least-significant bits of the
underlying type".

@figure layout

So B8G8R8A8's first byte is blue, and A2B10G10R10's red is in its lowest ten bits: "a 10-bit R component in bits
0..9". A packed word, and a component of more than a byte, is in "the host endianness", the machine's own byte order,
which is little-endian on every machine the course runs on. An X in a name is unused bits, and it sits where the name
puts it: X8_D24's X comes first, so the depth is the low 24 bits of its 32; R10X6's X comes last, so its red is the
top 10 bits of 16.

## Step 3 · Normalized numbers {background}

A {{normalized number|normalized-number|normalized number,normalized numbers,UNORM,SNORM|An integer read as a fraction of its largest value: UNORM c of b bits is c / (2^b - 1), from 0 to 1; SNORM is max(c / (2^(b-1) - 1), -1), from -1 to 1.}}
is what UNORM and SNORM mean: an integer read as a fraction of its largest value. The specification's conversion from
UNORM to a float is c / (2^b - 1); for SNORM, max(c / (2^(b-1) - 1), -1.0):

@figure normalized

@terminal renders/make.out 14-16

SNORM has one number too many below zero: -128 of 8 bits reads as -1, as -127 does, and "implementations must clamp it
to -1.0". The other way, from a float to UNORM bytes, is c = convertFloatToUint(f × (2^b - 1), b), which "returns one of
the two unsigned binary integer values with exactly b bits which are closest to the floating-point value r", and
"Implementations should round to nearest". Should, not must: a GPU may round the other way, so a test of normalized
bytes allows one step. Only an integer must come out as itself: 0.0 and 1.0 are 0 and 255 everywhere.

## Step 4 · Small floats {background}

`R16_SFLOAT` is a half float, IEEE's 16 bits: a sign, five bits of exponent, ten of mantissa. `B10G11R11_UFLOAT_PACK32`
fits three floats in 32 bits by dropping the sign: 11 bits for red and green, 10 for blue, each with its own five-bit
exponent, biased by 15 as in a half float:

@figure floats

@terminal renders/make.out 17-18

A half float holds about three decimal digits: 0.1 comes back as 0.09997559. The largest is 65504; the next would be
65536, so 65520, halfway, is a tie. A normal number's mantissa is stored without its leading 1, which is always
there: reading puts that 1 back, the "hidden 1", so ten stored bits give 1.mantissa. An exponent field of 0 is the
exception: there is no hidden 1, the number is 0.mantissa times 2^-14, and these are the denormals (also called
subnormal numbers). They go on below the smallest normal number, 2^-14, down to 2^-24 in even steps. For HDR colour
that is plenty; for positions in a large world it is not.

## Step 5 · Measured: what the GPU writes {background}

`vkCmdClearColorImage` takes a colour as floats for a format that is not an integer one (`VkClearColorValue`'s
`float32`) and writes the image's bytes, so it shows how a GPU converts. The course's GPU is lavapipe, Mesa's software
GPU, which runs on the CPU; no hardware GPU was measured. A 1 by 1 image cleared to 2000 random floats, one after
another, each copied out and compared with this lesson's conversions:

@terminal renders/make.out 19-33

For R8_UNORM and R8_SNORM the GPU and `FloatToUnorm` or `FloatToSnorm` agree on every one; for R16_UNORM, on all but 3,
which are a step apart. One rule gives every UNORM byte the GPU wrote here: the product worked in `float`, then rounded to the
nearest, a tie to the even number. That is not this lesson's rule, which works in `double` and rounds a half up, and
both are allowed. At the floats nearest each half step the product in `float` is exactly k + 0.5, a tie, and the two
rules take different sides of it: they agree on 128 of the 255. The half floats differ in 1040 of the 2000, by one
step, the GPU's nearer zero every time: it rounded toward zero, and that is allowed, as the specification says of
conversions to a floating-point format: "The rounding mode is not defined". 67 of them are past 65520, where
`FloatToSmallFloat` gives infinity and the GPU kept 65504, also allowed: "Finite values whose magnitude is larger than
that of any representable finite value may be rounded either to the closest representable finite value or to the
appropriately signed infinity". So a check of what a GPU wrote allows one step for every normalized and floating-point
component, one step of the code for SRGB, and none for integers.

## Step 6 · Measured: what a shader reads {background}

The other direction: bytes written by the CPU, read by a compute shader with `texelFetch`, which reads one texel with
no filtering:

@terminal renders/make.out 34-38

A missing component reads as 0, and a missing alpha as 1. Of the 256 numbers of R8_UNORM, 130 read as exactly the
float `UnormToFloat` gives, and the rest at most 0.00000006 away, about one step of a float near 1. The specification
gives no precision for that conversion. For floating-point computation outside shaders (its examples are viewport and
depth range calculations) it asks that "individual results of floating-point operations are accurate to about 1 part
in 10^5", and the course takes that bound for what a shader reads: a check of what a shader read allows that, not
equality. The sRGB curve is looser here: lavapipe's R reads at most
0.0012 from the exact curve, at most 0.35 of the step to the nearer neighbouring number, so for SRGB the check allows one step of
the code.

## Step 7 · Depth, stencil, and what this lesson leaves out {background}

A depth image is copied out one aspect at a time: "data in the buffer is assumed to be laid out as separate planes
rather than interleaved", each aspect in a format of its own, by the specification's "Depth/Stencil Aspect Copy" table.
`D16_UNORM` is two bytes, `D32_SFLOAT` four; a 24-bit depth is copied in the [[layout]] of `X8_D24_UNORM_PACK32`, four bytes
with the depth in the low 24 bits:

@terminal renders/make.out 39-41

0.25 × (2^24 - 1) is 4194303.75, which the GPU stored as 4194304, the nearest. A format that holds depth and stencil
together, `D24_UNORM_S8_UINT`, has no single texel to read: by the same table the copy of its stencil aspect is
`S8_UINT`, one byte, and of its depth `X8_D24_UNORM_PACK32`. So `DecodeTexel` refuses the combined ones, and names
the format of each aspect's copy. It also refuses, each with its reason: compressed formats, decoded a block at a time
(Lesson 51); `E5B9G9R9_UFLOAT_PACK32`, whose three components share one exponent; `R16G16_S10_5_NV`, whose 16 bits
are fixed point, "the next 10 bits specify the integer value, and the last 5 bits represent the fractional value" (the
1.4.357 specification, which renames it `R16G16_SFIXED5_NV`), but which the 1.3.275 registry, and so the table, calls
SINT: read as an integer, its 1.0, stored as 32, would read as 32 (renders/worked.out); the padded formats of the YCbCr
[[family]] (`R10X6_UNORM_PACK16` and its kin), whose unused bits the registry, and so the table, does not list, so
`ExtractComponents` would read the red from the wrong end of the word; and 64-bit integers, of which a double cannot
hold every one exactly. The YCbCr formats with chroma subsampling or planes are not in the table at all, so
`FindFormat` gives null for them and the refusal says the table has no such format. `SRGB` is UNORM bytes holding the sRGB encoding of light (Lesson 46):
decoded, R, G and B are light, and alpha, which is never encoded, is not.

# Part 2 · Where the code goes

## Step 8 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/Formats.cpp` (new) | the nine functions of `Formats.hpp` | 9 to 13 |

`Formats.hpp` is new and given, with `TexelValue`; so is `FormatTable.hpp`, with `FormatInfo`, `FormatComponent`,
`NumericFormat`, `FindFormat` and `AllFormats`, all in the header, generated from `vk.xml`. Both are in
`namespace FRG::Formats`.

The new file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, the file's own header and the headers it uses,
a `using namespace` line for `FRG::Core` (for `Result`, `Error` and `NameOf`), then its definitions inside
`namespace FRG::Formats`.

Run `TestEngine.bat 49` (Linux: `./TestEngine.sh 49`) before writing anything. All 11 tests wait, for nine functions:

@terminal sim/step-0.txt 28-44

Eight of the tests need no GPU; three need one.

# Part 3 · Build it

## Step 9 · Normalized numbers {quick} `float UnormToFloat(uint32_t value, uint32_t bits) noexcept;   uint32_t FloatToUnorm(float value, uint32_t bits) noexcept;   float SnormToFloat(int32_t value, uint32_t bits) noexcept;   int32_t FloatToSnorm(float value, uint32_t bits) noexcept;`

@job
The new file `frg/src/Formats/Formats.cpp` starts here, inside `namespace FRG::Formats`, with four conversions between a
normalized number of `bits` bits and the float it stands for (Step 3). `UnormToFloat` and `SnormToFloat` read one;
`FloatToUnorm` and `FloatToSnorm` write one, clamping what is out of range. None of them can fail.

@idea
1. **Reading a UNORM: divide by the largest.** A UNORM of b bits counts from 0 to 2^b - 1, and the largest means 1
   (Step 3). So the float is the number divided by 2^b - 1. Work it out in `double` and make it a `float` at the end: a
   32-bit UNORM's largest, 4294967295, is not a `float`, and a `double` holds it exactly.
2. **2^b without an overflow.** 2^b is a 1 shifted left by b places. For a 32-bit UNORM that is a shift by 32, which
   is undefined in C++ for a 32-bit 1: shift a 64-bit 1, which has room.
3. **Writing: clamp, scale, round.** Clamp the float to [0, 1] first, so that 2.0 is the largest number and not a
   number that wraps round; multiply by 2^b - 1; round. The specification lets either of the two nearest numbers come
   out, and says the nearest "should" (Step 3). The framework fixes one rule, the nearest with a half rounded up, so
   that its bytes are always the same; a check of a GPU's bytes allows the other choice (Step 5).
4. **A NaN is 0.** A NaN compares false with everything, so a clamp lets it through as itself, and a NaN converted to
   an integer is undefined in C++. So the writing functions test for it before anything else and give 0, a defined
   answer.
5. **SNORM: the same, with a sign.** Reading divides by 2^(b-1) - 1 and takes the larger of that and -1: the most
   negative number of b bits, -2^(b-1), is one step past -1, and "implementations must clamp it to -1.0" (Step 3).
   Writing clamps to [-1, 1], multiplies by 2^(b-1) - 1 and rounds a half away from 0, the same rule on both sides
   of 0. So -1 is written as -127 of 8 bits, never as -128, and v and -v are always written as c and -c.

@plan
1. `UnormToFloat`: make 2^bits - 1 from a 64-bit 1 shifted left by `bits`, less one. Divide the value by it, both made a
   `double`, and return the quotient made a `float`.
2. `FloatToUnorm`: if the value is a NaN (`std::isnan`), return `0u`. Otherwise make it a `double` and clamp it to
   `0.0` to `1.0` with `std::clamp`; multiply by 2^bits - 1, made as in item 1; add `0.5` and round down with
   `std::floor`; return that as a `uint32_t`.
3. `SnormToFloat`: make 2^(bits - 1) - 1 the same way, from a 64-bit 1 shifted by one place fewer. Divide the value by
   it, both as `double`; take the larger of that and `-1.0` with `std::max`; return it made a `float`.
4. `FloatToSnorm`: a NaN returns `0`. Otherwise make the value a `double`, clamp it to `-1.0` to `1.0`, and multiply it
   by 2^(bits - 1) - 1.
5. Round that product a half away from 0: if it is 0 or more, add `0.5` and round down; if it is below 0, do the same
   to its negation and negate the result. Return it as an `int32_t`.
6. All four are `noexcept`, as the header declares them; none can fail, so none returns a `Result`.

@rules
`UnormToFloat` is the value divided by 2^bits - 1, made a `float` | Step 3's conversion, and the header's. The test checks that 128 of 8 bits is exactly `float(128.0 / 255.0)`, and that 255 of 8 bits, 65535 of 16 and 3 of 2 are 1. Dividing by 2^bits instead fails it (renders/mutations.out).
`FloatToUnorm` clamps to [0, 1], multiplies by 2^bits - 1, and rounds to the nearest, a half up | the header's description. The specification lets either of the two nearest come out (Step 3); a fixed rule makes the CPU's bytes repeatable, and a check of a GPU's bytes allows the other choice (Step 5). The test checks that 0.5 of 8 bits is 128 (127.5, a half up), -0.25 is 0, 2.0 is 255, 1.0 is 65535 of 16 bits and 1023 of 10, and that every 8- and 10-bit number comes back from its float. Truncating instead of rounding fails it, and so does leaving out the clamp (renders/mutations.out).
`SnormToFloat` is the larger of the value divided by 2^(bits-1) - 1, and -1 | Step 3: "implementations must clamp it to -1.0"; the header says the most negative value reads as -1 too. The test reads -128 and -127 of 8 bits and -32768 of 16 bits, each as -1. Without the larger-of it fails (renders/mutations.out).
`FloatToSnorm` clamps to [-1, 1], multiplies by 2^(bits-1) - 1, and rounds to the nearest, a half away from 0; it never gives -2^(bits-1) | the header's description. The test checks that 0.5 of 8 bits is 64 and -0.5 is -64, that -1 and -2 (clamped) are -127, and that every number from -127 to 127 comes back from its float. Multiplying by 2^(bits-1), which writes -1 as -128, fails it (renders/mutations.out).
a NaN is written as 0, by both writing functions | 0 is a defined answer; without the check, a NaN goes through the clamp and is converted to an integer, which is undefined in C++. The test asks both for 0. For SNORM it catches a missing check: on the course's machine the undefined conversion does not give 0, and the test's failing check is `FloatToSnorm(std::nanf(""), 8u) == 0` (renders/snormnan.out, built without optimization; renders/mutations.out, built with `-O1`, shows the same test failing). For UNORM it cannot: on the course's x86-64 machine the same undefined conversion gives 0 anyway, so the UNORM check is checked only by reading it (renders/mutations.out). What a GPU writes for a NaN was not measured here.

@checks

@hint
`std::isnan`, `std::clamp`, `std::floor` and `std::max` are all you need. `std::clamp` and `std::max` want all their
arguments of one type: `std::clamp(value, 0.0, 1.0)` with a `float` value does not compile, so make the value a
`double` first, and write `-1.0`, not `-1`. `static_cast<double>` each side of a division, or it is an integer division.
A half away from 0 is `floor(r + 0.5)` for `r >= 0` and `-floor(-r + 0.5)` below it.

@pseudo
UnormToFloat(value, bits):
    return float( double(value) / double((1 << bits) - 1) )
           (the shift in 64 bits)
FloatToUnorm(value, bits):
    if value is NaN: return 0
    f = value clamped to [0, 1], as a double
    return floor(f * ((1 << bits) - 1) + 0.5)
SnormToFloat(value, bits):
    return float( max(double(value) / ((1 << (bits - 1)) - 1), -1) )
FloatToSnorm(value, bits):
    if value is NaN: return 0
    r = value clamped to [-1, 1], times (1 << (bits - 1)) - 1
    return floor(r + 0.5) if r >= 0, else -floor(-r + 0.5)

@mine

@seen Two: the UNORM test, with round trips of every 8- and 10-bit value, and the SNORM test, with every 8-bit one.

## Step 10 · Small floats {think} `float SmallFloatToFloat(uint32_t bits, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;   uint32_t FloatToSmallFloat(float value, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;`

@job
Two conversions between a `float` and a small floating-point number of `exponentBits` and `mantissaBits`, with a sign
bit above them when `hasSign` (Step 4). Half floats are (5, 10, true); B10G11R11's 11- and 10-bit floats are (5, 6,
false) and (5, 5, false). `SmallFloatToFloat` reads the bits; `FloatToSmallFloat` writes them, rounding to the nearest,
a tie to the even mantissa. Neither can fail: every float has an answer, infinity and NaN included.

@idea
1. **One function for three formats.** Half floats and the 11- and 10-bit floats differ only in their widths and in
   having a sign bit, so the widths are arguments. The exponent is stored biased by 2^(e-1) - 1, which is 15 for all
   three: each has five exponent bits.
2. **Reading: the exponent field picks the case.** Take the sign bit (when there is one, it sits above the exponent),
   the exponent field and the mantissa field. An exponent of 0 is zero or a denormal, with no hidden 1: the mantissa
   divided by 2^m, times 2^(1 - bias). All ones is infinity for a mantissa of 0, and NaN otherwise. Anything else is
   (1 + mantissa / 2^m) times 2^(exponent - bias). Then the sign.
3. **Writing: the special values first.** A NaN stays a NaN: the exponent all ones and a mantissa that is not 0.
   Without a sign bit a negative value has no code, and is 0. Infinity is the exponent all ones and a mantissa of 0;
   zero is the sign alone. `std::signbit` sees the sign of -0 and of a negative NaN, which `value < 0` does not.
4. **Writing a number: split, round, and let the carry work.** `std::frexp` splits a value into a fraction in [0.5, 1)
   and a power of two: the power gives the biased exponent, the fraction the mantissa, which is rounded to m bits, to
   the nearest and a tie to the even one (IEEE's default rule, and what `std::nearbyint` does). A mantissa that rounds up
   to 2^m needs no special case: added to the exponent field, it carries one into the exponent, which is exactly the
   next power of two.
5. **Too small: a denormal.** Below the smallest normal number the value is counted in steps of the smallest denormal,
   and rounded the same way. A denormal that rounds up to 2^m steps is the smallest normal, and the field says so on its
   own.
6. **Too large: infinity.** If the field's exponent reaches all ones, the value is past the largest finite number: the
   answer is infinity, with the sign. The figure is the writing.

@figure small_flow

@plan
1. Both functions: work out the exponent's all-ones value, 2^exponentBits - 1, and the bias, 2^(exponentBits - 1) - 1.
2. `SmallFloatToFloat`: the number is negative when `hasSign` is true and the bit at exponentBits + mantissaBits is
   set. The exponent field is the bits shifted down by mantissaBits and masked to exponentBits bits; the mantissa field
   is the low mantissaBits bits.
3. Exponent 0: the mantissa divided by 2^mantissaBits, times 2 to the power 1 - bias (`std::ldexp`). All ones:
   `INFINITY` for a mantissa of 0, `NAN` otherwise. Anything else: 1 plus the mantissa divided by 2^mantissaBits, times
   2 to the power exponent - bias. Negate it when it is negative, and return it made a `float`.
4. `FloatToSmallFloat`: the sign bit (at the same place) is set when `hasSign` is true and `std::signbit` of the value
   is true. A NaN returns the sign, the exponent all ones and the mantissa's top bit. Without `hasSign`, a negative value
   (or -0) returns `0u`.
5. Take the value's magnitude as a `double`. Infinity returns the sign with the exponent all ones; zero returns the
   sign alone.
6. Split the magnitude with `std::frexp` into a fraction and a power p; the biased exponent is p - 1 + bias. If that is
   1 or more, the field is the biased exponent shifted up by mantissaBits, plus the mantissa: the fraction times 2,
   less 1, times 2^mantissaBits, rounded with `std::nearbyint`. Otherwise the field is the magnitude divided by 2 to the
   power 1 - bias, times 2^mantissaBits, rounded with `std::nearbyint`. Hold the field in a `uint64_t`, so a carry has
   room.
7. If the field shifted down by mantissaBits is all ones or more, return the sign with the exponent all ones. Otherwise
   return the sign with the field.

@rules
the exponent is biased by 2^(exponentBits-1) - 1, 15 for all three; the sign bit, when there is one, is at bit exponentBits + mantissaBits, above the exponent, which is above the mantissa | the header's description, and Step 4. A bias of 16 fails five tests (renders/mutations.out).
reading: exponent 0 is a denormal, mantissa / 2^m times 2^(1 - bias), no hidden 1; all ones is infinity for a mantissa of 0 and NaN otherwise; anything else is (1 + mantissa / 2^m) times 2^(exponent - bias); then the sign | the header's description. The test reads 1, -2, 65504, the smallest denormal 2^-24, the smallest normal 2^-14, infinity, NaN and -0 (its sign kept) as half floats, and 1 and the largest finite numbers (65024 and 64512) of the 11- and 10-bit floats. A denormal read as a normal, a missing infinity, or the sign left off, fails it (renders/mutations.out).
writing: a NaN stays a NaN, the exponent all ones and a mantissa that is not 0 | the header: "NaN stays NaN". The test writes a NaN as a half float, reads it back and checks it is a NaN; writing it as infinity fails it (renders/mutations.out).
writing without a sign: a negative value is 0 | the header: "Without a sign, a negative value is 0"; an 11- or 10-bit float cannot hold one. The test writes -1.0 as an 11-bit float; keeping the negative value fails it (renders/mutations.out).
writing: infinity is the exponent all ones and a mantissa of 0, with the sign; zero is the sign alone | the test writes both infinities, 0xFC00 for -infinity; and it writes back every half float it reads, -0 (0x8000) among them, which must keep its sign. Zero written without its sign fails it (renders/mutations.out).
writing: rounded to the nearest, a tie to the even mantissa | the header's description, IEEE's default rule. The test writes 1 + 2^-11, halfway between 0x3C00 and 0x3C01, and expects 0x3C00; 1 + 3 x 2^-11 gives 0x3C02. It also reads and writes all 65536 half floats and all 2048 11-bit floats but the NaNs, and counts those that do not come back as their own bits. Truncating fails it (renders/mutations.out).
a mantissa that rounds up to 2^m carries into the exponent | that is the next power of two, the correct answer. 65520 takes this path: its mantissa, 1023.5 steps, rounds to the even 1024, which carries the exponent from 30 to 31, all ones (the last rule). A mantissa cut at 2^m - 1 instead writes 65520 as 0x7BFF (renders/worked.out), and fails the test (renders/mutations.out).
below the smallest normal, a denormal, counted in steps of the smallest one | the header: "too small is a denormal or 0". For a half float, below 2^-14 the steps are even, 2^-24 apart (2^-20 and 2^-19 for the 11- and 10-bit floats). The test writes 2^-24 (0x0001), 2^-25, a tie that goes to the even 0, 3 x 2^-25, a tie that goes to 2, and 2^-14 - 2^-25, which rounds up to 0x0400, the smallest normal. [[Flushing]] denormals to 0 fails it (renders/mutations.out).
an exponent field that reaches all ones is infinity | the header: "Too large is infinity". 65520 is a tie between 65504 and 65536 and goes to the even one, which is past the largest; the specification also allows the largest finite number instead (Step 5), and this does not. The test expects 65519 to be 65504 (0x7BFF), 65520 to be infinity (0x7C00), and 1e9 as a 10-bit float to be its infinity, 0x3E0. Without the check it fails (renders/mutations.out).

@checks

@hint
`std::frexp(a, &e)` returns a fraction in [0.5, 1) with `a` = fraction times 2^e, so the biased exponent is
`e - 1 + bias` and the mantissa is `(fraction * 2 - 1)` times 2^m. `std::nearbyint` rounds in the current rounding
mode, which is to the nearest, a tie to even, unless a program changes it. `std::ldexp(x, n)` is x times 2^n.
`std::signbit` sees the sign of -0 and of a negative NaN, which `value < 0` does not. Work the field out in a
`uint64_t`, so the carry has room.

@pseudo
SmallFloatToFloat(bits, e, m, hasSign):
    allOnes = (1 << e) - 1;  bias = (1 << (e - 1)) - 1
    negative = hasSign and bit (e + m) is set
    exponent = (bits >> m) & allOnes;  mantissa = bits & ((1 << m) - 1)
    if exponent == 0:       v = ldexp(mantissa / 2^m, 1 - bias)
    if exponent == allOnes: v = infinity if mantissa == 0, else NaN
    otherwise:              v = ldexp(1 + mantissa / 2^m, exponent - bias)
    return float(-v if negative, else v)

FloatToSmallFloat(value, e, m, hasSign):
    allOnes, bias as above
    sign = 1 << (e + m) if hasSign and signbit(value), else 0
    if value is NaN:  return sign | (allOnes << m) | (1 << (m - 1))
    if not hasSign and signbit(value): return 0
    a = |value| as a double
    if a is infinite: return sign | (allOnes << m)
    if a == 0:        return sign
    fraction = frexp(a, &p);  biased = p - 1 + bias
    if biased >= 1:
        field = (biased << m) + nearbyint((fraction * 2 - 1) * 2^m)
    else:
        field = nearbyint(a / 2^(1 - bias) * 2^m)     (a denormal)
    if (field >> m) >= allOnes: return sign | (allOnes << m)
    return sign | field

@mine

@seen Four: the small floats read and written; every half float and every 11-bit float but the NaNs comes back as its
own bits.

## Step 11 · The components of a texel {quick} `std::array<uint64_t, 4> ExtractComponents(const FormatInfo& format, std::span<const std::byte> texel) noexcept;`

@job
`ExtractComponents` takes one texel's bytes and the format's `FormatInfo` (from `FormatTable.hpp`), and gives each
component's raw bits, in the order of the format's name: B8G8R8A8's blue is `[0]`. It does not say what the bits mean;
Step 12 does. A compressed format, or fewer bytes than one texel, gives all zeros.

@idea
1. **Two [[layouts]], so two loops.** Step 2's two rules: a packed format's components share one word, and any other
   format gives each component its own bytes. `FormatInfo` (given, in `FormatTable.hpp`) says which: `packedBits` is
   the word's width, and 0 when the format is not packed; `components` lists each component's name letter, its bits
   and its kind, in name order; `componentCount` is how many of the four entries of `components` are used (an R8
   format uses one; the others are empty, 0 bits); `blockBytes` is the size of one texel.
2. **A packed word: from the last component up.** Read the word, then take the components from the last to the
   first. The last is in the lowest bits, so its shift is 0, and each earlier one's shift is the bits of those after
   it (the figure). Each is masked to its own width.
3. **Not packed: one after another.** Each component is its bits / 8 bytes, at an offset that grows by each one's
   bytes, in name order.
4. **Bytes one at a time, low byte first.** A number is built from bytes one at a time, each shifted 8 bits higher
   than the one before: that is little-endian, the host order of every machine the course runs on (Step 2). Reading
   through a `uint32_t` pointer made from the bytes' pointer would break C++'s aliasing rules (reading one type's
   bytes through a pointer to another type is undefined) and its alignment rules.
5. **Room for 64 bits.** Each answer is a `uint64_t`, so an R64 component fits. A mask of 64 bits must be written as
   all ones: a 1 shifted left by 64 places is undefined in C++.
6. **Nothing to read, so zeros.** A compressed format has no per-texel components (Lesson 51), and a texel shorter
   than `blockBytes` must not be read past its end: both give four zeros.

@figure extract_walk

@plan
1. Start with four zeros. If the format is compressed, or the texel has fewer bytes than `blockBytes`, return them.
2. If `packedBits` is not 0: read the first packedBits / 8 bytes as one little-endian number, the word.
3. With a shift starting at 0, go over the `componentCount` components from the last down to the first: its answer is
   the word shifted down by the shift and masked to the component's bits; then add its bits to the shift. Return the
   answers.
4. Otherwise, with an offset starting at 0, go over the `componentCount` components from the first to the last: its
   answer is its bits / 8 bytes
   from the offset, read as one little-endian number; then move the offset on by that many bytes. Return the answers.
5. Two [[helpers]] in an unnamed namespace keep both loops short: one that reads a count of bytes from an offset, low byte
   first, into a `uint64_t`, and one that gives a number of ones, all 64 for 64 bits. The function is `noexcept`.

@rules
a packed format (`packedBits` not 0): the word is the first `packedBits / 8` bytes, little-endian; the components are taken from the last to the first, each `bits` wide, the last at shift 0 | the header: "the last component is in its lowest bits, the first in its highest (X8_D24's depth is the low 24 of 32)", Step 2. The test reads A2B10G10R10, whose red (the last) is in the low 10 bits, R5G6B5, and X8_D24, whose depth is the low 24 bits of 32. Taking the first component from the low bits fails four tests (renders/mutations.out).
a format that is not packed: each component is its own `bits / 8` bytes, little-endian, at an offset that grows by each one's bytes, in name order | the header: "each component has its own bytes, in name order, each little-endian". The test reads R8G8B8A8 and B8G8R8A8 in name order, R16G16 as 0x1234 and 0x5678 from the bytes 34 12 78 56, and R32's four bytes of 0xFF. Reading big-endian, or not [[moving]] on after each component, fails it (renders/mutations.out).
a compressed format, or a texel shorter than `blockBytes`, gives all zeros, and nothing is read | the header: the texel "must hold FormatInfo::blockBytes bytes; a compressed format has no components to take out", and a short texel read to its full size is read past its end. No test hands either: `DecodeTexel` refuses both first, and a version without the check passes every test (renders/mutations.out). So this is checked only by reading it.

@checks

@hint
Two small [[helpers]] in an unnamed namespace keep both loops short: one that reads `count` bytes from `at` as one
little-endian number, and `Mask(bits)`, `bits` ones. `std::to_integer<uint8_t>(b)` turns a `std::byte` into a number.
A loop that counts down over unsigned numbers is `for (uint32_t i = n; i-- > 0u;)`: `i >= 0` is always true.

@pseudo
ReadLittle(bytes, at, count):          (unnamed namespace)
    v = 0; for i in 0 .. count-1: v |= byte(at + i) << (8 * i)
Mask(bits):                            (unnamed namespace)
    all ones if bits >= 64, else (1 << bits) - 1, in 64 bits

ExtractComponents(format, texel):
    out = four zeros
    if format.compressed or texel has fewer than blockBytes: return out
    if format.packedBits != 0:
        word = ReadLittle(texel, 0, packedBits / 8);  shift = 0
        for i from the last component down to the first:
            out[i] = (word >> shift) & Mask(component i's bits)
            shift += component i's bits
        return out
    at = 0
    for i from the first component to the last:
        count = component i's bits / 8
        out[i] = ReadLittle(texel, at, count);  at += count
    return out

@mine

@seen The new test reads seven formats: R8G8B8A8's and B8G8R8A8's bytes in name order, A2B10G10R10's and R5G6B5's bits
from the last component up, X8_D24's low 24 bits, and R16G16 and R32 little-endian.

## Step 12 · A texel, decoded {think} `Result<TexelValue> DecodeTexel(VkFormat format, std::span<const std::byte> texel);`

@job
`DecodeTexel` turns one texel's bytes, in any format it covers, into a `TexelValue`: the numbers in R, G, B, A order,
a missing component 0 and a missing alpha 1, as a shader reads them (Step 6). Depth and stencil go in `rgba[0]`. A
format it does not cover is `NotSupported`, saying why (Step 7); bytes that are not one texel are `InvalidArgument`.

@idea
1. **Is this a format the function covers?** `FindFormat` (given, in `FormatTable.hpp`) gives the format's
   `FormatInfo`, or null when the table has no such format: the YCbCr formats with planes or chroma subsampling. Then
   six kinds are refused, each for its reason in Step 7: compressed formats, E5B9G9R9's shared exponent,
   R16G16_S10_5_NV's fixed point, the padded YCbCr formats, 64-bit integers, and depth and stencil together. Step 13 refuses exactly the same formats, so the
   checks go in a helper both call, which gives the reason as an `Error`, or nothing.
2. **How a padded format is seen.** The table does not list unused bits, so the name is the only sign: a component
   letter (R, G, B or A), its digits, then an X, as in R10X6. X8_D24's X comes before a D, not after a colour's digits,
   so it is not caught, and it decodes.
3. **What a refusal says.** An `Error` with the code `NotSupported` ([Lesson 10](lesson:10): a `Result` holds either
   the value or the error), naming the format and saying why. The name is `FormatInfo`'s `name`; for a format the table
   lacks, `NameOf` (`Core/VkNames.hpp`, given) gives the name of any `VkFormat`, as text. A caller told why can copy
   the right aspect, decode blocks (Lesson 51), or decode E5B9G9R9 itself. For depth and stencil, the message names the
   format each aspect is copied in, from the specification's "Depth/Stencil Aspect Copy" table (Step 7).
4. **Are these one texel's bytes?** Exactly `blockBytes` of them, or `InvalidArgument`: fewer cannot be read, and
   more are not one texel.
5. **The bits, then their meaning.** Step 11's `ExtractComponents` gives each component's raw bits, in name order. The
   component's `NumericFormat` says what they mean, one case each, using Step 9's and Step 10's rules where they fit and
   the sRGB curve of [Lesson 46](lesson:46) for SRGB's colours. Everything is worked in `double`, which holds every
   32-bit integer and every `float` exactly. Only the first `componentCount` entries are components: an unused entry is
   a UNORM of 0 bits, whose largest number is 0, and 0 divided by 0 is NaN; its empty name puts it in slot 0. A loop
   over all four reads R8_UNORM's byte 51 as NaN, not 0.2 (renders/worked.out).
6. **A signed number, made wide.** SNORM, SSCALED and SINT bits are two's complement of their own width: the sign is
   the top bit, bit b - 1. In a 64-bit number the bits above them are 0, so 0xFF of 8 bits would read as 255. Sign
   extension copies the sign bit into every bit above it, which keeps the value: 0xFF of 8 bits becomes 64 ones, -1.
7. **Into the slot of its name.** R, G, B and A go to 0, 1, 2 and 3 by the component's name letter, never by its
   position: that is what puts B8G8R8A8's first byte in blue. Depth and stencil go to 0. A component the format does
   not have keeps `TexelValue`'s default, 0, and 1 for alpha, as a shader reads it (Step 6).

@figure decode_flow

@plan
1. In an unnamed namespace, write a helper that takes the format and what `FindFormat` gave for it, and returns a
   `std::optional` holding an `Error`: empty when the format is covered.
2. In the helper: no `FormatInfo` gives `NotSupported`, with `"the format table has no "` followed by the format's
   `NameOf`. From here on, each message starts with the `FormatInfo`'s name.
3. A compressed format, `VK_FORMAT_E5B9G9R9_UFLOAT_PACK32`, `VK_FORMAT_R16G16_S10_5_NV`, a padded name (R, G, B or A,
   then digits, then X), and a component of 64 bits that is not `Sfloat`: each gives `NotSupported`, with its reason.
4. A format with both a D and an S component gives `NotSupported`, naming the depth's copy format by the depth's bits,
   `VK_FORMAT_D16_UNORM` for 16, `VK_FORMAT_X8_D24_UNORM_PACK32` for 24 and `VK_FORMAT_D32_SFLOAT` otherwise, and the
   stencil's, `VK_FORMAT_S8_UINT`. Any other format: nothing.
5. `DecodeTexel`: call `FindFormat`, then the helper; if the helper gives an error, return it. If the texel's size is
   not `blockBytes`, return `InvalidArgument`, saying the size a texel has and the size given.
6. Take the raw bits with `ExtractComponents`, and make a `TexelValue` (its numbers start as 0, 0, 0 and 1).
7. For each of the `componentCount` components, by its `NumericFormat`: `Unorm`, the bits divided by the largest number of its width, in
   `double`; `Srgb`, the same, then decoded from the sRGB curve unless the component is A; `Snorm`, the bits
   sign-extended and divided by the largest positive number of its width, and no less than `-1.0`; `Uscaled` and `Uint`,
   the bits; `Sscaled` and `Sint`, the bits sign-extended.
8. `Ufloat`: `SmallFloatToFloat` with 5 exponent bits, the rest mantissa, no sign. `Sfloat`, by its bits: 16 through
   `SmallFloatToFloat` with 5 and 10 and a sign; 32 the `float` with those bits; 64 the `double` with those bits.
9. Put each number in the slot of its component's name: G 1, B 2, A 3, and anything else (R, D, S) 0. Return the
   `TexelValue`.

@rules
a format `FindFormat` does not have is `NotSupported` | the header: "NotSupported for ... formats the table does not have". The YCbCr formats with planes or chroma subsampling are not in the table (Step 7); the test tries `VK_FORMAT_UNDEFINED` and `G8_B8R8_2PLANE_420_UNORM` and checks the code. `InvalidArgument` instead fails it (renders/mutations.out). The message, `the format table has no NAME` with NAME from `NameOf`, the test does not read: its words are checked only by reading them.
then each refusal is `NotSupported`, naming the format (its `FormatInfo::name`) and saying why: a compressed format (decoded a block at a time, Lesson 51); `E5B9G9R9_UFLOAT_PACK32` (one exponent shared); `R16G16_S10_5_NV` (fixed point, which the table calls SINT); a padded format; a 64-bit component that is not SFLOAT (a double cannot hold every 64-bit integer); and depth and stencil together | the header lists the six. Step 7: a combined depth-stencil texel is not what a copy gives; a compressed block is many texels; a shared exponent is not one component per field; a fixed-point number read as an integer is 32 times its value. The test tries one format of each kind, two of depth and stencil together, and checks the code and that the message has the format's name. Letting any of the six through fails it (renders/mutations.out).
a padded format is a component letter, R, G, B or A, then its digits, then `X`, in the name; `X8_D24_UNORM_PACK32` is not one | the registry, and so the table, does not list the unused bits of `R10X6_UNORM_PACK16` and its kin, so Step 11 would read the red from the wrong end of the word. `X8_D24_UNORM_PACK32`'s X comes before a depth, not after a colour component: the decode test and the depth test read it, and a check that catches its X too fails them (renders/mutations.out).
depth and stencil together names the format each aspect is copied in: the depth as `VK_FORMAT_D16_UNORM`, `VK_FORMAT_X8_D24_UNORM_PACK32` or `VK_FORMAT_D32_SFLOAT` by its bits, the stencil as `VK_FORMAT_S8_UINT` | the specification's "Depth/Stencil Aspect Copy" table (Step 7), and the header. The test looks for `VK_FORMAT_X8_D24_UNORM_PACK32` in `D24_UNORM_S8_UINT`'s refusal; without the name it fails (renders/mutations.out).
a texel that is not exactly `blockBytes` bytes, shorter or longer, is `InvalidArgument` | the header: "InvalidArgument when texel is not one block's bytes". The test tries 3 and 5 bytes of R8G8B8A8; refusing only a shorter one fails it (renders/mutations.out).
below, v is the component's raw bits from Step 11 and bits its width; UNORM is v / (2^bits - 1), in `double` | the test compares exactly: 51 of R8_UNORM is `0.2` and SRGB's alpha 128 is `128.0 / 255.0`, doubles. Step 9's `UnormToFloat` returns a `float`, which is not that double: going through it fails the test (renders/mutations.out).
SRGB is UNORM, then R, G and B decoded from the sRGB curve into light, alpha not | the header; Lesson 46, Step 5: "The value of A is never sRGB encoded". The test reads 188 as 0.5029 and alpha 128 unchanged; decoding the alpha too, or nothing, fails three tests (renders/mutations.out).
SNORM is the larger of v sign-extended / (2^(bits-1) - 1), and -1 | Step 9's rule, with the bits' sign made the number's: the test reads 0x81 and 0x80 as -1, and 0x7F as 1. Without the larger-of, 0x80 reads below -1 and fails it (renders/mutations.out).
USCALED and UINT are v; SSCALED and SINT v sign-extended | the header: the integer as a number. The test reads R16_SINT's 0xFFFF as -1, R8_SSCALED's 0xFE as -2, and R32_UINT's largest as 4294967295 exactly; SINT without the sign extension fails three tests (renders/mutations.out).
UFLOAT is `SmallFloatToFloat(v, 5, bits - 5, false)`; SFLOAT of 16 bits `SmallFloatToFloat(v, 5, 10, true)`, of 32 the float whose bits v is, of 64 the double whose bits v is | the header, Step 10, and Step 4's widths: the test reads B10G11R11's three 1.0s, R16_SFLOAT's 0x3C00 as 1, and R32_SFLOAT's 0.1f as exactly `double(0.1f)`. Reading the 10-bit blue as an 11-bit float fails it (renders/mutations.out).
each number goes to `rgba` by the component's name: G 1, B 2, A 3, and R, D and S 0 | the header: "in R, G, B, A order whatever the format's own order". B8G8R8A8's first component is blue, and the test expects its first byte in `rgba[2]`. Depth and stencil are one aspect at a time, so `[0]`: the test reads D16, X8_D24 and S8_UINT there. Placing by position fails three tests (renders/mutations.out).
`TexelValue`'s defaults are kept for missing components | the header: "A component the format does not have reads as 0, alpha as 1, as a shader reads it" (Step 6). The test checks R8_UNORM gives 0, 0 and 1 for the other three; a missing alpha of 0 fails it (renders/mutations.out).

@checks The refusals' test passes at Step 13, when `EncodeTexel` refuses the same formats too.

@hint
In an unnamed namespace: a sign extension (`static_cast<int64_t>(v << (64 - bits)) >> (64 - bits)` [[moves]] the
component's top bit to the top and back, and C++20 defines that right shift as arithmetic), the slot of a name, the
sRGB decoding curve of Lesson 46 in `double`, and the refusals as a function returning `std::optional<Error>`, empty
when the format is covered. `std::bit_cast<float>(uint32_t)` reinterprets bits as a float. A `std::string_view` and a
`const char*` cannot be added: make the name a `std::string` first. `std::isdigit` wants an `unsigned char`.

@pseudo
Unsupported(format, f):                (unnamed namespace)
    f is null       -> NotSupported "the format table has no " NameOf
    name = f.name
    compressed      -> NotSupported name " is compressed: ... (Lesson 51)"
    E5B9G9R9        -> NotSupported name " shares one exponent ..."
    R16G16_S10_5_NV -> NotSupported name " is fixed point ..."
    R, G, B or A, then digits, then X in the name
                    -> NotSupported name " pads its components ..."
    for each of the componentCount components:
        note its bits if it is D; note if it is S
        64 bits and not SFLOAT -> NotSupported name " has 64-bit ..."
    a D and an S    -> NotSupported name " holds depth and stencil: a copy
                       moves one aspect at a time (depth as " DEPTH
                       ", stencil as VK_FORMAT_S8_UINT)"
                       DEPTH by the depth's bits: 16 VK_FORMAT_D16_UNORM,
                       24 VK_FORMAT_X8_D24_UNORM_PACK32,
                       otherwise VK_FORMAT_D32_SFLOAT
    otherwise: nothing

DecodeTexel(format, texel):
    f = FindFormat(format)
    if Unsupported(format, f) gives an error: return it
    if texel.size() != f.blockBytes:
        return Error(InvalidArgument, name " has N bytes a texel, not M")
    raw = ExtractComponents(f, texel);  t = a TexelValue
    for each of the componentCount components c, with its bits v = raw[i]:
        Unorm:            x = v / Mask(bits)
        Srgb:             x = v / Mask(bits), decoded unless c is A
        Snorm:            x = max(SignExtend(v) / Mask(bits - 1), -1)
        Uscaled, Uint:    x = v
        Sscaled, Sint:    x = SignExtend(v)
        Ufloat:           x = SmallFloatToFloat(v, 5, bits - 5, false)
        Sfloat:           16: SmallFloatToFloat(v, 5, 10, true)
                          32: the float of v's bits; 64: the double
        t.rgba[Slot(c.name)] = x
    return t

@mine

@seen Seven: every kind of component decoded, in R, G, B, A order, and each depth format the GPU can use read back
(the test needs one at least), which needs no `EncodeTexel`. The refusals' test waits for Step 13: it asks `EncodeTexel` to refuse too.

## Step 13 · A texel, encoded {quick} `Result<std::vector<std::byte>> EncodeTexel(VkFormat format, const TexelValue& value);`

@job
`EncodeTexel` is `DecodeTexel` backwards: from a `TexelValue` it makes one texel's bytes in `format`, each component
taken from the slot of its name, converted, and put where Step 11 reads it. It refuses exactly the formats Step 12
refuses. Out-of-range numbers are clamped, never wrapped.

@idea
1. **The same refusals.** Step 12's helper is called first: a format `DecodeTexel` refuses, `EncodeTexel` refuses
   with the same error.
2. **Each component to its raw bits, by its kind.** The number comes from the slot of the component's name, where
   Step 12 put it. Then Step 12's cases are turned round: UNORM is clamped, scaled and rounded a half up, as in Step 9;
   SRGB the same of the light encoded with the sRGB curve, its alpha as UNORM; SNORM as in Step 9, kept as its two's
   complement bits; the floats through Step 10's `FloatToSmallFloat`, or the bits of a `float` or a `double`.
3. **Integers out of range are clamped.** 300 written as R8_UINT is 255, the nearest it can hold. A clear would cast
   it instead (to 44), and a signed value out of range clears to an undefined one, so a check must never rely on what
   a clear gives for one. A NaN gives 0, for the normalized and integer kinds, as in Step 9.
4. **Into the bytes the way Step 11 takes them out.** The texel starts as `blockBytes` zero bytes, so that the bits no
   component has are 0. In a packed word the components go from the last to the first, each cut to its own bits before
   it is shifted into place (the figure): a negative number's two's complement has every bit above its own set, which
   would [[spill]] into its neighbours. Not packed, each component's bytes go at its offset, low byte first.
5. **One rule, two directions.** What `EncodeTexel` writes is what `DecodeTexel` reads: the round trip test decodes
   random texels of every covered format and encodes them again, and they must come back as the same bytes.

@figure pack_walk

@plan
1. Call `FindFormat`, then Step 12's helper; if the helper gives an error, return it.
2. Start four raw numbers at zero. For each of the `componentCount` components, take the number from the `TexelValue` slot of its name, and the
   largest number of its width.
3. By its `NumericFormat`: `Unorm`, 0 for a NaN, otherwise clamped to 0 to 1, times the largest, plus `0.5`, rounded
   down; `Srgb`, the same of the light encoded with the sRGB curve, but the A component not encoded; `Snorm`, 0 for a
   NaN, otherwise clamped to -1 to 1, times the largest positive number, rounded a half away from 0, kept as the bits of
   an `int64_t`.
4. `Uscaled` and `Uint`: 0 for a NaN, otherwise rounded with `std::nearbyint` and clamped to 0 and the largest.
   `Sscaled` and `Sint`: the same, clamped to -2^(bits - 1) and 2^(bits - 1) - 1, kept as the bits of an `int64_t`.
5. `Ufloat`: `FloatToSmallFloat` of the number made a `float`, with 5 exponent bits, the rest mantissa, no sign.
   `Sfloat` of 16 bits: `FloatToSmallFloat` with 5 and 10 and a sign; of 32, the bits of the number made a `float`
   (`std::bit_cast`); of 64, the bits of the `double`.
6. Make the texel: `blockBytes` zero bytes.
7. Packed: a word at 0 and a shift at 0. Over the `componentCount` components, from the last down to the first, mask its raw number to its bits,
   shift it up by the shift and add it to the word, then add its bits to the shift. Write the word as packedBits / 8
   bytes, low byte first, and return the texel.
8. Not packed: an offset at 0. For each of the `componentCount` components in order, write its raw number as bits / 8 bytes at the offset, low
   byte first, and move the offset on. Return the texel.

@rules
the format is refused by Step 12's own refusals, with the same errors | the header: "The same formats are NotSupported". The refusals' test asks `EncodeTexel` for each of the formats `DecodeTexel` refuses, and expects an error from each; refusing only the formats the table lacks fails it (renders/mutations.out).
each component is taken from the `rgba` slot of its name | the same slots as Step 12, so that what one writes the other reads. Taking them by position fails the round trip and the GPU's clear (renders/mutations.out).
UNORM: clamped to [0, 1], times 2^bits - 1, rounded a half up, worked in `double`; SRGB: the same of the encoded value, but alpha as UNORM | the header: "Normalized values are clamped and rounded as FloatToUnorm and FloatToSnorm do". The same rule as Step 9, so a decoded texel comes back as its own bytes; the test checks 0.5 as R8_UNORM is 128 (127.5, a half up). Truncating fails the round trip; not encoding the SRGB components fails the round trip and the GPU's clear (renders/mutations.out).
SNORM: clamped to [-1, 1], times 2^(bits-1) - 1, rounded a half away from 0, stored as the two's complement bits | -1 is the lowest code but one, as in Step 9; writing it as the most negative code fails the round trip (renders/mutations.out).
UINT and USCALED: rounded to the nearest whole number (`std::nearbyint`), then clamped to [0, 2^bits - 1]; SINT and SSCALED: rounded, then clamped to [-2^(bits-1), 2^(bits-1) - 1], stored as the two's complement bits | the header: "integers are rounded to the nearest whole number and clamped to the component's range" (a clear would cast them). The test checks 300 as R8_UINT is 255, -300 as R8_SINT is the byte 0x80 (-128), and -5 as R8_UINT is 0. Leaving out either clamp fails it (renders/mutations.out).
a NaN is 0 for the normalized and integer kinds, and a normalized value out of range is clamped | the header: normalized values as `FloatToUnorm` and `FloatToSnorm` (Step 9). No test encodes a NaN, or a normalized value out of range: without UNORM's NaN check every test passes (renders/mutations.out). Both are checked only by reading them.
UFLOAT and SFLOAT of 16 bits: Step 10's `FloatToSmallFloat` of the value made a `float`; SFLOAT of 32 bits: the bits of the value made a `float`; of 64 bits: the bits of the double | the header: "a value for a 32-, 16-, 11- or 10-bit float is first made a float, as a clear value is, then rounded to the nearest, a tie to even". For half floats that rounds twice, which can differ from the nearest when a value is within a float's step of a half float's tie. A 64-bit SFLOAT written as a float's bits fails the round trip (renders/mutations.out).
the bits no component has are 0 | the header: "Bits a packed word has no component for are 0". The round trip test clears those bits before it compares whole texels: anything else differs from the bytes it compares with, in `X8_D24_UNORM_PACK32` say, which uses 24 bits of 32. A packed word that starts with its top byte set fails it (renders/mutations.out).
packed: from the last component to the first, each component's bits masked to its width and shifted into the word, the shift growing by each one's bits; then the word written as `packedBits / 8` bytes, little-endian | the same order as Step 11: the bytes must come back out where `ExtractComponents` looks for them. The mask matters: two's complement of a negative number has every bit above its own set, and without the mask it [[spills]] into its neighbours. Leaving out the mask, or putting the first component in the low bits, fails the round trip (renders/mutations.out).
not packed: each component's `bits / 8` bytes at its offset, little-endian, in name order | as Step 11 reads them; writing only the component's own bytes, no mask is needed there. Not [[moving]] the offset on fails the round trip (renders/mutations.out).
what the GPU writes and reads agrees with these, to a step | the clear test checks what the GPU stored clearing an image against `EncodeTexel`, to one step of each normalized and floating-point component, one step of the code for SRGB, and exactly for integers (Step 5); the shader test checks what a shader reads from `EncodeTexel`'s bytes against `DecodeTexel` (Step 6). A format the GPU cannot clear or sample is skipped, but each test needs ten. `EncodeTexel` without the sRGB encoding fails the clear test, and `DecodeTexel` with a missing alpha of 0 fails the shader test (renders/mutations.out).

@checks

@hint
Step 12's [[helpers]] are in the same unnamed namespace, and the refusals function serves both. Add the sRGB encoding
curve and a helper that writes `count` bytes of a number at `at`, low byte first. `std::bit_cast<uint32_t>(float)` and
`std::bit_cast<uint64_t>(double)` give the bits of a float. A negative `int64_t` cast to `uint64_t` keeps its two's
complement bits, which is what the mask then cuts.

@pseudo
EncodeTexel(format, value):
    f = FindFormat(format)
    if Unsupported(format, f) gives an error: return it
    raw = four zeros
    for each component c:
        x = value.rgba[Slot(c.name)];  top = Mask(bits)
        Unorm:  0 if NaN, else floor(clamp(x, 0, 1) * top + 0.5)
        Srgb:   l = 0 if NaN, else clamp(x, 0, 1)
                floor((l if c is A, else EncodeSrgb(l)) * top + 0.5)
        Snorm:  r = 0 if NaN, else clamp(x, -1, 1) * Mask(bits - 1)
                floor(r + 0.5) if r >= 0, else -floor(-r + 0.5)
        Uscaled, Uint: 0 if NaN, else clamp(nearbyint(x), 0, top)
        Sscaled, Sint: 0 if NaN, else clamp(nearbyint(x),
                                   -2^(bits-1), 2^(bits-1) - 1)
        Ufloat: FloatToSmallFloat(float(x), 5, bits - 5, false)
        Sfloat: 16: FloatToSmallFloat(float(x), 5, 10, true)
                32: the bits of float(x);  64: the bits of x
        raw[i] = that, as a uint64_t
    out = blockBytes zero bytes
    if f.packedBits != 0:
        word = 0;  shift = 0
        for i from the last component down to the first:
            word |= (raw[i] & Mask(bits)) << shift;  shift += bits
        WriteLittle(out, 0, packedBits / 8, word);  return out
    at = 0
    for each component: WriteLittle(out, at, bits / 8, raw[i]);
                        at += bits / 8
    return out

@mine

@seen All eleven: every covered format round trips through random texels, and integers out of range are clamped; the
GPU's clears match `EncodeTexel` to a step; a shader reads what `DecodeTexel` says; and each depth format the GPU can
use (one at least) reads back as the 0.25 it was cleared to.

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 49)
TestEngine.bat 49
REM this lesson and every one before it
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

**Done when** all 11 pass, and `TestEngine.bat 49 upto` passes too. Three need a GPU; on a machine without one they
are skipped, and say so. A format the GPU cannot clear or sample is left out of those tests; the clear and sample tests
still need ten formats each, the depth test one.

@box At work
A test that compares pixels needs two things from this lesson: the bytes of the reference written by the same rules
the GPU reads, and a tolerance that is the format's own, one step for normalized and floating-point components, one
step of the code for SRGB and none for integers (Step 5), not one number for every format. A tolerance wider than that hides bugs; a tighter one
fails on a correct GPU that rounds the other way. Lesson 53 is about choosing tolerances.
@end

# Going deeper

@details Why SNORM has two minus ones
With b bits, two's complement runs from -2^(b-1) to 2^(b-1) - 1: one more number below zero than above it. Dividing by
2^(b-1) - 1 makes 1.0 exact and 0 exact, and leaves the lowest number just below -1. The codes used, -127 to 127 of 8
bits, are symmetric, so v and -v are written as c and -c; -128 is left over, and reading it as -1 keeps every read in
[-1, 1]. The cost is one wasted code.
@end

# Where this shows up next

- [Lesson 50](lesson:50) asks the device what it can do with each format before using it.
- [Lesson 51](lesson:51) is compressed formats, read a block at a time.
