lesson: 121
title: Closest hit and any hit
emoji: ✂️
kind: Shader
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 120, about ten minutes. A colleague's camera puts the sky upside down. Before you open a hint,
say which way launch y runs, and which way world y.

@fixit 120a

# Before you start

@outcome
A hit group of two shaders: a closest-hit shader that colours each point by its barycentric weights, and an any-hit
shader that cuts stripes out of every triangle, so rays pass through to the sky behind. Measured first, on the course's
GPU: the four shaders as the reference app writes them, with the ray or the geometry opaque, with the ray ended instead
of the hit ignored, and with the weights on the wrong vertices. Then you write all of it: the app, Lesson 120's with a
hit group of two stages and geometry that is not opaque, and its four shaders.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two shaders in one hit group {background}

Lesson 117 counted the candidates a ray query hands its shader on geometry that is not opaque. A ray tracing pipeline
hands them to an **any-hit** shader instead, in the hit group with the closest hit. For each candidate it can call
`ignoreIntersectionEXT`, and the candidate is not a hit; return, and it is one; or call `terminateRayEXT`, and it is a
hit and the traversal ends. Once traversal ends, the **closest-hit** shader runs for the nearest hit kept.

An any-hit shader is not called once a candidate, nearest first. "The order in which intersections are found along a
ray, and therefore the order in which any-hit shaders are executed, is unspecified", and "This operation may be executed
multiple times for the same intersection candidate unless VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR was
specified for the intersected geometry". So what it decides must depend on the candidate alone, never on a count or on
what an earlier call did.

@figure flow

Both read the hit's **barycentric weights**. For a triangle they "are available as a vector of 2 32-bit floating point
values in the HitAttributeKHR storage class" (the specification): the weights of vertices 1 and 2 at the point hit;
vertex 0's is one minus both. The app has four shaders, and you write each of them (Steps 8 to 10):

- `shader.rahit`, **the any hit**: it ignores the candidate where `fract(bary.x * 4.0) < 0.5`. `bary.x` runs from 0 on
  the edge from vertex 0 to vertex 2 to 1 at vertex 1, so that is eight bands across the triangle, each an eighth of the
  way, and the four where the fraction is below one half are cut.
- `hit.rchit`, **the closest hit**: it colours the point by the three weights, vertex 0's red, 1's green, 2's blue.
- `gen.rgen` and `sky.rmiss`: your Lesson 120 camera and sky (its `shader.rgen` and `sky.rmiss`), the camera's ray
  traced with `gl_RayFlagsNoneEXT` in place of `gl_RayFlagsOpaqueEXT`.

What the shaders share is fixed by the app's set (Step 7) and by one another: the frame and the scene at their bindings,
the camera ray's payload, and the hit attribute. That much is the contract, so it is given here and in the README; the
names are yours, the sets, bindings, locations and types are not. A triangle's hit attribute is declared
`hitAttributeEXT`, two floats:

```
gen.rgen      layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
              layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadEXT vec3 colour;
sky.rmiss     layout(location = 0) rayPayloadInEXT vec3 colour;
hit.rchit     layout(location = 0) rayPayloadInEXT vec3 colour;
              hitAttributeEXT vec2 bary;
shader.rahit  hitAttributeEXT vec2 bary;
```

@figure weights

## Step 2 · Measured: the stripes {background}

