lesson: 7
title: Interpolation and derivatives
emoji: 🔀
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty of reading with pictures, three short edits, then Step 13, a shader of your own.

# Warm-up

One fixit from Lesson 05, about ten minutes. It is someone else's code, and the task is a test, not a fix: work out
what their tests never try before you open a hint.

@fixit 05a

# Before you start

@outcome
A disc whose edge stays about one pixel wide at any picture size, because your shader measures one pixel, and the nine
checks in `shader-specs/lesson07.spec` passing.

**Time:** about an hour and a half. Ten minutes of warm-up, forty of reading with pictures, three short edits, then
Step 13, a shader of your own.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What w does {background}

Lesson 03, Step 1 wrote `gl_Position` as four numbers, x, y, z and w, always with `w = 1.0`, and said the GPU divides
x, y and z by w. After that division, x and y from -1 to +1 cover the picture, -1 at the left and at the top (Lesson 03,
Step 2). Here is what w is for: give a far point a larger w, and the division puts it nearer the middle of the
picture, and smaller. That is all perspective is.

This vertex shader draws `shadertool`'s plane, a flat square. Its vertices bring three inputs, each at a location.
Lesson 03, Step 3 used the number to wire one shader to the next; here it numbers the plane's vertex data this shader
reads, which Lesson 21, Step 16 sets up. The inputs:

- a position (location 0);
- a normal (location 1), the direction the square faces, which lighting uses from Lesson 09;
- `in_uv` (location 2), a coordinate across the square from 0 to 1 each way.

This shader sets w to each point's distance:

```
// road.vert
#version 450

layout(location = 0) in vec3 in_pos;     // the plane: x and z from -1 to 1
layout(location = 1) in vec3 in_normal;  // unused (see below)
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec2 v_uv;

void main()
{
    // z = 1 is 1 unit away from you, z = -1 is 4 units away
    float distance = 2.5 - 1.5 * in_pos.z;
    // where the point would be on the screen if it were 1 unit away
    vec2 onScreen = vec2(0.9 * in_pos.x, 0.9);
    // w = distance: the GPU divides by it
    gl_Position = vec4(onScreen, 0.0, distance);
    v_uv = in_uv;
}
```

Every corner starts at height 0.9; the division lifts the far ones:

| Corners | `gl_Position` | After dividing by `w` | Pixels from the top, of 256 |
|---|---|---|---|
| near left, near right | (±0.9, 0.9, 0, 1) | (±0.9, 0.9) | 243.2 |
| far left, far right | (±0.9, 0.9, 0, 4) | (±0.225, 0.225) | 156.8 |

The floor covers rows 157 to 242, and its far edge is a quarter as wide as its near one: a floor seen from above.

