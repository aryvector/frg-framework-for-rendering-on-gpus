lesson: 152
title: Spatiotemporal filtering
emoji: 🎚️
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 151, about ten minutes. A colleague's blur turns a flat grey image dark at its corners. Before
you open a hint, say what the weights of the taps that exist at a corner add up to.

@fixit 151a

# Before you start

@outcome
SVGF's essentials, in one shader: each pixel **accumulates** its estimates over frames, a running mean and a running
mean of the square, so that it knows its own **variance**, how noisy it is; then a-trous passes guided by depth **and
by brightness**: a neighbour that differs from this pixel by more than its noise explains counts for little. That stops
the blur at a shadow's edge, which depth cannot see. Lesson 146's floor, box and 32 lights over 8 frames, four bands:
no [[filter]], 3 passes by depth, 3 by depth and variance, 5 by both. Measured first, with five mistakes and over 200
streams of other random numbers; then you write all of it: the app, Lesson 148's with a buffer of images and fifteen
dispatches, and its shader, the accumulation first, then the passes by depth, then the variance and its guide.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Accumulating, and knowing the noise {background}

Lesson 151 filtered one frame. Most frames look like the one before, so a pixel can average its own estimates over
time first, without blurring anything: the camera here does not move, so each pixel's history is its own, and with
motion Lesson 147's reprojection would find it. Alongside the mean, each pixel keeps the mean of its estimates'
squares:

@figure accumulate

The mean square is what makes this more than an average. `E[x^2] - E[x]^2` is the variance of the pixel's estimates:
how far apart they scatter, so how much of any difference between this pixel and its neighbour could be noise.
Before the [[filter]] starts, that variance is averaged over the 3 x 3 pixels around it on the same [[surface]], since 8
frames give only a rough figure for one pixel.

Two things about these numbers, worked out from the alphas in the figure:

- **The mean is less noisy than one estimate.** After 8 frames the first five estimates count 0.1024 each in the mean
  and the last three 0.128, 0.16 and 0.2; their squares add up to 0.1344, so the mean has 0.1344 of one estimate's
  variance, as though 7.4 frames had been averaged equally (8 would give 0.125). The 20% floor costs that little here,
  where nothing [[moves]]; it is there so that a history can follow a change.
- **The variance is one estimate's**, how far a single frame's `x` strays, not the mean's. The guide in Step 2 uses that
  larger figure, as SVGF does; Step 3 measures what it allows.

## Step 2 · Brightness as a guide {background}

@figure guide

A neighbour whose value differs from this pixel's (in the [[filter]]'s first iteration their means; after that, what the
iteration before made) by far more than this pixel's noise is showing something else, a shadow's edge, and its weight is
cut: `exp(-|c_p - c_q| / (4 x sqrt(var_p) + 1e-4))`, multiplied into Lesson 151's
depth weight. The 1e-4 keeps a pixel with no noise at all from dividing by 0.

## Step 3 · Measured: four bands, and the shadow {background}

The reference app's `shader.comp` does its work in four passes, one dispatch each, told which by a push constant:

- **pass 0** renders one estimate a pixel and accumulates it: once a frame, 8 frames;
- **pass 1** starts the [[filter]]: it copies each pixel's mean and prefilters the variance over 3 x 3;
- **pass 2** is one a-trous iteration, run five times; the bands' "3 passes" and "5 passes" count these iterations, and
  bands B and C copy their image unchanged in the last two;
- **pass 3** writes the picture.