Lesson 114's three arrows, built not opaque; the four shaders as the reference app writes them; a hit group of the
closest hit and the any hit (`renders/measure121.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-5

@image 121-right.png The frame, four times as large: each triangle red, green and blue at its corners, every other band cut to the sky.

123 pixels kept of the arrows' 276: the other 153 were ignored, and the rays went on to the sky behind them.

## Step 3 · Measured: three ways to lose the stripes {background}

@terminal renders/make.out 6-17

@image 121-opaqueray.png The camera's ray traced with gl_RayFlagsOpaqueEXT: no stripes. The geometry left opaque, and terminateRayEXT, gave the same 276 pixels drawn and the same sample colours.

The opaque ray flag makes every geometry opaque to that ray, and opaque geometry is never handed to an any-hit shader:
all 276 pixels drawn. The engine's `TriangleMeshDesc::opaque` is true unless set: the same. `terminateRayEXT` accepts
the candidate and ends the traversal, so every first candidate is the hit: the same 276 again. The layer said nothing
for any of them; each is a valid way to trace, with no any-hit shader to run or one that keeps everything.

## Step 4 · Measured: the weights on the wrong vertices {background}

@terminal renders/make.out 18-21

@image 121-swapped.png The weights given to vertices 0, 1, 2 in the wrong order: every kept pixel recoloured.

`bary.x` and `bary.y` are vertex 1's and 2's; given to 0 and 1, the colours turn round, and exactly the 123 kept pixels
change. Nothing reports it: a weight is a number between 0 and 1 either way.

## Step 5 · What the app does, and its mistakes {background}

Lesson 120's app, with the arrow built not opaque; the scene for the ray generation stage only, since no shader here
traces from a hit; four stages and three groups, the hit group of the closest hit and the any hit; recursion 1; a
binding table of one record a region. The finished app changed one way at a time, through `RunApps` with the reference
engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 4 of 4 | |
| the geometry left opaque | stage 5, 3 of 4 | (33, 36) red: no stripe |
| the camera's ray opaque | stage 5, 3 of 4 | the same |
| `terminateRayEXT` in place of `ignoreIntersectionEXT` | stage 3 | the shader's checks: it ignores nothing, and terminates |
| the other four bands cut | stage 5, 0 of 4 | (33, 36) the arrow's red; the three corners' pixels the sky's |
| the bands of `bary.y` | stage 5, 1 of 4 | the three corners' pixels the sky's |
| the weights given to the wrong vertices | stage 5, 1 of 4 | the three corners' colours turned round |
| the hit group's two shaders the other way round | stage 4 | the engine refuses the pipeline: "its closest hit, stage 3, is an any-hit stage" |
| the hit group without the any hit | stage 5, 3 of 4 | (33, 36) red: no stripe |
| the camera in `shader.rgen`, not `gen.rgen` | stage 3 | `shader.rgen` compiled as the any hit, and failing |
| rays through pixel corners | stage 5, 1 of 4 | the three corners' pixels the sky's or off |
| launch y not flipped | stage 5, 0 of 4 | every checked pixel wrong |
| the sky by the direction's y, not halved | stage 5, 3 of 4 | (33, 36) rgb(230, 200, 151) |
| recursion depth 2, as Lesson 120's | passes, 4 of 4 |  |
| binding 1 for the closest-hit stage too, as Lesson 120's | passes, 4 of 4 |  |
| Lesson 120's blocker and order carried over, the blocker not opaque | passes, 4 of 4 |  |
| the same, the blocker opaque | passes, 4 of 4 |  |
| `shader.rahit` not made yet, the rest written | stage 3 | "The assignment's shader checks are for a .rahit shader" |

Four rows pass, and none of them is a mistake: each is something Lesson 120's app had that this one does not need, and may keep. Step 7 says why, for each.

# Part 2 · Where the code goes

## Step 6 · Five files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson121/main.cpp` (new) | Lesson 120's app, the hit group, geometry not opaque | 7 |
| `apps/lesson121/shader.rahit` (new) | the any hit: the stripes | 8 |
| `apps/lesson121/gen.rgen` (new) | the camera: your Lesson 120 `shader.rgen`, one flag changed | 9 |
| `apps/lesson121/sky.rmiss` (new) | the sky: your Lesson 120 `sky.rmiss` | 9 |
| `apps/lesson121/hit.rchit` (new) | the closest hit: the weights as a colour | 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 121`
(Linux: `./RunApps.sh 121`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new: Lesson 120's app, changed for a hit group of two shaders. The same device, functions, frame and trace;
the arrow's bottom level built not opaque, so that its triangles reach an any-hit shader; three groups in place of four,
the third a hit group of a closest hit and an any hit; a binding table of one record a region. Its result is the frame
in `--out` and exit code 0; anything that fails is logged, and the program ends with another code. Until `shader.rahit`
exists `RunApps` stops before it runs the app, so for now it only has to build. `main.cpp` includes the engine headers
whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses.

@idea
Lesson 120's pipeline already finds its shaders through the table; what changes is what runs at a hit. A triangle that
is not opaque is not a hit by itself: the traversal hands it, as a candidate, to the any-hit shader of the hit group the
ray found, and only what that shader keeps can become the closest hit (the figure). So two things must both be true for
the stripes: the geometry is not opaque, and the hit group holds the any-hit shader beside the closest hit. The rest is
less than Lesson 120 had: no shadow ray, so no second miss and no recursion past 1, and the scene read by the ray
generation shader alone.

@figure flow

@rules
== From Lesson 120
Lesson 120's app (your Steps 7 and 8 there), renamed: the log category `Lesson121`, the program `lesson121`, the title "Closest hit and any hit" | the lesson's own names; the checks read only the picture.
the rest of those two steps as it was, rule for rule: the device and its two features, the functions by `vkGetDeviceProcAddr`, the pipeline properties, the pool on the graphics queue's family, the build's barrier to the ray tracing stage, the frame and its read-back, the pipeline's [[layout]] built with the set's, the trace's commands, each structure destroyed | the same reasons as there: this lesson changes what the pipeline holds, not how it is made or run.
`shadow.rmiss`, its group and the second miss record taken out; Lesson 120's blocker and the order of its [[instances]] may stay or go | no shader here sends a shadow ray. Measured with Lesson 120's scene carried over, the blocker not opaque or opaque and the arrows stored as custom indices 2, 0, 1: 4 of 4 both times (`renders/variants.out`, lines 268 to 277 and lines 278 to 287). The blocker is out of [[view]], and this closest hit colours by the weights, not by the custom index.
== The scene and the set
the arrow's bottom level built with `TriangleMeshDesc`'s `opaque` false | opaque geometry is never handed to an any-hit shader: left at the engine's default, true, (33, 36) came out the arrow's red and the check there failed, 3 of 4 (Step 3; lines 11 to 30).
the set: binding 0 the frame, as before; binding 1, the scene, for the ray generation stage | no other shader here reads the scene. Lesson 120's binding, for the ray generation and the closest-hit stages, also passes, 4 of 4 (lines 258 to 267): a stage may be named that never reads the binding.
== The pipeline
the four files `gen.rgen`, `sky.rmiss`, `hit.rchit` and `shader.rahit`, from the app's folder, by `AddShader` | the app loads them by those names. The camera is `gen.rgen`, not `shader.rgen`: stage 3 checks the first file named `shader` it finds, in the order compute, task, mesh, fragment, ray generation, closest hit, any hit, so a `shader.rgen` is checked before `shader.rahit`. Measured: stage 3 then compiled `shader.rgen` as the any hit and stopped on "'traceRayEXT' : no matching overloaded function found" (lines 196 to 207).
general groups for `gen.rgen` and `sky.rmiss`, in that order, then one triangles hit group of `hit.rchit` and `shader.rahit`, the closest hit as its first argument and the any hit as its second | groups 0, 1 and 2 are the three records of the table (below). `AddTriangleHitGroup` takes the closest hit, then the any hit (Lesson 119). The other way round: stage 4, the engine's builder refused the pipeline, "group 2: its closest hit, stage 3, is an any-hit stage" (lines 208 to 227). Without the any hit: (33, 36) came out red, 3 of 4 (lines 228 to 247).
recursion depth 1 | no shader here traces from inside a trace. It is a most, not an exact depth: Lesson 120's 2 also passes, 4 of 4 (lines 248 to 257).
== The table
`stride`, the handle size aligned up to the handle alignment; `region`, `stride` aligned up to the base alignment; the buffer `3 × region` plus the base alignment in bytes, host visible, with the shader binding table usage and a device address; `base`, its address aligned up to the base alignment | one record a region, each region a whole `region` long, so each starts at a multiple of the base alignment once the first does (`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `-pMissShaderBindingTable-03685`, `-pHitShaderBindingTable-03689`), as in Lesson 120.
group k's handle, for k from 0 to 2, at the offset `k × region` from `base`: in the mapping, from its start plus `base` less the buffer's own address | `vkGetRayTracingShaderGroupHandlesKHR` returns group k's handle at k times the handle size; each region holds one record, its group's.
the regions, each an address, a stride and a size: ray generation {`base`, `region`, `region`}; miss {`base` + `region`, `stride`, `stride`}; hit {`base` + 2 × `region`, `stride`, `stride`}; callable all zeros | "The size member of pRayGenShaderBindingTable must be equal to its stride member" (`VUID-vkCmdTraceRaysKHR-size-04023`). The camera's miss index 0 and its hit record offset 0 both find the first record of their region, the only one.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 120 app's Steps 7 and 8. `TriangleMeshDesc::opaque` (Lesson 114), set in the function that builds a bottom
level, which can take it as a parameter; `RtPipelineBuilder::AddTriangleHitGroup` (Lesson 119). The trap: Lesson 120's
table had two miss records, `missAt` and `hitAt`; here every region holds one record, a whole region apart.

