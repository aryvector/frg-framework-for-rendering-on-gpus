lesson: 122
title: Intersection shaders
emoji: 🔮
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 121, about ten minutes. A colleague's corners come out in each other's colours. Before you open a
hint, say whose weights `bary.x` and `bary.y` are.

@fixit 121a

# Before you start

@outcome
Three spheres that are not made of triangles. The bottom level holds a box around each; an **intersection shader**
solves the ray-sphere quadratic inside the box and reports where the ray meets the sphere; the closest-hit shader lights
that point by the normal the intersection shader hands over. Measured first, on the course's GPU: the four shaders as
the reference app writes them, with the far root, with the normal never written, with boxes too small, with the wrong
kind of hit group, and with the ray taken in the wrong space. Then you write all of it: the app, Lesson 121's with box
geometry and a procedural hit group, and its four shaders.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A box, and a shader that finds the shape inside it {background}

Until now every bottom level held triangles, and Vulkan itself worked out where a ray meets each one. A bottom
level can hold **boxes** instead: geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR`, an array of `VkAabbPositionsKHR`, each
six floats, the box's least and greatest x, y and z. Vulkan knows only the box. In the specification's words, "An
intersection shader for a primitive is executed whenever its axis-aligned bounding box is hit by a ray": the shader
works out whether, and where, the ray meets the shape inside, and says so with `reportIntersectionEXT(t, kind)`.

That makes each box a **procedural** shape, and its hit group a **procedural hit group**: an intersection shader, and
the closest hit (and any hit, if it has one) that run for what it reports. What the intersection shader works out for
the closest hit, it writes into a `hitAttributeEXT` variable before it reports. The specification: "An intersection
shader communicates with any-hit and closest shaders by generating attribute values that they can read", and "The hit
attribute structure read in an any-hit or closest hit shader must be the same structure as the hit attribute structure
written in the corresponding intersection shader in the same hit group." Here both declare a `vec3`, the normal.

@figure boxes

The app has four shaders, and you write each of them (Steps 8 to 10):

- `shader.rint`, **the intersection**: it keeps three spheres, a centre and a radius each, in object space, and picks
  one by `gl_PrimitiveID`, the index of the box hit.
- `hit.rchit`, **the closest hit**: it colours by the same index, red, green and blue, and lights by the normal it reads,
  with a light in the direction (0.5, 0.7, 0.6), up, right and toward the camera: the base colour times (0.25 + 0.75 ×
  the Lambert term), so a point facing away from the light keeps a quarter of its colour, its **ambient**.
- `gen.rgen` and `sky.rmiss`: the same as your Lesson 120 `shader.rgen` and `sky.rmiss`, byte for byte: the camera,
  its ray traced with `gl_RayFlagsOpaqueEXT`, and the sky.

What the shaders share is fixed by the app's set and by one another: the frame and the scene at their bindings, the
camera ray's payload, and the hit attribute. That much is the contract, so it is given here and in the README; the
names are yours, the sets, bindings, locations and types are not:

```
gen.rgen     layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
             layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
             layout(location = 0) rayPayloadEXT vec3 colour;
sky.rmiss    layout(location = 0) rayPayloadInEXT vec3 colour;
hit.rchit    layout(location = 0) rayPayloadInEXT vec3 colour;
             hitAttributeEXT vec3 normal;
shader.rint  hitAttributeEXT vec3 normal;
```

## Step 2 · The quadratic, and the frame it gives {background}

@figure roots

The ray is the points `o + t d`; the sphere, every point at distance `r` from its centre. Where they meet is a quadratic
in `t`, with two roots when the ray crosses the sphere, none when it passes by. The intersection shader reports the
nearer root, the [[surface]] the ray reaches first, and writes the normal there, the hit point less the centre, made one
long.

It works in **object space**, with `gl_ObjectRayOriginEXT` and `gl_ObjectRayDirectionEXT`, because that is where the
boxes and the centres are: the bottom level's own coordinates, before the [[instance]]'s transform. Here the two spaces
differ on purpose. The spheres' centres are at z 0.5 in object space, and the one [[instance]] is [[moved]] by (0, 0, -0.5),
so in the world they sit at z 0, in front of the camera. A move changes where a ray starts, not which way it points, so
the normal comes out the same in both spaces, and the light can use it as it is.

Three boxes, each a sphere's centre less and plus its radius on every axis, in one opaque bottom level; one instance,
[[moved]]; the four shaders as the reference app writes them; a procedural hit group of the intersection and the closest hit
(`renders/measure122.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-5

