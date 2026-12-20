lesson: 3
title: GLSL fluency
emoji: 🧵
kind: Shader
time: about two and a half hours: twenty minutes of warm-up, an hour of reading with pictures, two short shader edits, and a triangle of your own.

# Warm-up

Two fixits from Lesson 01, each about ten minutes. Both are other people's code. Work out the cause before you open
a hint: that reasoning is the skill. The second one needs Lesson 01 passing: if you are not sure it still does, run
`TestEngine.bat 1` from the `frg` folder first.

@fixit 01a

@fixit 01b

# Before you start

@outcome
A fragment shader that colours a flat square by where each pixel sits on the square, not on the screen: red grows
along one side of it and green along the other. It passes the five checks in `shader-specs/lesson03.spec`.

**Time:** about two and a half hours. Twenty minutes of warm-up, an hour of reading with pictures, two short shader
edits, then a triangle of your own, both stages, with no lines given (Step 10).

@figure route

@labels

# Part 1 · The problem

## Step 1 · The vertex shader {background}

Lesson 02's fragment shader ran once for each pixel whose centre is inside a triangle, and chose that pixel's colour.
Something has to say where the triangle is in the first place.

A triangle is given by its three corners. Lesson 02, Step 1 named a corner a *vertex* (two or more are *vertices*). The
{{vertex shader|vertex-shader|vertex shaders|The shader that runs once for each vertex and writes its position, in clip space, to gl_Position.}}
is the shader that runs once for each vertex, and its one required job is to write where that vertex is.

The smallest one that draws a triangle keeps its three positions in the shader itself:

```
#version 450

vec2 positions[3] = vec2[](
    vec2( 0.0, -0.5),   // top
    vec2( 0.5,  0.5),   // bottom right
    vec2(-0.5,  0.5)    // bottom left
);

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
}
```

Lesson 02's `gl_FragCoord` was a built-in, a variable the GPU fills in. A vertex shader uses two built-ins, one the
GPU fills in and one the shader fills in for the GPU to read:

| Built-in | Who fills it in | What it holds |
|---|---|---|
| `gl_VertexIndex` | the GPU, before the run | which vertex this run is for: 0, 1 or 2 for one triangle |
| `gl_Position` | the shader | where the vertex is: a `vec4`, four numbers in clip space (Step 2) |

So the run for vertex 1 reads `gl_VertexIndex` as 1 and writes `gl_Position = (0.5, 0.5, 0.0, 1.0)`.

The GPU divides the first three numbers by the fourth, `w`. With `w = 1.0` that changes nothing, which is all this
lesson needs; Lesson 07, Step 1 shows what `w` is for.

## Step 2 · Clip space {background}

The position a vertex shader writes is in {{clip space|clip-space|clip-space,clip coordinates|The coordinates a vertex shader writes to gl_Position; after dividing by w, x and y from -1 to +1 and z from 0 to 1 are on screen in Vulkan.}}.
After the division by `w`, Vulkan shows what lands inside this box:

| Axis | Inside the box | Where on the picture |
|---|---|---|
| x | from -1 to +1 | -1 is the left edge, +1 the right |
| y | from -1 to +1 | -1 is the **top**, +1 the bottom |
| z | from 0 to +1 | not a place on the picture: the point's *depth*, usually from 0 at the nearest the picture shows to 1 at the farthest, which the GPU can use to keep the nearer of two triangles ([Lesson 43](lesson:43) turns it round, and shows it is not the distance itself) |

Whatever reaches outside the box is cut off at its edge: *clipped*, hence the name. Step 1's triangle, in the box:

@figure clip

OpenGL, an older interface many tutorials use, puts y = -1 at the **bottom**: a vertex shader written for it draws
upside down in Vulkan.

@details Deeper: depth, and where the box becomes pixels
OpenGL's z runs from -1 to +1, not 0 to 1, so a shader [[moved]] between the two APIs can get its depth wrong as well.
[Lesson 24](lesson:24) turns the box into pixels, and Lesson 43 shows what the 0 to 1 depth range does to precision.
@end

## Step 3 · The wire between the stages {background}

The GPU draws in *stages*: the vertex shader is one, the fragment shader a later one. To give each pixel something
from its triangle's corners, the two are joined. In Lesson 02, `out` marked the colour handed to the picture; here the
vertex shader has an `out` too, and the fragment shader reads it with an `in`:

```
// triangle.vert
#version 450

vec2 positions[3] = vec2[](vec2(0.0, -0.5), vec2(0.5, 0.5), vec2(-0.5, 0.5));
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) out vec3 v_color;   // one colour for each corner

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    v_color = colors[gl_VertexIndex];
}
```

