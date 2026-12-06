lesson: 125
title: Ray queries from a fragment shader
emoji: 🔦
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 124, about ten minutes. A colleague's offsets give the second arrow a shaft for a head. Before you
open a hint, say how many records an instance of two geometries needs with two ray types.

@fixit 124a

# Before you start

@outcome
A rasterised scene, a backdrop and Lesson 114's arrow in front of it, whose backdrop's fragment shader asks a **ray
query** whether anything lies between it and a light: no ray tracing pipeline, no binding table. The arrow's head is
opaque; its shaft is cut into stripes and is not, so the shader decides, stripe by stripe, what casts a shadow. Measured
first, on the course's GPU: the three shaders as the reference app writes them, and each mistake one at a time. Then you
write all of it: the app, Lesson 115's device and structures with two raster pipelines, and its three shaders.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ray asked from any shader {background}

Lessons 119 to 124 traced rays through a [[pipeline]]: a ray generation shader, hit groups, a binding table. Lesson 115
traced them the other way, with a ray query from a compute shader. Any stage can ask one, a fragment shader too: the
query is a variable, `rayQueryEXT q`, and four calls.

- `rayQueryInitializeEXT(q, scene, flags, 0xFF, origin, tmin, direction, tmax)`: the ray, with `traceRayEXT`'s
  arguments, less the binding table's three (`sbtRecordOffset`, `sbtRecordStride` and `missIndex`) and the payload:
  what the query found is read from `q` itself.
- `rayQueryProceedEXT(q)`: the traversal runs until it meets a triangle it cannot decide alone. An **opaque** triangle
  it decides itself, and commits as a hit if it is the nearest so far. A triangle that is **not opaque** becomes a
  **candidate**: Proceed returns true, and the shader decides. It returns false when the traversal is done.
- `rayQueryConfirmIntersectionEXT(q)`: the shader's "this candidate is a hit". Left unconfirmed, the candidate is not
  one: Lesson 121's `ignoreIntersectionEXT`, by leaving it.
- `rayQueryGetIntersectionTypeEXT(q, true)`: what was committed in the end; `false` asks about the candidate in hand.

@figure loop

The app has three shaders, and you write each of them (Steps 9 and 10). The backdrop's, `shader.frag`, asks for each
of its points whether anything lies between it and a light at (0.3, 1.6, 2.0); the ray ends at the light, its tmax the
distance to it, and is flagged `gl_RayFlagsTerminateOnFirstHitEXT`, since a shadow only needs to know one hit happened.
For a candidate it works out where the ray crossed it, in object space, and confirms it where `fract(o.x * 10.0) >= 0.5`:
the rule by which `arrow.frag` keeps the shaft's fragments, so the shadow's stripes are the arrow's. `scene.vert` draws
both, with the [[view]]-projection and the model matrix in 128 bytes of push constants.

What the shaders share is fixed by the app and by one another: the vertex shader's inputs and outputs, the push
constants, and the backdrop shader's binding. That much is the contract, so it is given here and in the README; the
names are yours, the locations, the block, the set and binding and the types are not. `shader.frag` also needs
`#extension GL_EXT_ray_query : require`, as Lesson 115's compute shader did:

```
scene.vert   layout(location = 0) in vec3 inPos;
             layout(push_constant) uniform PC { mat4 viewProj; mat4 model; } pc;
             layout(location = 0) out vec3 worldPos;
             layout(location = 1) out vec3 objectPos;
arrow.frag   layout(location = 0) in vec3 worldPos;
             layout(location = 1) in vec3 objectPos;
             layout(location = 0) out vec4 colour;
shader.frag  layout(location = 0) in vec3 worldPos;
             layout(location = 0) out vec4 colour;
             layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
```

@figure side

## Step 2 · Measured: the frame the three shaders draw {background}