@image 122-right.png The frame, four times as large: three spheres, lit from the upper right, against the sky.

672 pixels of sphere; 122 of them face away from the light and keep only their ambient.

## Step 3 · Measured: the far root, and a normal never written {background}

@terminal renders/make.out 6-13

@image 122-far.png The far root: the same outlines, and most of each sphere dark.

The far root is the back of each sphere. Seen from the front, the outlines are the same, so all 672 pixels are still
drawn; but the normal there faces away from the camera, and the light comes from in front, so 550 pixels change and 491
are left at ambient, not 122. Nothing reports it: either root is a valid place to report.

With the line that writes the normal taken out, the closest hit reads a hit attribute nobody wrote. What it holds then is
not defined, and on this GPU it was not even the same from run to run: the program traced that frame again in twenty
processes of its own, and the frames were not all alike. The layer said nothing; it cannot know what a shader meant to
write.

@terminal renders/make.out 22-26

Written after `reportIntersectionEXT` instead of before it, the normal is undefined, though this GPU drew the frame as
written: in twenty processes, and in five runs of `RunApps`, all six checks passing (`renders/variants.out`, lines 442 to 491).
None of the three texts says in words when a report takes its hit attribute: not Vulkan 1.3.275, not
`GLSL_EXT_ray_tracing`, not `SPV_KHR_ray_tracing`. What they say points one way. The report is a shader call: "If the
intersection occurred within the current ray interval, the any-hit shader corresponding to the current intersection
shader is invoked", and "If the intersection is not ignored in the any-hit shader ... true is returned"
(`GLSL_EXT_ray_tracing`). The hit is decided inside the call, so only a value written before it is defined to reach
the hit. On this GPU even an any-hit shader added to the group, one that ignores every hit whose normal is not one
long, saw the late value: all six checks passed, in each of three runs (lines 860 to 889;
with the normal written first, lines 850 to 859; and the control, an any hit
that ignores every hit, 1 of 6, lines 890 to 950). So no check here
can see the late write; it is still wrong, and another GPU may show it.

## Step 4 · Measured: boxes too small, the wrong kind of group, the wrong space {background}

@terminal renders/make.out 14-21

@figure small

@image 122-small.png Boxes at 60 per cent of the radius: each sphere cut to a square, the part seen through its box.

The intersection shader runs only for a ray that enters a box, so a box smaller than its sphere cuts the sphere down to
what is seen through the box: 414 pixels, not 672. The shader still reports the sphere's own [[surface]], much of which lies
outside the box, in front of it, and those hits were drawn as reported: (18, 16) kept the colour of the frame as written.
The rays that entered no box never asked the shader at all. A box must hold its shape.

