lesson: 13
title: Occupancy and registers
emoji: 📊
kind: Shader
time: about an hour and a half: fifteen minutes of warm-up, forty-five of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 11, about fifteen minutes. It is a colleague's sub-allocator: before you open a hint, work out on
paper what its free list holds after three neighbouring ranges are given back.

@fixit 11a

# Before you start

@outcome
Where a shader's values live while it runs. Why the number alive at once decides how many groups of pixels a GPU can
keep ready. How a GPU uses those groups to hide the time it waits for memory. Then a shader that adds eight lights as
it goes, holding one running sum instead of eight terms, worked out with numbers first and then written with no lines
given. The eight checks in `shader-specs/lesson13.spec` passing.

**Time:** about an hour and a half. Fifteen minutes of warm-up, forty-five of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Where a value lives {background}

Lesson 12, Step 1 gave the shape. A GPU decodes each instruction once and runs it on a row of lanes at the same time,
each lane working on its own pixel. The lanes that share one instruction form a subgroup: AMD calls it a wavefront, or
wave, and this lesson uses AMD's word. Each lane has registers of its own, the small
storage slots that hold the values it is working on: the fastest storage there is, right beside the arithmetic.

A value the shader has computed and will still use is a
{{live value|live-value|live value,live values|A value a shader has computed and will still use; until its last use it must be held, in a register or, failing that, in memory.}}.
In `float t = a * b; s += t;`, `t` is live from the statement that makes it to the add, and dead after it: nothing reads it
again. A live value needs a register, in every lane of the wave, until its last use.

What counts is how many values are live at the same moment, not how many variables the source declares. Two ways of
adding eight lights:

@figure live

Both compute the same eight terms and the same sum; only how many values are live at once differs.

The registers come from a fixed pool. On AMD's GPUs a wave runs on a *SIMD* (single instruction, multiple data), one
of the units on the chip that run waves, and several waves can be on one SIMD at once. Each SIMD has its own pool of
registers, its
{{register file|register-file|register file,register files|The fixed pool of registers one SIMD of the GPU has; every wave resident on it takes its share.}},
and every wave on it takes its share. AMD, for its MI355X: each SIMD has a "512-entry-per-lane vector register file,
private to the SIMD", and holds at most 8 waves of 64 lanes (AMD's ROCm blog, in Sources below). AMD calls these
vector general-purpose registers VGPRs; Step 3 divides the 512 up.

The MI355X is one of AMD's CDNA accelerators, built for compute programs. AMD's 2020 white paper on the first CDNA
GPU, the MI100, "Introducing AMD CDNA Architecture", says "the AMD CDNA [[family]] removes all of the fixed-function
hardware that is designed to accelerate graphics tasks". AMD's white papers on CDNA 3 and CDNA 4 say nothing about
graphics hardware. Its numbers are used here because AMD published them whole; AMD's graphics GPUs have numbers of
their own, not given here.

## Step 2 · Waiting for memory, and hiding it {background}

A shader that reads a buffer or an image (Lesson 11, Step 1: Vulkan objects whose bytes are the GPU's memory) asks
memory for the value, and must wait for it before it can use it. A GPU does not make that wait shorter; it fills it.
The SIMD keeps several waves *resident*: each has its registers already in the register file, ready to run. When the
one it is running has to wait, it runs another that is ready:

@figure waiting

That only works if the other waves are there. AMD puts it plainly: "More resident waves means more stalls you can
paper over" (the ROCm blog; a stall is a wave waiting, a grey stretch in the figure).

## Step 3 · Occupancy: a division {background}

{{Occupancy|occupancy|occupancy|The waves resident on one SIMD divided by the most it can hold; set by whichever resource, registers above all, runs out first.}},
in AMD's words for the MI355X, is "the number of wavefronts resident on a SIMD divided by the maximum that SIMD can
hold (8)". Four waves resident is 4 of 8, an occupancy of 50%.

More is wanted for Step 2's reason. AMD's GDC 2017 talk on its earlier graphics GPUs, GCN, makes a related point. In
one clock the hardware can issue instructions to several units at once, but only from different waves on the same
SIMD. So its advice: "prefer high enough wave occupancy as this can increase IPC (instructions per clock)".

The registers decide it, and the arithmetic is exact. Each wave needs its registers for every one of its lanes, and
they are handed out in groups of 8 ("VGPRs round up to groups of 8"), so:

```
registers      = the VGPRs a lane uses, rounded up to a multiple of 8
waves per SIMD = min(8, floor(512 / registers))
```

The register counts in AMD's examples, from the same blog, with the rounding done (the blog divides 512 by 498 without
rounding; the answer is the same):