The backdrop, a square 2.6 wide at z -0.6; Lesson 114's arrow, scaled by 2 and [[moved]] to (0.3, 0.35, 0), drawn in front
of it, and in the top level as one instance of a bottom level of three geometries: the head, opaque; the shaft, not
opaque; and two **panes**, not opaque either and never drawn. Both panes are out of the camera's [[view]] and there for
the checks. The near pane, at z 1.0, lies between part of the shaft and the light, so some shadow rays meet two
candidates, where without it none met more than one (Step 4). The far pane, at z 2.5, lies beyond the light, where no
shadow ray should reach. A camera from (0, 0, 3); 128 by 128 (`renders/measure125.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-6

@image 125-right.png The frame, twice as large: the arrow, and its shadow on the backdrop, striped where the shaft is cut; one gap filled by the near pane.

1,174 of the backdrop's pixels are in shadow. To count the candidates, the loop was made to count its turns and write
the count as the colour: 308 backdrop pixels were handed a candidate, and 45 of them a second: the shaft's cut stripe, then
the near pane behind it. A ray whose first candidate is confirmed ends there, since it is flagged to stop at the first
hit, so a solid stripe in front of the pane is the only candidate its ray is handed. Those 45 are the near pane's shadow: the one gap in the shaft's shadow that comes out dark.

## Step 3 · Measured: three mistakes no one reports {background}

@terminal renders/make.out 7-15

@image 125-noconfirm.png,125-opaque.png Left: candidates never confirmed, the shaft and the near pane casting no shadow. Right: the ray flagged opaque, the stripes' gaps filled.

Never confirmed, every candidate was left, and neither the shaft nor the near pane cast a shadow: 185 shadow pixels
lost. The head's stayed: it is opaque, and the traversal committed it without asking. Flagged `gl_RayFlagsOpaqueEXT`,
the ray treated every triangle as opaque: the loop never had a candidate, and the shaft's cut stripes shaded the
backdrop too, 123 pixels more.

@figure origin

With the origin `vec3(worldPos.xy, 0.0)`, every ray began in the arrow's plane, z 0, and left it towards the light at
z 2.0. A ray that starts in a plane and leaves it can meet that plane only where it starts, at distance 0, and that is
under the ray's `tmin` of 0.001: no ray met the arrow, and every shadow vanished. The layer said nothing for any of the
three: each is a valid query.

## Step 4 · Measured: one call, a ray past the light, and three more {background}

@terminal renders/make.out 16-21

@image 125-once.png,125-tmax.png Left: rayQueryProceedEXT called once, the near pane's shadow lost. Right: the ray's tmax 100, the far pane's shadow where there should be none.

`rayQueryProceedEXT` called once instead of in a loop decided only the first candidate each ray was handed. Behind a cut
stripe, that was the shaft's on this GPU, left unconfirmed, and the near pane behind it was never asked about: its 45
shadow pixels came out lit. Without the panes, no ray was handed more than one candidate, and one call drew exactly the
loop's frame (cases 8 and 9, below): that is what the near pane is for. With a tmax of 100 the shadow rays went on past
the light and met the far pane: 169 pixels shadowed by something beyond the light.

@terminal renders/make.out 22-39

The shaft built opaque, the engine's default for `TriangleMeshDesc::opaque`, gave the opaque ray's picture: no candidates
from it. The structure visible to the vertex stage only: the backdrop's shader read a binding its stage cannot see,
every shadow vanished, and the layer said so: "If a resource variables is declared in a shader, a descriptor slot in
[[layout]] must match the shader stage" (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`). The `rayQuery` feature not
enabled: the picture was right, and the layer reported the shader's ray query capability without its feature
(`VUID-VkShaderModuleCreateInfo-pCode-08740`) and the build's barrier to the fragment stage, "If the rayQuery feature is
not enabled and dstAccessMask includes VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR, dstStageMask must not include any
of the VK_PIPELINE_STAGE_*_SHADER_BIT stages except VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR"
(`VUID-VkMemoryBarrier2-dstAccessMask-06256`). That one came twice, once for each build's barrier, the bottom level's
and the top level's: three errors in all, of two kinds.

## Step 5 · What the app does, and its mistakes {background}

