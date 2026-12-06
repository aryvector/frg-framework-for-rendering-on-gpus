lesson: 148
title: Temporal and spatial reuse
emoji: ♻️
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 147, about ten minutes. A colleague's nearest pixel puts two points left of the image onto it.
Before you open a hint, say what `int(-0.8f)` is in C++.

@fixit 147a

# Before you start

@outcome
The second half of ReSTIR: a pixel's reservoir **combined** with its **neighbours'** this frame and with **its own from
last frame**, each combine Lesson 145's, so that after a few frames one shadow ray stands for many pixels' and frames'
candidates. Lesson 146's floor, box and 32 lights over 8 frames, one shadow ray a pixel a frame, in four bands: no reuse,
spatial, temporal, both. Off the exact values, a pixel at a time: 0.168 with no reuse, 0.094 with both, for the same
shadow rays. Measured first, over six seeds, over 200 streams of other random numbers and with three mistakes; then you
write both files: the app, Lesson 146's with a reservoir buffer and a frame loop, and the shader, no reuse first, then
the neighbours, then last frame.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir that lasts {background}

Lesson 146 chose each shadow ray's light from 8 or 32 candidates of its own. Its neighbours, a pixel away, were making
nearly the same choice from candidates of their own; last frame, it made the same choice from others. Lesson 145's
combine lets a pixel use all of them: offer another reservoir's kept light as one candidate standing for all it saw.
The reservoirs have to outlive a dispatch for that, so they live in a storage buffer. The shader you write in Steps 8
to 10 does it in two passes a frame:

@figure frame

Each frame is two passes, the push constants `{pass, frame}`, with a barrier after each dispatch: pass 1 reads what pass
0 wrote at the neighbours, and the next frame reads what pass 1 kept.

The buffer has three parts of 32,768 reservoirs. Part 0 holds this frame's candidates: pass 0 writes it, pass 1 reads
it, at the pixel and at its neighbours. Parts 1 and 2 hold results, and take turns: frame f's pass 1 writes part
1 + f % 2, and frame f's pass 0 reads last frame's result from the other, part 1 + (f + 1) % 2. In this shader the turns
are more than it needs: a pixel reads back only its own last result, in pass 0, and writes its new one in pass 1, after
a barrier, so one result part gives the same picture to the last pixel (measured in Step 4). Two parts are what a
renderer needs when one dispatch reads other pixels' last results while writing its own, and what Lesson 145's
`ReservoirPlan` counts by default (two buffers); the shader keeps that shape.

## Step 2 · Combining across pixels and frames {background}

@figure reuse

- **Temporal**, in pass 0: this frame's 8 fresh candidates combined with the same pixel's result from last frame. Its
  count is capped at 160, 20 frames' worth of 8 fresh candidates, so that old light cannot outweigh new for ever. In
  these 8 frames band C never reaches the cap (it gains 8 a frame: 64 at most). Band D, which also adds its
  neighbours' counts, does: up to 32 after frame 0, 160 after frame 1 and 672 after frame 2, so from frame 3 on its
  history is capped. Step 4 measures the cap left out.
- **Spatial**, in pass 1: combined with 3 random neighbours within 8 pixels in the pixel's own band, a neighbour whose
  [[surface]] is at another height rejected.
- **Re-weighed here**: a neighbour's light enters with weight `p_hat(here) x W x M`, its target evaluated at this pixel,
  as Lesson 145's test "Another pixel's reservoir is weighed by this pixel's target" demands, and the counts add.

Then one shadow ray, to the light the combined reservoir kept.

## Step 3 · Measured: four bands, six seeds, and other random numbers {background}

