lesson: 12
title: SIMT execution
emoji: 🎼
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty-five of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 10, about ten minutes. It is a colleague's C++ macro: write out by hand what it expands to before
you open a hint.

@fixit 10a

# Before you start

@outcome
What a branch really costs when the pixels of one group disagree, measured on this course's software GPU; what an `if`,
a `switch`, a ternary and `mix` each compile to; and a shader that chooses between two colours with no branch at all,
worked out with numbers first and then written by you. The eight checks in `shader-specs/lesson12.spec` passing.

**Time:** about an hour and a half: ten minutes of warm-up, forty-five of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many pixels, one instruction {background}

Lesson 02, Step 5 gave the shape. A GPU decodes each instruction once and runs it on a row of arithmetic units at the
same time, each unit working on its own pixel. Each unit, with its own registers (the small storage slots that hold
the values it is working on), is a lane.

The lanes that share one instruction form a subgroup. That is Vulkan's word: Nvidia calls it a warp, AMD a wavefront.

One instruction run by many lanes, each on its own pixel, has a name: SIMT, single instruction, multiple threads. A
thread here is one run of the shader, for one pixel.

@figure lanes

How many lanes a subgroup has belongs to the hardware. Lesson 02's table gives 32 for Nvidia and 32 or 64 for AMD, as
a guide: none of that hardware was measured here. The course's software GPU, lavapipe (Lesson 02, Step 5 named it), reports 8. lavapipe is a Vulkan
driver that runs on the CPU, the computer's main processor, with no graphics card at all.

Among the lines `shadertool --info` prints are these two:

```
device              : llvmpipe (LLVM 21.1.7, 256 bits)
subgroup size       : 8
```

llvmpipe is the part of lavapipe that does the work: it compiles each shader, with LLVM (a toolkit for building
compilers), into the CPU's own instructions. It compiles for 256-bit vector registers. A vector register is a CPU
register that holds several numbers side by side and works on all of them with one instruction: 256 bits hold eight
32-bit numbers. So lavapipe really does run eight pixels with each instruction. On your machine, `--info` may print
another width, subgroup size or LLVM version: only the course's machine was measured.

@details Deeper: 256 bits is llvmpipe's choice, not the CPU's limit
The CPU of the machine this course was measured on, an AMD Ryzen 5 9600X, has 512-bit vector instructions (AVX-512:
Windows reports them). With the environment variable `LP_NATIVE_VECTOR_WIDTH=512` set, the same command reports
`512 bits` and a subgroup size of 16; with 128, it reports `128 bits` and 4. The course always runs without that
variable.
@end

Which pixels share a subgroup is the hardware's choice too. A fragment shader's pixels run in quads (Lesson 07, Step 4:
2 by 2 squares of neighbouring pixels), and the four pixels of a quad are lanes of one subgroup. Which quads go together
is the driver's choice and rarely documented; Lesson 19, Step 3 measures it on the course's GPU. What matters here is
that neighbours on the screen usually share a subgroup.

## Step 2 · A branch the lanes disagree on {background}

An `if` asks each lane a question. When every lane of a subgroup gives the same answer, the group can run that side
and skip the other, as a CPU would. Whether it does is the compiler's choice. On the course's GPU, lavapipe jumps over
a side as long as Step 3's, which measures what that saves; for a short `if` it computes both sides for every lane and
keeps one per lane, with no jump at all. Both were measured by counting the jumps in the CPU instructions lavapipe
compiles each shader to (`lessons/renders/12/asm.out`): Step 5's short `if` has no more than a shader with no choice
at all, and Step 3's long `if` has three more than the same two loops with no `if`. Lesson 20, Step 4 reads such
instructions one by one. When the lanes disagree, nothing can be skipped: the group runs one side with the lanes that
said no switched off, then the other side with the rest switched off, then joins again:

@figure masks

So a subgroup that disagrees pays for both sides, every lane of it, whatever share of the lanes took each one. This is
divergence, which Lesson 02, Step 5 named. Where the group agrees and the compiler skips, the branch itself costs almost
nothing; disagreement is the cost.

## Step 3 · What it costs, measured {background}

