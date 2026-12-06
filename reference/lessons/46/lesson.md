lesson: 46
title: Gamma and colour spaces
emoji: 🌗
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, thirty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 45, about ten minutes. A colleague's frame keeps the window and loses the sky: before you open a
hint, say what each rendering does to the samples when it starts and when it ends.

@fixit 45a

# Before you start

@outcome
Why the number a shader writes is not the amount of light the screen gives, and what to do about it. Measured: what a
stored 0.5 means, the sRGB curve beside its 2.2 shortcut, how the curve spends its 256 numbers, mixing colours as
numbers and as light, what an `_SRGB` image does when it is written, blended and read, and what a browser does to a
picture it scales. Then you work the curve with numbers, and write the shader yourself, the curve and a mix done as
light, with no lines given, until the eight checks in `shader-specs/lesson46.spec` pass.

**Time:** about an hour and a quarter: ten minutes of warm-up, thirty of reading with measurements, then five
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A stored number is not an amount of light {background}

Every picture of this course so far was a grid of numbers from 0 to 255 that a shader wrote. `shadertool` renders into
an `R8G8B8A8_UNORM` image, where a shader's 0.5 is stored as 128, and writes the numbers into a PNG as they are; the PNG
says nothing about its colours (it has no colour chunk). A page shows such a picture as sRGB: the CSS Color
specification, Level 4, says "For compatibility, colors specified in HTML, and untagged images must be treated as being
in the sRGB color space unless otherwise specified". And a stored number in sRGB is not the light: worked out from the
standard's curve,

@terminal renders/make.out 1-3

A stored 0.5 is only 0.214 of the light. To show half the light, the number must be 188.
{{sRGB encoding|srgb-encoding|sRGB curve,sRGB-encoded|The curve that turns an amount of light, 0 to 1, into the number stored for it, and back: a straight line near black and, above it, 1.055 times a power of 1/2.4, less 0.055. A stored 0.5 is 0.214 of the light; half the light is stored as 0.735 (188 of 255).}}
is the name for that curve, and every colour that goes to the screen through an `_UNORM` image needs it, written by the
shader. Lesson 40's cube map faces were read as they are stored: there they were taken as numbers, not as light, and
its lighting summed those numbers as if they were light. To sum light, they would be decoded first, or the faces
uploaded as an `_SRGB` format (Step 5). That is this lesson's rule applied; Lesson 40's picture was not measured for it.

## Step 2 · The curve, and the 2.2 shortcut {background}

The sRGB standard (IEC 61966-2-1) defines the curve in two parts: for light `l` up to 0.0031308, the number is
`12.92 l`; above it, `1.055 l^(1/2.4) - 0.055`. Decoding is the same backwards: up to 0.04045, `e / 12.92`; above,
`((e + 0.055) / 1.055)^2.4`. A shortcut often seen is `pow(l, 1 / 2.2)`:

@figure curve

@terminal renders/make.out 4-7

Over the 256 levels of light from 0/255 to 255/255, the shortcut is from 2 below to 8 above the curve, most near black:
at light 1/255 the curve stores 13 and the shortcut 21 (the close-up in the figure). At the join, light 0.0031308, the
line and the power give the same number to within 0.00000003, and decoding at 0.04045 they agree as closely.

## Step 3 · Why store anything but light {background}

Eight bits give 256 numbers. The curve spends them where they are needed:

@terminal renders/make.out 8-11

@figure steps

One step near black is 0.0003 of the light; one step at the top is 0.0089, 29 times as much. Half the numbers go to the
darkest 0.216 of the light. Stored as light, every step would be 1/255: 13 times the curve's step near black, and 0.44
of its step at the top. Why that is the right place, how the eye sees steps in the dark, is not something this
course measured; what is measured is that it is where the curve puts them.

## Step 4 · Mixing numbers and mixing light {background}

Blending (Lesson 44), filtering a texture, averaging samples (Lesson 45): each is a mix of colours, and the light is
what mixes. A mix done on the stored numbers is a different answer:

@terminal renders/make.out 12-13

@figure mixing

