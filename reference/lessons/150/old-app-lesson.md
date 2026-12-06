lesson: 150
title: ReSTIR for indirect light
emoji: 🪞
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 149, about ten minutes. A colleague's test for a finite number lets a NaN through. Before you open
a hint, say what `NaN > 1.0f` gives, and what `NaN < 1.0f` gives.

@fixit 149a

# Before you start

@outcome
ReSTIR for light that has bounced once. A reservoir now keeps a **sample point**, where a bounce hit, and the radiance
leaving it; reusing a neighbour's point means seeing it from here, and the solid angle it covers changes, by the
**Jacobian**. A matte floor under a ceiling panel whose light is known, every pixel's exact value worked out on the CPU,
in four bands: no reuse, temporal, temporal and spatial with the Jacobian, and the same without it. Measured first,
over 20 renders through Lesson 149's `EstimateBias` and over 200 streams of other random numbers, with four mistakes;
then you write all of it: the app, Lesson 148's with a new scene and bigger reservoirs, and its shader, one bounce
first, then last frame, then the neighbours and the Jacobian.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir of points {background}

Lessons 146 and 148 chose among 32 lights, each a fixed point with a known power. Indirect light has no list: it comes
from wherever a bounce lands. Here the floor, albedo 0.5, lies under a ceiling panel 0.3 above it, from -1.5 to 1.5 in
x and z, whose leaving radiance is given: 0.16 where x < 0, 0.48 where x >= 0. Each pixel looks straight down from just
under the panel, so the floor sees only the panel's light: one bounce.

@figure bounce

Each frame, each pixel traces one cosine-weighted bounce. A bounce that hits the panel is a candidate with weight
`p_hat / pdf`, which comes to `albedo x L`, 0.08 or 0.24; a bounce that misses is a candidate too, with weight 0, so
the reservoir starts with a count of 1, the one bounce, before the bounce is traced. The
reservoir keeps the point and its radiance in place of a light index, so it grows to 32 bytes. Its [[layout]] is part of
the contract between your two files, and Step 6 gives it whole; this is its reservoir:

```
struct Res { vec4 pointL; float weightSum; uint count; float W; float pad; };
```

## Step 2 · Another pixel's point, seen from here {background}

Temporal reuse is Lesson 148's: the same pixel, the same floor point, last frame's point seen from the same place. A
neighbour's point is different. The neighbour found it with its own bounce, so its weight is in the neighbour's solid
angle; seen from here the same point covers another one.

@figure jacobian

The **Jacobian** `J` converts one into the other, and multiplies the neighbour's weight: `p_hat here x W x M x J`. In
general `J` holds a ratio of cosines too; under a panel parallel to the floor the cosine ratio is `d_there / d_here`
as well, so `J = (d_there / d_here)^3`, and a point nearer to this pixel than to the neighbour looks larger from here, `J > 1`; a
farther one smaller. Band D leaves
`J` out on purpose, so that its effect can be measured.

## Step 3 · Measured: the exact values, and four bands {background}

Every pixel's exact value is `(albedo / pi)` times each half's radiance times the cosine-weighted solid angle that
half fills in the pixel's [[view]] (the integral of the cosine over it, at most pi), worked out exactly by Lambert's
formula for a polygon. Then the reference app's `shader.comp`, 8 frames of two passes, each band's mean and spread taken as
`RunApps`' checks take them (`renders/measure150.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-13

@image 150-given.png,150-nojacobian.png Left: the reference app's shader, the last of 8 frames. Right: band C without the Jacobian. Bands A to D, left to right.

- **The exact values.** Lambert's formula and a sum over 2,000 x 2,000 small cells of each half agree to six digits at
  pixel (0, 0). The band's mean is 0.1510; its pixels run from 0.0718, at a corner over the dim half, to 0.2234 over
  the bright one.
- **Band A**, one plain bounce, came out 0.1499, not 0.1510. Its pixels take only three values: 0, which is exact, and
  the two that rounding [[moves]], 0.08 and 0.24. The 8-bit image stores 0.08 as 20 of 255, 2.0% low, and 0.24 as 61, 0.3%
  low. With so few values the rounding never
  averages out: the expected mean in 8 bits is 0.14991. The renderer is right; the image format is not exact.
- **Band B**, temporal, came out 0.1511 and 0.0213 off the exact values a pixel, nearly three times closer than band A's
  0.0606.
- **Band C**, with the Jacobian, came out 0.1497, but 0.0595 off a pixel: no better than one plain bounce.
- **Band D**, without it, came out 0.1342 and 0.0248 off a pixel: smooth, and too dark.

The validation layer reported nothing. These numbers, and Step 4's, were measured on the course's GPU, lavapipe, and
not on another: there the last digits may differ, since its `cos`, `sin`, `sqrt` and division need not round as
lavapipe's do.

