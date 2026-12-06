lesson: 62
title: Subgroups as a technique
emoji: 🌊
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each run.

# Warm-up

One fixit from Lesson 61, about ten minutes. A colleague's pass draws the right picture and the validation layer
objects anyway: before you open a hint, say which format their secondaries are told, and which the pass draws into.

@fixit 61a

# Before you start

@outcome
Lesson 58's picture again, a group's sum and its running totals, done the way real code does them: each subgroup's part
in one operation, `subgroupAdd` or `subgroupInclusiveAdd`, and only the subgroups' totals through shared memory, with
one [[barrier]] instead of twenty. And the two things about subgroups that a shader must not take for granted: how many
invocations one holds, and which ones. Measured first, on the course's GPU: its subgroups, which invocations each one
holds, the sum and the running totals done this way, and each likely mistake.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A subgroup {background}

A GPU runs a workgroup's invocations in subgroups: a few at a time, side by side, on one unit of the hardware (Lesson
19 met them, and Lesson 57 saw the course's GPU run a group as subgroups of 8). Within a subgroup an invocation can read
the others' values directly, without shared memory and without a [[barrier]]: a subgroup operation. Measured (the
maintainer's measurement, `renders/measure62.cpp`, run by `renders/make.sh`, which printed `renders/make.out`):

@terminal renders/make.out 1-4

Subgroups of 8 here, and only 8: the smallest and largest sizes the device allows are both 8. Vulkan allows any power
of two up to 128: "The maximum number of invocations that an implementation can support per subgroup is 128" (the
1.3.275 specification, at `SubgroupSize`). Other GPUs have other sizes, and some can be asked for one of several; Faith
Ekstrand's article "Does subgroup/wave size matter?" (2020) gives 8, 16 or 32 on Intel, 32 or 64 on AMD, and 32 on
NVIDIA. None of those GPUs was here to measure. Arithmetic is among the operations for compute shaders here; it is
optional, and a device that lacks it reports so in these same properties.

@figure subgroups

## Step 2 · Which invocations a subgroup holds {background}

Lesson 58's values are numbered by their place in the group, and a running total needs the places in order. The
obvious place is `gl_LocalInvocationID.x`, but Vulkan does not promise that a subgroup holds consecutive ones: "There
is no direct relationship between SubgroupLocalInvocationId and LocalInvocationId or LocalInvocationIndex". What it
does promise, when the subgroups are full, is that an application can compute its own index: "index =
SubgroupLocalInvocationId + SubgroupId × SubgroupSize" (both from the 1.3.275 specification, at
`SubgroupLocalInvocationId`). Full subgroups hold when the shader's SPIR-V is version 1.6 or later (or the pipeline
asks for them) and the group's x size is a multiple of the subgroup size. The fourth line of Step 1's output: here the
two agree for all 64 invocations; and both shaders of these lessons compile to SPIR-V 1.6, as `RunApps` compiles them,
for Vulkan 1.3:

@terminal renders/make.out 19-20

So the app numbers each value by that formula, in GLSL's names: the subgroup's index, `gl_SubgroupID`, times the
subgroup's size, `gl_SubgroupSize`, plus the invocation's index in its subgroup, `gl_SubgroupInvocationID`. That is the
place Vulkan promises, on a GPU where the local index happens to agree and on one where it does not. A group of 64 is a multiple of
every subgroup size up to 64. Vulkan allows 128 too (Step 1): on a GPU of 128-wide subgroups a group of 64 would not have
full subgroups, and the index would be, in the specification's word, "unreliable".

## Step 3 · A subgroup's sum in one operation {background}

`subgroupAdd(v)` gives every invocation of a subgroup the sum of the subgroup's values; it compiles to one SPIR-V
instruction, `OpGroupNonUniformIAdd` (the second line of Step 2's output: twice in this lesson's shader, for the sum
and the running total). One
subgroup is not the group, though:

@terminal renders/make.out 5-8

`subgroupAdd` alone gave 15: one subgroup of 8 values, 1, 2, 3, 1, 2, 3, 1, 2. The group's sum takes a second level:
one invocation of each subgroup, `subgroupElect()`, writes its subgroup's sum into shared memory, and after one [[barrier]]
the group's sum is the sum of all `gl_NumSubgroups` of them. Counted as if the subgroups were 32 wide, 64 / 32 = 2, it
is 31: two subgroups' worth, on this GPU, and right on a GPU of 32-wide ones. `gl_NumSubgroups` is the number, on every
GPU.

And a subgroup operation works on the invocations that reach it. Called inside `if (subgroupElect())`, where only the
elected invocation is:

@terminal renders/make.out 17-17

16 for group 0 is one value of each subgroup, 1 + 3 + 2 + 1 + 3 + 2 + 1 + 3: each subgroup's "sum" was its elected
invocation's value alone. The sum is taken where every invocation of the subgroup is, before the `if`.

`subgroupElect` needs no extension of its own: it belongs to `GL_KHR_shader_subgroup_basic` (Lesson 19's table), and
`GL_KHR_shader_subgroup_arithmetic` turns that on. This lesson's shader names only the arithmetic one, and compiles to
both, with `OpGroupNonUniformElect` among its instructions:

@terminal renders/make.out 21-23

@figure two_levels

## Step 4 · Running totals {background}

`subgroupInclusiveAdd(v)` gives each invocation the sum of its own value and those of the invocations before it in its
subgroup, by place: Lesson 58's prefix sum, a subgroup at a time. The running total of the group adds, for each
invocation, the totals of the subgroups before its own, from the same shared array:

@terminal renders/make.out 9-11

Alone, it restarts in every subgroup: 224 of 256 wrong, all but each group's first 8. With the subgroups before it
added, none. With each value at its local index instead, none either, here: the two agree on this GPU (Step 2), which
is exactly what makes that mistake invisible on it.

## Step 5 · One barrier {background}

The second level reads totals that other subgroups wrote, so it needs a [[barrier]] between, as Lesson 57's tile did. Without
it, measured in the same device as the rest:

@terminal renders/make.out 12-16

Groups 1, 2 and 3 got 129, 127 and 128 for 128, 129 and 127; group 0 got 127, which is right. The four lines under it
are what each group's place-0 invocation read, `totals[0]` to `totals[7]`, the same in all three runs of the
measurement. Only `totals[0]` is the group's own: 15, 17, 16 and 15, its first subgroup's sum, which the place-0
invocation's own subgroup had written. Totals 1 to 7 are the ones the group that ran before it left behind: group 1's 129
is 17 + 112, group 0's seven; group 2's 127 is 16 + 111, group 1's; group 3's 128 is 15 + 113, group 2's. Group 0's
seven, 112, match what the measurement's previous dispatch left, whose groups 0 and 3 had these same totals (Lesson
57, Step 5 measured shared memory keeping what an earlier run wrote): its 127 is right by luck. What fits is that here the first
subgroup ran to its end, read included, before the others wrote their totals. Without the [[barrier]], nothing says
the totals a group reads are its own yet. With the [[barrier]], every subgroup's total is in place before any is read,
and that is the only [[barrier]] the shader needs:

@figure barriers

## Step 6 · What the app draws {background}

The same picture as Lesson 58, and the same checks, with two method checks of its own: the shader uses
`OpGroupNonUniformIAdd`, and it has a [[barrier]]. The finished app changed one way at a time, through `RunApps` with the
reference engine (the maintainer's measurement, `renders/variants.py`, which needs the maintainer's files to run; all
it said is in `renders/variants.out`):

