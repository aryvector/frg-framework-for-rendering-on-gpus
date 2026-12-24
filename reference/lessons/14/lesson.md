lesson: 14
title: Shader optimisation
emoji: ⚡
kind: Shader
time: about an hour and three quarters: ten minutes of warm-up, fifty of reading with measurements, then six questions and one shader of your own, measured before and after.

# Warm-up

One fixit from Lesson 12, about ten minutes. It is a colleague's two-colour sign: before you open a hint, work out by
hand what its `step` gives on the left of the sign.

@fixit 12a

# Before you start

@outcome
How to find out what makes a shader slow before changing anything: measure, change one thing, measure again. What the
compiler already does for you, so that some hand "optimisations" change nothing at all; and what only you know about a
shader, which is where the real gains are. Then a colleague's 64-light shader made many times faster on the course's
GPU, its picture unchanged to within one level of 255. You work the faster shader out with numbers first, then write
it with no lines given. The ten checks in `shader-specs/lesson14.spec` passing, and `--bench` showing the difference.

**Time:** about an hour and three quarters. Ten minutes of warm-up, fifty of reading with measurements, then six
questions and one shader of your own, with no lines given, measured before and after.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Measure first {background}

A colleague's shader draws 64 small coloured lights on an 8 by 8 grid, and it is slow. Step 7 has it in full. For each
pixel it adds up all 64 lights, each one a colour times `exp(-dot(d, d) * 800.0)`: Lesson 13's soft falloff, 1 at the
light's centre and falling smoothly on every side, here narrower.

The first move is not to change it. A guess about what is slow is often wrong, and a change made on a wrong guess
costs time and proves nothing. So the first move is to measure, and `shadertool` can time a shader:

```
shadertool.bat --file yours.frag --headless --size 1024 1024 --frames 20 --bench
```

A frame is one drawing of the whole picture (Lesson 02, Step 1); this command draws 20 of them, 1024 by 1024 pixels each. `--bench`
times every frame on the CPU's clock, from handing the frame to the GPU to the GPU saying it is done. On the course's
machine, for the colleague's shader:

@terminal renders/make.out 2-4

Three things to read there:

- **Frame 1 is slower**, and is left out of the rest: it can include the driver compiling the shader.
- **The median is the number to compare.** The median is the middle time once the 19 others are sorted, the 10th of
  them. One slow frame, like the worst one here, 28.01 ms, cannot move it.
- **The numbers belong to this machine.** The course's GPU is lavapipe (Lesson 12, Step 1): a Vulkan driver that runs
  on the CPU, here an AMD Ryzen 5 9600X with 12 logical processors, with no graphics card at all. A hardware GPU's
  times are entirely different, and were not measured here. What carries over is the method.

## Step 2 · One change at a time {background}

A shader's time is limited by one thing more than any other, and the kinds are few:

| What limits it | What its time follows | Seen in |
|---|---|---|
| arithmetic | how many instructions each pixel runs | this lesson |
| memory bandwidth | how many bytes it reads, against how many bytes memory can deliver each second | textures (images a shader reads colours from, from Lesson 27); Lesson 77 is bandwidth as the limit |
| waiting for memory | how long each read takes, against how many other waves (Lesson 13's word: the lanes that run one instruction together) are resident, ready to run while one waits | Lesson 13, Steps 2 and 3 |
| divergence | how the pixels are arranged: neighbours that disagree on an `if` make their group run both sides | Lesson 12, Step 2 |

The colleague's shader reads no memory at all: no texture, no buffer (Lesson 11, Step 1: a Vulkan object that stands
for a run of bytes the GPU will use). It has no `if`. So it can only be arithmetic, and
the question becomes which arithmetic. To find out, change one thing, measure, and put it back. Each of these changes
the picture, so none of them is a fix: they are questions, asked of the clock. Measured three times each:

@figure costs

- **32 lights instead of 64** takes about half the time: the cost is per light, for every pixel.
- **Without `exp`**, with a cheaper falloff in its place, saves little, if anything: 20 to 22 ms against the
  colleague's 23 to 24 here. The gap is about the size of the variation between runs, or smaller (At work, at the end
  of Step 11). The `exp` is a small part of the cost.
