lesson: 83
title: Draw indirect and multi-draw
emoji: 🧩
kind: Shader
shape: 4
time: about three and a half hours: ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 82, about ten minutes. A colleague packs eight indexed draws for one indirect call, and every
one reads back with a first instance that is not its own: 6, 9, 12 and on, then 0 for the last. Before you open a
hint, say how many bytes an indexed indirect command is.

@fixit 82a

# Before you start

@outcome
Two apps whose draws are read from a buffer, on your framework, and `RunApps` checks both. App A is a field of houses
seen from above. A compute pass decides what stands on each of 144 plots and writes the number of houses of each kind
straight into the commands. Three indirect draws, one a kind, draw whatever it counted; the CPU never learns the
numbers. App B is a city skyline at dusk: 64 buildings and the ground, 65 commands, drawn by one call. In both, every
shape comes from one shared pool of vertices and indices, and each command says which part of it to draw.

**Time:** about three and a half hours. Ten minutes of warm-up, thirty of reading with measurements, then thirteen
steps over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One pool, many shapes {background}

A scene's meshes can share one vertex buffer, each mesh a range of it. A draw then says which range: `firstVertex`
where it begins, `vertexCount` how many. In the vertex shader, `gl_VertexIndex` already counts from `firstVertex`, so a
shader that reads the pool at `gl_VertexIndex` reads the draw's own vertices without knowing which they are. And
`gl_InstanceIndex` counts from the draw's `firstInstance` ([Lesson 82](lesson:82#step-1), Step 1): its number. With
the commands in a buffer, one call draws every mesh, each from its own range.

@figure pool

## Step 2 · Measured: a triangle and a quad from one pool {background}

A pool of nine vertices in the shader: a triangle at 0 to 2, a [[quad]] at 3 to 8, two triangles. Draw i goes in
quadrant i of a 64 by 64 target, its red channel i + 1, so the pixels say which draw covered them. One
`vkCmdDrawIndirect` of four commands, then the quads' commands wrong two ways (`renders/measure83.cpp`, run by
`renders/make.py`; what it printed is in `renders/make.out`; validation layer 1.4.357, `renders/features.out`):

@terminal renders/make.out 1-12

Right, the triangles covered 338 pixels and the quads 676, twice as many. With the quads' `firstVertex` 0, each
[[quad]] read the triangle and the [[quad]]'s first half: 455 pixels, a triangle with half a square attached. With
`vertexCount` 3, each [[quad]] stopped after its first triangle: 351. Both were drawn, in the right place and colour,
and the layer reported nothing: a command that points at the wrong vertices is still a valid command. (The program's
own messenger prints each report of the layer and returns `VK_FALSE`, so a reported call would still go on;
`the layer: nothing` means it printed none.)

## Step 3 · Measured: the same with an index buffer {background}

Indexed, the index buffer is shared too: 0 1 2 for the triangle, then the [[quad]]'s six indices counted from its own
first vertex, 0 to 5. A command says where its indices begin, `firstIndex`, and what to add to each, `vertexOffset`:

@terminal renders/make.out 13-22

@figure indexed

Each number gives its own wrong shape. `vertexOffset` 0 drew vertices 0 to 5, the same 455 pixels as Step 2's wrong
`firstVertex`. `firstIndex` 0 read 0 1 2 0 1 2, the triangle's indices and then the [[quad]]'s first three, each plus
3: vertices 3, 4, 5 twice, half the [[quad]], 351. Indices counted from their mesh's own first vertex let
the same index data serve wherever the mesh lands in the pool.

## Step 4 · Measured: a count read from a buffer {background}

`vkCmdDrawIndirectCount`, Vulkan 1.2's `drawIndirectCount` feature, reads the number of draws from a second buffer, up
to a `maxDrawCount` given in the call. The four commands, a count of 4, of 2, and of 9:

@terminal renders/make.out 23-32