| The change | Where `RunApps` stops | The checks that fail, at pixel (x, y) |
|---|---|---|
| none | passes, 8 of 8 | |
| one subgroup's sum taken for the group's | stage 5, 5 of 8 | (0, 0) 15, (1, 0) 17, (3, 0) 15 |
| the subgroups counted as if 32 wide | stage 5, 5 of 8 | (0, 0) 31, (1, 0) 32, (3, 0) 31 |
| the size written in as 8, in the place and the count | passes, 8 of 8 | none: right on a GPU of 8 only |
| no [[barrier]] | stage 3 | "The subgroups' totals are shared with a [[barrier]]" |
| the place from `gl_LocalInvocationID` | passes, 8 of 8 | none: Step 2, on this GPU |
| the running totals without the subgroups before | stage 5, 7 of 8 | (63, 1) 16 for 127 |
| every invocation writes its subgroup's total | passes, 8 of 8 | none: a data race (below) that this GPU happens to run right |
| the [[barrier]] inside the `if (subgroupElect())` | passes, 8 of 8 | none: undefined behaviour (below); this GPU's [[barrier]] still made every subgroup wait |
| no `#extension` line | stage 3 | none run: the shader does not compile, "'gl_SubgroupID' : required extension not requested" |
| the shared array of sums sized 8, not 64 | passes, 8 of 8 | none: this GPU has 8 subgroups in a group of 64 |
| the reference app, the GPU's subgroups 4 wide | passes, 8 of 8 | (llvmpipe asked for 128-bit vectors, with Mesa's shader cache off: 16 subgroups of 4, `renders/width4.out`) |
| the array of sums sized 8, subgroups 4 wide | stage 4 | none run: the app crashed, exit code 134, "corrupted size vs. prev_size while consolidating" |
| the subgroup size written at (0, 0), subgroups 4 wide | stage 5, 5 of 8 | (0, 0) 4 for 127: the probe that shows the width the setting gives |
| the subgroup size written at (0, 0), as the course runs it | stage 5, 5 of 8 | (0, 0) 8 for 127 |
| no clear | stage 5, 7 of 8 | (8, 0) 0 for red: this GPU's new image holds 0 (Lesson 58's clear is to red for this) |
| the clear to 0, not red | stage 5, 7 of 8 | (8, 0) 0 for red, the same |

Five rows pass that are still mistakes, and the checks cannot see them on this GPU. The size written in as 8 is
right only where the subgroups are 8 wide (Step 1). The array of sums sized 8 is right wherever they are 8 wide or
wider, so on every GPU Step 1 names, the AMD this course was run on among them; it is too small only where they are 1, 2 or 4 wide,
which Vulkan allows. Then a group of 64 has 64, 32 or 16 subgroups, their sums are written past the array's end, and a
write past the end of a shared array is undefined behaviour: nothing checks it. Measured here at 4 wide, with this
GPU asked for narrower vectors and Mesa's shader cache off (it ignores the vector width, and would hand back a shader
compiled for 8), the width confirmed by a probe that writes `gl_SubgroupSize`, 4 there and 8 as the course runs it
(`renders/width4.out`; `renders/variants.out`, lines 233 to 320): the reference app still passes, and the array of 8
crashes the app (lines 207 to 232). The place from the local index is right only where the two happen
to agree (Step 2). The [[barrier]] inside the `if` is reached by one invocation of each
subgroup: a [[barrier]] in divergent control flow, which Lesson 57, Step 3's rule forbids (every invocation of the
group must reach the same [[barrier]]), so the behaviour is undefined and Vulkan promises nothing. On this GPU the
[[barrier]] still made every subgroup wait, which is why it passes: without any [[barrier]] the totals read were wrong
(Step 5), and with it inside the `if` every one was right. On another GPU it may hang the group, or let a subgroup read
a total not yet written; neither could be tried here. Every invocation writing the total is a data race, even though all eight
write the same value. Vulkan's memory model (the 1.3.275 specification, appendix "Memory Model") counts each
invocation as an agent of its own, and two of them writing one location, with nothing ordering the writes, is a data
race; "A write whose value is the same as what was already in those memory [[locations]] is still considered to be a
write and has all the same effects", and "Applications must ensure that no data races occur during the execution of
their application". `subgroupElect` makes it one write, which is why it is there. `README.md` lists the five.

