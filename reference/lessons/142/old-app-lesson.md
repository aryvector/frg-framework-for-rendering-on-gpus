lesson: 142
title: Russian roulette
emoji: 🎲
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 141, about ten minutes. A colleague draws three directions from the lobe and one from the light,
and their MIS estimate comes out almost three times the answer under the large light. Before you open a hint, say how
much of the weight three lobe samples get together.

@fixit 141a

# Before you start

@outcome
How a path ends. Stopped after a fixed number of bounces, it leaves light out; given every bounce it could need, it costs
rays no one can afford. **Russian roulette** ends paths at random and divides the survivors' **throughput** by their
chance of surviving: no limit, no light left out, and far fewer rays. In a furnace, a closed box whose walls all emit and
reflect the same, so the exact answer is known: four bands, a limit of 4, a limit of 64, roulette from the first bounce,
and roulette after 3 sure bounces, each counting its own rays on the GPU. Measured first: the four bands, three mistakes,
and what sure bounces buy. Then you write the app and its shader: Lesson 135's app with the box and the
counters, and a shader that ends its paths four ways, first by fixed limits, then by Russian roulette.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Where to stop a path {background}

The box runs from -1 to 1 on every axis, the camera at its centre. Every wall emits `E` = 0.1 and [[reflects]] `a` = 0.8 of
what reaches it, so a path brings back 0.1 from the first wall it reaches, 0.1 x 0.8 from the second, 0.1 x 0.8^2 from
the third, and so on for ever: `E / (1 - a)` = 0.5 in all, at every pixel.

The path's **throughput** is what the next wall's light is multiplied by: 1 at the start, times 0.8 at each wall.

@figure walls

A path stopped after 4 bounces has reached 5 walls: `E (1 + a + a^2 + a^3 + a^4)` = 0.336, a third of the light missing,
the same in every pixel. That is **bias**: no number of samples fixes it. Stopped after 64, it is right to six digits,
0.4999997, and costs 65 rays a path, most of them bringing back almost nothing: the 65th wall adds 0.1 x 0.8^64, less
than a millionth.

## Step 2 · Russian roulette {background}

At each wall, after its light is added, draw a random number: with chance 0.2 the path ends; with chance 0.8 it goes on,
and its throughput is divided by 0.8.

@figure roulette

Why it is still right: whatever the rest of the path would bring back, `X` on average, is now 0 with chance 0.2 and
`X / 0.8` with chance 0.8, and `0.8 x X / 0.8` is `X`. Every wall still counts in full on average, with no limit at all.
How long a path runs: it reaches a first wall for sure and each next one with chance 0.8, 5 walls on average, 5 rays.

What it costs: a path's light is now random. Here the division by 0.8 cancels the wall's 0.8 exactly, so the
throughput stays 1 and a path brings back 0.1 for each wall it reaches: 0.1 if it ends at the first, 1.2 if it reaches
twelve. Worked out, the number of walls spreads by `sqrt(0.8) / 0.2` = 4.47, so one path spreads by 0.447 and 16 by
0.112.

**Sure bounces first**: play the roulette only after the first few walls. Band D reaches 4 walls for sure, 0.295 of the
light without any noise, and only the rest is random; there each wall adds 0.1 x 0.8^3 = 0.0512, 0.512 times what it adds
in band C, so the spread is 0.512 times band C's, 0.057, for 3 rays a path more.

## Step 3 · Measured: the four bands {background}

The reference app's `shader.comp`, 256 by 128, 16 paths a pixel, then 256; each band's mean and spread taken as `RunApps`' checks
take them, and its rays a path from the shader's own counters (`renders/measure142.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-15

@image 142-given.png,142-many.png Left: 16 paths a pixel, as the reference app draws them. Right: 256. Bands A to D, left to right.

Band A came out 0.3373 and band B 0.4980: the 8-bit steps nearest 0.3362 and 0.4999997, 86 and 127 of 255, with no
spread at all. Band C came out 0.5025 at 5.02 rays a path, spread 0.1119, the 0.112 worked out; band D 0.4995 at 7.99
rays, spread 0.0568. With 256 paths both spreads fell four times, 0.0279 and 0.0142, the square root of 16. Band B spent
65 rays a path, 13 times band C's, for an answer no more right. The validation layer reported nothing in any run.