Lesson 115's device and structures, with: the arrow's bottom level of three geometries, the shaft and the panes not
opaque; one instance, scaled and [[moved]]; the build's barrier to the fragment shader stage; the top level for the
fragment stage; two raster pipelines, each with that set layout and 128 bytes of push constants; the backdrop drawn,
then the arrow. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 10 of 10 | |
| candidates never confirmed | stage 3 | the shader's check: it confirms nothing |
| the ray flagged `gl_RayFlagsOpaqueEXT` | stage 5, 9 of 10 | (34, 65) dark: a gap's shadow filled |
| the ray's origin without its depth | stage 5, 6 of 10 | the four checked shadows gone |
| `rayQueryProceedEXT` called once | stage 5, 9 of 10 | (45, 65) lit: the near pane never asked about |
| the ray's tmax 100, past the light | stage 5, 9 of 10 | (90, 100) dark: the far pane's shadow |
| the panes left out | stage 5, 9 of 10 | (45, 65) lit |
| the stripes decided in world space | stage 5, 9 of 10 | (45, 65) lit |
| the shaft built opaque | stage 5, 9 of 10 | (34, 65) dark, as the opaque ray |
| the instance placed without the model matrix | stage 5, 6 of 10 | the four checked shadows gone |
| the structure visible to the vertex stage only | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07988` |
| the `rayQuery` feature not enabled | stage 4 | VUIDs 06256 and 08740 |
| culling left at the builder's default, back faces culled | passes, 10 of 10 |  |
| the arrow drawn with the identity for its model | stage 5, 7 of 10 | the arrow drawn small at the centre, (80, 45) the backdrop's |
| `objectPos` written as the world position | stage 5, 9 of 10 | (35, 45) the backdrop's: the arrow's stripes [[moved]] |
| `arrow.frag` cutting the other stripes | stage 5, 9 of 10 | (35, 45) the backdrop's |
| the backdrop's shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| `arrow.frag` written before `shader.frag` | stage 3 | `arrow.frag` checked, and none of the three checks pass |
| the ray's tmin 0 | passes, 10 of 10 | |
| the build's barrier left at the compute stage | passes, 10 of 10 | |
| no barrier after the builds at all | passes, 10 of 10 | |

Four of the changes pass. Culling left at the builder's default, because every triangle here winds as the builder's
front face (Step 8). The tmin of 0, because the ray starts on the backdrop, and the backdrop is not in the top level:
there is no [[surface]] under the ray's origin to meet, so 0.001 is checked only by reading it here. And the two
barrier rows, which are not mistakes in this app at all: each build is its own submission, waited for with a fence
before anything else is recorded, and the next submission sees what the last one wrote, barrier or none. Step 7 says
why, with the specification's words, and where the barrier's stages do matter.

# Part 2 · Where the code goes

## Step 6 · Four files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson125/main.cpp` (new) | Lesson 115's device and structures; then the frame, two raster pipelines and the draws | 7, 8 |
| `apps/lesson125/shader.frag` (new) | the backdrop, with its ray query | 9 |
| `apps/lesson125/scene.vert` (new) | both draws' vertex shader | 10 |
| `apps/lesson125/arrow.frag` (new) | the arrow, its shaft cut into stripes | 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 125`
(Linux: `./RunApps.sh 125`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The device and the structures {think}

@job
`main.cpp`, new: the first half of the app, from your Lesson 115 app. A device that can ask ray queries; the arrow's
bottom level of three geometries, the head, the shaft and the panes; one instance of it in a top level, placed by the
arrow's model matrix; and the set the backdrop's shader reads. Nothing is drawn yet: Step 8 adds the frame, the
pipelines and the draws, and until there is a shader `RunApps` stops before it runs the app, so for now it only has to
build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Lesson 115's app already builds a bottom and a top level and reads them with ray queries; what changes is who reads them
and what is in them. The reader is now a fragment shader, so the set and the build's barrier name the fragment stage.
And the opaque flag is a geometry's, not a triangle's: to have an opaque head and a shaft that is not, the arrow must be
two geometries in one bottom level, and the panes a third. Every triangle of the bottom level, panes included, takes the
instance's transform, so the one model matrix places both the arrow the camera sees and the shapes the shadow rays meet
(Step 1's side [[view]]).

@figure side

@rules
== From Lesson 115
Lesson 115's app, renamed: the log category `Lesson125`, the program `lesson125`, the title "Ray queries from a fragment shader"; without its compute [[pipeline]], its storage image and dispatch, its glass, its four [[instances]] and the sizes it logs | the scene is the arrow, the panes and the backdrop: the checks read those and nothing else.
the device as Lesson 115's: `VK_KHR_ray_query` and its `rayQuery` feature, the acceleration structure and deferred host operations extensions, the acceleration structure feature, device addresses; the acceleration structure functions by `vkGetDeviceProcAddr`; the pool on the graphics queue's family | without the `rayQuery` feature the picture was right, and the layer reported `VUID-VkShaderModuleCreateInfo-pCode-08740` and `VUID-VkMemoryBarrier2-dstAccessMask-06256` twice: stage 4 (`renders/variants.out`, lines 146 to 156). The pool: `ImmediateSubmit` submits to the graphics queue (`VUID-vkQueueSubmit2-commandBuffer-03878`); this GPU has one queue family (Lesson 120, Step 7), so a pool left at family 0 passes here: checked only by reading it.
== The build
the function that builds a structure takes a list of geometries and a list of counts, one build range a geometry | one bottom level holds the three geometries; a geometry's place in the list is its geometry index.
the build's barrier: from the build's writes to the acceleration structure build stage and the fragment shader stage, for acceleration structure reads | those are the structure's readers: the top level's build reads the bottom level, and the backdrop's shader reads the top level. In this app the barrier is not what makes them see it: each build is its own `ImmediateSubmit`, and your `ImmediateSubmit` waits for its fence before it returns (Lesson 15, Step 16). The specification: a fence signal's first access scope "includes all memory access performed by the device", so the build's writes are made available; the host submits again only after the wait; and "vkQueueSubmit performs a memory domain operation from host to device, and a visibility operation with source scope of the device domain and destination scope of all agents and references on the device" (the memory model), so the writes are visible to every command of the next submission, whatever the barrier says. Measured: left at the compute stage, 10 of 10 (lines 157 to 166), and with no barrier at all, 10 of 10, synchronization validation silent (lines 167 to 176). The stages matter when a build and its readers share one command buffer, as in Lesson 128.
== The scene
one vertex buffer of 15 vertices, x, y and z each, with both build input and vertex buffer usage: the arrow's 7 (Lesson 114's), then the near pane's (-0.17, 0.29, 0.5), (-0.13, 0.29, 0.5), (-0.17, 0.33, 0.5), (-0.13, 0.33, 0.5), then the far pane's (-0.045, 0.845, 1.25), (-0.015, 0.845, 1.25), (-0.045, 0.875, 1.25), (-0.015, 0.875, 1.25) | the bottom level and the arrow's draw (Step 8) read the same vertices. The panes' coordinates are in the arrow's object space: the model matrix takes them to the world's x -0.04 to 0.04, y 0.93 to 1.01, z 1.0, and x 0.21 to 0.27, y 2.04 to 2.10, z 2.5, out of the camera's [[view]] (at z 1.0 it sees y up to 0.83, at z 2.5 up to 0.21).
three geometries through `DescribeTriangles`: the head, the first three indices of the arrow's full index buffer (0, 1, 2, below), opaque; the shaft, 3, 4, 5, 5, 4, 6, in an index buffer of its own, with `opaque` false; the panes, 7, 8, 9, 8, 10, 9, 11, 12, 13, 12, 14, 13, in another, with `opaque` false; each with a vertex count of 15; the counts 1, 2 and 4 | the opaque flag is a geometry's. The shaft built opaque, the engine's default, (34, 65) came out dark, 9 of 10 (lines 117 to 135). The panes left out, (45, 65) came out lit, 9 of 10 (lines 177 to 196). A vertex count is one more than the highest index any geometry reads, so 15 for all three.
the arrow's full index buffer, indices 0 to 8, with both build input and index buffer usage | the head's geometry reads its first three, and Step 8 draws the arrow from it; the panes are never drawn.
one instance through `MakeInstance`, its transform the model matrix: scaled by 2, then [[moved]] to (0.3, 0.35, 0); the top level of the one | the arrow is drawn with the same matrix (Step 8), so the shadow is the drawn arrow's. Placed without it, the four checked shadows were gone, 6 of 10 (lines 247 to 296).
== The set
binding 0, the top level, for the fragment stage; the set written with it | the backdrop's shader reads it. Visible to the vertex stage only, the layer reported `VUID-VkGraphicsPipelineCreateInfo-layout-07988` and every shadow vanished: stage 4 (lines 136 to 145).
each acceleration structure destroyed at the end | they are raw Vulkan [[handles]] the app made, not engine objects: nothing else destroys them.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 9.

@hint
Your Lesson 115 app; `AlignUp` (Lesson 114) for the scratch, as there; `MakeInstance` (Lesson 114) takes an
`AsInstanceDesc`; `DescriptorWriter::WriteAccelerationStructure` (Lesson 31). The trap: a build of several geometries
gives `vkGetAccelerationStructureBuildSizesKHR` one count a geometry and the build one range a geometry, in the same
order as the geometries.

@pseudo
from your Lesson 115 app: rename to Lesson125 / "lesson125",
    Arguments("lesson125", "Ray queries from a fragment shader")
    take out the compute pipeline, the storage image, the dispatch,
    the glass, the four instances and the sizes
build(type, geometries, counts): as Lesson 115's, but geometryCount and
    the sizes from the lists, one range {counts[k], 0, 0, 0} each;
    barrier dstStage ACCELERATION_STRUCTURE_BUILD | FRAGMENT_SHADER,
    dstAccess ACCELERATION_STRUCTURE_READ
vertices: the arrow's 7, the near pane's 4, the far pane's 4
    (VERTEX_BUFFER usage too)
arrowIndices = 0 to 8 (INDEX_BUFFER usage too); shaft = 3, 4, 5, 5, 4, 6
panes = 7, 8, 9, 8, 10, 9, 11, 12, 13, 12, 14, 13
geometry(indices, count, opaque): a TriangleMeshDesc of the vertices,
    vertexCount 15, stride 12; ValidateTriangles; DescribeTriangles
blas = build(BOTTOM, {geometry(arrowIndices, 3, true),
             geometry(shaft, 6, false), geometry(panes, 12, false)},
             {1, 2, 4})
model = scale 2, then move (0.3, 0.35, 0), column-major
the one instance by MakeInstance(transform model, blas); the top level
set layout: binding 0 ACCELERATION_STRUCTURE for FRAGMENT;
    WriteAccelerationStructure(0, the top level)
at the end: destroy each structure; return 0

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 9 writes the first, `shader.frag`.

## Step 8 · The frame, the two pipelines and the draws {think}

@job
`main.cpp` again, between the set and the end: the backdrop's vertices, the 128 by 128 frame and its read-back buffer;
two graphics pipelines, one for each fragment shader, both with `scene.vert`; and one command buffer that clears the
frame, draws the backdrop, then the arrow in front of it, and copies the frame out. Its result is the frame in `--out`
and exit code 0; anything that fails is logged, and the program ends with another code.

@idea
This half is a raster app, with your `GraphicsPipelineBuilder` (Lesson 21); the ray query hides inside the backdrop's
fragment shader, and the app's only part in it is the set bound for the draw. Two pipelines, because the backdrop and the arrow have two
fragment shaders; one vertex shader and one push constant block for both, because both are placed the same way, the
[[view]]-projection times a model matrix. There is no depth buffer, so the order of the draws is the order on screen:
the backdrop first, the arrow over it.

@rules
== The frame
the backdrop: a square 2.6 wide at z -0.6, four vertices (-1.3, -1.3), (1.3, -1.3), (1.3, 1.3), (-1.3, 1.3) and the indices 0, 1, 2, 0, 2, 3, in vertex and index buffers | the checks read the backdrop where the camera sees it.
the frame: 128 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, colour attachment and transfer source; a read-back buffer of 128 × 128 × 4 bytes | the checks read a 128 by 128 picture; the copy reads the image.
== The pipelines
two `GraphicsPipelineBuilder` pipelines, `scene.vert` with `shader.frag` and `scene.vert` with `arrow.frag`, from the app's folder | the backdrop's and the arrow's. The app's folder as Lesson 56's (Step 8): `RunApps` runs the app from the course's folder.
each: one vertex binding of 12 bytes, one attribute at location 0, `VK_FORMAT_R32G32B32_SFLOAT` at offset 0; one colour attachment of `VK_FORMAT_R8G8B8A8_UNORM`; the set's [[layout]]; a push constant range of 128 bytes for the vertex stage | the vertices are three floats; the attachment is the frame's format; the push block is two `mat4`s, 128 bytes, the minimum every device must allow (Step 1's contract).
culling off | with nothing culled, a triangle is drawn whichever way it winds on the screen. Left at the builder's default, back faces culled, the frame passed too, 10 of 10 (lines 382 to 391): every triangle here winds as the builder's front face, so this rule is the reference app's choice, not a check's.
== The camera and the draws
the [[view]]-projection: a 45-degree perspective from (0, 0, 3) towards -z, near 0.1, far 10, in Vulkan's clip space, y down and depth 0 to 1 | the checks read the arrow and the backdrop where this camera puts them: (80, 45) the head, (35, 45) a solid stripe, (2, 2) outside the backdrop.
the command buffer: the frame from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`; rendering begun with a clear to (0.39, 0.47, 0.67); the viewport and scissor of the whole frame | the check at (2, 2) expects the clear colour, rgb(99, 120, 171).
the backdrop first: its pipeline, the set bound at the graphics bind point, the push constants (the [[view]]-projection, then the identity), its buffers, six indices drawn; then the arrow: its pipeline, the push constants with the instance's model matrix, the arrow's buffers, nine indices drawn | with no depth buffer, the later draw is in front. The arrow pushed with the identity: the arrow came out small, at the centre, away from its shadow: 7 of 10 (lines 392 to 429).
then rendering ended; the frame to `TRANSFER_SRC_OPTIMAL`; the copy and the host-read barrier; the frame to `--out` | Lesson 56, Steps 8 and 10: the [[layout]] each user of the image expects, and a transition between them that waits for the writes.

