lesson: 91
title: Meshlet generation and culling
emoji: 🧶
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 90, about ten minutes. A colleague's task shader launches the right number of mesh workgroups, and
they draw the wrong meshlets. Before you open a hint, say which slot of the payload mesh workgroup 2 reads.

@fixit 90a

# Before you start

@outcome
A model cut into meshlets, and the meshlets that face entirely away left out before one vertex of theirs is made.
Measured first, on the course's GPU: sixteen patches of eight triangles, drawn by the rasterizer, which says which
pixels of each face the camera. Then, worked out on the CPU, each patch's normal cone and what the cone test decides,
and the same mesh cut into meshlets of two sizes. Then `Meshlets.cpp`: the cut, its check, and the cone.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Meshlets {background}

**What it is for.** In Lesson 89 a mesh workgroup drew one meshlet, a few dozen vertices and the triangles between
them, and Lesson 90's task shader tested meshlets and launched a mesh workgroup only for those it kept. Both took the
meshlets as given. A real model is one long list of triangles, so it is cut into meshlets once, ahead of time, and the
cut is kept in buffers beside the model.

**Where it sits.** The model's index list, three mesh vertices a triangle, goes into the cut (Step 7). Out come the
meshlets, each with its own short list of the mesh vertices it uses, so that one workgroup can draw it from that list
alone. The cut walks the triangles in order and starts a new meshlet when the next triangle would take the open one
past its limit of vertices or of triangles.

**One meshlet, by numbers.** A strip of four [[quads]], 8 triangles over vertices 0 to 9, cut at 4 triangles a meshlet:

@figure cut

Meshlet 1's list is 4, 6, 5, 7, 8, 9. Its first triangle is mesh vertices 4, 6, 5, and it keeps them as 0, 1, 2: their
places in meshlet 1's own list. A place in that list is a
{{local index|local index|local indices|A triangle's corner as its meshlet keeps it: the place of the vertex in the meshlet's own vertex list, one byte.}},
one byte each. Vertices 4 and 5 are in both lists: that copy is what lets each meshlet be drawn alone.

Each meshlet is a few triangles close together, so most of them face roughly one way. That makes a test possible that a
whole model cannot have: does every triangle of this meshlet face away from the camera? If so, the task shader leaves
it out, and none of its vertices is ever made.

## Step 2 · Measured: which triangles face the camera {background}

