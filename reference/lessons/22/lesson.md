lesson: 22
title: Primitive assembly and topology
emoji: 🔺
kind: Engine
time: about two hours: fifteen minutes of warm-up, half an hour of reading and pictures, then six steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 21, about fifteen minutes. Before you change anything, list what the colleague's key mixes and
what the four materials differ in.

@fixit 21a

# Before you start

@outcome
How a draw's vertices become points, lines and triangles. How many each topology makes, which vertices each one has and
in what order, and which vertex gives it its `flat` outputs. How primitive restart cuts one indexed draw into several
strips. Seven small functions write the specification's rules out so they can be tested, and one more rule goes into
Lesson 21's `Validate`.

**Time:** about two hours. Fifteen minutes of warm-up, half an hour of reading and pictures, then six steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · From vertices to primitives {background}

**What it is for.** A draw hands the GPU a list of vertices. The *vertex shader* (Lesson 03, Step 1) runs for each
vertex and writes its position; it knows nothing of triangles. The *rasteriser* (Lesson 03, Step 4) finds the pixels a
whole triangle covers. Something between the two has to say which vertices make which triangle.

**Where it sits.**

| Stage | What it does | Taught in |
|---|---|---|
| vertex shader | one vertex in, one position out | Lesson 03 |
| {{primitive assembly|primitive-assembly|primitive assembly|The fixed step that cuts the stream of vertices into primitives (points, lines, triangles, patches) by the pipeline's topology, before they are clipped and rasterised.}} | cuts the stream of vertices into primitives | this lesson |
| rasteriser | the pixels each primitive covers | Lesson 03; its exact rules, Lesson 25 |
| fragment shader | one pixel's colour | Lesson 02 |

A *primitive* is one point, one line or one triangle (and, in Step 5, a patch). The rule that cuts the stream is the
*topology*. It is one of the fixed choices a *pipeline* holds, the Vulkan object that carries every fixed choice of a
draw (Lesson 21, Step 1); `SetTopology` stores it there (Lesson 21, Step 16).

**One unit, by numbers.** The same five vertices, under three topologies (each panel places them so that its
triangles show):

@figure topologies

Which vertices go into which primitive is not the driver's choice. The Vulkan specification gives an equation for every
topology, in its Drawing chapter ("Primitive Topologies"). This lesson writes those equations out as functions, so a
program can ask them and a test can check a GPU against them.

@details Deeper: which comes first, shading or assembly
The specification describes assembly first (Vulkan-Docs 1.4.357: "Once primitives are assembled, they proceed to the
vertex shading stage of the pipeline"). A GPU may shade the vertices first and assemble them after, and either order
draws the same primitives. A vertex that an index buffer repeats may be shaded once and the result reused. Whether a
vertex left over at the end (Step 2) is shaded at all "is implementation-dependent", in the same chapter's words.
@end

## Step 2 · Lists, strips and fans {background}

Three ways to cut, one at a time.

A **list** uses each vertex in one primitive only. A triangle list of 6 vertices is triangles 0 1 2 and 3 4 5.

A **strip** makes each new vertex a triangle with the two before it. Vertices 0 1 2 3 are triangles 0 1 2 and 1 2 3
(Step 3 turns the second round).

A **fan** shares its first vertex with every triangle. Vertices 0 1 2 3 are triangles 1 2 0 and 2 3 0: the
specification lists the shared vertex last.

The specification's table, with i the primitive's number from 0 and n the draw's vertex count:

| Topology | Vertices of primitive i | Primitives from n vertices |
|---|---|---|
| point list | i | n |
| line list | 2i, 2i + 1 | n / 2 |
| line strip | i, i + 1 | n - 1 |
| triangle list | 3i, 3i + 1, 3i + 2 | n / 3 |
| triangle strip | i, i + 1 + i % 2, i + 2 - i % 2 | n - 2 |
| triangle fan | i + 1, i + 2, 0 | n - 2 |

`i % 2` is the remainder of i divided by 2: 0 for an even triangle, 1 for an odd one. That is how the strip's row
covers both kinds with one formula (Step 3 says why the odd ones differ).

Every division rounds down: a triangle list of 8 vertices is 2 triangles. Sharing is what a strip is for: 100
triangles take 102 vertices as a strip and 300 as a list.

## Step 3 · A strip turns every second triangle round {background}

Look at the strip's row again: triangle 1 is vertices 1, 3, 2, not 1, 2, 3. The reason is the *winding*: the order a
triangle's corners come in on the screen, clockwise or counter-clockwise (Lesson 08, Step 4). The pipeline says which
winding is the front, and with back faces culled the others are not drawn (`SetFrontFace` and `SetCullMode`, Lesson 21,
Step 17).

Two neighbouring triangles wind the same way only when they walk their shared edge in opposite directions. Taken in
plain order, triangle 1 (1, 2, 3) walks the edge from 1 to 2 as triangle 0 (0, 1, 2) does, so it winds the other way:

@figure winding

So Vulkan swaps the last two vertices of every odd triangle, and the whole strip winds one way. Here it is on the
course's GPU, lavapipe from Mesa on Windows 11: Vulkan run on the CPU (it names itself `llvmpipe (LLVM 21.1.7, 256
bits)`; Lesson 06, Step 1). Back faces are culled. Each letter is one pixel of a 16 by 16 picture, and `.` is nothing.
Each triangle is filled in one colour, its first vertex's (Step 4 says why): red for triangle 0, green for triangle 1.
First the strip, then the same two triangles as a list in plain order:

@terminal renders/make.out 1-39

The list loses its second triangle: the bug a strip is built to avoid. (The measuring program is the course authors'
own, built against a finished framework; it is not one of your files. Every picture here is lavapipe's: no
hardware GPU was run.)

## Step 4 · The provoking vertex {background}

A vertex shader output marked `flat` is not blended across the primitive: every pixel gets one vertex's value (Lesson
03, Step 5). That vertex is the
{{provoking vertex|provoking-vertex|provoking vertex|The one vertex of a primitive whose flat outputs every fragment of the primitive takes. Vulkan's rule is the first vertex of the point, line or triangle drawn; VK_EXT_provoking_vertex adds the last.}}.
Vulkan's rule: the first vertex of the point, line or triangle, as Step 2's table lists it. For a strip that is vertex
i of triangle i; for a fan, vertex i + 1.

A fan of five vertices on the course's GPU, the centre red, then green, blue, white and yellow round the corners, drawn
with a flat colour:

@terminal renders/make.out 40-57

Three triangles: the top in green, vertex 1's colour; the right in blue, vertex 2's; the bottom in white, vertex 3's.
Vertex 0, red, is in every triangle and provokes none. The left stays empty: five vertices make three triangles.

OpenGL's rule, by default, is the last vertex. The *extension* `VK_EXT_provoking_vertex` (an optional piece of Vulkan,
asked for by name: Lesson 05, Step 3) adds that rule, so content made for OpenGL keeps its flat colours. The course's
GPU offers it:

@terminal renders/make.out 58-59

FRG does not enable it, so every GPU test here uses the first rule. `ProvokingVertexOf` (Step 11) answers for both.

## Step 5 · Adjacency and patches {background}

Four topologies carry each primitive's **neighbours** too. A line with adjacency has 4 vertices, a triangle with
adjacency 6. The primitive drawn is the line's second and third, or the triangle's first, third and fifth:

@figure adjacency

The neighbours are only for a *geometry shader*, an optional stage that can run between the vertex and fragment shaders
(Lesson 08, Step 3's Deeper box met it; the course does not write one). It can use them to find an outline.

| Topology | Vertices of primitive i | Primitives from n vertices |
|---|---|---|
| line list with adjacency | 4i, 4i + 1, 4i + 2, 4i + 3 | n / 4 |
| line strip with adjacency | i, i + 1, i + 2, i + 3 | n - 3 |
| triangle list with adjacency | 6i, ..., 6i + 5 | n / 6 |
| triangle strip with adjacency | six cases (Step 10) | (n - 4) / 2 |
| patch list of m control points (m vertices) | mi, ..., mi + m - 1 | n / m |

A line strip with adjacency is a line strip with one extra neighbour at each end, so it makes n - 3 lines. A triangle
strip with adjacency spends 6 vertices on its first triangle and 2 on each after it.

A **patch list** cuts the vertices into patches of the size the pipeline gives (`SetPatchControlPoints`, Lesson 21,
Step 14), for the tessellation stages, which turn each patch into new points, lines or triangles. The specification
(Vulkan-Docs 1.4.357) says patch lists "are never passed to vertex post-processing, and as such no provoking vertex is
defined for patch primitives". Vertex post-processing is the fixed steps after the vertex stages, such as clipping and
the viewport (Lesson 24).

@details Deeper: what a device needs for these five
Each needs a *feature* (Step 6 says what that is). The four topologies with adjacency need `geometryShader` (`VUID-VkPipelineInputAssemblyStateCreateInfo-topology-00429`; a VUID
is the specification's name for one rule: Lesson 03, Step 6), and the patch list `tessellationShader`
(`...-topology-00430`).
@end

## Step 6 · Primitive restart {background}

An *indexed draw* reads its vertices through a list of numbers, the indices, kept in an index buffer (Lesson 21, Step 26
binds one). Index 7 means "vertex 7". With primitive restart on (`SetPrimitiveRestart`, Lesson 21, Step 16), one index
value names no vertex: it ends the strip, and the next index starts a new one. So one draw can hold many strips:

@figure restart

The value is the largest the index type can hold: 0xFFFF for 16-bit indices, 0xFFFFFFFF for 32-bit, 0xFF for 8-bit.
On the course's GPU, those nine indices as one strip draw with restart on:

@terminal renders/make.out 60-77

Two strips, and the gap between them empty: no triangle joined vertex 3 to vertex 4. (The colours only tell the
triangles apart.)

Restart is free for strips and fans only. For lists Vulkan needs a *feature*, an optional ability of a GPU turned on
when the device is created (Lesson 06, Step 6): `primitiveTopologyListRestart`, and for patch lists
`primitiveTopologyPatchListRestart`. FRG never enables either. Nothing is required to catch the mistake (the box
below), so Step 13 makes `Validate` refuse it, before anything is created.

@details Deeper: a triangle list with restart on, created anyway
The rules are `VUID-VkPipelineInputAssemblyStateCreateInfo-topology-06252` and `-06253`. Lesson 21, Step 4 showed the
two messengers that hear the validation layer (the layer is Lesson 10, Step 5; a messenger, Lesson 10, Step 9). The
tests' own answers `VK_TRUE`, and the layer then stops the call. FRG's own answers `VK_FALSE`, and the call goes on.
The measuring program printed what the answer's `Validate` says (Step 13). Then it called `vkCreateGraphicsPipelines`
itself, without `Build`. First it used both messengers, where the tests' `VK_TRUE` stops the call, then FRG's alone
(layer 1.4.357, as Step 3's first lines say):

@terminal renders/make.out 78-89

With the tests' messenger: `VK_ERROR_VALIDATION_FAILED`, and no pipeline. With FRG's own: the layer reported the rule,
and lavapipe made the pipeline. What a draw with it would do was not measured. With the layer off, as in a release
build, nothing checks the rule at all.
@end

# Part 2 · Where the code goes

## Step 7 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Rasterizer/PrimitiveAssembly.cpp` (new) | the seven functions of `PrimitiveAssembly.hpp`, inside `namespace FRG::Rasterizer` | 8 to 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | one more rule in `Validate` | 13 |

Read `frg/include/Rasterizer/PrimitiveAssembly.hpp` first: each function's comment says what it returns.

The examples from here on use the tests' short names for the topologies:

| Short name | Topology |
|---|---|
| `kPoints`, `kLines`, `kLineStrip` | `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`, `..._LINE_LIST`, `..._LINE_STRIP` |
| `kTriangles`, `kStrip`, `kFan` | `..._TRIANGLE_LIST`, `..._TRIANGLE_STRIP`, `..._TRIANGLE_FAN` |
| `kLinesAdj`, `kLineStripAdj` | `..._LINE_LIST_WITH_ADJACENCY`, `..._LINE_STRIP_WITH_ADJACENCY` |
| `kTrianglesAdj`, `kStripAdj` | `..._TRIANGLE_LIST_WITH_ADJACENCY`, `..._TRIANGLE_STRIP_WITH_ADJACENCY` |
| `kPatches` | `..._PATCH_LIST` |

Run `TestEngine.bat 22` before writing anything. Nineteen tests wait for the seven new functions:

@terminal sim/step-0.txt 4-9

One fails rather than waits. `Validate` is yours already, from Lesson 21, so its test can run, and it finds the new
rule missing:

@terminal sim/step-0.txt 38-40

@terminal sim/step-0.txt 57-71

# Part 3 · Build it

## Step 8 · Counting primitives {think sim=8} `uint32_t VerticesPerPrimitive(VkPrimitiveTopology topology, uint32_t patchControlPoints = 0u) noexcept;   uint32_t PrimitiveCount(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t patchControlPoints = 0u) noexcept;`

`VerticesPerPrimitive` says how many vertices one primitive of a topology has. `PrimitiveCount` says how many whole
primitives a draw makes. Every later function of this lesson leans on the second.

```
uint32_t perLine = VerticesPerPrimitive(kLineStrip);      // 2: a line, however much it shares
uint32_t perPatch = VerticesPerPrimitive(kPatches, 4u);   // 4: the pipeline's patch size
uint32_t triangles = PrimitiveCount(kTriangles, 7u);      // 2: the seventh vertex makes nothing
uint32_t inStrip = PrimitiveCount(kStrip, 5u);            // 3: 5 - 2
uint32_t tooFew = PrimitiveCount(kStrip, 1u);             // 0: too few for one triangle
```

One new thing: an unsigned number cannot go below 0. It wraps round to its largest values instead:

```
uint32_t one = 1u;
uint32_t wrapped = one - 2u;     // 4294967295, not -1
```

**The contract.** `VerticesPerPrimitive` gives the vertices of one primitive by Steps 2 and 5, the patch size for a
patch list, and 0 for a topology it does not know. `PrimitiveCount` gives the tables' count, never below 0, and 0 for
a patch list of 0 control points.

Further cases:

| The call | The answer | Why |
|---|---|---|
| `VerticesPerPrimitive(kFan)` | 3 | a triangle |
| `VerticesPerPrimitive(kLinesAdj)` | 4 | a line and its two neighbours |
| `VerticesPerPrimitive(kStripAdj)` | 6 | a triangle and its three neighbours |
| `VerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_MAX_ENUM)` | 0 | not a topology |
| `PrimitiveCount(kLineStrip, 0u)` | 0 | not 4294967295 |
| `PrimitiveCount(kLinesAdj, 9u)` | 2 | 9 / 4 rounds down |
| `PrimitiveCount(kLineStripAdj, 2u)` | 0 | fewer than 3 |
| `PrimitiveCount(kStripAdj, 10u)` | 3 | (10 - 4) / 2 |
| `PrimitiveCount(kStripAdj, 5u)` | 0 | (5 - 4) / 2 rounds down |
| `PrimitiveCount(kPatches, 10u, 3u)` | 3 | 10 / 3 rounds down |
| `PrimitiveCount(kPatches, 10u, 0u)` | 0 | nothing to divide by |

@byhand
Q: A version whose strip case is n - 2 with nothing before it. What is `tooFew` in the trace?
A: 4294967295: four billion triangles from one vertex.
Q: A version that rounds a triangle list up. What is `triangles`?
A: 3, where it should be 2: a third triangle with one real vertex.
Q: A version that forgets to halve for a strip with adjacency. What is `PrimitiveCount(kStripAdj, 10u)`?
A: 6, where it should be 3.
Q: `PrimitiveCount(kStripAdj, 3u)`, with your compare, and with a version that halves but does not compare first?
A: 0 with the compare. Without it, 3 - 4 wraps to 4294967295, and halved that is 2147483647. No test asks for fewer than 4 vertices here (measured: that version passes all 20), so only reading your code catches it.

**Also required.** `PrimitiveCount` also answers 0 for a topology it does not know. No test asks it (measured: an
answer of n passes all 20), so that is checked only by reading it. The definitions do not repeat `= 0u` (Lesson 01,
Step 4).

@details Need a reminder? Case labels that share a statement
Several `case` labels in a row lead to the same statement: `case 'a': case 'e': case 'o': return true;`. `default:`
catches every value no `case` names.
@end

@details Deeper: why a default here, when Lesson 21's switch had none
Lesson 21, Step 8's `switch` over FRG's own `ShaderStage` had no `default`, so that the compiler can name any stage
left out, with warning C4062 turned on. `TestEngine.bat`'s `/W3` leaves that warning off (Lesson 21, Step 8).
`VkPrimitiveTopology` is Vulkan's: it also holds `VK_PRIMITIVE_TOPOLOGY_MAX_ENUM`, which is no topology, and a newer
header can add topologies. A `switch` over it with every topology and no `default` makes MSVC 19.51, with C4062 on
(`/w14062`), say `enumerator 'VK_PRIMITIVE_TOPOLOGY_MAX_ENUM' in switch of enum 'VkPrimitiveTopology' is not handled`
(`renders/switch.out`; at `/W3` and `/W4` it says nothing). A value that is no topology still needs an answer, so here
the `default` is the answer for "not a topology I know".
@end

@nudge
Step 2's table and Step 5's: which column gives `PrimitiveCount`'s answer? And where in them do you count
`VerticesPerPrimitive`'s?

@nudge
Which counts subtract? What must each ask before it subtracts?

@nudge
A patch list divides by a number the caller gives. Which value of it can you not divide by?

@mine

@seen Four: every count, the edges included.

## Step 9 · Each primitive's vertices: lists, strips, fans {think sim=9} `std::vector<uint32_t> PrimitiveVertices(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index, uint32_t patchControlPoints = 0u);`

`PrimitiveVertices` lists the vertices of primitive `index`, in the order the specification lists them. A vertex is a
position in the draw: 0 is the first vertex the draw reads, whichever kind of draw it is.

```
std::vector<uint32_t> t1 = PrimitiveVertices(kTriangles, 7u, 1u);     // {3, 4, 5}
std::vector<uint32_t> s1 = PrimitiveVertices(kStrip, 5u, 1u);         // {1, 3, 2}: odd, so turned round
std::vector<uint32_t> f0 = PrimitiveVertices(kFan, 5u, 0u);           // {1, 2, 0}: the shared vertex last
std::vector<uint32_t> none = PrimitiveVertices(kTriangles, 7u, 2u);   // {}: 7 vertices make only 2 triangles
```

**The contract.** The vertices of primitive `index` as Step 2's table and Step 5's patch row list them; empty when
`index` is not below `PrimitiveCount`.

Further cases:

| The call | The answer |
|---|---|
| `PrimitiveVertices(kPoints, 5u, 3u)` | `{3}` |
| `PrimitiveVertices(kLines, 6u, 2u)` | `{4, 5}` |
| `PrimitiveVertices(kLineStrip, 5u, 1u)` | `{1, 2}` |
| `PrimitiveVertices(kStrip, 5u, 0u)`, then index 2 | `{0, 1, 2}`, then `{2, 3, 4}` |
| `PrimitiveVertices(kFan, 5u, 2u)` | `{3, 4, 0}` |
| `PrimitiveVertices(kPatches, 9u, 1u, 3u)` | `{3, 4, 5}`: patches of 3 |

@byhand
Q: A version that never asks whether the primitive exists. What is `none`?
A: `{6, 7, 8}`: vertices 7 and 8 are not in a draw of 7.
Q: A version that takes every strip triangle in plain order. What is `s1`, and what does Step 3's picture do with it?
A: `{1, 2, 3}`: it winds the other way, so with back faces culled it disappears.
Q: A version that lists the fan's shared vertex first. What is `f0`?
A: `{0, 1, 2}`: the same triangle, wound the same way, but not in the specification's order. Whatever reads the list, a geometry shader or a test, sees vertex 0 first.
Q: A version whose patch starts at its index, not its index times the patch size. Patch 1 of 9 vertices in patches of 3?
A: `{1, 2, 3}`, where it should be `{3, 4, 5}`: patches would overlap.
Q: `PrimitiveVertices(kStrip, 5u, 3u)`?
A: `{}`: a strip of 5 vertices has triangles 0, 1 and 2 only.

**Also required.** Keep the arithmetic unsigned (`2u * i`), as the parameters are.

@details Need a reminder? Returning a braced list
A function that returns a `std::vector<uint32_t>` can `return {7u, 8u};`: the vector is built from the braces.
`return {};` gives an empty one.
@end

@nudge
Step 8 already knows how many primitives the draw makes. What does an `index` not below that number mean?

@nudge
Each topology is one row of Step 2's table. Which row needs more than a fixed list of numbers?

@mine

@seen Seven: lists, strips and fans. One more test now fails rather than waits (your run ends "2 failed": the other is
still Validate's rule, for Step 13). `PrimitiveVertices` exists, and gives nothing for the four topologies with
adjacency. Step 10 fills them in:

@terminal sim/step-9.txt 13-17

## Step 10 · Each primitive's vertices: adjacency {think sim=10} `case VK_PRIMITIVE_TOPOLOGY_..._WITH_ADJACENCY: four more cases in PrimitiveVertices`

Four more cases in Step 9's `PrimitiveVertices`: the primitive drawn and its neighbours, in the order a geometry shader
receives them (Step 5).

```
std::vector<uint32_t> line1 = PrimitiveVertices(kLinesAdj, 8u, 1u);   // {4, 5, 6, 7}
std::vector<uint32_t> alone = PrimitiveVertices(kStripAdj, 6u, 0u);   // {0, 1, 2, 5, 4, 3}: one triangle alone
std::vector<uint32_t> mid1 = PrimitiveVertices(kStripAdj, 10u, 1u);   // {2, 5, 6, 8, 4, 0}: the figure's triangle 1
```

Three of the four are rows of Step 5's table. The triangle strip with adjacency is the one with cases. Its even
vertices 0, 2, 4, ... make an ordinary strip, and each odd one lies outside it, beyond an outer edge. Where a triangle
shares an edge with the next or the one before, its neighbour across that edge is that triangle's far corner, already
in the strip:

@figure stripadjacency

The specification's six cases, with v = 2i and n the number of triangles:

| Which triangle | Its six vertices |
|---|---|
| alone (n is 1) | 0, 1, 2, 5, 4, 3 |
| the first (i is 0) | v, v + 1, v + 2, v + 6, v + 4, v + 3 |
| in the middle, odd i | v, v + 3, v + 4, v + 6, v + 2, v - 2 |
| in the middle, even i | v, v - 2, v + 2, v + 6, v + 4, v + 3 |
| the last (i is n - 1), odd i | v, v + 3, v + 4, v + 5, v + 2, v - 2 |
| the last, even i | v, v - 2, v + 2, v + 5, v + 4, v + 3 |

**The contract.** The three adjacency lists as Step 5's table; the strip with adjacency by the six cases.

Further cases:

| The call | The answer | Which case |
|---|---|---|
| `PrimitiveVertices(kLineStripAdj, 5u, 1u)` | `{1, 2, 3, 4}` | |
| `PrimitiveVertices(kTrianglesAdj, 12u, 1u)` | `{6, 7, 8, 9, 10, 11}` | |
| `PrimitiveVertices(kStripAdj, 10u, 0u)` | `{0, 1, 2, 6, 4, 3}` | the first |
| `PrimitiveVertices(kStripAdj, 12u, 2u)` | `{4, 2, 6, 10, 8, 7}` | middle, even |
| `PrimitiveVertices(kStripAdj, 12u, 3u)` | `{6, 9, 10, 11, 8, 4}` | last, odd |

@byhand
Q: Work out `PrimitiveVertices(kStripAdj, 10u, 2u)` from the table.
A: `{4, 2, 6, 9, 8, 7}`: 10 vertices make 3 triangles, so i = 2 is the last, and even; v is 4.
Q: A version that takes a triangle alone for the first of several. What is `alone`?
A: `{0, 1, 2, 6, 4, 3}`: vertex 6 is not in a draw of 6.
Q: A version that gives the last triangle v + 6, as the middle ones. What does the first question become?
A: `{4, 2, 6, 10, 8, 7}`: vertex 10 is not in a draw of 10.
Q: A version with the odd and even rows swapped. What is `mid1`?
A: `{2, 0, 4, 8, 6, 5}`: the same triangle and the same neighbours, but wound the other way, so the strip no longer winds one way.
Q: A version that reads a line strip with adjacency as a list, from 4i. What is `PrimitiveVertices(kLineStripAdj, 5u, 1u)`?
A: `{4, 5, 6, 7}`: three of them past the draw's 5 vertices.

@details Need a reminder? A variable inside a case
A `case` that declares a variable needs braces round its statements, `case 3: { int half = x / 2; ... }`, so that the
variable ends before the next `case`.
@end

@nudge
The line list, line strip and triangle list with adjacency: which of Step 9's cases does each look like?

@nudge
Two questions sort a strip triangle into its row: is there a triangle after it, and is it odd? What is the question
before those two?

@nudge
Step 9 already asked `PrimitiveCount` for the number of triangles. How does that number tell you which is the last?

@nudge
Compare a middle row of the table with the last row of the same parity, odd or even. Which one vertex differs?

@mine

@seen Eight: every adjacency case.

## Step 11 · The provoking vertex {think sim=11} `std::optional<uint32_t> ProvokingVertexOf(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index, ProvokingVertex mode = ProvokingVertex::First, uint32_t patchControlPoints = 0u);`

`ProvokingVertexOf` names the vertex whose `flat` outputs primitive `index` takes (Step 4). `mode` says which rule:
`ProvokingVertex::First`, Vulkan's own, or `ProvokingVertex::Last`, the one `VK_EXT_provoking_vertex` adds.

```
std::optional<uint32_t> fan1 = ProvokingVertexOf(kFan, 5u, 1u);           // 2: vertex i + 1, not the shared 0
std::optional<uint32_t> s1 = ProvokingVertexOf(kStrip, 5u, 1u);           // 1: the first of {1, 3, 2}
std::optional<uint32_t> s1Last = ProvokingVertexOf(kStrip, 5u, 1u, ProvokingVertex::Last);   // 3
std::optional<uint32_t> patch = ProvokingVertexOf(kPatches, 9u, 0u, ProvokingVertex::First, 3u);   // empty
```

**The contract.** The first rule gives the first vertex of the point, line or triangle drawn, never a neighbour; the
last rule its highest-numbered vertex. Empty for a patch list, and for an `index` not below `PrimitiveCount`.

Further cases, each the call's first-rule answer, then its answer with `ProvokingVertex::Last`:

| The call | First | Last |
|---|---|---|
| `ProvokingVertexOf(kPoints, 5u, 4u)` | 4 | 4 |
| `ProvokingVertexOf(kLines, 6u, 1u)` | 2 | 3 |
| `ProvokingVertexOf(kLineStrip, 5u, 2u)` | 2 | 3 |
| `ProvokingVertexOf(kTriangles, 6u, 1u)` | 3 | 5 |
| `ProvokingVertexOf(kFan, 5u, 1u)` | 2 | 3 |
| `ProvokingVertexOf(kLinesAdj, 8u, 1u)` | 5 | 6 |
| `ProvokingVertexOf(kLineStripAdj, 5u, 0u)` | 1 | 2 |
| `ProvokingVertexOf(kTrianglesAdj, 12u, 1u)` | 6 | 10 |
| `ProvokingVertexOf(kStripAdj, 10u, 1u)` | 2 | 6 |
| `ProvokingVertexOf(kTriangles, 6u, 2u)` | empty | empty |
| `ProvokingVertexOf(kStrip, 2u, 0u)` | empty | empty |

@byhand
Q: A version that reads the answer out of `PrimitiveVertices`: its first vertex for the first rule, its last for the last rule. What does it give for `fan1` with `ProvokingVertex::Last`, and for `s1Last`?
A: 0 and 2, where they should be 3 and 3. A fan's list ends with the shared vertex, and an odd strip triangle's with the turned-round one.
Q: The same version, `ProvokingVertexOf(kLinesAdj, 8u, 1u)` by the first rule?
A: 4, a neighbour, where it should be 5, the line's own first vertex.
Q: A version that does not ask whether the primitive exists. What is `ProvokingVertexOf(kTriangles, 6u, 2u)`, by the first rule?
A: 6: a vertex a draw of 6 does not have.
Q: A version that gives a point's last vertex as i + 1. `ProvokingVertexOf(kPoints, 5u, 4u, ProvokingVertex::Last)`?
A: 5, where it should be 4: a point is its own first and last vertex.

**Also required.** Refuse a patch list before the `switch`. No test can tell (measured: leaving it out passes all 20,
because the `default` refuses it too), so that is checked only by reading it.

@details Need a reminder? std::optional
`std::optional<uint32_t>` is a box that holds one number, or nothing (Lesson 11, Step 2). A plain `uint32_t` returned
from the function fills the box. `std::nullopt` is the box with nothing in it.
@end

@nudge
Two kinds of call have no answer. Which, and which earlier function tells you about one of them?

@nudge
For each topology, write its first-rule and last-rule vertex as numbers in i, from the table above. Which of them are
not where `PrimitiveVertices` lists them?

@nudge
In every case `mode` picks one of two numbers. How can each case stay one line?

@mine

@seen Thirteen: both rules, and nothing for a patch. The strip and fan GPU tests pass too: the GPU agrees with the function.

## Step 12 · Primitive restart {think sim=12} `uint32_t RestartIndex(VkIndexType type) noexcept;   std::vector<IndexRun> SplitAtRestart(std::span<const uint32_t> indices, VkIndexType type);   bool RestartAllowedWithoutFeature(VkPrimitiveTopology topology) noexcept;`

Three functions for Step 6. `RestartIndex` gives the restart value of an index type. `SplitAtRestart` cuts a stream of
indices into runs, each an `IndexRun`: where the run starts in the stream (`first`) and how many indices it has
(`count`). The indices come as `uint32_t`s whatever their type; the type says which value restarts.
`RestartAllowedWithoutFeature` says whether a topology may restart with neither restart feature on.

```
uint32_t r16 = RestartIndex(VK_INDEX_TYPE_UINT16);                          // 0xFFFF
std::vector<uint32_t> stream{0u, 1u, 2u, 0xFFFFu, 3u, 4u, 5u};
std::vector<IndexRun> as16 = SplitAtRestart(stream, VK_INDEX_TYPE_UINT16);   // {0, 3} and {4, 3}
std::vector<IndexRun> as32 = SplitAtRestart(stream, VK_INDEX_TYPE_UINT32);   // {0, 7}: here 0xFFFF is a vertex
bool fan = RestartAllowedWithoutFeature(kFan);                               // true
bool list = RestartAllowedWithoutFeature(kTriangles);                        // false
```

Each run is written `{first, count}`. The restart at position 3 belongs to neither run.

**The contract.** `RestartIndex` gives Step 6's values, 0 for a type with none; `SplitAtRestart` every run of at least
one index between restarts and the ends; `RestartAllowedWithoutFeature` true for the five strips and fans only.

Further cases, with r the 32-bit restart, 0xFFFFFFFF:

| The call | The answer | Why |
|---|---|---|
| `RestartIndex(VK_INDEX_TYPE_UINT32)` | 0xFFFFFFFF | |
| `RestartIndex(VK_INDEX_TYPE_UINT8_EXT)` | 0xFF | the 1.4.357 headers also name it `VK_INDEX_TYPE_UINT8`, one value |
| `RestartIndex(VK_INDEX_TYPE_NONE_KHR)` | 0 | "no indices" has no restart value |
| `SplitAtRestart({r, 0, 1, 2, r, r, 3, 4, 5, r}, UINT32)` | `{1, 3}`, `{6, 3}` | runs of no indices are left out |
| `SplitAtRestart({0, 1, 2, 3}, UINT32)` | `{0, 4}` | no restart: one run, to the end |
| `SplitAtRestart({}, UINT32)` | none | |
| `SplitAtRestart({0, 1, 0, 2}, NONE_KHR)` | `{0, 4}` | index 0 is a real vertex |
| `RestartAllowedWithoutFeature(kPoints)` | false | a point list is a list |

@byhand
Q: A version that compares every type's indices with 0xFFFF. What does it give for `{0, 1, 2, r, 3, 4, 5}` as 32-bit indices?
A: `{0, 7}`: one run, where there should be `{0, 3}` and `{4, 3}`.
Q: A version that compares with `RestartIndex` and nothing more. What does it give for the `NONE_KHR` row?
A: `{1, 1}` and `{3, 1}`: both 0s taken for restarts.
Q: A version that starts the next run at the restart, not after it. What is `as16`?
A: `{0, 3}` and `{3, 4}`: the restart counted as a vertex of the second strip.
Q: A version that keeps runs of no indices. How many runs does the first `SplitAtRestart` row give?
A: 5: `{0, 0}`, `{1, 3}`, `{5, 0}`, `{6, 3}`, `{10, 0}`.
Q: A version whose walk stops at the last index, before the end of the stream. What is `as16`?
A: `{0, 3}` only: the last strip is lost.
Q: A `uint32_t` at 0xFFFFFFFF, plus 1?
A: 0: it wraps round (Step 8). A position counted in `uint32_t` can never pass 0xFFFFFFFF, though a stream may hold that many indices.

**Also required.** Count the walk's position in `size_t`, for the last question's reason. No test makes a stream that
long (measured: a `uint32_t` position passes all 20), so it is checked only by reading it.
An `IndexRun` holds two `uint32_t`s: written in braces from two `size_t`s, MSVC 19.51 refuses it, with `error C2397:
conversion from 'size_t' to 'uint32_t' requires a narrowing conversion`.

@details Need a reminder? std::span
`std::span<const uint32_t>` is a [[view]] of numbers that live elsewhere: a pointer and a count, which a `std::vector`
turns into without copying (Lesson 10, Step 20). `indices[k]` and `indices.size()` work as on the vector.
@end

@nudge
What must the walk remember from one restart to the next?

@nudge
The end of the stream ends the last run just as a restart does. How can one loop treat the two alike, without reading
past the end?

@nudge
For a type with no restart value, `RestartIndex` says 0. What must the comparison ask so that index 0 is never a
restart?

@mine

@seen Nineteen: the restart tests, and the GPU test that draws two strips in one indexed draw. The one left is Validate's rule:

@terminal sim/step-12.txt 6-18

## Step 13 · One more rule for Validate {quick sim=13} `std::vector<std::string> Validate() const;`

`Validate` judges a whole description and returns every problem it finds, empty when there is none (Lesson 21, Step
21). It gets one more rule: primitive restart with a topology that needs a feature. The topology and the restart flag
come from two setters, called in either order, so only the finished description can be judged.

```
GraphicsPipelineBuilder b;
b.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);   // complete: no problem
b.SetTopology(kTriangles).SetPrimitiveRestart(true);    // a list, restart on
std::vector<std::string> listProblems = b.Validate();   // one problem, holding "primitive restart"
b.SetTopology(kStrip);                                  // a strip, restart still on
std::vector<std::string> stripProblems = b.Validate();  // empty
```

**The contract.** With restart on and a topology `RestartAllowedWithoutFeature` refuses, one more problem, whose text
holds the words "primitive restart". A strip or a fan with restart on adds nothing.

The rest of the message is for the person who reads it: say both ways out, a strip or a fan, or restart off. Step 6's
Deeper box shows the answer's.

@byhand
Q: A version that refuses restart for every topology. What is `stripProblems`?
A: One problem, where it should be empty. The restart GPU test fails with it too (measured). `Build` asks `Validate` first and refuses on any problem (Lesson 21, Step 24's contract), so that test's strip pipeline is never made.

**Also required.** The rule calls a function of the [[Rasterizer]] module, which this file has not used before
(`frg/src/README.md` shows how a file uses another module).

@nudge
Step 12 wrote the question this rule asks. Which function, and which two of the description's fields does the rule read?

@mine

@seen All 20 pass.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the second line runs this lesson's tests, the third this lesson's and every one before it.

```
cd frg
TestEngine.bat 22
TestEngine.bat 22 upto
```

@tests
Each topology reads its own number of vertices | one case per topology
A list rounds down to whole primitives | integer division
Strips and fans share vertices between neighbours | n - 1, n - 2, n - 3, (n - 4) / 2
Too few vertices make no primitives, and nothing divides by 0 | compare before subtracting
A list's primitives are consecutive vertices | the index times the size
Every second triangle of a strip is turned round, so all wind one way | `i % 2`
A fan's triangles all end at its first vertex | `{i + 1, i + 2, 0}`
Adjacency vertices are where the specification puts them | the six strip cases
The provoking vertex is the first by default | the first vertex of the point, line or triangle drawn
With the last-vertex mode it is the last vertex, as OpenGL had it | the highest-numbered vertex of the primitive drawn
A patch has no provoking vertex, and neither has a primitive past the end | empty
Each index type has its restart value | the largest value of the type
Restart cuts an index stream into runs | a run between restarts
Restarts together, or at an end, make no empty runs | runs of at least one index
The restart value is the index type's, not a fixed number | `RestartIndex(type)`
Restart needs no feature for strips and fans only | the five strip and fan topologies
The builder refuses restart where Vulkan needs a feature for it | the rule in `Validate`
A strip drawn with back faces culled keeps both its triangles | the GPU turns round as the table says
A fan's triangles take the colours its provoking vertices say | the GPU agrees with `ProvokingVertexOf`
A restart index ends one strip and starts the next | 16-bit indices, `0xFFFF`

**Done when** all 20 pass, and `TestEngine.bat 22 upto` passes too. Three need a GPU; on a machine without one they are
skipped, and say so.

@details Deeper: how the tests themselves were tested
40 small changes to the reference implementation's code for this lesson were run, each one mistake. 36 fail at least
one test. The 4 that pass are each named in the step whose code they change (Steps 8, 11 and 12), which says that
part is checked only by reading it.
@end

@box At work
Topology bugs are quiet. A mesh exported as a strip and drawn as a list is a scatter of wrong triangles. A strip whose
winding was "fixed" by hand has every second triangle culled. A flat-shaded mesh from an OpenGL tool has its colours on
the wrong faces until someone asks which vertex provokes. The cure is the same each time: print what the specification
says the primitives are, as this lesson's functions do, and compare it with what the GPU drew. Engines also meet
restart through mesh exporters that join strips with it, and through index buffers that must never contain the restart
value by accident. With restart on, a 16-bit index can name 65,535 vertices, not 65,536, because 0xFFFF no longer
names one.
@end

# Going deeper

@details Why strips were once everything, and now matter less
A strip sends each triangle after the first with one new vertex, where a list sends three. When vertices crossed a slow
bus every frame, that was most of the cost, and meshes were cut into strips with care. Today vertices sit in GPU
memory. They are reused through an index buffer and the GPU's cache of recently shaded vertices. So an indexed triangle
list, which needs no restart and no winding rule, is the usual choice. Strips remain where geometry is generated in a
strip-like order: terrain rows, ribbons, trails.
@end

# Where this shows up next

- Lesson 23 draws lines and points, with `gl_PointSize` and `gl_PointCoord` (Lesson 08 said so), and the polygon
  modes that draw a triangle as its edges or its corners.
- Lesson 24 follows the primitives this lesson assembled through clipping, depth clamp and the viewport.