In a million random mixes of two stored numbers, the mix of numbers was never brighter than the mix of light, and up
to 73 of 255 darker. Red and green half and half is 128 128 0 mixed as numbers, a dark olive, and 188 188 0 mixed as
light. So: decode, mix, encode.

## Step 5 · What an _SRGB format does {background}

An image of an `_SRGB` format, `R8G8B8A8_SRGB` say, holds encoded numbers, and the GPU does the curve for you at its
edges. Measured on the course's software GPU, lavapipe (llvmpipe; Vulkan 1.4.318), with the reference engine and the
validation layer, version 1.4.357, which reported no error (the last line); no hardware GPU was measured. Beside
`R8G8B8A8_UNORM`: a clear, then a draw of white at alpha 0.5 blended with Lesson 21's `AlphaBlend` over black.
Each image's bytes were copied out as they are, "stored", and the image was also blitted into an `_UNORM` one and that
copied out, "blitted":

@terminal renders/gpu.out 1-8

@figure srgb

Cleared to 0.5, the `_SRGB` image stores 188: written as light, encoded on the way in. The blend of white at 0.5 over
black stores 187: the black already there was decoded, the two mixed as light, the result encoded again (the `_UNORM`
image mixes the numbers: 128). It is 187, not the clear's 188. Worked out exactly, the blend is light 0.5, 187.52 of
255, which rounds to 188; but that is only 0.02 above the edge between the two, and the GPU's blend came out below it.
Why, and how much error the Vulkan specification allows here, was not checked. Blitted into an `_UNORM` image, 188 comes out as 128: decoded on the way out,
0.5 of the light, then stored in the `_UNORM` image as the number 0.5.

The two rows cleared to 0.214041, about the light of a stored 0.5, show what rounding does to a number that falls
just under a half. The `_UNORM` image stores 55 (0.214 is 54.58 of 255). The `_SRGB` image encodes it to 127.49996, just under 127.5, and stores 127; 127
decodes to 54.12 of 255, so the blit gives 54, one less than the `_UNORM` image's 55:

@terminal renders/make.out 17-18

So a round trip through 8 bits can come back one step off where the number falls near the half. A texture of an
`_SRGB` format is decoded when it is sampled the same way, by the Vulkan specification (1.4.357, "Image Reads":
"sRGB to linear conversion is performed on the converted (R,G,B) components"); sampling was not measured here. And by
the same rules (a swapchain image was not measured here), that is what Lesson 36's `_SRGB` swapchain format does on
write: the shader writes light, and the screen gets numbers. Alpha is never encoded: the Vulkan specification (1.4.357,
"Blending") says "The value of A is never sRGB encoded". (Every alpha stored here is 255, the number 1: `AlphaBlend` adds the drawn 0.5 to
half of the 1 already there. The curve leaves 1 as it is, so this measurement cannot show it.)

## Step 6 · Looking at the picture {background}

This lesson's picture (Step 7 shows it; it is also at the top of the page) has black and white stripes a pixel wide
beside a solid grey: at its own size, the stripes give half the light, and the grey that matches them is 188, not 128.
A browser that smooths the picture mixes the stripes' numbers, not their light. Measured in Chromium run by a script,
with no window and no screen: the script sets how many device pixels each page pixel gets, one (DPR 1) or two (DPR 2),
and reads the pixels Chromium draws, on a plain page and on this lesson's page:

@terminal renders/make.out 47-56

On a plain page, shown at half size, the stripes become 127, the number half way, 0.212 of the light: darker than the
solid beside them. A plain page smooths the picture even at its own size when there are two device pixels for each
page pixel, as on a high-density screen: the stripes become 63 and 191, 0.285 of the light instead of 0.5. This page draws its pictures pixel by
pixel (`image-rendering: pixelated`), which mixes nothing: shrunk on a narrow screen, the stripes only become uneven in
width, still black and white (0.545 of the light). So look at the picture here, from a little way off, and the stripes
and the 188 beside them should look about the same. Whether they do on your screen depends on the screen too, and on the
browser: only Chromium was measured.

## Step 7 · The checks, measured {background}

