lesson: 44
title: Transparency and sort order
emoji: 🪟
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, thirty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 43, about ten minutes. A colleague reverses depth in one line, and the right half of the
picture looks exactly like the left. Before you open a hint, say when the depth was rounded: before `1 - z` or after.

@fixit 43a

# Before you start

@outcome
Why see-through [[surfaces]] must be drawn in order, and how to draw some of them into a [[layer]] of their own without
changing the picture. Worked out in numbers: Porter and Duff's over, the rule that puts one see-through colour in
front of another, with the colour written in two ways, straight and premultiplied. The same three colours in two
orders. The same three through a [[layer]], where only premultiplied over, the form the GPU's blending can do, gives
the same picture. Measured: the lesson's picture and four wrong ones, drawn by a shader on the course's GPU.
Then you work the maths with numbers, and write the shader yourself, with no lines given, until the six checks in
`shader-specs/lesson44.spec` pass.

**Time:** about an hour and a quarter. Ten minutes of warm-up, thirty of reading with measurements, then five
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The depth test does not help {background}

The fragment shader runs once for each pixel a triangle covers (Lesson 02, Step 1); a fragment is the piece of the
triangle at one such pixel. For an opaque [[surface]], the depth test decides the pixel (Lesson 21, Step 19): it
compares each fragment's depth with the depth stored at its pixel and keeps the fragment only if it is nearer, and the
depth write then stores the new depth. So of all the fragments that land on a pixel, the nearest one's colour stays,
whichever came first. A nearer fragment replaces a farther one; a farther fragment arriving later is thrown away. So
opaque [[surfaces]] can be drawn in any order and give the same picture.

A see-through [[surface]], glass or smoke, does not replace what is behind it: its colour is mixed with the colour
already in the pixel. What comes out then depends on what was in the pixel, that is on what was drawn before. (The
figure draws see-through [[surfaces]] with depth writes off, as Step 6 explains; with them on, a far fragment arriving
after a near one would be thrown away instead.)

@figure depth

## Step 2 · Over, and two ways of writing a colour {background}

The rule for one see-through colour in front of another is Porter and Duff's over (Thomas Porter and Tom Duff,
"Compositing Digital Images", 1984). A colour has an alpha, the part of the pixel it covers, from 0 to 1, and there are
two ways of storing the colour with it.

In {{straight alpha|straight-alpha|straight colour,straight colours|A colour stored apart from its alpha: red at half coverage is rgb (1, 0, 0) with alpha 0.5.}},
the colour is kept as it is, with the coverage beside it. In
{{premultiplied alpha|premultiplied-alpha|premultiplied,premultiplied colour|A colour stored already multiplied by its alpha: red at half coverage is rgb (0.5, 0, 0) with alpha 0.5. Over is then one rule for all four channels.}},
the colour is stored already multiplied by its coverage. Over, in each:

@figure over

In symbols, with `src` the colour being drawn and `dst` the colour already in the pixel:

```
straight:        rgb = src.rgb × src.a + dst.rgb × (1 - src.a)
                 a   = src.a + dst.a × (1 - src.a)
premultiplied:   out = src + dst × (1 - src.a)          all four channels
```

Three colours, each at alpha 0.5: red the farthest, green in the middle, blue the nearest. Drawn far to near, red then
green then blue, over opaque black, where all three overlap, out of 255. This is arithmetic, worked out in numpy (a
Python library for arrays of numbers), with no GPU:

@terminal renders/make.out 1-3

The two forms give the same colour here, because the background is opaque. The numbers are not whole, and the
course's GPU stores 32 64 128 for them (Step 7). Only 127.5 is a tie, which a GPU may store as 127 or 128 (the Deeper
box below); the checks allow 8 either side.