These numbers come from one stream of random numbers, and yours will be another: your shader draws its numbers in its
own order. So the reference app was also run with 32 other streams, its generator seeded with frames 1 to 32 in place
of 0, each through the app as `RunApps` runs it and read as its checks read the picture (`renders/streams.py`,
`renders/streams.out`). Band B came out the same in all 32, and band A within 0.0001, its first eight pixels being
the counters, band C's and D's rays among them; band C's mean ranged from 0.4977 to 0.5013 and its
spread from 0.1099 to 0.1135, band D's 0.4979 to 0.5017 and 0.0559 to 0.0583. Every check passed in all 32, and every
window's nearer edge was 10 or more standard deviations of that scatter away: a correct shader's own stream cannot move
a check across its edge. A GPU may also store a value that falls between two of the 255 levels as either of them: the
specification says implementations "should round to nearest", not that they must. So the same 32 streams were run with
every pixel rounded down to a level, and again rounded up: every check passed in all of them, the nearest edge 8
standard deviations away. Another GPU's own precision in `sqrt`, `cos` and `sin` was not run here.

## Step 4 · Measured: three mistakes, and what sure bounces buy {background}

@terminal renders/make.out 16-45

| The change | Band C | Band D |
|---|---|---|
| the throughput not divided by 0.8 | 0.2780 | 0.3859 |
| divided by 0.2, the chance of ending | white | white |
| the survival test the wrong way round | 0.1247, 1.25 rays a path | 0.3082, 4.25 rays a path |

- **Not divided**: each wall past the first now counts 0.8 x 0.8 of the one before, `0.1 / (1 - 0.64)` = 0.278 in band C.
  The paths that ended are never made up for.
- **Divided by 0.2**: each survivor carries 4 times its share: every wall past the first counts 4 times the one before,
  and the sum never settles. White.
- **The wrong way round**: paths end with 0.8 and survive with 0.2, 1.25 walls on average, and each survivor is divided
  by 0.8, not 0.2: `0.1 / (1 - 0.2)` = 0.125.

@figure sure

What a target noise costs is the rays a path times the spread squared. Every sure bounce paid here: 0.0629 for band C,
0.0258 for 3 sure bounces, 0.0047 for 8. That is this box: every path is the same until the roulette makes it random,
which is why band B has no spread at all. In a real scene the sure bounces' own directions are random too, and a path's
first few bounces carry the most light, which is why renderers start the roulette after a few bounces, not at the first.

## Step 5 · What the app does, and its mistakes {background}

Lesson 135's app, with the floor replaced by the box and a storage buffer of eight counters at binding 2: rays for each
band, then paths for each band, added to by the shader with `atomicAdd`, and logged after the frame as rays a path.

@figure box

What the shader shares with the app is Lesson 135's two bindings and two push constants, and the counters: four `uint`s
of rays, then four of paths, one of each for every band. That is the contract, given here and in the README; the names
are yours:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2) buffer Counters { uint steps[4]; uint paths[4]; } counters;
layout(push_constant) uniform PC { uint maxBounces; uint samples; } pc;
```

The order of the box's faces is part of the contract too: the app stores them as the figure lists them, and the
shader's own table of normals is in the same order. The finished app changed one way at a time, through `RunApps` with
the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| the throughput not divided by 0.8 | stage 5, 4 of 8 | band C 0.2780, band D 0.3859 |
| divided by 0.2 | stage 5, 4 of 8 | bands C and D white |
| the survival test the wrong way round | stage 5, 4 of 8 | band C 0.1247, band D 0.3082 |
| band D with 1 sure bounce | stage 5, 7 of 8 | band D's spread 0.0899 |
| the box's [[instance]] with mask 0x02 | stage 5, 1 of 8 | every band 0 |
| the box's floor and ceiling swapped | stage 5, 2 of 8 | every band about 0.21 |
| the floor's corners across the face, not round it | stage 5, 2 of 8 | band A 0.3168, the others about 0.43 |
| the counters not written into the set | stage 4 | VUID-vkCmdDispatch-None-08114 |
| the counters without the storage buffer usage | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00331` |
| the descriptor allocator without the storage buffer | stage 4 | exit code 1: "Allocating the set failed: OutOfMemory" |
| the counters' host-read barrier left out | passes, 8 of 8 | the right counts, by luck |
| the counters added without atomics | stage 5, 6 of 8 | (0, 0) rgb(0, 64, 1) and (6, 0) rgb(0, 64, 0): counts 8 times too small |
| the paths counted once a pixel, not once a path | stage 5, 7 of 8 | (6, 0) rgb(0, 32, 0) |
| 256 paths pushed, not 16 | stage 5, 4 of 8 | spreads 0.0279 and 0.0142; the counts 16 times larger |

