lesson: 122
title: Intersection shaders
emoji: 🔮
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 121, about ten minutes. A colleague's corners come out in each other's colours. Before you open a
hint, say whose weights `bary.x` and `bary.y` are.

@fixit 121a

# Before you start

@outcome
Two apps of yours in which nothing is made of triangles, on your framework, and `RunApps` checks both. App A is a
strand of DNA: eighty beads, each an exact sphere. The bottom level holds only a **box** around each bead; an
**intersection shader** solves the ray-sphere quadratic inside the box and reports where the ray meets the bead, and
the closest-hit shader lights that point with Blinn-Phong. App B is green hills with lakes and snow under a layer of
broken cloud: the ground is a height field that its intersection shader marches through, tile by tile, each tile a
box; the clouds are one thin box whose intersection shader finds a plane and whose any-hit shader cuts the gaps; and
the ground's shadow rays pass through the gaps too. Measured first, on the course's GPU, with a small program in plain
Vulkan: three spheres in three boxes, and six ways to get them wrong.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A box, and a shader that finds the shape inside it {background}

Until now every bottom level held triangles, and Vulkan itself worked out where a ray meets each one. A bottom level
can hold **boxes** instead: geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR`, an array of `VkAabbPositionsKHR`, each six
floats, the box's least and greatest x, y and z. Vulkan knows only the box. In the specification's words, "An
intersection shader for a primitive is executed whenever its axis-aligned bounding box is hit by a ray": the shader
works out whether, and where, the ray meets the shape inside, and says so with `reportIntersectionEXT(t, kind)`: the
distance along the ray, and the **hit kind**, a number of the shader's own choosing that the closest hit can read.

That makes each box a **procedural** shape, and its hit group a **procedural hit group**: an intersection shader, and
the closest hit (and any hit, if it has one) that run for what it reports. What the intersection shader works out for
the closest hit, it writes into a `hitAttributeEXT` variable before it reports. The specification: "An intersection
shader communicates with any-hit and closest shaders by generating attribute values that they can read", and "If an
intersection shader is present, the hit attribute structure read in an any-hit or closest hit shader must be the same
structure as the hit attribute structure written in the corresponding intersection shader in the same hit group" (the
three quotes are from Vulkan-Docs 1.4.357). Here both declare a `vec3`, the normal.

@figure boxes

Part 1 measures with a small program of its own, in plain Vulkan, of four shaders:

- `shader.rint`, **the intersection**: it keeps three spheres, a centre and a radius each, in object space, and picks
  one by `gl_PrimitiveID`, the index of the box hit.
- `hit.rchit`, **the closest hit**: it colours by the same index, red, green and blue, and lights by the normal it reads,
  with a light in the direction (0.5, 0.7, 0.6), up, right and toward the camera: the base colour times (0.25 + 0.75 ×
  the Lambert term), so a point facing away from the light keeps a quarter of its colour, its **ambient**.
- `gen.rgen` and `sky.rmiss`: the camera and the sky of Lesson 120's program ([Lesson 120](lesson:120#step-1), Step 1,
  its `shader.rgen` and `sky.rmiss`, byte for byte): the camera's ray traced with `gl_RayFlagsOpaqueEXT`, and the sky.

What the shaders share is fixed by the program's set and by one another: the frame and the scene at their bindings,
the camera ray's payload, and the hit attribute:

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
[[moved]]; the four shaders; a procedural hit group of the intersection and the closest hit (`renders/measure122.cpp`,
run by `renders/make.sh`). Measured with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318), last on 22 November, with the same output and the same three pictures as before. What the program printed is
in `renders/make.out`; what the layer said goes to `renders/words.out`, which is empty. The program has a messenger of
its own: it takes the layer's validation errors only, and lets the call go on. So "the layer reported no error" below
means just that, through this messenger; a warning would not have been seen:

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
processes of its own, and the frames were not all alike. The layer reported no error; it cannot know what a shader meant to
write.

@terminal renders/make.out 22-26

Written after `reportIntersectionEXT` instead of before it, the normal is undefined, though this GPU drew the frame as
written, in twenty processes; App A of this lesson, with the same change, passed all seven of its checks (Step 6, run
a03). The specification says when a report takes its hit attribute (Vulkan-Docs 1.4.357, the ray traversal chapter):
"The generated intersection candidate includes the values stored in variables with the HitAttributeKHR storage class
at the time OpReportIntersectionKHR is executed." `OpReportIntersectionKHR` is what `reportIntersectionEXT` compiles
to. The sentence is new: Vulkan 1.3.275 does not have it, and `GLSL_EXT_ray_tracing` and `SPV_KHR_ray_tracing` do not
say it in words. What `GLSL_EXT_ray_tracing` does say points the same way. The report is a shader call: "If the
intersection occurred within the current ray interval, the any-hit shader corresponding to the current intersection
shader is invoked", and "If the intersection is not ignored in the any-hit shader ... true is returned". The hit takes
the attribute as it stands at the call, and here nothing had been written to it by then: its value is undefined. No
check here can see the late write; it is still wrong, and another GPU may show it.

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
layer, run with its default settings, reported no error.

@terminal renders/make.out 27-30

With the ray taken in world space, `gl_WorldRayOriginEXT` in place of the object-space origin, the shader solved for
spheres half a unit nearer the camera than they are, and lit the wrong points of them: 976 pixels drawn as sphere, not
672, and 992 unlike the frame as written. With the [[instance]]'s transform the identity, the two spaces would be one and
the mistake could not show: that is what the move is for. App A's [[instance]] is scaled and turned as well, and there
the same mistake loses every bead (Step 6, run a04).

## Step 5 · Two apps: a strand of DNA, and hills under broken cloud {background}

Steps 1 to 4 measured a procedural hit group with a program in plain Vulkan. Now two apps of yours each build one on
your framework, as Lesson 121's apps did: the structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`, the
pipeline with Lesson 119's `RtPipelineBuilder`, the shader binding table laid out by hand (the framework's own comes in
Lesson 123), and a trace into an image of the app's own, blitted onto the target ([Lesson 37](lesson:37#step-16),
Step 16: a swapchain's image has no storage usage). What is new is the geometry and the hit group. There is no
`DescribeTriangles` for boxes: each app fills a `BlasGeometry` itself, as Lesson 114's `DescribeTriangles` fills one for
triangles ([Lesson 114](lesson:114#step-8), Step 8): the geometry's type, its flags, the address and stride of its
data, and the range's `primitiveCount`, which for boxes is the number of boxes.

**App A, a strand of DNA.** Two backbones wind round each other, twenty rungs of base pairs between them: eighty beads,
each a sphere with a centre, a radius and a colour, kept in a storage buffer the shaders read. The bottom level holds a
box around each bead. Its one [[instance]] is scaled by 0.8, turned -75 degrees about z and [[moved]] in front of the camera,
so the helix's own space is not the world's, and a ray's direction in it is not of length 1: the intersection shader
must solve the quadratic with `a`, `d · d`, as it is (1.5625 here), and the closest hit must turn the normal it is handed
into the world. The closest hit lights each bead with Blinn-Phong ([Lesson 09](lesson:09#step-7), Step 7): ambient, a
diffuse term cut off at 0, and a white highlight from the halfway vector.

@figure space

**App B, hills under broken cloud.** The ground is a **height field**, a height for every x and z, three waves summed,
with lakes where it dips below -1.2. No shape inside a box could be simpler to describe, or harder to find with a
formula: the ground's intersection shader **marches**. From where the ray enters the tile's box, it steps along the
ray, each step four tenths of the ray's height above the ground, so the steps grow short where the ground comes near,
and the first point found below the ground is halved back towards it eight times. 120 tiles, each a box from just
below the lakes to just above the tile's highest ground, keep each march short. The clouds are a second geometry of the
same bottom level, one thin box, not opaque: its intersection shader finds where the ray crosses the plane at height 10,
and its any-hit shader ([Lesson 121](lesson:121#step-11), Step 11) ignores every candidate where the cloud is thin, so
the sky shows through the gaps. The ground's closest hit asks a shadow ray ([Lesson 120](lesson:120#step-13), Step 13)
whether the sun is seen, past the hills, and through the gaps: the shadow ray is not opaque, so the clouds' any hit
cuts the same gaps for it, and the clouds' shadows lie on the ground.

@figure march

@image 122-reference-a.png,122-reference-b.png The two finished apps, as `RunApps` captures them, each 640 by 360: App A, and App B.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` said is in `renders/appvariants.out`, without the paragraphs under a failed check and with at most ten of
the log's error and warning lines a run; the validation layer is 1.4.357). A run named a.. changes App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 122 | the far root of the quadratic, (−b + √disc) / a | stage 5, 4 of 7 | the beads' backs: the lit front its ambient |
| a02 | 122 | the hit attribute never written | stage 5, 4 of 7 | the lit front its ambient: whatever the attribute held |
| a03 | 122 | the normal written after `reportIntersectionEXT` | passes, 7 of 7 | none: undefined, as Step 3 says |
| a04 | 122 | the ray taken in world space, `gl_WorldRayOriginEXT` and `gl_WorldRayDirectionEXT` | stage 5, 1 of 7 | no bead drawn |
| a05 | 122 | `a` taken as 1, as if the direction were of length 1 | stage 5, 1 of 7 | every distance and normal wrong |
| a06 | 122 | no test of the discriminant: the square root of a negative number | stage 5, 6 of 7 | dark patches where a ray misses its bead |
| a07 | 122 | `reportIntersectionEXT` left out | stage 3 | "The intersection shader reports what it found" |
| a24 | 122 | `t = −b / a`, the point nearest the centre, without the square root | stage 3 | "It solves the quadratic" |
| a08 | 122 | a triangle hit group of the closest hit for the boxes | stage 5, 1 of 7 | no bead drawn, and the layer silent |
| a09 | 122 | the procedural group given the closest hit first and the intersection second | stage 4, exit code 1 | the builder's own sentences: "its closest hit, stage 2, is an intersection stage" |
| a10 | 122 | the beads' binding for the closest-hit stage only | stage 4, exit code 1 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" |
| a11 | 122 | the closest hit's normal left in the helix's space | stage 5, 3 of 7 | the beads lit from the wrong side |
| a12 | 122 | the geometry without `VK_GEOMETRY_OPAQUE_BIT_KHR` | passes, 7 of 7 | none: no any hit to run |
| a13 | 114 | each box 60 per cent of the radius either side of the centre | stage 5, 3 of 7 | every bead cut to its box |
| a14 | 114 | `primitiveCount` one less than the boxes, 79 | stage 5, 6 of 7 | the last bead gone |
| a15 | 114 | the stride never set: 0 | stage 5, 1 of 7 | only bead 0, and what lies inside its box |
| a16 | 114 | the transform given row by row: glm's matrix transposed | stage 5, 1 of 7 | the helix round the camera |
| a17 | 09 | the diffuse term without `max` | stage 5, 4 of 7 | the dark sides black |
| a18 | 09 | `H = L + V`, not normalised | stage 5, 4 of 7 | the lit faces white |
| a19 | 09 | the highlight multiplied by the material | stage 5, 6 of 7 | each highlight its bead's colour |
| a20 | 09 | `N` turned into the world and not normalised: 0.8 long | stage 5, 4 of 7 | every bead dimmer |
| a21 | 09 | `V` the ray's direction, not towards the camera | stage 5, 6 of 7 | the highlights [[moved]] |
| a22 | 09 | Phong's [[reflected]] ray in place of the halfway vector | stage 5, 6 of 7 | smaller highlights |
| a23 | 09 | the highlight without `max`: `pow` of a negative cosine | stage 5, 6 of 7 | black where `N · H` is negative |
| b01 | 122 | each step the whole height above the ground, not 0.4 of it | passes, 8 of 8 | none a check reads: 10 pixels by more than 12 levels |
| b02 | 122 | the first point found below the ground reported, without halving | passes, 8 of 8 | none a check reads: 749 pixels by more than 12 levels |
| b03 | 122 | each tile's box only as high as the ground at its four corners | stage 5, 7 of 8 | the hills cut off: the sky in their place |
| b04 | 122 | each tile's box from height 0 up, not from below the lakes | stage 5, 4 of 8 | the lakes and the valleys gone to sky |
| b05 | 122 | the march from `gl_RayTminEXT`, not from where the ray enters the box | stage 5, 6 of 8 | the far hills full of holes |
| b25 | 122 | the same, given 4000 steps in place of 96 | passes, 8 of 8 | none: the holes were the steps running out |
| b06 | 122 | a ray that comes into a box under the ground reports nothing | passes, 8 of 8 | none a check reads: 3 pixels |
| b10 | 122 | the ground found, never reported: `Report`'s call left out | stage 3 | "The ground's intersection shader reports what it found" |
| b07 | 122 | the cloud layer reports hit kind 0, the ground's | stage 5, 7 of 8 | the clouds coloured as ground, grey |
| b08 | 122 | the cloud's hit record first and the ground's second | stage 5, 1 of 8 | no ground, no clouds |
| b09 | 122 | the tiles' binding for the closest-hit stage, not the intersection | stage 4, exit code 1 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" |
| b11 | 121 | the cloud layer's geometry opaque, as the ground's | stage 5, 3 of 8 | one sheet of cloud, the ground all in its shadow |
| b12 | 121 | the camera's ray traced with `gl_RayFlagsOpaqueEXT` | stage 5, 7 of 8 | one sheet of cloud overhead, the shadows still broken |
| b13 | 121 | the shadow ray traced with `gl_RayFlagsOpaqueEXT` as well | stage 5, 4 of 8 | the gaps overhead, the ground all in shadow |
| b14 | 121 | `terminateRayEXT` in place of `ignoreIntersectionEXT` | stage 5, 3 of 8 | one sheet of cloud, the ground all in its shadow |
| b15 | 121 | the candidate ignored where the cloud is thick, not thin | stage 5, 0 of 8 | the clouds and the gaps changed places |
| b16 | 121 | the cloud's hit group without its any hit | stage 5, 3 of 8 | one sheet of cloud, the ground all in its shadow |
| b17 | 120 | the shadow ray sent to miss index 0, the sky's | stage 5, 4 of 8 | the ground in the sun darker |
| b18 | 120 | `sunSeen` not set to 0 before the shadow ray | stage 5, 6 of 8 | the clouds' shadows gone |
| b19 | 120 | the shadow miss shader leaves its payload alone | stage 5, 4 of 8 | the ground all in shadow |
| b20 | 120 | the shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT` | stage 4, exit code 139 | a segmentation fault |
| b21 | 120 | the shadow ray from the point itself, not lifted along the normal | stage 5, 7 of 8 | the slope read in the sun darker, rgb(92, 113, 99) |
| b22 | 120 | recursion depth 1, the camera's ray only | passes, 8 of 8 | none: not one pixel changed |
| b23 | 120 | the top level's binding for the ray generation stage only | stage 4, exit code 1 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |

The lessons are those each mistake belongs to: this lesson's (122), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Seven runs pass, each for a reason measured and said
where the code is written: the normal written after the report (a03: undefined, Step 3) and the geometry not opaque
(a12: there is no any hit), Steps 9 and 10; three changes to the march that move pixels no check reads, the whole
height a step (b01: 265 pixels), no halving (b02: 43,445) and a ray come in under the ground left unreported (b06: 3),
Step 16, counted in `renders/passing.out`; the march from the camera given 4000 steps (b25), which shows what b05's
holes were; and recursion depth 1 (b22: this GPU traced deeper than it was told, Step 20, as Lesson 120 found).

@image 122-a06-no-discriminant-test.png,122-a13-boxes-too-small.png Left: App A without the test of the discriminant (run a06): where a ray crosses a box and misses its bead, this GPU took the square root of a negative number as a hit, dark patches over the beads behind. Right: the boxes at 60 per cent of the radius (run a13), every bead cut to the part seen through its box.

@image 122-b05-march-ignores-the-box.png,122-b11-cloud-geometry-opaque.png Left: App B's march from the camera, not from where the ray enters the box (run b05): its 96 steps run out before the far boxes, and the far hills are full of holes. Right: the cloud layer's geometry opaque (run b11): the any hit never runs, the clouds are one sheet, and the whole ground lies in their shadow.

Some of the runs that fail show this GPU's answers to what Vulkan or GLSL leaves undefined, and another GPU may answer
otherwise: a hit attribute never written (a02), the square root of a negative number (a06), `pow` of a negative
number (a23), a payload of the wrong type (b17) and a payload never set (b18).

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files and ten {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/122a/Source/` (new) | `main.cpp`, `Helix.hpp`, `Helix.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/bead.rint`, `Shaders/bead.rchit` | 8 to 13 |
| `Apps/122b/Source/` (new) | `main.cpp`, `Terrain.hpp`, `Terrain.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/terrain.rint`, `Shaders/cloud.rint`, `Shaders/cloud.rahit`, `Shaders/surface.rchit` | 14 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks) and `expected.spec` (the
checks). Both READMEs give their shaders' declarations and constants: the sets, bindings, payload [[locations]], hit
attributes and types are the contract between the shaders and the app, and between one shader and the next, and the
checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, which gives back what it holds when the app is destroyed. Each app also uses two older lessons,
where it needs them:

- App A uses [Lesson 114](lesson:114) (a bottom level's geometry and its range, filled for boxes: the stride and the
  primitive count; and the [[instance]]'s transform, handed to `MakeInstance` column by column) and
  [Lesson 09](lesson:09) (Blinn-Phong: the ambient, the diffuse term cut off at 0, the white highlight of the halfway
  vector, every vector made of length 1).
- App B uses [Lesson 121](lesson:121) (an any-hit shader on geometry that is not opaque, ignoring the candidates it
  cuts, with rays that are not opaque) and [Lesson 120](lesson:120) (the closest hit that sends a shadow ray, its miss
  shader at miss index 1, the second record of the miss region, and recursion depth 2).

`RunApps 122` runs both apps, App A and then App B, each through the five stages; `RunApps 122a` runs only App A. Run
`RunApps.bat 122a` (Linux: `./RunApps.sh 122a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Helix.hpp` and `Helix.cpp`. The class
`Apps::Helix` makes the device Lesson 121's apps made, one that can build acceleration structures and run a ray
tracing pipeline, and each frame clears the whole target to a dark backdrop and leaves it in the layout the framework
expects. A GPU without one of the three extensions or the three features is not chosen, and a device that cannot be
made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The same start as Lesson 121's.** The class and one line of `main`; a `DeviceFeatureSet` with
   `ComputeOperations()`, three extensions and three features, moved into `CreateDevice`
   ([Lesson 120](lesson:120#step-8), Step 8, says why each is there); a frame of one command buffer that clears the
   target and leaves it in `FinalLayout()`.
2. **A stand-in for the picture.** Until the rays draw (Step 12), the target is cleared to `kBackdrop`, so a run has a
   picture to capture from the start.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Helix.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Helix`.
2. `Helix.hpp`: the class `Helix`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Helix.cpp`: include `Framework/Steps.hpp` (it declares `RunSteps()`; `App.hpp` does not include it); the constructor passes the name `"Helix"` and a one-line brief to `App`. In an unnamed namespace,
   `kBackdrop`, a `VkClearColorValue` of `0.10f`, `0.12f`, `0.18f` and `1.f`.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayTracingPipeline` and `bufferDeviceAddress`; return `CreateDevice()` given that set,
   moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`;
   `vkCmdClearColorImage()` to `kBackdrop`; the target to its `FinalLayout()`; end; return what `Submit()` returns.

@rules
the class `Apps::Helix`, derived from `FRG::Framework::App`, in `Source/Helix.hpp` and `Source/Helix.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features of Lesson 121's apps | the same reasons as there ([Lesson 120](lesson:120#step-8), Step 8): without `rayTracingPipeline`, the layer reported every ray tracing shader's module and the pipeline (FRG's messenger lets the calls go on), and the run failed on the error count at stage 4 (Lesson 120's run a26).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()`; one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework captures the target from its final layout.

@checks Stage 3 first looks for `Source/Shaders/bead.rint`, which Step 10 writes: no check is read until then.

@hint
Your Lesson 121 App A's Step 8, with the class's name and the clear colour changed. The trap: a `DeviceFeatureSet`
cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Helix>(argc, argv)

Helix(): App("Helix", "A strand of DNA: ...")

Setup: return RunSteps("Setup", {
    "device": features.ComputeOperations()
                  .RequireExtension(acceleration structure, deferred
                                    host operations, ray tracing pipeline)
                  .Require(accelerationStructure, rayTracingPipeline,
                           bufferDeviceAddress)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, kBackdrop, the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/bead.rint`, which Step 10 writes.

## Step 9 · The beads and their boxes {think}

@job
`Helix.hpp` and `Helix.cpp` again: one more step of `Setup`, `"scene"`, which builds what the rays will meet. The
README's eighty beads, made on the CPU, in a storage buffer the shaders will read; a box around each, in a buffer the
build reads; one bottom level of one geometry of **boxes**, filled by hand; and one top level of one [[instance]] of it,
scaled, turned and [[moved]]. Logged: `80 beads in 80 boxes: a bottom level of N bytes`. A buffer, a build or a record
that fails comes back from `Setup` as its error.

@idea
1. **The beads: what the shaders read.** Each bead is a centre, a radius and a colour, 32 bytes as two `vec4`s, the
   [[layout]] `std430` gives a struct of two `vec4`s, so the C++ struct and the shader's struct agree byte for byte. Rung k
   of the helix stands at height `kRise` times (k less 9.5), turned `kTwist` k degrees: its two backbone beads one unit
   either side of the axis, its two bases 0.45 either side. The buffer is a member: the shaders read it every frame.
2. **The boxes: all the bottom level knows.** For each bead, a `VkAabbPositionsKHR`: the centre less the radius and
   the centre plus it, on x, y and z, the smallest box that holds the sphere (Step 4). Box k must be bead k's: the
   intersection shader is told the box's index, `gl_PrimitiveID`, and reads the bead by it.
3. **A geometry filled by hand.** `DescribeTriangles` fills a `BlasGeometry` for triangles ([Lesson 114](lesson:114#step-8),
   Step 8); for boxes there is none, so the app fills the same fields: the geometry's `sType`, its type
   `VK_GEOMETRY_TYPE_AABBS_KHR`, its flags; the union's `aabbs` member, with its own `sType`, the boxes' device address
   and the stride from one box to the next, 24 bytes; and the range's `primitiveCount`, the number of boxes. The build
   reads exactly as many boxes as that count says, and the stride says where each one starts ([Lesson 114](lesson:114#step-4),
   Step 4, measured what a count one step off does to triangles).
4. **Opaque.** No any-hit shader comes in this app: the geometry is opaque, as `DescribeTriangles` makes triangles
   unless told otherwise.
5. **One instance, not in the world's place.** The transform, read from the right: a scale by 0.8, a turn of -75 degrees
   about z, a move to (0, -0.1, -6.2). With glm the product is written in the other order, the move first, and its 16
   floats go to `MakeInstance` as glm keeps them, column by column; `MakeInstance` turns them into the
   row-major 3 by 4 the record wants ([Lesson 114](lesson:114#step-3), Step 3, measured the floats copied as they lie).

@figure space

@plan
1. `Helix.hpp`: include `RayTracing/AsBuild.hpp` and `Resources/Buffer.hpp`; a private `BuildScene()`;
   the member `beads_`, a `std::optional` of `FRG::Resources::Buffer`, and `boxes_` and `scene_`, each a
   `std::optional` of `FRG::RayTracing::AccelerationStructure`.
2. `Helix.cpp`: include `Common/Maths.hpp` and `Core/Log.hpp`. In the unnamed namespace: a struct `Bead` of two `glm::vec4`, `centreRadius`
   and `colour`; the README's numbers as constants: `kRungs`, `20u`; `kRise`, `0.45f`; `kTwist`, `30.f`; `kStrand`,
   `1.00f`; `kStrandBead`, `0.30f`; `kBase`, `0.45f`; `kBaseBead`, `0.22f`; the two strands' colours and the four base
   pairs'; and `MakeBeads()`, which returns the eighty beads in the README's order. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
3. `BuildScene`: the beads from `MakeBeads()`; for each, its box pushed onto a vector of `VkAabbPositionsKHR`.
   A `HostBuffer()` of the beads with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"beads"`, moved into `beads_`; a
   `HostBuffer()` of the boxes with `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, named `"boxes"`, into a local optional buffer; its `DeviceAddress()`;
   any failure returned.
4. A `RayTracing::BlasGeometry`: its geometry's `sType`, `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR`;
   `geometryType`, `VK_GEOMETRY_TYPE_AABBS_KHR`; `flags`, `VK_GEOMETRY_OPAQUE_BIT_KHR`; in its `aabbs` member, `sType`
   `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR`, the address in `data.deviceAddress`, `stride`
   the `sizeof()` of `VkAabbPositionsKHR`; the range's `primitiveCount`, the number of boxes.
   `BuildBottomLevel()` of that one geometry, named `"beads"`, moved into `boxes_`.
5. The transform: a translate to `0.f`, `-0.1f`, `-6.2f`, times a turn of `-75.f` degrees about z (`glm::rotate()`
   takes radians: `glm::radians()` of the angle), times a scale by `0.8f`; an `AsInstanceDesc` of its 16 floats and the bottom level's `Address()`; `MakeInstance()`; if it refuses,
   return `Failed()` with `ErrorCode::InvalidArgument`.
6. `BuildTopLevel()` of the one record, named `"helix"`, moved into `scene_`; log the line with the number of beads,
   of boxes, and the bottom level's `Size()`.

@rules
== The boxes
each box the bead's centre less and plus its radius on x, y and z, in the bead's order | "A bead's edge, at the edge of its box". The box is all the bottom level knows (Step 4): at 60 per cent of the radius, every bead was cut to the part seen through its box, this pixel the backdrop's, rgb(52, 60, 76) for rgb(82, 60, 29), 3 of 7 (run a13).
the stride `sizeof(VkAabbPositionsKHR)`, 24 | the build reads box k at the address plus k strides. Never set, the stride is 0: every one of the 80 boxes was read as the first, every bead outside bead 0's box was gone, and 1 of 7 passed (run a15). The layer said nothing: 0 is a multiple of 8, all that `VUID-VkAccelerationStructureGeometryAabbsDataKHR-stride-03545` asks.
`primitiveCount` the number of boxes, 80 | "The last bead": the build reads as many boxes as the count says. One fewer, 79, and the last bead was never there, this pixel the backdrop's, rgb(57, 66, 84) for rgb(82, 77, 33), 6 of 7 (run a14). The layer said nothing: 79 boxes is a valid build.
the geometry `VK_GEOMETRY_OPAQUE_BIT_KHR` | with no any hit in the group, the flag changes nothing: without it, every check passed (run a12). Checked only by reading it; the README asks for it, as Lesson 121's opaque meshes had it.
== The beads and the instance
the beads in a buffer with storage-buffer usage, kept as a member | the shaders read it every frame through the set (Step 12): a descriptor must name a buffer that still exists when a trace reads it. Checked only by reading it.
the transform's 16 floats as glm keeps them, column by column, through `MakeInstance` | "The backdrop where no bead is". The same matrix given row by row, `glm::transpose()` of it: its move was lost and its turn went the other way, the helix stood around the camera, the corner rgb(82, 77, 33) for the backdrop's rgb(69, 80, 101), 1 of 7 (run a16), as Lesson 114, Step 3, measured for arrows.

@checks Still stage 3: `Shaders/bead.rint` is Step 10's.

@hint
Lesson 121's App A built its bottom level with `DescribeTriangles`; here you fill the same struct. `geometry.geometry`
is the `VkAccelerationStructureGeometryKHR`; its own `geometry` member is a union, and `aabbs` is the member to fill.
`std::span(&geometry, 1u)` is a span of one. The trap: a `BlasGeometry` starts all zero, so a stride you forget to set
is 0, which Vulkan accepts.

@pseudo
beads = MakeBeads()                      (the README's 80, in order)
for b in beads: boxes.push({b.centre - b.r, b.centre + b.r})
beads_ = HostBuffer(beads, STORAGE_BUFFER, "beads")
boxBuffer = HostBuffer(boxes, BUILD_INPUT_READ_ONLY | DEVICE_ADDRESS)
g = BlasGeometry{}
g.geometry: sType GEOMETRY_KHR, type AABBS, flags OPAQUE
g.geometry.geometry.aabbs: sType AABBS_DATA,
    data.deviceAddress = boxBuffer address,
    stride = sizeof(VkAabbPositionsKHR)
g.range.primitiveCount = boxes.size()
boxes_ = BuildBottomLevel(..., span(&g, 1), "beads")
place = translate(0, -0.1, -6.2) * rotate(radians(-75), z) * scale(0.8)
record = MakeInstance({place's 16 floats, boxes_->Address()})
none: Failed(InvalidArgument, ...)
scene_ = BuildTopLevel(..., span(&record, 1), "helix")
log beads.size() " beads in " boxes.size() " boxes: a bottom level of " ...

@mine

@seen Still stage 3. The scene is built when the app first runs, at Step 10.

## Step 10 · The intersection: the quadratic, in the helix's own space {think}

@job
`Shaders/bead.rint`, new: the intersection shader, run for each box a ray enters. It reads the bead of that box, works
out whether the ray meets it, and if it does, writes the normal at the nearer meeting point into the hit attribute and
reports the distance to it; if the ray passes the bead by, it reports nothing, and the traversal goes on. Its
declarations are the README's. `RunApps` checks it from now on, and runs the app.

@idea
1. **The bead of this box.** `gl_PrimitiveID` is the box's index in the geometry, and box k is bead k's (Step 9): its
   centre and radius are `beads[gl_PrimitiveID].centreRadius`.
2. **In the helix's own space.** The beads and the boxes are in the bottom level's space. `gl_ObjectRayOriginEXT` and
   `gl_ObjectRayDirectionEXT` are the ray in that space: the world's ray with the [[instance]]'s transform undone. The
   transform scales by 0.8, so undone it divides by 0.8, and the direction is 1.25 long, not 1. The distance `t` is
   the same in both spaces: the point at `t` along the object-space ray is the point at `t` along the world's, turned
   back. So `t` goes to `reportIntersectionEXT` as it is (the figure).
3. **The quadratic, whole.** With `o` the ray's origin less the centre and `d` its direction: `a = d · d`,
   `b = o · d`, `c = o · o − r²`, and the roots `(−b ± √(b² − ac)) / a` (Step 2's figure). `a` is 1.5625 here, so it
   stays in the formula.
4. **No root, nothing reported.** A negative `b² − ac` means the ray enters the box but passes the bead: return before
   the square root, which of a negative number is undefined.
5. **The nearer root, and its normal, first.** The minus sign gives the front of the bead. The normal is the point
   less the centre, `o + t d`, divided by the radius: the same as normalising it, the point being on the sphere; of
   length 1, in the helix's space. It is written before the report, since the hit takes the attribute as it stands
   when the report is executed (Step 3). The report's second argument is the **hit kind**: a number of the shader's
   own choosing, which the closest hit reads as `gl_HitKindEXT`, so that one closest hit can tell shapes apart (Step
   19). Here it is 0, the only kind.

@figure roots

@plan
1. `bead.rint`: GLSL version 460 and the extension `GL_EXT_ray_tracing`, required; the README's struct `Bead`, the
   beads at set 0, binding 2, and the hit attribute `normal`.
2. `main`: `bead`, the `centreRadius` of the bead at `gl_PrimitiveID` in `beads`; `o`, `gl_ObjectRayOriginEXT` less the bead's `xyz`; `d`,
   `gl_ObjectRayDirectionEXT`.
3. `a`, the `dot()` of `d` with itself; `b`, of `o` and `d`; `c`, of `o` with itself less the radius squared;
   `disc`, `b` squared less `a` times `c`. If `disc` is below `0.0`, return.
4. `t`, minus `b` less the `sqrt()` of `disc`, over `a`.
5. `normal`, `o` plus `t` times `d`, over the radius; then `reportIntersectionEXT()` of `t` and `0u`.

@rules
== The report
`reportIntersectionEXT(t, 0u)`, once the distance and the normal are found | stage 3's "The intersection shader reports what it found" looks for `OpReportIntersectionKHR`. Left out, stage 3 stopped there (run a07): nothing would ever be hit.
`#version 460` with `GL_EXT_ray_tracing` | the compiler refuses a ray tracing shader below 460 ([Lesson 120](lesson:120#step-10), Step 10, its run a28).
the normal written before the report | written after the report, the value is undefined (Step 3). On this GPU every check passed (run a03): checked only by reading it. Never written, the closest hit lit the beads by whatever the attribute held, the lit front rgb(82, 60, 29), its ambient, 4 of 7 (run a02); what an unwritten attribute holds is undefined, and another GPU may give another colour.
== The quadratic
the ray in the helix's own space: `gl_ObjectRayOriginEXT` and `gl_ObjectRayDirectionEXT` | the beads and the boxes are in the helix's space. With `gl_WorldRayOriginEXT` and `gl_WorldRayDirectionEXT`, the shader solved for beads round the world's origin, where no box is: no bead was drawn, 1 of 7 (run a04).
`a = d · d`, as it is | the direction is 1.25 long in the helix's space. With `a` taken as 1, every distance and every normal came out wrong, the lit front rgb(227, 179, 120) for rgb(225, 170, 92), the dark side rgb(79, 113, 157) for rgb(39, 58, 82), 1 of 7 (run a05).
the nearer root, `(−b − √disc) / a` | the front of the bead. The far root, `(−b + √disc) / a`, the back: the lit front came out its ambient, rgb(82, 60, 29), and the highlight's region 0.2356 for 0.84 to 0.91, 4 of 7 (run a01).
nothing reported when `disc` is below 0 | "A ray through a box that misses its bead". Without the test, the square root of a negative number, which GLSL leaves undefined: this GPU took the distance it gave as a hit, a dark patch over the bead behind, this pixel rgb(39, 58, 82) for rgb(103, 146, 200), 6 of 7 (run a06, the picture in Step 6).
`t` from the square root | stage 3's "It solves the quadratic" looks for `GLSL.Sqrt`. With `t = −b / a`, the point of the ray nearest the centre, stage 3 stopped there (run a24).

@checks

@hint
GLSL's `dot` and `sqrt`; `gl_PrimitiveID` is an `int`, and indexes `beads[]` as it is. A bare `return` is how an
intersection shader reports nothing. The trap: the world's ray, `gl_WorldRayOriginEXT`, compiles just as well.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
struct Bead { vec4 centreRadius; vec4 colour; }; beads at binding 2
hitAttributeEXT vec3 normal

main:
    bead = beads[gl_PrimitiveID].centreRadius
    o = gl_ObjectRayOriginEXT - bead.xyz; d = gl_ObjectRayDirectionEXT
    a = dot(d, d); b = dot(o, d); c = dot(o, o) - bead.w * bead.w
    disc = b * b - a * c
    if disc < 0.0: return                      (the ray passes by)
    t = (-b - sqrt(disc)) / a                  (the nearer root)
    normal = (o + t * d) / bead.w
    reportIntersectionEXT(t, 0u)

@mine

@seen Stage 3 passes: the shader reports, and takes a square root. The app runs for the first time, and still clears the target to `kBackdrop`, rgb(26, 31, 46) everywhere, so every check of the picture fails, the backdrop's too: its colour is the miss shader's, and the pipeline is Step 12's.

## Step 11 · The camera, the backdrop and a flat closest hit {quick}

@job
Three shaders, new, in `Source/Shaders/`: `camera.rgen`, Lesson 121's camera from the origin; `sky.rmiss`, miss index
0, the dark backdrop; and `bead.rchit`, the closest-hit shader, which for now gives each bead its own colour, flat,
from the buffer by `gl_PrimitiveID`. The light is Step 13's. Their declarations and constants are the README's.
Nothing loads them until Step 12 builds the pipeline.

@idea
1. **The camera: Lesson 121's.** One ray through the centre of each pixel, y turned over ([Lesson 120](lesson:120#step-10),
   Step 10), from `kEye`, the origin, and every channel stored through the sRGB curve
   ([Lesson 120](lesson:120#step-12), Step 12). The flags are `gl_RayFlagsOpaqueEXT`: there is no any hit here.
2. **The backdrop.** A ray that meets no bead ends in the miss shader: from `kLow` to `kHigh` by how high it points.
3. **The closest hit is told which box.** It runs once, for the nearest hit reported, and `gl_PrimitiveID` there is
   the same box's index the intersection shader had: the bead's colour is `beads[gl_PrimitiveID].colour`. A flat
   colour shows, once the pipeline runs, that each box found its bead, before any light is added.

@plan
1. `camera.rgen`: Lesson 121 App A's camera, `kEye` at the origin, the flags `gl_RayFlagsOpaqueEXT`, greatest distance
   `1000.0`; the README's bindings, payload and constants; the store through `Encode()`.
2. `sky.rmiss`: version 460 and `GL_EXT_ray_tracing`; the incoming payload `colour` at location 0; `kLow` and
   `kHigh`. Its `main`: `up`, `2.5` times the y of the normalised `gl_WorldRayDirectionEXT`, plus `0.5`, clamped to
   `0.0` and `1.0`; `colour`, the `mix()` of `kLow` and `kHigh` by `up`.
3. `bead.rchit`: the same version and extension; the README's `Bead` and the beads at binding 2, the incoming payload
   `colour` at location 0, the hit attribute `normal`. Its `main`: `material`, the `rgb` of the
   `colour` of the bead at `gl_PrimitiveID`; `colour`, `material`.

@rules
the camera's flags `gl_RayFlagsOpaqueEXT` | with no any-hit shader in the group, the flag changes nothing here: the geometry is opaque too (Step 9). Checked only by reading it.
the hit attribute declared in `bead.rchit` as in `bead.rint`, a `vec3` | "the hit attribute structure read in an any-hit or closest hit shader must be the same structure as the hit attribute structure written in the corresponding intersection shader in the same hit group" (Step 1).
the bead's colour by `gl_PrimitiveID` | the box's index, the same in both shaders of the group: box k is bead k. Checked only by reading it: no run changes it.

@checks

@hint
Your Lesson 121 App A's camera, with the flag back to opaque and the greatest distance 1000. The sky's `up` here has
no square root. The closest hit's incoming payload is a variable it writes, not a value it returns.

@pseudo
camera.rgen: Lesson 121's, kEye = (0, 0, 0),
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 1, 0, kEye, 0.001,
                direction, 1000.0, 0)

sky.rmiss:
    up = clamp(normalize(world ray direction).y * 2.5 + 0.5, 0.0, 1.0)
    colour = mix(kLow, kHigh, up)

bead.rchit:
    colour = beads[gl_PrimitiveID].colour.rgb       (flat, until Step 13)

@mine

@seen Nothing has changed: the pipeline that loads the three is Step 12's.

## Step 12 · The set, the pipeline with a procedural hit group, the table and the trace {think}

@job
`Helix.hpp` and `Helix.cpp` again: four more steps of `Setup`, and a frame that traces. `"picture"` makes the image the
rays write; `"set"` its set of three bindings, the third the beads for the intersection and the closest-hit stages;
`"pipeline"` the ray tracing pipeline of four stages and three groups, the third **a procedural hit group**;
`"binding table"` the table of three records. Each frame then traces one ray for each pixel and blits the picture
onto the target. Logged: `the binding table: 96 bytes, the miss record at 32, the hit record at 64`, with this GPU's
numbers.

@idea
1. **The picture, the trace and the blit: Lesson 121's.** An image of the target's size, `R8G8B8A8_UNORM`, with
   storage usage, written in `GENERAL`, then blitted onto the target ([Lesson 121](lesson:121#step-13), Step 13).
2. **The set: what each shader names.** Binding 0 the picture and binding 1 the top level, for the ray generation
   stage; binding 2 the beads, a storage buffer, for the intersection and the closest-hit stages, since both read it.
   A binding is visible only to the stages its [[layout]] names.
3. **A procedural hit group.** `AddProceduralHitGroup` takes the intersection first, then the closest hit, then an any
   hit, which this group has none of ([Lesson 119](lesson:119#step-9), Step 9). Its type is
   `VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR`: the only kind a hit on boxes may use (Step 4).
4. **One record a region, recursion depth 1.** As Lesson 121's App A: three groups, three regions, each one record,
   each starting on the base alignment; only the camera traces.

@figure boxes

@plan
1. `Helix.hpp`: include `Descriptors/DescriptorSetLayout.hpp`, `Pipelines/Pipeline.hpp` and `Resources/Image.hpp`;
   four private functions, `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`; the members `picture_`,
   `setLayout_`, `sets_`, `set_`, `pipeline_`, `table_`, and four `VkStridedDeviceAddressRegionKHR`, all zero.
2. `Helix.cpp`: include `RayTracing/RtPipelineBuilder.hpp`; in the unnamed namespace, `kRaygenGroup`,
   `0u`, `kSkyGroup`, `1u`, `kHitGroup`, `2u`, and `kGroups`, `3u`. `Setup`: the steps `"picture"`, `"set"`,
   `"pipeline"` and `"binding table"`, in that order, after the scene's.
3. `MakePicture`: Lesson 121 App A's.
4. `MakeSet`: a [[layout]] of binding `0`, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and `1`,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, each for `VK_SHADER_STAGE_RAYGEN_BIT_KHR`; `2`,
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, for `VK_SHADER_STAGE_INTERSECTION_BIT_KHR` and
   `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`. An allocator of one set holding one of each; the set; `WriteImage()` of the
   picture in `VK_IMAGE_LAYOUT_GENERAL`, `WriteAccelerationStructure()` of the top level, `WriteBuffer()` of the beads,
   whole, as `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`; `Update()`.
5. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of `ShaderPath()` of `Shaders/camera.rgen`,
   `Shaders/sky.rmiss`, `Shaders/bead.rint` and `Shaders/bead.rchit`; `AddGeneralGroup()` of the camera, then of the
   sky; `AddProceduralHitGroup()` of the intersection and the closest hit, in that order; `SetMaxRecursionDepth()` of
   `1u`, `AddDescriptorSetLayout()`, `Build()`, moved into `pipeline_`.
6. `MakeTable`: Lesson 121 App A's, three regions of one record each; log the line.
7. `ExecuteIteration`, in place of the clear: Lesson 121 App A's frame, the trace and the blit.

@rules
== The hit group
`AddProceduralHitGroup()` of the intersection, then the closest hit | a hit on boxes must find a procedural group (`VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-04736`). With `AddTriangleHitGroup()` of the closest hit: the pipeline built, the layer said nothing, and no bead was drawn, 1 of 7 (run a08). The closest hit first and the intersection second: `Build` refused, "group 2: its closest hit, stage 2, is an intersection stage" and "group 2: its intersection, stage 3, is a closest-hit stage", and `Setup` failed at its pipeline step, exit code 1 (run a09).
binding 2 for the intersection and the closest-hit stages | for the closest-hit stage only: the layer reported "shader [VK_SHADER_STAGE_INTERSECTION_BIT_KHR] uses descriptor [Set 0, Binding 2, variable "Beads"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`); FRG's messenger lets the call go on, so the pipeline was built and a frame captured, and the run failed at the end of stage 4 on the layer's one error (run a10).
recursion depth 1 | no shader here traces from inside a trace. Checked only by reading it.
== The table
one record a region, each region starting on the base alignment; the ray generation region's size its stride, one record rounded up to the base alignment; the table at a multiple of it | as Lesson 121's App A ([Lesson 121](lesson:121#step-13), Step 13): `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `-pMissShaderBindingTable-03685`, `-pHitShaderBindingTable-03689`, and the ray generation region's size its stride, `VUID-vkCmdTraceRaysKHR-size-04023`.

@checks

@hint
Lesson 121 App A's Step 13, with three bindings in place of five and a procedural group in place of the triangles one.
The trap: `AddTriangleHitGroup(lit)` builds, traces and says nothing, and no bead is ever drawn.

@pseudo
MakeSet:
    layout: 0 STORAGE_IMAGE RAYGEN; 1 ACCELERATION_STRUCTURE RAYGEN;
            2 STORAGE_BUFFER INTERSECTION | CLOSEST_HIT
    allocator: 1 set, 1 of each; set_ = Allocate
    WriteImage(0, picture, GENERAL, STORAGE_IMAGE)
    WriteAccelerationStructure(1, scene_)
    WriteBuffer(2, beads_, 0, WHOLE, STORAGE_BUFFER)

MakePipeline:
    camera, sky, sphere, lit = AddShader(camera.rgen, sky.rmiss,
                                         bead.rint, bead.rchit)
    AddGeneralGroup(camera); AddGeneralGroup(sky)
    AddProceduralHitGroup(sphere, lit)
    SetMaxRecursionDepth(1).AddDescriptorSetLayout(...).Build()

MakeTable, ExecuteIteration: Lesson 121 App A's

@mine

@seen The beads appear, each in its own colour, flat, against the backdrop: every box found its bead. One check passes, the backdrop's. The others read the light, which is Step 13's: the lit front reads the bead's own colour, rgb(237, 179, 97), where Blinn-Phong gives rgb(225, 170, 92).

## Step 13 · Light: Blinn-Phong in the closest hit {think}

@job
`Shaders/bead.rchit` again: the flat colour becomes the bead lit by Blinn-Phong, with the normal the intersection
shader handed over, turned into the world. Its new constants are the README's: `kLightDirection`, `kAmbient` and
`kShininess`.

@idea
1. **The normal, into the world, and of length 1.** The hit attribute is in the helix's own space. The first three
   columns of `gl_ObjectToWorldEXT` turn a direction from that space into the world; with a scale that is the same in
   every direction, they turn a normal rightly too, but shorten it to 0.8: `normalize` makes it 1 again. Every dot
   product below stands for a cosine, and only unit vectors give cosines ([Lesson 09](lesson:09#step-7), Step 7).
2. **Lesson 09's model, whole.** `L` towards the light, a constant here, of length 1; `V` towards the camera, which is
   the ray's direction turned round; `H`, halfway between, `L + V` normalised. The colour is
   `(ambient + max(0, N · L)) × material + pow(max(0, N · H), 32)`: the side away from the light keeps a tenth of the
   bead's colour; the highlight is the light itself, [[reflected]], white on every bead, so it is added, not multiplied
   by the material ([Lesson 09](lesson:09#step-7), Step 7).
3. **`max` inside the `pow`.** Where the normal turns away from `H` the cosine is negative, and `pow` of a negative
   number is undefined in GLSL.

@plan
1. `bead.rchit`: the README's `kLightDirection`, `kAmbient` and `kShininess`.
2. `main`, after `material`: `N`, the `normalize()` of the `mat3` of `gl_ObjectToWorldEXT` times `normal`; `L`,
   `kLightDirection`; `V`, minus the `normalize()` of `gl_WorldRayDirectionEXT`; `H`, the `normalize()` of `L` plus `V`.
3. `diffuse`, the `max()` of `0.0` and the `dot()` of `N` and `L`; `specular`, the `pow()` of the `max()` of `0.0` and
   the `dot()` of `N` and `H`, to `kShininess`.
4. `colour`, `kAmbient` plus `diffuse`, times `material`, plus `specular` in every channel.

@rules
`N` turned into the world with `mat3(gl_ObjectToWorldEXT)` | the hit attribute is in the helix's space, turned -75 degrees from the world's. Used as it is: the beads were lit from the wrong side, the lit front rgb(82, 60, 29), 3 of 7 (run a11).
`N` made of length 1 after the turn | the turn keeps the scale, 0.8. Not made of length 1 again: every cosine 0.8 of what it is, the lit front rgb(206, 155, 83) for rgb(225, 170, 92), the highlight's region 0.6427, 4 of 7 (run a20).
the diffuse term `max(0, N · L)` | "A bead's side turned from the light: ambient only". Without the `max`, `N · L` below 0 took the ambient away: this pixel rgb(0, 0, 0) for rgb(39, 58, 82), 4 of 7 (run a17).
`V` towards the camera, minus the ray's direction | the ray's direction points from the camera. Taken as it is, `H` lies halfway between the light and the wrong way, and the highlight [[moved]]: its region 0.7026 for 0.84 to 0.91, 6 of 7 (run a21).
`H` the normalised `L + V`, Blinn's halfway vector | "The highlight: a white spot, Blinn's size". Not normalised, `L + V` is up to 2 long, its dot product above 1 and its 32nd power far above: the whole lit face went white, the region 1.0000, 4 of 7 (run a18). Phong's [[reflected]] ray in place of `H`, with the same exponent, makes a smaller highlight: the region 0.7597, 6 of 7 (run a22).
`max(0, N · H)` inside the `pow` | `pow` of a negative number is undefined in GLSL. Without the `max`, this GPU drew rgb(0, 0, 0) at (80, 203), on a bead's side turned away, for its ambient rgb(39, 58, 82): "A bead's side turned from the light" failed, 6 of 7 (run a23).
the highlight added in every channel, not times the material | the highlight is the light, which is white. Multiplied by the material, each highlight took its bead's colour: the region 0.7791, 6 of 7 (run a19).

@checks

@hint
`gl_ObjectToWorldEXT` is a `mat4x3`; `mat3()` of it keeps its first three columns. `vec3(specular)` adds one number to
all three channels. The trap: `gl_WorldRayDirectionEXT` points away from the camera.

@pseudo
N = normalize(mat3(gl_ObjectToWorldEXT) * normal)
L = kLightDirection; V = -normalize(gl_WorldRayDirectionEXT)
H = normalize(L + V)
diffuse = max(0.0, dot(N, L))
specular = pow(max(0.0, dot(N, H)), kShininess)
colour = (kAmbient + diffuse) * material + vec3(specular)

@mine

@seen

## Step 14 · App B: the app, and a device that can trace rays {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Terrain.hpp` and `Terrain.cpp`. The class
`Apps::Terrain` makes App A's device, and each frame clears the target to the sky's colour at the horizon,
`0.62f`, `0.72f`, `0.84f`, as App A's did at Step 8.

@idea
1. **App A's start, renamed.** The same class shape, the same `"device"` step, the same frame of one clear. Only the
   names and the colour differ.

@plan
1. `main.cpp`, `Terrain.hpp` and `Terrain.cpp` as App A's at Step 8, with `Helix` renamed `Terrain`, the name
   `"Terrain"`, and `kHorizon` of `0.62f`, `0.72f`, `0.84f` and `1.f` in place of `kBackdrop`.

@rules
the class `Apps::Terrain`, in `Source/Terrain.hpp` and `Source/Terrain.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the device and the frame of App A's Step 8 | the same reasons as there.

@checks Stage 3 first looks for `Source/Shaders/terrain.rint`, which Step 16 writes.

@hint
Copy App A's three files as they stood after Step 8, and rename.

@pseudo
main(argc, argv): return Run<Apps::Terrain>(argc, argv)
Terrain(): App("Terrain", "Hills, lakes and broken cloud: ...")
Setup: the "device" step of App A
ExecuteIteration: App A's at Step 8, clear to kHorizon

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/terrain.rint`, Step 16's.

## Step 15 · The ground's tiles, each in a box {think}

@job
`Terrain.hpp` and `Terrain.cpp` again: the `"scene"` step of `Setup`. The README's 120 tiles, 12 across and 10 deep,
each 6 across; for each, a box from just below the lakes to just above the tile's highest ground, found on the CPU from
the same height field the shader will march; the boxes in a buffer that both the build and the ground's intersection
shader read, kept; one bottom level of one geometry of the 120 boxes, opaque; one top level of one [[instance]], where
the bottom level stands. Logged: `120 tiles, the highest box top H: a bottom level of N bytes`.

@idea
1. **The height field, in C++ too.** `Height(x, z)` is three waves summed, the README's; the ground is the larger of
   it and `kWater`, -1.2: below that, a lake's flat [[surface]]. The CPU needs it for one thing, the boxes' tops.
2. **A box must hold all of its tile's ground.** A ray that enters no box never runs the shader (Step 4). Its bottom:
   `kWater` less 0.05, below the lowest ground there is. Its top: the highest of 33 by 33 samples over the tile, edges
   included, plus `kMargin`, 0.3. The samples are 0.1875 apart, so no point of the tile is farther than that from one,
   and the ground there is at most its steepest slope, 1.3347, times 0.1875, 0.2503, above that sample: under the
   margin. Measured on a fine grid, no tile's ground rises more than 0.0034
   above its highest sample (`renders/boxes.py`, `renders/boxes.out`).
3. **Tiles keep each march short.** One box round the whole ground would be correct, and every ray would march from
   where it enters it, far in front of the hills; a tile's box starts the march where that tile's ground can be.
4. **The boxes are read twice.** By the build, through their device address, and by the ground's intersection shader,
   through the set, to know where its box begins and ends (Step 16): the buffer has storage-buffer usage too, and is a
   member.
5. **The world is the bottom level's space.** One [[instance]], the identity transform: the shader's object-space ray is
   the world's.

@plan
1. `Terrain.hpp`: include `RayTracing/AsBuild.hpp` and `Resources/Buffer.hpp`; a private `BuildScene()`;
   the member `tiles_`, a `std::optional` of `FRG::Resources::Buffer`; `land_` and `scene_`, each a `std::optional`
   of `FRG::RayTracing::AccelerationStructure`.
2. `Terrain.cpp`: include `Common/Maths.hpp` and `Core/Log.hpp`. In the unnamed namespace, the README's numbers as constants:
   `kTilesAcross`, `12u`; `kTilesDeep`, `10u`; `kTileWide`, `6.f`; `kLeft`, `-36.f`; `kFar`, `-60.f`; `kWater`,
   `-1.2f`; `kSamples`, `33u`; `kMargin`, `0.3f`; `Height()` and `Ground()` of `x` and `z`.
   `Setup`: the step `"scene"`.
3. `BuildScene`: for each row `j` from the far one, and each tile `i` from the left: `x0` and `z0`; `top`, the
   largest `Ground()` over the 33 by 33 samples; the box from `x0`, `kWater` less `0.05f`, `z0` to `x0` plus
   `kTileWide`, `top` plus `kMargin`, `z0` plus `kTileWide`; keep the highest `top`.
4. A `HostBuffer()` of the boxes with the build's two usages and `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"tiles"`,
   moved into `tiles_`; its `DeviceAddress()`.
5. A lambda, `boxes`, given an address, a count and flags, which returns a `BlasGeometry` filled as App A's (Step 9).
   The ground's: the tiles' address, their number, `VK_GEOMETRY_OPAQUE_BIT_KHR`. `BuildBottomLevel()` of it, named
   `"land"`, moved into `land_`.
6. An `AsInstanceDesc` of the identity's 16 floats and `land_`'s `Address()`; `MakeInstance()`, refused as App A's;
   `BuildTopLevel()`, named `"scene"`, into `scene_`; log the line.

@rules
each box from `kWater` less 0.05 | "A lake": the lakes are the ground at its lowest, -1.2. With each box from height 0 up, every ray to ground below 0 entered no box and went on to the sky: this lake rgb(206, 221, 236), the sky's colour looking down, for rgb(81, 106, 128), and three more checks the same, 4 of 8 (run b04).
each box's top the highest of the 33 by 33 samples, plus `kMargin` | "A summit". With each box only as high as the ground at its four corners, the hills were cut off where they rose above it: this summit the sky's, rgb(206, 221, 236) for rgb(167, 178, 191), 7 of 8 (run b03). The margin is measured (idea 2).
the tiles in the README's order, row by row from the far row | the README's; the shader reads each box from the buffer by `gl_PrimitiveID`, so it finds its own box whatever the order: checked only by reading it.
the tiles' buffer with storage-buffer usage too, kept | the ground's intersection shader reads it through the set (Step 18).
`Height()` the README's, the same as the shader's | the boxes are made from it on the CPU, the ground found from it on the GPU: two copies of one function, which must agree. Checked only by reading it.

@checks Still stage 3: `Shaders/terrain.rint` is Step 16's.

@hint
App A's Step 9 filled one `BlasGeometry`; a lambda that fills one from an address, a count and flags serves both of
this app's (Step 19 adds the second). `static_cast<float>(u) / (kSamples - 1u)` runs from 0 to 1 across the tile.

@pseudo
for j in 0 .. kTilesDeep - 1, for i in 0 .. kTilesAcross - 1:
    x0 = kLeft + kTileWide * i; z0 = kFar + kTileWide * j
    top = max of Ground(x0 + kTileWide * u / 32, z0 + kTileWide * v / 32)
          over u, v in 0 .. 32
    tiles.push({x0, kWater - 0.05, z0,
                x0 + kTileWide, top + kMargin, z0 + kTileWide})
tiles_ = HostBuffer(tiles, BUILD_INPUT | DEVICE_ADDRESS | STORAGE_BUFFER)
ground = boxes(tiles_ address, tiles.size(), OPAQUE)
land_ = BuildBottomLevel(..., span(&ground, 1), "land")
scene_ = BuildTopLevel(..., MakeInstance({identity, land_ address}))
log tiles.size() " tiles, the highest box top " highest + kMargin ...

@mine

@seen Still stage 3.

## Step 16 · The march {think}

@job
`Shaders/terrain.rint`, new: the ground's intersection shader, run for each tile's box a ray enters. It reads its box,
finds where the ray is inside it, and marches along the ray from there until the ray goes under the ground; then it
halves the last step back to the ground, writes the ground's normal there, and reports the distance with hit kind 0.
If the ray leaves the box without going under, it reports nothing. Its declarations and constants are the README's.
`RunApps` checks it from now on, and runs the app.

@idea
1. **Where the ray is inside the box.** For each axis, the ray crosses the box's two faces at `(least − o) / d` and
   `(greatest − o) / d`; the nearer of the two is where it comes in across that axis, the farther where it goes out.
   It is inside the box from the latest of the three comings-in to the earliest of the three goings-out, and only
   where its own interval, `gl_RayTminEXT` to `gl_RayTmaxEXT`, allows. If those cross, it misses the box.
2. **How far above the ground.** `Above(p)`, the point's height less the ground's under it: positive above, negative
   below. On a slope it is more than the true distance to the ground: where the ground is no steeper than 1.3347
   (`renders/boxes.out`), the true distance is at least 0.599 of it, one over the square root of 1 + 1.3347². A step
   of 0.4 of it is shorter than the true distance, so it cannot pass through the ground. 0.4 times `Above` is a
   **signed distance bound**, and marching by such a bound is how a signed distance field is traced.
3. **Steps that shorten.** From where it comes in, the ray steps on by the larger of 0.4 times `Above` and 0.05, never
   past where it goes out. Far above the ground the steps are long; near it, short. The floor of 0.05 keeps the march
   from creeping, and it is the one step idea 2 does not cover: with `Above` under 0.083 (0.05 over 0.599), the floor
   is longer than the distance known to be clear, so the march could step over a ridge thinner than 0.05 along the
   ray. No run here measures one.
4. **Halving.** The first point found below the ground lies past it, by at most one step. Eight halvings of the gap
   between the last point above and the first below bring the point within a 256th of that step.
5. **Come in already under it.** A ray can cross into this box under the ground: it went under at the box's side,
   which is the tile next door's ground too. It is reported where it came in.
6. **The normal, then the report.** The ground's normal from the heights a hundredth either side on x and on z, and
   (0, 1, 0) on a lake; written before `reportIntersectionEXT(t, 0u)`, kind 0, the ground.

@figure march

@plan
1. `terrain.rint`: version 460 and `GL_EXT_ray_tracing`; the tiles at set 0, binding 2, a `std430` array of floats;
   the hit attribute `normal`; the README's five constants.
2. `Height()` of a `vec2`, the README's waves; `Above()` of a point, its y less the larger of `Height()` of its `xz`
   and `kWater`.
3. `Report()`, given the point and `t`: `normal`, (`0.0`, `1.0`, `0.0`) where `Height()` is at most `kWater`, else the
   `normalize()` of the height at x less `e` less that at x plus `e`, `2.0` times `e`, and the same on z, with `e`
   `0.01`; then `reportIntersectionEXT()` of `t` and `0u`.
4. `main`: `at`, `6u` times `gl_PrimitiveID` as a `uint`; `least` and `greatest`, the six floats from `at`; `o` and
   `d`, the object-space ray.
5. `t0` and `t1`, `least` less `o` over `d`, and `greatest` less `o` over `d`; `near`, their `min()`; `far`, their
   `max()`; `enter`, the largest of `near`'s three and `gl_RayTminEXT`; `leave`, the smallest of `far`'s three and
   `gl_RayTmaxEXT`. If `enter` is not below `leave`, return.
6. `t`, `enter`; `above`, `Above()` there. If it is at most `0.0`, `Report()` there and return.
7. A loop of at most `kMostSteps` while `t` is below `leave`: `next`, the `min()` of `t` plus the `max()` of
   `kStepFraction` times `above` and `kLeastStep`, and `leave`; `aboveNext`, `Above()` there. If it is at most `0.0`:
   `lo` and `hi`, `t` and `next`; `kHalvings` times, `mid` their mean, `lo` becomes it if `Above()` there is above
   `0.0`, else `hi`; `Report()` at `hi`; return. Otherwise `t` and `above` move on to `next`.

@rules
== The report
`reportIntersectionEXT(t, 0u)` where the ray goes under the ground | stage 3's "The ground's intersection shader reports what it found" looks for `OpReportIntersectionKHR`. With the call left out of `Report`, stage 3 stopped there (run b10).
== The march
the march from where the ray enters the box | "A far hill, behind the near ones". From `gl_RayTminEXT`, the camera, in place of where the ray enters the box, the far hills came out full of holes, this pixel the sky's, rgb(206, 221, 236), 6 of 8 (run b05). The same march given 4000 steps passed every check (run b25): it was the 96 steps, spent before the ray reached a far box.
the step 0.4 of the height above the ground | 0.4 of `Above` is shorter than the true distance (idea 2). Measured with the whole of `Above` a step: every check passed, 265 pixels changed and 10 by more than 12 levels, none of them a check reads (run b01, `renders/passing.out`). Checked only by reading it.
the gap halved eight times | without the halving, the point reported is the first found below the ground, up to a step past it: every check passed, and 43,445 pixels changed, 749 by more than 12 levels, none a check reads (run b02, `renders/passing.out`). Checked only by reading it.
a ray already under the ground where it comes in, reported there | measured reporting nothing there: every check passed, 3 pixels changed (run b06, `renders/passing.out`). Checked only by reading it.
`kMostSteps` 96 | the steps a ray may take inside one box: enough here, and a bound on the shader's time. Checked only by reading it: no run lowers it with the march as written. Run b05 shows what steps spent too early look like: holes.

@checks

@hint
Vector operations work on each component: `(least - o) / d` gives the three axes at once, and `min` and `max` of two
`vec3`s are component by component. `reportIntersectionEXT` may be called from a function of the shader. The trap:
starting the march at `gl_RayTminEXT` gives the same picture near the camera, and holes far away.

@pseudo
Report(p, t):
    normal = (0, 1, 0) if Height(p.xz) <= kWater, else
             normalize(Height(x-e, z) - Height(x+e, z), 2e,
                       Height(x, z-e) - Height(x, z+e))
    reportIntersectionEXT(t, 0u)

main:
    least, greatest = the six floats of tiles[6 * gl_PrimitiveID ..]
    near = min((least - o) / d, (greatest - o) / d); far = max(...)
    enter = max(near.x, near.y, near.z, gl_RayTminEXT)
    leave = min(far.x, far.y, far.z, gl_RayTmaxEXT)
    if enter >= leave: return
    t = enter; above = Above(o + t * d)
    if above <= 0: Report(o + t * d, t); return
    repeat at most kMostSteps times, while t < leave:
        next = min(t + max(kStepFraction * above, kLeastStep), leave)
        if Above(o + next * d) <= 0:
            halve [t, next] kHalvings times, keeping the crossing
            Report(o + hi * d, hi); return
        t = next; above = Above(o + next * d)

@mine

@seen Stage 3 passes: the march reports. The app runs, and still clears the target to the horizon's colour, rgb(158, 184, 214) everywhere: every check of the picture fails.

## Step 17 · The camera, the sky and the ground's closest hit {quick}

@job
Three shaders, new, in `Source/Shaders/`: `camera.rgen`, App A's camera from above the near hill, looking 10 degrees
down, its flags `gl_RayFlagsNoneEXT`; `sky.rmiss`, Lesson 121 App B's sky; and `surface.rchit`, the closest-hit
shader, which colours the ground by what it is where the ray met it, a lake, snow, rock or grass, lit by the sky and by
the sun everywhere for now (the shadows are Step 20's), and fades it into the haze with the distance. Their
declarations and constants are the README's. Nothing loads them until Step 18.

@idea
1. **A camera that looks down.** Three directions, `kRight`, `kUp` and `kForward`, 10 degrees below the horizon: the
   pixel's direction is `kForward`, plus `kRight` and `kUp` by the pixel's place, as App A's is with the three axes.
2. **Not opaque, from the start.** The clouds come in Step 19 with an any hit, and an opaque ray never runs one
   ([Lesson 121](lesson:121#step-3), Step 3). On the ground alone the flag changes nothing.
3. **What the ground is.** At the lakes' level, a lake; above `kSnow`, snow; where the normal leans more than about 44
   degrees from straight up (`normal.y` below 0.72), rock; else grass. The normal is the hit attribute the march wrote.
4. **Light and haze.** Sky light everywhere and the sun's by the cosine to it; then a blend towards the horizon's
   colour, more the farther the point, `1 − exp(−0.008 t)`: far hills fade into the sky behind them.

@plan
1. `camera.rgen`: App A's, with the README's `kEye`, `kForward`, `kUp` and `kRight`; the direction the `normalize()` of
   `kRight` times the pixel's x times the aspect times `kTanHalf`, less `kUp` times its y times `kTanHalf`, plus
   `kForward`; the flags `gl_RayFlagsNoneEXT`.
2. `sky.rmiss`: Lesson 121 App B's: `up`, the `sqrt()` of `2.5` times the y of the normalised direction, clamped;
   `colour`, the `mix()` of `kHorizon` and `kZenith` by `up`.
3. `surface.rchit`: version 460 and `GL_EXT_ray_tracing`; the incoming payload `colour` at location 0, the hit
   attribute `normal`, and the README's constants but `kGround`, `kCloud`, `kCloudColour` and `kLift` (Steps 19 and 20).
4. Its `main`: `point`, the ray's origin plus its direction times `gl_HitTEXT`; `albedo`, `kGrass`, then `kLake` if
   `point.y` is at most `kWater` plus `0.001`, else `kWhite` if above `kSnow`, else `kRock` if `normal.y` is below
   `0.72`.
5. `lit`, `albedo` times `kSkyLight` plus `kSunLight` times the `max()` of the `dot()` of `normal` and `kSunDirection`,
   and `0.0`; `colour`, the `mix()` of `lit` and `kHaze` by one less the `exp()` of minus `kHazeFall` times `gl_HitTEXT`.

@rules
the camera's flags `gl_RayFlagsNoneEXT` | an opaque ray never runs an any hit (Step 19). Measured with `gl_RayFlagsOpaqueEXT`: the clouds came out one sheet, the sky through the gap rgb(231, 234, 240), the cloud's colour, for rgb(146, 175, 221), 7 of 8 (run b12).
the ground's normal as the hit attribute | the march writes it (Step 16); the closest hit reads the same `vec3`, the attribute of its group.
the point from the world's ray and `gl_HitTEXT` | the colours and the haze are the world's: here the world is the bottom level's space, so either ray gives the same point. Checked only by reading it.

@checks

@hint
App A's camera with three axes in place of two and the flag `gl_RayFlagsNoneEXT`. `mix(a, b, f)` is `a (1 − f) + b f`.

@pseudo
camera.rgen:
    direction = normalize(kRight * screen.x * aspect * kTanHalf
                          - kUp * screen.y * kTanHalf + kForward)
    traceRayEXT(scene, gl_RayFlagsNoneEXT, 0xFF, 0, 1, 0, kEye, 0.001,
                direction, 1000.0, 0)

surface.rchit:
    point = origin + direction * gl_HitTEXT
    albedo = kLake if point.y <= kWater + 0.001, kWhite if above kSnow,
             kRock if normal.y < 0.72, else kGrass
    lit = albedo * (kSkyLight
                    + kSunLight * max(dot(normal, kSunDirection), 0))
    colour = mix(lit, kHaze, 1 - exp(-kHazeFall * gl_HitTEXT))

@mine

@seen Nothing has changed: the pipeline that loads the shaders is Step 18's.

## Step 18 · The set, the pipeline, the table and the trace {quick}

@job
`Terrain.hpp` and `Terrain.cpp` again: App A's four steps of `Setup` and its frame, for this app's set and groups. The
set's binding 2 is the tiles, for the intersection stage; the pipeline's third group is a procedural hit group of
`terrain.rint` and `surface.rchit`. Logged: `the binding table: 96 bytes, 1 miss records at 32, 1 hit records at 64`,
this GPU's numbers (`renders/steplogs.out`).

@idea
1. **App A's Step 12, for the ground.** Three groups, one record a region, recursion depth 1. The tiles' binding is for
   the intersection stage only: no other shader reads them.
2. **Counts for later.** The table's size comes from `kMissRecords` and `kHitRecords`, 1 each for now: Steps 19 and 20
   each add one record and change only the counts and the records' copies.

@plan
1. `Terrain.hpp`, `Terrain.cpp`: App A's Step 12, with the group numbers `kRaygenGroup`, `0u`, `kSkyGroup`, `1u`,
   `kGroundGroup`, `2u`, `kGroups`, `3u`, `kMissRecords`, `1u` and `kHitRecords`, `1u`.
2. `MakeSet`: binding 2 the tiles, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, for `VK_SHADER_STAGE_INTERSECTION_BIT_KHR`.
3. `MakePipeline`: the shaders `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/terrain.rint` and
   `Shaders/surface.rchit`; the camera's and the sky's general groups; `AddProceduralHitGroup()` of the ground's
   intersection and the closest hit; depth `1u`.
4. `MakeTable`: the miss region `kMissRecords` strides long, the hit region at the next base alignment after it,
   `kHitRecords` strides long; the log line with both counts.

@rules
binding 2 for the intersection stage | for the closest-hit stage in its place: the layer reported "shader [VK_SHADER_STAGE_INTERSECTION_BIT_KHR] uses descriptor [Set 0, Binding 2, variable "Tiles"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`); FRG's messenger lets the call go on, so the pipeline was built and a frame captured, and the run failed at the end of stage 4 on the layer's one error (run b09).
the ground's group a procedural hit group, the intersection first | as App A's (Step 12).

@checks

@hint
App A's Step 12 with the names changed. Writing the regions' sizes from the two counts now makes Steps 19 and 20 two
numbers each.

@pseudo
MakeSet: 0 STORAGE_IMAGE RAYGEN; 1 ACCELERATION_STRUCTURE RAYGEN;
         2 STORAGE_BUFFER INTERSECTION; WriteBuffer(2, tiles_, ...)
MakePipeline: camera, sky, ground, surface;
    AddGeneralGroup(camera); AddGeneralGroup(sky)
    AddProceduralHitGroup(ground, surface); depth 1
MakeTable: hitAt = AlignUp(missAt + kMissRecords * stride, base)
    bytes = hitAt + kHitRecords * stride
    miss {start + missAt, stride, kMissRecords * stride}
    hit {start + hitAt, stride, kHitRecords * stride}

@mine

@seen The ground appears: hills, rock, snow and lakes, the sky above with no cloud, the sun on every slope that faces it. Five checks pass. "A cloud" reads the sky. "Under a cloud: its shadow" and "A far hill, behind the near ones" read ground that the finished app has in a cloud's shadow, here in the sun: the clouds are Step 19's, their shadows Step 20's.

## Step 19 · Clouds: a second geometry, a second hit group, an any hit {think}

@job
Two shaders, new: `cloud.rint`, which finds where the ray crosses the plane at height 10 and reports it with hit kind
1, and `cloud.rahit`, which ignores the candidate where the cloud is thin. `surface.rchit` again: a hit of kind 1 is
`kCloudColour`. `Terrain.hpp` and `Terrain.cpp` again: the cloud box as a second geometry of the bottom level, **not
opaque**; a second procedural hit group, of `cloud.rint`, `surface.rchit` and `cloud.rahit`; a second hit record.
Logged: `120 tiles, the highest box top H, and the cloud layer: a bottom level of N bytes` and `the binding table: 128
bytes, 1 miss records at 32, 2 hit records at 64` (`renders/steplogs.out`).

@idea
1. **A plane is a one-line intersection.** The ray reaches height 10 at `t = (10 − o.y) / d.y`; a ray along the plane,
   `d.y` 0, never does. The box is 0.2 thick, so the ray is inside it there. The normal faces the ray; nothing reads it
   but the hit attribute must be written.
2. **The kind tells the closest hit what it hit.** Both groups share `surface.rchit`. The cloud reports kind 1, the
   ground kind 0, and `gl_HitKindEXT` in the closest hit is the kind reported.
3. **Gaps by the any hit, as Lesson 121's leaves.** The cloud's geometry has no opaque flag, so each point a ray
   crosses the layer is handed to the any hit, which works out the cloud's thickness there and ignores the candidate
   below `kCover`: the ray goes on, to the sky ([Lesson 121](lesson:121#step-11), Step 11). The camera's ray is not
   opaque (Step 17).
4. **Geometry k, hit record k.** A hit on geometry k of the bottom level takes the hit record at the instance's offset
   plus k times the trace's record stride, plus the trace's record offset: with both offsets 0 and stride 1, geometry 1
   takes record 1 (the figure). The
   groups are added in that order, and their [[handles]] copied in that order.

@figure records

@plan
1. `cloud.rint`: version and extension; the hit attribute `normal`; `kCloudHeight`, `10.0`. `main`: `o` and `d` the
   object-space ray; if `d.y` is `0.0`, return; `t`, `kCloudHeight` less `o.y`, over `d.y`; `normal` (`0.0`, `-1.0`
   if `d.y` is above `0.0` else `1.0`, `0.0`); `reportIntersectionEXT()` of `t` and `1u`.
2. `cloud.rahit`: the hit attribute; `kCover`, `0.15`; `Thickness()` of a `vec2`, the README's. `main`: `p`,
   `gl_WorldRayOriginEXT` plus `gl_WorldRayDirectionEXT` times `gl_HitTEXT`; if `Thickness()` of its `xz` is below
   `kCover`, `ignoreIntersectionEXT`.
3. `surface.rchit`: `kGround`, `0u`, `kCloud`, `1u`, `kCloudColour`; first in `main`, if `gl_HitKindEXT` is `kCloud`,
   `colour` is `kCloudColour`; return.
4. `Terrain.hpp`: `land_`'s comment now the tiles and the cloud layer. `Terrain.cpp`: `kCloudBox`;
   the group numbers with `kCloudGroup`, `3u`, `kGroups` `4u`, `kHitRecords` `2u`.
5. `BuildScene`: a `HostBuffer()` of the one `kCloudBox`, the build's two usages, named `"cloud layer"`, local; its
   address; the bottom level of two geometries, a `std::array` of the ground's and `boxes()` of the cloud's address,
   `1u` and no flags; the second log line.
6. `MakePipeline`: `Shaders/cloud.rint` and `Shaders/cloud.rahit` added; after the ground's group,
   `AddProceduralHitGroup()` of the cloud's intersection, the closest hit and the any hit. `MakeTable`: the cloud
   group's handle copied to the hit region's start plus one stride.

@rules
== The clouds' gaps
the cloud's geometry with no opaque flag | "The sky through a gap in the clouds". Opaque, as the ground's: no candidate on the clouds ever reached the any hit, the layer was one sheet, the gap rgb(231, 234, 240), and the whole ground lay in its shadow, 3 of 8 (run b11, the picture in Step 6).
the cloud's group with its any hit, third | `AddProceduralHitGroup` takes the intersection, the closest hit, then the any hit ([Lesson 119](lesson:119#step-9), Step 9). Without the any hit: the same sheet, 3 of 8 (run b16).
`ignoreIntersectionEXT` where the cloud is thin, never `terminateRayEXT` | `terminateRayEXT` keeps the candidate and ends the ray: the same sheet, 3 of 8 (run b14). Ignored where the cloud is thick, not thin: the clouds and the gaps changed places, 0 of 8 (run b15).
== The kind and the records
the cloud reports kind 1, and the closest hit tells the two by `gl_HitKindEXT` | "A cloud". With the cloud reporting kind 0, the closest hit took it for ground: snow, lit, hazed, rgb(147, 159, 174) for rgb(231, 234, 240), 7 of 8 (run b07).
the ground's record first, the cloud's second: geometry k's record k | with the two groups' [[handles]] the other way round in the table, the ground's boxes ran the cloud's intersection shader and the cloud's box the ground's: no ground and no cloud where the checks read them, 1 of 8 (run b08).
the hit region two records long | the region's size says how far the trace may read: two records, so that geometry 1's record is inside it (`kHitRecords`). Checked only by reading it.

@checks

@hint
`d.y > 0.0 ? -1.0 : 1.0` picks the normal's sign. `ignoreIntersectionEXT` is a statement, like `return`. In the any
hit, `gl_HitTEXT` is the distance of the candidate being decided. `std::array<RayTracing::BlasGeometry, 2>` is a span
as it is.

@pseudo
cloud.rint:
    if d.y == 0.0: return
    t = (kCloudHeight - o.y) / d.y
    normal = (0, d.y > 0 ? -1 : 1, 0); reportIntersectionEXT(t, 1u)
cloud.rahit:
    p = world origin + world direction * gl_HitTEXT
    if Thickness(p.xz) < kCover: ignoreIntersectionEXT
surface.rchit: if gl_HitKindEXT == kCloud: colour = kCloudColour; return
BuildScene: geometries = {boxes(tiles, 120, OPAQUE), boxes(cloud, 1, 0)}
MakePipeline: ... AddProceduralHitGroup(layer, surface, gaps)
MakeTable: put(hitAt + stride, kCloudGroup)

@mine

@seen The clouds appear, and the sky through their gaps: "A cloud" passes, 6 of 8. The ground is still in the sun everywhere: the two checks in the clouds' shadows wait for Step 20.

## Step 20 · Shadows through the gaps {think}

@job
`shadow.rmiss`, new, miss index 1: a shadow ray that meets nothing sets its payload to 1, the sun is seen.
`surface.rchit` again: for the ground, a shadow ray from just above the point towards the sun, **not opaque**, and the
sun's light only where it is seen. `Terrain.cpp` again: the shadow miss's stage and group, a miss region of two
records, the top level for the closest-hit stage too, and recursion depth 2. Logged: `the binding table: 160 bytes, 2
miss records at 32, 2 hit records at 96`.

@idea
1. **Lesson 120's shadow ray.** [Lesson 120](lesson:120#step-13)'s Step 13: a ray that only asks whether anything is in
   the way, ended at the first hit and with no closest hit; `sunSeen` set to 0 before it, and only its miss shader,
   the second record of the miss region, miss index 1, sets it to 1.
2. **Not opaque, so the gaps let the sun through.** Lesson 120's and 121's shadow rays were opaque: everything that
   could block them was. Here the cloud layer is one plane with gaps cut by its any hit; an opaque shadow ray would see
   the whole plane. Without the opaque flag the any hit runs for the shadow ray as for the camera's, and ignores the
   same thin places: the clouds' shadows have the clouds' shapes. The hills block it as they are, opaque geometry.
3. **Lifted off the ground.** The shadow ray starts on the ground, and the march of its own ray finds that ground at
   once, or not, by a hair: the point is lifted 0.05 along the normal first.
4. **Two levels deep, the scene for the closest hit, the groups renumbered.** The shadow miss's group goes after the
   sky's, so the hit groups become 3 and 4; binding 1 is for the closest-hit stage too.

@plan
1. `shadow.rmiss`: version and extension; the incoming payload `sunSeen`, a `float` at location 1; `main` sets it to
   `1.0`.
2. `surface.rchit`: `scene` at set 0, binding 1; the outgoing payload `sunSeen`, a `float` at location 1; `kLift`. For
   the ground: `sunSeen` to `0.0`; `traceRayEXT()` with the scene, the flags `gl_RayFlagsTerminateOnFirstHitEXT` and
   `gl_RayFlagsSkipClosestHitShaderEXT`, cull mask `0xFF`, record offset `0`, record stride `1`, miss index `1`, the
   point plus `normal` times `kLift`, `0.001`, `kSunDirection`, `1000.0` and payload location `1`; the sun's term
   times `sunSeen`.
3. `Terrain.cpp`: `kShadowGroup`, `2u`, `kGroundGroup` `3u`, `kCloudGroup` `4u`, `kGroups` `5u`, `kMissRecords`
   `2u`; binding 1 for `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR` as well; `Shaders/shadow.rmiss` added after the sky's,
   its general group after the sky's; depth `2u`; the shadow group's handle copied to `missAt` plus one stride.

@rules
== The shadow ray
not opaque: `gl_RayFlagsTerminateOnFirstHitEXT` and `gl_RayFlagsSkipClosestHitShaderEXT` only | "The ground in the sun". With `gl_RayFlagsOpaqueEXT` as well, as Lesson 120's and 121's shadow rays had it: the any hit never ran for the shadow rays, the clouds' sheet shadowed the whole ground, this pixel rgb(80, 103, 83) for rgb(108, 141, 94), 4 of 8 (run b13). The camera still saw the gaps: only the shadow ray's flag was changed.
miss index 1, and its payload at location 1 | sent to miss index 0, the sky's shader ran for the shadow ray and wrote a `vec3` where the ray carries one `float`: the ground in the sun came out rgb(84, 108, 85), 4 of 8 (run b17); this GPU's answer to a payload of another type, as [Lesson 120](lesson:120#step-4), Step 4, measured.
`sunSeen` set to `0.0` before the trace, and `shadow.rmiss` setting it to `1.0` | "Under a cloud: its shadow". Not set before the trace, `sunSeen` held whatever it held, and the ground under the cloud came out lit, rgb(98, 120, 140) for rgb(91, 104, 121), 6 of 8 (run b18); an unset payload has no defined value. With the shadow miss writing nothing: the whole ground in shadow, 4 of 8 (run b19).
the flag `gl_RayFlagsSkipClosestHitShaderEXT` | without it, the closest-hit shader runs for each shadow ray that meets the ground. Measured: the app crashed, exit code 139, a segmentation fault, at stage 4 (run b20). The run does not say why. Two things go wrong there by the code: the shader writes its `vec3` colour into a ray that carries one `float`, and it traces a shadow ray of its own, a third level in a pipeline told two; which of them crashed it was not measured.
the origin lifted `kLift` along the normal | "Sunlit ground, not shadowed by itself". From the point itself, the shadow ray's own march found the ground it started on: this slope in the sun rgb(92, 113, 99) for rgb(103, 129, 103), 7 of 8 (run b21).
== The pipeline
binding 1 for the closest-hit stage | for the ray generation stage only: the layer reported "shader [VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR] uses descriptor [Set 0, Binding 1, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`); FRG's messenger lets the call go on, so the pipeline was built and a frame captured, and the run failed at the end of stage 4 on the layer's one error (run b23).
recursion depth 2 | the closest hit traces from inside the camera's trace. Measured with 1: every check passed, not one pixel changed, and the layer said nothing (run b22, `renders/passing.out`), as Lesson 120 found (its run a16): this GPU traced deeper than the pipeline was told. Checked only by reading it.

@checks

@hint
Lesson 121 App B's Step 19, for the ground, without `gl_RayFlagsOpaqueEXT`. The trap: the shadow ray's payload is the
closest hit's own outgoing payload at location 1; its incoming one, at location 0, is the camera ray's.

@pseudo
shadow.rmiss: layout(location = 1) rayPayloadInEXT float sunSeen
              main: sunSeen = 1.0

surface.rchit, the ground:
    sunSeen = 0.0
    traceRayEXT(scene, TerminateOnFirstHit | SkipClosestHit,
                0xFF, 0, 1, 1, point + normal * kLift, 0.001,
                kSunDirection, 1000.0, 1)
    lit = albedo * (kSkyLight + kSunLight * max(N . sun, 0) * sunSeen)

Terrain.cpp: kShadowGroup = 2, kGroundGroup = 3, kCloudGroup = 4,
    kGroups = 5, kMissRecords = 2; binding 1: RAYGEN | CLOSEST_HIT
    groups: camera, sky, shadow, ground, cloud; depth 2
    MakeTable: put(missAt + stride, kShadowGroup)

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 122
RunApps.bat 122
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, and passed every
check of their [[specs]], with no error from the validation layer (the script counts the error lines of each run's log):

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed. These two apps have not been: on another GPU the [[handle]] size and the two alignments may be
other numbers, and the binding table is laid out from the device's own, so its offsets change with them; and the
mistakes this page measured as this GPU's answers to undefined behaviour may give other pictures there.

Then play. App A: `kRungs` and `kTwist` make a longer or tighter helix, and the boxes follow the beads by themselves.
App B: `kCover` decides how much of the layer is cloud: the higher it is, the more gaps, in the sky and in the shadows
alike, since the camera's rays and the shadow rays ask the same any hit.

@box At work
Procedural geometry is for shapes that triangles describe badly or wastefully: exact spheres for particles and
molecules, hair and curves, signed distance fields, height fields and voxels, where a box is the shape. The
intersection shader costs a shader call for every box a ray enters, where triangles cost none, so boxes are kept tight,
large shapes are cut into tiles, and the shader returns early when the ray passes by.
@end

# Where this shows up next

- [Lesson 123](lesson:123) is the shader binding table: what both apps lay out by hand here, written once in the
  engine, by the device's own rules.