@checks `RunApps` still stops at stage 3: there is no shader yet. The app first runs at Step 9.

@hint
`GraphicsPipelineBuilder` (Lesson 21): `AddShader`, `AddVertexBinding`, `AddVertexAttribute`, `SetCullMode`,
`AddColorAttachment`, `AddDescriptorSetLayout`, `AddPushConstantRange`, `Build`. A small function that builds one
pipeline from a fragment shader's name keeps the two alike. The matrices are column-major, as GLSL keeps them, and the
push is both of them, 128 bytes, each time.

@pseudo
backdrop vertices and indices: the square at z -0.6
image = 128 x 128 R8G8B8A8_UNORM, COLOR_ATTACHMENT | TRANSFER_SRC
readback = 128 * 128 * 4 bytes, TRANSFER_DST, host cached
pipeline(fragment) = GraphicsPipelineBuilder:
    AddShader(folder / "scene.vert"), AddShader(folder / fragment)
    AddVertexBinding(0, 12), AddVertexAttribute(0, 0, R32G32B32, 0)
    SetCullMode(None), AddColorAttachment(R8G8B8A8_UNORM)
    AddDescriptorSetLayout(layout)
    AddPushConstantRange(VERTEX, 0, 128), Build(device)
backdrop = pipeline("shader.frag"); arrow = pipeline("arrow.frag")

