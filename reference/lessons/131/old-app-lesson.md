lesson: 131
title: Traced ambient occlusion
emoji: 🌫️
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 130, about ten minutes. A colleague's Fresnel makes the floor a perfect mirror everywhere. Before
you open a hint, say which way the camera ray's direction points where it meets the floor.

@fixit 130a

# Before you start

@outcome
Lesson 126's ambient occlusion at **one ray a pixel** instead of sixteen, made usable by an **edge-aware [[filter]]**: a
first compute pass traces and stores, for each pixel, the raw estimate with two **guides**, the depth and which [[surface]]
it is; a second pass averages each pixel with its neighbours on the same [[surface]] at a similar depth. Measured first, on
the course's GPU, against 1,024 rays a pixel: rays and [[filters]] of several kinds, and what each costs at the arrow's edge.
Then you write all of it: the app, Lesson 126's with two passes and a buffer between them, and the shaders of both
passes.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One ray a pixel, and two passes {background}

Lesson 126's shader asked sixteen occlusion rays at each pixel and wrote the fraction that found nothing. With one ray,
each pixel's estimate is 0 or 1: right on average, but a picture of black and white grains. Neighbouring pixels on the
same [[surface]] see almost the same hemisphere, so averaging their estimates gives back most of what the fifteen missing
rays would have.

Averaging needs every pixel's estimate written before any pixel reads its neighbours', so the work is two compute
passes, and you write both (Steps 8 to 10). The first, `trace.comp`, is Lesson 126's shader with one occlusion ray,
rotated at each pixel as in Lesson 126; instead of a colour it stores three values for each pixel in a buffer at
binding 2: the raw estimate `ao`, the `depth` along the camera ray, and `id`, which [[surface]] it is (custom index × 2 +
geometry index, `0xFFFF` for the sky). The second, `shader.comp`, is the [[filter]]: it reads those three arrays and
writes the frame.

What the two shaders share with the app and with each other is fixed by the app's set (Step 7) and its push constants:
which binding holds the frame, the scene and the guides, the guides' three arrays of 128 × 128 in that order, and the
two numbers the app pushes for the [[filter]], its radius and an edge flag. That much is the contract, so it is given here
and in the README; the names are yours, the sets, bindings, types and their order are not:

```
trace.comp    layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(set = 0, binding = 2, std430) buffer Guides
                  { float ao[16384]; float depth[16384]; uint id[16384]; } g;
shader.comp   layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
              layout(set = 0, binding = 2, std430) buffer Guides
                  { float ao[16384]; float depth[16384]; uint id[16384]; } g;
              layout(push_constant) uniform PC { int radius; uint edges; } pc;
```

`std430` lays the three arrays end to end, four bytes an element, so the buffer is 3 × 16,384 × 4 bytes, and element
`k` of each array is pixel `k`, counted along the rows. Neither shader declares a binding it does not read: pass 1 has
no frame, and pass 2 no scene.

@figure passes

## Step 2 · The filter: three weights {background}

For each pixel `k`, pass 2 takes a weighted average of the raw estimates within a radius, and multiplies it by the
[[surface]]'s colour. A neighbour `j`'s weight is three factors: a Gaussian of its distance, so near neighbours count
most; 0 if it is another [[surface]], by `id`; and a fall with the depth difference, `exp(-|depth[j] - depth[k]| / (0.02
depth[k]))`. A **plain Gaussian [[filter]]**, the push constant's edge flag 0, keeps only the first and skips the sky.
It is not a box [[filter]], whose weights are all equal: its weights are Gaussian too. What it lacks is any sense of edges.

@figure filter

## Step 3 · Measured: rays, and filters {background}

The floor and the arrow, 0.1 above it, as in Lesson 126; 128 by 128; each frame against the one from 1,024 rays a pixel,
the root mean square difference in steps of 1/255, over every pixel and over the 2,558 within 2 pixels of another
[[surface]] or the sky (`renders/measure131.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`).
It runs the reference app's two shaders, kept beside it in `renders/shaders/`: the [[filter]] as it is, and the trace with
two switches the cases set, the number of rays and one direction everywhere. With the switches left alone, the trace
draws the reference app's frame byte for byte:

@terminal renders/make.out 1-21

@image 131-truth.png,131-raw.png Left: 1,024 rays a pixel. Right: one ray, no [[filter]].

@image 131-box.png,131-right.png Left: one ray, a plain Gaussian [[filter]] of radius 4. Right: one ray, the edge-aware [[filter]] of radius 4.

One ray raw was 12.7 steps off, 24.4 near the edges. The plain Gaussian [[filter]] brought it to 4.1, but 9.8 near the edges: at (73,
57), on the arrow, it averaged in the darkened floor around it, (212, 47, 47) instead of the arrow's (230, 51, 51). The
edge-aware [[filter]], 2.7 and 5.7: a sixteenth of the rays for 1.4 times the error of sixteen.

