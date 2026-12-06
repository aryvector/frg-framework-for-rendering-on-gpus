lesson: 132
title: Where the seams show
emoji: 🧵
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 131, about ten minutes. A colleague's filter lets the neighbours nearer the camera count for more
than the pixel itself. Before you open a hint, say what sign `depthJ - depthK` has for a neighbour nearer the camera.

@fixit 131a

# Before you start

@outcome
A low-poly sphere of flat triangles, shaded with smooth vertex normals, lit from the side, with a small sphere, 0.03
from it along the light, casting a real shadow. Traced shadows meet the **flat triangles**, while the shading pretends
the sphere is round; along the terminator the two disagree, and the shading shows the seams. The fix measured here is
**Hanika's shift**: move each shadow ray's origin towards the round [[surface]] the vertex normals describe, to just past
it, then offset it as in Lesson 129. Measured first, on the course's GPU, on 224 and on 3,968 triangles: three ways of
starting the shadow ray, and flat shading, and what each gets wrong. Then you write all of it: the app, Lesson 126's
with a mesh of its own and its buffers bound for the shader, and its shader, in two steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and
a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Round shading on flat triangles {background}

The shader you write here (Steps 8 and 9) reads, for each hit, its triangle from the mesh's own buffers: the primitive
index from the ray query, times three, into the index buffer, and the three vertices' positions and normals. The
barycentrics, `rayQueryGetIntersectionBarycentricsEXT`, blend them: the hit point on the flat triangle, and the
**smooth normal**, the vertex normals blended. Shading with the smooth normal makes 224 flat triangles look round.

What the shader shares with the app is fixed by the app's set (Step 7): the frame, the scene, and the mesh's three
buffers, the positions and normals as four floats a vertex and the indices as one unsigned integer each. That much is
the contract, so it is given here and in the README; the names are yours, the set, the bindings, the format and the
types are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) readonly buffer Positions { vec4 position[]; };
layout(set = 0, binding = 3, std430) readonly buffer Normals { vec4 normal[]; };
layout(set = 0, binding = 4, std430) readonly buffer Indices { uint index[]; };
```

An array with no size, `[]`, takes its length from the buffer bound to it. `std430` lays a `vec4` in 16 bytes, so
vertex `i`'s position is the 16 bytes at `16 i`.

The shadow ray cannot pretend. It is traced against the flat triangles, and near the terminator, where the light
grazes the sphere, a triangle can face just away from the light while the smooth normal at a point on it faces just
towards it. The pixel should be dimly lit; the shadow ray from it runs inside the mesh and meets the next triangle.

@figure terminator

## Step 2 · Hanika's shift {background}

Johannes Hanika, "Hacking the Shadow Terminator" (Ray Tracing Gems II, 2021, chapter 4), [[moves]] the shadow ray's origin
off the flat triangle towards the round [[surface]] the vertex normals describe. For each of the triangle's three vertices,
the point is lifted onto that vertex's tangent plane, the plane through the vertex at right angles to its normal, if it
lies below it; the three lifted points are blended by the barycentrics; and the result is offset as in Lesson 129.

@figure shift

The tangent planes lie just outside the round [[surface]], so the shifted point lands a little outside it, about as far
as the facet sagged inside. Measured with the shift's rule written in C++, on the CPU, at each triangle's centre of the
224-triangle sphere (`renders/measure132.cpp`, Step 3's program):

@terminal renders/make.out 4-7

A centre 0.9675 from the sphere's centre, 0.0325 inside it, [[moved]] to 1.0292, 0.0292 outside. The lift follows the sag,
so it is large on a coarse mesh and small on a fine one.

The measurements of Steps 3 and 4 run the reference app's shader with one switch added, `MODE`, which picks how the
shadow ray starts (`renders/shaders/seams.comp`). `MODE 2` is Hanika's shift: with it, the shader is the reference
app's `shader.comp`, and its frame is the reference app's, byte for byte. The other ways measured: `MODE 0`, Lesson 129's
offset origin alone; `MODE 1`, shading with the flat normal, so the terminator follows the triangles; `MODE 3`, a fixed
big offset of 0.05 along the smooth normal.

## Step 3 · Measured: three origins and flat shading, on 224 triangles {background}

The big sphere, 16 segments by 8 rings, 224 triangles; the small sphere, radius 0.22, 32 by 16, 960 triangles, 0.03
from it along the light and 0.0086 at the nearest; 128 by 128. To know which shadows are false, each frame is compared
with the same mesh shaded with the smooth normal but with its shadow asked of the exact small sphere, with no ray
against the triangles (`MODE 8`): a pixel in shadow here and lit there is a false shadow; a pixel dark there and lit
here is shadow lost (`renders/measure132.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-3

