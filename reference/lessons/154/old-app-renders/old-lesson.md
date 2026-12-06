lesson: 154
title: Capstone integration
emoji: 🏆
kind: Shader
time: about four hours: ten minutes of warm-up, an hour of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 153, about ten minutes. A colleague's matrix product gives back a matrix mirrored across its
diagonal. Before you open a hint, say where element (2, 3) of a 4 x 4 row-major matrix lies in memory.

@fixit 153a

# Before you start

@outcome
Part 6's real-time path tracer in one frame: Lesson 146's floor, box and 32 lights seen from Lesson 147's second eye, one
path a pixel a frame with **direct light at every vertex**, a cosine-weighted **bounce**, **Russian roulette**, then
**accumulation** over 8 frames and three **guided a-trous passes**. Every stage was checked alone in its own lesson;
here the question is whether the whole is right, and three checks answer it: direct light against exact values, the
renderer with roulette against itself without, and the real-time frame against a reference converged at 2,048 paths a
pixel. Measured first, with four mistakes and over other random numbers; then you write all of it: the app, Lesson
152's with a reference, three checks and a bigger image, and its shader, the path first, then the guided passes.

**Time:** about four hours: ten minutes of warm-up, an hour of reading with measurements, then four steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One path, every lesson {background}

@figure path

The camera stands at Lesson 147's second eye, (0.3, 1.6, 2.2), and looks straight at (0, 0.2, 0). (Lesson 147 aimed both
its eyes parallel, along the line from (0, 1.6, 2.2) to the target; this one is turned a little towards the target.)
From there the box's sides, and the light that bounces off them, are in [[view]]. The box's normal is the face the ray
hit, found from the hit point in the box's own unit coordinates. The image has four panels of 128 x 128: one frame of
one path (top left), 8 frames accumulated (top right), 8 frames denoised (bottom left), and the reference converged at
2,048 paths a pixel (bottom right). "8 frames accumulated" is Lesson 152's accumulation: a plain average for the first
five frames, then each new frame given 20%.

A word on counting, because this shader counts differently from Lessons 134 and 142. Those count a path's bounces after
the first [[surface]]: 0 bounces is what the camera sees directly. The shader's `maxBounces` counts the [[surfaces]] a path
may reach: 1 is direct light at the first [[surface]] and no bounce at all, and 8 is up to 7 bounces. On this page "8
[[surfaces]]" means what those lessons call 7 bounces.

## Step 2 · Knowing that it is right {background}

@figure checks

The first check needs exact values, and with direct light alone, one [[surface]] and no bounce, there are: the CPU sums
every light's contribution at the first [[surface]], the box hiding some from the floor, through the same camera. The
second compares the renderer with itself: roulette must change the noise of a path and never its mean, so two converged
references, one with roulette and one without, which ends a path only when it escapes or reaches its 8th [[surface]],
must agree. The third is the one that matters to someone looking at the frame: how far
each panel is from the converged answer.

## Step 3 · Measured: the three checks {background}

The reference app's `shader.comp`: the direct-light reference, the two references of up to 8 [[surfaces]], then the frames, all as the app
does them, and two windows of the picture, a shadow on the floor beside the box and the box's top (`renders/measure154.cpp`,
run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-17

@image 154-given.png,154-novariance.png Left: the reference app's shader. Right: the denoiser without variance guidance. In each, one frame and 8 frames above, 8 frames denoised and the reference below.

- **Check 1**: direct light converged to 0.1753 against an exact 0.1754, -0.05%, 0.0077 off a pixel after 256 paths.
- **Check 2**: 0.1809 with roulette and without, the difference below 0.01% and 0.0003 a pixel. That closeness has a
  reason of its own: the two references use the same random numbers (both add 100000 to the frame), and the one
  without roulette only skips roulette's draws, so each pair of paths is the same path up to the first roulette draw.
  Measured below with the reference without roulette given numbers of its own: 0.1809 and 0.1810, -0.02% apart,
  0.0038 a pixel.
- **Check 3**: one frame 0.1238 off the reference a pixel, 8 frames 0.0455, denoised 0.0080: fifteen times closer
  than one frame, and nearly six times closer than 8 frames alone.
- **The windows**: the box's top denoised 0.4364 against the reference's 0.4365. The shadow is where the denoiser
  pays: 0.0939 against 0.0781, 20% bright, where 8 frames alone measured 0.0828. Three guided passes still carry some
  lit floor into the shadow. The likely reason is that after 8 frames the variance at the shadow's edge is still too
  large to tell the edge from noise; this lesson does not measure that reason.

How the paths end, and check 2 with numbers of its own: the shader changed to return, instead of its light, a code for
how each path ended, read from the one-frame panel of the last frame; then check 2 again, the reference without
roulette given its own random numbers:

@terminal renders/make.out 66-73

Of the last frame's 16,384 paths, 14,787 escaped to the sky at their first bounce: the scene has no ceiling or walls, so a bounce
hits something only if it runs into the box or, from the box's sides, the floor. 939 escaped later, 655 were ended by roulette and 3 reached their 8th
[[surface]]. So most paths end by escaping, long before roulette is played, and that is why little light is left for
roulette to change.

The validation layer reported nothing.

Your shader will not draw the reference's random numbers, so each check is a range that must hold for any correct
shader. The same program measured each check's value over 200 streams of the real-time frames (100 frame offsets of
Lesson 139's PCG, 100 seeds of another generator), over 20 references with numbers of their own (each takes most of
a minute here), and with the reference's own picture rounded down and then up to its 8 bits, which the specification
allows a GPU (`renders/streams.sh`; every run is in `renders/streams.out`):

