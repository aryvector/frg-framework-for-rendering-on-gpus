lesson: 29
title: Mipmaps and LOD selection
emoji: 🪜
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty-five of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 28, about ten minutes. A colleague's half-size copy reads one texel of every four instead of
their average: before you open a hint, work out where the centre of the copy's first pixel is, in texels of the
original.

@fixit 28a

# Before you start

@outcome
Why a texture needs smaller copies of itself, how the GPU decides which copy to read at each pixel, and what that
decision looks like on a floor that runs to the horizon. Then you make the decision yourself, from the shader's own
derivatives, until the sixteen checks in `shader-specs/lesson29.spec` and the one in `shader-specs/lesson29-wide.spec`
pass.

**Time:** about an hour and a half. Ten minutes of warm-up, forty-five of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Smaller copies, made in advance {background}

Five words from earlier lessons come first, because every step of this one uses them.

- A *texel* is one element of an image, as a pixel is one element of the screen (Lesson 26, Step 1). A *texture* is an
  image a shader reads: `texture(u_tex, uv)` reads it at a coordinate `uv` from 0 to 1 on each axis, whatever the
  image's size (Lesson 27, Step 1).
- A *filter* is what is done with the texels around a coordinate: *nearest* takes the one texel the coordinate lies
  in. *Linear* blends the four nearest texel centres by distance (Lesson 28, Steps 1 and 3). A texel's centre is its
  middle, (i + 0.5) / size on each axis (Lesson 27, Step 1).
- An image's *mip levels* are its full picture, level 0, and its halvings, each half the width and height of the one
  before, down to 1 by 1. A 16 by 16 image has five: 16, 8, 4, 2 and 1 texels a side (Lesson 26, Step 1).
- A *sampler* is the small object that says how a shader reads an image: which filter, how mip levels blend, what
  happens past the edge. It holds no image data (Lesson 26, Step 10).
- A *derivative* is how much a value changes from one pixel to its neighbour: `dFdx` across, `dFdy` down. Fragment
  shaders run in *quads*, 2 by 2 neighbouring pixels at the same instruction. Each derivative is a subtraction within
  the quad: if `v` is 0.30 at one pixel and 0.34 at the next one across, `dFdx(v)` is 0.04 there (Lesson 07, Step 4).

In this lesson "level" always means a mip level. A channel's 0 to 255, which Lesson 28 also called levels, is counted
here in *brightness steps*: the two greys of a checkerboard, 230 and 30, are 200 steps apart.

**What the levels are for.** Lesson 28's floor is `checks.png`, a checkerboard 64 texels a side in squares of 4 texels,
laid on the ground and seen to the horizon. Lesson 28, Step 8 left it in noise near the horizon: a pixel there covers
dozens of texels, and a filter reads one of them or four. Averaging all of them at every pixel, every frame, would
cost dozens of reads a sample. The cure is to average once, in advance: each texel of a mip level is the average of
four of the level before. A pixel that spans 4 texels of level 0 reads one texel of level 2, which is already the
average of those 4 by 4.

**How they are made.** `shadertool` builds the levels when it loads a texture. Each is a *blit* of the one before: a
copy from one image to another, made by the GPU (`vkCmdBlitImage`), that may change the size and filters as it goes
(Lesson 48 records them).
At half the size, each new texel's centre lies on the corner of four old ones, so one linear sample there is their
average: the fixit you just did. `checks.png`, level by level, along the first row of each level:

@terminal renders/make.out 1-9

@figure chain

Seven levels for 64 by 64, as `MipLevelCount` (Lesson 26, Step 12) gives.

Every measurement in this lesson is from the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5); no hardware GPU was
measured.

@details Deeper: what the levels cost, building them yourself, and how the measurements were made
The levels cost a third more memory than level 0 alone: each level is a quarter of the one before, and
1 + 1/4 + 1/16 + ... comes to 4/3.

A blit reads one level and writes the next. So between the blit that writes level k and the one that reads it there
must be a barrier (Lesson 26, Step 2: a command that makes the second wait for the first). The barrier covers one
level at a time: the range form of `TransitionImage` (Lesson 26, Step 14), which [[moves]] one level. `shadertool`
does it so, in `shadertool/src/shadertool.cpp`; Lesson 48's `RecordMipChain` records the whole chain.