With a triangles hit group, no sphere was drawn at all: the frame was the sky. The specification forbids it: a hit group
reached from geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR` "must have been created with
VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR" (`VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-04736`). The
layer, run with its default settings, said nothing.

@terminal renders/make.out 27-30

With the ray taken in world space, `gl_WorldRayOriginEXT` in place of the object-space origin, the shader solved for
spheres half a unit nearer the camera than they are, and lit the wrong points of them: 976 pixels drawn as sphere, not 672, and 992 unlike the frame as written. With the
[[instance]] not [[moved]], the two spaces would be one and the mistake would not show: measured on the scene as it was
before the move, centres at z 0 and the identity transform, the world-space shader passed all six checks
(lines 543 to 552). That is what the move is for.

## Step 5 · What the app does, and its mistakes {background}

Lesson 121's app, with three boxes in place of the arrow's triangles: one bottom level of the three, opaque; one
instance of it, [[moved]] by (0, 0, -0.5); four stages and three groups, the hit group a procedural one of `shader.rint`
and `hit.rchit`; recursion 1; a binding table of one record a region. The finished app changed one way at a time,
through `RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| the far root | stage 5, 2 of 6 | (18, 16) rgb(95, 21, 21): the spheres dark |
| the normal never written | stage 5, 2 of 6, in each of five runs | (18, 16) rgb(57, 13, 13): ambient only |
| the normal written after `reportIntersectionEXT` | passes here, 6 of 6, in each of five runs | undefined by every text: Step 3 |
| the normal not normalised | stage 5, 2 of 6 | (18, 16) rgb(99, 22, 22): the checked pixels dimmer |
| `reportIntersectionEXT` left out | stage 3 | the shader's check: it reports nothing |
| the ray in world space, not object space | stage 5, 2 of 6 | (18, 16) rgb(185, 41, 41) |
| the same, on the scene before the move | passes, 6 of 6 | |
| the instance not [[moved]] | stage 5, 2 of 6 | the same four pixels off |
| the boxes at the world centres, z 0 | stage 5, 5 of 6 | (51, 21) the sky's: the sphere's edge cut |
| the boxes at 60 per cent of the radius | stage 5, 3 of 6 | (35, 36) the sky's colour |
| the boxes not opaque | passes, 6 of 6 | |
| a triangles hit group | stage 5, 1 of 6 | every sphere pixel the sky's |
| the procedural group's two shaders the other way round | stage 4 | the engine refuses the pipeline |
| the colour by the custom index | stage 5, 2 of 6 | every sphere red |
| the Lambert term not cut off at 0 | stage 5, 5 of 6 | (43, 27) rgb(4, 15, 4), below the ambient |
| the light's direction not normalised | stage 5, 2 of 6 | the checked pixels brighter |
| the camera in `shader.rgen`, not `gen.rgen` | stage 3 | `shader.rgen` compiled as the intersection, and failing |
| Lesson 121's camera, `gl_RayFlagsNoneEXT` | passes, 6 of 6 | |
| `shader.rint` not made yet, the rest written | stage 3 | "The assignment's shader checks are for a .rint shader" |

Four rows pass. The normal written after the report, which no text defines: Step 3 says why no check here can see it,
even with an any-hit shader in the group. The world-space ray on the scene before the move: it shows what the move is for (Step 4). The boxes not opaque, and Lesson 121's camera flag: with no any-hit shader in the group, the geometry's opaque flag and the ray's flags have nothing to change, on any GPU; Steps 7 and 9 say so.

# Part 2 · Where the code goes

