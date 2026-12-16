lesson: 91
title: Meshlet generation and culling
emoji: 🧶
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 90, about ten minutes. A colleague's task shader launches the right number of mesh workgroups, and
they draw the wrong meshlets. Before you open a hint, say which slot of the payload mesh workgroup 2 reads.

@fixit 90a

# Before you start

@outcome
A mesh cut into meshlets, and the meshlets that face entirely away left out before a vertex of theirs is made. Measured
first, on the course's GPU: sixteen patches of eight triangles, each facing a chosen way, drawn by the rasterizer to say
which pixels of each face the camera. Then worked out on the CPU, by `renders/measure91.cpp`'s own copy of this
lesson's cone and cut, and compared with those pixels: each patch's normal cone and what the cone test decides of it,
what a common mistake in the cone decides, and the same mesh cut into meshlets of two sizes. Then `Meshlets.cpp`: the
cut, its check, and the cone.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Meshlets {background}

A mesh shader workgroup draws a small mesh of its own (Lesson 89). To draw a model that way, the model is cut, once,
ahead of time, into meshlets: runs of its triangles, each with its own short list of the vertices it uses, so that one
workgroup can draw it from that list alone. A triangle keeps three local indices into its meshlet's list, one byte each.
The cut walks the triangles in order and starts a new meshlet whenever the next triangle would take the current one past
its limit of vertices or of triangles.

@figure cut

Each meshlet is a few dozen triangles close together, so most of them face roughly one way. That makes a test possible
that a whole model cannot have: does every triangle of this meshlet face away from the camera? If so, the task shader
(Lesson 90) leaves it out, and none of its vertices is ever made.

## Step 2 · Measured: which triangles face the camera {background}