`RunApps` checks the picture, not the log, so the app writes the counters into the picture: their 32 bytes over pixels
(0, 0) to (7, 0) (Step 7), where two checks read band A's rays and band C's paths. That is what catches the counters
added without atomics, whose adds race, which the specification leaves undefined: here band A logged 81,920 rays and
16,384 paths, where 655,360 and 131,072 belong. It also catches the paths counted once a pixel. One row still passes:
the counters' host-read barrier left out. Without it the shader's writes are never made available to the host: the
specification makes a barrier whose destination access is a host read the step that does it. That is undefined
behaviour, and no check sees it here: this GPU's memory gave the right counts all the same. Another GPU may not.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson142/main.cpp` (new) | Lesson 135's app, with the box and the counters | 7 |
| `apps/lesson142/shader.comp` (new) | paths in the box, ended by a limit; then by Russian roulette | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 142`
(Linux: `./RunApps.sh 142`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app: the box and the counters {think}

@job
`main.cpp`, new, from your Lesson 135 app: the floor becomes the closed box of the figure, and a storage buffer of eight
counters joins the set at binding 2, zeroed before the frame and read back after it: one log line a band, and the
eight counters written over the frame's first eight pixels, where two checks read them. Its result is the frame in
`--out` and exit code 0, with the four bands' rays a path in the log; anything that fails is logged and
ends the program with another code. Until there is a shader, `RunApps` stops before it runs the app, so for now it only
has to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Two new things, each with one idea. The box: the shader needs to know which wall a ray hit, and the cheapest answer is
the order of the triangles. A hit reports its primitive index, the triangle's place in the geometry; with two triangles
a face and the faces stored in a fixed order, that index over 2 is the face, and the shader keeps its own table of the
faces' normals in the same order (the figure). The counters: the GPU adds to them, and the CPU reads them, so they live
in memory both can see, and each side must make the other's writes visible: a flush after the CPU's zeros, a barrier
and an invalidate before the CPU's read (Lesson 16, Step 13). `RunApps` reads only the picture, so the counters go into
it: their 32 bytes over the first eight pixels of row 0, one counter a pixel.

@figure box

@rules
== From Lesson 135
Lesson 135's app, renamed: the log category `Lesson142`, the program `lesson142`, the title "Russian roulette" | the same app under this lesson's name. `RunApps` reads only the picture, so the names are for you and the log.
the option `out`, where the frame is written; exit code 0 once it is, another on any failure; the instance with the validation layer on | `RunApps` runs `app --out <file>`. Stage 4 fails on a non-zero exit code, on no image at `--out`, on any line of the log with "SYNC-HAZARD" and on any line with "Validation Error"; a "Validation Warning" or "Validation Performance Warning" passes. The layer's lines reach the log only when the instance enables it (Lesson 56, Step 8).
the device with ray queries, the acceleration-structure functions, the top level, the frame (`VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source) and its read-back, the set's bindings 0 and 1, the pipeline with the set's [[layout]] and 8 bytes of push constants, the push constants recorded before the dispatch, the command pool for the graphics queue's family, the commands and the end: all as Lesson 135's | the shader reads the same two bindings and push constants (Step 5's contract). Without the push constants recorded, Lesson 135's app stopped stage 4 on `VUID-vkCmdDispatch-maintenance4-08602` (Lesson 135, Step 5). The pool's family is checked only by reading it: this GPU has one queue family (Lesson 126, Step 7).
== The box
24 corners, four a face, every coordinate -1 or 1; the faces in the figure's order: the floor (y = -1), the ceiling (y = 1), left (x = -1), right (x = 1), back (z = -1), front (z = 1) | the shader finds a face as the hit's primitive index over 2 and reads its normal from its own table in this order. With the floor and the ceiling swapped, a ray left the ceiling on its outside and escaped: every band about 0.21, 2 of 8 (Step 5).
each face's four corners in order round the face, and its indices 4f + 0, 1, 2 and 4f + 0, 2, 3 for face f | triangles 2f and 2f + 1 are then face f, and together they cover it only if the corners go round it: with the floor's corners across it, rays escaped through the gap: band A came out 0.3168 and the others about 0.43, 2 of 8 (Step 5).
one bottom level of the 24 corners and 12 triangles; one [[instance]], the identity, custom index 0, mask 0x01 | a ray finds an [[instance]] only if the [[instance]]'s mask AND the ray's cull mask is not 0; the shader's rays use 0x01. Lesson 135's default, 0xFF, has that bit too and works as well; 0x01 says which bit the rays ask for. With 0x02, no ray found the box, and every band was 0 (Step 5).
== The counters
a buffer of 32 bytes, eight `uint32_t`, with the storage buffer usage, in `HostVisible` memory; zeroed, then flushed | the shader only adds, so whatever the memory held would be counted too; `HostVisible` memory need not be coherent, so the zeros are flushed for the GPU to see. Without the storage buffer usage: the layer stopped stage 4 with `VUID-VkWriteDescriptorSet-descriptorType-00331` (Step 5). The zeros and the flush are checked only by reading them: new memory here held zeros already, and nothing checks the counts (below).
the set: binding 2 a storage buffer for the compute stage in the set's [[layout]], one storage buffer more in the descriptor allocator, and the counters written there, from offset 0, the whole size | not written: the layer stopped stage 4 with `VUID-vkCmdDispatch-None-08114` (Step 5). The allocator without it: the engine refused the set, "Allocating the set failed: OutOfMemory", and the app ended with code 1, stage 4 (Step 5).
== The frame
the plan `PlanPathTracer({256, 128}, 16, 64, local)`, its rays at most logged; the push constants 1 and 16 | 16 paths a pixel, 64 bounces the most a band traces: band B's 65 rays a path. That is 34,078,720 rays at most; the frame traced 10,880,774, the four bands' counts added (`renders/runlog.out`). The shader reads only `samples`: each band carries its own limit, and `maxBounces` stays 1, as Lesson 135 pushed it. With 256 paths, both roulette bands' spreads fell below their checks, 4 of 8 (Step 5).
== After the frame
after the copy's host-read barrier, a second, from the compute shader's storage writes: `RecordHostReadBarrier` with `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` | the copy's barrier makes the image's copy visible to the host; the counters are written by the compute shader, another stage and access. Left out: all eight checks passed and the counts were right here (Step 5), but without it the writes are never made available to the host, which is undefined behaviour: the right counts were luck, and no check sees it here. Checked only by reading it.
after the submit, the counters invalidated, then one log line a band: "band A: ", its rays, " rays, ", its paths, " paths, ", and rays over paths, " rays a path" (0 when no paths) | the host reads what the GPU wrote; in memory that is not coherent, the cached copy is stale until invalidated. The lines are for you to read: `RunApps` does not (Step 5).
the frame written to `--out` with the counters' 32 bytes in place of its first 32: steps[0] to steps[3], then paths[0] to paths[3], over pixels (0, 0) to (7, 0), each `uint32_t` as it lies in memory, its lowest byte the pixel's red | two checks read them: (0, 0), band A's rays, 655,360 = 0x000A0000, rgb(0, 0, 10); and (6, 0), band C's paths, 131,072 = 0x00020000, rgb(0, 0, 2). The CPUs the course runs on store a `uint32_t` lowest byte first. The eight pixels lie in band A, whose mean they move by about 0.0002, inside its window. Copied after the counters are invalidated, not before.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet.

@hint
Your Lesson 135 app builds a bottom level from vertices and indices, and its [[instance]] with `MakeInstance` (Lesson
114); an `AsInstanceDesc`'s `mask` starts at 0xFF. The counters: `BufferBuilder` with `SetSize`, `AddUsage` and
`SetMemory` (Lesson 15), then `MappedData`, `Flush` and `Invalidate` (Lesson 16, Step 13); the set: `AddBinding`, `SetDescriptorsPerSet` and
`DescriptorWriter::WriteBuffer` (Lesson 31); `std::memcpy` for the counters' bytes into a copy of the frame's. The trap:
the counters need their own barrier; the copy's one covers the copy only.

@pseudo
from your Lesson 135 app: rename to Lesson142 / "lesson142",
    Arguments("lesson142", "Russian roulette")
corners: the 24 of the figure, four a face, round each face, in the
    order floor, ceiling, left, right, back, front
indices: for f in 0 to 5: 4f + 0, 1, 2, 0, 2, 3
box = the bottom level of 24 corners and 12 triangles
instance: identity, customIndex 0, mask 0x01, blas box; the top level
counters = buffer(32 bytes, STORAGE_BUFFER, HostVisible)
    memset its mapping to 0; Flush; on failure: Fail
set layout: Lesson 135's two bindings and
    binding 2 STORAGE_BUFFER for COMPUTE
allocator: one more STORAGE_BUFFER; WriteBuffer(2, counters, 0,
    VK_WHOLE_SIZE, STORAGE_BUFFER)
plan = PlanPathTracer({256, 128}, 16, 64, local); pushed {1, 16}
recording, after the copy's barrier:
    RecordHostReadBarrier(COMPUTE_SHADER, SHADER_STORAGE_WRITE)
after the submit: counters.Invalidate(); on failure: Fail
for band 0 to 3: log "band " + letter + ": " + steps[band] + " rays, "
    + paths[band] + " paths, " + steps / paths (0 if no paths)
    + " rays a path"
pixels = a copy of the read-back's bytes
copy the counters' 32 bytes over the start of pixels
WritePng(out, pixels, W, H)

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · A path in the box, and two fixed limits {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel of the 256 by 128 frame, in four bands
of 64 columns. Each invocation follows `samples` paths from the camera at the box's centre, wall to wall: each wall
adds its light, 0.1, times the path's throughput, and the next ray leaves the wall in a cosine-weighted direction. Band
A ends a path after 4 bounces, band B after 64; bands C and D, for now, end theirs as band B does, and Step 9 gives
them the roulette. Each invocation adds its rays and its paths to its band's counters once, and writes the average of
its paths. Its declarations are Step 5's contract.

@idea
Lesson 134's loop on the GPU (Lesson 134, Step 1): a path is a loop over walls, and the throughput is what the next
wall's light is multiplied by. Here each wall [[reflects]] 0.8 of what reaches it, and with cosine-weighted directions
`f x cos(theta) / pdf` is the albedo itself (Lesson 135, Step 2), so the throughput is simply multiplied by 0.8 at each
wall. In this furnace every wall is the same, so the picture does not depend on where the camera looks: band A comes out
0.336 at every pixel, and band B 0.5 (Step 1). The counters are a second kind of output: every invocation of a band adds
to the same two numbers, so the adds must be atomic (Lesson 58), and one add a pixel, after its paths, is enough.

@figure walls

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; Step 5's declarations; the file `shader.comp` beside `main.cpp` | as Lesson 135's shader: the app loads `shader.comp`, counts its groups from the size it declares, and binds the frame, the scene and the counters at 0, 1 and 2. Stage 3's check "Every step of a path is a ray" looks for `OpRayQueryInitializeKHR`.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns | 256 and 128 are multiples of 8, so none is outside here: checked only by reading it.
the band: the pixel's x over 64, whole: 0 to 3 for A to D | the checks read columns 0 to 63 as band A, 64 to 127 as B, and so on.
one stream a pixel: Lesson 139's PCG in GLSL, `PixelRng` of the pixel, the image's width and frame 0, then `NextFloat` for each number, in [0, 1) | any good stream gives the same checks: over 32 other streams of this generator, every check passed (Step 3).
== A path
it starts at the camera, (0, 0, 0), the box's centre, with radiance 0 and throughput 1, in a direction through the pixel with a random offset inside it: ((x mod 64 + u) / 64 - 0.5, 0.5 - (y + u') / 128 x 2, -1), normalised | in this furnace every wall is the same, so the direction does not change the value, as long as it starts inside the box.
each step a ray query from the path's point along its direction, opaque, cull mask 0x01, tmin 0, tmax 100, run to the end, and counted; no committed hit ends the path | in the closed box every ray finds a wall; one that does not has left the box (Step 5's swapped floor and ceiling).
at most 4096 steps a path | a guard: a mistake that let every path survive, such as a survival test that never comes out true, would trace for ever and hang the GPU. Dividing by 0.2 is not such a mistake: those paths end as often as before, 5.02 rays a path (Step 4), only far too bright. With roulette working, a path passes 64 walls only with chance 0.8^64, about 6 in 10 million.
the wall's normal: from a table of six, pointing into the box, in the faces' order, (0, 1, 0), (0, -1, 0), (1, 0, 0), (-1, 0, 0), (0, 0, 1), (0, 0, -1), read at the committed primitive index over 2 | Step 7: triangles 2f and 2f + 1 are face f.
at each wall: radiance plus throughput times 0.1; then throughput times 0.8 | the wall's light counts in full; what comes after it, through the next wall, is 0.8 of it.
band A: the path ends after its light at the fifth wall (the step counted from 0 is 4); band B after the 65th (step 64); bands C and D, for now, as band B | Step 1: band A comes out 0.336 everywhere; band B 0.5 to six digits, at 65 rays a path.
the next step: from your Lesson 130 `OffsetRayOrigin` of the hit point along the wall's normal, in a cosine-weighted direction around that normal | from the hit point itself a ray can find the wall it leaves (Lesson 135, Step 4). The direction: with two numbers r1 and r2, the angle 2 pi r1 and q = sqrt(r2), the direction `t x cos(angle) x q + b x sin(angle) x q + n x sqrt(1 - r2)`, normalised, where `t` is the normal crossed with (0, 1, 0), or with (1, 0, 0) for a normal near y, normalised, and `b` the normal crossed with `t` | the cosine weighting of Lesson 135, Step 2, around any of the six normals: `t` and `b` are two directions at right angles to the normal and to each other.
== The counters and the pixel
after all its paths: one `atomicAdd` of its rays to `steps[band]` and one of `samples` to `paths[band]` | every invocation of a band adds to the same two numbers, so the adds must be atomic (Lesson 58): with plain adds the invocations race, which is undefined; here the counts came out 8 times too small, and the two counter checks failed, 6 of 8 (Step 5). One add a pixel: 65,536 a frame, not one for each of the 10.9 million rays.
the pixel: the paths' radiance added and divided by `samples`, the same in red, green and blue, alpha 1 | the checks read brightness, (r + g + b) / 3.