Measured: each band's mean and spread taken as `RunApps`' checks take them, its error against Lesson 146's exact values,
and its mean over a window in the box's shadow on the floor, band columns 32 to 43, rows 89 to 100
(`renders/measure152.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-11

@image 152-given.png,152-novariance.png Left: the reference app's shader. Right: the variance guide off. Bands A to D, left to right.

- **Accumulation alone**, band A: 0.0438 off the exact values a pixel, against one frame's 0.120 (case 4 in Step 4,
  each frame replacing the last); mean 0.2586, the exact mean. 0.120 times the square root of Step 1's 0.1344 is 0.0440.
- **By depth**, band B: 0.0101, but the shadow window came out 0.1584 against an exact 0.1459, 8.6% too bright: the
  lit floor beside the shadow, at the same depth, was averaged in.
- **By depth and variance**, band C: 0.0077, the lowest, and the shadow 0.1501.
- **Five passes**, band D: 0.0105, and the shadow 0.1550. The variance guide softens what wider passes cost, but does
  not remove it: three passes did better than five. (Without the guide, Step 4's case 2, five came out 0.0257 against
  three's 0.0098.)

The validation layer reported nothing.

Where band C's guide does its work, the same program measured it in the shadow window, one iteration at a time: the
noise scale each pixel's guide divides by, `4 x sqrt(var_p) + 1e-4`, and the taps on the brighter floor next to the
shadow:

@terminal renders/make.out 42-49

- **Iteration 1** meets no brighter tap: none of its taps, 1 and 2 pixels away, is 0.05 brighter. Its 4 x noise, 0.546,
  the scatter of single estimates, would have forgiven one that was: exp(-0.05 / 0.546) is 0.91.
- **Iteration 2**: the variance passed on is smaller, 4 x noise 0.152, but the brighter taps, 2 and 4 pixels away, differ by
  0.075, none of them by more than 4 x noise: their brightness weight is still 0.61.
- **Iteration 3**, taps 4 pixels apart: 4 x noise is down to 0.043, and the brighter taps differ by 0.066; the 589 of
  them count 0.23 on average, and 538 differ by more than 4 x noise. Here, for the first time, most of the brighter floor is
  refused, and it can be because each iteration passed on the variance of what it made.

Your shader will not draw the reference's random numbers, so each check is a range that must hold for any correct
shader. The same program measured each check's value over 100 other frame offsets of Lesson 139's PCG, 100 streams of
another generator, and the reference's own picture rounded down and then up to its 8 bits, which the specification
allows a GPU (`renders/streams.sh`; every run is in `renders/streams.out`). The columns are the checks in expected.spec's order: band
A's mean, the four shadow windows, band C's mean, the spreads of A, C and D, and the box edge:

@terminal renders/streams.out 208-212

@terminal renders/streams.out 236-246

Each line of the second block is one check over the 200 streams: the range it allows, the range the streams' values
covered, their mean and standard deviation, and how many standard deviations the nearer end of the range is from that
mean, first as measured and then with the mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it. The
shadow window is the trouble: 144 pixels, and its mean [[moved]] by a standard deviation of 0.0028 to 0.0046 from one
stream to the next. The ranges were once set from one stream, 0.140 to 0.1535 for band C's window, and 74 of these 200
correct streams failed it (the first run is kept in `renders/streams-first.out`). Wide enough for every stream, the
windows of bands A to C now check that the shadow is there; they cannot see band B's blur, 0.0054 brighter than band
C's on average, under two standard deviations. Band D's window can see the guide: without it, 0.2138, against 0.1550
with it (0.1553 on average over the 200 streams). The last line is a check added for the depth weight (Step 5). Every nearer end is now at least 7.0 standard
deviations away once rounding is counted.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 12-41

| The change | What it shows |
|---|---|
| the variance guide off | band D's shadow 0.2138: washed out by the lit floor |
| the variance not carried through the passes | the same, 0.2133 |
| no accumulation: each frame replaces the last | bands A, C and D as noisy as one frame, 0.12 off |
| the variance E[x^2] - E[x] | bands C and D 0.043 off: nearly as noisy as band A |
| the guide dividing by the variance, not its root | bands C and D 0.025 off: too strict |

- **Not carried**: each iteration must know the noise of the image it reads. The first reads the accumulated mean; the
  second reads what the first made, already less noisy. Passed on unchanged, the variance stays in every iteration
  what pass 1 made of it, the scatter of single estimates (in the window, 4 x noise stays iteration 1's 0.546 above),
  so later, wider iterations forgive differences the noise no longer explains, and the shadow fills in as though the
  guide were off.
- **No accumulation**: the mean and the mean square are the last frame's `x` and `x x x`, so the variance is 0. Every
  tap that differs at all is refused, and bands C and D come out as noisy as one frame. Band B, guided by depth alone,
  came out 0.0127 off.
- **A square missing**: for an estimate between 0 and 1, `x x x` is less than `x`, so where a pixel's estimates are
  all below 1, `E[x^2] - E[x]` is negative and the `max` with 0 makes it 0. Bands C and D came out 0.0426 and 0.0431
  off, nearly band A's 0.0438: the guide refused nearly every tap, as with no accumulation, but the means are still
  the 8 frames'.
- **Not the root**: a variance below 1 is smaller than its square root, so the guide expects less noise than there is
  and refuses taps that differ only by noise.

## Step 5 · What the app does, and its mistakes {background}

Lesson 148's app with a buffer of 9 x 32,768 floats in place of the reservoirs, filled with the float 1.0 before frame
0, and fifteen dispatches. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 10 of 10 | |
| the variance guide off | stage 5, 9 of 10 | band D's shadow 0.2138 |
| the variance not carried through the passes | stage 5, 9 of 10 | band D's shadow 0.2133 |
| no accumulation | stage 5, 7 of 10 | band A's spread 0.1424 |
| the variance E[x^2] - E[x] | stage 5, 8 of 10 | bands C and D's spreads 0.0879 and 0.0874 |
| the guide dividing by the variance | stage 5, 8 of 10 | bands C and D's spreads 0.0803 and 0.0796 |
| the sum not divided by the weights | stage 5, 4 of 10 | band C 0.1104; band D's shadow 0.0114 |
| the depth weight left out | stage 5, 9 of 10 | the box's top along its edge 0.3283 |
| no shadow ray: every light seen | stage 5, 1 of 10 | the shadow windows 0.2804 to 0.2861 |
| a finished band's later passes not copying | stage 5, 7 of 10 | band A white, 1.0000: it shows the fill |
| the seed without the frame | stage 5, 7 of 10 | band A's spread 0.1420: every frame the same estimate |
| one frame, not 8 | stage 5, 7 of 10 | band A's spread 0.1420 |
| the frames numbered 1 to 8, never 0 | stage 5, 1 of 10 | band A 0.3191: the history read the fill |
| the images not written into the set | stage 4 | VUID-vkCmdDispatch-None-08114 |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the output told 4 passes, not 5 | passes, 10 of 10 | band D shows its fourth pass |
| no barrier after any dispatch | passes, 10 of 10 | the picture the same to the byte; no hazard reported |
| the buffer not filled | passes, 10 of 10 | a correct shader never reads the fill |
| the buffer not filled, and the frames numbered 1 to 8 | passes, 10 of 10 | |
| the buffer filled with 0, and the frames numbered 1 to 8 | passes, 10 of 10 | |
| taps from other bands | passes, 10 of 10 | |
| alpha without its floor of 0.2 | passes, 10 of 10 | |
| the variance not prefiltered: the pixel's own | passes, 10 of 10 | |

A check and the fill were added for two mistakes that once passed. The depth weight left out passed all nine of the
old checks: the
shadow lies on the flat floor, where depth changes nothing. Its work is at the box's edges, so a check now reads band
B's box top along its left edge, columns 80 to 82, rows 44 to 84: 0.4096 with the depth weight, 0.3283 without, the
floor's taps poured onto the top. And the frames numbered from 1 read a history nothing had written: Vulkan leaves
new memory's contents undefined ("When memory is allocated, its contents are undefined"), and what it held here passed. So the app fills the buffer with the float 1.0 first, as Lesson
148's fills its reservoirs: a history read before it is written is then one frame long, of value 1, on every GPU, and
pulls the first real frame halfway up. Three rows show the fill is what makes it visible: filled with 0, the frames from 1 passed, since a
length of 0 makes the first frame replace what is there; not filled, they passed too, since what the memory held here
did no harm.

Nine changes pass, and the picture cannot tell you about any of them:

- **Told 4 passes**: pass 3, the output, reads the image the fourth a-trous iteration wrote. Bands B and C ran 3
  iterations, and the iterations after their last copy the image unchanged, so they are right either way; band D shows 4
  iterations' result in place of 5, which the checks cannot tell apart.
- **No barrier**: as in Lesson 148, the picture came out the same to the byte, and the validation layer reported
  nothing, though `RunApps` runs every app with synchronization validation on (Lesson 109). Run on its own with the same
  setting, the app without its barriers again reported nothing, while a control, the frame copied out without its layout
  transition, was reported as `SYNC-HAZARD-READ-AFTER-WRITE` (`renders/syncval.sh`, `renders/syncval.out`). The barriers
  are still required: without them Vulkan does not promise that a dispatch sees the writes of the one before.
- **The fill left out**: a correct shader never reads what the fill wrote, so nothing changes; the fill is there for
  the shader that does.
- **Taps from other bands**: every band is the same picture of the same floor, so a tap across a band's edge reads the
  other end of the floor, with the same depth and a value close to this pixel's; 4,266 pixels [[moved]], by at most 6 levels
  of 255 (`renders/make.out`, lines 50 to 57). In a real image it would blur across whatever lies there.
- **No floor on alpha**: a plain average of all 8 frames is even less noisy here; the 20% floor is for a history that
  must follow a change, and nothing changes in this scene.
- **The variance not prefiltered**: each pixel's own variance from 8 frames is rougher than the 3 x 3 average, but no
  check here can tell the two apart.
- **The gaps left out**, taps 1 apart in every iteration: all ten passed, spreads 0.0759 to 0.0766; no check here can
  see how far the [[filter]] reaches.
- **Band D with 3 iterations**, not 5: shadow 0.1526, spread 0.0741, all ten passed.
- **Band B guided by brightness too**: its shadow 0.1546, all ten passed.

The last three were measured by the review (12 November); each is a rule all the same, checked only by reading it.

The checks' ranges come from 200 streams (Step 3), measured on the course's GPU; no other GPU has run this app.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson152/main.cpp` (new) | Lesson 148's app, with the buffer of images, its fill and fifteen dispatches | 7 |
| `apps/lesson152/shader.comp` (new) | one estimate a frame, accumulated; then the passes by depth; then the variance and its guide | 8, 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set, its push constants and the order of its dispatches, so it is the contract, given here
and in the README: the frame at set 0, binding 0, the scene at binding 1, a buffer of floats at binding 2, and two
`uint`s of push constants, the pass and a value whose meaning depends on the pass. The names are yours; the sets,
bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) buffer Images { float v[]; } img;
layout(push_constant) uniform PC { uint pass_; uint value; } pc;
```

The dispatches are the rest of the contract: pass 0 for frames 0 to 7, the value the frame; pass 1 once, the value 0;
pass 2 five times, the value the iteration, 0 to 4; pass 3 once, the value 5, how many iterations ran. How the shader
lays its nine images out in the buffer is its own affair; the app only sizes the buffer for nine. The 32 lights are
Lesson 146's table, the same 32 `vec4`s (Lesson 146, Step 6). Run `RunApps.bat 152` (Linux: `./RunApps.sh 152`)
before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 148 app: the same scene, device, frame, set and pipeline, with a buffer of nine images
of 32,768 floats at binding 2 in place of the reservoirs, filled with the float 1.0 before the first dispatch, and
fifteen dispatches in place of the loop of 8 frames of two. The frame the last dispatch writes goes to the file `--out`
names, with exit code 0; anything that fails is logged, and the program ends with another code. Until `shader.comp`
exists `RunApps` stops at stage 3, so for now it only has to build. `main.cpp` includes the engine headers whose names
it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app
has no `Pch.hpp`.

@idea
The app still never looks inside the buffer; it gives the shader the buffer and the order. The order is new: first 8
frames that each add one estimate to every pixel's history, then one dispatch that starts the [[filter]], five
iterations, and one that writes the picture, each told what it is by the pass and the value. Every dispatch reads what
the one before wrote, so a barrier follows each, as in Lesson 148; one small function that pushes, dispatches and
records the barrier keeps the fifteen the same. The fill is for the checks: a shader that reads a history nothing
wrote then reads a known, bright one, and fails, on any GPU. The figure is the dispatches.

@figure dispatches

@rules
== From Lesson 148
Lesson 148's app, renamed: the log category `Lesson152`, the program `lesson152`, the title "Spatiotemporal [[filtering]]"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8). No check reads the names.
the scene, the device, the functions, each build's barrier, the command pool for the graphics queue's family, the frame 256 by 128 `VK_FORMAT_R8G8B8A8_UNORM` and its read-back, the set's three bindings for the compute stage, the pipeline with the set's [[layout]] and 8 bytes of push constants, the plan `PlanPathTracer({256, 128}, 1, 1, local)` and its groups for every dispatch, as Lesson 148's | the same floor, box and lights (Lesson 146, Step 7). The pool's family is checked only by reading it: this GPU has one queue family (`VUID-vkQueueSubmit2-commandBuffer-03878`).
== The images
one buffer of 9 × 256 × 128 × 4 bytes, storage and transfer destination usage, device-local memory; binding 2 written with the whole buffer, offset 0 and `VK_WHOLE_SIZE`, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` | nine images of 32,768 floats (the figure). Not written into the set, stage 4 stopped on `VUID-vkCmdDispatch-None-08114` (`renders/variants.out`, lines 299 to 308).
before the first dispatch, the whole buffer filled with 0x3F800000, the bits of the float 1.0 (`vkCmdFillBuffer`, offset 0, `VK_WHOLE_SIZE`), then a barrier from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`'s `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute stage's `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` | a correct shader writes every image before it reads it, so the fill changes nothing for it: without the fill all ten passed (lines 429 to 438). It is there for a shader that reads a history nothing has written: device-local memory is not cleared, and filled, such a history is one frame long with a mean and a mean square of 1, on every GPU. Measured: the frames numbered 1 to 8 then made band A 0.3191, 1 of 10 (lines 319 to 428), where filled with 0 they passed (lines 449 to 458), since a length of 0 makes the first frame replace what is there, and not filled they passed too (lines 439 to 448): what the memory held here did no harm. The barrier from all transfer stages: Lesson 148 measured a synchronization hazard with the clear stage alone (Lesson 148, Step 7).
== The dispatches
after binding the pipeline and the set: a small function that pushes {pass, value}, dispatches the plan's groups and records Lesson 148's barrier, from the compute stage's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` | every dispatch reads what the one before wrote: each frame the history, each iteration the image the last wrote. Read and write after it: the next dispatch also writes where this one read or wrote. Left out, all ten passed, the same picture to the byte, and synchronization validation said nothing (Step 5): checked only by reading it.
then, in this order: pass 0 for the values 0 to 7; pass 1, value 0; pass 2 for the values 0 to 4; pass 3, value 5; then the frame's copy and the PNG as Lesson 148's | the contract (Step 6). Pass 0 starts a pixel's history at value 0: counted from 1, band A came out 0.3191 (lines 319 to 428). One frame instead of 8: band A's spread 0.1420, 7 of 10 (lines 256 to 298). Value 5 for pass 3: five iterations ran, and after an odd number the result is in pong (Step 9). Told 4, band D showed its fourth iteration and all ten passed (lines 246 to 255): checked only by reading it. Pass 1's value is not read; 0 is as good as any.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 148 app has everything but the buffer's size, the fill's word and the order. A lambda that captures the
command buffer, the pipeline's [[layout]], the groups and the barrier does the pushing, dispatching and barrier in one
call. `vkCmdFillBuffer` takes a `uint32_t`: 0x3F800000 is 1.0f's bits. The trap: the dispatches are not a loop of
frames and passes any more, but four runs of one pass each.