@terminal renders/make.out 8-25

@image 132-reference.png,132-offset.png Left: the reference, the shadow asked of the exact small sphere. Right: from the offset origin alone.

From the offset origin alone, 49 pixels the reference lights came out in shadow: the step at the bottom of the
terminator, and (62, 86), dimly lit in the reference, (26, 25, 23), came out (9, 8, 8), the ambient alone. Hanika's
shift left 1, but lost 24 pixels of the real shadow, a thin ring around its edge. The big offset did the same, 1 and 25.
Flat shading's numbers are its facets: the reference is shaded with the smooth normal, and flat shading changes which
pixels face the light at all. The big offset and the shift lost not quite the same pixels: Step 5 shows where.

@image 132-right.png,132-flat.png Left: Hanika's shift. Right: flat shading.

## Step 4 · Measured: the same, on 3,968 triangles {background}

@terminal renders/make.out 26-38

@image 132-big.png On 3,968 triangles, the big offset: the small sphere's shadow smaller.

On 64 segments by 32 rings, the triangles sag less. The offset origin alone still left 28 false shadow pixels. Hanika's
shift left none and lost 4: its lift shrank with the sag. The big offset lost 22, nearly as many as the 25 on the coarse
mesh: 0.05 is 0.05 however fine the mesh. The layer said nothing in any case.

## Step 5 · What the app does, and its mistakes {background}

Lesson 126's app, with: the mesh, both spheres in one geometry, positions and normals as `vec4` and indices as
`uint`; one bottom level, its positions 16 bytes apart; one instance; the positions, normals and indices also bound for
the shader at bindings 2 to 4. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`); the first three rows are the measurement's modes, written into the
reference app's shader:

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| the offset origin alone, `MODE 0` | stage 5, 5 of 6 | (62, 86) in shadow, (9, 8, 8) |
| flat shading, `MODE 1` | stage 5, 4 of 6 | (62, 86) in shadow; (83, 42) rgb(199, 187, 175) |
| a big offset of 0.05, `MODE 3` | stage 5, 5 of 6 | (84, 52), on the contact shadow's rim, lit: rgb(175, 165, 154) |
| no shadow ray | stage 5, 4 of 6 | (88, 55) and (84, 52) lit |
| the shift with `max` for `min`: every point pulled onto the planes | stage 5, 5 of 6 | (62, 86) in shadow, (9, 8, 8) |
| the barycentrics read as vertex 0's and vertex 1's weights | stage 5, 2 of 6 | (62, 86), (88, 55), (84, 52) and (83, 42) wrong |
| the image's rows not flipped, + q.y | stage 5, 1 of 6 | the spheres upside down |
| the small sphere left out | stage 5, 3 of 6 | (88, 55) and (84, 52) lit; (104, 52) the background |
| the positions 12 bytes apart in the build | stage 5, 3 of 6 | (62, 86), (83, 42) and (104, 52) wrong |
| the positions and normals bound the other way round | stage 5, 5 of 6 | (104, 52) rgb(200, 189, 177) |
| the mesh buffers without the storage buffer usage | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00331` |
| the flat normal not turned to the smooth normal's side | passes, 6 of 6 | |
| the pole triangles kept | passes, 6 of 6 | |