| Registers a lane uses | Rounded up to | Waves per SIMD | Occupancy |
|---|---|---|---|
| 96 | 96 | floor(512 / 96) = 5 | 5 of 8, 62.5% |
| 100 | 104 | floor(512 / 104) = 4 | 4 of 8, 50% |
| 128 | 128 | floor(512 / 128) = 4 | 4 of 8, 50% |
| 498 | 504 | floor(512 / 504) = 1 | 1 of 8, 12.5% |

The whole curve, from that formula:

@figure occupancy

Registers are not the only limit (the box below says what else is). This course measured no hardware GPU.

@details Deeper: the other limits, and other GPUs
The blog names three more limits:

- the shared memory a group of waves working together uses ("LDS (Local Data Share) — 160 KB, shared across all four
  SIMDs", the four of one compute unit);
- the scalar registers;
- how many such groups a compute unit can hold at once.

"Your occupancy is the minimum of the four, then clamped by the hardware caps (8
waves/SIMD, 32 waves/CU)" (CU: compute unit). For AMD's older GCN GPUs the numbers differ: "Each SIMD
has capacity for 10 waves (64 lanes/wave)" (GDC 2017).
@end

## Step 4 · Steps, not a slope, and not a score {background}

The curve in Step 3 is a staircase. A change that saves registers only helps if it crosses a step. From 100 registers
to 96, the waves go from 4 to 5. From 100 to 98, nothing changes, because 98 still rounds up to 104. So a small
saving often buys nothing, and occasionally a whole wave.

But more waves is not always faster. If a shader rarely waits, it has nothing to hide, and the registers it uses to
keep values close may be worth more. AMD again: "maximizing occupancy is usually the wrong goal", and for their
compute programs that are mostly matrix arithmetic "the sweet spot is routinely 2–4 waves/SIMD, not 8". Occupancy is a budget for hiding waits. Whether a shader needs more of it is a
measurement, not a rule: Lesson 14 is about making it.

What is true without measuring: a term added as soon as it is made costs no register after that. This lesson's task
practises that habit.

## Step 5 · What the course's GPU shows {background}

lavapipe, the course's software GPU, is a Vulkan driver that runs on the CPU (Lesson 12, Step 1): it compiles each
shader into the CPU's own instructions, x86 machine code here, for 256-bit vector registers. There are no waves to
switch between, so occupancy cannot be measured here. But it does show the other half: what happens when more values
are live than there are registers, because lavapipe can print the machine code it made, with `GALLIVM_DEBUG=asm`
(Going deeper says how). A
shader that keeps four values live, so that the first is needed together with the last:

```
float Wave(vec2 p, float k) { return 0.5 + 0.5 * sin(p.x * (3.0 + k) + p.y * (5.0 - 0.25 * k) + k); }
void main()
{
    vec2 p = gl_FragCoord.xy / pc.u_resolution * 6.2831853;
    float v[4];
    for (int i = 0; i < 4; ++i) v[i] = Wave(p, float(i));   // all 4 live at once...
    float s = 0.0;
    for (int i = 0; i < 4; ++i) s += v[i] * v[4 - 1 - i];  // ...because the first is needed with the last
    out_color = vec4(vec3(s / float(4)), 1.0);
}
```

