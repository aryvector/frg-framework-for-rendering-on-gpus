lesson: 122
title: Intersection shaders
emoji: 🔮
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 121, about ten minutes. A colleague's corners come out in each other's colours. Before you open a
hint, say whose weights `bary.x` and `bary.y` are.

@fixit 121a

# Before you start

@outcome
Two apps of yours in which nothing is made of triangles, on your framework, and `RunApps` checks both. App A is a
strand of DNA: eighty beads, each an exact sphere. The bottom level holds only a **box** around each bead. An
**intersection shader** solves the ray-sphere quadratic inside the box and reports where the ray meets the bead. The
closest-hit shader lights that point with Blinn-Phong. App B is green hills with lakes and snow under a layer of
broken cloud. The ground is a height field that its intersection shader marches through, tile by tile, each tile a
box. The clouds are one thin box whose intersection shader finds a plane and whose any-hit shader cuts the gaps. The
ground's shadow rays pass through the gaps too. Measured first, on lavapipe, a software GPU, with a small program in
plain Vulkan: three spheres in three boxes, and six ways to get them wrong.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A box, and a shader that finds the shape inside it {background}

Some shapes triangles describe badly or only roughly: an exact sphere, a strand of hair, a landscape given as a height
at every point. Until now every bottom level held triangles, and Vulkan itself worked out where a ray meets each one.
A bottom level can hold **boxes** instead: geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR`, an array of
`VkAabbPositionsKHR`, each six floats, the box's least and greatest x, y and z. Vulkan knows only the box. In the
specification's words, "An intersection shader for a primitive is executed whenever its [[axis]]-aligned bounding box is
hit by a ray". The shader works out whether, and where, the ray meets the shape inside. It says so with
`reportIntersectionEXT(t, kind)`: the distance along the ray, and the **hit kind**, a number of the shader's own
choosing that the closest hit can read. This lesson's App B reports 0 for the ground and 1 for the clouds, and its
closest hit colours each by it (Step 19).

That makes each box a **procedural** shape, and its hit group a **procedural hit group**: an intersection shader, and
the closest hit (and any hit, if it has one) that run for what it reports. What the intersection shader works out for
the closest hit, it writes into a `hitAttributeEXT` variable before it reports. The specification: "An intersection
shader communicates with any-hit and closest shaders by generating attribute values that they can read", and "If an
intersection shader is present, the hit attribute structure read in an any-hit or closest hit shader must be the same
structure as the hit attribute structure written in the corresponding intersection shader in the same hit group" (the
three quotes are from Vulkan-Docs 1.4.357). In this lesson's shaders both declare a `vec3`, the normal.

@figure boxes

## Step 2 · The quadratic, and the frame it gives {background}

@figure roots

The ray is the points `o + t d`; the sphere, every point at distance `r` from its centre. Where they meet is a quadratic
in `t`, with two roots when the ray crosses the sphere, none when it passes by. The intersection shader reports the
nearer root, the [[surface]] the ray reaches first, and writes the normal there, the hit point less the centre, made one
long.

It works in **object space**, with `gl_ObjectRayOriginEXT` and `gl_ObjectRayDirectionEXT`, because that is where the
boxes and the centres are: the bottom level's own coordinates, before the [[instance]]'s transform. Here the two spaces
differ on purpose. The spheres' centres are at z 0.5 in object space, and the one [[instance]] is [[moved]] by (0, 0,
-0.5), so in the world they sit at z 0, in front of the camera. A move changes where a ray starts, not which way it
points, so the normal comes out the same in both spaces, and the light can use it as it is.

Part 1 measures with a small program of its own, in plain Vulkan, of four shaders:

- `shader.rint`, **the intersection**: it keeps three spheres, a centre and a radius each, in object space, and picks
  one by `gl_PrimitiveID`, the index of the box hit.
- `hit.rchit`, **the closest hit**: it colours by the same index, red, green and blue. It lights by the normal it
  reads, with a light in the direction (0.5, 0.7, 0.6), up, right and toward the camera. It gives the base colour
  times (0.25 + 0.75 × the Lambert term, the cosine N · L of [Lesson 09](lesson:09#step-2), Step 2). So a point facing
  away from the light keeps a quarter of its colour, its **ambient**.
- `gen.rgen` and `sky.rmiss`: the camera and the sky of Lesson 120's program ([Lesson 120](lesson:120#step-1), Step 1,
  its `shader.rgen` and `sky.rmiss`, byte for byte). The camera's ray is traced with `gl_RayFlagsOpaqueEXT`.

What the shaders share is fixed by the program's set and by one another: the frame and the scene at their bindings,
the camera ray's payload, and the hit attribute.

```
shader       what            where              declared as
gen.rgen     the frame       set 0, binding 0   uniform writeonly image2D frame, format rgba8
             the scene       set 0, binding 1   uniform accelerationStructureEXT scene
             the payload     location 0         rayPayloadEXT vec3 colour
sky.rmiss    the payload     location 0         rayPayloadInEXT vec3 colour
hit.rchit    the payload     location 0         rayPayloadInEXT vec3 colour
             the attribute   (none)             hitAttributeEXT vec3 normal
