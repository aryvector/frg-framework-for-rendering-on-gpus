lesson: 28
title: Samplers and filtering
emoji: 🔬
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty-five of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 27, about ten minutes. A colleague's blue icon has a greyish line down both sides: before you
open a hint, work out which two texel centres a linear sample reads at the icon's right edge, and at its left.

@fixit 27a

# Before you start

@outcome
What a sampler's filter does with the texels around a coordinate: nearest takes one, linear blends four. Which of the
sampler's filters applies depends on whether the texture is drawn larger or smaller than it is. Measured on the
course's GPU: the half texel every hand-written filter must subtract, and how close a filter written by hand comes to
the GPU's (within one level of 255). And a floor drawn to the horizon with five samplers, where minification goes
wrong and anisotropic filtering puts it partly right. Then you write linear filtering by hand, with no lines given,
until the thirteen checks in `shader-specs/lesson28.spec` and the one in `shader-specs/lesson28-6x4.spec` pass.

**Time:** about an hour and a half. Ten minutes of warm-up, forty-five of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two filters, one picture {background}

Four words from earlier lessons come first, because every line of this one uses them.

- A *texel* is one element of an image, as a pixel is one element of the screen (Lesson 26, Step 1). An image 8 wide
  and 8 high has 64 texels, in columns 0 to 7 from the left and rows 0 to 7 from the top.
- A *texture* is an image a shader reads. In GLSL it is `uniform sampler2D u_tex`, and `texture(u_tex, uv)` reads it
  at a coordinate `uv` from 0 to 1 on each axis, whatever the image's size (Lesson 27, Step 1). Vulkan's specification
  calls the two numbers (s, t): s across, t down.
- A *sampler* is the small object that says how a shader reads an image: how it combines the texels around a
  coordinate, and what happens past the edge. It holds no image data (Lesson 26, Step 10).
- A *level* is one of the 256 values, 0 to 255, that one channel's byte holds (Lesson 04, Step 6).

Lesson 27 was about the coordinate, and what a sampler does with one outside the image. This lesson is about what it
does inside.
A {{filter|texture-filter|filter,filters,filtering|What a sampler does with the texels around a coordinate: nearest takes the one the coordinate lies in, linear blends the nearest centres by distance.}}
is what a sampler does with the texels around a coordinate. There are two:

- *nearest* takes the one texel the coordinate lies in: on an image 8 wide, column floor(s × 8) (Lesson 27, Step 1);
- *linear* blends the texels nearest the coordinate by how close it is to each (Lesson 27, Step 2); Steps 2 to 4 take
  it apart.

`texels.png` (Lesson 27, Step 1: 8 by 8, texel (i, j) is rgb(16 + 32 i, 16 + 32 j, 96)) drawn over 256 by 256 pixels,
32 pixels to a texel, with each:

@image 28-nearest.png,28-linear.png texels.png over 256 by 256: nearest filtering on the left, 64 flat squares; linear on the right, a smooth blend in which the squares are gone.

Along row 100, the red channel (which counts columns):

@terminal renders/make.out 1-4

Nearest keeps each texel's red for 32 pixels and jumps 32 levels at once. {os|Linear climbs one level a pixel.|Linear climbs 32 levels in the same 32 pixels: here two levels at every second pixel.} It is flat
only in the first 16 pixels and the last 16: half a texel at each end, where there is nothing further out to blend
with. Step 4 says why, and Step 5 why {os|pixel 239 already shows 240|pixel 16 still shows 16 and pixel 239 already shows 240}. The choice of filter is a choice of picture, not of
quality. Nearest is right for pixel art, and for anything whose texels are numbers rather than colours, such as
material [[ids]]. Linear suits anything meant to look smooth.

## Step 2 · Where a texel's colour lives {background}

A texel is a small square, and its colour belongs to its centre. On an image 8 wide, the centre of column i is at
s = (i + 0.5) / 8 (Lesson 27, Step 1). Linear filtering blends the two centres either side of the coordinate, so the
position that matters is measured from centres, not from the image's corner. Every quotation on this page is from
Vulkan's specification, Vulkan-Docs 1.4.357; the passages are in `lessons/renders/28/quotes.excerpt.txt`. The
specification first turns the coordinate into texels, u = s × the width (0 at the left edge, 8 at the right on an
image 8 wide), then works from u − 0.5:

@figure centres

In the specification's words, the two texels are i0 = floor(u − shift) and i1 = i0 + 1, where "shift = 0.5" for an
ordinary image. The weight of the second is α = frac(u − shift).