Four fragment shaders, each drawn on 1024 by 1024 pixels for 10 frames by `shadertool` on the course's machine, timed
from start to finish (startup included). Each side of the `if` is the same amount of work: a loop of 200 steps of
`fract(sin(...))` (`fract` keeps the part after the point, Lesson 07, Step 13), something the compiler cannot skip.
One shader chooses with `mix`, Lesson 04, Step 5's built-in, which Step 7 writes out.

The time given is CPU time: how long the CPU worked on the run, added up over all the processors it runs on at once,
at most the course's machine's 12 logical processors (its 6 cores each run two streams of instructions at once, and
Windows counts each). So CPU time can be up to 12 times the time on the clock.

| Shader | What decides the side | CPU time, three runs |
|---|---|---|
| `none.frag` | no work at all: the startup alone | 0.12 to 0.16 s |
| `coherent.frag` | `gl_FragCoord.x < 512.0`: the left half one way, the right half the other | 4.42 to 4.47 s |
| `checker.frag` | a checkerboard, `((int(gl_FragCoord.x) + int(gl_FragCoord.y)) & 1) == 0` | 8.30 to 8.75 s |
| `both.frag` | no `if`: both sides computed for every pixel, one chosen with `mix` | 8.27 to 8.56 s |

The two branching shaders do exactly the same work per pixel in the source. The checkerboard takes nearly twice the
CPU time, because neighbouring pixels disagree, so every subgroup runs both sides; with the left and right halves, the
subgroups agree and each runs one. And computing both sides with no branch costs what the checkerboard costs, the two
ranges overlapping: that is precisely the work divergence made lavapipe do.

@figure groups

These times are from `lessons/renders/12/make.out`, recorded once on the course's machine (Windows 11, lavapipe, 12
logical processors), and were measured on no hardware GPU. Your machine will give other times: compare the ratios.
Going deeper says why the comparison is expected to hold on a hardware GPU, which was not measured here.

@details Deeper: the time on the clock
The same runs, timed by the clock (wall time): `none.frag` 0.33 to 0.38 s, `coherent.frag` 0.74 to 0.83 s,
`checker.frag` 1.18 to 1.23 s, `both.frag` 1.19 to 1.21 s. Every wall time includes the startup, which `none.frag`'s
0.33 to 0.38 s measures alone, while its CPU time is only 0.12 to 0.16 s: the startup is a large share of the clock and
a small share of the CPU's work. So on the clock the checkerboard is less than twice as slow as `coherent.frag`, 1.18 to
1.23 s against 0.74 to 0.83 s, though its CPU time is nearly twice. That is why the table gives CPU time.
@end

## Step 4 · When a branch is the right choice, and when arithmetic is {background}

Step 3's rule is about the data, not the `if`:

- **The group agrees** (a condition on a value the program hands the whole draw, the same for every pixel of it; or one
  that changes only across large regions of the screen): the branch can skip the side not taken, as lavapipe does for
  sides as long as Step 3's. A branch around expensive work is a win here: `both.frag` shows what removing it would
  cost on lavapipe.
- **The group disagrees** (a checkerboard, or anything else that changes from one pixel to the next): both sides run
  anyway, so writing the choice as arithmetic loses nothing and keeps the shader free of branches.
- **Both sides are cheap** (two colours, two numbers): choose with arithmetic. There is nothing to skip, and the choice
  then compiles to a few instructions with no branch at all.

Lesson 07 adds one more reason to prefer arithmetic. A derivative (`dFdx`, `dFdy`, `fwidth`: how much a value changes
from one pixel to its neighbour, Lesson 07, Step 4) needs the neighbour to be at the same point in the shader. Lesson
07, Step 6's rule: it must not sit inside an `if` that the pixels of the triangle do not all take together. A
`texture()` lookup (reading an image, a texture; Lesson 27 starts them) takes derivatives behind the scenes, so inside
such an `if` it gives an undefined result.

## Step 5 · What the compiled shader shows {background}

You cannot see a subgroup split while it runs, but you can see whether the shader branches at all. `shadertool`
compiles your GLSL into SPIR-V, the list of instructions every Vulkan driver reads (Lesson 02, Step 6; Lesson 17 reads
it word by word). A disassembler, `spirv-dis`, prints SPIR-V as text, one instruction to a line.

