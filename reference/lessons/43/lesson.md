lesson: 43
title: Depth precision and reverse-Z
emoji: 🎯
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, thirty of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 42, about ten minutes. A colleague's bindless table is full in its first frame: before you open a
hint, say how long a removed texture's slot waits.

@fixit 42a

# Before you start

@outcome
Why the depth [[buffer]] cannot tell two [[surfaces]] apart far away, and why reversing depth, near at 1 and far at 0,
mends it in a float depth [[buffer]] and not in a 24-bit one. Worked out in float32, the arithmetic a GPU does, with
numpy on the CPU (numpy is a Python library for arithmetic on many numbers at once; you need not install it, as its
outputs are on the page): the depth at each distance, and the step in distance at which two [[surfaces]] start to get
different depths, standard and reversed, in each kind of [[buffer]]. Drawn by the GPU: a picture, made by your shader,
of what each convention can tell apart at every distance. Then you work the maths with numbers, and write the shader
yourself, with no lines given, until the six checks in `shader-specs/lesson43.spec` pass.

**Time:** about an hour and a quarter. Ten minutes of warm-up, thirty of reading with measurements, then six questions
and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The depth buffer does not store distance {background}

A vertex shader writes four numbers, x, y, z and w, and the GPU divides x, y and z by w (Lesson 24, Step 1). A
perspective projection puts a point's distance in front of the camera into w, so far things come out small. The z left
after the division is the point's depth. The depth [[buffer]] keeps one depth per pixel, of the nearest [[surface]]
drawn so far, and the depth test compares each new fragment's depth with it (Lesson 21, Step 19).

Take a [[surface]] at distance d, the near plane at n and the far plane at f (the nearest and the farthest
distance the camera draws). Vulkan's depth, from 0 at the near plane to 1 at the far one, is

```
depth = f / (f - n) - f n / ((f - n) d)        a constant plus a constant over d: a + b / d
```

Worked out in float32, the 32-bit format a GPU computes in, with n = 0.1 and f = 1000, at a few distances. Reversed
is the other way round, 1 at the near plane and 0 at the far one. The tables of Steps 1 and 3 come from numpy's
float32 on the CPU, which rounds every result to the nearest value; Step 4 has the GPU's own picture:

@terminal renders/make.out 1-9

By 1 unit, a thousandth of the way to the far plane, standard depth is already 0.90; by 10 it is 0.99. Everything
from 10 to 1000 shares the last hundredth of the range.

The figure puts the distance on a log axis: each step across multiplies the distance by the same factor, so 0.1, 1,
10, 100 and 1000 are equally far apart.

@figure curve

## Step 2 · Floats crowd near 0 {background}

A float32 is stored as 1.f × 2^e: a sign, an exponent e and 23 bits f after the point (Lesson 25, Step 7 has a
reminder box). So it has the same number of values, 2^23, between 1/2 and 1 as between 1/4 and 1/2, and as many again
in every doubling below. The gap between neighbouring values near a number x is about x times 2^-23; Lesson 25, Step 7
used the same rule for a 32-bit depth [[buffer]]'s smallest step, r = 2^(e - 23).

@figure floats