- `floor(x)` is the whole number at or below x (Lesson 07, Step 2): floor(1.3) is 1, and floor(−0.3) is −1.
- frac(x) is the specification's x − floor(x): how far x is past that whole number. frac(1.3) is 0.3, and
  frac(−0.3) is 0.7.

Down the image, the same with t, the height, v = t × the height, j0, j1 and the weight β.

## Step 3 · Four texels, three mixes {background}

In two dimensions there are four centres around the coordinate, and each gets a weight from both axes. The
specification: the weights are "(1 - α)" for i0 and "α" for i1 across, "(1 - β)" and "β" down, and the result is the
sum of each texel times its two weights. Written as three blends, the same arithmetic:

@figure four

Each blend is `mix(a, b, t)`, Lesson 04, Step 5's built-in: a × (1 − t) + b × t, which is a at t = 0 and b at t = 1.
Blending across first and then down, or down first and then across, gives the same result: each texel's share is the
product of its two weights either way. And each colour channel is blended on its own, with the same weights, which is
why the checks can read red for the blend across and green for the blend down.

## Step 4 · The edges, and the address mode {background}

Within half a texel of the image's edge, one of the two centres is outside the image: at the left edge, u − 0.5 is
below 0, so i0 is −1. What column −1 means is the sampler's *address mode*: what it does with a texel number outside
the image, set per axis (Lesson 27, Step 4). It applies to i0 and i1 alike.

- *Clamp to edge* makes column −1 column 0. Both texels are then column 0, and the colour is flat to the edge: Step
  1's first 16 pixels.
- *Repeat* makes column −1 column 7, the far side, which is blended in (Lesson 27, Step 2 measured it).

A filter written by hand must do the same: give each of the four texel numbers to the address mode before it reads the
texel. This lesson's checks use clamp to edge.

## Step 5 · The GPU's own arithmetic {background}

