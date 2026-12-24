lesson: 20
title: Reading shader assembly
emoji: 🔍
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty-five of reading real listings, then six questions and one shader of your own, written two ways.

# Warm-up

One fixit from Lesson 18, about ten minutes. A colleague's split-screen crosshair is right in one viewport and half
missing in the other: before you open a hint, work out by hand where their shader thinks the right viewport starts.

@fixit 18a

# Before you start

@outcome
How to read what a shader became: its SPIR-V, as `spirv-dis` prints it, and the machine code a driver, here the
course's software GPU, made of that. One question followed all the way down: what happens to an `if`. In SPIR-V it is
a branch between blocks; on the course's GPU it is not a jump, and a branch-free rewrite {os|turns out to be the longer of
the two|is never shorter}. Then the same picture written both ways, and the eight checks in `shader-specs/lesson20.spec`
passing, and the two of `shader-specs/lesson20-size.spec`, which draws it at another size.

**Time:** about an hour and a half. Ten minutes of warm-up, forty-five of reading real listings, then six questions
and one shader of your own, written two ways, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two translations {background}

Lesson 02, Step 6 showed that a shader is translated twice before it runs. First `glslang`, the GLSL compiler, turns
your GLSL into SPIR-V: the list of instructions every Vulkan driver reads, the same for every GPU (Lesson 17 read it
word by word). Then the driver turns SPIR-V into its own GPU's instructions, its machine code. It does that when a
pipeline is created: the Vulkan object that holds a draw's shaders and settings, which Lesson 21 builds. Each
translation can be read:

@figure chain

Lesson 14, Step 1's rule was to measure before changing a shader. Reading the listing tells you what to measure:
whether a branch is still a branch, how many instructions an expression became, whether a value you thought was
computed once is computed for every pixel. Lesson 12, Step 5 counted which instructions an `if`, a ternary and `mix`
became. This lesson reads them line by line, then one level further down.

The shaders read here all draw this lesson's picture, the one Step 10 asks you for. They are the maintainer's, not in
your copy:

- `branch.frag` chooses between the two colours with an `if`, as you will write it first.
- `nobranch.frag` chooses with `mix` and `step`, as you will write it in the end. Both are Lesson 04, Step 5's built-in
  functions: `step(edge, x)` is 0 if `x` is below `edge` and 1 otherwise, and `mix(a, b, t)` is `a * (1 - t) + b * t`,
  so `a` where `t` is 0 and `b` where it is 1.
- `ternary.frag` works out each colour first into a variable, then chooses with `?:` (Lesson 12, Step 5 has a
  reminder of the ternary).

## Step 2 · Reading SPIR-V as a program {background}

Lesson 12, Step 5 met `spirv-dis`, a disassembler: it prints SPIR-V as text, one instruction to a line, and with
`--raw-id` it prints every id as a number. Here is the function of `branch.frag`, compiled with `glslangValidator -V
--target-env vulkan1.3`, the command `shadertool` uses (glslang 16.4.0 on the course's machine, as in Lesson 12, Step
5; another version may number things differently):

@terminal renders/make.out 7-43

`branch.frag` starts by dividing `gl_FragCoord.xy` by `pc.u_resolution`. `gl_FragCoord` is the built-in variable that
holds the position of the pixel being coloured, in pixels, measured to the pixel's centre (Lesson 02, Step 3).
`pc.u_resolution` is the picture's size. It arrives in Lesson 04, Step 1's push-constant block: a small block of
numbers `shadertool` hands each draw. The shader finds each member by the byte it starts at, not by its name. So it
declares the members in order, up to the last one it reads, and the ones after may be left out (Lesson 04, Step 1).

Most lines are `%id = Op... operands`. Lesson 17, Step 5 named the `%` number: a result id, the number an instruction
gives what it makes, so that other instructions can refer to it. The first operand after the instruction's name is
the id of the type of what it makes. In this module `%6` is `float`, `%7` is `vec2`, `%35` is `vec3` and `%10` is
`vec4` (the whole module is in `lessons/renders/20/claims.out`). Four habits make it readable:

- **Each id is made once.** `%24 = OpFDiv %7 %14 %23` divides two `vec2`s: it is `gl_FragCoord.xy / pc.u_resolution`.
  `%14` is the coordinate's x and y: `OpVectorShuffle` picks parts 0 and 1 of the loaded `gl_FragCoord`. `%23` is the
  resolution: `OpAccessChain` points at member 3 of the push block, `u_resolution`, and `OpLoad` reads it. To find
  where a value comes from, follow its operands back.
