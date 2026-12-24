lesson: 19
title: Subgroup operations
emoji: 🧮
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, thirty-five of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 17, about ten minutes. A colleague's reader gets one shader's entry point right and another's
wrong: before you run it, write out the words of the name "main" by hand.

@fixit 17a

# Before you start

@outcome
The lanes of a subgroup (Lesson 02, Step 5) do not only run together: they can exchange values, in one SPIR-V
instruction. This lesson names the operations, measures which pixels share a subgroup on
the course's GPU, and shows that a subgroup is not always full. Then a shader that replaces each pixel's value by the
mean over its subgroup, divided by the right count. The seven checks in `shader-specs/lesson19.spec` passing, and the
one of `shader-specs/lesson19-narrow.spec`, which draws the same ramp narrow.

**Time:** about an hour and a quarter. Ten minutes of warm-up, thirty-five of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Lanes that can talk {background}

Lesson 02, Step 5 gave the shape. A GPU decodes each instruction once and runs it on a row of arithmetic units, each
working on its own pixel. Each unit, with its own registers (the small storage slots that hold its values), is a lane.
The lanes that share one instruction stream form a subgroup. On the course's GPU, lavapipe (a Vulkan driver that runs
on the CPU, Lesson 12, Step 1), a subgroup is 8 lanes, and it runs eight pixels with each instruction.

A lane's values are its own: one lane cannot read another lane's `x` by naming it. A *subgroup operation* is the way
round that. At one, the lanes of the subgroup combine their values: add them, find the largest, or hand one lane's
value to all the others. In GLSL, `subgroupAdd(x)` adds `x` across the lanes and gives every lane the total:

@figure add

An operation like this one, which combines every lane's value into one, is a *reduction*.

A subgroup operation is over the *active* lanes: the lanes running the shader for a pixel at that moment. Step 4
shows lanes that are not.

@details Deeper: lanes need not run in lockstep
Vulkan does not promise that lanes run in lockstep, the same instruction at the same moment (some GPUs schedule each
lane on its own). But it does promise that at a subgroup operation the active lanes are brought together.
@end

`subgroupAdd` is one SPIR-V instruction (SPIR-V: the list of instructions every Vulkan driver reads, Lesson 02,
Step 6), `OpGroupNonUniformFAdd` for a float, and it writes and reads no memory. How many machine instructions a driver
makes of it is the driver's choice; Lesson 20 shows how to read them.

@details Deeper: the same sum without subgroup operations
A compute shader (a shader that runs for items of work rather than pixels, in groups; Lesson 55 teaches them) can add
its values another way. Each run of the shader in a group writes its value to shared memory (memory the runs of one
group share, Lesson 57). All of them wait at `barrier()` (a line in the shader that every run of the group must reach
before any goes on, so all have written; Lesson 57, Step 3). Then they read the values back. A fragment shader has
neither shared memory nor `barrier()`, so for a fragment shader a subgroup operation is the only way.
@end

## Step 2 · The operations, and who supports them {background}

Lesson 06, Step 4 met these operations as bits: the engine's `SubgroupOp` flags, one bit for each set, from `Basic`
(bit 0) to `Quad` (bit 7). Vulkan 1.1 groups the operations into those eight sets; later versions and extensions add a
few more. A GPU says which sets it supports, and in which shader stages (the box below says where).

In GLSL each set is turned on with an `#extension` line. Lesson 18, Step 2 met one: an `#extension` line, under
`#version`, turns on a named piece of GLSL beyond the core language. `require` makes the compiler stop with an error
if it does not support that extension. Two of the basic set's built-in variables come up all through this
lesson. `gl_SubgroupSize` is the subgroup's width, its number of lanes: 8 here. `gl_SubgroupInvocationID` is this
lane's number in it, 0 to 7 here (Step 3 reads it for every pixel). Every set's extension other than basic's turns
basic on with it:

| `SubgroupOp` | GLSL extension | Some of what it gives |
|---|---|---|
| `Basic` | `GL_KHR_shader_subgroup_basic` | `gl_SubgroupSize`, `gl_SubgroupInvocationID`, `subgroupElect()`, `subgroupBarrier()` |
| `Vote` | `GL_KHR_shader_subgroup_vote` | `subgroupAll(b)`, `subgroupAny(b)`, `subgroupAllEqual(x)` |
| `Arithmetic` | `GL_KHR_shader_subgroup_arithmetic` | `subgroupAdd`, `subgroupMul`, `subgroupMin`, `subgroupMax`, and the running totals `subgroupInclusiveAdd` (each lane gets the sum over the active lanes numbered up to and including its own) and `subgroupExclusiveAdd` (up to its own, not including it) |
| `Ballot` | `GL_KHR_shader_subgroup_ballot` | `subgroupBallot(b)`, a bit per lane; `subgroupBroadcast(x, lane)`, `subgroupBroadcastFirst(x)` |
| `Shuffle` | `GL_KHR_shader_subgroup_shuffle` | `subgroupShuffle(x, lane)`, `subgroupShuffleXor(x, mask)` |
| `ShuffleRelative` | `GL_KHR_shader_subgroup_shuffle_relative` | `subgroupShuffleUp(x, n)`, `subgroupShuffleDown(x, n)` |
| `Clustered` | `GL_KHR_shader_subgroup_clustered` | `subgroupClusteredAdd(x, n)`: sums over each run of `n` lanes |
| `Quad` | `GL_KHR_shader_subgroup_quad` | `subgroupQuadBroadcast(x, i)`, `subgroupQuadSwapHorizontal(x)` |

The course's GPU supports all eight sets, and has subgroups in the fragment stage.
`shadertool.bat --info` prints the sets and the size for yours. Its device and subgroup lines here, with the spaces
that line up its colons taken out:

@terminal renders/make.out 1-4

@details Deeper: what a GPU reports, and what Vulkan promises
A GPU reports its sets as bits of `VkPhysicalDeviceSubgroupProperties::supportedOperations`, and its stages as bits of
`supportedStages`. Vulkan promises only the basic set, and only in compute shaders (on a GPU that runs compute at
all), so a fragment shader with subgroup operations needs the fragment bit too.