`texelFetch(u_tex, ivec2(i, j), 0)` reads texel (i, j) by its number, with no filter and no address mode (Lesson 27,
Step 6). A linear filter written by hand is four of them and three `mix`. Against the linear filter of the course's
GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)`, at three sizes:

@terminal renders/make.out 5-8

Never more than one level apart, out of 255, on this GPU. Its sampler rounds the filtered value to a whole level
before the shader sees it, and rounds a value exactly half way {os|up. In Step 1's row, 16.5 became 17 at pixel 16, and
239.5 became 240 at pixel 239.|to the even level of the two. In Step 1's row, 16.5 became 16 at pixel 16,
17.5 became 18 at pixel 17, and 239.5 became 240 at pixel 239.} The specification requires neither: on precision it says only that the weights keep
the device's `subTexelPrecisionBits` of fraction (the box below). The filter by hand is floating point, rounded only
when the picture is stored, and there a value on or near a half can go either way. At 256 by 256 that is nearly every
pixel: more than half a texel from the edges, the exact red at pixel x is x + 0.5. So the checks, whose colours were
taken from the course's GPU, allow 1.

@details Deeper: what the one level is made of
One shader can hold both filters, because `texelFetch` does not go through the sampler. Bound to a linear sampler,
the shader compares the sampler's value with the value by hand before either is stored (`precision.py`, in the
maintainer's copy). On the course's GPU:

@terminal renders/precision.out 1-8

The sampler's value is a whole level already; the value by hand is up to half a level from one. So before storing,
the two are up to half a level apart at 256 by 256 (the 0.502 is a half, to the measurement's step of 1/255 of a
level). What each filter made of the 57,344 red values from pixel 16 to 239, each exactly halfway between two levels:

@terminal renders/precision.out 9-16

{os|The sampler made every one x + 1.|The sampler took every one to the even level of the two: x where x is even, x + 1 where it is odd.} The filter by hand landed exactly on the half at 19,168 of them, a hair above it
at 38,112, and a hair below at 64. Stored in 8 bits, a hair above became x + 1 and a hair below x. On the course's
GPU, a value exactly on the half went to the even level of the two (16.5 to 16, 17.5 to 18). Vulkan allows that: a
value between two levels may be stored as either, and "Implementations should round to nearest". So red differs at
{os|7,728 pixels: the 7,664 exact halves with an even x, and the 64 below. The rest of the 14,239 pixels|20,976 pixels: the 20,960 a hair above with an even x, and 16 a hair below with an odd x. On the exact halves the two agree. The rest of the 35,461 pixels} that differ do
so in green, which is blended the same way down the rows (blue is 96 in every texel, so no blend can move it).

At 250 and 171 pixels the two values are up to 0.561 of a level apart before storing: 0.06 more than rounding to a
whole level explains. The specification says of the weights only that "the number of fraction bits retained is
specified by" `subTexelPrecisionBits`. Of that limit it says "Sub-texel values calculated during image sampling will
snap to these [[locations]] when generating the filtered results". On the course's GPU, `subTexelPrecisionBits` is 8
(`lessons/renders/28/claims.out`): 2^8 = 256 steps between two centres, where the filter by hand keeps its weights in
full floating point. Whether a weight is rounded to a step or cut is not said:

- rounded to the nearest 1/256, a weight is up to 1/512 out, and 1/512 of the 32 levels between neighbouring texels is
  0.0625: the measured 0.06 fits that;
- cut, it is up to 1/256 out: 0.125 of a level.

The measurement fits rounded weights of 8 bits; it does not prove them. A device of Vulkan 1.0 to 1.3 may keep as few
as 4 bits (the required minimum of `subTexelPrecisionBits`; a device of Vulkan 1.4 must keep 8). On `texels.png`, whose
neighbouring texels differ by 32 levels, a weight rounded to 1/16 is up to 1 level out and one cut is less than 2 out.
Once stored, with every value stored to the nearest level, the two filters could then be up to 2 levels apart either
way. Vulkan also allows a store to the farther of a value's two levels: it says only that implementations "should"
round to nearest. Then the two could be up to 2 apart with rounded weights and up to 3 with cut ones. More on a
texture with sharper steps (black beside white differ by 255). None of that can be measured here.
@end

## Step 6 · The half texel, missed {background}

The usual mistake in a filter by hand is to work from u, not u − 0.5. Against the filter of the course's GPU:

@terminal renders/make.out 9-13

@image 28-noshift.png The filter by hand without the half texel, 256 by 256.

Every pixel shows the colour from 16 pixels, half a texel, further on: away from the edges every colour is 16 levels
too high, {os|15 or 16|up to 17} once stored. Seen alone, the picture looks fine: smooth, the right colours in the right order. That
is what makes it a bug that ships. It shows only beside something drawn right, such as a line in a texture that should
meet a line in the geometry, and is half a texel off instead.

## Step 7 · Magnified and minified {background}

Close up, one texel covers many pixels: the texture is *magnified*. Far away, one pixel covers many texels: it is
*minified*.

The GPU tells them apart by λ (lambda), the *level of detail*: a number it works out from how fast the coordinate
changes between neighbouring pixels. That change is a derivative (Lesson 07, Step 4): how much a value changes from
one pixel to the next, computed within a quad of 2 by 2 pixels. λ is 0 at one texel a pixel and 1 at two. Lesson 29,
Steps 2 and 3, work it out. The specification:
"If λ is less than or equal to zero, the texture is said to be magnified, and the filter mode within a mip level is
selected by the magFilter in the sampler. If λ is greater than zero, the texture is said to be minified, and the
filter mode within a mip level is selected by the minFilter":

@figure magmin

So a sampler has two filters, `magFilter` and `minFilter`; your framework's `SamplerBuilder` sets them with
`SetMagFilter` and `SetMinFilter` (Lesson 26, Step 22). An image's *mip levels* are its full-size picture, level 0,
and its halvings, each half the width and height of the one before, rounded down (Lesson 26, Step 1). A third setting,
the *mipmap mode*, says how a minified sample chooses between mip levels.

A floor drawn to the horizon has both cases in one picture: near the bottom a texel covers several pixels, near the
horizon many texels share a pixel. The shader in the box below works the floor out per pixel, and draws it with
`checks.png` (in `shader-specs/`), a checkerboard of 4-texel squares, with three samplers:

@image 28-floor-nearest.png,28-floor-linear-nomips.png,28-floor-magnearest.png The floor with three samplers: nearest without mipmaps (left), linear without mipmaps (middle), and nearest when magnified with linear and mipmaps when minified (right).

@details The floor's shader, to draw these yourself
```
#version 450
// A floor to the horizon, worked out per pixel in one draw that covers the whole picture (a full-screen pass): the
// lower part of the picture is near and the texture magnified, the part near the horizon is far and the texture
// minified, many texels to a pixel.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
void main()
{
    vec2 p = v_uv * 2.0 - 1.0;                     // -1 to 1 across, and down from the top
    float below = p.y + 0.1;                       // how far below the horizon, a little above the middle
    float depth = 1.0 / max(below, 0.02);          // how far away the floor is at this pixel
    vec2 uv = vec2(p.x * depth, depth) * 0.25;     // the floor's own coordinates: a quarter of a copy per unit
    vec4 floorColour = texture(u_tex, uv);
    out_color = below > 0.0 ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);
}
```

It is `lessons/renders/28/floor.frag`. At a command prompt in your course folder, draw it with each sampler; each line
writes `floor.png` there, so open it after each one:

```
shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --filter nearest --no-mips
shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --filter linear --no-mips
shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --mag-filter nearest --min-filter linear --mip-filter linear
shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --filter linear
shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --filter linear --anisotropy 16
```
@end

Near the bottom, nearest keeps the squares' edges hard and linear softens them (the right-hand picture is nearest
there). Near the horizon, the left and middle pictures break up into noise and stripes that are not in the texture.

## Step 8 · Too many texels to a pixel {background}

The noise near the horizon is *aliasing*: a pattern in the picture that is not in the texture, because each pixel read
too few of the texels it covers. A pixel there covers dozens of texels, light and dark:

@figure footprint

A filter of one texel, or of four, reads a few of them and ignores the rest. Which few changes from pixel to pixel, so
the pixels come out light or dark at random, where the texels they cover average to grey. Linear filtering does not
help: four texels are still far fewer than the pixel covers.

How much the pixels scatter is measured by the *standard deviation* of their brightness: the square root of the mean
squared distance from their mean. A pixel's brightness here is the mean of its red, green and blue. Half the pixels at
30 and half at 230, the checkerboard's two greys, have a mean of 130 and a standard deviation of 100; all equal, 0. On
the course's GPU, in eight rows near the horizon and in the bottom 32 rows, for the five samplers:

@terminal renders/make.out 14-20

Without mipmaps, the far rows scatter about as much as the near ones (100 and 100 with nearest, 74.3 and 83.4 with
linear): noise. The cure is to read from a copy of the texture already averaged down to about one texel a pixel, which
is what mip levels are, and Lesson 29 is. With them (the row `trilinear`: linear filters, and linear between two mip
levels), the far rows are a flat grey, a spread of 0. Flat grey is right for a checkerboard seen from far enough, but
it comes too early: the floor is grey long before the squares are too small to see.

## Step 9 · Anisotropic filtering {background}

Too early, because a floor seen at a glancing angle is squeezed one way and not the other: a pixel near the horizon
covers many texels along the depth of the floor and few across. A mip level is the same size both ways, so the GPU
picks the one for the squeezed direction and blurs the other with it. *Anisotropic filtering* (anisotropic: not the
same in every direction) reads several samples along the squeezed direction, from a sharper level. The specification
leaves the method to the GPU ("the particular scheme for anisotropic texture filtering is implementation-dependent").
With up to 16 samples, against the same floor with mipmaps alone:

@image 28-floor-trilinear.png,28-floor-anisotropy16.png The floor with mipmaps (left) and with anisotropic filtering of up to 16 samples as well (right).

On the course's GPU the far rows' spread goes from 0 to 6.5 (Step 8's measurement): the squares last a little closer
to the horizon. It costs texture reads, so it is a setting, not a default. It is also a device feature with a limit,
`maxSamplerAnisotropy`, 16 on the course's GPU (`lessons/renders/28/claims.out`).

@details Deeper: anisotropy in your framework
Lesson 26 built both into your framework:

- the feature `samplerAnisotropy`, which `DeviceBuilder::SetSamplerAnisotropy` switches on (Step 21 there);
- `MissingSamplerSupport`, naming what is missing (Step 23);
- `SamplerBuilder::Build`, refusing a sampler whose anisotropy the device was not made for, or that is above the limit
  (Step 24).
@end

@details Deeper: two more kinds of sampler
Two more kinds of sampler change what a sample is, not how sharp. Neither is used in this lesson; each needs more than
a setting.

**Comparison.** A sampler with `compareEnable` (a field of Lesson 26's `SamplerDesc`) compares each texel with a value
the shader gives, and filters the answers. In the specification's words, "The result is 1.0 if the comparison
evaluates to true, and 0.0 otherwise". Filtering those answers is how hardware softens a shadow map's edge. It works
on an image of a depth format, read with a comparison instruction (`sampler2DShadow` in GLSL, an `OpImage*Dref*`
instruction in SPIR-V).

**Minimum and maximum.** A sampler can take the minimum or the maximum of the texels instead of their weighted
average. The setting is `VkSamplerReductionModeCreateInfo`, in `SamplerDesc::extensionStructs`, with "a
component-wise minimum or maximum, respectively, of the components of the set of texels with non-zero weights". It
needs Vulkan 1.2's `samplerFilterMinmax` feature (VUID-VkSamplerCreateInfo-pNext-06726), and, with a linear filter,
an image view whose format features include `VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_MINMAX_BIT`. The framework has no
setter for the feature: a Vulkan 1.2 features structure of your own, given to `DeviceBuilder::AddExtensionStruct`,
turns it on (Lesson 10, Step 30 merges it into the framework's).
@end

# Part 2 · Where the code goes

## Step 10 · The task {background}

**Draw `texels.png` once over the picture with linear filtering and clamp to edge, reading the four texels yourself
with `texelFetch`.** The checks draw 256 by 256 and expect, at each pixel they read, the colour the course's GPU gave
there with its own linear filter (Step 5). The sampler they bind is nearest, so a shader that samples through it
draws 64 flat squares instead. A second set uses a texture 6 by 4. Step 13 lists what both sets test.

Start a file of your own with the first four of Lesson 27's declarations (this task reads no push constant, so the
push-constant block is left out):

```
#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
```

`v_uv` is `shadertool`'s coordinate, (0, 0) at the top left of the picture and (1, 1) at the bottom right (Lesson 27,
Step 3). `out_color` is the colour the shader hands on for its pixel (Lesson 02, Step 2). `u_tex` is the texture
`shadertool` binds at set 0, binding 0: a descriptor, which Lessons 30 and 31 build. A descriptor (Lesson 17, Step 7)
is a small record that tells a shader where one resource is, found by a set number and a binding number.

# Part 3 · Work it out

From here this lesson gives no lines. It gives linear filtering whole, asks you to work it with numbers first, then
asks for the shader. The checks say whether it matches the filter of the course's GPU. A hint and the answer wait
behind each question and the task.

## Step 11 · Linear filtering, whole {background}

Steps 2 to 4 each gave one piece. Put together, the colour at one pixel, on an image of w by h texels, is:

```
u = s × w,          v = t × h
p = u − 0.5,        q = v − 0.5
i0 = floor(p),      j0 = floor(q)
i1 = i0 + 1,        j1 = j0 + 1
α = p − i0,         β = q − j0
i0, i1, j0, j1 each clamped into 0 to w − 1, or 0 to h − 1: clamp to edge (Step 4)