@details Deeper: why road.vert declares in_normal
Leave it out and the picture is the same, but the validation layer (Lesson 05's checking layer, 1.4.357 here)
warns "Vertex attribute at location 1 not consumed by vertex shader". The plane supplies a normal, so the shader
declares it.
@end

## Step 2 · Blending on a surface seen at an angle {background}

Lesson 03, Step 4: the rasteriser gives each pixel of a triangle a blend of the vertex shader's outputs, weighted by how
near the pixel is to each corner. Lesson 03, Step 5 named three qualifiers. Here are two of them on the floor:
`smooth`, the default, and `noperspective`.

This fragment shader paints eight by eight squares from `v_uv`. Two built-ins are new. `floor(x)` is the whole number
at or below `x`: `floor(2.7)` is 2. `mod(a, 2.0)` is the remainder after dividing by 2: `mod(5.0, 2.0)` is 1.
`mix(a, b, t)`, from Lesson 04, goes from `a` at `t = 0` to `b` at `t = 1`.

```
// checks.frag
#version 450

layout(location = 0) in vec2 v_uv;      // smooth, the default
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 cell = floor(v_uv * 8.0);              // 8 by 8 squares across the plane
    float light = mod(cell.x + cell.y, 2.0);    // 0 or 1, alternating
    vec3 dark = vec3(0.15, 0.2, 0.5);
    vec3 bright = vec3(1.0, 0.85, 0.3);
    out_color = vec4(mix(dark, bright, light), 1.0);
}
```

The right-hand picture puts `noperspective` on `v_uv` in both files.

@image 07-road.png,07-road-np.png The bottom half of each picture. Left, smooth: the rows of squares shrink with distance, as a floor's do. Right, noperspective: the same squares, blended evenly across the screen, bend where the plane's two triangles meet.

**Smooth**, left: down the middle, the eight rows are 31, 18, 12, 8, 6, 5, 3 and 3 pixels tall, near to far, as a
floor's are. The rasteriser gets that by blending `v_uv / w` and `1 / w`, which change evenly across the screen
(Step 3 shows it, and Going deeper says why), and dividing one by the other at each pixel. [Maths day M6](maths:6)
has the formula.

**Noperspective**, right: `v_uv` blended evenly across the screen. Each of the plane's two triangles does that at its
own rate, so the squares bend along the diagonal they share. It is for values measured on the screen itself, such as a
distance in pixels; on a [[surface]] in 3D it is a bug.

@details Draw these two yourself
All four files are in your copy, in `lessons/renders/07` (the right-hand pair as `checks-np.frag` and `road-np.vert`,
with `noperspective out vec2 v_uv;` and `noperspective in vec2 v_uv;`). The left picture, from the course folder:

```
shadertool.bat --file lessons/renders/07/checks.frag --vert lessons/renders/07/road.vert --geometry plane --headless --out road.png --size 256 256
```

@end

## Step 3 · gl_FragCoord's other two numbers {background}

Lesson 04 used `gl_FragCoord.xy`, the pixel's position. `gl_FragCoord.z` is the pixel's depth (the box below), and
`gl_FragCoord.w` is `1 / w`, blended for this pixel. The floor drawn with
`out_color = vec4(vec3(gl_FragCoord.w), 1.0);`:

@image 07-fragw.png gl_FragCoord.w on the floor: dark far away, where w is large, light near you.

| Pixel row | Grey (0 to 255) | `gl_FragCoord.w`, the grey / 255 | `1 / w` from road.vert's numbers |
|---|---|---|---|
| 160, near the far edge | 72 | 0.282 | 0.282 |
| 180 | 116 | 0.455 | 0.456 |
| 200 | 160 | 0.627 | 0.629 |
| 220 | 205 | 0.804 | 0.803 |
| 240, near the near edge | 249 | 0.976 | 0.977 |

The grey rises by 44 or 45 every 20 rows: `1 / w` changes evenly down the screen, so the rasteriser can blend it.

@details Deeper: gl_FragCoord.z, and the last column
`gl_FragCoord.z` is `z / w` with the usual depth range of 0 to 1, where 0 is normally the nearest (Lesson 43 turns
that round). A depth test compares it to keep the nearest [[surface]]: Lesson 21's pipeline builder gets the setter that
turns it on, and Lesson 43 is about its precision. The same floor with road.vert writing `distance - 1.0` as its z gave `gl_FragCoord.z` of 183 out of 255
at row 160, where `z / w = 1 - 1 / w` predicts 183.1.

The last column works `w` out from the row: row 160's centre is at y = 0.254, and road.vert puts y at 0.9 / w, so
w = 3.54. The third decimals differ by the PNG's rounding to whole greys.
@end

## Step 4 · Four pixels at a time {background}

Lesson 02, Step 5: the GPU runs one instruction for many pixels at once, one pixel to a lane, and the lanes sharing an
instruction are a subgroup. Within it, fragment shaders run in
{{quads|quad|quad|A block of two by two neighbouring pixels whose fragment shaders run together, so each can read its neighbours' values.}}:
two by two neighbouring pixels, P0 and P1 on top, P2 and P3 below, at the same instruction together.

So a pixel can read how different a value is at its neighbour. That difference is a
{{derivative|derivative|derivatives,dFdx,dFdy|How much a value changes from one pixel to its neighbour: dFdx across, dFdy down, each computed by subtracting values within a quad.}}:
if `v` is 0.30 at P0 and 0.34 at P1, its derivative across is 0.04.

@figure quad

| Built-in | What it gives |
|---|---|
| `dFdx(v)` | how much `v` changes from one pixel to the next, left to right |
| `dFdy(v)` | how much `v` changes from one pixel to the next, top to bottom |
| `fwidth(v)` | `abs(dFdx(v)) + abs(dFdy(v))`: how much `v` changes across one pixel, either way |

The figure's first lines are the fine rule: each pixel subtracts within its own row or column. The lines headed "Coarse"
are the coarse rule: one pair of differences shared by the whole quad. Plain `dFdx`, `dFdy` and `fwidth` may be fine or coarse,
as the device chooses.

`dFdy` of `v_uv.y` on the floor, scaled up 20 times so it shows:

```
// how much v_uv.y changes from one pixel to the one below
float down = abs(dFdy(v_uv.y));
out_color = vec4(vec3(down * 20.0), 1.0);
```

@image 07-rate.png How much v_uv.y changes per pixel down the screen: dark near you, bright far away.

One pixel down changes `v_uv.y` by about 0.003 near you (grey 15) and 0.046 far away (grey 233): sixteen times as much
floor in one pixel. A texture (an image a shader reads from; Lesson 27 starts them) needs exactly this number to choose
which of its smaller, ready-averaged copies to read (Lesson 29).

@details Deeper: fine against coarse, and why sixteen
In the words of the GLSL reference page, a coarse derivative "will possibly, but not necessarily, include the value for
the current fragment". So which pixels it subtracts is the device's choice. The Vulkan specification says a coarse
derivative should use P0's, as in the figure. GLSL 4.50 has `dFdxFine`, `dFdxCoarse` and the others for
when you must choose, and every Vulkan device supports them, with no feature to turn on. The software GPU this page was
made on draws fine and coarse alike, so the page cannot show the difference.

Sixteen, exactly, between the two edges: the far edge's `w` is four times the near edge's, and the change per pixel
grows with `w` squared.
@end

## Step 5 · Helper pixels {background}

A triangle's edge cuts through quads. A pixel inside needs all of its quad to subtract from, so when a shader takes
derivatives such a quad is still run as four. The pixels outside the triangle are
{{helper invocations|helper-invocation|helper invocations,helpers|A fragment shader run for a pixel outside the triangle, only so its quad's other pixels have neighbours to compute derivatives with; it writes nothing.}}:

@figure helpers

A helper runs the shader like any other pixel, but nothing it writes is kept, its colour included. Its values are
real, though: blended from the triangle's corners at a point outside the triangle, which is what makes a derivative at
the edge come out right. Lesson 08 shows `gl_HelperInvocation`, the built-in that tells a shader it is a helper.

@details Deeper: what a helper may not do, and what helpers cost
The Vulkan specification says a helper's stores and atomic operations have no effect outside its own variables. An
atomic operation is a read, change and write of memory as one step, with no other run's access between; Lesson 57
teaches them. GPUs
commonly run fragments in whole quads, so a triangle covering one pixel can take four lanes for that one pixel: a claim
about hardware that the software GPU here cannot show.
@end

## Step 6 · Derivatives and branches {background}

A derivative needs the neighbour to have computed the same value at the same point in the shader. An `if` that sends
the pixels of one quad different ways breaks that:

@figure branch

Vulkan makes it a rule, and a wider one than the quad: `dFdx`, `dFdy`, `fwidth` and their forms must run where every
pixel of the triangle takes the same path. A texture lookup with `texture()` takes derivatives of its coordinate behind
the scenes (Step 4), so inside such an `if` its result is undefined.

The habit that follows: compute derivatives first, before any `if`, and use them inside.

@details Deeper: the texture forms that need no derivatives
`texture()` chooses its level of detail (which smaller copy to read, Lesson 29) and the shape of the area it filters (Lesson 28) from those
derivatives. `textureLod` (you give the level) and `textureGrad` (you give the derivatives) take none, so they are safe
inside any `if`.
@end

## Step 7 · One pixel, measured {background}

Lesson 04, Step 3 softened a circle's edge with `smoothstep(e0, e1, x)`: 0 below `e0`, 1 above `e1`, a smooth rise
between. Its band, `smoothstep(0.195, 0.205, dist)`, was a hundredth of the picture wide, and it said a fixed band suits
one picture size only. Here is why, and the fix.

Describe the disc by a
{{signed distance|signed-distance|signed distances,signed distance field,SDF|A number per point saying how far it is from a shape's edge: negative inside, zero on the edge, positive outside.}}:
`d = length(p) - 0.25`, with `p` the position from the centre and `length(p)` its distance from it. At 0.3 from the centre `d` is 0.05, outside; on the
edge, 0; at the centre, -0.25.

For this disc, the same fixed band is `smoothstep(-0.005, 0.005, d)`: 0.01 of the height, so 0.64 pixels on a
64-pixel picture.
`fwidth(d)` is how much `d` changes across one pixel, so a band from `-0.5 * fwidth(d)` to `0.5 * fwidth(d)` is about
one pixel at any size. The same 24 by 24 pixels of the edge, magnified seven times:

@image 07-fixed-sizes.png The fixed band at 64, 256 and 1024 pixels square: a staircase (the band is narrower than a pixel), soft, then blurred over about ten pixels.

@image 07-fwidth-sizes.png The band from fwidth at the same three sizes: about one pixel wide each time.

| Picture | Fixed band | Band from `fwidth`, measured pixel by pixel along the edge |
|---|---|---|
| 64 by 64 | 0.64 pixels | 1.05 to 1.44 pixels, 1.28 on average |
| 256 by 256 | 2.56 pixels | 1.01 to 1.42 pixels, 1.27 on average |
| 1024 by 1024 | 10.24 pixels | 1.00 to 1.42 pixels, 1.27 on average |

The fixed band grows with the picture; the `fwidth` band stays between 1.0 and 1.44 pixels at every size (Going
deeper says why it is more than one).

@details Deeper: the 1.44 on the smallest picture
On a 64-pixel picture the edge curves noticeably within one quad, where a difference of two neighbours is no longer
exactly the slope.
@end

# Part 2 · Where the code goes

## Step 8 · The task {background}

**A white disc on black: centred, with a radius of a quarter of the picture's height, round on a picture of any shape,
and an edge one pixel wide measured with `fwidth`. No `if`.** The checks render it 384 by 256, so a disc that is round
only on a square picture shows up as an oval, and they read pixels on the edge itself.

Your shader declares its output and Lesson 04, Step 1's push-constant block (the numbers `shadertool` hands each draw,
`u_resolution`, the picture's size in pixels, among them). It reads no input. The checks also read the compiled
SPIR-V, as Lesson 04, Step 5's did: they want an `OpFwidth`, the instruction `fwidth` compiles to, and no
`OpBranchConditional`, the one an `if` compiles to. Run:

```
shadertool.bat --file yours.frag --check shader-specs/lesson07.spec --verbose
```

# Part 3 · Build it

## Step 9 · A signed distance and a hard edge {quick}

@write
1. `#version 450` on the first line, as in every shader since Lesson 02, Step 8. Then declare `layout(location = 0) out vec4 out_color;` and the push-constant block from Lesson 04, Step 1.
2. In `main`, a position with the centre at (0, 0): `vec2 p = gl_FragCoord.xy / pc.u_resolution - 0.5;`.
3. The signed distance: `float d = length(p) - 0.25;`.
4. A hard edge, with a built-in rather than an `if`: `float inside = 1.0 - step(0.0, d);`.
5. Write it as grey: `out_color = vec4(vec3(inside), 1.0);`.

@why
`- 0.5` | the coordinate runs 0 to 1, so this puts (0, 0) in the middle of the picture.
`1.0 - step(0.0, d)` | `step(0.0, d)` is 0 where `d` is below 0 and 1 elsewhere, so this is 1 inside, with no branch.

@seen The round check, the area check and both checks on the edge fail (Step 10 says why); nothing calls `fwidth` yet, so the `OpFwidth` check fails too.

@mine

## Step 10 · Round on a picture of any shape {think}

`p` runs from -0.5 to 0.5 across and down, so on a wide picture one unit of `p` is more pixels across than down.
Step 9's shader with `--headless --out wide.png --size 384 256`:

@image 07-oval.png,07-round.png Step 9's shader on a picture 384 by 256: an oval 192 pixels wide and 128 tall. Then this step's: a disc 128 by 128.

@write
1. Measure both axes in the same unit, the picture's height, from the centre in pixels:
   `vec2 p = (gl_FragCoord.xy - 0.5 * pc.u_resolution) / pc.u_resolution.y;`.

@why
divided by `.y` on both axes | one unit is the picture's height across and down alike, so 0.25 is the same number of pixels in every direction: round.
the height, not the width | a wider picture then adds room at the sides; sized by the width, a disc on a picture more than twice as wide as tall would be cut off at the top and bottom.

@seen The disc is round now. The edge is still all white or all black, so the check on a pixel across the edge fails, and nothing calls `fwidth` yet.

@mine

## Step 11 · An edge one pixel wide {think}

The edge as a graph: the coverage against `d`, measured in pixels. Far inside it is 1, far outside 0, and the change
happens across one pixel, centred on the edge.

@figure band

@write
1. Measure one pixel in units of `d`: `float w = fwidth(d);`, on its own line, before anything uses it.
2. Replace the hard edge with a band one pixel wide, centred on the edge:
   `float inside = 1.0 - smoothstep(-0.5 * w, 0.5 * w, d);`.

@why
from `-0.5 * w` to `0.5 * w` | half a pixel each side of `d = 0`: centred on the real edge, so the disc keeps its size.
`smoothstep`, not an `if` | a smooth change from 0 to 1 is what a soft edge is, and an `if` around the edge would put `fwidth` where the pixels of one quad do not all go (Step 6).
`1.0 -` | `smoothstep` rises from inside to outside; the disc is the other way round.

@seen

@mine `clamp(0.5 - d / w, 0.0, 1.0)` is the straight-line version of one pixel wide, and passes every check too. `smoothstep(-w, w, d)` draws a softer edge, about two pixels wide, and the check "The edge is one pixel wide" refuses it: pixel (256, 128) comes out 41, not 0 within 24.

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson07.spec --verbose
```

@tests
The inside of the disc is solid white | pixel (192, 128), the centre, is white within 6
Outside the disc is black | pixel (6, 6), a corner, is black within 6
The disc is round on a picture wider than it is tall | pixel (262, 128), 70 pixels right of the centre, is black within 6: inside an oval, outside a round disc of radius 64 pixels
The edge is one pixel wide | pixel (256, 128), half a pixel outside the edge, is black within 24: a one-pixel band centred on the edge has ended there; a wider, fixed or [[moved]] band has not
The edge is blended, not a staircase | pixel (255, 136), 0.07 pixels outside the edge, is grey 105 within 24; a hard edge makes it black
The disc is symmetric about the vertical axis | every pixel's red is within 4 of its mirror image's across the vertical middle line
The disc covers the area its radius implies | the mean brightness is between 0.10 and 0.174: the disc covers pi / 16 x 256 / 384, about 0.131, of the picture
The edge width comes from a hardware derivative | the compiled SPIR-V has an `OpFwidth`
The shader is branch-free | the compiled SPIR-V has no `OpBranchConditional`

**Done when** all nine pass. Every picture and every measured number on this page comes from the course's software
GPU, lavapipe; none from a hardware GPU.

@box At work
A driver's derivatives are tested this lesson's way. Draw something whose derivative is known exactly: on Step 4's
floor, `dFdy(v_uv.y)` is 0.3 / (128 y²), y being the height on the screen after the divide. Read the picture back,
compare within a tolerance. Look where drivers differ: at triangle edges, where helpers supply the neighbour; between
the two halves of a quad; and between the fine and coarse forms. Khronos's conformance test suite for Vulkan drivers has
a group of such tests, `dEQP-VK.glsl.derivate.*` (`dEQP-VK.glsl.derivate.dfdx.texture.basic.float_highp` is one).
@end

@details Deeper: what was measured, and on what
`shadertool` ran on Windows 11, on Mesa's lavapipe (`llvmpipe (LLVM 21.1.7, 256 bits)`, which reports Vulkan 1.4.318),
with validation layer 1.4.357. The runs are in your copy: `lessons/renders/07/make.out` (the numbers of
Steps 1 to 11) and `lessons/renders/07/claims.out` (the layer's messages, fine against coarse, and Step 13's colours).
The sentences from the Vulkan specification are from version 1.4.357. On this GPU `fwidth`, `fwidthFine` and
`fwidthCoarse` draw the same disc at 64, 256 and 1024 pixels, as identical files; a GPU whose plain `fwidth` is coarse
may draw edges that differ slightly.
@end

# Your turn

## Step 13 · Grid lines one pixel wide, with no lines given {think}

One built-in is new: `fract(x)` is `x - floor(x)`, the part after the point, so `fract(2.3)` is 0.3. Everything else is
on this page. The checks tell you what is wrong, a hint is there if you are stuck, and the answer after it.

@practice
**Draw Step 2's eight by eight squares as lines on the floor, each line one pixel wide, near you and far away.** Run
your fragment shader with Step 1's `road.vert` (in your copy as `lessons/renders/07/road.vert`; the command below names
it), and start from `checks.frag`'s declarations.

- A line runs wherever `v_uv.x` or `v_uv.y` is a whole number of eighths, 0 to 1, the floor's edges included.
- A pixel whose centre is on a line is all line; the line fades out smoothly, as `smoothstep` does, to nothing one
  pixel from it, so half a pixel from it is half line. The distance in pixels comes from plain `fwidth` (the check
  looks for that instruction; `fwidthFine` and `fwidthCoarse` compile to others).
- The floor is Step 2's dark, rgb(0.15, 0.2, 0.5); a line, Step 2's bright, rgb(1.0, 0.85, 0.3); part-way, the mix.
- A pixel on two lines is as much line as its larger share, never brighter than a line.
- No `if`.

The 11 checks look where a width in pixels is easy to get wrong:

- **a square's middle**: the floor's blue;
- **near and far**: a line covers its pixel at the near edge, where a square is 31 pixels tall, and at the far one,
  where it is 3 (Step 2). Near you it has ended 1.7 pixels from its centre;
- **the middle line**, `v_uv.x` = 1/2, exactly between pixel columns 127 and 128, so each is half line;
- **the slanted lines**, often passing between the two pixels of one quad. Checked once in a quad's bottom row and
  once in its top row, because a coarse `fwidth` may take a whole quad's differences at P0 (Step 4);
- **a crossing**, the whole picture's brightness, and in the compiled shader an `fwidth` and no branch.

Each check that fails says what is usually behind it.

@image 07-grid.png What the checks expect, as the answer draws it on the course's GPU: the floor of Step 1 with its lines, as thin far away as near you.

Run, from the course folder:

```
shadertool.bat --file grid.frag --vert lessons/renders/07/road.vert --check shader-specs/lesson07-grid.spec --verbose
```

**Done when** all 11 checks pass.
@hint
Three questions, one after another, each answered by something on this page. How far is this pixel from the nearest
line, counted in squares? Multiply `v_uv` by 8 and the lines are at the whole numbers. `fract`, the part after the
point, says how far you are past the last one; the next one is the rest of the way. How many squares is one pixel,
here? Step 7 asked that of the disc's `d` with `fwidth`; ask it of a number that changes evenly across the floor,
because the distance to the nearest line turns round at the line. Divide one by the other and the distance is in
pixels, and Step 11's band turns a distance into an amount of line. Two directions, and a pixel is on a line if it
is on either.
@answer
Count in squares, `g = v_uv * 8.0`, so the lines are where `g` is a whole number. The nearest line is `fract(g)` back
or `1.0 - fract(g)` ahead, whichever is less. `fwidth(g)` is how many squares one pixel spans here, so dividing by it
turns the distance into pixels, and from there it is Step 11's band, one pixel from all line to none. Each direction
gives its own amount, and the larger of the two is the pixel's:

```
#version 450

layout(location = 0) in vec2 v_uv;        // smooth, the default, as in Step 2
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 g = v_uv * 8.0;                                 // in squares: a line where g is whole
    vec2 inSquares = min(fract(g), 1.0 - fract(g));      // to the nearest line, in squares
    vec2 inPixels = inSquares / fwidth(g);               // in pixels: one pixel is fwidth(g) squares
    vec2 lines = 1.0 - smoothstep(0.0, 1.0, inPixels);   // 1 on a line, 0 a pixel away
    float line = max(lines.x, lines.y);                  // on either line
    vec3 floorColor = vec3(0.15, 0.2, 0.5);              // Step 2's dark
    vec3 lineColor = vec3(1.0, 0.85, 0.3);               // Step 2's bright
    out_color = vec4(mix(floorColor, lineColor, line), 1.0);
}
```

Why `fwidth(g)` and not `fwidth` of the distance, as Step 7 took `fwidth(d)`? The disc's `d` keeps rising through its
edge, but the distance to the nearest line falls towards a line and rises again after it. Where a line passes between
the two pixels of one quad, the distance hardly changes across the quad, and `fwidth` of it is small. Divided by it,
the pixel looks further from the line than it is. `g` changes evenly, so `fwidth(g)` is one pixel's worth of squares
wherever the pixel is.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **a width in squares, not pixels**: dividing by a fixed 0.03 instead of `fwidth(g)` makes a line about one pixel wide
  near you, and about a tenth of one far away, where it fades out (4 of 11 pass). A fixed 0.3, wide enough far
  away, makes the near lines about nine pixels wide (3 of 11).
- **`fwidth(v_uv)`, not `fwidth(v_uv * 8.0)`**: a pixel's width in the wrong unit, eight times too small, and the
  lines all but vanish (4 of 11).
- **`fwidth` of the distance**: the slanted lines break into dashes (9 of 11). Only the two checks beside a slanted
  line catch it. Pixel (194, 217), in a quad's bottom row, comes out rgb(54, 63, 124), nearly the floor's blue,
  instead of rgb(192, 168, 91). Pixel (154, 236), in a top row, comes out the floor's own rgb(38, 51, 128) instead
  of rgb(146, 133, 102). On a GPU whose `fwidth` is coarse in the way Vulkan recommends, from the quad's top-left
  pixel, the first is not enough: emulated, (194, 217) comes out rgb(174, 155, 95), within that check's tolerance.
  The second fails with fine derivatives and with each of the four ways a coarse `fwidth` may pair a quad's pixels
  (emulated, all five).
- **`dFdx` or `dFdy` alone**: `dFdx` alone loses the lines across the floor, whose `v_uv.y` does not change along a
  row; `dFdy` alone loses the line down the middle (7 of 11 each).
- **`fract(g)` alone**: each line is drawn on one side of its place only, and the line one square in from the near
  edge is missing from the row the check reads (6 of 11).
- **one direction only**: the lines across the floor are gone (10 of 11: only the near line's check sees it).
- **added, not the larger**: at a crossing the two make about 1.8, `mix` goes past the line colour, and blue drops to
  36 (10 of 11: only the crossing's check sees it). `min` instead draws only the crossings (4 of 11).
- **two pixels wide**, `smoothstep(0.0, 2.0, ...)`, and **a hard edge** with `step` or an `if`: the pixels near a line
  come out too bright, the middle line among them (6, 7 and 6 of 11). The `if` also fails the branch-free check.
- **`noperspective` on `v_uv`**: the squares are blended evenly across the screen, as in Step 2's right-hand picture,
  and the lines bend (4 of 11). This is valid Vulkan, and validation layer 1.4.357 reports nothing (measured with
  Step 2's shaders), although `road.vert` writes `v_uv` smooth. The specification's Interface Matching rules let
  interpolation decorations (the qualifiers, as SPIR-V stores them; Lesson 17) differ between stages, and the
  fragment shader's decides.
- **plain `fwidth`, as the rule asks**: `fwidthFine(g)` draws this picture too on the course's GPU, but it compiles to
  another instruction and fails "The width comes from fwidth" (10 of 11).
- **the colours swapped**: yellow squares with dark lines (4 of 11).

There is no mirror check, although the floor looks symmetric. Its two slanted edges pass exactly through a pixel centre
on every row. On the course's GPU the rasteriser counts that pixel in on the left edge and out on the right: 86
pixels, one per row, are floor on the left and black at their mirror image. Seven more differ from theirs by at
most one level of 255 in any colour channel (93 in all, measured: `claims.out`). Vulkan decides only for an edge two
triangles share, where exactly one of them covers the pixel; for the floor's outer edges, which side is the device's
choice.
@end

# Going deeper

@details Why the fwidth band is a little more than one pixel
`fwidth(d)` is `abs(dFdx(d)) + abs(dFdy(d))`. Where the edge runs straight up or across, one of the two is 0 and the sum
is exactly how much `d` changes across one pixel. Where the edge runs at 45 degrees, `d` changes by 0.71 of a pixel
each way, and the sum is 1.41: the band is wider there. Averaged around a circle, `abs(cos) + abs(sin)` is 4 / π, about
1.27, the average in Step 7's table. `length(vec2(dFdx(d), dFdy(d)))` gives exactly one pixel in every direction; it
costs a square root that `fwidth` does not.
@end

@details Why 1 / w changes evenly across the screen
After the division, a point's screen position is `x / w`. A straight line on the floor stays a straight line on the
screen. Along it, `1 / w` is a straight-line function of screen position, while `w` itself is not.
@end

@details Quads, triangles and VK_KHR_shader_quad_control
The rule in Step 6 names every pixel of the triangle because a device may compute derivatives over more than one quad.
The device extension `VK_KHR_shader_quad_control` is one a device may or may not offer. The course's software GPU
lists it, but `shadertool` does not turn it on, and nothing in this course was run with it. The extension lets a
shader ask for quad derivatives (in GLSL, `#extension GL_EXT_shader_quad_control : require` and
`layout(quad_derivatives) in;`). After that, only the quad has to agree: an `if` that never splits a quad becomes
safe. Without it, the safe habit is the one
in Step 6.
@end

# Where this shows up next

- [Lesson 08](lesson:8) is the other built-ins: which vertex, which instance, which triangle, and `gl_HelperInvocation`.
- [Lesson 12](lesson:12) is the group of lanes that a quad is part of, and what an `if` costs when lanes disagree.
- [Lesson 29](lesson:29) chooses a texture's level of detail from exactly the derivatives of Step 4.
- [Lesson 33](lesson:33) builds a [[surface]]'s tangent directions from the derivatives of its position and coordinate.
