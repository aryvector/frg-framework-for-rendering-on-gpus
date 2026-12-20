lesson: 92
title: When mesh shaders lose
emoji: ⚖️
kind: Engine
shape: 4
time: about an hour and a half: ten minutes of warm-up, thirty of reading with measurements, then two steps, each tested.

# Warm-up

One fixit from Lesson 91, about ten minutes. A colleague's meshlet cutter draws its first meshlet right, and every later
one with triangles stretched across the screen. Before you open a hint, say what the cutter's map holds for a vertex
when the second meshlet begins.

@fixit 91a

# Before you start

@outcome
What a meshlet build costs, counted before any GPU is involved. Measured first, on the course's GPU: one grid of 8192
triangles drawn by the classic pipeline and by a mesh pipeline, the pictures compared byte for byte and the work each
did counted. The same triangles in another order. A check that a comparison can fail. Small meshes. Then
`MeshletStats.cpp`: the counts, and the three ratios that say what the cut costs.

**Time:** about an hour and a half. Ten minutes of warm-up, thirty of reading with measurements, then two steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a mesh pipeline gives up {background}

**What it is for.** A mesh pipeline (Lessons 89 to 91) cuts a model into meshlets and culls them a workgroup at a
time. It also gives up something the classic pipeline does without being asked; this lesson counts what.

**Where it sits.** The classic pipeline draws an indexed mesh from one list of vertices: when an index repeats, a vertex
its vertex shader has just made can be used again, as the implementation chooses. A mesh pipeline draws each meshlet in
a workgroup of its own, from the meshlet's own list. A workgroup is a group of invocations launched together, each one
run of the shader's `main()` ([Lesson 55](lesson:55#step-2), Step 2). Nothing one workgroup made is used by another.

**One vertex, by numbers.** Four [[quads]], ten vertices, cut into two meshlets of two quads each:

@figure reuse

Vertices 4 and 5 are on the edge, so they are on both meshlets' lists and are made twice: 12 made for 10. Two more costs
come with the workgroup: a meshlet of a few triangles still takes a whole workgroup, and a workgroup of 32 invocations
making 24 vertices leaves 8 of them with nothing to make. This lesson counts all three from the build alone.

## Step 2 · Measured: one grid, drawn both ways {background}