The pictures and numbers of Steps 1 to 7 (`lessons/renders/29/make.out`) were drawn by the maintainer's measuring
script (not in your copy) with `shadertool --strict`, with validation layer 1.4.357 loaded. The validation layer
(Lesson 10, Step 5) checks every call against the specification's rules; `--strict` makes `shadertool` fail on any
validation error, and no run failed. `make.out`'s last lines record the layer, and that `shadertool` loaded it in all 18
renders. The GPU reports Vulkan 1.4.318 (`lessons/renders/29/claims.out`).
@end

## Step 2 · How fast the coordinate moves {background}

Which level is right at a pixel depends on how many texels of level 0 lie between it and its neighbour. That count is
a derivative of the position in texels. Vulkan's specification (Vulkan-Docs 1.4.357, the version quoted all through
this lesson) turns the derivatives into a level in the stages below, when filtering is not anisotropic. Anisotropic
filtering (Lesson 28, Step 9) reads several samples along the direction a [[surface]] is squeezed; Going deeper has
its λ.

@figure spec_lambda

The figure's names, one at a time:

- *s* and *t* are the specification's names for the two numbers of `uv` (Lesson 27, Step 1), and ∂s/∂x is its name
  for `dFdx` of s. Multiplied by level 0's width, w_base, it is m_ux: how many texels of level 0 s [[moves]] to the
  next pixel across.
- *ρ* (rho) is a *scale factor*: texels of level 0 per pixel, one for each direction, ρ_x across and ρ_y down. ρ_max is
  the larger of the two.
- *λ* (lambda) is the *level of detail*, the word of Lesson 28, Step 7. Here λ = log2(ρ_max), and log2 x is the
  power of 2 that gives x: log2 4 = 2, because 2 × 2 = 4.

So λ is 0 at one texel a pixel, 1 at two and 2 at four: one level more each time the texels a pixel covers double, in
the direction where they cover more. At 0 and below the texture is magnified (Lesson 28, Step 7: one texel covers at
least a pixel), and level 0 is read.

## Step 3 · The GPU's λ, measured {background}

The specification lets a GPU approximate each scale factor. ρ_x may be any function that rises with each of m_ux and
m_vx, without jumps, between the larger of the two and √2 times their sum. The same goes for ρ_y. So two GPUs may
choose different levels at the same pixel.

`textureQueryLod(u_tex, uv)` asks the GPU what it would choose. It returns two numbers: `.x` is the level it reads
(Step 4), and `.y` is its λ, including any bias (a number added to λ, Step 6); this step's runs give none. On
the floor's rows 124 to 255, the GPU's λ against the formula worked out in a shader two ways. One takes the length of
each change, √(m_ux² + m_vx²), the other its larger component in place of the length:

@terminal renders/make.out 10-14

The course's GPU uses the lengths: the two agree to 0.011 of a level, less than one of the 64 steps (0.016) this GPU
snaps the blend between two levels to (the Deeper box below). The larger component would be up to half a level lower,
the most where a change points diagonally: a change of (1, 1) has length √2 and larger component 1, and log2 √2 is 0.5.
Another GPU may use the larger component, or another formula the specification allows. So this lesson's checks expect
this GPU's choice, not Vulkan's only one.

@details Deeper: the precision, and the order of textureQueryLod's two numbers
The specification: "The LOD must be computed with mipmapPrecisionBits of accuracy", and the fraction that blends two
levels (Step 5) is "quantized to the number of mipmap precision bits". `vulkaninfo` gives `mipmapPrecisionBits` 6 on
the course's GPU (`lessons/renders/29/claims.out`): 2^6 = 64 steps to a level. Vulkan 1.4 asks for at least 6; a
device of Vulkan 1.3 or earlier may have 4. No bound ties a GPU's λ to the length formula. The scale-factor bounds
above let it be up to half a level below it (the larger component, at least the length / √2). They also let it be up
to a whole level above it (√2 times the sum, at most 2 times the length).

Vulkan-Docs 1.4.357 gives `OpImageQueryLod`'s result, the instruction `textureQueryLod` compiles to (Step 12), as
"(λ', d_l - level_base)", λ first, as 1.3.275 did with "(λ', d_l)". From Vulkan-Docs 1.4.359 on it reads
"(d_l - level_base, λ')". That is the order GLSL 4.50 gives ("the mipmap array(s) that would be accessed in the x
component", "the computed level of detail relative to the base level in the y component"), and the order measured here.
@end

## Step 4 · Which level each pixel reads {background}

`textureQueryLod`'s `.x` is the level read: λ clamped into the chain, 0 to 6 here (with the linear mipmap
mode used here; nearest rounds it, Step 5). Coloured by level, red for
0, then orange, yellow, green, blue, violet and grey for 6, blended between:

@image 29-floor-levels.png The level each pixel of the floor reads: level 0 (red) over most of the floor, where the texture is magnified, then each level in a band, ever thinner, towards the horizon.

@terminal renders/make.out 23-25

The numbers are down the middle column, 128. Most of the floor is magnified and reads level 0. The bands of the
other levels get thinner towards the horizon, because the floor's distance grows faster and faster there.

One line breaks the order: just under the horizon, a thin yellow-green line where the level drops back to about 2.6
(row 116 above). In those three rows, 115 to 117, the floor's code holds the distance at 50 (Step 8 says why). So the
coordinate does not change down the picture: the change down is 0, and λ comes from the change across alone,
which is small.

## Step 5 · Between two levels {background}

A λ of 1.3 is between levels 1 and 2. The sampler's *mipmap mode* (Lesson 28, Step 7) decides what is read there:
linear reads both levels and blends them, nearest reads the nearer one. `SamplerBuilder` sets it with `SetMipmapMode`
(Lesson 26, Step 22), linear unless told otherwise.

@figure blend

On the floor, with nearest and with linear, and the brightness spread of two bands of rows. A pixel's brightness is the
mean of its red, green and blue. The spread is the *standard deviation* of the brightness, how far the pixels scatter
from their mean (Lesson 28, Step 8). It is 100 for a checkerboard of 230 and 30, 0 for an even grey. The far band,
rows 130 to 137, is where levels 2 and 3 meet; the near band, rows 142 to 154, is nearer the camera:

@image 29-floor-mip-nearest.png,29-floor-mip-linear.png The floor with mipmap mode nearest (left) and linear (right). On the left, a line across the floor where the level read jumps from 2, still squares, to 3, all grey.

@terminal renders/make.out 17-20

In the far band, nearest scatters more (13.9 against 10.9): the line in the left picture is where it jumps from level
2 to level 3, which linear blends into each other across the band. In the near band the two are almost equal (60.3
and 59.6), because levels 0, 1 and 2 all still hold the squares. The jump on the left is the seam a [[moving]] camera
makes crawl: each frame, the line where λ crosses 2.5 sits somewhere else on the floor. Linear
hides it, at the cost of two samples instead of one.

## Step 6 · Bias, and the range of levels {background}

λ can be [[moved]] before the level is chosen. A *bias* is a number added to it: the sampler's own and one the shader
gives (`texture(u_tex, uv, bias)`), the two added together. Then λ is clamped to the sampler's range of levels, from
its `minLod` to its `maxLod`. A bias of -1 reads a level sharper than λ asks for; +1, a
level blurrier:

@image 29-floor-bias-minus1.png,29-floor-bias-plus1.png The floor with a bias of -1 (left): squares closer to the horizon, and the noise back near it. With +1 (right): grey much earlier, and the middle distance softer; the nearest squares, where λ is below -1, still read level 0 and do not change.

@terminal renders/make.out 21-22

With -1 both bands scatter much more (40.2 and 77.3). With +1 the far band is flat grey, a spread of 0.0: its λ of 2.1
and more becomes 3.1 and more, and from level 3 on every texel is 130 (Step 1).

@details Deeper: the specification's formula, and what bias and minLod are used for
The specification, in its LOD operation: "λ' = λ_base + clamp(sampler.bias + shaderOp.bias, -maxSamplerLodBias,
maxSamplerLodBias)", then λ' clamped to `minLod` and `maxLod`. `maxSamplerLodBias` is 16 on the course's GPU
(`claims.out`). The sampler's own bias, `mipLodBias`, may be at most that far from 0, either way, to begin with: "The
absolute value of mipLodBias must be less than or equal to VkPhysicalDeviceLimits::maxSamplerLodBias"
(VUID-VkSamplerCreateInfo-mipLodBias-01069). A VUID is the specification's name for one rule (Lesson 03, Step 6).
`SamplerBuilder` sets the bias with `SetLodBias` and the range with `SetLodRange` (Lesson 26, Step 22).

A negative bias, within that limit, brings back what mipmaps took away, the noise included. It suits a texture that looks too soft, and it
is how temporal upscalers ask for sharper textures: they move each pixel's sample a little every frame and combine the
frames. AMD's FidelityFX FSR 2 README: "Applying a negative mipmap biasing will typically generate an upscaled image
with better texture detail", with the bias "mipBias = log2(renderResolution/displayResolution) - 1.0".