Four ways of choosing between `red` and `blue` on `x < 0.5` were compiled as `shadertool` compiles them
(`glslangValidator -V --target-env vulkan1.3`, which runs glslang, the GLSL compiler of Lesson 02; on the course's
machine that is glslang 16.4.0, from the Vulkan SDK 1.4.357, and another version may choose differently). The `if`'s
disassembly, around the choice:

```
%30 = OpFOrdLessThan %bool %27 %float_0_5
      OpSelectionMerge %32 None
      OpBranchConditional %30 %31 %35
```

A `%` number names a value or a block of instructions, so that other lines can refer to it (Lesson 17, Step 5 calls it
a result id). `%27` is `x`, loaded a line earlier. spirv-dis writes some ids as names: `%bool` is the type "true or
false", and `%float_0_5` is the constant 0.5. Line by line:

- `OpFOrdLessThan` compares two floats, `x` and 0.5, and gives `%30`: true or false for each lane.
- `OpSelectionMerge %32` marks where the two sides join again: block `%32`.
- `OpBranchConditional %30 %31 %35` jumps to block `%31` where `%30` is true, and to `%35` where it is false.

Two more instructions turn up in the other three ways. `OpSwitch` is the jump a `switch` makes, to one of several
blocks chosen by an integer; it too comes after an `OpSelectionMerge`. `OpSelect` picks one of two values that both
exist already, per lane, with no jump. Counted in each disassembly:

| Written as | `OpBranchConditional` | `OpSelectionMerge` | `OpSelect` | `OpSwitch` |
|---|---|---|---|---|
| `if (x < 0.5) c = red; else c = blue;` | 1 | 1 | 0 | 0 |
| `c = x < 0.5 ? red : blue;` | 0 | 0 | 1 | 0 |
| `switch (int(x * 2.0)) { case 0: c = red; ... }` | 0 | 1 | 0 | 1 |
| `c = mix(red, blue, step(0.5, x));` | 0 | 0 | 0 | 0 |

@details Need a reminder? The ternary
`condition ? a : b` is an expression, as in C++: it gives `a` when the condition is true and `b` when it is false.
`float m = x < 0.5 ? 1.0 : 2.0;` sets `m` to 1.0 when `x` is 0.3, and to 2.0 when `x` is 0.7.
@end

The ternary, with two plain values, became `OpSelect`. The last row uses `step`, another of Lesson 04, Step 5's
built-in functions: `step(edge, x)` is 0 below the edge and 1 from it on. `mix` with `step` is arithmetic only: both are calls
into the set of maths functions every driver has, `OpExtInst` (Lesson 04, Step 5).

This lesson's checks read the compiled shader for exactly these instructions. `forbids OpBranchConditional` fails an
`if`, and a loop too, whose condition is one (measured: `both.frag`, which has a loop and no `if`, compiles to one
`OpBranchConditional`). `forbids OpSelectionMerge` fails a `switch` as well.

@details Deeper: when a ternary becomes a branch
A ternary becomes `OpSelect` only when both its sides are variables or constants, as here. With any computation on a
side, even `x < 0.5 ? red : blue * 0.5`, glslang 16.4.0 compiles it to an `OpSelectionMerge` and an
`OpBranchConditional`, as it does an `if` (measured: `lessons/renders/12/checks.out`).
@end

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Colour the picture red, rgb(255, 60, 60), on the left and blue, rgb(60, 60, 255), on the right, blending from one to
the other with `smoothstep` between 0.35 and 0.65 of the width. No `if` and no `switch`.** The checks draw a picture
320 pixels wide and 200 high. It is neither square nor 256 wide on purpose: Step 8 works out what a shader that divides
by the wrong number then draws.

The shader needs the picture's width. It arrives as `u_resolution` in Lesson 04, Step 1's push-constant block: a small
block of numbers `shadertool` hands each draw. The shader finds each member by the byte it starts at, not by its name,
so every member up to `u_resolution` is declared, in order; `u_resolution` starts at byte 96. (Lesson 04 keeps the
whole block, so every shader starts from the same one.) Run your shader with:

```
shadertool.bat --file yours.frag --check shader-specs/lesson12.spec --verbose
```

# Part 3 · Work it out