colour = (1 − α)(1 − β) T(i0, j0)  +  α (1 − β) T(i1, j0)
       + (1 − α) β T(i0, j1)       +  α β T(i1, j1)
```

| Symbol | What it is | In this task |
|---|---|---|
| s, t | the coordinate, 0 to 1 across and down | `v_uv`, from (0, 0) at the top left |
| w, h | the image's size in texels, from the texture itself: `textureSize(u_tex, 0)` (Lesson 27, Step 6) | 8 and 8 |
| u, v | the coordinate times the size, measured from the image's corner (Step 2) | 0 at the left edge, 8 at the right |
| p, q | u and v less half a texel: the position measured from the centres (Step 2) | −0.5 at the left edge, 7.5 at the right |
| i0, i1 and j0, j1 | the two columns and the two rows whose centres are either side: the first is the floor, the second the next | the four texels read |
| α, β | the weights of the second column and the second row | 0 at the first centre, 1 at the second |
| T(i, j) | the texel in column i, row j | rgb(16 + 32 i, 16 + 32 j, 96) for `texels.png` |

What each part does to the picture:

- **`− 0.5`** puts the position on the centres, where the colours belong (Step 2). Without it the whole picture is
  half a texel out of place (Step 6).
- **`floor`**, not a conversion to `int`. Within half a texel of the left and top edges, p and q are negative: −0.42 at
  pixel 2. `floor` gives −1, the column the clamp then makes 0. Turning a float into an `int`, with `int()` or with
  `ivec2()` of a `vec2` (an `ivec2` holds two `int`s), rounds towards zero instead (Lesson 14, Step 8). So −0.42 gives
  0. The weight p − 0 then comes out negative, and the blend runs past the edge colour instead of holding it.
- **The clamp, on all four numbers.** `clamp(x, lo, hi)` is x held between lo and hi (Lesson 03, Step 8). Near the left
  and top edges i0 or j0 is −1; past the centre of the last column or row, i1 or j1 is one past the last. Clamp to edge
  (Step 4) holds each at the nearest texel inside: 0, or the last, w − 1, not w, so no number outside the image
  reaches `texelFetch`. It has no address mode of its own: a number outside the image is out of bounds, and a shader
  must not read there (Lesson 27, Step 6).
- **The four weights** (Step 3): two mixes across with α, then one down with β. A mix down with α instead of β blends
  the rows by the distance across.

## Step 12 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper first. The picture is
256 by 256, and pixel x's centre is at s = (x + 0.5) / 256. On `texels.png`, 8 by 8, a texel is 32 pixels.

@question 0.6406 0.005
**The weight across, inside the image.** At pixel (100, 100) on `texels.png`, what is α, the weight of the second
column?
@hint
p = s × 8 − 0.5, with s = 100.5 / 256. Then α is p less its floor.
@worked
s × 8 = 100.5 / 32 = 3.140625; less 0.5, p = 2.640625. The columns are i0 = 2 and i1 = 3, and α = 0.640625: column 3
gets 0.64 of the blend, column 2 the rest. Red is 80 × (1 − 0.640625) + 112 × 0.640625 = 100.5. The filter of the
course's GPU makes that {os|101 (Step 5: it rounds a half up)|100 (Step 5: it rounds a half to the even level)}. That is the check "Inside the image, both channels are
blended", rgb(101, 101, 96), within 1. Stored from your shader, 100.5 may come out 100 or 101.
Without the half, α = 0.140625, between columns 3 and 4 instead, and red 116.5. Taken the wrong way round,
1 − α = 0.359, and red 91.5.
@end

@question 75.375 0.6
**A texture 6 by 4.** The second set of checks draws the same task with `texels-6x4.png`: 6 texels wide and 4 high,
the same colour rule. What exact red does pixel (100, 100) get there?
@hint
Across, the size is the width: p = (100.5 / 256) × 6 − 0.5. Red climbs 32 levels a column, from 16 at the centre of
column 0.
@worked
p = 2.35546875 − 0.5 = 1.85546875: columns 1 and 2, α = 0.855. Red is 48 × 0.145 + 80 × 0.855 = 16 + 32 × 1.85546875
= 75.375, stored as 75: the second set's check, rgb(75, 50, 96). Green is from the height: (100.5 / 256) × 4 − 0.5 =
1.0703, and 16 + 32 × 1.0703 = 50.25. With the two sizes swapped, red is the 50.25 and green the 75.375:
rgb(50, 75, 96), measured. With a hard-coded 8, p is Question 1's 2.64 and red 100.5. Without the half, 91.375. On
`texels.png`, 8 by 8, neither the swap nor the hard-coded 8 can show: both sizes are 8.
@end

@question 232.5 0.6
**The weight from the wrong axis.** On `texels.png`, at pixel (40, 210), α is 0.765625 and β is 0.078125. A shader
that mixes down with α, not β: what exact green does it give there?
@hint
Green comes from the rows. Find j0 from q = 210.5 / 32 − 0.5; the two rows' greens are 16 + 32 × j0 and 32 more.
Then blend them with the wrong weight.
@worked
q = 6.578125 − 0.5 = 6.078125, so j0 = 6 and j1 = 7, greens 208 and 240. With β, 208 + 32 × 0.078125 = 210.5,
stored as 211: the check "Near the left, far down", rgb(41, 211, 96). With α, 208 + 32 × 0.765625 = 232.5, stored as
233 (measured): 22 levels out, and the check fails. Red does not notice: both rows have the same red, so a mix down
cannot change it. That is why this pixel and (210, 40), its mirror, are chosen where the two weights differ.
@end

@question 0.6719 0.005
**The left edge.** At pixel (5, 100) on `texels.png`, what is α, the weight of the second column, before any clamp?
@hint
p = 5.5 / 32 − 0.5 is negative. Its floor is −1, and α is how far p is past that floor.
@worked
p = 0.171875 − 0.5 = −0.328125: i0 = floor(p) = −1 and i1 = 0, and α = −0.328125 − (−1) = 0.671875. Clamped, −1 is
column 0, so both texels are column 0 and red is 16, whatever the weight: the check "The first half texel holds the
edge colour". The usual slip is 0.328, p's distance from 0, which is the weight the wrong way round. Measured without
the clamp on i0, column −1 is outside the image (out of bounds), read as zeros on the course's GPU: red
0 × 0.33 + 16 × 0.67 = 10.75, stored 11. With `int()` in place of `floor`, i0 is 0 and the weight is p itself, −0.33:
16 − 0.33 × 32 = 5.5, stored 5 (measured). On this GPU an exact half goes to the even level, here 6 (Step 5's box),
so in floating point the value fell a hair below the half. With repeat in place of clamp, column 7 is blended in:
240 × 0.33 + 16 × 0.67 = 89.5, stored 90 (measured).
@end

@question 8 0.1
**The right edge.** At pixel (250, 100), which column is i1, before the clamp?
@hint
p = 250.5 / 32 − 0.5. i0 is its floor, i1 the next.
@worked
p = 7.828125 − 0.5 = 7.328125: i0 = 7, i1 = 8, one past the last column. Clamped into 0 to 7 it is 7, so red stays
240, the check "So does the last". Measured with i1 not clamped, or clamped to 8 (the size, not the size less one):
column 8 is outside the image, zeros here. Red is 240 × (1 − 0.328125) = 161.25, stored 161.
@end

@question 0.5156 0.005
**The half texel, missed.** At pixel (48, 100), what is the weight α of a shader that leaves out the `− 0.5`?
@hint
Without the half, the position is u = s × 8 itself, with s = 48.5 / 256. α is u less its floor.
@worked
u = 48.5 / 32 = 1.515625, so the "weight" is 0.515625, halfway between columns 1 and 2, and red is
16 + 32 × 1.515625 = 64.5, measured 64 (Step 6's row). With the half, p = 1.015625: α = 0.015625, almost all
column 1, red 48.5, which the filter of the course's GPU makes 49. 16 levels too high: the colour of the pixel 16 to
the right, half a texel on.
@end

## Step 13 · Your shader {think}

@practice
**Step 10's task: `texels.png` once over the picture, with linear filtering and clamp to edge, the four texels read
with `texelFetch`.** Start from Step 10's declarations; `main` is yours. Step 11's formula, whole, is the shader: every
line of it, on both axes, with the width across and the height down, both from `textureSize`.

@image 28-bilinear.png What the first checks expect, as the answer draws it on the course's GPU: texels.png blended smoothly over 256 by 256.

The checks test where a filter by hand goes wrong, each at one pixel, or in the compiled shader. With
`texels.png`, 8 by 8:

- **inside the image**, pixel (100, 100), where both channels are blended and a half texel missed shows;
- **two pixels where the weights differ**, (40, 210) and (210, 40), where a weight from the wrong axis, or a swapped
  texel, shows;
- **the first half texel at each of the four edges**, where one centre is outside the image and the clamp decides;
- **the two corners**, where all four texels are one;
- **in the SPIR-V** (the compiled form of a shader, Lesson 02, Step 6): a texel fetch, a size query, and neither of the
  instructions `texture()` and `textureLod()` become. `textureLod()` is `texture()` at the mip level you name
  (Lesson 07, Step 6).

With `texels-6x4.png`, 6 by 4: **pixel (100, 100)**, where the width and the height differ, so the size across used
down, or 8 written in, shows.

**Done when** all thirteen of the first set and the one of the second pass (Step 14 runs them).
@hint
Follow Step 11's formula line by line: it is the order of the shader. First the position, then the two texel
numbers and the weight on each axis, then the clamp, then the four fetches, then the blend. Give each of the four
texels a name that says which corner it is; a swapped x and y is then visible in the line that has it. If a check
fails, its title names the pixel, and Step 12's worked answers say which mistake gives which colour there.
@answer
```
void main()
{
    ivec2 size = textureSize(u_tex, 0);
    vec2 p = v_uv * vec2(size) - 0.5;                 // the position in texels, measured from texel centres
    vec2 base = floor(p);                             // the centre up and to the left of it
    vec2 f = p - base;                                // how far past that centre: 0 to 1 on each axis
    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);          // clamp to edge, both texels, both axes
    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size - 1);
    vec4 topLeft     = texelFetch(u_tex, ivec2(i0.x, i0.y), 0);
    vec4 topRight    = texelFetch(u_tex, ivec2(i1.x, i0.y), 0);
    vec4 bottomLeft  = texelFetch(u_tex, ivec2(i0.x, i1.y), 0);
    vec4 bottomRight = texelFetch(u_tex, ivec2(i1.x, i1.y), 0);
    vec4 top    = mix(topLeft, topRight, f.x);        // across, with the x weight
    vec4 bottom = mix(bottomLeft, bottomRight, f.x);
    out_color = mix(top, bottom, f.y);                // then down, with the y weight
}
```

Why it is written so. `p`, `base` and `f` are the formula's p and q, i0 and j0, α and β, both axes at once in a
`vec2`, so `i0` holds i0 and j0, and `i1` holds i1 and j1. Each of the four texels is named for its corner, and the
three `mix` are Step 3's three blends. It is the filter by hand Step 5 measured against the filter of the course's
GPU.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy). The first count is of the thirteen first checks, the second of the one on
the texture 6 by 4:

- **no half texel**, `v_uv * vec2(size)` alone: 5 of 13 and 0 of 1. Pixel (100, 100) is rgb(117, 117, 96).
- **`int()` in place of `floor`**: 10 of 13 and 1 of 1. The left and top edges run below the edge colour: pixel
  (5, 100) has red 5.
- **the first texel not clamped**: 10 of 13 and 1 of 1; pixel (5, 100) has red 11, column −1 read as zeros. **The
  second texel not clamped**, or **both clamped to the size, not the size less one**: 10 of 13 and 1 of 1 each; pixel
  (250, 100) has red 161.
- **the mix down with the x weight**: 10 of 13 and 0 of 1; pixel (40, 210) has green 233.
- **every weight from the other axis**, and **top-right and bottom-left swapped**: 9 of 13 and 0 of 1 each, and the
  same picture to within one level (700 pixels differ, by 1, in rounding). Swapping the two texels' roles gives each
  the other's weight, which is swapping the axes' weights. Pixel (40, 210) is rgb(18, 233, 96).
- **the weights the wrong way round** (1 − α for the second texel): 6 of 13 and 0 of 1; pixel (100, 100) is
  rgb(92, 92, 96).
- **one texel only, no mixes**: 6 of 13 and 0 of 1; pixel (100, 100) is column 2, rgb(80, 80, 96).
- **`texture()` with the bound sampler**: 5 of 13 and 0 of 1. It is nearest: 64 flat squares, and the check for no
  filtered sample fails.
- **repeat in place of clamp** (each texel number wrapped round, not held): 7 of 13 and 1 of 1. The far edge is
  blended in along all four edges: pixel (5, 100) has red 90.
- **a hard-coded 8**: 12 of 13 and 0 of 1. On `texels.png` every pixel is right, and the check that the shader asks
  the texture its size fails; on the texture 6 by 4, pixel (100, 100) is rgb(101, 101, 96).
- **the two sizes swapped**, the height used across and the width down: 13 of 13 and 0 of 1. `texels.png` is square,
  so it changes no pixel there; on the texture 6 by 4 the channels swap, rgb(50, 75, 96).
@end

# Run the checks

## Step 14 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson28.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson28-6x4.spec --verbose
```