## Step 4 · Measured: a wider radius, one direction everywhere, other rotations, no depth factor {background}

@terminal renders/make.out 22-29

@image 131-fixed.png One ray, the same direction at every pixel, [[filtered]]: a hard shadow on one side.

A radius of 8 averaged away real variation: 3.1, and (63, 62) beside the arrow came out 124, lighter than the 99 of
1,024 rays. With the same direction at every pixel, one ray asks "is anything that way?" everywhere: a hard shadow on
one side, (36, 45) at 52 instead of 129, and no [[filter]] can average it away; 8.5.

The mean brightness was 0.563 to 0.565 in every case. A [[filter]] [[moves]] grain around; it hardly changes the average. So
the mean says nothing about a [[filter]], and the spec checks pixels.

Lesson 126 left the rotation's hash to you, and so does this lesson. At one ray a pixel that needs care in the checks.
After the [[filter]], a pixel beside the arrow is an average of some eighty raw estimates, each 0 or 1, and which of them
are 0 is the grain the hash draws, so a check of one floor pixel reads the hash as much as the [[filter]]. So the floor
beside the arrow is checked as a region, the 40 pixels under the shaft, (45, 54) to
(55, 58), by its mean and its spread; and (36, 45) with a wide tolerance. The reference app was run with Lesson 126's 55
other rotations, its hash fed other multiples of the pixel's x and y, and with eight other hashes, each frame checked as
`RunApps` checks it; then each mistake of Step 5 with 20 of them (`renders/rotations.py`, `renders/rotations.out`):

@terminal renders/rotations.out 1-8

@terminal renders/rotations.out 278-295

Every one of the 64 passed all six checks: the region's mean came out 0.33 to 0.49 and its spread 0.02 to 0.09, and
(36, 45) 112 to 153. No [[filter]], the plain Gaussian [[filter]], one direction everywhere, the occlusion ray from tmin 0
and the [[instance]]'s own index each failed with every one of their 20. Five changes the size of a rounding left every
value as it was. The price: a radius of 8 now passes with every hash, since it [[moves]] the region's mean only within the
range a hash [[moves]] it, 0.40 to 0.50 against 0.33 to 0.49. The radius is still a rule, 4, but no check reads it.

And the edge-aware [[filter]] without its depth factor, by [[surface]] alone:

@terminal renders/make.out 30-34

The error was the same to a tenth, 2.7 and 5.7, and 553 pixels of 16,384 changed, by at most 4 of 255. Here each
[[surface]] is flat and faces the camera, so a neighbour on the same [[surface]] is at nearly the same depth and the factor
is close to 1. It is there for what this scene does not have: a fold or a ledge within one [[surface]], where the
identity is the same on both sides. This lesson's independent review measured such a scene: a second arrow, custom
index 1 as well, 0.15 above the first and overlapping it. Without the depth factor the upper arrow's edge pixel (56, 63)
came out 206 instead of 228, and 774 pixels changed. That scene changes every value the other checks read, so no check
of it is added here: the depth factor is checked only by reading it.

## Step 5 · What the app does, and its mistakes {background}

Lesson 126's app, with: the guides, a buffer of three arrays of 128 × 128 at binding 2; two compute pipelines sharing
one set layout and 8 bytes of push constants, pass 1 from `trace.comp` and pass 2 from `shader.comp`; one command buffer,
pass 1, a barrier, the push constants, pass 2. The finished app changed one way at a time, through `RunApps` with the
reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| no [[filter]]: radius 0 | stage 5, 5 of 6 | the floor under the shaft spread 0.2862 |
| a plain Gaussian [[filter]]: the edge flag 0 | stage 5, 5 of 6 | (73, 57) rgb(212, 47, 47) |
| the same direction at every pixel, in `trace.comp` | stage 5, 4 of 6 | (36, 45) 52; the floor under the shaft spread 0.2183 |
| the [[instance]]'s own index for its custom index, in `trace.comp` | stage 5, 3 of 6 | (73, 57) the floor's grey; the floor red |
| the same, the [[instances]] stored floor first | passes, 6 of 6 | |
| the occlusion ray from tmin 0, in `trace.comp` | stage 5, 4 of 6 | (73, 57) rgb(191, 43, 43); (64, 19) 130 |
| `trace.comp` at a group of 4 by 4 | stage 5, 4 of 6 | (73, 57) and (64, 19) white |
| no push constants recorded | stage 4 | `VUID-vkCmdDispatch-maintenance4-08602` |
| the set not bound again for pass 2, and pass 1 without the push-constant range | stage 4 | `VUID-vkCmdDispatch-None-08600` |
| the set [[layout]] without binding 2 | stage 4 | a crash, exit code 139, after `VUID-VkWriteDescriptorSet-dstBinding-00315` |
| the allocator without a storage buffer descriptor | stage 4 | exit code 1: "Allocating the set failed: OutOfMemory" |
| no barrier between the passes | passes, 6 of 6 | |
| the edge-aware [[filter]] of radius 8 | passes, 6 of 6 | |
| the depth factor left out, in `shader.comp` | passes, 6 of 6 | |
| a `sigma` of the radius, not half of it, in `shader.comp` | passes, 6 of 6 | |
| the occlusion ray to tmax 100, in `trace.comp` | passes, 6 of 6 | |
| sixteen occlusion rays, Lesson 126's, in `trace.comp` | passes, 6 of 6 | |
| pass 1 without the push-constant range | passes, 6 of 6 | |
| the set not bound again for pass 2 | passes, 6 of 6 | |