From here this lesson gives no lines. It gives the blend whole, asks you to work it with numbers, then asks for the
shader. A hint and the answer wait behind each question and the task.

## Step 7 · The blend, whole {background}

The colour of one pixel is:

```
x      = gl_FragCoord.x / width
s      = clamp((x - 0.35) / (0.65 - 0.35), 0, 1)
t      = s × s × (3 - 2 × s)
colour = red × (1 - t)  +  blue × t
```

The middle two lines are what the built-in `smoothstep` computes, given the band's two edges, 0.35 and 0.65, and the
position. The last is what `mix` (Step 3) computes, given two colours and the blend factor: `mix(a, b, t)` is
`a * (1 - t) + b * t`. Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `gl_FragCoord.x` | the x of the pixel's centre, in pixels: the centre, not the left edge (Lesson 04, Step 6) | 0.5 for the first pixel, 160.5 for pixel 160 |
| `width` | the picture's width in pixels: `pc.u_resolution.x` | 320, for the checks |
| `x` | how far across the picture the pixel is: 0 at the left edge, 1 at the right | 0.0016 to 0.9984 |
| `s` | where `x` sits in the band: 0 at 0.35, 1 at 0.65, and held at 0 or 1 outside it | 0.2448 at pixel 135; 0 left of the band, 1 right of it |
| `t` | the blend factor: `s` bent into an S-curve | 0 left of the band, 1 right of it |
| `red`, `blue` | rgb(255, 60, 60) and rgb(60, 60, 255), written as 0 to 1 | (1, 60/255, 60/255) and (60/255, 60/255, 1) |

@figure curves

Each part, and what it does to the picture:

- **`/ width`** turns pixels into a fraction of the picture, so the band sits at the same place at any size.
- **`clamp((x - 0.35) / 0.3, 0, 1)`** (`clamp`, Lesson 03, Step 8) holds `s` at its ends outside the band: left of 0.35 it is 0, so the colour is
  red, unblended; right of 0.65 it is 1, blue.
- **`s × s × (3 - 2 × s)`** is the S-curve, Lesson 04, Step 3's soft edge: it leaves 0 and arrives at 1 slowly, so
  the band has no visible start or end, and it is exactly 0.5 at the band's middle, `s` = 0.5. `smoothstep` is
  undefined when its first edge is not below its second (Lesson 04, Step 3), so the edges go in order: 0.35, then
  0.65.
- **`red × (1 - t) + blue × t`** is red where `t` is 0, blue where it is 1, and between them in proportion, channel by
  channel. Green is 60 in both colours, so it is 60 everywhere.
- **`/ 255`** in the colours: a channel is 0 to 1 in the shader and 0 to 255 in the picture. `60.0 / 255.0` says
  which stored level is meant.
- **The hard edge** this replaces is `step(0.5, x)` (Step 5). Its edge comes first
  and the value second, the same order as `smoothstep`'s. Put in place of `t`, it picks red or blue per pixel, with no
  halfway: the orange dashes in the figure.

Nothing in the formula jumps: `clamp`, the polynomial and `mix` are arithmetic, so the compiled shader has no branch
(Step 5).

## Step 8 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.5016 0.0005
**Where pixel 160 is.** The checks draw 320 pixels wide. What is `x` for pixel 160, the pixel the check on the middle
of the band reads? Give four decimals.
@hint
`gl_FragCoord.x` is the pixel's centre, not its left edge. Pixel 160 runs from 160 to 161.
@worked
Its centre is 160.5, so `x = 160.5 / 320 = 0.5016`: half a pixel, 1/640 of the width, right of the middle. `160 / 320 = 0.5`
would be the pixel's left edge, which is not what `gl_FragCoord` gives.
@end

@question 0.150 0.003
**A quarter of the way in.** Pixel 135, the pixel of the check "A quarter of the way into the band, the blend has
begun", has `x = 135.5 / 320 = 0.4234`. What is `t` there? Give three decimals.
@hint
First `s = (x - 0.35) / 0.3`, how far into the band the pixel is. Then the S-curve, `s × s × (3 - 2 × s)`.
@worked
`s = 0.07344 / 0.3 = 0.2448`, and `t = 0.2448 × 0.2448 × (3 - 0.4896) = 0.0599 × 2.5104 = 0.150`. A quarter of the
way through the band, the blend is only 15 per cent done: the S-curve starts slowly. A straight ramp would leave `t`
at `s`, 0.245, and the check fails on it: measured, a straight ramp gives rgb(207, 60, 108) at this pixel, where the
check expects rgb(225, 60, 90) within 12.
@end

