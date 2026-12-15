lesson: 83
title: Draw indirect and multi-draw
emoji: 🧩
kind: Shader
time: about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 82, about ten minutes. A colleague packs eight indexed draws for one indirect call, and every
one reads back with a first instance that is not its own: 6, 9, 12 and on, then 0 for the last. Before you open a
hint, say how many bytes an indexed indirect command is.

@fixit 82a

# Before you start

@outcome
Two apps whose draws are read from a buffer, on your framework, and `RunApps` checks both. App A is a field of houses
seen from above: a compute pass decides what stands on each of 144 plots and writes how many houses of each kind there
are straight into the commands, and three indirect draws, one a kind, draw whatever it counted; the CPU never learns
the numbers. App B is a city skyline at dusk: 64 buildings and the ground, 65 commands, drawn by one call. In both,
every shape comes from one shared pool of vertices and indices, and each command says which part of it to draw.
Measured first, on the course's GPU: a triangle and a [[quad]] from one pool, the two mistakes a command can make in
choosing, the same with an index buffer, and a count read from a buffer.

**Time:** about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen
steps over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One pool, many shapes {background}

A scene's meshes can share one vertex buffer, each mesh a range of it. A draw then says which range: `firstVertex`
where it begins, `vertexCount` how many. In the vertex shader, `gl_VertexIndex` already counts from `firstVertex`, so a
shader that reads the pool at `gl_VertexIndex` reads the draw's own vertices without knowing which they are. And
`gl_InstanceIndex` is the draw's `firstInstance` (Lesson 82): its number. With the commands in a buffer, one call
draws every mesh, each from its own range.

@figure pool

## Step 2 · Measured: a triangle and a quad from one pool {background}

A pool of nine vertices in the shader: a triangle at 0 to 2, a [[quad]] at 3 to 8, two triangles. Draw i goes in quadrant i
of a 64 by 64 target, its red channel i + 1, so the pixels say which draw covered them. One `vkCmdDrawIndirect` of four
commands, then the quads' commands wrong two ways (`renders/measure83.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out`; the validation layer is 1.4.357, `renders/features.out`):

@terminal renders/make.out 1-12

Right, the triangles covered 338 pixels and the quads 676, twice as many. With the quads' `firstVertex` 0, each [[quad]]
read the triangle and the [[quad]]'s first half: 455 pixels, a triangle with half a square attached. With `vertexCount` 3,
each [[quad]] stopped after its first triangle: 351. Both were drawn, in the right place and colour, and the layer said
nothing: a command that points at the wrong vertices is still a valid command.

## Step 3 · Measured: the same with an index buffer {background}

Indexed, the index buffer is shared too: 0 1 2 for the triangle, then the [[quad]]'s six indices counted from its own first
vertex, 0 to 5. A command says where its indices begin, `firstIndex`, and what to add to each, `vertexOffset`:

@terminal renders/make.out 13-22

@figure indexed

Two numbers, and each gives a different wrong shape when it is wrong: `vertexOffset` 0 drew vertices 0 to 5, the same
455 pixels as Step 2's wrong `firstVertex`; `firstIndex` 0 read 0 1 2 0 1 2, the triangle's indices and then the
[[quad]]'s first three, each plus 3: vertices 3, 4, 5 twice, half the [[quad]], 351. An
index counted from its mesh's own first vertex is what lets the same index data serve wherever the mesh lands in the
pool.

## Step 4 · Measured: a count read from a buffer {background}

`vkCmdDrawIndirectCount`, Vulkan 1.2's `drawIndirectCount` feature: the number of draws read from a second buffer, up
to a `maxDrawCount` given in the call. The four commands, a count of 4, of 2, and of 9:

@terminal renders/make.out 23-32

A count of 2 drew the first two commands and left the other two quadrants empty; a count of 9 drew 4, no more than
`maxDrawCount`. A compute pass can write commands (Lesson 82, Step 4), and it can write their number too, into the
buffer this call reads its count from: the GPU decides how many draws there are, as well as what they are.

## Step 5 · Two apps: a village the GPU counts, a skyline in one call {background}

Steps 1 to 4 hold the lesson's ideas: shapes that share one pool, each draw a command that names its part of it; and
numbers in those commands, even their number, written by the GPU. The two apps take one each as their centre.

**App A, a field of houses.** A village seen from above: 144 plots, 12 by 12, and on each a cottage, a barn, a tower
or nothing. What stands where is decided on the GPU, by a compute pass that looks at every plot once. For each house
it adds one to its kind's count, and the count it adds to is the `instanceCount` of that kind's draw command, in the
buffer the draw will read. Then three indexed indirect draws, one a kind, each draw as many [[instances]] of its house
as the pass counted: 49 cottages, 32 barns and 11 towers for the README's seed, numbers the CPU never sees. Which plot
each [[instance]] stands on comes from a list the pass fills beside the counts, one list a kind, found through the
command's `firstInstance`:

@figure counts

Step 4's `vkCmdDrawIndirectCount` reads the number of draws from a buffer. This app's GPU-written number sits one
level down, in the commands themselves, and needs nothing but `vkCmdDrawIndexedIndirect`: three calls of one command
each, so the app does not even ask for `multiDrawIndirect`. The three houses are Step 3's pool: one vertex buffer, one
index buffer, a `firstIndex` and a `vertexOffset` for each. The app needs two older lessons on the way.
[Lesson 55](lesson:55): 144 plots in groups of 64 are 3 groups, 192 invocations, and the 48 past the last plot must do
nothing. [Lesson 22](lesson:22): each house is a few triangle strips in one 16-bit index buffer, cut by the restart
index, and each face has one flat colour, taken from the vertex that provokes its triangles. A census beside the field
draws each count as a bar, because a check can only read a picture.

**App B, a city skyline.** A city at dusk, 64 buildings on a dark ground: boxes at the edge, towers with a setback
further in, spires in the middle. Every one of them is a command, 65 with the ground's, and the whole city is one
call, `vkCmdDrawIndexedIndirect` with a `drawCount` of 65: Lesson 82's many draws from one call, with Step 3's pool
behind them. A command chooses a shape, one of four meshes, by its `firstIndex`, `indexCount` and `vertexOffset`, and
a building, by its `firstInstance`, which the vertex shader uses to find the building's place, size and colour in a
table:

@figure multidraw

Buildings stand in front of one another, so the app needs a depth test ([Lesson 21](lesson:21#step-19), Step 19),
with a projection whose depth runs from 0 to 1 and whose y, which points up, is turned over by the viewport
([Lesson 24](lesson:24)); and a skyline is all edges, so it is drawn with four samples a pixel and resolved
([Lesson 45](lesson:45)).

A different thing with a similar name: the extension `VK_EXT_multi_draw` adds calls that take many draws as an array
from the CPU, `vkCmdDrawMultiEXT` and its indexed twin. The course's GPU has it (`renders/features.out`); neither app
uses it. "Multi-draw" in this lesson is the indirect kind: many commands, in a buffer, read by one call.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). Everything was measured with validation layer 1.4.357 on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), with the framework's own messenger: it logs what the layer
reports and lets the call go on to the GPU. App A has 14 checks of the
picture and one of its shader, App B six of the picture:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 83 | every command's `firstInstance` 0 | stage 5, 12 of 14 | every house a plot of its own; a barn's silo |
| a02 | 83 | the shader writes each plot at its slot alone | stage 5, 10 or 11 of 14 | a plot of its own, the silo, the tower's west face; in one run of two, the last row |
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
| a14 | 55 | the plot from `gl_LocalInvocationID` | stage 5, 7 of 14 | seven: two counts too large, one too small, a plot of its own, the cottages of plots 100 and 132 |
| a21 | 55 | one group dispatched | stage 5, 7 of 14 | the three "counts all", a plot of its own, the cottages of plots 100 and 132 |
| a15 | 22 | the roof's colours as if the last vertex provoked | stage 5, 12 of 14 | the south roof; a plot of its own (the field is brighter) |
| a16 | 22 | the colour not `flat` | stage 5, 12 of 14 | the north roof; a plot of its own (the field is darker) |
| a17 | 22 | primitive restart off | stage 5, 11 of 14 | the north roof, the restart index, a plot of its own |
| a18 | 22 | a triangle list, restart still on | stage 4, exit code 1 | your Lesson 22 rule in `Validate` |
| a19 | 22 | the indices bound as 32-bit | stage 5, 8 of 14 | the six that read a house: none is drawn |
| a22 | 22 | the builder's default culling kept | stage 5, 8 of 14 | the same six: only the barns' roofs are drawn |
| b01 | 83 | a `drawCount` of 1 | stage 5, 2 of 6 | the far buildings, the spire, the tower, the edge: only the ground |
| b02 | 83 | a stride of 16 | stage 4 | a validation error at the call |
| b03 | 83 | every building's `firstInstance` 0 | stage 5, 2 of 6 | the same four: every building drawn as the ground |
| b04 | 83 | the device without `multiDrawIndirect` | stage 4, exit code 1 | the app's own check |
| b05 | 83 | the spires' commands with the box's indices | stage 5, 5 of 6 | the spire's point |
| b06 | 83 | the commands farthest first | passes, 6 of 6 | none |
| b16 | 83 | the commands read by `vkCmdDrawIndirect` | stage 5, 1 of 6 | all but the sky |
| b07 | 21 | the depth test off | stage 5, 3 of 6 | the tower that hides a spire, the far buildings, the spire |
| b08 | 21 | the depth buffer cleared to 0 | stage 5, 1 of 6 | all but the sky: nothing is drawn |
| b09 | 21 | the rendering without its depth attachment | stage 5, 3 of 6 | the same three as b07: the test is off, and the layer says nothing |
| b10 | 24 | the viewport not turned over | stage 5, 0 of 6 | all six: the city hangs from the top |
| b11 | 24 | `glm::perspectiveRH_NO`, OpenGL's depth | passes, 6 of 6 | none |
| b15 | 24 | the viewport's depths from 1 to 0 | stage 5, 2 of 6 | the tower, the far buildings, the spire, the edge |
| b12 | 45 | one sample a pixel, no resolve | stage 5, 5 of 6 | the smoothed edge |
| b13 | 45 | the pipeline at one sample, the images at four | stage 4 | validation errors at the draw |
| b14 | 45 | the depth image at one sample | stage 4 | validation errors at the rendering and the draw |

The lessons are those each mistake belongs to: this lesson's (83), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Which checks fail says which number is wrong: a
`vertexOffset` of 0 costs the barn its silo, a `firstIndex` of 0 only the tower its west face, a `drawCount` of 1 the
whole city.

Two of the runs are races. With every `firstInstance` 0 (a01), or with every plot written at its slot alone (a02),
the three kinds of house write into one list at the same time, and which plot each slot keeps depends on the order
the invocations happened to run in. What cannot vary is how many plots get a house: at most 49 of the 92, which
"Every house has a plot of its own" reads from the whole field: a mean brightness of 0.4825, where the check allows
0.4746 to 0.4766, in all three runs of a01 that are recorded. Which other checks fail can differ from run to run: a02 was run twice, and failed four checks once and
three once.

Three kinds of mistake are caught at stage 4, whatever the picture does. In the first two the layer reports, the
call still reaches the GPU, the frame is drawn and captured, and then the framework counts the layer's errors and
ends the run with exit code 1. So those runs have a picture too, and each was compared with the finished app's, pixel
by pixel, and checked as stage 5 would have checked it (`renders/compare.sh`, `renders/compare.out`):

- **A barrier left out** (a07 to a09): the layer's synchronization validation reports the hazard, and 0 of the
  picture's 262,144 pixels differ, because this GPU runs one command after another. All 14 checks of the picture
  would pass: only stage 4 catches these.
- **A call the device may not make.** One call of three commands without `multiDrawIndirect` (a10): 0 pixels differ,
  so this GPU drew all three commands all the same. A stride of 16 (b02): 54,643 pixels differ, and of the six
  checks only "The tallest spire has its point" would fail. The pipeline at one sample (b13): 8,353 differ, and only
  "A building's edge against the sky is smoothed" would fail. The depth image at one sample (b14): 161,674 differ,
  and five of the six would fail. Only the first leaves the picture alone, and no rule promises even that: Vulkan
  says nothing of what a call that breaks a rule draws.
- **A call the app itself refuses** before it records anything (a11, a20, b04, with Lesson 82's functions; a18, with
  your Lesson 22 rule): `Setup` fails, no frame is drawn, and the run ends with exit code 1.