ImmediateSubmit, recording:
    TransitionImage: UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL
    vkCmdBeginRendering: the view, CLEAR to (0.39, 0.47, 0.67), STORE
    pc = {ViewProj(), identity}
    backdrop.Bind; viewport, scissor 128 x 128
    vkCmdBindDescriptorSets at the GRAPHICS point; push pc
    the backdrop's buffers; vkCmdDrawIndexed(6)
    arrow.Bind; pc[1] = model; push pc
    the arrow's buffers (arrowIndices); vkCmdDrawIndexed(9)
    vkCmdEndRendering
    TransitionImage: COLOR_ATTACHMENT_OPTIMAL -> TRANSFER_SRC_OPTIMAL
    the copy; RecordHostReadBarrier(COPY, TRANSFER_WRITE)
on failure: Fail("Drawing failed")
Invalidate; WritePng to --out

@mine

@seen The same as after Step 7: stage 3 finds no shader yet. Step 9 writes `shader.frag`.

## Step 9 · The query {think}

@job
`shader.frag`, new: the backdrop's fragment shader, run for each pixel of the backdrop. It asks one ray query whether
anything lies between its point and the light at (0.3, 1.6, 2.0), decides each candidate the traversal hands it by the
arrow's stripe rule, and writes the backdrop's grey, darkened where a triangle was committed. Its declarations are Step
1's contract: the world position in, the colour out, and the top level at set 0, binding 0.