@pseudo
from your Lesson 120 app: rename to Lesson121 / "lesson121",
    Arguments("lesson121", "Closest hit and any hit")
    take out shadow.rmiss and its group; the blocker may stay or go
bottom(vertices, indices, opaque): as before, and mesh.opaque = opaque
arrow = bottom(the arrow's vertices and indices, false)
set layout: binding 0 STORAGE_IMAGE for RAYGEN
            binding 1 ACCELERATION_STRUCTURE for RAYGEN
gen = AddShader(folder / "gen.rgen"); sky = ... "sky.rmiss"
hit = ... "hit.rchit"; cut = ... "shader.rahit"
AddGeneralGroup(gen), (sky); AddTriangleHitGroup(hit, cut)
pipeline = SetMaxRecursionDepth(1), AddDescriptorSetLayout(layout),
           Build(device)

stride = AlignUp(handle size, handle alignment)
region = AlignUp(stride, base alignment)
handles = 3 * handle size bytes, groups 0 to 2; not VK_SUCCESS: Fail
table = buffer(3 * region + base alignment, SHADER_BINDING_TABLE)
raw = its device address; base = AlignUp(raw, base alignment)
bytes = its mapping + (base - raw)
for k in 0 to 2: copy handle k to bytes + k * region
regions: gen {base, region, region}
         miss {base + region, stride, stride}
         hit {base + 2 * region, stride, stride}; callable {}
the commands, the frame to --out and the end as Lesson 120's

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes the first, `shader.rahit`.

## Step 8 · The any hit {quick}

@job
`shader.rahit`, new: the any-hit shader. It runs for a candidate, a triangle of the arrow that a camera ray crosses, and
decides whether it is a hit. Here it cuts stripes: where the candidate's `bary.x` falls in a cut band it ignores the
intersection, so the ray goes on behind it; everywhere else it returns, and the candidate is a hit. Its one declaration
is the hit attribute of Step 1's contract.

@idea
An any-hit shader is the triangle's yes or no. It decides from what it is handed, the candidate's weights, because that
is all it can rely on: candidates come in no fixed order, and the same one may come twice (Step 1). `bary.x` is vertex
1's weight; `fract(bary.x * 4.0)` runs from 0 to 1 four times across the triangle, so the half of each run below 0.5 is
a band to cut: four bands of eight (the figure). Ignoring is the only call that cuts: returning keeps the candidate, and
terminating keeps it and ends the trace (Step 7's figure).

@figure weights

@rules
`#version 460`, with the extension `GL_EXT_ray_tracing` | as Lesson 120, Step 9: the compiler refuses a ray tracing shader below 460.
the file `shader.rahit`, beside `main.cpp` | stage 3 checks it (the spec says `methods rahit`), and the app loads it by that name (Step 7). With no `.rahit` file in the folder, stage 3 stops: "The assignment's shader checks are for a .rahit shader" (lines 110 to 115).
the hit attribute of Step 1, a `vec2` | a triangle's attribute is its two barycentric weights, vertex 1's and vertex 2's (Step 1).
`ignoreIntersectionEXT` where `fract(bary.x * 4.0)` is below 0.5, and nothing where it is not | the checks expect the sky through a cut band at (33, 36), rgb(141, 144, 165). Stage 3's check "The any-hit shader ignores the cut intersections" looks for `OpIgnoreIntersectionKHR`, which this statement compiles to. The other half cut, 0.5 and over: 0 of 4, (33, 36) the arrow's red and the three corners' pixels the sky's (lines 116 to 160). The bands of `bary.y`: 1 of 4, the three corners' pixels the sky's (lines 161 to 195).
never `terminateRayEXT` | stage 3's check "And does not terminate the ray" fails on `OpTerminateRayKHR`. With it in place of the ignore, every first candidate was kept and no stripe was cut (Step 3), and stage 3 failed both its checks (lines 51 to 75).
the decision from the candidate alone, never from a count or an earlier call | Step 1: an any-hit shader may run more than once for a candidate, in an unspecified order along the ray; the band of `bary.x` is the same every time, where a count would differ from one GPU to the next.

@checks Stage 3 checks this file, and passes. Then stage 4 stops: the app's pipeline needs all four shaders, and the first it loads, `gen.rgen`, is not there yet (What you see now).

@hint
`ignoreIntersectionEXT` is a statement, like `return`, not a function: written with parentheses, glslang here said
"syntax error, unexpected LEFT_PAREN, expecting SEMICOLON" (`renders/glsl.out`). `fract` is GLSL's. The shader needs
no payload: it decides, it does not colour.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the hit attribute of Step 1 (vec2 bary)

main:
    if fract(bary.x * 4.0) < 0.5: ignoreIntersectionEXT

@mine

@seen Stage 3 passes: the any hit ignores, and never terminates. Stage 4 stops on "FileNotFound: apps/lesson121/gen.rgen": the pipeline needs all four shaders, and the first it loads is the camera, which Step 9 writes with the sky.

## Step 9 · The camera and the sky {quick}

@job
`gen.rgen` and `sky.rmiss`, new here and nearly yours already: your Lesson 120 `shader.rgen`, saved as `gen.rgen`,
with one change, and your Lesson 120 `sky.rmiss` as it is. The camera sends one ray through each pixel's centre and
writes the colour it brings back into the frame; the sky colours a ray that hits nothing, and here also what a cut band
shows. The one change: the camera's ray is traced with `gl_RayFlagsNoneEXT`, not `gl_RayFlagsOpaqueEXT`.

@idea
A ray's flags can overrule the geometry's: `gl_RayFlagsOpaqueEXT` makes every triangle opaque to that ray, and an opaque
triangle never reaches an any-hit shader (Step 3). Lesson 120's camera set it, harmlessly, since its hit group had no
any hit; here it would undo Step 7's `opaque` false. Everything else of the two shaders stays, because the camera and
the sky are the same: the same 64 by 64 launch, the same 60 degrees, the same sky behind the stripes.

@rules
`gen.rgen`: Lesson 120's `shader.rgen`, its Step 9's rules, with the trace's flags `gl_RayFlagsNoneEXT` | with Lesson 120's `gl_RayFlagsOpaqueEXT`, (33, 36) came out red, 3 of 4 (Step 3; lines 31 to 50). The camera's own rules are checked here too: rays through the pixels' corners, 1 of 4 (lines 288 to 322); launch y not flipped, 0 of 4 (lines 323 to 367).
the file `gen.rgen`, not `shader.rgen` | Step 7: stage 3 checks a `shader.rgen` before `shader.rahit` (lines 196 to 207).
`sky.rmiss`: Lesson 120's, unchanged, its Step 10's rules | a cut band shows the sky: (33, 36) expects rgb(141, 144, 165). By the direction's y alone, not halved: (33, 36) came out rgb(230, 200, 151), 3 of 4 (lines 368 to 387).
the declarations of Step 1 | Step 7's set has the frame at binding 0 and the scene at binding 1, and the payload is the same `vec3` at location 0 in the three shaders that use it.

@checks Stage 4 still stops: the pipeline needs `hit.rchit` as well (What you see now).

@hint
Your own Lesson 120 files: copy them, and change the one flag. `gl_RayFlagsNoneEXT` is the flag value 0: no flag at all.

@pseudo
gen.rgen = your Lesson 120 shader.rgen, with the trace's flags
           gl_RayFlagsNoneEXT in place of gl_RayFlagsOpaqueEXT
sky.rmiss = your Lesson 120 sky.rmiss, unchanged

@mine

@seen Both compile: the log says "Ray generation shader compiled" and "Miss shader compiled". The pipeline now stops at the last of its four shaders, `hit.rchit`, which Step 10 writes.

## Step 10 · The closest hit {quick}

@job
`hit.rchit`, new: the closest-hit shader, run once for each camera ray whose nearest hit the any hit kept. It colours
the point by its three barycentric weights, vertex 0's as red, vertex 1's as green and vertex 2's as blue, and writes
that colour into the camera ray's payload. Its declarations are Step 1's: the incoming payload at location 0 and the hit
attribute.

@idea
Vulkan hands a triangle hit two numbers, the weights of vertices 1 and 2 at the point hit; vertex 0's is what is left,
since the three add up to 1 (Step 1). Read as red, green and blue, the three weights are a picture of where on its
triangle each ray landed: pure red at vertex 0, pure green at 1, pure blue at 2, mixed between. The trap is the order:
the two that are reported belong to vertices 1 and 2, not 0 and 1 (Step 4).

@figure weights

@rules
`#version 460`, with `GL_EXT_ray_tracing` | as Step 8.
the file `hit.rchit` | the app loads it by that name, as the hit group's closest hit (Step 7).
the declarations of Step 1 | the payload is the `vec3` at location 0 that `gen.rgen` traces with; the attribute is the same two floats the any hit reads.
the colour: (1 − `bary.x` − `bary.y`, `bary.x`, `bary.y`) | the checks expect rgb(211, 39, 5) at (48, 25), near vertex 0; rgb(2, 249, 4) at (27, 19), near vertex 1; rgb(6, 39, 209) at (40, 25), near vertex 2. The weights on the wrong vertices, (`bary.x`, `bary.y`, the rest): 1 of 4, the three corners' colours turned round (Step 4; lines 76 to 109).

@checks All four picture checks start passing at once: each needs all four shaders.

@hint
The incoming payload is a variable the shader writes, not a value it returns: assign it.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the two declarations of Step 1 for hit.rchit

main:
    colour = (1.0 - bary.x - bary.y, bary.x, bary.y)

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 121           # Linux: ./RunApps.sh 121
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 4 of 4 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates the move of the four shaders out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Any-hit shaders are how a ray tracer sees alpha-tested foliage, [[fences]] and hair: each candidate's texture alpha read,
and the hit ignored where it is clear. They cost a shader call a candidate, so everything that is truly solid is built
opaque, and shadow rays that only need to know a light is blocked end at the first hit with `terminateRayEXT` or the
ray flag that does the same.
@end

# Where this shows up next

- [Lesson 122](lesson:122) is intersection shaders.