The lesson's picture, four bands from top to bottom: light from 0 to 1 across, encoded; the stripes, then light 0.5
encoded, then the number 0.5; red to green mixed as light; the same mixed as numbers. Where the bands and the thirds
are, and the seven pixels the checks read:

@figure bands

@image 46-right.png The lesson's picture, top to bottom: a grey ramp from black to white; fine black and white stripes on the left third, a light grey in the middle third, a darker grey on the right third; red to green through a bright yellow; red to green through a dark olive.

The checks read seven pixels, each where the 7 pixels from 3 above to 3 below are one colour (a `*` would mark one
that is not): the first column of the ramp, near black and at its middle; two neighbouring columns of the stripes, the
middle third of the second band, and the middle of the third. At each, the lesson's picture and four wrong ones: no
encoding at all, the 2.2 shortcut, the curve without its straight line near black ("no line"), and red and green mixed
as numbers:

@terminal renders/make.out 19-28

How many pixels each wrong picture changes, of the 131,072, and three more: "no Decode", with `Decode` returning its
number as it is, and the stripes worked out from the column's position without rounding it down ("no floor") or two
pixels wide:

@terminal renders/make.out 29-37

Run through the checks, with an eighth that looks for `pow` in the SPIR-V:

@terminal renders/make.out 38-46

The curve without its straight line, `1.055 l^(1/2.4) - 0.055` all the way down, changes 22,336 pixels by at most 3 of
255, in the first column of the top band and in 348 columns of the third. Only one check can tell: the first column of
the ramp, where the line stores 3 and the power alone 1, and the check allows 1 either side. The two checks on the
stripes are there for the two stripe mistakes, "no floor" and two pixels wide: each of those pictures has the lesson's
colours at every other pixel the checks read. Without the line the curve misses 0:

@terminal renders/make.out 14-16

It is below 0 for light under 0.00083 (written out as 0), and a stored 0 decodes to light 0.00083, not black (Going
deeper). "No Decode" changes 32,768 pixels, every pixel of band 2, and fails the check on band 2's middle: Step 9 says
why.

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Draw the four bands: light 0 to 1 across, encoded with the sRGB curve; then black and white stripes a pixel wide,
light 0.5 encoded, and the number 0.5, a third each; then `kRed` to `kGreen` mixed as light and encoded; then the two
mixed as numbers.** Part 3 puts the maths together, has you work it with numbers, and then leaves the shader to you.
The checks draw `shadertool`'s [[quad]], 512 by 256, read the seven pixels of Step 7, and look for `pow` in the SPIR-V.
To look at your own picture exactly as the checks see it, write the same picture to a file and open `mine.png`:

```
shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png
```

(On Linux, `./shadertool.sh` in place of `shadertool.bat`, here and below.) Run the checks with:

```
shadertool.bat --file yours.frag --check shader-specs/lesson46.spec --verbose
```

# Part 3 · Work it out

From here this lesson gives no lines. It gives the maths whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it draws what the maths says. A hint and the answer wait behind each question
and the task.

## Step 9 · The curve and the bands, whole {background}

Steps 1 to 4 each gave one piece. The curve both ways, from the standard (Step 2), for each of red, green and blue on
its own:

```
encode(l) = 12.92 × l                       for light l up to 0.0031308
          = 1.055 × l^(1/2.4) - 0.055        above it
decode(e) = e / 12.92                       for a stored number e up to 0.04045
          = ((e + 0.055) / 1.055)^2.4        above it
```

and the picture, with `x` running 0 to 1 across and the bands a quarter of the height each, band 0 at the top:

```
band 0   encode(x): light from 0 to 1, as numbers
band 1   a third each: the stripes, encode(0.5), and 0.5
         (a stripe is 0 in an even column, 1 in an odd one)
band 2   encode(mix(decode(kRed), decode(kGreen), x)): decode, mix as light, encode
band 3   mix(kRed, kGreen, x): the numbers mixed, to compare
```