`live32.frag` is the same with 32 in place of 4. `ctl32.frag` does the same 32 sines but keeps only a running sum, so
that the two differ in what is live, not in the work:

```
    for (int i = 0; i < 32; ++i) { float w = Wave(p, float(i)); s += w * w; }   // 32 sines, one sum live
```

In the code lavapipe made for each, its own code wraps the shader's in a loop, one pass for each block of pixels.
What is counted is the instructions inside that loop that store a vector register to the *stack*: memory, the part of
the CPU's ordinary memory where a running function keeps values of its own. The register is wanted for something
else while its value is still live, so the value goes to memory and is loaded back when it is needed. Stores before
the loop are left out, because they happen once per call, not once for every block of pixels (the first box under
Going deeper says what they hold). Measured on the course's machine (Windows 11; lavapipe from Mesa 25.2.8, built on
LLVM 21.1.7: `renders/make.out`), the same counts in both runs made. Mesa is the open-source collection of graphics
drivers lavapipe belongs to; another Mesa or LLVM may allocate registers differently and print other counts:

| Shader | Values live at once, as written | Stack stores inside the loop |
|---|---|---|
| `live4.frag` | 4 | 0 |
| `ctl32.frag`, 32 sines added as they come | 2: the sum and one term | 9 |
| `live32.frag`, the same 32 sines kept | 32 | 66 |
| `array.frag`, this task's eight terms kept in an array | 8 | 0 |
| `accumulate.frag`, the same added as they are made | 2: the sum and one term | 0 |

One of `live32.frag`'s stores, near the start of the loop, and the instruction that loads the value back, near its
end. The number before each colon is where the instruction sits in the machine code lavapipe printed, counted in
hexadecimal; the loop runs from 39e to 27fb. `vmovdqa` and `vmovaps` both copy a whole register:

```
460:	vmovdqa	%ymm0, 2432(%rsp)
26ec:	vmovaps	2432(%rsp), %ymm0
```

`%ymm0` is one of the CPU's 256-bit vector registers, eight lanes of 32 bits (Lesson 12, Step 1). `%rsp` is the stack
pointer, the register that holds where the stack is, and `2432(%rsp)` is the address 2432 bytes past it. Storing a
live value to memory and loading it back later is a
{{spill|spill|spill,spills,spilled,spilling|A live value the compiler stores to memory because it has run out of registers, and loads back when it is needed.}}.
The table's 9 and 66 are such spills. A GPU's compiler does
the same when a shader needs more registers than a lane may have, and AMD's tools count it (Going deeper says where).

That `ctl32.frag` spills at all, with two values live as written, is the compiler's doing: the machine code it made
holds more than the source does (the box below says what). A compiler's own rearranging can raise the number of live
values, as there, or lower it, as in the next paragraph.