@checks Stage 3's check passes, the app runs, and stage 5 finds bands A and B right, bands C and D right on average, as
band B is, and the two counters it reads right. Bands C and D's two spread checks fail: with a limit in place of the
roulette, they have no noise at all.

@hint
The ray query is Lesson 126's, with `rayQueryGetIntersectionPrimitiveIndexEXT` for the triangle; the generator's four
functions are Lesson 139's, in GLSL as `lessons/renders/139/shaders/random.comp` writes them; `atomicAdd` is Lesson 58's.
A `const vec3` array of six holds the table. The trap: the band's limit is checked after the wall's light is added,
and the step counter starts at 0, so "after 4 bounces" is the step numbered 4.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the four declarations of Step 5
E = 0.1, a = 0.8; normals[6] = the table, in the faces' order
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's, in GLSL
OffsetRayOrigin(p, n): your Lesson 130 port
CosineDirection(n, state):
    r1, r2 = two numbers; angle = 2 pi r1; q = sqrt(r2)
    t = normalize(cross(n, (0, 1, 0)) if |n.y| < 0.99,
                  else cross(n, (1, 0, 0)))
    return normalize(t cos(angle) q + cross(n, t) sin(angle) q
                     + n sqrt(1 - r2))

main:
    px; outside the image: return
    band = px.x / 64; state = PixelRng(px.x, px.y, width, 0)
    sum = 0; taken = 0
    for each of pc.samples paths:
        origin = (0, 0, 0)
        dir = normalize(((px.x % 64 + u) / 64 - 0.5,
                         0.5 - (px.y + u') / 128 * 2, -1))
        radiance = 0; throughput = 1
        for k = 0 while k < 4096:
            query from origin along dir, Opaque, 0x01, 0, 100
            taken += 1
            no committed hit: stop the path
            n = normals[committed primitive index / 2]
            radiance += throughput * E; throughput *= a
            band 0 and k >= 4: stop; band 1 and k >= 64: stop
            bands 2 and 3 and k >= 64: stop        (until Step 9)
            origin = OffsetRayOrigin(origin + dir * distance, n)
            dir = CosineDirection(n, state)
        sum += radiance
    atomicAdd(steps[band], taken); atomicAdd(paths[band], pc.samples)
    store sum / pc.samples in red, green and blue; alpha 1

@mine

@seen Six of eight: every band's mean and both counters are right, but bands C and D have spread 0, where the roulette's noise belongs; Step
9 gives them the roulette.

## Step 9 · Russian roulette {think}

@job
`shader.comp` again: bands C and D stop ending their paths at a limit and play Russian roulette instead. At each wall
past the sure ones, after its light is added, a path ends with chance 0.2, and a path that goes on has its throughput
divided by 0.8, its chance of going on. Band C plays from the first wall; band D gives every path 3 sure bounces first.
This is the step that teaches the technique, and the two spread checks are the ones that fail without it: with Step 8's
limit, bands C and D had no noise at all.

@idea
Step 2 is the whole idea: whatever the rest of a path would bring back, X on average, is now 0 with chance 0.2 and
X / 0.8 with chance 0.8, which averages X. So every wall still counts in full on average, with no limit at all, and a
path costs 5 rays on average instead of 65. The price is noise: a path's length is now random, and so is its light.
Sure bounces first take the noise of the first walls away, the walls that carry the most light. The figure is one wall's
roulette.

@figure roulette

@rules
the roulette in bands C and D only, at each wall after its light is added and its throughput multiplied by 0.8: in band C from the first wall (the step numbered 0), in band D from the fourth (step 3), after 3 sure bounces | the wall the path has reached counts in full; only what comes after is a gamble. Band D after 1 sure bounce: its spread 0.0899, 7 of 8 (Step 5).
the test: a new number at or above 0.8 ends the path | it ends with chance 0.2. The other way round, paths ran 1.25 rays and band C came out 0.1247 (Step 4).
a path that goes on: its throughput divided by 0.8 | the survivors carry the ones that ended. Left out, band C came out 0.2780; divided by 0.2, white (Step 4).
Step 8's stand-in gone: no limit of 64 in bands C and D, only the 4096 guard | the roulette alone ends their paths, and leaves no light out on average. A limit of 64 kept beside it would cut a path only with chance 0.8^64, about 6 in 10 million, but each cut leaves out the light after it: a little bias for nothing.

@checks The two spread checks start passing: all eight now. Read `run.log` too (Step 10).

@hint
The survival chance is a constant, 0.8, the same as the albedo here but a different thing: the albedo is what the wall
[[reflects]], the survival chance what the roulette keeps. Name them apart. The trap: the sure bounces are counted in
walls from 0, so band D's roulette starts at step 3, the fourth wall.

@pseudo
in the walk, in place of Step 8's limit for bands 2 and 3:
    if band >= 2 and k >= (0 if band is 2, else 3):
        if NextFloat(state) >= 0.8: stop the path
        throughput /= 0.8

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 142           # Linux: ./RunApps.sh 142
```

**Done when** all five stages pass, and `apps/lesson142/build/run.log` shows about 5.02 rays a path for band C and 7.99
for band D, as the reference app's did (`renders/runlog.out`):

@terminal renders/runlog.out 1-5

`RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 8 of 8 (11 November, this step's simulation). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the move of the shader out of the folder, the module [[layout]]'s include lines and the counters written into the picture and its two new checks, so it has not been repeated on Windows.

@box At work
Production path tracers play Russian roulette after a few bounces, usually with a survival chance taken from the path's
throughput, so that a path carrying little light is likely to end and one carrying a lot is likely to go on. The rule is
the same as here: whatever the chance, the survivors are divided by it.
@end

# Where this shows up next

- [Lesson 143](lesson:143) is refraction, total internal reflection and caustics.