The arrow stored floor first shows what Step 7's order is for. The other eight changes that passed did so each for a
reason measured. The last two because either is enough alone: pass 2 binds the set
again with its own [[layout]], and two [[layouts]] with the same set [[layout]] and the same push-constant range are
compatible, so the set bound for pass 1 still serves (Step 7); without both, stage 4 stopped. The depth factor, because
this scene has no depth step within a [[surface]] (Step 4). A radius of 8, a `sigma` of the radius, tmax 100 and sixteen
rays, because they move the checked values by less than a hash does (Step 4): with 20 hashes each, they passed 20, 20,
18 and 20 times; tmax 100 failed twice, (64, 19) at 148, where rays from open floor 100 long reached the arrow
(`renders/rotations.out`, lines 173 to 277). And the missing barrier, below.

No barrier passed here: on the course's GPU, pass 2 read what pass 1 had written. And `RunApps` runs every app with
synchronization validation on, as Lesson 109 said, yet it reported nothing. The same in plain Vulkan, with
synchronization validation on, each case in a process of its own:

@terminal renders/make.out 35-44

With no barrier between the passes, case 8, the layer said nothing. Case 9 shows it was on: a fill of the readback
buffer and then the copy into it, with nothing ordering the two, and it reported a write after a write. Why version
1.3.275 of the layer does not see the two dispatches' accesses to the guides was not found here, and a newer layer was
not tried. So on this GPU neither the picture nor the layer shows the missing barrier. It is still a mistake: without
the barrier nothing orders pass 2's reads after pass 1's writes, the two race, and Vulkan does not say what pass 2 then
reads. It passed here because this GPU happened to finish pass 1 before pass 2 read; a GPU that overlaps dispatches may
read estimates not yet written. No such GPU was tested here.

# Part 2 · Where the code goes