@question 156 0.5
**The red the middle stores.** At pixel 160, `t` is 0.508. What red does the picture store there, from 0 to 255?
@hint
`mix` works channel by channel: the red channel of `red` is 255 levels, of `blue` 60. Blend them with `t`.
@worked
`255 × (1 - 0.508) + 60 × 0.508 = 255 - 195 × 0.508 = 155.9`, stored as 156. Blue works the same way the other way
round, `60 + 195 × 0.508 = 159.1`, stored as 159, and green is 60 at both ends. That is the check "The middle of the
band is half red, half blue": rgb(156, 60, 159) within 12. Had `x` been exactly 0.5, `t` would be 0.5 and red 157.5:
the pixel's centre is in the value the check expects.
@end

@question 60 0.5
**A hard edge at the middle.** Written with `step(0.5, x)` in place of the `smoothstep`, or as the ternary
`x < 0.5 ? red : blue`, what red does pixel 160 store?
@hint
`step(0.5, x)` is 1 when `x` is 0.5 or more. The first question says which side of 0.5 pixel 160 is on.
@worked
`x = 0.5016` is not below 0.5, so `step` gives 1 and `mix` gives blue: red 60. The check on the middle expects 156
within 12, so it fails, and so do the two beside it: measured, pixel 135 comes out pure red, rgb(255, 60, 60), and
pixel 185 pure blue. The two branch checks pass, because `step` and that ternary compile with no branch. Branch-free
is not the same as smooth.
@end

@question 63 1
**Divided by 256.** A shader that divides `gl_FragCoord.x` by 256 instead of the width. What red does pixel 160 store?
@hint
The same three lines with `x = 160.5 / 256`: then `s`, then `t`, then `255 - 195 × t`.
@worked
`x = 0.6270`, `s = 0.9232`, `t = 0.9232 × 0.9232 × (3 - 1.8464) = 0.8523 × 1.1536 = 0.983`, and red is
`255 - 195 × 0.983 = 63.3`, stored as 63. Measured, that shader gives rgb(63, 60, 252) here: nearly blue, where the
check wants halfway. The band has [[moved]] left, to between 0.35 × 256 = 89.6 and 0.65 × 256 = 166.4 pixels from the
left edge. Divided by the height, 200, `x` is 0.8025, past the band: pure blue. This is why the picture is 320 wide.
@end

@question 0 0.5
**Where an edge splits groups.** Step 3's groups figure is 16 by 8 pixels, each subgroup two quads side by side, 4 by
2 pixels, 16 subgroups in all. Move its edge to `x < 8`: pixels 0 to 7 of each row take one side of the `if`, 8 to 15
the other. How many of the 16 subgroups run both sides?
@hint
The columns of subgroups hold pixels 0 to 3, 4 to 7, 8 to 11 and 12 to 15. Does any one of them hold pixels from both
sides of 8?
@worked
None. Every subgroup lies wholly left or wholly right of the edge, so each runs one side. With the figure's own edge,
`x < 6`, the column of pixels 4 to 7 holds both sides, and its 4 subgroups run both; the checkerboard splits all 16.
Which pixels share a subgroup is the driver's choice (Step 1), so a shader cannot count on its edges falling well. For
two colours there is nothing worth skipping anyway, Step 4's third case: arithmetic, which the checks "No conditional
branch survives compilation" and "No switch either" hold you to.
@end

## Step 9 · Your shader {think}

@practice
**Colour the picture with Step 7's blend.** Red, rgb(255, 60, 60), on the left; blue, rgb(60, 60, 255), on the right;
between 0.35 and 0.65 of the width, a band where one turns into the other along `smoothstep`'s S-curve. No `if` and no
`switch`. Take the width from the block, not as 320: the checks draw at 320 wide, so they cannot see a width written
in, but it puts the band in the wrong place at any other size. The output and the push-constant block are Lesson 04's;
start a file with them:

```
#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the picture's size in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
```

Then write `main` yourself, and run it with Step 6's command. The checks test the places where this blend goes wrong,
on row 100; a pixel passes when each of its channels, stored as 0 to 255, is within 12 levels of the expected one:

- **left and right of the band**, pixels 50 and 270: the two colours, unblended, which says the blend runs the right
  way round;
- **the middle of the band**, pixel 160: halfway, where a hard edge, from `step`, a ternary or an `if`, puts one
  colour or the other;
- **a quarter and three quarters of the way in**, pixels 135 and 185: these pin the band's two edges and the curve's
  shape, and catch a position divided by 256 or by the height;
- **the whole row**, from pixel 25 to 295: red never rises (by more than 1 level), so the blend never turns back;
- **the compiled shader**: no `OpBranchConditional` and no `OpSelectionMerge` (Step 5).

**Done when** all eight pass. A check that fails prints, under its FAILED line, what it found, why the check matters
and a hint.
@hint
Three numbers, each made from the one before. The position across, 0 to 1, from the pixel's centre and the picture's
width as the block gives it. The blend factor, from the position, with the built-in that draws Step 7's S-curve, its
two edges in order. The colour, from the two colours and the blend factor, with the built-in that gives its first
argument at 0 and its second at 1. Write each colour's 60 as a fraction of 255. Nothing here needs a comparison: both
built-in functions do arithmetic only.
@answer
```
void main()
{
    float x = gl_FragCoord.x / pc.u_resolution.x;           // 0 at the left edge, 1 at the right, at any size
    vec3 red  = vec3(1.0, 60.0 / 255.0, 60.0 / 255.0);      // rgb(255, 60, 60), written as 0 to 1
    vec3 blue = vec3(60.0 / 255.0, 60.0 / 255.0, 1.0);      // rgb(60, 60, 255)
    float t = smoothstep(0.35, 0.65, x);                    // 0, then an S-curve, then 1: edges in order
    out_color = vec4(mix(red, blue, t), 1.0);               // red at t = 0, blue at t = 1, no jump
}
```

Each line, and why it is written that way:

- **`60.0 / 255.0`**: the colour as 0 to 1, so that the stored level is 60.
- **`smoothstep(0.35, 0.65, x)`**: the edges in order. `1.0 - smoothstep(0.65, 0.35, x)` passes all eight too, and
  on the course's GPU draws exactly the same picture (measured: no pixel differs), because lavapipe happens to return
  the mirrored curve for swapped edges. The result is undefined, and another driver need not do the same, so write
  the edges in order.
- **`mix(red, blue, t)`**: red first, because `mix` gives its first argument at `t` = 0, and `t` is 0 on the left.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **`step(0.5, x)`, a hard edge**: 5 of 8. Pixel 135 is pure red and 160 pure blue; the three checks in the band
  fail, and the two branch checks pass. A ternary, `x < 0.5 ? red : blue`, fails the same three.
- **`step(x, 0.5)`, its arguments swapped**: 2 of 8. Blue on the left and red on the right, and red rises along the
  row.
- **an `if`, a hard edge**: 3 of 8. The three checks in the band, and both branch checks.
- **a `switch`, a hard edge**: 4 of 8. The three checks in the band, and "No switch either". "No conditional branch
  survives compilation" passes: a `switch` jumps with `OpSwitch`, which is why there are two checks.
- **an `if` that skips the curve on the left**, `t` set to 0 and `smoothstep` taken only when `x > 0.35`: the same
  picture as the answer, no pixel differs, and 6 of 8: only the two branch checks see it.
- **divided by 256**: 5 of 8. The three checks in the band; pixel 160 is rgb(63, 60, 252).
- **divided by the height**: 5 of 8. The same three; pixel 135 is already pure blue.
- **`320.0` written in for the width**: 8 of 8, with no pixel different at 320 by 200. No check can see it: a spec
  draws at one size.
- **the push-constant block cut down to `u_resolution` alone**: 4 of 8. It is then read from the block's first bytes,
  where `shadertool` puts `u_mvp`, whose first value is 1 when it draws a picture with no 3D model: `x` is the pixel
  number plus 0.5, and every column but the first comes out blue (measured; column 0 is rgb(157, 60, 158)).