@idea
A shadow test is one question, is anything in the way, and a ray query answers it in a loop. The traversal settles the
opaque triangles by itself; for each that is not, Proceed stops and hands it over, and the shader decides as the
rasteriser did: a solid stripe blocks the light, a cut one does not. Keep asking until Proceed says there is nothing
left, because a ray can be handed more than one candidate, here behind a cut stripe (Step 2), and in no fixed order. The
answer is what was committed once the loop ends (the figure). The decision is in object space, where `arrow.frag`
cuts: the query hands over the ray in the candidate's object space, so the stripes match.

@figure loop

@rules
`#version 460`, with `GL_EXT_ray_query` | the extension declares `rayQueryEXT` and its calls, and only at 460: at `#version 450`, with the `#extension` line kept, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (lines 335 to 346).
the file `shader.frag`, beside `main.cpp` | stage 3 checks the methods of `shader.frag` first, and the app builds the backdrop's pipeline from it (Step 8). Without it, stage 3 takes the first `.frag` it finds: with `arrow.frag` written first, none of the three checks passed (lines 347 to 381).
the declarations of Step 1 | the world position comes from `scene.vert` at location 0; the set is Step 7's.
the ray: from the fragment's world position, all three coordinates, towards the light normalised; tmin 0.001; tmax the distance to the light; cull mask 0xFF | the origin without its depth, every shadow vanished, 6 of 10 (Step 3; lines 47 to 96). The tmax: anything beyond the light casts no shadow; with 100, the far pane shadowed (90, 100), 9 of 10 (lines 227 to 246). The tmin: the backdrop is not in the top level, so a ray from it has no [[surface]] under its start to meet, and 0 passed, 10 of 10 (lines 217 to 226): checked only by reading it.
the flags `gl_RayFlagsTerminateOnFirstHitEXT`, and not `gl_RayFlagsOpaqueEXT` | one hit is enough to say shadowed. Opaque, the ray turned every candidate into a hit and the gaps cast shadows: (34, 65) dark, 9 of 10 (lines 28 to 46).
`rayQueryProceedEXT` in a loop, until it returns false | stage 3's check "It lets the traversal run" looks for `OpRayQueryProceedKHR`. Called once, the near pane's shadow was lost: (45, 65) lit, 9 of 10 (lines 97 to 116). The check at (41, 65) asks the same the other way round: on this GPU the shaft's candidate came first, so one call still shaded it; a GPU that hands the near pane first would leave it lit. Not measured here: this GPU's order cannot be changed.
for a candidate triangle: the point where the ray crossed it, in object space, the candidate's object-space origin plus its object-space direction times its distance; confirmed where `fract(o.x * 10.0)` is 0.5 or more | the checks expect dark at (29, 65) and (45, 65), solid stripes of the shaft and of the near pane, and lit at (34, 65), a gap. Stage 3's check "It confirms the candidates that block the light" looks for `OpRayQueryConfirmIntersectionKHR`; never confirmed, stage 3 stopped (lines 11 to 27). Decided in world space: (45, 65) lit, 9 of 10 (lines 197 to 216).
shadowed when the committed intersection is a triangle; the colour 0.6 grey times 0.35 in shadow, times 1 lit, alpha 1 | the checks expect rgb(54, 54, 54) in shadow and rgb(153, 153, 153) lit, at (64, 100) and (90, 100) among others.