`minLod` keeps the large levels from being read before they have been loaded. Streamed textures arrive smallest level
first, and the lowest level allowed comes down as the larger ones arrive (Lesson 76 does this, in the shader). A
sampler's `minLod` is shared by every texture sampled with it. So a renderer streaming many textures gives the limit to
each texture instead. It puts the limit on the texture's image view, with the extension `VK_EXT_image_view_min_lod`,
or in the shader, with a clamp operand on the sample that the feature `shaderResourceMinLod` allows. This course uses
neither.
@end

## Step 7 · The level by hand {background}

`texture()` works λ out by itself. `textureLod(u_tex, uv, lambda)` takes λ from the shader instead (the
specification's λ_base becomes the shader's number). From there everything is as for `texture()`: the sampler's
bias and range still apply, then the levels are picked and blended. So a shader can work λ out itself, with `dFdx` and
`dFdy`, and give it to `textureLod`. On the floor, against `texture()`:

@terminal renders/make.out 15-16

Never more than 4 brightness steps apart, and only in the middle distance: where λ differs by up to 0.011, the blend
of two levels differs a little. At the nine pixels the checks read, the two pictures differ by at most 1 here.

One thing the first set cannot see: on this floor, the change down the picture is the larger of the two at almost every
pixel,

@terminal renders/make.out 26-28

and the exceptions are where the checks do not look: Step 4's three rows under the horizon, and the bottom rows, where
the texture is magnified and every choice reads level 0. So a λ from `dFdy` alone, with `dFdx` left out, passes all of
the first set of checks. It is wrong for a [[surface]] seen from the side, a wall going away to the left, where the
change across is the larger. The task's second set of checks makes the change across the larger on this same floor
(Step 9), and catches it there.