Your shader will not draw the reference's random numbers, so each check is a range that must hold for any correct
shader. One render, or twenty, cannot say how wide: the same program measured each check's value over 100 other frame
offsets of Lesson 139's PCG, 100 streams of another generator, and the reference's own picture rounded down and then
up to its 8 bits, which the specification allows a GPU: "convertFloatToUint(r,b) returns one of the two unsigned
binary integer values with exactly b bits which are closest to the floating-point value r. Implementations should round
to nearest" (`renders/streams.sh`; every run is in `renders/streams.out`). The columns are the checks in expected.spec's order:
the means of bands A to D, the spreads of B to D, then band B's left half:

@terminal renders/streams.out 208-212

@terminal renders/streams.out 232-240

Each line of the second block is one check over the 200 streams: the range it allows, the range the streams' values
covered, their mean and standard deviation, and how many standard deviations the nearer end of the range is from that
mean, first as measured and then with the mean [[moved]] as far as rounding every pixel down, or up, [[moved]] it. Two
things set the ranges. Band C is noisy, as Step 4 says: its mean's standard deviation is 0.0022, eight times band B's,
and its range was once 0.146 to 0.156, which 5 of these 200 correct streams failed (the first run, before the ranges
[[moved]], is kept in `renders/streams-first.out`). And rounding: band A's two values, 0.08 and 0.24, are 20.4 and 61.2 of 255, so rounded up its mean
is 0.1536, not 0.1499, and band B's [[moved]] from 0.1511 to 0.1533, past its old top of 0.153. The ranges are now wide
enough that every nearer end is at least 7.2 standard deviations away once rounding is counted. Band C's mean, from
0.133 to 0.169, no longer sees a missing Jacobian (0.1346, Step 4); band C's spread does, from 0.066: without `J` it is
0.0502.

## Step 4 · Measured: twenty renders, four mistakes, and a cap {background}

One render cannot say whether 0.1497 is right; Lesson 149's tool can. Twenty renders, each seed's random numbers 100
frames on, each band's 20 means through `EstimateBias` against the exact mean:

@terminal renders/make.out 14-20

- Band A: -0.8%, z -7.86, significant; against its 8-bit expectation, 0.14991, z -0.33. The bias is the image's.
- Band B: -0.1%, z -1.79; band C: +0.4%, z +0.88: no bias twenty renders can see.
- Band D: -11.5%, z -109.

The Jacobian is a trade. With it, spatial reuse is right on average and as noisy as no reuse at all; without it, it is
quiet and 11.5% too dark. Temporal reuse, which reconnects nothing, is both right and quiet here. Without `J`, each
neighbour's point is weighed as though this pixel saw it at the neighbour's solid angle: points nearer here are
weighed too little, farther ones too much, and here the two did not cancel.

Then the reference app's shader changed one way at a time:

@terminal renders/make.out 21-44

| The change | Bands B to D | What it shows |
|---|---|---|
| band C without the Jacobian | C 0.1346, spread 0.0502 | band D's result |
| the Jacobian upside down | C 0.2566 | 70% too bright |
| the combined count not summed | all 0 | the count stays 0, so `W` is 0 |
| a bounce that misses not counted | B 0.1594, C 0.1583 | too few candidates counted: too bright |

- **Upside down**: the neighbour's weight should be multiplied by `J`; multiplied by `1 / J` instead, it is off by a
  factor of `1 / J^2`, right only where `J` is 1. Band C came out 0.2566 against 0.1510, 70% too bright.
- **Not summed**: each combine starts from a count of 0 and adds nothing, and `W` is 0: Finalize gives a reservoir
  with a count of 0 a `W` of 0.
- **A miss not counted**: a bounce that misses is a candidate of weight 0. Left out of the count, `M` is too small,
  and `W = sum / (M x p_hat)` too large: band B 5.5% too bright. Band A does not notice: with one candidate, a hit's
  `W` is the same whether the miss counts or not.

And one change that the checks do not see. Last frame's reservoir has its count cut to at most 20 before it is
combined. Without that cap:

@terminal renders/make.out 45-51

Bands A and B did not change: band B's count grows by 1 a frame, the one bounce, and after 8 frames it is at most 8.
Bands C and D changed in 14,227 pixels: each spatial combine adds up to three neighbours' counts to the pixel's own,
and the next frame's temporal combine takes that sum as last frame's count, so there the cap binds. A history whose
count is that large outweighs this frame's one bounce almost entirely. Yet every band stayed inside its checks (Step 5):
band C's spread rose to 0.0957, under the top of its range, 0.104, and band D's mean fell to 0.1307, above its bottom,
0.127.

## Step 5 · What the app does, and its mistakes {background}