The reference app's `shader.comp`, the one you write in Steps 8 to 10, 8 frames of two passes; each band's mean and spread taken as `RunApps`' checks take them, and
each band against Lesson 146's exact values; then six renders, the seeds shifted, each band's mean averaged
(`renders/measure148.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-14

@image 148-given.png,148-nocount.png Left: as written, the last of 8 frames. Right: the combined count not summed. Bands A to D, left to right.

Off the exact values: 0.1679 with no reuse, 0.1248 spatial, 0.1057 temporal, 0.0938 both, 1.8 times closer than no reuse
with the same one shadow ray a pixel a frame. The single render's band D came out 0.2617, 1.2% above the exact 0.2586; over six
seeds every band averaged within 0.4%, and the means themselves spread by 0.0014 to 0.0027 from seed to seed, so 0.4% is
about one standard error: no bias shows. None should here. The combine used here, re-weighing a neighbour by this
pixel's target and weighing each reservoir by its count, is biased where a neighbour's target is zero for a light this
pixel's target is not: the neighbour can never offer that light. In this scene every light, at a height of 1.2 to 2.5,
is above every [[surface]], at 0 or 0.55 and facing up, so every pixel's target is positive for every light. The
validation layer reported nothing.

Your shader will not draw the reference's random numbers, so each check is a range that must hold for any correct
shader. Six seeds cannot say how wide: the same program measured each check's value over 100 other seeds of Lesson
139's PCG, 100 streams of another generator, and the reference's own picture rounded down and then up to its 8 bits,
which the specification allows a GPU (`renders/streams.sh`; every run is in `renders/streams.out`):

@terminal renders/streams.out 208-212

@terminal renders/streams.out 232-240

Each line of the second block is one check over the 200 streams: the range it allows, the range the streams' values
covered, their mean and standard deviation, and how many standard deviations the nearer end of the range is from that
mean, first as measured and then with the mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it. Band D's
mean [[moved]] most, with a standard deviation of 0.0025 from stream to stream, against 0.0013 for band C. A pixel of
band D shares its lights with its neighbours and with last frame, and the numbers fit that: if its 8,192 pixels' errors
were independent, its error a pixel, 0.094, over the square root of 8,192 would give 0.0010, where 0.0025 was measured;
band C's, 0.106 over the same root, gives 0.0012, close to its 0.0013. The ranges were narrower once, 0.25 to 0.267 for every mean and 0.105 to 0.135
for band D's spread, and one of these correct streams would have failed: its band D mean came out 0.2672, the top of the
range the line for band D's mean shows. The ranges are now 0.24 to 0.28 for the means and up to 0.14
for band D's spread: once rounding is counted every check's nearer end was more than 6.5 standard deviations away. The
mistakes below still fail them all by far: the means they break come out about 0.30, 0.8 or 0.85.

## Step 4 · Measured: three mistakes, and five changes that do not show {background}

@terminal renders/make.out 15-38

| The change | Bands B to D | What it shows |
|---|---|---|
| the combined count not summed | about 0.85 | each combine counts 1, not the other's M: W too large |
| the other's weight without p_hat here | about 0.8 | the light weighed by the other pixel's W x M alone |
| no shadow ray | about 0.30 | every band, A too |
| neighbours on another [[surface]] not rejected | 0.2615, 0.2593, 0.2593 | no change the checks can see |

The last row is not caught, and not because the checks are loose: every [[surface]] in this scene faces up and sees the
same 32 lights, so a neighbour on the box's top, its light re-weighed by this pixel's target, is right here anyway. Band B
came out 0.1210 off the exact values, against 0.1248 with rejection. Rejection guards against neighbours that face another
way or are lit very differently, which this scene does not have.

Four more changes, each compared with the picture as written, pixel by pixel:

@terminal renders/make.out 39-73

| The change | Pixels different from as written | What it shows |
|---|---|---|
| one result part, read and written every frame | none in any band | the two parts are not needed by this shader (Step 1) |
| last frame's results read from the part this frame writes | C 7,537, D 7,778 | bands C and D 0.1322 and 0.0816: frame 1 read the fill |
| the history's count not capped | C none, D 6,700 | the cap never binds in C; in D, 0.0945 off, against 0.0938 |
| no barrier after any dispatch, synchronization validation on | none | the layer said nothing, with the barriers or without |

- **Last frame's results from the part being written**: in frame f that part last held frame f - 2's results, so the
  temporal combine reuses a history two frames old, and in frame 1 a part nothing has written yet. The app fills the
  whole buffer with the 32-bit word 31 before frame 0 (Step 7), so that part holds reservoirs of 31 candidates and a
  weight of almost nothing: combined in, they count 31 candidates that bring no light, and every frame after builds on
  them. Bands C and D came out 0.1322 and 0.0816, far below the checks. (Measured as the app does it: the measurement
  writes the same word into the buffer before frame 0.)
- **No barriers**: on this GPU the picture came out the same to the last pixel, and layer 1.3.275, with
  synchronization validation on, did not report the missing barriers in this shader. The barriers are still required: Vulkan does not
  promise that a dispatch sees the one before's writes without them, and another GPU may overlap the two. This
  machine cannot show you that mistake.

## Step 5 · What the app does, and its mistakes {background}

Lesson 146's app with a storage buffer of 3 x 32,768 reservoirs at binding 2 and a loop of 8 frames of two passes. The
finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`,
`renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| the combined count not summed | stage 5, 2 of 8 | bands B to D about 0.85 |
| the other's weight without p_hat here | stage 5, 2 of 8 | bands B to D about 0.8 |
| no shadow ray | stage 5, 0 of 8 | every band about 0.30 |
| one frame, not 8 | stage 5, 6 of 8 | bands C and D's spreads 0.1876 and 0.1466 |
| the temporal combine in frame 0 too | stage 5, 4 of 8 | bands C and D 0.1747 and 0.1149: it read the fill |
| last frame's results read from the part this frame writes | stage 5, 4 of 8 | bands C and D 0.1322 and 0.0816 |
| band D without its last frame | stage 5, 7 of 8 | band D's spread 0.1480 |
| the seed without the frame | stage 5, 7 of 8 | band C's spread 0.1876 |
| the reservoir buffer one part, not three | stage 5, 6 of 8, on the course's GPU | bands C and D's spreads 0.1872 and 0.1480: undefined behaviour |
| the reservoirs not written into the set | stage 4 | VUID-vkCmdDispatch-None-08114 |
| band D without its neighbours | passes, 8 of 8 | band D's spread 0.1319, inside 0.105 to 0.14 |
| neighbours on another [[surface]] not rejected | passes, 8 of 8 | |
| neighbours from any band, not the pixel's own | passes, 8 of 8 | |
| the pixel itself not left out of its neighbours | passes, 8 of 8 | |
| the seed without the pass | passes, 8 of 8 | |
| one result part, read and written every frame | passes, 8 of 8 | the same picture |
| the fill left out | passes, 8 of 8 | the same picture |
| the history's count not capped | passes, 8 of 8 | |
| no barrier after any dispatch | passes, 8 of 8 | nothing on this GPU (Step 4) |

The buffer a third the size is not a failure you can count on. The shader then reads and writes the result parts past
the buffer's end, and "If robustBufferAccess is not enabled, applications must not perform out of bounds accesses"
(the specification, "Features", `robustBufferAccess`); this app does not enable it. It failed here only because
llvmpipe checks the bounds of every access: bands C and D came out as if they had no history. Another GPU may read and
write whatever lies past the buffer, and pass, draw rubbish, or crash; the layer does not see it.

Nine changes pass `RunApps`, in four kinds. As right as the reference: one result part (Step 1); the fill left out,
since a correct shader never reads what the fill wrote; and three ways of choosing neighbours, from any band, the pixel
itself among them, or on another [[surface]]: every [[surface]] here faces up and sees the same 32 lights, so a light
from any of them, re-weighed by this pixel's target, is right here (Step 4). Mistakes no range can see: the seed
without the pass, which draws pass 1's numbers again from pass 0's, a correlation no check sees; and band D without its
neighbours, whose spread, 0.1319, is band C's (0.1317 on average over 200 streams, with a standard deviation of 0.0010)
while band D's own is 0.1229 with 0.0024 (Step 3): the two are 3.7 standard deviations apart, so no range can hold
every correct stream 6.5 standard deviations inside and still fail this one. Band B's spread is the check that fails
without the neighbours. A guard against what 8 frames of a still scene never do: the cap. And a bug this machine does
not show: no barrier (Step 4). So `RunApps` passing does not prove the barriers or band D's neighbours right: Steps 7
and 9 say why each is there.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson148/main.cpp` (new) | Lesson 146's app, with the reservoirs and the frame loop | 7 |
| `apps/lesson148/shader.comp` (new) | candidates and the shadow ray, no reuse; then the neighbours; then last frame | 8, 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, the reservoirs at binding 2, each one Lesson 145's `GpuReservoir` of 16
bytes in its order (the light, the sum of weights, the count, `W`), and two `uint`s of push constants, the pass and then
the frame. The names are yours; the sets, bindings, types and order are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
struct Res { uint light; float weightSum; uint count; float W; };
layout(set = 0, binding = 2, std430) buffer Reservoirs { Res r[]; } res;
layout(push_constant) uniform PC { uint pass_; uint frameIndex; } pc;
```

The 32 lights are Lesson 146's table, the same 32 `vec4`s (Lesson 146, Step 6). Run `RunApps.bat 148` (Linux:
`./RunApps.sh 148`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 146 app: the same scene, device, set and pipeline, with a storage buffer of
reservoirs at binding 2, filled with a known word before frame 0, and a loop of 8 frames of two dispatches each, in
place of one dispatch. The frame the last
dispatch writes goes to the file `--out` names, with exit code 0; anything that fails is logged, and the program ends
with another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it only has to build. `main.cpp`
includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and
the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Reuse needs memory that outlives a dispatch: one buffer of reservoirs, in three parts of a frame's 32,768 each (Step 1).
The app never reads it; it only gives the shader the buffer and the order. And the order is all of the thinking: every
dispatch reads what the one before wrote, at other pixels (pass 1's neighbours) or a frame later (pass 0's history), so
every dispatch is followed by a barrier that makes its writes visible to the next one's reads and writes. One thing
more is for the checks, not the picture: device-local memory is not cleared, so the buffer is filled with a known word
first, and a shader that reads a part before anything wrote it then reads something every GPU agrees on, and wrong
enough to fail. The figure is one frame.

@figure frame

@rules
== From Lesson 146
Lesson 146's app, renamed: the log category `Lesson148`, the program `lesson148`, the title "Temporal and spatial reuse"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, on no image at `--out`, and on any line "Validation Error" or "SYNC-HAZARD" in the log, which reach the log only when the instance enables the layer (Lesson 56, Step 8); validation warnings do not fail it. No check reads the names.
the scene, the device, the functions, each build's barrier, the command pool for the graphics queue's family, the frame 256 by 128 `VK_FORMAT_R8G8B8A8_UNORM` and its read-back, the pipeline with the set's [[layout]] and 8 bytes of push constants, as Lesson 146's | the same floor, box and lights (Lesson 146, Step 7). The pool's family is checked only by reading it: this GPU has one queue family (`VUID-vkQueueSubmit2-commandBuffer-03878`).
== The reservoirs
one buffer of 3 × 256 × 128 × 16 bytes, storage and transfer destination usage, device-local memory | three parts of 32,768 reservoirs of 16 bytes, Lesson 145's `GpuReservoir`: this frame's candidates and two frames of results (Step 1). A third of that size, one part, and the shader reads and writes the result parts past the buffer's end: undefined behaviour, since "If robustBufferAccess is not enabled, applications must not perform out of bounds accesses" (the specification, "Features"). It failed here, 6 of 8, only because llvmpipe checks the bounds of every access (`renders/variants.out`, lines 495 to 524); the layer said nothing, and another GPU may pass, draw rubbish or crash (Step 5).
the whole buffer filled with the 32-bit word 31 (`vkCmdFillBuffer`, offset 0, `VK_WHOLE_SIZE`) before the first dispatch, then a barrier from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`'s `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute stage's `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` | a correct shader writes every reservoir before it reads it: frame 0's pass 0 writes the candidates before pass 1 reads them, and the temporal combine starts at frame 1, reading what frame 0's pass 1 wrote. So the fill changes nothing for it: the picture came out the same to the byte, and without the fill all eight passed (`renders/variants.out`, lines 556 to 565). It is there for a shader that reads a part nothing has written: device-local memory is not cleared, so that part would hold anything; filled, it holds reservoirs of 31 candidates (the light 31, the count 31) and a weight sum and `W` of almost nothing, the float whose bits are 31, so it counts 31 candidates that bring no light, on every GPU. Measured: the temporal combine in frame 0 too, and last frame's results read from the part being written, each came out 4 of 8, bands C and D far too dark (Step 5). The barrier: the dispatches read and write what the fill wrote. ALL_TRANSFER, not the clear stage alone: from the clear stage, stage 4 stopped on `SYNC-HAZARD-READ-AFTER-WRITE` at the first dispatch (`renders/variants.out`, lines 572 to 582), so layer 1.3.275 counts the fill under another transfer stage. No check sees whether the app made the fill: without it the two mistakes are back to what the memory held.
binding 2 a storage buffer for the compute stage, in the set's [[layout]]; the descriptor allocator with one storage buffer a set; binding 2 written with the whole buffer, offset 0 and `VK_WHOLE_SIZE`, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` | the contract's binding 2. Not written, stage 4 stopped on `VUID-vkCmdDispatch-None-08114` (Step 5).
== The frames
the plan `PlanPathTracer({256, 128}, 1, 1, local)`, `local` the shader's group size as reflected; its groups, 32 by 16 of 8 by 8, for every dispatch; nothing logged from it | one invocation a pixel, as Lesson 146's: only the samples argument changes, from 4 to 1, which changes the rays it counts and not the groups.
after binding, for each frame 0 to 7 and in it for each pass 0 and 1: push {pass, frame}, dispatch, and a barrier from the compute stage's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; then the frame's copy and the PNG as Lesson 146's | the pass and the frame are the contract's two words. 8 frames: with one, bands C and D had no last frame to reuse and their spreads were too wide, 6 of 8 (Step 5). The barrier after every dispatch: pass 1 reads neighbours pass 0 wrote, the next pass 0 reads what pass 1 kept, and the write in the destination too, since the next frame's pass 0 overwrites part 0 and every pass 1 writes the frame again: the earlier write must be finished first. Left out, all eight checks passed and the layer said nothing (Step 4): checked only by reading it.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 146 app has everything but the buffer and the loop. `BufferBuilder` (Lesson 15) with
`MemoryUsage::DeviceLocal`, `DescriptorWriter::WriteBuffer` (Lesson 31), `vkCmdFillBuffer` for the fill, recorded in
the same command buffer before the frames. The barrier is one `VkMemoryBarrier2` in a
`VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2` after each dispatch; it can be made once, before the loop.
The trap: the destination access has both bits, read and write.

@pseudo
from your Lesson 146 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson148)
    Arguments("lesson148", "Temporal and spatial reuse")
    InstanceBuilder: SetApplicationName("lesson148")