```
// triangle.frag
#version 450

layout(location = 0) in vec3 v_color;    // a blend of the corners' colours, for this pixel
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);
}
```

The {{location|location|locations|The number in layout(location = N) that connects one stage's output to the next stage's input; they are matched by number, never by name.}}
is the wire: an `out` at location 0 feeds the next stage's `in` at location 0. Names play no part: with `v_color`
renamed in `triangle.frag` alone, the picture is the same, byte for byte (measured). Run the two together:

```
shadertool.bat --file triangle.frag --vert triangle.vert --headless --out smooth.png --size 256 256
```

@image 03-smooth.png The two shaders above, rendered by shadertool: red at the top corner, green bottom right, blue bottom left, and every pixel between a blend.

## Step 4 · What the rasteriser does {background}

Between the two shaders sits a stage you cannot program, the {{rasteriser|rasteriser|rasterizer,rasterisation,rasterization|The fixed stage between vertex and fragment shaders that finds the pixels a triangle covers and blends the vertex outputs for each of them.}}.
For each triangle it:

1. takes the three positions the vertex shader wrote;
2. finds the pixels whose centres the triangle covers (Lesson 02, Step 1);
3. for each of those pixels, works out three weights, b0, b1 and b2, that add up to 1 and say how close the pixel is
   to each corner (they are called barycentric coordinates);
4. blends every output of the vertex shader with those weights, and hands the result to the fragment shader.

@figure wire

So a pixel at the red corner gets nearly all red; one halfway along the edge between red and green gets half of each;
one in the middle gets about a third of each.

## Step 5 · Choosing how a value is blended {background}

Not every value should be blended. A *qualifier* is a word written before a declaration that changes how it
behaves; one before `out` and `in` chooses how the value is blended:

| Qualifier | What the fragment shader gets |
|---|---|
| `smooth` (the default) | Step 4's blend, corrected for perspective (Going deeper) |
| `noperspective` | the blend without that correction; rarely wanted |
| `flat` | no blend: every pixel of the triangle gets one vertex's value, the *provoking vertex*'s (the first vertex, unless changed: Lesson 22) |

In Vulkan the fragment shader's input decides: a `flat in` fragment shader run with the smooth `triangle.vert` draws
exactly the flat picture below. Write it on both sides anyway, so the two files agree:

```
layout(location = 0) flat out vec3 v_color;   // triangle.vert
layout(location = 0) flat in vec3 v_color;    // triangle.frag
```

@image 03-smooth.png,03-flat.png The same triangle, smooth and flat. Flat gives every pixel the first vertex's red.

Use `flat` for values that mean nothing in between, such as a material number (5 for wood, 7 for stone): halfway
between is not material 6. An integer input of a fragment shader must be `flat`; GLSL refuses one without it.

# Part 2 · Where the code goes

## Step 6 · What arrives in this lesson's shader {background}

This lesson's spec file (Lesson 02, Step 7) draws `shadertool`'s plane, a flat square seen from above at an angle,
with `shadertool`'s own vertex shader. Among its outputs is this one:

```
layout(location = 0) out vec2 v_uv;      // (0, 0) at one corner of the plane, (1, 1) at the opposite one
```

`v_uv` is the point's [[surface]] coordinate: where it is on the square itself, wherever the square appears on the
screen (shader code calls it `uv`). So your fragment shader declares a `vec2` input at location 0.

What if it declares something else? Each shader is valid alone, so that is no compile error. The mismatch exists only
once Vulkan joins the shaders of a draw, with its other settings, into one object: the pipeline, which Lesson 02,
Step 6 named (Lesson 21 builds one; `vkCreateGraphicsPipelines`, below, makes one). Run Step 3's `triangle.frag`,
which reads a `vec3`, on this plane:

```
shadertool.bat --file triangle.frag --geometry plane --headless --out nowire.png --size 256 256
```

@terminal renders/make.out 15-27