Lesson 148's app with a new scene and reservoirs of 32 bytes, and a shader of its own. The finished app changed one way
at a time, through `RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| band C without the Jacobian | stage 5, 7 of 8 | band C's spread 0.0502 |
| the Jacobian from this pixel's point, not the neighbour's | stage 5, 7 of 8 | band C's spread 0.0502: `J` is then 1 |
| the Jacobian upside down | stage 5, 7 of 8 | band C 0.2566 |
| band D with the Jacobian too | stage 5, 6 of 8 | band D 0.1575, spread 0.0908 |
| the combined count not summed | stage 5, 1 of 8 | bands B to D black |
| a bounce that misses not counted | stage 5, 5 of 8 | band B 0.1594, its left half 0.0983, band D 0.1420 |
| an offer adding 1 to the count, as Lesson 148's does | stage 5, 0 of 8 | every band 0.0313 to 0.0759 |
| a candidate weighed by its target, not target / pdf | stage 5, 0 of 8 | every band about 0.03 |
| the visibility ray to the point's full distance | stage 5, 1 of 8 | every band darker, 0.0974 to 0.1289 |
| the floor point not [[moved]] off the floor | stage 5, 2 of 8 | every band darker, 0.0782 to 0.1143 |
| neighbours from any band | stage 5, 4 of 8 | band C 0.3518, band D 0.2803 |
| the seed without the frame | stage 5, 6 of 8 | bands B and C's spreads 0.0861 and 0.1063 |
| the panel's halves swapped | stage 5, 7 of 8 | band B's left half 0.2081 |
| one frame, not 8 | stage 5, 5 of 8 | band D 0.1473; B's spread 0.0861 |
| the reservoirs 16 bytes each, not 32 | stage 5, 5 of 8 | band D 0.1458; B's spread 0.0806 |
| the panel left out of the scene, or not [[moved]] up | stage 5, 0 of 8 | every band black |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the history's count not capped | passes, 8 of 8 | 14,227 pixels of bands C and D changed (Step 4) |
| the temporal combine at frame 0 too | stage 5, 1 of 8 | bands B to D about 0.05: it read the fill |
| the buffer not filled | passes, 8 of 8 | a correct shader never reads the fill |
| the buffer not filled, and the temporal combine at frame 0 too | passes, 8 of 8 | |
| the pixel itself allowed as a neighbour | passes, 8 of 8 | |
| the seed without the pass | passes, 8 of 8 | |

Reservoirs of 16 bytes leave half of them past the end of the buffer, and the shader reads and writes there. That is
undefined: the row is what the course's GPU did, and the validation layer reported nothing; another GPU may crash
instead.

Swapped, the panel's halves mirror every band, which keeps its mean and its spread: the check of band B's left half,
columns 64 to 95, is there for that, and it is the only one that sees it. The temporal combine at frame 0 reads a
result part nothing has written. Vulkan leaves new memory's contents undefined ("When memory is allocated, its contents are undefined"), so that part
would hold whatever was there before:
here, something harmless, and the mistake passed. So the app fills the buffer with a known word before frame 0, as
Lesson 148's does, and the mistake reads reservoirs that count 31 candidates and weigh almost nothing, on every GPU:
bands B to D came out about 0.05. The last two rows show the fill is what makes it visible, and that a correct shader
never reads it.

Six changes pass. Without the cap, the picture changed and stayed inside every check (Step 4). The fill left out is
as right as the reference, since a correct shader never reads what the fill wrote; no check can see whether the app
made it. The pixel itself as a neighbour offers its own reservoir a second time, and the seed without the pass makes pass 1
draw pass 0's numbers again: both make samples that should be independent depend on each other, by too little for any
check here to see. The visibility ray left out passed all eight, the picture the same to the byte: nothing here lies
between the floor and the panel, so the ray never meets anything. Temporal reuse in band A too passed all eight: band
A has only a mean check (both measured by the review, 12 November). Each is a rule all the same, checked only by
reading it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson150/main.cpp` (new) | Lesson 148's app, with the panel and 32-byte reservoirs | 7 |
| `apps/lesson150/shader.comp` (new) | one bounce and one visibility ray, no reuse; then last frame; then the neighbours, with the Jacobian | 8, 9, 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. What the two files
share is fixed by the app's set and its push constants, so it is the contract, given here and in the README: the frame
at set 0, binding 0, the scene at binding 1, the reservoirs at binding 2, each one 32 bytes in this order (the sample
point and the radiance leaving it in a `vec4`, the sum of weights, the count, `W`, and 4 bytes of padding), and two
`uint`s of push constants, the pass and then the frame. The names are yours; the sets, bindings, types and order are
not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
struct Res { vec4 pointL; float weightSum; uint count; float W; float pad; };
layout(set = 0, binding = 2, std430) buffer Reservoirs { Res r[]; } res;
layout(push_constant) uniform PC { uint pass_; uint frameIndex; } pc;
```

Run `RunApps.bat 150` (Linux: `./RunApps.sh 150`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 148 app: the same device, frame, set, pipeline and loop of 8 frames of two
dispatches, with a new scene, a floor and a ceiling panel made of one square, and reservoirs of 32 bytes in place of
16, filled with a known word before frame 0 as Lesson 148's are. The frame the last dispatch writes goes to the file `--out` names, with exit code 0; anything that fails is logged,
and the program ends with another code. Until `shader.comp` exists `RunApps` stops at stage 3, so for now it only has
to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Almost everything is Lesson 148's: the app never looks inside the reservoirs; it gives the shader the buffer, the
scene and the order of the dispatches. Two things change. The scene is now the floor and the panel above it, and the
panel needs no geometry of its own: it is the floor's square again, a second [[instance]] of the same bottom level,
scaled and lifted by its transform, and told apart by its custom index. And a reservoir now holds a point and its
radiance, 32 bytes, so the buffer doubles; Lesson 148's fill stays, for the same reason, and the same word. The figure is
the scene.

@figure scene

@rules
== From Lesson 148
Lesson 148's app, renamed: the log category `Lesson150`, the program `lesson150`, the title "ReSTIR for indirect light"; the option `out`; exit code 0 once the frame is written, another on any failure; the instance with validation on | `RunApps` runs `app --out <file>`; stage 4 fails on any code but 0, and on any "Validation Error" or "SYNC-HAZARD" line in the log (warnings pass), which reaches the log only when the instance enables the layer (Lesson 56, Step 8). No check reads the names.
the device, the functions, each build's barrier, the command pool for the graphics queue's family, the frame 256 by 128 `VK_FORMAT_R8G8B8A8_UNORM` and its read-back, the set's three bindings for the compute stage and their writes, the pipeline with the set's [[layout]] and 8 bytes of push constants, as Lesson 148's | the same ray query device and the same frame (Lesson 148, Step 7). The pool's family is checked only by reading it: this GPU has one queue family (`VUID-vkQueueSubmit2-commandBuffer-03878`).
the plan `PlanPathTracer({256, 128}, 1, 1, local)`, `local` the shader's group size as reflected, and its groups for every dispatch; for each frame 0 to 7 and in it for each pass 0 and 1: push {pass, frame}, dispatch, and the barrier from the compute stage's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; then the frame's copy and the PNG | the contract's two words, and the shader's two passes (Step 8's figure). One frame instead of 8: band D 0.1473 and band B's spread 0.0861, 5 of 8 (`renders/variants.out`, lines 341 to 380). The barrier after each dispatch: every dispatch reads what the one before wrote. Lesson 148 measured that leaving it out showed nothing (Lesson 148, Step 4); it is required all the same, and checked only by reading it.
== The scene
no box: one bottom level, the floor's square, 100 across at y = 0, two triangles | the panel is the same square, placed by its [[instance]].
two [[instances]] of it: custom index 0 with no transform, the floor; custom index 1 with the transform, column by column, {0.03, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.03, 0, 0, 0.3, 0, 1}, the panel | x and z times 0.03, 100 across to 3, from -1.5 to 1.5, and [[moved]] up to y = 0.3 (Step 1). The shader knows the panel by its custom index, 1 (Step 8). Measured: the panel left out, every band black, 0 of 8 (lines 248 to 340); not [[moved]] up, left at y = 0, the same (lines 978 to 1070).
== The reservoirs
one buffer of 3 × 256 × 128 × 32 bytes, storage and transfer destination usage, device-local memory; binding 2 written with the whole buffer, as Lesson 148's | three parts of 32,768 reservoirs of the contract's 32 bytes (Step 8's figure). Lesson 148's 16 bytes a reservoir: the shader read and wrote past the buffer's end, band D 0.1458 and band B's spread 0.0806, 5 of 8, and the layer said nothing (lines 208 to 247). What an access beyond a buffer does is this GPU's answer, not a rule: another GPU may crash.
before the first dispatch, the whole buffer filled with the 32-bit word 31 (`vkCmdFillBuffer`, offset 0, `VK_WHOLE_SIZE`), then a barrier from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`'s `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute stage's `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, as Lesson 148's (Lesson 148, Step 7) | a correct shader writes every reservoir before it reads it, so the fill changes nothing for it: without the fill all eight passed (lines 567 to 576). It is there for a shader that reads a part nothing has written: device-local memory is not cleared, and filled, such a part holds reservoirs that count 31 candidates with a weight of almost nothing, the float whose bits are 31, on every GPU. Measured: the temporal combine at frame 0 too then made bands B to D about 0.05, 1 of 8 (lines 484 to 566), where without the fill it passed (lines 577 to 586). The barrier from all transfer stages: Lesson 148 measured a synchronization hazard with the clear stage alone (Lesson 148, Step 7).

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 148 app has everything but the scene's change and the size. The panel is a second `AsInstanceDesc` with the
same `blas` as the floor, through `MakeInstance` (Lesson 114); its `transform` is column-major, as the figure writes it.
The fill is `vkCmdFillBuffer`, recorded before the first dispatch, which needs the buffer's transfer destination usage.
The trap: the top level now counts two [[instances]] of one bottom level, and the box's vertices, indices and
structure go entirely.

@pseudo
from your Lesson 148 app, renamed:
    FRG_LOG_CATEGORY_FILE(Lesson150)
    Arguments("lesson150", "ReSTIR for indirect light")
    InstanceBuilder: SetApplicationName("lesson150")
take out the box: its vertices, indices and bottom level
floor = the square's bottom level, as before
for k in 0 and 1:
    desc: transform identity, customIndex k, blas floor
    if k is 1: transform {0.03, 0, 0, 0,  0, 1, 0, 0,
                          0, 0, 0.03, 0,  0, 0.3, 0, 1}   (column-major)
    MakeInstance(desc); on refusal: Fail
the top level of the two
reservoirs = BufferBuilder: size 3 * W * H * 32,
             STORAGE_BUFFER | TRANSFER_DST usage, DeviceLocal memory
ImmediateSubmit, recording, after the frame's transition to GENERAL:
    vkCmdFillBuffer(reservoirs, 0, VK_WHOLE_SIZE, 31)
    a barrier: ALL_TRANSFER, TRANSFER_WRITE
            -> COMPUTE, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
everything else as Lesson 148's: the set, the pipeline, the plan,
    8 frames of two passes, a barrier after each, the copy, the PNG

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · One bounce, and one visibility ray {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame, run twice a
frame. Pass 0 finds the pixel's floor point, traces one cosine-weighted bounce from it, and makes a reservoir of that
one candidate: the point where the bounce hit the panel and the radiance leaving it, or nothing for a miss; it stores
it in part 0. Pass 1 reads it back, traces one visibility ray to the point it kept, writes the estimate into the frame,
and stores the reservoir in this frame's result part for next frame. Every band works this way for now, which is band
A's whole job; Steps 9 and 10 add the reuse to bands B to D. Its declarations are Step 6's contract.

@idea
This is Lesson 148's shader with a point in place of a light. A light had a fixed place and power; a sample point is
wherever this frame's bounce landed, so the reservoir stores the point and its radiance, and the target, which is not
stored, is worked out again from them when it is needed. The candidate's weight is its target over the pdf of the
bounce that found it, and for a cosine-weighted bounce the cosine and the pi cancel: what is left is the albedo times
the radiance (Step 1). One thing is not Lesson 148's: a reservoir's count is no longer counted by its offers. A bounce
that misses is still a candidate, of weight 0, so pass 0 starts its reservoir at a count of 1 before it traces, and
the offer only adds the weight. The figures are one bounce, and one frame's two passes.

@figure bounce

@figure frame

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 6; the file `shader.comp` beside `main.cpp` | below 460 the compiler does not know `rayQueryEXT`: measured at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 1071 to 1083). The app loads `shader.comp` and counts its groups from the size it declares, 32 by 16 of 8 by 8 here. Stage 3's one check, "Each pixel traces its bounce, and one visibility ray", looks for `OpRayQueryInitializeKHR`, which any ray query compiles to.
the pixel: the global invocation [[id]]'s x and y, an invocation outside 256 by 128 returning at once; the band x / 64; the pixel's index y × 256 + x | the index of its reservoir in each part. 256 by 128 is the groups exactly: the return is checked only by reading it.
the parts, as offsets in reservoirs from the buffer's start: part 0 at 0; this frame's results at 32,768 × (1 + frame mod 2); last frame's at 32,768 × (1 + (frame + 1) mod 2) | Lesson 148's turns (the figure): frame f + 1 reads, as last frame's, the part frame f wrote. Step 9 reads it.
one stream a pixel: Lesson 139's `PixelRng(x, y, 256, frame × 2 + pass)`, drawn from with your PCG's `NextFloat` | new numbers in every pass of every frame. Without the frame in it, every frame drew the same numbers: bands B and C's spreads 0.0861 and 0.1063, 6 of 8 (lines 835 to 863). Without the pass, pass 1 drew pass 0's numbers again and all eight passed (lines 825 to 834): a correlation no check here sees, so it is checked only by reading it. The checks allow for any correct stream (Step 3).
== What a ray meets
a trace from o along d up to tmax: one ray query, `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, tMin 0, proceeded to the end; nothing committed: nothing, at tmax; otherwise the panel when the committed custom index is 1, else the floor, at the committed distance | the floor and the panel are the app's two [[instances]] (Step 7). Proceeded to the end, the query commits the nearest hit: a bounce must know what it met first.
the panel's radiance at a point: 0.16 where the point's x is below 0, 0.48 otherwise | Step 1. Swapped, every band was the same picture mirrored, with the same mean and spread; only band B's left half saw it, 0.2081, 7 of 8 (lines 957 to 977).
the floor point of pixel (x, y): a trace from the eye ((x mod 64 + 0.5) / 64 × 2 − 1, 0.25, (y + 0.5) / 128 × 2 − 1) straight down, (0, −1, 0), tmax 10; the hit point [[moved]] off the floor by your `OffsetRayOrigin` port (Lesson 130, Step 9) with the normal (0, 1, 0) | each band is the same floor, x and z from -1 to 1, seen from just under the panel at 0.3. The bounce and the visibility ray start from this point at tMin 0, and on the floor itself a ray can meet the floor it leaves: without the offset every band came out darker, 0.0782 to 0.1143, 2 of 8 (lines 671 to 744). A function of the pixel, since Step 10 needs a neighbour's point too.
== The bounce
a cosine-weighted direction about (0, 1, 0), from two numbers r and then u: φ = 2π u, and (cos φ √r, √(1 − r), sin φ √r) | its pdf is cos θ / π, the cosine at the floor point over π (Lesson 137, Step 8 draws the same way): what the candidate's weight divides by.
the target at a floor point p of a sample point s with radiance L: (0.5 / π) × L × max(d.y, 0) / \|d\|, with d = s − p | (albedo / π) × L × cos θ_p: the floor's BRDF, the light leaving s, and the cosine at p, d.y over the length (Step 1's figure). No visibility in it: the visibility ray comes once, at the end.
pass 0's reservoir: no point, a sum of 0, a count of 1, `W` 0; the bounce from p with tmax 10; on the panel, the hit point and its radiance as one `vec4`, offered with the weight 0.5 × L, its target and the number 0; then finalised | one candidate, the bounce, so a count of 1 whether it hits or misses: a miss is a candidate of weight 0 (Step 1). Not counted, too few candidates are counted: band B 0.1594 and its left half 0.0983, 5 of 8 (lines 165 to 207). The weight is p_hat / pdf = (albedo / π) L cos θ / (cos θ / π) = albedo × L; weighed by its target instead, every band came out about 0.03, 0 of 8 (lines 864 to 956). The number 0: the one candidate is always kept.
== The reservoir, changed from Lesson 148's
offer (point, weight, target, u): the sum grows by the weight; then, when u × the sum is below the weight, the point is kept, and its target kept beside the reservoir; the count does not change | here a reservoir's count is set where candidates are counted: 1 for the bounce in pass 0, and a combine adds the other reservoir's count (Step 9). An offer that adds 1 to the count, as Lesson 148's does, made the counts too large and every band too dark, 0.0313 to 0.0759, 0 of 8 (lines 381 to 473). The target kept is a local of the invocation, not stored.
finalise: `W` = the sum / (count × the target kept), or 0 when the count is 0 or the target kept is not above 0 | Lesson 145's `FinalizeReservoir` (Lesson 145, Step 9). Here the guard binds: a bounce that misses leaves a count of 1, a sum of 0 and no target kept, so `W` is 0 and the pixel shows 0.
== Pass 1
the reservoir read from part 0; when its `W` is above 0, one visibility ray from p toward the kept point, tmax the distance × (1 − 1e-4), and the estimate the target × `W` if it met nothing, else 0; the estimate 0 when `W` is not above 0; the reservoir stored at this frame's result part; the estimate written as a grey, alpha 1 | the point kept is the estimate's sample, and the target × `W` its value (Lesson 145). Left out, all eight passed and the picture was the same to the byte (measured by the review): nothing here lies between the floor and the panel, so this ray is checked only by reading it. The 1e-4 stops the ray just short of the panel the point lies on: to the full distance, every band came out darker, 0.0974 to 0.1289, 1 of 8 (lines 587 to 670). The result part is what Step 9 reads next frame. Every frame writes the image again: the checks read the last.
every band this way, for now | Steps 9 and 10 give bands B to D their reuse.