The big offset and the shift lost nearly as much of the real shadow on this mesh, 25 pixels and 24 (Step 3), but not
the same pixels. Frame against frame, they differ at 5 pixels of the contact shadow's rim (`renders/frames.py`,
`renders/frames.out`): (84, 51), (84, 52) and (84, 53) lit with the big offset, in shadow with the shift; (84, 56) and
(85, 59) the other way round. In Step 3's reference, the shadow asked of the exact small sphere, all five are in shadow
(`132-reference.png`, read at twice the coordinates, since the picture is drawn at twice the size, 256 by 256): the big offset loses the first three, the shift the last two. The check at (84, 52), "The
contact shadow keeps its rim", is the middle one of the three. It is not on a knife's edge: changes the size of a
rounding left the whole frame as it was, the light turned by 0.003 left the pixel in shadow, and so did a start 0.003
further out; 0.01 further out turned it lit. Worked out in the geometry (`renders/margin.py`, `renders/margin.out`, a
model of the mesh, the camera, the shift and the offset in double precision), its shadow ray passes 0.0056 inside the
small sphere's edge, measured sideways, and 0.008 along the flat normal: about 100,000 times the rounding of a float
near 1, 6e-8. Its neighbour (84, 51) has 0.0008, which is why the check is on (84, 52). Only Step 4's finer mesh shows how far apart the two ways really are.