- **60 not divided by 255**, `vec3(1.0, 60.0, 60.0)`: 3 of 8. Every channel of both colours is 1 or more, which the
  picture stores as 255: every pixel is white.
- **`mix(blue, red, t)`**: 3 of 8. Blue on the left, red on the right; and `smoothstep(0.65, 0.35, x)`, the edges
  swapped with no `1.0 -`, draws the same wrong-way-round picture (measured: no pixel differs between the two).
- **a straight ramp**, `clamp((x - 0.35) / 0.3, 0.0, 1.0)`: 6 of 8. Right at the middle; 18 levels off the check's
  value at pixel 135 and 19 at pixel 185, so both fail with a tolerance of 12.
- **a narrower band, 0.4 to 0.6**: 6 of 8. Pixel 135 is rgb(248, 60, 67): the blend has hardly begun.
@end

# Run the checks

## Step 10 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson12.spec --verbose
```

@tests
The left region is red | pixel (50, 100) is rgb(255, 60, 60) within 12
The right region is blue | pixel (270, 100) is rgb(60, 60, 255) within 12
The middle of the band is half red, half blue | pixel (160, 100) is rgb(156, 60, 159) within 12
A quarter of the way into the band, the blend has begun | pixel (135, 100) is rgb(225, 60, 90) within 12
Three quarters of the way, it is mostly blue | pixel (185, 100) is rgb(87, 60, 228) within 12
The red channel only ever falls, left to right | along row 100, from x = 25 to 295, red never rises by more than 1
No conditional branch survives compilation | the compiled SPIR-V has no `OpBranchConditional`
No switch either | the compiled SPIR-V has no `OpSelectionMerge`

**Done when** all eight pass.

@box At work
A driver must run both sides of a divergent branch correctly, with the right lanes switched off on each side, and
nested `if`s multiply the cases. A useful test draws a pattern where the answer per pixel is known in advance, such as a
checkerboard that sends neighbouring pixels different ways through two or three nested `if`s, each side writing a
different colour, then compares every pixel. Timing the same shader with a coherent pattern and a checkerboard, as Step
3 did, is a quick way to see whether a GPU really splits its subgroups, and by how much.
@end

# Going deeper

@details Why the comparison is expected to hold on a hardware GPU
This is reasoning, not a measurement: no hardware GPU was measured here. lavapipe runs a fragment shader on the CPU,
eight pixels at a time in 256-bit vector registers, and runs both sides of a split branch with lanes switched off: the
same structure as a GPU's subgroup, at a smaller scale. Its absolute times mean nothing for a GPU. The comparison is
the point, and its cause does not depend on the subgroup's size: a checkerboard splits every subgroup, of 8 lanes or of
64, while an edge splits only the subgroups it crosses. Whether a hardware GPU's compiler jumps over a side that no
lane of the group takes is its own choice, as it is lavapipe's (Step 2). The pictures on this page were drawn on
lavapipe too; the instruction counts of Step 5 come from glslang 16.4.0, before any driver sees the shader.
@end

@details A loop that stops at different times for different lanes
What follows is general knowledge, not measured here. Loops diverge too: a loop that runs 4 times on seven lanes and 100 times on the eighth costs the subgroup 100
iterations, the other seven lanes waiting through 96 of them. Ray marching, which draws a shape by stepping along each
pixel's line of sight until it reaches a surface, takes a different number of steps for each pixel: few in open space,
many near an edge. A subgroup runs until its last lane finishes, so its cost is its slowest pixel's, not their average.
That is why ray-marched pictures are slowest along silhouettes, where neighbouring pixels need very different step
counts. Lesson 19's subgroup operations can measure it: `subgroupMax` of the step count, beside its average.
@end

# Where this shows up next

- [Lesson 13](lesson:13) is the other half of how a GPU keeps its lanes busy: while one subgroup waits for memory, it
  runs another, and how many fit at once is occupancy.
- [Lesson 19](lesson:19) works with the subgroup directly: which pixels share one, and sums and counts across its lanes.
- [Lesson 20](lesson:20) reads the compiled shader in detail, as Step 5 began to.