@details Deeper: why ctl32.frag spills
lavapipe's compiler unrolls the loop: the machine code works out the 32 sines one after another, with no loop of its
own (make.out counts 32 float-to-int conversions in it, one in each sine's range reduction). And the factor
`5.0 - 0.25 * k` comes in pairs that differ only in sign, such as 2.0 at k = 12 and -2.0 at k = 28. There are eleven
pairs in all. So `p.y` times one factor of a pair is minus `p.y` times the other. A compiler can use that: make the
product once, at the first sine of a pair, and keep it until the second sine, which subtracts it. In the machine code,
seven of the nine stores are first read back by a subtraction, `vsubps`. That is what keeping such a product for its
pair's second sine looks like. The reads were counted; which value each store holds was not.
With 0.3 in place of 0.25, so that no factor is minus another, the loop stores nothing to the stack.
@end

The last two rows are this lesson's task, written both ways, and lavapipe made exactly the same machine code for them
(compared with the addresses, which change from run to run, left out). Its compiler saw that each term is used only by
the sum, and added them as they came. A compiler can do that when the order of the arithmetic allows it, and not when
the first value is needed with the last, as in `live32.frag`. The habit does not depend on the compiler noticing.

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Eight soft lights on a ring round the middle of the picture, added up as they are made: a running sum, and no array
of terms.** Light `i`, for `i` from 0 to 7, sits 0.35 from the middle of the picture, `i` × 45 degrees round from
straight right. Its brightness at a pixel falls off as `e` to the power of minus 120 times the squared distance from
its centre, in fractions of the picture. The colour is the sum of the eight brightnesses times (1.0, 0.8, 0.5), a
warm white.

@figure ring

The checks draw the picture 200 by 200 and read the six pixels in the figure. They also read the compiled shader, the
SPIR-V that `shadertool` compiles your GLSL into (Lesson 04, Step 5), for `exp` and for an array.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the ring of lights whole, asks you to work it with numbers first, then
asks for the shader, and the checks say whether it does what the maths says. A hint and the answer wait behind each
question and the task.

## Step 7 · The ring of lights, whole {background}

Step 6 described the picture. As one formula, the colour of one pixel is:

```
uv     = gl_FragCoord.xy / resolution
a_i    = i × π/4                                    for each light i = 0, 1, ... 7
c_i    = (0.5, 0.5) + 0.35 × (cos a_i, sin a_i)
d_i    = uv - c_i
light  = e^(-120 × d_0 · d_0) + e^(-120 × d_1 · d_1) + ... + e^(-120 × d_7 · d_7)
colour = light × (1.0, 0.8, 0.5)
```

Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `gl_FragCoord.xy` | the pixel's centre, in pixels, counted from the top left (Lesson 04, Steps 1 and 6); `.xy` is a swizzle, its first two numbers (Lesson 02, Step 4) | (169.5, 100.5) for pixel (169, 100) |
| `resolution` | the picture's size in pixels, `pc.u_resolution` in the push-constant block (Step 9) | 200 by 200 when the checks draw (Step 6) |
| `uv` | the pixel's position as a fraction of the picture, both ways at once | (0.8475, 0.5025) for pixel (169, 100) |
| `a_i` | light `i`'s angle round the middle, from straight right: 45 degrees, π/4 = 0.7853982 radians, per light | 0 for light 0, 5.4978 for light 7 |
| `c_i` | light `i`'s centre, 0.35 from the middle (0.5, 0.5) | light 0 at (0.85, 0.5) |
| `d_i` | from light `i`'s centre to the pixel | |
| `d_i · d_i` | its squared length, `d.x × d.x + d.y × d.y`: the dot product of `d_i` with itself, `dot` in GLSL (Lesson 04, Step 5) | 0 at the centre |
| `light` | the eight lights' terms, added | about 1 at a centre, about 0 at the middle |
| (1.0, 0.8, 0.5) | the lights' colour, a warm white | rgb(255, 204, 127) at full brightness, or (255, 204, 128): blue is 127.5 at a sum of exactly 1 |

Each part, and what it does to the picture:

- **`/ resolution`** turns pixels into fractions of the picture, 0 at one edge and 1 at the other, whatever its size.
  A size written into the shader in its place, such as 256, puts the ring in the wrong place.
- **`a_i = i × π/4`**: eight lights, 45 degrees apart, go once round. `cos` and `sin` take radians, hence π/4; light
  0's direction from the middle is (cos 0, sin 0) = (1, 0), straight right.
- **`d_i · d_i`** needs no square root: the falloff wants the square anyway.
- **`e^(-120 × d_i · d_i)`** is 1 at the light's centre and falls smoothly on every side, a Gaussian. 120 sets its
  width: at a distance of 0.1 the term is `e^-1.2`, about 0.30; at 0.2, `e^-4.8`, under 0.01. The middle of the
  picture is 0.35 from every centre, where each term is `e^-14.7`, far below one level of 255: dark.
- **`+`** between the terms, not "the brightest of them": between two lights both shine on the pixel, so both add.

And how the sum is kept: one running sum (Step 1). The checks read the shader you wrote, so they fail an array.

## Step 8 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.7475 0.001
**Where light 1 is.** What is the x of light 1's centre, as a fraction of the picture? Give four decimals.
@hint
`a_1 = π/4`, 45 degrees. The centre's x is `0.5 + 0.35 × cos a_1`, and `cos 45°` is `√2 / 2`.
@worked
`0.5 + 0.35 × 0.7071 = 0.5 + 0.2475 = 0.7475`, and its y is the same, since `sin 45°` is `cos 45°`. In the 200-pixel
picture that is 149.5, the centre of pixel 149: the check "The second light, 45 degrees round, is there too" reads
pixel (149, 149). With 45 given to `cos` as radians, `cos 45` is 0.5253 and the x would be 0.6839: measured, a shader
that does that fails five of the eight checks.
@end

@question 0.301 0.005
**A tenth of the picture away.** A pixel 0.1 from a light's centre: what is that light's term, `e^(-120 × d · d)`?
Give three decimals.
@hint
Square the distance first: `d · d` is the squared length. Then multiply by -120 and take `e` to that power.
@worked
`d · d = 0.1 × 0.1 = 0.01`, `-120 × 0.01 = -1.2`, and `e^-1.2 = 0.301`: under a third of the centre's brightness, a
tenth of the picture away. With the distance not squared, `e^(-120 × 0.1) = e^-12`, 0.000006: each light would be a
sharp point. Measured, a shader with the distance in place of its square fails three checks: at light 0's check
pixel, 0.0035 from the centre, it gives rgb(167, 133, 83) instead of rgb(255, 204, 127).
@end

@question 59 1
**Between two lights.** Pixel (159, 124) is at `uv = (0.7975, 0.6225)`. Its squared distance is 0.017763 to light
0, at (0.85, 0.5), and 0.018123 to light 1, at (0.7475, 0.7475); every other light is far. What red does the picture
store there, from 0 to 255?
@hint
One term for each of the two lights, `e^(-120 × d · d)`; add them, times 1.0 for red, times 255.
@worked
`e^(-120 × 0.017763) = e^-2.132 = 0.1187` and `e^(-120 × 0.018123) = e^-2.175 = 0.1136`, which add to 0.2323; red is
`0.2323 × 255 = 59.2`, stored as 59. Green and blue are 0.8 and 0.5 of that: 47 and 30. That is the check "Between two
lights, both add", rgb(59, 47, 30) within 6.
@end

@question 30 0.5
**The brighter of the two.** The same pixel, with each light's term kept only when it is brighter than what is there
already, a `max`, instead of added. What red is stored?
@hint
Only the larger of the two terms is left.
@worked
The larger is light 0's, 0.119: `0.119 × 255 = 30.3`, stored as 30. Half the 59 the check expects, and outside its 6
levels, so the check fails; measured, a shader with `max` gives rgb(30, 24, 15) there and passes the other seven. At
a light's centre the two cannot be told apart, because there one term is nearly everything: only a pixel between two
lights tells adding from keeping the brighter.
@end

@question 255 0.5
**Light 0 twice.** A loop that runs while `i <= 8` makes a ninth light, `i = 8`, at 8 × 45 = 360 degrees: light 0
again. What green does pixel (169, 100), the pixel at light 0's centre to within half a pixel, store then?
@hint
At its own centre light 0's term is 0.999, so the sum there is about 2 instead of about 1. Green is 0.8 of the sum,
times 255. The picture stores levels from 0 to 255.
@worked
`2 × 0.999 × 0.8 × 255 = 407.6`, more than the picture can hold, so it stores 255. Red, about 509, is past 255 too, and
blue, about 254.7, rounds to 255. Measured, the pixel is white, rgb(255, 255, 255), where the check "The first light,
at angle 0, is at full brightness" expects rgb(255, 204, 127). Between lights 0 and 1 the second light 0 adds as well: measured,
rgb(89, 72, 45) at (159, 124).
@end

@question 5 0.5
**A register count, on AMD's MI355X.** A shader's lane uses 82 vector registers. With Step 3's rule (512 per lane on
a SIMD, handed out in groups of 8, at most 8 waves), how many of its waves fit on one SIMD at once?
@hint
Round 82 up to a multiple of 8 first, then divide 512 by that and keep the whole part.
@worked
82 rounds up to 88, and `floor(512 / 88) = floor(5.8) = 5` waves: occupancy 5 of 8. Dividing by 82 without the rounding
gives `floor(6.2) = 6`, a wave too many: the rounding is why AMD's blog says to read the rounded count from the
binary. And down at 80 registers, no rounding needed, `floor(512 / 80) = 6`: two registers fewer, across a step of
Step 4's staircase, buys a whole wave. A running sum in place of eight kept terms is that kind of saving.
@end

