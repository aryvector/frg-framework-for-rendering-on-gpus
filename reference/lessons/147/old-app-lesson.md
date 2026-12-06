lesson: 147
title: Reprojection and its failures
emoji: 🎞️
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 146, about ten minutes. A colleague's lights are chosen exactly as often as their power says, and
the estimate still comes out a quarter short. Before you open a hint, say what chance light 2 of four, powers 1 to 4,
is chosen with.

@fixit 146a

# Before you start

@outcome
Reusing last frame's work starts with one question for every pixel: where was this [[surface]] last frame, and did last
frame see it? **Reprojection** answers it: project the [[surface]] into the previous camera, fetch what the **history**
image holds there, and check its depth. Lesson 146's floor and box, the camera moved 0.6 to the right: every pixel of the
new frame classed as **valid**, **disoccluded** or **off-screen**, on the GPU with the depth it stored and on the CPU with
exact visibility. They agreed on 16,368 of 16,384 pixels. Measured first, with four mistakes; then you write both files:
the app, Lesson 146's with a history image and two passes, and the shader that classes every pixel.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two frames, one history {background}

A path tracer that keeps reusing its samples across frames, as Lesson 138's running average did and Lesson 148's
reservoirs will, has to know which of last frame's pixels belongs to which of this frame's. When the camera stands still,
the same pixel. When it [[moves]], the [[surface]] a pixel sees now was somewhere else in last frame's image, or nowhere.

Here the camera looks from (-0.3, 1.6, 2.2) in frame 0 and from (0.3, 1.6, 2.2) in frame 1. Both frames look the same
way: along the line from (0, 1.6, 2.2), halfway between the two eyes, to (0, 0.2, 0). So the camera slides sideways,
and its forward, right and up directions stay the same. The floor is checkered so that a wrong fetch shows. Two passes
of one shader, the shader you write in Steps 8 and 9:

@figure passes

## Step 2 · Three classes {background}

For each pixel of frame 1, the shader traces its camera ray to the [[surface]] `p`, then:

@figure tests

- **Project** is the camera ray run backwards: `p - eye` measured along frame 0's forward, right and up directions,
  divided by the distance ahead and the field of [[view]], gives the pixel coordinate. Pixel centres are whole numbers there,
  so the nearest pixel is the coordinate plus a half, rounded down.
- **Off-screen**: the nearest pixel is outside 0 to 127: frame 0 never looked there.
- **Disoccluded**: frame 0 recorded, at that pixel, the distance to what it saw. If that is not `p`'s distance from frame
  0's eye, within 1%, frame 0 saw something else there: the box, in front.
- **Valid**: otherwise. The history's colour is this [[surface]]'s.

Why a tolerance at all: frame 0 measured the distance along its own ray, and frame 1 works it out again from `p`, two
different computations in 32-bit floats. They differ in their last bits (Step 4: an absolute 0.000001 lets almost
nothing through). Why 1% of the distance rather than a fixed amount: what frame 0 saw lies 1.90 to 13.05 away
(Step 3), and a float's rounding grows with the number it holds, so a tolerance that grows with the distance fits
near and far alike. In this scene a fixed 0.03 gives the same counts of the three classes as 1% (Step 4), so the
measurements here do not show the difference; it would matter in a scene whose distances span far more, which this
lesson does not measure.

## Step 3 · Measured: the classes, against exact visibility {background}

The reference app's `shader.comp`, the one you write in Steps 8 and 9, both passes, then each pixel of frame 1 classed
again on the CPU in double: the floor and the box intersected exactly, and a pixel disoccluded when the box is between
frame 0's eye and the point (`renders/measure147.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-11

@image 147-given.png,147-nodepth.png Left: as written. Right: no depth test. In each, the classes on the left, valid grey, disoccluded black, off-screen white; 4 x the history's error on the right.