@terminal renders/streams.out 253-257

@terminal renders/streams.out 258-268

Each line is one check: the range it allows, the range the streams' values covered, their mean and standard deviation,
and how many standard deviations the nearer end of the range is from that mean, first as measured and then with the
mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it: 6.9 at the least. The denoised panel's two small windows are the
trouble: the box's top [[moved]] by a standard deviation of 0.0089 from one stream to the next, the shadow by 0.0043, and
their old ranges, set from one stream, failed 64 and 52 of the 200 correct streams (the first run is kept in
`renders/streams-first.out`). Wide enough for every stream, they now check that the box's top and the shadow are there.
That costs a check: the denoiser without its variance guide, Step 4's fourth mistake, made the shadow 0.1033 on this
stream, and no window of the denoised panel tells the guide from none on every stream. Searched over 40 streams of each,
the best window found keeps them only 6.5 standard deviations apart (`renders/guidesearch.sh`,
`renders/guidesearch.out`), so a range between them would sit about 3 from each. Lesson 152's checks are where the guide is checked.

The same 20 references measured the app's own checks 1 and 2: check 1 stayed between −0.075% and +0.063%, check 2 between
−0.0039% and +0.0021% (`renders/streams.out`, line 252). That is how small a right renderer keeps them, on any stream.

## Step 4 · Measured: four mistakes {background}

@terminal renders/make.out 18-65

| The change | What shows it | What it shows |
|---|---|---|
| roulette without dividing by the survival chance | check 2: -0.14% | too little light from the paths that survive roulette |
| every normal pointing up | check 1: +1.24%; the reference 0.1881 | the box's sides lit as if they faced the sky |
| a bounce not multiplied by the albedo | the reference 0.1932; its shadow 0.1578 | the shadow twice as bright |
| the denoiser without variance guidance | the denoised shadow 0.1033 | depth and normal cannot see a shadow |

- **Roulette not divided**: the survivors must carry the light of the paths that were ended, so their throughput is
  divided by the chance of surviving. Without it the mean drops, but only by 0.14%: roulette is played on few paths
  here (Step 3: 1,597 of 16,384 paths in a frame reach a second [[surface]], and it ends 655). A tolerance of 0.2% on check 2 would let it through. With the two
  references sharing their random numbers they agree to better than 0.01% when right, so a tolerance of 0.03% catches
  it; given numbers of their own they differed by 0.02%, and a tolerance of 0.03% would then be too close to tell. So
  the app judges check 2 with 0.03%, on references that share their numbers (Step 8).
- **Normals up**: the box's sides then face the sky and the lights above it; check 1 sees it in direct light alone.
- **No albedo**: every bounce passes on all of its light, so bounced light fills the shadow.
- **No variance guide**: the passes are guided by depth and normal only, and the shadow on the flat floor has neither
  an edge in depth nor one in its normal.

## Step 5 · What the app does, and its mistakes {background}

Lesson 152's app with the box seen from Lesson 147's second eye, aimed at the target, a 256 x 256 image, a host-visible
buffer of 13 x 16,384 floats, the reference in submits of 64 frames, and the three checks, the first two judged by the
app itself. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| roulette without dividing by the survival chance | stage 4, exit 1 | "Check 2 failed": with roulette 0.1807, without 0.1809, −0.14% |
| every normal pointing up | stage 4, exit 1 | "Check 1 failed": the box's sides lit as if they faced the sky |
| the camera aimed along Lesson 147's line, not at the target | stage 4, exit 1 | "Check 1 failed": the CPU's camera is aimed at the target |
| the reference not divided by its frames | stage 4, exit 1 | "Check 1 failed": the sum of 256 frames |
| the frame never made GENERAL | stage 4, exit 1 | the layer: the image expected in `GENERAL`, found `UNDEFINED`; then "A submit failed" |
| a bounce not multiplied by the albedo | stage 5, 4 of 8 | the reference 0.1932, its shadow 0.1578 |
| the depth weight without its gradient of 0.02 | stage 5, 7 of 8 | the denoised panel's spread 0.1138 |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the denoiser without variance guidance | passes, 8 of 8 | the denoised shadow brighter, 0.1033 on Step 3's stream |
| the variance not carried through the passes | passes, 8 of 8 | |
| the normal weight left out | passes, 8 of 8 | |
| the references with the frames' own random numbers | passes, 8 of 8 | |
| roulette from the first bounce | passes, 8 of 8 | still unbiased: roulette changes the noise, not the mean |

Roulette's mistake is too small for the picture: −0.14%, a fraction of one level of 255, where the reference's range
is 0.178 to 0.184. Check 2 is what sees it, so the app judges check 2 itself: more than 0.03% apart, it stops with exit
code 1 before any picture, and stage 4 shows the line. Check 1 is judged the same way, with 0.5%, and catches three
mistakes before the picture can: the normals, the camera and the reference's division. Both tolerances are far from
what a right renderer gives, over 20 references (Step 3). Check 3 is printed for you to read (Step 11 shows the
lines).

Five changes pass, and the picture cannot tell you about them. The variance guide, and the variance carried that
feeds it, are Lesson 152's technique: there its check sees them, and here no window of the denoised panel can on every
stream (Step 3). The normal weight works at the box's edges, which no check here reads. The references' own random
numbers keep check 3 honest, a comparison of independent renders: with the frames' numbers the first 8 of the 2,048
frames would be the real-time frames themselves, which no check can see. And roulette from the first bounce is not
wrong, only noisier: Lesson 142 measured why renderers play it only after a few sure bounces, and the rule here is
from the second. Each is checked only by reading it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson154/main.cpp` (new) | Lesson 152's app, with the panels and the submits; then the references and the three checks | 7, 8 |
| `apps/lesson154/shader.comp` (new) | one path a pixel and the panels; then the guided passes | 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set, its push constants, its dispatches and the one image the app reads, so it is the
contract, given here and in the README: the frame at set 0, binding 0, the scene at binding 1, a buffer of floats at
binding 2, and four `uint`s of push constants. The names are yours; the sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) buffer Images { float v[]; } img;
layout(push_constant) uniform PC { uint pass_; uint value; uint mode; uint maxBounces; } pc;
```