The first set's checks:

@tests
Inside the image, both channels are blended | pixel (100, 100): 100.5 in both channels, rounded to 101
Near the left, far down | pixel (40, 210): red 41, green 211; weights 0.77 across, 0.08 down
Near the right, high up | pixel (210, 40): the axes the other way round
The first half texel holds the edge colour | pixel (5, 100): red 16, clamped
So does the last | pixel (250, 100): red 240, clamped
The top edge too | pixel (100, 5): green 16
And the bottom | pixel (100, 250): green 240
The top-left corner is the first texel | pixel (3, 3): texel (0, 0)
The bottom-right corner is the last | pixel (252, 252): texel (7, 7)
The texels are read by number | `OpImageFetch` in the SPIR-V
The shader asks the texture its size | `OpImageQuerySizeLod`
No filtered sample is used | no `OpImageSampleImplicitLod`
Not even an explicit-level sample | no `OpImageSampleExplicitLod`

@box At work
A driver's filtering tests compare its samples with a reference computed from the specification's formulas, as
Step 5 did, within a tolerance, because the specification leaves the weights' precision and the rounding to the
driver. Choosing that tolerance, wide enough for every correct driver and narrow enough to catch a real mistake, is
the work.
@end

# Going deeper

@details Why 0.5, and not a rounding
A texel is a sample of a picture taken at its centre. Reading back between samples means guessing what the picture
was between them, and linear filtering guesses a straight line from one centre to the next. Measuring from the corner
instead would put each sample half a texel from where it was taken. The same half appears in `gl_FragCoord`, whose
x for the first pixel is 0.5 (Lesson 04, Step 6): a pixel, like a texel, is a sample at its centre.
@end

# Where this shows up next

- [Lesson 29](lesson:29) is mipmaps: the averaged-down copies that Step 8's horizon needs, and how the GPU works out λ.
- [Lessons 30](lesson:30) and [31](lesson:31) hand a shader a real sampler and image through descriptors, where
  `shadertool` has been handing them so far. Lesson 30 has the set layouts and sets, Lesson 31 the writes and a
  texture sampled through them.