@details Deeper: what another GPU may draw at the six pixels where two levels blend
Vulkan lets a GPU do two things that shift the blend of two levels. It may snap λ's fraction to as few as 4 bits (in
Step 3's Deeper box, a Vulkan 1.3 device may have 4). It may also round the stored 8-bit value up or down. Emulated in
the answer's shader on the course's GPU, with the two levels blended by hand, they put pixels (232, 144) and (52, 134)
4 brightness steps from what `texture()` draws here. So the checks centre those six pixels on the range a correct
shader can draw, within 5, and the second set's one too: (128, 160), which also blends two levels. No emulated case is
more than 3 from the centres (the maintainer's `turn/snap.py` and `turn/snap.out`, not in your copy).
@end

## Step 8 · Derivatives need neighbours {background}

λ comes from derivatives, and a derivative is a subtraction within the quad (Step 1). Lesson 07, Step 6 gave the
rule: `dFdx` and `dFdy` must run where every pixel of the triangle takes the same path. The reason: inside an `if`
that some pixels skip, the neighbour may not have computed the value. A `texture()` call takes derivatives behind the
scenes, so inside such an `if` its result is undefined.

That is why this lesson's floor works out its coordinate and its sample for every pixel, sky included, with no `if`,
and picks the colour at the end. Above the horizon there is no floor. In the three rows just under it the
real distance is more than 50, rising steeply, to over 400 in row 115. So the floor's code holds it at 50 in both
places: every quad has numbers to take derivatives of, and the price is Step 4's thin line. `textureLod`, given a λ
worked out outside the `if`, can be called anywhere, as can `textureGrad`, which is given the derivatives (Lesson 07,
Step 6's Deeper box).

# Part 2 · Where the code goes

## Step 9 · The task {background}

**Draw Lesson 28's floor with `textureLod`, giving it a λ you work out from `dFdx` and `dFdy`.** The first set of
checks, `shader-specs/lesson29.spec`, draws 256 by 256 with `checks.png` and its levels, and reads pixels from close
up to the sky and the compiled shader.

The second set, `shader-specs/lesson29-wide.spec`, draws the same floor with `checks-256x4.png`: the same two greys in
squares of 4 texels, but 256 texels across and 4 down. The position in texels is the coordinate times the texture's
size. So on this texture it [[moves]] much further across than down from pixel to pixel, and the change across, not the
change down, decides the level.

Start your file with the lines below. The first four are Lesson 27, Step 9's declarations, each a word from earlier:

- a *location* is the number that connects one stage's output to the next stage's input (Lesson 03, Step 3). `v_uv`
  is `shadertool`'s coordinate, arriving at location 0, and `out_color` is this shader's output at location 0, the
  pixel's colour;
- `u_tex` is the texture, found through a *descriptor*, a small record that tells a shader where one resource is, by a
  set number and a binding number (Lesson 17, Step 7). It is set 0, binding 0, where `shadertool` binds it.

In Lesson 27 they end with the *push-constant block* of Lesson 04, Step 1: a small block of data handed to each draw
directly. The shader finds each member by the byte it starts at, so it declares the members in order up to the last
one it reads, and may leave out those after. This one reads none, so the whole block is left out here, and the checks
pass with or without it (`claims.out`). Then the floor's coordinate, given as a function:

```
#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

// The floor of Lesson 28, as a function: the floor's own coordinate at this pixel, with the texture repeated a quarter
// of a copy per unit of distance. Above the horizon, and in the last rows below it, the distance is held at 50 (the sky
// is drawn over the part above): every pixel has a coordinate, so every quad has derivatives.
vec2 FloorUv()
{
    vec2 p = v_uv * 2.0 - 1.0;                     // -1 to 1 across, and down from the top
    float below = p.y + 0.1;                       // how far below the horizon, a little above the middle
    float depth = 1.0 / max(below, 0.02);          // how far away the floor is at this pixel
    return vec2(p.x * depth, depth) * 0.25;
}
```

# Part 3 · Work it out

From here this lesson gives no lines. It gives the choice of level whole, asks you to work it with numbers first, then
asks for the shader, and the checks say whether it chooses as the GPU does. A hint and the answer wait behind each
question and the task.

## Step 10 · The level, whole {background}

Steps 2, 3 and 7 each gave one piece. Put together, the level a pixel reads, on a texture whose level 0 is w by h
texels, is:

```
x = uv × (w, h)                 the position, in texels of level 0
across = x one pixel across − x     down = x one pixel down − x
ρ = the larger of length(across) and length(down)
λ = log2 ρ                      the level of detail
colour = the texture read at λ: clamped into the chain, two levels blended
```

| Symbol | What it is | On this floor |
|---|---|---|
| uv | the floor's own coordinate at this pixel, from `FloorUv` | a quarter of a copy per unit of distance |
| w, h | level 0's size, asked of the texture itself with `textureSize(u_tex, 0)` (Lesson 27, Step 6) | 64 by 64 for `checks.png` |
| across, down | how far the position [[moves]] to the neighbouring pixel: `dFdx` and `dFdy` | each a 2D change, in texels |
| ρ | the larger of the two lengths (`length`, Lesson 04, Step 5): ρ_max as the course's GPU works it (Step 3) | under 1 close up, dozens near the horizon, 144 to 204 in rows 118 and 119 |
| λ | log2 ρ | about −3 at the bottom, rising to 7.7 in rows 118 and 119; 2.6 in rows 115 to 117 (Step 4) |

What each part does to the picture:

- **Texels of level 0, not uv.** The specification scales the derivatives by level 0's size (Step 2). `uv` [[moves]]
  64 times less than the position in texels on `checks.png`, so a λ from `uv`'s derivatives is too low.
- **A length for each change.** Near the sides of the picture the change down is diagonal: going down a pixel [[moves]]
  the coordinate across as well, because the coordinate across is the distance times how far out the pixel is. The
  course's GPU takes the length of each change (Step 3).
- **The larger of the two.** The level must suit the direction the coordinate [[moves]] fastest, or a pixel steps over
  texels it never reads (on this floor, mostly the change down, Step 7). Chosen for the slower direction, the level is
  too sharp and the noise comes back.
- **Read at λ with `textureLod`** (Step 7): below 0 is level 0, above 6 is level 6, and between two levels both are
  blended. The sampler does all of that, so nothing needs a clamp of its own.
- **The sky, chosen at the end** (Step 8). The horizon is in two places, `FloorUv`'s `below` and the choice of sky, and
  both use the same 0.1, so the sky ends exactly where the floor's `below` rises above 0.

@details Deeper: where log2 is undefined
GLSL 4.50 says of `log2` "Results are undefined if x <= 0", and ρ is 0 only where neither change [[moves]] the
coordinate at all. On this floor that never happens: even in Step 4's rows, where the change down is 0, the coordinate
still changes across. A shader for any [[surface]] takes the log of the larger of ρ and a small number, such as 1e-6;
on this floor that draws the same picture (the answer's held list).
@end

## Step 11 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 2 0.05
**Four texels a pixel.** The position [[moves]] 4 texels of level 0 to the next pixel down, and 1 to the next across.
What is λ?
@hint
The larger of the two, then the log in base 2: how many times do you double 1 to reach it?
@worked
ρ = max(1, 4) = 4, and λ = log2 4 = 2: level 2, whose texels are 4 of level 0's wide, one a pixel. With ρ itself as
the level (no `log2`), the sampler reads level 4: much too blurry. With the smaller change, λ = log2 1 = 0, level 0:
each pixel reads one texel and skips three.
@end

@question 1.5 0.02
**A diagonal change.** The change across is (1, 0) texels and the change down is (2, 2). What is λ, with the length
of each?
@hint
The length of (2, 2) is √(2² + 2²). Then the larger of the two lengths, then log2.
@worked
length(across) = 1, length(down) = √8 = 2.828; ρ = 2.828 and λ = log2 2.828 = 1.5. The larger component of each,
max(2, 2) = 2, gives λ = 1.0: half a level lower, the most the two can differ (Step 3). The two lengths added, 3.828,
give 1.94. On the floor, the larger component fails six of the checks, and the sum six too (measured, in the answer
below).
@end

@question 6 0.05
**uv in place of texels.** On `checks.png`, 64 texels a side, how many levels lower is a λ worked out from `uv`'s
derivatives than from the position in texels?
@hint
Every change of `uv` is 64 times smaller than the same change in texels. What does log2 do to a factor of 64?
@worked
log2(ρ / 64) = log2 ρ − log2 64 = λ − 6. Six levels lower: near the horizon, where the GPU's λ is 3.9 to 7.7 (rows 126
to 118, measured), it becomes −2.1 to 1.7, and the sampler reads level 0 nearly everywhere. Only at the pixels of rows
118 to 121 where λ is above 6 is six less still above 0. Measured on the floor, it fails the same seven checks as level
0 everywhere, and its picture is level 0's but for 657 pixels in those four rows.
@end

@question 1.78 0.03
**A pixel of the floor, off the middle.** At pixel (64, 140), work λ out from `FloorUv` as the GPU does in a 2 by 2
quad. Take the position at this pixel, at the next pixel down (row 141) and at the next across (column 65).
@hint
The position in texels is 64 × 0.25 × (p.x × depth, depth) = 16 × (p.x × depth, depth). Here depth = 1 / (p.y + 0.1),
p.x = (column + 0.5) / 256 × 2 − 1 and p.y = (row + 0.5) / 256 × 2 − 1. Work it at the three pixels, take the two
changes, and their lengths.
@worked
At (64, 140): p.x = −0.49609, p.y = 0.09766, depth = 1 / 0.19766 = 5.0593, so the position is (−40.158, 80.949). One
row down, depth = 1 / 0.20547 = 4.8669, position (−38.631, 77.871). One column across, p.x = −0.48828, position
(−39.526, 80.949). The change down is (1.527, −3.078), length 3.436; the change across is (0.632, 0), length 0.632.
ρ = 3.436 and λ = log2 3.436 = 1.78: levels 1 and 2, blended. The GPU's own, measured at this pixel, is 1.78. The
change down is diagonal here, so the larger component, 3.078, gives 1.62, a sixth of a level too low. This is also the
question behind the fixit you will meet in Lesson 30. That fixit chooses the level for the change across, the slower
one: λ = log2 0.632 = −0.66, level 0. So a pixel that steps more than 3 texels down reads one and skips the rest; that
is the noise. From `uv`'s derivatives: −4.22. Without `log2`: 3.44. The two lengths added: 2.02.
@end

@question 0.63 0.01
**Between two levels.** With λ = 1.63, the sampler (linear between levels) blends two levels. What share of the blend
comes from the higher-numbered, blurrier one, level 2?
@hint
λ is 1 plus a fraction. Step 5's figure: the fraction is the share of the higher level.
@worked
λ = 1.63 lies between levels 1 and 2, and the blend is 0.37 of level 1 and 0.63 of level 2, the fraction of λ. With
mipmap mode nearest, the sampler would read level 2 alone, since 1.63 is nearer 2 (Step 5's seam). A λ 0.5 too low,
1.13, would blend 0.87 of level 1; the brightness of a square at the checks' pixels shows the difference.
@end

@question 0.0023 0.0004
**Where the sky stops.** `FloorUv`'s `below` is p.y + 0.1, with p.y = (row + 0.5) / 256 × 2 − 1. What is `below` at
row 115?
@hint
The pixel's centre is half a row in: row 115's centre is at 115.5.
@worked
p.y = 115.5 / 128 − 1 = −0.09766, and below = 0.00234: just above 0, so row 115 is the first row of floor. Row 114
gives −0.00547, the last row of sky: the check "Just above the horizon, the sky", rgb(89, 140, 217), reads it. The
usual slip is the row's top edge in place of its centre, 115 / 128 − 1 + 0.1 = −0.0016, which would make row 115 sky.
With the horizon in the middle (no 0.1) every row down to 127 is sky, and pixel (128, 126), the check "At the
horizon, the average", is blue instead of grey. With no sky at all, row 114 is floor, grey 130.
@end

## Step 12 · Your shader {think}

@practice
**Step 9's task, with Step 10's level.** Start a file with Step 9's lines, the declarations and `FloorUv` (given, and not the answer). Then write `main`. The rules:

- the coordinate comes from `FloorUv()`, and the sample and its λ are worked out for every pixel, sky included;
- the position in texels is the coordinate times `textureSize(u_tex, 0)`;
- its changes are taken with the plain `dFdx` and `dFdy`. The checks read the shader as SPIR-V, the form a shader is
  compiled to for Vulkan, a list of instructions (Lesson 17, Step 2). `dFdxFine` and `dFdxCoarse` are other
  instructions there, not the one they look for;
- ρ is the larger of the two changes' lengths, and λ is `log2` of it (the GLSL call: `log(ρ) / log(2.0)` is the same
  number, but not the call the checks look for);
- the floor is read with `textureLod` at that λ; not with `texture()`, `textureGrad()` or a λ from `textureQueryLod`,
  which would each hand the choice back to the GPU;
- above the horizon, where `v_uv.y × 2 − 1 + 0.1` is not above 0, the colour is the sky's, (0.35, 0.55, 0.85), chosen
  after the sample;
- no `if` (Step 8): the checks look for no conditional branch in the compiled shader (`OpBranchConditional`, Lesson
  12, Step 5).

@image 29-lambda.png What the first checks expect, as the answer draws it on the course's GPU: the floor of checks.png to the horizon, its squares blending to an even grey with distance, and the sky's blue above.

Step 13 runs both sets: its table lists the first set's checks, and the line after it the second's. Each pixel is
read against what a correct shader draws there:

- within 3;
- within 5 at the six of the first set where two levels blend, and at the second set's one (Step 7's Deeper box says
  why 5);
- the sky within 2.

**Done when** all sixteen of the first set and the one of the second pass.
@hint
Work it in Step 10's order, one line each: the position in texels, its change across, its change down, ρ, λ, then
the sample at λ. Then the sky, chosen at the end with the same 0.1 as `FloorUv`. If the far floor comes out as noise
or as stripes, λ is too low: look at what you took the derivatives of, and which of the two you kept.
@answer
```
void main()
{
    vec2 uv = FloorUv();
    vec2 texels = uv * vec2(textureSize(u_tex, 0));    // the position in texels of level 0
    vec2 dx = dFdx(texels);                            // how far it moves to the next pixel across
    vec2 dy = dFdy(texels);                            // and to the next pixel down
    float rho = max(length(dx), length(dy));           // texels per pixel, the larger of the two
    float lambda = log2(rho);                          // the level of detail: 0 at one texel a pixel
    vec4 floorColour = textureLod(u_tex, uv, lambda);
    bool isFloor = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;     // below the horizon
    out_color = isFloor ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);
}
```

Why it is written so. Each line is one row of Step 10's formula, in its order. Everything above `isFloor` runs for
every pixel, and the sky is chosen last with a `?:` (Lesson 12, Step 5) of two values already worked out, which
compiles to an `OpSelect`, not a branch (`claims.out`). Step 7 compared this arithmetic with `texture()`.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy). The first count is of the sixteen first checks, the second of the one on
the texture 256 by 4:

- **level 0 everywhere**, `textureLod` at 0: 9 of 16 and 0 of 1. Every check from a little way off to the horizon
  fails: at (128, 126) the grey is 30, a dark square, where it should be 130.
- **derivatives of `uv`**, not of the position in texels: 9 of 16 and 0 of 1, the same seven checks (Step 11's third
  question).
- **the smaller of the two lengths**, or **the change across alone**: 9 of 16 each, the same picture. The far floor
  is noise, and (128, 126) is 45. On the texture 256 by 4, where the change across is the larger, the smaller fails
  (0 of 1) and the change across alone passes (1 of 1).
- **the change down alone**, `length(dy)`: 16 of 16 and 0 of 1. On `checks.png` the picture is the answer's, pixel for
  pixel (Step 7); on the texture 256 by 4, pixel (128, 160) is 230, a sharp square, where the answer gives 215.
- **the larger component, not the length**: 10 of 16 and 1 of 1. The six checks between close up and the horizon
  fail: at (232, 144), 40 where the answer gives 59.
- **the two lengths added**: 10 of 16 and 1 of 1, the same six checks, the other way. Too blurry: (232, 144) is 71.
- **ρ itself, no `log2`**: 9 of 16 and 0 of 1, the six checks and the check for `log2`.
- **`log(rho) / log(2.0)`**: 15 of 16 and 1 of 1. The same picture, pixel for pixel; only the check for the `log2`
  call fails.