The GPU classed 12,482 pixels valid, 365 disoccluded and 3,537 off-screen; the CPU, with exact visibility, 12,496, 351
and 3,537. They agreed on 16,368 of 16,384. The GPU compares the depth frame 0 stored at a whole pixel, the CPU the exact
line of sight to the point itself, and the 16 where they differ are where those two disagree. In 15 the GPU said
disoccluded and the CPU valid: the nearest pixel of frame 0 saw another [[surface]] than the point itself. In 1 it was the
other way round: the nearest pixel saw this [[surface]], within 1%, while the exact line of sight to the point is blocked by
the box. Where the history was valid its colour was this [[surface]]'s, error 0, except where the nearest pixel falls
across a checker edge: a mean of 0.0265 over the right half. The validation layer reported nothing in any run.

## Step 4 · Measured: four mistakes, and two changes that show nothing {background}

@terminal renders/make.out 12-40

| The change | The GPU's classes | What it shows |
|---|---|---|
| no depth test | 12,847 valid, 0 disoccluded | the hidden floor grey, its error 0.29: a ghost of the box |
| projected with frame 1's eye | 1,966 valid, 14,418 disoccluded | nearly everything black |
| an absolute depth tolerance, 0.000001 | 8 valid | the floor black |
| the old position truncated, not rounded | 10,564 valid, 2,347 disoccluded, 3,473 off-screen | the floor speckled black |

@figure rounding

- **No depth test**: the floor the box hid in frame 0 takes the box's colour from the history: the error there, 0.29, is
  the box pasted onto the floor.
- **Frame 1's eye**: the point projects to its own pixel of frame 1, and frame 0's depth there, seen from another eye, is
  not its distance from frame 0's eye: almost every pixel disoccluded.
- **An absolute tolerance**: two computations of one distance differ in their last bits; only 8 pixels in the whole half
  happened to agree to 0.000001.
- **Truncated**: `int(old)` drops the fraction, so it gives the nearest pixel only when the fraction is below a half.
  The shader run again with each pixel marked where the pixel fetched was not the nearest (the second block above):
  7,826 pixels. 6,465 were a column off, where the fraction across was a half or more. 3,041 were a row off, which looks
  odd, since the camera only slid sideways and every point stays on its own row: in exact arithmetic its row in frame 0
  is a whole number, and in floating point it came out a hair below it often enough, which `int()` drops to the row
  above. Of the 7,826, 5,620 still passed the 1% test, the neighbour's distance being close enough, and 2,206 did not:
  the speckles. And `int()` rounds towards 0, not down: 64 points just past an edge of frame 0 (between -1 and -0.5, or
  between 127.5 and 128), off the image when rounded, landed on it, which is why off-screen fell from 3,537 to 3,473.

Two changes that make no difference here, measured so that you know what this machine can and cannot show you:

@terminal renders/make.out 41-58

- **An absolute tolerance of 0.03**, 1% of a distance of 3: the same counts as 1%. Step 2 says why 1% is still the
  better choice.
- **No barrier between the two passes**, with the validation layer's synchronization validation turned on, and the
  same run with the barrier for comparison: the same counts, means and windows, and the layer said nothing in either.
  Nothing showed on this GPU, and layer 1.3.275 did not report the missing barrier in this shader. A missing barrier is still a bug: Vulkan does not promise that pass 1 sees pass 0's writes without it, and
  another GPU may run the two dispatches overlapped. This machine cannot show you that; the barrier is there because
  the rules require it.

## Step 5 · What the app does, and its mistakes {background}