## Step 9 · Your shader {think}

@practice
**Draw Step 7's ring of lights, holding one running sum and no array of terms.** The output and the push-constant
block are Lesson 04's (Step 1 there). The block is the small block of numbers `shadertool` hands to each draw. The
shader finds each member by the byte it starts at, not by its name. So it declares every member up to the last one it
reads, in order. The ones after may be left out; this lesson keeps the whole block, so every shader starts from the
same one. Start a file with them:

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

Then write `main` yourself, and run:

```
shadertool.bat --file yours.frag --check shader-specs/lesson13.spec --verbose
```

The checks test the places where this shader goes wrong, at the pixels in Step 6's figure and in the compiled shader:

- **light 0's centre**, to within half a pixel, pixel (169, 100): full brightness. Dark if the position is not a
  fraction of the picture or the loop starts at 1; white if light 0 is counted twice;
- **light 1, 45 degrees round**, pixel (149, 149), and **light 4, opposite light 0**, pixel (29, 100): the angle in
  radians, and the loop going on past the first light;
- **light 7, the last**, pixel (149, 50): all eight passes, not seven;
- **between lights 0 and 1**, pixel (159, 124): both add;
- **the middle**, pixel (100, 100): dark;
- **the compiled shader**: an `Exp`, and no `OpTypeArray`.