Sixteen patches of eight triangles, one in each cell of a 4 by 4 grid, looked at along (0, 0, 1). A faces the camera; B
faces away; C is turned 50 degrees about the vertical axis, still toward the camera; D is turned 130, away; E has six
triangles facing away and two facing the camera, turned 30 degrees each way. Each patch drawn twice by the rasterizer,
culling back faces and then front faces, its red channel its number plus 1, so that the 0 of a pixel no patch covered is not
counted as patch 0 (`renders/measure91.cpp`, run by `renders/make.sh` with the validation layer on; what it printed is
in `renders/make.out`, and the layer's own words would be in `renders/words.out`, which is empty):

@terminal renders/make.out 1-10

"the layer: nothing" means the validation layer reported no error while the patches were drawn, and the line under it
says which layer and which GPU: layer 1.4.357, on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program's
own messenger listens for errors of the validation kind only, so a warning would not show here.

@figure facing

The GPU's own decision: every pixel of A and C faces the camera, none of B and D, and E has 37 pixels facing it beside
108 facing away. A triangle faces the camera when its normal, `cross(p1 - p0, p2 - p0)` normalised, points against the
[[view]] direction: `dot(n, view)` below 0.

Why culling back faces counts exactly those pixels: it leaves only the triangles the rasterizer takes as front faces,
and which those are is the program's choice. It says a front face is one whose corners go counter-clockwise on the
screen (the table's first line says so). With Vulkan's y pointing down the screen, that is a triangle whose normal
points back at the camera. The run agrees: every normal of A points at the camera (Step 3's table, "8/8 toward"), and
all 216 of its pixels are in the first column. Had the program said clockwise, the two columns would be swapped.

Culling B and D whole would lose nothing; culling E would lose 37 pixels that
can be seen.

## Step 3 · Measured: the normal cone {background}

For each patch, its triangles' normals; the cone around them: the axis their normalised sum, the half-angle set by the
normal farthest from it, whose cosine is the smallest `dot(axis, n)`. The meshlet faces entirely away when
`dot(axis, view)` is greater than the cutoff, the sine of the half-angle.

Why the sine. A triangle faces away when its normal is within 90 degrees of the [[view]] direction. Every normal is within
the half-angle of the axis, so the normal that leans farthest from the [[view]] is no farther from it than the axis is, plus
the half-angle. All of them face away when that sum stays under 90 degrees: when the angle between the axis and the [[view]]
is under 90 degrees minus the half-angle. A dot of two unit vectors is the cosine of the angle between them, larger as
the angle gets smaller, and cos(90 - a) is sin(a). So the test is `dot(axis, view)` greater than the sine of the
half-angle. With a half-angle of 90 degrees or more, 90 minus it leaves no angle to be under: no [[view]] can show that
every triangle faces away.

The test takes one direction for the whole mesh, as Step 2's camera looked along (0, 0, 1) everywhere; a perspective
camera looks at each meshlet along a direction of its own, which this lesson does not test.

The table below is not measured on the GPU. The program works it out on the CPU, from the same triangles, with its own
copy of the cone that Step 9 asks of you; what is measured is that it agrees with Step 2's pixels. Its last column is
the same test with the sine taken whatever the half-angle:

@terminal renders/make.out 11-27

@figure cone

The test culled B and D, and nothing else: exactly the patches with no pixel facing the camera in Step 2. For E the
smallest cosine was -0.87: the half-angle is 150 degrees, more than a hemisphere. Its cutoff is 1, the most a dot of two
unit vectors can be. Only rounding can carry a dot past 1 (Step 9 has the one measured case). Taking the sine anyway
gives sin 150 = 0.5, the axis's 1.00 passes it, and E is culled with its 37 visible pixels. Past 90 degrees the sine comes back down; the cutoff must stop at 1.

## Step 4 · Measured: the size of a meshlet {background}

The same mesh cut at 16 vertices and 8 triangles at most, then at 64 and 124. Worked out on the CPU too: the program's
own copy of Step 7's cut, and its cone test on each meshlet:

@terminal renders/make.out 28-34

At 16 and 8 each patch was a meshlet of its own, and the test culled 6 of 16, 48 of the 128 triangles. At 64 and 124 the
cut made 3 meshlets, each holding patches that face different ways (the letters in brackets are its patches' types;
patch 13 is split between two meshlets). Each one's smallest cosine is below 0, a cone past a hemisphere, so its cutoff
is 1, and the test culled none. Larger meshlets are fewer
workgroups; each one's cone is wider, and the test can leave out less.

## Step 5 · What the framework decides {background}

- **The cut**: triangles in order, a new meshlet when the next would pass either limit, each meshlet's vertex map
  starting empty; nothing at all for limits a byte cannot index, or too small for one triangle.
- **The check of a cut**: every meshlet within its limits and its ranges within the build's arrays, every local index
  within its own list, every vertex within the mesh, and the triangles given back exactly, each problem said with its
  numbers, and with its meshlet when it belongs to one, and nothing read past an array.
- **The cone**: the axis, the cutoff, 1 whenever the normals span a hemisphere or more, or cancel out; and the test,
  strictly greater, so a meshlet edge-on is kept.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/Meshlets.cpp` (new) | the cut; its check; the cone and its test | 7 to 9 |

The file is new, in the MeshShading module's folder, and its functions go inside the module's namespace,
`FRG::MeshShading` (frg/src/README.md: every `.cpp` puts its definitions in its module's namespace). It starts as
every `.cpp` of the module does, with the module's `Pch.hpp`, which already brings in the standard library this lesson
uses, then `MeshShading/Meshlets.hpp`, which declares the functions. They use nothing of another module, so no `using`
line is needed.

`Meshlets.hpp` is given, with `Meshlet`, `MeshletBuild` and `NormalCone`. Run `TestEngine.bat 91`
(Linux: `./TestEngine.sh 91`) before writing anything. All 18 tests wait:

@terminal sim/step-0.txt 3-42

The report writes `Vec3` for `std::array<float, 3>`, the type in Step 9's two signatures.

# Part 3 · Build it

## Step 7 · The cut {think} `MeshletBuild BuildMeshlets(const std::vector<uint32_t>& indices, uint32_t maxVertices, uint32_t maxTriangles);`

@job
`BuildMeshlets` cuts an indexed triangle list, three mesh vertices a triangle, into meshlets: runs of consecutive
triangles, each within `maxVertices` distinct vertices and `maxTriangles` triangles. It returns one `MeshletBuild`: the
`meshlets`, each with its two ranges; `vertices`, every meshlet's own list of mesh vertices, one list after another; and
`triangles`, three one-byte local indices a triangle. Limits it cannot keep give an empty build. It goes in the new file
`frg/src/MeshShading/Meshlets.cpp`, with Steps 8 and 9.

@idea
1. **Limits it can keep, or nothing.** A local index is one byte, so a meshlet can name at most 256 vertices; a
   triangle can need three vertices, so a limit under 3 cannot hold one; a limit of 0 triangles holds nothing. For any
   of these the build comes back empty at once, before anything is cut.
2. **One walk, in order, one meshlet open.** The triangles are taken three indices at a time, in the order given
   (Step 1), and each goes into the meshlet that is open. The meshlets then keep the mesh's order: Step 8's check
   expects exactly that, and [Lesson 92](lesson:92) measures what the order costs.
3. **Does the next triangle fit?** Count the triangle's vertices the open meshlet does not hold yet: a vertex is held
   when the meshlet's map has it, or when an earlier corner of the same triangle named it (a degenerate triangle names
   one vertex twice). It fits when those new vertices keep the meshlet within `maxVertices`, and one more triangle
   within `maxTriangles`. The counting comes before any change, because a triangle goes into one meshlet whole.
4. **If not, close it and open the next where the arrays end.** The open meshlet goes into the list. The new one's
   vertices start at the end of `vertices`, and its triangles at the end of `triangles`, counted in triangles: the
   header says `triangleOffset` counts triangles, and `triangles` holds three bytes for each. And its map starts empty:
   this is what makes the cut work. The map belongs to the open meshlet alone, so every local index points into its own
   list, and the vertices on its edge are stored again. The trap is the map kept from the last meshlet, which the
   figure shows.
5. **Take the triangle, corner by corner.** A vertex the map holds gives back its local index. A new vertex takes the
   next local index, the meshlet's count of vertices so far, which then counts it; it goes into the map and onto
   `vertices`. Each local index goes onto `triangles` as one byte (under the limit of 256 it is at most 255), and the
   meshlet counts the triangle.
6. **The last meshlet.** No triangle comes after it to close it, so when the walk ends it goes into the list, if it
   holds a triangle.

@figure cut

@plan
1. In the new file `Meshlets.cpp`, in `BuildMeshlets`: if the vertex limit is below 3 or above 256, or the triangle
   limit is 0, return an empty `MeshletBuild`.
2. Make an empty map from mesh vertex to local index, and an open `Meshlet` of zeros.
3. Walk the index list three indices at a time, while three remain. For each triangle, count its new vertices: those
   the map does not hold and no earlier corner of the same triangle named.
4. If the open meshlet's vertex count plus the new ones passes the vertex limit, or its triangle count plus one passes
   the triangle limit: push the open meshlet onto the build's meshlets; open a new one whose vertex offset is the number
   of the build's vertices and whose triangle offset is the number of bytes in the build's triangles divided by 3, both
   counts 0; empty the map.
5. For each of the triangle's three vertices: if the map holds it, take its local index; otherwise its local index is
   the open meshlet's vertex count, which then goes up by one, and the vertex goes into the map and onto the build's
   vertices. Push the local index onto the build's triangles, as one byte.
6. Count the triangle in the open meshlet's triangle count.
7. After the walk, push the open meshlet if it holds a triangle, and return the build.

@rules
an empty build when `maxVertices` is below 3 or above 256, or `maxTriangles` is 0 | the header's return: a local index is one byte, so a meshlet of more than 256 vertices could not name them; a triangle can need three vertices, and with room for two the cut would close an empty meshlet, then put three vertices in a meshlet allowed two. The test "More than 256 vertices per meshlet cannot be expressed, and fewer than 3 cannot hold a triangle" asks for 300, 0 and 2 vertices, and for 0 triangles, and expects no meshlet each time; at 3 vertices it expects the strip of two [[quads]] as 4 meshlets. Allowing 300, and allowing 2, are each caught (renders/mutations.out).
the triangles are taken in the order given, three indices at a time; a last one or two indices that make no triangle are left out | the header: "The triangles keep their order, and each meshlet holds a run of consecutive triangles". Step 8's check maps the meshlets back and expects the index list exactly, in order: the test "Every input triangle is reproduced once, in order". Walking the triangles last first is caught (renders/mutations.out). No test gives a list whose length is not a multiple of 3: the leftover indices are checked only by reading it.
a triangle fits when the open meshlet's vertices plus its new ones stay within `maxVertices`, and its triangles plus one within `maxTriangles` | the header: the meshlet is closed "only when the next triangle does not fit". Either limit can be the one that closes a meshlet: the tests cut a strip of 20 triangles at 8 triangles (three meshlets expected, the first of 8 triangles and the last of 4) and a strip at 6 vertices with room for 124 triangles (at least two meshlets, none over 6 vertices). Ignoring the vertex limit, and closing one triangle late, are each caught (renders/mutations.out).
a vertex is new only when the map does not hold it and no earlier corner of the same triangle named it | the header: "a repeated index counted once". A degenerate triangle names one vertex twice; counted twice, it would close a meshlet early: the test "A vertex repeated in a triangle is counted once" holds 3 vertices at a limit of 5 and adds (3, 3, 4), which adds two, not three, and expects one meshlet of 5. Counting the repeat twice is caught (renders/mutations.out).
a triangle that does not fit closes the open meshlet into `meshlets`; the new one starts with `vertexOffset` at `vertices.size()` and `triangleOffset` at `triangles.size() / 3` | the new meshlet's vertices and triangles are the ones that come next. The header: `triangleOffset` counts triangles, and `triangles` holds three bytes a triangle; counted in bytes, it points three times too far: at another meshlet's triangles, and for the later meshlets past the end of the array. Counting it in bytes is caught, by tests of Steps 8 and 9 (the note below; renders/mutations.out).
the map is emptied for each new meshlet | the header's warning: "The map from mesh vertex to local index belongs to one meshlet". Each meshlet is drawn from its own list alone; a vertex the last one held is not in this one's. The test "A vertex on the boundary is copied into both meshlets" cuts four [[quads]] at 4 triangles and expects more than their 10 vertices stored: the two on the boundary are in both meshlets. Keeping the map is caught (renders/mutations.out).
a vertex the map holds keeps its local index; a new one takes the next, the open meshlet's `vertexCount`, which then counts it, and goes into the map and onto `vertices` | the header: "In a meshlet each mesh vertex is held once, and a new vertex gets the next local index". A local index is the vertex's place in its meshlet's own list: Step 8 reads it back as the meshlet's vertex at that place. The test "A shared vertex is stored once per meshlet" expects one [[quad]] as 4 local vertices, not 6. Never looking a vertex up, and numbering the local indices from 1, are each caught (renders/mutations.out).
each of the triangle's three local indices goes onto `triangles` as one byte, and the meshlet's `triangleCount` counts the triangle | the header: "Three local indices per triangle, one byte each". Step 8's check reads them back to the mesh's triangles; storing each corner's number (0, 1, 2) in place of its local index is caught (renders/mutations.out).
the last meshlet goes into `meshlets` when it holds a triangle | no triangle closes it; left out, a mesh within both limits gives no meshlet at all (the test "A mesh within both limits becomes one meshlet" expects one, of 4 triangles and 6 vertices). Leaving it out is caught (renders/mutations.out). An empty index list gives no meshlet: no test asks for one, so that is checked only by reading it.

@checks A `triangleOffset` counted in bytes passes every test of this step. Four tests of Steps 8 and 9 catch it, and three of them say why: their message asks whether `triangleOffset` is counted in triangles (`renders/keep_offset_bytes.txt` is that run's whole output).

@hint
A `std::unordered_map<uint32_t, uint32_t>` is the map: `find` to look a vertex up, `emplace` to record one, `clear` for a
new meshlet. Count a triangle's new vertices before changing anything. A new `Meshlet` can be made with its four fields
in braces, in the header's order: `vertexOffset`, `vertexCount`, `triangleOffset`, `triangleCount`. The byte is
`uint8_t(index)`.

@pseudo
if maxVertices < 3 or maxVertices > 256 or maxTriangles == 0:
    return an empty build
local = an empty map, mesh vertex -> local index
current = a Meshlet of zeros
for each whole triangle (indices t, t + 1, t + 2):
    fresh = how many of its three vertices are not held
            (held: in local, or named by an earlier corner of it)
    if current.vertexCount + fresh > maxVertices
       or current.triangleCount + 1 > maxTriangles:
        push current onto build.meshlets
        current = { vertexOffset = build.vertices.size(), 0,
                    triangleOffset = build.triangles.size() / 3, 0 }
        clear local
    for each of its three vertices v:
        if local holds v: index = local[v]
        else:
            index = current.vertexCount; current.vertexCount += 1
            local[v] = index; push v onto build.vertices
        push index, as one byte, onto build.triangles
    current.triangleCount += 1
if current.triangleCount > 0: push current onto build.meshlets
return build

@mine

@seen

## Step 8 · The check {think} `std::vector<std::string> ValidateMeshlets(const MeshletBuild& build, const std::vector<uint32_t>& indices, uint32_t vertexCount, uint32_t maxVertices, uint32_t maxTriangles);`

@job
`ValidateMeshlets` lists every way a build is wrong for the mesh it came from, one line of text a problem, and returns
the list: empty means the build is right. It is given the build, the mesh's index list, the mesh's number of vertices
(`vertexCount`), and the two limits the build was cut with. It must never read past one of the build's arrays, whatever
the build holds: a broken build is what it is for.

@idea
1. **Meshlet by meshlet, the cheap questions first.** Each meshlet is named by its place in the list, from 0: a cut can
   be thousands of meshlets, and the number is where to look. First: is it within the two limits it was cut with?
2. **Are its ranges inside the build's arrays?** Its vertex range against `vertices`, its triangle range against
   `triangles`, counted in triangles as Step 7 stores them. The sums are taken in 64 bits, where two 32-bit numbers
   cannot wrap round and look small. A meshlet with either range outside is reported and read no further: reading it
   would read past a vector, which can stop the program, and broken builds are what this check is for.
3. **Map its triangles back.** Each local index goes through the meshlet's own vertex list to a mesh vertex. On the
   way, a local index at or past the meshlet's vertex count is the mistake of a map kept from the last meshlet (Step
   7): it is reported, and a value no vertex has stands in its place, so the list keeps its length. A mesh vertex the
   mesh does not have is reported too. Every problem is collected, not only the first: a stale map gives many wrong
   indices at once, and all of them help.
4. **One comparison at the end.** Everything mapped back, one meshlet after another, must be the mesh's index list
   exactly. One comparison catches a triangle lost, added, [[moved]] or changed, which no check of one meshlet can see:
   the lengths first, then, if they agree, the first index that differs, and only that one.

@figure check

@plan
1. In `ValidateMeshlets`, start an empty list of lines, and an empty list of mesh vertices: the triangles given back.
2. For each meshlet, by its place in the build's meshlets from 0: if its vertex count passes the vertex limit, add the
   line that says so; if its triangle count passes the triangle limit, add that line.
3. Work out, in 64 bits, whether its vertex offset plus its vertex count passes the number of the build's vertices, and
   whether its triangle offset plus its triangle count, times 3, passes the number of bytes in the build's triangles.
   Add a line for each that does. If either does, go on to the next meshlet.
4. For each of its triangles, from 0, and each of the three corners, read the local index from the build's triangles.
   If it is not below the meshlet's vertex count, add the local index line, push `~0u` onto the triangles given back
   (every bit set, 4294967295: a number no vertex can have), and go on to the next corner.
5. Otherwise take the meshlet's vertex at that local index. If it is not below the mesh's vertex count (the parameter),
   add the line that says so. Push it onto the triangles given back either way.
6. After every meshlet: if the triangles given back and the index list differ in length, add the line with the two
   numbers of triangles; otherwise find the first place where they differ, if there is one, and add the line for that
   place only.
7. Return the lines.

@rules
every problem is collected, not only the first | a stale map gives many wrong indices at once; all of them help. The tests look for each expected text inside one of the lines returned, in any order, and the test "A meshlet whose ranges pass the build's arrays is reported, and not read" expects two lines from one broken build. Keeping only the first line is caught (renders/mutations.out).
every line names its meshlet by its place in `meshlets`, from 0, and a triangle by its number within its meshlet, from 0 | the header's messages ("meshlet 1, triangle 0: ..."). The test "A local index past its own meshlet's vertices is reported" breaks the first triangle of meshlet 1, the build's fifth; numbering the triangle within the whole build is caught (renders/mutations.out).
a meshlet over a limit: `meshlet N: V vertices, more than MAX`, and `meshlet N: T triangles, more than MAX`, V and T the meshlet's own `vertexCount` and `triangleCount` | the header's first check. The mesh shader declares `max_vertices` and `max_primitives`; `SetMeshOutputsEXT` must not ask for more (VUID-RuntimeSpirv-MeshEXT-07332 and VUID-RuntimeSpirv-MeshEXT-07333, in the Vulkan specification 1.4.357), and its output arrays are only that long ([Lesson 90](lesson:90), Step 12: glslang refused a write at index 25 of an array of 25). The test "A meshlet over its limit is reported" checks one meshlet of 10 vertices and 8 triangles against limits of 4 vertices, then 3 triangles: "meshlet 0: 10 vertices, more than 4", "meshlet 0: 8 triangles, more than 3". Leaving out either check is caught (renders/mutations.out). There the mesh also has 10 vertices and 8 triangles, so the test cannot tell the meshlet's count from the mesh's: that is checked only by reading it.
a vertex range past the array: `meshlet N: C vertices from O, past the build's S` when `vertexOffset + vertexCount` passes `vertices.size()` | the header's second check. The offsets come from the cut: a stale one points past the array. The test: "meshlet 1: 6 vertices from 10, past the build's 12"; comparing the offset alone, without the count, is caught (renders/mutations.out). Each sum is taken in 64 bits, where two 32-bit numbers cannot wrap round and look small; no test has offsets that large, so that part is checked only by reading it.
a triangle range past the array: `meshlet N: C triangles from O, past the build's S` when `(triangleOffset + triangleCount) * 3` passes `triangles.size()`, S counted in triangles, `triangles.size() / 3` | the header's second check. `triangleOffset` counts triangles, and `triangles` holds three bytes each: an offset in bytes where triangles are meant (Step 7) points past the array. The test: "meshlet 1: 4 triangles from 12, past the build's 8"; comparing triangles with bytes, without the 3, is caught (renders/mutations.out).
a meshlet with either range past its array is read no further | the header: "A meshlet out of range is not read any further". Reading it would read past a vector, which can stop the program; reported and skipped, it is one more problem, and its triangles missing from the list given back are another. The test expects that second line too, "the meshlets hold 4 triangles, the mesh 8": a check that read the meshlet anyway would give back all 8 (the test gives the arrays spare room, so such a read stays in memory the vector owns, and the test fails instead of crashing; it is still a read past the size, which C++ does not define). Reading it anyway is caught (renders/mutations.out).
a local index at or past its meshlet's `vertexCount`: `meshlet N, triangle T: local index I, past its C vertices` | the header's third check: the mistake of a map kept from the last meshlet, an index pointing at a slot this meshlet never filled. The test sets meshlet 1's first index to 60 and expects "meshlet 1, triangle 0: local index 60, past its 6 vertices", C being that meshlet's own count. Leaving out the check is caught (renders/mutations.out).
such an index still puts one entry into the list given back, a value no vertex has (`~0u`) | the list keeps its length, so the last check names the index that differs; left out, 23 indices would read as "the meshlets hold 7 triangles", a lost triangle, which it is not. No test tells the two apart: checked only by reading it (renders/mutations.out has the change that leaves it out, marked "(passes)").
a stored vertex at or past the parameter `vertexCount`, the mesh's, not the meshlet's field: `meshlet N: vertex V, past the mesh's C`; it still goes into the list given back | the header's fourth check: a vertex the mesh does not have is geometry drawn wrong. The test sets the first stored vertex to 99 and expects "meshlet 0: vertex 99, past the mesh's 10". Leaving out the check is caught (renders/mutations.out).
the list given back of another length than `indices`: `the meshlets hold X triangles, the mesh Y`, X and Y the two lengths divided by 3 | the header's last check: a cut that loses a triangle passes every other check. The test sets a meshlet's `triangleCount` to 7 and expects "the meshlets hold 7 triangles, the mesh 8". Leaving out the comparison of lengths is caught (renders/mutations.out).
the same length but different: `the meshlets do not give the mesh's triangles back: index K is A, not B`, at the first difference only | the header: "at the first difference". A cut that changes a triangle passes every other check; one triangle out of place can make many indices differ, and the first is where to look. The test swaps a triangle's first two local indices and looks for the text up to "index 0 is". Leaving out the comparison of indices is caught (renders/mutations.out).
a right build gives no line | the header: "Every way a build is wrong"; a right build has none. The tests "Every input triangle is reproduced once, in order" and "A vertex past the mesh, and triangles not given back, are reported" cut 25 [[quads]] at 16 vertices and 12 triangles, and four quads whole, and expect an empty list for both. Reporting the last index of a right build as different is caught (renders/mutations.out).

@checks

@hint
`std::to_string` turns a number into text; make `"meshlet " + std::to_string(i)` once per meshlet. Take the range sums
as `uint64_t(...)`, and `continue` to the next meshlet when either passes its array. The list given back is a
`std::vector<uint32_t>`: compare its size with `indices.size()` first, and look for the first index that differs only
when the sizes are equal.

@pseudo
(a message split over two lines is one line of text)
(m.vertexCount is the meshlet's field; vertexCount alone, the mesh's)
back = an empty list: the triangles, mapped back to mesh vertices
for each meshlet i, m = build.meshlets[i]:
    name = "meshlet " + i
    if m.vertexCount > maxVertices:
        add name + ": {m.vertexCount} vertices, more than {maxVertices}"
    if m.triangleCount > maxTriangles:
        add name + ": {m.triangleCount} triangles,
                   more than {maxTriangles}"
    vertsPast = m.vertexOffset + m.vertexCount
                > vertices.size()                         (64 bits)
    trisPast  = (m.triangleOffset + m.triangleCount) * 3
                > triangles.size()                        (64 bits)
    if vertsPast:
        add name + ": {m.vertexCount} vertices from {m.vertexOffset},
                   past the build's {vertices.size()}"
    if trisPast:
        add name + ": {m.triangleCount} triangles from
                   {m.triangleOffset}, past the build's
                   {triangles.size() / 3}"
    if vertsPast or trisPast: next meshlet
    for each triangle t of m (from 0), each corner k:
        index = triangles[(m.triangleOffset + t) * 3 + k]
        if index >= m.vertexCount:
            add name + ", triangle {t}: local index {index},
                       past its {m.vertexCount} vertices"
            push ~0u onto back; next corner
        vertex = vertices[m.vertexOffset + index]
        if vertex >= vertexCount (the mesh's):
            add name + ": vertex {vertex}, past the mesh's {vertexCount}"
        push vertex onto back
if back.size() != indices.size():
    add "the meshlets hold {back.size() / 3} triangles,
         the mesh {indices.size() / 3}"
else, at the first k where back[k] != indices[k], and only there:
    add "the meshlets do not give the mesh's triangles back:
         index {k} is {back[k]}, not {indices[k]}"
return the lines

@mine

@seen

## Step 9 · The cone {think} `NormalCone ComputeCone(const std::vector<std::array<float, 3>>& normals);   bool ConeCulled(const NormalCone& cone, const std::array<float, 3>& viewDir) noexcept;`

@job
`ComputeCone` takes one meshlet's triangle normals, each of length 1, and returns its `NormalCone`: an axis, and the
`cutoff` that `ConeCulled` compares with. `ConeCulled` says whether the meshlet faces entirely away along `viewDir`, a
direction pointing from the camera into the scene. A cone that cannot be tested gets a cutoff of 1, the most a dot of two
unit vectors can be: then only rounding can cull it (station 5).

@idea
Step 3 is this step, measured.

1. **No direction, no test.** Add the normals up. If there are none, there is nothing to test. If the sum is
   shorter than 1e-6, the normals cancel out, and then their dots with any [[view]] direction add up to next to nothing
   too (the sum of the dots is the dot of the sum): unless every one is 0, edge-on, one is below 0, a triangle facing
   the camera. Either way there is no axis to test against, and the meshlet is kept. The default `NormalCone` (axis
   (0, 0, 1), cutoff 1) is the answer as it is.
2. **The axis.** The sum over its length: the normals' mean direction, Step 3's axis, which culled the fixture's B and
   D and nothing else.
3. **The half-angle, by its cosine.** The normal farthest from the axis sets the cone's half-angle; its cosine is the
   smallest `dot(axis, n)`. The smallest starts at 1, not higher: a dot of two vectors of length 1 can round just past 1
   (a test gives the normal (0.130, 0.911, 0.391) twice, and its dot with the axis is 1.00000012), and a cosine past 1
   has no sine: the root of 1 minus its square is not a number, and a cutoff that is not a number never culls.
4. **The cutoff: the sine, but only under 90 degrees.** The meshlet faces entirely away when `dot(axis, view)` is
   greater than the sine of the half-angle, and that holds only while the half-angle is under 90 degrees, a cosine
   above 0 (Step 3 has the reason: the axis must be within 90 degrees minus the half-angle of the [[view]]). Past 90 the
   sine comes back down (sin 150 is 0.5: Step 3's E culled with 37 pixels facing the camera); no [[view]] can show that
   such a cone faces entirely away, so its cutoff is 1.
5. **Almost never, not never.** A dot of two unit vectors can round past 1, so a cutoff of 1 can still be passed.
   Measured with the answer's code (`renders/cone_round.cpp`, `renders/cone_round.out`): six normals (-0.235, -0.658,
   0.716) and one (0.112, 0.699, -0.707) make a cone of cutoff 1; seen along its own axis, `dot(axis, axis)` is
   1.00000012, and `ConeCulled` culls it, though the one triangle faces the camera. No test catches it: the tests look at a
   cone of cutoff 1 only along (0, 0, 1) and (0, 0, -1), and every cone of cutoff 1 they look at has the axis exactly
   (0, 0, 1), so the dot is exactly 1 or -1. The two test names that say "never culled" mean
   the directions those tests try. Measured with g++ 13.3 on x86-64, at `-O0`; another compiler (MSVC was not tried
   here) or other options may round these dots differently.
6. **The test, strictly.** `ConeCulled` compares `dot(axis, viewDir)` with the cutoff, strictly greater: a meshlet
   exactly edge-on is kept. Whenever the test cannot tell, it keeps the meshlet: culling is the saving, keeping is the
   requirement. A dot product and a comparison cannot fail, so it is `noexcept`, as the header declares it.

@figure cone

@plan
1. In `ComputeCone`, start from a default `NormalCone`. Add the normals up, and take the length of the sum with
   `std::sqrt()`.
2. If there are no normals, or the length is below 1e-6, return the default cone as it is.
3. Set the cone's axis to the sum divided by its length.
4. Start the smallest dot at 1; for each normal, keep the smaller of it and the dot product of the axis with the normal.
5. If the smallest dot is above 0, set the cutoff to the square root of 1 minus the smallest dot squared; otherwise set
   it to 1. Return the cone.
6. In `ConeCulled`, return whether the dot product of the cone's axis with the [[view]] direction is strictly greater than
   the cone's cutoff.

@rules
no normals, or a sum shorter than 1e-6: the default `NormalCone`, axis (0, 0, 1) and cutoff 1 | the header: "Normals that cancel out, leaving no axis, also get a cutoff of 1". The test "Normals that cancel out leave no axis, and are never culled" gives (0, 0, 1) and (0, 0, -1) and expects a cutoff of at least 1, and no cull; testing only for an empty list is caught (renders/mutations.out). No test gives an empty list: that case is checked only by reading it.
the axis is the sum of the normals over its length | the header: "The axis is the normalised sum of the normals". An axis longer than 1 scales every dot taken with it, and a scaled dot can pass even a cutoff of 1. Leaving the sum unnormalised is caught (renders/mutations.out).
`smallest`, the cosine of the half-angle, is the smallest `dot(axis, n)` over every normal, starting at 1 | the header: the smallest dot, "taken as no more than 1". The test "Identical normals give a zero-width cone, culled only from behind" expects the cone of the normal (0.130, 0.911, 0.391), twice, to have a cutoff under 0.001 and to be culled seen from straight behind; the test "A cone wider than a hemisphere is never culled" puts the farthest normal first, before six others. Starting from the largest float, and keeping the last dot rather than the smallest, are each caught (renders/mutations.out).
`smallest` above 0: the cutoff is the half-angle's sine, `sqrt(1 - smallest * smallest)` | the header: "If that cosine is positive, the cutoff is the half-angle's sine". Step 3: the cone test culled exactly B and D, the patches with no pixel facing the camera. Identical normals make a cone of no width: cutoff sin 0, which the test expects within 0.00001 of 0, culled from behind and kept from the front. Using the cosine as the cutoff is caught (renders/mutations.out).
`smallest` at 0 or below: the cutoff is 1 | the header's warning: "Past 90 degrees the sine comes back down". Step 3: E, culled with 37 pixels facing the camera by a sine of 0.5. The test "A cone wider than a hemisphere is never culled" gives six normals one way and two 150 degrees from them, and expects a cutoff of at least 1, and no cull from either side. Taking the sine whatever the angle is caught (renders/mutations.out).
`ConeCulled` is `dot(axis, viewDir)` strictly greater than the cutoff | the header: "Strictly greater: a meshlet exactly edge-on is kept". The test "A meshlet exactly edge-on is kept" makes the cone of the one normal (1, 0, 0), cutoff 0, and looks along (0, 0, 1): the dot is 0, and 0 is not greater than 0. Greater or equal is caught (renders/mutations.out).
the same comparison as the GPU's | the GPU test uploads your cones, the axis in xyz and the cutoff in w, and its shader decides with `dot(cone.xyz, vec3(0.0, 0.0, 1.0)) > cone.w`; it expects your `ConeCulled`'s answers for the fixture's sixteen meshlets. The dot taken with its sign turned is caught, by that test and two others (renders/mutations.out).

@checks

@hint
Three `float`s hold the sum; `std::sqrt` gives its length, and `std::min` keeps the smallest dot. Write the dot product
out, `a[0] * b[0] + a[1] * b[1] + a[2] * b[2]`: `ConeCulled` needs it too. A default-made `NormalCone` already has axis
(0, 0, 1) and cutoff 1, so the cases with no axis return it as it is.

@pseudo
ComputeCone(normals):
    cone = a default NormalCone          (axis (0, 0, 1), cutoff 1)
    sum = the normals added up; length = the length of sum
    if normals is empty or length < 1e-6: return cone
    cone.axis = sum / length
    smallest = 1
    for each normal n: smallest = min(smallest, dot(cone.axis, n))
    if smallest > 0: cone.cutoff = sqrt(1 - smallest * smallest)
    else:            cone.cutoff = 1
    return cone

ConeCulled(cone, viewDir):
    return dot(cone.axis, viewDir) > cone.cutoff        (strictly)

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 91)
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

The maintainer made 33 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 22 tests in each run: the 18 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 32 changes that breaks a rule the tests can see was caught
by at least one test. The one marked "(passes)" was not, and is not meant to be: a bad local index left out of the
triangles given back, which no test tells from a lost triangle (Step 8).

@box At work
Meshlet builders in use, such as the meshoptimizer library's, do more than walk the triangles in order: they choose each
next triangle to keep a meshlet's vertices shared and its normals close, so the cones stay narrow. The cone test then
usually runs in the task shader beside a frustum test and an occlusion test, each meshlet's bounds and cone uploaded
beside its vertex and triangle ranges.
@end

# Where this shows up next

- [Lesson 92](lesson:92) is when mesh shaders lose.