@checks `RunApps` runs the app from this step on. Five of the eight checks pass already: band A's mean; the means of bands B and C and band B's left half, which are no reuse's for now and so unbiased; and band C's spread, which wants about as much noise as no reuse has (Step 3). Band B's spread wants less, and band D's two checks want the neighbours without `J`: they wait for Steps 9 and 10.

@hint
Your Lesson 148 shader has the PCG functions, `OffsetRayOrigin`, `Offer` and `Finalize`: change the reservoir's first
member to a `vec4`, and take the count out of the offer. A function that also answers "what did it hit" can return
the distance and fill an `out` parameter. The committed custom index is
`rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)`, the distance `rayQueryGetIntersectionTEXT(q, true)`. The
trap: the target needs the point and its radiance, so keep them together in the `vec4` you store.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the declarations of Step 6
kPi = 3.14159265358979; kAlbedo = 0.5; kPixels = 256 * 128
kNeighbours = 3; kRadius = 8; kHistoryCap = 20   (for Steps 9 and 10)
PcgHash, NextUint, NextFloat, PixelRng, OffsetRayOrigin:
    as your Lesson 148 shader
PanelRadiance(x): 0.16 if x.x < 0, else 0.48
Trace(o, d, tmax, out what):
    a ray query: Opaque, 0xFF, o, tMin 0, d, tmax; proceed to the end
    nothing committed: what = 0; return tmax
    what = 2 if the committed custom index is 1, else 1
    return the committed distance