@details Deeper: how a GPU rounds 127.5
The specification (Vulkan-Docs 1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point") turns a colour into
an 8-bit number by taking one of "the two unsigned binary integer values with exactly b bits which are closest". It
says only that implementations "should" round to nearest. 127.5 is exactly between 127 and 128, so either is allowed;
the course's GPU stores 128.
@end

The straight formula above is over for an opaque `dst` only. When `dst` is itself see-through, over in straight
colour is

```
rgb = (src.rgb × src.a + dst.rgb × dst.a × (1 - src.a)) / a        with the new alpha a = src.a + dst.a × (1 - src.a)
```

a multiplication by `dst.a` and a division that the straight formula leaves out. The blend unit, the fixed part of the
GPU that mixes a fragment's colour with the colour already in the picture, has no division in its equation (Step 5).
Step 4 works out, in numbers, what happens when the straight formula is used for a see-through [[layer]].

## Step 3 · Order is part of the answer {background}

The same three colours drawn the other way round, blue first and red last:

@terminal renders/make.out 4-4

@figure order

Over keeps `1 - src.a` of what is behind, so every colour drawn later covers part of what came before. Swapping two
colours changes which one is covered, so over does not commute. Nothing in the pixel's colour records which colour is
nearer, so the order the draws arrive in is the order they are put together.

## Step 4 · A group of its own {background}

Renderers often draw some see-through things into a [[layer]] of their own first, a transparent image the size of the
screen. Then they put the whole [[layer]] over the scene: a user interface over a game, or a glass object of several
parts that should fade out as one. The [[layer]] starts transparent, colour 0 and alpha 0. Here green and blue go into
it, and the [[layer]] then goes over red over black:

@terminal renders/make.out 5-11

The [[layer]] itself is the same in both forms, colour 0 64 128 with alpha 0.75: what is in it is premultiplied either
way. Put over the scene with premultiplied over, it gives 32 64 128, exactly the colour of Step 2. Put over the scene
with the straight formula, it gives 32 48 96: the [[layer]]'s colour is multiplied by its alpha a second time. The
last line draws the [[layer]] with the straight formula and puts it over with premultiplied over: 32 64 128 again,
because the [[layer]] is the same either way; Step 5 names the cause.

@figure layer

@details Deeper: the layer read as straight colour
Read as straight colour, 0 64 128 at alpha 0.75 would be wrong: Step 2's true straight over, with its division, gives
0 85 170. Read as premultiplied, it is right. The straight formula has no division, so what it leaves is premultiplied,
and putting that over with the straight formula multiplies it by 0.75 again.
@end

Premultiplied over is associative: putting green and blue together first, then the pair over red, gives what drawing
the three one by one gave (Going deeper has the algebra). So a [[layer]] of its own changes nothing. The straight
formula is not associative, because it leaves out the division of Step 2. True straight over, with
the division, would be associative too, but the blend unit cannot divide, so in a renderer premultiplied over is the
form that works through a [[layer]].

## Step 5 · The blend states {background}

A pipeline is one Vulkan object holding every fixed choice of a draw, blending among them (Lesson 21, Step 1). In a
renderer the GPU's blend unit does over, after the fragment shader, with the pipeline's blend state. Lesson 21, Step 12
wrote `BlendStateFor`; two of its four modes are for see-through colour:

@figure blend

- `AlphaBlend` takes straight colour from the shader and does the straight formula of Step 2; the blend unit's
  multiplying by `src.a` is the premultiplying. Drawn into a target that already holds premultiplied colour (opaque
  black, or the transparent [[layer]] of Step 4), what it leaves there is premultiplied: Step 4's line "the two equal
  in all four channels: yes".
- `PremultipliedAlpha` takes colour that is already premultiplied and puts it over as it is, premultiplied over. It is
  the mode for putting a [[layer]] over the scene, since a [[layer]] read back from a target is premultiplied already:
  Step 4's last line, 32 64 128. Putting a [[layer]] over with `AlphaBlend` instead is Step 4's 32 48 96.

@details Deeper: the blend equation and the two modes' factors
Vulkan's blend equation for `VK_BLEND_OP_ADD`, quoted from the specification (Vulkan-Docs 1.4.357), is
`R = Rs0 × Sr + Rd × Dr` for each colour channel and `A = As0 × Sa + Ad × Da` for alpha. Each is the source colour times a
source factor, plus the colour already in the attachment, the image being drawn into, times a destination factor.
`AlphaBlend`'s colour factors are `VK_BLEND_FACTOR_SRC_ALPHA` for the source and
`VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA` for what is there (alpha: `VK_BLEND_FACTOR_ONE` and
`VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA`), which give `rgb = src.rgb × src.a + dst.rgb × (1 - src.a)`.
`PremultipliedAlpha`'s are `VK_BLEND_FACTOR_ONE` for the source and `VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA` for what is
there, colour and alpha alike.
@end

This lesson's shader does all of it in GLSL, so the order is written in your code and the checks can read it; the
blend unit was not run here, and its arithmetic above comes from the equation in the specification.

## Step 6 · What a renderer does with it {background}

The usual arrangement, not measured in this lesson:

- The opaque [[surfaces]] first, in any order, with the depth test and depth writes on.
- Then the see-through ones, sorted far to near by their distance from the camera. The depth test is on, so an opaque
  [[surface]] in front still hides them. Depth writes are off, so a see-through [[surface]] drawn too early does not
  throw away one behind it that arrives later. That one is then put over it, in the wrong order, but it is not lost.

Sorting whole objects is not sorting every pixel, and it goes wrong, for example, in these three ways:

@figure sorting

Two simple ways round it, each with its own look. Additive blending, Lesson 21's `Additive` with all four factors
`ONE`, adds the colour to what is there. A sum does not depend on the order of its terms (in exact arithmetic; how an
8-bit target rounds each sum was not measured). But it only ever brightens, which suits fire and sparks and not glass.
And a
{{cut-out|cut-out|cut-outs|A surface drawn from a picture with holes: the fragment shader discards where alpha is below a threshold, and the rest is drawn opaque, with depth writes on.}},
a leaf or a [[fence]] drawn from a picture with holes, is not blended at all. The shader discards the fragments whose
alpha is below a threshold. The rest is drawn with the opaque [[surfaces]], blending off and depth writes on, so the
depth test orders it as in Step 1. Its edges are hard: a pixel is in or out.

@details Deeper: the ways this lesson does not cover
Alpha to coverage turns alpha into covered samples and needs multisampling, several samples in each pixel
([Lesson 45](lesson:45#step-7), Step 7). Order-independent transparency (depth peeling, weighted blended
transparency, lists of fragments per pixel) sorts or approximates per pixel.
@end

## Step 7 · The checks, measured {background}

This lesson's shader draws two panels side by side, 512 by 256, with three discs in each: red far, green in the
middle and blue near, each at alpha 0.5 over opaque black. The left panel draws them far to near; the right panel
draws green and blue into a [[layer]] first, then the [[layer]] over red over black. Each picture on this page, and
each colour read back from one, was drawn with `shadertool` on the course's software GPU, Mesa's lavapipe on Windows
11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5); no other GPU has been tried. The outputs this page shows
are in `lessons/renders/44/make.out`.

@details Deeper: how the measurements were made
Five of the maintainer's scripts (not in your copy) made the numbers on this page: `measure44.py`, whose output is
`make.out`; `turn/variants.py`, which makes each mistake Step 11's answer lists, one at a time, and runs the checks on
it; `turn/pixels.py`, which reads the pixels Step 10's worked answers quote from those pictures; `turn/questions.py`,
which works Step 10's answers; and `commands.py`, which types the page's commands as printed, compares `mine.png` with
the checks' own picture and reads the compiled answer, whose output is `commands.out`. Each script that runs
`shadertool` records that every run had the validation layer (Lesson 10, Step 5: the layer that checks every call
against Vulkan's rules). A render with `--strict` exits with an error on any validation error; a run with `--check`
counts a validation error as one more failing check, so its total would not read "of 6". Every render of
`measure44.py` and `turn/variants.py` was made with `--strict` and exited without an error, every total reads "of 6",
and the page's two commands, typed as printed, reported no validation error. `make.out`'s sections "the validation
layer of the runs above" and "the GPU (shadertool --info)" name the layer, 1.4.357, and the GPU.
@end

The two panels are the same:

@image 44-right.png The lesson's picture: the two panels are the same, blue at the top, red at the bottom left and green at the bottom right, each half bright over black, and the overlaps mixed with the nearest disc counting most.

The same picture done with the straight formula throughout, `AlphaBlend`'s arithmetic, on colours not premultiplied:

@image 44-straight.png The straight formula throughout: the left panel is the same as the lesson's, because everything there goes over opaque black; in the right panel the green and the blue, which went through the layer, come out darker, multiplied by their alpha a second time: 0 48 96 where only green and blue overlap, not 0 64 128.

The checks read five pixels, each where the lesson's picture is one colour over a 7 by 7 patch (a `*` would mark
one that is not). They are where the three overlap in each panel, where only green and blue overlap in the right
panel, where blue is alone in the left one, and where only red and green overlap in the left one. At each, the
lesson's picture and four wrong ones:

- the order reversed everywhere;
- the straight formula throughout (the column "straight alpha");
- premultiplied over given colours that were never premultiplied;
- colours whose alpha stays 0.5 outside their disc ("alpha outside").

@terminal renders/make.out 12-19

Run through the checks, with a sixth that looks for `length`, how long a vector is (Lesson 04, Step 5), which every
disc needs for the distance from its centre. It looks in the compiled shader, its SPIR-V (Lesson 17, Step 2: the
binary form a shader is compiled to for Vulkan):

@terminal renders/make.out 20-25

Each wrong picture fails at least one check. The last pixel is there for "alpha outside": the near disc does not
reach it. A colour that still covers half the pixel where its disc is not darkens everything behind it, to
32 64 0. At the other four pixels that picture is the lesson's.

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Draw the two panels: three discs, `kFar`, `kMid` and `kNear`, each of radius `kRadius`; on the left put over opaque
black far to near; on the right, `kMid` and `kNear` into a transparent [[layer]] first, then the [[layer]] over `kFar`
over black; all with premultiplied over.** The checks draw `shadertool`'s [[quad]], the flat square that fills the
picture, 512 by 256, read the five pixels of Step 7, and look for `length` in the compiled shader. Step 12 has the
command that runs them. To look at your own picture exactly as the checks see it, write it to a file and open
`mine.png`:

```
shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png
```

# Part 3 · Work it out

From here this lesson gives no lines. Step 9 has the maths whole and Step 10 five questions to work with numbers;
then you write the shader, and the checks say whether it draws what the maths says. A hint and the answer wait behind
each question and the task.

## Step 9 · The two panels' maths, whole {background}

Steps 2 to 5 each gave one piece. Put together, with every colour a `vec4`, red, green, blue and alpha:

```
over(src, dst)  = src + dst × (1 - src.a)    premultiplied, all four channels
pm(c)           = (c.rgb × c.a, c.a)         a straight colour, premultiplied
p               = the pixel in its panel: -1 to 1 across and down, 0 in the middle
in(centre)      = 1 where |p - centre| < r, 0 outside
far             = pm(kFar) × in(far's centre), and mid and near the same way
background      = (0, 0, 0, 1)               opaque black
left panel      = over(near, over(mid, over(far, background)))
layer           = over(near, over(mid, (0, 0, 0, 0)))
right panel     = over(layer, over(far, background))
the pixel       = the panel's rgb, with alpha 1
```

@figure panel

Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `src`, `dst` | the colour being drawn, and the colour already there | |
| `c.rgb`, `c.a` | a colour's red, green and blue, and its alpha, the part of the pixel it covers | |
| `kFar`, `kMid`, `kNear` | the three straight colours | red, green and blue, each at alpha 0.5 |
| `p` | the pixel's place in its own panel, y pointing down | |
| `r` | each disc's radius, `kRadius`, in `p`'s units | 0.45 |
| the centres | where each disc sits in `p` | far (−0.3, 0.2), mid (0.3, 0.2), near (0, −0.3) |
| `in` | whether a disc covers the pixel: 1 or 0 | |
| `layer` | green and blue put together on their own, starting transparent | |

Each part, and what it does to the picture:

- **Premultiplied `over`**: Step 4. It is the form that stays right when a [[layer]] is put over the scene, and it is
  one rule for all four channels.
- **`pm` first**: the constants are straight colours, as a material gives them. Over adds `src` as it is, so a colour
  not yet multiplied by its alpha comes out at full strength: full blue over black instead of half.
- **`p` in each panel**: each panel runs -1 to 1 across on its own, so the discs sit at the same places in both and the
  panels can be compared pixel for pixel. A panel is 256 by 256, so a unit is as long across as down, and a radius
  draws a circle. The [[quad]]'s `v_uv.y` is 0 at the top, so the near disc, at −0.3, is the top one (the figure).
- **`in` times the whole colour**: a premultiplied colour is scaled whole, colour and alpha together. Times 0 it is
  (0, 0, 0, 0), nothing at all: outside its disc a colour adds nothing and covers nothing. Scaled in its rgb only, it
  is Step 7's "alpha outside".
- **The background has alpha 1**: the scene behind, opaque. Over it, straight and premultiplied agree (Step 2), so the
  left panel cannot tell them apart; the right panel's [[layer]] can (Step 4).
- **The innermost `over` first**: it is the first draw, far over the background, then mid over that, then near over
  both, Step 3's far to near.
- **The [[layer]] starts at (0, 0, 0, 0)**, transparent: colour 0 and alpha 0, which over anything changes nothing.
  Inside it the order still counts: green first, blue over it.
- **`over(far, background)`** is the scene the [[layer]] goes over: everything not in the [[layer]], drawn as before.
- **The [[layer]] is put over with `over` too**: what it holds is premultiplied (Step 4), so it goes over as it is,
  Lesson 21's `PremultipliedAlpha`. Multiplying it by its alpha again is Step 4's 32 48 96.
- **Alpha 1 in the pixel**: the picture shows the final pixel, opaque.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.298 0.005
**Where a check reads.** Pixel (128, 51), the check "Over black, a half-covering disc halves its colour", in the left
panel. Its centre is at `v_uv = (128.5 / 512, 51.5 / 256)`. How far is its `p` from the near disc's centre, (0, −0.3)?
@hint
First `p`: across, the panel's own fraction, `128.5 / 256`, then `× 2 - 1`; down, the same with `51.5 / 256`. Then the
distance, the square root of the two differences squared, added.
@worked
`p = (0.0039, -0.5977)`, the difference from (0, −0.3) is (0.0039, −0.2977), and its length is 0.298: inside
the near disc, radius 0.45. From the far and the mid disc's centres it is 0.85, outside both: blue alone, as the check
says. With y pointing up, `p.y` would be +0.598 and the distance 0.898: outside every disc, and the pixel is black;
measured, that picture fails three checks. Without the `× 2 - 1`, `p` would run 0 to 1 and the distance would be
0.709, outside the disc too.
@end

@question 63.75 1
**Red under blue.** In the left panel, at `p = (−0.15, −0.05)`, halfway between the red and the blue disc's centres,
only those two cover the pixel. What red does the picture store there, out of 255, before rounding?
@hint
Red goes over black first, then blue over that. Premultiply each first. Green is not there, so it is (0, 0, 0, 0).
@worked
Red premultiplied is (0.5, 0, 0, 0.5); over black, `(0.5, 0, 0, 0.5) + (0, 0, 0, 1) × 0.5 = (0.5, 0, 0, 1)`. Green
adds nothing. Blue, (0, 0, 0.5, 0.5), over that: red `0 + 0.5 × 0.5 = 0.25`, times 255 is 63.75. Measured, pixel
(108, 121) is rgb(64, 0, 128). Drawn the other way round, red over blue, red would be 127.5 and blue 63.75: the
mistake the first check and the one where only red and green overlap catch.
@end

@question 0.875 0.005
**A [[layer]] of three.** If all three discs went into a transparent [[layer]], far, then mid, then near, what would the
[[layer]]'s alpha be where all three overlap?
@hint
Alpha follows the same rule as the colour: `src.a + dst.a × (1 - src.a)`, starting from 0.
@worked
Red into the empty [[layer]]: `0.5 + 0 × 0.5 = 0.5`. Green over it: `0.5 + 0.5 × 0.5 = 0.75`, the two-disc
[[layer]] of Step 4. Blue over that: `0.5 + 0.75 × 0.5 = 0.875`. It is `1 - 0.5 × 0.5 × 0.5`: each disc lets
through half of what is behind it, so an eighth of the background still shows. Adding the alphas gives 1.5, more than
the whole pixel. Multiplying them gives 0.125, the eighth that shows through, not the part covered.
@end

@question 63.75 1
**The [[layer]] put over with the straight formula.** In the right panel, where blue is alone, the [[layer]] holds
(0, 0, 0.5) with alpha 0.5: premultiplied, whichever formula drew it (Step 4). Put over black with the straight
formula, `rgb = src.rgb × src.a + dst.rgb × (1 - src.a)`, what blue does the picture store, out of 255, before
rounding?
@hint
The straight formula multiplies `src.rgb` by `src.a`. Here `src.rgb` is already 0.5, blue times its alpha.
@worked
`0.5 × 0.5 + 0 × 0.5 = 0.25`, times 255 is 63.75: half of what the left panel shows there, 127.5. The [[layer]]'s
colour was multiplied by its alpha twice. Measured, with the [[layer]] premultiplied once more when it is put over,
pixel (384, 51) is rgb(0, 0, 64), and so is the straight formula throughout; the answer gives rgb(0, 0, 128). The
checks catch it where green and blue overlap, (422, 115), and where all three do, (384, 128).
@end

@question 115.2 1
**How wide a disc is.** In the picture, how many pixels across is each disc?
@hint
A panel is 256 pixels across, and `p` runs from -1 to 1 across it. The disc is twice its radius across.
@worked
One unit of `p` is `256 / 2 = 128` pixels, so the diameter, `2 × 0.45 = 0.9`, is `0.9 × 128 = 115.2` pixels. Measured
in the lesson's picture: 116 pixels across the blue disc's middle row, and 115 down its middle column. The radius alone
is 57.6; taking `p` to run 0 to 1 across the panel, 256 pixels to a unit, gives 230.4, a disc that would fill most of
the panel.
@end

## Step 11 · Your shader {think}

@practice
**Draw Step 9's two panels**, Step 8's task, every line of Step 9's maths in GLSL. The input is the [[quad]]'s
`v_uv`, as Lesson 03, Step 7 declared it, the push-constant block is Lesson 04's, and the lesson's constants follow,
straight colours as a material would give them. Start a file with them:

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

const vec4  kFar    = vec4(1.0, 0.0, 0.0, 0.5);   // red, half covering: drawn first
const vec4  kMid    = vec4(0.0, 1.0, 0.0, 0.5);   // green
const vec4  kNear   = vec4(0.0, 0.0, 1.0, 0.5);   // blue: drawn last, nearest the eye
const float kRadius = 0.45;                       // each disc's radius, in a panel's coordinates
```

Then write the rest yourself (two small functions, over and premultiply, keep `main` short), and run the checks with
Step 12's command.

**Done when** all six pass: Step 7's five pixels, which test the order, the [[layer]], premultiplying, y pointing down
and alpha outside a disc, and the `length`. Step 12 lists them.
@hint
Write over and premultiply first, each one line from Step 9. Then in `main`: which panel, and `p`; for each disc,
whether it covers the pixel, as 1 or 0; the three colours, premultiplied and scaled; the background. Then each panel
as nested overs, read from the inside out: the innermost is drawn first. The pixel takes one panel or the other. If
the right panel comes out darker than the left, look at how the [[layer]] is put over; if a colour is too strong, at
where you premultiply.
@answer
```
// Porter and Duff's over, premultiplied: src in front of dst.
vec4 Over(vec4 src, vec4 dst) { return src + dst * (1.0 - src.a); }
// A colour premultiplied by its coverage.
vec4 Premultiply(vec4 c) { return vec4(c.rgb * c.a, c.a); }

void main()
{
    bool grouped = v_uv.x >= 0.5;                                   // the right panel
    vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;         // -1 to 1 across and down a panel
    float inFar  = 1.0 - step(kRadius, length(p - vec2(-0.3,  0.2)));   // 1 inside the disc, 0 outside
    float inMid  = 1.0 - step(kRadius, length(p - vec2( 0.3,  0.2)));
    float inNear = 1.0 - step(kRadius, length(p - vec2( 0.0, -0.3)));
    vec4 far = Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear;
    vec4 background = vec4(0.0, 0.0, 0.0, 1.0);                     // opaque black
    vec4 inOrder = Over(near, Over(mid, Over(far, background)));    // drawn far to near
    vec4 layer   = Over(near, Over(mid, vec4(0.0)));                // mid and near into a transparent layer first
    vec4 viaLayer = Over(layer, Over(far, background));             // then the layer over the scene
    out_color = vec4((grouped ? viaLayer : inOrder).rgb, 1.0);
}
```

The lines from `far` on are Step 9's maths, line for line. The others:

- **`fract(v_uv.x * 2.0)`**: 0 to 1 across each panel on its own; then `* 2.0 - 1.0` makes it -1 to 1, 0 in the
  middle, so the centres are offsets from the middle.
- **`1.0 - step(kRadius, ...)`**: `step(edge, x)` is 0 below the edge and 1 from it on, so this is 1 inside the disc
  and 0 outside.
- **`grouped ? viaLayer : inOrder`**: it picks one of two values, both already computed. glslang, the GLSL compiler
  `shadertool` runs, compiles it to `OpSelect`, a choice between two values, not a branch.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **near to far everywhere**: 2 of 6. Where all three overlap, rgb(128, 64, 32), in both panels.
- **the order reversed in the left panel only**: 4 of 6, where all three overlap, rgb(128, 64, 32), and where only
  red and green do, rgb(128, 64, 0). **Inside the [[layer]] only**: 4 of 6, (422, 115) rgb(0, 128, 64).
- **the [[layer]] under the far disc**, far over the [[layer]]: 5 of 6, (384, 128) rgb(128, 32, 64).
- **the straight formula throughout**, on colours not premultiplied: 4 of 6, (384, 128) rgb(32, 48, 96) and
  (422, 115) rgb(0, 48, 96). **The [[layer]] premultiplied again** when it is put over gives the very same picture.
- **not premultiplied**: 1 of 6; only `length` passes. Blue alone is rgb(0, 0, 255).
- **the [[layer]] starting opaque black**, `vec4(0.0, 0.0, 0.0, 1.0)`: 5 of 6. It hides the red: (384, 128) is rgb(0,
  64, 128).
- **an over that keeps what is behind's alpha**: 5 of 6. The [[layer]]'s alpha stays 0, so it hides nothing:
  (384, 128) is rgb(128, 64, 128).
- **only the colour scaled by `in`**, alpha left at 0.5: 5 of 6, Step 7's "alpha outside". That check was added to
  the spec for this mistake: without it, all five others passed.
- **no `fract`**, one panel across the picture: 1 of 6. **The panel from 0 to 1**, no `* 2.0 - 1.0`: 1 of 6.
  **Inside and outside swapped**, no `1.0 -`: 1 of 6.
- **y up**, `1.0 - v_uv.y`: 3 of 6. The near disc is at the bottom, and (128, 51) is black.
- **the squared distance against the radius**, `dot(p - centre, p - centre)` in place of `length(p - centre)`:
  3 of 6. The discs grow to radius 0.67, red reaches (422, 115), and there is no `length`.
- **the panels swapped**: passes all six, and no pixel changes, because the two panels are the same picture.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson44.spec --verbose
```

@tests
Where all three overlap, the nearest counts most | pixel (128, 128): 32 64 128
A layer drawn first gives the same picture | pixel (384, 128): 32 64 128
Through the layer, two discs over black | pixel (422, 115): 0 64 128
Over black, a half-covering disc halves its colour | pixel (128, 51): 0 0 128
Where only red and green overlap, green counts twice as much as red | pixel (128, 153): 64 128 0; a colour that keeps alpha 0.5 outside its disc gives 32 64 0
A disc is a distance from its centre | `length` in the SPIR-V

@box At work
A picture that goes dark where a [[layer]] is, a user interface whose panels come out darker than designed, is Step 4:
premultiplied colour multiplied by its alpha a second time. The test that catches it is this lesson's: draw the same
things once directly and once through a [[layer]], and compare. A picture that changes as the camera walks round,
glass in front of what it should be behind, is the order of Step 3. The sort of Step 6 went wrong, or cannot be right
for those [[surfaces]].
@end

# Going deeper

@details Why premultiplied over is associative
Write `A`, `B`, `C` for premultiplied colours and `a`, `b` for the alphas of `A` and `B`. Then
`A over (B over C) = A + (B + C (1 - b)) (1 - a) = A + B (1 - a) + C (1 - a) (1 - b)`. The other way,
`(A over B) over C = A + B (1 - a) + C (1 - (a + b (1 - a)))`, and
`1 - (a + b (1 - a)) = 1 - a - b + a b = (1 - a) (1 - b)`, so the two are the same: the alpha of `A over B` is
exactly how much of `C` the pair hides. The straight formula, with no division, is right only when what is
behind is opaque. True straight over, with the division of Step 2, is the same operation written in other units, and
is associative too.
@end

# Where this shows up next

- [Lesson 45](lesson:45) is about multisampling and resolve. Its Step 7 is alpha to coverage, one of the ways Step 6
  left out. With several samples in a pixel, alpha chooses how many of them a cut-out covers, so its edge gets shades
  in between without sorting.
- [Lesson 46](lesson:46) is about gamma and colour spaces, and the colour in which blending is right.
