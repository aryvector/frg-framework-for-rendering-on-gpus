lesson: 92
title: When mesh shaders lose
emoji: ⚖️
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps, each tested.

# Warm-up

One fixit from Lesson 91, about ten minutes. A colleague's meshlet cutter draws its first meshlet right, and every later
one with triangles stretched across the screen. Before you open a hint, say what the cutter's map holds for a vertex
when the second meshlet begins.

@fixit 91a

# Before you start

@outcome
What a meshlet build costs, counted before any GPU is involved. Measured first, on the course's GPU: one grid of 8192
triangles drawn by the classic pipeline and by a mesh pipeline, the pictures compared byte for byte and the work each did
counted; the same triangles in another order; a check that a comparison can fail; and small meshes. Then
`MeshletStats.cpp`: the counts, and the three ratios that say what the cut costs.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a mesh pipeline gives up {background}

The classic pipeline draws an indexed mesh from one list of vertices. When an index repeats, a vertex the vertex shader
has just made can be used again, without running the shader for it a second time; the draw does not say how many are
kept, and the implementation decides. A mesh pipeline (Lessons 89 to 91) draws each meshlet in a workgroup of its own,
from the meshlet's own list of vertices. Nothing one workgroup made is used by another: a vertex on the edge between two
meshlets is in both lists, and is made twice.

@figure reuse

That is one cost. Two more come with the workgroup: a meshlet of a few triangles still takes a whole workgroup, and a
workgroup of 32 invocations making 24 vertices leaves 8 of them with no vertex to make. None of the three is a mistake in a
renderer; they are what cutting a mesh costs. This lesson counts them, and the framework's part is the function that
counts them from the build alone.

## Step 2 · Measured: one grid, drawn both ways {background}

