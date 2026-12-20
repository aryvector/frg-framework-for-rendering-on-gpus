lesson: 4
title: Colour from maths
emoji: 🎭
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty of reading with pictures, three short edits, then Step 12, a shader of your own.

# Warm-up

One fixit from Lesson 02, about ten minutes. Work out the cause before you open a hint.

@fixit 02a

# Before you start

@outcome
A ramp across the picture, black at the left edge to full red at the right, exact at both ends, with no `if`, and the
six checks in `shader-specs/lesson04.spec` passing.

**Time:** about an hour and a half. Ten minutes of warm-up, forty of reading with pictures, three short edits, then
Step 12, a shader of your own.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A position, turned into a number {background}

[Lesson 02, Step 3](lesson:2#step-3) read `gl_FragCoord`, a built-in variable: the position of the pixel being
coloured, in pixels, measured to the pixel's centre. It divided that by a fixed width, `gl_FragCoord.x / 800.0`, which
fits one picture size only: on the checks' picture, 256 pixels wide, the right edge reached 81 of 255.

This lesson divides by the picture's real size, for a coordinate from 0 to 1 on each axis at any size. Lesson 03 read
such a coordinate, `uv`, from the vertex stage, because there it said where a point was on a [[surface]]. Here the
picture is the screen itself, so the screen position is the right input.

The shader cannot find the size by itself. `shadertool` hands it over in a
{{push constant|push-constant|push constants|A small block of data an application hands to a draw call directly, without a buffer; every Vulkan device accepts at least 128 bytes of it.}}
block: a small block of numbers a program hands to a draw directly, without a buffer. Your shader declares it like
this:

```
#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;          // for 3D drawing; this lesson's flat drawing ignores it
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the picture's size, in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;   // 0 to 1 across the picture, (0, 0) at the top left
    out_color = vec4(uv, 0.0, 1.0);
}
```

Four words declare the block:

| Word | What it says |
|---|---|
| `layout(push_constant)` | this block is the push-constant block |
| `uniform` | its values are the same for every pixel of one draw |
| `PC` | the name of the block's type |
| `pc` | the name the code reads it by: `pc.u_resolution` |

Its seven members are the ones `shadertool` writes, in the order it writes them. The shader finds each one by the byte
it starts at, not by its name. `u_resolution` starts at byte 96, because `u_mvp` (a `mat4`: 16 floats, 64 bytes) and
two `vec4`s (16 bytes each) come first. So the shader declares every member up to the last one it reads, the unread
ones before it included: declared alone, `u_resolution` would start at byte 0 and read the first two numbers of
`u_mvp`. The members after it could be left out (measured: Step 10's shader without them passes all six checks); this
lesson keeps the whole block, so every shader can start from the same one.

`gl_FragCoord.xy` is a swizzle (Lesson 02, Step 4): the letters pick its first two components, x and y. Dividing a
`vec2` by a `vec2` divides x by x and y by y: the pixel centred at (64.5, 192.5) gets `uv` (0.252, 0.752).
`vec4(uv, 0.0, 1.0)` puts `uv.x` in red and `uv.y` in green, as `vec4(v_uv, 0.0, 1.0)` did in Lesson 03, Step 7.

@image 04-uv.png Red grows to the right with uv.x, green downwards with uv.y, and yellow where both are high.

## Step 2 · A circle, from a distance {background}

Lesson 03, Step 8 used a built-in function, `clamp`: a function GLSL provides, ready to call. (Lesson 02's built-in
variables are different: the GPU fills those in, and you call these.) Another is `distance(a, b)`, how far apart two
points are: `distance(vec2(0.5, 0.5), vec2(0.8, 0.9))` is 0.5.

A filled circle, a disc, is every point closer to its centre than its radius. So each pixel measures how far it is from
the centre, and picks its colour:

```
vec2 uv = gl_FragCoord.xy / pc.u_resolution;
float dist = distance(uv, vec2(0.5, 0.5));     // how far this pixel is from the centre
if (dist < 0.2)
    out_color = vec4(1.0, 0.0, 0.0, 1.0);      // inside: red
else
    out_color = vec4(0.0, 0.0, 0.0, 1.0);      // outside: black
```

@image 04-hard.png,04-hard-zoom.png The circle, and its right edge magnified: every pixel is fully red or fully black, so the edge is a staircase.

Nothing draws the circle: each of the 65,536 pixels answers for itself, and the circle is what the answers make.

## Step 3 · A soft edge, with smoothstep {background}

A pixel the edge passes through is partly inside, and shading it part-way between red and black makes the edge look
smooth.

{{smoothstep|smoothstep|smoothstep()|A built-in that is 0 below its first edge, 1 above its second, and rises smoothly between them.}}
gives the number for "part-way". `smoothstep(e0, e1, x)` is 0 while `x` is below `e0`, 1 once it is above `e1`, and
rises smoothly between them. With the edges this circle uses:

| `dist` | `smoothstep(0.195, 0.205, dist)` | `inside`: 1 minus that |
|---|---|---|
| 0.19 | 0 | 1 |
| 0.1975 | 0.156 | 0.844 |
| 0.2 | 0.5 | 0.5 |
| 0.21 | 1 | 0 |

```
float inside = 1.0 - smoothstep(0.195, 0.205, dist);   // 1 inside, 0 outside, a soft edge between
out_color = vec4(inside, 0.0, 0.0, 1.0);
```

@image 04-smooth.png,04-smooth-zoom.png The same circle with a soft edge, and the same magnified spot: the edge pixels are part red.

The band from 0.195 to 0.205 is a hundredth of the picture, 2.56 pixels at this size. A fixed band suits one picture
size only; [Lesson 07](lesson:7) measures one pixel's width inside the shader, so the edge stays soft at any size. The
first edge must be below the second: `smoothstep` is undefined otherwise.

## Step 4 · Pieces add up {background}

One shape is a number from 0 to 1 for each pixel. Two shapes are two numbers, and colours add like any other numbers:

```
float red  = 1.0 - smoothstep(0.19, 0.21, distance(uv, vec2(0.4, 0.5)));
float blue = 1.0 - smoothstep(0.19, 0.21, distance(uv, vec2(0.6, 0.5)));
vec3 color = red * vec3(1.0, 0.2, 0.2) + blue * vec3(0.2, 0.2, 1.0);
out_color = vec4(color, 1.0);
```

@image 04-two.png Where the circles overlap, the colours add up to (1.2, 0.4, 1.2). The picture stores (1, 0.4, 1): it keeps each channel between 0 and 1, as Lesson 02, Step 9 found.

This picture is square, and that hides a trap. A picture's aspect ratio is its width divided by its height: 2 for one
128 pixels wide and 64 tall. There `uv` still runs from 0 to 1 both ways, so one unit of `uv` is 128 pixels across but
64 down. So a circle in `uv` comes out twice as wide as it is tall (measured: 76 pixels across, 38 down). Measure in
units that are the same both ways, from a centre given in those units too:

```
float aspect = pc.u_resolution.x / pc.u_resolution.y;   // 2 for a 2:1 picture
uv.x *= aspect;                                         // one unit is the height, both ways
float dist = distance(uv, vec2(0.5 * aspect, 0.5));     // the centre, in the same units
```

Stretching `uv.x` alone is not enough. The centre `vec2(0.5, 0.5)` is still in the old units, a quarter of the way
across (measured: the circle spans columns 13 to 50 of 128). Measured on a 128 by 64 picture against checks for a
circle of radius 19 pixels in its middle: the stretch alone passes 1 of 4, the three lines above pass 4 of 4.

## Step 5 · The built-in functions worth knowing today {background}

Each works on a `float` and on every vector type.

| Built-in function | What it gives |
|---|---|
| `length(v)` | how long a vector is: `length(vec2(3.0, 4.0))` is 5 |
| `distance(a, b)` | `length(a - b)` |
| `dot(a, b)` | `a.x * b.x + a.y * b.y`, and so on for each part: one number (Lesson 02, Step 4) |
| `normalize(v)` | `v` scaled to length 1 |
| `clamp(x, lo, hi)` | `x`, kept between `lo` and `hi` (Lesson 03, Step 8) |
| `mix(a, b, t)` | `a * (1 - t) + b * t`: from `a` at `t = 0` to `b` at `t = 1` |
| `step(edge, x)` | 0 if `x` is below `edge`, 1 otherwise: a hard edge |
| `smoothstep(e0, e1, x)` | Step 3's soft edge |

Two of this lesson's checks read the compiled shader, not the picture, as Lesson 03's did. `shadertool` compiles your
GLSL into SPIR-V, a list of instructions every Vulkan driver reads ([Lesson 02, Step 6](lesson:2#step-6)).

- One check looks for `OpExtInst`, as Lesson 03, Step 9's did: the instruction a built-in such as `clamp` becomes, a
  call into a set of maths functions every driver has. Every function in the table compiles to it except `dot`, which
  has an instruction of its own, `OpDot`, so a ramp made with `dot` alone fails that check (measured).
- The other forbids `OpBranchConditional`, the instruction an `if` usually compiles to (Step 2's does), as Lesson 02,
  Step 11's check did. The reason is [Lesson 02, Step 5](lesson:2#step-5): neighbouring pixels run as a group that
  follows one stream of instructions. When an `if` sends some one way and some the other, the group runs both sides,
  one after the other. `step`, `smoothstep`, `clamp` and `mix` do what an `if` would, with no branch.

## Step 6 · Where the first and last pixels are {background}

`gl_FragCoord` is measured to the centre of each pixel. In a row 256 pixels wide the first centre is at 0.5 and the last
at 255.5. So dividing by the width gives 0.002 at one end and 0.998 at the other: never 0, never 1. Each end falls
short by 1/512 of the range. That is half a colour level (one of the 256 values a channel's byte holds, Lesson 02,
Steps 7 and 9), too small to see. Four pixels wide, each end falls short by an eighth:

@figure edges

To make the first pixel exactly 0 and the last exactly 1, map the first centre to 0 and the last to 1:
`(x - 0.5) / (width - 1)`; Step 9 takes it apart. To see the difference, render a shader four pixels wide:

```
shadertool.bat --file yours.frag --headless --out ramp.png --size 4 4
```

`--headless` draws with no window and writes the picture to `ramp.png`. Its red values, read with any image viewer
that shows pixel values:

| Formula | Red in the four pixels |
|---|---|
| `x / width` | 32, 96, 159, 223 |
| `(x - 0.5) / (width - 1)` | 0, 85, 170, 255 |

It matters wherever a coordinate looks something up:

- a gradient that must start at its first colour and end at its last;
- a table of four values that must be read at exactly its four entries.

# Part 2 · Where the code goes

## Step 7 · The task {background}

**A ramp across the picture: black at the left edge, full red at the right, red only ever increasing, green and blue
zero. No `if`, and at least one built-in function.** Make it exact at both ends, as in Step 6.

Check it after each step with the command in Step 11.

# Part 3 · Build it

## Step 8 · A ramp from the position {quick}

@write
1. Declare the output and Step 1's push-constant block, exactly as it is.
2. In `main`: `float t = gl_FragCoord.x / pc.u_resolution.x;`.
3. Write it into red: `out_color = vec4(t, 0.0, 0.0, 1.0);`.

@why
dividing by the width | it makes the ramp the same at any picture size: nearly 0 at the left and nearly 1 at the right (Step 6).
`.x` only | the ramp runs left to right, so only the horizontal position matters; every row is the same.
green and blue 0 | a pure red ramp, as the task asks. The ramp in all three channels is grey: its mean brightness, 0.500, is above the check's 0.45, and the right edge is white, not red (measured).

@seen A ramp. The picture checks pass: their tolerance of 10 levels does not notice half a level at each end. The built-in check fails, as it should: there is no built-in function yet.

@mine

## Step 9 · Exact at both ends {think}

@write
1. Replace the division with the mapping from Step 6:
   `float t = (gl_FragCoord.x - 0.5) / (pc.u_resolution.x - 1.0);`.

@why
`- 0.5` | [[moves]] the first pixel's centre, 0.5, to 0.
`/ (width - 1.0)` | the last centre, `width - 0.5`, minus 0.5 is `width - 1`, so dividing by that makes it exactly 1.
`1.0`, not `1` | `- 1` works as well: the width is a `float`, and GLSL turns the `int` into a `float` before subtracting (measured: the same four reds). `1.0` makes the type plain. Fixit 02a's trap was an `int` divided by an `int`, which stays an `int`.

@seen The same picture and the same checks. Four pixels wide, the reds are now Step 6's second row.

@mine

## Step 10 · Keep it in range, with a built-in {quick}

`t` is between 0 and 1 at every pixel centre, so here `clamp` changes nothing. It belongs anyway, for Lesson 03,
Step 8's reason: clamp what must stay in range, because a value computed from a position tends to be reused (as a
table index, a blend weight).

@write
1. Write `clamp(t, 0.0, 1.0)` into red: `out_color = vec4(clamp(t, 0.0, 1.0), 0.0, 0.0, 1.0);`.

@why
`clamp`, not an `if` | the built-in that keeps a value in range, with no branch (Step 5).
clamped where it is used | as Lesson 03, Step 8 kept the input in its own variable: `t` stays as computed, to look at while debugging (Going deeper).

@seen All six pass.

@mine `smoothstep(0.0, 1.0, t)` would also pass every check, and draws a ramp that eases in and out: it starts and ends more gently than a straight line.

# Run the checks

## Step 11 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson04.spec --verbose
```

@tests
The left edge is black | pixel (2, 128) is rgb(0, 0, 0) within 10
The right edge reaches full red | pixel (253, 128) is rgb(255, 0, 0) within 10
Red increases left to right along the middle row | along row 128, red never drops by more than one level from one pixel to the next
Overall brightness is in the expected range | the picture's mean brightness is between 0.15 and 0.45: a ramp in one channel of three averages about a sixth
The shader uses a GLSL built-in | the compiled SPIR-V has an `OpExtInst`
The shader is branch-free | the compiled SPIR-V has no `OpBranchConditional`

**Done when** all six pass, and your shader, rendered four pixels wide with Step 6's command, gives the reds of
Step 6's second row, 0, 85, 170, 255: no check can see that part.

@box At work
Step 6 is a testing lesson as much as a shader one. When a bug is smaller than a test's tolerance, change the test's
size or input until the bug outgrows the tolerance (four pixels, not 256). Do that rather than tighten the tolerance
until honest rounding fails too.
@end

# Your turn

## Step 12 · A ring, with no lines given {think}

Everything this needs is in Steps 1 to 5; nothing new.

@practice
**Draw a white ring on black.** Its middle is the circle of radius 0.3 around the centre of the picture, measured in
`uv` as in Step 1; it is 0.04 wide, from 0.28 to 0.32. Both edges are soft, each made with `smoothstep` as in Step 3: a band
0.005 either side of its radius, 0.275 to 0.285 for the inner edge and 0.315 to 0.325 for the outer. White means all three channels.
No `if`.

@image 04-ring.png What the checks expect, as the answer draws it on the course's GPU: a ring, black inside and outside, its two edges soft.

Start a new file with Step 1's declarations and run:

```
shadertool.bat --file ring.frag --check shader-specs/lesson04-ring.spec --verbose
```

**Done when** all 13 checks pass. Each check that fails says what is usually behind it.
@hint
A ring is where two things are true at once: the pixel is outside the inner circle, and inside the outer one. Step 3
gives you "inside a circle" as a number from 0 to 1, and `1.0 -` that number is "outside". Two such numbers, each 0
or 1 away from the edges: which arithmetic gives 1 only when both are 1?
@answer
Multiply them. Outside the inner circle times inside the outer one is 1 only on the ring, 0 wherever either is 0, and
in between across each soft edge:

```
void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;              // 0 to 1 across the picture, as in Step 1
    float d = distance(uv, vec2(0.5, 0.5));                    // how far from the centre
    float outsideInner = smoothstep(0.275, 0.285, d);          // 0 inside the inner circle, 1 beyond it
    float insideOuter = 1.0 - smoothstep(0.315, 0.325, d);     // 1 inside the outer circle, 0 beyond it
    float ring = outsideInner * insideOuter;                   // both at once: on the ring
    out_color = vec4(vec3(ring), 1.0);
}
```

Measured with the checks (the maintainer's `turn/variants.py` and `turn/variants.out`, not in your copy):

- Adding the two instead lights everything (outside the inner circle, or inside the outer, is every pixel) and fails
  six checks, the centre among them.
- `step` in place of `smoothstep` fails the two soft-edge checks and the `smoothstep` one.
- An `if` around the colour fails the soft edges and the branch-free check.
@end

# Going deeper

@details Why smoothstep curves
`smoothstep(e0, e1, x)` first finds where `x` is between the edges, `t = clamp((x - e0) / (e1 - e0), 0, 1)`, then
returns `t * t * (3 - 2 * t)`. That curve is 0 and flat at `t = 0`, 1 and flat at `t = 1`, so a soft edge made with it
has no visible corner where it starts or stops. A straight `clamp` ramp has those corners.
@end

@details The block's members, and the 128 bytes
| Member | Type | Starts at byte | What `shadertool` puts there |
|---|---|---|---|
| `u_mvp` | `mat4` | 0 | a matrix for 3D drawing; this lesson's flat drawing ignores it |
| `u_camera` | `vec4` | 64 | where the camera is |
| `u_light` | `vec4` | 80 | where the light is ([Lesson 09](lesson:9) uses it) |
| `u_resolution` | `vec2` | 96 | the picture's width and height, in pixels |
| `u_mouse` | `vec2` | 104 | the mouse position, in pixels |
| `u_time` | `float` | 112 | seconds since the start: 0 when the checks render |
| `u_frame` | `int` | 116 | the frame counter: 0 for the first picture, then 1, 2 and so on |

The block is 120 bytes: `u_frame` starts at byte 116 and is 4 long. `shadertool` pushes 128: the block, then 8 unused
bytes. Every Vulkan device accepts at least 128 bytes of push constants (its `maxPushConstantsSize`), and many accept
more: Vulkan 1.4 raised the floor to 256. Lesson 21 is where your own engine's pipeline builder declares a range like
this.
@end

@details Looking at t before it is clamped
Step 10 clamps where `t` is used and leaves `t` itself as computed, so the unclamped value is still there to look at.
`out_color = vec4(t - 1.0, 0.0, 0.0, 1.0);` is red only where `t` went over 1. On this picture, measured, it is black
everywhere: the largest red is 0.
@end

@details Where this page's measurements come from
- The check results after Steps 8 to 10, and in the outcome, come from the simulation of those steps recorded on 3
  November. Step 11's command, run on Windows on each step's shader, prints the same text and reads the same picture
  (`lessons/renders/04/make.out`).
- The pictures of Steps 1 to 4 and 12, and the numbers of Steps 4, 6, 9 and 10, come from runs of `shadertool.bat` on
  Windows 11. The runs used the course's software GPU, lavapipe (`llvmpipe (LLVM 21.1.7, 256 bits)`), with validation
  layer 1.4.357 loaded (the checking layer of Lesson 03, Step 6; Lesson 10 sets it up). They are in
  `lessons/renders/04/make.out`, and in `claims.out` beside it for Step 1's shortened block, Step 5's `dot` ramp,
  Step 8's grey ramp and Step 10's `smoothstep` ramp. Step 12's check count and mistakes come from runs of the same
  tool, in the maintainer's `turn/variants.out`. The scripts that made them read the maintainer's files, so only their
  output is in your copy.
- Step 1's byte offsets and Step 5's "compiles to" were read from the SPIR-V that glslang 16.4 makes, with no GPU
  (`claims.out`). That is glslang 16.4's choice; another compiler may choose otherwise.
- Step 3's table and the other numbers worked out on the page are arithmetic.

None of it was run on a real GPU.
@end

# Where this shows up next

- [Lesson 05](lesson:5) is the engine again: the log and the Vulkan instance.
- [Lesson 07](lesson:7) is about interpolation and derivatives.
- [Lesson 09](lesson:9) builds lighting from `dot`.