FloorPoint(px):
    eye = ((px.x % 64 + 0.5) / 64 * 2 - 1, 0.25,
           (px.y + 0.5) / 128 * 2 - 1)
    t = Trace(eye, (0, -1, 0), 10, what)
    return OffsetRayOrigin(eye + (0, -1, 0) * t, (0, 1, 0))
CosineDirection(inout state):
    r = NextFloat; phi = 2 * kPi * NextFloat; q = sqrt(r)
    return (cos(phi) * q, sqrt(1 - r), sin(phi) * q)
Target(p, s): d = s.xyz - p
    return kAlbedo / kPi * s.w * max(d.y, 0) / length(d)
Offer(inout r, inout keptTarget, sampleL, weight, target, u):
    r.weightSum += weight
    if weight > 0 and u * r.weightSum < weight:
        r.pointL = sampleL; keptTarget = target
Finalize(inout r, keptTarget):
    r.W = 0 if r.count is 0 or keptTarget <= 0
          else r.weightSum / (r.count * keptTarget)

main:
    px = global id .xy; if outside 256 x 128: return
    band = px.x / 64; index = px.y * 256 + px.x
    previous = kPixels * (1 + (frame + 1) % 2)
    current = kPixels * (1 + frame % 2)
    p = FloorPoint(px)
    state = PixelRng(px.x, px.y, 256, frame * 2 + pass)
    if pass is 0:
        r = (no point, sum 0, count 1, W 0, pad 0); kt = 0
        d = CosineDirection(state); t = Trace(p, d, 10, what)
        if what is 2 (the panel):
            s = (p + d * t, PanelRadiance(p + d * t))
            Offer(r, kt, s, kAlbedo * s.w, Target(p, s), 0.0)
        Finalize(r, kt)
        res.r[index] = r; return
    r = res.r[index]
    value = 0
    if r.W > 0:
        d = r.pointL.xyz - p; dist = length(d)
        Trace(p, d / dist, dist * (1 - 1e-4), what)
        value = Target(p, r.pointL) * r.W if what is 0, else 0
    res.r[current + index] = r
    imageStore(frame, px, (value, value, value, 1))