## Step 6 · Three files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson131/main.cpp` (new) | Lesson 126's app, with the guides and two passes | 7 |
| `apps/lesson131/shader.comp` (new) | pass 2, the [[filter]]: first a plain Gaussian, then edge-aware | 8, 10 |
| `apps/lesson131/trace.comp` (new) | pass 1: the camera's query, one occlusion ray, the guides | 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. You write pass 2
before pass 1: `RunApps` checks the methods of `shader.comp` at stage 3, so with `shader.comp` first each step's run
says something, and the [[filter]] is this lesson's subject. Run `RunApps.bat 131` (Linux: `./RunApps.sh 131`) before
writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 126 app: the same device, scene, frame and read-back; a buffer for the guides at
binding 2 of the set; two compute pipelines, pass 1 from `trace.comp` and pass 2 from `shader.comp`, sharing that set's
[[layout]] and 8 bytes of push constants; and one command buffer that runs pass 1, a barrier, pass 2 with its radius and
edge flag pushed, then the copy out, and the frame written to `--out`. Its result is that file and exit code 0;
anything that fails is logged and ends the program with another code. Until there is a shader, `RunApps` stops before
it runs the app, so for now it only has to build. `main.cpp` includes the engine headers whose names it uses
(`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no
`Pch.hpp`.

@idea
Lesson 126's app ran one dispatch; this one runs two in one command buffer, and the new thinking is all in what joins
them: a buffer that the first writes and the second reads, and an order between the two. One set, and one set
[[layout]], serve both passes, since a shader reads only the bindings it declares (Step 1): binding 1 is read only by pass
1, binding 0 only by pass 2, binding 2 by both. Commands in one command buffer may overlap on the GPU, so nothing makes
pass 2 wait for pass 1's writes except a barrier between them: from the compute stage's storage writes to the compute
stage's storage reads. The figure is that command buffer.

@figure passes

@rules
== From Lesson 126
Lesson 126's app, renamed: the log category `Lesson131`, the program `lesson131`, the title "Traced ambient occlusion"; the same device, acceleration-structure functions, properties and build barrier; the same scene, stored arrow first (custom index 1, scaled by 2 and [[moved]] to (0.3, 0.35, -0.5)), then the floor (custom index 0); the same 128 by 128 frame and read-back buffer | the checks read Lesson 126's picture of this scene. Stored arrow first, an [[instance]]'s place in the top level is not its custom index, so a pass 1 that reads the place fails (Step 9); stored floor first, that mistake passed (`renders/variants.out`, lines 170 to 179).
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0 (Lesson 56, Step 8), so a pool left at its default family passes here: checked only by reading it.
== The guides
a buffer of 3 × 128 × 128 × 4 = 196,608 bytes, with the storage buffer usage, in device-local memory | Step 1's contract: three arrays of 16,384 four-byte values. Only the GPU writes and reads them, never the CPU, so the memory is device-local (Lesson 11, Step 5).
the set [[layout]]: binding 0 the storage image and binding 1 the top level, as Lesson 126's, and binding 2 a storage buffer, all three for the compute stage; the descriptor allocator gains one storage buffer descriptor a set; the set written with binding 2 the guides' whole buffer | both shaders declare binding 2 (Step 1). Measured: without binding 2 in the set [[layout]], writing the set reported `VUID-VkWriteDescriptorSet-dstBinding-00315` and the app crashed, exit code 139 (`renders/variants.out`, lines 296 to 308); without the storage buffer descriptor in the allocator, allocating the set failed, "OutOfMemory: one set of this [[layout]] needs 1 storage buffer descriptors, and a pool holds 0", exit code 1 (lines 309 to 322).
== The two pipelines
pass 1 from `trace.comp` and pass 2 from `shader.comp`, both from the app's folder | stage 3 checks `shader.comp` and nothing else; `trace.comp` is the app's own name for pass 1, so a mistake in it shows at stage 4 or 5. The app's folder as Lesson 56's (Step 8): `RunApps` runs the app from the course's folder.
both pipelines built with the set's [[layout]] (`AddDescriptorSetLayout`) and with a push-constant range of 8 bytes at offset 0 for the compute stage | "a descriptor slot in [[layout]] must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`): without the set's [[layout]] the app crashed in Lesson 126 (Lesson 126, Step 7). The 8 bytes are pass 2's push-constant block, an `int` and a `uint` (Step 1). Pass 1 reads none, and without the range on pass 1 all six passed (lines 266 to 275); but with the same range the two pipelines' [[layouts]] are "compatible for set N", which the specification allows only "if they were created with identical push constant ranges", and that lets pass 2 use the set bound for pass 1 (below).
the groups: `DispatchFor` of 128 by 128 by 1 for the group size `shader.comp` declares, read from its SPIR-V; every message of `ValidateDispatch` ends the program; the same groups for both passes | 16 by 16 groups of 8 by 8, one invocation a pixel. Both shaders declare 8 by 8 (Steps 8 and 9), so one count serves both: with pass 1 at 4 by 4, only a quarter of the guides were written, and pass 2 read the rest, memory nothing had written, whose contents Vulkan leaves undefined: (73, 57) came out white here, 4 of 6 (lines 228 to 255), and another GPU may show anything.
== The commands
the frame from `UNDEFINED` to `GENERAL`; pass 1 bound, the set bound with pass 1's [[layout]], its dispatch; the barrier; pass 2 bound, the set bound with pass 2's [[layout]], the push constants, its dispatch; then as Lesson 126's: the frame to `TRANSFER_SRC_OPTIMAL`, the copy, the host-read barrier, the frame to `--out`, and each acceleration structure destroyed at the end | Lesson 56, Steps 8 and 10, as in Lesson 126. Bound again for pass 2 the set need not be: without that it passed too (lines 276 to 285), since the two [[layouts]] are compatible for set 0. Without that and without pass 1's range, stage 4 stopped on `VUID-vkCmdDispatch-None-08600`: the set used "must have been bound ... with a VkPipelineLayout that is compatible for set n" (lines 286 to 295). Bound for each pass with its own [[layout]], as here, the app relies on neither.
the barrier: one `VkMemoryBarrier2` from the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`, recorded with `vkCmdPipelineBarrier2` | it makes pass 1's writes to the guides visible to pass 2's reads. Without it all five checks passed and the layer said nothing (Step 5), but the two passes race, and what pass 2 reads is then undefined: it passed here because this GPU happened to finish pass 1 first. No check can see this mistake on this GPU, so it is checked only by reading it.
the push constants: radius 4 as a 32-bit `int`, then the edge flag 1 as a 32-bit unsigned integer, 8 bytes at offset 0 for the compute stage, through pass 2's [[layout]], before pass 2's dispatch | the `PC` block of Step 1, in its order. Measured (Step 5): radius 0, 5 of 6; the flag 0, 5 of 6; radius 8 passes, since no check reads the radius (Step 4). Not recorded at all, stage 4 stopped on `VUID-vkCmdDispatch-maintenance4-08602`: without the maintenance4 feature, each push constant a bound shader uses "must have been set" (lines 256 to 265).

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet. The app first runs at Step 8.

@hint
`BufferBuilder` with `SetSize`, `AddUsage` and `SetMemory(MemoryUsage::DeviceLocal)` (Lessons 15 and 11);
`DescriptorSetLayoutBuilder::AddBinding` and `DescriptorAllocatorBuilder::SetDescriptorsPerSet` (Lesson 30);
`DescriptorWriter::WriteBuffer` with `VK_WHOLE_SIZE` (Lesson 31); the builder's `AddPushConstantRange` (Lesson 21).
`vkCmdPushConstants` takes a pipeline's [[layout]], `Layout()`, the stages, the offset, the size and a pointer: a small
struct of an `int32_t` and a `uint32_t` is 8 bytes. The barrier is built as the build's barrier in your Lesson 115
app: a `VkMemoryBarrier2` in a `VkDependencyInfo`. The trap: the push constants go to pass 2's [[layout]], and pass 1's
pipeline needs the same range all the same.

@pseudo
from your Lesson 126 app: rename to Lesson131 / "lesson131",
    Arguments("lesson131", "Traced ambient occlusion")
    the device, the scene (arrow first), frame and read-back unchanged
guides = BufferBuilder: size 3 * W * H * 4, STORAGE_BUFFER, DeviceLocal
set layout: 0 STORAGE_IMAGE, 1 ACCELERATION_STRUCTURE,
            2 STORAGE_BUFFER, all COMPUTE
allocator: 1 set a pool; 1 STORAGE_IMAGE, 1 ACCELERATION_STRUCTURE,
           1 STORAGE_BUFFER a set
set written: WriteImage(0, ...), WriteAccelerationStructure(1, ...),
             WriteBuffer(2, guides, 0, VK_WHOLE_SIZE, STORAGE_BUFFER)
traceCode = LoadShaderCode(folder / "trace.comp", Compute)
filterCode = LoadShaderCode(folder / "shader.comp", Compute)
local = ReflectSpirv(filterCode)'s local size
tracePass, filterPass = ComputePipelineBuilder: SetShader(its code),
    AddDescriptorSetLayout(layout),
    AddPushConstantRange(COMPUTE, 0, 8), Build(device)
groups = DispatchFor({W, H, 1}, local); each ValidateDispatch message: Fail
filter = {radius 4, edges 1}

ImmediateSubmit, recording:
    TransitionImage: UNDEFINED -> GENERAL
    tracePass.Bind; bind the set with tracePass.Layout(); dispatch(groups)
    barrier: COMPUTE_SHADER, SHADER_STORAGE_WRITE
             -> COMPUTE_SHADER, SHADER_STORAGE_READ
    filterPass.Bind; bind the set with filterPass.Layout()
    vkCmdPushConstants(filterPass.Layout(), COMPUTE, 0, 8, &filter)
    dispatch(groups)
    GENERAL -> TRANSFER_SRC_OPTIMAL, the copy,
    RecordHostReadBarrier(COPY, TRANSFER_WRITE); fails: "Tracing failed"
Invalidate; WritePng to --out; destroy each structure; return 0

@mine

@seen

## Step 8 · Pass 2: a plain Gaussian filter {think}

@job
`shader.comp`, new, beside `main.cpp`: pass 2, a compute shader in which each invocation stands for one pixel of the
128 by 128 frame. A pixel of sky gets the sky's colour. Any other pixel gets its [[surface]]'s base colour times a
weighted average of the raw estimates around it: every neighbour within the radius the app pushes, weighted by a
Gaussian of its distance, except neighbours that are sky. That is the plain Gaussian [[filter]] of Step 2; Step 10 adds
the two weights that see edges. Its declarations are Step 1's contract for `shader.comp`.

@idea
A weighted average is two sums kept side by side, the weights times the values and the weights alone, and their
quotient at the end; so the weights need not add up to 1, and a neighbour that does not count simply adds nothing to
either sum. The same goes for neighbours outside the image: they are skipped, and a pixel near the border averages
fewer. The Gaussian's width comes from the radius, half of it, so the window reaches two widths out, where a weight has
fallen to about an eighth. Pass 2 reads no scene, so the colour comes from the identity alone, in pass 1's numbering.
The figure is one window, where the arrow fills a corner.

@figure filter

@rules
== The shader
`#version 460` | as pass 1's (Step 9). This one asks no ray query, so it needs no extension.
the file is `shader.comp`, beside `main.cpp` | stage 3 checks the methods of `shader.comp` (the spec says `methods compute`): its one check, "The [[filter]] weighs neighbours by how alike they are", looks for `exp` (`GLSL.Exp`). The app loads it as pass 2 (Step 7).
the group: 8 by 8 | the app counts both passes' groups from this file's size (Step 7): pass 1 declares the same (Step 9).
the declarations of Step 1 for `shader.comp` | Step 7's set has the frame at binding 0 and the guides at binding 2; the `PC` block is the 8 bytes the app pushes, the radius first.
the pixel: the global invocation [[id]]'s x and y; outside 128 by 128 it returns; its index `k` = y × 128 + x | pass 1 writes the arrays in that order (Step 9). 128 is a multiple of 8, so no invocation is outside here: checked only by reading it.
== The sky
`id[k]` of `0xFFFF`: the sky's colour, (0.39, 0.47, 0.67), alpha 1, and nothing more | the check at (2, 2) expects rgb(99, 120, 171), Lesson 126's sky. A pixel of sky has no [[surface]] to darken.
== The average
the width `sigma` = the radius times 0.5, at least 0.5; every offset `dx`, `dy` from minus the radius to the radius; a neighbour outside the image skipped | radius 4: `sigma` 2. A `sigma` of the radius itself passed all five checks too (`renders/variants.out`, lines 120 to 129), and with all 20 hashes tried (`renders/rotations.out`, lines 215 to 235): no check reads it, and half the radius is what Step 3 measured.
a neighbour's weight: `exp(-(dx² + dy²) / (2 sigma²))` | the Gaussian of Step 2: near neighbours count most.
for now, a neighbour that is sky weighs 0 | Step 2's plain Gaussian [[filter]]: it skips the sky and nothing else. Step 10 keeps this rule for the edge flag 0.
the sums: the weight times `ao[j]`, and the weight | the weighted average is their quotient.
the pixel: its base colour by `id[k]`, 0 the floor (0.6, 0.6, 0.6), 2 the arrow's head (0.9, 0.2, 0.2), 3 its shaft (0.9, 0.8, 0.2); times the first sum over the second, kept from dividing by 0 by at least 1e-6; alpha 1 | Lesson 126's colours (Lesson 126, Step 8) in pass 1's numbering, custom index × 2 + geometry index (Step 1): the floor 0 × 2 + 0, the head 1 × 2 + 0, the shaft 1 × 2 + 1. The pixel itself always weighs 1, so the guard never acts here: checked only by reading it.