- **Variables are memory.** `%9` and `%37` are `OpVariable ... Function`, a variable of the Function storage class
  (Lesson 17, Step 7): the GLSL locals `uv` and `colour`. Writing one is `OpStore`, reading it `OpLoad`. A driver's
  compiler removes most of these; SPIR-V keeps them as written.
- **Library calls are `OpExtInst`.** `mix`, `step`, `pow`, `normalize` are not SPIR-V instructions. They are calls into
  the `GLSL.std.450` set of maths functions every driver has (Lesson 04, Step 5), imported at the top of the module by
  `OpExtInstImport`. `nobranch.frag` has the import and two calls:

@terminal renders/make.out 45-47

- **An `if` is blocks.** A block is a run of instructions that starts with an `OpLabel` and ends with a jump or a
  return, and the label's id names it. `%32 = OpFOrdLessThan` compares two floats, `uv.x` and 0.5 (Lesson 12, Step 5
  met it), and gives true or false. `OpSelectionMerge %34` names the block where both sides will meet again. Then
  `OpBranchConditional %32 %33 %46` jumps to `%33` if `%32` is true, `%46` if not:

@figure ifblocks

The rest of the listing's instructions do what their names say. `OpVectorTimesScalar` multiplies a vector by a
number. `OpFSub` subtracts floats. `OpBranch` jumps with no condition. `OpCompositeExtract` takes one part out of a
vector, and `OpCompositeConstruct` builds a vector from parts. `OpFunction` and `OpFunctionEnd` frame `main`, and
`OpReturn` leaves it.

## Step 3 · Reading the driver's machine code {background}

The course's GPU, lavapipe, is a Vulkan driver that runs on the CPU, the computer's main processor (Lesson 12, Step 1).
So its machine code is x86, as Lesson 13, Step 5 found: the instructions of the course machine's CPU.
Lesson 13, Step 5 also had it print that code, with the environment variable `GALLIVM_DEBUG` set to `asm`.