## Step 6 · Five files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson122/main.cpp` (new) | Lesson 121's app, the boxes, the [[moved]] instance, the procedural hit group | 7 |
| `apps/lesson122/shader.rint` (new) | the intersection: the quadratic and the normal | 8 |
| `apps/lesson122/gen.rgen` (new) | the camera: your Lesson 120 `shader.rgen`, byte for byte | 9 |
| `apps/lesson122/sky.rmiss` (new) | the sky: your Lesson 120 `sky.rmiss`, byte for byte | 9 |
| `apps/lesson122/hit.rchit` (new) | the closest hit: the colour by the box, lit by the normal | 10 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 122`
(Linux: `./RunApps.sh 122`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new: Lesson 121's app, with three boxes in place of the arrow's triangles. The same device, functions, set,
table and trace; one bottom level of three boxes, one around each sphere; one [[instance]] of it, [[moved]] by (0, 0, -0.5),
in the top level; and a procedural hit group in place of the triangles one. Its result is the frame in `--out` and exit
code 0; anything that fails is logged, and the program ends with another code. Until `shader.rint` exists `RunApps`
stops before it runs the app, so for now it only has to build. `main.cpp` includes the engine headers whose names it
uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses.

@idea
A box is all Vulkan knows of a procedural shape, so the boxes are the app's whole description of the scene, and they
must agree with the intersection shader in two ways: in order, since the shader picks its sphere by the index of the box
hit, and in size, since a ray that misses a box never asks the shader (Step 4). The hit group changes kind: a procedural
group takes the intersection shader as its first stage. Everything else carries over from Lesson 121, the binding table
included: still one record a region. The figure is the boxes and the rays that ask.

@figure boxes

@rules
== From Lesson 121
Lesson 121's app (your Step 7 there), renamed: the log category `Lesson122`, the program `lesson122`, the title "Intersection shaders"; without the arrow, its bottom level and the function that made it, and `TurnAndMove`; the function that builds a structure from one geometry kept | the scene is the three spheres: the checks read those and nothing else.
the rest of Lesson 121's app as it was, rule for rule: the device and its features, the functions by `vkGetDeviceProcAddr`, the pool on the graphics queue's family, the build's barrier to the ray tracing stage, the frame, the set with binding 1 for the ray generation stage, the pipeline's [[layout]] built with the set's, recursion 1, the table of one record a region, the trace's commands, each structure destroyed | the same reasons as there: this lesson changes the geometry and the hit group, not how the pipeline is made or run.
== The boxes
the three spheres, in object space, as a centre and a radius each, in this order: (-0.45, 0.35, 0.5) and 0.28; (0.45, 0.35, 0.5) and 0.28; (0, -0.40, 0.5) and 0.33 | the intersection shader keeps the same three in the same order (Step 8) and picks one by `gl_PrimitiveID`, the box's index: box 0 must be sphere 0's.
each box a `VkAabbPositionsKHR` of the centre less the radius and the centre plus it, on x, y and z; the three in a buffer with the acceleration structure build input usage and a device address | the smallest box that holds its sphere. At 60 per cent of the radius, each sphere was cut to its box, (35, 36) the sky's, 3 of 6 (lines 317 to 358). Boxes at the spheres' world centres, z 0, in place of their object-space ones: the boxes stood half a unit behind the spheres, smaller on screen, and cut 100 pixels off their outer edges: (51, 21) the sky's, 5 of 6 (lines 604 to 624).
the geometry: type `VK_GEOMETRY_TYPE_AABBS_KHR`, flags `VK_GEOMETRY_OPAQUE_BIT_KHR`, its `aabbs` member's `sType` `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR`, the buffer's address, and the stride `sizeof(VkAabbPositionsKHR)`, 24 bytes; the bottom level built from it with a count of 3 | the boxes are three primitives of one geometry. Opaque: there is no any-hit shader to run, and the camera's ray is flagged opaque anyway (Step 9), so here the flag changes nothing: without it, 6 of 6 (lines 830 to 839); checked only by reading it.
== The instance
one [[instance]] through `MakeInstance`: its transform a move by (0, 0, -0.5), the bottom level's address; the top level of the one | the move brings the spheres from z 0.5 in object space to z 0 in the world, where the checks see them. Not [[moved]], the spheres stood half a unit nearer the camera: the four lit pixels the checks read came out wrong, 2 of 6 (lines 553 to 603).
== The pipeline
the four files `gen.rgen`, `sky.rmiss`, `hit.rchit` and `shader.rint`, from the app's folder, by `AddShader` | the app loads them by those names. The camera is `gen.rgen`, not `shader.rgen`, as in Lesson 121: stage 3 checks a file named `shader` with the ray generation extension before one with the intersection extension. Measured: stage 3 then compiled `shader.rgen` as the intersection and stopped on "'rayPayloadEXT' : not supported in this stage: intersection" (lines 817 to 829).
general groups for `gen.rgen` and `sky.rmiss`, in that order, then one procedural hit group, the intersection shader as its first argument and the closest hit as its second | `AddProceduralHitGroup` takes the intersection, the closest hit, then the any hit, which this group has none of (Lesson 119). A triangles hit group for the boxes drew no sphere at all: 1 of 6, and `VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-04736` forbids it (Step 4; lines 359 to 419). The two shaders the other way round: stage 4, the engine's builder refused the pipeline, "group 2: its closest hit, stage 3, is an intersection stage" (lines 797 to 816).

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 8.

@hint
Your Lesson 121 app's Step 7. The boxes go straight into a `VkAccelerationStructureGeometryKHR`: there is no engine
helper for box geometry, as `DescribeTriangles` is for triangles. `AsInstanceDesc`'s `transform` is column-major
(Lesson 114): a move sits in its last column. `RtPipelineBuilder::AddProceduralHitGroup` (Lesson 119).

@pseudo
from your Lesson 121 app: rename to Lesson122 / "lesson122",
    Arguments("lesson122", "Intersection shaders")
    take out the arrow, bottom and TurnAndMove; keep build
spheres = {(-0.45, 0.35, 0.5), 0.28}, {(0.45, 0.35, 0.5), 0.28},
          {(0, -0.40, 0.5), 0.33}                (object space)
for k in 0 to 2: boxes[k] = {centre - r, centre + r} on x, y, z
boxBuffer = buffer(sizeof boxes, BUILD_INPUT_READ_ONLY, boxes)
geometry: AABBS, OPAQUE, aabbs.sType AABBS_DATA,
          aabbs.data = boxBuffer's address, stride 24
blas = build(BOTTOM, geometry, 3)
MakeInstance(transform = move (0, 0, -0.5), blas); not made: Fail
the top level of the one
gen = AddShader(folder / "gen.rgen"); sky = ... "sky.rmiss"
hit = ... "hit.rchit"; sphere = ... "shader.rint"
AddGeneralGroup(gen), (sky); AddProceduralHitGroup(sphere, hit)
the rest as Lesson 121's: SetMaxRecursionDepth(1), the set's layout,
    the table, the commands, the frame to --out, the end

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes the first, `shader.rint`.

## Step 8 · The intersection {think}

@job
`shader.rint`, new: the intersection shader, run for each box a ray enters. It works out whether the ray meets the
sphere inside that box, and if it does, writes the normal at the nearer meeting point into the hit attribute and reports
the distance to it; if the ray passes the sphere by, it reports nothing, and the ray goes on. Its one declaration is
the hit attribute of Step 1's contract.

@idea
Put the sphere's centre at the origin and the question becomes algebra: the ray `o + t d`, with `o` now measured from the
centre, meets the sphere where `|o + t d|` is the radius, a quadratic in `t` (Step 2's figure). With `a = d · d`,
`b = o · d` and `c = o · o − r²`, its roots are `(−b ± √(b² − ac)) / a`; a negative `b² − ac` means no root, the ray
passes by. The nearer root, with the minus, is the front of the sphere. Everything is in object space, where the boxes
and the centres are, and the normal there is the meeting point less the centre, made one long. It must be written before
the report, since the report is where the hit is handed on: an any-hit shader, if the group had one, runs inside the
call (Step 3).

@figure roots

@rules
`#version 460`, with `GL_EXT_ray_tracing` | as Lesson 120, Step 9: the compiler refuses a ray tracing shader below 460.
the file `shader.rint`, beside `main.cpp` | stage 3 checks it (the spec says `methods rint`), and the app loads it by that name (Step 7). With no `.rint` file in the folder, stage 3 stops: "The assignment's shader checks are for a .rint shader" (lines 436 to 441).
the hit attribute of Step 1, a `vec3` | "The hit attribute structure read in an any-hit or closest hit shader must be the same structure as the hit attribute structure written in the corresponding intersection shader in the same hit group" (Step 1): the closest hit reads a `vec3`.
the three spheres of Step 7, in its order, in object space; the one for this box picked by `gl_PrimitiveID` | box k holds sphere k (Step 7).
the ray in object space: `gl_ObjectRayOriginEXT` less the centre, and `gl_ObjectRayDirectionEXT` | the centres are in object space, and the [[instance]] is [[moved]], so the world's ray is not the box's. In world space: the shader solved for spheres half a unit nearer the camera, (18, 16) rgb(185, 41, 41), 2 of 6 (lines 492 to 542). On the scene before the move, the world-space shader passed (Step 4): the move is what lets a check see it.
`a`, `b`, `c` and the discriminant `b² − ac` as the idea's; nothing reported when it is below 0 | a ray can enter the box and pass the sphere by (Step 1's figure, ray B): then nothing is hit, and the ray goes on to the sky.
the nearer root, `(−b − √(b² − ac)) / a` | the [[surface]] the ray reaches first. The far root: (18, 16) rgb(95, 21, 21), the spheres dark, 2 of 6 (Step 3; lines 11 to 61).
the normal: the meeting point less the centre, `o + t d`, normalised | the closest hit lights by it as a unit vector. Not normalised: its length is the radius, 0.28 or 0.33, and the lit pixels the checks read came out dimmer, (18, 16) rgb(99, 22, 22), 2 of 6 (lines 625 to 675).
the normal written, and before `reportIntersectionEXT(t, 0)` | never written, the closest hit read an attribute nobody wrote: (18, 16) rgb(57, 13, 13), 2 of 6, in each of five runs (lines 62 to 316); undefined, so another GPU may give another colour. Written after the report, the value is undefined: no text defines a late write, and the report is a call inside which an any-hit shader runs (Step 3). This GPU drew the right frame anyway, 6 of 6 in five runs (lines 442 to 491), even with an any-hit shader in the group, so no check here can see it.
`reportIntersectionEXT` with the root and the hit kind 0 | the report is the only way a procedural shape is hit. Stage 3's check "The intersection shader reports what it found" looks for `OpReportIntersectionKHR`; left out, stage 3 stopped (lines 420 to 435). The kind is a number the closest hit could read with `gl_HitKindEXT`; this one does not.