@mine

@seen Stages 3 and 4 pass, and stage 5 passes 5 of its 8 checks. Band B's spread fails at 0.0864, as noisy as band A's,
since nothing is reused yet; band D's mean, 0.1498, and its spread, 0.0863, are no reuse's too.

## Step 9 · Last frame {think}

@job
`shader.comp` again: temporal reuse, in pass 0 of bands B, C and D. From frame 1 on, after the bounce's reservoir is
finalised, it is combined with this pixel's own result from last frame, read from last frame's part, its count cut to
at most 20. Temporal reuse is this step's technique, and band B's spread check is the one that fails without it
(Step 8).

@idea
Last frame's result at this pixel is a reservoir like any other, and the combine is Lesson 148's: another reservoir's
point is offered as one candidate standing for all it saw, weighed by its target here times its `W` times its count,
and the counts add. Here is the same floor point that found it, and a point on the panel seen from the same place
covers the same solid angle: no Jacobian (Step 2). One thing [[moves]]: since an offer no longer counts (Step 8), the
combine adds the other's count itself, after the offer. And the cap: a history counts for its count, so before it is
combined its count is cut to 20, so that it can never outweigh this frame's bounce for good (Step 4).

@figure frame

@rules
combine (into, other, p, u): the target here, the target at p of other's point when other's `W` is above 0, else 0; other's point offered to `into` with the weight (the target here × other's `W` × other's count), that target and u; then `into`'s count grows by other's count | Lesson 145's `CombineReservoirs` (Lesson 145, Step 10), with the count added by the combine, not the offer. Not summed, each combined reservoir kept a count of 0 and so a `W` of 0: bands B to D black, 1 of 8 (`renders/variants.out`, lines 82 to 164).
in pass 0 of bands 1, 2 and 3 (band 0 too passed all eight, measured by the review: checked only by reading it), from frame 1 on, after the bounce's reservoir is finalised: last frame's reservoir, read at last frame's part and this pixel's index, its count cut to at most 20; a reservoir started empty, its count 0; the fresh one combined, then last frame's, each with the next number; finalised, and it replaces the fresh one, which pass 0 then stores at part 0 | Frame 0 has no last frame: its result part is not written yet, and holds Step 7's fill. Combined in frame 0 too, it read the fill, reservoirs that count 31 candidates and weigh almost nothing: bands B to D came out about 0.05, 1 of 8 (lines 484 to 566).
the cap, 20 | band B never reaches it: one bounce a frame for 8 frames. Bands C and D do once Step 10 adds the neighbours' counts: without the cap, 14,227 of their pixels changed and all eight passed (Step 4; lines 474 to 483), so it is checked only by reading it.