**Done when** all eight pass. Step 10 lists every check, with its colours and tolerances. A check that fails prints,
under its FAILED line, what it found, why the check matters and a hint.
@hint
The position first, as a fraction of the picture, both ways at once. Then the sum, a single number, starting at
nothing. Then a loop over the eight lights; in it, the angle, the vector from that light's centre to the pixel, and the
term, added to the sum on the line that makes it. The colour, after the loop. If your sum ever needs a second value
alive to finish, look again: each term is used once, so it can be added at once.
@answer
```
void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;                 // 0 to 1 across the picture, at any size
    float light = 0.0;                                           // the running sum: the one value live through the loop
    for (int i = 0; i < 8; ++i)                                  // lights 0 to 7: eight passes
    {
        float a = 0.7853982 * float(i);                          // 45 degrees per light, in radians
        vec2 d = uv - (vec2(0.5) + 0.35 * vec2(cos(a), sin(a))); // from this light's centre to the pixel
        light += exp(-dot(d, d) * 120.0);                        // added as soon as it is made, then dead
    }
    out_color = vec4(light * vec3(1.0, 0.8, 0.5), 1.0);          // the warm colour, scaled by the sum
}
```

Each line, and why it is written that way:

- **`gl_FragCoord.xy / pc.u_resolution`**: both coordinates in one division, and right at any size.
- **`float light = 0.0` before the loop**: the sum starts at nothing, and it is the only value that lives through the
  loop.
- **`i < 8`, from 0**: eight passes, lights 0 to 7.
- **`0.7853982 * float(i)`**: π/4, 45 degrees in radians. `float(i)` says the conversion is meant; GLSL 4.50 converts
  the `int` by itself, and `0.7853982 * i` compiles and draws exactly the same picture (measured: no pixel differs).