shader.rint  the attribute   (none)             hitAttributeEXT vec3 normal
```

Three boxes, each a sphere's centre less and plus its radius on every [[axis]], in one opaque bottom level. One
instance, [[moved]]. The four shaders. A procedural hit group of the intersection and the closest hit
(`renders/measure122.cpp`, built with MSVC 19.51). Measured with the validation layer 1.4.357 on lavapipe (llvmpipe,
a software GPU); what the program printed is in `renders/make.out`. The program has a messenger of its
own: it takes the layer's validation errors only, lets the call go on, and prints `layer: nothing` under a case that
had none. So "the layer reported no error" below means just that, through this messenger; a warning would not have
been seen:

@terminal renders/make.out 1-5

@image 122-right.png The frame, four times as large: three spheres, lit from the upper right, against the sky.

672 pixels of sphere; 122 of them face away from the light and keep only their ambient.

## Step 3 · Measured: the far root, and a normal never written {background}

@terminal renders/make.out 6-13

@image 122-far.png The far root: the same outlines, and most of each sphere dark.

The far root is the back of each sphere. Seen from the front, the outlines are the same, so all 672 pixels are still
drawn. But the normal there faces away from the camera, and the light comes from in front. So 550 pixels change, and
491 are left at ambient, not 122. Nothing reports it: either root is a valid place to report.

With the line that writes the normal taken out, the closest hit reads a hit attribute nobody wrote. What it holds then
is not defined. On this GPU it was not even the same from run to run: the program traced that frame again in twenty
processes of its own, and the frames were not all alike. The layer reported no error; it cannot know what a shader meant
to write.

@terminal renders/make.out 22-26

Written after `reportIntersectionEXT` instead of before it, the normal is undefined, though this GPU drew the frame as
written, in twenty processes. The specification says when a report takes its hit attribute (Vulkan-Docs 1.4.357, the ray
traversal chapter): "The generated intersection candidate includes the values stored in variables with the
HitAttributeKHR storage class at the time OpReportIntersectionKHR is executed." `OpReportIntersectionKHR` is what
`reportIntersectionEXT` compiles to. The report is a shader call, and the hit takes the attribute as it stands at the
call; here nothing had been written to it by then, so its value is undefined. No check here can see the late write; it
is still wrong, and another GPU may show it.

## Step 4 · Measured: boxes too small, the wrong kind of group, the wrong space {background}

@terminal renders/make.out 14-21

@figure small

@image 122-small.png Boxes at 60 per cent of the radius: each sphere cut to a square, the part seen through its box.

The intersection shader runs only for a ray that enters a box, so a box smaller than its sphere cuts the sphere down to
what is seen through the box: 414 pixels, not 672. The shader still reports the sphere's own [[surface]], much of which
lies outside the box, in front of it. Those hits were drawn as reported: (18, 16) kept the colour of the frame as
written. The rays that entered no box never asked the shader. A box must hold its shape.

With a triangles hit group, no sphere was drawn: the frame was the sky. The specification forbids it: a hit group
reached from geometry of type `VK_GEOMETRY_TYPE_AABBS_KHR` "must have been created with
VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR" (`VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-04736`). The
layer, run with its default settings, reported no error.

@terminal renders/make.out 27-30

With the ray taken in world space, `gl_WorldRayOriginEXT` in place of the object-space origin, the shader solved for
spheres half a unit nearer the camera than they are. It lit the wrong points of them: 976 pixels drawn as sphere, not
672, and 992 unlike the frame as written. With the [[instance]]'s transform the identity, the two spaces would be one
and the mistake could not show: that is what the move is for. App A's [[instance]] is scaled and turned as well, and
there the same mistake loses every bead (Step 6, run a04).

## Step 5 · Two apps: a strand of DNA, and hills under broken cloud {background}

Steps 1 to 4 measured a procedural hit group with a program in plain Vulkan. Now two apps of yours each build one on
your framework, as Lesson 121's apps did:

- the structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`;
- the pipeline with Lesson 119's `RtPipelineBuilder`;
- the shader binding table laid out by hand (the framework's own comes in Lesson 123);
- a trace into an image of the app's own, blitted onto the target ([Lesson 37](lesson:37#step-16), Step 16: a
  swapchain's image has no storage usage).

What is new is the geometry and the hit group. There is no
`DescribeTriangles` for boxes: each app fills a `BlasGeometry` itself, as Lesson 114's `DescribeTriangles` fills one for
triangles ([Lesson 114](lesson:114#step-8), Step 8).

**App A, a strand of DNA.** Two backbones wind round each other, twenty rungs of base pairs between them: eighty beads,
each a sphere with a centre, a radius and a colour, kept in a storage buffer the shaders read. The bottom level holds a
box around each bead. Its one [[instance]] is scaled by 0.8, turned -75 degrees about z and [[moved]] in front of the
camera. So the helix's own space is not the world's, and a ray's direction in it is not of length 1. The closest hit
lights each bead with Blinn-Phong ([Lesson 09](lesson:09#step-7), Step 7): ambient, a diffuse term cut off at 0, and a
white highlight from the halfway vector. Step 10's figure shows the two spaces.

**App B, hills under broken cloud.** The ground is a **height field**, a height for every x and z, three waves summed,
with lakes where it dips below -1.2. It is simple to describe, and no formula says where a ray meets it. The ground's
intersection shader **marches**, stepping along the ray, each step shorter the nearer the ground, until it finds the
first point below the ground. 120 tiles, each a box from just below the lakes to just above the tile's highest ground,
keep each march short. The clouds are a second geometry of the same bottom level, one thin box, not opaque. Its
intersection shader finds where the ray crosses the plane at height 10. Its any-hit shader
([Lesson 121](lesson:121#step-11), Step 11) ignores every candidate where the cloud is thin, so the sky shows through
the gaps. The ground's closest hit asks a shadow ray ([Lesson 120](lesson:120#step-13), Step 13) whether the sun is
seen. The shadow ray is not opaque, so the clouds' any hit cuts the same gaps for it, and the clouds' shadows lie on
the ground. Step 16's figure shows the march.

@image 122-reference-a.png,122-reference-b.png The two finished apps, as `RunApps` captures them, each 640 by 360: App A, and App B.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on this GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`, without the paragraphs under a failed check. Each run's messenger is
the framework's own, which logs what the layer reports and lets the call go on. So a mistake shows in one of three
ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for.
- **Stage 4** stops: the app refused to run in `Setup`, or crashed, or the layer reported something, the app ran on to
  its end, and the run fails on the count of errors.
- **Stage 5** fails some of the checks of the picture (7 for App A, 8 for App B), and names them.

One run, a06, App A without the test of the discriminant (Step 10){os||. It passes here, 7 of 7. In the Windows recording, which made the left picture below, it fails one check, 6 of 7}:

@terminal renders/appvariants.out 145-157

@image 122-a06-no-discriminant-test.png,122-a13-boxes-too-small.png Left: App A without the test of the discriminant (run a06): where a ray crosses a box and misses its bead, dark patches over the beads behind. Right: the boxes at 60 per cent of the radius (run a13), every bead cut to the part seen through its box.

@image 122-b05-march-ignores-the-box.png,122-b11-cloud-geometry-opaque.png Left: App B's march from the camera, not from where the ray enters the box (run b05): its 96 steps run out before the far boxes, and the far hills are full of holes. Right: the cloud layer's geometry opaque (run b11): the any hit never runs, the clouds are one sheet, and the whole ground lies in their shadow.

{os|Seven|Eight} mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (122), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 122 | the far root of the quadratic, (−b + √disc) / a | stage 5, 4 of 7 | the beads' backs: the lit front its ambient |
| a02 | 122 | the hit attribute never written | stage 5, {os|3|2} of 7 | {os|the lit front its ambient, a bead's edge lit|the lit front, a bead's side and its edge black}: whatever the attribute held |
| a03 | 122 | the normal written after `reportIntersectionEXT` | passes, 7 of 7 | none (Step 10) |
| a04 | 122 | the ray taken in world space, `gl_WorldRayOriginEXT` and `gl_WorldRayDirectionEXT` | stage 5, 1 of 7 | no bead drawn |
| a05 | 122 | `a` taken as 1, as if the direction were of length 1 | stage 5, 1 of 7 | every distance and normal wrong |
| a06 | 122 | no test of the discriminant: the square root of a negative number | {os|stage 5, 6 of 7|passes, 7 of 7} | {os|dark patches where a ray misses its bead|none} |
| a07 | 122 | `reportIntersectionEXT` left out | stage 3 | "The intersection shader reports what it found" |
| a24 | 122 | `t = −b / a`, the point nearest the centre, without the square root | stage 3 | "It solves the quadratic" |
| a08 | 122 | a triangle hit group of the closest hit for the boxes | stage 5, 1 of 7 | no bead drawn, and the layer silent |
| a09 | 122 | the procedural group given the closest hit first and the intersection second | stage 4, exit code 1 | the builder's own sentences: "its closest hit, stage 2, is an intersection stage" |
| a10 | 122 | the beads' binding for the closest-hit stage only | stage 4, exit code 1 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" |
| a11 | 122 | the closest hit's normal left in the helix's space | stage 5, 3 of 7 | the beads lit from the wrong side |
| a12 | 122 | the geometry without `VK_GEOMETRY_OPAQUE_BIT_KHR` | passes, 7 of 7 | none (Step 9) |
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
| b01 | 122 | each step the whole height above the ground, not 0.4 of it | passes, 8 of 8 | none a check reads (Step 16) |
| b02 | 122 | the first point found below the ground reported, without halving | passes, 8 of 8 | none a check reads (Step 16) |
| b03 | 122 | each tile's box only as high as the ground at its four corners | stage 5, 7 of 8 | the hills cut off: the sky in their place |
| b04 | 122 | each tile's box from height 0 up, not from below the lakes | stage 5, 4 of 8 | the lakes and the valleys gone to sky |
| b05 | 122 | the march from `gl_RayTminEXT`, not from where the ray enters the box | stage 5, 6 of 8 | the far hills full of holes |
| b25 | 122 | the same, given 4000 steps in place of 96 | passes, 8 of 8 | none (Step 16) |
| b06 | 122 | a ray that comes into a box under the ground reports nothing | passes, 8 of 8 | none a check reads (Step 16) |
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
| b20 | 120 | the shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT` | stage 4, exit code -1073741819 | the app crashed: an access violation, 0xC0000005 |
| b21 | 120 | the shadow ray from the point itself, not lifted along the normal | stage 5, 7 of 8 | the slope read in the sun darker, rgb(92, 113, 99) |
| b22 | 120 | recursion depth 1, the camera's ray only | passes, 8 of 8 | none: not one pixel changed (Step 20) |
| b23 | 120 | the top level's binding for the ray generation stage only | stage 4, exit code 1 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. The {os|seven that pass, a03,|eight that pass, a03, a06,} a12, b01, b02, b06, b25 and
b22, are each explained in the By-hand answers of their step (10, 9, 16 and 20). Some of the runs that fail show this
GPU's answers to what Vulkan or GLSL leaves undefined, and another GPU may answer otherwise: a02, {os|a06, |}a23, b17 and
b18.{os|| The same goes for a06, which passes here and fails one check in the Windows recording.}
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files and ten {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/122a/Source/` (new) | `main.cpp`, `Helix.hpp`, `Helix.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/bead.rint`, `Shaders/bead.rchit` | 8 to 13 |
| `Apps/122b/Source/` (new) | `main.cpp`, `Terrain.hpp`, `Terrain.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/terrain.rint`, `Shaders/cloud.rint`, `Shaders/cloud.rahit`, `Shaders/surface.rchit` | 14 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its checks), and `expected.spec` (the
checks). Both READMEs give their shaders' declarations and constants. The sets, bindings, payload [[locations]], hit
attributes and types are the contract between the shaders and the app, and between one shader and the next. The
checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, which gives back what it holds when the app is destroyed. Each app also uses two older lessons,
where it needs them:

- App A uses [Lesson 114](lesson:114) for a bottom level's geometry and its range, filled for boxes (the stride and
  the primitive count), and the [[instance]]'s transform, handed to `MakeInstance` column by column. It uses
  [Lesson 09](lesson:09) for Blinn-Phong: the ambient, the diffuse term cut off at 0, the white highlight of the
  halfway vector, every vector made of length 1.
- App B uses [Lesson 121](lesson:121) for an any-hit shader on geometry that is not opaque, ignoring the candidates
  it cuts, with rays that are not opaque. It uses [Lesson 120](lesson:120) for the closest hit that sends a shadow
  ray, its miss shader at miss index 1, the second record of the miss region, and recursion depth 2.

`RunApps.bat 122` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 122a` runs only App A. Run `RunApps.bat 122a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {quick sim=8}

App A's first form runs, with a device that can build acceleration structures and run a ray tracing pipeline.
Until the rays draw (Step 12), its frame clears the whole target to a dark backdrop:

```
VkClearColorValue kBackdrop{{0.10f, 0.12f, 0.18f, 1.f}};   // red, green, blue, alpha: light, 0 to 1; stored 26, 31, 46
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** `Setup` runs one step, `"device"`: Lesson 120's device, three extensions and three features, made
with `CreateDevice`. Each frame clears `all` of the target to `kBackdrop`, leaves it in `FinalLayout()`, and submits
once.

The device is the one made in Lessons 120 and 121 ([Lesson 120](lesson:120#step-8), Step 8, says why each part is
there). It is a `DeviceFeatureSet` with `ComputeOperations()`, the extensions `VK_KHR_acceleration_structure`,
`VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`, and the features `accelerationStructure`,
`rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`. A GPU without one of them is not chosen. A device that
cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21). This GPU has all of them, so no run here shows either: checked only by
reading. The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14),
Step 14) to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in, and after the clear to `FinalLayout()`, the layout
the framework captures it from.

**Also required.** The class `Apps::Helix`, final, in `Source/Helix.hpp` and `Source/Helix.cpp`, `main.cpp` only
running it (the README's names). One `Submit` a frame (`Framework/App.hpp` refuses a second). No run here left a
transition out, so they are checked only by reading.

**Write** `main.cpp`, `Helix.hpp` and `Helix.cpp`. `RunSteps()` is declared in `Framework/Steps.hpp`, which
`Framework/App.hpp` does not include.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/bead.rint`, which Step 10 writes.

## Step 9 · The beads and their boxes {think sim=9}

`Setup` gains a step `"scene"`, which builds what the rays will meet. The README's eighty beads come from `MakeBeads()`,
in its order. Rung k stands at height 0.45 (k − 9.5), turned 30 k degrees about the y [[axis]]. Its two backbone beads
lie one unit either side of the [[axis]], radius 0.3, its two bases 0.45 either side, radius 0.22. Each bead is a
`Bead`, two `glm::vec4`s: the centre and the radius, then the colour. The last bead, the box around it, and where the
instance's transform puts it:

```
std::vector<Bead> beads = MakeBeads();                    // 80: four a rung, rungs 0 to 19
glm::vec4 last = beads[79].centreRadius;                  // (0.390, 4.275, 0.225), radius 0.22: rung 19's second base
VkAabbPositionsKHR box{last.x - last.w, last.y - last.w, last.z - last.w,
                       last.x + last.w, last.y + last.w, last.z + last.w};  // x 0.170 to 0.610, y 4.055 to 4.495, z 0.005 to 0.445
VkDeviceSize stride = sizeof(VkAabbPositionsKHR);         // 24: six floats; box k starts 24 k bytes in
const glm::mat4 one{1.f};
glm::mat4 place = glm::translate(one, {0.f, -0.1f, -6.2f}) * glm::rotate(one, glm::radians(-75.f), glm::vec3(0.f, 0.f, 1.f)) *
                  glm::scale(one, glm::vec3{0.8f});       // scaled by 0.8, turned -75 degrees about z, moved
glm::vec3 seen = glm::vec3(place * glm::vec4(glm::vec3(last), 1.f));  // (3.384, 0.484, -6.020): upper right, 6 in front
```

**The contract.** `"scene"` keeps the beads in a storage buffer, a member; builds one bottom level of one geometry of
the 80 boxes, opaque; and one top level of one record of it, with `place`'s transform. It logs `80 beads in 80 boxes: a
bottom level of 7040 bytes` (this GPU's size), and returns the first failure of a buffer, a build or a record.

Four things the build needs, and why:

- **The boxes: all the bottom level knows.** Box k is bead k's: the intersection shader is told the box's index,
  `gl_PrimitiveID`, and reads the bead by it. The smallest box that holds a sphere is its centre less and plus its
  radius on x, y and z (Step 4).
- **A geometry filled by hand.** `DescribeTriangles` fills a `BlasGeometry` for triangles
  ([Lesson 114](lesson:114#step-8), Step 8). For boxes there is none, so the app fills the same structure. It uses
  Step 1's geometry type and the `aabbs` member of the geometry's union in place of the triangles' data. The primitive
  count of its range is the number of boxes: the build reads exactly that many ([Lesson 114](lesson:114#step-4), Step
  4, measured a count one off for triangles).
- **The beads: what the shaders read.** A `std430` struct of two `vec4`s has no gap, so the C++ `Bead` and the
  shader's agree byte for byte, 32 bytes a bead. Its buffer has storage-buffer usage, and is a member: the shaders read
  it every frame through the set (Step 12), and a descriptor must name a buffer that still exists. The boxes' buffer
  has the build's two usages, build input read only and shader device address, and may go once the build is done.
- **One instance, not in the world's place.** `place` acts on a point from the right: the scale first, the move last.
  `MakeInstance` takes its 16 floats as glm keeps them, column by column ([Lesson 114](lesson:114#step-3), Step 3).

@byhand
Q: Box 0, around bead 0, centre (1, −4.275, 0), radius 0.3?
A: x 0.7 to 1.3, y −4.575 to −3.975, z −0.3 to 0.3.
Q: Where in the boxes' buffer does box 79 start?
A: At byte 1896: 79 strides of 24.
Q: The stride never set?
A: A `BlasGeometry` starts all zero, so the stride is 0. The build reads every box at the address of the first: every bead outside bead 0's box is gone, and 1 of 7 passes (run a15). The layer says nothing: 0 is a multiple of 8, all that `VUID-VkAccelerationStructureGeometryAabbsDataKHR-stride-03545` asks.
Q: `primitiveCount` 79?
A: The last bead is never there: "The last bead" reads the sky, rgb(57, 66, 84) for rgb(82, 77, 33), 6 of 7, and the bottom level is 6984 bytes, not 7040 (run a14). The layer says nothing: 79 boxes is a valid build.
Q: Each box 60 per cent of the radius either side of the centre?
A: Every bead is cut to the part seen through its box. "A bead's edge, at the edge of its box" reads the sky, rgb(52, 60, 76) for rgb(82, 60, 29), 3 of 7 (run a13, the picture in Step 6).
Q: The transform given row by row, the floats of `glm::transpose(place)`?
A: Its move is lost and its turn goes the other way: the helix stands around the camera. Pixel (20, 20) reads a bead, rgb(82, 77, 33), for the backdrop's rgb(69, 80, 101), 1 of 7 (run a16), as Lesson 114, Step 3, measured for arrows.
Q: The geometry without `VK_GEOMETRY_OPAQUE_BIT_KHR`?
A: Every check passes (run a12): with no any hit in the group, the flag changes nothing here. The README asks for it: checked only by reading.

**Also required.** The beads' buffer a member, not a local of `BuildScene`: checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `beads_` (a `std::optional` of
`FRG::Resources::Buffer`), `boxes_` and `scene_` (each a `std::optional` of `FRG::RayTracing::AccelerationStructure`),
and in the unnamed namespace `Bead`, the README's constants and `MakeBeads()`. `Helix.hpp` includes
`RayTracing/AsBuild.hpp` and `Resources/Buffer.hpp`; `Helix.cpp` includes `Common/Maths.hpp` and `Core/Log.hpp`.

@details Need a reminder? std::span of one object
A `std::span` is a [[view]] of objects that lie one after another, without copying them: a pointer and a count.
`std::span(&geometry, 1u)` [[views]] one object as a list of one.
@end

@nudge
A `BlasGeometry` starts all zero. Which of the fields the build reads would zero not do for?

@nudge
`place` acts on a point from the right. Which of its three matrices acts on a bead first?

@mine

@seen Still stage 3. The scene is built when the app first runs, at Step 10.

## Step 10 · The intersection: the quadratic, in the helix's own space {think sim=10}

`Shaders/bead.rint`, new: the intersection shader, this lesson's own. It runs for each box a ray enters, and decides
whether, and where, the ray meets the bead inside. `RunApps` checks it from now on (stage 3) and runs the app.

**The maths, whole.**

- **The bead of this box.** `gl_PrimitiveID` is the box's index, and box k is bead k's (Step 9): its centre and radius
  are `beads[gl_PrimitiveID].centreRadius`.
- **In the helix's own space.** The beads and the boxes are in the bottom level's space. `gl_ObjectRayOriginEXT` and
  `gl_ObjectRayDirectionEXT` are the ray in that space: the world's ray with the [[instance]]'s transform undone. The
  transform scales by 0.8, so undone it divides by 0.8, and the direction is 1.25 long, not 1. The distance `t` is the
  same in both spaces: the point at `t` along the helix's ray is the point at `t` along the world's, the transform
  undone (the figure).
- **The quadratic.** With `o` the ray's origin less the centre and `d` its direction, the point `o + t d` is on the
  sphere where its length is `r`: `(d · d) t² + 2 (o · d) t + (o · o − r²) = 0`. With `a = d · d`, `b = o · d` and
  `c = o · o − r²`, the roots are `(−b ± √(b² − ac)) / a` (Step 2's figure). `a` is not 1 here, so it stays in.
- **No root, nothing reported.** `b² − ac`, the **discriminant**, is negative when the ray passes the bead by, though
  it enters the box. Then the shader reports nothing, and the traversal goes on. Its square root is not taken: GLSL
  leaves the square root of a negative number undefined.
- **The nearer root, and its normal, first.** The minus sign gives the front of the bead. The normal there is the point
  less the centre over the radius, `(o + t d) / r`: 1 long, in the helix's space. It is written to the hit attribute
  before the report, since the hit takes the attribute as it stands when the report runs (Step 3).
- **The report.** `reportIntersectionEXT(t, 0u)`: the distance, and the hit kind, which the closest hit reads as
  `gl_HitKindEXT`. App A has one kind of shape, kind 0; App B tells two apart by it (Step 19).

@figure space

The ray of pixel (465, 141), the pixel "A bead's lit front" reads, worked on the CPU with Step 9's `place` and
`beads`. Its direction in the world, from the camera at the origin, is Step 11's for that pixel:

```
glm::mat4 toHelix = glm::inverse(place);                                        // the instance's transform undone
glm::vec3 origin = glm::vec3(toHelix * glm::vec4(0.f, 0.f, 0.f, 1.f));          // (-0.121, 0.032, 7.750): the camera
glm::vec3 d = glm::vec3(toHelix * glm::vec4(0.3066f, 0.0811f, -0.9484f, 0.f));  // (0.001, 0.396, -1.186): 1.25 long
glm::vec4 bead = beads[60].centreRadius;                    // (0, 2.475, 1), radius 0.3: the bead this ray meets first
glm::vec3 o = origin - glm::vec3(bead);                     // (-0.121, -2.443, 6.750): from the bead's centre
float a = glm::dot(d, d);                                   // 1.5625
float b = glm::dot(o, d);                                   // -8.971
float c = glm::dot(o, o) - bead.w * bead.w;                 // 51.454
float disc = b * b - a * c;                                 // 0.072: not negative, so the ray meets the bead
float t = (-b - std::sqrt(disc)) / a;                       // 5.569: the nearer root
glm::vec3 normal = (o + d * t) / bead.w;                    // (-0.379, -0.783, 0.493): 1 long
```

`disc` is the difference of two nearly equal numbers, `b²` and `a c`, both about 80.4. So `b` and `c` as printed,
to three decimals, give 0.082. The trace works from their unrounded values, and the questions below use its 0.072.

@question 1.5625 0.0001
**Any other pixel.** The camera's ray through pixel (80, 203). Its `a`?
@hint
How long is every camera ray's direction in the world, and what does undoing the scale do to it?
@worked
Every direction the camera traces is 1 long. Undone, the scale of 0.8 makes it 1 / 0.8 = 1.25 long, and
a = 1.25² = 1.5625, whatever the pixel.
@end

@question 5.913 0.001
**The other root.** Where does the trace's ray leave bead 60?
@hint
The plus sign.
@worked
√disc = 0.269, and (8.971 + 0.269) / 1.5625 = 5.913: the back of the bead.
@end

@question 5.569 0.001
**In the world.** How far from the camera, in the world, is the point the trace found?
@hint
The world's ray starts at the camera, and its direction is 1 long.
@worked
5.569, `t` itself: `t` is the same in both spaces, and along a direction 1 long it is the distance.
@end

@question 3.584 0.001
**`a` taken as 1.** The trace's ray, with `a` taken as 1 as if the direction were 1 long. What `t` comes out?
@hint
With `a` 1, the root is −b − √(b² − c).
@worked
From the trace's unrounded `b` and `c`, b² − c = 29.018, its root 5.387, and 8.971 − 5.387 = 3.584: not a point on the
bead at all.
@end

**Write** `bead.rint`: version 460 with the extension `GL_EXT_ray_tracing` required, and the README's declarations
for it (the struct `Bead`, the beads at set 0, binding 2, `std430`, and the hit attribute `normal`, a `vec3`). Its
edge cases:

- a negative discriminant reports nothing, and returns before the square root;
- `a` is not 1;
- the normal is written before the report, never after;
- `gl_PrimitiveID` is an `int`, and indexes `beads[]` as it is;
- the world's ray, `gl_WorldRayOriginEXT`, compiles just as well, and is wrong.

@byhand
Q: The ray of pixel (277, 237) crosses bead 29's box, from t 5.630 to 6.116, and there `b² − ac` is −0.070. What does the shader do, and what then?
A: It returns and reports nothing, and the traversal goes on. The ray meets bead 33, a blue backbone bead, at t 5.353. The pixel is its lit front, rgb(103, 146, 200), what "A ray through a box that misses its bead" expects.
Q: The same, without the test of the discriminant?
A: The square root of a negative number, which GLSL leaves undefined: {os|this GPU drew a dark patch there, rgb(39, 58, 82) for rgb(103, 146, 200), 6 of 7 (run a06, its output in Step 6).|here every check passes, 7 of 7 (run a06, its output in Step 6). In the Windows recording, with an older lavapipe, a dark patch stood there, rgb(39, 58, 82) for rgb(103, 146, 200), 6 of 7.}
Q: The far root reported, `(−b + √disc) / a`?
A: The back of each bead: the normal there faces away from the light, and the lit front comes out its ambient, rgb(82, 60, 29), 4 of 7 (run a01).
Q: `a` taken as 1?
A: Every distance and every normal comes out wrong: the lit front rgb(227, 179, 120) for rgb(225, 170, 92), 1 of 7 (run a05).
Q: The ray taken in world space, `gl_WorldRayOriginEXT` and `gl_WorldRayDirectionEXT`?
A: The shader solves for beads round the world's origin, where no box is: no bead is drawn, 1 of 7 (run a04).
Q: The normal never written? Written after the report?
A: Never written, the closest hit lights the beads by whatever the attribute held: the lit front rgb({os|82, 60, 29|0, 0, 0}), a bead's edge rgb({os|149, 111, 58|0, 0, 0}) for rgb(82, 60, 29), {os|3|2} of 7 (run a02). What the attribute holds is not defined, and Step 3's program saw its frames change from one process to the next, so another run, or another GPU, may fail other checks. Written after the report, every check passes (run a03): the value is still undefined (Step 3), and it is checked only by reading.
Q: `reportIntersectionEXT` left out? `t = −b / a`, with no square root?
A: Stage 3 stops, at "The intersection shader reports what it found" (run a07) and at "It solves the quadratic" (run a24): the spec looks for the instructions `OpReportIntersectionKHR` and `GLSL.Sqrt` in the compiled shader.

@nudge
Some rays enter a box and miss its bead. What must the shader do before it takes the square root?

@nudge
The closest hit reads `normal`. When does a report take its hit attribute?

@nudge
How does an intersection shader report nothing?

@mine

@seen Stage 3 passes: the shader reports, and takes a square root. The app runs for the first time, and still clears the target to `kBackdrop`, rgb(26, 31, 46) everywhere, so every check of the picture fails, the backdrop's too: its colour is the miss shader's, and the pipeline is Step 12's.

## Step 11 · The camera, the backdrop and a flat closest hit {quick sim=11}

Three shaders, new, in `Source/Shaders/`. `camera.rgen` is Lesson 121 App B's camera ([Lesson 121](lesson:121#step-16),
Step 16), from the origin ([Lesson 120](lesson:120#step-10), Step 10, works its arithmetic). It traces one ray through
the centre of each pixel, y turned over, and stores every channel through the sRGB curve
([Lesson 120](lesson:120#step-12), Step 12), `Encode` below. `sky.rmiss` colours a ray that meets no bead from `kLow`
to `kHigh` by how high it points. `bead.rchit`, the closest hit, gives each bead its own colour, flat, until Step 13
lights it. The backdrop at pixel (20, 20), the pixel "The backdrop where no bead is" reads:

```
glm::vec2 screen = glm::vec2(20.5f / 640.f, 20.5f / 360.f) * 2.f - 1.f;   // (-0.936, -0.886): pixel (20, 20)'s centre
glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 360.f) * 0.40f, -screen.y * 0.40f, -1.f));
float up = std::clamp(direction.y * 2.5f + 0.5f, 0.f, 1.f);             // 1: direction.y is 0.283, and 1.208 is clamped
glm::vec3 sky = glm::mix(glm::vec3(0.010f, 0.012f, 0.020f), glm::vec3(0.060f, 0.080f, 0.130f), up);  // kHigh, all of it
glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};          // bytes 69, 80, 101: the check's colour
```

(`direction` is (-0.531, 0.283, -0.798).) `Encode` is that sRGB curve: a channel `c`, clamped to 0 to 1, becomes
`12.92 * c` at or below 0.0031308, else `1.055 * pow(c, 1 / 2.4) - 0.055`; the byte stored is that times 255, rounded.

**The contract.** `camera.rgen` is Lesson 121 App B's with `kEye` at the origin, its trace's flags
`gl_RayFlagsOpaqueEXT` and its greatest distance 1000. `sky.rmiss` writes `mix(kLow, kHigh, up)`; `bead.rchit`
writes the `rgb` of `beads[gl_PrimitiveID].colour`: the same box's index the intersection shader had, so box k is
bead k here too.

**Also required.** The README's declarations and constants for each of the three. The hit attribute declared in
`bead.rchit` as in `bead.rint`, a `vec3`: Step 1's rule, the same structure in both. The camera's flag changes nothing
here, the geometry being opaque too: checked only by reading. The closest hit's incoming payload `colour` is a variable
it writes, not a value it returns.

**Write** `camera.rgen`, `sky.rmiss` and `bead.rchit`.

@mine

@seen Nothing has changed: the pipeline that loads the three is Step 12's.

## Step 12 · The set, the pipeline with a procedural hit group, the table and the trace {think sim=12}

`Setup` gains four steps, `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, and each frame traces one ray a
pixel and blits the picture onto the target. The table has three records, one a region: ray generation, miss and hit.
Laid out from this GPU's numbers (Lesson 119's `renders/make.out` printed them):

```
VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // this GPU's
VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
VkDeviceSize region = RayTracing::AlignUp(stride, base);                   // 32: a region of one record
VkDeviceSize missAt = region, hitAt = 2u * region, bytes = 3u * region;    // 32, 64, 96: the log line's
```

(`RayTracing::AlignUp`, [Lesson 114](lesson:114#step-10), Step 10, rounds a value up to a multiple of the alignment.)

**The contract.** `"picture"`, the trace and the blit are Lesson 121 App A's ([Lesson 121](lesson:121#step-13),
Step 13): an image of the target's size, `R8G8B8A8_UNORM`, with storage usage, written in `GENERAL`, then blitted onto
the target. The set has three bindings; the pipeline four stages and three groups, the third **a procedural hit
group**, recursion depth 1; the table is as traced, and logs `the binding table: 96 bytes, the miss record at 32, the
hit record at 64`.

| Binding | What | Type | Stages |
|---|---|---|---|
| 0 | the picture, in `GENERAL` | storage image | ray generation |
| 1 | the top level | acceleration structure | ray generation |
| 2 | the beads | storage buffer | intersection, closest hit |

A binding is visible only to the stages its [[layout]] names, and both shaders of the hit group read the beads. The
groups, in the order added: 0 a general group of `camera.rgen`, 1 a general group of `sky.rmiss`, 2 a procedural hit
group. `AddProceduralHitGroup` takes the intersection first, then the closest hit, then an any hit, which this group
has none of ([Lesson 119](lesson:119#step-9), Step 9). Its type is
`VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR`: the only kind a hit on boxes may use (Step 4).

@byhand
Q: A GPU whose base alignment is 64, the handle as here?
A: Each region is 64: the miss record at 64, the hit record at 128, 192 bytes. The table follows the device's own numbers.
Q: `AddTriangleHitGroup()` of the closest hit, for the boxes?
A: The pipeline builds, the layer says nothing, and no bead is drawn: 1 of 7 (run a08). The rule it breaks is Step 4's, `VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-04736`.
Q: The closest hit given first and the intersection second?
A: `Build` refuses, "group 2: its closest hit, stage 2, is an intersection stage" and "group 2: its intersection, stage 3, is a closest-hit stage". `Setup` fails at its pipeline step, exit code 1 (run a09).
Q: Binding 2 for the closest-hit stage only?
A: Stage 4 stops: the layer 1.4.357 reports "shader [VK_SHADER_STAGE_INTERSECTION_BIT_KHR] uses descriptor [Set 0, Binding 2, variable "Beads"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`). FRG's messenger lets the call go on, so the pipeline is built and a frame captured, and the run fails at the end of stage 4 on the layer's one error (run a10).

**Also required.** Recursion depth 1: no shader here traces from inside a trace; checked only by reading. The
ray generation region's start a multiple of the base alignment, and its size its stride
(`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `VUID-vkCmdTraceRaysKHR-size-04023`;
[Lesson 121](lesson:121#step-13), Step 13).

**Write** the four steps, their functions `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`, their
members, the group numbers, and the frame's trace and blit in place of the clear. `Helix.hpp` includes
`Descriptors/DescriptorSetLayout.hpp`, `Pipelines/Pipeline.hpp` and `Resources/Image.hpp`; `Helix.cpp` includes
`RayTracing/RtPipelineBuilder.hpp`.

@nudge
`AddProceduralHitGroup(a, b)`: which of `a` and `b` is the intersection?

@nudge
Which stages read binding 2, and which bindings does the ray generation stage need?

@mine

@seen The beads appear, each in its own colour, flat, against the backdrop: every box found its bead. One check passes, the backdrop's. The others read the light, which is Step 13's: the lit front reads the bead's own colour, rgb(237, 179, 97), where Blinn-Phong gives rgb(225, 170, 92).

## Step 13 · Light: Blinn-Phong in the closest hit {think sim=13}

`Shaders/bead.rchit` again: the flat colour becomes the bead lit by Blinn-Phong, with the normal the intersection
shader handed over, turned into the world.

**The maths, whole.** Lesson 09's model ([Lesson 09](lesson:09#step-7), Step 7), on a normal from another space.

- **The normal, into the world, and of length 1.** The hit attribute is in the helix's own space, turned −75 degrees
  from the world's. `gl_ObjectToWorldEXT` is the instance's transform, a `mat4x3`: four columns of three. `mat3()` of
  it keeps the first three, which turn a direction from the helix's space into the world. With a scale that is the
  same in every direction, they turn a normal rightly too, but leave it 0.8 long: `normalize` makes it 1 again. Every
  dot product below stands for a cosine, and only vectors 1 long give cosines.
- **Three directions.** `L` towards the light, the README's `kLightDirection`, 1 long; `V` towards the camera, the
  ray's direction turned round, `−normalize(gl_WorldRayDirectionEXT)`; `H`, halfway between, `normalize(L + V)`.
- **The colour.** `(kAmbient + max(0, N · L)) × material + pow(max(0, N · H), kShininess)`, with `kAmbient` 0.10 and
  `kShininess` 32. The side away from the light keeps a tenth of the bead's colour. The highlight is the light itself,
  [[reflected]], white on every bead, so it is added in every channel, not multiplied by the material.
- **`max` inside the `pow`.** Where the normal turns away from `H`, `N · H` is negative, and `pow` of a negative
  number is undefined in GLSL.

Step 10's point lit, with its `normal` and Step 9's `place`; `material` is bead 60's colour, strand 0's orange:

```
glm::vec3 N = glm::normalize(glm::mat3(place) * normal);        // (-0.854, 0.163, 0.493): mat3(place) * normal is 0.8 long
glm::vec3 L{-0.4364f, 0.6547f, 0.6172f};                        // kLightDirection: towards the light, 1 long
glm::vec3 V = -glm::vec3(0.3066f, 0.0811f, -0.9484f);           // (-0.307, -0.081, 0.948): towards the camera
glm::vec3 H = glm::normalize(L + V);                            // (-0.407, 0.314, 0.858): halfway
float diffuse = std::max(0.f, glm::dot(N, L));                  // 0.784
float specular = std::pow(std::max(0.f, glm::dot(N, H)), 32.f);  // 0.002: N · H is 0.822, far from the highlight
glm::vec3 material{0.85f, 0.45f, 0.12f};                        // bead 60's colour
glm::vec3 light = (0.10f + diffuse) * material + glm::vec3(specular);  // (0.753, 0.400, 0.108): stored 225, 170, 92
```

225, 170 and 92 are what "A bead's lit front" expects.

@question 0.085 0.0005
**A side away from the light.** Pixel (80, 203) meets bead 1, a blue backbone bead of colour (0.20, 0.42, 0.85),
where `N · L` is −0.683 and `N · H` is −0.168. The blue channel of its light?
@hint
What do both `max` terms give there?
@worked
Both are 0, so only the ambient is left: 0.10 × 0.85 = 0.085, stored as 82. The bead's light is (0.020, 0.042,
0.085), stored rgb(39, 58, 82): what "A bead's side turned from the light: ambient only" expects.
@end

@question -0.496 0.002
**Without the `max`.** The same point, with the diffuse term `N · L` as it is. The blue channel?
@hint
The ambient and the diffuse term are summed before the material multiplies them.
@worked
(0.10 − 0.683) × 0.85 = −0.496: below 0, which the camera stores as 0. The side comes out black, rgb(0, 0, 0)
(run a17, 4 of 7).
@end

@question 0.627 0.001
**`N` left 0.8 long.** The trace's point, with `N` turned into the world and not normalised. Its diffuse term?
@hint
Every dot product with `N` is scaled by its length.
@worked
0.8 × 0.784 = 0.627. Every bead comes out dimmer: the lit front rgb(206, 155, 83) for rgb(225, 170, 92) (run a20,
4 of 7).
@end

@question 1.50 0.002
**`H` not normalised.** The trace's point, with `H = L + V` as it is, 1.825 long. Its `N · H`?
@hint
The normalised `H`'s 0.822, times the length.
@worked
1.825 × 0.822 = 1.50: above 1, and its 32nd power is over 400,000. The whole lit face comes out white, rgb(255, 255,
255), and the highlight's region reads 1.0000 (run a18, 4 of 7).
@end

**Write** `bead.rchit` again: the README's `kLightDirection`, `kAmbient` and `kShininess`, and the lit colour. Its edge
cases:

- the normal turned into the world, then made 1 long again;
- `V` towards the camera, against `gl_WorldRayDirectionEXT`;
- `H` made 1 long;
- `max` in both terms, inside the `pow`;
- the highlight added in every channel, `vec3(specular)`.

@byhand
Q: The normal used as the intersection shader left it, in the helix's space?
A: The beads are lit from the wrong side: the lit front comes out its ambient, rgb(82, 60, 29), 3 of 7 (run a11).
Q: The highlight multiplied by the material?
A: Each highlight takes its bead's colour. The highlight's region, a white spot that "The highlight: a white spot, Blinn's size" expects at a mean brightness of 0.84 to 0.91, reads 0.7791, 6 of 7 (run a19).
Q: `V` the ray's direction as it is?
A: `H` lies halfway between the light and the wrong way, and the highlight [[moves]] off: the region reads 0.7026, 6 of 7 (run a21).
Q: Phong's [[reflected]] ray in place of `H`, with the same exponent?
A: A smaller highlight: the region reads 0.7597, 6 of 7 (run a22).
Q: The highlight without its `max`, `pow` of `N · H` as it is?
A: `pow` of a negative number, which GLSL leaves undefined: this GPU drew rgb(0, 0, 0) at (80, 203), on a side turned away, for its ambient rgb(39, 58, 82), 6 of 7 (run a23).

@nudge
`normal` is in the helix's space. Which space are `L` and `V` in?

@nudge
How long is `mat3(gl_ObjectToWorldEXT) * normal`?

@mine

@seen

## Step 14 · App B: the app, and a device that can trace rays {quick sim=14}

App B's first form is App A's three files as they stood after Step 8, the class renamed `Terrain`, and the clear to
App B's horizon:

```
VkClearColorValue kHorizon{{0.62f, 0.72f, 0.84f, 1.f}};   // App B's horizon: stored 158, 184, 214
```

**The contract.** `Setup` runs App A's `"device"`. Each frame clears the whole target to `kHorizon`, leaves it in
`FinalLayout()`, and submits once.

**Write** `main.cpp`, `Terrain.hpp` and `Terrain.cpp`: the class `Apps::Terrain`, the name `"Terrain"` (the README's
names).

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/terrain.rint`, Step 16's.

## Step 15 · The ground's tiles, each in a box {think sim=15}

`Setup` gains a step `"scene"`. The ground is the README's height field: `Height(x, z)` is three waves summed, and
`Ground(x, z)` the larger of it and `kWater`, −1.2, below which lies a lake's flat [[surface]]. The CPU needs the
ground for one thing, the boxes' tops. The ground is cut into 120 tiles, 12 across and 10 deep, each 6 across, from
x −36 to 36 and z −60 to 0, the far row first. Each tile gets a box from just below the lakes, `kWater` less 0.05, to
the highest of 33 by 33 samples over the tile, edges included, plus `kMargin`, 0.3. Tile 4, the far row's fifth, which
holds the highest ground:

```
float x0 = kLeft + kTileWide * 4.f, z0 = kFar;                                    // (-12, -60): tile 4's corner of least x and z
float top = Ground(x0 + kTileWide * 11.f / 32.f, z0 + kTileWide * 25.f / 32.f);   // 3.730: sample (11, 25), the tile's highest
VkAabbPositionsKHR box{x0, kWater - 0.05f, z0, x0 + kTileWide, top + kMargin, z0 + kTileWide};  // y -1.25 to 4.030
float lake = Ground(0.744f, -11.299f);                                            // -1.2: Height there is -1.702
```

**The contract.** `"scene"` keeps the 120 boxes, the far row first and each row from the left, in a buffer, a member.
It builds one bottom level of one geometry of them, opaque, and one top level of one record, with the identity
transform. It logs `120 tiles, the highest box top 4.03045: a bottom level of 10568 bytes` (`renders/steplogs.out`,
this GPU's size), and returns the first failure of a buffer, a build or a record.

- **A box must hold all of its tile's ground.** A ray that enters no box never runs the shader (Step 4). The samples
  are 0.1875 apart, so no point of the tile is farther than that from one. Where no slope is steeper than 1.3347
  (the steepest on the finest grid measured, `renders/boxes.out`), the ground there rises at most 1.3347 × 0.1875 =
  0.2503 above that sample: under the margin. Measured on a fine grid, no tile's ground rises more than 0.0034 above
  its highest sample (`renders/boxes.py`, `renders/boxes.out`, numpy).
- **Tiles keep each march short.** One box round the whole ground would be correct, and every ray would march from
  where it enters it, far in front of the hills. A tile's box starts the march where that tile's ground can be.
- **The boxes are read twice.** By the build, through their device address, and by the ground's intersection shader,
  through the set, to know where its box begins and ends (Step 16). So the buffer has the build's two usages and
  storage-buffer usage, and is a member.
- **The world is the bottom level's space.** One [[instance]], the identity transform: the shader's object-space ray is
  the world's.

@byhand
Q: Tile 0, the far left one, from (−36, −60)? Its box's top is 2.109. Its highest sample?
A: 1.809, 2.109 less the margin; it happens to be a corner, (−36, −54).
Q: Each box only as high as the ground at its four corners?
A: Tile 4's top would be 2.602 + 0.3 = 2.902, and the summit, snow at height 3.389, is cut off. "A summit" reads the sky, rgb(206, 221, 236) for rgb(167, 178, 191), 7 of 8. The log's highest box top is 3.5918992 (run b03).
Q: Each box from height 0 up?
A: Every ray to ground below 0 enters no box and goes on to the sky. "A lake" reads the sky's colour looking down, rgb(206, 221, 236), for rgb(81, 106, 128), and three more checks the same, 4 of 8 (run b04).
Q: The tiles in another order?
A: The shader reads each box from the buffer by `gl_PrimitiveID`, so it finds its own box whatever the order: the README's order is checked only by reading.

**Also required.** `Height()` the README's, the same as the shader's: the boxes are made from it on the CPU, the
ground found from it on the GPU, two copies of one function which must agree. Checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `tiles_` (a `std::optional` of
`FRG::Resources::Buffer`), `land_` and `scene_`. In the unnamed namespace go the README's constants (`kTilesAcross`,
`kTilesDeep`, `kTileWide`, `kLeft`, `kFar`, `kWater`, `kSamples`, `kMargin`), `Height()` and `Ground()`. A lambda that
fills a `BlasGeometry` from an address, a count and flags, as Step 9's, serves this app's two geometries (Step 19 adds
the second).

@details Need a reminder? A lambda
`auto twice = [](float x) { return 2.f * x; };` makes a function object in place: the brackets list what it captures
from around it (here nothing), then its parameters and its body. `twice(3.f)` is 6.
@end

@nudge
A ray enters no box. What runs for it?

@nudge
`static_cast<float>(u) / (kSamples - 1u)` runs from what to what as `u` goes from 0 to 32?

@mine

@seen Still stage 3.

## Step 16 · The march {think sim=16}

`Shaders/terrain.rint`, new: the ground's intersection shader, run for each tile's box a ray enters. `RunApps` checks
it from now on (stage 3) and runs the app.

**The maths, whole.**

- **Where the ray is inside the box.** For each [[axis]], the ray crosses the box's two faces at `(least − o) / d` and
  `(greatest − o) / d`; the nearer of the two is where it comes in across that [[axis]], the farther where it goes out.
  It is inside the box from the latest of the three comings-in to the earliest of the three goings-out, and only where
  its own interval, `gl_RayTminEXT` to `gl_RayTmaxEXT`, allows. If those cross, it misses the box, and nothing is
  reported.
- **How far above the ground.** `Above(p)` is the point's height less the ground's under it,
  `p.y − max(Height(p.xz), kWater)`: positive above, negative below. It is not the point's **signed distance** to the
  ground ([Lesson 07](lesson:07#step-7), Step 7: how far from the nearest point of the shape, negative inside): on a
  slope the ground is nearer than straight down. Where no slope is steeper than 1.3347 (`renders/boxes.out`), the true
  distance is at least 1 / √(1 + 1.3347²), 0.600, of `Above`, so a step of 0.4 times `Above` cannot pass through the
  ground. Marching by such a bound is how a signed distance field is traced.
- **Steps that shorten.** From where it comes in, the ray steps on by the larger of 0.4 times `Above` and 0.05, never
  past where it goes out. Far above the ground the steps are long; near it, short. The floor of 0.05 keeps the march
  from creeping, and it is the one step the bound does not cover. With `Above` under 0.083 (0.05 over 0.600), the step
  is longer than the distance known to be clear. So the march could step over a ridge thinner than 0.05 along the ray.
  No run here measures one. At most `kMostSteps`, 96, steps are taken in one box.
- **Halving.** The first point found below the ground lies past it, by at most one step. Eight halvings of the gap
  between the last point above and the first below bring the point within a 256th of that step.
- **Come in already under it.** A ray can cross into this box under the ground: it went under at the box's side, which
  is the tile next door's ground too. It is reported where it came in.
- **The normal, then the report.** The ground's normal comes from the heights a hundredth either side on x and on z,
  `normalize(H(x − e, z) − H(x + e, z), 2e, H(x, z − e) − H(x, z + e))` with `e` 0.01, and is (0, 1, 0) on a lake.
  It is written before `reportIntersectionEXT(t, 0u)`, kind 0, the ground.

@figure march

The summit's ray, pixel (236, 102), through tile 4's box (Step 15), worked on the CPU with `Above` in C++, as the
shader has it:

```
glm::vec3 o{0.f, 3.6f, -1.f}, d{-0.1799f, -0.0039f, -0.9837f};          // kEye, and pixel (236, 102)'s ray
glm::vec3 least{-12.f, -1.25f, -60.f}, greatest{-6.f, 4.0304f, -54.f};  // tile 4's box
glm::vec3 t0 = (least - o) / d, t1 = (greatest - o) / d;    // (66.704, 1243.590, 59.978), (33.352, -110.359, 53.878)
glm::vec3 near = glm::min(t0, t1), far = glm::max(t0, t1);  // in: x 33.352, y -110.359, z 53.878
float enter = std::max({near.x, near.y, near.z, 0.001f});   // 53.878: the latest in, across z
float leave = std::min({far.x, far.y, far.z, 1000.f});      // 59.978: the earliest out, across z
float t = enter;
float above = Above(o + t * d);                                                    // 0.137: it comes in over the ground
t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 53.933, above 0.105
t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 53.983: 0.042 is under 0.05; above 0.076
t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 54.033, above 0.048
t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 54.083, above 0.021
float next = std::min(t + std::max(0.4f * above, 0.05f), leave);  // 54.133: Above -0.006 there, under the ground
float mid = 0.5f * (t + next);                                    // 54.108: Above 0.007, so the crossing is past it
```

The first halving keeps 54.108 to 54.133; seven more leave 54.122, the distance reported: the point (−9.736, 3.389,
−54.239), snow.

@details Need a reminder? std::max of a list, and glm::min of two vectors
`std::max({a, b, c})` takes a braced list and gives its largest; `std::min({a, b, c})` its smallest.
`glm::min(u, v)` and `glm::max(u, v)` of two vectors work component by component, as GLSL's `min` and `max` do:
each [[axis]] on its own.
@end

@question 0.600 0.001
**The bound.** Where the slope is 1.3347, what fraction of `Above`, at least, is clear?
@hint
On a slope of s, the ground straight down at distance h is nearest along the normal, at h over √(1 + s²).
@worked
1 / √(1 + 1.3347²) = 1 / 1.6678 = 0.600. 0.4 is under it, with room.
@end

@question 0.125 0.0001
**The floor.** Below what `Above` is the step the floor, 0.05?
@hint
When is 0.4 × `Above` under 0.05?
@worked
0.05 / 0.4 = 0.125. The trace's second step, at `Above` 0.105, is the first floor step.
@end

@question -110.359 0.01
**Across y.** The trace's ray crosses the plane of the box's top, y 4.0304, at what `t`?
@hint
(4.0304 − 3.6) / −0.0039.
@worked
−110.359: behind the camera. The ray starts under the top and [[sinks]], so it is under the top all along: y never
limits it, and its `near.y` drops out of `enter`.
@end

@question 54.015 0.001
**The whole height a step.** The trace's march with each step the whole of `Above`, not 0.4 of it. Where is its first
step?
@hint
`enter` plus `Above` there.
@worked
53.878 + 0.137 = 54.015. Two more steps, 0.058 and then the least step 0.05, reach 54.124, under the ground; the halving
finds the same summit. Every check passed with it (run b01): 265 pixels changed, 10 by more than 12 levels, none a check
reads (`renders/passing.out`).
@end

@question 0.000195 0.000001
**The halving.** The gap after eight halvings of the trace's last step, 0.05?
@hint
Each halving halves it.
@worked
0.05 / 2⁸ = 0.05 / 256 = 0.000195.
@end

**Write** `terrain.rint`: version 460 with `GL_EXT_ray_tracing` required, and the README's declarations for it. They
are the tiles at set 0, binding 2, a `std430` array of floats, six a box (least x, y, z, then greatest), and the hit
attribute `normal`. Add its five constants, `kWater`, `kStepFraction`, `kLeastStep`, `kMostSteps` and `kHalvings`,
with its `Height()`. Its edge cases:

- a ray whose interval inside the box is empty reports nothing;
- the march starts where the ray enters the box, not at `gl_RayTminEXT`;
- a ray already under the ground where it comes in is reported there;
- no step goes past where the ray leaves;
- a ray that leaves the box without going under reports nothing;
- the normal is (0, 1, 0) on a lake, and written before the report;
- `reportIntersectionEXT` may be called from a function of the shader.

@byhand
Q: The march from `gl_RayTminEXT`, the camera, in place of where the ray enters the box?
A: Near the camera the picture is the same. Far away, the 96 steps are spent before the ray reaches its box, and the far hills come out full of holes. "A far hill, behind the near ones" reads the sky, rgb(206, 221, 236), 6 of 8 (run b05, the picture in Step 6). The same march given 4000 steps passes every check (run b25): it was the steps running out.
Q: A ray already under the ground where it comes in, reporting nothing?
A: Every check passes, and 3 pixels change (run b06, `renders/passing.out`): checked only by reading.
Q: The first point found below the ground reported, without halving?
A: Up to a step past the ground: every check passes, and 43,445 pixels change, 749 by more than 12 levels, none a check reads (run b02, `renders/passing.out`). Checked only by reading.
Q: `Report`'s call to `reportIntersectionEXT` left out?
A: Stage 3 stops at "The ground's intersection shader reports what it found" (run b10).
Q: `kMostSteps` lower?
A: No run lowers it with the march as written: 96 is enough here, and a bound on the shader's time. Checked only by reading; run b05 shows what steps spent too early look like.

@nudge
Vector operations work on each component. How many divisions give all six crossings of the faces?

@nudge
Where must the march start, so that its steps are spent inside the box?

@nudge
What do you know about the crossing when one point is above the ground and the next below?

@mine

@seen Stage 3 passes: the march reports. The app runs, and still clears the target to the horizon's colour, rgb(158, 184, 214) everywhere: every check of the picture fails.

## Step 17 · The camera, the sky and the ground's closest hit {quick sim=17}

Three shaders, new, in `Source/Shaders/`. `camera.rgen` is App A's camera from above the near hill, with three [[axes]],
`kRight`, `kUp` and `kForward`, 10 degrees below the horizon: the pixel's direction is `kForward` plus `kRight` and
`kUp` by the pixel's place. `sky.rmiss` is Lesson 121 App B's sky, from `kHorizon` to `kZenith` by the square root of
how high the ray points. Their constants are the README's, written below as `glm::vec3`s of the same names. The sky
at pixel (300, 15), the pixel "The sky through a gap in the clouds" reads:

```
glm::vec2 screen = glm::vec2(300.5f / 640.f, 15.5f / 360.f) * 2.f - 1.f;    // (-0.061, -0.914): pixel (300, 15)
glm::vec3 direction = glm::normalize(kRight * screen.x * (640.f / 360.f) * 0.40f - kUp * screen.y * 0.40f + kForward);
float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));             // 0.661: direction.y is 0.175
glm::vec3 sky = glm::mix(kHorizon, kZenith, up);                             // (0.289, 0.429, 0.721): stored 146, 175, 221
```

`surface.rchit` colours the ground by what it is where the ray met it:

- a lake at the lakes' level;
- snow above `kSnow`, 2.4;
- rock where the normal leans more than about 44 degrees from straight up (`normal.y` below 0.72);
- grass elsewhere.

It lights it by the sky everywhere and by the sun by the cosine to it, for now everywhere (the shadows are
Step 20's). It fades it into the haze with the distance, `1 − exp(−0.008 t)`: far hills fade into the sky behind them.
The lake at pixel (350, 300), which Step 16's march finds 11.387 away:

```
float t = 11.387f;                                                         // gl_HitTEXT
glm::vec3 point = kEye + glm::vec3(0.0653f, -0.4215f, -0.9045f) * t;       // (0.744, -1.200, -11.299): at kWater, a lake
glm::vec3 lit = kLake * (kSkyLight + kSunLight * std::max(glm::dot(glm::vec3(0.f, 1.f, 0.f), kSunDirection), 0.f));
glm::vec3 colour = glm::mix(lit, kHaze, 1.f - std::exp(-0.008f * t));      // 0.087 of the haze: stored 81, 106, 128
```

(`lit` is (0.032, 0.091, 0.157): on the lake, `N · kSunDirection` is 0.4335.)

**The contract.** `camera.rgen` traces from `kEye` with the flags `gl_RayFlagsNoneEXT`, greatest distance 1000.
`sky.rmiss` writes `mix(kHorizon, kZenith, up)`. `surface.rchit` writes the ground's colour lit and hazed, from the
point `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT × gl_HitTEXT` and the hit attribute `normal` the march wrote.

**Also required.** The README's declarations and constants, but for `kGround`, `kCloud`, `kCloudColour` and `kLift`
(Steps 19 and 20). The camera is not opaque from the start: the clouds come in Step 19 with an any hit, and an opaque
ray never runs one ([Lesson 121](lesson:121#step-3), Step 3). On the ground alone the flag changes nothing. Measured
with `gl_RayFlagsOpaqueEXT` in the finished app: the clouds come out one sheet, the sky through the gap rgb(231, 234,
240), the cloud's colour, 7 of 8 (run b12).

**Write** `camera.rgen`, `sky.rmiss` and `surface.rchit`.

@mine

@seen Nothing has changed: the pipeline that loads the shaders is Step 18's.

## Step 18 · The set, the pipeline, the table and the trace {quick sim=18}

App A's four steps of `Setup` and its frame, for this app's set and groups. The table's region sizes come from two
counts, `kMissRecords` and `kHitRecords`, 1 each for now. Steps 19 and 20 each add one record and change only the
counts and the records' copies:

```
VkDeviceSize hitAt = RayTracing::AlignUp(32u + kMissRecords * 32u, 32u);   // 64: one miss record from 32
VkDeviceSize bytes = hitAt + kHitRecords * 32u;                             // 96: the log line's
```

**The contract.** As App A's Step 12, with binding 2 the tiles, a storage buffer for the intersection stage only (no
other shader reads them), and the third group a procedural hit group of `terrain.rint` and `surface.rchit`. It logs
`the binding table: 96 bytes, 1 miss records at 32, 1 hit records at 64` (`renders/steplogs.out`).

@byhand
Q: Binding 2 for the closest-hit stage in place of the intersection stage?
A: Stage 4 stops: the layer 1.4.357 reports "shader [VK_SHADER_STAGE_INTERSECTION_BIT_KHR] uses descriptor [Set 0, Binding 2, variable "Tiles"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`). FRG's messenger lets the call go on, and the run fails at the end of stage 4 on the layer's one error (run b09).

**Write** the four steps and their functions, members and group numbers (`kRaygenGroup` 0, `kSkyGroup` 1,
`kGroundGroup` 2, `kGroups` 3), the two counts, and the frame's trace and blit in place of the clear.

@mine

@seen The ground appears: hills, rock, snow and lakes, the sky above with no cloud, the sun on every slope that faces it. Five checks pass. "A cloud" reads the sky. "Under a cloud: its shadow" and "A far hill, behind the near ones" read ground that the finished app has in a cloud's shadow, here in the sun: the clouds are Step 19's, their shadows Step 20's.

## Step 19 · Clouds: a second geometry, a second hit group, an any hit {think sim=19}

The cloud layer is one thin box, `kCloudBox`, from height 9.9 to 10.1 and wider than the [[view]], a second geometry of
the same bottom level, **not opaque**. Its intersection shader, `cloud.rint`, finds where the ray crosses the plane at
height 10: the ray's height there is `o.y + t d.y`, so `t = (10 − o.y) / d.y`, and a ray along the plane, `d.y` 0,
never crosses it. It reports kind 1. Its any-hit shader, `cloud.rahit`, works out the cloud's thickness there with the
README's `Thickness()`, and ignores the candidate where it is below `kCover`, 0.15: the ray goes on, to the sky
([Lesson 121](lesson:121#step-11), Step 11). The cloud at pixel (440, 20), the pixel "A cloud" reads:

```
glm::vec3 d{0.2447f, 0.1604f, -0.9562f};                  // pixel (440, 20)'s ray, upwards
float t = (10.f - kEye.y) / d.y;                          // 39.900: where it reaches height 10
glm::vec3 p = kEye + d * t;                               // (9.764, 10, -39.153)
float thick = Thickness(p.x, p.z);                        // 0.767: above kCover, so the any hit keeps it
glm::vec3 cloud{0.80f, 0.82f, 0.87f};                     // kCloudColour, for hit kind 1: stored 231, 234, 240
VkDeviceSize cloudRecord = 64u + 1u * 32u;                // 96: geometry 1's hit record, one stride after the ground's
```

The record: a hit on geometry k of the bottom level takes the hit record at the instance's offset plus k times the
trace's record stride, plus the trace's record offset. With both offsets 0 and the stride 1, geometry 1 takes record 1
(the figure). The groups are added, and their handles copied, in that order.

@figure records

**The contract.** `cloud.rint` reports `t` with kind 1, its `normal` (0, ∓1, 0) facing the ray, written though
nothing reads it. `cloud.rahit` ignores the candidate where `Thickness` of the point's x and z is below `kCover`.
`surface.rchit` writes `kCloudColour` for kind 1 and returns. `"scene"` builds the bottom level of two geometries, the
ground's (opaque) then the cloud's (no flags), and logs `120 tiles, the highest box top 4.03045, and the cloud layer: a
bottom level of 10680 bytes`. The pipeline gains a fourth group, the cloud's procedural hit group of `cloud.rint`,
`surface.rchit` and `cloud.rahit`. The table, two hit records, logs `the binding table: 128 bytes, 1 miss records at
32, 2 hit records at 64` (`renders/steplogs.out`).

@byhand
Q: Pixel (300, 15)'s ray, (−0.0407, 0.1749, −0.9837), crosses the plane at (−1.489, 10, −36.996), where the thickness is −0.245. What does the pixel show?
A: The any hit ignores the candidate, nothing else is in the way, and the ray ends in the sky's miss shader. The pixel is rgb(146, 175, 221), Step 17's sky, what "The sky through a gap in the clouds" expects.
Q: The cloud's geometry opaque, as the ground's?
A: No candidate on the clouds reaches the any hit. So the layer is one sheet, the gap rgb(231, 234, 240), and the whole ground lies in its shadow once Step 20 is written, 3 of 8 (run b11, the picture in Step 6).
Q: The cloud's group without its any hit? `terminateRayEXT` in place of `ignoreIntersectionEXT`?
A: The same sheet, 3 of 8, both times (runs b16 and b14): `terminateRayEXT` keeps the candidate and ends the ray.
Q: Ignored where the cloud is thick, not thin?
A: The clouds and the gaps change places, 0 of 8 (run b15).
Q: The cloud reporting kind 0, the ground's?
A: The closest hit takes it for ground, snow, lit and hazed: rgb(147, 159, 174) for rgb(231, 234, 240), 7 of 8 (run b07).
Q: The two groups' handles the other way round in the table?
A: The ground's boxes run the cloud's intersection shader and the cloud's box the ground's: no ground and no cloud where the checks read them, 1 of 8 (run b08).

**Also required.** The hit region two records long, so geometry 1's record is inside it (`kHitRecords` 2): the
region's size says how far the trace may read. Checked only by reading.

**Write** `cloud.rint` and `cloud.rahit` (the README's declarations, `kCloudHeight`, `kCover` and `Thickness()`),
`surface.rchit`'s kinds and `kCloudColour`. In `Terrain.cpp`, write `kCloudBox`, its buffer (the build's usages,
local), the second geometry, the group (`kCloudGroup` 3, `kGroups` 4, `kHitRecords` 2), its handle in the table, and
the log line.

@details Need a reminder? std::array
`std::array<T, 2>` holds two `T`s one after another, its size fixed in its type. A `std::span` [[views]] it as it is:
`std::span(geometries)` is a span of two.
@end

@nudge
In the any hit, which distance is `gl_HitTEXT`?

@nudge
Geometry 1's hit record is which record of the hit region, with the trace's stride 1?

@mine

@seen The clouds appear, and the sky through their gaps: "A cloud" passes, 6 of 8. The ground is still in the sun everywhere: the two checks in the clouds' shadows wait for Step 20.

## Step 20 · Shadows through the gaps {think sim=20}

The ground asks whether the sun is seen, with Lesson 120's shadow ray ([Lesson 120](lesson:120#step-13), Step 13). It
only asks whether anything is in the way, ends at its first hit and has no closest hit. Its payload
`sunSeen` is set to 0 before it, and only its own miss shader, at miss index 1, the second record of the miss region,
sets it to 1. The shadow rays of Lessons 120 and 121 were opaque. This one is not, so the cloud's any hit runs for it
as for the camera's ray, and ignores the same thin places: the clouds' shadows have the clouds' shapes. The hills
block it as they are, opaque. The lake at pixel (560, 220), the pixel "Under a cloud: its shadow" reads, 20.82 away:

```
glm::vec3 point{9.783f, -1.2f, -18.740f};                  // a lake, at kWater
glm::vec3 from = point + glm::vec3(0.f, 1.f, 0.f) * 0.05f;  // (9.783, -1.150, -18.740): lifted kLift along the normal
float s = (10.f - from.y) / kSunDirection.y;                // 25.721: where the shadow ray reaches height 10
glm::vec3 at = from + kSunDirection * s;                    // (-12.779, 10, -24.049)
float thick = Thickness(at.x, at.z);                        // 0.692: above kCover, a cloud (Lesson 121, Step 11)
glm::vec3 lit = kLake * kSkyLight;                          // sunSeen 0: the sky's light only
glm::vec3 colour = glm::mix(lit, kHaze, 1.f - std::exp(-0.008f * 20.82f));  // stored 91, 104, 121
VkDeviceSize hitAt = RayTracing::AlignUp(32u + 2u * 32u, 32u);          // 96: two miss records from 32
```

With `sunSeen` 1 the same lake is stored 98, 120, 140, as Steps 18 and 19 drew it.

**The contract.** `shadow.rmiss`, new, sets its incoming payload `sunSeen`, a `float` at location 1, to 1.
`surface.rchit`, for the ground only, sets its outgoing `sunSeen` to 0, traces one shadow ray from the point lifted
`kLift`, 0.05, along the normal, towards `kSunDirection`, and multiplies the sun's light by `sunSeen`. `Terrain.cpp`
adds the stage and its general group after the sky's, a miss region of two records, binding 1 for the closest-hit stage
too, and recursion depth 2, and logs `the binding table: 160 bytes, 2 miss records at 32, 2 hit records at 96`.

The shadow ray's trace: the scene; the flags `gl_RayFlagsTerminateOnFirstHitEXT` and
`gl_RayFlagsSkipClosestHitShaderEXT`, not opaque; cull mask 0xFF, record offset 0, record stride 1, miss index 1; from
the lifted point, 0.001 to 1000; payload location 1. The lift: the shadow ray's own march would find the ground it
starts on at once, or not, by a hair. The camera's ray is level 1, the shadow ray traced from its closest hit level 2.
The groups: 0 the camera, 1 the sky, 2 the shadow, 3 the ground, 4 the cloud; the shadow group's handle at `missAt`
plus one stride.

@byhand
Q: The shadow ray with `gl_RayFlagsOpaqueEXT` as well, as Lessons 120 and 121 had it?
A: The any hit never runs for the shadow rays, the clouds' sheet shadows the whole ground: "The ground in the sun" reads rgb(80, 103, 83) for rgb(108, 141, 94), 4 of 8 (run b13). The camera still sees the gaps: only the shadow ray's flag changed.
Q: The shadow ray sent to miss index 0, the sky's?
A: The sky's shader runs for it and writes a `vec3` where the ray carries one `float`. The ground in the sun comes out rgb(84, 108, 85), 4 of 8 (run b17). It is this GPU's answer to a payload of another type, as [Lesson 120](lesson:120#step-4), Step 4, measured.
Q: `sunSeen` not set to 0 before the trace? The shadow miss writing nothing?
A: Not set, `sunSeen` holds whatever it held, and the lake under the cloud comes out lit, rgb(98, 120, 140), 6 of 8 (run b18); an unset payload has no defined value. With the shadow miss writing nothing, the whole ground is in shadow, 4 of 8 (run b19).
Q: Without `gl_RayFlagsSkipClosestHitShaderEXT`?
A: The app crashes at stage 4, exit code −1073741819, 0xC0000005: an access violation (run b20). The run does not say why. Two things go wrong there by the code. The closest hit writes its `vec3` colour into a ray that carries one `float`. It also traces a shadow ray of its own, a third level in a pipeline told two. Which of them crashed it was not measured.
Q: The shadow ray from the point itself, not lifted?
A: Its own march finds the ground it starts on: "Sunlit ground, not shadowed by itself" reads rgb(92, 113, 99) for rgb(103, 129, 103), 7 of 8 (run b21).
Q: Binding 1 for the ray generation stage only?
A: Stage 4 stops: the layer 1.4.357 reports "shader [VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR] uses descriptor [Set 0, Binding 1, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`, run b23).
Q: Recursion depth 1?
A: Every check passes, not one pixel changes, and the layer says nothing (run b22, `renders/passing.out`), as Lesson 120 found (its run a16): this GPU traced deeper than the pipeline was told. Checked only by reading.

**Write** `shadow.rmiss`, the ground's shadow ray in `surface.rchit` (`scene` at set 0, binding 1, the outgoing
`sunSeen` at location 1, `kLift`). In `Terrain.cpp`, write the shadow's stage, group and record (`kShadowGroup` 2,
`kGroundGroup` 3, `kCloudGroup` 4, `kGroups` 5, `kMissRecords` 2), binding 1's stages, the depth and the log line.

@nudge
The closest hit has two payloads now. Which is its incoming one, and which the shadow ray's?

@nudge
Which flag would make the clouds' gaps disappear for the shadow ray?

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 122
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 122a window` and
`RunApps.bat 122b window`. Both finished apps ran so here, each capture checked against its spec, and each run printed
`validation errors: 0` (`renders/window.out`). The framework's messenger, as in Step 6, logs and counts what the layer
1.4.357 reports:

@terminal renders/window.out

On another GPU the handle size and the two alignments may be other numbers, and the binding table, laid out from the
device's own, [[moves]] with them. The mistakes this page measured as this GPU's answers to undefined behaviour
may give other pictures there. No run here could show either.

Then play. App A: `kRungs` and `kTwist` make a longer or tighter helix, and the boxes follow the beads by themselves.
App B: `kCover` decides how much of the layer is cloud. The higher it is, the more gaps, in the sky and in the shadows
alike, since the camera's rays and the shadow rays ask the same any hit.

@box At work
Procedural geometry is for shapes that triangles describe badly or wastefully: exact spheres for particles and
molecules, hair and curves, signed distance fields, height fields and voxels, where a box is the shape. The
intersection shader costs a shader call for every box a ray enters, where triangles cost none. So boxes are kept
tight, large shapes are cut into tiles, and the shader returns early when the ray passes by.
@end

# Where this shows up next

- [Lesson 123](lesson:123) is the shader binding table: what both apps lay out by hand here, written once in the
  engine, by the device's own rules.