@checks Band B's checks all pass after this step. Band C's spread now fails: with last frame alone it is as quiet as band B's, and it waits for the neighbours and their Jacobian (Step 10).

@hint
`min` on two `uint`s; the frame is the pushed `frameIndex`. A loop over two reservoirs, the fresh one and then the old,
keeps the two combines the same code. The trap: add the count after the offer, and to the new reservoir, not the one
being offered.

@pseudo
temporal = band >= 1
in pass 0, after Finalize(r, kt):
    if temporal and frame > 0:
        old = res.r[previous + index]; old.count = min(old.count, 20)
        m = (no point, sum 0, count 0, W 0, pad 0); mt = 0
        for o in r, then old:
            target = Target(p, o.pointL) if o.W > 0, else 0
            Offer(m, mt, o.pointL, target * o.W * o.count, target,
                  NextFloat(state))
            m.count += o.count
        Finalize(m, mt); r = m

@mine

@seen Stage 5 passes 5 of 8 again, but not the same five. Band B's spread passes now, 0.0642, and band C's fails at the
same 0.0642, below its 0.066: bands B, C and D are all band B for now. Band D's mean, 0.1506, and its spread, 0.0642,
wait for Step 10.

## Step 10 · The neighbours, and the Jacobian {think}

@job
`shader.comp` again: spatial reuse, in pass 1 of bands C and D. Before the visibility ray, the pixel's reservoir is
combined with those of 3 random neighbours within 8 pixels, in its own band. A neighbour's point was found from the
neighbour's floor point: in band C its weight is multiplied by the Jacobian, which turns the solid angle it covers seen
from there into the one it covers seen from here; band D leaves the Jacobian out, the mistake kept to be measured. The
Jacobian is this step's technique, and band C's spread check is the one that fails without it.