@checks Stage 3 checks this file, and passes. Then stage 4 stops: the app's pipeline needs all four shaders, and the first it loads, `gen.rgen`, is not there yet (What you see now).

@hint
GLSL's `dot` and `sqrt`; `gl_PrimitiveID` indexes a `const vec4` array as well as any `int` does, a centre in `xyz` and
the radius in `w`. A bare `return` before the report is how the shader reports nothing.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the hit attribute of Step 1 (vec3 normal)
S = the three spheres of Step 7, (centre, radius) each, in object space

main:
    s = S[gl_PrimitiveID]
    o = object ray origin - s.centre; d = object ray direction
    a = dot(d, d); b = dot(o, d); c = dot(o, o) - s.r * s.r
    disc = b * b - a * c
    if disc < 0.0: return                     (the ray passes by)
    t = (-b - sqrt(disc)) / a                 (the nearer root)
    normal = normalize(o + t * d)
    reportIntersectionEXT(t, 0)

@mine

@seen Stage 3 passes: the intersection shader reports. Stage 4 stops on "FileNotFound: apps/lesson122/gen.rgen": the pipeline needs all four shaders, and the first it loads is the camera, which Step 9 writes with the sky.

## Step 9 · The camera and the sky {quick}

@job
`gen.rgen` and `sky.rmiss`, new here and yours already: the same as your Lesson 120 `shader.rgen` and `sky.rmiss`, byte
for byte, the first saved as `gen.rgen`. The camera sends one ray through each pixel's centre and writes back the
colour it brings; the sky colours a ray that hits nothing. Lesson 121 traced the camera's ray with `gl_RayFlagsNoneEXT`
for its any hit; this lesson has none, and goes back to Lesson 120's `gl_RayFlagsOpaqueEXT`.