The buffer holds 13 images of 16,384 floats, and the 13th, from float 12 × 16,384, is the reference's sum, which the
app clears, divides and writes back; the other twelve are the shader's own. Pass 0 traces: with mode 0 a real-time
frame, `value` the frame; with mode 1 a reference with roulette, with mode 3 one without, `value` the reference's frame.
Pass 1 starts the [[filter]], pass 2 is iteration `value`, pass 3 writes the image after `value` iterations. The 32
lights are Lesson 146's table (Lesson 146, Step 6), and the app's check 1 copies the same table. Run `RunApps.bat 154`
(Linux: `./RunApps.sh 154`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app: one frame of four panels {think}

@job
`main.cpp`, new, from your Lesson 152 app: the same scene, device and structures, seen through a 256 by 256 image of
four panels. A host-visible buffer of 13 images of 16,384 floats at binding 2; push constants of four words; and one
submit of the real-time frames: 8 frames of one path, the start of the [[filter]], three iterations and the panels
composed, then the image read back and written to `--out`. Every submit goes through one small function, because Step 8
adds many more. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it only has to build. `main.cpp`
includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and
the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Lesson 152's app made one submit. This one will make about seventy: the references of Step 8 run 2,048 frames each,
in submits of 64. So the submit becomes a function that does what every submit needs: the image made `GENERAL` the
very first time, since every pass binds it; the CPU's writes to the buffer made visible to the shader before, and the
shader's writes to the CPU after. The buffer is host-visible for the same reason: the CPU divides each reference and
writes one back (Step 8). The figure is the submits and the buffer.

@figure submits

@rules
== From Lesson 152
Lesson 152's app, renamed: the log category `Lesson154`, the program `lesson154`, the title "Capstone integration"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8). No check reads the names.
the scene, the device, the functions, each build's barrier, the command pool for the graphics queue's family, the set's three bindings for the compute stage, the pipeline with the set's [[layout]], as Lesson 152's | Lesson 146's floor, box and lights (Lesson 146, Step 7); the box custom index 1, its transform (0.5, 0.15, 0.35) and up 0.4, as the shader's normals assume. The pool's family is checked only by reading it (`VUID-vkQueueSubmit2-commandBuffer-03878`).
== The image and the buffer
the image 256 by 256, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source, and its read-back of 256 × 256 × 4 bytes | four panels of 128 by 128 (Step 1); the checks read a 256 by 256 picture.
one buffer of 13 × 16,384 × 4 bytes, storage usage, host-visible memory, zeroed once by the CPU with `memset`, no fill; written at binding 2 with the whole buffer | thirteen images of 16,384 floats (the figure). Host-visible: the CPU clears, divides and writes back the reference's part (Step 8). Zeroed: a history that frame 0 found not yet written would start from 0, which the shader's first frame replaces anyway; Lesson 152's fill needed a transfer command on device-local memory.
== Push constants, dispatches and submits
the pipeline's push constants 16 bytes; a dispatch: push {pass, value, mode, bounces}, dispatch the groups of `PlanPathTracer({256, 256}, 1, 8, local)`, and Lesson 152's barrier | the contract's four words (Step 6). Only the plan's groups are used: 32 by 32 of 8 by 8, for pass 3's 256 by 256; passes 0 to 2 return past 127 (Step 9). The plan counts 8 as bounces, the shader as [[surfaces]]; that changes only the rays the plan counts.
a submit, one `ImmediateSubmit` of: the image from `UNDEFINED` to `GENERAL` in the very first submit only; a barrier from the host's writes (`VK_PIPELINE_STAGE_2_HOST_BIT`, `VK_ACCESS_2_HOST_WRITE_BIT`) to the compute stage's storage reads and writes; the pipeline and the set bound; what the caller records; then `RecordHostReadBarrier` from the compute and copy stages' writes. A failed submit ends the program with "A submit failed" | every pass binds the output image, the references' too, so its [[layout]] must be `GENERAL` before the first: never made `GENERAL`, the layer reported the image `UNDEFINED` and the app stopped with "A submit failed" (`renders/variants.out`, lines 121 to 136). The host barrier repeats inside the command buffer what the submit already promises: "When batches of command buffers are submitted to a queue via a queue submission command, it defines a memory dependency with prior host operations, and execution of command buffers submitted to the queue": harmless, and it shows where the dependency is. The host-read barrier: the CPU reads the buffer and the read-back after each submit.
the frames, in one submit: pass 0 with mode 0 and 8 bounces for frames 0 to 7; pass 1, value 0; pass 2 for the values 0 to 2; pass 3, value 3; then the image to `TRANSFER_SRC_OPTIMAL` and copied to the read-back; then, after the submit, the PNG | three iterations ran; after an odd number the result is in pong (Lesson 152, Step 9). Mode 0: a real-time frame, accumulated (Step 9).

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 9.

@hint
`std::function<void(VkCommandBuffer)>` for what the caller records; a `bool` captured by reference remembers the first
submit. `BufferBuilder` with `MemoryUsage::HostVisible` and `MappedData()` (Lesson 15). The trap: the transition to
`GENERAL` belongs in the first submit of all, which from Step 8 on is a reference's, not the frames'.

@pseudo
from your Lesson 152 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson154)
    Arguments("lesson154", "Capstone integration")
    InstanceBuilder: SetApplicationName("lesson154")