@figure bands

Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `l` | an amount of light, 0 to 1 | |
| `e` | a stored number, 0 to 1, as the image holds it (0 to 255 in its bytes) | |
| `x` | how far across the picture the pixel is, 0 at the left edge, 1 at the right | `v_uv.x` |
| the band | which quarter of the height the pixel is in: rows 0 to 63, 64 to 127, 128 to 191, 192 to 255 | from `v_uv.y` |
| the third | which third of the width, in band 1: columns 0 to 170, 171 to 340, 341 to 511 | |
| the column | the pixel's column, a whole number, 0 to 511 | from `gl_FragCoord.x` |
| `kRed`, `kGreen` | the two colours as stored numbers, as a colour picker gives them | (1, 0, 0) and (0, 1, 0.2) |
| `mix(a, b, x)` | `a × (1 - x) + b × x`: `a` at the left edge, `b` at the right | |

Each part, and what it does to the picture:

- **Two parts, chosen by an edge**: the straight line below 0.0031308 and the power from there on, for each channel on
  its own. At the edge itself it does not matter which is taken: the two agree there to 0.00000003 (Step 2's
  terminal), and decoding at 0.04045 the same. Working out both parts and choosing afterwards is fine: at light 0,
  `0^(1/2.4)` is 0 and harmless.
- **The two edges differ**: 0.0031308 is a light, for encoding; 0.04045 is a stored number, the same point of the curve
  seen from the other side (`12.92 × 0.0031308 = 0.04045`).
- **Band 0 is light, encoded**: the image is `_UNORM` and stores the number written as it is (Step 1), so the shader
  writes the number for the light. The middle, light 0.5, is 188.
- **The stripes**: the column's whole number, even or odd, gives 0 or 1, so every other column is white: half the
  pixels black and half white, half the light on average. `gl_FragCoord.x` is the column with its centre at .5, so it
  is rounded down first.
- **The three thirds** put side by side the stripes, half the light; `encode(0.5)`, the number for half the light; and
  the number 0.5, which is not. Step 6 says how to look at them. The thirds' edges are at pixel x 170.7 and 341.3.
- **Decode first**: `kRed` and `kGreen` are colours as stored, the numbers a colour picker gives. Decoded, they are
  light, which can be mixed (Step 4). The curve leaves 0 and 1 where they are, so decoding changes nothing in red's
  and green's own channels; it matters for every number between, such as `kGreen`'s blue, 0.2, which is light 0.033.
  Mixed without decoding, that blue counts six times its share: measured in Step 7, the picture without `decode`
  differs in every pixel of band 2, and band 2's middle stores a blue of 89 where 35 is right.
- **Encode last**: the mix is light, and the image is `_UNORM`: the number written is the encoded light, as in band 0.
- **Band 3 is kept**: it shows what band 2's check rules out, the dark olive in the middle.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 123.6 0.5
**Light 0.2, encoded.** What number does the curve store for light 0.2, out of 255, before rounding? One decimal.
@hint
0.2 is above 0.0031308, so it is the power part: `1.055 × 0.2^(1/2.4) - 0.055`, then times 255.
@worked
`0.2^(1/2.4) = e^(ln 0.2 / 2.4) = e^-0.6706 = 0.51140`, `× 1.055 = 0.53953`, `- 0.055 = 0.48453`, and `× 255 = 123.6`:
stored 124. A fifth of the light takes almost half the numbers. The 2.2 shortcut gives `0.2^(1/2.2) × 255 = 122.7`,
close here; Step 2 measured where it is far off, near black. Without the scale and the offset, `0.2^(1/2.4) × 255`
is 130.4; written unencoded, 0.2 is stored as 51.
@end

@question 0.2633 0.003
**A stored 0.55, as light.** The designer of the fade in fixit 46a, Lesson 47's warm-up, picked a green of 0.55,
as stored. How much light is that?
@hint
0.55 is above 0.04045, so it is the power part of `decode`: `((0.55 + 0.055) / 1.055)^2.4`.
@worked
`(0.55 + 0.055) / 1.055 = 0.5735`, and `0.5735^2.4 = e^(2.4 × ln 0.5735) = e^-1.3344 = 0.2633`. A stored 0.55 is only
about a quarter of the light, not 55 per cent: mixed as a number, it would count more than twice its share. That is
why `decode` comes first, and why leaving it out matters for every number between 0 and 1: `kGreen`'s blue, 0.2, is
light 0.033, and mixed as a number it would count six times its share. The shortcut, `0.55^2.2`, gives 0.2684, outside the tolerance; taken as light, unencoded, it would
be 0.55.
@end