# Part 2 · Where the code goes

## Step 7 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson62/main.cpp` (new) | Lesson 58's app, renamed | 8 |
| `apps/lesson62/shader.comp` (new) | the sum and the running totals, with subgroup operations | 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 62` (Linux: `./RunApps.sh 62`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · The app {quick}

@job
`main.cpp`, new: your Lesson 58 app, renamed; nothing else in it changes. Its input is the command line, its result the
picture in the `--out` file and exit code 0, and anything that fails is logged and ends the program with another code,
as before. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
The picture, its size, its groups and its clear are Lesson 58's (Step 6): only the shader's method differs. The app
already reads the group size from the shader (Lesson 57), so it needs no change for this one, and subgroup operations
need nothing turned on in the device: which operations a device supports is a property it reports (Step 1), not a
feature the app enables.

@rules
your Lesson 58 app, renamed: the log category `Lesson62`, the program `lesson62`, the title "Subgroups as a technique" | the same five stages judge it, so every rule of Lesson 58's Step 8 still holds, and through it Lesson 57's Step 9 and Lesson 56's Steps 8 and 10: the 256 by 2 picture, the clear and its transitions, 4 groups along x, the group size read from the shader.
the device as Lesson 58's, with no further extension or feature | the reference app passes all five stages with it (`renders/variants.out`, lines 1 to 10). Arithmetic is among the subgroup operations this device supports for compute shaders (Step 1); a device that lacks it reports so in the same properties.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 9.

@hint
The three names are where Lesson 58 had its own: the log category, the arguments' program name and title, and the
instance's application name.

@pseudo
from your Lesson 58 app: the log category Lesson62, the name "lesson62",
    Arguments("lesson62", "Subgroups as a technique")
nothing else changes

@mine

@seen Stages 1 and 2 pass; stage 3 waits for the shader.

## Step 9 · The sum {think}

@job
`shader.comp`, new, beside `main.cpp`: each group's sum at row 0, as in Lesson 58, the subgroup way. Each subgroup adds
its values in one operation; one invocation of each subgroup puts its subgroup's sum in shared memory; and after one
[[barrier]], one invocation adds the subgroups' sums and writes the group's sum at the group's column of row 0, as a grey
of the sum over 255. Every value is numbered by its place in the group, worked out from the subgroup's built-ins (Step
2). Row 1 waits for Step 10. The image is declared as Lesson 58's: that declaration is the contract with the app's set.

@idea
Two levels (Step 3, and the figure). Within a subgroup, one operation gives every invocation its subgroup's sum, so it
is called where all the subgroup's invocations are, before any `if`. Across subgroups there is no such operation, so the
sums go through shared memory: one write a subgroup, a [[barrier]] that every invocation reaches, then the reads. And
nothing about the subgroups is written in as a number: their size and their count are both read, since this GPU's 8 is
not every GPU's (Step 1).

@figure two_levels

@rules
== The shader's frame
the file `shader.comp`, beside `main.cpp`, `#version 450`, and the extension `GL_KHR_shader_subgroup_arithmetic`, required | `subgroupAdd` and `subgroupInclusiveAdd` are that extension's, and it turns on `GL_KHR_shader_subgroup_basic`, whose `subgroupElect` and built-ins the shader uses too (Step 3; Lesson 19's table). Measured: without it, stage 3 stops, the shader not compiled: "'gl_SubgroupID' : required extension not requested: GL_KHR_shader_subgroup_basic" (`renders/variants.out`, lines 185 to 196).
the group: 64 along x | the app counts 4 groups from it (Lesson 57, Step 9); 64 is a multiple of every subgroup size up to 64, so the subgroups are full and the place below is reliable (Step 2).
the image: set 0, binding 0, `rgba8`, `writeonly`, an `image2D` | the app's set, as Lesson 58's.
the totals: `shared`, 64 `uint`s | a group of 64 has at most 64 subgroups, of 1 invocation each: big enough on any GPU. An array of 8 passes here (lines 197 to 206), where there are 8 subgroups, and on any GPU of subgroups 8 wide or wider; on subgroups 4 wide it is written past its end, undefined behaviour, and here that crashed the app (lines 217 to 232, Step 6).
== The place and the value
each invocation's place: `gl_SubgroupID` times `gl_SubgroupSize`, plus `gl_SubgroupInvocationID` | Step 2: the index Vulkan promises for full subgroups. Checked only by reading it: from `gl_LocalInvocationID` it passes here (lines 132 to 141), since the two agree on this GPU.
each invocation's value: 1 plus (its place plus its group's x) modulo 3 | Lesson 58's values, numbered by place: the checks expect the same 127, 128 and 127.
== The two levels
every invocation: `subgroupAdd` of its value, before any `if` | Step 3: inside `if (subgroupElect())` only one invocation is active, and its "sum" is its own value (16 for 127). Stage 3's "The sums are subgroup operations" looks for `OpGroupNonUniformIAdd`, which `subgroupAdd` compiles to.
one invocation of each subgroup, the one `subgroupElect()` picks, writes its subgroup's sum into the totals, at the subgroup's index | one write a subgroup. Checked only by reading it: every invocation writing it passes here (lines 165 to 174), and is a data race, even with the same sum (Step 6).
`barrier()` after that `if`, before any total is read, where every invocation reaches it | Step 5: without it, a total may be another group's leftover. Stage 3's "The subgroups' totals are shared with a [[barrier]]" looks for `OpControlBarrier` (lines 115 to 131). Inside the `if` it is a [[barrier]] in divergent control flow, undefined behaviour: it passes every check here (lines 175 to 184), because this GPU's [[barrier]] still made every subgroup wait (Step 6), and on another GPU it may hang the group or let a subgroup read a total not yet written. Checked only by reading it.
the invocation of place 0 adds the totals of subgroups 0 to `gl_NumSubgroups` less one, and writes that sum at x = the group's index, y = 0, a grey of the sum over 255.0, alpha 1 | Step 3: the count, read, not worked out from a size. The checks expect exactly 127, 128 and 127 (Step 10's rule says why exact). Measured: one subgroup's sum alone, 5 of 8, (0, 0) 15 (lines 11 to 57); counted as if 32 wide, 5 of 8, (0, 0) 31 (lines 58 to 104). Written in as 8, in the place and the count, it passes here (lines 105 to 114): right only on a GPU of 8.