@pseudo
from your Lesson 148 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson152)
    Arguments("lesson152", "Spatiotemporal filtering")
    InstanceBuilder: SetApplicationName("lesson152")
images = BufferBuilder: size 9 * W * H * 4,
         STORAGE_BUFFER | TRANSFER_DST usage, DeviceLocal memory
    written at binding 2 in place of the reservoirs

ImmediateSubmit, recording:
    TransitionImage(frame, UNDEFINED -> GENERAL)
    vkCmdFillBuffer(images, 0, VK_WHOLE_SIZE, 0x3F800000)
    a barrier: ALL_TRANSFER, TRANSFER_WRITE
            -> COMPUTE, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
    bind the pipeline and the set
    between: COMPUTE, SHADER_STORAGE_WRITE
          -> COMPUTE, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
    dispatch(pass, value): push {pass, value}; dispatch the groups;
                           record between
    for frame in 0 to 7: dispatch(0, frame)
    dispatch(1, 0)
    for iteration in 0 to 4: dispatch(2, iteration)
    dispatch(3, 5)
    TransitionImage(frame, GENERAL -> TRANSFER_SRC_OPTIMAL)
    the copy; RecordHostReadBarrier, as Lesson 148
Invalidate; WritePng to --out

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · One estimate a frame, accumulated {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame. In pass 0,
once a frame, each invocation renders one noisy estimate of its pixel, Lesson 146's way, and adds it to the pixel's
history: a running mean, a running mean of its square, and the history's length; it also keeps the pixel's depth for
the passes. Every other pass, for now, writes the pixel's mean into the frame, so every band is band A, accumulation
alone. Steps 9 and 10 turn passes 1 to 3 into the [[filter]]. Its declarations are Step 6's contract.

@idea
The estimate is Lesson 146's, one reservoir of 32 candidate lights and one shadow ray; what is new is what happens to
it. A pixel keeps two running means, of its estimates and of their squares, and the weight of each new frame, alpha,
is what makes them a plain average for the first five frames and a 20% blend after (Step 1's figure). The first frame
must not blend into anything: there is no history yet, so it writes its estimate as it is, and the value pushed, the
frame, says which frame is the first. The mean square is unused until Step 10, where it becomes the variance.

@figure accumulate

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 6 and Lesson 146's 32 lights; the file `shader.comp` beside `main.cpp` | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 701 to 713). The app loads `shader.comp` and counts its groups from the size it declares, 32 by 16 of 8 by 8 here. Stage 3's one check, "Every frame traces its own noisy estimate", looks for `OpRayQueryInitializeKHR`, which any ray query compiles to.
the pixel: the global invocation [[id]]'s x and y, an invocation outside 256 by 128 returning at once; the band x / 64; the pixel's index y × 256 + x | the index of its value in each image. 256 by 128 is the groups exactly: the return is checked only by reading it.
the nine images, each 32,768 floats, at multiples of 32,768 from the buffer's start; the reference's order: this frame's estimate, the depth, the mean, the mean square, the history's length, two colour images (ping, pong) and two variance images | the order is the shader's own: the app only sizes the buffer for nine (Step 6). This frame's estimate is kept to look at; nothing reads it.
== One estimate, as Lesson 146's
the camera ray from the eye ((x mod 64 + 0.5) / 64 × 2 − 1, 2, (y + 0.5) / 128 × 2 − 1) straight down: one ray query, `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, tMin 0, tMax 100; its committed distance t is the pixel's depth; the point, the hit [[moved]] off by your `OffsetRayOrigin` port with the normal (0, 1, 0) | Lesson 146's camera, each band the same [[view]] (Lesson 146, Step 8). The floor and the box's top both face up, so the normal is (0, 1, 0) at every point the camera sees. The depth is what Step 9's depth weight compares.
one stream a pixel a frame: Lesson 139's `PixelRng(x, y, 256, frame)` | every frame new numbers: without the frame, every frame drew the same estimate, band A's spread 0.1420, 7 of 10 (lines 658 to 700). The checks allow for any correct stream (Step 3).
the estimate: 32 candidates, each a light min(⌊u × 32⌋, 31) with target c_k, weight c_k × 32, kept when the next u × the sum is below the weight; x = c × V × the sum / (32 × the target kept) for the light kept, 0 when no target kept is above 0. c_k = (0.5 / π) × power × max(d.y, 0) / \|d\| / \|d\|², d the light less the point; V 1 when a ray query toward the light, opaque and ending at its first hit, tMax \|d\| × (1 − 1e-4), commits nothing, else 0 | Lesson 146's band D: 32 uniform candidates, weighed by p_hat / p, and one shadow ray (Lesson 146, Step 10). Without the shadow ray, every light seen, the shadow windows came out 0.2804 to 0.2861, 1 of 10 (lines 459 to 567).
== Accumulation
n: 0 at frame 0, the stored history's length after; alpha = max(1 / (n + 1), 0.2) | a plain average for the first five frames, then 20% (Step 1). Without the floor of 0.2, a plain average of all 8, all ten passed (lines 599 to 608): the floor is for a history that must follow a change, and this scene does not change, so it is checked only by reading it. Alpha 1, no accumulation: band A's spread 0.1424, 7 of 10 (lines 57 to 99).
at frame 0: the mean x and the mean square x × x as they are; after: each [[moved]] toward its new value by alpha, the mean toward x, the mean square toward x × x; then the length n + 1, this frame's x and the depth t stored | frame 0 starts the history, and reads nothing: before it, the buffer holds Step 7's fill. Read anyway, a history of 1 pulled band A to 0.3191 (Step 7).
every pass but 0, for now: the frame written with the pixel's mean, as a grey, alpha 1 | Step 9 replaces this with the [[filter]]'s result; until then every band shows accumulation alone.

@checks `RunApps` runs the app from this step on. Eight of the ten checks pass already: the means and the shadow windows, which accumulation alone gets right, band A's spread, and band B's box edge. The spreads of bands C and D want the [[filter]]: they wait for Steps 9 and 10.

@hint
Your Lesson 146 shader has the camera ray, `OffsetRayOrigin`, `Contribution`, `Visible`, the PCG functions and the
reservoir loop; here the loop is inline, one reservoir of 32. GLSL's `mix(a, b, w)` is a + (b − a) × w. The trap:
frame 0 must write, not blend, since what it would blend with is the fill.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the declarations of Step 6; Lesson 146's kLights
kPi = 3.14159265358979; kAlbedo = 0.5; kSigmaLuminance = 4.0
N = 256 * 128; kNoisy = 0; kDepth = N; kMean = 2N; kSquare = 3N;
    kLength = 4N; kPing = 5N; kPong = 6N; kVarPing = 7N; kVarPong = 8N
PcgHash, NextUint, NextFloat, PixelRng, OffsetRayOrigin, Contribution,
    Visible: as your Lesson 146 shader

main:
    px = global id .xy; if outside 256 x 128: return
    band = px.x / 64; index = px.y * 256 + px.x
    if pass is 0:
        eye = ((px.x % 64 + 0.5) / 64 * 2 - 1, 2.0,
               (px.y + 0.5) / 128 * 2 - 1)
        a ray query: Opaque, 0xFF, eye, tMin 0, (0, -1, 0), tMax 100
        t = its committed distance
        p = OffsetRayOrigin(eye + (0, -1, 0) * t, (0, 1, 0))
        state = PixelRng(px.x, px.y, 256, value)
        weightSum = 0; keptTarget = 0; kept = 0
        for i below 32:
            k = min(uint(NextFloat(state) * 32), 31)
            target = Contribution(p, k); w = target * 32; weightSum += w
            if NextFloat(state) * weightSum < w:
                kept = k; keptTarget = target
        x = Contribution(p, kept) * Visible(p, kept) * weightSum
            / (32 * keptTarget) if keptTarget > 0, else 0
        n = 0 if value is 0, else img.v[kLength + index]
        alpha = max(1 / (n + 1), 0.2)
        mean   = x     if value is 0, else mix(the mean, x, alpha)
        square = x * x if value is 0, else mix(the square, x * x, alpha)
        length = n + 1; noisy = x; depth = t   (each at its image, index)
        return
    imageStore(frame, px, (the mean, the mean, the mean, 1))   (for now)

@mine

@seen Stages 3 and 4 pass, and stage 5 passes 8 of its 10 checks. Bands C and D's spreads fail at 0.0879 and 0.0874, as
noisy as band A's: nothing [[filters]] them yet.

## Step 9 · The passes, by depth {think}

@job
`shader.comp` again: the a-trous [[filter]], guided by depth. Pass 1 copies each pixel's mean into the first colour
image; pass 2, told its iteration by the value, is one a-trous iteration of Lesson 151's 5 x 5 kernel with gaps of 2 to
the iteration, from one colour image into the other; pass 3, told how many iterations ran, writes the image the last
wrote. Band A runs none, bands B and C three, band D five; a band whose iterations are done copies its image across
unchanged. A-trous [[filtering]] is this step's technique, and band C's spread check is the one that fails without any [[filter]]
(Step 8); the gaps themselves pass when left out (Step 5).

@idea
This is Lesson 151's `ATrousIteration` in GLSL, run as dispatches: each one reads one image and writes the other, so
the two take turns, and the iteration's number says which is which (even: ping to pong). Every iteration runs for every
band, so that the turns stay in step; a band that has run its count copies its image across, and after the fifth
dispatch every band's result is in pong. Each band [[filters]] only within itself: it is its own picture of the floor.
Depth is the only guide for now: a tap at another depth, the box's top against the floor, counts for nothing. The
figure is the dispatches.

@figure dispatches

@rules
pass 1: the pixel's mean copied into ping; return | the first iteration's input: the accumulated mean, not the noisy estimate.
the iterations a band runs: 0 in band 0, 3 in bands 1 and 2, 5 in band 3 | the bands of Step 3. Band D with 3 passed all ten (Step 5): checked only by reading it.
pass 2, with the value i: from ping into pong when i is even, from pong into ping when it is odd; when i is not below the band's count, the pixel's value copied across unchanged, and return | the dispatches run five iterations for every band, so a finished band must still carry its image to where pass 3 reads it. Not copying, band A, which runs none, showed pong as the fill left it: white, 7 of 10 (`renders/variants.out`, lines 619 to 657).
the taps: (dx, dy) from −2 to 2 each, at the pixel plus (dx, dy) × 2^i; a tap outside the pixel's band or the image skipped; its weight the B3-spline's (1/16, 1/4, 3/8, 1/4, 1/16)[dx + 2] × the same [dy + 2] × the depth weight | Lesson 151's kernel and its gaps (Lesson 151, Step 8). A tap from another band reads the other end of the same floor: all ten passed (lines 589 to 598), and 4,266 pixels [[moved]], by at most 6 levels of 255 (Step 5), so the band test is checked only by reading it. The gaps left out (taps 1 apart every iteration) passed all ten too (Step 5): the gaps are checked only by reading them.
the depth weight: exp(−\|z_p − z_q\| / 1e-4), z the depths pass 0 stored | Lesson 151's depth weight with a gradient of 0 and sigma 1 (Lesson 151, Step 9), so its floor of 1e-4 is the divisor; one ULP of a depth just above 2 (2.4e-7) still counts 0.998: every [[surface]] here is flat and seen straight on. A tap at the same depth counts 1, at another nothing. Left out, the floor's taps poured onto the box's top: band B's box edge 0.3283, 9 of 10 (lines 568 to 588).
the result: the sum of weight × tap over the sum of the weights, written to the other image | the weights do not sum to 1 once taps are skipped, so the sum is divided by them. Not divided, band C came out 0.1104 and band D's shadow 0.0114, 4 of 10 (lines 166 to 245).
pass 3, with the value n: the frame written from pong when n is odd, from ping when it is even, as a grey, alpha 1 | iteration i writes pong when i is even, so after an odd number of iterations the result is in pong. The app pushes 5 (Step 7).

@checks Bands C and D's spreads pass after this step: three and five passes by depth bring them down. Band D's shadow fails: five passes by depth alone pour the lit floor into it, and it waits for the guide (Step 10).

@hint
Two `const uint`s chosen by the iteration's parity name the source and destination images. `1 << i` is 2 to the i.
Your Lesson 151 `ATrousWeight` and `DepthWeight` port directly. The trap: a band that is done must still write, or the
image pass 3 reads is stale.

@pseudo
kB3 = (1/16, 1/4, 3/8, 1/4, 1/16)
DepthWeight(zp, zq, distance): exp(-|zp - zq| / max(0 * distance, 1e-4))
InBand(q, band): q.x in [band * 64, band * 64 + 64) and q.y in [0, 128)

after pass 0, in main:
    passes = 0 if band is 0, 5 if band is 3, else 3
    if pass is 1: img.v[kPing + index] = img.v[kMean + index]; return
    if pass is 2:
        src = kPing if value is even, else kPong; dst = the other
        if value >= passes: img.v[dst + index] = img.v[src + index]; return
        step = 1 << value; sum = 0; weights = 0
        for dy in -2 to 2, for dx in -2 to 2:
            q = px + (dx, dy) * step; if not InBand(q, band): skip
            qi = q.y * 256 + q.x
            w = kB3[dx + 2] * kB3[dy + 2] * DepthWeight(depth at index,
                    depth at qi, length((dx, dy)) * step)
            sum += w * img.v[src + qi]; weights += w
        img.v[dst + index] = sum / weights; return
    imageStore(frame, px, (img.v[(kPong if value is odd, else kPing)
                                 + index] as a grey, 1))

@mine

@seen Stage 5 passes 9 of 10. Band D's shadow fails at 0.2138, the lit floor washed in: until Step 10 band D is guided by
depth alone.

## Step 10 · The variance, and its guide {think}

@job
`shader.comp` again: the variance and the brightness guide. Pass 1 now also works out each pixel's variance from its
mean and mean square, averaged over the 3 x 3 pixels around it at its depth, into the first variance image. Pass 2, in
bands C and D, multiplies each tap's weight by a brightness weight that refuses taps differing from this pixel by more
than its noise explains, and in every band passes on the variance of the image it makes, into the other variance image.
The guide is this step's technique, and band D's shadow check is the one that fails without it (Step 9).

@idea
A pixel's variance is E[x²] − E[x]², from the two running means (Step 1); eight frames make a rough figure, so pass 1
smooths it over its 3 x 3 neighbours on the same [[surface]] first. The guide divides a difference by this pixel's noise,
4 standard deviations of it (Step 2's figure). And every iteration makes its image less noisy, so it must say by how
much: a weighted average's variance is the sum of the squared weights times the variances, over the square of the
weights' sum. The next, wider iteration compares against that, the noise that is left (Step 3 measured it shrink). The
figure is the guide.

@figure guide

@rules
the variance in pass 1: over dx, dy from −1 to 1, the taps in the pixel's band and the image, each weighed by the B3-spline's [dx + 2] × [dy + 2] × the depth weight at the distance \|(dx, dy)\|; of each, max(mean square − mean², 0); the sum over the weights into the first variance image, beside the mean's copy | Step 1. A square missing, mean square − mean, the variance came out 0 where the estimates are below 1, and the guide refused nearly every tap: bands C and D's spreads 0.0879 and 0.0874, 8 of 10 (`renders/variants.out`, lines 100 to 132). Each pixel's own variance, not averaged, passed all ten (lines 609 to 618): checked only by reading it.
the brightness weight, in bands 2 and 3 only: exp(−\|c_p − c_q\| / (4 × √max(var_p, 0) + 1e-4)), c_p and c_q this pixel's and the tap's values in the image this iteration reads, var_p this pixel's in the variance image it reads; multiplied into the tap's weight | Step 2. Off, band D's shadow came out 0.2138, the lit floor washed in, 9 of 10 (lines 11 to 33). Dividing by 4 × the variance, not its root: too strict, bands C and D's spreads 0.0803 and 0.0796, 8 of 10 (lines 133 to 165). The 1e-4 keeps a pixel with no noise from dividing by 0.
the variance carried in pass 2: the sum of weight² × the tap's variance, over the square of the weights' sum, into the other variance image; a finished band copies its variance across with its value | each iteration must know the noise of the image it reads (Step 4). Not carried, each iteration kept pass 1's variance, and band D's shadow came out 0.2133, 9 of 10 (lines 34 to 56).

@checks The last checks pass: band D's shadow, and the spreads of bands C and D.

@hint
`sqrt` and `max`; the variance images take turns as the colour images do, by the same parity. Read c_p and var_p once,
before the taps. The trap: the variance's sum is of the weights squared, the tap's weight after the brightness weight
has been multiplied in.

@pseudo
LuminanceWeight(cp, cq, variance):
    exp(-|cp - cq| / (kSigmaLuminance * sqrt(max(variance, 0)) + 1e-4))
byVariance = band >= 2

in pass 1, before the copy:
    sum = 0; weights = 0
    for dy in -1 to 1, for dx in -1 to 1:
        q = px + (dx, dy); if not InBand(q, band): skip
        qi = q.y * 256 + q.x
        w = kB3[dx + 2] * kB3[dy + 2] * DepthWeight(depth at index,
                depth at qi, length((dx, dy)))
        m = img.v[kMean + qi]
        sum += w * max(img.v[kSquare + qi] - m * m, 0); weights += w
    after the copy: img.v[kVarPing + index] = sum / weights

in pass 2:
    vsrc = kVarPing if value is even, else kVarPong; vdst = the other
    a finished band: also img.v[vdst + index] = img.v[vsrc + index]
    cp = img.v[src + index]; vp = img.v[vsrc + index]; vsum = 0
    in each tap, after the depth weight:
        if byVariance: w *= LuminanceWeight(cp, img.v[src + qi], vp)
        sum += w * img.v[src + qi]; vsum += w * w * img.v[vsrc + qi]
        weights += w
    after the taps: img.v[vdst + index] = vsum / (weights * weights)

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 152           # Linux: ./RunApps.sh 152
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 10 of 10 (12 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's new checks and wider ranges, the fill, the move of the shader out of the folder for you to write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
SVGF (Schied et al., "Spatiotemporal Variance-Guided [[Filtering]]: Real-Time Reconstruction for Path-Traced Global
Illumination", HPG 2017) is this, with the parts this lesson leaves out: the history reprojected every frame as Lesson
147 did, rejected where it fails, the first filtered iteration fed back into the history, a normal weight beside the
depth weight, the [[surface]]'s colour divided out before [[filtering]] and multiplied back after, a variance worked out from
the neighbours while a pixel's history is shorter than 4 frames, the 3 x 3 prefilter run in every iteration for the
guide alone (here it runs once, in pass 1), and colour in place of grey. Its alpha is this shader's 0.2 and its guide's
factor this shader's 4. Its variance estimate is what made one sample a pixel usable in real
time; later denoisers kept the idea of guiding the [[filter]] by the noise each pixel reports.
@end

# Where this shows up next

- [Lesson 153](lesson:153) is cooperative matrices.