@question 2 0.5
**How much of the ramp is the straight line.** Band 0 is light `x` encoded, with `x = (column + 0.5) / 512` at a
pixel's centre. How many columns of it does the straight part of the curve draw?
@hint
The line is for light up to 0.0031308. Which columns have `(column + 0.5) / 512` that small?
@worked
`(column + 0.5) / 512 ≤ 0.0031308` gives `column + 0.5 ≤ 1.603`: columns 0 and 1, two of the 512. That is why the
check for the line reads column 0, where the line stores `12.92 × 0.00098 × 255 = 3.2`, stored 3, and the power part
alone 1; at column 1 the two round to the same number, 10. Taking the decoding edge 0.04045 for encoding instead gives
21 columns: the two edges are the same point of the curve, one in light and one in stored numbers.
@end

@question 22.5 0.6
**Band 2's blue, a quarter of the way across.** Where `x = 0.25`, what blue does band 2 store, out of 255, before
rounding? `kRed` is (1, 0, 0) and `kGreen` (0, 1, 0.2).
@hint
Decode the two blues first: 0, and the stored 0.2. Mix them with `x`. Then encode the mix.
@worked
`decode(0) = 0`, and `decode(0.2) = ((0.2 + 0.055) / 1.055)^2.4 = 0.2417^2.4 = 0.0331`. The mix is
`0 × 0.75 + 0.0331 × 0.25 = 0.00828` of the light, above the join, so `encode(0.00828) = 1.055 × 0.00828^(1/2.4) -
0.055 = 1.055 × 0.13568 - 0.055 = 0.0881`, and `× 255 = 22.5`: stored 22 or 23. Measured, pixel (128, 160), where
`x` is 0.2510, stores 23. Without `decode` the mix is `0.2 × 0.25 = 0.05`, encoded 63.2: almost three times as blue,
the mistake the check on band 2's middle catches, where it gives 89 and 35 is right. Mixed as numbers, band 3, it is
`0.05 × 255 = 12.75`; mixed as light and not encoded again, 2.1; the middle's blue, `x = 0.5`, is 34.7.
@end

@question 222.7 1
**Encoded twice.** A shader encodes light 0.5, 0.7354, and writes it into an `_SRGB` image, which encodes it again on
the way in (Step 5). What number is stored, out of 255, before rounding?
@hint
Encode 0.7354 as if it were light: the power part again.
@worked
`0.7354^(1/2.4) = e^(ln 0.7354 / 2.4) = e^-0.1281 = 0.8798`, `× 1.055 = 0.9282`, `- 0.055 = 0.8732`, `× 255 =
222.7`: stored 223 where 188 is right. Encoded twice, everything is lighter and greyer, the washed-out look of the box
at the end of this lesson. Measured, a shader that encodes the light a second time before writing it gives rgb(223,
223, 223) at the middle of the ramp, and fails five of the eight checks.
@end

## Step 11 · Your shader {think}

@practice
**Draw Step 9's four bands.** The curve both ways, each as a function of a `vec3` with its two parts chosen by the
edge, for each channel on its own; band 0 the ramp of light, encoded; band 1 the stripes a pixel wide,
light 0.5 encoded and the number 0.5, a third each; band 2 decoded, mixed as light and encoded again; band 3 mixed as
numbers. The input is the [[quad]]'s `v_uv`, as Lesson 03, Step 7 declared it, the push-constant block is Lesson 04's,
and the lesson's two colours follow; start a file with them:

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