A grid of 64 by 64 [[quads]], its triangles listed row by row, cut by Lesson 91's cut at 64 vertices and 124 triangles
(`renders/measure92.cpp` carries its own copy of Lesson 91's rule; this lesson's test of the grid checks that the
engine's `BuildMeshlets` gives the same counts). Drawn
into a 128 by 128 picture by a vertex shader and by a mesh shader, with workgroups of 32 invocations and then of 1, each
draw inside a pipeline-statistics query (Lesson 81); the colour is computed per vertex, its blue channel a curve
(`renders/measure92.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`). Measured with
validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program's own messenger listens to
the layer's errors only, and lets every call go on; "the layer: nothing" means the layer reported no error. The line
"lanes of 32 with a vertex" is explained in Step 5:

@terminal renders/make.out 1-13

@figure cuts

Both pipelines drew the same picture, not a pixel different, with the same 13456 fragment invocations, and 8192
triangles each, counted two ways. The classic draw's are the triangles out of the clipping stage. The mesh draw's are
counted by a query of their own, `VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT`, which counts each triangle "emitted from
the mesh shader stage" that "reaches the fragment shader stage" (the Vulkan specification, version 1.4.357). The same pixels, the same
fragment invocations and a clipping count equal to the mesh's triangles are what lavapipe gave; none of the three was
measured on a real GPU, and of the clipping count the specification says that what one triangle adds is
"implementation-dependent": "one or more" when at least one of its vertices is inside the clipping volume.

The clipping count cannot be asked of a mesh draw: a pipeline-statistics query that is active during one "must not
contain" the clipping counts, nor the vertex shader's (`VUID-vkCmdDrawMeshTasksEXT-pipelineStatistics-07076`). Asked
for anyway, the clipping count in the mesh draws' query, layer 1.4.357 reported that VUID twice in each case, in rows
and in tiles; each case makes two mesh draws, and the run does not print which call a report came from. The draws went
on all the same, since this messenger stops no call. Layer 1.3.275 reported no error (`renders/vuid07076.sh`, its
output in `renders/vuid07076.out`): an older layer that says nothing does not make a draw allowed.

So what differs is the work in front of the rasterizer. The classic draw read 24576
indices and ran its vertex shader 5737 times for the mesh's 4225 vertices, 1.36 each: most repeats were reused, not all.
The mesh draw made every vertex of every meshlet's list: 8582 of them, counted from the cut's lists, 2.03 for each
vertex of the mesh. (The GPU's counter for the mesh stage counts invocations, not vertices: 4320, below.)

The reason is the cut's shape. The first meshlet took 31 [[quads]] of the first row, 64 vertices, and was closed by the
vertex limit at 62 triangles; the rest are made the same way, runs one [[quad]] high that stop at 64
vertices. A row holds 64 [[quads]], so where a row ends, a meshlet takes the row's last [[quads]] and the next row's first: 60
of the 135 do (`renders/cutshape.py`, the cut made again in Python; its output in `renders/cutshape.out`). Nearly every
vertex is in two meshlets, the run above it and the run below: 3841 of the 4225. The triangle room, 124 a meshlet and
135 times 124 in all, is half used, 48.9 per cent, for the same reason. The mesh shader's invocations, 4320, are 135 workgroups of 32 each; with one invocation a
workgroup, 135.

These are counts, not times. The course's GPU is lavapipe, a Vulkan that runs on the CPU; how fast it draws says how fast
a CPU does a GPU's work, and no time is used in this lesson. Which pipeline is faster on your GPU is not measured here.

## Step 3 · Measured: the order of the triangles {background}

The same triangles, listed in tiles of 7 by 7 [[quads]], and cut again (the same program, layer and GPU). 64 is not a
multiple of 7, so the last column and the last row of tiles are one [[quad]] wide: 100 tiles, of 49, 7 or 1
[[quads]] (`renders/cutshape.out`):

@terminal renders/make.out 14-24

The first meshlet is now the first tile: 64 vertices and 98 triangles, a square, not a strip. 92 meshlets in place of
135, 5845 vertices made in place of 8582, 1.38 for each vertex of the mesh, the triangle room 71.8 per cent used. The
classic pipeline's own count [[moved]] too, from 5737 to 5588, 1.32 each: Step 1 said the implementation decides what it
keeps, and these two are lavapipe's counts for the two orders. A likely reason, not measured here: a made vertex is
kept only for a while, and in tiles a repeated index comes back sooner. Another GPU would give other numbers. The cut walks the triangles in the order
given (Lesson 91, Step 7), so the order decides the meshlets' shapes, and the shapes decide what a mesh pipeline
makes twice.

## Step 4 · Measured: a check that can fail {background}

Steps 2 and 3 said "not a pixel different". That proves the two draws did the same work only if a draw of different
work would have shown. The 64 by 64 grid against a grid of 16 by 16 [[quads]], both through the classic pipeline (the
same program, layer and GPU):

@terminal renders/make.out 25-28

With the blue channel a curve of the position, the coarser grid changed 13088 of the 16384 pixels: the colour is made at
the vertices and blended across each triangle, and a bigger triangle blends a curve differently. With a colour linear in
the position, nothing changed: a straight line blended across a big triangle is the same line. Compared with a linear
colour, a draw of the coarser grid would have passed the same comparison. That is why the colour here bends.

## Step 5 · Measured: small meshes {background}

A cube with hard edges: 24 vertices, four a face, and 12 triangles. One cube, 256 cubes cut one at a time, and 256 cubes
cut together:

@terminal renders/make.out 29-39

@figure lanes

One cube is a meshlet of 12 triangles in room for 124, 9.7 per cent, and a workgroup of 32 for its 24 vertices, 75 per
cent of the lanes. Cut one at a time, 256 cubes are 256 workgroups, each that empty. Cut together, they are 96 meshlets,
25.8 per cent full: these cubes share no vertices, so 64 vertices hold 32 triangles, and the vertex limit closes each
meshlet long before the triangle limit. No vertex is made twice here; the cost is in the room and the lanes.

## Step 6 · What the framework decides {background}

- **The counts**: meshlets; triangles and vertices made, summed over the meshlets; the mesh's vertices, the distinct
  entries of the build's vertex list, which holds a vertex once for each meshlet that uses it.
- **Duplication**: vertices made over the mesh's vertices. Step 2's 2.03 against the classic pipeline's 1.36 on
  lavapipe (5737 for 4225); Step 3's 1.38 against its 1.32 (5588). The mesh pipeline's two are the same on every GPU;
  the classic pipeline's are lavapipe's, and another GPU keeps a different number.
- **Triangle fill**: triangles over the triangle room of every meshlet. Step 5's 9.7 per cent: a workgroup for a tenth
  of what it could hold.
- **Lane use**: vertices made over the lanes launched for them, a pass of the workgroup's invocations at a time, each
  meshlet its own passes. Step 5's 75 per cent.
- **Each ratio 0 where its divisor is 0**: an empty build, a build whose one meshlet holds nothing, no triangle room, no
  invocations.

None of these says which pipeline is faster on a GPU. They say what a mesh pipeline will make, launch and leave idle that
the classic pipeline does not, before any clock is read, and they are the same on every GPU. A mesh pipeline that culls
nothing (Lessons 90 and 91) pays them for nothing.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/MeshletStats.cpp` (new) | the counts; the ratios | 8 and 9 |

The file is new, in the MeshShading module's folder, beside Lesson 91's `Meshlets.cpp`, and its function goes inside
the module's namespace, `FRG::MeshShading` (frg/src/README.md: every `.cpp` puts its definitions in its module's
namespace). It starts as every `.cpp` of the module does, with the module's `Pch.hpp`, which already brings in
`std::set`, then `MeshShading/MeshletStats.hpp`, which declares the function and brings in Lesson 91's
`Meshlets.hpp`. It uses nothing of another module, so no `using` line is needed.

`MeshletStats.hpp` is given, with `MeshletStats`. Run `TestEngine.bat 92` (Linux: `./TestEngine.sh 92`) before writing
anything. All 8 tests wait:

@terminal sim/step-0.txt 3-30

# Part 3 · Build it

## Step 8 · The counts {think} `MeshletStats ComputeMeshletStats(const MeshletBuild& build, uint32_t maxTriangles, uint32_t threadsPerGroup);`

@job
`ComputeMeshletStats` says what a meshlet build will cost before any GPU draws it. This step fills the four counts of
`MeshletStats`: `meshlets`; `triangles`; `emittedVertices`, the vertices the mesh shaders make; and `uniqueVertices`,
the mesh vertices the build uses, each once. It also counts the lanes launched for those vertices, which is no field: Step 9 divides by it.
An empty build gives every field 0. It goes in the new file `frg/src/MeshShading/MeshletStats.cpp`; `maxTriangles` is
used in Step 9.

@idea
Everything comes from the build alone, so the counts are the same on every GPU (Step 6). The build is what Lesson
91's `BuildMeshlets` (its Step 7) returned, a `MeshletBuild`: `meshlets`, each with its `vertexOffset`, `vertexCount`,
`triangleOffset` and `triangleCount`; `vertices`, which says for each vertex of each meshlet's list the mesh vertex it
is; and `triangles`, three local indices a triangle.

1. **An empty build costs nothing.** The meshlets are counted first, and when there are none the stats go back as they
   are, every field 0, as the header says. Returning here also keeps the empty build away from Step 9's triangle fill,
   which divides by the meshlets times the triangle limit and guards only the limit.
2. **What the mesh shaders make.** Each workgroup makes every vertex on its meshlet's list (Step 1), so the meshlets'
   vertex counts, summed, are the vertices made, and their triangle counts, summed, the triangles.
3. **The mesh's own vertices.** The build's vertex list holds a vertex once for each meshlet that uses it (Step 1's
   figure): its length is the vertices made again, 8582 for the grid's 4225 (Step 2). The mesh vertices the build uses
   are the list's distinct entries.
4. **Lanes come in whole passes, a meshlet at a time.** A workgroup of `threadsPerGroup` invocations makes its
   meshlet's vertices that many at a time, so 24 vertices on 32 invocations take one pass of 32 lanes, 8 of them idle
   (Step 5, and the figure). Each meshlet is a workgroup of its own and starts passes of its own: its last pass is part
   empty whatever the next meshlet holds. A whole-number division rounds down; rounding up adds `threadsPerGroup` minus
   1 first, and that sum can pass 32 bits, so it is taken in 64. With 0 invocations there are no passes at all, and a
   whole-number division by 0 would stop the program.
5. **The lanes stay in the function.** No field of `MeshletStats` holds them: they are a local of the function, and
   Step 9's lines, which divide by them, go after the loop and before the `return`, where the local is still there.

@figure lanes

@plan
1. In the new file `MeshletStats.cpp`, in `ComputeMeshletStats`: make a `MeshletStats`, every field 0, and set its
   meshlet count to the number of the build's meshlets. If that is 0, return it.
2. Set its unique vertex count to the number of distinct values in the build's vertex list.
3. Start a lane count of 64 bits at 0.
4. For each meshlet: add its vertex count to the vertices made, and its triangle count to the triangles. If the
   invocations a workgroup are above 0, add its passes times the invocations to the lane count: its passes are its
   vertex count plus the invocations minus 1, taken in 64 bits, divided by the invocations.
5. After the loop (Step 9's lines go here), return the stats.

@rules
`meshlets` is the number of `build.meshlets`; for an empty build every field is 0, the triangle fill too | the header: "All 0 for an empty build". The tests check the fields, not how the function gets them. This page gets them by returning at once when there are no meshlets: Step 9's triangle fill divides by `meshlets` times `maxTriangles` and guards only `maxTriangles`, so without this return an empty build's fill is 0 / 0, not a number, and the test of zeros fails at its check of that fill (renders/keep-empty-not-returned.txt). Counting one meshlet too few, counting the triangles as meshlets, and leaving out the return are each caught (renders/mutations.out).
`triangles` and `emittedVertices` are the meshlets' `triangleCount` and `vertexCount`, summed | the header's fields: "The meshlets' triangle counts, summed", "The meshlets' vertex counts, summed: the vertices mesh shaders make". Each workgroup makes every vertex on its meshlet's list (Step 1). The test "Cut in two, the vertices both halves use are made twice and counted once" expects 12 vertices made, and 8 triangles. Keeping only the last meshlet's triangles, and leaving the vertices made at 0, are each caught (renders/mutations.out).
`uniqueVertices` is the number of distinct values in `build.vertices` | the header: "the distinct entries of build.vertices, which holds a vertex once for each meshlet that uses it": its own length was 8582 for the grid's 4225 (Step 2). The test of four [[quads]] cut in two expects 10, where the list has 12; the grid's test expects 4225 in rows and in tiles. The list's length, and its largest entry, are each caught (renders/mutations.out).
the lanes of a meshlet are its passes, `vertexCount` over `threadsPerGroup` rounded up, times `threadsPerGroup`; summed over the meshlets | the header: "a meshlet of n vertices on t invocations takes ceil(n / t) passes of t lanes each". 24 vertices on 32 invocations is one pass with 8 lanes idle (Step 5). The test "Lanes are launched in whole passes, a meshlet at a time" expects a lane use of 12/64 for two meshlets of 6 vertices on 32 invocations, not 12/32. Rounding down, counting the vertices as lanes, and rounding up over the whole build are each caught (renders/mutations.out).
the lanes, and the sum `vertexCount + threadsPerGroup - 1`, in 64 bits | the header: "worked out in 64 bits (n + t - 1 can pass 32)". Wrapped, a meshlet with vertices would take no lanes. The lanes test asks for 4294967295 invocations a workgroup and expects a lane use above 0; the sum in 32 bits is caught (renders/mutations.out).
no lanes are counted when `threadsPerGroup` is 0 | the header: each ratio is 0 "where its divisor is 0", and a `threadsPerGroup` of 0 is one of its cases; the passes divide by it, and a division by 0 in whole numbers stops the whole run. The test of zeros asks for 0 invocations; without the guard, the run stops in it, and the tests after it are not run (renders/mutations.out, and that run's own output in renders/keep-no-thread-guard.txt). On Linux the run names the signal, SIGFPE; on Windows doctest's name for this crash is "Divide by zero error" (third_party/doctest.h), which was not run here.

@checks The test of zeros, the last of the lesson, passes at Step 9; if the run stops with a crash in it, that is the lane count dividing by a `threadsPerGroup` of 0, without its guard. The GPU test needs `VK_EXT_mesh_shader` with its `meshShader` and `meshShaderQueries` features and the `pipelineStatisticsQuery` feature; without them it is skipped, and says which the GPU lacks. Before it draws, it checks that `stats.meshlets` is the build's number of meshlets, and runs your Lesson 91 cut and check on its grid.

@hint
A `std::set<uint32_t>` made from `build.vertices.begin()` and `build.vertices.end()` holds each value once; its
`size()` is the count. Division of whole numbers rounds down, so `n` over `t` rounded up is `(n + t - 1) / t`; make
`n` a `uint64_t` first, and the whole sum is taken in 64 bits.

@pseudo
stats = a MeshletStats, every field 0
stats.meshlets = the number of build.meshlets
if stats.meshlets == 0: return stats
stats.uniqueVertices = the number of distinct values in build.vertices
lanes = 0                                       (64 bits)
for each meshlet m:
    stats.emittedVertices += m.vertexCount
    stats.triangles += m.triangleCount
    if threadsPerGroup > 0:
        passes = (m.vertexCount + threadsPerGroup - 1)
                 / threadsPerGroup              (in 64 bits)
        lanes += passes * threadsPerGroup
(Step 9's three ratios go here)
return stats

@mine

@seen
The three tests of counts pass, and the GPU test with them; the four of ratios fail, each with its own block of failed checks.

## Step 9 · The ratios {think}

@job
The three ratios of `MeshletStats`, added to the same function, after Step 8's loop and before its `return`:
`duplication`, the vertices made over the mesh's vertices; `triangleFill`, the triangles over the triangle room of
every meshlet, `meshlets` times `maxTriangles`; and `vertexLaneUse`, the vertices made over Step 8's `lanes`. Each is
0 where its divisor is 0.

@idea
1. **One division each.** The duplication is the vertices made over the mesh's vertices: 1 when no vertex is made
   twice. The triangle fill is the triangles over the triangle room, the meshlets times the triangle limit. The lane
   use is the vertices made over the lanes Step 8 counted.
2. **Of floats.** The counts are whole numbers and the ratios are not: in whole numbers 8582 / 4225 is 2, and 12 / 124
   is 0. The room is multiplied as floats too: the meshlets times the limit, multiplied as 32-bit whole numbers, can
   pass what 32 bits hold and wrap round.
3. **Every divisor can be 0** (Step 6). A meshlet that holds nothing has no vertices; a limit can be 0 triangles; a
   workgroup 0 invocations, which launches no lanes. In floats 0 / 0 is not a number, and every <, > and == with it is
   false: a check of the stats would neither warn nor pass. So a division is left out when its divisor would be 0,
   which leaves the field's 0. Duplication and lane use are guarded on their divisor itself, the unique vertex count
   and the lanes: a build whose one meshlet holds nothing has one meshlet and no vertices, so a guard on the meshlets
   would still divide 0 by 0. The fill is guarded on `maxTriangles` alone: the other factor of its divisor, `meshlets`,
   is above 0 here, since an empty build never comes here: Step 8 returned it.

@plan
1. After Step 8's loop, before its `return`: if the unique vertex count is above 0, set the duplication to the
   vertices made over it, both turned into floats.
2. If `maxTriangles` is above 0, set the triangle fill to the triangles over the meshlet count times `maxTriangles`,
   each of the three turned into a float before the multiplication.
3. If the lane count is above 0, set the lane use to the vertices made over the lanes, both turned into floats.

@rules
`duplication` is `emittedVertices` over `uniqueVertices` | the header: "emittedVertices / uniqueVertices: 1 when no vertex is made twice". Step 2's grid in rows makes 2.03, against the classic pipeline's 1.36 on lavapipe. The test expects 1 for four [[quads]] in one meshlet, 1.2 for them cut in two (12 over 10), and 8582 over 4225 and 5845 over 4225 for the grid in rows and in tiles. The ratio upside down is caught (renders/mutations.out).
`triangleFill` is `triangles` over `meshlets` times `maxTriangles` | the header: "triangles / (meshlets * maxTriangles)", the share of the meshlets' triangle room used: Step 5's cube, 12 triangles in room for 124, is 9.7 per cent. The test expects 12 over 124 for one cube, and 3072 over 96 times 124 for 256 cubes cut together; the room of one meshlet only is caught (renders/mutations.out). The room is multiplied as floats: `meshlets` times `maxTriangles` in `uint32_t` can pass 32 bits and wrap; no test has numbers that large, so that is checked only by reading it.
`vertexLaneUse` is `emittedVertices` over `lanes` | the header: "emittedVertices over the lanes launched for them", the share of the lanes launched that have a vertex to make: Step 5's cube, 24 of 32, is 75 per cent. The lanes test expects 14/32 and 40/64 for one meshlet of 14 and of 40 vertices, and 12/64 and 12/16 for two meshlets of 6 on 32 and on 4 invocations. The mesh's vertices over the lanes is caught (renders/mutations.out).
each division is of floats, both sides | in whole numbers 8582 / 4225 is 2, and 12 / 124 is 0. The tests compare within 0.00001. The duplication divided in whole numbers is caught (renders/mutations.out).
`duplication` only when `uniqueVertices` is above 0, `triangleFill` only when `maxTriangles` is, `vertexLaneUse` only when `lanes` is; otherwise the field stays 0 | the header: "each 0 where its divisor is 0". 0 / 0 in floats is not a number, and every <, > and == with it is false: a check of the stats would neither warn nor pass. The test of zeros expects every ratio 0 for an empty build and for a build of one meshlet that holds nothing, the fill 0 for `maxTriangles` 0, the lane use 0 and the duplication 1 for 0 invocations. Each of the three divisions without its guard is caught (renders/mutations.out).
the duplication's guard is on `uniqueVertices`, not on `meshlets` | a build whose one meshlet holds nothing has no vertices, and one meshlet: guarded on `meshlets`, it divides 0 by 0. The guard on `meshlets` is caught (renders/mutations.out).

@checks

@hint
`float(a) / float(b)` divides as floats. For the fill, turn both factors of the room into floats before multiplying.
An empty build never reaches these lines, since
Step 8 returned early.

@pseudo
(after Step 8's loop, before its return)
if stats.uniqueVertices > 0:
    stats.duplication = float(stats.emittedVertices)
                        / float(stats.uniqueVertices)
if maxTriangles > 0:
    stats.triangleFill = float(stats.triangles)
                         / (float(stats.meshlets) * float(maxTriangles))
if lanes > 0:
    stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes)

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 92)
TestEngine.bat 92
REM this lesson and every one before it
TestEngine.bat 92 upto
```

@tests
A mesh in one meshlet: every vertex counted once, every triangle counted | one meshlet
Cut in two, the vertices both halves use are made twice and counted once | cut in two
The grid's counts, in rows and in tiles, are the ones Lesson 92 measured | the grid
Duplication is the vertices made over the vertices in the mesh | duplication
A cube fills a tenth of a meshlet's triangle room; 256 cut together, a quarter | cubes
Lanes are launched in whole passes, a meshlet at a time | lanes
On the GPU: one invocation a meshlet runs once a meshlet, makes the triangles counted, and draws the classic pipeline's pixels | on the GPU
An empty build, an empty meshlet, no triangle room or no invocations give 0, not a division by 0 | zeros

**Done when** all 8 pass, and `TestEngine.bat 92 upto` passes too. One needs a GPU with `VK_EXT_mesh_shader` and the
statistics queries; elsewhere it is skipped, and the skip names the feature the GPU lacks. What it
asks of the two draws (the same pixels, the same fragment invocations, a clipping count of at least the triangles,
since the specification allows "one or more" a triangle) was run on lavapipe only, on no real GPU. It checks the count
and your Lesson 91 cut before it launches anything, so that a wrong count fails the test rather than reading past a
buffer. If the run stops with a crash in the
last test, it is a division by 0: the lane count without its guard (Step 8). The run's own note on a crash speaks of
memory written where it should not have been; that is not this one. On Linux the run names the signal SIGFPE, the
division by 0; on Windows doctest's name for the same crash is "Divide by zero error" (`third_party/doctest.h`), and
that was not run here.

The maintainer made 20 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 12 tests in each run: the 8 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 20 was caught by at least one test. One of them, the lane
count without its guard on `threadsPerGroup`, is marked "CRASHED" there: it divides by 0 in the lesson's last test, the
test of zeros, and the run stops, as Step 8 says it would. Its own output (`renders/keep-no-thread-guard.txt`, a Linux run)
names the signal, SIGFPE, and its count line reads "7 of 12 passing. 4 not run: the run stopped at the crash.": the 4 of
TestCraft.cpp, which run after it.

@box At work
The question is asked of a real frame, on the GPUs the product runs on, which this course's GPU is not. Lesson 80's
`GpuTimer` around each of Step 2's draws, a few hundred frames, `SmoothedEstimate` over them; and, as Lesson 77's apps
do (its Step 12: a time counts only if the work was done), each run checked before its time is believed: here, the two
pictures compared as in Step 2. The counts of this lesson then
help say why one pipeline was faster, and what a different order of triangles or a different cut would change.
@end

# Where this shows up next

- [Lesson 93](lesson:93) is indirect command generation. Its warm-up is a fixit from this lesson: a scene report that
  says 256 small cubes use every lane of their workgroups.