(The last line is printed by the script that made this page's pictures: `shadertool` still exits with 0.)

@image 03-nowire.png What it drew anyway: the plane, with the two numbers that were written read as red and green, and whatever the third happened to be (here 0) as blue.

The message comes from the *validation layer* (Lesson 10 sets it up; here version 1.4.357, on the course's software
GPU). Vulkan can load this checking layer between a program and the driver, the graphics card maker's software
(Lesson 01, Step 2). It checks each call against the rules of Vulkan's specification, the document that defines
Vulkan. It names the location and the component (2, the third number) that nobody wrote, and the input that reads it,
a `vec3`. Then it quotes the broken rule ("The Vulkan spec states:": here "spec" means the specification, not a file
in `shader-specs`) and links to it. The end of the link, cut in two by the wrapping, is the rule's name,
`VUID-RuntimeSpirv-OpEntryPoint-08743`: a
{{VUID|vuid|VUID,VUIDs|A valid usage ID: the name the Vulkan specification gives one rule, of a command, a structure or a shader's interface, such as VUID-RuntimeSpirv-OpEntryPoint-08743. The validation layer names the rule it saw broken by it.}},
a valid usage [[ID]]. `shadertool` only prints the report and carries on, so there is a picture. Without the layer,
nothing says anything: with `--no-validation` added, no message, exit code 0, the same picture (measured).

**Colour the plane by its [[surface]] coordinate: red from `v_uv.x`, green from `v_uv.y`, blue 0. Do not rebuild the
coordinate from `gl_FragCoord`, which is where the pixel is on the screen, or read the colour from a texture (a
picture a shader reads colours from; Lesson 26): use what the vertex stage sends.**

```
shadertool.bat --file yours.frag --check shader-specs/lesson03.spec --verbose
```

# Part 3 · Build it

## Step 7 · Read the input {quick}

@write
1. Declare the input: `layout(location = 0) in vec2 v_uv;`, matching the vertex stage's output.
2. Declare the output as in Lesson 02: `layout(location = 0) out vec4 out_color;`.
3. Write `out_color = vec4(v_uv, 0.0, 1.0);`: the two components become red and green.

@why
`vec2` at location 0 | it must match what the vertex stage writes there, in location and in size (Step 6).
`vec4(v_uv, 0.0, 1.0)` | a `vec4` can be built from a `vec2` and two numbers; the components go in order: red, green, blue, alpha.
not `gl_FragCoord` | Step 9's second and third checks catch it (measured with Step 8's clamp kept: 3 of 5 pass).

@seen The plane goes from black at one corner to yellow at the opposite one, with red at one of the other two corners and green at the other. One check fails: it wants a call to one of GLSL's built-in functions, which the next step introduces.

@mine

## Step 8 · Do not trust the range {think}

Every corner's `v_uv` is between 0 and 1, and on this plane every pixel's is too. A shader painting red where `v_uv`
is outside 0 to 1 and green elsewhere gives 5,268 green pixels and no red ones. It is not promised, though: in some
settings the blend is worked out just past the triangle's edge, and lands outside (Deeper, below).

A colour is clamped when it is stored (Lesson 02, Step 9: 255.0 stored as 1.0), so it would not show here. An index
into an array is not clamped, and one past the end is a bug. So clamp what must stay in range.

GLSL has built-in *functions* too, ready to call: `clamp(x, low, high)` gives `x` kept between `low` and `high`, and
`min` and `max` are two more. [Lesson 04, Step 5](lesson:4#step-5) lists the ones worth knowing.

@details Deeper: when the blend lands outside the corners' range
With multisampling ([Lesson 45](lesson:45)), coverage is tested at several points of each pixel. A pixel whose centre
is outside the triangle, but with one of those points inside, is still shaded. The specification lets the GPU
work the blend out anywhere in the pixel: at its centre, say, which is past the edge. There one weight is below 0, so
the value is beyond the corners' range. Declaring the input `centroid in` makes the GPU pick a point inside both the
pixel and the triangle; the price is that derivatives of it ([Lesson 07](lesson:7)) are less exact. No later lesson in
this course uses it.
@end

@write
1. Clamp the coordinate with the built-in: `vec2 uv = clamp(v_uv, 0.0, 1.0);`.
2. Write `uv`, not `v_uv`: `out_color = vec4(uv, 0.0, 1.0);`.

@why
`clamp` | it says in one word what you mean. `min(max(v_uv, 0.0), 1.0)` means the same and passes too (`min` and `max` are built-in functions too); `clamp` is just clearer.
`clamp(v_uv, 0.0, 1.0)` with floats | clamp has a form that takes a `vec2` and two `float`s, clamping each component to the same range.
a new variable | the input stays as it arrived, so you can compare the two while debugging.

@seen All five pass. The picture is the same as after Step 7. The clamp is for the [[surfaces]] where a value does land outside.

@mine

# Run the checks

## Step 9 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson03.spec --verbose
```

@tests
The centre of the plane is olive: half red, half green | pixel (128, 128), near the middle of the plane, is rgb(128, 128, 0) within 20: the coordinate there is about (0.5, 0.5)
Red increases across the [[surface]] | along row 128, from x = 70 to 185 (the plane spans 68 to 187 there), red never falls by more than one level and climbs by at least 128 in all (mine: 6 to 249), so a red that never changes fails
Near the plane's corner, the colour comes from the plane, not the screen | pixel (60, 150), near the corner where the coordinate is (0, 1), is rgb(17, 241, 0) within 30. Rebuilt from `gl_FragCoord`, it is (60, 150, 0) (measured)
The shader calls a GLSL built-in | the compiled SPIR-V (Lesson 02, Step 6) has an `OpExtInst`, the instruction a built-in function such as `clamp` becomes
No texture is sampled | the compiled SPIR-V has no `OpImageSampleImplicitLod`, the instruction that reads a texture (Step 6): the colour comes from the wire

**Done when** all five pass.

@box At work
A test of blending needs a value it can predict: Step 9's third check reads a pixel whose blended coordinate is
known, so a driver that blends wrongly, or confuses two outputs, fails it. And Step 6's mismatch drew something
plausible with no error: test suites run with the validation layer on for that reason.
@end

# Your turn

## Step 10 · A triangle of your own, both stages, with no lines given {think}

Everything this needs is in Steps 1 to 5.

@practice
**Draw one triangle, with a vertex shader and a fragment shader of your own.** Each corner is given as a point in the
256 by 256 picture, in pixels from its top-left corner, with the colour it carries. In the picture, x runs right and y
down, so (256, 256) is its bottom-right corner.

| Vertex | Its corner, in pixels | Its colour |
|---|---|---|
| 0 | (128, 32), near the top | red, (1, 0, 0) |
| 1 | (224, 224), at the bottom right | green, (0, 1, 0) |
| 2 | (32, 160), on the left | blue, (0, 0, 1) |

- The vertex shader writes each corner's position in clip space. Work out each one from Step 2's table before you
  write anything: the picture's edges are where clip space ends.
- Each corner's colour travels to the fragment shader on the wire, and is blended on the way (Step 4), so the
  triangle's centre is about a third of each.
- The fragment shader writes the colour it receives. It does not use `gl_FragCoord`: the colour comes from the wire.

@image 03-corners.png What the checks expect, as the answer draws it on the course's GPU: red at the top corner, green at the bottom right, blue on the left, a blend between, and black around it.

Write the two files, `corners.vert` and `corners.frag`, and run them together:

```
shadertool.bat --file corners.frag --vert corners.vert --check shader-specs/lesson03-corners.spec --verbose
```

**Done when** all 9 checks pass. They read:

- a pixel near each corner, the centre and the middle of the right edge;
- two pixels outside that must stay black;
- how much of the picture is lit;
- the compiled fragment shader, for `gl_FragCoord`.

If the validation layer reports an error, a tenth check, "The shader runs without validation errors",
appears and fails (Step 6 shows the usual cause). Each failing check says what is usually behind it.

Give both files on every run. Without `--vert`, `shadertool` uses its own vertex shader, a `vec2` at location 0 over
the whole picture: measured, 1 of 10 checks passes, and the validation layer reports Location 0 Component 2 written by
nobody.
@hint
Two separate pieces of thinking. **Where:** clip space runs from -1 at the picture's left edge to +1 at its right, 2
units over 256 pixels, and the same from -1 at the top to +1 at the bottom. So how many pixels make one unit, and where
does pixel 0 land? Try it on the first corner: (128, 32) is the middle of the picture across, and an eighth of the way
down. **What colour:** Step 3's pair already sends a colour for each corner and blends it; what changes here is only
where the corners are.
@answer
One unit of clip space is 128 pixels (2 units over 256), and pixel 0 is at -1, so a point at `p` pixels is at
`p / 128 - 1` on each axis: (128, 32) becomes (0, -0.75). No flip is needed: in Vulkan, y runs down the picture, as
the pixels' y does (Step 2). The colours are listed in the same order as the positions and both are read with
`gl_VertexIndex`, so each corner carries its own. The vertex shader:

```
#version 450

// The three corners, in clip space: a pixel p of the 256 by 256 picture is at p / 128 - 1 on each axis,
// so the picture's left and top edges are -1 and its right and bottom edges +1 (Step 2: y is -1 at the top).
vec2 positions[3] = vec2[](
    vec2( 0.0,  -0.75),   // pixel (128, 32), near the top
    vec2( 0.75,  0.75),   // pixel (224, 224), bottom right
    vec2(-0.75,  0.25)    // pixel (32, 160), on the left
);
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) out vec3 v_color;   // one colour for each corner, blended on the way

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);   // w = 1: the division by w changes nothing
    v_color = colors[gl_VertexIndex];
}
```

and the fragment shader, which only writes what arrives:

```
#version 450