A grid of 64 by 64 [[quads]], its triangles listed row by row, cut by Lesson 91's cut at 64 vertices and 124
triangles. Drawn into a 128 by 128 picture by a vertex shader, and by a mesh shader with workgroups of 32 invocations,
then of 1. Each draw ran inside a pipeline-statistics query, which counts what each stage did
([Lesson 81](lesson:81#step-3), Step 3). The program is `renders/measure92.cpp`, run by `renders/make.py`, on lavapipe
(`llvmpipe (LLVM 21.1.7, 256 bits)`, a Vulkan that runs on the CPU) with validation layer 1.4.357; the last lines of
`renders/make.out` name both. "Lanes of 32 with a vertex" is the share of a workgroup's 32 invocations that have a
vertex to make. Each invocation runs on a lane, one of the arithmetic units that share an instruction stream
([Lesson 2](lesson:2#step-5), Step 5):

@terminal renders/make.out 1-13

@figure cuts

The two pipelines drew the same picture, not a pixel different, with the same 13456 fragment invocations and 8192
triangles each. What differs is the work in front of the rasterizer:

| Pipeline | Vertices made | Per vertex of the mesh (4225) |
|---|---|---|
| classic: its vertex shader's invocations | 5737 | 1.36 |
| mesh: every vertex of every meshlet's list | 8582 | 2.03 |

The classic draw reused most repeats, not all. The mesh draw made every vertex of every meshlet's list. The reason is
the cut's shape: the first meshlet is 31 [[quads]] of the first row, 64 vertices, closed by the vertex limit at 62
triangles. The others are runs one [[quad]] high too: 75 of the 135 lie inside one row, and 60 end one row and begin
the next. So nearly every vertex is in two meshlets, the run above it and the run below: 3841 of the 4225
(`renders/cutshape.out`, the cut made again in Python). The triangle room, 124 a meshlet, is 48.9 per cent used.

These are counts, not times. Lavapipe's speed says how fast a CPU does a GPU's work; which pipeline is faster on your
GPU is not measured here.

@details Deeper: the mesh stage's counter, the clipping count, and what only lavapipe showed
The mesh stage's counter counts invocations, not vertices: 4320 is 135 workgroups of 32; with one invocation a
workgroup, 135.

The classic draw's triangles are counted out of the clipping stage. A mesh draw cannot ask for that count: a
pipeline-statistics query active during one "must not contain" the clipping counts, nor the vertex shader's
(`VUID-vkCmdDrawMeshTasksEXT-pipelineStatistics-07076`). Asked for anyway (`renders/vuid07076.out`, the same program
with `CLIP07076` set), layer 1.4.357 reported that VUID twice in each case, in rows and in tiles. Each case makes two
mesh draws, and the run does not print which call a report came from. The program's messenger returns `VK_FALSE`,
which lets a reported call go on to the driver. The mesh draw's triangles are counted instead by
`VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT`, which counts each triangle "emitted from the mesh shader stage" that
"reaches the fragment shader stage" (the Vulkan specification, version 1.4.357, chapter Queries).

The same pixels, the same fragment invocations and a clipping count equal to the triangles are what lavapipe gave; none
was measured on a real GPU. Of the clipping count the specification says that what one triangle adds is
"implementation-dependent": "one or more" when at least one of its vertices is inside the clipping volume.
@end

## Step 3 · Measured: the order of the triangles {background}

The same triangles, listed in tiles of 7 by 7 [[quads]], and cut again by the same program. 64 is not a multiple of 7,
so the last column and the last row of tiles are one [[quad]] wide. The 100 tiles hold 49, 7 or 1 [[quads]]
(`renders/cutshape.out`):

@terminal renders/make.out 14-24

The first meshlet is now the first tile, a square of 64 vertices and 98 triangles. 92 meshlets in place of 135; 5845
vertices made in place of 8582, 1.38 for each vertex of the mesh; the triangle room 71.8 per cent used. The cut walks
the triangles in the order given ([Lesson 91](lesson:91#step-7), Step 7), so the order decides the meshlets' shapes,
and the shapes decide what is made twice.

@details Deeper: the classic pipeline's count [[moved]] too
From 5737 to 5588, 1.32 each: what it keeps is lavapipe's choice, and another GPU gives other numbers. A likely reason,
not measured here: a made vertex is kept only for a while, and in tiles a repeated index comes back sooner.
@end

## Step 4 · Measured: a check that can fail {background}

"Not a pixel different" proves the same work only if different work would show. The 64 by 64 grid against a grid of
16 by 16 [[quads]], both through the classic pipeline:

@terminal renders/make.out 25-28

With the blue channel a curve of the position, the coarser grid changed 13088 of the 16384 pixels, because the colour
is made at the vertices and blended across each triangle. A bigger triangle blends a curve differently. With a linear
colour nothing changed: that comparison would have passed a coarser draw. So the colour here bends.

## Step 5 · Measured: small meshes {background}

A cube with hard edges: 24 vertices, four a face, and 12 triangles. One cube, 256 cubes cut one at a time, and 256
cubes cut together:

@terminal renders/make.out 29-39

One cube is a meshlet of 12 triangles in room for 124, 9.7 per cent, and a workgroup of 32 for its 24 vertices, 75 per
cent of the invocations busy. Cut one at a time, 256 cubes are 256 workgroups, each with 8 of its 32 invocations
idle. Cut together, 96 meshlets, 25.8 per cent full: the cubes share no vertices, so the vertex limit, 64, closes each
meshlet at 32 triangles.
Nothing is made twice; the cost is the room and the idle invocations.

## Step 6 · What the framework decides {background}

- **The counts**: meshlets; triangles and vertices made, summed over the meshlets; the mesh's vertices, the distinct
  entries of the build's vertex list.
- **Duplication**: vertices made over the mesh's vertices. Step 2's 2.03; Step 3's 1.38.
- **Triangle fill**: triangles over the triangle room of every meshlet. Step 5's 9.7 per cent.
- **Lane use**: vertices made over the invocations launched to make them. Step 5's 75 per cent.
- **Each ratio 0 where its divisor is 0**.

They come from the build alone, so they are the same on every GPU. They do not say which pipeline is faster, only what
a mesh pipeline makes, launches and leaves idle that the classic one does not.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/MeshletStats.cpp` (new) | the counts; the ratios | 8 and 9 |

It sits beside Lesson 91's `Meshlets.cpp`, and starts as every `.cpp` of the module does: the module's `Pch.hpp`
(which brings in `std::set`), then `MeshShading/MeshletStats.hpp`, which declares the function and brings in
`Meshlets.hpp`. The function goes inside the module's namespace, `FRG::MeshShading`.

`MeshletStats.hpp` is given, with `MeshletStats`. Run `TestEngine.bat 92` before writing anything. All 8 tests wait:

@terminal sim/step-0.txt 4-31

# Part 3 · Build it

## Step 8 · The counts {think sim=8} `MeshletStats ComputeMeshletStats(const MeshletBuild& build, uint32_t maxTriangles, uint32_t threadsPerGroup);`

`ComputeMeshletStats` says what a meshlet build will cost before any GPU draws it. This step fills its four counts, and
counts the invocations Step 9 divides by.

The build is what Lesson 91's `BuildMeshlets` returned ([Lesson 91](lesson:91#step-7), Step 7), a `MeshletBuild`:

- `meshlets`, each with its `vertexOffset`, `vertexCount`, `triangleOffset` and `triangleCount`.
- `vertices`, the mesh vertex each entry of each meshlet's list is.
- `triangles`, three local indices a triangle.

In the traces, `QuadStrip(n)` is the tests' strip of n [[quads]], numbered as in Step 1's figure.

```
std::vector<uint32_t> strip = QuadStrip(4u);              // the figure's four quads: 8 triangles, vertices 0 to 9
MeshletBuild one = BuildMeshlets(strip, 64u, 124u);       // 1 meshlet; its list: vertices 0 to 9
MeshletStats a = ComputeMeshletStats(one, 124u, 32u);     // a: meshlets 1, triangles 8, emittedVertices 10, uniqueVertices 10
MeshletBuild two = BuildMeshlets(strip, 64u, 4u);         // 2 meshlets; their lists: 0 to 5, and 4 to 9
MeshletStats b = ComputeMeshletStats(two, 4u, 32u);       // b: meshlets 2, triangles 8, emittedVertices 12, uniqueVertices 10
```

**The contract.** `meshlets` is the number of meshlets; `triangles` and `emittedVertices` are the meshlets'
`triangleCount` and `vertexCount`, summed; `uniqueVertices` is the number of distinct values in `build.vertices`. An
empty build returns at once, every field 0.

One new word: a **pass**. A workgroup of `threadsPerGroup` invocations makes its meshlet's vertices that many at a time,
one lane for each invocation. A lane is one of the arithmetic units that share an instruction stream
([Lesson 2](lesson:2#step-5), Step 5). A meshlet of n vertices takes n over
`threadsPerGroup`, rounded up, passes, and each pass launches `threadsPerGroup` lanes, busy or not:

@figure lanes

No field holds the lanes. They are a 64-bit local, summed over the meshlets; Step 9 divides by it:

| The meshlets | `threadsPerGroup` | Lanes | Why |
|---|---|---|---|
| one of 24 vertices (a cube) | 32 | 32 | one pass, 8 lanes idle |
| one of 40 | 32 | 64 | two passes; the second makes 8 vertices |
| two of 6 (`two` above) | 32 | 64 | a pass each |
| two of 6 (`two` above) | 4 | 16 | two passes each; the second makes 2 vertices |
| one of 10 | 4294967295 | 4294967295 | one pass |
| any | 0 | 0 | no invocations: nothing to divide by |

The counts of bigger builds, each a test's:

| The build | `meshlets` | `triangles` | `emittedVertices` | `uniqueVertices` |
|---|---|---|---|---|
| the grid in rows (Step 2) | 135 | 8192 | 8582 | 4225 |
| the grid in tiles (Step 3) | 92 | 8192 | 5845 | 4225 |
| `MeshletBuild{}` | 0 | 0 | 0 | 0 |

@byhand
Q: `uniqueVertices` taken as `build.vertices.size()`. What does `b` get?
A: 12, the vertices made, where the mesh has 10: the one cost this function is for disappears. The test "Cut in two, the vertices both halves use are made twice and counted once" fails.
Q: The passes rounded down. How many lanes for one cube, and for 40 vertices, on 32 invocations?
A: 0 for the cube, since 24 over 32 is 0 in whole numbers. 32 for 40 vertices: one pass, so Step 9's lane use comes out 1.25, more vertices than lanes. The test "Lanes are launched in whole passes, a meshlet at a time" fails.
Q: The whole build's vertices summed first, then rounded up once. The lanes for `two`, on 32?
A: 32 where it should be 64: 12 rounded once packs the second meshlet into the first workgroup's idle lanes. The mesh pipeline does not do that (Step 1: each meshlet is a workgroup of its own). The lanes test fails.
Q: n + `threadsPerGroup` − 1 worked out in 32 bits. One meshlet of 10 vertices, `threadsPerGroup` 4294967295?
A: 10 + 4294967294 wraps to 8, and 8 over 4294967295 is 0 passes: no lanes, a lane use of 0. The lanes test expects more than 0.
Q: No guard on a `threadsPerGroup` of 0?
A: The passes divide by 0 in whole numbers. TestEngine reports the test of zeros as `CRASHED`, "Divide by zero error", and says "This one is an integer division by zero."; the other 7 pass (`renders/keep/8_counts_no_thread_guard.txt`).
Q: The early return left out. What does `MeshletBuild{}` give, once Step 9's fill is in?
A: The fill divides 0 triangles by 0 meshlets times 124, as floats: not a number, where the header says 0. The test of zeros fails at its check of that fill (`renders/keep/8_counts_empty_not_returned_early.txt`).

The *test of zeros* is the lesson's last test, "An empty build, an empty meshlet, no triangle room or no invocations
give 0, not a division by 0".

**Also required.** The lanes local is read by Step 9's lines, which go after the loop and before the `return`.

**Write** the counts and the lanes in `ComputeMeshletStats`, in the new file `MeshletStats.cpp`.

@details Need a reminder? Widening before adding
`uint32_t a = 4294967295u;` then `a + 1u` is made in 32 bits and wraps to 0. `uint64_t(a) + 1u` converts first, so the
sum is made in 64 bits: 4294967296.
@end

@nudge
Which standard container keeps each value once, however often it is put in?

@nudge
[Lesson 55](lesson:55#step-4), Step 4 rounded a count up to whole workgroups. What did it add before it divided, and
in how many bits?

@nudge
Before anything divides by `threadsPerGroup`, what must be true of it?

@mine

@seen The three tests of counts pass, and the GPU test with them; the four of ratios fail, each with its own block of failed checks.

## Step 9 · The ratios {think sim=9}

The three ratios of `MeshletStats`, in the same function, after Step 8's loop and before its `return`. Each is one
division.

```
MeshletStats b = ComputeMeshletStats(two, 4u, 32u);       // Step 8's strip, cut in two
float d = b.duplication;                                  // 1.2: 12 vertices made, over the mesh's 10
float f = b.triangleFill;                                 // 1: 8 triangles, over room for 2 meshlets of 4
float u = b.vertexLaneUse;                                // 0.1875: 12 vertices, over 64 lanes, a pass of 32 each
```

**The contract.** `duplication` is `emittedVertices` over `uniqueVertices`; `triangleFill` is `triangles` over
`meshlets` times `maxTriangles`; `vertexLaneUse` is `emittedVertices` over Step 8's lanes; each divided as floats, and
each left 0 where its divisor is 0.

Why floats: in whole numbers 8582 / 4225 is 2, and 12 / 124 is 0. Why the guards: as floats, 0 / 0 is *not a number*,
and every <, > and == with it is false. So a check of the stats would neither warn nor pass. 8 / 0 is infinity.

| The build, `maxTriangles`, `threadsPerGroup` | `duplication` | `triangleFill` | `vertexLaneUse` |
|---|---|---|---|
| the grid in rows, 124, 32 (Step 2) | 2.031 | 0.489 | 0.997 |
| one cube, 124, 32 (Step 5) | 1 | 0.097 | 0.75 |
| 256 cubes cut together, 124, 32 | 1 | 0.258 | 1 |
| `MeshletBuild{}`, 124, 32 | 0 | 0 | 0 |
| the strip in one meshlet, 0, 32 | 1 | 0 | 0.3125 |
| the strip in one meshlet, 124, 0 | 1 | 0.0645 | 0 |
| one meshlet holding nothing, 124, 32 | 0 | 0 | 0 |

The last row is a `MeshletBuild` whose one `Meshlet` is all 0, as a broken cutter could leave: one meshlet, no
vertices. An empty build never reaches these lines, since Step 8 returned it, so the fill's `meshlets` is never 0 here.

@byhand
Q: The duplication guarded on `meshlets` in place of `uniqueVertices`. The meshlet holding nothing?
A: 0 over 0: not a number. The test of zeros fails at its check of that duplication.
Q: The fill without its guard, `maxTriangles` 0?
A: 8 over 0: infinity, not 0. The test of zeros fails.
Q: The duplication divided in whole numbers, then made a float. The grid in rows?
A: 2, not 2.031. The test "Duplication is the vertices made over the vertices in the mesh" fails.
Q: The fill over one meshlet's room, `triangles` over `maxTriangles`. 256 cubes cut together?
A: 3072 over 124, 24.77, a fill of 2477 per cent. The test "A cube fills a tenth of a meshlet's triangle room; 256 cut together, a quarter" fails.

**Also required.** The room multiplied as floats: `meshlets` times `maxTriangles` in `uint32_t` can pass 32 bits and
wrap. No test has numbers that large, so that is checked only by reading your code.

**Write** the three ratios.

@details Need a reminder? Dividing as floats
`7 / 2` is 3: both sides are whole numbers. `float(7) / float(2)` is 3.5. Converting after the division,
`float(7 / 2)`, gives 3.0.
@end

@nudge
Each ratio has one divisor. Which of the build's numbers can make each one 0?

@nudge
For the fill, the divisor has two factors. Which one can still be 0 on these lines?

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson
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

**Done when** all 8 pass, and `TestEngine.bat 92 upto` passes too. The GPU test is skipped on a GPU without
`VK_EXT_mesh_shader`'s `meshShader` and `meshShaderQueries` features or the `pipelineStatisticsQuery` feature, and
says which it lacks.

@details Deeper: the GPU test, and what these tests catch
Before it draws, the GPU test checks that `stats.meshlets` is the build's number of meshlets, and runs your Lesson 91
cut and check on its grid. So a wrong count fails the test rather than reading past a buffer. What it asks of the two
draws (the same pixels, the same fragment invocations, a clipping count of at least the triangles) was run on lavapipe
only, on no real GPU.

Of 20 small changes to the [[reference]] FRG's code for this lesson, each one at a time, all 20 were caught by these
tests (`renders/mutations.py`; its output, `renders/mutations.out`, 8 tests a run). One, the lane count without its
guard on `threadsPerGroup`, crashes the test of zeros (Step 8). The outputs in `renders/keep/` come from that run,
which builds the reference FRG as `Reference.cpp`: the tag at the end of each log line names that file.
@end

@box At work
The question is asked of a real frame, on the GPUs the product runs on, which this course's GPU is not. Lesson 80's
`GpuTimer` around each of Step 2's draws, a few hundred frames, `SmoothedEstimate` over them. As Lesson 77's apps do
(its Step 12: a time counts only if the work was done), each run checked before its time is believed. Here, the two
pictures compared as in Step 2. The counts of this lesson then help say why one pipeline was faster: in Step 2 the
mesh draw made 2.03 vertices for each vertex of the mesh, the classic draw 1.36. A different order of triangles or a
different cut changes those counts before any time is taken.
@end

# Where this shows up next

- [Lesson 93](lesson:93) is indirect command generation. Its warm-up is a fixit from this lesson: a scene report that
  says 256 small cubes use every lane of their workgroups.