reservoirs = BufferBuilder: size 3 * W * H * 16,
             STORAGE_BUFFER | TRANSFER_DST usage, DeviceLocal memory
the set layout: bindings 0 and 1 as before,
    binding 2 STORAGE_BUFFER for COMPUTE
the allocator: 1 storage image, 1 acceleration structure,
    1 storage buffer a set
the writer: WriteBuffer(2, reservoirs' handle, 0, VK_WHOLE_SIZE,
    STORAGE_BUFFER), beside bindings 0 and 1
plan = PlanPathTracer({256, 128}, 1, 1, local); groups = its groups

ImmediateSubmit, recording:
    TransitionImage(frame, UNDEFINED -> GENERAL)
    vkCmdFillBuffer(reservoirs, 0, VK_WHOLE_SIZE, 31)
    barrier: ALL_TRANSFER, TRANSFER_WRITE
          -> COMPUTE, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
    bind the pipeline and the set
    between: COMPUTE, SHADER_STORAGE_WRITE
          -> COMPUTE, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
    for frame in 0 to 7, for pass in 0 and 1:
        push {pass, frame}; dispatch groups; record between
    TransitionImage(frame, GENERAL -> TRANSFER_SRC_OPTIMAL)
    the copy; RecordHostReadBarrier, as Lesson 146