@checks Stage 3 passes with this step, and the app runs. Row 1's four checks fail until Step 10.

@hint
`subgroupAdd`, `subgroupElect`, and the built-ins `gl_SubgroupID`, `gl_SubgroupSize`, `gl_SubgroupInvocationID` and
`gl_NumSubgroups` (Lesson 19); `barrier()` (Lesson 57). The trap is the order: the sum before the `if`, the [[barrier]]
after it.

@pseudo
#version 450
#extension GL_KHR_shader_subgroup_arithmetic : require
the group: local size x 64
the image: as in Lesson 58
shared uint totals[64]

Value(place, group): return 1u + (place + group) % 3u

main:
    group = the workgroup id's x
    place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
    v = Value(place, group)
    sum = subgroupAdd(v)
    (Step 10 adds its running total here)
    if subgroupElect(): totals[gl_SubgroupID] = sum
    barrier()                      (after the if: every invocation)
    if place == 0u:
        all = totals[0] + ... + totals[gl_NumSubgroups - 1]
        imageStore(outImage, ivec2(group, 0),
                   vec4(float(all) / 255.0 in r, g and b, 1.0))

@mine

@seen Row 0 passes, all four of its checks: in the picture, row 0 (the top strip) has its four sums at columns 0 to 3,
greys of 127, 128, 129 and 127 out of 255, at its left end; the rest of it is the clear's red. Row 1's four checks
fail, and are meant to: nothing writes row 1 until Step 10, so it is still all red.