@idea
The combine is Step 9's; what is new is whose point it is. Seen from the neighbour, the point covered one solid angle;
seen from here, nearer or farther, another, and the weight the neighbour gave it was in its own (Step 2). `J` is the
ratio: the cosines at the point, and the squares of the distances, there against here. Both floor points are needed,
so `J` takes the neighbour's floor point too, found again from its pixel, as Step 8 made possible. The pixel's own
reservoir goes in first, without `J`: there and here are the same point. The figure is the Jacobian.

@figure jacobian

@rules
the Jacobian, J (here, there, s): (cos φ_here / cos φ_there) × (d_there² / d_here²), with d the distance from a floor point to the point s and cos φ = (the height of s above that floor point) / d | Step 2: dω_here / dω_there for the same point, the panel's normal straight down. Upside down, band C came out 0.2566, 7 of 8 (`renders/variants.out`, lines 30 to 51).
in pass 1 of bands 2 and 3, after the reservoir is read: a reservoir started empty; the pixel's own combined first, with the next number; then 3 neighbours, each q = the pixel + (⌊u × 17⌋ − 8, ⌊u × 17⌋ − 8) from the next two numbers, and a third number for its combine; finalised, and it replaces the pixel's before the visibility ray | 3 neighbours within 8 pixels: 17 positions across, −8 to 8. The pixel's own first, so that it stands in the result with its count. The order of the numbers is yours: the checks allow for any correct stream (Step 3).
a neighbour skipped when it is outside the pixel's band or the image, or is the pixel itself; otherwise its reservoir read at part 0, at q's index | part 0 holds this frame's pass 0 results, last frame's already in them. Each band is the same floor from x = -1 to 1, so across a band's edge the neighbour's floor point is at the other end of the floor: neighbours from any band made band C 0.3518 and band D 0.2803, 4 of 8 (lines 764 to 814). The pixel itself drawn as a neighbour offers its own reservoir a second time; that passed, 8 of 8 (lines 815 to 824), so it is checked only by reading it.
in band 2, each neighbour's weight multiplied by J (p, the neighbour's floor point, its kept point), when its `W` is above 0; in band 3 not; the pixel's own combined without J in both | Step 2. Without it, band C's spread came out 0.0502, quiet like band D's, 7 of 8 (lines 11 to 29); with this pixel's point for the neighbour's, `J` is 1 and the same, 7 of 8 (lines 745 to 763). Band D keeps the mistake to be measured: with `J` too, band D 0.1575, spread 0.0908, 6 of 8 (lines 52 to 81).

@checks The last checks pass: band C's spread, and band D's mean and spread, which want the neighbours without `J`.

@hint
`distance(a, b)`; the height of s above a floor point is s's y less the point's y. The neighbour's floor point is
Step 8's `FloorPoint(q)`. `continue` skips a neighbour; GLSL compares two `ivec2`s with `==`.

@pseudo
Jacobian(here, there, s):
    dh = distance(s, here); dt = distance(s, there)
    return ((s.y - here.y) / dh) / ((s.y - there.y) / dt)
           * (dt * dt) / (dh * dh)
spatial = band >= 2; jacobian = band is 2

in pass 1, after r = res.r[index]:
    if spatial:
        m = (no point, sum 0, count 0, W 0, pad 0); mt = 0
        combine r into m as Step 9 does, with NextFloat(state)
        for n below 3:
            q = px + (int(NextFloat * 17) - 8, int(NextFloat * 17) - 8)
            u = NextFloat(state)
            if q is outside the band, outside the image, or q is px: skip
            o = res.r[q.y * 256 + q.x]
            target = 0; J = 1
            if o.W > 0:
                target = Target(p, o.pointL)
                if jacobian: J = Jacobian(p, FloorPoint(q), o.pointL.xyz)
            Offer(m, mt, o.pointL, target * o.W * o.count * J, target, u)
            m.count += o.count
        Finalize(m, mt); r = m

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 150           # Linux: ./RunApps.sh 150
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 8 of 8 (12 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's wider ranges, the check of band B's left half, the move of the shader out of the folder for you to write and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
ReSTIR GI, the 2021 paper that brought reservoirs to indirect light, keeps exactly this: a sample point and its
radiance, reused in time and in space, with the Jacobian for every reconnection. It goes further where this lesson
stops: the points are anywhere in the scene, not on one panel, and the neighbours are checked for depth and normal,
as Lesson 148's box said production renderers do; Lesson 148 itself checked only the height. Lesson 151's denoiser takes over where reuse leaves noise.
@end

# Where this shows up next

- [Lesson 151](lesson:151) is the denoiser pass.