- **Without the colour's `cos`**, one fixed colour for every light: about 60 per cent of the time is gone. The
  colour, `0.5 + 0.5 * cos(...)` on three channels, computed again for every light at every pixel, is most of the cost.
- **Only the 64 distances**, with nothing else: 3.9 to 4.1 ms. Just visiting 64 lights at every pixel costs that much.

The `exp` looks like the expensive call; on this machine it is the colour. On a hardware GPU the balance between them
will be different, and was not measured here; the habit of asking the clock does not change.

## Step 3 · What the compiler already does {background}

A change that looks faster may do nothing at all, because the compiler made it already. In the colleague's shader the
centre of each light is `(vec2(i % 8, i / 8) + 0.5) / 8.0`. Multiplying is usually cheaper than dividing, so `* 0.125`
looks like a free win. Measured (the last bar of Step 2's figure), it is 21 to 22 ms against the colleague's 23 to
24, again a gap no bigger than the variation between runs.

The compiled code says why. Lesson 13, Step 5 read it: lavapipe's compiler turns each shader into the CPU's own
instructions, x86 *machine code*, and with `GALLIVM_DEBUG=asm` {os||and `MESA_SHADER_CACHE_DISABLE=true` }set it prints them, on every run. The colleague's
shader and the one with `* 0.125` compile to exactly the same machine code, so the difference between them is only
the clock varying from run to run.

Dividing by 8 and multiplying by 0.125 give exactly the same result for every number, because 8 is a power of two:
0.125 is held exactly. Both work out the same true value, then round it the same way. So that change is safe for
any compiler to make. Dividing by 3 is different: 1/3 cannot be held exactly, so `x * (1.0 / 3.0)` can round
differently from `x / 3.0`. Two one-line shaders, `x / 3.0` and `x / 8.0`, counted in their machine code: lavapipe
keeps one division for `x / 3.0` and has none for `x / 8.0`. The division is `vdivps %ymm3, %ymm16, %ymm16`: `vdivps`
is the x86 instruction that divides several floats at once, and `%ymm` is a 256-bit register, eight lanes of 32 bits
(Lesson 13, Step 5), so it divides eight.

That is lavapipe's choice, not a rule: Vulkan allows a driver to rearrange floating-point arithmetic, so another driver
may well turn `x / 3.0` into a multiply. Only the compiled code shows what a given driver did. So the rule is to
measure the code before the clock: a change whose code comes out the same cannot change the time. Lesson 20 reads
compiled shaders in detail.

@details Deeper: where Vulkan allows it
The rearranging, and how far a division may be off, are both in the Vulkan specification's appendix "Vulkan
Environment for SPIR-V", read in Vulkan-Docs 1.4.357.
"Evaluation of Expressions" lets a driver "rearrange floating-point operations using any of the mathematical
properties governing the expressions in precise arithmetic", with "a different number of rounding steps". A shader
can forbid it for one operation with the NoContraction decoration. "Precision of Individual Operations" gives
`OpFDiv`, the division, an error of 2.5 ULP in single precision (for a divisor whose size is from 2^-126 to 2^126): a
ULP, a unit in the last place, is the gap between one float and the next. A division may be that far off, so a driver
may compute it a less exact way that stays within it, such as a multiply by 1/3. On the CPU of the course's machine,
`x * (1.0 / 3.0)` was never more than 1 ULP from `x / 3.0` in two million floats tried.
@end

## Step 4 · What only you know {background}

A compiler may rearrange the arithmetic, but it may not leave work out because its result is small: that would change
what the shader asked for. You know two things about this shader that it cannot:

- **A far light adds almost nothing.** Where `dot(d, d)` is 0.008 or more, a light's `exp(-dot(d, d) * 800.0)` is at most
  `exp(-6.4)`, about 1/600, under half of one level of 255. Several lights can be that far from one pixel; worked out
  for every pixel of the 320 by 200 picture, all the lights left out add at most 0.6 of a level together
  (`lessons/renders/14/recheck.out`). So leaving them out can change a pixel by one level at most, and only where its
  value was that close to a rounding boundary.
- **The lights sit on a grid.** The centre of light `i` is at a known place, so for any pixel you can say which lights
  are near without looking at the others.

The first can be used with an `if`: work out the distance, and only when it is under the limit, compute the colour and
the `exp`. Measured, that is 7.4 to 7.9 ms, 2.9 to 3.2 times faster. Over the 320 by 200 picture it changes 7,614 of
the 64,000 pixels, 12 per cent of them, each by one level of 255.

The second goes further. Measure the picture in *grid units*: one cell of the grid is 1 wide, and every position is
[[moved]] half a cell so that every light's centre lands on whole numbers. Then only the four centres round the pixel
are near enough to matter:

@figure grid

Visiting only those four, the picture takes 1.35 to 1.36 ms against the colleague's 23 to 24: between 17 and 18
times faster across these runs. Over the whole 320 by 200 picture, 10 pixels of 64,000 differ from the colleague's,
each by one level of 255.

## Step 5 · The part you cannot change {background}

Why did the `if` give only about three times? Because it removes work inside the loop, never the loop. Every pixel
still works out the distance to all 64 lights before deciding to skip, and Step 2 measured that alone: the grey here.

@figure amdahl

This is {{Amdahl's law|amdahl|Amdahl's law|Speeding up one part of the time can never bring the whole below the time of the parts left as they were.}}:
speeding up one part of the time can never take you below the parts you did not touch. If a fraction p of the time is
made free, the whole becomes at most 1 / (1 - p) times faster. A part that is half the time, made free, gives at most
2 times; a part that is a fifth of the time gives at most 1 / 0.8 = 1.25 times. Step 9's last question works out the
limit for the `if`.

So before speeding a part up, measure what it is worth.

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Measure the colleague's shader, then draw the same picture, to within one level of 255, by visiting only the four
lights round each pixel, and measure again.** Light `i`, for `i` from 0 to 63, sits in grid cell `(i % 8, i / 8)`, with
its centre at `(vec2(i % 8, i / 8) + 0.5) / 8.0` of the picture, colour `0.5 + 0.5 * cos(6.2831853 * (float(i) / 64.0 +
vec3(0.0, 0.33, 0.67)))`, and brightness `exp(-dot(d, d) * 800.0)`.

Step 10 names what the checks look at, and how to measure the speed, which no check can.

# Part 3 · Work it out

From here this lesson gives no lines of your own shader. It gives the colleague's shader, to measure, then the
four-light version whole, as maths. It asks you to work it with numbers first, then for the shader, and the checks say
whether it draws the colleague's picture. A hint and the answer wait behind each question and the task.

## Step 7 · The colleague's shader, measured: you do not write this one {quick}

**You do not write this one.** It is the colleague's file, the "before" you measure, as a fixit gives you a
colleague's code. It is in your copy already, as `lessons/renders/14/slow.frag` in the course folder. It starts with
the output and the push-constant block of Lesson 04, Step 1: the small block of numbers `shadertool` hands to each
draw. The shader finds each member by the byte it starts at, not by its name. So it declares the members in order up
to the last one it reads, here `u_resolution`, the picture's size in pixels. The members after it could be left out;
it keeps them, as Lesson 04 does, so every shader starts from the same block.

```
#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;      // 0 to 1 across the picture
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 64; ++i)                      // 64 small lights on an 8 by 8 grid
    {
        vec2 centre = (vec2(i % 8, i / 8) + 0.5) / 8.0;
        vec2 d = uv - centre;
        vec3 colour = 0.5 + 0.5 * cos(6.2831853 * (float(i) / 64.0 + vec3(0.0, 0.33, 0.67)));
        sum += colour * exp(-dot(d, d) * 800.0);
    }
    out_color = vec4(sum, 1.0);
}
```

What each part of it does:

- **`gl_FragCoord.xy / pc.u_resolution`** is the pixel's position as a fraction of the picture, 0 to 1 both ways
  (Lesson 04, Step 1).
- **`vec2(i % 8, i / 8)`** is light `i`'s cell. `%` is the remainder after dividing (Lesson 08, Step 2), so the column
  is `i % 8`; `/` between two `int`s drops the remainder (Lesson 02, Step 10), so the row is the whole number of eights. `vec2(...)`
  turns the two `int`s into `float`s.
- **`+ 0.5) / 8.0`** is the middle of the cell, as a fraction of the picture: cell 0 spans 0 to 1/8, so its middle is
  0.0625.
- **`0.5 + 0.5 * cos(...)`**: a cosine runs from -1 to 1, so this runs from 0 to 1. The three channels are about a
  third of a turn apart (0, 0.33, 0.67), so the colour walks round the hues as `i` goes from 0 to 63. It depends on
  `i` alone, so a light keeps its colour whichever loop reaches it.
- **`exp(-dot(d, d) * 800.0)`**: `dot(d, d)` is `d.x * d.x + d.y * d.y` (Lesson 04, Step 5), the squared distance to
  the light's centre. At a distance of 0.05 the term is `e^-2.0`, about 0.14.

Measure it first, before anything is changed, from the course folder, and write the median down:

```
shadertool.bat --file lessons/renders/14/slow.frag --headless --size 1024 1024 --frames 20 --bench
```

That median is the number your shader is measured against; a change measured against a number remembered is not
measured. Run the checks on it too:

```
shadertool.bat --file lessons/renders/14/slow.frag --check shader-specs/lesson14.spec --verbose
```

The nine checks on the picture pass (measured), because the colleague's picture is the one yours must match. The
tenth, "The corner is rounded down, with floor", fails: it is about a corner the colleague's shader does not have
(Step 8). So "9 of 10 passing" is what this file should print.

## Step 8 · The four lights, whole {background}

The faster shader draws nearly the same sum as the colleague's with only the four lights round the pixel, Step 4's grid idea.
Written whole, in grid units:

```
g        = uv × 8 - 0.5                     the pixel, in grid units
corner   = (⌊g.x⌋, ⌊g.y⌋)                    the light centre with the smaller x and y next to it
cells    = corner, corner + (1, 0), corner + (0, 1), corner + (1, 1)
for each of the four cells (x, y), only when 0 ≤ x ≤ 7 and 0 ≤ y ≤ 7:
    i       = 8 × y + x
    centre  = ((x, y) + 0.5) / 8
    picture = picture + colour_i × e^(-800 × d · d),    d = uv - centre
```

Every symbol:

| Symbol | What it is | For pixel (42, 12) of the 320 by 200 picture |
|---|---|---|
| `uv` | the pixel's position as a fraction of the picture, as in the colleague's shader | (0.1328, 0.0625) |
| `g` | the same position in grid units: light (x, y)'s centre is at exactly (x, y) | (0.5625, 0) |
| `⌊ ⌋` | rounding down to a whole number: `floor` (Lesson 07, Step 2) | |
| `corner` | the cell of the light centre with the smaller x and y next to the pixel | (0, 0) |
| the four cells | the corner, one to the right, one down, and both: the square of centres the pixel sits in | (0, 0), (1, 0), (0, 1), (1, 1) |
| `i` | the light's index, the one the colleague's loop gives the light in that cell | 0, 1, 8 and 9 |
| `colour_i` | the colleague's colour for light `i` | |

@figure edge

Each part, and what it does to the picture:

- **`× 8 - 0.5`**: times 8 makes each cell 1 wide, and the `- 0.5` [[moves]] every light centre onto a whole number,
  because the centres sit half a cell in from each cell's edge.
- **`⌊g⌋`** gives the centre with the smaller x and y next to the pixel. With the centres on whole numbers, the pixel
  sits in the square four of them make: the four lights round it. Rounding down is what "smaller" means for negative
  numbers too: a pixel near the left edge has `g.x` about -0.3, and ⌊-0.3⌋ is -1. GLSL's vector of two whole numbers is
  `ivec2`: `ivec2(3, -1)` holds the `int`s 3 and -1. Turning a `float` into an `int`, as `ivec2(...)` of a `vec2` does,
  rounds towards zero instead: -0.3 gives 0.
  On this grid that changes no pixel (cell -1 has no light, and cell 1 is more than a cell away). So the tenth check
  looks for the rounding down in the compiled shader, a `Floor`.
- **The other 60 lights are left out.** Every other centre is at least one cell away in x or in y, where a light adds
  almost nothing (Step 4's figure). Near one corner of its square, a light outside the square can be nearer than the
  square's far corner; it is still a whole cell away in x or in y.
- **Only when 0 ≤ x ≤ 7 and 0 ≤ y ≤ 7**: at the picture's edge a corner can be cell -1 or cell 8. The
  colleague's shader has no light there, so that cell adds nothing. [[Moving]] it into the grid instead, the nearest
  edge cell, would count an edge light more than once.
- **`i = 8 × y + x`**: the same index the 64-light loop gave the light in that cell, so the same colour.
- **The skip is a branch, and fine here**: the cells outside the grid are only round the picture's edge, so
  neighbouring pixels nearly always skip together, or not at all (Lesson 12, Step 4). Nine checks read pixels and one looks for a
  `Floor` in the compiled shader; none forbids a branch.

## Step 9 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 28 0.5
**Which light.** The light in cell (4, 3), column 4 and row 3: what is its index `i`?
@hint
Each row holds 8 lights, and the colleague's loop counts along a row before it [[moves]] down.
@worked
`i = 8 × 3 + 4 = 28`: three whole rows of 8, then 4 along. Check it against the colleague's shader: `28 % 8 = 4` and
`28 / 8 = 3`. The other way round, `8 × 4 + 3 = 35`, is another light's colour. The check "A light in the middle keeps
its own colour" reads light 28's centre, pixel (179, 87). Measured, a shader with the index the other way round gives
rgb(5, 218, 154) there instead of rgb(10, 141, 227).
@end

@question 0.5625 0.005
**A pixel between two lights.** Pixel (42, 12), the check "Between two lights, both still add": its `uv.x` is
`42.5 / 320`. What is `g.x`?
@hint
`g.x = uv.x × 8 - 0.5`. Keep four decimals.
@worked
`42.5 / 320 = 0.1328`, `× 8 = 1.0625`, `- 0.5 = 0.5625`. Rounded down, 0: the four cells are columns 0 and 1, the
lights between which the pixel sits, light 0 and light 1. Without the `- 0.5`, `g.x` would be 1.0625, rounded down
1: columns 1 and 2, and light 0, on the pixel's left, is left out. Measured, a shader without the
`- 0.5` gives rgb(23, 5, 7) here where the check expects rgb(28, 6, 8) within 3, and fails the check down a column
too.
@end

@question -1 0.5
**At the left edge.** Pixel (2, 12), the check "No light beyond the left edge": `g.x = 2.5 / 320 × 8 - 0.5 =
-0.4375`. What is ⌊g.x⌋, the corner's column?
@hint
Rounding down goes towards minus infinity: the whole number at or below -0.4375.
@worked
-1: the four cells are columns -1 and 0. Column -1 is outside the grid and is skipped, so only column 0 adds: light 0,
and light 8 below it, a whole cell away, almost nothing. That is rgb(23, 6, 6), the check's value. Turning -0.4375 into
an `int` gives 0 instead, columns 0 and 1: Step 8's case. Round down anyway: it is what "the centre with the smaller
x" means.
@end

@question 4 0.5
**Clamped instead of skipped.** Pixel (19, 1), the check "No light beyond the top edge", has `g = (-0.0125, -0.44)`:
its corner is (-1, -1). If each of the four cells were [[moved]] into the grid, the nearest cell from 0 to 7, instead of
skipped, how many times would light 0 be added?
@hint
List the four cells, corner plus (0, 0), (1, 0), (0, 1) and (1, 1), and move each coordinate below 0 up to 0.
@worked
The cells are (-1, -1), (0, -1), (-1, 0) and (0, 0), and every one of them becomes (0, 0): light 0, four times. The
check expects rgb(23, 6, 6) within 3; measured, the clamped shader gives rgb(91, 23, 23), about four times as much,
and fails seven of the ten checks.
@end

@question 0.057 0.005
**What leaving 60 lights out can cost.** Suppose all 60 lights left out were as near as the nearest one can be, one
cell, 0.125, away, and each at full brightness in a channel. How many levels of 255 would they add together?
@hint
One such light adds `e^(-800 × 0.125 × 0.125)` of full brightness. Sixty of them, times 255.
@worked
`800 × 0.015625 = 12.5`, `e^-12.5 = 0.0000037`, and `60 × 0.0000037 × 255 = 0.057`: under a tenth of a level, even
in this worst case that cannot happen (most of the 60 are much further away). A pixel can only change where its value
was that close to a rounding boundary, which is why Step 4 found so few pixels changed, each by one level. That is the
"to within one level of 255" the task allows, and why the checks' tolerance of 3 is plenty.
@end

@question 5.8 0.1
**The most an `if` could give.** Step 5: the colleague's shader takes 23.0 ms a frame (the middle of its three runs),
and only visiting the 64 lights, with nothing else, takes 3.96 ms. An `if` that skips the far lights' colour and `exp`
still visits all 64. If everything but the visiting became free, how many times faster would the shader be at most?
@hint
Amdahl's law: the time can never fall below the part left as it was. Divide the whole by that part.
@worked
`23.0 / 3.96 = 5.8`. The `if` measured about three times faster (Step 4): the rest of the work inside the loop does
not become free. A wrong turn here is to divide by what was saved, `23.0 / 19.04 = 1.2`: it is the part you cannot
change that sets the limit.
@end

## Step 10 · Your shader {think}

@practice
**Draw the colleague's picture by visiting only the four lights round each pixel, with Step 8's maths, and measure
it.** The same lights, colours and falloff as the colleague's shader, the same picture to within one level of 255,
and at most four lights visited for each pixel. Start a file with the colleague's declarations, the output and the
push-constant block:

```
#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
```

Then write `main` yourself, and run:

```
shadertool.bat --file yours.frag --check shader-specs/lesson14.spec --verbose
```

The checks draw the picture 320 by 200 and read nine pixels, each within 3 levels of 255 of the colleague's picture,
and look once in the compiled shader. They test the places where this shader goes wrong:

- **three lights' centres**: light 0 at the top left, pixel (19, 12); light 63 at the bottom right, (299, 187); light
  28 in the middle, (179, 87). The cell, the centre and the index, and no light counted twice;
- **between two lights in a row**, pixel (42, 12), **and in a column**, pixel (19, 26): the four cells really are the
  four round the pixel, in x and in y;
- **beside each edge of the picture**: left (2, 12), top (19, 1), right (317, 187) and bottom (19, 198). No light
  beyond the grid, the edge light counted once, and the last column and row, 7, still drawn;
- **the compiled shader**: a `Floor`, the corner rounded down. `floor` is one of the maths functions every driver has,
  so it compiles to an `OpExtInst` call (Lesson 04, Step 5), named `Floor`.

The checks cannot time a shader. Measure yours as you measured the colleague's, with `--bench` at 1024 by 1024 and 20
frames, and compare the medians.

**Done when** all ten pass and you have both medians written down. Step 11 lists every check and what it measures.
@hint
Start from the colleague's shader and change only the loop. Before it: the pixel in grid units, and the corner, rounded
down. Then a short loop over four corners, which turns its counter into the steps right and down, both 0 or 1. In it:
the cell, a skip for a cell outside 0 to 7, the light's index from the cell, its centre from the cell, and then the
colleague's last three lines as they were. If a check beside an edge fails, look at the skip; if a check between two
lights fails, look at the corner.
@answer
```
void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;      // 0 to 1 across the picture
    vec3 sum = vec3(0.0);
    // Light (x, y) of the grid sits at ((x, y) + 0.5) / 8: in grid units, uv * 8 - 0.5 puts every centre on whole
    // numbers. Only the four centres round the pixel are close enough to add anything; each other adds under 0.000004.
    vec2 grid = uv * 8.0 - 0.5;
    ivec2 corner = ivec2(floor(grid));                // the centre with the smaller x and y: left of the pixel, and above
    for (int k = 0; k < 4; ++k)
    {
        ivec2 c = corner + ivec2(k % 2, k / 2);
        if (c.x < 0 || c.y < 0 || c.x > 7 || c.y > 7)
            continue;                                 // no light there: the grid is 8 by 8
        int i = c.y * 8 + c.x;
        vec2 centre = (vec2(c) + 0.5) / 8.0;
        vec2 d = uv - centre;
        vec3 colour = 0.5 + 0.5 * cos(6.2831853 * (float(i) / 64.0 + vec3(0.0, 0.33, 0.67)));
        sum += colour * exp(-dot(d, d) * 800.0);
    }
    out_color = vec4(sum, 1.0);
}
```

Each line, and why it is written that way:

- **`uv * 8.0 - 0.5`**: every light centre on a whole number, so the four round the pixel are a square.
- **`ivec2(floor(grid))`**: rounded down, also below 0 (Step 8).
- **`ivec2(k % 2, k / 2)`**: k = 0, 1, 2, 3 gives (0, 0), (1, 0), (0, 1), (1, 1), the four corners of the square, in
  one short loop.
- **`continue` outside the grid**: no light there in the colleague's shader, so none here.
- **`c.y * 8 + c.x`** and the centre from `c`: the light the colleague's loop has in that cell, at its own centre.

On the course's machine, the time, as `--bench` printed it in the same session as Step 1's run:

@terminal renders/make.out 5-7

1.46 ms against the colleague's 23.34: 16 times faster in that pair of runs.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **no skip outside the grid**: 6 of 10. The four checks beside the edges: a light is drawn in cell -1 or cell 8,
  where the colleague's shader has none.
- **the cell clamped into the grid instead of skipped**: 3 of 10. Light 0 counted twice at its own centre, rgb(255,
  132, 132), and four times at (19, 1).
- **the last column and row skipped**, `c.x > 6 || c.y > 6`: 7 of 10. Light 63 is black, and so are the right and
  bottom edges.
- **no `- 0.5`**: 8 of 10. Both checks between two lights. `round` in place of `floor` gives the same picture (measured:
  no pixel differs between the two) and fails the same two, and the check on `floor` as well: 7 of 10.
- **the index the other way round**, `c.x * 8 + c.y`: 6 of 10. Light 28 gets light 35's colour.
- **three corners, `k < 3`**: 8 of 10. The corner below and to the right is never visited: the checks down a column
  and at the top edge.
- **the centre of the corner cell** for all four: 2 of 10. Every cell's term is worked out from one centre.
- **the colour from `k`, not `i`**: 5 of 10. Each light takes one of four colours, by which corner of the pixel's
  square it is, and lights 0, 28 and 63 all come out rgb(254, 55, 77).
- **`ivec2(grid)` in place of `floor`**: 9 of 10. No pixel differs; only the check on `floor` fails.
- **the size written in**, `gl_FragCoord.xy / vec2(320.0, 200.0)`: passes all ten, and is still wrong (Step 11 says
  why).
@end

# Run the checks

## Step 11 · Run the checks, and the clock {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson14.spec --verbose
shadertool.bat --file yours.frag --headless --size 1024 1024 --frames 20 --bench
```

@tests
Light 0, top left, is where it was | pixel (19, 12) is rgb(255, 66, 66) within 3
Light 63, bottom right, is there too | pixel (299, 187) is rgb(254, 77, 55) within 3
A light in the middle keeps its own colour | pixel (179, 87), light 28, is rgb(10, 141, 227) within 3
Between two lights, both still add | pixel (42, 12) is rgb(28, 6, 8) within 3
Between two lights in a column, both add too | pixel (19, 26) is rgb(24, 2, 16) within 3
No light beyond the left edge | pixel (2, 12) is rgb(23, 6, 6) within 3
No light beyond the top edge | pixel (19, 1) is rgb(23, 6, 6) within 3
No light beyond the right edge | pixel (317, 187) is rgb(23, 7, 5) within 3
No light beyond the bottom edge | pixel (19, 198) is rgb(19, 14, 0) within 3
The corner is rounded down, with floor | the compiled SPIR-V calls GLSL.std.450's `Floor`; `ivec2(grid)` fails only this

The picture checks test nine places where a mistake shows, each within 3 levels; Step 4's comparison of the whole
picture showed it within one level. The clock shows it is faster.

Measure at 1024 by 1024, as Step 7 does, not at the checks' 320 by 200. A shader with the size written in, such as
`gl_FragCoord.xy / vec2(320.0, 200.0)`, passes all ten checks, because they draw at 320 by 200. At 1024 by 1024 its
`uv` runs past 1 and off the grid: measured, all but 22 of the 1,048,576 pixels differ from the answer's and 982,321 are
black, and it took 0.61 ms against the answer's 1.36 (one run each), because it was doing different work. On a
hardware GPU the ratio between the two shaders will differ from the course's machine's, and was not measured here.

@box At work
A performance number is worth having only with what was held fixed beside it: the picture size, the number of frames,
which statistic (the median here), the driver and the machine. A change claimed to make something faster comes with
the before and after, measured the same way, and the size of the variation between runs. Here it was 22 to 24 ms
over seven runs of one shader in one session, so a change of 2 ms would have meant nothing. When two drivers, or two
versions of a compiler, are compared on one shader, the same rule holds: change one thing, and measure it the same
way every time.
@end

# Going deeper

@details An if around a little work may not be a branch at all
The `if` of Step 4 put the colour and the `exp` both inside it. Putting only the `exp` inside, and leaving the colour
outside, gives the same picture. glslang, the GLSL compiler of Lesson 02, compiled both versions with a branch. Both
had SPIR-V's `OpSelectionMerge` and an `OpBranchConditional` of their own (Lesson 12, Step 5), beside the one
`OpBranchConditional` the colleague's loop has. But lavapipe then compiled the `exp`-only version without a jump. Its
machine code has the same five jumps as the colleague's shader, where the version with both inside has seven. Both
counts, of the SPIR-V and of the machine code, are in `lessons/renders/14/recheck.out`. Without a jump, the `exp` is
worked out for every pixel and the result kept or dropped, so that `if` cannot skip any work. That is Lesson 12, Step 2's point,
measured again here: whether an `if` becomes a jump is the driver's choice, one level below the SPIR-V, and only the
machine code shows it.
@end

@details How the times were made
Every time in Steps 1 to 11 is from shadertool's `--headless --size 1024 1024 --frames 20 --bench` on the course's
machine. That is Windows 11, an AMD Ryzen 5 9600X with 12 logical processors, and lavapipe, which gives its name as
`llvmpipe (LLVM 21.1.7, 256 bits)`: Mesa 25.2.8, Vulkan 1.4.318. Each time is the median of frames 2 to 20. Two
scripts of the maintainer's, not in your copy, made them in one session on 3 December 2026, one straight after the
other.
`make.py` wrote `lessons/renders/14/make.out`: three runs of each shader, and the one run of the colleague's shader
and of the faster one shown in Steps 1 and 10. `recheck.py` wrote `lessons/renders/14/recheck.out`: three more runs of
each of those two, and Step 11's one run each of the answer and of the answer with the size written in. `--bench`
reads the CPU's clock around each frame's submit and the wait for it to finish; it does not see the GPU's own clock.
Lesson 80 measures time on the GPU itself, with timestamp queries.

Step 4's ratios are the lowest time of one shader against the highest of the other: 22.96 / 1.36 = 16.9 times at the
least, 23.84 / 1.35 = 17.7 at the most.

recheck.out records the validation layer 1.4.357 as installed (`vulkaninfo`); `shadertool` loads it unless given
`--no-validation`. recheck.out gave 21.5 to 22.4 ms for the colleague's shader in three runs and 1.36 to 1.42 ms for
the faster one: 15.2 to 16.4 times.
@end

# Where this shows up next

- [Lesson 20](lesson:20) reads compiled shaders in detail, so that you can see, before timing, whether a change
  changed anything.
- [Lesson 80](lesson:80) measures GPU time from inside the GPU, with timestamp queries.