@idea
Nothing about the camera or the sky depends on what the rays hit: a procedural sphere and a triangle are both just a
hit to the ray generation shader, which only gets the payload back. So the two shaders are Lesson 120's unchanged. The
opaque flag is right again: with no any-hit shader in the hit group, an opaque ray loses nothing, and the traversal
never stops to look for one.

@rules
`gen.rgen`: Lesson 120's `shader.rgen`, its Step 9's rules, with the trace's flags `gl_RayFlagsOpaqueEXT` | the checks read the spheres where that camera sees them. Lesson 121's `gl_RayFlagsNoneEXT` passes too, 6 of 6 (lines 840 to 849): with no any-hit shader, the flag changes nothing here.
the file `gen.rgen`, not `shader.rgen` | Step 7: stage 3 checks a `shader.rgen` before `shader.rint` (lines 817 to 829).
`sky.rmiss`: Lesson 120's, unchanged, its Step 10's rules | the check at (4, 4) expects the sky, rgb(100, 120, 171).
the declarations of Step 1 | Step 7's set has the frame at binding 0 and the scene at binding 1, and the payload is the same `vec3` at location 0 in the three shaders that use it.

@checks Stage 4 still stops: the pipeline needs `hit.rchit` as well (What you see now).

@hint
Your own Lesson 120 files: copy them as they are.