@checks Stage 3 checks this file, and passes. Then stage 4 stops: the backdrop's pipeline needs `scene.vert` too (What you see now).

@hint
The candidate's object-space ray: `rayQueryGetIntersectionObjectRayOriginEXT(q, false)`,
`rayQueryGetIntersectionObjectRayDirectionEXT(q, false)` and `rayQueryGetIntersectionTEXT(q, false)`; its type,
`rayQueryGetIntersectionTypeEXT(q, false)`, is `gl_RayQueryCandidateIntersectionTriangleEXT` for a triangle. After the
loop, the same call with `true` gives the committed type, `gl_RayQueryCommittedIntersectionTriangleEXT` for a hit.

@pseudo
#version 460, extension GL_EXT_ray_query : require
the three declarations of Step 1 for shader.frag

main:
    toLight = (0.3, 1.6, 2.0) - worldPos
    rayQueryInitializeEXT(q, scene, TerminateOnFirstHit, 0xFF,
                          worldPos, 0.001, normalize(toLight),
                          length(toLight))
    while rayQueryProceedEXT(q):
        if the candidate's type is a triangle:
            o = candidate object origin + object direction * candidate t
            if fract(o.x * 10.0) >= 0.5: rayQueryConfirmIntersectionEXT(q)
    shadowed = the committed type is a triangle
    colour = (0.6 grey * (0.35 if shadowed else 1.0), alpha 1.0)