## Step 10 · The running totals {think}

@job
`shader.comp`: row 1. Each invocation's inclusive running total, by place: its running total within its subgroup, in
one operation, plus the sums of the subgroups before its own, which Step 9 already put in shared memory. Every
invocation writes its total at its place's column of row 1, as a grey of the total over 255. The result is the
finished picture, and all eight of its checks.

@idea
`subgroupInclusiveAdd` gives the running total within the subgroup and restarts in every subgroup (Step 4: alone, 224
of 256 wrong). What came before a subgroup is the sums of the subgroups before it, and those are already in the totals,
behind Step 9's [[barrier]]: no second [[barrier]] is needed. Like `subgroupAdd`, it is called where every invocation of
the subgroup is.

@rules
every invocation: `subgroupInclusiveAdd` of its value, beside the `subgroupAdd`, before the `if` | Step 4: the running total within the subgroup, its own value included, by place.
the subgroups before: the totals of subgroups 0 to `gl_SubgroupID` less one (none for subgroup 0), read after the [[barrier]] | Step 4: from the totals the sum already wrote. Measured: without them, 7 of 8, (63, 1) 16 for 127 (`renders/variants.out`, lines 142 to 164).
every invocation writes those totals plus its running total at x = its group's index times 64 plus its place, y = 1, as a grey of the total over 255.0, alpha 1 | each value's running total at its place, as Lesson 58's row 1 had it; the checks expect exactly 1, 6, 127 and 2. Exact, with a tolerance of 0, because Vulkan says a conversion to 8 bits should round to nearest (it may also give the other closest value; only a whole number must come out exactly), and both GPUs this course was run on did: the reference app passed with these checks on both.

@checks

@hint
`subgroupInclusiveAdd` (Lesson 19's table). The loop over the totals is Step 9's, to `gl_SubgroupID` instead of
`gl_NumSubgroups`.

@pseudo
after sum = subgroupAdd(v):
    upTo = subgroupInclusiveAdd(v)
at the end of main:
    before = totals[0] + ... + totals[gl_SubgroupID - 1]   (0 if none)
    imageStore(outImage, ivec2(group * 64u + place, 1),
               vec4(float(before + upTo) / 255.0 in r, g and b, 1.0))

@mine

@seen Row 1 (the bottom strip) now holds four ramps, one for each group: 1, 3, 6, 7 ... up to 127 at column 63, then
from 2 again at column 64. Every one of its 256 pixels is written, the brightest 129 of 255, so the ramps are dark.

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 62           # Linux: ./RunApps.sh 62
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU, whose subgroups are 8 wide, and `RunApps.bat` on Windows, with an AMD Radeon RX 9070 XT: the reference app passed all five stages on both (Linux 11 November, Windows 10 November). Which subgroup width the Windows runs used was not printed. The Windows run predates the change of 11 November to the app's include lines, which name the headers in the module [[layout]]; the new lines have not been run on Windows.

@box At work
Reductions and scans in real code are commonly written this way: the subgroup's part with subgroup operations, the rest through
shared memory over one value a subgroup. The habits are the two of Step 2 and Step 3: read the subgroup's size and count
instead of writing them in, and take an invocation's place from what Vulkan promises. A test of such a shader needs a
GPU whose subgroups differ from the one it was written on, or a device that lets the subgroup size be chosen; with one
GPU of one size, as here, the mistakes of Step 6 that pass cannot be seen.
@end

# Where this shows up next

- [Lesson 63](lesson:63) is the rest of what a subgroup can do: ballots, shuffles and clustered operations.
