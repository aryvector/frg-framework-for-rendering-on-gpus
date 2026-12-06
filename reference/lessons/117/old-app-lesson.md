lesson: 117
title: When build cost dominates
emoji: ⚖️
kind: Shader
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then two steps and a run.

# Warm-up

One fixit from Lesson 116, about ten minutes. A colleague's update plan leaves a stretched mesh missed. Before you open
a hint, say which levels must be brought up to date when only a mesh's vertices changed.

@fixit 116a

# Before you start

@outcome
A count of the work a trace does: every candidate triangle each ray is handed, as a heat map, for three overlapping
semi-transparent panels; and that count set against what a build must read. Measured first, on the course's GPU: the
count, with the opaque ray flag, with the first candidate confirmed, and with the panel built opaque. Then you write
both files: the app, Lesson 116's without the updates, and the shader that counts.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then two steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a ray query can show of its work {background}

A ray query walks the tree for the shader, and the boxes it visits on the way are not visible through it. What is
visible is the triangles the ray actually crosses, when the geometry is not opaque: the specification, "Opaque
geometries continue through traversal as normal, whereas non-opaque geometries need to be either confirmed or
discarded by shader code". Each such triangle is a **candidate**: `rayQueryProceedEXT` returns true and stops there,
and the shader may confirm it with `rayQueryConfirmIntersectionEXT`, end the query with `rayQueryTerminateEXT`, or do
neither and let the loop go on. Count the candidates and confirm none, and on the course's GPU the count is the
triangles each ray crosses (Step 2). The specification allows more. Of the step that hands a candidate over, it says:
"This operation may be executed multiple times for the same intersection candidate unless
VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR was specified for the intersected geometry". Your
`DescribeTriangles` sets no such flag, so the app sets it on the panel's geometry itself (Step 7): without it, another
GPU could hand one triangle over twice, and a correct count would fail the checks there. The flag's own definition
speaks only of the any-hit shader, which a ray tracing pipeline runs ("must only call the any-hit shader a single time
for each primitive"); it is the traversal chapter's sentence, quoted above, that covers the candidates a ray query is
handed.

@figure loop

"There is no ordering guarantee between operations performed on different intersection candidates": a count does not
depend on the order they come in.

## Step 2 · Measured: the count {background}

One panel of two triangles, not opaque and flagged against duplicates as the app's is, three [[instances]] of it at
three depths, overlapping; one ray per pixel
straight down, ray flags `gl_RayFlagsNoneEXT`, each candidate counted (`renders/measure117.cpp`, run by
`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-9

@image 117-right.png The count as grey, 60 a candidate, four times as large: brighter where more panels overlap.

1,160 rays crossed one panel, 560 two and 264 three: 3,072 candidates for the 4,096 rays of the frame. The panels each
ray passes through, counted from the geometry alone on the CPU, are the same at all 4,096 pixels: here every candidate
was a [[surface]] the ray passed through, handed over once.

## Step 3 · Measured: three ways to count nothing, or less {background}

@terminal renders/make.out 10-24

@image 117-first.png The first candidate confirmed and the query terminated: every ray that crossed a panel counts 1.

With `gl_RayFlagsOpaqueEXT` the ray overrides the geometry's opacity, and with the panel built opaque the geometry is
opaque to begin with: either way the traversal commits each hit itself, the loop has nothing to hand the shader, and
every count is 0. Confirming the first candidate and terminating stops the loop after one: 1,984 in all, one for every
ray that crossed anything. The validation layer said nothing: each is a valid query, asking a different question.

## Step 4 · A build's side of the work {background}

A build cannot skip a triangle: to bound every triangle it has to read every one, at least once. That needs no timer to
be certain, and it is the build's least work. The candidates are the trace's least triangle work in the same way: a ray
also tests triangles it does not cross, in every leaf whose box it enters, and it visits the boxes, none of which a ray
query shows (Step 1).

@figure work

This frame's rays were handed 3,072 candidates. A build of the panel reads its 2 triangles; a build of Lesson 116's
grid, 3,200. Rebuild that grid each frame, and its build alone reads more triangles than this whole frame's trace was
handed. The two grow with different things: the trace's candidates with the rays and the [[surfaces]] each one crosses,
a build's reads with the triangles of everything it rebuilds, whether any ray reaches them or not. Which is larger
depends on those counts. This frame is 64 by 64; at 1920 by 1080, with the same 0.75 candidates a ray, the same scene
would hand its rays about 1,555,200, and the grid's 3,200 would be small beside them. What holds at every size is that a
rebuild pays for every triangle it rebuilds, every frame, seen or not: hence refitting, rebuilding rarely, and building
what does not move once. How long either takes depends on the GPU; on the course's GPU the work runs on the CPU, so its
times would stand for no other, and none are measured here.

## Step 5 · What the app does, and its mistakes {background}

Lesson 116's app, with the panel's bottom level built from a mesh that is not opaque and flagged against duplicate
candidates; a top level of the three panels and a fourth [[instance]] of the same panel, forced opaque, as a floor below
them, which Steps 2 and 3 did not have (Step 7 says why it is there); no updates and no compaction; the trace; then the
frame read back,
each pixel's red byte 60 a candidate, the candidates added up and logged beside the panel's triangle count. The
finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`, which
needs the maintainer's reference app, and `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 4 of 4 | |
| the opaque ray flag | stage 5, 1 of 4 | every count 0 |
| the panel built opaque | stage 5, 1 of 4 | every count 0 |
| the first candidate confirmed, the query terminated | stage 5, 2 of 4 | (31, 31) and (23, 29) count 1 |
| the type asked of the committed intersection, against the committed triangle | stage 5, 1 of 4 | counts too low: a candidate counts only after the floor is committed, (31, 31) 60 and the others 0 |
| the type asked of the committed intersection, against the candidate triangle | stage 5, 3 of 4 | (31, 31) short: 120 where 180 is due |
| the panels' depths left out, all at z 0 | stage 5, 1 of 4 | counts short: the floor in the plane of the panel at z 0 |
| the [[instance]] records' address 4 bytes on, off a multiple of 16 | stage 4, exit code 1 | the app's check: "The [[instances]]' address is not 16-byte aligned" |
| the same, without the app's check | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`, then a crash, exit code 139 |
| the floor not forced opaque | stage 5, 1 of 4 | the floor counted too: each checked panel pixel one more, and (31, 31), on the floor's diagonal, 255 |

The floor is there for one slip. Asked of the committed intersection and compared with the candidate's constant, the
type would count right by accident if nothing were ever committed: the committed type "none" has the same value as the
candidate type "triangle", 0 (`renders/constants.out`). Without the floor, that slip passed all four checks
(lines 320 to 329). With the floor, the walk commits the floor's hit by itself whenever it meets
it before a panel, and from then on the slip counts nothing: (31, 31) came out short. Which pixels it spoils depends on
the order the GPU's walk meets the panels and the floor, which is the GPU's own: on another GPU the slip may show at
other pixels, though a correct app passes everywhere.

Five changes pass, and the rules say for each why. The panel without `VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR`:
this GPU handed each candidate over once anyway, and another may not. Every candidate counted, its type not tested:
with ray queries every candidate here is a triangle. Both levels built with `ALLOW_UPDATE`, which asks for work no one uses. No floor at all, since the
floor is there only to show the slip. And rays through the
pixels' corners: every checked pixel lies more than 0.8 of a pixel from any edge (`renders/edges.out`); Lesson 115 has
the check that sees it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson117/main.cpp` (new) | Lesson 116's app, the panels, the total | 7 |
| `apps/lesson117/shader.comp` (new) | the count | 8 |

The shader's declarations are Lesson 115's contract (its Step 6), the same four lines: `#version 460`, the extension
`GL_EXT_ray_query` required, the frame at set 0, binding 0, `rgba8`, write-only, and the scene, an
`accelerationStructureEXT`, at set 0, binding 1. The README gives them again.

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 117`
(Linux: `./RunApps.sh 117`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 116 app: the updates and the compaction taken out, and in their place one panel that
is not opaque, three [[instances]] of it at three depths, a fourth below them as an opaque floor, and the frame's total. The panel's bottom level is built so
that the query hands each of its triangles to the shader, once. After the trace, the app reads each pixel's count back
from the frame, adds them up, and logs the total beside the triangles a build of the panel reads. Until there is a
shader `RunApps` stops before it runs the app, so for now it only has to build.

@idea
Whether the shader ever sees a candidate is decided before the shader runs: by the geometry's opacity, which is set when
the bottom level is built. So the panel is described as not opaque, and `triangles` takes that as a choice. The same
description can ask for one more promise, that each candidate is handed over once; without it a count is this GPU's
count, not the scene's (Step 1). The floor is the other way round: an [[instance]] can override its geometry's opacity,
so the same panel, forced opaque, is committed by the walk and never handed over. It changes no count; it is there so
that a shader which asks the committed intersection by mistake shows it (Step 5). The total then needs only the frame:
each pixel holds its count, 60 levels a candidate, and reading back is the same division the other way, rounded to the
nearest.

@rules
== From your Lesson 116 app
your Lesson 116 app, renamed: the log category `Lesson117`, the program and application name `lesson117`, the title "When build cost dominates" | the log and `--help` then say which lesson's app this is.
taken out: the two functions of Lesson 116's compaction, `update`, the square, the step, and the compaction with the compacted grid's [[instance]] | nothing here is updated or compacted.
kept: the device, the five functions, the scratch alignment, `buffer`, `run`, `scratch`, `build` with its flags, `triangles`, the frame, the set, the pipeline, the commands and the frame to `--out`, and the structures destroyed at the end | Lesson 116, Step 7.
`Move(x, y, z)`: Lesson 116's, with z in column 3 too, float 14 | the panels lie at three depths, all nearer than the floor. A triangle is a candidate only while its distance is strictly below the ray's tmax, and a committed hit sets tmax to its own distance (the specification, "Ray Intersection Candidate Determination" and "Ray Closest Hit Determination"). With z left out of `Move(x, y, z)`, the floor lies in one plane with all three panels, and once the walk commits the floor, the panels it meets after it are no candidates: the counts came out short, 1 of 4 (`renders/variants.out`, lines 189 to 225). Which pixels come out short depends on the order of the GPU's walk.
== The panel
`triangles` takes one more argument, `opaque`, and sets the mesh's `opaque` from it | `TriangleMeshDesc`'s `opaque` starts true (Lesson 114, Step 8), and `DescribeTriangles` then sets `VK_GEOMETRY_OPAQUE_BIT_KHR`.
the panel of the README, with `opaque` false | Step 3: built opaque, its hits were committed by the walk itself, and the shader was handed none: every count 0, 1 of 4 (lines 48 to 84).
the flag `..._NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR` added to the geometry's `flags` that `triangles` returns | the step that hands a candidate over "may be executed multiple times for the same intersection candidate unless ... NO_DUPLICATE_ANY_HIT_INVOCATION ... was specified for the intersected geometry" (the specification, "Triangle and Generated Intersection Candidates"). This GPU handed each candidate over once without it: measured, all four checks pass (lines 113 to 122). On another GPU a correct count could come out too high without it: checked only by reading it.
its bottom level built with flags 0; the three [[instances]] through `MakeInstance`, custom indices 0, 1 and 2, at the README's places, `Move(-0.3, 0.15, 0.6)`, `Move(0, -0.15, 0.3)` and `Move(0.3, 0.15, 0)`; the top level, flags 0 | nothing here is updated or compacted: a flag asks the build for work no one uses. Measured, both levels with `ALLOW_UPDATE`, all four pass (lines 226 to 235): checked only by reading it. The three places overlap so that rays cross 0 to 3 panels (Step 2).
a fourth record, the floor: the same bottom level at `Move(0, 0, -0.5)`, custom index 3, its `flags` `VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR` | an [[instance]]'s flag overrides its geometry's opacity: forced opaque, the floor's triangles are committed by the walk itself and never handed to the shader, so the count is unchanged, 3,072 in the log. It lies below the panels, 1.5 from the rays' start, beyond every panel (0.4 to 1.0), and inside the panels' outline, so no ray meets the floor alone and (31, 55) stays black. Measured, not forced opaque: the floor was handed over too, and each checked count came out one higher, (31, 31) clamped at 255 since its ray lies on the floor's diagonal and met both of its triangles (lines 272 to 309). It is there for Step 8's slip (Step 5).
the records' address checked to be a multiple of 16; otherwise `Fail`, "The [[instances]]' address is not 16-byte aligned" | Lesson 115, Step 8: "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`), and nothing promises this buffer that alignment; the allocator gave 64 on the course's GPU. Measured: the address taken 4 bytes on, stage 4 stops on that message (lines 246 to 258); without the check, the layer reported `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715` and the app crashed, exit code 139 (lines 259 to 271). The vertex and index buffers' addresses must be multiples of 4 (`-pInfos-03711`, `-03712`): checked only by reading it.
== The total
for each of the 64 × 64 pixels, its red byte plus 30, over 60, in integers, added up | the shader writes count × 60 / 255, and the 8-bit channel stores a byte near count × 60. The specification lets the GPU store either of the two nearest: the conversion "returns one of the two unsigned binary integer values with exactly b bits which are closest to the floating-point value r. Implementations should round to nearest." Rounding to the nearest multiple of 60 reads the count back from either byte; dividing alone would lose a candidate from a byte one below.
logged at Info: the frame's candidates, the rays, `W` × `H`, and the panel's triangles, the range's `primitiveCount` | Step 4: the frame's candidates are one side of the comparison, the panel's triangles the other. On the course's GPU: "the frame's candidates: 3072, for 4096 rays; the panel's build reads 2 triangles" (What you see now). No check reads the log: checked only by reading it.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 8.

@hint
`triangles` returns its `BlasGeometry` by value, so keep it in a variable that is not `const`, and `|=` the flag,
`VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR`, into its `geometry.flags`. `Move(x, y, z)` is Lesson 116's `Move(x, y)` with one more argument. The frame's bytes are the read-back's mapping, four a
pixel: the red byte of pixel `i` is at `i × 4`. The trap: a total of 64 × 64 pixels of up to 3 each fits in 32 bits,
but the sum is safest in a type that cannot overflow for any frame, `uint64_t`.

@pseudo
from your Lesson 116 app: rename to Lesson117 / "lesson117",
    Arguments("lesson117", "When build cost dominates")
    take out writeProperties, copyAs, update, the square, the step,
    the compaction and the grid's instance
Move(x, y, z): {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  x, y, z, 1}
triangles(vb, vertexCount, ib, indexCount, opaque):
    Lesson 116's, with mesh.opaque = opaque

vertices = the README's four; indices = {0, 1, 2, 1, 3, 2}
vb, ib = buffer(their bytes, input, them)
panel = triangles(vb, 4, ib, 6, false)
panel.geometry.flags |= VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR
blas = build(BOTTOM_LEVEL, panel.geometry, its primitiveCount, 0)
records: k = 0, 1, 2: MakeInstance(Move(-0.3, 0.15, 0.6),
    Move(0, -0.15, 0.3), Move(0.3, 0.15, 0); customIndex k,
    blas.address); empty: Fail
the floor: MakeInstance(Move(0, 0, -0.5), customIndex 3,
    flags VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR, blas.address)
instanceBuffer, the check of its address, tg as Lesson 116's
tlas = build(TOP_LEVEL, tg, 4, 0)
the frame, the set, the pipeline, the trace and WritePng as before

candidates = 0 (a uint64_t)
for i in 0 .. W * H - 1: candidates += (bytes[i * 4] + 30) / 60
log Info: "the frame's candidates: " candidates ", for " W * H
    " rays; the panel's build reads " panel.range.primitiveCount
    " triangles"

@mine

@seen The shader is not there yet: stage 3 says so.

## Step 8 · The count {quick}

@job
`shader.comp`, new, beside `main.cpp`: Lesson 116's trace, but instead of a colour by what the ray hit, the number of
candidate triangles the query handed it, written as grey. The ray is not let to override the panel's opacity, and the
shader confirms nothing, so the walk hands over every triangle the ray crosses and runs on to its end. Its declarations
are Lesson 115's contract (Step 6). Stage 3 checks that the count comes from the proceed loop.

@idea
In Lesson 115 the loop had nothing in it, because every hit was opaque and the walk committed it itself. Here each time
`rayQueryProceedEXT` returns true the walk has stopped at a candidate and waits for the shader's answer: confirm it, end
the query, or say nothing and go on. Saying nothing drops the candidate and goes on (Step 1), so a counter in the loop
sees every one. The question asked each time is of the candidate, not of the committed intersection, which nothing ever
fills here. The figure is the loop.

@figure loop

@rules
Lesson 116's shader without the materials and the primitive index: the contract, the 8 by 8 group, the pixel and the bounds check, the ray and the cull mask 0xFF | Lesson 115, Step 10, and Lesson 116, Step 10.
the ray flags `gl_RayFlagsNoneEXT` | Step 3: with `gl_RayFlagsOpaqueEXT` the ray treats every geometry as opaque, and nothing was counted, 1 of 4 (lines 11 to 47).
`count`, a `uint`, 0; in the loop, each time `rayQueryProceedEXT` returns true: one more when `rayQueryGetIntersectionTypeEXT` of the candidate (its second argument `false`) is `gl_RayQueryCandidateIntersectionTriangleEXT` | the type asked of the candidate the walk stopped at. With ray queries every candidate here is a triangle, so counting without the test passed as well (lines 179 to 188); the test is what keeps the count right once a scene holds other geometry. Asked of the committed intersection (`true`) and compared with the committed triangle, a candidate counted only once the floor had been committed, and the counts came out too low: 1 of 4 (lines 142 to 178). Asked of the committed one and compared with the candidate constant, it counts right only while nothing is committed, since "none" and the candidate "triangle" are both 0 (`renders/constants.out`): it passed without the floor (lines 320 to 329), and with the floor (31, 31) came out short, 3 of 4 (lines 123 to 141). Which pixels it spoils depends on the order the GPU's walk meets the floor and the panels: on another GPU it may show at other pixels. Stage 3's one check, "The count comes from the proceed loop", looks for `OpRayQueryProceedKHR`.
nothing confirmed and nothing terminated | Step 3: confirming the first and terminating counted 1 for every ray, 1,984 where there were 3,072: 2 of 4 (lines 85 to 112).
one `imageStore` at `p` of the grey `count` × 60 / 255, in floats, alpha 1 | the checks expect rgb(180, 180, 180) at (31, 31), three panels, rgb(120, 120, 120) at (23, 29), two, rgb(60, 60, 60) at (23, 18), one, and black at (31, 55), each within 3 but black within 2. 0, 60, 120, 180 and 240, for zero to four candidates, stay apart in an 8-bit channel; a fifth candidate would ask for 300, and the conversion clamps it to 255.

@checks Stage 3 reads only the shader; with it, the app runs, and all four of the picture's checks pass.

@hint
The loop's body is one `if`; `++count` inside it. `float(count)` turns the count into a float before the
multiplication. The trap: `rayQueryGetIntersectionTypeEXT(q, true)` asks of the committed intersection, and compared
with the candidate's constant it counts right until the floor is committed, and then not at all: write `false`, and
compare with the candidate's constant.

@pseudo
Lesson 116's shader without kMaterial and the primitive index, with:
    rayQueryInitializeEXT with gl_RayFlagsNoneEXT, cull mask 0xFF
    count = 0u
    while rayQueryProceedEXT(q):
        if the candidate's type (false) is
           gl_RayQueryCandidateIntersectionTriangleEXT: count += 1
    nothing confirmed, nothing terminated
    imageStore(frame, p, vec4(vec3(float(count) * 60.0 / 255.0), 1.0))

@mine

@seen

# Run it

## Step 9 · Run it {quick}

```
RunApps.bat 117           # Linux: ./RunApps.sh 117
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all
five stages, 4 of 4 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and
passed; that run predates the change of 11 November to the include lines and the panel's flag against duplicate
candidates, so it has not been repeated on Windows.

@box At work
A renderer counts the same way when alpha-tested foliage or particles get slow: every candidate on a non-opaque
[[surface]] costs a shader decision, so a heat map of candidates shows where the cost is. Against it stands the build:
characters refitted each frame and rebuilt now and then, static scenery built once, so that the per-frame triangle work
of the builds stays below what the rays themselves cost. That is common practice, not measured here: the course's GPU
gave counts, not times.
@end

# Where this shows up next

- [Lesson 118](lesson:118) is AS memory management.