const vec3 kRed   = vec3(1.0, 0.0, 0.0);
const vec3 kGreen = vec3(0.0, 1.0, 0.2);
```

Then write the rest yourself, and run:

```
shadertool.bat --file yours.frag --check shader-specs/lesson46.spec --verbose
```

(On Linux, `./shadertool.sh` in place of `shadertool.bat`.)

The checks test the places where this picture goes wrong, each at one pixel or in the compiled shader:

- **the first column of the ramp**, light 0.001: the straight line near black;
- **near black, two columns on**: the standard's curve, not the 2.2 shortcut;
- **the middle of the ramp**: half the light is 188;
- **two neighbouring columns of the stripes**: black, then white, a pixel each;
- **the middle third of band 1**: the solid that matches the stripes is 188;
- **the middle of band 2**: decoded, mixed as light, encoded again;
- **the compiled shader**: a `pow`.

**Done when** all eight pass. Step 12 lists every check and what it measures.
@hint
Write the curve first, encoding and decoding, each one line: both parts worked out, and a built-in that turns "is this
channel past the edge?" into 0 or 1 to choose between them. Then in `main`: how far across, which band, each band's
colour, and the pixel takes the one its band names. For the stripes, start from the pixel's column, rounded down. If
the middle of the ramp is 128, look at where the light is encoded; if the stripes are grey, at the rounding.
@answer
```
// Light to the sRGB encoding, which a page assumes for a PNG without colour chunks:
// a straight line near black, a power curve above it.
vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }
// And back, from a stored number to light.
vec3 Decode(vec3 e) { return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); }

void main()
{
    float x = v_uv.x;                                               // 0 to 1 across
    int band = int(v_uv.y * 4.0);                                   // four bands, top to bottom
    vec3 ramp = Encode(vec3(x));                                    // 0: light from 0 to 1, encoded
    float third = floor(x * 3.0);                                   // 1: stripes, Encode(0.5), 0.5
    vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));
    vec3 halves = third < 1.0 ? stripes : third < 2.0 ? Encode(vec3(0.5)) : vec3(0.5);
    vec3 linearMix = Encode(mix(Decode(kRed), Decode(kGreen), x));  // 2: red to green, mixed as light
    vec3 encodedMix = mix(kRed, kGreen, x);                         // 3: the same, mixed as numbers
    vec3 c = band == 0 ? ramp : band == 1 ? halves : band == 2 ? linearMix : encodedMix;
    out_color = vec4(c, 1.0);
}
```

Each line, and why it is written that way:

- **`mix(..., ..., step(...))`**: `step(edge, x)` is 0 below the edge and 1 from it on, so the mix picks the straight
  line below 0.0031308 and the power from it on, for each channel on its own: the curve of Step 2 in one line. At
  0.0031308 itself Step 2 takes the line and this takes the power; the two agree there to 0.00000003.
- **`vec3(1.0 / 2.4)`**: `pow` of a `vec3` wants a `vec3` exponent; `1.0 / 2.4` divides two constants, which the
  compiler works out once. **`* (1.0 / 12.92)`, `* (1.0 / 1.055)`**: multiplications by constants worked out once, and close
  to dividing but not the same to the last bit. Worked out in float32 on the CPU (numpy; the maintainer's
  `turn/f32.py`, not in your copy), with the constants as the compiler folds them,
  `e * (1.0 / 12.92)` differs from `e / 12.92` by one unit in the last place for 20 of the 256 stored numbers, and
  `(e + 0.055) * (1.0 / 1.055)` from `(e + 0.055) / 1.055` by one or two for 224 of them: far below a level of 255. A
  division on the GPU is itself allowed 2.5 units in the last place (the precision table of the Vulkan specification,
  1.4.357).
- **`int(v_uv.y * 4.0)`**: `v_uv.y` runs 0 to 1 down the picture, so this is 0, 1, 2 or 3, a band of 64 rows each.
- **`floor(x * 3.0)`**: 0, 1 or 2, which third; `third < 1.0 ? ... : third < 2.0 ? ...` picks the first third, else
  the second, else the last.
- **`mod(floor(gl_FragCoord.x), 2.0)`**: the column's whole number, 0 for even and 1 for odd.
- **`Encode(mix(Decode(kRed), Decode(kGreen), x))`**: decode, mix, encode.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **not encoded**, the curve left out both ways: 2 of 8, only the stripes pass. The middle of the ramp is 128.
- **the 2.2 shortcut**, both ways: 6 of 8. Column 0 is 11 and column 2 is 23, where the curve gives 3 and 15.
- **no straight line near black**, both ways: 7 of 8. Only column 0 shows it, 1 where the line gives 3. That check was
  added to the spec for this mistake: without it, all the others passed.
- **the line and the power swapped**, the power below the edge: 4 of 8. Half the light comes out 255.
- **the exponent 2.4, not 1 / 2.4, in `Encode`**: 4 of 8. Half the light comes out 37: darker, not lighter.
- **encoded twice**: 3 of 8. The middle of the ramp is 223, and band 2's middle rgb(223, 223, 103).
- **band 2 mixed as numbers**, `mix(kRed, kGreen, x)`: 7 of 8, rgb(127, 128, 26) at its middle. **Mixed as light
  and not encoded again**: 7 of 8, rgb(127, 128, 4).
- **the middle third the number 0.5**: 7 of 8, 128 where 188 is right.
- **the stripes without `floor`**, `mod(gl_FragCoord.x, 2.0)`: 7 of 8. The even columns get 0.5, grey. **Two pixels
  wide**: 7 of 8, column 85 black. **A solid grey 0.5**: 6 of 8. The two checks on the stripes were added to the spec
  for these: without them, all three passed.
- **the bands upside down**: 1 of 8.
- **no `Decode`**, `Encode(mix(kRed, kGreen, x))`: 7 of 8. Band 2's middle is rgb(187, 188, 89) where 187 188 35
  is right: red and green, made of 0 and 1, come out the same, and only `kGreen`'s blue, 0.2, shows the mistake. The
  blue is in `kGreen` for this: with a kGreen of (0, 1, 0), no pixel differed and no check could see it.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson46.spec --verbose
```