@checks Stage 3 checks this file, and its one check starts passing. Stage 4 then stops: the app loads `trace.comp` first, and it is not there yet (What you see now).

@hint
GLSL's `exp` and `imageStore`. `lessThan` and `greaterThanEqual` compare two vectors component by component, and
`any` asks whether one of the answers is true: together they test a pixel against the image's edges. The push
constants are read through the block's instance name: `pc.radius`. The trap: the pixel itself is one of the window's
neighbours, at distance 0 with weight 1; a loop that skips it averages only the others.

@pseudo
#version 460
local size 8 x 8; the three declarations of Step 1 for shader.comp
Base(id): (0.6, 0.6, 0.6) if id is 0, (0.9, 0.2, 0.2) if id is 2,
          else (0.9, 0.8, 0.2)

main:
    px = the global invocation id's x and y
    if px is outside 128 x 128: return
    k = px.y * 128 + px.x
    if id[k] is 0xFFFF: imageStore(frame, px, (0.39, 0.47, 0.67, 1.0));
        return
    sum = 0, weights = 0, sigma = max(float(radius) * 0.5, 0.5)
    for dy, dx from -radius to radius:
        q = px + (dx, dy); if q is outside the image: next
        j = q.y * 128 + q.x
        w = exp(-float(dx * dx + dy * dy) / (2.0 * sigma * sigma))
        if id[j] is 0xFFFF: w = 0        (until Step 10)
        sum += w * ao[j]; weights += w
    imageStore(frame, px, (Base(id[k]) * (sum / max(weights, 1e-6)), 1.0))