- **`light +=` on the line that makes the term**: the term is dead after that line. One term live at a time, never
  eight.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **the eight terms kept in an array** and added after the loop: the same picture, no pixel differs, and 7 of 8. Only
  the check on the compiled shader, "No array of terms waits to be added", sees it, and it sees only an array
  (Step 10 says what it misses).
- **`max` in place of `+=`**: 7 of 8. Between lights 0 and 1, rgb(30, 24, 15).
- **`=` in place of `+=`**: 4 of 8. Only the last light's term survives the loop, so only light 7 is drawn.
- **a loop to `i <= 8`**: 6 of 8. Light 0 counted twice: white at its centre, rgb(89, 72, 45) between lights 0 and 1.
- **a loop to `i < 7`**: 7 of 8. Light 7 is missing: pixel (149, 50) is black.
- **a loop from `i = 1`**: 6 of 8. Light 0 is missing: its centre is black, and between lights 0 and 1 only light 1
  shines, rgb(29, 23, 14).
- **degrees, `45.0 * float(i)`**: 3 of 8. Light 0 stays where it is, its angle 0 either way, but the other seven land
  elsewhere: light 6, 12 pixels above light 0, makes its centre too bright.
- **the distance, `length(d)`, not its square**: 5 of 8. Sharp points instead of soft spots.
- **no minus in the `exp`**: 2 of 8. The terms grow away from the centres, and the whole picture is white.
- **divided by 256**: 3 of 8. The ring is drawn larger, round pixel (128, 128) instead of the middle, and every light
  check fails.
- **the position not divided at all**: 3 of 8. The position is in pixels: the top left pixel is at (0.5, 0.5), the dark
  middle, and every other is 0.65 or more from the nearest light, where a term is under `e^-50`. Every pixel is black
  (measured).
- **a loop of one pass, `i < 1`**: 4 of 8. Only light 0 is drawn: black at lights 1, 4 and 7, and rgb(30, 24, 15)
  between lights 0 and 1.
- **`200.0` written in for the size**: passes all eight, and no pixel differs, because the checks draw at 200 by 200.
  It puts the ring in the wrong place at any other size, and no check can see it: a spec draws at one size.
@end

# Run the checks