@tests
At light 0.001, the curve's straight line stores 3 | pixel (0, 32): 3 3 3, within 1; without the line, 1
Near black, the curve and not the 2.2 shortcut | pixel (2, 32): 15 15 15
Half the light is stored as 188 | pixel (256, 32): 188 188 188
The stripes: an even column is black | pixel (84, 96): 0 0 0
The stripes: the odd column next to it is white | pixel (85, 96): 255 255 255
A solid half of the light matches the stripes beside it | pixel (256, 96): 188 188 188
Red and green mixed as light | pixel (256, 160): 187 188 35; without `Decode`, 187 188 89
The curve uses pow | `pow` in the SPIR-V

**Done when** all eight pass.

@box At work
A picture that is too dark in the shadows and too strong in its colours, or a blend that goes muddy in the middle, is
usually the curve missing once; one that looks washed out and grey is usually the curve applied twice, by a shader and
by an `_SRGB` image both. The test that finds either is this lesson's: draw half the light in a known way and check it:
white drawn at alpha 0.5 over black in an `_SRGB` image reads back as 187 or 188 (light 0.5 is 187.52 of 255; Step 5
measured 187), and stripes a pixel wide, seen at their own size, match a solid 188 (Step 6). Textures are the other half of it: a colour
texture is stored encoded and read through an `_SRGB` format, and a texture of data (normals, Lesson 33; roughness) is
`_UNORM`, because its numbers are not light.
@end

# Going deeper

@details Why the curve has a straight start
Of the two power curves that come to mind, neither works alone. The scaled one of the standard,
`1.055 l^(1/2.4) - 0.055`, does not go through 0: it is 0 at light 0.00083 and below 0 under it (Step 7). The pure
power `l^(1/2.4)` goes through 0, but rises infinitely steeply there: light 0.0001 would already be stored as 5 of 255
and light 0.0003 as 9, where the line stores 0 and 1 (worked out, not measured). The straight line `12.92 l` does both: it starts at 0 with slope 12.92 and meets the power part at
0.0031308, where both give 0.04045. Step 7 measured what leaving it out of the first one changes here: 22,336 pixels by
at most 3 of 255. Why the standard's authors chose it was not looked up; this is the maths, not their reasons.
@end

# Where this shows up next

- [Lesson 47](lesson:47) is about pipeline caching.