Invalidate; WritePng to --out

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · Candidates and one shadow ray, no reuse yet {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame, run twice a
frame. Pass 0 makes each pixel a Lesson 145 reservoir of 8 fresh candidate lights and stores it in part 0. Pass 1 reads
it back, traces one shadow ray to the light it kept, writes the estimate into the frame, and stores the reservoir into
this frame's result part for next frame. Every band works this way for now; Steps 9 and 10 add the reuse to bands B to
D. Its declarations are Step 6's contract.

@idea
This is Lesson 146's RIS, split in two: the reservoir is made in one dispatch and shaded in the next, so it has to be
the four numbers the buffer holds, and the target of the kept light, which is not stored, is worked out again from the
light when it is needed (Lesson 145, Step 11). The reservoir's three operations are Lesson 145's engine functions in
GLSL: offer a candidate, finalise `W`, and, from Step 9 on, combine. Everything else, the point, the target, the shadow
ray and the random numbers, is your Lesson 146 shader's.

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 6 and Lesson 146's 32 lights; the file `shader.comp` beside `main.cpp` | the app loads `shader.comp` and counts its groups from the size it declares. Stage 3's check, "Each pixel traces one shadow ray a frame", looks for `OpRayQueryInitializeKHR`.
the pixel: the global invocation [[id]]'s x and y, an invocation outside 256 by 128 returning at once; the band x / 64; the pixel's index y × 256 + x | the index of its reservoir in each part. 256 by 128 is the groups exactly: the return is checked only by reading it.
the parts, as offsets in reservoirs from the buffer's start: part 0 at 0 for the candidates; this frame's results at 32,768 × (1 + frame mod 2); last frame's at 32,768 × (1 + (frame + 1) mod 2) | Step 1's turns. One part for both results drew the same picture here (Step 4): checked only by reading it. Last frame's read from the part being written read, in frame 1, a part nothing had written, the fill (Step 7): bands C and D came out 0.1322 and 0.0816, 4 of 8 (`renders/variants.out`, lines 316 to 370).
the point, the contribution and the shadow ray as your Lesson 146 shader's: the eye of the pixel's band, straight down, the hit [[moved]] off by your `OffsetRayOrigin` port; (0.5 / π) × power × max(d.y, 0) / |d| / |d|²; one query, opaque and ending at the first hit, tmax |d| × (1 − 1e-4) | the same scene and the same exact values as Lesson 146 (Step 3).
one stream a pixel: Lesson 139's `PixelRng(x, y, 256, frame × 2 + pass)` | new numbers in every pass of every frame: a reused reservoir must come from fresh candidates. Without the frame in it, every frame drew the same candidates and the history added nothing new: band C's spread 0.1876, 7 of 8 (`renders/variants.out`, lines 401 to 419). Without the pass, pass 1 drew pass 0's numbers again and all eight passed (lines 391 to 400): a correlation no check here sees, so it is checked only by reading it. The checks allow for any correct stream (Step 3).
== Lesson 145's reservoir, in GLSL
offer (light, weight, target, u): the sum grows by the weight and the count by 1; then, when u × the sum is below the weight, the light is kept, and its target kept beside the reservoir | Lesson 145's `UpdateReservoir` (Lesson 145, Step 8). The target kept is a local of the invocation, not stored: the buffer holds Lesson 145's 16 bytes.
finalise: `W` = the sum / (count × the target kept), or 0 when the count is 0 or the target kept is not above 0 | Lesson 145's `FinalizeReservoir` (Step 9): every light is above every [[surface]] here, so the guard never binds: checked only by reading it.
== The two passes
pass 0: a reservoir started empty; 8 candidates, each a light min(⌊u × 32⌋, 31), its target c_k, offered with the weight c_k × 32 and the next u; finalised; stored at part 0, this pixel's index; return | Lesson 146's band C: 8 uniform candidates, weighed by `p_hat / p`.
pass 1: the reservoir read from part 0; the estimate c × V × `W` of its light when `W` is above 0, else 0; the reservoir stored at this frame's result part; the estimate written as a grey, alpha 1 | one shadow ray a pixel a frame. The result part is what Step 10's temporal combine will read next frame. Every frame writes the image again: the checks read the last.

@checks Band A's two checks pass after this step, and so do the means of bands B, C and D, which are no reuse for now and so unbiased: their spreads, which want less noise than no reuse can give, wait for Steps 9 and 10.

@hint
A `struct` passed `inout` lets a GLSL function change a reservoir, as a C++ reference does; GLSL has no references.
Your Lesson 146 shader has the eye, the offset, `Contribution`, `Visible` and the PCG functions; the eye becomes a
function of the pixel, since Step 9 needs it for neighbours too. `res.r[i]` reads and writes reservoir i.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the declarations of Step 6; Lesson 146's kLights
kPixels = 256 * 128; kCandidates = 8
PcgHash, NextUint, NextFloat, PixelRng, OffsetRayOrigin, Contribution,
    Visible: as your Lesson 146 shader
ShadingPoint(px): Lesson 146's eye of px's band, the query straight
    down, and OffsetRayOrigin(the hit, (0, 1, 0))
Offer(inout r, inout keptTarget, light, weight, target, u):
    r.weightSum += weight; r.count += 1
    if u * r.weightSum < weight: r.light = light; keptTarget = target
Finalize(inout r, keptTarget):
    r.W = 0 if r.count is 0 or keptTarget <= 0
          else r.weightSum / (r.count * keptTarget)

main:
    px = global id .xy; if outside 256 x 128: return
    band = px.x / 64; index = px.y * 256 + px.x
    previous = kPixels * (1 + (frame + 1) % 2)
    current = kPixels * (1 + frame % 2)
    p = ShadingPoint(px)
    state = PixelRng(px.x, px.y, 256, frame * 2 + pass)
    if pass is 0:
        r = (0, 0.0, 0, 0.0); keptTarget = 0
        for i below 8:
            k = min(uint(NextFloat(state) * 32), 31); t = Contribution(p, k)
            Offer(r, keptTarget, k, t * 32, t, NextFloat(state))
        Finalize(r, keptTarget)
        res.r[index] = r; return
    r = res.r[index]
    value = Contribution(p, r.light) * Visible(p, r.light) * r.W
            if r.W > 0, else 0
    res.r[current + index] = r
    imageStore(frame, px, (value as a grey, 1))

@mine

@seen Stages 3 and 4 pass, and stage 5 passes 5 of its 8 checks: the four means and band A's spread. Bands B to D's
spreads fail, each about 0.184 to 0.187, as noisy as band A's, since nothing is reused yet.

## Step 9 · The neighbours {think}

@job
`shader.comp` again: spatial reuse, in pass 1 of bands B and D. Before shading, the pixel's reservoir is combined with
those of 3 random neighbours within 8 pixels, in its own band and on its own [[surface]], each neighbour's light
re-weighed by this pixel's target; then the one shadow ray goes to the light the combined reservoir kept. Spatial reuse
is this step's technique, and band B's spread check is the one that fails without it (Step 8).

@idea
Combining is Lesson 145's: another reservoir's kept light is offered as one candidate standing for all it saw, with the
weight `p_hat` here × its `W` × its count, and the counts add (Lesson 145, Step 10). Here is this pixel's point, not the
neighbour's: the light is a sample of the neighbour's distribution, and only this pixel's target says how much it is
worth here. The pixel's own reservoir goes into the new one the same way, as the first of the four, so that everything
the result stands for came in by one rule. A neighbour whose point is at another height, the box's top against the
floor, is left out.

@figure reuse

@rules
combine (into, other, `p`, u): the target here, c of other's light at `p`; other's light offered to `into` with the weight (the target here × other's `W` × other's count), that target and u; then `into`'s count = its count before + other's count | Lesson 145's `CombineReservoirs` (Lesson 145, Step 10). Without the target here, bands B to D came out about 0.8, 2 of 8; the count not summed, about 0.85, 2 of 8 (Step 5).
in pass 1 of bands 1 and 3: a reservoir started empty; the pixel's own combined first; then 3 neighbours, each q = the pixel plus (⌊u × 17⌋ − 8, ⌊u × 17⌋ − 8), the next u for its combine; finalised, and it replaces the pixel's | 3 neighbours within 8 pixels: 17 positions across, −8 to 8. Its own reservoir first, so that it stands in the result with its count. Band 3 too: without its neighbours, band D's spread came out 0.1319, inside its range 0.105 to 0.14, all eight passed (`renders/variants.out`, lines 525 to 534 and 566 to 571), and no range can tell the two apart (Step 5): checked only by reading it.
a neighbour left out when it is outside the pixel's band or the image, or is the pixel itself | each band is its own picture of the same floor (Lesson 146, Step 8), so a neighbour across a band's edge sees another point. Measured, neighbours from any band passed, 8 of 8 (lines 475 to 484), for Step 4's reason: every point here sees the same lights, so a light from anywhere, re-weighed here, is right here. In a scene where they differ it would not be: checked only by reading it. The pixel itself drawn as a neighbour offers its own reservoir a second time; that passed too, 8 of 8 (lines 485 to 494), so it is checked only by reading it.
a neighbour left out when its point's height differs from this point's by more than 0.05 | the box's top, at 0.55, against the floor, at 0. Left in, all eight checks passed, 8 of 8 (Step 4 says why): checked only by reading it.

@checks Band B's checks pass after this step. Band D's spread still fails: its neighbours are in, its last frame comes at Step 10.

@hint
`Combine` calls Step 8's `Offer`, then puts the count right: save the count before. A neighbour's point is
`ShadingPoint(q)`, as for the pixel. `continue` skips a neighbour; draw its u before the tests, or after, as you like:
the checks allow for any stream.

@pseudo
Combine(inout into, inout keptTarget, other, p, u):
    before = into.count
    th = Contribution(p, other.light)
    Offer(into, keptTarget, other.light, th * other.W * other.count, th, u)
    into.count = before + other.count

in pass 1, after r = res.r[index]:
    if band is 1 or 3:
        merged = (0, 0.0, 0, 0.0); mt = 0
        Combine(merged, mt, r, p, NextFloat(state))
        for n below 3:
            q = px + (int(NextFloat(state) * 17) - 8,
                      int(NextFloat(state) * 17) - 8)
            u = NextFloat(state)
            if q is outside the band, outside the image, or q is px: skip
            if |ShadingPoint(q).y - p.y| > 0.05: skip
            Combine(merged, mt, res.r[q.y * 256 + q.x], p, u)
        Finalize(merged, mt); r = merged

@mine

@seen Band B's spread passes too: 6 of 8. Band C's is still no reuse's, 0.1872, and band D's, with its neighbours but
no last frame, 0.1480, above its 0.14: Step 10 brings both down.

## Step 10 · Last frame {quick}

@job
`shader.comp` again: temporal reuse, in pass 0 of bands C and D. From frame 1 on, a pixel's 8 fresh candidates are
combined with its own result from last frame, read from last frame's part, its count capped at 160. Temporal reuse is
this step's technique, and band C's spread check is the one that fails without it (Step 9).

@idea
Last frame's result at this same pixel is a reservoir like any other, so the combine is Step 9's, with this pixel's
target, the same as last frame's here, since the scene stands still. The only new rule is the cap: a reservoir that has
stood for many frames' candidates would outweigh this frame's 8 fresh ones for ever, so its count is cut to 20 frames'
worth before it is combined (Step 2).

@rules
in pass 0 of bands 2 and 3, from frame 1 on, after the 8 candidates are finalised: last frame's reservoir, read at last frame's part and this pixel's index, its count cut to at most 160; a reservoir started empty; the fresh one combined, then last frame's, each with the next u; finalised, and it replaces the fresh one | Frame 0 has no last frame: its results part is not written yet. Combined in frame 0 too, it read a part nothing had written, which holds Step 7's fill: bands C and D came out 0.1747 and 0.1149, 4 of 8 (`renders/variants.out`, lines 420 to 474). The cap, 20 frames of 8: band C gains 8 a frame and never reaches it here; left out, band D changed in 6,700 pixels and all eight checks passed (Step 4): checked only by reading it. Band D without its last frame: its spread 0.1480, 7 of 8 (lines 535 to 555).

@checks

@hint
`min` on two `uint`s; the frame is the pushed `frameIndex`. The combine and the finalise are Steps 8's and 9's.

@pseudo
in pass 0, after Finalize(r, keptTarget):
    if (band is 2 or 3) and frame > 0:
        old = res.r[previous + index]; old.count = min(old.count, 160)
        merged = (0, 0.0, 0, 0.0); mt = 0
        Combine(merged, mt, r, p, NextFloat(state))
        Combine(merged, mt, old, p, NextFloat(state))
        Finalize(merged, mt); r = merged

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 148           # Linux: ./RunApps.sh 148
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 8 of 8 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's wider ranges for the means and band D's spread, the [[move]] of the shader out of the folder for you to write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
ReSTIR's renderers do exactly this, with more care in the combine where it matters: the history reprojected with Lesson
147's tests, neighbours rejected by depth and normal, and combines weighed so that they stay unbiased in scenes where
[[surfaces]] differ, which this one does not test. Lesson 149 checks the reservoirs themselves for the values that break it.
@end

# Where this shows up next

- [Lesson 149](lesson:149) is reservoir validation.