W = 256, H = 256, N = 128 * 128, kBounces = 8, kRefFrames = 2048
images = BufferBuilder: size 13 * N * 4, STORAGE_BUFFER, HostVisible
memset(images' mapping, 0, 13 * N * 4); floats = the mapping as floats
the image W x H; the read-back W * H * 4; the set as Lesson 152's
the pipeline: AddPushConstantRange(COMPUTE, 0, 16)
plan = PlanPathTracer({W, H}, 1, kBounces, local); groups = its groups
dispatch(cb, pass, value, mode, bounces):
    push {pass, value, mode, bounces}; dispatch the groups;
    Lesson 152's barrier
firstSubmit = true
submit(record): ImmediateSubmit, recording:
    if firstSubmit:
        TransitionImage(UNDEFINED -> GENERAL); firstSubmit = false
    barrier: HOST, HOST_WRITE -> COMPUTE, SHADER_STORAGE_READ | WRITE
    pipeline.Bind; bind the set
    record(cb)
    RecordHostReadBarrier(COMPUTE | COPY,
                          SHADER_STORAGE_WRITE | TRANSFER_WRITE)
    on failure: Fail("A submit failed")
submit:
    for f in 0 to 7: dispatch(cb, 0, f, 0, kBounces)
    dispatch(cb, 1, 0, 0, kBounces)
    for it in 0 to 2: dispatch(cb, 2, it, 0, kBounces)
    dispatch(cb, 3, 3, 0, kBounces)
    TransitionImage(GENERAL -> TRANSFER_SRC_OPTIMAL); the copy
Invalidate; px = the read-back's bytes; WritePng(out, px, W, H)
destroy each structure; return 0

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Steps 8 and 9 come
first.

## Step 8 · The references, and the three checks {think}

@job
`main.cpp` again, before the frames: the converged references and the three checks of Step 2. A function makes a
reference: it clears part 12, runs `frames` paths a pixel in submits of 64 frames, and divides by the frames. Check 1
compares direct light alone, 256 paths, with exact values the CPU works out through the same camera; check 2 compares
two references of 2,048 paths, with roulette and without; the one with roulette is written back into part 12 for the
picture; and after the frames, check 3 compares each panel with it. Checks 1 and 2 are judged: the app stops with exit code 1, before any picture, when check 1's means are more than
0.5% apart or check 2's more than 0.03%. Check 3 is printed for you to read.

@idea
With bounces, no formula gives a pixel's value, so each check takes a part where one does, or compares the renderer
with itself where only the noise may differ, or the fast answer with the slow one (Step 2's figure). Direct light is
the part with a formula: a sum over the 32 lights at the first [[surface]], each hidden only where the box stands between
a floor point and the light. The CPU follows the shader's camera exactly, ray by ray, so the two can be compared
pixel by pixel. Two of them the app judges itself, because the picture cannot see what they
see: roulette not divided [[moves]] the reference by 0.14%, a fraction of one level of 255 (Step 4). Their tolerances are far
from what a right renderer gives: over 20 references with other random numbers, check 1 stayed within 0.075% and
check 2 within 0.004% (Step 3).

@figure checks

@rules
== The references
a reference(mode, bounces, frames): part 12 (floats 12 × 16,384 to 13 × 16,384) set to 0; for frames in groups of 64, one submit each of pass 0 with that mode and those bounces for each frame of the group; then part 12 copied out and each value divided by `frames` | the shader sums into part 12 (Step 9). In submits of 64: a driver may stop a single submit that runs for seconds (on Windows, the graphics driver's timeout), and 2,048 frames in one could on a slow device. Not verifiable here: the course's GPU has no such limit, and no submit was timed. Not divided, check 1 compared the sum of 256 frames with the exact values and stopped the app (`renders/variants.out`, lines 104 to 120).
== Check 1
the exact values, in double, for each of the 128 by 128 pixels: the camera of Step 9, the ray through the pixel's centre; the floor at t = −eye.y / d.y when d.y is below 0; the box, x −0.5 to 0.5, y 0.25 to 0.55, z −0.35 to 0.35, by the slab test, the nearer hit winning; on the box the normal of the face hit (the point in the box's unit coordinates, (x / 0.5, (y − 0.4) / 0.15, z / 0.35), its largest coordinate's axis and sign), on the floor (0, 1, 0); for each of the 32 lights, Step 6's table: l = the light less the point; skipped when n · l is 0 or below, and for a floor point when the box lies between (the slab test along l, t from 0 to 1); else (0.5 / π) × power × n · l / \|l\| / \|l\|² | Step 2: with direct light alone the exact values exist. The box is convex, so it cannot hide its own faces from a light; a face turned away is skipped by n · l.
check 1: `reference(1, 1, 256)` against them: the root mean square difference, the two means and their ratio, printed; more than 0.5% apart, "Check 1 failed: direct light is more than 0.5% from the exact values" and exit code 1 | over 20 references with other random numbers check 1 stayed between −0.075% and +0.063% (`renders/streams.out`, line 252). Every normal pointing up, it stopped the app at stage 4 (lines 30 to 46); so did the shader's camera aimed along Lesson 147's line, since the CPU's camera is aimed at the target (lines 198 to 214), and the reference not divided by its frames (lines 104 to 120).
== Check 2 and the picture's reference
check 2: `reference(1, 8, 2048)` and `reference(3, 8, 2048)`, with and without roulette; the two means and how far apart in per cent, and the root mean square difference, printed; more than 0.03% apart, "Check 2 failed: roulette changed the mean by more than 0.03%" and exit code 1; then the first copied back into part 12 | the two share their random numbers, so a right roulette changes only the noise: −0.0039% to +0.0021% over 20 references (`renders/streams.out`, line 252). Not divided by the survival chance, −0.14% (Step 4): the app stopped at stage 4 (lines 11 to 29). The 0.03% is Step 4's tolerance. Part 12 is what pass 3 shows as the reference panel.
== Check 3
check 3, after the frames: for the panels one frame (top left), 8 frames (top right) and denoised (bottom left), each pixel's byte over 255 against the reference with roulette: the root mean square difference and the mean, printed | Step 3: how far each panel is from the converged answer, 0.1238, 0.0455 and 0.0080 here.

@checks `RunApps` still stops at stage 3: no shader yet. From Step 9 on, a failed check 1 or 2 stops stage 4, with exit code 1 and its line in the log.

@hint
`std::array<double, 3>` with small lambdas for subtraction, dot, normalise and cross keeps the CPU's camera readable.
The slab test intersects the ray with the three pairs of planes and keeps the latest entry and the earliest exit.
`std::fill`, `std::copy`. The trap: the CPU's camera must be the shader's to the last sign: up is right × forward, and
the image's y runs down.

@pseudo
reference(mode, bounces, frames):
    fill floats[12N .. 13N) with 0
    for f0 from 0 to frames in steps of 64:
        submit: for f from f0 to min(frames, f0 + 64) - 1:
                    dispatch(cb, 0, f, mode, bounces)
    r = a copy of floats[12N .. 13N); each value /= frames; return r
kLights = Step 6's 32 lights (x, y, z, power)
the camera, in double: eye (0.3, 1.6, 2.2), target (0, 0.2, 0)
    fw = normalize(target - eye); rt = normalize(cross(fw, (0, 1, 0)))
    up = cross(rt, fw); tf = tan(25 degrees)
boxHit(o, d, tmin, tmax): the slab test on x -0.5..0.5, y 0.25..0.55,
    z -0.35..0.35; the entry t, or -1 when the ray misses
for each pixel (x, y) of 128 x 128:
    u = (2 * (x + 0.5) / 128 - 1) * tf; v = (1 - 2 * (y + 0.5) / 128) * tf
    d = normalize(fw + u * rt + v * up)
    t = -eye.y / d.y if d.y < 0, else 1e30; n = (0, 1, 0)
    tb = boxHit(eye, d, 1e-9, t); if tb > 0: t = tb; on the box
    p = eye + d * t
    on the box: q = (p.x / 0.5, (p.y - 0.4) / 0.15, p.z / 0.35)
        n = the axis of q's largest |coordinate|, with its sign
    L = 0
    for each light k: l = light - p; c = dot(n, l)
        c <= 0: skip
        a floor point and boxHit(p, l, 1e-9, 1) > 0: skip
        L += 0.5 / pi * power * c / |l| / |l|^2
    exact[y * 128 + x] = L
r = reference(1, 1, 256): print the rms of r - exact, the two means and
    their ratio less 1 in per cent
    more than 0.5% apart: Fail with
    "Check 1 failed: direct light is more than 0.5% from the exact values"
refRR = reference(1, kBounces, kRefFrames)
refNoRR = reference(3, kBounces, kRefFrames)
print the two means, how far apart in per cent, the rms difference
    more than 0.03% apart: Fail with
    "Check 2 failed: roulette changed the mean by more than 0.03%"
copy refRR into floats[12N ..)
... the frames, as Step 7 ...
for the panels one frame, 8 frames, denoised: each pixel's byte / 255
    against refRR: print the rms difference and the mean

@mine

@seen The same as after Step 7: stage 3 finds no shader yet. Step 9 writes `shader.comp`.

## Step 9 · One path a pixel {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel. In pass 0 each invocation of the 128 by
128 panel traces one path from Lesson 147's second eye: direct light at every [[surface]] it reaches, a cosine-weighted
bounce carrying the albedo, and Russian roulette from the second bounce. In a reference (mode 1 or 3) it adds the
path's light to the reference image; in a frame (mode 0) it accumulates it as Lesson 152 does, and keeps the path, the
depth and the normal. In pass 3, each invocation of the 256 by 256 image writes its pixel from the panel it falls in.
Passes 1 and 2 stand in for the [[filter]] for now: they carry the mean across unchanged. Its declarations are Step 6's
contract.

@idea
Every part of this shader was a lesson of its own (Step 1's figure); here they meet in one loop. A path is a camera
ray, then at every [[surface]] the same two [[moves]]: add the light that comes straight from the lights, seen through
`throughput`, then bounce, multiplying `throughput` by what the [[surface]] keeps. Roulette is the one place where the
shader chooses to stop a path that is still hitting things, and the division by the chance of surviving is what keeps the mean unchanged (Step 4). What is new is
the box's sides: a [[surface]] that does not face up, so the normal must come from the face the ray hit, and every light's
cosine is taken with it. The figure is the path.

@figure path

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 6 and Lesson 146's 32 lights; the file `shader.comp` beside `main.cpp` | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 215 to 227). Stage 3's one check, "One path tracer, from camera ray to shadow ray", looks for `OpRayQueryInitializeKHR`.
the thirteen images of 16,384 floats, at multiples of 16,384 from the buffer's start; the reference's sum at part 12, the contract (Step 6); the rest in the shader's own order, the reference's being the path, the depth, the normal's three, the mean, the mean square, the history's length, ping, pong and the two variance images | the app clears part 12, divides it and writes the reference back there (Step 8).
== The camera, and what a ray meets
the camera ray of pixel (x, y) of the 128 by 128 panel: from the eye (0.3, 1.6, 2.2), with forward the direction to (0, 0.2, 0), right the cross product of forward and (0, 1, 0) normalised, up the cross product of right and forward; the direction forward + (2 × (x + 0.5) / 128 − 1) × tan 25° × right + (1 − 2 × (y + 0.5) / 128) × tan 25° × up, normalised | Step 1: a 50-degree [[view]], aimed at the target. The app's check 1 casts the same rays on the CPU, so the two must agree (Step 8).
a trace from o along d: one ray query, opaque, cull mask 0xFF, tMin 0, tMax 100, proceeded to the end; nothing committed: −1, normal (0, 1, 0); the floor (custom index 0): its distance, normal (0, 1, 0); the box: its distance, and the normal of the face hit, the hit point in the box's own unit coordinates, (p − (0, 0.4, 0)) / (0.5, 0.15, 0.35), its largest coordinate's axis, signed | Step 1. Every normal up instead: check 1 came out +1.24%, the reference 0.1881 (lines 30 to 46).
each [[surface]] point: the hit [[moved]] off by your `OffsetRayOrigin` port with the [[surface]]'s normal | every ray from it starts at tMin 0 (Lesson 130).
== Direct light
a light's contribution at p with normal n: (0.5 / π) × power × max(n · d, 0) / \|d\| / \|d\|², d the light less p; its visibility: a ray query toward it, opaque and ending at its first hit, tMax \|d\| × (1 − 1e-4) | Lesson 146's, with the face's own normal in place of (0, 1, 0).
direct light at a point: 8 candidates, each a light min(⌊u × 32⌋, 31) with target c_k and weight c_k × 32, kept when the next u × the sum is below the weight; then c × V × the sum / (8 × the target kept) for the light kept, 0 when no target kept is above 0 | Lesson 146's RIS with 8 candidates and one shadow ray (Lessons 145 and 146).
== The path
a cosine-weighted direction about a normal n: a tangent t, the cross product of n and (0, 1, 0) when \|n.y\| is below 0.9, else of n and (1, 0, 0), normalised; b = n × t; from two numbers r and u, φ = 2π u; the direction t cos φ √r + b sin φ √r + n √(1 − r), normalised | about any normal, not only (0, 1, 0): the box's sides. Its pdf is cos θ / π, which cancels the BRDF's cosine and 1 / π, so a bounce only multiplies by the albedo (Lessons 134 and 135).
the path of pixel (x, y) and frame f: the stream `PixelRng(x, y, 128, f)`; the camera ray; its distance and normal kept as the pixel's depth and normal; radiance 0, throughput 1; for each [[surface]] reached while fewer than `maxBounces` and the ray hit: radiance += throughput × direct light; stop at the last [[surface]]; throughput × the albedo, 0.5; then a new ray from the point along a cosine-weighted direction about its normal | `maxBounces` counts the [[surfaces]] a path may reach (Step 1). Without the albedo: the reference 0.1932, its shadow 0.1578 (lines 47 to 93).
Russian roulette, from the second bounce on (the bounce counter at 1 or more) and only when the mode is not 3: survive = min(throughput × 4, 0.95); the path ends when the next u is not below it; else throughput is divided by it | Lesson 142. Not divided, the mean fell 0.14% (Step 4), and check 2 sees it: the app stopped at stage 4 on "Check 2 failed" (lines 11 to 29). Mode 3 is the reference without roulette that check 2 compares with.
== The passes
pass 0 with mode 0: the path for frame `value`; with mode 1 or 3: for frame `value` + 100,000, its light added to part 12 at this pixel, and return | the references' numbers are apart from the frames', so that check 3 compares independent renders; and modes 1 and 3 take the same `value` + 100,000, because check 2's 0.03% needs the two references to draw the same numbers until roulette's first draw: seeded apart, a renderer right in every other way came to −0.0154% to −0.0278% over four runs (measured by the review, 12 November), at the edge of the tolerance. With the frames' own numbers all eight passed (lines 178 to 187): checked only by reading it.
pass 0 with mode 0: the accumulation of Lesson 152, n, alpha = max(1 / (n + 1), 0.2), the mean and mean square, the length; and the path's value, the depth and the normal's three components stored | the history Step 10's passes read. The buffer is zeroed by the CPU (Step 7), so frame 0 starts from 0 either way.
passes 0 to 2: an invocation outside the 128 by 128 panel returns | the app dispatches 256 by 256 for pass 3's sake (Step 7).
pass 3: each pixel of the 256 by 256 image from its panel, (x, y) / 128, at (x, y) mod 128: top left the last frame's path, top right the mean, bottom left the passes' result (pong when the value is odd, else ping), bottom right part 12; grey, alpha 1 | Step 1's four panels; the checks read them there (Step 5).
for now, pass 1: ping = the mean; pass 2: its source image copied into its destination | Step 10 makes them the [[filter]]. Until then the denoised panel shows 8 frames, undenoised.

@checks `RunApps` runs the app from this step on, and checks 1 and 2 must hold at stage 4. Seven of the eight picture checks pass already: everything but the denoised panel's spread, which wants the [[filter]]. With the passes only copying, that panel is 8 frames accumulated, as noisy as the top right one; Step 10 brings it down.

@hint
Your Lesson 152 shader has the camera's eye and ray query, `OffsetRayOrigin`, the PCG functions, `Contribution`,
`Visible`, the reservoir loop and the accumulation; Lesson 147's had the eye; Lesson 142's the roulette. `sign()` gives
±1 of a coordinate. The trap: the normal at the box is the face's, and the cosine of every light, and of the bounce,
is taken with it.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the declarations of Step 6; Lesson 146's kLights
kPi = 3.14159265358979; kAlbedo = 0.5; kSigmaLuminance = 4.0
kSigmaNormal = 128.0; N = 128 * 128
kSample = 0; kDepth = N; kNormal = 2N; kMean = 5N; kSquare = 6N;
    kLength = 7N; kPing = 8N; kPong = 9N; kVarPing = 10N; kVarPong = 11N;
    kReference = 12N
kB3 = (1/16, 1/4, 3/8, 1/4, 1/16)
PcgHash, NextUint, NextFloat, PixelRng, OffsetRayOrigin: as before
kEye = (0.3, 1.6, 2.2); kTarget = (0, 0.2, 0)
CameraDirection(px):
    f = normalize(kTarget - kEye); r = normalize(cross(f, (0, 1, 0)))
    u = cross(r, f); t = tan(radians(25))
    return normalize(f + (2 * (px.x + 0.5) / 128 - 1) * t * r
                       + (1 - 2 * (px.y + 0.5) / 128) * t * u)
Trace(o, d, out n):
    a ray query: Opaque, 0xFF, o, tMin 0, d, tMax 100; to the end
    nothing committed: n = (0, 1, 0); return -1
    t = the committed distance
    custom index 0: n = (0, 1, 0); return t
    p = (o + d * t - (0, 0.4, 0)) / (0.5, 0.15, 0.35); a = abs(p)
    n = (sign(p.x), 0, 0) if a.x is the largest,
        else (0, sign(p.y), 0) if a.y >= a.z, else (0, 0, sign(p.z))
    return t
Contribution(p, n, k): d = kLights[k].xyz - p; d2 = dot(d, d)
    return kAlbedo / kPi * kLights[k].w * max(dot(n, d), 0) / sqrt(d2) / d2
Visible(p, k): as Lesson 152's
DirectLight(p, n, inout state): weightSum = 0; keptTarget = 0; kept = 0
    for i below 8:
        k = min(uint(NextFloat(state) * 32), 31)
        target = Contribution(p, n, k); w = target * 32; weightSum += w
        if NextFloat(state) * weightSum < w:
            kept = k; keptTarget = target
    return Contribution(p, n, kept) * Visible(p, kept) * weightSum
           / (8 * keptTarget) if keptTarget > 0, else 0
CosineAround(n, inout state):
    r = NextFloat; phi = 2 * kPi * NextFloat; s = sqrt(r)
    t = normalize(cross(n, (0, 1, 0)) if |n.y| < 0.9,
                  else cross(n, (1, 0, 0))); b = cross(n, t)
    return normalize(t * cos(phi) * s + b * sin(phi) * s + n * sqrt(1 - r))
Path(px, frame, out depth, out normal):
    state = PixelRng(px.x, px.y, 128, frame)
    o = kEye; d = CameraDirection(px); t = Trace(o, d, n)
    depth = t; normal = n; radiance = 0; throughput = 1
    for bounce from 0, while bounce < maxBounces and t >= 0:
        p = OffsetRayOrigin(o + d * t, n)
        radiance += throughput * DirectLight(p, n, state)
        if bounce + 1 >= maxBounces: stop
        throughput *= kAlbedo
        if bounce >= 1 and mode is not 3:
            survive = min(throughput * 4, 0.95)
            if NextFloat(state) >= survive: stop
            throughput /= survive
        o = p; d = CosineAround(n, state); t = Trace(o, d, n)
    return radiance

main:
    px = global id .xy
    if pass is 3:
        if outside 256 x 256: return
        panel = px / 128; lp = px % 128; i = lp.y * 128 + lp.x
        value = img.v[kSample + i] at panel (0, 0); kMean + i at (1, 0);
                (kPong if value is odd, else kPing) + i at (0, 1);
                kReference + i at (1, 1)
        imageStore(frame, px, (value as a grey, 1)); return
    if outside 128 x 128: return
    index = px.y * 128 + px.x
    if pass is 0:
        seed = value + 100000 if mode is not 0, else value
        x = Path(px, seed, depth, normal)
        if mode is not 0: img.v[kReference + index] += x; return
        accumulate as Lesson 152: n, alpha, mean, square, length
        img.v[kSample + index] = x; img.v[kDepth + index] = depth
        the normal's x, y, z at kNormal, kNormal + N, kNormal + 2N
        return
    if pass is 1: img.v[kPing + index] = img.v[kMean + index]; return
    src = kPing if value is even, else kPong; dst = the other
    img.v[dst + index] = img.v[src + index]           (pass 2, for now)

@mine

@seen Stages 3 and 4 pass: the shader traces, and the app's checks 1 and 2 hold. Stage 5 passes 7 of 8: the denoised
panel's spread fails at 0.1140, 8 frames and no [[filter]].

## Step 10 · The guided passes {think}

@job
`shader.comp` again: Lesson 152's [[filter]], now guided by normals too. Pass 1 copies each pixel's mean into ping and
works out its variance, averaged over the 3 x 3 around it on the same [[surface]]. Pass 2, told its iteration by the value,
is one a-trous iteration of the 5 x 5 kernel with gaps of 2 to the iteration over the 128 by 128 panel, each tap
weighed by depth, by normal and by brightness, and it passes on the variance of what it made. The variance guide is
this step's technique; it is checked in Lesson 152, and here, where the noise of 8 frames is larger than its work,
no check can see it on every stream (Step 3). The depth weight's gradient is what this step's check sees.

@idea
This is Lesson 152's band D with three passes, and with two differences, both because the camera now looks down at an
angle at a box. Depth changes steadily across the floor, so the depth weight expects a change of 0.02 a pixel instead
of none. And the box's faces meet at edges where depth may not jump, but the normal does, so a tap whose normal turns
away counts for little. The brightness guide is Lesson 152's: it is the one that sees the shadow, which has neither an
edge in depth nor in its normal (Step 4).

@rules
the depth weight: exp(−\|z_p − z_q\| / max(0.02 × the tap's distance, 1e-4)); the normal weight: max(n_p · n_q, 0) to the power 128 | Lesson 151's depth weight with a gradient of 0.02, and its normal weight (Lesson 151, Step 9). The camera looks down at the floor at an angle, so its depth changes by about 0.02 a pixel: with a gradient of 0, the depth weight refused the floor's own taps, and the denoised panel's spread came out 0.1138, 7 of 8 (`renders/variants.out`, lines 147 to 167). Without the normal weight all eight passed (lines 168 to 177): it works at the box's edges, which no check here reads, so it is checked only by reading it.
pass 1: the mean copied into ping; the variance, over the 3 x 3 taps inside the panel, each weighed by the B3-spline's [dx + 2] × [dy + 2] × the depth weight × the normal weight, of max(mean square − mean², 0), over the weights, into the first variance image | Lesson 152's prefilter (Lesson 152, Step 10), with the normal weight.
pass 2, iteration i: from ping into pong when i is even, else back; 5 x 5 taps at (dx, dy) × 2^i inside the panel, each weighed by the B3-spline × the depth weight × the normal weight × exp(−\|c_p − c_q\| / (4 × √max(var_p, 0) + 1e-4)); the value the sum of w × c over the sum of w; the variance the sum of w² × var over (the sum of w)² | Lesson 152, Step 10. Without the brightness weight all eight passed (lines 94 to 103), and so did the variance not carried (lines 137 to 146): no window of the denoised panel tells the guide from none on every stream (Step 3), so here both are checked only by reading them; Lesson 152's band D checks them.

@checks The last check passes: the denoised panel's spread. The shadow and the box's top were inside their wide ranges already (Step 3).

@hint
Your Lesson 152 shader's passes 1 and 2, with the band test gone (one panel of 128 by 128), the iteration count gone
(every pixel runs all three), and the normal weight multiplied in. The normals are three images: x, y and z.

@pseudo
NormalWeight(a, b): na, nb = the normals at a and b (three images each)
    return pow(max(dot(na, nb), 0), kSigmaNormal)
DepthWeight(zp, zq, distance): exp(-|zp - zq| / max(0.02 * distance, 1e-4))

in pass 1:
    sum = 0; weights = 0
    for dy in -1 to 1, for dx in -1 to 1:
        q = px + (dx, dy); outside 128 x 128: skip
        w = kB3[dx + 2] * kB3[dy + 2] * DepthWeight(depth at index,
            depth at q, length((dx, dy))) * NormalWeight(index, q)
        m = the mean at q; sum += w * max(the square at q - m * m, 0)
        weights += w
    img.v[kPing + index] = the mean; img.v[kVarPing + index] = sum / weights
in pass 2, iteration i (value):
    src, dst as before; vsrc = kVarPing if i is even, else kVarPong;
    vdst = the other
    step = 1 << i; cp = img.v[src + index]; vp = img.v[vsrc + index]
    sum = 0; weights = 0; vsum = 0
    for dy in -2 to 2, for dx in -2 to 2:
        q = px + (dx, dy) * step; outside 128 x 128: skip
        w = kB3[dx + 2] * kB3[dy + 2]
            * DepthWeight(depth at index, depth at q,
                          length((dx, dy)) * step)
            * NormalWeight(index, q)
            * exp(-|cp - src at q|
                  / (kSigmaLuminance * sqrt(max(vp, 0)) + 1e-4))
        sum += w * src at q; vsum += w * w * vsrc at q; weights += w
    img.v[dst + index] = sum / weights
    img.v[vdst + index] = vsum / (weights * weights)

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 154           # Linux: ./RunApps.sh 154
```

**Done when** all five stages pass, and check 3 reads as Step 3's. Checks 1 and 2 the app has judged already: had
either failed, stage 4 would have stopped with its line. `RunApps` does not print the checks when the app passes: they
are in `apps/lesson154/build/run.log`. The reference app's, from a real run here (lines 8 to 17 of its run.log):

@terminal renders/app-checks.out 1-10

Compare check 3's numbers with Step 3 by eye; nothing does it for you. `RunApps` was run here on Linux, with the course's
GPU, which is a CPU emulating one: the reference app passed all five stages, 8 of 8 (12 November). The measurements
are exact about that device, and on yours the numbers should come out close, which is worth checking. `RunApps.bat`
passed all five stages of the reference app on Windows, with an AMD Radeon RX 9070 XT, on 10 November; that run
predates this lesson's judged checks 1 and 2, its wider ranges, the move of the shader out of the folder for you to
write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
This is the structure of a real-time path tracer: a path a pixel or fewer, next event estimation with resampled light
selection, roulette, temporal accumulation and a guided spatial [[filter]]. Renderers that ship add what this capstone
leaves out: reservoirs reused across pixels and frames (Lessons 148 and 150), a [[moving]] camera reprojected (Lesson 147),
and often a learned denoiser running on matrix hardware (Lesson 153).
@end

# Where this shows up next

- The end of Part 6. The maths days and the review that close it are on the map.