The stages, and the smallest and largest subgroup size (Going deeper), are in `vulkaninfo`'s output, which `--info`
does not print. Type `vulkaninfo`{os|; the Vulkan SDK also has it as `vulkaninfoSDK`, which prints the same subgroup lines on the course's machine|}. Its subgroup lines on the course's GPU, with their indentation taken out, show the fragment,
compute, task and mesh stages, and not the vertex stage:

@terminal renders/make.out 6-12
@end

Leave a set's extension out and the shader does not compile: glslang, the GLSL compiler `shadertool` runs, stops at
the first function that needs it and names the extension. The shader Step 10 asks for, with its extension line removed
(the message is one line, wrapped here, and the file's folder is left out):

@terminal renders/make.out 14-16

Your shader uses one set, `Arithmetic`. Step 3's measurement also uses `Ballot`. Lessons 62 to 64 come back to the
rest as techniques.

## Step 3 · Which pixels share a subgroup {background}

In a fragment shader, one lane is one pixel, so a subgroup is a group of pixels. Which pixels is the driver's choice,
not the shader's. The measurement on the course's GPU colours every pixel with a value from its subgroup's first
active lane (`subgroupBroadcastFirst`, from the `Ballot` set). So a subgroup shows as one block of colour, magnified
16 times:

@image 19-corner.png The top-left corner of the picture, 32 by 16 pixels, magnified: most blocks are 4 pixels across and 2 down, one subgroup of 8 lanes each.

Each pixel's lane number, `gl_SubgroupInvocationID`, read along two rows of the picture:

@terminal renders/make.out 17-18

Lesson 07, Step 4 grouped a fragment shader's pixels in quads: 2 by 2 neighbouring pixels that run together, so that
each can subtract its neighbours' values. On the course's GPU:

@figure groups

So for a ramp across the picture, the mean over a subgroup is the mean over a few neighbouring pixels: close to each
pixel's own value. That is why this lesson's picture should look the same before and after.

## Step 4 · Not every subgroup is full {background}

The corner above has a few blocks that are not 4 by 2. Counting, for every pixel, how many active lanes its subgroup
had (`subgroupAdd(1.0)`, the next step's tool):

@terminal renders/make.out 19-21

A subgroup with fewer active lanes than its width is *part-full*: here, 1 to 7 of its 8. 1,272 of the 64,000 pixels
were in part-full subgroups. Where they are, red here:

@image 19-partial.png Pixels in subgroups with fewer than 8 active lanes, in red, at twice the size: two lines from the top-left corner, one to the right edge and one to the bottom. Along each line only the subgroups that are cut short are red, so the lines are dashed.

Here a subgroup is part-full where an edge of the triangle being drawn cuts through its block. The rasteriser
(Lesson 03, Step 4: the fixed stage that finds the pixels a triangle covers) finds no pixel of this triangle across the
edge, so the lanes there have no pixel to run. The two red lines are not edges of the triangle `shadertool` draws;
the first box below measures where they come from.

What matters is that it can happen on any GPU, wherever a triangle ends.

@details Deeper: where the two lines come from
`shadertool` draws one triangle, twice the viewport's width and height (Lesson 18, Step 2). In clip space the screen
runs from -1 to 1 (Lesson 03, Step 2). There the triangle's corners are at (-1, -1), (3, -1) and (-1, 3), and its
long edge is the line x + y = 2. The two red lines run from the top-left corner (-1, -1) to (2, 0) and to (0, 2): to
where that long edge crosses x = 2 and y = 2, twice the screen's size. The same measurement with the two far corners
[[moved]] to other places, each part-full pixel measured against the long edge and those two lines, and counted by
which of them it is nearest:

@terminal renders/make.out 22-30

At 1.9 the long edge itself crosses the screen, and the part-full pixels lie along it. At 2.1 the long edge still
crosses the screen, and they lie along it and along the two lines (216 and 936). At 3 and 4.5 they lie along the two
lines only, wherever the corners are. At 6 and 10 the long edge crosses x = 2 and y = 2 only past the point (2, 2),
outside the square they bound, and there are none. The two lines fit the edges of the smaller triangles the driver
cut the triangle into when it clipped it at twice the screen's size, a border drivers call a guard band. That is a
reading of these measurements, not something taken from the driver's source, and why nothing is part-full at 6 and
10, where the same cut would make a square, was not found out.
@end

@details Deeper: helper pixels and subgroup operations
Lesson 07, Step 5's helper pixels are runs of the shader for pixels outside the triangle, made only so that a quad's
other pixels have neighbours to take derivatives with. Vulkan lets a GPU leave helpers out of subgroup operations,
except derivatives and the quad operations. Had helpers been counted here, a pixel whose quad had only it inside the
triangle would count at least 4: itself, and its quad's other three as helpers. 40 pixels counted 1, so no helper
pixel was counted with them. That may be because the driver leaves helpers out, or because this shader takes no
derivatives and so needs no helpers at all: the measurement cannot tell which.
@end

## Step 5 · Dividing by the right number {background}

A mean is a sum divided by a count. Three counts look plausible, and only one is right everywhere:

| You divide by | What it is | Right |
|---|---|---|
| a number written in, such as `8.0` or `32.0` | a guess at the width | only on a GPU whose subgroups are that wide, and only where they are full |
| `float(gl_SubgroupSize)` | the subgroup's width: the lanes it has, active or not | only where every lane is active |
| `subgroupAdd(1.0)` | 1 from each lane that took part: exactly the number of values in the sum | everywhere, full subgroup or not |

On this machine the last two give different pictures, measured:

@terminal renders/make.out 37-40

That is 1,264 of the 1,272 pixels in part-full subgroups, and none in a full one. The other 8 are at the left edge,
where `x` is so small that both answers round to the same colour.

## Step 6 · Reductions and branches {background}

A subgroup operation takes only the active lanes (Step 1). Lesson 02, Step 5 named divergence: lanes of one
subgroup taking different sides of an `if`. Inside an `if` that some lanes skipped, those lanes are not active, so
`subgroupAdd` there adds only the lanes that went in. Sometimes that is what is wanted. Here it never is, so the
shader has no branch. The checks look for none in its SPIR-V: no `OpBranchConditional`, the jump to one of two blocks
(Lesson 12, Step 5). A branch is not only an `if`. A ternary, `c ? a : b`, gives `a` where `c` is true and `b`
where it is false, and Lesson 12, Step 5 measured that one with a computation on a side is compiled to a branch too.
So is one that divides only when the count is not 0 (measured here: it fails the branch check).

# Part 2 · Where the code goes

## Step 7 · The task {background}

**Draw a ramp across the picture, with each pixel's value replaced by the mean over its subgroup.**
The ramp: `x` is the pixel's centre, `gl_FragCoord.x`, over the picture's width, `pc.u_resolution.x`; the colour has
red `x`, green half of `x`, blue `1 − x`, and alpha 1.

`gl_FragCoord` is the position of the pixel being coloured, in pixels, measured to its centre: the top-left pixel is at
(0.5, 0.5) (Lesson 02, Step 3). `pc.u_resolution` is the picture's size, which `shadertool` hands every shader in its
push-constant block (Lesson 04, Step 1: a small block of numbers handed to the draw). The shader finds each member by
the byte it starts at, so it declares the members up to the last one it reads, in order; the ones after it may be
left out. Step 10 gives the whole block. The checks, which Step 10 lists, are run with:

```
shadertool.bat --file yours.frag --check shader-specs/lesson19.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson19-narrow.spec --verbose
```

# Part 3 · Work it out

From here this lesson gives no lines. It gives the reduction whole, asks you to work it with numbers first, then asks
for the shader, and the checks say whether it does what the reduction says. A hint and the answer wait behind each
question and the task.

## Step 8 · The reduction, whole {background}

Steps 1, 3 and 5 each gave one piece. Put together, for one pixel and the subgroup it is in:

```
x      = gl_FragCoord.x / W                  this pixel's own value; W = pc.u_resolution.x, 320 in the checks
sum    = x[0] + x[1] + ... + x[n-1]          over the n active lanes of its subgroup; every lane gets it
n      = 1 + 1 + ... + 1                     the same lanes again, each giving 1
mean   = sum / n
colour = (mean, mean / 2, 1 − mean)
```

| Symbol | What it is | From | In the checks |
|---|---|---|---|
| the active lanes | the pixels of this subgroup that are inside the triangle being drawn | Steps 3 and 4 | 8 in most subgroups; 1 to 7 in the part-full ones along Step 4's lines |
| `sum` | every active lane's `x`, added, in one `subgroupAdd`; every lane gets the same total | Step 1 | |
| `n` | how many lanes took part: the number of values in `sum` | Step 5 | |
| `mean` | the mean of `x` over those lanes | | close to `x` (below) |

What each part does to the picture:

- **The ramp, `x`.** Half a pixel short of 0 at the first pixel and of 1 at the last (Lesson 04, Step 6): 0.0016 and
  0.9984 at the checks' 320 by 200. Red and green rise with `x` and blue falls, so a mistake in the mean shows in
  every channel at once. And the two pixels the checks read, a quarter and three quarters across, are far apart in
  colour.
- **`sum`.** The add is in the `Arithmetic` set, so the shader needs that set's `#extension` line (Step 2).
- **`n`.** Step 5's last row: the only count right in a part-full subgroup.
- **`mean = sum / n`.** A subgroup here is a block of 4 by 2 neighbouring pixels (Step 3), and the mean of a ramp over
  a few neighbours is almost the ramp. A level is one of the 256 values a channel's byte holds, 0 to 255 (Lesson 02,
  Step 7). Measured, no channel of any pixel [[moves]] by more than 2 levels (the maintainer's `turn/variants.out`,
  not in your copy).
- **No branch** (Step 6): every lane takes part in both adds.

Where `n` and the subgroup's width part, at the edge of the triangle:

@figure partfull

## Step 9 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint. The picture is the checks': 320 by 200, on the course's GPU, 8 lanes to a subgroup.

@question 3 0.1
**Which lane.** Step 3's figure shows one subgroup's lanes, 4 pixels across and 2 down, starting at a column that is a
multiple of 4. Pixel (165, 101): what is its `gl_SubgroupInvocationID`?
@hint
Its block starts at column 164, so it is the block's second column, on the block's second row. Then read the figure.
@worked
Column 165 is 1 past 164, and row 101 is the lower row: the first quad's lower right, lane 3. Measured: row 101 reads
2, 3, 6, 7 from column 160 (Step 3, and the same from column 164). Answering 5 is numbering the lanes row by row, 0 to
3 along the top and 4 to 7 below; this driver numbers them by quad.
@end

@question 0.6266 0.0005
**One pixel's value.** What is `x` for the pixels of column 200?
@hint
`gl_FragCoord.x` is a pixel's centre, half a pixel in from its left edge (Lesson 02).
@worked
`200.5 / 320 = 0.6266`. Answering 0.625 is the pixel's left edge, `200 / 320`; the GPU runs the shader at the centre.
Step 1's figure did the same for columns 80 to 83: 80.5 / 320 = 0.2516.
@end

@question 5.05 0.005
**The sum.** Pixel (200, 100) is in the subgroup of columns 200 to 203 and rows 100 and 101, all 8 lanes active
(measured). What does `subgroupAdd(x)` give every one of them?
@hint
Four columns, each twice (two rows): add the four values of `x` and double it.
@worked
`2 × (200.5 + 201.5 + 202.5 + 203.5) / 320 = 2 × 808 / 320 = 5.05`. Every lane of the subgroup gets 5.05, the same
number. Adding the left edges instead, `2 × 806 / 320 = 5.0375`, is half a pixel short in every lane; one row only,
2.525, forgets the lanes of the second row.
@end

@question 161 0.5
**What the picture stores.** Divided by the 8 lanes, what red does pixel (200, 100) store, from 0 to 255?
@hint
The mean, times 255, rounded to the nearest whole number.
@worked
`5.05 / 8 = 0.63125`, and `0.63125 × 255 = 161.0`, stored as 161. The plain ramp stores 160 there (`0.6266 × 255 =
159.8`). Measured: the answer gives rgb(161, 80, 94), the ramp rgb(160, 80, 95). The mean [[moved]] the pixel by one
level, which is why the picture looks unchanged; the checks at (80, 100) and (240, 100) allow 16 either way.
@end

@question 0.875 0.005
**The width, at an edge.** A subgroup cut by a triangle's edge has 7 active lanes, their values all close to 0.6.
Dividing its sum by the subgroup's width, 8, gives what fraction of the right mean?
@hint
The sum holds 7 values. One division is by 7, the other by 8.
@worked
`(sum / 8) / (sum / 7) = 7 / 8 = 0.875`: an eighth too dark, at every pixel of that subgroup and only there. Two
pixels in full subgroups and the brightness of the whole picture cannot see it. So one check reads a pixel whose
subgroup has a single active lane, where dividing by 8 gives an eighth. Answering 1.143 is the ratio upside down.
@end

@question 0.625 0.01
**The sum left undivided.** In a full subgroup the sum is about 8 times `x`. Stored, each channel is clamped to
0 to 1. What is the picture's mean brightness, the mean of red, green and blue over the picture, from 0 to 1?
@hint
Red is `8x`, clamped: 1 from `x` = 1/8 on. Green is `4x`, 1 from `x` = 1/4 on. Blue is `1 − 8x`, 0 from `x` = 1/8 on.
Average each over `x` from 0 to 1, then average the three.
@worked
Red averages `1 − 1/16 = 0.9375` (it climbs for the first eighth, half way on average, then stays at 1), green
`1 − 1/8 = 0.875`, blue `1/16 = 0.0625`. Their mean is `1.875 / 3 = 0.625`. Measured: 0.624, and the check wants 0.40
to 0.43, so "Overall brightness is unchanged by the averaging" fails. Leaving out the clamp gives 1.0, because red's
`8x` and blue's `− 8x` then cancel; answering 0.417 is assuming the picture did not change.
@end

## Step 10 · Your shader {think}

@practice
**Draw the ramp with each pixel's value replaced by the mean over its subgroup.** The ramp: `x` is the pixel's
`gl_FragCoord.x` over the picture's width, `pc.u_resolution.x`, and the colour is (x, x / 2, 1 − x), alpha 1. Before
the colour is made, `x` is replaced by its mean over the active lanes of the subgroup. The count you divide by must be
right on any GPU, in a full subgroup or not, and it must not read `gl_SubgroupSize`: the subgroup's width is not the
count. No branch: no `if`, and no `?:` with a computation on a side (Step 6). The output and
the push-constant block are given; start a file with them:

```
#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the picture's size, in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
```

The extension line your subgroup operation needs is yours to add (Step 2's table). Then write `main` yourself, and
run Step 7's two commands.

The picture the checks expect:

@image 19-step-10.png The checks' picture, 320 by 200: red rising to the right, blue falling. Averaged over each subgroup, it looks the same as the plain ramp.

The checks test the cases where this goes wrong, at pixels, over the whole picture, and in the compiled shader:

- **a quarter and three quarters across**, (80, 100) and (240, 100): within 16 levels of the ramp. A sum left
  undivided, or divided by a number far off, misses both;
- **a subgroup with one active lane**, pixel (256, 53) on the course's GPU, on one of Step 4's lines of part-full
  subgroups: its mean is its own value, rgb(204, 102, 51). A count that includes lanes that took no part makes it far
  darker;
- **the whole picture's brightness**, between 0.40 and 0.43: the ramp's is 0.417, an undivided sum's 0.624;
- **the compiled shader**: a subgroup add is there (`OpGroupNonUniformFAdd`), no conditional branch, and no read of
  `gl_SubgroupSize`;
- **one quad, drawn narrow**, in `lesson19-narrow.spec`: the ramp 32 pixels wide, so neighbouring columns are 8
  levels of red apart, and the four pixels of the quad at (12, 100) must have one colour. The check measures their
  spread: how far the four pixels' brightnesses are from their mean (their standard deviation), 0 when all four are
  the same. The mean is one number for every lane of a subgroup; each pixel's own `x`, or a running total, is not.

**On your GPU.** These checks were run on the course's GPU only, whose subgroups are 8 lanes in blocks of 4 by 2. A
hardware GPU most likely has wider ones. The table in Lesson 02, Step 5, a guide not measured here, gives 32 lanes
for Nvidia, 32 or 64 for AMD and 8 to 32 for Intel, laid out as each driver chooses. What a correct shader does there
was computed, not run: the box after this task has the numbers.

So a correct shader should pass on yours. What changes is what the checks catch. There, (256, 53) is most likely in a
full subgroup. There a count that is wrong only in part-full subgroups gives nearly the right colour, and that check
may pass it. The check on `gl_SubgroupSize` still catches that one on any GPU, and the count stays yours to get right
by reading your shader. If a correct shader does fail a colour check on your GPU, its line says which pixel and what
it read. Then your GPU groups pixels in a way not computed here, and the note is worth keeping in your NOTEBOOK.

**Done when** all seven of `lesson19.spec` pass, and the one of `lesson19-narrow.spec`. Step 11 lists every check and
what it measures.
@hint
Two operations over the same lanes: one adds the values, one counts the lanes that gave one. Draw the ramp from `x`
first. Six of the seven checks pass, and the seventh wants the add (the narrow spec fails too: each column has its own
colour). Then add the extension line the add needs, and replace `x` by the mean before the colour. If a check fails,
its hint names the piece to look at.
@answer
```
#version 450
// Lesson 19, Step 10: each pixel's value replaced by the mean across its subgroup.
#extension GL_KHR_shader_subgroup_arithmetic : require   // for subgroupAdd; basic comes with it
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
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
    float x = gl_FragCoord.x / pc.u_resolution.x;   // about 0 at the left, about 1 at the right
    float sum   = subgroupAdd(x);      // every active lane's x, added: every lane gets the total
    float lanes = subgroupAdd(1.0);    // 1 from every active lane: how many took part
    float mean  = sum / lanes;
    out_color = vec4(mean, mean * 0.5, 1.0 - mean, 1.0);
}
```

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy). Each count is "`lesson19.spec`, then `lesson19-narrow.spec`".

- **no subgroup add**, the ramp from `x` alone: 6 of 7, then 0 of 1. "The sum is a subgroup reduction" fails, and the
  narrow quad's spread is 0.0026: each column has its own colour.
- **the sum left undivided**: 4 of 7, then 1 of 1. Both pixels are rgb(255, 255, 0), and the brightness is 0.624.
- **divided by `32.0`**: 3 of 7, then 1 of 1. (80, 100) is rgb(16, 8, 239), a quarter of the mean, the brightness
  0.354, and (256, 53) rgb(6, 3, 249).
- **divided by `8.0`**: 6 of 7, then 1 of 1. Only (256, 53) fails, rgb(26, 13, 229): an eighth of its value, because
  its subgroup has one active lane. On this GPU the picture is identical to dividing by `gl_SubgroupSize`, wrong at
  1,264 pixels by up to 223 levels. On a GPU of 32 lanes it would be four times the mean in every full subgroup
  (arithmetic: 32 values over 8; no such GPU was run here).
- **divided by `float(gl_SubgroupSize)`**: 5 of 7, then 1 of 1. (256, 53) fails as for 8, and "The count does not read
  the subgroup's width" fails on any GPU.
- **the mean worked out, `x` drawn**: 7 of 7, then 0 of 1. Within 2 levels of the answer everywhere, so only the
  narrow quad sees it: spread 0.0026.
- **running totals**, `subgroupInclusiveAdd` for both: 7 of 7, then 0 of 1. Each lane gets a mean over the lanes up to
  it, within 2 levels of the answer, and a different number in each lane: the narrow quad's spread is 0.0011.
- **clusters of 4 lanes**, `subgroupClusteredAdd(x, 4u) / 4.0` with the clustered extension: 6 of 7, then 1 of 1. Its
  count, 4, is written in, so (256, 53) gets a quarter of its value, rgb(51, 26, 204); 446 part-full pixels are more
  than 16 levels off. In full subgroups it is within 1 level of the answer, and a cluster of 4 lanes is a quad here,
  so the narrow quad cannot see it.
- **the division guarded with `?:`**, falling back to `x` when the count is 0: 6 of 7, then 1 of 1; "The shader is
  branch-free" fails. The guard is never needed: the lane running it took part, so the count is at least 1.
- **the extension line left out**: the shader does not compile, and no check runs; glslang's error names the
  extension, as in Step 2.

So every mistake measured fails at least one check on the course's GPU.
@end

@details Deeper: wider subgroups, computed
These numbers were computed, not run (the maintainer's `turn/layouts.py`, not in your copy). They are what the
correct shader stores for 32 lanes in blocks of 8 by 4, 4 by 8 and 16 by 2. For 64 lanes the blocks are 8 by 8, 16
by 4 and 32 by 2. Each is taken at every [[alignment]] of the block, full or cut by any straight edge of the triangle
being drawn:

- at the three checked pixels, every channel stays within 13 levels of the spec's colour in a full subgroup, and
  within 15 in one cut by an edge, both in blocks of 32 by 2. The tolerance is 16. The widest block for which 16
  still holds at those pixels is 41 columns for a full subgroup. For one cut by an edge, it is 35 columns in blocks
  of 2 rows and 32 in blocks of 4 rows (taller blocks were not computed for this);
- the picture's mean brightness stays between 0.4165 and 0.4173, inside the check's 0.40 to 0.43;
- the narrow spec's quad gets one colour wherever a quad's four pixels are in one subgroup. Vulkan's quad operations
  (Step 2's table) work on a quad as four lanes of one subgroup, so a GPU that offers them in fragment shaders keeps
  each quad together;
- the checks on the SPIR-V do not depend on the GPU at all.
@end

# Run the checks

## Step 11 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson19.spec --verbose
```

@tests
The averaged ramp matches the ramp | pixel (80, 100) is rgb(64, 32, 191) within 16
And at the other end | pixel (240, 100) is rgb(192, 96, 63) within 16
Overall brightness is unchanged by the averaging | the mean brightness is between 0.40 and 0.43
The sum is a subgroup reduction | `OpGroupNonUniformFAdd` in the SPIR-V
The shader is branch-free | no `OpBranchConditional`
A pixel in a part-full subgroup matches the ramp | pixel (256, 53), the only active lane of its subgroup on the course's GPU, is rgb(204, 102, 51) within 16; dividing by 8 or by `gl_SubgroupSize` gives rgb(26, 13, 229)
The count does not read the subgroup's width | the SPIR-V declares no `BuiltIn SubgroupSize` (the decoration that marks the built-in, Lesson 17, Step 5)

Then the ramp drawn narrow:

```
shadertool.bat --file yours.frag --check shader-specs/lesson19-narrow.spec --verbose
```

| Check in `lesson19-narrow.spec` | What it proves |
|---|---|
| Every pixel of one quad gets the same colour | the spread over Step 10's quad is 0 (at most 0.0001) |

Lesson 19 is done when both pass (Step 10). Only `lesson19.spec` records its result on the course's progress page;
`lesson19-narrow.spec` prints a heading that also starts "Lesson 19" ("Lesson 19 · Subgroup operations, drawn
narrow") and records nothing, so a pass on the narrow ramp never hides a failure of the first.

@box At work
The fastest reductions, prefix sums and compactions on a GPU are written with subgroup operations. What makes them
fast also makes them easy to get wrong: they depend on which lanes are active and how many there are, which the
hardware decides. Production code does not write a subgroup size into a shader unless it has asked for that size or
set it (Vulkan's subgroup size control, or a variant built for each GPU). Code reviews look for exactly that, along
with reductions inside branches. Either can make a shader right on one GPU and wrong on another.
@end

# Going deeper

@details gl_SubgroupSize is not always one number
A GPU reports a smallest and a largest subgroup size, and on some GPUs they differ. A pipeline can ask for a fixed size
(Vulkan's subgroup size control). Without that, a shader module of SPIR-V 1.6 or later, which is what `shadertool`
compiles to (`--target-env vulkan1.3`), gets in `gl_SubgroupSize` the size of its own subgroup. For compute shaders
the Vulkan specification (1.4.357, "Varying Subgroup Size") keeps that size the same within one dispatch. For the
other stages, a fragment shader among them, it says "every subgroup may have a different size even within a single
command". For a fragment shader that command is one draw. A number written into a shader is right only if every
subgroup it ever runs in is that size. On the course's GPU the smallest and largest
are both 8 (Step 2's `vulkaninfo` lines), and the module is SPIR-V 1.6:

@terminal renders/make.out 13-13

Lesson 12 showed the reported size changing with an environment variable of the driver's. Set to 512 bits, `--info`
reports 16. What a fragment shader's subgroups then hold could not be seen: at that width `shadertool` crashed before
writing a picture on every shader it was given, the plain ramp with no subgroup operation among them (exit code
3221225477, which is 0xC0000005, an access violation: the program touched memory it may not, Lesson 15). If
`gl_SubgroupSize` read 16 there, a shader that divided by it would halve the mean wherever a subgroup had 8 active
lanes (arithmetic: 8 values over 16), and the checks would catch it. The run at 512 bits:

@terminal renders/make.out 31-36

The course always runs at the default.
@end

# Where this shows up next

- [Lesson 20](lesson:20) reads what a shader became, in SPIR-V and in the driver's machine code, following one `if` all
  the way down.
- [Lesson 62](lesson:62) uses subgroups as a technique, and [Lesson 63](lesson:63) puts ballot, shuffle and clustered
  operations to work.