Two changes pass, each for a reason measured and said where the code is written. The order of the commands (b06):
with a depth test the picture is the same to the pixel, farthest first or nearest first: 0 of 262,144 pixels differ
(`renders/compare.out`; Step 18). And OpenGL's depth
(b11): in this scene it only [[moves]] the near plane, and nothing is near enough to show it (Step 19).

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/83a/Source/` (new) | `main.cpp`, `Village.hpp`, `Village.cpp`, `Shaders/zoning.comp`, `Shaders/house.vert`, `Shaders/house.frag`, `Shaders/census.vert` | 8 to 14 |
| `Apps/83b/Source/` (new) | `main.cpp`, `Skyline.hpp`, `Skyline.cpp`, `Shaders/city.vert`, `Shaders/city.frag` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks, and the code
this lesson is not about and the checks depend on to the pixel: for App A the function that says what a plot holds,
for App B the four meshes and the fragment shader that lights the walls and their windows) and `expected.spec` (the
checks). Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 55](lesson:55) (the dispatch: `DispatchFor` rounds 144 plots up to 3 groups of 64,
  `ValidateDispatch` checks it, and the shader's bounds check keeps the 48 invocations past the last plot from zoning
  anything) and [Lesson 22](lesson:22) (triangle strips in one index buffer, cut by the restart index; each face's
  flat colour on its provoking vertex).
- App B uses [Lesson 21](lesson:21#step-19) (Step 19, the depth test: the nearer [[surface]] kept, whatever the order of
  the draws), [Lesson 24](lesson:24) (the flipped viewport for a projection with y up, and depth from 0 to 1) and
  [Lesson 45](lesson:45) (four samples a pixel in images of the app's own, resolved onto the target).

Both apps check their indirect calls with [Lesson 82](lesson:82)'s functions before they record them.

`RunApps 83` runs both apps, App A and then App B, each through the five stages; `RunApps 83a` runs only App A. Run
`RunApps.bat 83a` (Linux: `./RunApps.sh 83a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a field of grass {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Village.hpp` and `Village.cpp`. The class
`Apps::Village` makes a device that can run compute work and whose indirect commands may carry a first [[instance]]
other than 0; each frame, it clears the whole target to the grass and leaves it in the layout the framework expects.
Its input is the command line, which the framework reads; its result, a captured frame of one colour. A GPU without
the feature is not chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework
logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device for this app.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs
   the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16). Two things are asked of it. `ComputeOperations()`: a queue family that can
   also dispatch, for the zoning pass of Step 12 (drawing is asked for by default). And `drawIndirectFirstInstance`,
   required: each kind's command will carry a first [[instance]] of 0, 144 or 288 (Step 10), and without the feature
   every one must be 0 ([Lesson 82](lesson:82#step-1), Step 1).
3. **What is not asked for.** `multiDrawIndirect` lets one call read several commands. This app never needs it: its
   three draws are three calls of one command each (Step 13), so it also runs on a GPU without the feature. App B
   is the one that needs it.
4. **The grass is the clear.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `COLOR_ATTACHMENT_OPTIMAL`; then a rendering begins on it
   whose one colour attachment is cleared to the grass, `7BA05B`, and stored. For now the rendering holds no draw at
   all, and its clear paints the field; Step 13 puts the houses inside it.
5. **The layout the framework reads, and one submission.** After the rendering the target goes to its `FinalLayout()`;
   the frame's command buffer is begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Village.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Village`.
2. `Village.hpp`: the class `Village`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Village.cpp`: the constructor passes the name `"Village"` and a one-line brief to `App`. A constant for the
   grass, `0x7BA05Bu`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, then
   `Require()` of the member `drawIndirectFirstInstance` of `VkPhysicalDeviceFeatures`; return `CreateDevice` given
   that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Fill a `VkRenderingAttachmentInfo`: the target's view, that layout, load `VK_ATTACHMENT_LOAD_OP_CLEAR`, store
   `VK_ATTACHMENT_STORE_OP_STORE`, the clear value from `Common::Colour::FromHex()` of the grass, `AsClearValue()`.
   Fill a `VkRenderingInfo`: the target's `Area()`, one layer, that one attachment.
8. `vkCmdBeginRendering()`, then at once `vkCmdEndRendering()`.
9. Move the target on to its `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Village`, derived from `FRG::Framework::App`, in `Source/Village.hpp` and `Source/Village.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`drawIndirectFirstInstance` required | "If this feature is not enabled, the firstInstance member of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are provided to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0" (the specification, `VkPhysicalDeviceFeatures`). Measured, the device made without it: Step 10's own check stops `Setup`, "command 1: a firstInstance this GPU does not allow", and stage 4 shows exit code 1 (run a20).
`multiDrawIndirect` not asked for | the README: three calls of one command each. A device made without a feature may not use it: measured, one call of three commands on this device: the layer reports "drawCount (3) must be 0 or 1 if multiDrawIndirect feature is not enabled" (`VUID-vkCmdDrawIndexedIndirect-drawCount-02718`), the call goes on all the same (this GPU drew all three, and no pixel differs: `renders/compare.out`), the framework counts the layer's errors and ends the run with exit code 1, and stage 4 stops (run a10).
the target cleared to `7BA05B` by the rendering, stored | five checks read the grass, rgb(123, 160, 91): above each bar of the census, beside a cottage's roof, and below the field. `STORE`: the framework reads the target after the frame.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`).
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/zoning.comp`, which Step 11 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape. `Require` takes a pointer to a member,
`&VkPhysicalDeviceFeatures::drawIndirectFirstInstance`, and returns the set, so it chains after `ComputeOperations()`.
`Common::Colour` is in `Common/Colour.hpp`, `RunSteps` in `Framework/Steps.hpp`, `TransitionImage` in
`Resources/Image.hpp`, which `Framework/App.hpp` brings. The target's view is `frame.Target().View()`. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Village>(argc, argv)

Village(): App("Village", "A field of houses: zoned by a compute ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .Require(drawIndirectFirstInstance)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = VkRenderingAttachmentInfo: frame.Target().View(),
        COLOR_ATTACHMENT_OPTIMAL, CLEAR, STORE,
        Colour::FromHex(0x7BA05B).AsClearValue()
    rendering = VkRenderingInfo: frame.Target().Area(), 1 layer,
        1 colour attachment, &colour
    vkCmdBeginRendering(cb, &rendering)
    vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · The pool: three houses, as strips {think}

@job
`Village.hpp` and `Village.cpp` again: one more step of `Setup`, `"meshes"`. It makes the pool every draw reads from:
the three houses' vertices, one house after another, in one vertex buffer, and their indices, 16 bits each, in one
index buffer. Each house is three triangle strips with a restart index between them, and each face has one flat
colour. Its input is the README's table of faces; its result, two buffers kept as members: 40 vertices, 800 bytes, and
46 indices, 92 bytes. A buffer that cannot be made comes back as `HostBuffer`'s error.

@idea
1. **One pool, not three buffers.** Step 1: meshes share a vertex buffer and an index buffer, and a command names a
   mesh's part of each. So there is one list of vertices and one of indices, and each house is appended to both.
2. **Indices counted from the house's own first vertex.** Step 3: a command's `vertexOffset` is added to every index.
   So the cottage's, the barn's and the tower's indices each start again from 0, and the same index data would serve
   wherever the house landed in the pool. Step 10's commands say where each did land.
3. **Strips, cut by a restart.** A rectangle is a strip of four vertices: two triangles from four indices, where a list
   needs six ([Lesson 22](lesson:22#step-2), Step 2). Several strips fit in one draw when the index `0xFFFF`, the
   restart index of 16-bit indices, ends one and lets the next index start another
   ([Lesson 22](lesson:22#step-6), Step 6). Each house is its shadow, a restart, its roof, a restart, its third part.
   The shadow comes first because, with no depth test, what is drawn later lands on top: the roof covers the shadow
   where they overlap.
4. **A face's colour sits on the vertex that provokes its triangles.** The colour will reach the fragment shader
   `flat` (Step 13), so each triangle takes it from one vertex, its provoking vertex: in a strip, triangle i takes
   vertex i's ([Lesson 22](lesson:22#step-4), Step 4). The cottage's roof is six vertices: 0 and 1 on the north eave,
   2 and 3 on the ridge, 4 and 5 on the south eave. Triangles 0 and 1 are the north face, so vertices 0 and 1 carry the
   north colour. Triangles 2 and 3 are the south face, so vertices 2 and 3, the ridge, carry the south colour, although
   the north face touches them too. Vertices 4 and 5 provoke nothing.
5. **The tower: a strip round three faces, and one face alone.** Seen from above, the pyramid is four triangles that
   meet at the apex. The strip north-west corner, north-east corner, apex, south-east corner, south-west corner makes
   the north, east and south faces, provoked by the first three vertices: the apex carries the south face's colour.
   The west face would need the north-west corner again, so it is a strip of its own, three vertices after a restart.
6. **Two buffers, filled on the CPU.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible
   buffer and writes a span into it: the vertices with vertex-buffer usage, the indices with index-buffer usage.

@figure strips

@plan
1. `Village.cpp`: a constant for the restart index, `0xFFFFu`, a `uint16_t`.
2. A small function that makes one `Common::Vertex2DColour` from x, y and a colour in hex:
   `Common::Colour::FromHex()` of it, `AsVec3()`.
3. A struct `Mesh` of two vectors, the vertices and the `uint16_t` indices; a function `Houses` that returns the three
   of them, cottage, barn, tower.
4. In `Houses`, each house from the README's table: the shadow's four vertices; the roof's strip, each face's colour on
   the vertices that provoke its triangles; the third part. Its indices: the shadow's, the restart index, the roof's,
   the restart index, the third part's, all counted from the house's own first vertex.
5. `Village.hpp`: a function `MakeMeshes`, and two members, `vertices_` and `indices_`, each an optional
   `FRG::Resources::Buffer`.
6. `MakeMeshes`: append every house's vertices to one vector and its indices to another; `HostBuffer` of the vertices
   with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, moved into `vertices_`; `HostBuffer` of the indices with
   `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`, moved into `indices_`. Return the first error.
7. `Setup`: the step `"meshes"`, after `"device"`.

@rules
the houses in the order cottage, barn, tower, in one vertex buffer and one index buffer; each house's indices counted from its own first vertex | Step 10's commands name each house's part of the pool in this order, and add its `vertexOffset` to every index (Step 3). Measured, what happens when a command names the wrong part: Step 10.
each house three strips, shadow, roof, third part, with `0xFFFF` between two strips | the pipeline of Step 13 draws strips with primitive restart, and for 16-bit indices the restart index is `0xFFFF` (Lesson 22, Step 6). Measured, in Step 13.
each face's colour on the vertex that provokes its triangles: in a strip, vertex i for triangle i | Lesson 22, Step 4. Measured, the cottage's roof coloured as if the last vertex of a triangle provoked it, the two ridge vertices given the north colour: the south face comes out in the north colour, and "A cottage's south roof takes the south colour" fails; the whole field is brighter for it, so "Every house has a plot of its own" fails with it, 12 of 14 (run a15).
the positions and colours of the README's table, each colour stored as it is | the checks read the faces' pixels exactly: rgb(217, 100, 74) and rgb(168, 67, 47) on a cottage's roof, rgb(74, 74, 74) on its chimney, rgb(216, 210, 196) on a silo, rgb(95, 120, 152) on a tower's west face.
the indices `uint16_t` | Step 13 binds them as `VK_INDEX_TYPE_UINT16`: two bytes an index.

@checks Still stage 3: the shader is Step 11's.

@hint
`Common::Vertex2DColour` is in `Common/Vertices.hpp`: a `glm::vec2` and a `glm::vec3`, 20 bytes. `HostBuffer` takes
the device, the allocator, a `std::span` of the data, the usage and a name for the debugger; it returns a `Result`,
and `MoveInto` puts its buffer into the optional member. For the cottage's roof, write the six positions first, north
eave, ridge, south eave, each pair from west to east; then ask of each triangle which vertex comes first in it. The
trap: the ridge's colour is the south face's, not the north's.

@pseudo
kRestart = 0xFFFF (uint16_t)
V(x, y, hex) = Vertex2DColour{(x, y), Colour::FromHex(hex).AsVec3()}
Mesh = { vertices: Vertex2DColour..., indices: uint16_t... }

Houses() -> three Meshes:
  cottage.vertices = the shadow's 4 corners, colour shadow
      then the roof: (0.15, 0.2) N, (0.85, 0.2) N,
                     (0.15, 0.5) S, (0.85, 0.5) S,
                     (0.15, 0.8) S, (0.85, 0.8) S
      then the chimney's 4 corners, colour chimney
  cottage.indices = 0 1 2 3, R, 4 5 6 7 8 9, R, 10 11 12 13
  barn: the same shape of data; its roof's strip runs west to east:
      (0.1, 0.3) W, (0.1, 0.7) W, (0.5, 0.3) E, (0.5, 0.7) E,
      (0.9, 0.3) E, (0.9, 0.7) E; then the silo
  tower.vertices = the shadow's 4 corners
      then (0.2, 0.2) N, (0.8, 0.2) E, (0.5, 0.5) S,
           (0.8, 0.8) S, (0.2, 0.8) S
      then the west face: (0.2, 0.8) W, (0.2, 0.2) W, (0.5, 0.5) W
  tower.indices = 0 1 2 3, R, 4 5 6 7 8, R, 9 10 11

MakeMeshes:
    for each mesh of Houses(): append its vertices, append its indices
    vertices_ = HostBuffer(Device(), Allocator(), vertices,
                           VERTEX_BUFFER, "vertices")
    indices_  = HostBuffer(Device(), Allocator(), indices,
                           INDEX_BUFFER, "indices")

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the pool is first made at Step 11.

## Step 10 · The commands, the lists of plots, and their set {think}

@job
`Village.hpp` and `Village.cpp` again: two more steps of `Setup`, `"commands"` and `"set"`. `"commands"` writes the
three indexed indirect commands, one a kind of house, each naming its house's part of the pool and its own list of
plots, with no [[instances]] yet; checks each call as it will be made; and makes two buffers, the commands' and the
lists of plots. `"set"` makes the one descriptor set through which the compute pass and both vertex shaders reach the
two buffers. Inputs: the three houses of Step 9. Results: the buffers and the set, as members. A call the device would
refuse is a failure of `Setup`, `NotSupported`, with the sentence that says why; a buffer, a [[layout]] or a set that
cannot be made comes back as it was.

@idea
1. **One command a kind, pointing into the pool.** Walk the houses in the pool's order and keep two running sums: the
   indices so far and the vertices so far. A house's `firstIndex` is the first sum and its `vertexOffset` the second
   (Step 3); its `indexCount` is all its indices, restart indices included. That gives {16, 0, 0, 0, 0} for the cottage,
   {16, 0, 16, 14, 144} for the barn and {14, 0, 32, 28, 288} for the tower.
2. **No [[instances]] yet.** The second field, `instanceCount`, is written as 0: how many houses of each kind there are is
   what the compute pass will decide (Step 12). A command of 0 [[instances]] is a valid command that draws nothing.
3. **A list of plots for each kind, found by `firstInstance`.** [[Instance]] i of a draw has `gl_InstanceIndex` equal
   to the command's `firstInstance` plus i ([Lesson 08](lesson:08#step-2), Step 2: "`firstInstance`, then one more for
   each copy"). With a `firstInstance` of 0, 144 and
   288, each kind's [[instances]] read their own run of 144 entries of one buffer: room for a village of nothing but
   that kind.
4. **Checked before anything is recorded.** Once a first [[instance]] is in a buffer, the layer's default checks do
   not see it ([Lesson 82](lesson:82#step-2), Step 2). So each call is checked as it will be made:
   `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8) of one command at byte 20 k of a 60-byte buffer, and
   `FirstInstanceViolations` ([Lesson 82](lesson:82#step-9), Step 9) of the three first [[instances]]. Both take the
   limits `QueryIndirectLimits` reads from the GPU ([Lesson 82](lesson:82#step-7), Step 7), with each feature kept
   only if this device was made with it: `Features()`, the set `CreateDevice` was given, says so with `IsEnabled`.
5. **Three users, three usages.** The commands' buffer is read by the draws as commands (indirect buffer), added to
   by the zoning shader and read by the census (storage buffer), and set back to 0 by a fill each frame (transfer
   destination). `HostBuffer` writes the three commands into it.
6. **The lists: a buffer nobody fills on the CPU.** 3 × 144 `uint`s of storage, made with `BufferBuilder`
   ([Lesson 15](lesson:15#step-10), Step 10) and left as it is: the GPU writes it before it reads it.
7. **One set for both.** A set layout of two storage buffers, bindings 0 and 1, for the compute and the vertex stages
   ([Lesson 30](lesson:30#step-11), Step 11); an allocator of one set ([Lesson 30](lesson:30#step-18), Step 18); the
   set written with the two buffers ([Lesson 31](lesson:31#step-11), Steps 11 and 13).

@figure counts

@plan
1. `Village.cpp`: constants for the 144 plots, the 3 kinds, and the stride, the size of a
   `VkDrawIndexedIndirectCommand`.
2. `Village.hpp`: the functions `MakeCommands` and `MakeSet`; the members `commands_` and `plots_`, optional buffers,
   `setLayout_`, an optional `FRG::Descriptors::DescriptorSetLayout`, `sets_`, an optional
   `FRG::Descriptors::DescriptorAllocator`, and `set_`, a `VkDescriptorSet`.
3. `MakeCommands`: for each house of `Houses()`, in order, one command: its index count, `0u` [[instances]], the indices
   before it, the vertices before it, and the kind times the plots.
4. The limits: `QueryIndirectLimits()` of the device's `PhysicalHandle()`; then `multiDrawIndirect` and
   `drawIndirectFirstInstance` each kept only if `IsEnabled()`, asked of `Features()` for that member, is true.
5. The usage: `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and
   `VK_BUFFER_USAGE_TRANSFER_DST_BIT`. For each kind k: `ValidateIndirectDraw()` of the three commands' bytes, the
   usage, the offset k times the stride, one draw, the stride and the stride again as the command's size, and the
   limits; if it returns any sentence, return `Failed` with `ErrorCode::NotSupported` and the first.
6. Copy each command's first instance into a `VkDrawIndirectCommand`, which is what `FirstInstanceViolations()` takes;
   if it names a command, return `Failed` with `ErrorCode::NotSupported` and "command k: a firstInstance this GPU does
   not allow", k the first it named.
7. `HostBuffer` of the three commands with that usage, moved into `commands_`; `BufferBuilder` of three times the
   plots times the size of a `uint32_t`, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, built and moved into `plots_`.
8. `MakeSet`: `DescriptorSetLayoutBuilder` with bindings `0` and `1`, each a `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` for
   the compute and vertex stages; `DescriptorAllocatorBuilder` for one set of two storage buffers; `Allocate()` the set;
   `DescriptorWriter` writes the commands' buffer at binding `0` and the lists at binding `1`, each whole, and updates
   the set.
9. `Setup`: the steps `"commands"` and `"set"`, after `"meshes"`.

@rules
== The commands
command k: its house's `indexCount`, restart indices included; `firstIndex` the indices before it; `vertexOffset` the vertices before it | Step 3: `firstIndex` says where in the index buffer, `vertexOffset` is added to each index. Measured, every `vertexOffset` 0: barns and towers are drawn from the cottage's vertices, and "A barn has its silo" and "A tower shows its west face" fail, with "Every house has a plot of its own", 11 of 14 (run a04). Every `firstIndex` 0: the barn's indices are the cottage's, number for number, so the barns come out right; the tower reads the cottage's first 14 indices in place of its own, and the cottage's second strip is one vertex longer than the tower's: the two indices left after it make no triangle, the west face is not drawn, and "A tower shows its west face" fails, 13 of 14 (run a05).
`instanceCount` written as 0 | the count is the compute pass's to write (Step 12); until then the command draws nothing.
`firstInstance` of command k: k × 144 | each kind's list of plots starts there, and `gl_InstanceIndex` counts from it. Measured, every `firstInstance` 0: the three kinds write into one list of 49 slots and read it back, so at most 49 of the 92 houses keep a plot, and "Every house has a plot of its own" fails: the field's mean brightness is 0.4825, where the check allows 0.4746 to 0.4766. Which houses are lost is a race between the invocations; in the three runs recorded the barn of plot 3 was one of them, 12 of 14 (run a01).
== The checks before the buffer
each call checked with `ValidateIndirectDraw` as it will be made: one command at byte 20 k, stride 20, in 60 bytes of that usage | the layer checks the same at the call; the app's check comes before anything is recorded, and says why in words. Measured, the usage without the indirect bit: `Setup` fails with "the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (VUID-vkCmdDrawIndexedIndirect-buffer-02709)", and stage 4 shows exit code 1 (run a11).
the limits' two features each kept only if `Features().IsEnabled` says the device was made with it | "For a device made without one of them, set it false in the IndirectLimits passed on, or ValidateIndirectDraw passes a call the layer reports" (`Commands/IndirectCommands.hpp`, `QueryIndirectLimits`). The course's GPU has both features, and this device is made with one.
`FirstInstanceViolations` of the three first [[instances]], before the buffer is made | without `drawIndirectFirstInstance` every first [[instance]] must be 0 (Step 8's rule), and the layer's default checks do not see one in a buffer (Lesson 82, Step 2). Measured: run a20, Step 8.
== The buffers and the set
the commands' buffer: indirect buffer, storage buffer and transfer destination | "buffer must have been created with the VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT usage flag set" (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`); a storage buffer in a set needs storage usage; and Step 12's fills need "dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set" (`VUID-vkCmdFillBuffer-dstBuffer-00029`).
the lists: 3 × 144 `uint`s, storage buffer | a kind's list must hold every plot, if every plot held that kind; the zoning shader writes it and the houses' vertex shader reads it.
the set: binding 0 the commands, binding 1 the lists, storage buffers, for the compute and vertex stages | the three shaders declare them so (Steps 11, 13 and 14), and a binding a stage uses must name that stage in the [[layout]].

@checks Still stage 3.

@hint
`ValidateIndirectDraw`, `FirstInstanceViolations` and `QueryIndirectLimits` are in `Commands/IndirectCommands.hpp`;
the descriptor builders, the allocator and the writer come with `Descriptors/DescriptorSetLayout.hpp`.
`Features().IsEnabled` takes a pointer to a member, as `Require` did. `WriteBuffer` takes the binding, the buffer's
`Handle()`, an offset, a size (`VK_WHOLE_SIZE`) and the type. `Failed` makes the error to return, from an `ErrorCode`
and a sentence. The trap: `FirstInstanceViolations` takes `VkDrawIndirectCommand`s, four fields, and yours have five:
copy the first [[instances]] over, do not cast.

@pseudo
kPlots = 144; kKinds = 3
kStride = sizeof(VkDrawIndexedIndirectCommand)        (20)

MakeCommands:
    firstIndex = 0; vertexOffset = 0; kind = 0
    for each mesh of Houses():
        commands += { mesh's index count, 0, firstIndex,
                      vertexOffset, kind * kPlots }
        firstIndex += mesh's index count
        vertexOffset += mesh's vertex count; kind += 1
    limits = QueryIndirectLimits(Device().PhysicalHandle())
    limits.multiDrawIndirect &&= Features().IsEnabled(multiDrawIndirect)
    limits.drawIndirectFirstInstance &&=
        Features().IsEnabled(drawIndirectFirstInstance)
    usage = INDIRECT_BUFFER | STORAGE_BUFFER | TRANSFER_DST
    for k from 0 to 2:
        problems = ValidateIndirectDraw(kKinds * kStride, usage,
                       k * kStride, 1, kStride, kStride, limits)
        if any: return Failed(NotSupported, the first)
    firsts = each command as VkDrawIndirectCommand
             { indexCount, instanceCount, 0, firstInstance }
    bad = FirstInstanceViolations(firsts, limits)
    if any: return Failed(NotSupported, "command " + the first +
                          ": a firstInstance this GPU does not allow")
    commands_ = HostBuffer(Device(), Allocator(), commands, usage,
                           "commands")
    plots_ = BufferBuilder: size kKinds * kPlots * 4, STORAGE_BUFFER,
             "plots"; Build(Device(), Allocator())

MakeSet:
    setLayout_ = DescriptorSetLayoutBuilder:
        binding 0, STORAGE_BUFFER, COMPUTE | VERTEX
        binding 1, STORAGE_BUFFER, COMPUTE | VERTEX; Build(Device())
    sets_ = DescriptorAllocatorBuilder: SetSetsPerPool(1),
        SetDescriptorsPerSet(STORAGE_BUFFER, 2); Build(Device())
    set_ = sets_->Allocate(*setLayout_)
    DescriptorWriter: WriteBuffer(0, commands_, whole, STORAGE_BUFFER),
        WriteBuffer(1, plots_, whole, STORAGE_BUFFER); Update(set_)

@mine

@seen Still stage 3. Nothing of this step shows until the shader is there.

## Step 11 · The zoning shader {think}

@job
`Shaders/zoning.comp`, new: the compute shader that plans the village. One invocation looks at one plot, decides with
the README's `KindOf` what stands on it, and, if it is a house, adds one to its kind's count, inside the command, and
writes the plot into its kind's list. Its inputs are the invocation's number, the seed in a push constant, and the
commands; its results, the three counts and the three lists. Nothing in it can fail; an invocation with no plot of its
own must change nothing.

@idea
1. **One invocation a plot, in groups of 64.** The shader's local size is 64, and 144 plots need 3 groups, 192
   invocations ([Lesson 55](lesson:55#step-3), Step 3). `gl_GlobalInvocationID.x` numbers them 0 to 191 across the
   groups: that is the plot. The last 48 have no plot, so the first thing an invocation does is leave when its number
   is 144 or more.
2. **The commands, as the shader sees them.** A `VkDrawIndexedIndirectCommand` is five numbers of 4 bytes. A GLSL
   struct of `uint`, `uint`, `uint`, `int`, `uint`, in a `std430` block, has the same 20 bytes in the same places, so
   `commands[k].instanceCount` is the very word the draw will read as command k's count.
3. **A count that many add to at once.** Invocations run at the same time. `count = count + 1` is a read, an add and a
   write, and two invocations that read the same count both write the same new one: a house is lost. `atomicAdd`
   does the three as one step ([Lesson 57](lesson:57#step-8), Step 8), and returns the count as it was before: a number
   no other house of that kind gets.
4. **That number is the house's slot.** The kind's list starts at entry `firstInstance`, which the shader reads from
   the command itself, and the house's plot goes into entry `firstInstance` plus the slot. Slots 0 to count - 1 are
   each written once, by whichever invocations got there in whatever order: the list has no order, and needs none,
   since every house of a kind is drawn the same way.
5. **One place says where a list starts.** The draw reads its list from `firstInstance` (Step 13) and the shader fills
   it from `firstInstance`: the same field of the same command, so the two cannot disagree.

@plan
1. `Shaders/zoning.comp`: GLSL version 450; a local size of 64 in x.
2. A struct `Command` of the five fields of an indexed indirect command, in order: `indexCount`, `instanceCount`,
   `firstIndex`, `vertexOffset` (the one `int`), `firstInstance`.
3. At set 0, binding 0, a `std430` buffer block holding `commands`, an array of 3 of them; at binding 1, a `std430`
   buffer block, write-only, holding `plots`, an array of `uint` with no size given.
4. A `push_constant` block with one `uint`, `seed`.
5. The README's block: the constants, `Hash` and `KindOf`, copied as they are.
6. `main`: the plot is `gl_GlobalInvocationID.x`; return if it is `kPlots` or more.
7. The kind is `KindOf()` of the plot and the seed; return if it is `kNothing`.
8. The slot is what `atomicAdd()` returns, adding `1u` to the kind's `instanceCount`.
9. Write the plot into `plots` at the kind's `firstInstance` plus the slot.

@rules
the local size 64 in x, and the plot `gl_GlobalInvocationID.x` | Step 12 dispatches groups of 64, and the global number runs on from group to group. Measured, the plot taken from `gl_LocalInvocationID.x`, the place in the group: every group zones plots 0 to 63 again, so the first 64 plots are counted three times and the rest never, and seven checks fail, 7 of 14 (run a14).
return when the plot is 144 or more | 3 groups are 192 invocations (Lesson 55, Step 3: "a shader without one is a bug no count can fix"). Measured, without it: invocations 144 to 191 zone plots that do not exist, five cottages and ten barns too many, a barn is drawn below the field, and "The census counts no more than 49 cottages", "... 32 barns" and "Nothing is built past the last plot" fail, 11 of 14 (run a13).
the count added to with `atomicAdd`, and its result the slot | stage 3 requires `OpAtomicIAdd` in the compiled shader. Measured, a read and then a write: stage 3 stops, "OpAtomicIAdd does not appear in the compiled shader" (run a06).
the plot written at `commands[kind].firstInstance` plus the slot | the kind's [[instances]] read from there (Step 13). Measured, written at the slot alone: the three kinds write over one another in the first list, the barns' and the towers' lists are never written, and "Every house has a plot of its own", "A barn has its silo" and "A tower shows its west face" fail. It is a race, as run a01 is (Step 10): of two runs recorded, one lost the cottage of the last row as well, 10 of 14 and 11 of 14 (run a02).
the struct's five fields in the order of `VkDrawIndexedIndirectCommand`, in a `std430` block | `instanceCount` must be the 4 bytes at byte 4 of each 20, where `vkCmdDrawIndexedIndirect` reads it, and `firstInstance` those at byte 16. Checked only by reading it: no run here changed the order.
`Hash` and `KindOf` as the README gives them | which plot holds what decides every pixel the checks read: 49 cottages, 32 barns and 11 towers with seed 83.

@checks From this step on the spec's shader is there: stage 3 passes, the app runs, and stage 5 reads the picture. The picture is still Step 8's grass, so the checks that expect grass pass.

@hint
In GLSL, `layout(local_size_x = 64) in;` sets the group; `layout(std430, set = 0, binding = 0) buffer Name { ... };`
declares a block the shader may read and write, and `writeonly` before `buffer` promises it only writes.
`atomicAdd(counter, 1u)` works on a `uint` (or `int`) inside a buffer block, and returns its old value. The trap: the
two `return`s come before the `atomicAdd`; an invocation that adds first and checks afterwards has already counted a
house that is not there.

@pseudo
#version 450
local size: 64 in x
struct Command { uint indexCount; uint instanceCount; uint firstIndex;
                 int vertexOffset; uint firstInstance; }
set 0, binding 0, std430 buffer:            Command commands[3]
set 0, binding 1, std430 writeonly buffer:  uint plots[]
push constant: uint seed
(the README's constants, Hash and KindOf)

main:
    plot = gl_GlobalInvocationID.x
    if plot >= kPlots: return
    kind = KindOf(plot, seed)
    if kind == kNothing: return
    slot = atomicAdd(commands[kind].instanceCount, 1u)
    plots[commands[kind].firstInstance + slot] = plot

@mine

@seen The app runs for the first time: a field of grass. Five checks pass, the ones that expect grass; the nine that expect a house, a bar or the whole village fail, reading grass.

## Step 12 · The zoning pass, every frame {think}

@job
`Village.hpp` and `Village.cpp` again: the option `--seed`, one more step of `Setup`, `"zoning"`, and the first half
of the frame. `"zoning"` works out how many groups the 144 plots need, checks that dispatch against the device's
limits, logs it, and builds the compute pipeline from Step 11's shader. Each frame, before the rendering, the app sets
the three counts to 0, runs the pass, and makes the draws wait for what it wrote. Inputs: the seed, the set of Step 10.
Results: the counts and the lists, written on the GPU, new each frame, and the line `the zoning: 3 groups of 64 for 144
plots` in the log. A dispatch the device would refuse is a failure of `Setup`, `NotSupported`; a pipeline that cannot
be built comes back as it was.

@idea
1. **The groups, rounded up, and checked.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds 144 plots in
   groups of 64 up to 3. `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) holds the count and the local
   size against what `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10) read from the device, before
   anything is built.
2. **The pipeline.** `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-12), Steps 12 and 13) takes the shader by
   its path, the set's [[layout]], and a push-constant range of 4 bytes for the compute stage: the seed.
3. **The counts start from 0, on the GPU, every frame.** The shader only adds. Without a reset the second frame would
   start from the first frame's 49 and end at 98. `vkCmdFillBuffer` writes 4 bytes of 0 over each command's
   `instanceCount`, byte 4 of its 20: a transfer command in the frame's own command buffer, so it runs in its place
   among the frame's other commands. A fill is a transfer, so it goes before the rendering begins.
4. **First barrier: the fills, then the shader.** The shader reads and writes the counts the fills wrote.
   `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) makes the compute stage's storage reads and writes
   wait for the fills' transfer writes. A fill is a clear command: its stage is `CLEAR`.
5. **The pass.** The pipeline, the set at the compute bind point, the seed pushed, and one `vkCmdDispatch` of the
   groups.
6. **Second barrier: the shader, then two kinds of reader.** The draws read the commands' buffer as commands, at the
   `DRAW_INDIRECT` stage with the access `INDIRECT_COMMAND_READ`; and two vertex shaders read storage, the houses' the
   lists, the census's the counts. One barrier names both stages and both accesses after the compute stage's storage
   writes.

@figure frame_a

@plan
1. `Village.cpp`: a constant for the group's size, 64.
2. `Village.hpp`: the function `MakeZoning`; the members `seed_`, a `uint32_t` that starts at 83, `zoning_`, an
   optional `FRG::Pipelines::Pipeline`, and `groups_`, a `FRG::Pipelines::DispatchSize`.
3. The constructor: `AddOption` of `"seed"`, its help line, and `seed_`.
4. `MakeZoning`: `groups_` is `DispatchFor()` of the plots by 1 by 1, for groups of 64 by 1 by 1.
   `ValidateDispatch()` of the groups, that local size and `QueryComputeLimits()` of the device's `PhysicalHandle()`;
   a sentence back is `Failed` with `ErrorCode::NotSupported`.
5. Log at Info: "the zoning: 3 groups of 64 for 144 plots", from the numbers.
6. `ComputePipelineBuilder`: `SetShader()` of `ShaderPath()` of the shader's file, `AddDescriptorSetLayout()` of the
   set's [[layout]], `AddPushConstantRange()` for the compute stage, offset `0u`, the size of a `uint32_t`; built and moved
   into `zoning_`. `Setup`: the step `"zoning"`, after `"set"`.
7. `ExecuteIteration`, after the command buffer begins and before the target is touched: for each kind k,
   `vkCmdFillBuffer()` of the commands' buffer at k times the stride plus the offset of `instanceCount` in the
   structure, the size of a `uint32_t`, the value `0u`.
8. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` with `VK_ACCESS_2_TRANSFER_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
9. Bind `zoning_`; `vkCmdBindDescriptorSets()` at `VK_PIPELINE_BIND_POINT_COMPUTE` with the pipeline's `Layout()` and
   the set; `vkCmdPushConstants()` of the seed; `vkCmdDispatch()` of the groups.
10. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with
    `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and
    `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, with `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT` and
    `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.

@rules
== The dispatch
the groups from `DispatchFor`: 144 in groups of 64 is 3 | Lesson 55, Step 3: rounded down, the last items are never run. Measured, 144 / 64 as whole numbers, 2 groups: plots 128 to 143 are never zoned, two cottages and seven barns are missing, and "The census counts all 49 cottages", "... all 32 barns", "The last row of plots is zoned" and "Every house has a plot of its own" fail, 10 of 14 (run a12). Measured, one group whatever the plots: only plots 0 to 63 are zoned, and the three "counts all" checks fail with four more, 7 of 14 (run a21).
`ValidateDispatch` before the pipeline is built | Lesson 55, Step 11: a count or a local size above a limit is found before anything is recorded. The course's GPU allows this dispatch; no run here broke a limit.
== The counts, from 0
three `vkCmdFillBuffer`, 4 bytes of 0 at byte 20 k + 4 of the commands' buffer, each frame, before the dispatch | the shader only adds. Measured, without the fills: after the second frame the bars are 294, 192 and 66 rows tall, counts of 98, 64 and 22, twice the finished app's 147, 96 and 33 rows, and the three "counts no more than" checks fail, 11 of 14 (run a03; the rows: `renders/compare.out`). That is why the checks run two frames: after one, the picture is right with or without the fills, because `HostBuffer` wrote the counts as 0. Measured, the same run with `--frames 1`: 14 of 14 pass, and no pixel differs from the finished app's (`renders/compare.out`).
the fills outside the rendering, their offsets and sizes multiples of 4 | "This command must only be called outside of a render pass instance" (`VUID-vkCmdFillBuffer-renderpass`); "dstOffset must be a multiple of 4" (`VUID-vkCmdFillBuffer-dstOffset-00025`); "If size is not equal to VK_WHOLE_SIZE, size must be a multiple of 4" (`VUID-vkCmdFillBuffer-size-00028`). 20 k + 4 and 4 are.
== The barriers
after the fills: `CLEAR`, `TRANSFER_WRITE`, to `COMPUTE_SHADER`, `SHADER_STORAGE_READ` and `SHADER_STORAGE_WRITE` | nothing else makes the shader's adds wait for the fills' zeros. Measured, without it: the picture is the same on this GPU, which runs one command after another (0 of 262,144 pixels differ, `renders/compare.out`), and stage 4 stops on the layer's "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer ...[commands], which was previously written by vkCmdFillBuffer" (run a09).
after the dispatch: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, to `DRAW_INDIRECT` and `VERTEX_SHADER`, `INDIRECT_COMMAND_READ` and `SHADER_STORAGE_READ` | the draws read the counts as commands, and the vertex shaders read the lists and the counts as storage. Measured, without it: the same picture here (0 pixels differ, `renders/compare.out`), and stage 4 stops on three hazards: at `vkCmdDrawIndexedIndirect`, the indirect read of `commands` and the vertex stage's read of `plots`; at the census's `vkCmdDraw`, the vertex stage's read of `commands` (run a07). The layer names `vkCmdFillBuffer`, not the dispatch, as the earlier write of `commands`, and `vkCmdDispatch` as that of `plots`. That fits Lesson 82, Step 4: layer 1.4.357 goes by the shader's instructions, a store into the buffer, and the zoning shader stores into `plots` and changes the counts with `atomicAdd` alone. Measured, the barrier for the indirect read alone: stage 4 stops on the vertex stage's read of `plots`, and again no pixel differs (run a08).

@checks This step's barriers are checked at stage 4, not in the picture: the layer's synchronization validation reports each one left out (runs a07 to a09).

@hint
`DispatchFor`, `ValidateDispatch`, `QueryComputeLimits` and `ComputePipelineBuilder` are in `Pipelines/Compute.hpp`;
`RecordMemoryBarrier` is `FRG::Sync`'s, in `Sync/Sync.hpp`; the log needs `Core/Log.hpp`; `LogCategory()`,
the app's name, comes with `App`. `offsetof(VkDrawIndexedIndirectCommand, instanceCount)` is the 4. `AddOption` goes in the constructor's body: the framework parses the options before
`Setup`. The trap: the fills and the dispatch are not drawing commands, so all of this goes before
`vkCmdBeginRendering`.

@pseudo
kGroup = 64
Village(): ...; AddOption("seed", "Which village: ...", seed_)

MakeZoning:
    groups_ = DispatchFor({kPlots, 1, 1}, {kGroup, 1, 1})
    problems = ValidateDispatch(groups_, {kGroup, 1, 1},
                   QueryComputeLimits(Device().PhysicalHandle()))
    if any: return Failed(NotSupported, the first)
    log Info: "the zoning: " groups_.x " groups of " kGroup " for "
              kPlots " plots"
    zoning_ = ComputePipelineBuilder:
        SetShader(ShaderPath("Shaders/zoning.comp"))
        AddDescriptorSetLayout(*setLayout_)
        AddPushConstantRange(COMPUTE, 0, sizeof(uint32_t))
        Build(Device())

ExecuteIteration, after the begin:
    commands = commands_->Handle()
    for k from 0 to 2:
        vkCmdFillBuffer(cb, commands, k * kStride +
            offsetof(VkDrawIndexedIndirectCommand, instanceCount),
            sizeof(uint32_t), 0)
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE,
        COMPUTE_SHADER, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE)
    zoning_->Bind(cb)
    vkCmdBindDescriptorSets(cb, COMPUTE, zoning_->Layout(), 0, 1,
                            &set_, 0, nullptr)
    vkCmdPushConstants(cb, zoning_->Layout(), COMPUTE, 0,
                       sizeof(uint32_t), &seed_)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
        DRAW_INDIRECT | VERTEX_SHADER,
        INDIRECT_COMMAND_READ | SHADER_STORAGE_READ)
    (the target, the rendering: as before)

@mine

@seen The same picture as after Step 11, and the same five checks: the village is counted now, 49, 32 and 11, on the GPU, and nothing draws it yet.

## Step 13 · The houses: three draws, each from its own command {think}

@job
`Shaders/house.vert` and `Shaders/house.frag`, new, and `Village.hpp` and `Village.cpp` again: one more step of
`Setup`, `"houses"`, and the draws. The vertex shader places one vertex of one house: the vertex comes from the pool,
the plot from the kind's list at the [[instance]]'s number. The fragment shader writes the face's flat colour. The
pipeline draws strips with restart from Step 9's two buffers; and inside the rendering, three
`vkCmdDrawIndexedIndirect`, one command each, draw however many houses the pass counted. Inputs: the pool, the set,
the commands the GPU finished a moment ago. Result: the village. A pipeline that cannot be built comes back as it was.

@idea
1. **The shader does not know which house it draws.** Its vertex arrives through the pipeline's vertex input, chosen
   by the command's `firstIndex` and `vertexOffset` (Step 3). Its plot is `plots[gl_InstanceIndex]`, and
   `gl_InstanceIndex` counts from the command's `firstInstance`: [[instance]] i of the barns' draw reads entry
   144 + i. Nothing in the shader says cottage, barn or tower.
2. **From a plot to a pixel to clip space.** Plot p is column p % 12, row p / 12. The vertex is the plot's corner,
   `16 + 32 × (column, row)`, plus the house's vertex, in plot units, times 32. A 512-pixel target runs from -1 to 1,
   so the position is the pixel over 256, minus 1; y needs no turning over, since the plots count down the picture
   and so does Vulkan's y.
3. **Flat.** The colour goes out `flat` and comes in `flat`: every pixel of a triangle gets its provoking vertex's
   colour, unblended, which is what Step 9 arranged the colours for.
4. **The pipeline.** `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24): the two shaders;
   one vertex binding with the [[layout]] `Common::Vertex2DColour` describes; the topology a triangle strip, with
   primitive restart on ([Lesson 21](lesson:21#step-16), Step 16); no culling, because a strip's faces here are drawn
   whichever way they wind; the target's format; the set's [[layout]].
5. **Three calls, one command each.** Inside the rendering: the viewport and scissor
   ([Lesson 37](lesson:37#step-12), Step 12), the pipeline, the set at the graphics bind point, the vertex buffer and
   the index buffer ([Lesson 21](lesson:21#step-26), Step 26). Then for each kind k, `vkCmdDrawIndexedIndirect` of the
   commands' buffer at byte 20 k, 1 draw, stride 20. The CPU records the same three calls every frame, whatever the
   village; how much each draws is read on the GPU, from numbers the GPU wrote.

@plan
1. `Shaders/house.vert`: version 450; in, a `vec2` at location 0 and a `vec3` at location 1; the lists at set 0,
   binding 1, a `std430` buffer block, read-only, of `plots`, an array of `uint` with no size given; out, a flat `vec3` at location 0.
2. Its `main`: the plot is `plots` at `gl_InstanceIndex`; the pixel is 16 plus 32 times the sum of the plot's column
   and row and the vertex's position; `gl_Position` is the pixel over 256 minus 1, z 0, w 1; the colour passed on.
3. `Shaders/house.frag`: version 450; in, the flat `vec3` at location 0; out, a `vec4` at location 0: the colour,
   alpha 1.
4. `Village.hpp`: the function `MakeHouses` and the member `houses_`, an optional pipeline.
5. `MakeHouses`: a `GraphicsPipelineBuilder`; `AddShader()` of both files by `ShaderPath()`; `AddVertexBinding()` of
   binding `0u` with the stride of `Common::Vertex2DColour::Layout()`, and `AddVertexAttribute()` of each of its
   attributes; `SetTopology()` of `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`; `SetPrimitiveRestart()` on;
   `SetCullMode()` of `CullMode::None`; `SetColorFormat()` of `TargetFormat()`; the set's [[layout]]; built and moved into
   `houses_`. `Setup`: the step `"houses"`, after `"zoning"`.
6. `ExecuteIteration`, between `vkCmdBeginRendering()` and `vkCmdEndRendering()`: the frame's
   `SetViewportAndScissor()`; bind `houses_`; `vkCmdBindDescriptorSets()` at `VK_PIPELINE_BIND_POINT_GRAPHICS`;
   `BindAsVertexBuffer()` of the vertices; `BindAsIndexBuffer()` of the indices with `VK_INDEX_TYPE_UINT16`.
7. For each kind k: `vkCmdDrawIndexedIndirect()` of the commands' buffer, at k times the stride, `1u` draw, the
   stride.

@rules
== The shaders
the plot read from `plots[gl_InstanceIndex]` | `gl_InstanceIndex` already holds the command's `firstInstance` (Lesson 82, Step 1), so each kind reads its own list. Measured, what a wrong `firstInstance` or a list written elsewhere does: runs a01 (Step 10) and a02 (Step 11).
the pixel 16 + ((column, row) + the vertex) × 32, the position the pixel over 256 minus 1 | the checks read pixels of a 512 by 512 picture: plot 100's roof at (151, 286), plot 3's silo at (137, 21).
the colour `flat`, out of the vertex shader and into the fragment shader | Step 9's colours sit on provoking vertices. Measured, without `flat` in both: each triangle blends its three corners' colours, the north roof shades into the south colour, and "A cottage's north roof is one flat colour" fails, with "Every house has a plot of its own", 12 of 14 (run a16).
== The pipeline
a triangle strip, primitive restart on | Step 9's indices are strips cut by `0xFFFF`. Measured, restart left off: `0xFFFF` is an index like any other, far past the 40 vertices of the buffer, and what a GPU reads there is not defined. On this one each house's three strips run together: the pixel north of the roof, grass in the finished picture, and the north roof itself come out the south roof's colour, rgb(168, 67, 47). What the GPU read for that index was not read back. "A cottage's north roof is one flat colour", "A strip ends at the restart index" and "Every house has a plot of its own" fail, 11 of 14 (run a17). Measured, a triangle list with restart on: your own Lesson 22 rule stops `Setup`, "primitive restart with a list or patch topology needs a feature the engine does not enable: draw a strip or a fan, or turn restart off", and stage 4 shows exit code 1 (run a18).
the index buffer bound as `VK_INDEX_TYPE_UINT16` | Step 9 wrote two bytes an index. Measured, bound as `VK_INDEX_TYPE_UINT32`: two indices are read as one enormous one, no house is drawn, and the six checks that read a house or the whole field fail, 8 of 14 (run a19).
`CullMode::None` | the builder's default culls back faces (Lesson 21, Step 12), a strip's triangles all wind one way (Lesson 22, Step 3), and the README's faces are given as rectangles, not as windings. Measured, the default kept: every strip but the barns' roofs winds the way the default culls, only those roofs are drawn, and the same six checks fail, 8 of 14 (run a22).
== The draws
three `vkCmdDrawIndexedIndirect`, command k at byte 20 k, each of 1 draw, stride 20 | this device was made without `multiDrawIndirect` (Step 8), and "If the multiDrawIndirect feature is not enabled, drawCount must be 0 or 1" (`VUID-vkCmdDrawIndexedIndirect-drawCount-02718`). Measured, one call of three: run a10, Step 8.
the draws inside the rendering, after Step 12's second barrier | a barrier cannot be recorded inside this rendering: unless the device is made with `dynamicRenderingLocalRead` or one of the shader tile image features, and this one is made with none of them, `vkCmdPipelineBarrier2` "must not be called within a render pass instance started with vkCmdBeginRendering" (`VUID-vkCmdPipelineBarrier2-None-09553`, Vulkan-Docs 1.4.357; the 1.3.275 registry does not have it). So it comes before `vkCmdBeginRendering`; run a07 (Step 12) is the draws without it. No run here recorded a barrier inside the rendering: checked only by reading it.

@checks

@hint
`Common::Vertex2DColour::Layout()` returns a stride and a list of attributes, each with a `location`, a `format` and
an `offset`: one `AddVertexAttribute` for each, in a loop, all on binding 0. `GraphicsPipelineBuilder` is in
`Pipelines/GraphicsPipelineBuilder.hpp`. In GLSL, `%` and `/` on `uint`s give the column and the row, and
`vec2(a, b)` turns two of them into floats. The trap: `flat` on the fragment shader's input is what stops the blend;
my answer writes it on the vertex shader's output too, to say what it is, though Vulkan does not ask the two to match.

@pseudo
house.vert:
    in: location 0 vec2 corner; location 1 vec3 colour
    set 0, binding 1, std430 readonly buffer: uint plots[]
    out: location 0 flat vec3 shade
    main:
        plot = plots[gl_InstanceIndex]
        pixel = 16.0 + (vec2(plot % 12u, plot / 12u) + corner) * 32.0
        gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0)
        shade = colour

house.frag:
    in: location 0 flat vec3 shade; out: location 0 vec4 colour
    main: colour = vec4(shade, 1.0)

MakeHouses:
    layout = Vertex2DColour::Layout()
    builder = GraphicsPipelineBuilder:
        AddShader(ShaderPath("Shaders/house.vert"))
        AddShader(ShaderPath("Shaders/house.frag"))
        AddVertexBinding(0, layout.stride)
        for each attribute a of layout:
            AddVertexAttribute(a.location, 0, a.format, a.offset)
        SetTopology(TRIANGLE_STRIP); SetPrimitiveRestart(true)
        SetCullMode(CullMode::None); SetColorFormat(TargetFormat())
        AddDescriptorSetLayout(*setLayout_)
    houses_ = builder.Build(Device())

ExecuteIteration, inside the rendering:
    frame.SetViewportAndScissor(cb)
    houses_->Bind(cb)
    vkCmdBindDescriptorSets(cb, GRAPHICS, houses_->Layout(), 0, 1,
                            &set_, 0, nullptr)
    vertices_->BindAsVertexBuffer(cb)
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16)
    for k from 0 to 2:
        vkCmdDrawIndexedIndirect(cb, commands, k * kStride, 1, kStride)

@mine

@seen The village stands: every house on its plot, each kind from its own command. The six checks that read a house or the whole field pass now, with the five of grass; the three bars are not drawn yet, so the three checks that count all the houses of a kind still read grass.

## Step 14 · The census {quick}

@job
`Shaders/census.vert`, new, and `Village.hpp` and `Village.cpp` again: one more step of `Setup`, `"census"`, and one
more draw. Three bars beside the field, one a kind, each 3 pixels tall for every house the pass counted. Its input is
the commands' buffer, read by a vertex shader; its result, the counts made visible, which the checks read. A pipeline
that cannot be built comes back as it was.

@idea
1. **A number nobody reads back.** The counts are in GPU memory, and the CPU never asks for them: that is the lesson's
   point. But a check can only read the picture. So the app draws the numbers: a bar whose height is the count.
2. **The same buffer, a third reader.** The commands' buffer is at binding 0 of the set. The census's vertex shader
   declares the same struct as the zoning shader, read-only, and takes `commands[k].instanceCount` for bar k: the very
   number the draw of kind k just read as a command.
3. **A rectangle from six numbers.** [[Instance]] k is bar k, and `gl_VertexIndex`, 0 to 5, picks a corner of a unit
   square written in the shader as two triangles: no vertex buffer. The corner is scaled to 24 pixels by the bar's
   height and put on row 400, at x = 420 + 32 k.
4. **A second pipeline, the same fragment shader.** A triangle list with no vertex input; `house.frag` again, since a
   bar is one flat colour too. One `vkCmdDraw` of 6 vertices and 3 [[instances]], after the houses, in the same
   rendering. Step 12's second barrier already covers it: the vertex stage's storage reads.

@plan
1. `Shaders/census.vert`: version 450; the struct `Command` as in the zoning shader; at set 0, binding 0, a `std430`
   buffer block, read-only, of 3 of them; out, a flat `vec3` at location 0.
2. Two constant arrays: the three bars' colours, `D9644A`, `B5835A` and `8FA8C8` as floats (each channel over 255);
   and the six corners of a unit square, as two triangles.
3. `main`: the height is 3 times the `instanceCount` of the command at `gl_InstanceIndex`, as a float; the bar's
   top-left pixel is x 420 plus 32 times the [[instance]], y 400 minus the height; the pixel is that plus the corner
   times (24, the height); `gl_Position` is the pixel over 256 minus 1; the colour is the [[instance]]'s.
4. `Village.hpp`: the function `MakeCensus` and the member `census_`, an optional pipeline.
5. `MakeCensus`: a `GraphicsPipelineBuilder` with the two shaders, `census.vert` and `house.frag`, `CullMode::None`,
   the target's format and the set's [[layout]]; built and moved into `census_`. `Setup`: the step `"census"`, last.
6. `ExecuteIteration`, after the three draws: bind `census_` and the set; `vkCmdDraw()` of `6u` vertices and the
   three kinds as [[instances]], from vertex `0u` and [[instance]] `0u`.

@rules
bar k: 24 pixels wide from x = 420 + 32 k, standing on row 400, 3 × `commands[k].instanceCount` pixels tall, in `D9644A`, `B5835A`, `8FA8C8` | six checks read the bars: the pixel in the last house's 3 rows must be the bar's colour, rgb(217, 100, 74) at (432, 254), rgb(181, 131, 90) at (464, 305), rgb(143, 168, 200) at (496, 368), and the pixel 3 rows higher must be grass. Measured, counts too small (runs a12, a21, Step 12) and too large (runs a03, Step 12, and a13, Step 11): a21 fails the three "counts all" checks and a03 the three "counts no more than"; a12 and a13 each fail two of their three, the cottages' and the barns', because no tower stands on a plot past 127 (worked out from the README's `KindOf` for seed 83: `renders/kinds.out`).
the height from the commands' buffer, not from a number of the CPU's | the CPU has no such number: its copy of the commands says 0. The bar shows what the draw read.
the census drawn after Step 12's second barrier, whose destination names the vertex stage's storage reads | the census's vertex shader reads the counts the compute shader wrote. Measured, without the barrier: one of the three hazards is this read, at the census's `vkCmdDraw` (run a07, Step 12). With the barrier there and only the vertex stage left out of it (run a08), the layer reported the houses' read of `plots` and nothing at the census's `vkCmdDraw`: that the destination must name the vertex stage for the census too is checked only by reading it.

@checks

@hint
`const vec2 kCorners[6] = vec2[6](...)` is a constant array in GLSL; `vec3(217, 100, 74) / 255.0` is the first
colour. `gl_InstanceIndex` is an `int`: it indexes an array as it is, and `float()` of it enters the arithmetic. No
vertex binding and no topology call: the builder's default is a triangle list with no vertex input. The trap: y
grows downwards, so a bar that stands on row 400 has its top at 400 minus its height.

@pseudo
census.vert:
    struct Command (the five fields, as in zoning.comp)
    set 0, binding 0, std430 readonly buffer: Command commands[3]
    out: location 0 flat vec3 shade
    kColours = (217, 100, 74) / 255, (181, 131, 90) / 255,
               (143, 168, 200) / 255
    kCorners = (0,0) (1,0) (1,1)  (0,0) (1,1) (0,1)
    main:
        height = 3.0 * float(commands[gl_InstanceIndex].instanceCount)
        topLeft = (420.0 + 32.0 * float(gl_InstanceIndex), 400.0 - height)
        pixel = topLeft + kCorners[gl_VertexIndex] * (24.0, height)
        gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0)
        shade = kColours[gl_InstanceIndex]

MakeCensus:
    census_ = GraphicsPipelineBuilder:
        AddShader(ShaderPath("Shaders/census.vert"))
        AddShader(ShaderPath("Shaders/house.frag"))
        SetCullMode(CullMode::None); SetColorFormat(TargetFormat())
        AddDescriptorSetLayout(*setLayout_); Build(Device())

ExecuteIteration, after the three indirect draws:
    census_->Bind(cb)
    vkCmdBindDescriptorSets(cb, GRAPHICS, census_->Layout(), 0, 1,
                            &set_, 0, nullptr)
    vkCmdDraw(cb, 6, kKinds, 0, 0)

@mine

@seen

## Step 15 · App B: the app, and a sky {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Skyline.hpp` and `Skyline.cpp`. The class
`Apps::Skyline` makes a device whose one call may read many commands, each with a first [[instance]] of its own; each
frame, it clears the whole target to the sky and leaves it in the layout the framework expects. Its input is the
command line, which the framework reads; its result, a captured frame of one colour. A GPU without the two features is
not chosen, and a device that cannot be made comes back from `Setup` as an error.

@idea
1. **The same start as App A.** A class in `namespace Apps`, one line of `main`, `Setup` as `RunSteps` whose first
   step is `CreateDevice` (Step 8 said what each does).
2. **Two features, both required.** `multiDrawIndirect`: this app's whole city is one call that reads 65 commands, and
   without the feature a call may read one ([Lesson 82](lesson:82#step-1), Step 1). `drawIndirectFirstInstance`: each
   command's first [[instance]] is its building's number, 0 to 64 (Step 18). No `ComputeOperations()`: nothing here is
   dispatched.
3. **The sky is the clear.** As in Step 8: the target to `COLOR_ATTACHMENT_OPTIMAL`, a rendering with one colour
   attachment cleared to the sky, `1E2A44`, and stored, with no draw inside it yet; the target to `FinalLayout()`; one
   `Submit`. Step 16 changes what the rendering draws into, and Step 20 puts the city inside it.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Skyline.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Skyline`.
2. `Skyline.hpp`: the class `Skyline`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Skyline.cpp`: the constructor passes the name `"Skyline"` and a one-line brief to `App`. A constant for the sky,
   `0x1E2A44u`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`; `Require()` of the members
   `multiDrawIndirect` and `drawIndirectFirstInstance` of `VkPhysicalDeviceFeatures`; return `CreateDevice` given that
   set, moved in.
5. `ExecuteIteration`: as Step 8's, with the sky for the grass: begin; the target to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a `VkRenderingAttachmentInfo` of the target's view, cleared to the sky,
   stored; a `VkRenderingInfo` of the target's `Area()`; `vkCmdBeginRendering()` and `vkCmdEndRendering()`; the target
   to its `FinalLayout()`; end; `Submit`.

@rules
the class `Apps::Skyline`, derived from `FRG::Framework::App`, in `Source/Skyline.hpp` and `Source/Skyline.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`multiDrawIndirect` required | "If the multiDrawIndirect feature is not enabled, drawCount must be 0 or 1" (`VUID-vkCmdDrawIndexedIndirect-drawCount-02718`). Measured, the device made without it: Step 18's own check stops `Setup`, "65 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", and stage 4 shows exit code 1 (run b04).
`drawIndirectFirstInstance` required | every building's command but the ground's carries a first [[instance]] other than 0 (Step 8's rule for App A is the same rule).
the target cleared to `1E2A44`, left in `FinalLayout()`, one `Submit` | "The sky is above the city" reads rgb(30, 42, 68) at (20, 20); the framework reads the target from that layout after the frame.

@checks This app's spec names no shader, so stage 3 has nothing to check and the app runs from this step on.

@hint
Step 8's files are the model: copy their shape, not their names. The two `Require` calls chain:
`features.Require(...).Require(...)`.

@pseudo
main(argc, argv): return Run<Apps::Skyline>(argc, argv)

Skyline(): App("Skyline", "A city at dusk: every building one ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.Require(multiDrawIndirect)
                  .Require(drawIndirectFirstInstance)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = VkRenderingAttachmentInfo: frame.Target().View(),
        COLOR_ATTACHMENT_OPTIMAL, CLEAR, STORE,
        Colour::FromHex(0x1E2A44).AsClearValue()
    rendering = VkRenderingInfo: frame.Target().Area(), 1 layer,
        1 colour attachment, &colour
    vkCmdBeginRendering(cb, &rendering); vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen All five stages run already. The picture is all sky: "The sky is above the city" passes, and the five checks that need the ground or a building read sky.

## Step 16 · Four samples a pixel, and a depth buffer {think}

@job
`Skyline.hpp` and `Skyline.cpp` again: one more step of `Setup`, `"images"`, and a rendering that draws into images of
the app's own. `"images"` asks the device for 4 samples a pixel for the two formats the city is drawn with, refuses
anything else, logs the count, and makes two images of the target's size with 4 samples: one for colour, one for
depth. Each frame, the rendering draws into those two, clears them to the sky and to the far plane, and resolves the
colour onto the target when it ends. Inputs: the target's format and size. Results: the two images, as members, and
the line `drawing with 4 samples a pixel`. A device that cannot give 4 samples is a failure of `Setup`,
`NotSupported`; an image that cannot be made comes back as it was.

@idea
1. **Why not draw on the target.** The target has one sample a pixel and no depth. Smooth edges need several samples
   a pixel ([Lesson 45](lesson:45#step-1), Step 1), and buildings that hide one another need a depth for every sample.
   So the city is drawn into two images of the app's own, and the target only receives the result.
2. **Ask before making.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) takes the formats drawn
   together, the target's and `D32_SFLOAT`, and the count wanted, 4, and returns the highest count every one of them
   can be drawn with, at most 4. The checks expect the edges 4 samples give, so any other answer is refused in words.
3. **Two images, 4 samples, transient.** `ImageBuilder` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) with the target's
   extent, the format, the sample count and the usage: colour attachment for one, depth-stencil attachment for the
   other, each with the transient-attachment usage, since nothing reads their samples after the frame
   ([Lesson 45](lesson:45#step-6), Step 6).
4. **The resolve belongs to the attachment.** `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15)
   fills a colour attachment that draws into the 4-sample image, cleared to the sky, and names the target's view as
   the image to resolve into: when the rendering ends, each pixel of the target is the average of its four samples.
5. **Depth: cleared to 1, never stored.** The depth attachment is the 4-sample depth image, cleared to 1, the far plane,
   so that the first [[surface]] drawn at a sample is nearer than what is there (Step 20's test is "less"). Its store
   operation is `DONT_CARE`: when the rendering ends, nobody needs the depths.
6. **Three images to put in a layout.** Each frame, both of the app's images go from `UNDEFINED` to their attachment
   layouts, like the target: their old contents are cleared anyway.

@figure frame_b

@plan
1. `Skyline.cpp`: a constant for the depth format, `VK_FORMAT_D32_SFLOAT`.
2. `Skyline.hpp`: the function `MakeImages`; the members `samples_`, a `VkSampleCountFlagBits` that starts at
   `VK_SAMPLE_COUNT_1_BIT`, and `colour_` and `depth_`, each an optional `FRG::Resources::Image`.
3. `MakeImages`: `ChooseSampleCount()` of the device's `PhysicalHandle()`, the two formats, the target's and the
   depth's, and `VK_SAMPLE_COUNT_4_BIT`, moved into `samples_`; an error is returned as it is.
4. If `samples_` is not `VK_SAMPLE_COUNT_4_BIT`: return `Failed` with `ErrorCode::NotSupported` and "this GPU cannot
   draw the city with 4 samples a pixel". Log at Info: "drawing with 4 samples a pixel", from the number.
5. `ImageBuilder`: `SetExtent()` of the target's width and height, `SetFormat()` of `TargetFormat()`, `SetSamples()`,
   `AddUsage()` of `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`; built and moved
   into `colour_`. The same for `depth_` with the depth format and `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`.
   `Setup`: the step `"images"`, after `"device"`.
6. `ExecuteIteration`, before the target's move: `TransitionImage()` of the colour image from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, and of the depth image, depth aspect,
   to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`.
7. In place of Step 15's colour attachment: `MakeResolvingColorAttachment()` of the colour image's view, the target's
   view, and the sky as a clear colour, `AsClearColor()`.
8. A second `VkRenderingAttachmentInfo` for depth: the depth image's view, its layout, load
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, store `VK_ATTACHMENT_STORE_OP_DONT_CARE`, the clear value's depth `1.f`. Give its
   address to the rendering info's `pDepthAttachment`.

@rules
== The sample count
`ChooseSampleCount` of both formats, wanting 4; anything but 4 refused | Lesson 45, Step 4: what a device can draw with depends on the format. The course's GPU gives 4 for both (`renders/features.out`, the two lines of sample counts), and the finished app logs `drawing with 4 samples a pixel` (`renders/compare.out`). "A building's edge against the sky is smoothed" expects two samples of four on a wall's edge, rgb(91, 96, 104) at (363, 207).
the colour image and the depth image both made with that count | every attachment of a rendering has the same sample count. Measured, the depth image made with one sample: the layer reports the rendering, "pDepthAttachment->imageView was created with VK_SAMPLE_COUNT_1_BIT, but the pColorAttachments[0]->imageView was created with VK_SAMPLE_COUNT_4_BIT" (`VUID-VkRenderingInfo-multisampledRenderToSingleSampled-06857`), the rendering goes on all the same (161,674 of the picture's 262,144 pixels differ from the finished app's, `renders/compare.out`), the framework counts the layer's errors and ends the run with exit code 1, and stage 4 stops (run b14).
== The rendering
the colour attachment from `MakeResolvingColorAttachment`: the 4-sample image, resolved onto the target | the framework captures the target, which is drawn on by nothing else now. Measured, one sample a pixel and no resolve, the city drawn straight on the target: every edge is a staircase, and "A building's edge against the sky is smoothed" fails, 5 of 6 (run b12).
the depth attachment given to the rendering, cleared to 1 | Step 20's test keeps a fragment whose depth is less than the buffer's. Measured, cleared to 0: nothing is less than 0, the picture is all sky, and five checks fail, 1 of 6 (run b08). Measured, the rendering begun without the depth attachment: the test is silently off (Lesson 21, Step 4), the layer says nothing, and what is drawn later covers what is nearer: "A tower hides the spire behind it" and two more fail, 3 of 6 (run b09).
the app's two images from `UNDEFINED` to their attachment layouts each frame | they are cleared when the rendering begins, so what they held is not needed, and an image must be in the layout its attachment names.
the depth attachment's store operation `DONT_CARE`, both images transient | Lesson 45, Step 6. Checked only by reading it: the course's GPU has no lazily allocated memory (its one memory type has no `LAZILY_ALLOCATED` property: `renders/features.out`, the last three lines), so nothing here can show the difference.

@checks This step's sample counts are checked at stage 4 as well: the validation layer reports an attachment whose count is not the others' (run b14).

@hint
`ChooseSampleCount` and `MakeResolvingColorAttachment` are in `Rasterizer/Multisample.hpp`; `ImageBuilder` in
`Resources/Image.hpp`. `ChooseSampleCount` takes a span of formats: a `std::array` of two converts to it. A clear
value's depth is `clearValue.depthStencil`, a depth and a stencil number. `MakeResolvingColorAttachment` returns the
whole structure, so the colour attachment can now be `const`. The trap: its third argument is a
`VkClearColorValue`, what `AsClearColor()` gives, not the `VkClearValue` of `AsClearValue()`.

@pseudo
kDepthFormat = VK_FORMAT_D32_SFLOAT

MakeImages:
    samples_ = ChooseSampleCount(Device().PhysicalHandle(),
                   {TargetFormat(), kDepthFormat}, 4 samples)
    if samples_ != 4 samples:
        return Failed(NotSupported, "this GPU cannot draw the city "
                                    "with 4 samples a pixel")
    log Info: "drawing with " samples_ " samples a pixel"
    colour_ = ImageBuilder: SetExtent(TargetWidth(), TargetHeight())
        SetFormat(TargetFormat()); SetSamples(samples_)
        AddUsage(COLOR_ATTACHMENT | TRANSIENT_ATTACHMENT)
        SetDebugName("colour"); Build(Device(), Allocator())
    depth_ = the same with kDepthFormat,
        DEPTH_STENCIL_ATTACHMENT | TRANSIENT_ATTACHMENT, "depth"

ExecuteIteration:
    TransitionImage(cb, colour_, colour: UNDEFINED -> COLOR_ATTACHMENT)
    TransitionImage(cb, depth_, depth: UNDEFINED -> DEPTH_ATTACHMENT)
    TransitionImage(cb, target, colour: UNDEFINED -> COLOR_ATTACHMENT)
    colour = MakeResolvingColorAttachment(colour_->View(),
        frame.Target().View(), Colour::FromHex(kSky).AsClearColor())
    depth = VkRenderingAttachmentInfo: depth_->View(),
        DEPTH_ATTACHMENT_OPTIMAL, CLEAR, DONT_CARE, depth 1.0
    rendering: as before, and pDepthAttachment = &depth
    (begin, end, the target to FinalLayout(), Submit: as before)

@mine

@seen The same sky, now the average of four samples of sky. Nothing else can show yet.

## Step 17 · The pool, and the table of buildings {think}

@job
`Skyline.hpp` and `Skyline.cpp` again: the option `--seed`, and one more step of `Setup`, `"city"`. It makes the pool,
the README's four meshes in one vertex buffer and one index buffer, and the table of what is drawn: 65 entries, the
ground and 64 buildings, each a place, a size and a colour, in a storage buffer the vertex shader will read. Inputs:
the seed, the README's meshes and rules. Results: three buffers, and the table kept on the CPU too, for Step 18. A
buffer that cannot be made comes back as `HostBuffer`'s error.

@idea
1. **Four meshes for 65 things.** Every building is one of three unit shapes, a box, a tower with a setback, a spire,
   scaled to its own width and height in the vertex shader; the ground is a fourth, a flat square. The README gives
   them (`Meshes`, built from `Common::MakeCube` and `Common::MakePlane`, which come with FRG): each building's
   mesh stands on y = 0 with its top at y = 1, and the ground lies flat at y = 0.
2. **One pool again.** As in Step 9: the four meshes' vertices one after another in one vertex buffer, their indices
   in one index buffer, each mesh's indices counted from its own first vertex. These are triangle lists with 32-bit
   indices, as `Common::Mesh` holds them.
3. **What differs between two buildings is data, not a draw's arguments.** A building's place, size and colour go
   into a table, one entry of two `vec4` each, in a storage buffer. A command will name its entry by its first
   [[instance]] (Step 18), and the vertex shader will read the table there (Step 20). Entry 0 is the ground: 600 wide,
   no height, and a colour whose fourth number, 0, tells the fragment shader it has no windows.
4. **A city from one seed.** `Common::CpuRandom` made with the seed gives the same numbers every run, in order: a
   width, a height factor and a colour for each building, row by row. The height also follows a bell around the
   middle of the city, `exp(-(x² + z²) / 900)`: tall in the centre, low at the edges.
5. **The table is kept.** Step 18 sorts the buildings and chooses their meshes from the table, so it stays a member,
   beside the buffer that holds its copy for the GPU.

@plan
1. `Skyline.cpp`: constants for the 8 blocks a side and the 12 units of a block; the README's block (the shapes'
   names, `Append`, `Meshes`) and its six wall colours, copied as they are.
2. `Skyline.hpp`: the public struct `Building` of two `glm::vec4`, `place` and `colour`; the function `MakeCity`; the
   members `seed_`, a `uint32_t` that starts at 83, `city_`, a vector of `Building`, and three optional buffers,
   `vertices_`, `indices_` and `buildings_`.
3. The constructor: `AddOption` of `"seed"`, its help line, and `seed_`.
4. `MakeCity`: append each mesh of `Meshes()`, in order, to one vector of `Common::Vertex3D` and one of `uint32_t`;
   `HostBuffer` of each, with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` and `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`.
5. Empty `city_`; add the ground: place (0, 0, 600, 0), colour `0x2B2F2Au` with a fourth number of 0.
6. A `Common::CpuRandom` made with the seed. For each row from 0 to 7 and each column from 0 to 7: x and z from the
   column and the row; then, in this order, the width from `Range()` of 6 to 9, the height from the bell and
   `Range()` of 0.6 to 1.2, the colour `kWalls` at `Below()` of its size; add the entry, the colour's fourth number 1.
7. `HostBuffer` of `city_` with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, moved into `buildings_`. `Setup`: the step
   `"city"`, after `"images"`.

@rules
the meshes in the order ground, box, setback tower, spire, in one vertex buffer and one index buffer of `uint32_t` | Step 18's commands name each mesh's part of the pool in this order (4, 24, 48 and 36 vertices; 6, 36, 72 and 48 indices), and Step 20 binds the indices as `VK_INDEX_TYPE_UINT32`.
entry 0 the ground, then the buildings row by row, each row from column 0 | a command's first [[instance]] is an entry's number, and the checks name buildings by it: 36, 28, 37, 38 and 48.
the three random numbers of a building in the order width, height factor, colour | `CpuRandom` gives one sequence; another order gives another city, and every pixel the checks read moves. Checked only by reading it: no run here changed the order.
`Building`: two `vec4`, 32 bytes, `place` (x, z, width, height) then `colour` | the shader's `std430` struct has the same two `vec4` at bytes 0 and 16 (Step 20).

@checks

@hint
`Common::Mesh`, `MakeCube` and `MakePlane` are in `Common/Shapes.hpp`, `Vertex3D` in `Common/Vertices.hpp`,
`CpuRandom` in `Common/CpuRandom.hpp`; `glm::vec4` needs `<glm/glm.hpp>` in the header. A
`glm::vec4` can be made from a `glm::vec3` and one more number: `{walls, 1.f}`. The trap: the three random draws are
three statements in the README's order; written inside one expression, their order would be the compiler's choice.

@pseudo
kBlocks = 8; kPlot = 12.0
(the README's block: Shape, Append, Meshes, kWalls)

Skyline(): ...; AddOption("seed", "Which city: ...", seed_)

MakeCity:
    for each mesh of Meshes(): append its vertices, append its indices
    vertices_ = HostBuffer(..., vertices, VERTEX_BUFFER, "vertices")
    indices_  = HostBuffer(..., indices, INDEX_BUFFER, "indices")
    city_ = [ { place (0, 0, 600, 0),
                colour (Colour::FromHex(0x2B2F2A).AsVec3(), 0) } ]
    random = CpuRandom(seed_)
    for row from 0 to 7: for column from 0 to 7:
        x = (column - 3.5) * kPlot; z = (row - 3.5) * kPlot
        width  = random.Range(6, 9)
        centre = exp(-(x * x + z * z) / 900)
        height = (8 + 52 * centre) * random.Range(0.6, 1.2)
        wall   = kWalls[random.Below(6)]
        city_ += { place (x, z, width, height),
                   colour (Colour::FromHex(wall).AsVec3(), 1) }
    buildings_ = HostBuffer(..., city_, STORAGE_BUFFER, "buildings")

@mine

@seen Still the sky: the city exists as numbers now, 112 vertices, 162 indices and 65 entries, and nothing draws it.

## Step 18 · 65 commands, nearest first {think}

@job
`Skyline.hpp` and `Skyline.cpp` again: one more step of `Setup`, `"commands"`. It writes one indexed indirect command
for the ground and one for each building, the buildings sorted nearest the eye first; each command names its mesh in
the pool and its entry in the table. It checks the one call that will read them all, logs it, and puts the commands
in a buffer. Inputs: the meshes and the table of Step 17, the eye. Results: the buffer and the number of commands, 65,
as members, and the line `65 draws in one call, 1300 bytes of commands`. A call the device would refuse is a failure
of `Setup`, `NotSupported`.

@idea
1. **Where each mesh is in the pool.** Two running sums over the four meshes, as in Step 10: the indices before a
   mesh are its `firstIndex`, the vertices before it its `vertexOffset`, and its own number of indices its
   `indexCount`. Kept in three small arrays, by shape.
2. **A command is two choices.** Which shape: by the building's height, a spire above 40, a setback tower above 25,
   else a box; that fills `indexCount`, `firstIndex` and `vertexOffset`. Which building: `firstInstance` is its entry
   in the table, and `instanceCount` is 1, so in the vertex shader `gl_InstanceIndex` is that entry's number
   ([Lesson 82](lesson:82#step-1), Step 1). The draws need no push constant each, and no call each.
3. **Nearest first.** The order of the commands is the order the GPU draws them in. With a depth test the picture is
   the same in any order, but the work is not: a GPU may test a fragment's depth before it runs the fragment shader
   when the shader cannot change the result, so what is drawn behind something already there is thrown away unshaded.
   The buildings are sorted by their distance from the eye, a list of entry numbers ordered with `std::stable_sort`;
   the table itself keeps its order. The saving was not measured here.
4. **The ground first.** Command 0 is the ground's: its mesh, one [[instance]], first [[instance]] 0.
5. **One call, checked before it is recorded.** `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8) of the
   call as Step 20 will make it: 65 commands from byte 0, 20 bytes apart, in a buffer of 1300 bytes with indirect
   usage, against the limits, each feature kept only if the device was made with it (Step 10 did the same).

@figure multidraw

@plan
1. `Skyline.cpp`: constants for the stride, the size of a `VkDrawIndexedIndirectCommand`, and the eye, (-40, 28, 128).
2. `Skyline.hpp`: the function `MakeCommands`; the members `commands_`, an optional buffer, and `drawCount_`, a
   `uint32_t`.
3. `MakeCommands`: from `Meshes()`, three arrays of four, by shape: the first index, the index count and the vertex
   offset, by the two running sums.
4. A vector of the entry numbers 1 to 64 (`std::iota`), sorted with `std::stable_sort` by the distance from the eye
   to (x, 0, z) of the entry's place, nearest first.
5. The commands: first the ground's, its index count, `1u`, its first index, its vertex offset, `0u`. Then for each
   entry number b in the sorted order: the shape from the height (the fourth number of `place`), and the command of
   that shape's three numbers, `1u` [[instance]], first [[instance]] b.
6. `drawCount_` is the number of commands. The limits as in Step 10. `ValidateIndirectDraw()` of the commands' bytes,
   `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, offset `0u`, `drawCount_`, the stride, the stride again, the limits; a
   sentence back is `Failed` with `ErrorCode::NotSupported`.
7. Log at Info: "65 draws in one call, 1300 bytes of commands", from the numbers. `HostBuffer` of the commands with
   the indirect usage, moved into `commands_`. `Setup`: the step `"commands"`, after `"city"`.

@rules
each command's `indexCount`, `firstIndex` and `vertexOffset` those of its shape's mesh | Step 3. Measured, the spires' commands given the box's `firstIndex` and `indexCount` with their own `vertexOffset`: the first 36 indices of the spire's mesh are its tower, so every spire loses its point, and "The tallest spire has its point" fails, 5 of 6 (run b05).
`instanceCount` 1, and `firstInstance` the building's entry in the table | `gl_InstanceIndex` is then the entry (Step 20). Measured, every building's `firstInstance` 0: all 64 are drawn as entry 0, the ground, flat, and the three checks that read a building fail with the smoothed edge, 2 of 6 (run b03).
the ground's command first, then the buildings nearest first | the README. No check sees the order: measured, sorted farthest first, the picture is the same to the pixel (0 of 262,144 differ, `renders/compare.out`) and all six pass (run b06). What the order changes is the work, which was not measured.
the call checked with `ValidateIndirectDraw` before the buffer is made, the limits' features and-ed with the device's | measured, on a device made without `multiDrawIndirect`: run b04, Step 15.
the buffer: 65 commands of 20 bytes, indirect-buffer usage | "buffer must have been created with the VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT usage flag set" (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`); nothing writes these commands after `HostBuffer` has, so no other usage is needed.

@checks

@hint
`std::iota` numbers the entries and `std::stable_sort` orders them; `glm::length` of the difference of two
`glm::vec3` is a distance. A lambda that takes an entry number and returns its distance keeps the sort's comparison
short. The commands' bytes are `drawCount_` times the stride. The trap: the vector to sort holds entry numbers, not
buildings, and it starts at 1: entry 0 is the ground, which has its own command.

@pseudo
kStride = sizeof(VkDrawIndexedIndirectCommand)      (20)
kEye = (-40, 28, 128)

MakeCommands:
    index = 0; vertex = 0
    for each shape s, in the pool's order:
        firstIndex[s] = index; indexCount[s] = mesh s's index count
        vertexOffset[s] = vertex
        index += indexCount[s]; vertex += mesh s's vertex count
    order = 1, 2, ..., 64
    distance(b) = length((city_[b].place.x, 0, city_[b].place.y) - kEye)
    stable_sort(order, by distance, nearest first)
    commands = [ { indexCount[kGround], 1, firstIndex[kGround],
                   vertexOffset[kGround], 0 } ]
    for each b of order:
        height = city_[b].place.w
        shape = kSpire if height > 40, kSetback if height > 25,
                else kBox
        commands += { indexCount[shape], 1, firstIndex[shape],
                      vertexOffset[shape], b }
    drawCount_ = number of commands
    limits = QueryIndirectLimits(...), each feature && IsEnabled(...)
    problems = ValidateIndirectDraw(drawCount_ * kStride,
                   INDIRECT_BUFFER, 0, drawCount_, kStride, kStride,
                   limits)
    if any: return Failed(NotSupported, the first)
    log Info: drawCount_ " draws in one call, " drawCount_ * kStride
              " bytes of commands"
    commands_ = HostBuffer(..., commands, INDIRECT_BUFFER, "commands")

@mine

@seen Still the sky. The log has a new line: `65 draws in one call, 1300 bytes of commands`.

## Step 19 · The camera {quick}

@job
`Skyline.hpp` and `Skyline.cpp` again: one more step of `Setup`, `"camera"`. It makes the matrix that takes a point of
the city to clip space, and the viewport that puts clip space on the target the right way up. Inputs: the eye, the
point looked at, the target's size. Results: a matrix and a viewport, as members. A viewport the device would refuse
is a failure of `Setup`, `NotSupported`.

@idea
1. **[[View]], then projection.** `Common::LookAt` gives the [[view]] matrix of a camera at the eye, looking at (4, 22, 0), y
   up. `glm::perspectiveRH_ZO` gives a perspective projection 40 degrees tall, from 1 unit to 400. Their product,
   projection times [[view]], is what the vertex shader multiplies a world position by.
2. **Depth from 0 to 1.** Vulkan's view volume has z from 0 to w ([Lesson 24](lesson:24#step-2), Step 2): depth 0 at
   the near plane, 1 at the far one. `_ZO` is glm's name for exactly that, zero to one; its other form, `_NO`, is
   OpenGL's, from -w.
3. **y up, turned over by the viewport.** glm's projection keeps y up; Vulkan's clip space has y down. Changing the
   matrix is one way. The other leaves it alone: a viewport with its y at the bottom edge and a negative height
   ([Lesson 24](lesson:24#step-5), Step 5), which `FlippedViewport` ([Lesson 24](lesson:24#step-12), Step 12) makes
   from the target's size, with depths 0 to 1.
4. **A viewport has rules.** `ViewportProblems` ([Lesson 24](lesson:24#step-14), Step 14) holds it against the
   device's limits before a frame uses it.

@plan
1. `Skyline.cpp`: a constant for the point looked at, (4, 22, 0).
2. `Skyline.hpp`: the function `MakeCamera`; the members `viewProjection_`, a `glm::mat4`, and `viewport_`, a
   `VkViewport`.
3. `MakeCamera`: the aspect is the target's width over its height, as floats. The projection is
   `glm::perspectiveRH_ZO()` of 40 degrees in radians, the aspect, `1.f` and `400.f`. `viewProjection_` is the
   projection times `Common::LookAt()` of the eye and the point.
4. `viewport_` is `FlippedViewport()` of the target's width and height.
5. The device's limits from `vkGetPhysicalDeviceProperties()`; `ViewportProblems()` of the viewport and the limits; a
   sentence back is `Failed` with `ErrorCode::NotSupported`. `Setup`: the step `"camera"`, after `"commands"`.

@rules
the viewport from `FlippedViewport` | the projection has y up. Measured, the target's own viewport: the city hangs upside down from the top of the picture, and all six checks fail (run b10).
the viewport's depths 0 to 1, the builder's defaults | Step 20's test is "less" against a buffer cleared to 1. Measured, the depth range the wrong way round, 1 to 0: at every pixel the farthest [[surface]] wins, and four checks fail, 2 of 6 (run b15).
the projection `glm::perspectiveRH_ZO` | Lesson 24, Step 2: Vulkan's z runs from 0. Measured, `perspectiveRH_NO`: all six pass, and 15 pixels of 262,144 differ (run b11; `renders/compare.out`). With OpenGL's z the part of the scene between the near plane and about 2 units from the eye has a negative z and is clipped, and nothing in this scene is that near. Checked only by reading it.

@checks

@hint
`Common::LookAt` is in `Common/Maths.hpp`; `FlippedViewport` and `ViewportProblems` in `Rasterizer/Clipping.hpp`;
`glm::radians` turns degrees into radians. `VkPhysicalDeviceProperties` has the limits in its `limits`. The trap: the
order of the product: projection times [[view]], since the [[view]] is applied to the point first.

@pseudo
kLookAt = (4, 22, 0)

MakeCamera:
    aspect = float(TargetWidth()) / float(TargetHeight())
    projection = glm::perspectiveRH_ZO(radians(40), aspect, 1, 400)
    viewProjection_ = projection * Common::LookAt(kEye, kLookAt)
    viewport_ = FlippedViewport(float(TargetWidth()),
                                float(TargetHeight()))
    properties = vkGetPhysicalDeviceProperties(Device().PhysicalHandle())
    problems = ViewportProblems(viewport_, properties.limits)
    if any: return Failed(NotSupported, the first)

@mine

@seen Still the sky.

## Step 20 · The city: its shaders, its pipeline, and the one call {think}

@job
`Shaders/city.vert`, new; `Shaders/city.frag`, the README's, copied; and `Skyline.hpp` and `Skyline.cpp` again: one
more step of `Setup`, `"pipeline"`, and the draw. The vertex shader finds its building in the table at
`gl_InstanceIndex`, scales the mesh's vertex to the building's size and [[moves]] it to its place. `"pipeline"` makes the
set that holds the table and the pipeline that draws with a depth test and four samples. And inside the rendering,
one `vkCmdDrawIndexedIndirect` draws the ground and all 64 buildings. Inputs: everything Steps 16 to 19 made. Result:
the city. A set or a pipeline that cannot be made comes back as it was.

@idea
1. **The shader does not know which building it draws, or which shape.** The vertex comes from the pool, chosen by the
   command (Step 3). The building is `buildings[gl_InstanceIndex]`: with one [[instance]] a command,
   `gl_InstanceIndex` is the command's `firstInstance`, the entry Step 18 wrote there.
2. **From a unit shape to a building.** A mesh stands on y = 0, one unit wide and one tall. The building's size is
   (width, height, width); the world position is the building's foot, (x, 0, z), plus the vertex times the size; the
   clip position is the pushed matrix times that.
3. **A normal under a stretch.** A mesh stretched more in y than in x tilts its slanted faces; the right normal is
   the mesh's divided by the size, made unit length again. It goes out `flat`, with the building's colour and its
   number, which the README's fragment shader lights the walls and seeds the windows with.
4. **The table through a set.** One storage buffer at binding 0 for the vertex stage: a set [[layout]], an allocator of
   one set, a writer (Step 10 did the same with two).
5. **The pipeline.** `GraphicsPipelineBuilder`: the two shaders; the vertex [[layout]] of `Common::Vertex3D`; the
   target's format; the depth format, the test on with "less", depth writes on
   ([Lesson 21](lesson:21#step-19), Step 19); the sample count of Step 16's images
   ([Lesson 21](lesson:21#step-18), Step 18); the set's [[layout]]; a push-constant range of one matrix for the vertex
   stage. A triangle list, the builder's default. No culling: the README's choice, and the depth test hides the far
   faces anyway.
6. **One call.** Inside the rendering: the pipeline, Step 19's viewport, the scissor, the set, the matrix, the two
   buffers of the pool, and `vkCmdDrawIndexedIndirect` of the commands' buffer from byte 0: 65 draws, 20 bytes
   apart. The CPU's part of the city is this one call, whatever the city holds.

@plan
1. `Shaders/city.vert`: version 450; in, `position`, `normal` and `uv` at locations 0, 1 and 2; a struct `Building`
   of two `vec4`, `place` and `colour`; at set 0, binding 0, a `std430` buffer block, read-only, of `buildings`, an
   array of them with no size given; a `push_constant` block with one `mat4`.
2. Its outputs, at locations 0 to 3: `world`, a `vec3`; then flat, `faceNormal`, a `vec3`; `walls`, a `vec4`; and
   `building`, a `uint`.
3. Its `main`: the building is `buildings` at `gl_InstanceIndex`; the size is its width, height and width; `world` is
   its foot plus the position times the size; `faceNormal` is `normalize()` of the normal over the size, the size
   kept at least 0.001 with `max()`; `walls` is its colour; `building` is `gl_InstanceIndex` as a `uint`;
   `gl_Position` is the matrix times `world` with a 1.
4. `Shaders/city.frag`: the README's, as it is.
5. `Skyline.hpp`: the function `MakePipeline`; the members `setLayout_`, `sets_`, `set_` and `pipeline_`, as App A's.
6. `MakePipeline`: a set [[layout]] of one `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` at binding `0` for the vertex stage; an
   allocator of one set of one storage buffer; the set; `DescriptorWriter` writes the table's buffer, whole, at
   binding `0`.
7. A `GraphicsPipelineBuilder`: `AddShader()` of both files; the vertex binding and attributes from
   `Common::Vertex3D::Layout()`; `SetCullMode()` of `CullMode::None`; `SetColorFormat()` of `TargetFormat()`;
   `SetDepthFormat()` of the depth format; `SetDepthTest()` on with `VK_COMPARE_OP_LESS`; `SetDepthWrite()` on;
   `SetSampleCount()` of `samples_`; the set's [[layout]]; `AddPushConstantRange()` for the vertex stage, offset `0u`, the
   size of a `glm::mat4`. Built and moved into `pipeline_`. `Setup`: the step `"pipeline"`, last.
8. `ExecuteIteration`, between `vkCmdBeginRendering()` and `vkCmdEndRendering()`: bind the pipeline;
   `vkCmdSetViewport()` of `viewport_`; `vkCmdSetScissor()` of the target's `Area()`; bind the set at
   `VK_PIPELINE_BIND_POINT_GRAPHICS`; `vkCmdPushConstants()` of `viewProjection_` for the vertex stage; the vertex
   buffer; the index buffer with `VK_INDEX_TYPE_UINT32`.
9. One `vkCmdDrawIndexedIndirect()`: the commands' buffer, offset `0u`, `drawCount_` draws, the stride.

@rules
== The call
one `vkCmdDrawIndexedIndirect`: offset 0, 65 draws, stride 20 | the lesson's subject. Measured, a `drawCount` of 1: the ground alone is drawn, and four checks fail, 2 of 6 (run b01). Measured, a stride of 16, a `VkDrawIndirectCommand`'s size: "stride 16 is invalid or less than sizeof(VkDrawIndexedIndirectCommand) 20" (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`), and stage 4 stops (run b02).
the indexed call for indexed commands | `vkCmdDrawIndirect` reads the same bytes as four numbers, not five: an `indexCount` as a `vertexCount`, a `firstIndex` as a `firstVertex`, a `vertexOffset` as a `firstInstance`. Measured: the layer says nothing, since both calls take any buffer of commands; a few stray triangles are drawn, and five checks fail, 1 of 6 (run b16).
== The vertex shader
the building read from `buildings[gl_InstanceIndex]`, its struct two `vec4` | the command's `firstInstance` is the entry (Step 18). Measured, what a wrong `firstInstance` does: run b03, Step 18.
`world`, `faceNormal`, `walls` and `building` at locations 0 to 3, the last three flat | the README's fragment shader declares them so; an integer cannot be blended, and a wall has one normal and one colour.
== The pipeline
the depth format, the test on with `VK_COMPARE_OP_LESS`, depth writes on | the nearer [[surface]] is kept at every sample, whatever the order of the commands. Measured, the test off: what is drawn later covers what is nearer, the far side of each building over its near side, and "A tower hides the spire behind it" fails with two more, 3 of 6 (run b07).
the pipeline's sample count that of the images | measured, the pipeline left at one sample: "pColorAttachments[0].imageView was created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)" (`VUID-vkCmdDrawIndexedIndirect-multisampledRenderToSingleSampled-07285`), the same for the depth attachment (`-07286`), and stage 4 stops (run b13).
the viewport set with `vkCmdSetViewport` from Step 19's, not the frame's `SetViewportAndScissor` | the frame's helper sets the target's own viewport, y down: run b10, Step 19.
the index buffer bound as `VK_INDEX_TYPE_UINT32` | `Common::Mesh` holds `uint32_t` indices (Step 17).

@checks

@hint
`pipeline_->Layout()` is the [[layout]] `vkCmdBindDescriptorSets` and `vkCmdPushConstants` take. `vkCmdSetViewport` and
`vkCmdSetScissor` each take a first index, a count and a pointer: `0u, 1u, &viewport_`. `Area()` returns its
rectangle by value, and `&` cannot take the address of a value a function returns: keep it in a local first. In GLSL a struct in a
`std430` block with two `vec4` is 32 bytes, as the C++ one. The trap: `b.place` holds x, z, width, height, in that
order: the foot is `(b.place.x, 0, b.place.y)` and the size `(b.place.z, b.place.w, b.place.z)`.

@pseudo
city.vert:
    in: location 0 vec3 position; 1 vec3 normal; 2 vec2 uv
    struct Building { vec4 place; vec4 colour; }
    set 0, binding 0, std430 readonly buffer: Building buildings[]
    push constant: mat4 viewProjection
    out: 0 vec3 world; 1 flat vec3 faceNormal; 2 flat vec4 walls;
         3 flat uint building
    main:
        b = buildings[gl_InstanceIndex]
        size = (b.place.z, b.place.w, b.place.z)
        world = (b.place.x, 0, b.place.y) + position * size
        faceNormal = normalize(normal / max(size, 0.001))
        walls = b.colour; building = uint(gl_InstanceIndex)
        gl_Position = viewProjection * vec4(world, 1)

MakePipeline:
    setLayout_ = one STORAGE_BUFFER at binding 0, VERTEX stage
    sets_ = an allocator: 1 set, 1 storage buffer; set_ = Allocate
    DescriptorWriter: WriteBuffer(0, buildings_, whole); Update(set_)
    layout = Vertex3D::Layout()
    pipeline_ = GraphicsPipelineBuilder:
        AddShader(city.vert); AddShader(city.frag)
        AddVertexBinding(0, layout.stride); each AddVertexAttribute
        SetCullMode(CullMode::None); SetColorFormat(TargetFormat())
        SetDepthFormat(kDepthFormat)
        SetDepthTest(true, VK_COMPARE_OP_LESS); SetDepthWrite(true)
        SetSampleCount(samples_); AddDescriptorSetLayout(*setLayout_)
        AddPushConstantRange(VERTEX, 0, sizeof(glm::mat4))
        Build(Device())

ExecuteIteration, inside the rendering:
    pipeline_->Bind(cb)
    vkCmdSetViewport(cb, 0, 1, &viewport_)
    scissor = frame.Target().Area()        a local: Area() returns a value
    vkCmdSetScissor(cb, 0, 1, &scissor)
    vkCmdBindDescriptorSets(cb, GRAPHICS, pipeline_->Layout(), 0, 1,
                            &set_, 0, nullptr)
    vkCmdPushConstants(cb, pipeline_->Layout(), VERTEX, 0,
                       sizeof(glm::mat4), &viewProjection_)
    vertices_->BindAsVertexBuffer(cb)
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32)
    vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0, drawCount_,
                             kStride)

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 83
RunApps.bat 83
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). The two apps have not been run
on Windows or on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both
finished apps ran on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets,
presented each frame, and passed every check of their `expected.spec`, with validation on (layer 1.4.357) and nothing from the layer:

@terminal renders/window.out

The expected colours are those of the course's GPU. The lit walls of App B allow a little for another GPU's
arithmetic, and its smoothed edge expects two of a pixel's four samples on the wall, which depends on where a GPU puts
its samples: on another GPU that one check may need its tolerance widened.

Then play: App A with `--seed 7`, or with `--frames 30`, the same village every frame; App B with `--seed 5`, or
`--width 1024 --height 512` for a wide [[view]].

@box At work
Renderers that draw a scene from the GPU keep its meshes in a few big shared buffers, vertices and indices, and give
each mesh's draw a command naming its range: `firstIndex`, `indexCount`, `vertexOffset`, and a first instance that
finds the object's data. A culling pass writes the commands and their count; one `vkCmdDrawIndexedIndirectCount` draws
the scene.
@end

# Where this shows up next

- [Lesson 84](lesson:84) is conditional rendering.
- [Lesson 85](lesson:85) culls on the GPU: a compute pass writes the commands of what the camera can see and counts
  them, and the indexed twin of Step 4's `vkCmdDrawIndirectCount`, `vkCmdDrawIndexedIndirectCount`, draws that many.