A count of 2 drew the first two commands and left the other two quadrants empty; a count of 9 drew 4, no more than
`maxDrawCount`. A compute pass can write commands ([Lesson 82](lesson:82#step-4), Step 4), and it can write their
number too: the GPU then decides how many draws there are, as well as what they are.

## Step 5 · Two apps: a village the GPU counts, a skyline in one call {background}

Steps 1 to 4 hold the lesson's two ideas: shapes that share one pool, each draw a command that names its part of it;
and numbers in those commands written by the GPU. Each app takes one as its centre.

**App A, a field of houses.** A village seen from above: 144 plots, 12 by 12, and on each a cottage, a barn, a tower
or nothing. A compute pass looks at every plot once. For each house it adds one to its kind's count, and that count is
the `instanceCount` of the kind's draw command, in the buffer the draw will read. Then three indexed indirect draws,
one a kind, each draw as many [[instances]] of its house as the pass counted. The README's seed gives 49 cottages,
32 barns and 11 towers, numbers the CPU never sees. Which plot each [[instance]] stands on comes from a list
the pass fills beside the counts, one list a kind, found through the command's `firstInstance`:

@figure counts

The GPU-written number here sits in the commands themselves, so the draws need only `vkCmdDrawIndexedIndirect`: three
calls of one command each. A census beside the field draws each count as a bar, because a check can only read a
picture.

**App B, a city skyline.** A city at dusk, 64 buildings on a dark ground. Every one of them is a command, 65 with the
ground's, and the whole city is one call, `vkCmdDrawIndexedIndirect` with a `drawCount` of 65. A command chooses a
shape, one of four meshes in the pool, by its `firstIndex`, `indexCount` and `vertexOffset`. It chooses a building by
its `firstInstance`; the vertex shader uses that to find the building's place, size and colour in a table:

@figure multidraw

A different thing with a similar name: the extension `VK_EXT_multi_draw` adds calls that take many draws as an array
from the CPU, `vkCmdDrawMultiEXT` and its indexed twin. The course's GPU has it (`renders/features.out`); neither app
uses it. "Multi-draw" in this lesson is the indirect kind: many commands, in a buffer, read by one call.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's reference framework,
on Windows 11 with lavapipe (a software GPU) and validation layer 1.4.357. The mistakes are `renders/variants/*.patch`;
what each run printed, less the Why and Hint paragraphs, is in `renders/appvariants.out`. A mistake stops `RunApps`
at one of three stages:

- stage 3, when the compiled shader lacks what the spec looks for;
- stage 4, when the app's own check fails `Setup` or the layer reported an error. The framework's messenger logs
  each report and lets the call go on, so the frame is still drawn, and the run then fails on the count of errors;
- stage 5, on the checks of the picture that read what the mistake changed.

"11 of 14" means 11 of the app's 14 checks pass. Each build step's By-hand answers name these runs.

For the runs that stop at stage 4 with a picture, `renders/compare.out` compares that picture with the finished app's,
pixel by pixel, and checks it as stage 5 would have. Its `reference-a` and `reference-b` are the finished apps'
pictures, not in your copy. A barrier left out (a07 to a09) changes no pixel here, and only stage 4 catches it: likely
because lavapipe runs one command after another, which this page does not measure. Two runs pass every stage, b06 and
b11; Steps 18 and 19 say why.

Two runs are races, a01 and a02: the three kinds write into one list at the same time, and which plot each entry
keeps depends on the order the invocations happened to run in. Run three times each (`renders/races.out`), a01 failed
{os|4, 4 and 3 of the 14 checks and a02 6, 4 and 4. Which checks fail differs from run to run;|2 of the 14 checks each time and a02 3 each time, but the table's run of a01 failed 3, two of them others;} "Every house has a plot of
its own" fails in every one.

@details Deeper: all 38 runs
| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 83 | every command's `firstInstance` 0 | stage 5 | a race: "Every house has a plot of its own" and others (`renders/races.out`) |
| a02 | 83 | the shader writes each plot at its slot alone | stage 5 | a race: as a01 |
| a03 | 83 | no fills: the counts never set back to 0 | stage 5, 11 of 14 | the three "counts no more than" |
| a04 | 83 | every command's `vertexOffset` 0 | stage 5, 11 of 14 | a plot of its own, the silo, the tower's west face |
| a05 | 83 | every command's `firstIndex` 0 | stage 5, 13 of 14 | the tower's west face |
| a06 | 83 | the count read and written back, no `atomicAdd` | stage 3 | "Each house is added to its kind's count atomically" |
| a07 | 83 | no barrier between the zoning pass and the draws | stage 4 | three hazards |
| a08 | 83 | that barrier for the indirect read alone | stage 4 | a hazard: the vertex stage's read |
| a09 | 83 | no barrier between the fills and the zoning pass | stage 4 | a hazard at the dispatch |
| a10 | 83 | one call of three commands, on this device | stage 4 | a validation error at the call |
| a11 | 83 | the commands' buffer without indirect usage | stage 4, exit code 1 | the app's own check |
| a20 | 83 | the device without `drawIndirectFirstInstance` | stage 4, exit code 1 | the app's own check |
| a12 | 55 | the groups rounded down: 2 | stage 5, 10 of 14 | all 49 cottages, all 32 barns, a plot of its own, the last row |
| a13 | 55 | no bounds check in the shader | stage 5, 11 of 14 | no more than 49 cottages, no more than 32 barns, nothing past the last plot |
| a14 | 55 | the plot from `gl_LocalInvocationID` | stage 5, 7 of 14 | two counts too large, one too small, a plot of its own, the cottages of plots 100 and 132 |
| a21 | 55 | one group dispatched | stage 5, 7 of 14 | the three "counts all", a plot of its own, the cottages of plots 100 and 132 |
| a15 | 22 | the roof's colours as if the last vertex provoked | stage 5, 12 of 14 | the south roof; a plot of its own (the field is brighter) |
| a16 | 22 | the colour not `flat` | stage 5, 12 of 14 | the north roof; a plot of its own |
| a17 | 22 | primitive restart off | stage 5, 11 of 14 | the north roof, the restart index, a plot of its own |
| a18 | 22 | a triangle list, restart still on | stage 4, exit code 1 | your Lesson 22 rule in `Validate` |
| a19 | 22 | the indices bound as 32-bit | stage 5, 8 of 14 | the six that read a house: none is drawn |
| a22 | 22 | the builder's default culling kept | stage 5, 8 of 14 | the same six |
| b01 | 83 | a `drawCount` of 1 | stage 5, 2 of 6 | the far buildings, the spire, the tower, the edge: only the ground |
| b02 | 83 | a stride of 16 | stage 4 | a validation error at the call |
| b03 | 83 | every building's `firstInstance` 0 | stage 5, 2 of 6 | the same four: every building drawn as the ground |
| b04 | 83 | the device without `multiDrawIndirect` | stage 4, exit code 1 | the app's own check |
| b05 | 83 | the spires' commands with the box's indices | stage 5, 5 of 6 | the spire's point |
| b06 | 83 | the commands farthest first | passes, 6 of 6 | none |
| b16 | 83 | the commands read by `vkCmdDrawIndirect` | stage 5, 1 of 6 | all but the sky |
| b07 | 21 | the depth test off | stage 5, 3 of 6 | the tower that hides a spire, the far buildings, the spire |
| b08 | 21 | the depth buffer cleared to 0 | stage 5, 1 of 6 | all but the sky: nothing is drawn |
| b09 | 21 | the rendering without its depth attachment | stage 5, 3 of 6 | the same three as b07 |
| b10 | 24 | the viewport not turned over | stage 5, 0 of 6 | all six: the city hangs from the top |
| b11 | 24 | `glm::perspectiveRH_NO`, OpenGL's depth | passes, 6 of 6 | none |
| b15 | 24 | the viewport's depths from 1 to 0 | stage 5, 2 of 6 | the tower, the far buildings, the spire, the edge |
| b12 | 45 | one sample a pixel, no resolve | stage 5, 5 of 6 | the smoothed edge |
| b13 | 45 | the pipeline at one sample, the images at four | stage 4 | validation errors at the draw |
| b14 | 45 | the depth image at one sample | stage 4 | validation errors at the rendering and the draw |

The lessons are those each mistake belongs to: this lesson's (83), and the older ones the apps use. Every check of
both apps fails for at least one mistake aimed at it. The pictures of the stage-4 runs differ from the finished app's
(`renders/compare.out`):

- a07 to a10 in 0 of 262,144 pixels;
- b02 in 54,643, and only "The tallest spire has its point" would fail;
- b13 in 8,353, and only the smoothed edge would fail;
- b14 in 161,674, and five of the six would fail.

That a10 drew all three commands is this GPU's choice: Vulkan says nothing of what a call that breaks a
rule draws.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/83a/Source/` (new) | `main.cpp`, `Village.hpp`, `Village.cpp`, `Shaders/zoning.comp`, `Shaders/house.vert`, `Shaders/house.frag`, `Shaders/census.vert` | 8 to 14 |
| `Apps/83b/Source/` (new) | `main.cpp`, `Skyline.hpp`, `Skyline.cpp`, `Shaders/city.vert`, `Shaders/city.frag` | 15 to 20 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, its
numbers, its option, its checks, and the code the checks depend on to the pixel that this lesson is not about. For App
A, the function that says what a plot holds; for App B, the four meshes and the fragment shader that lights the
walls. Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` runs the class. App A also uses [Lesson 55](lesson:55) (a dispatch rounded up, and the
invocations past the last item). It also uses [Lesson 22](lesson:22) (triangle strips cut by the restart index, and
each face's flat colour on its provoking vertex). App B uses [Lesson 21](lesson:21#step-19) (Step 19, the depth test),
[Lesson 24](lesson:24) (the turned-over viewport, and depth from 0 to 1) and [Lesson 45](lesson:45) (four samples a
pixel, resolved onto the target). Both check their indirect calls with [Lesson 82](lesson:82)'s functions.

What the two apps need of the GPU, as the course's GPU reports it (`renders/features.py`):

@terminal renders/features.out 4-12

`RunApps.bat 83` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 83a` runs App A alone. Run `RunApps.bat 83a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a field of grass {quick sim=8}

App A's first form runs and clears the target to the grass, `7BA05B`, and draws nothing. The colour, as the code
will give it:

```
Colour grass = Colour::FromHex(0x7BA05B);    // grass: r 0.482, g 0.627, b 0.357: each byte over 255
VkClearValue clear = grass.AsClearValue();   // clear.color.float32: 0.482, 0.627, 0.357, 1: stored as 123, 160, 91
```

**The contract.** `Setup`'s one step `"device"` makes a device that can dispatch compute and has
`drawIndirectFirstInstance`. Each frame: one rendering that clears the target to `7BA05B`, left in `FinalLayout()`.

A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for a queue family that can dispatch with
`ComputeOperations()`, for the zoning pass of Step 12, and for a feature with `Require`, given the member. Each kind's
command will carry a first [[instance]] of 0, 144 or 288 (Step 10), and without `drawIndirectFirstInstance` every one
must be 0 ([Lesson 82](lesson:82#step-1), Step 1). `multiDrawIndirect` is not asked for: the app's three draws are three
calls of one command each, so it also runs on a GPU without it. `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11)
runs named steps in order and stops at the first that fails. The frame is one rendering, as in
[Lesson 75](lesson:75#step-8), Step 8:

- the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` with `TransitionImage` ([Lesson 26](lesson:26#step-14),
  Step 14);
- `vkCmdBeginRendering` with its `View()` cleared when the rendering begins and stored when it ends, over its
  `Area()`;
- `vkCmdEndRendering`;
- the target to `FinalLayout()`, the layout the framework captures it from.

Step 13 puts the houses inside the rendering.

@byhand
Q: The device made without `drawIndirectFirstInstance`. Where does `RunApps` stop, once Step 10 checks the commands?
A: Stage 4, exit code 1 (run a20): Step 10's own check fails `Setup` at the step `"commands"`, "command 1: a firstInstance this GPU does not allow". Command 1, the barns', is the first whose first instance is not 0.

**Also required.** The class `Apps::Village` in `Source/Village.hpp` and `Source/Village.cpp`; `main.cpp` only runs it
(the README's names). One `Submit` a frame (`Framework/App.hpp`: "ExecuteIteration must Submit exactly once"). Both
checked only by reading.

**Write** `main.cpp`, `Village.hpp` and `Village.cpp`.

@details Need a reminder? A pointer to a member, and a move
`&VkPhysicalDeviceFeatures::drawIndirectFirstInstance` names a member of the structure, not of any one object.
`Require` takes it, and returns the set, so calls chain. `std::move(features)` hands the set to `CreateDevice`: a
`DeviceFeatureSet` owns its structures and cannot be copied.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · The pool: three houses, as strips {think sim=9}

`Setup`'s second step, `"meshes"`, makes the pool every draw reads from: the README's three houses one after another,
in one vertex buffer of `Common::Vertex2DColour` and one index buffer of 16-bit indices. Each house is three triangle
strips with a restart index between them. The cottage's first two strips, its shadow and its roof, by numbers, with
your Lesson 22 functions:

```
std::vector<uint32_t> indices = {0, 1, 2, 3, 0xFFFF, 4, 5, 6, 7, 8, 9};  // the shadow, a restart, the roof
std::vector<IndexRun> runs = SplitAtRestart(indices, VK_INDEX_TYPE_UINT16);  // {0, 4} and {5, 6}: two strips
uint32_t roof = PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6);  // 4: the roof's six vertices make 4 triangles
std::optional<uint32_t> third = ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6, 2);  // 2: triangle 2 takes vertex 2's
```

**The contract.** `"meshes"` makes a vertex buffer of the 40 vertices and an index buffer of the 46 16-bit indices,
host-visible: cottage, barn, tower, each three strips cut by `0xFFFF`, indices counted from the house's first vertex.

One pool, not three buffers (Step 1), and indices counted from the house's own first vertex (Step 3): Step 10's
commands say where each house landed. `0xFFFF` is the restart index of 16-bit indices: with primitive restart on, it
ends one strip and the next index starts another ([Lesson 22](lesson:22#step-6), Step 6; `SplitAtRestart` is Lesson
22's Step 12). The colour will reach the fragment shader `flat` (Step 13), so each triangle takes it from one vertex,
its provoking vertex: in a strip, triangle i takes vertex i's ([Lesson 22](lesson:22#step-4), Step 4). The README gives
each face as a rectangle and its colour; which vertex carries which colour is the step's work. The shadow comes first
because, with no depth test, what is drawn later lands on top. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19)
makes a host-visible buffer and writes a span into it.

@figure strips

| The strip | Its vertices | Triangles | Each provoked by |
|---|---|---|---|
| the cottage's roof | north eave west, east; ridge west, east; south eave west, east | 4 | 0 and 1 the north face; 2 and 3, the ridge, the south face |
| the tower's pyramid | north-west, north-east, apex, south-east, south-west | 3 | the north, east and south faces: the apex carries the south's colour |
| the tower's west face | south-west, north-west, apex | 1 | its first vertex |

@byhand
Q: The cottage's ridge vertices touch both faces. Which colour do they carry, `D9644A` or `A8432F`?
A: The south face's, `A8432F`: triangles 2 and 3 are the south face, and they are provoked by the roof strip's vertices 2 and 3, the ridge. Vertices 4 and 5 provoke nothing.
Q: The roof coloured as if the last vertex of a triangle provoked it, the ridge in the north colour?
A: The south face comes out in the north colour: "A cottage's south roof takes the south colour" fails. The field is brighter, so "Every house has a plot of its own", which reads the whole field's mean brightness, fails with it, 12 of 14 (run a15).
Q: Why does the tower's west face need a strip of its own?
A: The strip round the pyramid ends at the south-west corner; the west face needs the north-west corner and the apex again, which a strip cannot go back to. A restart and three vertices of its own, provoked by its first.
Q: The 46 indices: how many bytes, and how many of them are restart indices?
A: 92 bytes, 2 a `uint16_t`; 6 restart indices, 2 a house.

**Also required.** The positions and colours as the README gives them, each face's colour on the vertices that provoke
its triangles. Each colour stored as it is (`Common::Colour::FromHex(...).AsVec3()`). The checks read exact pixels,
rgb(216, 210, 196) on a silo, rgb(95, 120, 152) on a tower's west face.

**Write** the step `"meshes"`, with the members `vertices_` and `indices_`.

@nudge
For the cottage's roof, write the six positions first, north eave, ridge, south eave, each pair from west to east. Then
ask of each triangle which vertex comes first in it.

@nudge
A house's indices start again from 0. What will Step 10's command add to each, to find the house's vertices?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the pool is first made at
Step 11.

## Step 10 · The commands, the lists of plots, and their set {think sim=10}

Two more steps of `Setup`. `"commands"` writes the three indexed indirect commands, one a kind of house. Each names
its house's part of the pool and its own list of plots, with no [[instances]] yet. Then the step checks each call as
it will be made, and makes two buffers, the commands' and the lists of plots. `"set"` makes the one descriptor set
through which the compute pass and both vertex shaders reach the two buffers. The barns' command, and the checks, by
numbers:

```
VkDrawIndexedIndirectCommand barn{16, 0, 16, 14, 144};  // 16 indices from index 16, each plus 14; 0 instances; list from 144
IndirectLimits limits{false, true, 0xFFFFFFFF};         // this device: no multiDrawIndirect, first instances, a count up to 2^32 - 1
VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;          // the one usage ValidateIndirectDraw looks at
std::vector<std::string> one = ValidateIndirectDraw(60, usage, 20, 1, 20, 20, limits);   // empty: one command at byte 20 of 60
std::vector<std::string> all = ValidateIndirectDraw(60, usage, 0, 3, 20, 20, limits);    // one problem: "3 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)"
```

**The contract.** `"commands"` puts the table below in a buffer and makes the lists, 3 × 144 `uint`s, or returns
`NotSupported`. `"set"` makes one set: binding 0 the commands, 1 the lists, storage buffers for compute and vertex.

A command's `firstIndex` and `vertexOffset` are two running sums over the houses in the pool's order, the indices so
far and the vertices so far (Step 3); its `indexCount` counts the restart indices too. Its `instanceCount` is 0: how
many houses of a kind there are is what the compute pass will decide, and a command of 0 [[instances]] draws nothing.
[[Instance]] i of a draw has `gl_InstanceIndex` equal to the command's `firstInstance` plus i
([Lesson 08](lesson:08#step-2), Step 2). So with 0, 144 and 288 each kind reads its own run of 144 entries of one
buffer: room for a village of nothing but that kind.

Once a first [[instance]] is in a buffer, the layer's default checks do not see it ([Lesson 82](lesson:82#step-2),
Step 2). So the app checks each call before anything is recorded, and returns the first problem as `NotSupported`.
First `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8) of one command at byte 20 k of the 60-byte
buffer. Then `FirstInstanceViolations` ([Lesson 82](lesson:82#step-9), Step 9) of the three first [[instances]],
copied into `VkDrawIndirectCommand`s, the four-field structure it takes. Both take the limits `QueryIndirectLimits`
reads ([Lesson 82](lesson:82#step-7), Step 7), each feature kept only if this device was made with it:
`Features().IsEnabled`, given the member, says so.

The commands' buffer has three users. The draws read it as commands (indirect usage). The zoning shader adds to it and
the census reads it (storage). A fill sets the counts back to 0 each frame (transfer destination). `HostBuffer` writes
it. The lists are a buffer nobody fills on the CPU: `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10),
storage usage, left as it is, because the GPU writes it before it reads it. The set is a [[layout]] of two storage
buffers ([Lesson 30](lesson:30#step-11), Step 11), an allocator of one set ([Lesson 30](lesson:30#step-18), Step 18),
and the set written with the two buffers ([Lesson 31](lesson:31#step-11), Step 11).

| Command | `indexCount` | `instanceCount` | `firstIndex` | `vertexOffset` | `firstInstance` |
|---|---|---|---|---|---|
| 0, the cottages | 16 | 0 | 0 | 0 | 0 |
| 1, the barns | 16 | 0 | 16 | 14 | 144 |
| 2, the towers | 14 | 0 | 32 | 28 | 288 |

@byhand
Q: Every command's `vertexOffset` 0?
A: Barns and towers are drawn from the cottage's vertices. "A barn has its silo" and "A tower shows its west face" fail, with "Every house has a plot of its own", 11 of 14 (run a04).
Q: Every command's `firstIndex` 0?
A: The barns' indices are the cottage's, number for number, so the barns come out right. The tower reads the cottage's first 14 indices in place of its own. The cottage's roof strip is one vertex longer than the tower's pyramid; the two indices left after it make no triangle. The west face is not drawn: 13 of 14 (run a05).
Q: Every command's `firstInstance` 0?
A: The three kinds write into one list and read it back, so at most 49 of the 92 houses keep a plot: a race between the invocations (run a01, Step 6).
Q: The commands' buffer made without the indirect usage?
A: `Setup` fails at `"commands"` with "the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (VUID-vkCmdDrawIndexedIndirect-buffer-02709)", and stage 4 shows exit code 1 (run a11).
Q: `FirstInstanceViolations` on a device made without `drawIndirectFirstInstance`?
A: It names commands 1 and 2, whose first instances are 144 and 288; the app returns "command 1: a firstInstance this GPU does not allow" (run a20, Step 8).

**Also required.** The lists hold 3 × 144 `uint`s: a kind's list must hold every plot, if every plot held that kind.
No run here made the lists smaller: checked only by reading.

**Write** the steps `"commands"` and `"set"`, with the members `commands_`, `plots_`, `setLayout_`, `sets_` and `set_`.

@nudge
Walk the houses in the pool's order. What two numbers must you keep adding to, and which field of the command does
each become?

@nudge
`FirstInstanceViolations` takes four-field commands, and yours have five. Which one field does it read?

@mine

@seen Still stage 3. Nothing of this step shows until the shader is there.

## Step 11 · The zoning shader {think sim=11}

A new file, `Shaders/zoning.comp`: the compute shader that plans the village, and the heart of App A. One invocation
looks at one plot. It decides with the README's `KindOf` what stands there; if it is a house, it adds one to its
kind's count, inside the command, and writes the plot into its kind's list.

**The maths, whole.** The dispatch is 3 groups of 64 (Step 12), 192 invocations; `gl_GlobalInvocationID.x` numbers them
0 to 191 across the groups, and that number is the plot. Invocations 144 to 191 have no plot, and must change nothing.
`KindOf(plot, seed)` gives 0, 1 or 2 for a cottage, a barn or a tower, and 3 for nothing; a plot of nothing changes
nothing either. Many invocations add to one count at the same time. `count = count + 1` is a read, an add and a
write, and two invocations that read the same count both write the same new one: a house is lost. `atomicAdd` does the
three as one step ([Lesson 57](lesson:57#step-8), Step 8) and returns the count as it was before: a number no other
house of that kind gets, its **slot**. The kind's list starts at the command's own `firstInstance`, so the house's plot
goes into entry `firstInstance + slot`. The slots of a kind are 0 to its count - 1, each written once, in whatever order
the invocations ran. The list has no order, and needs none, since every house of a kind is drawn the same way. The
shader reads `firstInstance` from the command itself, the field the draw reads its list from, so the two cannot
disagree.

The shader sees the commands as a GLSL struct of `uint`, `uint`, `uint`, `int`, `uint` in a `std430` block: the same 20
bytes in the same places as a `VkDrawIndexedIndirectCommand`. So `commands[k].instanceCount` is the very word the draw
will read as command k's count. One invocation, and the whole pass, worked on the CPU with the README's `KindOf`:

```
uint32_t plot = 100;                                     // invocation 100: plot 100, column 4, row 8
uint32_t kind = KindOf(plot, 83);                        // 0, a cottage: ring 2.5, the village, and its hash 0.190 is below 0.6
std::array<uint32_t, 3> counts{};                        // the three instanceCounts as Step 12's fills leave them: 0, 0, 0
for (uint32_t p = 0; p < 144; ++p)
    if (KindOf(p, 83) != 3) counts[KindOf(p, 83)] += 1;  // what the pass adds: 49, 32 and 11
uint32_t slot = 4;                                       // one barn's atomicAdd returned 4: four barns were counted before it
uint32_t entry = 144 + slot;                             // 148: the barns' firstInstance plus the slot
```

@question 48 0
**The idle invocations.** The dispatch runs 3 groups of 64 for the 144 plots. How many invocations have no plot?
@hint
How many invocations are there in all?
@worked
3 × 64 = 192 invocations, numbered 0 to 191; plots are 0 to 143, so 192 - 144 = 48 have none. Each must return before
it calls `KindOf`.
@end

@question 1.5 0
**Plot 52's ring.** Plot 52 is column 52 % 12, row 52 / 12. What is its `ring`, the larger of the two distances from
5.5, the middle of the columns and rows 0 to 11?
@hint
Column 4, row 4.
@worked
`|4 - 5.5| = 1.5` and `|4 - 5.5| = 1.5`: ring 1.5, the old town, where a hash below 0.8 is a tower. Plot 52's hash for
seed 83 is 0.266: a tower, the one whose west face a check reads.
@end

@question 298 0
**A tower's entry.** The towers' command has `firstInstance` 288. A tower's `atomicAdd` returns 10. Which entry of
`plots` does it write?
@hint
The kind's list starts at its `firstInstance`; the slot is the place in it.
@worked
288 + 10 = 298. With 11 towers, slot 10 is the last one handed out, so entries 288 to 298 are written and 299 to 431
are not.
@end

@question 10 0
**No bounds check.** Invocations 144 to 191 run `KindOf` on plots that do not exist. How many of them would count a
barn, for seed 83?
@hint
Plots 144 to 191 are rows 12 to 15: ring 6.5 or more, the farms, where a hash below 0.3 is a barn. The hashes need a
computer: `renders/kinds.out` gives the README's `KindOf` counted over ranges of plots.
@worked
Worked out on the CPU with the README's `KindOf`: 10 barns and 5 cottages among plots 144 to 191
(`renders/kinds.out` lists the counts by range). The pass would count 54 cottages and 42 barns, five and ten too many.
@end

**Write** `zoning.comp` as the README declares it: local size 64, the commands at binding 0, the lists at binding 1
(`writeonly`), the seed in a push constant. Copy the README's constants, `Hash` and `KindOf` as they are. Its edge
cases: an invocation of 144 or more returns; a plot of nothing returns; both before the add; the add is `atomicAdd`;
the plot goes to the kind's `firstInstance` plus the slot.

@byhand
Q: Invocation 150?
A: It returns at once: plot 150 is past the last. Without that return, `KindOf(150, 83)` is a barn (column 6, row 12: ring 6.5, hash 0.005) and would be counted. Run a13 left the check out: "The census counts no more than 49 cottages", "... 32 barns" and "Nothing is built past the last plot" fail, 11 of 14.
Q: The plot taken from `gl_LocalInvocationID.x`, the place in the group?
A: Every group zones plots 0 to 63 again: the first 64 plots are counted three times and the rest never, and seven checks fail, 7 of 14 (run a14).
Q: `commands[kind].instanceCount += 1` in place of `atomicAdd`?
A: `RunApps` stops at stage 3: "Each house is added to its kind's count atomically" finds no `OpAtomicIAdd` in the compiled shader (run a06).
Q: The plot written at the slot alone?
A: The three kinds write over one another in the first list, and the barns' and the towers' lists are never written: a race, as run a01's (run a02, Step 6).

@nudge
What must an invocation check before it may add a house to any count?

@nudge
`atomicAdd` returns a number. What is that number to this house?

@mine

@seen The app runs for the first time: a field of grass. Five checks pass, those that expect grass; the nine that
expect a house, a bar or the whole village fail, reading grass.

## Step 12 · The zoning pass, every frame {think sim=12}

The option `--seed`, one more step of `Setup`, `"zoning"`, and the first half of the frame. `"zoning"` works out how
many groups the 144 plots need, checks that dispatch, logs it, and builds the compute pipeline from Step 11's shader.
Each frame, before the rendering, the app sets the three counts to 0, runs the pass, and makes the draws wait for what
it wrote. The numbers:

```
DispatchSize groups = DispatchFor({144, 1, 1}, {64, 1, 1});                   // {3, 1, 1}: 192 invocations for 144 plots
size_t third = 2 * 20 + offsetof(VkDrawIndexedIndirectCommand, instanceCount);  // 44: command 2's instanceCount
```

@figure frame_a

**The contract.** `"zoning"` logs `the zoning: 3 groups of 64 for 144 plots` and builds the pipeline, or returns
`NotSupported` with `ValidateDispatch`'s first problem. Each frame starts: fills, barrier, dispatch, barrier.

`DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds 144 plots in groups of 64 up to 3. `ValidateDispatch`
([Lesson 55](lesson:55#step-11), Step 11) holds the count and the local size against `QueryComputeLimits`
([Lesson 55](lesson:55#step-10), Step 10) before anything is built. `ComputePipelineBuilder`
([Lesson 55](lesson:55#step-12), Steps 12 and 13) takes the shader by its path, the set's [[layout]], and a
push-constant range of 4 bytes for the compute stage: the seed. `AddOption` goes in the constructor: the framework
parses the options before `Setup`.

The shader only adds, so each frame starts its counts from 0: `vkCmdFillBuffer` writes 4 bytes of 0 over each
command's `instanceCount`. A fill is a transfer command, recorded outside the rendering. Two barriers, each
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25): the dispatch waits for the fills, and the draws wait
for the dispatch. The first two By-hand questions ask which stages and accesses each names.

@byhand
Q: After the fills: which stage and access wrote the counts, and which does the zoning pass use on them?
A: A fill is a clear command: stage `CLEAR`, access `TRANSFER_WRITE`. The pass reads and writes the counts with `atomicAdd` at stage `COMPUTE_SHADER`: accesses `SHADER_STORAGE_READ` and `SHADER_STORAGE_WRITE`. The barrier waits for the first pair and holds back the second.
Q: After the dispatch: which stages read what it wrote, and as what?
A: `DRAW_INDIRECT` reads the counts as commands, `INDIRECT_COMMAND_READ`; `VERTEX_SHADER` reads the lists, and the census reads the counts, as storage, `SHADER_STORAGE_READ`. Both wait for `COMPUTE_SHADER`'s `SHADER_STORAGE_WRITE`.
Q: The groups counted as 144 / 64 in whole numbers?
A: 2 groups: plots 128 to 143 are never zoned, two cottages and seven barns are missing (`renders/kinds.out`), and four checks fail, 10 of 14 (run a12). The log says `the zoning: 2 groups of 64 for 144 plots`.
Q: No fills?
A: After the second frame the bars are 294, 192 and 66 rows tall: counts of 98, 64 and 22, twice the right ones. The three "counts no more than" checks fail, 11 of 14 (run a03; the rows in `renders/compare.out`). After one frame the picture is right, since `HostBuffer` wrote the counts as 0: the same run with `--frames 1` passes all 14. That is why the checks run two frames.
Q: No barrier after the fills?
A: No pixel differs here (`renders/compare.out`), and stage 4 stops on the layer's "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xb000000000b[commands], which was previously written by vkCmdFillBuffer." (run a09; the handle differs in your run).
Q: No barrier after the dispatch? Or one for the indirect read alone?
A: Without it, three hazards, again with no pixel changed: at `vkCmdDrawIndexedIndirect`, the indirect read of `commands` and the vertex stage's read of `plots`; at the census's `vkCmdDraw`, the vertex stage's read of `commands` (run a07). The layer names `vkCmdFillBuffer`, not the dispatch, as the earlier write of `commands`. The likely reason, not measured here: layer 1.4.357 judges a shader by its stores ([Lesson 82](lesson:82#step-4), Step 4), and the zoning shader stores into `plots` but changes the counts with `atomicAdd` alone. For the indirect read alone, the vertex stage's read of `plots` is reported (run a08).

**Also required.** The fills outside the rendering, their offsets and sizes multiples of 4
(`VUID-vkCmdFillBuffer-renderpass`, `VUID-vkCmdFillBuffer-dstOffset-00025`, `VUID-vkCmdFillBuffer-size-00028`): 20 k +
4 and 4 are. The course's GPU allows this dispatch, so `ValidateDispatch` never refuses it here: checked only by
reading.

**Write** the option, the step `"zoning"`, and the frame's first half, between `vkBeginCommandBuffer` and the target's
first move.

@nudge
`offsetof(VkDrawIndexedIndirectCommand, instanceCount)` is 4. Where is command k's count?

@nudge
Which commands can go inside a rendering, and which cannot?

@mine

@seen The same picture as after Step 11, and the same five checks: the village is counted now, on the GPU, and
nothing draws it yet.

## Step 13 · The houses: three draws, each from its own command {think sim=13}

Two new shaders, `house.vert` and `house.frag`, one more step of `Setup`, `"houses"`, and the draws. The vertex shader
places one vertex of one house; it does not know which house it draws. Its vertex arrives through the pipeline's
vertex input, chosen by the command's `firstIndex` and `vertexOffset`. Its plot is `plots[gl_InstanceIndex]`, and
`gl_InstanceIndex` counts from the command's `firstInstance`: [[instance]] i of the barns' draw reads entry 144 + i.

**The maths, whole.** Plot p is column `p % 12`, row `p / 12`. The plot's top-left pixel is `16 + 32 × (column, row)`;
a house's vertex is in plot units, 0 to 1 across the plot, so the pixel is `16 + ((column, row) + vertex) × 32`. A
512-pixel target runs from -1 to 1 in clip space, so the position is the pixel over 256, minus 1. Nothing needs
turning over in y: the plots count down the picture, and so does Vulkan's y. The colour goes out `flat` and comes in
`flat`: every pixel of a triangle gets its provoking vertex's colour, unblended, which is what Step 9 arranged. One
vertex:

```
uint32_t plot = 100;                                                            // plots[gl_InstanceIndex] for one cottage
glm::vec2 corner(0.15f, 0.2f);                                                  // the cottage's roof's first vertex
glm::vec2 pixel = 16.0f + (glm::vec2(plot % 12, plot / 12) + corner) * 32.0f;  // (148.8, 278.4): column 4, row 8
glm::vec2 clip = pixel / 256.0f - 1.0f;                                         // (-0.419, 0.0875): gl_Position's x and y
```

@question 147 0
**The barns' fourth house.** The barns' command has `firstInstance` 144. Which entry of `plots` does [[instance]] 3 of
that draw read?
@hint
`gl_InstanceIndex` is `firstInstance` plus the [[instance]]'s number.
@worked
144 + 3 = 147: the barn whose `atomicAdd` returned 3 in Step 11 wrote its plot there.
@end

@question 160 0
**A tower's apex.** Plot 52 holds a tower, and its apex is (0.5, 0.5) in plot units. What is the apex's pixel x?
@hint
Plot 52 is column 4.
@worked
`16 + (4 + 0.5) × 32 = 16 + 144 = 160`, and the same for y, row 4: (160, 160). The check "A tower shows its west face"
reads (153, 160), just west of it.
@end

@question -0.375 0.001
**Into clip space.** What is that apex's clip-space x?
@hint
The pixel over 256, minus 1.
@worked
`160 / 256 - 1 = 0.625 - 1 = -0.375`.
@end

**Write** `house.vert`: the vertex's position and colour at locations 0 and 1, the lists at set 0, binding 1,
read-only. The plot from the lists at `gl_InstanceIndex`; the position as above, z 0, w 1; the colour out, `flat`, at
location 0. And `house.frag`: the `flat` colour in, alpha 1 out.

**The contract.** `"houses"` builds the houses' pipeline: Step 9's strips with restart on, no culling, the set's
[[layout]]. Each frame, inside the rendering: for each kind k, one `vkCmdDrawIndexedIndirect` of 1 draw at byte 20 k.

`GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24) takes the two shaders and the vertex input
`Common::Vertex2DColour::Layout()` gives, a stride and a list of attributes; the topology and the restart are Lesson
21's Step 16. No culling: the builder's default culls back faces ([Lesson 21](lesson:21#step-12), Step 12), and the
README gives faces as rectangles, not as windings. `SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12)
covers the target, and the buffers are bound as in Lesson 21's Step 26, the indices 16-bit. The draws come after Step
12's second barrier, recorded before the rendering begins.

@byhand
Q: `flat` left out of both shaders?
A: Each triangle blends its three corners' colours: the north roof shades into the south colour. "A cottage's north roof is one flat colour" fails, with "Every house has a plot of its own", 12 of 14 (run a16).
Q: Primitive restart left off?
A: `0xFFFF` is then an index like any other, far past the 40 vertices of the buffer, and what a GPU reads there is not defined. On this one each house's three strips run together. The north roof and the pixel north of it come out the south roof's colour, rgb(168, 67, 47). Three checks fail, 11 of 14 (run a17). What the GPU read for that index was not read back.
Q: A triangle list, restart still on?
A: Your own Lesson 22 rule refuses the pipeline. `Setup` fails at `"houses"`, "primitive restart with a list or patch topology needs a feature the engine does not enable: draw a strip or a fan, or turn restart off". Stage 4 shows exit code 1 (run a18).
Q: The indices bound as `VK_INDEX_TYPE_UINT32`? The builder's default culling kept?
A: 32-bit: each pair of 16-bit indices is read as one index, far past the 40 vertices. The field's mean brightness is 0.4889, the same as Step 11's field of grass alone: no house is drawn. The six checks that read a house or the whole field fail, 8 of 14 (run a19). Culling: the same six fail, 8 of 14 (run a22). Five read grass where a house should be. The sixth, "Every house has a plot of its own", reads the field's mean brightness, 0.4861, not grass alone's 0.4889, so some faces were still drawn. Which ones was not examined.
Q: One call of three commands in place of three calls?
A: This device was made without `multiDrawIndirect`. The layer reports "vkCmdDrawIndexedIndirect(): drawCount (3) must be 0 or 1 if multiDrawIndirect feature is not enabled." (`VUID-vkCmdDrawIndexedIndirect-drawCount-02718`), the call goes on all the same (this GPU drew all three: no pixel differs, `renders/compare.out`), and stage 4 stops on the count of errors (run a10).

**Also required.** The draws inside the rendering, after Step 12's second barrier: a barrier cannot be recorded inside
a rendering begun with `vkCmdBeginRendering` on a device made without `dynamicRenderingLocalRead`
(`VUID-vkCmdPipelineBarrier2-None-09553`). No run here recorded one there: checked only by reading.

**Write** the step `"houses"`, the member `houses_`, and the draws.

@nudge
`plot / 12u` on a `uint` is a whole number. What does `vec2(...)` of two `uint`s give?

@nudge
`Layout()` returns a list of attributes. Which binding does each go on?

@mine

@seen The village stands: every house on its plot, each kind from its own command. The six checks that read a house or
the whole field pass now, with the five of grass; the three bars are not drawn yet, so the three checks that count all
the houses of a kind still read grass.

## Step 14 · The census {quick sim=14}

The counts are in GPU memory, and a check can only read the picture, so the app draws them: one more step of `Setup`,
`"census"`, a new vertex shader, `census.vert`, and one more draw. Bar k is 3 pixels tall for each house the pass
counted. The cottages' bar:

```
float height = 3.0f * 49;                                // 147: the cottages' bar, 3 pixels a house
glm::vec2 topLeft(420.0f + 32.0f * 0, 400.0f - height);  // (420, 253): it stands on row 400, so its top is 400 - 147
```

**The contract.** `census.vert` draws [[instance]] k as a bar 24 wide from x = 420 + 32 k, on row 400, 3 pixels a house
of kind k. `"census"` builds it with `house.frag`; each frame, after the houses: 6 vertices, 3 [[instances]].

The shader declares Step 11's struct, read-only, at binding 0: the number it reads is the one the draw of kind k just
read as a command. `gl_VertexIndex`, 0 to 5, picks a corner of a unit square written in the shader as two triangles,
so there is no vertex buffer; the builder's default is a triangle list with no vertex input. Step 12's second barrier
already names the vertex stage's storage reads.

@byhand
Q: Which pixel does "The census counts all 32 barns" read, and which does "... no more than 32 barns" read?
A: (464, 305) and (464, 302). The barns' bar is 96 tall, rows 304 to 399: 305 is inside its top house; 302, three rows higher, must be grass.

**Also required.** The three colours as the README gives them, `D9644A`, `B5835A` and `8FA8C8`, each channel over 255.
`gl_InstanceIndex` is an `int`: `float()` of it enters the arithmetic.

**Write** `census.vert`, the step `"census"`, the member `census_`, and the draw.

@mine

@seen

## Step 15 · App B: the app, and a sky {quick sim=15}

App B's first form, as Step 8's: it runs and clears the target to the sky, `1E2A44`.

```
Colour sky = Colour::FromHex(0x1E2A44);    // sky: r 0.118, g 0.165, b 0.267
VkClearValue clear = sky.AsClearValue();   // stored as 30, 42, 68
```

**The contract.** `Setup`'s one step `"device"` makes a device with `multiDrawIndirect` and `drawIndirectFirstInstance`.
Each frame: one rendering that clears the target to `1E2A44`, left in `FinalLayout()`; one submit.

This app's whole city is one call that reads 65 commands, and without `multiDrawIndirect` a call may read one
([Lesson 82](lesson:82#step-1), Step 1). Each command's first [[instance]] is its building's number, 0 to 64
(Step 18). Nothing is dispatched, so no `ComputeOperations()`.

@byhand
Q: The device made without `multiDrawIndirect`?
A: Step 18's own check stops `Setup` at `"commands"`: "65 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", and stage 4 shows exit code 1 (run b04).

**Also required.** The class `Apps::Skyline` in `Source/Skyline.hpp` and `Source/Skyline.cpp`; `main.cpp` only runs it.
Checked only by reading.

**Write** `main.cpp`, `Skyline.hpp` and `Skyline.cpp`.

@mine

@seen All five stages run already: this app's spec names no shader. The picture is all sky: "The sky is above the city"
passes, and the five checks that need the ground or a building read sky.

## Step 16 · Four samples a pixel, and a depth buffer {think sim=16}

One more step of `Setup`, `"images"`, and a rendering that draws into images of the app's own. The target has one
sample a pixel and no depth. Smooth edges need several samples a pixel ([Lesson 45](lesson:45#step-1), Step 1), and
buildings that hide one another need a depth for every sample. So the city is drawn into two images with 4 samples,
one for colour and one for depth, and the target only receives the result. What this GPU can draw with, by its
framebuffer limits (`renders/features.out`):

```
VkSampleCountFlags colour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;   // framebufferColorSampleCounts here: 1 or 4
VkSampleCountFlags depth = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;    // framebufferDepthSampleCounts: 1 or 4
VkSampleCountFlags both = colour & depth;                                     // 1 or 4: a rendering of the two can use 4
VkClearValue farPlane{};
farPlane.depthStencil = {1.0f, 0};                                            // depth 1: anything drawn is nearer
```

@linux
On Linux both limits are 1, 4 or 8; the city still uses 4.
@end

@figure frame_b

**The contract.** `"images"` makes a colour image and a depth image of 4 samples, or returns `NotSupported` if
`ChooseSampleCount` gives less. Each frame draws into them, the colour cleared to the sky and resolved onto the target.

`ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) takes the formats drawn together, the target's and
`D32_SFLOAT`, and the count wanted, 4, and returns the highest count every one of them can be drawn with, at most 4.
`ImageBuilder` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) makes each image the target's size; both are
transient attachments, since nothing reads their samples after the frame ([Lesson 45](lesson:45#step-6), Step 6).
`MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15)
fills a colour attachment that draws into the 4-sample image, cleared, and names the target's view to resolve into.
When the rendering ends, each target pixel is the average of its four samples. Its third argument is a
`VkClearColorValue`, what `AsClearColor()` gives. The depth attachment is cleared to 1, the far plane, so the first
[[surface]] drawn at a sample is nearer (Step 20's test is "less"), and its store operation is `DONT_CARE`. Each frame
both images go from `UNDEFINED` to their attachment layouts, like the target: they are cleared anyway.

@byhand
Q: The depth image made with one sample?
A: The layer reports the rendering, "vkCmdBeginRendering(): pRenderingInfo->pDepthAttachment->imageView was created with VK_SAMPLE_COUNT_1_BIT, but the pColorAttachments[0]->imageView was created with VK_SAMPLE_COUNT_4_BIT." (`VUID-VkRenderingInfo-multisampledRenderToSingleSampled-06857`), the rendering goes on all the same, and stage 4 stops on the count of errors (run b14).
Q: One sample a pixel, the city drawn straight on the target?
A: Every edge is a staircase: "A building's edge against the sky is smoothed", which expects two samples of four on a wall's edge, rgb(91, 96, 104) at (363, 207), fails, 5 of 6 (run b12).
Q: The depth cleared to 0?
A: Nothing is less than 0: the picture is all sky, 1 of 6 (run b08).
Q: The rendering begun without its depth attachment?
A: The test is silently off ([Lesson 21](lesson:21#step-4), Step 4) and the layer says nothing: what is drawn later covers what is nearer, 3 of 6 (run b09).

**Also required.** Both images transient, the depth not stored. The course's GPU has one memory type, not lazily
allocated (`renders/features.out`, the last three lines), so nothing here can show the difference: checked only by
reading. The log line `drawing with 4 samples a pixel`, and the refusal's words, "this GPU cannot draw the city with
4 samples a pixel": this GPU always gives 4, so the refusal is checked only by reading.

**Write** the step `"images"`, the members `samples_`, `colour_` and `depth_`, and the frame's new attachments.

@nudge
`ChooseSampleCount` takes a span of formats. What gives one, holding exactly two?

@nudge
The depth attachment's clear value is a `VkClearValue`. Which member of it holds a depth?

@mine

@seen The same sky, now the average of four samples of sky. Nothing else can show yet.

## Step 17 · The pool, and the table of buildings {think sim=17}

The option `--seed`, and one more step of `Setup`, `"city"`. It makes the pool, the README's four meshes in one vertex
buffer and one index buffer. It makes the table of what is drawn, in a storage buffer the vertex shader will read: 65
entries, the ground and 64 buildings, each a place, a size and a colour. Building 1, the far left corner, by numbers:

```
Mesh cube = MakeCube(1.0f);                                         // 24 vertices, 36 indices: the box is one, moved up by a half
Mesh ground = MakePlane(1.0f);                                      // 4 vertices, 6 indices
CpuRandom random(83);                                               // the seed: the same city every run
float x = (0 - 3.5f) * 12.0f;                                       // -42: column 0
float z = (0 - 3.5f) * 12.0f;                                       // -42: row 0
float width = random.Range(6.0f, 9.0f);                             // 8.499: the first number
float centre = std::exp(-(x * x + z * z) / 900.0f);                 // 0.0198: far from the middle
float height = (8.0f + 52.0f * centre) * random.Range(0.6f, 1.2f);  // 8.718: the second number, 0.965
uint32_t wall = random.Below(6);                                    // 2: the third number, kWalls[2], 6F7F95
```

**The contract.** `"city"` makes three host-visible buffers: the 112 vertices, the 162 `uint32_t` indices, and the 65
entries of 32 bytes (storage). The entries are the ground, then the buildings row by row, each from width, height
factor, colour.

The README gives the meshes (`Meshes`, built from `Common::MakeCube` and `Common::MakePlane`, which come with FRG).
Each building's mesh stands on y = 0 with its top at y = 1, and the ground lies flat at y = 0. They go into the pool
as in Step 9, each mesh's indices counted from its own first vertex; these are triangle lists with 32-bit indices, as
`Common::Mesh` holds them. What differs between two buildings is data, not a draw: a building's entry is two `vec4`,
`place` (x, z, width, height) and `colour` (its walls, and 1). A command will name its entry by its first
[[instance]] (Step 18). `Common::CpuRandom` made with the seed gives the same numbers every run, in order; the height
follows a bell around the middle of the city, tall in the centre and low at the edges. Step 18 sorts the buildings and
chooses their meshes from the table, so it stays a member, beside the buffer that holds its copy for the GPU.

@byhand
Q: Building 36 is row 4, column 3: x -6, z 6. Its random numbers give a width of 7.532 and a factor of 0.9736. Its height?
A: `centre = exp(-(36 + 36) / 900) = 0.9231`, and `(8 + 52 × 0.9231) × 0.9736 = 54.52`: a spire in Step 18.
Q: The three random draws written inside one expression?
A: Their order would be the compiler's choice. Another order gives another city, and every pixel the checks read [[moves]]. No run here changed the order: checked only by reading.

**Also required.** `Building` public in `Skyline.hpp`: two `glm::vec4`, 32 bytes, the same as the shader's `std430`
struct (Step 20). The meshes in the order ground, box, setback tower, spire. Entry 0, the ground: place (0, 0, 600,
0), colour `2B2F2A` with a fourth number of 0. Each row of buildings from column 0.

**Write** the option, the step `"city"`, the struct `Building`, and the members `seed_`, `city_`, `vertices_`,
`indices_` and `buildings_`.

@details Need a reminder? A vec4 from a vec3
`glm::vec4{walls, 1.f}` makes a four-number vector from a three-number one and a fourth number. `.x`, `.y`, `.z` and
`.w` read its members.
@end

@nudge
The three random draws must come in the README's order. How do you make sure the compiler cannot reorder them?

@nudge
Where in the vectors does the box's first index go, and what is it counted from?

@mine

@seen Still the sky: the city exists as numbers now, 112 vertices, 162 indices and 65 entries, and nothing draws it.

## Step 18 · 65 commands, nearest first {think sim=18}

One more step of `Setup`, `"commands"`: one indexed indirect command for the ground and one for each building, the
buildings sorted nearest the eye first. Each command names its mesh in the pool and its entry in the table. Then the
one call that will read them all, checked, and the commands in a buffer. A spire's command, and the check:

```
std::array<uint32_t, 4> firstIndex{0, 6, 42, 114};      // the indices before each mesh: 0, 6, 6 + 36, 42 + 72
std::array<int32_t, 4> vertexOffset{0, 4, 28, 76};      // the vertices before each: 0, 4, 4 + 24, 28 + 48
VkDrawIndexedIndirectCommand spire{48, 1, 114, 76, 36}; // building 36, 54.5 tall: the spire's mesh, 1 instance, entry 36
IndirectLimits limits{true, true, 0xFFFFFFFF};           // this device: many commands a call, first instances, up to 2^32 - 1
std::vector<std::string> problems = ValidateIndirectDraw(1300, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0, 65, 20, 20, limits);  // empty
```

**The contract.** `"commands"` writes command 0 for the ground, then one a building, nearest first: its mesh's three
numbers, 1 [[instance]], its entry as `firstInstance`; then checks the one call and puts the commands in a buffer.

With 1 [[instance]], `gl_InstanceIndex` in the vertex shader is the command's `firstInstance`
([Lesson 82](lesson:82#step-1), Step 1): the entry. The draws need no push constant each, and no call each. The order
of the commands is the order the GPU draws them in. With a depth test the picture is the same in any order. But a GPU
may test a fragment's depth before it runs the fragment shader, so what is drawn behind something already there is
thrown away unshaded: nearest first can save work. That saving was not measured here. The buildings are sorted by
their distance from the eye, (-40, 28, 128), to (x, 0, z). A vector of the entry numbers 1 to 64 (`std::iota`) is
ordered with `std::stable_sort`, while the table keeps its order. The call is checked as Step 20 will make it, as Step
10 did: 65 commands from byte 0, 20 bytes apart, in 1300 bytes. Nearest is building 57, 90.5 units away, and farthest
building 8, 190.8: the spec's "far buildings" check reads building 48, command 33.

@byhand
Q: The spires' commands given the box's `firstIndex` and `indexCount`, with their own `vertexOffset`?
A: The first 36 indices of the spire's mesh are its tower, so every spire loses its point: "The tallest spire has its point" fails, 5 of 6 (run b05).
Q: Every building's `firstInstance` 0?
A: All 64 are drawn as entry 0, the ground, flat: the three checks that read a building fail with the smoothed edge, 2 of 6 (run b03).
Q: Sorted farthest first?
A: All six pass and the picture is the same to the pixel: 0 of 262,144 differ (run b06; `renders/compare.out`). No check sees the order; what it changes is the work.
Q: Of the 64 buildings, how many are spires, setback towers and boxes, for seed 83?
A: 8, 12 and 44: heights above 40, above 25, and the rest.

**Also required.** The mesh by height: a spire above 40, a setback tower above 25, else a box. A problem with the call
is a `NotSupported` with `ValidateIndirectDraw`'s first one; else the log line `65 draws in one call, 1300 bytes of
commands`. The buffer has indirect usage alone: nothing writes the commands after `HostBuffer` has.

**Write** the step `"commands"`, with the members `commands_` and `drawCount_`.

@details Need a reminder? Numbering and sorting
`std::iota(v.begin(), v.end(), 1u)` fills a vector with 1, 2, 3 and on. `std::stable_sort(v.begin(), v.end(), less)`
orders it by a comparison of two elements, keeping equal ones in their order. `glm::length(a - b)` is the distance
between two `glm::vec3`.
@end

@nudge
The vector you sort holds entry numbers, not buildings. Where does it start, and why not at 0?

@nudge
A lambda that takes an entry number and returns its distance: how short does it make the comparison?

@mine

@seen Still the sky. The log has a new line: `65 draws in one call, 1300 bytes of commands`.

## Step 19 · The camera {quick sim=19}

One more step of `Setup`, `"camera"`: the matrix that takes a point of the city to clip space, and the viewport that
puts clip space on the target the right way up.

```
glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(40.0f), 1.0f, 1.0f, 400.0f);  // 40 degrees tall, square
glm::vec4 atNear = projection * glm::vec4(0.0f, 0.0f, -1.0f, 1.0f);    // z / w = 0: the near plane has depth 0
glm::vec4 atFar = projection * glm::vec4(0.0f, 0.0f, -400.0f, 1.0f);   // z / w = 1: the far plane has depth 1
VkViewport viewport = FlippedViewport(512.0f, 512.0f);                 // y 512, height -512, depths 0 to 1
```

**The contract.** `"camera"` keeps the projection (40 degrees tall, the target's aspect, 1 to 400) times `LookAt` of the
eye and (4, 22, 0), and the target's `FlippedViewport`, or returns `ViewportProblems`' first problem as `NotSupported`.

Vulkan's view volume has z from 0 to w ([Lesson 24](lesson:24#step-2), Step 2); `_ZO` is glm's name for that, zero to
one. The glm projection keeps y up, and Vulkan's clip space has y down. The viewport with its y at the bottom edge and
a negative height turns it over ([Lesson 24](lesson:24#step-5), Step 5). `FlippedViewport`
([Lesson 24](lesson:24#step-12), Step 12) makes it. `ViewportProblems` ([Lesson 24](lesson:24#step-14), Step 14) holds
it against `VkPhysicalDeviceProperties`' `limits`. `LookAt` is `Common::LookAt`. The product is projection times
[[view]], since the [[view]] is applied to the point first.

@byhand
Q: The target's own viewport, y down?
A: The city hangs upside down from the top of the picture, and all six checks fail (run b10).
Q: The viewport's depths from 1 to 0?
A: At every pixel the farthest [[surface]] wins, and four checks fail, 2 of 6 (run b15).
Q: `glm::perspectiveRH_NO`, OpenGL's depth?
A: A point at the near plane gets depth -1, and one 2 units away 0.0025: what lies between is clipped. Nothing in this scene is that near, so all six pass, and 15 of 262,144 pixels differ (run b11; `renders/compare.out`). Checked only by reading.

**Write** the step `"camera"`, with the members `viewProjection_` and `viewport_`.

@mine

@seen Still the sky.

## Step 20 · The city: its shaders, its pipeline, and the one call {think sim=20}

`Shaders/city.vert`, new; `Shaders/city.frag`, the README's, copied as it is; one more step of `Setup`, `"pipeline"`;
and the draw. The vertex shader does not know which building it draws, or which shape: the vertex comes from the pool,
chosen by the command, and the building is `buildings[gl_InstanceIndex]`, the entry Step 18 put in `firstInstance`.

**The maths, whole.** A mesh stands on y = 0, one unit wide and one tall. The building's size is (width, height,
width), from `place.z` and `place.w`; its foot is (x, 0, z), from `place.x` and `place.y`. The world position is the
foot plus the vertex times the size, and the clip position is the pushed matrix times that, with a w of 1. A mesh
stretched more in y than in x tilts its slanted faces, and its normals with them: the right normal is the mesh's divided
by the size, made unit length again. The ground's height is 0, so the size is first kept at least 0.001. The normal,
the walls' colour and the building's number go out `flat`, for the README's fragment shader, which lights the walls and
seeds the windows with them. Building 36's spire:

```
glm::vec4 place(-6.0f, 6.0f, 7.5317f, 54.5235f);                 // building 36: x, z, width, height
glm::vec3 size(place.z, place.w, place.z);                       // (7.53, 54.52, 7.53)
glm::vec3 point = glm::vec3(place.x, 0.0f, place.y) + glm::vec3(0.0f, 1.0f, 0.0f) * size;  // (-6, 54.52, 6): the spire's point
glm::vec3 normal(0.0f, 0.8944f, 0.4472f);                        // the spire's south face, in the unit mesh
glm::vec3 stretched = glm::normalize(normal / size);             // (0, 0.266, 0.964): the face is steeper, so it leans less up
```

@question 54.52 0.01
**The point.** What is the world y of building 36's point?
@hint
The mesh's point is at y = 1. Times the size, plus the foot's y.
@worked
`0 + 1 × 54.52 = 54.52`: the top of the mesh is the building's height.
@end

@question 0.964 0.002
**A stretched normal.** The spire's face normal in the unit mesh is (0, 0.894, 0.447). Divided by building 36's size and
made unit length, what is its z?
@hint
`(0, 0.894 / 54.52, 0.447 / 7.53)`, then divide by its length.
@worked
`(0, 0.01640, 0.05935)` has the length 0.06158; `0.05935 / 0.06158 = 0.964`, and y is 0.266. In the unit mesh the face
leans up by 0.894; on a building seven times taller than wide it is almost a wall.
@end

@question 2 0.001
**A box's corner.** A box at x 6, z -6, 8 wide: what is the world x of its mesh's vertex (-0.5, 0, -0.5)?
@hint
The foot's x plus the vertex's x times the width.
@worked
`6 + (-0.5) × 8 = 2`. The box runs from x 2 to 10.
@end

**Write** `city.vert`: `position`, `normal` and `uv` at locations 0, 1 and 2. The table at set 0, binding 0, a
read-only array of a struct of two `vec4`; the matrix in a push constant. Out, `world` at location 0, then `flat`,
`faceNormal`, `walls` and `building` (a `uint`) at 1 to 3. Copy `city.frag` from the README.

**The contract.** `"pipeline"` makes the table's set and the city's pipeline, depth test `LESS` with writes, Step 16's
samples. Each frame, inside the rendering: one `vkCmdDrawIndexedIndirect` of the 65 commands from byte 0, stride 20.

The set is Step 10's with one binding, the table, for the vertex stage. The pipeline is built as in Step 13, with a
triangle list (the builder's default), the [[layout]] of `Common::Vertex3D`, the depth format, and the matrix as a
push constant of the vertex stage. The depth test is [Lesson 21](lesson:21#step-19)'s Step 19 and the sample count its
Step 18. No culling is the README's choice: the depth test hides the far faces anyway. The indices are Step 17's,
32-bit. The viewport comes from `vkCmdSetViewport` with Step 19's, not from the frame's `SetViewportAndScissor`, which
sets the target's own, y down.

@byhand
Q: A `drawCount` of 1?
A: The ground alone is drawn, and four checks fail, 2 of 6 (run b01).
Q: A stride of 16, a `VkDrawIndirectCommand`'s size?
A: The layer reports "vkCmdDrawIndexedIndirect(): stride 16 is invalid or less than sizeof(VkDrawIndexedIndirectCommand) 20." (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`), and stage 4 stops (run b02).
Q: The commands read by `vkCmdDrawIndirect`?
A: It reads the same bytes as four numbers, not five: an `indexCount` as a `vertexCount`, a `firstIndex` as a `firstVertex`, a `vertexOffset` as a `firstInstance`. The layer says nothing, since both calls take any buffer of commands. Five checks fail, 1 of 6 (run b16): four of the pixels they read are sky, and one, (211, 159), is rgb(123, 103, 93), a colour no check expects. What was drawn there was not examined further.
Q: The depth test off?
A: What is drawn later covers what is nearer: "A tower hides the spire behind it" fails with two more, 3 of 6 (run b07).
Q: The pipeline left at one sample?
A: The layer reports at the draw that the colour attachment's 4 samples do not match the pipeline's `rasterizationSamples`, 1 (`VUID-vkCmdDrawIndexedIndirect-multisampledRenderToSingleSampled-07285`), and the same for the depth attachment (`-07286`), and stage 4 stops (run b13).

**Also required.** `building` is an integer, so it must be `flat`; a wall has one normal and one colour, so those are
`flat` too (the README's fragment shader declares them so). The scissor is `Area()` kept in a local first: `&` cannot
take the address of the value a function returns.

**Write** `city.vert`, `city.frag`, the step `"pipeline"`, the members `setLayout_`, `sets_`, `set_` and `pipeline_`,
and the draw.

@nudge
`b.place` holds x, z, width, height, in that order. Which two of them make the foot, and which three the size?

@nudge
`vkCmdSetViewport` and `vkCmdSetScissor` each take a first index, a count and a pointer. What pointer do you give the
scissor?

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 83
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 83a window` and `RunApps.bat 83b window`;
both finished apps ran so here, each capture checked against its spec, with validation on and no error or hazard in
the log (`renders/window.out`):

@terminal renders/window.out

The expected colours are those of the course's GPU, lavapipe. App B's lit walls allow a little for another GPU's
arithmetic. App B's smoothed edge expects two of a pixel's four samples on the wall, which depends on where a GPU puts
its samples. On a hardware GPU that one check may need its tolerance widened. No hardware GPU was used here.

Then play: App A with `--seed 7`, or `--frames 30`, the same village every frame; App B with `--seed 5`, or
`--width 1024 --height 512` for a wide [[view]].

@box At work
Renderers that draw a scene from the GPU keep its meshes in a few big shared buffers, vertices and indices.
Each mesh's draw gets a command naming its range: `firstIndex`, `indexCount`, `vertexOffset`, and a first instance
that finds the object's data. A culling pass writes the commands and their count; one `vkCmdDrawIndexedIndirectCount`
draws the scene.
@end

# Where this shows up next

- [Lesson 84](lesson:84) is conditional rendering.
- [Lesson 85](lesson:85) culls on the GPU: a compute pass writes the commands of what the camera can see and counts
  them, and the indexed twin of Step 4's `vkCmdDrawIndirectCount`, `vkCmdDrawIndexedIndirectCount`, draws that many.