layout(location = 0) in vec3 v_color;    // the same location as the vertex shader's output: the wire
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);      // the blend the rasteriser made for this pixel
}
```

The rasteriser does the rest: for each pixel inside, three weights that add up to 1 (Step 4). So red, green and blue
add up to about 255 at every pixel of the triangle (254 to 256, measured): every pixel is a third of white, and only
the mix changes. That is what the brightness check counts on: the triangle's area is 0.234 of the picture, and a third
of that is 0.078.

Measured with the checks and validation layer 1.4.357, on the course's software GPU (the run's output is in your copy,
`lessons/renders/03/turn.out`), each mistake made in this answer alone:

- **upside down, y as OpenGL has it** (each y with its sign turned round): 4 of 9 pass. The triangle is mirrored top
  to bottom: the three pixels near the corners are black, and pixel (200, 64), outside the triangle asked for, is
  lit, rgb(39, 204, 12).
- **pixels divided by 128, without the `- 1`**: 3 of 9. The triangle [[moves]] down and to the right, almost off the
  picture: 3,456 pixels of it are left at the bottom right, and none of the checked pixels is among them.
- **pixels divided by 256**, as if 0 to 1 were clip space: 3 of 9. A triangle half as wide and half as tall, in the
  bottom-right quarter.
- **`flat`**, on both sides or on the fragment shader's input alone: 4 of 9. Every pixel is the first vertex's red,
  rgb(255, 0, 0).
- **`flat` on the vertex shader's output alone**: passes all 9, with the same picture as the answer and no validation
  message. The fragment shader's input decides (Step 5). Take it out anyway: the vertex file would claim something
  the picture does not do.
- **the wire at two locations**, the output at 1 and the input at 0: 3 of 10. The triangle is drawn with a value
  nobody wrote: black here, on the course's GPU (another GPU may show anything). The tenth check fails: the
  validation layer names `VUID-RuntimeSpirv-OpEntryPoint-08743`, Step 6's rule.
- **the colours in the other order**, blue first: 6 of 9. The top corner is blue and the left one red; green stays in
  the middle of the list, so its check passes.
- **`w` of 0**, `vec4(position, 0.0, 0.0)`: 3 of 9. Nothing is drawn: not one pixel is lit.
- **the colour worked out from `gl_FragCoord`**, the weights rebuilt from where the pixel is: 8 of 9. The picture is
  the answer's to within one level (187 pixels differ, by 1), so only the check on the compiled shader sees it.
- **not a mistake**: the corners written in pixels and turned into clip space in the vertex shader, as `p / 128 - 1`,
  passes all 9 with exactly the answer's picture.
@end

# Going deeper

@details Why integers must be flat
A blend of two integers is usually not an integer, and GPUs blend in floating point. Rather than pick a rounding for
you, GLSL refuses: a fragment input that is an integer, or contains one, must be declared `flat`.
@end

@details Why perspective changes the weights
On a [[surface]] seen at an angle, equal steps across the screen are not equal steps across the [[surface]]: the far
half of a road takes fewer pixels than the near half. Blending by screen position alone would bunch a texture up at
the near end. `smooth` corrects for that using each vertex's `w`. With `w = 1.0` at every corner, as in this lesson,
there is nothing to correct, and the weights are exactly Step 4's. Lesson 07 shows the difference in pixels, and maths
day M6 derives the correction.
@end

@details The same operation with a branch, a select and arithmetic
`if (u >= 0.5) c = 1.0; else c = 0.0;`, `c = (u >= 0.5) ? 1.0 : 0.0;` and `c = step(0.5, u);` give the same answer,
0.5 included (measured: `step` is 1 at its edge, so `>` in place of `>=` would differ there). In
the compiled SPIR-V the `if` is a branch (`OpBranchConditional`); the `?:` is a select (`OpSelect`), which computes
both sides and picks one with no branch at all; `step` is a built-in (`OpExtInst`). That is glslang 16.4's SPIR-V,
measured here; another compiler may choose otherwise. The driver's compiler may still turn any of them into
another, so the SPIR-V shows what you asked for, not what runs. Lesson 12 is where the difference matters.
@end

# Where this shows up next

- [Lesson 04](lesson:4) draws pictures from the pixel's position alone, `gl_FragCoord`: the right input there, because the picture it draws is the screen itself.
- [Lesson 07](lesson:7) looks closely at the blend: how fast it changes from pixel to pixel, and why that matters.
- [Lesson 17](lesson:17) reads the locations out of compiled shaders and reports a pair that does not match, with or without the validation layer.