@mine

@seen Stage 3 passes: the query is started, runs and confirms. Stage 4 stops on "FileNotFound: apps/lesson125/scene.vert": both pipelines are built with it, and Step 10 writes it with `arrow.frag`.

## Step 10 · The two raster shaders {quick}

@job
`scene.vert` and `arrow.frag`, new. The vertex shader serves both draws: it places a vertex in the world by the model
matrix and on screen by the [[view]]-projection, and hands the fragment shaders the world position and the vertex as it
came in, its object-space position. The arrow's fragment shader colours the head red and the shaft yellow, and discards
the shaft's fragments in its cut stripes. Their declarations are Step 1's contract.

@idea
The shadow's stripes and the arrow's must be one rule in one space, or the shadow belongs to another arrow. Object space
is the space both can share: the rasteriser hands `arrow.frag` the vertex position before the model matrix, and the ray
query hands `shader.frag` the candidate's ray in the same space (Step 9). So `scene.vert` passes `objectPos` through
untouched, and the stripe rule is `fract(objectPos.x * 10.0) < 0.5` cut, the very rule `shader.frag` leaves
unconfirmed.

@rules
the files `scene.vert` and `arrow.frag`, beside `main.cpp` | the app builds both pipelines with `scene.vert` and the arrow's with `arrow.frag` (Step 8). Neither needs a version past 450: both compiled there, exit code 0 (`renders/glsl.out`). The reference app writes 460, as in its other shader.
the declarations of Step 1 | the push block is the 128 bytes Step 8 pushes, the [[view]]-projection first; the outputs at locations 0 and 1 are the fragment shaders' inputs.
`scene.vert`: the world position, the model matrix times the vertex with w 1; `objectPos` the vertex unchanged; `gl_Position`, the [[view]]-projection times the world position | the backdrop's shader starts its ray at the world position. `objectPos` written as the world position, the arrow's stripes [[moved]]: (35, 45) came out the backdrop's, 9 of 10 (lines 297 to 315).
`arrow.frag`: rgb (0.9, 0.2, 0.2) where `objectPos.x` is over -0.25, the head; else discarded where `fract(objectPos.x * 10.0)` is below 0.5; else rgb (0.9, 0.8, 0.2); alpha 1 | the checks expect rgb(230, 51, 51) at (80, 45) and rgb(230, 204, 51) at (35, 45), a solid stripe. The other stripes cut: (35, 45) the backdrop's, 9 of 10 (lines 316 to 334).

@checks All the picture checks start passing at once: each needs all three shaders.

@hint
`discard` ends a fragment without writing it. The head ends at x -0.25 in object space, where the shaft starts (Lesson
114's arrow).

@pseudo
scene.vert:
    #version 460; the declarations of Step 1
    main:
        w = pc.model * (inPos, 1.0)
        worldPos = w.xyz; objectPos = inPos
        gl_Position = pc.viewProj * w

arrow.frag:
    #version 460; the declarations of Step 1
    main:
        if objectPos.x > -0.25: colour = (0.9, 0.2, 0.2, 1.0); return
        if fract(objectPos.x * 10.0) < 0.5: discard
        colour = (0.9, 0.8, 0.2, 1.0)

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 125           # Linux: ./RunApps.sh 125
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 10 of 10 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's change of scene (the two panes and the three checks they bring), the move of the three shaders out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Ray queries are how a rasterising renderer adds traced effects without a ray tracing [[pipeline]]: a shadow query per
light in the lighting pass, a few short ambient occlusion rays per pixel, a visibility test for a game's logic. They
need the same acceleration structures, built and kept up to date; what they save is the [[pipeline]] and its binding table,
and their cost is the traversal, paid in the shader that asks.
@end

# Where this shows up next

- [Lesson 126](lesson:126) is ray queries from a compute shader.