Lesson 146's app with a second storage image, the history, 128 by 128, two 32-bit floats a pixel, at binding 2; and two
dispatches of the same pipeline, the push constant 0, a barrier, then 1. The finished app changed one way at a time,
through `RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| no depth test | stage 5, 4 of 6 | the hidden floor grey |
| projected with frame 1's eye | stage 5, 2 of 6 | the left half 0.0602 |
| an absolute depth tolerance | stage 5, 4 of 6 | the floor black, the left half 0.2161 |
| the old position truncated | stage 5, 4 of 6 | the floor 0.3895 |
| the camera's rays through the pixels' corners | stage 5, 4 of 6 | the floor 0.3712, the left half 0.5451 |
| the position in frame 0 without its half pixel | stage 5, 4 of 6 | the floor 0.1255, the left half 0.4631 |
| the camera's up the world's y, not at right angles to forward | stage 5, 4 of 6 | the floor 0.2118, the left half 0.6801 |
| each frame looking at the target from its own eye | stage 5, 1 of 6 | the new floor 0.4882, the floor white |
| the camera's direction not normalised | stage 5, 4 of 6 | the floor black, the left half 0.2484 |
| only pass 1 dispatched | stage 5, 4 of 6 | the floor black, the left half 0.2159 |
| the history not written into the set | stage 4 | VUID-vkCmdDispatch-None-08114, then the app crashes: exit code 139 |
| the history not [[moved]] to `GENERAL` | stage 4 | `UNASSIGNED-CoreValidation-DrawState-InvalidImageLayout`, then "Tracing failed": exit code 1 |
| the allocator with one storage image a set | stage 4 | "OutOfMemory: one set of this [[layout]] needs 2 storage image descriptors, and a pool holds 1" |
| the pipeline without the set's [[layout]] | stage 4 | `VUID-VkComputePipelineCreateInfo-layout-07988`, then the app crashes: exit code 139 |
| the box's transform left out | stage 5, 3 of 6 | the hidden floor white |
| the barrier between the passes left out | passes, 6 of 6 | nothing: see Step 4 |
| the checker's parity by `% 2`, not `& 1` | passes, 6 of 6 | nothing: the compiler defines it |
| the error not limited to 1 | passes, 6 of 6 | |
| no test for a history that saw nothing | passes, 6 of 6 | |
| Lesson 146's plan, 256 by 128, for each pass | passes, 6 of 6 | |

- **Only pass 1**: nothing ever wrote the history, so what pass 1 reads there is undefined. Measured: every pixel that
  is not off-screen came out disoccluded, 3,537 / 16,384 = 0.2159 white and the rest black, so on the course's GPU no
  pixel's distance matched what the history held. Another GPU may hold anything there.
- **The history not written into the set**: the layer reports the VUID at the first dispatch, and then the app crashes
  (`RunApps` says "Your app exited with code 139", a segmentation fault): binding 2 was never written, what a GPU does
  with such a descriptor is undefined, and on the course's GPU it crashed. The VUID's words: "Descriptors in each bound descriptor set, specified via vkCmdBindDescriptorSets, must be valid
  as described by descriptor validity if they are statically used by the VkPipeline bound to the pipeline bind point
  used by this command and the bound VkPipeline was not created with
  VK_PIPELINE_CREATE_DESCRIPTOR_BUFFER_BIT_EXT".
- **The box's transform left out**: the box is then the whole -1 to 1, much bigger and nearer the camera. The window
  that should be the hidden floor now sees the box itself, and a near [[surface]] shifts far between the two eyes: all
  48 of the window's pixels project outside frame 0's image, off-screen, white. The same scene classed on the CPU says
  the same:

@terminal renders/make.out 59-66

Five changes pass. The barrier left out is a bug this GPU and layer do not show (Step 4). The checker's parity by `% 2`
breaks a rule of GLSL, which leaves the remainder undefined when an operand is negative; but what the GPU runs is the
compiler's output, and the course's compiler, glslang (through shaderc, on Windows too), turns `%` on integers into
SPIR-V's `OpSMod`, whose result takes the sign of the divisor: 0 or 1 for a divisor of 2, on every GPU. So whether `% 2`
works depends on the compiler, not the GPU, and no GPU can show it. The other three are
guards against what does not happen here: a value above 1 is stored as 1 anyway (the specification clamps a value to 0
to 1 before it becomes an 8-bit one); every pixel of frame 0 saw the floor or the box, so no history says -1; and the
shader returns for the invocations past 127 that Lesson 146's larger plan adds. Every other change measured here fails
something.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson147/main.cpp` (new) | Lesson 146's app, with the history and two passes | 7 |
| `apps/lesson147/shader.comp` (new) | both frames' cameras, the history and where each point was; then the depth test | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, the history at binding 2, and two `uint`s of push constants in this order,
the pass and then one the shader does not read. The names are yours; the sets, bindings, formats, types and order are
not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, rg32f) uniform image2D history;
layout(push_constant) uniform PC { uint pass_; uint samples; } pc;
```

The history is read and written, so it has no `writeonly`. Run `RunApps.bat 147` (Linux: `./RunApps.sh 147`) before
writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 146 app: the same scene, device, set and pipeline, with a second storage image, the
history, and two dispatches of the one pipeline in place of one. Pass 0 writes frame 0 into the history; pass 1 reads
it and writes the 256 by 128 frame, which goes to the file `--out` names, with exit code 0; anything that fails is
logged, and the program ends with another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it
only has to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
The two frames are two dispatches of the same pipeline, told apart by one pushed number, the pass. Everything frame 0
leaves for frame 1 is in the history: what colour each pixel saw and how far away. So the one new resource is that
image, in the set beside the frame, and the one new rule is the order between the passes: pass 1 reads the history at
other pixels than its own, so pass 0 must have finished writing all of it, and only a barrier promises that (Step 4).
The figure is the frame's two passes.

@figure passes

@rules
== From Lesson 146
Lesson 146's app, renamed: the log category `Lesson147`, the program `lesson147`, the title "Reprojection and its failures"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, on no image at `--out`, and on any line "Validation Error" or "SYNC-HAZARD" in the log, which reach the log only when the instance enables the layer (Lesson 56, Step 8); validation warnings do not fail it. No check reads the names.
the scene as Lesson 146's: the floor, and the box from -1 to 1 placed by its [[instance]]'s transform, scale (0.5, 0.15, 0.35) and up 0.4 | the windows the checks read are this scene's. Without the transform, the window of hidden floor sees the box itself, and the checks failed, 3 of 6 (Step 5).
the device, the functions, each build's barrier to the compute stage, the command pool for the graphics queue's family, the frame 256 by 128 `VK_FORMAT_R8G8B8A8_UNORM` and its read-back, as Lesson 146's | the shader is a compute shader with ray queries, as there. The pool's family is checked only by reading it: this GPU has one queue family (`VUID-vkQueueSubmit2-commandBuffer-03878`, Lesson 146, Step 7).
the pipeline: `shader.comp` from the app's folder, the set's [[layout]], and 8 bytes of push constants for the compute stage | the contract's block is two `uint`s. Without the set's [[layout]], the layer reported `VUID-VkComputePipelineCreateInfo-layout-07988` three times and the app crashed: stage 4, code 139 (`renders/variants.out`, lines 498 to 513).
== The history
a second image, 128 by 128, `VK_FORMAT_R32G32_SFLOAT`, with storage usage | the contract's `rg32f`: a colour and a distance in 32-bit floats a pixel. 8 bits could not hold a depth to 1%. 128 by 128 is frame 0's image; the 256 by 128 frame holds frame 1's classes and errors side by side.
binding 2 a storage image for the compute stage, in the set's [[layout]]; the descriptor allocator with two storage images a set; binding 2 written with the history's view, `VK_IMAGE_LAYOUT_GENERAL`, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` | the contract's binding 2. Not written, the layer reported `VUID-vkCmdDispatch-None-08114` at the first dispatch and the app crashed: stage 4, code 139 (Step 5). With one storage image a set, the set could not be allocated: stage 4, code 1, "OutOfMemory: one set of this [[layout]] needs 2 storage image descriptors, and a pool holds 1" (lines 514 to 527).
the history [[moved]] from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL` with the frame, before the first dispatch | a storage image is read and written in `GENERAL`, the layout the descriptor says. Left in `UNDEFINED`, the layer reported `UNASSIGNED-CoreValidation-DrawState-InvalidImageLayout` and the app ended on "Tracing failed": stage 4, code 1 (lines 471 to 487).
== The two passes
the plan `PlanPathTracer({128, 128}, 1, 0, local)`, `local` the shader's group size as reflected; its groups, 16 by 16, for each pass | each pass has one invocation for each of a frame's 128 by 128 pixels, 8 by 8 a group, one ray each, no bounce. Lesson 146's 256 by 128 plan, 32 by 16 groups, passed too, 6 of 6 (lines 488 to 497): the shader returns for the pixels past 127 (Step 8), so the extra groups only idle.
push {0, 1} and dispatch; a barrier from the compute stage's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`; push {1, 1} and dispatch; then the frame from `GENERAL` to `TRANSFER_SRC_OPTIMAL`, the copy, and the host-read barrier, as Lesson 146's | the first word is the pass. The second is the contract's unread `uint`: 1 keeps the 8 bytes filled. Pass 0 first: with only pass 1, the history held no depths, and the floor came out black, 4 of 6 (Step 5). The barrier: Vulkan promises that pass 1 sees pass 0's writes only after it. Left out, all six checks still passed and the layer said nothing (Step 4): the picture cannot tell you, so it is checked only by reading it.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 146 app has the scene, the set and the dispatch; this adds an image beside the frame and a second dispatch.
`ImageBuilder` (Lesson 26) for the history, `DescriptorWriter::WriteImage` (Lesson 31) for binding 2, `TransitionImage`
(Lesson 26) for both images, and Lesson 146's `vkCmdPushConstants` before each dispatch. The barrier is a
`VkMemoryBarrier2` in a `VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2`. The trap: the allocator's count of
storage images, which is now two.