Standard depth puts the far distances near 1, where the gaps are widest: the crowding of Step 1 and the gaps of
floats add up. Reversed depth puts the far distances near 0, where the gaps are narrowest, and the two work against
each other. A 24-bit depth [[buffer]] (`VK_FORMAT_D24_UNORM_S8_UINT` in Lesson 25, Step 7's table) is different. It
stores whole numbers from 0 to 2^24 - 1 for depths 0 to 1, evenly spaced. So the crowding of Step 1 stays, whichever
way round depth runs.

## Step 3 · What a depth buffer can tell apart, counted {background}

Two [[surfaces]] get different depths only if the two depth values differ. For every distance a float32 can hold from
d to 1.01 d, the average distance between neighbouring [[surfaces]] that get different depths, counted in numpy:

@terminal renders/make.out 10-17

The tables write the unit of distance as m. At 500 units, a float32 [[buffer]] with standard depth tells [[surfaces]]
apart only 0.15 apart; reversed, 0.000037, about the 0.0000305 gap between neighbouring float32 distances at 500.
Reversed depth is nearly as fine as the distance itself. A 24-bit [[buffer]] is the same as float32 with standard
depth, reversed or not: its steps are even, so turning the range round changes nothing. So reverse-Z is a change for
float depth [[buffers]] (`VK_FORMAT_D32_SFLOAT`); with a 24-bit one, push the near plane out instead: with the near
plane at 1, not 0.1, the 24-bit step at 500 units is 0.015, ten times finer (counted the same way in numpy, in the
maintainer's `turn/nearplane.out`).

@details Deeper: the GPU's order of operations
These numbers use `a + b / d`, the lesson's order. A GPU forms the same value as (a d + b) / d: the projection matrix
gives a d + b, and the hardware divides by w = d. The same count in that order:

@terminal renders/make.out 18-24

Standard is nearly the same; reversed differs a little at some distances, and is as fine as before.
@end

## Step 4 · The picture {background}

This lesson's shader draws Step 3 for every distance at once, in two halves: standard on the left, reversed on the
right. Across each, the distance runs from 0.1 to 1000 on a log axis. Up each, the separation eps runs from 1e-8
at the bottom to 0.1 at the top, so the second [[surface]] is at d (1 + eps). A pixel is white when the two depths
differ:

@figure axes

@image 43-right.png The lesson's picture: on the left, standard depth needs a larger separation the further away, the black rising to the right with ragged edges; on the right, reversed depth tells apart almost every separation at every distance: black in the band along the bottom, where 1 + eps rounds to 1, and in a few single columns just above it.

Each picture on this page is what `shadertool` draws on the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5): drawn again there, every pixel came out the same as the
picture shown. No other GPU has been tried, and another GPU's edges may differ. The outputs this page shows are in
`lessons/renders/43/make.out`.

@details Deeper: how the measurements were made
Four of the maintainer's scripts (not in your copy) made the numbers on this page: `measure43.py`, whose output is
`make.out`; `turn/variants.py`, which makes each mistake Step 11's answer lists, one at a time, and runs the checks on
it; `turn/picture.py`, which reads the pictures `turn/variants.py` drew; and `commands.py`, which types the page's
`shadertool.bat` commands as printed, whose output is `commands.out`. `turn/questions.py` works Step 10's answers in
numpy, and `turn/nearplane.py` Step 3's 24-bit count with the near plane at 1. Each script that runs `shadertool`
records that every run had the validation layer (Lesson 10, Step 5: the layer that checks every call against Vulkan's
rules). A render with `--strict` exits with an error on any validation
error; a run with `--check` counts a validation error as one more failing check, so its total would not read "of 6".
Every render was made with `--strict` and exited without an error, every total reads "of 6", and the commands reported
no validation error. `make.out`'s sections "the validation layer of the runs above" and "the GPU (shadertool --info)"
name the layer, 1.4.357, and the GPU.
@end

The ragged edges are the rounding: whether two depths land on the same float depends on where the rounding
boundaries fall. Measured over bands of 16 columns, the separation above which every row is at least 99 per cent
white:

@terminal renders/make.out 25-34

Standard needs 3e-7 of the distance near the camera and 2e-4 at 398 units. Below 2^-24, about 6e-8, 1 + eps rounds to
1 in float32 when a result is rounded to the nearest value. So d2 is d itself, and no depth could tell them apart, in
either half. That is the band along the bottom. Reversed needs nothing more than that at four of the five distances.
Ten columns of the right half are black up to a separation of about 1.8e-7: there d (1 + eps) is the very next float
after d, and the two can round to the same depth (worked in numpy's float32; which columns do depends on how `pow` and
the division round). The one band that contains such a column, at 63, reads 1.9e-7. The first two lines compare the
picture with the same arithmetic in numpy's float32: a few hundred pixels differ, because the GPU's `pow` and division
need not round as numpy does. Vulkan allows a division to be off by 2.5 ULP, units in the last place: a ULP is the gap
between one float and the next (Lesson 14, Step 3's Deeper box).

@details Deeper: Vulkan does not promise rounding to the nearest
Rounding to the nearest value is what numpy does and what the course's GPU did here; Vulkan does not promise it. This
shader declares no rounding mode (SPIR-V's `RoundingModeRTE`, to nearest, or its towards-zero counterpart). Without
one, in the words of Vulkan-Docs 1.4.357, a sum is "correctly rounded with implementation-defined
rounding mode": the value just above the exact result or the one just below, and "Which value is chosen is
implementation-defined". By the same arithmetic a GPU that rounds towards zero would draw the band up to 2^-23, twice
as high in separation. No such GPU was measured; the four pixels the checks read are all above 2^-23.
@end

## Step 5 · Reversing afterwards is not reversing {background}

Reversed depth must come from the projection itself: `a` and `b` chosen so that `a + b / d` is 1 at the near plane
and 0 at the far one. Computing standard depth first and taking `1 - depth` gives the same numbers in exact
arithmetic, and none of the benefit:

@image 43-flip.png The same picture with the right half computed as 1 - standard depth: it is the left half again.

`1 - 0.9999` is computed from a 0.9999 that was already rounded where floats are sparse; the subtraction cannot bring
back what the rounding lost.

## Step 6 · What a renderer changes {background}

In a renderer, reversed depth is three changes, none of them in this lesson's shader:

- the projection matrix's depth terms, which give `a` and `b` of Step 5;
- the depth [[buffer]] cleared to 0 instead of 1, since 0 is now the far plane;
- the depth test flipped, `VK_COMPARE_OP_GREATER` (or `VK_COMPARE_OP_GREATER_OR_EQUAL`) instead of
  `VK_COMPARE_OP_LESS`. This is pipeline state: Lesson 21, Step 19's `SetDepthTest(true, VK_COMPARE_OP_GREATER)`.

With the far plane at infinity,
the reversed depth is simply n / d (arithmetic: as f grows, `a` goes to 0 and `b` to n). Two traps. The viewport's
depth range, `minDepth` and `maxDepth`, maps the divided z onto the stored depth (Lesson 24, Step 5); swapping it to
`minDepth = 1, maxDepth = 0` is Step 5's 1 − z, applied after the rounding. And depth bias, the small amount the
pipeline adds to every depth of a triangle (Lesson 25, Step 6), must change sign. None of these changes or traps was
measured here: this lesson's shader draws no scene.

## Step 7 · The checks, measured {background}

The checks draw the picture 512 by 256. They read four pixels, each where the lesson's picture is one colour over a
7 by 7 patch:

- far away with a small separation on the left;
- a separation of about 1e-6 on the right;
- near with a large one;
- near with a small one on the left.

And they read the mean brightness of a region, the right part of the left half from just above the bottom band up to a
separation of about 5e-5. At each, the lesson's picture and four wrong ones:

- reversed as 1 − standard (Step 5);
- a linear depth, which is not what a projection gives;
- standard depth in both halves;
- the distance on a straight axis instead of a log one.

@terminal renders/make.out 35-42

Run through the checks, with a sixth that looks for a division in SPIR-V, the compiled form of a shader (Lesson 17,
Step 2):

@terminal renders/make.out 43-48

Each wrong picture fails at least one check. The fourth pixel, near the camera with a small separation, is there for
the straight axis: at the other three pixels it draws the lesson's colours. The region is there for a distance axis
that is not doubled, u = x, one range across the whole picture: it draws the right half's pixel white, as the
lesson's picture does.

@details Deeper: why the reversed check sits so far above the band
The reversed check reads a separation of about 1e-6, not a smaller one nearer the band, because of the GPU's division.
There the two depths differ by at least 10 float steps. Lower down, at a separation of 1e-7, they differ by one or two,
and a division off by 2.5 ULP could make them equal: on another GPU a correct shader could draw that pixel black. (A
float32 model with one of the two divisions off by one ULP did, at 35 of the 49 pixels of the patch; on the course's
GPU the pixel comes out white. The maintainer's `turn/picture.out` has both.)
@end

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Draw Step 4's picture: standard depth on the left, reversed on the right, white where the float depths of d and
d (1 + eps) differ.** Part 3 puts
the maths together, has you work it with numbers, and then leaves the shader to you. The checks draw `shadertool`'s
[[quad]], the flat square that fills the picture, and read Step 7's pixels and region; Step 12 has the command that
runs them. To look at your own picture exactly as the checks see it, write it to a file and open `mine.png`:

```
shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png
```

# Part 3 · Work it out

From here this lesson gives no lines. It gives the maths whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it draws what the maths says. A hint and the answer wait behind each question
and the task.

## Step 9 · The picture's maths, whole {background}

Steps 1 to 5 each gave one piece. Put together, one pixel of the picture is worked out like this, with the near plane
at n = 0.1 and the far plane at f = 1000:

```
half    standard where x < 0.5, reversed from x = 0.5 on
u       2x in the left half, 2x - 1 in the right: 0 to 1 across its own half
d       n × (f / n)^u: the distance, n at u = 0 and f at u = 1
eps     10^(-8 + 7 × (1 - y)): 1e-8 at the bottom, 0.1 at the top
d2      d × (1 + eps): the second surface, a fraction eps further away
z1, z2  a + b / d and a + b / d2, in float32, with the half's own a and b
colour  white where z1 ≠ z2, black where z1 = z2
```

and the two halves' constants, the projection's depth terms:

| Half | a | b | Depth at the near plane | Depth at the far plane |
|---|---|---|---|---|
| standard | f / (f − n) | −f n / (f − n) | 0 | 1 |
| reversed | −n / (f − n) | f n / (f − n) | 1 | 0 |

@figure model

Every symbol:

| Symbol | What it is |
|---|---|
| `x`, `y` | where the pixel is, as a fraction of the picture: `x` 0 at the left edge, `y` 0 at the top (the [[quad]]'s `v_uv`) |
| `n`, `f` | the near and far planes' distances, `kNear` and `kFar` |
| `u` | how far across its own half the pixel is, 0 at the half's left edge and 1 at its right |
| `d` | the first [[surface]]'s distance |
| `eps` | the separation, as a fraction of the distance |
| `d2` | the second [[surface]]'s distance |
| `a`, `b` | the depth's two constants, one pair for each half |
| `z1`, `z2` | the two [[surfaces]]' depths, as float32 rounds them |

Each part, and what it does to the picture:

- **`u` starts again at 0 in the right half**: each half runs the whole range of distances on its own, so the two
  halves have the same distances column for column, and can be compared.
- **A log axis** (Step 1): on a straight axis, everything
  from 10 to 1000 would be the right 99 per cent of each half (Step 1), and the near distances would get a few
  columns.
- **`1 - y`**: `y` is 0 at the top, and the small separations go at the bottom, where Step 4's black starts.
- **`eps` scales the distance**: a separation of 1e-7 means one ten-millionth of the distance, the same fraction at
  every distance, which is what lets the picture show how the step grows with distance.
- **`a + b / d`** is Step 1's depth, a constant plus a constant over the distance (Step 3's Deeper box counts the
  GPU's order, (a d + b) / d, too). The sixth check looks for the division, `OpFDiv`, in the compiled shader:
  perspective depth is a division, and a depth with none is not a projection's. A linear depth written as
  `(d - n) / (f - n)` has a division too: the first check and the region catch it instead.
- **The reversed half has its own `a` and `b`**: Step 5 showed why `1 − z` cannot stand in for them.
- **`≠`, exactly**: a depth test compares stored values. Two [[surfaces]] with the same value cannot be told apart,
  whatever their distances; two with different values can, however small the difference. A tolerance would hide the
  very differences reversed depth keeps.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.9501 0.0005
**Standard depth at 2 units.** With n = 0.1 and f = 1000, what is the standard depth of a [[surface]] 2 units away?
Four decimals.
@hint
Work out `a` and `b` for the standard half first, then `a + b / 2`.
@worked
`a = 1000 / 999.9 = 1.0001`, `b = -100 / 999.9 = -0.10001`, and `a + b / 2 = 1.0001 - 0.050005 = 0.9501`: 2 units,
a five-hundredth of the way to the far plane, already has 95 per cent of the range below it. A linear depth,
`(d - n) / (f - n)`, would give 0.0019 here; that is the mistake the first check catches, at a pixel far away where
the linear depth tells the two [[surfaces]] apart and the projection's cannot.
@end

@question 0.0499 0.0005
**Reversed depth at 2 units.** The same [[surface]], with the reversed half's constants. Four decimals.
@hint
The reversed constants are in Step 9's table. Then `a + b / 2` again.
@worked
`a = -0.1 / 999.9 = -0.00010001`, `b = 100 / 999.9 = 0.10001`, and `a + b / 2 = -0.00010001 + 0.050005 = 0.0499`. It
is `1 - 0.9501`: in exact arithmetic reversed depth is standard depth turned round, which is why Step 5's `1 - z`
looks right on paper. The difference is only in where float32 rounds: 0.0499 is a small number, where floats are close
together, and `1 - 0.9501` is worked out from a 0.9501 already rounded where they are far apart.
@end

@question 15101 100
**How many depths, from 100 units to the far plane.** Standard depth at 100 units is 0.9990999 (Step 1's table) and
at the far plane, 1000 units, it is 1. Between 1/2 and 1 float32 has 2^23 values, evenly spaced. About how many
different standard depths are there for every distance from 100 to 1000? Type the number without a comma.
@hint
First the gap between neighbouring float32 values between 1/2 and 1: half a unit shared by 2^23 values. Then how many
such gaps fit between 0.9990999 and 1.
@worked
The gap is `0.5 / 2^23 = 2^-24 = 0.0000000596`, and `(1 - 0.9990999) / 2^-24 = 0.0009001 × 16777216 = 15101`
gaps, so about 15101 values. Counted in numpy, over all 28,442,625 float32 distances from 100 to 1000: 15102
different standard depths: 15101 gaps, and one value more than there are gaps. Nine hundred units share them: that is
why the first check's pixel, far away on the left, gets the same depth for both [[surfaces]]. A 24-bit [[buffer]] gets
15102 too, and so does `1 - z`, one value for each value of z it was made from; reversed depth gets 24,060,815.
Taking the gap as 2^-23, the gap from 1 to the next float up, gives 7,551, half as many.
@end

@question 0.0238 0.001
**The step at 200 units.** How fast standard depth changes with distance at 200 units is `f n / ((f − n) d²)` per
unit, the size of the slope of `a + b / d` (Going deeper has why). Neighbouring float32 values there are 2^-24 apart,
as in the last question. How far must a [[surface]] be [[moved]], in units, for its depth to change by one float32 step?
@hint
Work out the slope at d = 200 first. Then: how many units of distance make one gap of depth?
@worked
The slope is `100 / (999.9 × 40,000) = 0.0000025` per unit, and `0.0000000596 / 0.0000025 = 0.0238` units. Counted in
numpy as Step 3 counts, over every float32 distance from 200 to 202, the average step is 0.0241. With the slope's `d²`
the step grows as the square of the distance: at 500 it is 0.15, Step 3's figure. Taking the gap as 2^-23 gives
0.0477, twice as much; leaving out the square gives 0.00012, two hundred times too small.
@end

@question 28 0.5
**The black band along the bottom.** In float32, `1 + eps` rounds to exactly 1 when eps is below 2^-24 (Step 4), and
then d2 is d and no depth could tell them apart. The picture has 256 rows, row 0 at the top, and the pixel in row r has
`y = (r + 0.5) / 256`. How many rows along the bottom are black in both halves?
@hint
Find the row where `10^(-8 + 7 × (1 - y))` falls below 2^-24, about 5.96e-8, that is where `-8 + 7 × (1 - y)` falls
below `log10(2^-24) = -7.2247`. Then count the rows from there to row 255.
@worked
`-8 + 7 × (1 - y) < -7.2247` gives `1 - y < 0.11076`, `y > 0.88924`, `r + 0.5 > 227.64`: rows 228 to 255, 28 rows.
Measured in the lesson's picture: every pixel of rows 228 to 255 is black in both halves, and row 227, where eps is
6.016e-8, just above 2^-24, has white pixels in both (44 and 246). The second check reads row 180, eps 1.2e-6, 48 rows
above the band (Step 7's Deeper box says why so far up). Taking the edge as 2^-23, the gap from 1 to the next float
up, gives 39 rows, a wider band than the picture has. Here 1 + eps rounds to the nearest float, and it is nearer 1
than 1 + 2^-23 only while eps is below half the gap, 2^-24. (By the same arithmetic, 39 is what a GPU that rounds
towards zero would draw: Step 4's Deeper box says why Vulkan allows it. None was measured.)
@end

@question 661 5
**Where the first check is.** Pixel (244, 216) of the 512 by 256 picture: what distance d is its column, in units?
Use the pixel's centre, x = 244.5 / 512.
@hint
It is in the left half, so `u = 2x`. Then `d = 0.1 × 10,000^u`, since f / n is 10,000.
@worked
`x = 0.4775`, `u = 0.9551`, and `d = 0.1 × 10,000^0.9551 = 661`. Where all four pixels are, worked out the same way:

@terminal renders/make.out 49-53

At 661 units the separation of 1.2e-7 is 0.00008 units, and Step 3's steps say standard depth there needs far more:
the pixel is black. Using the pixel's corner, 244 / 512, gives 649; leaving out the doubling, `u = x`, gives 8.1;
a straight axis, `n + (f − n) u`, gives 955.
@end

## Step 11 · Your shader {think}

@practice
**Draw Step 9's picture.**

- standard depth in the left half, reversed in the right, each with its own two constants;
- across each half, the distance on a log axis from `kNear` to `kFar`;
- up the picture, the separation, a power of ten from 1e-8 at the bottom to 0.1 at the top;
- white where the two [[surfaces]]' depths differ, compared exactly, black where they are the same.

Mark the second distance and the two depths `precise`. It keeps the operations in the order written, and stops the
compiler rearranging them or fusing a multiply and an add into one step that rounds once. The input is the [[quad]]'s
`v_uv`, as Lesson 03, Step 7 declared it, the push-constant block is Lesson 04's, and the lesson's two constants
follow; start a file with them:

```
#version 450

layout(location = 0) in vec2 v_uv;       // where on the quad: 0 to 1 across, 0 to 1 down

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // the camera position, world space, in .xyz
    vec4  u_light;    // the light position, world space, in .xyz
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

const float kNear = 0.1;      // the near plane's distance
const float kFar  = 1000.0;   // the far plane's distance
```

The [[quad]] has only `v_uv`: its vertex shader writes nothing else, and declaring an input it does not write here,
`v_normal` for one, even without reading it, is a validation error. Measured with `v_normal` at location 1 and
validation layer 1.4.357, the layer reports `VUID-RuntimeSpirv-OpEntryPoint-08743`. Then shadertool's messenger, which
receives the layer's messages, answers `VK_FALSE`, so the layer lets the call go on (Lesson 10, Step 5) and the
picture is still drawn; and the checks gain a seventh line, "The shader runs without validation errors", which fails:
6 of 7. Then write `main` yourself, and run the checks with Step 12's command.

The checks test the places where this picture goes wrong, each at one pixel or in the compiled shader:

- **far away on the left, a separation of about 1e-7**: standard depth gives both [[surfaces]] the same value, black.
  A depth that is not a projection's tells them apart here;
- **the right half, 136 units away, a separation of about 1e-6**: reversed depth tells them apart, white. Turning
  standard depth round afterwards does not;
- **near the camera, a separation of about 0.2 per cent**: white in any depth;
- **near the camera on the left, a separation of about 1e-6**: white, because on a log axis this column is less than
  half a unit away;
- **the right part of the left half, 32 to 980 units away**, from just above the band up to a separation of
  about 5e-5: mostly black, a mean brightness between 0.03 and 0.25. Each half runs the whole range of distances;
- **the compiled shader**: a division, `OpFDiv`.

**Done when** all six pass. Step 12 lists every check and what it measures.
@hint
Work from the pixel to the colour, as Step 9's figure does, one line for each row of the maths: which half, how far
across it, the distance, the separation, the second distance. Then the two constants, each chosen by the half, and
the two depths. The colour comes last, from one comparison. If the right half comes out like the left, look at where
its constants come from; if a check near the camera fails, look at the distance axis.
@answer
```
void main()
{
    bool reversed = v_uv.x >= 0.5;                          // the right half
    float u = fract(v_uv.x * 2.0);                          // across the half: 0 at its left edge, 1 at its right
    float d = kNear * pow(kFar / kNear, u);                 // the distance, on a log axis
    float eps = pow(10.0, -8.0 + 7.0 * (1.0 - v_uv.y));     // the separation: 1e-8 at the bottom, 0.1 at the top
    precise float d2 = d * (1.0 + eps);                     // the second surface, a little further away
    float a = reversed ? -kNear / (kFar - kNear) : kFar / (kFar - kNear);              // reversed: 1 at the near plane,
    float b = reversed ? kFar * kNear / (kFar - kNear) : -kFar * kNear / (kFar - kNear);   // 0 at the far one
    precise float z1 = a + b / d;
    precise float z2 = a + b / d2;
    out_color = vec4(vec3(z1 != z2 ? 1.0 : 0.0), 1.0);      // white: told apart; black: the same depth
}
```

Each line, and why it is written that way:

- **`fract(v_uv.x * 2.0)`**: `fract(x)` is the part after the point (Lesson 07, Step 13), so this runs 0 to 1
  across the left half, and again across the right. So each half runs the whole range of distances.
- **`kNear * pow(kFar / kNear, u)`**: `pow(x, n)` is x to the power n (Lesson 09, Step 3). `kNear` at `u = 0`, `kFar` at
  `u = 1`, and the same factor for every step between: the log axis.
- **`1.0 - v_uv.y`**: `v_uv.y` is 0 at the top, and the small separations go at the bottom.
- **`precise`**: the compiled shader marks every operation that goes into the three `precise` values, the distance
  and the separation included, with the NoContraction decoration. NoContraction forbids rearranging and fusing them
  (`lessons/renders/43/commands.out`: 11 operations in the answer, none without `precise`). On the course's GPU the
  picture is the same without it (measured: no pixel differs); another GPU's compiler need not leave the arithmetic
  alone. It does not make the division exact: Step 4's 2.5 ULP still applies.
- **Two constants each chosen by the half**: `reversed ? ... : ...` picks one of two values, both constants, so no
  branch is needed. `kFar / kNear` and the constants' own divisions divide constants, which the compiler works out
  once, so the only divisions left in the compiled shader are the two `b / d` (`commands.out`: 2 `OpFDiv`).
- **`z1 != z2`**: the comparison a depth test makes, exactly.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, with the region's means and the pixel counts in `turn/picture.out`; not in
your copy):

- **reversed as 1 − standard**, the standard constants and then `1.0 - z` in the right half: 5 of 6. The right half
  is the left half again, and the second check's pixel, (456, 180), is black.
- **standard depth in both halves**: 5 of 6, the same pixel black.
- **a linear depth**, `(d - kNear) / (kFar - kNear)`, turned round in the right half: 4 of 6. Far away on the left,
  (244, 216), is white, and the region is all white, mean 1.0.
- **the halves swapped**: 3 of 6: (244, 216), (456, 180) and the region, mean 0.99.
- **no `fract`**, `u = v_uv.x * 2.0`: 5 of 6. The right half runs from 1000 units to ten million, past the far
  plane, and (456, 180) is black. **`u = v_uv.x`**, not doubled: 5 of 6. Each half covers only part of the range: the
  region's columns lie at 2 to 10 units, and the region is mostly white, mean 0.57: that is what the region
  check is for.
- **the distance on a straight axis**, `mix(kNear, kFar, u)`: 4 of 6. The fourth check, (40, 180), fails: there the
  column is 158 units away, and black; and the region is all but black, mean 0.02. **The distance axis the other way
  round**, far on the left: 3 of 6.
- **the separation upside down**, `v_uv.y` in place of `1.0 - v_uv.y`, or **on a straight axis**, `mix(1e-8, 0.1,
  1.0 - v_uv.y)`: 4 of 6 each. (244, 216) gets a large separation and is white, and so does most of the region, mean
  0.86, or all of it, mean 1.0.
- **the separation added, not scaled**, `d + eps`: 4 of 6. At 136 units, adding 0.0000012 units leaves the distance
  as it was, since float32's own step there is 0.000015, and (456, 180) is black; the region is black too, mean 0.0001.
- **a tolerance in the comparison**, `abs(z1 - z2) > 1e-6`: 3 of 6. The differences reversed depth keeps are smaller
  than the tolerance: (456, 180), (40, 180) and the region are black.
- **no `precise`**: passes all six, and no pixel differs from the answer on the course's GPU, so no check can see it.
  Keep it anyway: on another GPU's compiler it is what stops the arithmetic being rearranged or fused; none was tried
  here.
- Not a mistake: **the GPU's order**, `(a * d + b) / d`, passes all six. 3,725 of the 131,072 pixels differ from
  the answer, 3,437 of them in the left half, and nine in ten (3,461) within 3 pixels of an edge between black and
  white, where the rounding decides.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson43.spec --verbose
```

@tests
Far away, standard depth cannot tell them apart | pixel (244, 216): 0 0 0
Reversed, a separation of 1e-6 is told apart | pixel (456, 180): 255 255 255; at a separation of 1e-7 the two depths would differ by only one or two float steps
Near, and far apart, both tell them apart | pixel (40, 60): 255 255 255
Near, standard depth tells apart a separation of 1e-6 | pixel (40, 180): 255 255 255; with the distance on a straight axis it is 158 units away, and black
Far on the left, standard depth needs large separations | the region x 160 to 255, y 120 to 226 has a mean brightness between 0.03 and 0.25 (0.12); a distance axis that is not doubled gives 0.57
Depth comes from a division | `OpFDiv`

@box At work
Z-fighting, two [[surfaces]] flickering through each other (Lesson 25, Step 6), is the symptom of Step 3. A test that
renders two [[surfaces]] close together at a few distances, as Step 4's picture does at all of them, is how a renderer
checks its depth setup. The numbers to know: with standard depth in a float or 24-bit [[buffer]], the separation
needed grows with the square of the distance. With reversed depth in a float [[buffer]], it stays at about
the float precision of the distance itself.
@end

# Going deeper

@details Why the square of the distance
The depth's change for a small change in distance is the derivative of a + b / d, which is -b / d². A fixed step in
depth, the [[buffer]]'s smallest, is therefore a step in distance that grows as d². Step 3's standard column shows it:
from 100 to 500 units the distance grows 5 times and the step 25 times, 0.0060 to 0.15: 5².
@end

# Where this shows up next

- [Lesson 44](lesson:44) is about transparency and the order in which [[surfaces]] are drawn.