For the big sphere, a unit sphere at the origin, a vertex's position and its normal are the same three numbers, so only
the small sphere shows which buffer is bound where. Two changes passed, each measured to change no pixel at all
(`renders/frames.out`): the flat normal not turned, because every triangle of this mesh is wound so that its cross
product points outward already, and the pole triangles kept, because they have no area and no ray met one.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson132/main.cpp` (new) | Lesson 126's app, the mesh and its buffers | 7 |
| `apps/lesson132/shader.comp` (new) | the hit read from the mesh and shaded; then the shadow ray | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 132`
(Linux: `./RunApps.sh 132`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 126 app, with its arrow and floor taken out: the mesh, two UV spheres generated into
three lists, the positions, the normals and the indices; those lists in three buffers that the build reads and the
shader reads too; one bottom level of the whole mesh as one geometry, and one [[instance]] of it in the top level; the set
with the three buffers at bindings 2 to 4. The rest is Lesson 126's: the 128 by 128 frame, the pipeline, the dispatch
and the frame written to `--out`, exit code 0, and anything that fails logged and ending the program with another code.
Until there is a shader, `RunApps` stops before it runs the app, so for now it only has to build. `main.cpp` includes
the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard
headers it uses, since an app has no `Pch.hpp`.

@idea
A UV sphere is a grid bent round: rows of vertices from pole to pole (the rings), columns around (the segments), and
two triangles in each cell of the grid. Its normals cost nothing, since a sphere's normal at a point is the direction
from its centre. The one subtlety is at the poles, where a whole row of the grid is one point: there one triangle of
each cell has two corners in the same place, and is left out. Both spheres go into the same three lists, the small
one's numbers after the big one's, so that one index buffer and one numbering of triangles serve the shader, which
reads a triangle by the number the query reports. The figure is the grid.

@figure grid

@rules
== From Lesson 126
Lesson 126's app, renamed: the log category `Lesson132`, the program `lesson132`, the title "Where the seams show"; the same device, acceleration-structure functions, properties, build barrier, frame and read-back, pipeline, groups and commands; without the arrow and the floor | the checks read this scene, the two spheres, and nothing else.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0 (Lesson 56, Step 8), so a pool left at its default family passes here: checked only by reading it.
== The mesh
a function `sphere(cx, cy, cz, radius, segments, rings)` that appends a sphere to the three lists: for `j` from 0 to `rings` and `i` from 0 to `segments`, both ends included, vertex (j, i) at the polar angle θ = π j / `rings` and the azimuth φ = 2π i / `segments`; its normal n = (sin θ cos φ, sin θ sin φ, cos θ), its position the centre plus the radius times n; each as four floats, the position's fourth 1 and the normal's 0 | the shader reads both as `vec4` (Step 1), and only their x, y and z, so the fourth floats are checked only by reading them. The column `i` = `segments` repeats `i` = 0, so each ring closes without wrapping round.
vertex (j, i) numbered `j` × (`segments` + 1) + `i`, after the vertices already in the lists | the indices count from the first vertex of all, and the small sphere's come after the big one's.
for each ring `j` below `rings` and segment `i` below `segments`: the triangle (j, i), (j + 1, i), (j, i + 1), unless `j` is 0; and (j, i + 1), (j + 1, i), (j + 1, i + 1), unless `j` is `rings` - 1 | at a pole a ring is one point, so those triangles have two corners in the same place and no area: nothing a ray could hit. Without them, 16 by 8 is 224 triangles. Kept, with the app's count changed to 256 + 1,024, all six passed and not one pixel changed (`renders/variants.out`, lines 388 to 397; `renders/frames.out`): no ray met one here, and only the count tells.
the big sphere, `sphere(0, 0, 0, 1, 16, 8)`; then the small one, radius 0.22, 32 by 16, at normalize(0.7, -0.6, 0.3) + 0.25 normalize(1, -0.25, 0.2); then a check that there are 224 + 960 triangles, ending the program if not | the small sphere is 0.03 from the big one along the light (Step 3), where its shadow falls on the check at (88, 55): left out, 3 of 6 (Step 5). A mistake in the loops shows in the count, before anything is drawn.
== The buffers and the build
three buffers, the positions, the normals and the indices, each as Lesson 126's vertex buffers with the storage buffer usage added | the build reads the positions and the indices, and the shader all three. Without the storage buffer usage, writing the set reported `VUID-VkWriteDescriptorSet-descriptorType-00331`, a storage buffer's buffer "must have been created with VK_BUFFER_USAGE_STORAGE_BUFFER_BIT set": stage 4 (lines 398 to 407).
one geometry: a `TriangleMeshDesc` of the positions with `vertexStride` 16, the vertex count, and the indices; every message of `ValidateTriangles` ends the program; one bottom level of it, with the mesh's number of triangles | 16 bytes: a `vec4` each. Built 12 bytes apart, the build read the wrong vertices: 3 of 6 (Step 5). One geometry, so one numbering: the shader reads its triangle at 3 × the primitive index of one index buffer (Step 8).
one [[instance]] of it through `MakeInstance`: the identity transform, custom index 0, mask 0xFF; the top level of that one | the shader reads the mesh's positions as the world's (Step 8): right only for the identity.
== The set
binding 0 the storage image and binding 1 the top level, as Lesson 126's; bindings 2, 3 and 4 the positions, the normals and the indices, as storage buffers; all five for the compute stage; the allocator three storage buffer descriptors a set more; each buffer written whole | Step 1's contract. Positions and normals bound the other way round, only the small sphere showed it, (104, 52) at (200, 189, 177): 5 of 6 (Step 5). For the big sphere, a unit sphere at the origin, a position and its normal are the same three numbers.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet. The app first runs at Step 8.

@hint
`std::sin`, `std::cos` and `std::sqrt` from `<cmath>`; `std::vector<float>::insert` with an initialiser list appends
four floats at once. `TriangleMeshDesc`, `ValidateTriangles` and `DescribeTriangles` (Lesson 114), as your Lesson 126
app's geometry function used them, but with one buffer of positions read at a stride of 16. `MakeInstance` and
`AsInstanceDesc` (Lesson 114); `DescriptorWriter::WriteBuffer` with `VK_WHOLE_SIZE` (Lesson 31). The trap: the vertex
count is the number of positions, the list's size over four, not its size.

@pseudo
from your Lesson 126 app: rename to Lesson132 / "lesson132",
    Arguments("lesson132", "Where the seams show")
    take out the arrow and the floor, and the two instances
positions, normals: lists of floats; indices: a list of uint32
sphere(cx, cy, cz, radius, segments, rings):
    base = the number of vertices so far (positions' size / 4)
    for j in 0 .. rings, i in 0 .. segments:
        theta = pi * j / rings; phi = 2 pi * i / segments
        n = (sin theta cos phi, sin theta sin phi, cos theta)
        positions += (cx + radius n.x, cy + radius n.y, cz + radius n.z, 1)
        normals += (n.x, n.y, n.z, 0)
    at(j, i) = base + j * (segments + 1) + i
    for j in 0 .. rings - 1, i in 0 .. segments - 1:
        if j is not 0: indices += at(j, i), at(j + 1, i), at(j, i + 1)
        if j is not rings - 1:
            indices += at(j, i + 1), at(j + 1, i), at(j + 1, i + 1)
sphere(0, 0, 0, 1, 16, 8)
c = normalize(0.7, -0.6, 0.3) + 0.25 * normalize(1, -0.25, 0.2)
sphere(c.x, c.y, c.z, 0.22, 32, 16)
if indices' size / 3 is not 224 + 960: Fail
usage = BUILD_INPUT_READ_ONLY | STORAGE_BUFFER (and device addresses)
pb, nb, ib = buffers of positions, normals, indices, with usage
mesh: vertexAddress pb, vertexCount positions' size / 4,
      vertexStride 16, indexAddress ib, indexCount indices' size
each ValidateTriangles(mesh) message: Fail
spheres = build(BOTTOM, {DescribeTriangles(mesh).geometry},
                {indices' size / 3})
one instance: identity, blas spheres; top level of it
set layout: 0 STORAGE_IMAGE, 1 ACCELERATION_STRUCTURE,
            2, 3, 4 STORAGE_BUFFER, all COMPUTE
allocator: + SetDescriptorsPerSet(STORAGE_BUFFER, 3)
set written: as Lesson 126, and WriteBuffer(2, pb), (3, nb), (4, ib),
             each 0, VK_WHOLE_SIZE, STORAGE_BUFFER
the rest as Lesson 126: pipeline, groups, commands, --out

@mine

@seen

## Step 8 · The hit, read from the mesh {think}

@job
`shader.comp`, new, beside `main.cpp`: one invocation a pixel of the 128 by 128 frame. It sends a ray from a camera
beside the spheres, looking at their centre; for the background, nothing hit, it writes the background's colour.
For a hit it reads the triangle from the mesh's buffers by the primitive index, blends its three vertices by the hit's
barycentrics into the hit point and the smooth normal, and shades with the smooth normal: a light from the side, and
a little ambient. There is no shadow yet: Step 9 adds the shadow ray. Its declarations are Step 1's contract.

@idea
A ray query reports where on its triangle a hit lies as two numbers, the barycentrics: the weights of the triangle's
second and third vertices, the first's being what the two leave of 1. Any value given at the vertices can then be
blended at the hit with the same three weights: the position, which gives the hit point, and the normals, which give a
normal that turns smoothly across the triangle instead of jumping at its edges. That smooth normal is what makes flat
triangles look round (Step 1). The camera here is new: not along -z, but placed beside the sphere and turned to look at
its centre, so it needs its own three directions, forward, right and up.

@figure terminator

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required | as Lesson 126's shader: below 460 the compiler does not know `rayQueryEXT` (Lesson 126, Step 8).
the file is `shader.comp`, beside `main.cpp` | stage 3 checks the methods of `shader.comp` (the spec says `methods compute`): "The shader finds where on the triangle it hit" looks for `OpRayQueryGetIntersectionBarycentricsKHR`, and "And which triangle" for `OpRayQueryGetIntersectionPrimitiveIndexKHR`. The app loads it by that name.
the group: 8 by 8; the declarations of Step 1 | the app counts 16 by 16 groups of it (Lesson 126, Step 7); Step 7's set has the five bindings of the contract.
the pixel: the global invocation [[id]]'s x and y; outside 128 by 128 it returns | 128 is a multiple of 8, so no invocation is outside here: checked only by reading it.
== The camera
the eye at (0, -3.6, 0.5); forward = the direction from the eye to the origin, normalised; right = forward crossed with (0, 0, 1), normalised; up = right crossed with forward | a camera beside the sphere, z up, looking at its centre: the checks read the spheres where it sees them.
the point q: (pixel + 0.5) / 128 times 2, less 1, in floats; the direction: forward + (q.x times right - q.y times up) times 0.57735027, normalised | the pixel's centre, a 60-degree field of [[view]] (tan 30 degrees), and -q.y because the image's rows run down while up runs up. With + q.y the spheres came out upside down: 1 of 6 (`renders/variants.out`, lines 320 to 387).
the query: `gl_RayFlagsOpaqueEXT` and no other flag, cull mask 0xFF, tmin 0.001, tmax 100.0 | the closest hit, as Lesson 126's camera.
nothing committed: the background, (0.12, 0.13, 0.16), alpha 1 | the check at (2, 2) expects rgb(31, 33, 41).
== The triangle
the committed primitive index; its three indices at 3 × that index, + 1 and + 2; their three positions and three normals, each's x, y and z | one geometry, one numbering (Step 7). Stage 3's second check reads the primitive index.
the committed barycentrics (b.x, b.y): the weights of vertices 1 and 2; vertex 0's weight w0 = 1 - b.x - b.y | stage 3's first check reads the barycentrics. Read as the weights of vertices 0 and 1, every point and normal was blended from the wrong corners: 2 of 6 (lines 265 to 319).
the hit point p = w0 times vertex 0's position + b.x times vertex 1's + b.y times vertex 2's | on the flat triangle, where the shadow ray leaves from (Step 9). The positions are the world's, since the [[instance]] is the identity (Step 7).
the smooth normal: the three normals blended by the same weights, normalised | a blend of unit vectors is shorter than 1 inside the triangle.
== The shading
the light's direction `L` = normalize(1, -0.25, 0.2), from the side; lit = the smooth normal's dot product with `L`, at least 0 | the terminator crosses the face the camera sees. With the flat normal instead, (83, 42) came out (199, 187, 175), 4 of 6 (Step 5).
the colour: the albedo (0.85, 0.8, 0.75) times lit, plus the ambient, 0.04 times the albedo; alpha 1 | the check at (83, 42) expects rgb(175, 164, 154), (104, 52) on the small sphere rgb(92, 86, 81), and (62, 86), just inside the terminator, rgb(26, 25, 23).
for now, no shadow ray | Step 9. Without it, (88, 55) and (84, 52), in the small sphere's shadow, are lit: 4 of 6 (What you see now).

@checks Stage 3's two checks start passing, and the picture's four that need no shadow. The two in the small sphere's shadow, "The small sphere's real shadow survives" and "The contact shadow keeps its rim", fail until Step 9.

@hint
`rayQueryGetIntersectionPrimitiveIndexEXT` returns an `int`, `rayQueryGetIntersectionBarycentricsEXT` a `vec2`, each
with `true` for the committed hit. A buffer's runtime array is read like any array, `index[3u * prim]`, and
`position[i].xyz` takes a `vec4`'s first three. GLSL's `cross`, `normalize` and `dot`. Declare the light's direction once,
before `main`: Step 9 uses it again.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the five declarations of Step 1
L = normalize((1.0, -0.25, 0.2))

main:
    px = the global invocation id's x and y
    if px is outside 128 x 128: return
    q = (vec2(px) + 0.5) / 128.0 * 2.0 - 1.0
    eye = (0, -3.6, 0.5); fwd = normalize(-eye)
    right = normalize(cross(fwd, (0, 0, 1))); up = cross(right, fwd)
    dir = normalize(fwd + (q.x * right - q.y * up) * 0.57735027)
    bg = (0.12, 0.13, 0.16); albedo = (0.85, 0.8, 0.75)
    ambient = 0.04 * albedo
    query: rayQueryInitialize(scene, Opaque, 0xFF, eye, 0.001, dir, 100.0)
    while Proceed: nothing
    if the committed type is not a triangle:
        imageStore(frame, px, (bg, 1)); return
    prim = the committed primitive index; b = the committed barycentrics
    w0 = 1 - b.x - b.y
    i0, i1, i2 = index[3 prim], index[3 prim + 1], index[3 prim + 2]
    A, B, C = position[i0, i1, i2].xyz; nA, nB, nC = normal[...].xyz
    p = w0 A + b.x B + b.y C
    ns = normalize(w0 nA + b.x nB + b.y nC)
    lit = max(dot(ns, L), 0.0)
    imageStore(frame, px, (albedo * lit + ambient, 1))

@mine

@seen

## Step 9 · The shadow ray, from Hanika's shift {think}

@job
`shader.comp` again: where the smooth normal faces the light, the pixel asks whether anything is between its point and
the light, and is drawn with the ambient alone if so. The shadow ray is traced against the flat triangles, so it starts
from Hanika's shift of the hit point, lifted towards the round [[surface]] the normals describe, then offset off the
flat triangle by your Lesson 130 port of `OffsetRayOrigin`. The shadow ray is this step's technique, and the checks at
(88, 55) and (84, 52), in the small sphere's shadow, fail without it; the shift is the other, and (62, 86), just inside
the terminator, is the check that fails without it.

@idea
A shadow ray is a yes-or-no question, so it ends at its first hit. Where it starts is the whole lesson. From the flat
triangle, offset off it, the ray is right for the triangle but wrong for the round [[surface]] the shading pretends:
near the terminator it runs inside the mesh and meets the next facet (Step 1). Hanika's shift [[moves]] the start to where
the round [[surface]] would be, by asking each vertex's tangent plane: a point below a vertex's plane is lifted onto it,
a point above is left; the three answers are blended by the same barycentrics as everything else (Step 2). The offset
still needs a direction off the triangle the point is on, and that is the flat normal's, not the smooth one's. The
figure is the lift for one vertex.

@figure shift

@rules
only where lit is above 0 | a point that faces away from the light is lit by the ambient alone whatever is in the way: no ray is needed.
the flat normal: the cross product of B - A and C - A, normalised, turned to the smooth normal's side if it points away | the offset [[moves]] the origin off the triangle the point is on, so that the ray does not meet it again; that triangle's own normal says which way is off it. Here every triangle is wound so that the cross product already points outward: not turned, all six passed and not one pixel changed (lines 255 to 264); drawn magenta wherever it would have turned, not one pixel was (`renders/frames.out`). So it is checked only by reading it: a mesh wound the other way needs it.
Hanika's shift: for each vertex V of A, B and C with its normal nV, t = p - V; where the dot product of t and nV is below 0, t less that dot product times nV; then the shifted point w0 (A + tA) + b.x (B + tB) + b.y (C + tC) | Step 2: a point under a vertex's tangent plane is lifted onto it, one above it is left. From the offset origin alone, without the shift, (62, 86) came out (9, 8, 8), in false shadow: 5 of 6 (Step 5). With `max` for `min`, a point above a vertex's plane was pulled down onto it too, and (62, 86) came out in false shadow again: 5 of 6 (lines 234 to 254).
the origin: `OffsetRayOrigin` of the shifted point along the flat normal, your Lesson 130 port (Lesson 130, Step 9) | Lesson 129's offset, in GLSL: the same constants and the same rule as the engine's.
the shadow ray: from that origin toward `L`, `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, tmin 0, tmax 100; any committed triangle sets lit to 0 | the offset has already [[moved]] the origin off the [[surface]], so tmin can be 0 (Lesson 129, Step 8). The light is directional, so the ray runs past everything. Without the ray, (88, 55) and (84, 52) came out lit: 4 of 6 (Step 5).
the colour, as Step 8's, with that lit | in shadow, the ambient alone: rgb(9, 8, 8) at (88, 55).
not a big offset along the smooth normal | Step 4: on 3,968 triangles 0.05 lost 22 pixels of the real shadow, the shift 4. On this mesh it differs from the shift at 5 pixels of the contact shadow's rim, and the check at (84, 52) reads one: 5 of 6, the pixel lit (Step 5).

@checks

@hint
GLSL's `cross`, `dot` and `min`; your Lesson 130 shader's `OffsetRayOrigin` copies over as it is. A second
`rayQueryEXT` variable, started from the new origin, is the shadow ray; a small function that traces it and returns
whether it committed a triangle keeps `main` short. The trap: the shift's three vectors each start from their own
vertex, `p - A`, `p - B`, `p - C`, and the lifted points are the vertex plus its vector.

@pseudo
OffsetRayOrigin(p, n): your Lesson 130 port, before main
Blocked(o, d): rayQueryInitialize(scene, Opaque | TerminateOnFirstHit,
                                  0xFF, o, 0.0, d, 100.0)
               while Proceed: nothing
               return the committed type is a triangle

in main, after lit, before the imageStore:
    if lit > 0:
        ng = normalize(cross(B - A, C - A)); if dot(ng, ns) < 0: ng = -ng
        tA = p - A; tB = p - B; tC = p - C
        tA -= min(dot(tA, nA), 0) * nA; the same for tB, nB and tC, nC
        o = OffsetRayOrigin(w0 (A + tA) + b.x (B + tB) + b.y (C + tC), ng)
        if Blocked(o, L): lit = 0

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 132           # Linux: ./RunApps.sh 132
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's changes (the shader [[moved]] out of the folder for you to write, without the measurement's modes; the sixth check, at (84, 52); and three of the spec's hints reworded), so it has not been repeated on Windows.

@box At work
Every ray-traced renderer with smooth-shaded meshes meets the shadow terminator. The usual answers are the ones
measured here: a finer mesh where it shows, an origin [[moved]] towards the shaded [[surface]], and a check, at the mesh
resolutions the scene really uses, of what each costs in real contact shadows.
@end

# Where this shows up next

- [Lesson 133](lesson:133) is the performance of tracing.