Re-explained from [Lesson 09](lesson:09#step-2), Step 2: a [[surface]]'s *normal* is the direction straight out of it, a
vector of length 1. A triangle's normal comes from its corners p0, p1, p2. The
{{cross product|cross product|cross products|cross(a, b): a vector at right angles to both a and b, as long as the area of the parallelogram they span.}}
`cross(p1 - p0, p2 - p0)` is at right angles to both edges, so it points out of the triangle; divided by its length it
is the normal. [Lesson 115](lesson:115#step-16), Step 16, uses it again, to find a camera's right and up.

Sixteen patches of eight triangles, one in each cell of a 4 by 4 grid, looked at along (0, 0, 1). A faces the camera;
B faces away. C is turned 50 degrees about the vertical [[axis]], still toward the camera; D is turned 130, away. E has
six triangles facing away and two facing the camera, turned 30 degrees each way.

Re-explained from [Lesson 08](lesson:08#step-4), Step 4: the order a triangle's corners come in on the screen is its
winding, and the pipeline says which winding is the front; culling back faces keeps only the fronts. Here the front is
counter-clockwise, which is a triangle that faces the camera (the box below says why). So each patch is drawn twice by
the rasterizer: culling back faces counts its pixels that face the camera, culling front faces those that face away.
Its red channel is its number plus 1, so that the 0 of a pixel no patch covered is not counted as patch 0.

A program in plain Vulkan did it, with the validation layer on; it holds its own copy of Steps 7 and 9, so it stays in
the maintainers' folder. What it printed is in `renders/make.out`, and the layer's own words would be in
`renders/words.out`, which is empty:

@terminal renders/make.out 1-10

"the layer: nothing" means validation layer 1.4.357 reported no error while the patches were drawn, on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318). The program's messenger listens for errors only, so a warning would not
show.

@figure facing

Every pixel of A and C faces the camera, none of B and D, and E has 37 pixels facing it beside 108 facing away. A
triangle faces the camera when its normal points against the [[view]] direction: `dot(n, view)` below 0.

@details Deeper: why a counter-clockwise front faces the camera
The program says counter-clockwise (line 3 of its output). With Vulkan's y pointing down the screen, that is a
triangle whose normal points back at the camera. The run agrees: every normal of A points at the camera (Step 3's
table, "8/8 toward"), and all 216 of its pixels are in the first column.
@end

Culling B and D whole would lose nothing; culling E would lose 37 pixels that can be seen.

## Step 3 · Measured: the normal cone {background}

A meshlet's
{{normal cone|normal cone|normal cones|A cone of directions around the mean of a meshlet's triangle normals, wide enough to hold every one of them.}}
is the cone around its triangles' normals. Its [[axis]] is their sum, divided by its length. Its *half-angle* is the
angle between the [[axis]] and the normal farthest from it. Take patch D: its eight triangles are turned together, so
their normals are one direction; the [[axis]] is that direction, and the half-angle is 0.

Re-explained from [Lesson 09](lesson:09#step-2), Step 2: for two vectors of length 1 the dot product is the cosine of
the angle between them, larger as the angle gets smaller. So the half-angle's cosine is the smallest `dot(axis, n)`:
for D, 1, the cosine of 0 degrees.

The test: a meshlet faces entirely away when `dot(axis, view)` is greater than its *cutoff*, the sine of the
half-angle. D's cutoff is sin 0 = 0. Its [[axis]] is 50 degrees from the [[view]], and `dot(axis, view)` is 0.64, the
cosine of 50 degrees: greater than 0, so D is culled.

@figure cone

The reason for the sine. A triangle faces away when its normal is within 90 degrees of the [[view]] direction. Every
normal is within the half-angle a of the [[axis]], so all of them face away when the [[axis]] is within 90 - a degrees
of the [[view]]: when `dot(axis, view)` is above cos(90 - a). The cosine of 90 degrees minus an angle is the sine of
the angle (cos 60 and sin 30 are both 0.5), so the cutoff is sin(a). The program has the cosine c, and sin(a) is
`sqrt(1 - c * c)`, as a sine squared plus its cosine squared is 1. With a half-angle of 90 degrees or more, 90 - a
leaves no angle to be under: no [[view]] can show that every triangle faces away. The cutoff is then 1, the most a dot
of two vectors of length 1 can be.

The test takes one direction for the whole mesh, as Step 2's camera looked along (0, 0, 1) everywhere. A perspective
camera looks at each meshlet along a direction of its own, which this lesson does not test.

The table is worked out on the CPU, from the same triangles, by the program's own copy of the cone that Step 9 asks of
you. What is measured is that it agrees with Step 2's pixels. Its last column is the same test with the sine taken
whatever the half-angle:

@terminal renders/make.out 11-27

The test culled B and D, and nothing else: exactly the patches with no pixel facing the camera in Step 2. For E the
smallest cosine was -0.87: the half-angle is 150 degrees, more than a hemisphere, so its cutoff is 1 and E is kept.
Taking the sine anyway gives sin 150 = 0.5, as the sine comes back down past 90 degrees; the [[axis]]'s 1.00 passes
it, and E is culled with its 37 visible pixels.

## Step 4 · Measured: the size of a meshlet {background}

The same mesh cut at 16 vertices and 8 triangles at most, then at 64 and 124, by the program's own copy of Step 7's cut,
and its cone test on each meshlet:

@terminal renders/make.out 28-34

At 16 and 8 each patch was a meshlet of its own, and the test culled 6 of 16, 48 of the 128 triangles. At 64 and 124 the
cut made 3 meshlets, each holding patches that face different ways (the letters in brackets are its patches' types;
patch 13 is split between two meshlets). Each one's smallest cosine is below 0, a cone past a hemisphere, so its cutoff
is 1, and the test culled none. Larger meshlets are fewer workgroups; each one's cone is wider, and the test can leave
out less.

## Step 5 · What the framework decides {background}

- **The cut**: triangles in order, a new meshlet when the next would pass either limit, each meshlet's map of local
  indices starting empty. Nothing for limits a byte cannot index, or too small for one triangle.
- **The check of a cut**: every meshlet within its limits, its ranges within the build's arrays, every local index
  within its own list, every vertex within the mesh, and the triangles given back exactly. Each problem said with its
  numbers, and nothing read past an array.
- **The cone**: the [[axis]], the cutoff, 1 whenever the normals span a hemisphere or more, or cancel out; and the test,
  strictly greater, so a meshlet edge-on is kept.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/Meshlets.cpp` (new) | the cut; its check; the cone and its test | 7 to 9 |

The file is new, in the MeshShading module's folder, and its functions go inside the module's namespace,
`FRG::MeshShading` (frg/src/README.md: every `.cpp` puts its definitions in its module's namespace). It starts as every
`.cpp` of the module does, with the module's `Pch.hpp`, which already brings in `<algorithm>`, `<cmath>`, `<string>`,
`<unordered_map>` and `<vector>`, then `MeshShading/Meshlets.hpp`, which declares the functions. They use nothing of
another module, so no `using` line is needed.

`Meshlets.hpp` is given, with `Meshlet`, `MeshletBuild` and `NormalCone`. A definition keeps its declaration's
`noexcept`, as `ConeCulled`'s must: MSVC 19.51 refuses one without it, "error C2382: 'Culled': redefinition; different
exception specifications" (a small function of the same shape). Run `TestEngine.bat 91` before writing anything. All
18 tests wait:

@terminal sim/step-0.txt 4-43

The report writes `Vec3` for `std::array<float, 3>`, the type in Step 9's two signatures.

# Part 3 · Build it

## Step 7 · The cut {think sim=7} `MeshletBuild BuildMeshlets(const std::vector<uint32_t>& indices, uint32_t maxVertices, uint32_t maxTriangles);`

`BuildMeshlets` cuts an index list into meshlets, as Step 1 cut the strip. It returns a `MeshletBuild`, given in the
header:

- `meshlets`, each a `Meshlet` of four numbers: `vertexOffset` and `vertexCount` into `vertices`, `triangleOffset` and
  `triangleCount` into `triangles`, counted in triangles.
- `vertices`, every meshlet's own list of mesh vertices, one list after another.
- `triangles`, three local indices a triangle, one byte each.

One new thing: the open meshlet's *map*, from mesh vertex to local index. After meshlet 0 of the strip it holds 0 to 0,
2 to 1, 1 to 2, 3 to 3, 4 to 4 and 5 to 5. Meshlet 1's map starts empty, so vertex 4 gets local index 0 there.

```
std::vector<uint32_t> strip = {0, 2, 1, 1, 2, 3, 2, 4, 3, 3, 4, 5,    // four quads in a row, 8 triangles,
                               4, 6, 5, 5, 6, 7, 6, 8, 7, 7, 8, 9};   // over the mesh's vertices 0 to 9
MeshletBuild b = BuildMeshlets(strip, 64u, 4u);   // b.meshlets: 2, as the fifth triangle did not fit
Meshlet first = b.meshlets[0];                    // vertexOffset 0, vertexCount 6, triangleOffset 0, triangleCount 4
Meshlet second = b.meshlets[1];                   // vertexOffset 6, vertexCount 6, triangleOffset 4, triangleCount 4
// b.vertices: 0 2 1 3 4 5, then 4 6 5 7 8 9               12 entries: 4 and 5 are in both
// b.triangles: 0 1 2, 2 1 3, 1 4 3, 3 4 5, then the same   24 bytes: 3 a triangle
```

**The contract.** The triangles go in order into the open meshlet, closed when the next would take it past a limit.
Each meshlet holds each of its mesh vertices once, in its own list, and its triangles as local indices.

More cases, each a test's (the strip is the trace's, or the same strip of 1, 2 or 10 [[quads]]):

| The call | `meshlets` | Why |
|---|---|---|
| 2 [[quads]], 64 and 124 | one: 6 vertices, 4 triangles | within both limits; closed when the walk ends |
| `{0, 1, 2, 3, 3, 4}`, 5 and 124 | one: 5 vertices | (3, 3, 4) names 3 twice: it adds two vertices, not three |
| 1 [[quad]], 64 and 124 | one: 4 vertices, not 6 | its two triangles share two vertices, each held once |
| 10 [[quads]], 64 and 8 | three: 8, 8 and 4 triangles | the triangle limit closes them |
| 4 [[quads]], 6 and 124 | two: 6 vertices each | the vertex limit closes the first, with room for 120 more triangles |
| 2 [[quads]], 300, 0 or 2, and 124; or 64 and 0 | none | a byte cannot index 300; 2 cannot hold a triangle; 0 holds nothing |
| 2 [[quads]], 3 and 124 | four: one triangle each | 3 is the least that holds a triangle |

@byhand
Q: The map kept from meshlet 0, not emptied. What does the trace's meshlet 1 hold, and what is its first triangle?
A: 4 vertices, 6, 7, 8 and 9, and the triangle 4, 0, 5: vertices 4 and 5 keep meshlet 0's local indices, which point past meshlet 1's four. 10 vertices stored, not 12, so "A vertex on the boundary is copied into both meshlets" fails; three more tests fail with it ("7 build: map kept" in `renders/mutations.out`).
Q: `triangleOffset` counted in bytes. What is meshlet 1's?
A: 12, not 4. Every test of this step passes; four tests of Steps 8 and 9 fail, one saying "meshlet 1's triangleOffset passes the build's triangles: is it counted in triangles?" (`renders/keep_offset_bytes.txt` is that run's whole output). Step 8's check, once written, reports it too: its table's row "meshlet 1's `triangleOffset` 12".
Q: The repeated vertex of (3, 3, 4) counted twice. What do `{0, 1, 2, 3, 3, 4}`, 5 and 124 give?
A: Two meshlets, of 3 and 2 vertices: 3 + 3 passes 5, so the first closes early.
Q: The vertex limit's guard `maxVertices < 3` written as `maxVertices == 0`. What do 2 [[quads]] at 2 and 124 give?
A: Five meshlets: an empty one, closed before the first triangle, then four of 3 vertices each, in meshlets allowed 2.

**Also required.** The last one or two indices of a list whose length is not a multiple of 3 make no triangle and are
left out; an empty list gives no meshlet. No test gives either: checked only by reading your code.

**Write** `BuildMeshlets`, in the new `Meshlets.cpp`.

@details Need a reminder? std::unordered_map
`std::unordered_map<uint32_t, uint32_t> m;` holds pairs, a key and its value. `m.find(k)` gives an iterator to k's
pair, or `m.end()` when k is not there; `it->second` is the value. `m.emplace(k, v)` adds a pair, `m.count(k)` is 1 or
0, and `m.clear()` empties it.
@end

@nudge
A triangle goes into one meshlet whole. What must you know about it before you change anything?

@nudge
A new meshlet starts where the arrays end. In what does the header count `triangleOffset`, and in what does
`triangles` count?

@nudge
When the walk ends, which meshlet has had nobody to close it?

@mine

@seen Seven of the 18: the cut's six, and the limits' test.

## Step 8 · The check {think sim=8} `std::vector<std::string> ValidateMeshlets(const MeshletBuild& build, const std::vector<uint32_t>& indices, uint32_t vertexCount, uint32_t maxVertices, uint32_t maxTriangles);`

`ValidateMeshlets` lists every way a build is wrong for the mesh it came from, one line of text a problem; empty means
right. It is given the build, the mesh's index list, the mesh's number of vertices (`vertexCount`, a parameter: not the
meshlet's field of the same name), and the two limits the build was cut with. It must never read past one of the
build's arrays, whatever the build holds: broken builds are what it is for.

One new thing: the triangles *given back*. Each local index goes through its meshlet's own list to a mesh vertex: the
trace's meshlet 1, local index 0, is `vertices[6 + 0]`, vertex 4. Done for every corner, meshlet after meshlet, the
vertices given back must be the index list exactly.

```
MeshletBuild b = BuildMeshlets(strip, 64u, 4u);                         // Step 7's two meshlets
std::vector<std::string> p = ValidateMeshlets(b, strip, 10u, 64u, 4u);  // p: empty, a right build
b.triangles[12] = 60u;                                                  // meshlet 1's first local index, was 0
p = ValidateMeshlets(b, strip, 10u, 64u, 4u);                           // p: two lines
// "meshlet 1, triangle 0: local index 60, past its 6 vertices"
// "the meshlets do not give the mesh's triangles back: index 12 is 4294967295, not 4"
```

**The contract.** One line per problem: each meshlet's limits, ranges, local indices and vertices, then the triangles
given back against `indices`; none for a right build. A meshlet with a range past its array is read no further.

The words of each line are in the header's "What to check". More cases, each a test's (the two meshlets of the trace,
or the strip cut at 64 and 124 into one meshlet of 10 vertices and 8 triangles):

| The build, changed | The lines, in order |
|---|---|
| one meshlet, checked against 4 vertices | "meshlet 0: 10 vertices, more than 4" |
| one meshlet, checked against 3 triangles | "meshlet 0: 8 triangles, more than 3" |
| meshlet 1's `triangleOffset` 12 | "meshlet 1: 4 triangles from 12, past the build's 8"; "the meshlets hold 4 triangles, the mesh 8" |
| meshlet 1's `vertexOffset` 10 | "meshlet 1: 6 vertices from 10, past the build's 12"; "the meshlets hold 4 triangles, the mesh 8" |
| one meshlet, `vertices[0]` 99 | "meshlet 0: vertex 99, past the mesh's 10"; "the meshlets do not give the mesh's triangles back: index 0 is 99, not 0" |
| one meshlet, `triangleCount` 7 | "the meshlets hold 7 triangles, the mesh 8" |
| one meshlet, `triangles[0]` and `[1]` swapped | "the meshlets do not give the mesh's triangles back: index 0 is 2, not 0" |
| 25 [[quads]] cut at 16 and 12, unchanged | none |

The tests look for each line anywhere in the list, so every problem is collected, not only the first.

@byhand
Q: The `~0u` left out of the triangles given back. What does the trace's second call return?
A: The local index line, then "the meshlets hold 7 triangles, the mesh 8": 23 indices given back, which reads as a lost triangle. No test tells the two apart ("8 validate: no entry for a bad local index (passes)"): checked only by reading.
Q: The triangle numbered within the whole build. What is the trace's first line?
A: "meshlet 1, triangle 4: local index 60, past its 6 vertices". The test looks for "triangle 0" ("8 validate: triangle numbered in the build").
Q: The trace's two meshlets checked against a vertex limit of 4. Which lines?
A: "meshlet 0: 6 vertices, more than 4" and "meshlet 1: 6 vertices, more than 4": each meshlet's own `vertexCount`. The parameter in its place would say 10 twice; the test cannot tell, as its one meshlet and its mesh both have 10 vertices: checked only by reading.
Q: Meshlet 1's `vertexOffset` set to 4294967295, the sum taken in 32 bits. What happens?
A: 4294967295 + 6 wraps round to 5, under 12, so the range looks right and the walk reads far past `vertices`. In 64 bits it is 4294967301: "meshlet 1: 6 vertices from 4294967295, past the build's 12". No test has offsets that large: checked only by reading.
Q: A meshlet out of range read anyway, with no `continue`. What does the ranges test see?
A: {os|The test gives the arrays spare room, so the read stays in memory the vector owns and nothing crashes. The line "the meshlets hold 4 triangles, the mesh 8" is missing, and the test says "meshlet 1 was read, though its triangles pass the build's" (`renders/keep_ranges_unchecked.txt`). The read is still|A crash. The test gives the arrays spare room, but GCC's `std::vector` checks each index against its size and stops the program: the test is marked CRASHED, and the 8 tests after it are not run ("8 validate: ranges unchecked" in `renders/mutations.out`). The read is} past the vector's size, which C++ does not define.

**Write** `ValidateMeshlets`.

@details Need a reminder? std::to_string, and widening before adding
`std::to_string(42)` (`<string>`) is the text "42". `uint32_t a = 4294967295u;` then `a + 1u` is made in 32 bits and
wraps to 0; `uint64_t(a) + 1u` converts first, so the sum is made in 64 bits: 4294967296.
@end

@nudge
Which of a meshlet's numbers can you check before you read one of its triangles, and what may you not do when one is
wrong?

@nudge
A bad local index has no vertex. Why must it still put something into the triangles given back?

@nudge
A triangle lost, or two indices swapped, passes every check of one meshlet. What sees it?

@mine

@seen Five more, 12 of the 18: the triangles given back, the local index, the limits, the ranges, the vertex.

## Step 9 · The cone {think sim=9} `NormalCone ComputeCone(const std::vector<std::array<float, 3>>& normals);   bool ConeCulled(const NormalCone& cone, const std::array<float, 3>& viewDir) noexcept;`

`ComputeCone` takes one meshlet's triangle normals, each of length 1, and returns its `NormalCone`: Step 3's [[axis]],
and the `cutoff` that `ConeCulled` compares with. `ConeCulled` says whether the meshlet faces entirely away along
`viewDir`, a direction from the camera into the scene. The header's default `NormalCone`, [[axis]] (0, 0, 1) and
cutoff 1, is the cone that cannot be tested: a dot of two vectors of length 1 is at most 1. That holds in exact
arithmetic; the Deeper box below has a rounded case.

```
std::vector<std::array<float, 3>> flat = {{0, 0, 1}, {0, 0, 1}};   // two triangles facing away
NormalCone cone = ComputeCone(flat);           // axis (0, 0, 1), cutoff 0: a cone of no width
bool culled = ConeCulled(cone, {0, 0, 1});     // true: dot(axis, view) is 1, greater than 0
std::vector<std::array<float, 3>> e(6, {0, 0, 1});                  // Step 3's E: six facing away,
e.push_back({0.5f, 0, -0.866f});                                    // and two 150 degrees from them,
e.push_back({-0.5f, 0, -0.866f});                                   // facing the camera
cone = ComputeCone(e);                         // axis (0, 0, 1); smallest dot -0.866: cutoff 1
culled = ConeCulled(cone, {0, 0, 1});          // false: 1 is not greater than 1
```

**The contract.** `ComputeCone`: the [[axis]] is the normals' sum over its length, the cutoff the half-angle's sine or 1
from a hemisphere on; no normals, or a sum under 1e-6 long, give the default. `ConeCulled`: the dot strictly above it.

More cases, each a test's:

| The normals | The cone | Culled along (0, 0, 1)? |
|---|---|---|
| (0, 0, -1) twice | [[axis]] (0, 0, -1), cutoff 0 | no: dot -1 |
| E's eight, seen along (0, 0, -1) | the trace's | no: dot -1 |
| (0.5, 0, -0.866) first, then (0, 0, 1) six times | cutoff 1: the smallest dot, wherever it comes | no |
| (0, 0, 1) and (0, 0, -1) | the default: they cancel out | no |
| (1, 0, 0) | [[axis]] (1, 0, 0), cutoff 0 | no: dot 0, not greater than 0: edge-on is kept |
| (0.130, 0.911, 0.391) twice | cutoff under 0.001 | culled along that normal, from straight behind |

The GPU test uploads your cones, the [[axis]] in xyz and the cutoff in w, and its shader decides with `dot(cone.xyz,
vec3(0.0, 0.0, 1.0)) > cone.w`: it expects your `ConeCulled`'s answers for the fixture's sixteen meshlets.

@byhand
Q: The sine taken whatever the angle, `sqrt(1 - smallest * smallest)` even below 0. What does the trace's E give?
A: Cutoff 0.5, and E culled with its two triangles that face the camera: Step 3's last column ("9 cone: sine past 90").
Q: The [[axis]] left as the sum, not divided by its length. What does E give?
A: [[Axis]] (0, 0, 4.27): its dot with (0, 0, 1) is 4.27, past the cutoff of 1, so E is culled ("9 cone: [[axis]] not normalised").
Q: `smallest` started at the largest float, 3.4e38. What do two normals (0.130188912, 0.911322415, 0.390566736) give?
A: Their dot with the [[axis]] rounds to 1.00000012, past 1, so `smallest` is 1.00000012, 1 minus its square is below 0, and the cutoff is not a number. A comparison with it is always false: the flat meshlet is never culled, even from straight behind ("9 cone: smallest from the largest float").
Q: `>=` in `ConeCulled`. What does (1, 0, 0) give along (0, 0, 1)?
A: Culled: 0 >= 0. The edge-on test fails ("9 culled: or equal").
Q: Only an empty list guarded. What do (0, 0, 1) and (0, 0, -1) give?
A: Their sum has length 0, so the [[axis]] is 0 over 0, not a number. Every dot with it is not a number; `std::min(1, not a number)` keeps the 1, so the cutoff is 0. The test wants a cutoff of 1 or more ("9 cone: no-[[axis]] guard").

**Also required.** An empty list of normals gives the default cone: no test gives one, so it is checked only by
reading.

**Write** `ComputeCone` and `ConeCulled`.

@details Deeper: a cutoff of 1 culled, by rounding
A dot of two unit vectors can round past 1, so a cutoff of 1 can still be passed. Six normals (-0.235, -0.658, 0.716)
and one (0.112, 0.699, -0.707) make a cone of cutoff 1; seen along its own [[axis]], `dot(axis, axis)` is 1.00000012,
and `ConeCulled` culls it, though the one triangle faces the camera. Measured with the answer's code, built by cl
(MSVC 19.51, x64) as TestEngine.bat builds, without optimisation (`renders/cone_round.py`):

@terminal renders/cone_round.out 1-4

Another compiler, or other options, may round these dots differently. No test catches it: the tests look at a cone
of cutoff 1 only along (0, 0, 1) and (0, 0, -1), and every such cone they make has the [[axis]] exactly (0, 0, 1). So
"A cone wider than a hemisphere is never culled" and "Normals that cancel out leave no axis, and are never culled" hold
for those two directions.
@end

@nudge
What must be true of the sum before you divide by its length?

@nudge
Which normal sets the half-angle, and why should the smallest dot start at 1 rather than higher?

@nudge
Past 90 degrees, what does the sine do, and what should the cutoff be there?

@mine

@seen The last six: 18 of 18.

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 91
REM this lesson and every one before it
TestEngine.bat 91 upto
```

@tests
A mesh within both limits becomes one meshlet | one meshlet
A vertex repeated in a triangle is counted once | repeated
A shared vertex is stored once per meshlet | shared
The triangle limit closes a meshlet | triangle limit
The vertex limit closes a meshlet with triangle room to spare | vertex limit
A vertex on the boundary is copied into both meshlets | boundary
Every input triangle is reproduced once, in order | given back
A local index past its own meshlet's vertices is reported | local index
A meshlet over its limit is reported | over the limit
A meshlet whose ranges pass the build's arrays is reported, and not read | ranges
A vertex past the mesh, and triangles not given back, are reported | vertex, triangles
The fixture's patches become sixteen meshlets, and only those facing away are culled | the fixture
More than 256 vertices per meshlet cannot be expressed, and fewer than 3 cannot hold a triangle | 256, 3
Identical normals give a zero-width cone, culled only from behind | zero width
A cone wider than a hemisphere is never culled | hemisphere
Normals that cancel out leave no axis, and are never culled | no axis
A meshlet exactly edge-on is kept | edge-on
On the GPU: the cone test on uploaded cones gives ConeCulled's answers | on the GPU

**Done when** all 18 pass, and `TestEngine.bat 91 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

@details Deeper: what these tests catch
The maintainer made 33 small changes to the [[reference]] FRG's code for this lesson, one at a time, and ran these
tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 18 tests in each run). Each of the 32
changes that breaks a rule the tests can see was caught by at least one test. The one marked "(passes)" was not
caught: a bad local index left out of the triangles given back, which no test tells from a lost triangle (Step 8).
`renders/keep_offset_bytes.txt` and `renders/keep_ranges_unchecked.txt` are two of those runs' whole output.
@end

@box At work
Meshlet builders in use, such as the meshoptimizer library's, do more than walk the triangles in order. They choose each
next triangle to keep a meshlet's vertices shared and its normals close, so the cones stay narrow. The cone test then
usually runs in the task shader beside a frustum test and an occlusion test, each meshlet's bounds and cone uploaded
beside its vertex and triangle ranges.
@end

# Where this shows up next

- [Lesson 92](lesson:92) is when mesh shaders lose.