@pseudo
from your Lesson 146 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson147)
    Arguments("lesson147", "Reprojection and its failures")
    InstanceBuilder: SetApplicationName("lesson147")
history = ImageBuilder: extent 128 x 128, R32G32_SFLOAT, STORAGE usage
the set layout: bindings 0 and 1 as before,
    binding 2 STORAGE_IMAGE for COMPUTE
the allocator: 2 storage images and 1 acceleration structure a set
the writer: WriteImage(2, history's view, no sampler, GENERAL,
    STORAGE_IMAGE), beside bindings 0 and 1
plan = PlanPathTracer({128, 128}, 1, 0, local); groups = its groups

ImmediateSubmit, recording:
    TransitionImage(frame, UNDEFINED -> GENERAL)
    TransitionImage(history, UNDEFINED -> GENERAL)
    bind the pipeline and the set
    push {0, 1}; dispatch groups                    (pass 0, frame 0)
    barrier: COMPUTE, SHADER_STORAGE_WRITE
          -> COMPUTE, SHADER_STORAGE_READ
    push {1, 1}; dispatch groups                    (pass 1, frame 1)
    TransitionImage(frame, GENERAL -> TRANSFER_SRC_OPTIMAL)
    the copy; RecordHostReadBarrier, as Lesson 146