@pseudo
gen.rgen = your Lesson 120 shader.rgen, unchanged
sky.rmiss = your Lesson 120 sky.rmiss, unchanged

@mine

@seen Both compile: the log says "Ray generation shader compiled" and "Miss shader compiled". The pipeline now stops at the last of its four shaders, `hit.rchit`, which Step 10 writes.

## Step 10 · The closest hit {quick}

@job
`hit.rchit`, new: the closest-hit shader, run once for each camera ray whose nearest reported hit is a sphere. It picks
the sphere's colour by the index of its box, lights it by the normal the intersection shader wrote, and writes the lit
colour into the camera ray's payload. Its declarations are Step 1's: the incoming payload at location 0 and the hit
attribute.

@idea
The closest hit knows nothing of spheres: what it gets is what the intersection shader left in the hit attribute, and
the index of the box. Lighting is one dot product: the normal against the direction to the light, the Lambert term,
cut off at 0 where the point faces away. Then a quarter of the colour always, the ambient, and three quarters more by
the Lambert term, so the side away from the light is dim but not black.

@rules
`#version 460`, with `GL_EXT_ray_tracing` | as Step 8.
the file `hit.rchit` | the app loads it by that name, as the procedural group's closest hit (Step 7).
the declarations of Step 1 | the payload is the `vec3` at location 0 that `gen.rgen` traces with; the attribute is the `vec3` the intersection shader writes.
the base colour by `gl_PrimitiveID`: 0 is (0.9, 0.2, 0.2), 1 is (0.2, 0.8, 0.2), 2 is (0.2, 0.4, 0.9) | box k is sphere k. By the [[instance]]'s custom index, 0 for the one [[instance]], every sphere came out red: 2 of 6, (32, 45) rgb(157, 35, 35) (lines 746 to 796).
the Lambert term: the normal dotted with the light's direction (0.5, 0.7, 0.6) normalised, and 0 where that is below 0 | a point facing away from the light gets nothing from it, and keeps its ambient: the check at (43, 27), on the green sphere's far side, expects rgb(13, 51, 13). Without the cut-off the term went below 0 and took the ambient away: (43, 27) rgb(4, 15, 4), 5 of 6 (lines 676 to 694). The light's direction not normalised: its length is 1.05, and the lit pixels the checks read came out brighter, (18, 16) rgb(214, 47, 47), 2 of 6 (lines 695 to 745).
the colour: the base times (0.25 + 0.75 × the Lambert term) | the checks expect rgb(206, 46, 46) at (18, 16), the red sphere's lit side; rgb(35, 70, 157) at (32, 45), the blue sphere; rgb(50, 101, 227) at (35, 36).

@checks All six picture checks start passing at once: each needs all four shaders.

@hint
GLSL's `max`, `dot` and `normalize`. `gl_PrimitiveID` is an `int`, available in the closest hit too.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the two declarations of Step 1 for hit.rchit

main:
    base = (0.9, 0.2, 0.2) if gl_PrimitiveID is 0,
           (0.2, 0.8, 0.2) if 1, else (0.2, 0.4, 0.9)
    lambert = max(dot(normal, normalize((0.5, 0.7, 0.6))), 0.0)
    colour = base * (0.25 + 0.75 * lambert)

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 122           # Linux: ./RunApps.sh 122
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's change of scene (the spheres in object space and the [[moved]] instance), the move of the four shaders out of the folder and the module [[layout]]'s include lines, so it has not been repeated on Windows.

@box At work
Procedural geometry is for shapes that triangles describe badly or wastefully: exact spheres for particles and
molecules, hair and curves, signed distance fields, and voxels, where a box is the shape. The intersection shader costs a
shader call for every box a ray enters, where triangles cost none, so boxes are kept tight and the shader returns early
when the ray passes by.
@end

# Where this shows up next

- [Lesson 123](lesson:123) is the shader binding table.