## Step 10 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson13.spec --verbose
```

The last two checks read the compiled SPIR-V, not the picture. There `exp` is an `OpExtInst`, a call into
GLSL.std.450, the set of maths functions every driver has (Lesson 04, Step 5); an array's type is an `OpTypeArray`.

@tests
The first light, at angle 0, is at full brightness | pixel (169, 100) is rgb(255, 204, 127) within 8
The second light, 45 degrees round, is there too | pixel (149, 149) is rgb(255, 204, 128) within 8
The light opposite the first is there | pixel (29, 100) is rgb(255, 204, 127) within 8
The last light, 315 degrees round, is there | pixel (149, 50) is rgb(255, 204, 127) within 8
Between two lights, both add | pixel (159, 124) is rgb(59, 47, 30) within 6; `max` instead of `+=` gives about half
The middle, far from every light, is dark | pixel (100, 100) is rgb(0, 0, 0) within 4
The falloff uses exp | the compiled SPIR-V calls GLSL.std.450's `Exp`
No array of terms waits to be added | the compiled SPIR-V has no `OpTypeArray`

**Done when** all eight pass. The last check sees only an array: eight separate `float`s, or two `vec4`s, hold eight
values just the same and pass all eight (measured: `renders/checks.out`), so the habit is yours to keep, not the
checker's.

@box At work
A shader's register count is a number its compiler reports, and worth reading before timing anything. Two versions of
a shader that should differ in speed can be compared first by their counts: if both land on the same step of Step
4's staircase, occupancy cannot be what separates them. On a GPU the number to compare is the register count, read as
"Where to find a real GPU's register count", under Going deeper, describes; on the course's GPU, the spill count Step 5
made.
@end

# Going deeper

@details How the counts in Step 5 were made
The five shaders, and `ctl32.frag` with 0.3 in place of 0.25, were drawn 64 by 64 with `shadertool --headless`, with
`GALLIVM_DEBUG=asm` set, which makes lavapipe print the machine code it makes, on every run: each shader was drawn
twice, and both runs printed it. {os|Run shadertool from a command prompt: started with no console window, lavapipe
printed nothing at all (the last line of `renders/make.out`).|On Windows, run shadertool from a command prompt: started
there with no console window, lavapipe printed nothing at all. On Linux both runs in the last line of
`renders/make.out` printed the machine code. Mesa keeps compiled shaders on disk there and prints only what it compiles,
so those runs also had `MESA_SHADER_CACHE_DISABLE=true` set.} For each shader, lavapipe prints several functions. The
one named `fs_variant_whole` is the fragment shader for blocks of pixels a triangle covers completely, and the counts
are of its lines. An instruction is counted as a store to the stack when it moves a `%ymm` register to a fixed offset
from `%rsp`. It is counted as inside the loop when it comes after the function's first `jmp` and before the backward
`jmp` that closes the loop. A store before the loop is counted as a constant when the value it stores was read from a
fixed address and copied into every lane. Of the stores before the loop, eight are lavapipe's own, the same in every
shader here. The rest are the shader's constants, put on the stack once because no register is left to keep them in
through the loop. There are 5 for `live4.frag` and 23 for `live32.frag`. For `ctl32`, each store inside the loop is
followed to the first instruction that reads it back. `array.frag` and `accumulate.frag` hold the lines of Step 9's
answer, so they are the maintainer's, not in your copy; their counts are in `renders/make.out`, which is. Comparing
the two, every instruction matched once the long constant addresses (nine digits or more) were left out: they are
where the shader's constants happen to be loaded, and change from run to run. The last run was on 3 December 2026.
@end

@details Where to find a real GPU's register count
For its compute kernels, AMD's blog shows the compiler reporting them (`hipcc -Rpass-analysis=kernel-resource-usage`)
and the compiled code object carrying them (`.vgpr_count`, `.sgpr_count`, `.vgpr_spill_count`). The blog also warns to
use the rounded count from the binary, because of the groups of 8. For graphics shaders, look in the GPU vendor's own
shader tools; none were run for this course, so none are described here.
@end

@details Sources
- AMD ROCm blog, "Occupancy Math on the AMD MI355X GPU (CDNA4): A From-First-Principles Guide":
  https://rocm.blogs.amd.com/software-tools-optimization/occupancy-math-mi355x/README.html
- AMD, "CDNA4 Instruction Set Architecture Reference Guide" (5 August 2025), Section 1.1: a wavefront is "A collection
  of 64 work-items"; Section 3.6.4: "A wave may have up to 512 total VGPRs", "allocated in groups of eight". The guide
  gives no number of waves a SIMD holds. The 8 is the ROCm blog's.
  https://www.amd.com/content/dam/amd/en/documents/instinct-tech-docs/instruction-set-architectures/amd-instinct-cdna4-instruction-set-architecture.pdf
- AMD, "Introducing AMD CDNA Architecture" (2020), the white paper on the MI100:
  https://www.amd.com/content/dam/amd/en/documents/instinct-business-docs/white-papers/amd-cdna-white-paper.pdf
- AMD GPUOpen, "Advanced Shader Programming on GCN" (GDC 2017):
  https://gpuopen.com/download/GDC2017-Advanced-Shader-Programming-On-GCN.pdf
@end

# Where this shows up next

- [Lesson 14](lesson:14) is about finding what limits a shader before changing it.
- [Lesson 19](lesson:19) works with the subgroup directly, sharing values between its lanes.
- [Lesson 20](lesson:20) reads the compiled shader, SPIR-V and the driver's code beneath it, as Step 5 began to.
- [Lesson 57](lesson:57) brings in shared memory for workgroups, one of the other resources Step 3 named that limit
  how many fit at once.