Invalidate; WritePng to --out

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · Two frames, and where each point was {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of a 128 by 128 frame, two passes told
apart by the pushed pass. Pass 0 traces frame 0's camera ray and stores, in the history at its pixel, the colour it saw
and how far away. Pass 1 traces frame 1's ray to its [[surface]] `p`, works out where frame 0 saw `p`, and writes its
class into the left half of the frame: white if frame 0's image did not reach there, otherwise, until Step 9 adds the
depth test, grey, valid; and in the right half, for a valid pixel, how far the history's colour is from `p`'s own. Its
declarations are Step 6's contract.

@idea
Both frames use one camera function, given which eye: a direction through the pixel's centre built from forward, right
and up, as Lesson 134's `CameraRay` builds it. Where frame 0 saw `p` is that function run backwards: measure `p` from
frame 0's eye along the same three directions, divide by the distance ahead and the field of [[view]], and undo the
pixel's centre. That gives a position in pixels, a fraction; frame 0 stored whole pixels, so the nearest one is the
position rounded, and rounding a negative position must go down, not towards 0 (Step 4). Step 2's figure is the order
of the tests; this step writes all of it but the depth test.

@figure rounding

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 6; the file `shader.comp` beside `main.cpp` | the app loads `shader.comp` and counts its groups from the size it declares (Step 7). Stage 3's check, "Each frame's pixels find their [[surface]]", looks for `OpRayQueryInitializeKHR`.
the pixel: the global invocation [[id]]'s x and y; an invocation with x or y 128 or more returns at once | the frame is 256 wide, but each pass works on 128 by 128 pixels; pass 1 writes `px` and `px` plus 128 across. With Step 7's plan none is outside: checked only by reading it. With Lesson 146's 256 by 128 plan the invocations past 127 returned, and all six checks passed (`renders/variants.out`, lines 488 to 497).
== The camera, both frames
the eyes (-0.3, 1.6, 2.2) for frame 0 and (0.3, 1.6, 2.2) for frame 1; forward from their midpoint, (0, 1.6, 2.2), to the target (0, 0.2, 0), normalised, the same for both frames; right, forward crossed with (0, 1, 0), normalised; up, right crossed with forward | Step 1: the camera slides and keeps its directions, and the checks' windows are this camera's. Each frame looking at the target from its own eye turns the camera between the frames, and the position in frame 0 then uses the wrong directions: 1 of 6 (`renders/variants.out`, lines 355 to 419). Up taken as the world's y: the position in frame 0 measures `p` along the three directions with dot products, which undo the camera's sum only when the directions are at right angles to each other, and 4 of 6 passed (lines 324 to 354).
the direction through pixel (x, y): forward plus u times right plus v times up, normalised, where u = (2 (x + 0.5) / 128 - 1) t, v = (1 - 2 (y + 0.5) / 128) t and t = tan(25 degrees), the half of a 50-degree field of [[view]] | the pixel's centre, from -1 to 1, rows running down. Normalised, so that a ray's distance along it is the distance in the world, which pass 0 stores as the depth. Through the pixels' corners, the half pixel the position in frame 0 takes off no longer undoes the camera's: 4 of 6 (lines 262 to 292). Not normalised, the distance stored was not the distance from the eye, and the depth test then failed nearly everywhere: 4 of 6 (lines 420 to 450).
one opaque query from the eye, cull mask 0xFF, tmin 0, tmax 100, proceeded until it returns false; the committed distance, or -1 if nothing was committed | the closest [[surface]]. The floor is 100 across, so every ray here hits it or the box: frame 0's distances run from 1.90 to 13.05 (`renders/make.out`, line 9), and -1 is checked only by reading it.
a point's colour, the floor's and the box's alike: 0.8 where floor(4 x) plus floor(4 z) is even, else 0.2, the parity taken with `& 1` | squares a quarter wide, so that a wrong fetch shows. GLSL leaves `%` undefined when an operand is negative, and these sums go negative. Measured with `% 2`: all six passed (lines 252 to 261), because glslang, the course's compiler on Linux and Windows alike, turns `%` on integers into SPIR-V's `OpSMod`, whose result takes the divisor's sign: 0 or 1 here, on every GPU. Whether `%` works depends on the compiler, not the GPU: GLSL itself leaves it undefined, so another GLSL compiler may do otherwise. Checked only by reading it.
== Pass 0
pass 0: frame 0's ray from frame 0's eye; the history at the pixel: x the colour of the point hit, y its distance; (0, -1) when nothing was hit | the colour for the error map, the distance for Step 9's depth test, -1 meaning frame 0 saw nothing there.
== Pass 1, where the point was
pass 1: frame 1's ray from frame 1's eye, `p` the eye plus the direction times the distance | the [[surface]] this pixel sees now.
the position in frame 0: d = `p` less frame 0's eye; z = d·forward; u = d·right / z / t; v = d·up / z / t; the position ((u + 1) / 2 × 128 − 0.5, (1 − v) / 2 × 128 − 0.5) | the camera's direction run backwards, with the same t: pixel centres come out whole numbers. Measured from frame 1's eye instead, nearly every pixel came out disoccluded, 2 of 6, once the depth test is in (Step 5). Without the half pixel, every position is half a pixel off, and the nearest pixel often a neighbour: 4 of 6 (lines 293 to 323).
the nearest pixel: the position plus 0.5, rounded down (`floor`), as integers | truncated, `int()` rounds towards 0: 7,826 pixels fetched a neighbour and the floor came out speckled once the depth test is in, 4 of 6 (Steps 4 and 5).
off-screen: the nearest pixel's x or y below 0 or 128 or more; the class 1, white, and no error | frame 0 never looked there. The check "New floor enters on the right" reads white at the right edge.
nothing hit by frame 1's ray: the class 1, white, as off-screen | there is no point to reproject; never here (above), so checked only by reading it.
for now, every other pixel valid: the class 0.5, grey, and the error, 4 times the difference between the history's colour there and the colour at `p`, at most 1 | a stand-in until Step 9's depth test. 4 times, so that a small error shows. At most 1: the frame's 8 bits store a value above 1 as 1 anyway ("first clamping f to the range [0,1]", the specification, "Conversion From Floating-Point to Normalized Fixed-Point"), and without the limit all six passed (lines 451 to 460): checked only by reading it.
the frame: the class at (x, y) and the error at (x + 128, y), each as a grey, alpha 1 | the checks read the classes on the left and the errors on the right.

@checks Four checks pass after this step, and two fail, as they did in Step 4 without the depth test: the floor the box hid comes out grey, and its error bright. Step 9 adds the test that blacks it out.

@hint
GLSL has `tan`, `radians`, `cross`, `normalize`, `dot` and `floor`; `ivec2(floor(v))` turns a rounded-down `vec2` into
whole pixels, and `any(lessThan(...))` and `any(greaterThanEqual(...))` test both coordinates at once. The query's calls
are Lesson 146's. `imageLoad` reads the history at an `ivec2`, `imageStore` writes it. The trap: the position in frame 0
must use frame 0's eye and the shared three directions, not frame 1's eye.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the four declarations of Step 6
eye0 = (-0.3, 1.6, 2.2); eye1 = (0.3, 1.6, 2.2); target = (0, 0.2, 0)
Forward() = normalize(target - 0.5 * (eye0 + eye1))
Right() = normalize(cross(Forward(), (0, 1, 0)))
Up() = cross(Right(), Forward())
CameraDirection(pixel):
    t = tan(radians(50) * 0.5)
    u = (2 * (pixel.x + 0.5) / 128 - 1) * t
    v = (1 - 2 * (pixel.y + 0.5) / 128) * t
    return normalize(Forward() + u * Right() + v * Up())
Project(eye, p):
    d = p - eye; t as above; z = dot(d, Forward())
    u = dot(d, Right()) / z / t; v = dot(d, Up()) / z / t
    return ((u + 1) * 0.5 * 128 - 0.5, (1 - v) * 0.5 * 128 - 0.5)
Checker(p) = 0.8 if (int(floor(p.x * 4)) + int(floor(p.z * 4))) & 1
             is 0, else 0.2
Trace(o, d): opaque query, 0xFF, o, tmin 0, d, tmax 100;
    proceed until done; -1 if nothing committed, else the distance

main:
    px = global id .xy; if px.x or px.y >= 128: return
    if pass is 0:
        d = CameraDirection(px); t = Trace(eye0, d)
        history[px] = (0 if t < 0 else Checker(eye0 + d * t), t, 0, 0)
        return
    d = CameraDirection(px); t = Trace(eye1, d)
    cls = 1; err = 0                          (nothing hit: white)
    if t >= 0:
        p = eye1 + d * t
        op = ivec2(floor(Project(eye0, p) + 0.5))
        if op is outside 0 to 127: cls = 1           (off-screen)
        else:
            h = history[op] .xy
            cls = 0.5; err = min(1, 4 * |h.x - Checker(p)|)
                                                     (until Step 9)
    frame[px] = (cls, cls, cls, 1)
    frame[px + (128, 0)] = (err, err, err, 1)

@mine

@seen Stages 3 and 4 pass, and stage 5 passes four of its six checks. The two that fail are the floor the box hid:
grey, called valid, where it should be black, and its error 0.29, the box's colour fetched from the history. Step 9's
depth test is what tells them apart.

## Step 9 · The depth test {quick}

@job
`shader.comp` again: the stand-in that called every on-screen pixel valid becomes the depth test. A pixel whose history
saw nothing, or saw something at another distance from frame 0's eye than `p` is, more than 1% off, is disoccluded:
black, and no error, since its history is not this [[surface]]'s. The rest stay valid, as in Step 8. The depth test is
this step's technique, and the check "Floor the box hid is disoccluded" is the one that fails without it (Step 8).

@idea
Frame 0 stored, at each pixel, how far its eye was from what it saw. If `p` is what frame 0 saw at the nearest pixel,
its distance from frame 0's eye is that number, give or take a rounding; if the box stood in front, the stored number
is smaller. So the test compares two distances from the same eye, `p`'s worked out now and the one stored. They come
from two computations in floats, so equal means within a tolerance, and one that grows with the distance (Step 2).
Step 2's figure is the whole order of tests, with this one in it.

@figure tests

@rules
the distance expected: from frame 0's eye to `p` | the history holds distances from frame 0's eye (Step 8's pass 0), so both numbers are measured from the same place.
disoccluded when the history's distance is below 0, or differs from the one expected by more than 0.01 times it: the class 0, black, and the error 0 | -1 means frame 0 saw nothing there; every pixel of frame 0 saw the floor or the box here (Step 8), and without that half of the test all six passed (`renders/variants.out`, lines 461 to 470): checked only by reading it. 1% of the distance: an absolute 0.000001 left 8 pixels valid in the whole half, 4 of 6; an absolute 0.03 gave the same counts as 1% here (Step 4). The check "And its history is not used" reads the error of the hidden floor: 0, not the box's colour.
otherwise valid, as in Step 8: the class 0.5 and the error | the history is this [[surface]]'s. The checks "Most of the floor finds its history" and "Valid history matches, except at edges" read them.

@checks

@hint
GLSL's `distance(a, b)` and `abs`. The test is one `if` with two conditions joined by `||`, the negative distance
first, then the tolerance; the valid branch is Step 8's stand-in, [[moved]] into the `else`.

@pseudo
in pass 1, in place of Step 8's stand-in:
    expected = distance(eye0, p)
    if h.y < 0 or |h.y - expected| > 0.01 * expected:
        cls = 0                                      (disoccluded)
    else:
        cls = 0.5; err = min(1, 4 * |h.x - Checker(p)|)    (valid)

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 147           # Linux: ./RunApps.sh 147
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the [[move]] of the shader out of the folder for you to write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Real-time renderers reproject every frame, with a motion vector a pixel from the rasteriser in place of a second ray, and
reject history by depth, as here, by normal, and by colour: a history far outside the colours around the pixel this
frame is clamped or dropped. Disocclusions are where temporal methods are weakest, and where the denoiser of Lesson 151
has the least to work with.
@end

# Where this shows up next

- [Lesson 148](lesson:148) is temporal and spatial reuse.