Mesa is the open-source collection of drivers lavapipe belongs to. {os|The lavapipe on the course's machine keeps no shader cache: measured, a second run printed `fs_variant_whole` again (`lessons/renders/20/claims.out`, section 3c). `MESA_SHADER_CACHE_DISABLE=true` turns off the cache of a Mesa that keeps one; such a Mesa was not run here, so what it prints for a cached shader was not seen.|Mesa on Linux keeps the shaders it compiled in a cache on disk, and prints only what it compiles: measured, with a fresh cache folder the first run printed `fs_variant_whole` and a second run did not (`lessons/renders/20/claims.linux.out`, section 3c). `MESA_SHADER_CACHE_DISABLE=true` turns the cache off, so every run prints the listing.}

One more variable picks the device. The Vulkan loader is the library that finds the drivers on the machine (Lesson 05,
Step 1). `shadertool` prefers a hardware GPU when there is one, so the commands set `VK_LOADER_DRIVERS_SELECT` to
`*lvp*`, which tells the loader to load lavapipe's driver only. The listing is hundreds of lines, so send it to a file.
At a command prompt, in your course folder:

```
set VK_LOADER_DRIVERS_SELECT=*lvp*
set MESA_SHADER_CACHE_DISABLE=true
set GALLIVM_DEBUG=asm
shadertool.bat --file yours.frag --headless --size 64 64 > asm.txt 2>&1
```

The three `set` lines hold until you close that command prompt, so every `shadertool.bat` run in it prints its
listing. Open a new one for other work. {os|lavapipe prints the listing only when `shadertool` has a console window of its own, as it has when started from a command prompt. |}`> asm.txt` then sends it to the file (Lesson 13's Going deeper).
This works only where lavapipe is the device, as on the course's machine.
A hardware GPU's driver ignores `GALLIVM_DEBUG` and has its own tool for this; none was used here. The machine here has
no GPU, so whether the variable picks lavapipe beside a GPU was not tested. (`--headless` also writes the picture, to
`out.png`.)

The driver wraps the shader in code of its own. A label is a name in the listing, ending in a colon, that marks where a
piece of code starts. The fragment shader for blocks of pixels a triangle covers whole starts at the label
`fs_variant_whole:` (Lesson 13's Going deeper), so search `asm.txt` for that.

Its instructions work on 8 pixels at once. Lesson 12, Step 1 gave the words for this. A lane is one arithmetic unit
running the shader for one pixel, and the lanes that share one instruction are a subgroup. A vector register holds
several numbers side by side and works on all of them with one instruction. A `ymm` register is one of x86's 256-bit
vector registers, so it holds 8 floats, one per lane. llvmpipe is the part of lavapipe that compiles shaders with the
compiler toolkit LLVM. It builds for 256-bit vectors on this machine, which is why the subgroup is 8 lanes wide here.
`vmulps` multiplies 8 pairs of floats, `vaddps` adds them, `vsubps` subtracts.

The listing is in AT&T syntax: the destination is the **last** operand, and the sources come before it in reverse
order. `vsubps %ymm18, %ymm0, %ymm21` means `ymm21 = ymm0 - ymm18`. Constants are loaded into registers before the
shader's own part, so which register holds which constant follows from how each is used.

Machine code belongs to the versions that made it. Every listing in Steps 4 and 5 is from the course's machine;
another version of Mesa or of LLVM may make other instructions of the same shader.

@linux These listings are Windows'
The registers named below are those of one listing, so everyone sees the same one: Mesa 25.2.8's, made on Windows. Mesa
26.3.3 on Linux made the same seven instructions for the `if`, in other registers. For `mix` it did something else: Step
5 shows it.
@end

@details Deeper: what made these listings
The compiler, the disassembler, the device as `shadertool --info` reports it, the driver, and the machine:

@terminal renders/make.out 132-139 linux same
@end

## Step 4 · What became of the if {background}

Where `branch.frag`'s `if` was, the machine code has no jump. The shader's own part, after `uv` is made and before the
colour is stored, is seven instructions. Four of the driver's own lines come first, between `uv` and these seven. They
count the lanes at work and store the alpha, 1.0 (`lessons/renders/20/part.py` leaves them out):

@terminal renders/make.out 60-66 linux same

Read in order, with `ymm17` holding `uv.x`, `ymm18` holding `uv.y`, and `ymm0` holding 1.0. `k1` is a mask register: it
holds one bit per lane. An instruction ending in `{%k1}` is one instruction for all 8 lanes, and it writes its result
only in the lanes whose bit is 1; the lanes whose bit is 0 keep their old value.

| Instruction | What it does | In the shader |
|---|---|---|
| `vsubps %ymm18, %ymm0, %ymm21` | `ymm21 = 1.0 - uv.y`, in all 8 lanes | `1.0 - uv.y`, and the right side's blue, 1.0 times it |
| `vcmpltps %ymm1, %ymm17, %k1` | compares 8 values of `uv.x` with 0.5, one bit per lane into `k1` | `uv.x < 0.5` |
| `vmulps %ymm4, %ymm21, %ymm20` | green: 0.4 times `1.0 - uv.y` | the right side's green |
| `vmulps %ymm2, %ymm21, %ymm19` | red: 0.1 times `1.0 - uv.y` | the right side's red |
| `vmulps %ymm2, %ymm18, %ymm21 {%k1}` | blue: 0.1 times `uv.y` | the left side's blue |
| `vmulps %ymm16, %ymm18, %ymm20 {%k1}` | green: 0.3 times `uv.y` | the left side's green |
| `vmovaps %ymm18, %ymm19 {%k1}` | red becomes `uv.y` | the left side's red, 1.0 times `uv.y` |

So the `else` side is worked out for all 8 lanes, and the `if` side's three results are written over it:

@figure lanes

This is called predication. It means the seven instructions cost the same whether a subgroup's lanes agree or not. In
this lesson's picture they always agree. That was measured at the checks' size with two votes from Lesson 19, Step 2's
table. `subgroupAll(b)` is true when `b` is true in every active lane of the subgroup, and `subgroupAny(b)` when it is
true in any. A subgroup agrees when all its lanes, or none, are left of the middle:

@terminal renders/make.out 130-130

So every group pays for both sides, though none of them needs both.

@details Deeper: on a CPU without mask registers
The mask registers, and masking a `ymm` register with them, belong to AVX-512, a set of x86 instructions. This CPU has
its F and VL parts, which these use, and its DQ part, which has `kortestb` (below; the DQ line is in
`lessons/renders/20/claims.out`, section 3b):

@terminal renders/make.out 86-87

No CPU without them was run. lavapipe was told the CPU has AVX but not AVX-512 (the environment variable
`GALLIUM_OVERRIDE_CPU_CAPS=avx`). Then it chose another way. It compiles `branch.frag` to nine instructions, and still
no jump:

@terminal renders/make.out 89-99 linux same

There `vcmpltps` writes its answer into an ordinary register: all ones in a lane where `uv.x < 0.5`, all zeros in the
rest. Each `vblendvps` takes, lane by lane, one of two values by that register: the left side's where it is all ones,
the right side's where it is zeros. Both sides are worked out in full, and three blends choose.
@end

For `branch.frag`'s few multiplies lavapipe used masks. For Lesson 12's `coherent.frag`, whose two sides are each a
loop of 200 steps, it jumps. `kortestb` tests a mask register, and `je` jumps when no bit is set:

@terminal renders/make.out 101-102 linux same

The first pair follows the compare for the `if` side, `gl_FragCoord.x < 512.0`: when no lane of the group takes that
side, it jumps past the side's loop. The second follows `vcmpnltps`, "not less than": the lanes taking the `else` side.
When none does, it jumps past that side to the stores. So a group whose lanes all want one side skips the other. By
this reading, that jump is why the coherent `if` of Lesson 12, Step 3 took about half the checkerboard's time; no run
removed the jump to show it.

Where the line between masks and a jump lies was not found. Two more shaders were read
(`lessons/renders/20/claims.out`, section 3b): sides of 12 `fract(sin(...))` steps written out with no loop, and sides
that are a loop of only 2 steps. lavapipe jumps for both. A hardware GPU's compiler makes this choice too, its own way;
none was measured here.

@details Deeper: where the two jumps land
The first jumps forward, over the `if` side's loop, to the `vxorps` the listing names: the instruction just before the
second compare. The second jumps backward, to the `vmovmskps` the listing names, which is followed by two
instructions, then the four stores of this group of eight pixels' colours. It is backward only because the compiler
placed those stores earlier in the code; it is not a loop of the shader's (measured: `lessons/renders/20/claims.out`,
section 3).
@end

## Step 5 · Counting both ways {background}

Step 1's three shaders, and two more ways to choose: a ternary over the two expressions themselves
(`inline_ternary.frag`) and a `switch` (`switch.frag`). First the SPIR-V:

@terminal renders/make.out 1-5

Of the first three, only the `if` has a branch. The ternary is one `OpSelect`, and `mix` and `step` are two `OpExtInst`
calls. Lesson 12, Step 5 taught both of the other instructions. `OpSelect` picks one of two values that both exist
already, per lane. `OpSwitch` is the jump a `switch` makes, to one of several blocks, after an `OpSelectionMerge`.
Its Deeper box also found that a ternary with work on a side becomes a branch, as the `if` does, because GLSL works
out only the side a `?:` chooses. Between two values already worked out there is nothing to skip, and it chooses with
`OpSelect`.

Then the machine code, counted. The shader's own part is 7 instructions for the `if` and for the ternary, the same
seven in the same order, and 17 for `mix`:

@terminal renders/make.out 56-58 linux same

@terminal renders/make.out 85-85 linux same

The listing for `mix`:

@terminal renders/make.out 68-84 linux same

Here the registers hold other constants than in Step 4: `ymm2` holds 0.3, `ymm3` 0.1 and `ymm16` 0.4, again found from
how each is used. The compiler has interleaved the parts, so they are grouped here by what they do, not by place:

| Instructions | What they do |
|---|---|
| five: `vsubps %ymm18, %ymm0, %ymm21` and the four `vmulps` of `ymm18` or `ymm21` by a constant | `1.0 - uv.y`, the left side's green and blue (its red is `uv.y` itself), and the right side's red and green (its blue is `1.0 - uv.y` itself) |
| `vcmpltps`, `vmovaps ... {%k1} {z}`, `vsubps %ymm17, %ymm0, %ymm24` | `step`: the compare, then 1.0 in the lanes where `uv.x < 0.5` and 0 in the rest (`{z}` zeroes the lanes whose bit is 0), which is `1 - t`, in `ymm17` (written over `uv.x`, which the compare no longer needs); then `t = 1.0 - (1 - t)`, in `ymm24` |
| nine: the six `vmulps` by `ymm17` or `ymm24`, and the three `vaddps` | `mix`, per channel: `left * (1 - t) + right * t`, two multiplies and an add, for red, green and blue |

Both compare once. The `if` then needs Step 4's three for the `else` side and three masked ones: 1 + 3 + 3 = 7. `mix`
works out what both sides need (five), makes `t` and `1 - t` (two), and blends (nine): 5 + 1 + 2 + 9 = 17.

"Branch-free is faster" is a rule about divergence (Lesson 02, Step 5): where the lanes of a subgroup disagree and the
branch is a jump, the group runs both sides one after the other. Here the `if` did not jump, so removing it only added
arithmetic.

@linux Mesa 26.3.3, on Linux
The newer driver counts seven for all three:

@terminal renders/make.linux.out 56-58

The seven for `mix` are the `if`'s seven, under the same mask: no `step` value and no blend are left. The driver has turned
the blend back into a choice. So here the rewrite neither helped nor cost anything, and the reason to write `mix` is not
speed.
@end

@details Deeper: the whole function, counted
The whole `fs_variant_whole` function is mostly the driver's code around the shader's own part. It is 142
instructions in all, the `if`'s 7 among them. In each count, eight of the `vmulps` lie outside the shader's own part:

@terminal renders/make.out 53-55 linux same
@end

## Step 6 · What a listing can and cannot tell you {background}

A count of instructions is not a time. Lesson 14 measured times, and on a hardware GPU what costs most is often a
memory read or a long wait, which a count does not show. What a listing settles is what happened: whether the branch
became a jump, how an expression was built, whether a value was computed once or for every pixel. The two code checks
in this lesson are about the SPIR-V, because one version of glslang is expected to make the same SPIR-V on every
machine (one machine was used here). The machine code is this machine's, and the numbers above were read from it,
once.

# Part 2 · Where the code goes

## Step 7 · The task {background}

**Draw two colours, split down the middle of the picture: first with an `if`, then the same picture with no branch.**
`uv` is the pixel's centre over the picture's size, 0 to 1 across and down. Left of the middle, the colour is the warm
(1.0, 0.3, 0.1), scaled by how far down the pixel is. From the middle on, it is the cool (0.1, 0.4, 1.0), scaled by
how far up it is.

The picture's size arrives as `u_resolution` in the push-constant block (Step 2), which Step 10 gives. Run your
shader with both specs:

```
shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose
```

To read your own SPIR-V as in Step 2: `glslangValidator -V --target-env vulkan1.3 yours.frag -o yours.spv`, then
`spirv-dis --raw-id yours.spv`. Both tools come with the Vulkan SDK.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the picture and its translations whole, asks you to work them with
numbers first, then asks for the shader, twice, and the checks say whether the second does what the task says. A hint
and the answer wait behind each question and the task.

## Step 8 · The picture and its translations, whole {background}

Steps 2 to 5 each read one piece. Put together, the picture is, for every pixel:

```
uv      the pixel's centre over the picture's size (W, H)     0 to 1 across (uv.x) and down (uv.y)
left    the warm colour (1.0, 0.3, 0.1), times how far down   brighter downwards
right   the cool colour (0.1, 0.4, 1.0), times how far up     brighter upwards
t       0 left of the middle, 1 from the middle on            the if's condition, as a number
colour  left × (1 − t) + right × t                           left where t is 0, right where t is 1
```

`W` and `H` are `pc.u_resolution`, `t` is what `step` makes and `colour` what `mix` makes (Step 1). With the checks'
numbers:

| Symbol | In the checks |
|---|---|
| `W`, `H` | 320 by 200 |
| `uv` | (0.4984, 0.5025) at pixel (159, 100) |
| `t` | 0 up to pixel 159, 1 from pixel 160 |

Each part, and what it does to the picture:

- **How far down on the left, how far up on the right.** The two halves grow brighter in opposite directions, so a
  mistake that swaps the two factors, or the two colours, shows.
- **`t`, from `step`.** The edge comes first and the value tested second. With its two arguments the other way round,
  `t` is 1 on the left and 0 on the right, and the halves trade colours.
- **The blend, from `mix`.** With `t` only ever 0 or 1 it picks one colour. A `t` that runs between 0 and 1 near the
  split, as `smoothstep` (Lesson 04, Step 3) would give, blends the two colours there.
- **Both colours worked out.** With no branch nothing is skipped: every pixel works out both, and the choice is
  arithmetic. On the course's GPU that is the longer program (Step 5); the point is reading what each became.
- **The size from `pc.u_resolution`, not numbers.** A size written in as numbers draws the right picture at that one
  size only; at any other, the split moves.

Written the same way as `branch.frag`, your first shader's SPIR-V matches Step 2's listing, ids and all (measured with
glslang 16.4.0 and the declarations Step 10 gives). Written another way, the ids differ, because the compiler numbers
things in the order it meets them (Going deeper).

## Step 9 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint. The picture is the checks': 320 by 200.

@question 128 0.5
**The last pixel on the left.** Pixel (159, 100) has its centre at (159.5, 100.5), so `uv` is (0.4984, 0.5025). What
red does it store, from 0 to 255?
@hint
Which half is it in? `uv.x` is just under 0.5. That half's red is 1.0 times `uv.y`.
@worked
`1.0 × 0.5025 × 255 = 128.1`, stored as 128: the check "The last pixel on the left is still warm", rgb(128, 38, 13).
The right half's red there would be `0.1 × (1 − 0.5025) × 255 = 12.7`, stored as 13: what a split one pixel early
gives. A soft split, `smoothstep(0.49, 0.51, uv.x)`, blends the two here (its `t` is 0.38), and the measured red is 84.
@end

@question 63 0.5
**The right half, low down.** Pixel (240, 150): `uv.y` is 150.5 / 200. What blue does it store?
@hint
The right half's blue is 1.0 times `1 − uv.y`.
@worked
`1 − 0.7525 = 0.2475`, and `0.2475 × 255 = 63.1`, stored as 63: the check "And darker lower down", rgb(6, 25, 63).
With the two factors swapped, `uv.y` on the right, it is `0.7525 × 255 = 191.9`, stored as 192: the right half
brightest at the bottom.
@end

@question 1 0.1
**`step` with its arguments swapped.** Step 1 gave `step(edge, x)`. At pixel (80, 50),
`uv.x` is 0.2516. What is `step(uv.x, 0.5)`?
@hint
Here the edge is `uv.x`, 0.2516, and the value tested is 0.5. Is 0.5 less than 0.2516?
@worked
It is not, so 1, and `mix` takes the right half's colour on the left. Measured, that shader stores rgb(19, 76, 191) at
(80, 50), where the check wants rgb(64, 19, 6); all six pixel checks fail, 2 of 8 pass. `step(0.5, uv.x)` is 0 there,
as the left half needs.
@end

@question 46 0.1
**Reading the branch.** Step 2's listing has `OpBranchConditional %32 %33 %46`. When the comparison `%32` is false,
the block of which id runs next?
@hint
The operands are the condition, then the block for true, then the block for false.
@worked
`%46`: the block that starts `%46 = OpLabel`, which works out `1.0 − uv.y` and the right colour, the `else` side.
`%33` is the `if` side, and `%34`, which `OpSelectionMerge` names, is where both sides meet again. Answering 34 is the
merge, not the `else`.
@end

@question 1 0.01
**A constant, from how it is used.** In the `else` block, `%51 = OpFSub %6 %38 %50`, and `%50` is `uv.y`, loaded. What
number is `%38`?
@hint
The `else` side works out `1.0 − uv.y`. And `%38` is used once more in the function: as the fourth part of the
`OpCompositeConstruct` that makes the output.
@worked
1.0: `%51 = %38 − %50` is `1.0 − uv.y`, and the same `%38` is the alpha in `vec4(colour, 1.0)`. The module makes each
constant once and uses it by its id wherever it is needed; the full listing has `%38 = OpConstant %6 1`, and `%38` is
also the 1.0 inside both colours' constants (`lessons/renders/20/claims.out`, section 1). Following a value back by
its id is Step 2's first habit.
@end

@question 100 0.5
**Lanes that disagree.** At the checks' 320 by 200, the split lies between pixels 159 and 160, and no subgroup has
lanes on both sides (Step 4's votes counted 0 pixels). Drawn at 322 by 200, the last pixel on the left is 160. On the
course's GPU most subgroups are 4 pixels across, from a column that is a multiple of 4, and 2 down (Lesson 19, Step
3). How many subgroups now have lanes on both sides?
@hint
Which block of 4 columns holds pixel 160, and what is on each side of it? Then count how many blocks fit down 200 rows.
@worked
Columns 160 to 163 make one block: 160 on the left, 161 to 163 on the right. One block across, and `200 / 2 = 100`
down: 100 subgroups, 800 pixels. Measured with Step 4's votes at 322 by 200: 800 pixels, all in columns 160 to 163; at
321, 0 again, because the split falls between 159 and 160. On the course's GPU those 100 cost nothing extra: the
`if`'s seven instructions run under a mask either way (Step 4). On a GPU where the `if` became a jump, they are the
subgroups that would run both sides.
@end

## Step 10 · Your shader {think}

Where the checks look, drawn to scale over the picture they expect:

@figure checks

@practice
**Draw two colours, split down the middle: first with an `if`, then the same picture with no branch.**
`uv` is `gl_FragCoord.xy` over `pc.u_resolution`. Where `uv.x < 0.5`, the colour is (1.0, 0.3, 0.1) times `uv.y`;
elsewhere, (0.1, 0.4, 1.0) times `1 − uv.y`. Alpha 1. The output and the push-constant block are given; start a file
with them:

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

1. **With an `if`.** Write `main` with an `if` and an `else`. Compile it and read its SPIR-V with Step 7's two
   commands: find the `OpSelectionMerge` and the `OpBranchConditional`, and which block each side is. Then run the
   checks: six of eight should pass, and the two on the SPIR-V fail.
2. **With no branch.** Replace that `main` with one that works out both colours and chooses with `mix` and `step`, so
   that your listing has `OpExtInst` lines to find. No `if`, no `switch`, and no `?:` over two expressions. Read its
   SPIR-V again: no merge, no branch, and two `OpExtInst` lines, `Step` and `FMix`.

Run both specs, with Step 7's two check commands. The picture the checks expect, from either shader:

@image 20-step-10.png The checks' picture, 320 by 200: the left half warm and brighter downwards, the right half cool and brighter upwards, split sharply at the middle.

The checks test the cases where this goes wrong, each at one pixel or in the compiled shader:

- **the two pixels beside the split**, 159 and 160 on row 100: one colour or the other, with no blend;
- **each half, a quarter and three quarters down**: (80, 50) and (80, 150) on the left, (240, 50) and (240, 150) on
  the right. They say which way each half grows brighter, and that each has its own colour;
- **the SPIR-V**: no `OpBranchConditional`, and no `OpSelectionMerge`;
- **another size**, in `lesson20-size.spec`: the picture at 400 by 200, where the split is between pixels 199 and 200.

**Done when** all eight of `lesson20.spec` and both of `lesson20-size.spec` pass with your second shader, and you have
found, in your own SPIR-V, the first shader's merge and branch and the second's two `OpExtInst` lines. Step 11 lists
every check and what it measures.
@hint
The first shader is the task said as code: one condition, two assignments to one colour. For the second, give each
colour a name of its own, then turn the condition into a number, 0 on the left and 1 on the right, and let `mix` use
that number to pick. Mind the order of `step`'s two arguments: the edge comes first. If a check fails, its hint names
the piece to look at.
@answer
The first, with an `if` (the maintainer's measured `branch.frag`, not in your copy):

```
#version 450
// Lesson 20, Step 10, the first shader: two colours, chosen with an if.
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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    vec3 colour;
    if (uv.x < 0.5)
        colour = vec3(1.0, 0.3, 0.1) * uv.y;            // the left half: warm, brighter downwards
    else
        colour = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y);    // the right half: cool, brighter upwards
    out_color = vec4(colour, 1.0);
}
```

The second, with no branch:

```
#version 450
// Lesson 20, Step 10: the same picture, with no branch: both colours, then mix.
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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    vec3 left  = vec3(1.0, 0.3, 0.1) * uv.y;
    vec3 right = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y);
    out_color = vec4(mix(left, right, step(0.5, uv.x)), 1.0);
}
```

Both work out `uv` first, and both draw the same picture: measured, no pixel of the two differs. The mistakes the
checks were measured against, each made in the second shader alone (the maintainer's `turn/variants.py` and
`turn/variants.out`, not in your copy):

Each count is "`lesson20.spec`, then `lesson20-size.spec`".

- **the choice left as an `if`**, assigning `left` or `right`: 6 of 8, then 2 of 2. Every pixel is right; "No branch
  in the SPIR-V" and "No merge either" fail. `branch.frag`, the first shader above, gives the same counts.
- **a ternary over the two expressions**, with no `left` and `right` variables: 6 of 8, then 2 of 2, the same two,
  because it is compiled to a branch (Step 5).
- **a `switch`** on `int(uv.x * 2.0)`: 7 of 8, then 2 of 2. It has no `OpBranchConditional`, so the first code check
  passes, and its `OpSelectionMerge` fails the second.
- **`step`'s arguments swapped**, `step(uv.x, 0.5)`: 2 of 8, then 0 of 2. The halves trade colours: (80, 50) is
  rgb(19, 76, 191).
- **`mix`'s colours swapped**, `mix(right, left, ...)`: 2 of 8, then 0 of 2, the same picture as the swapped `step`.
  Measured, no pixel of the two differs.
- **the two factors swapped**, `1 − uv.y` on the left and `uv.y` on the right: 4 of 8, then 2 of 2. (80, 50) is
  rgb(191, 57, 19), brightest at the top. The pixels beside the split still pass, because there `uv.y` is 0.5025 and
  `1 − uv.y` 0.4975: one level apart, inside the tolerance of 3.
- **a soft split**, `smoothstep(0.49, 0.51, uv.x)`: 6 of 8, then 0 of 2. Only the pixels beside the split fail:
  (159, 100) is rgb(84, 43, 57), a blend.
- **`mix` by `uv.x` itself**, no `step`: 2 of 8, then 0 of 2, a gradient across the whole picture.
- **`step` on `uv.y`**, the split across instead of down: 5 of 8, then 1 of 2.
- **the size written in**, `gl_FragCoord.xy / vec2(320.0, 200.0)`: 8 of 8, then 1 of 2. At 320 by 200 the numbers are
  right; at 400 by 200 they put pixel 199 at `uv.x` 0.623, so it comes out cool, measured rgb(13, 51, 127), where the
  check wants warm.
- **a ternary between `left` and `right`**, `uv.x < 0.5 ? left : right`: 8 of 8, then 2 of 2. That one is not a
  mistake, since it is one `OpSelect`, no branch. The task asks for `mix` and `step` so that your listing has
  `OpExtInst` lines to read.
@end

# Run the checks

## Step 11 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose
```

@tests
The left half is warm, and dark near the top | pixel (80, 50) is rgb(64, 19, 6) within 3
And brighter lower down | pixel (80, 150) is rgb(192, 58, 19) within 3
The right half is cool, and bright near the top | pixel (240, 50) is rgb(19, 76, 191) within 3
And darker lower down | pixel (240, 150) is rgb(6, 25, 63) within 3
The last pixel on the left is still warm | pixel (159, 100) is rgb(128, 38, 13) within 3
The first pixel on the right is already cool | pixel (160, 100) is rgb(13, 51, 127) within 3
No branch in the SPIR-V | no `OpBranchConditional`
No merge either | no `OpSelectionMerge`

Then the same picture at another size:

```
shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose
```

| Check in `lesson20-size.spec` | What it proves |
|---|---|
| At 400 by 200, the last pixel on the left is still warm | pixel (199, 100), at `uv.x` 0.499, is rgb(128, 38, 13) within 3; a size written in as 320 by 200 makes it cool |
| And the first on the right is already cool | pixel (200, 100), at `uv.x` 0.501, is rgb(13, 51, 127) within 3 |

Only `lesson20.spec` records its result on the course's progress page; `lesson20-size.spec` prints the same heading, "Lesson 20", and records nothing, so a pass
at the other size never hides a failure at the first.

@box At work
Reading the listing is how a performance question turns into a fact. "Is this branch divergent?" becomes "did it
become a jump?", and "is the compiler hoisting this?" becomes "where is the instruction?". Driver teams read these
listings for a living, and a bug report that quotes the SPIR-V and the machine code, with the line where they part
ways, is the kind that gets fixed. The habits are the same at every level: follow a value back through its operands,
count what you expected against what is there, and believe the listing over the source.
@end

# Going deeper

@details Why the ids in your listing differ from these
glslang numbers ids in the order it creates them, so the same shader always gets the same ids from the same compiler,
but a different version, or a different order of declarations, may renumber them. `spirv-dis` without `--raw-id` names
ids after the module's OpNames (`%uv`, `%colour`), and gives types and constants made-up names of its own, which is
easier to read and harder to compare with Lesson 17's numbers:

@terminal renders/make.out 49-51

Neither changes what the shader does.
@end

# Where this shows up next

- [Lesson 21](lesson:21) builds the framework's graphics pipelines, where SPIR-V becomes machine code for real.
- [Lesson 62](lesson:62) and the lessons after it come back to subgroups, where one subgroup operation does the work
  of Lesson 58's loop of barriers.
