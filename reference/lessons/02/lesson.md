lesson: 2
title: What a shader actually is
emoji: 🎨
kind: Shader
time: about an hour and a half. Steps 1 to 7 are reading; Steps 8 to 10 are three short edits; Step 12 is a shader of your own.

# Before you start

@outcome
A fragment shader that fills the whole picture with one orange, and passes the four checks in
`shader-specs/lesson02.spec`.

**Time:** about an hour and a half. Steps 1 to 7 are reading; Steps 8 to 10 are three short edits, each run and
looked at; Step 12 is a shader of your own.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Millions of small questions {background}

A screen of 1920 by 1080 has about two million pixels. Redrawn 60 times a second (each redraw is a *frame*), that is
about 124 million colours to decide every second. A GPU is built for this case: one small calculation, run for a very
large number of pixels at once.

That small calculation is a {{shader|shader|shaders|A small program the GPU runs many times over, once for each vertex or pixel (or each item of work), each run independent of the others.}}:
a program the GPU runs over and over, once for each thing it is given. This lesson's kind decides a pixel's colour:
the {{fragment shader|fragment-shader|fragment shaders|The shader that runs once for each pixel a primitive covers and decides that pixel's colour.}}.
(Another kind runs once for each vertex, a corner of a triangle.)

Most of what a GPU draws is made of triangles (Lesson 03, Step 4 shows how one is turned into pixels). Which pixels
does the fragment shader run for? The ones whose centre a triangle covers:

@figure coverage

## Step 2 · The smallest shader {background}

Here is a whole fragment shader. It colours every pixel it runs for red:

```
#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(1.0, 0.0, 0.0, 1.0);
}
```

It is written in GLSL, the shading language this course writes its shaders in. It looks like C: a `main` function,
semicolons, braces. Line by line:

| Line | What it means |
|---|---|
| `#version 450` | which version of GLSL the file is written in. Every shader in the early lessons starts with this line |
| `layout(location = 0) out vec4 out_color;` | an output: four numbers the shader hands on. The location is a number that says where an output goes; for a fragment shader, `location = 0` is the first colour picture being drawn into. An output at a location nothing is drawn into goes nowhere. (Lesson 03, Step 3 shows locations wiring one shader to the next.) |
| `vec4(1.0, 0.0, 0.0, 1.0)` | four floats: red, green, blue and alpha (how opaque the colour is), each from 0 to 1. This one is full red, fully opaque |

The difference from C++ is not in the text. **This `main` is what Step 1's figure ran 24 times**, once per covered
pixel, and each run is on its own: it cannot see what the run for the next pixel is doing. A triangle that covers
40,000 pixels runs it at least 40,000 times, every frame (a few more along its edges: Step 5's Deeper box says why).

@details Deeper: shaders that start with #version 460
The ray-tracing shaders from Lesson 115 start with `#version 460`: glslang, the GLSL compiler, refuses ray tracing and
ray queries at 450 (measured, glslang 16.4). The mesh shaders of Lesson 90 start with 460 too, though glslang accepts
them at 450.
@end

## Step 3 · Where the pixel comes from {background}

`main` takes no arguments. So how does a run know which pixel it is colouring? Before each run, the GPU fills in some
variables, called {{built-ins|built-in|built-in variable,built-in variables,built-ins|A variable the GPU fills in for every run of a shader, such as gl_FragCoord, the position of the pixel being coloured.}}.
Their names start with `gl_`.

The one a fragment shader uses most is `gl_FragCoord`: the position of the pixel being coloured, in pixels, measured
to the pixel's centre. The top-left pixel is at (0.5, 0.5), the one to its right at (1.5, 0.5). With it, each run can
do something different:

```
#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    float x = gl_FragCoord.x / 800.0;    // 0 at the left edge, 1 at the right, for a picture 800 pixels wide
    out_color = vec4(x, 0.0, 0.0, 1.0);  // red grows from left to right
}
```

That is the whole pattern of a fragment shader: built-ins tell each run where it is.

The 800 fits one width only. This course's check picture (Step 7) is 256 pixels wide, so there the right edge reaches
255.5 / 800 = 0.32, which is 81 of 255. Lesson 04 gives the shader the real size.

## Step 4 · How GLSL differs from C++ {background}

GLSL reads like C, and differs from C++ in four ways that matter:

| Difference | What it means for you |
|---|---|
| no pointers, no recursion, array sizes fixed when compiling | no `vec3* p`, no `vec3 a[n]` with `n` known only at run time, no function that calls itself |
| vectors are built in | `vec2`, `vec3` and `vec4` (two, three or four floats) are part of the language: `vec3 b = a * 2.0;` doubles each of `a`'s numbers, and `dot(a, b)` multiplies them part by part and adds, giving one number (Lesson 04, Step 5) |
| swizzles | letters after a vector pick its components, in any order. `x y z w` and `r g b a` both name the four components, first to fourth: if `c` is `vec4(1.0, 0.5, 0.0, 1.0)`, `c.bgr` is `vec3(0.0, 0.5, 1.0)` and `c.xy` is `vec2(1.0, 0.5)` |
| floats first | the 32-bit `float` is what a GPU is fastest at: use it unless you have measured a reason not to |

@details Deeper: why GLSL is built this way
**No pointers or recursion.** The compiler inlines function calls (puts a copy of the function's body where it is
called) and keeps each run's variables in registers (Step 5) wherever it can; Lesson 13 shows when they spill to memory. There is
no general stack per run to recurse on or point into. An extension adds a kind of pointer into buffers; Lesson 75
uses it.

**Vectors.** Graphics is vector maths, so the language has it. On today's GPUs a `vec3` multiply is three ordinary
multiplies for each run: the speed comes from running many pixels at once (Step 5), not from the vector. A swizzle
usually costs nothing, because each component sits in a register of its own.

**Floats.** Integer adds and bit operations are fast too. Integer division is slow: most GPUs have no instruction for
it, and the compiler builds it from several (not measured here). `double` is much slower on gaming GPUs, and optional in Vulkan, which
calls the ability `shaderFloat64`. How much slower? Nvidia publishes the GeForce RTX 4090 at a peak of 82.6 TFLOPS (trillion operations a second) in
`float`: 16,384 arithmetic units (Step 5 calls them lanes), two operations a cycle in a fused multiply-add (a multiply
and an add as one instruction), at 2.52 GHz. Each of its streaming multiprocessors (Nvidia's block of lanes) has two
`double` units for every 128 `float` lanes, a rate of 1 to 64, which makes 1.29 TFLOPS in `double`. These are
Nvidia's figures, not measured here; this page checked only the arithmetic.
@end

## Step 5 · Your shader never runs alone {background}

This is the idea Lessons 12 to 14, in Chapter 3, are built on. Today you need only its shape.

A CPU core fetches an instruction, decodes it and runs it, on one set of data. On a GPU, every pixel of a triangle
runs the same shader: the same instructions in the same order, only the data differs. So the hardware decodes each
instruction once, and one decoder feeds a row of arithmetic units, each working on its own pixel.

Each of those units, with its own registers (the small storage slots that hold the values it is working on), is a
{{lane|lane|lanes|One of the arithmetic units that share an instruction stream; each runs one invocation of the shader.}}.

The lanes that share one instruction stream form a
{{subgroup|subgroup|subgroups|The group of lanes that run one instruction stream together; its size belongs to the hardware.}}:
Vulkan's neutral name, where each vendor has its own (the Deeper box below lists them).

How many lanes a subgroup has belongs to the hardware, not to your code. lavapipe, the GPU made of software that this
course checks its shaders on, reported 8 on the machine these pages were made on (measured: Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)`); public sources give 32 for Nvidia. So code asks, and never assumes: the engine
reads the size from the device in Lesson 10.

Sharing one instruction stream has a consequence when an `if` (a branch) sends some lanes of a subgroup one way and
the rest the other:

@figure lockstep

This is {{divergence|divergence|divergent,diverge|Lanes of one subgroup taking different sides of a branch, so the group runs both sides one after the other.}}.
The branch itself is not the cost; lanes of one subgroup disagreeing is.

@details Deeper: the few extra runs along a triangle's edge
Inside a subgroup, a fragment shader's pixels run in 2 by 2 squares called quads, so the hardware can tell how fast a
value changes from one pixel to the next (Lesson 07, Step 4). A quad on a triangle's edge can have pixels outside the
triangle. GPUs commonly run all four anyway, and throw away what the outside ones compute: those are Step 2's few extra
runs (a claim about hardware that the software GPU here cannot show). Lesson 07, Step 5 names them helper invocations and says when a quad is run as four.
@end

@details Deeper: subgroup sizes by hardware
| Hardware | Lanes in a subgroup | Their name |
|---|---|---|
| Nvidia, every generation so far | 32 | warp |
| AMD GCN | 64 | wavefront |
| AMD RDNA | 32 or 64, chosen by the driver | wave32, wave64 |
| Intel Xe2 (Arc B-series) / earlier Arc and integrated | 16 or 32 / 8, 16 or 32, depending on the shader | SIMD width |
| Arm Mali Bifrost / Valhall | 4 or 8 / 16 | warp |
| Qualcomm Adreno | 64 or 128 | wave |
| this course's software GPU (lavapipe) | 8 with 256-bit vectors, 4 with 128-bit ones: even one machine can give two answers | subgroup |

Only the last row was measured here. The others were not run on that hardware, nor checked against the vendors' own
documents for this page: take them as a guide, and ask your GPU. From C++ the device reports the size in
`VkPhysicalDeviceSubgroupProperties::subgroupSize`, which the engine's description of each GPU keeps as
`subgroupSize`; inside a shader it is the built-in `gl_SubgroupSize`.
@end

## Step 6 · From text to pixels {background}

The shader you write is translated twice before it runs:

@figure compile_path

SPIR-V is the binary form a shader is compiled to for Vulkan, the same for every GPU (Lesson 17 reads it word by
word). The course's shader runner, `shadertool` (Step 7), makes it each time it loads your shader; from Lesson 21 your
engine can too.

The driver is the graphics card maker's software, which nearly every Vulkan call ends up in (Lesson 01, Step 2). A
pipeline is the Vulkan object that holds a draw's shaders and settings; Lesson 21 builds one. You will work in the
first box.

@details Deeper: why the driver's step matters
It is why a game can stutter the first time it meets a new shader: the driver is compiling it, for this GPU. The
pipeline cache in the figure is Lesson 47's.
@end

# Part 2 · Where the code goes

## Step 7 · A shader file and a spec {background}

`shadertool` draws a 256 by 256 picture with your shader and checks it. What it checks is written in a {{spec|spec|specs|A file in shader-specs/ that renders your shader and checks the picture and the compiled code.}}:
a file that says how to render your shader, which pixels to read back, and what the compiled code must or must not
contain. Your shader goes in a file of your own; `yours.frag` in the course folder is fine.

**The requirement:** fill every pixel with the orange rgb(255, 128, 0), with no branch in the shader. The three
numbers are red, green and blue, each given as a byte, from 0 to 255. A constant colour needs no decision, and the
no-branch check shows, from your first shader on, that the compiled code records exactly what you wrote.

Run the check from the course folder:

```
shadertool.bat --file yours.frag --check shader-specs/lesson02.spec
```

`--verbose` lists the passing checks too; the outputs on this page are run that way.

# Part 3 · Build it

## Step 8 · Declare the output and write a colour {quick}

Start with a colour you can recognise, to prove the shader runs and its output arrives: Step 2's red.

@write
1. In `yours.frag`, write Step 2's shader: `#version 450` on the first line, then the output, then `main`.
2. Run the check, and look at the picture.

@why
red first | if this picture is not red, the problem is not the colour.
alpha 1.0 | alpha changes what you see only when blending is on: then the new colour is mixed with what the picture already holds (Lesson 21 sets blending up). `shadertool` draws with blending off, so alpha is stored and changes nothing else.

@seen The picture is red, so the shader runs for every pixel and its output arrives. The one passing check, "no branch", looks at the compiled code, not the picture.

@mine

## Step 9 · Orange, the obvious way {think}

The colour you were given is rgb(255, 128, 0). The obvious line uses those numbers as they are. Before you run it,
predict what colour you will see.

@write
1. Change the colour to `vec4(255.0, 128.0, 0.0, 1.0)`.
2. Run the check and look at the picture.

@why
what happens | the picture stores each channel in 8 bits, as 0 to 1. A float stored there is clamped first: above 1 becomes 1, below 0 becomes 0. So 255.0 and 128.0 both become 1.0: red 1, green 1, blue 0, which is yellow.

@seen Yellow, and the checks say exactly that: the pixel is rgb(255, 255, 0), not rgb(255, 128, 0).

@mine This is the wrong version, on purpose.

## Step 10 · Bytes to the range the picture stores {quick}

Each byte becomes its value divided by 255: 128 of 255 is 0.502.

@write
1. Divide the colour by 255: `out_color = vec4(255.0, 128.0, 0.0, 255.0) / 255.0;`.

@why
dividing the whole vector | dividing a `vec4` by a number divides each of its four components, so one division does all four (alpha becomes 255 / 255 = 1.0), and the numbers you were given stay visible.
`255.0` with the `.0` | it says these are floats. A plain `255` would also work here: it divides a float `vec4`, so GLSL turns it into a float first. The `.0` keeps the type in plain sight, because an `int` divided by an `int` is not a float (the box below).

@p
@details Need a reminder? Integer division
In C++, as in GLSL, an `int` divided by an `int` is an `int`: the fraction is thrown away, so `7 / 2` is 3 and
`128 / 255` is 0. Make either side a float and the division keeps its fraction: `128.0 / 255` is 0.50196.
@end

@seen All four pass. The mean-brightness check expects about 0.501: (255 + 128 + 0) / 3 = 127.7, out of 255.

@mine `vec4(1.0, 0.502, 0.0, 1.0)` is just as right: the check allows a difference of 4 in each channel.

# Run the checks

## Step 11 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson02.spec
REM the passing checks too
shadertool.bat --file yours.frag --check shader-specs/lesson02.spec --verbose
```

@tests
The screen is filled with the requested orange | the centre pixel, (128, 128), is rgb(255, 128, 0) within 4
Every pixel gets the same colour, including the corners | pixel (4, 4) is the same orange: a constant needs no position
Overall brightness matches a flat fill | the whole picture's mean is between 0.45 and 0.55
The shader contains no branch | the compiled SPIR-V has no `OpBranchConditional`, the SPIR-V instruction an `if` usually compiles to

The three picture checks need a GPU (the software one counts); the check on the compiled code runs anywhere.

**Done when** all four pass.

@box At work
The first test of any graphics stack (the compiler, driver and GPU that turn a shader into a picture) is this lesson's: one constant colour, read back, compared within a tolerance.
If that fails, nothing more complicated can be trusted, and the failure is already narrow. The checks split as a real
test suite does. The SPIR-V check tests what the GLSL compiler produced, before any driver sees it, so its failure is
about the shader. A pixel check can fail anywhere between your shader and the picture, the driver's own compiler
included: that is why the shader in it is one so simple that it is unlikely to be the cause.
@end

# Your turn

## Step 12 · A fade to orange, with no lines given {think}

Everything this needs is in Steps 3 and 10: the pixel's position, and a colour given in bytes. The checks tell you
what is wrong; a hint and then the answer are held below.

@practice
**Fade from black to orange, left to right.** The left edge of the picture is black; the right edge is Step 7's
orange, rgb(255, 128, 0). Every pixel between gets that orange in proportion to how far across the picture it is:
halfway across, half of each channel, rgb(128, 64, 0); a quarter of the way, rgb(64, 32, 0). Every row is the same.
No branch. The check picture is 256 pixels wide, so here a fixed width of 256 is right.

@image 02-fade.png What the checks expect, as the answer draws it on the course's GPU: black at the left, the orange at the right, every row the same.

Start a new file with Step 2's first two lines, the version and the output, and run:

```
shadertool.bat --file fade.frag --check shader-specs/lesson02-fade.spec --verbose
```

**Done when** all 8 checks pass, and your alpha is 1. No check reads alpha, so that part is yours: in the line that
writes `out_color`, is the fourth number inside what you scale?
@hint
Two questions, then one more. How far across is this pixel, as a number from 0 at the left edge to 1 at the right?
Step 3 worked it out for a picture 800 wide. What is the orange, in the 0 to 1 the picture stores? Step 10 worked it
out. Then: a pixel halfway across must get half the orange. What do you do to the orange to get that, and which of the
four numbers in `out_color` must be left out of it?
@answer
Turn the position into "how far across", turn the bytes into 0 to 1, and scale the colour by the first. Alpha is put
in after the scaling, so it stays 1:

```
#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    float t = gl_FragCoord.x / 256.0;                  // how far across: 0 at the left edge, nearly 1 at the right
    vec3 orange = vec3(255.0, 128.0, 0.0) / 255.0;     // the bytes, in the 0 to 1 the picture stores (Step 10)
    out_color = vec4(orange * t, 1.0);                 // the orange, scaled by how far across; alpha stays 1
}
```

Why it is right at the pixels the checks read: the last column's centre is at 255.5 (Step 3: positions are measured to
the pixel's centre), so `t` there is 0.998, and the stored colour is rgb(255, 128, 0). Halfway across, at column 128,
`t` is 0.502 and the colour is rgb(128, 64, 0). In this picture a pixel's red is its column number, and its green half
of that, rounded (measured: column 64 is rgb(64, 32, 0)). A multiply and a divide, and nothing to decide: no branch.

Measured with the checks (the maintainer's `turn/variants.py` and `turn/variants.out`, not in your copy), each mistake
made in this answer alone:

- **the bytes as they are**, `vec3(255.0, 128.0, 0.0)` with no division: 2 of 8 pass. Every column but the first two
  is yellow, rgb(255, 255, 0), because 128 times anything over a 128th is above 1, and the picture clamps it (Step 9).
  Even the first column is rgb(127, 64, 0).
- **Step 3's 800 for the width**: 3 of 8. The right edge reaches only rgb(81, 41, 0).
- **too small a width**, 128: 4 of 8. The fade is already the full orange halfway across, rgb(255, 129, 0), and
  yellow at the right edge, because the scale passes 1 and every channel is clamped. Red still climbs steadily, so
  that check passes.
- **128 / 255 worked out in integers**, as in `vec3(1.0, 128 / 255, 0.0)`: 4 of 8. Green is 0 everywhere, so the
  picture fades to red: an `int` divided by an `int` stays an `int` (Step 10's reminder box).
- **down, not across**, `gl_FragCoord.y`: 3 of 8. Column 64 is rgb(32, 16, 0) near the top and rgb(224, 112, 0) near
  the bottom, so the top no longer matches the bottom.
- **not scaled at all**: 3 of 8. That is Step 10's flat orange again, orange at the left edge too.
- **an `if` that keeps `t` at most 1**: 7 of 8; only the branch check fails. The `if` is not needed: `t` never passes
  1 here (0.998 at the last column), and the picture clamps every channel when it stores it anyway.
- **alpha faded too**, the whole `vec4` multiplied by `t`: passes all 8, because none of these checks reads alpha. The
  PNG it writes stores that alpha (measured: 0 in the first column, 128 halfway), and an image viewer that shows
  transparency draws the left of it see-through. Its red, green and blue are the answer's, because with blending off
  alpha changes nothing else (Step 8).
- **divided by 255, not 256**: passes all 8. Each pixel changes by at most one level (halfway is rgb(128, 65, 0)
  instead of rgb(128, 64, 0)). It is still the wrong number: `x / 255` puts the last column's centre past 1
  (255.5 / 255 = 1.002), and the picture clamps it; 256 is the width this fade measures across. (Lesson 04, Step 6
  shows a mapping that is exact at both ends.)
- **not a mistake**: `vec3(255, 128, 0) / 255`, with no `.0` at all, passes all 8. The `vec3` constructor makes floats
  from the `int`s, so the division is a float one; Step 10 says why the `.0` is still worth writing.
@end

# Going deeper

@details Why SPIR-V, and not the driver's code directly
The driver's instructions depend on the GPU: Nvidia's are different from AMD's, which are different from Intel's, and
they change between generations of one vendor. SPIR-V is the form every Vulkan driver accepts, so an application ships
SPIR-V once and each machine's driver translates it for its own GPU.
@end

@details What blending does with alpha
Alpha says how much of the new colour and how much of the old one go into Step 8's mix.
`vec4(0.5, 0.5, 0.5, 0.5)` is a medium grey that is half transparent if blending is on, and plain medium grey if it is
not.
@end

@details Why the vertex shader runs fewer times than the fragment shader
A triangle has three corners, so its vertex shader runs three times. Its fragment shader runs once for every pixel the
triangle covers, which can be anything from none to millions. That is why the cost of a fragment shader usually
matters far more than the cost of a vertex shader: it is paid per pixel. Lesson 03 is about the vertex shader and the
values that travel from one to the other.
@end

# Where this shows up next

- [Lesson 03](lesson:3) writes the vertex shader, and the values that travel from it to the fragment shader.
- [Lesson 12](lesson:12) is about the lockstep from Step 5: how pixels end up in groups, and what divergence costs.
- [Lesson 17](lesson:17) reads the SPIR-V from Step 6, and [Lesson 20](lesson:20) reads what the driver made of it.