@mine

@seen

## Step 9 · Pass 1: one ray, and the guides {think}

@job
`trace.comp`, new, beside `main.cpp`: pass 1, one invocation a pixel. It asks Lesson 126's camera query what the pixel
sees. For the sky it stores an estimate of 1, a depth of -1 and the identity `0xFFFF`. For a hit it stores the distance
along the camera ray as the depth, and custom index × 2 + geometry index as the identity; then it sends one occlusion
ray from the hit point, in a direction rotated at each pixel, and stores 1 as the estimate if the ray met nothing within
0.3, 0 if it met something. Its declarations are Step 1's contract for `trace.comp`. This step draws the first
picture: Step 8's plain [[filter]] of this step's grain.

@idea
This is Lesson 126's shader with two changes: one occlusion ray instead of sixteen, and its results go to the guides
instead of the frame. With one ray the estimate is all or nothing, and which pixels get 0 is decided by the rotation:
each pixel's one direction is Lesson 126's first, turned by a hash of the pixel. That grain is what pass 2 averages.
The hash is yours, as it was in Lesson 126: the checks read the floor under the shaft as a region, so that every one of
64 hashes passed (Step 4). What matters is that each pixel gets a turn of its own: one direction everywhere draws a
hard shadow that no [[filter]] averages away.

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required | as Lesson 126's shader: below 460 the compiler does not know `rayQueryEXT` (Lesson 126, Step 8).
the file is `trace.comp`, beside `main.cpp` | the app loads it by that name (Step 7). Stage 3 does not check it, so a mistake in it shows at stage 4 or 5.
the group: 8 by 8 | the app dispatches the groups it counted for `shader.comp`'s 8 by 8 (Step 7). At 4 by 4 only the first 64 by 64 pixels were traced, and pass 2 read the rest of the guides, memory nothing had written, whose contents Vulkan leaves undefined: (73, 57) came out white here, 4 of 6 (`renders/variants.out`, lines 228 to 255), and another GPU may show anything.
the declarations of Step 1 for `trace.comp` | Step 7's set has the scene at binding 1 and the guides at binding 2.
the pixel and its index `k` as in Step 8: outside 128 by 128 it returns; `k` = y × 128 + x | pass 2 reads the arrays in that order. 128 is written as a number: pass 1 has no image to ask the size of.
== The camera's query
Lesson 126's camera and query: the point (pixel + 0.5) / 128 times 2, less 1; from (0, 0, 2), the direction (p.x times k, -p.y times k, -1) normalised, k = 0.57735027; `gl_RayFlagsOpaqueEXT` and no other flag, cull mask 0xFF, tmin 0.001, tmax 100.0 | Lesson 126, Step 8: the picture the checks expect, the closest hit.
no committed triangle: `ao[k]` 1, `depth[k]` -1, `id[k]` `0xFFFF`, and return | pass 2 writes the sky for `0xFFFF` (Step 8), and a sky neighbour weighs 0 in both [[filters]] (Steps 8 and 10), so the sky's estimate and depth are never read: checked only by reading them.
otherwise: `depth[k]`, the committed distance; `id[k]`, the custom index times 2 plus the geometry index, both of the committed intersection | pass 2's colours and its edges read these (Steps 8 and 10). The custom index, not the [[instance]]'s place: with the place, `rayQueryGetIntersectionInstanceIdEXT`, the arrow stored first (Step 7) took the floor's identity, and (73, 57) came out the floor's grey while the floor took the head's red: 3 of 6 (`renders/variants.out`, lines 130 to 169); with all 20 hashes tried it failed (`renders/rotations.out`, lines 152 to 172).
the hit point: the eye plus the direction times the distance; every [[surface]] here faces +z | the occlusion ray starts there, as in Lesson 126.
== The one occlusion ray
the rotation: two numbers from 0 to 1, each an integer hash of the pixel's x and y, your Lesson 126 hash or any other | Step 4: with the reference app's hash, Lesson 126's 55 other rotations and eight other hashes, all 64 passed all six checks (`renders/rotations.out`, lines 3 to 67). The same direction at every pixel failed with every hash, 4 of 6: (36, 45) came out 52 and the floor under the shaft spread 0.2183 (`renders/variants.out`, lines 65 to 99). The reference app's hash is in the held parts.
the point of the unit square: (0.5, 0) plus the rotation, each wrapped to 0 to 1 | Lesson 126's ray 0 of one ray: (0 + 0.5) / 1, and 0's bits reversed, 0.
the direction from that point (u.x, u.y): r = the square root of u.x, the angle = u.y times 6.2831853; (r cos angle, r sin angle, the square root of 1 - u.x) | Lesson 126's cosine-weighted direction about the normal, +z (Lesson 126, Step 9).
the ray: from the hit point, `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, tmin 0.001, tmax 0.3 | Lesson 126, Step 9. With tmin 0 the ray counted the [[surface]] it starts on, and (73, 57) came out rgb(191, 43, 43) and open floor 130: 4 of 6 (`renders/variants.out`, lines 180 to 207). With tmax 100 all six passed (lines 208 to 217), and with 18 of 20 hashes; with the other two, rays 100 long from open floor reached the arrow and (64, 19) came out 148 (`renders/rotations.out`, lines 236 to 256).
`ao[k]` = 1 if the ray committed nothing, else 0 | the raw estimate, all or nothing (Step 1). Lesson 126's sixteen rays and their fraction passed all six too (lines 218 to 227), and with all 20 hashes (`renders/rotations.out`, lines 257 to 277): the checks cannot tell sixteen rays from one, and one is this lesson's subject.

@checks The first picture. With Step 8's plain [[filter]], stage 5 passes 5 of 6: (73, 57) fails, as Step 3 measured (What you see now).

@hint
The query's calls are Lesson 126's. `rayQueryGetIntersectionInstanceCustomIndexEXT` and
`rayQueryGetIntersectionGeometryIndexEXT` each return an `int`; `0xFFFFu` is a `uint`. GLSL's `fract` wraps, and
`uint(px.x)` makes the pixel's x an unsigned integer for the hash; the reference app writes its multipliers as `1973u`,
so that every term of the sum is plainly a `uint`, though GLSL 4.60 would convert an `int` there itself. The trap: the
occlusion ray starts from the hit point, not the eye.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the two declarations of Step 1 for trace.comp
Hash(x): x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15;
         x *= 0x846ca68b; x ^= x >> 16

main:
    px = the global invocation id's x and y
    if px is outside 128 x 128: return
    k = px.y * 128 + px.x
    p = (vec2(px) + 0.5) / 128.0 * 2.0 - 1.0
    eye = (0, 0, 2); dir = normalize((p.x * 0.57735027,
                                      -p.y * 0.57735027, -1.0))
    q: rayQueryInitialize(scene, Opaque, 0xFF, eye, 0.001, dir, 100.0)
    while Proceed(q): nothing
    if the committed type is not a triangle:
        ao[k] = 1.0; depth[k] = -1.0; id[k] = 0xFFFF; return
    t = the committed distance; depth[k] = t
    id[k] = the committed custom index * 2 + its geometry index
    hit = eye + dir * t
    rotate = (Hash(x * 1973 + y * 9277), Hash(x * 26699 + y * 3181))
             * 2.3283064365386963e-10
    u = fract((0.5, 0.0) + rotate)
    r = sqrt(u.x); phi = 6.2831853 * u.y
    d = (r * cos(phi), r * sin(phi), sqrt(1.0 - u.x))
    a: rayQueryInitialize(scene, Opaque | TerminateOnFirstHit, 0xFF,
                          hit, 0.001, d, 0.3)
    while Proceed(a): nothing
    ao[k] = 1.0 if the committed type is none, else 0.0

@mine

@seen

## Step 10 · The edge-aware weights {quick}

@job
`shader.comp` again: Step 8's rule for a neighbour that is sky becomes the edge-aware [[filter]] when the app's edge
flag is set. With the flag, a neighbour on another [[surface]] weighs 0, and a neighbour's weight falls with its depth's
difference from the pixel's; without it, the plain [[filter]] of Step 8 stays. This step is the lesson's technique, and
the check at (73, 57) is the one that fails without it: with the plain [[filter]] the arrow's edge took in the floor's
darkness (Step 3).

@idea
Two pixels should share an average only if they see the same [[surface]] at nearly the same place. The identity answers
the first: the floor's darkness beside the arrow is real, but it is the floor's, so the arrow's pixels must not take it
in. The depth answers the second, for an edge the identity cannot see, a fold or a ledge within one [[surface]]; its
factor measures the difference against the pixel's own depth, so a step of 2 per cent of the distance divides a weight
by e. The sky needs no rule of its own here: its identity is another [[surface]]'s.

@figure filter

@rules
with the edge flag not 0: a neighbour whose `id` is not the pixel's weighs 0 | Step 3: without it, the plain Gaussian [[filter]] averaged the floor into the arrow's edge, (212, 47, 47) at (73, 57): 5 of 6 (`renders/variants.out`, lines 34 to 54), and with all 20 hashes tried (`renders/rotations.out`, lines 89 to 109). A sky neighbour has `0xFFFF`, another identity, so this rule skips it too.
and its weight times `exp(-|depth[j] - depth[k]| / (0.02 depth[k]))` | Step 4: here it changed 553 pixels by at most 4 of 255, since each [[surface]] is flat and faces the camera; left out, all six checks passed (`renders/variants.out`, lines 110 to 119), and with all 20 hashes. It is there for a fold or a ledge within one [[surface]]: a scene with a ledge shows it (Step 4), but would change every value the other checks read, so it is checked only by reading it. Stage 3's check finds `exp` in the distance's weight already.
with the flag 0: Step 8's rule, a neighbour that is sky weighs 0 | the plain Gaussian [[filter]] of Step 2. The app pushes 1, so no check reads this branch: it is there to compare, and pushing 0 draws Step 3's left picture.

@checks

@hint
The flag is `pc.edges`, a `uint`, so the reference app compares it with `0u`. `abs` gives the magnitude of the depth's difference. The trap:
the depth factor multiplies the weight; it does not replace it.

@pseudo
in the loop, in place of Step 8's sky rule:
    if edges is not 0:
        if id[j] is not id[k]: w = 0
        w *= exp(-abs(depth[j] - depth[k]) / (0.02 * depth[k]))
    else if id[j] is 0xFFFF: w = 0

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 131           # Linux: ./RunApps.sh 131
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's changes (the two shaders [[moved]] out of the folder for you to write, the arrow stored first, the floor beside the arrow checked as a region, (36, 45) widened, and the spec's hints reworded), so it has not been repeated on Windows.

@box At work
Real-time renderers trace one or two occlusion rays a pixel and rely on denoisers far stronger than this one: they also
average across frames, reprojecting last frame's result onto this frame's pixels, and guide the spatial [[filter]] with
normals as well as depth. The guides are the same idea: what the [[filter]] must not average across.
@end

# Where this shows up next

- [Lesson 132](lesson:132) is where the seams show.