- **`dFdxFine` and `dFdyFine`**: 14 of 16 and 1 of 1. The same picture on this GPU; the two checks for the plain
  derivatives fail.
- **`texture()`**, the GPU choosing: 14 of 16, its two checks. **`textureGrad`** with `uv`'s derivatives and no λ of
  your own: 15 of 16, only the check for `log2` fails. On this GPU its picture is the answer's, pixel for pixel
  (0 of 65,536 pixels differ). **λ from `textureQueryLod`**: 14 of 16. Each 1 of 1 on the second set.
- **an `if` around the derivatives and the sample**, the sky in its `else`: 15 of 16 and 1 of 1. On the course's GPU
  the picture is right; only the check for no conditional branch fails. Step 8 says why it is still wrong.
- **no sky**: 15 of 16, row 114 is grey 130. **The horizon in the middle**, without the 0.1: 15 of 16, (128, 126) is
  sky. Each 1 of 1 on the second set.

And one passes both sets, measured, and is not a mistake: **`log2(max(rho, 1e-6))`**, the same picture here, and safe
on a [[surface]] where ρ can be 0.
@end

# Run the checks

## Step 13 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson29-wide.spec --verbose
```

The first set:

@tests
Close up, level 0 | pixel (128, 240): λ below 0, so any choice reads level 0
At the right, a little way off | pixel (248, 158): between levels 0 and 1; the change down is diagonal, so a larger component in place of a length shows
Further off, between levels 1 and 2 | pixel (232, 144)
Near the horizon, on the left | pixel (52, 134): λ about 2.6, so how much of level 3's grey is in the blend shows
On the left, a little way off | pixel (36, 156), a dark square: the change down is diagonal, so a larger component in place of a length shows
Further off, at the left edge | pixel (16, 146), a dark square
The light square beside it | pixel (8, 146)
At the horizon, the average | pixel (128, 126): levels 3 and above, grey 130
Just above the horizon, the sky | pixel (128, 114), the last row above the horizon: rgb(89, 140, 217), the sky's blue
The level is given, not left to the GPU | `OpImageSampleExplicitLod`
The GPU does not choose the level | no `OpImageSampleImplicitLod`
Nor is the GPU asked for it | no `OpImageQueryLod`
The change across is measured | `OpDPdx`
And the change down | `OpDPdy`
Lambda is a log2 | `GLSL.Log2`
No if: the sample and its derivatives run for every pixel | no `OpBranchConditional`; the answer's `?:` between two values already worked out is an `OpSelect`

The second set reads one pixel, (128, 160), on `checks-256x4.png` (Step 9): grey 216.

@box At work
Mipmap selection is where two correct GPUs differ in what they draw, so a test of it compares with a tolerance, or
reads λ itself with `textureQueryLod` and checks it against Step 3's bounds. Test scenes put a [[surface]] at a
glancing angle, because there the two scale factors differ most and the approximations part ways. They test the bias
and the LOD range on their own, because a GPU that ignores `minLod` draws a perfect picture until a streamed texture is
only half loaded.
@end

# Going deeper

@details Anisotropic filtering and λ
With anisotropic filtering on (Lesson 28, Step 9), the specification divides by η, the ratio of the two scale factors
(at most `maxAnisotropy`): λ = log2(ρ_max / η). A floor squeezed four times one way reads a level two sharper than
without. It takes about four samples along the squeezed direction to make up for it: the specification's N = ⌈η⌉,
which a GPU may round up, and "The particular scheme for anisotropic texture filtering is implementation-dependent".
That is Lesson 28, Step 9's floor, where the squares lasted closer to the horizon.
@end

# Where this shows up next

- [Lesson 30](lesson:30) builds the engine's descriptor set layouts and the pools sets are allocated from: how a
  shader is told what resources it will be given.
- [Lesson 31](lesson:31) writes buffers, images and samplers into those sets, which is how a texture reaches a shader
  in the engine; `shadertool` has done it for these lessons.
