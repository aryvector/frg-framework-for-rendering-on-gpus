lesson: 126
title: Ray queries from a compute shader
emoji: 🌫️
kind: Shader
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 125, about ten minutes. A colleague's shadow test cuts the stripes in the wrong places. Before
you open a hint, say in which space `arrow.frag` decides where the shaft is cut.

@fixit 125a

# Before you start

@outcome
No rasterisation: a compute shader, one invocation a pixel, asks a ray query what the pixel sees, then sixteen short
ray queries how much of the hemisphere above that point is blocked. The result is **ambient occlusion**: a floor
darkened near an arrow lying just above it. Measured first, on the course's GPU: the shader as the reference app writes
it, with fewer and more rays, and with each of its choices changed one at a time. Then you write all of it: the app,
Lesson 115's with a floor, an arrow of two geometries and a bigger frame, and its shader, in two steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then three steps and a
run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two kinds of query in one invocation {background}

Lesson 115's compute shader asked one ray query a pixel and coloured by what it hit. The shader you write here (Steps 8
and 9) asks two kinds.

- **The camera query**: from (0, 0, 2) through the pixel, flagged only `gl_RayFlagsOpaqueEXT`, so the traversal runs
  to the end and commits the **closest** hit. From it the shader reads the distance along the ray,
  `rayQueryGetIntersectionTEXT`, and what was hit: the [[instance]]'s custom index, 0 the floor and 1 the arrow, and the
  geometry index, `rayQueryGetIntersectionGeometryIndexEXT`, 0 the arrow's head and 1 its shaft; each of them asked of
  the committed intersection, with `true` as the second argument (Lesson 125, Step 1). No hit: the sky.
- **Sixteen occlusion queries**, from the hit point, the eye plus the direction times that distance, in directions
  spread over the hemisphere above it, each only 0.3 long and ended at its first hit. The fraction that found nothing
  is how open the point is; the colour is the base colour times it.

What the shader shares with the app is fixed by the app's set (Step 7): the frame at set 0, binding 0, and the scene at
set 0, binding 1. That much is the contract, so it is given here and in the README; the names are yours, the set, the
bindings, the format and the types are not:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

@figure passes

The directions are **cosine-weighted**: more of them near the normal than near the floor, as light from an even sky
arrives. They are **stratified**, ray `i` of 16 in its own sixteenth of one coordinate and a van der Corput number in the
other, and **rotated** at each pixel by a hash of the pixel, so neighbouring pixels sample different directions.

@figure hemisphere

## Step 2 · Measured: the frame, and the number of rays {background}

The floor, a square 2.6 wide at z -0.6; Lesson 114's arrow, two geometries, scaled by 2 and [[moved]] to (0.3, 0.35, -0.5),
0.1 above it, and stored first in the top level (Step 5 says why); 128 by 128; and for comparison the same frame from
1,024 rays a pixel. The shader is the reference app's (`renders/measure126.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out`):

@terminal renders/make.out 1-10

@image 126-right.png,126-four.png Left: sixteen rays a pixel. Right: four.

The **mean** brightness, the measure `RunApps`' mean check uses, is 0.563 for 4, 16 and 64 rays alike: fewer rays add
grain, not darkness. The grain is the root mean square difference from 1,024 rays, over every pixel and channel, in
steps of 1/255: 5.1 at 4 rays, 1.9 at 16, 0.6 at 64.
Four times the rays cut it by more than the half that independent random rays would give, since the directions are
stratified.

A single pixel near the arrow is an estimate, and [[moves]] with the directions. The same shader with 56 different rotations, its own and 55 others (`renders/rotations.out`): the pixel (45, 54) came out 76, 86, 96 or 105, and 92 from 1,024 rays; everything else the checks read stayed inside its check.

@terminal renders/rotations.out 58-60

And over every rotation at once: the pixel's own ray traced with 16,384 rotations spread evenly over the unit square
(`renders/sweep.out`, measured the way the independent review measured it). Sixteen rays never left the check's 62 to
122; four rays did, for 2.8 per cent of rotations, which is why the count is a rule (Step 9).

@terminal renders/sweep.out 1-5

## Step 3 · Measured: rays that start on their own surface {background}

@terminal renders/make.out 11-13

@figure tmin

@image 126-tmin.png The occlusion rays with tmin 0: speckles over the floor and the arrow.

With a `tmin` of 0, an occlusion ray can count the [[surface]] it starts on as a hit: the hit point is the camera ray's
eye plus its direction times the distance, on the [[surface]] to within a rounding, and the triangle under it is at
distance 0. Open floor turned speckled, the arrow too, and the mean fell from 0.563 to 0.533, every speckle darker.
Nothing reported it.

## Step 4 · Measured: three more choices {background}

@terminal renders/make.out 14-28

@image 126-fixed.png,126-radius.png Left: the same four directions at every pixel. Right: a radius of 100.

Without the rotation, every pixel shot the same four directions, and the darkening came out as sharp copies of the
arrow, one a direction, instead of grain: the error from 1,024 rays rose from 5.1 to 6.4, and the mean barely [[moved]],
0.560. A radius of 100 let rays from far across the floor reach the arrow: 9,392 pixels of open floor instead of 10,089.

The camera's ray ended at its first hit gave the same frame here, with the arrow stored first and with the floor stored
first. That is not a rule: the specification says "Unless the ray was traced with the TerminateOnFirstHitKHR ray flag,
the implementation must track the closest confirmed hit", and with it, "once the first hit is confirmed, the ray trace
is terminated", whichever hit the traversal found first. A camera ray needs the closest.

## Step 5 · What the app does, and its mistakes {background}

Lesson 115's app, with: a bottom level for the arrow of two geometries, head and shaft, both opaque; one for the floor;
two [[instances]], the arrow stored first with custom index 1, then the floor with custom index 0; the storage image at
binding 0 and the top level at binding 1 for the compute stage; a 128 by 128 frame. The finished app changed one way at
a time, through `RunApps` with the reference engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 8 of 8 | |
| the occlusion rays' tmin 0 | stage 5, 4 of 8 | (80, 48) rgb(186, 41, 41); the mean 0.533; the far floor speckled |
| the same directions at every pixel | stage 5, 7 of 8 | below the shaft, 36 pixels one grey: spread 0.0000 |
| a radius of 100 | stage 5, 7 of 8 | the floor beyond the radius not one even grey: spread 0.0120 |
| no occlusion: the colour is the base | stage 5, 6 of 8 | (45, 54) rgb(153, 153, 153), open floor's; spread 0.0000 below the shaft |
| the arrow's custom index left 0 | stage 5, 6 of 8 | the arrow the floor's grey |
| the arrow's geometries in the other order | stage 5, 6 of 8 | the head yellow, the shaft red |
| the [[instance]]'s own index for its custom index | stage 5, 3 of 8 | the arrow grey, the floor red |
| the same, with the floor stored first | passes, 8 of 8 | |
| uniform directions with another hash for the rotation (a PCG hash) | stage 5, 7 of 8 | (45, 54) rgb(124, 124, 124) |
| the pipeline without the set layout | stage 4 | a crash, exit code 139, after `VUID-VkComputePipelineCreateInfo-layout-07988` |
| the acceleration structures not destroyed | stage 4 | `VUID-vkDestroyDevice-device-05137` |
| a shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| another hash for the rotation (a PCG hash), cosine-weighted | passes, 8 of 8 | |
| four rays a pixel | passes, 8 of 8, with the reference's hash | |
| the occlusion rays uniform over the hemisphere, the reference's hash | passes, 8 of 8 | |
| the occlusion rays without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 8 of 8 | |
| the camera's ray ended at its first hit | passes, 8 of 8 | |

Two rows show what the order is for: with the arrow stored first, its place in the top level is 0 and the floor's 1,
the other way from their custom indices, so a shader that reads the place shows it; stored floor first, it would pass.

Four mistakes can pass, and each for its own reason. Four rays a pixel passed with the reference's hash, but with
four rays the pixel near the arrow leaves its check for 2.8 per cent of rotations (Step 2): another hash may fail it,
which is why sixteen is a rule. Uniform directions instead of cosine-weighted ones made the floor beside the arrow
lighter, by 0.004 to 0.015 in brightness over 56 rotations each way (cosine-weighted 0.4341 to 0.4393, uniform 0.4437
to 0.4491, `renders/rotations.out`). A check between the two would sit about a third of one grey level from each side
over a large region, too thin to promise on every hash and GPU, so it is checked only by reading it; with the
reference's hash it passed, and with a PCG hash it failed at (45, 54), which uniform directions put at 124 for 6.0 per
cent of rotations (`renders/sweep.out`). An occlusion ray without its first-hit flag looks on for the nearest blocker,
but a blocker is a blocker: the flag saves work and cannot change the answer. And the camera's ray ended at its first
hit: this GPU happened to find the closest first (Step 4), and another GPU may not.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson126/main.cpp` (new) | Lesson 115's app: the floor, the arrow of two geometries, a 128 by 128 frame | 7 |
| `apps/lesson126/shader.comp` (new) | the camera's query, then the occlusion rays | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 126`
(Linux: `./RunApps.sh 126`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 115 app: a device that can run ray queries; the scene, which is the arrow's bottom
level of two geometries, the floor's bottom level and two [[instances]] in a top level; the 128 by 128 frame and its
read-back buffer; the set the shader reads; the compute pipeline from `shader.comp`, one invocation a pixel; and the
frame written to `--out`. Its result is that file and exit code 0; anything that fails is logged and ends the program
with another code. Until there is a shader, `RunApps` stops before it runs the app, so for now it only has to build.
`main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Lesson 115's app already builds acceleration structures and dispatches a compute shader that queries them; what
changes is the scene. The one new idea is a bottom level of two geometries: one build of a list of geometries, each
with its own count, and the place of each in that list is the geometry index a query reports (Step 1). That is how the
shader tells the head from the shaft, and the custom index how it tells the arrow from the floor. The arrow is stored
first, so that its place in the top level is not its custom index (Step 5).

@rules
== From Lesson 115
Lesson 115's app, renamed: the log category `Lesson126`, the program `lesson126`, the title "Ray queries from a compute shader"; a 128 by 128 frame; without the glass, the four [[instances]], their masks and turns, and the sizes it logs | the checks read a 128 by 128 picture of this scene, and nothing else.
the device, the five acceleration-structure functions, the properties and the build's barrier as Lesson 115's: three extensions, the ray query and acceleration structure features, device addresses; the barrier to the compute shader stage | the shader's queries read the structures in the compute stage (Lesson 115).
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0 (Lesson 56, Step 8), so a pool left at its default family passes here: checked only by reading it.
== The scene
the build takes a list of geometries and a list of counts, one build range for each geometry, as Lesson 125's | a geometry's place in that list is its geometry index (Step 1).
the arrow's bottom level: Lesson 114's seven vertices in one buffer, two geometries, the head (indices 0, 1, 2, one triangle) and then the shaft (3, 4, 5 and 5, 4, 6, two triangles), both opaque | the shader colours geometry 0 as the head. In the other order, the head came out yellow and the shaft red: 6 of 8 (`renders/variants.out`, lines 160 to 190).
the floor's bottom level: (-1.3, -1.3, -0.6), (1.3, -1.3, -0.6), (1.3, 1.3, -0.6) and (-1.3, 1.3, -0.6), the indices 0, 1, 2 and 0, 2, 3 | a square 2.6 wide at z -0.6, the floor the checks read.
two [[instances]] by `MakeInstance`, stored in this order: the arrow, custom index 1, scaled by 2 and [[moved]] to (0.3, 0.35, -0.5); then the floor, custom index 0, as it is; both with the default mask, 0xFF | the shader picks the floor's grey or the arrow's colours by the custom index: left 0, the arrow came out the floor's grey, 6 of 8 (lines 129 to 159). The arrow lies at z 0 in its own space, so at -0.5 after the move: 0.1 above the floor, where its occlusion shows. Stored arrow first, its place in the top level is 0, not its custom index: a shader that reads the place fails, 3 of 8 (lines 191 to 255), where stored floor first it passed (lines 256 to 265).
== The frame, the set and the dispatch
the frame: 128 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the read-back buffer as Lesson 115's | the checks read a 128 by 128 picture; the shader's `rgba8` is this format (Step 1).
the set: binding 0 the storage image and binding 1 the top level, both for the compute stage | Step 1's contract: the shader reads both, from the compute stage.
the compute pipeline from `shader.comp` in the app's folder, its [[layout]] built with the set's [[layout]] (`AddDescriptorSetLayout`) | the app's folder is found from `argv[0]`, as Lesson 115's app finds it (Lesson 56, Step 8): `RunApps` runs the app from the course's folder. The shader names set 0, and "a descriptor slot in [[layout]] must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`). Measured: without it, the layer reports that VUID and the app crashes: stage 4 stops on "Your app exited with code 139" (lines 324 to 338).
the groups: `DispatchFor` of 128 by 128 by 1 for the group size the shader declares, read from its SPIR-V; every message of `ValidateDispatch` ends the program | one invocation a pixel: 16 by 16 groups of the shader's 8 by 8 (Step 8). Read from the shader, the count stays right if the shader's group size changes.
the commands: the frame from `UNDEFINED` to `GENERAL`; the pipeline and the set bound at the compute bind point; the dispatch; the frame to `TRANSFER_SRC_OPTIMAL`; the copy and the host-read barrier; then the frame to `--out`, and each acceleration structure destroyed at the end | Lesson 56, Steps 8 and 10: the layout each user of the image expects, and a transition that waits for the writes. The structures are raw Vulkan [[handles]] the app made: nothing else destroys them, and "All child objects created on device must have been destroyed prior to destroying device" (`VUID-vkDestroyDevice-device-05137`). Measured: without the loop, stage 4 stopped on that VUID (lines 386 to 395).

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet. The app first runs at Step 8.

@hint
Your Lesson 115 app's `build` lambda becomes one of a list of geometries: `geometryCount` and `pGeometries` from the
list, the counts to `vkGetAccelerationStructureBuildSizesKHR`, and one `VkAccelerationStructureBuildRangeInfoKHR` for
each geometry. `TriangleMeshDesc`, `ValidateTriangles` and `DescribeTriangles` (Lesson 114) describe each geometry;
`MakeInstance` and `AsInstanceDesc` (Lesson 114). `ReflectSpirv` (Lesson 17) of the code `LoadShaderCode` (Lesson 21)
loads gives the shader's group size, and `DispatchFor`, `ValidateDispatch` and `QueryComputeLimits` (Lesson 55) the
count. The trap: the head and the shaft share one vertex
buffer and have an index buffer each.

@pseudo
from your Lesson 115 app: rename to Lesson126 / "lesson126",
    Arguments("lesson126", "Ray queries from a compute shader"); W = H = 128
    take out the glass, the four instances, the turns, the sizes
pool, device, functions, properties: as Lesson 115
build(type, geometries, counts):
    geometryCount = the list's size; sizes for the counts
    storage buffer, scratch aligned up, create, build with one range
    per geometry {count, 0, 0, 0}; barrier to BUILD | COMPUTE_SHADER
    return its device address
geometry(vertex buffer, vertex count, indices): an index buffer,
    TriangleMeshDesc (stride 12), ValidateTriangles: each message Fail,
    return DescribeTriangles(mesh).geometry
arrow = build(BOTTOM, {geometry(av, 7, {0, 1, 2}),
                       geometry(av, 7, {3, 4, 5, 5, 4, 6})}, {1, 2})
floor = build(BOTTOM, {geometry(fv, 4, {0, 1, 2, 0, 2, 3})}, {2})
instances, in this order:
    arrow: customIndex 1, scale 2, translation (0.3, 0.35, -0.5)
    floor: customIndex 0, identity
top level = build(TOP, {instances}, {2})

frame 128 x 128 R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC; read-back buffer
set layout: 0 STORAGE_IMAGE, 1 ACCELERATION_STRUCTURE, both COMPUTE
set written: WriteImage(0, view, null, GENERAL, STORAGE_IMAGE),
             WriteAccelerationStructure(1, the top level)
code = LoadShaderCode(folder / "shader.comp", Compute); ReflectSpirv
pipeline = ComputePipelineBuilder: SetShader(code),
           AddDescriptorSetLayout(layout), Build
groups = DispatchFor({W, H, 1}, the reflected local size);
    each ValidateDispatch message: Fail
ImmediateSubmit: UNDEFINED -> GENERAL, Bind, bind the set (COMPUTE),
    dispatch, GENERAL -> TRANSFER_SRC_OPTIMAL, copy,
    RecordHostReadBarrier(COPY, TRANSFER_WRITE); fails: "Tracing failed"
Invalidate; WritePng to --out; destroy each structure; return 0

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · The camera's query {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader in which each invocation stands for one pixel. It sends a ray
from a camera at (0, 0, 2), looking along -z with a field of [[view]] 60 degrees across, through its pixel's centre;
asks a ray query for the closest thing the ray hits; and colours the pixel by what it is: the sky's colour if nothing,
otherwise the floor's grey or the arrow's red head or yellow shaft. It also finds the hit point, where Step 9's
occlusion rays will start. For now the colour is the base colour itself; Step 9 darkens it. Its declarations are
Step 1's contract.

@idea
The camera is Lesson 120's, in a compute shader: from the invocation's place in the grid, a point from -1 to 1 across
the frame, then a direction through it. A ray query is a variable and a loop (Lesson 115): initialised with the ray,
proceeded until the traversal is done, then asked what it committed. Flagged opaque and nothing else, it looks at
every hit and keeps the nearest, which is what a camera must see (Step 4). What it hit is two numbers: the custom index
says which [[instance]], the geometry index which part of it, and only the first says floor or arrow, since the floor's
one geometry is geometry 0 as well.

@figure passes

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required | as Lesson 115's shader: below 460 the compiler does not know `rayQueryEXT`. Measured: at `#version 450`, stage 3 stopped on "'rayQueryEXT' : undeclared identifier" (`renders/variants.out`, lines 339 to 350).
the file is `shader.comp`, beside `main.cpp` | stage 3 checks the methods of `shader.comp` (the spec says `methods compute`), and the app loads it by that name (Step 7).
the group: 8 by 8 | 64 invocations, inside every device's minimums (Lesson 55, Step 5); the app counts 16 by 16 groups of it (Step 7).
the declarations of Step 1 | Step 7's set has the frame at binding 0 and the scene at binding 1, read by the compute stage.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns before anything else | 128 is a multiple of 8, so no invocation is outside here: checked only by reading it, as in Lesson 56.
== The camera's ray
the point: (pixel + 0.5) / the image's size, times 2, less 1, in floats | the pixel's centre, from -1 to 1 (Lesson 120, Step 3: through the corner, the picture [[moved]] half a pixel).
the origin (0, 0, 2); the direction (p.x times k, -p.y times k, -1), normalised, with k = tan 30 degrees = 0.57735027 | the camera the checks expect: a 60-degree field of [[view]], and -p.y because the image's rows run down while the world's y runs up (Lesson 120, Step 3).
the query: `gl_RayFlagsOpaqueEXT` and no other flag, cull mask 0xFF, tmin 0.001, tmax 100.0 | the closest hit (Step 4). Here the first-hit flag passed, 8 of 8 (lines 119 to 128), because this GPU found the closest first: on another GPU the floor under the arrow may come first. Mask 0xFF: both [[instances]] have the default mask, 0xFF. The scene is 2.6 away, so 100 is past everything.
`rayQueryProceedEXT` called until it returns false | stage 3's check "It lets each traversal run to the end" looks for `OpRayQueryProceedKHR`. Everything is opaque, so one call finishes it, but the loop stays right for geometry that is not (Lesson 125).
== What it hit
no committed triangle: the sky, (0.39, 0.47, 0.67), alpha 1, and nothing more | the check at (2, 2) expects rgb(99, 120, 171). A pixel of sky has no [[surface]] to occlude.
otherwise the distance, the custom index and the geometry index of the committed intersection | stage 3's check "It reads the camera ray's hit distance" looks for `OpRayQueryGetIntersectionTKHR`. The values of a committed hit are read only once there is one: Lesson 130 measures what reading them without one does.
the base colour: custom index 0, the floor, (0.6, 0.6, 0.6); otherwise geometry 0, the head, (0.9, 0.2, 0.2), and geometry 1, the shaft, (0.9, 0.8, 0.2) | the checks expect rgb(230, 51, 51) at (80, 48), rgb(230, 204, 51) at (40, 48) and rgb(153, 153, 153) at (64, 19). The custom index first: the floor's only geometry is geometry 0 as well.
the hit point: the eye plus the direction times the distance | the distance is measured along the direction, in its lengths: the point is on the [[surface]], to within a rounding (Step 3).
for now, the pixel is the base colour, alpha 1 | a stand-in until Step 9: open floor is already right, since nothing darkens it.

@checks Two checks still fail: the one near the arrow, at (45, 54), and the rotation's, below the shaft, where open floor is one even grey. Nothing is occluded until Step 9.

@hint
`gl_GlobalInvocationID` is a `uvec3`, `imageSize` gives an `ivec2`. The query's calls are Lesson 115's and Lesson 125's:
`rayQueryInitializeEXT` with the scene, the flags, the cull mask, the origin, tmin, the direction and tmax;
`rayQueryProceedEXT`; `rayQueryGetIntersectionTypeEXT` against `gl_RayQueryCommittedIntersectionTriangleEXT`; then
`rayQueryGetIntersectionTEXT`, `rayQueryGetIntersectionInstanceCustomIndexEXT` and
`rayQueryGetIntersectionGeometryIndexEXT`, each with `true` for the committed intersection. The trap: return after the
sky's `imageStore`, so the rest never reads a hit that is not there.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the two declarations of Step 1

main:
    px = the global invocation id's x and y; size = imageSize(frame)
    if px is outside size: return
    p = (vec2(px) + 0.5) / vec2(size) * 2.0 - 1.0
    eye = (0, 0, 2)
    dir = normalize((p.x * 0.57735027, -p.y * 0.57735027, -1.0))
    q: rayQueryInitialize(scene, Opaque, 0xFF, eye, 0.001, dir, 100.0)
    while Proceed(q): nothing
    if the committed type is not a triangle:
        imageStore(frame, px, (0.39, 0.47, 0.67, 1.0)); return
    t = the committed distance; object = its custom index
    geometry = its geometry index
    base = (0.6, 0.6, 0.6) if object is 0,
           else (0.9, 0.2, 0.2) if geometry is 0, else (0.9, 0.8, 0.2)
    hit = eye + dir * t
    imageStore(frame, px, (base, 1.0))          (until Step 9)

@mine

@seen Stage 3 passes: the shader starts its queries, proceeds and reads the hit's distance. The app runs, and six of
the eight picture checks pass. Two fail, since nothing is occluded yet: at (45, 54), next to the arrow, the floor is
still open floor's rgb(153, 153, 153), and below the shaft the rotation's region is one even grey, spread 0.0000.

## Step 9 · The occlusion rays {think}

@job
`shader.comp` again: the stand-in colour of Step 8 becomes the base colour times how open the hit point is. Sixteen
short ray queries leave the hit point in directions spread over the hemisphere above it; the fraction that meet
nothing within 0.3 is the openness, from 0, every ray blocked, to 1, none. This is the step that teaches the technique,
and the check at (45, 54) is the one that fails without it: measured, with no occlusion that pixel is open floor's 153
(`renders/variants.out`, lines 266 to 303).

@idea
Each pixel asks the same question sixteen times in sixteen directions, and the answer is a count. Which directions is
the thinking. Cosine-weighted, so more of them near the normal, where light from an even sky counts most; stratified,
one ray in each sixteenth of one coordinate, so they cannot bunch up; and rotated by a hash of the pixel, so the next
pixel asks sixteen other directions and the error is grain instead of copies (Step 4). The figure follows one ray from
a point of the unit square to a direction: a column for its number, its number's bits reversed for the other
coordinate, the pixel's rotation added, then the square's point mapped onto the disc and lifted onto the hemisphere.
An occlusion ray asks only whether anything is there, so any hit ends it.

@figure directions

@rules
== The directions
sixteen rays; more are fine | the grain at 16 is 1.9 steps of 1/255 from 1,024 rays (Step 2). The check near the arrow reads the count: over 16,384 rotations, sixteen rays and sixty-four stayed inside it, while four rays left it for 2.8 per cent of rotations (`renders/sweep.out`). With the reference's own hash four rays happened to pass (lines 109 to 118).
the pixel's rotation: two numbers from 0 to 1, each an integer hash of the pixel's x and y, the same for all sixteen rays of the pixel | neighbouring pixels then sample other directions. The hash is yours: with 56 different rotations every value a check reads stayed inside its check (`renders/rotations.out`), and a PCG hash passed all eight (lines 351 to 360). Without a rotation the darkening came out as copies of the arrow (Step 4), and below the shaft, at the edge of its shadow, 36 pixels counted the same blocked rays: the check "Each pixel turns its directions by its own rotation" read a spread of 0.0000 and failed, 7 of 8 (lines 64 to 86). With a rotation that spread was 0.0240 or more over the 56 rotations, and 0.0213 from 1,024 rays (`renders/rotations.out`, line 63), so more rays pass too.
ray i's point of the unit square: x = (i + 0.5) / 16, y = i's 32 bits reversed, read as a fraction (the van der Corput sequence); each plus the rotation, wrapped to 0 to 1 | one ray in each sixteenth of x, and the y values spread over 0 to 1 as well: stratified, which cut the grain by more than independent random rays would (Step 2).
the direction from that point (u.x, u.y): r = the square root of u.x, the angle = u.y times a whole turn, 2 pi; the direction (r cos angle, r sin angle, the square root of 1 - u.x) | cosine-weighted about the normal +z: a uniform point of the disc lifted onto the hemisphere. Its length is 1, since r squared plus z squared is u.x + 1 - u.x. Uniform over the hemisphere instead passed with the reference's hash (lines 304 to 313) and failed with a PCG hash, (45, 54) rgb(124, 124, 124), 7 of 8 (lines 361 to 385): near the arrow it is lighter, by 0.004 to 0.015 over 56 rotations, which no check holds on every hash, so it is checked only by reading it (Step 5). Every [[surface]] here faces +z, so +z is the normal everywhere: checked only by reading it.
== Each occlusion ray
from the hit point, tmin 0.001 | Step 3: with tmin 0 a ray counted the [[surface]] it starts on, and 4 of 8 passed (lines 11 to 63).
tmax 0.3, the radius | occlusion is of what is near. With 100, rays from far across the floor reached the arrow, and the check "Floor beyond the radius is one even grey" failed: 7 of 8 (lines 87 to 108). Every point of that region is more than 0.3 from the arrow, so a ray of 0.3 reaches nothing from there, whichever directions.
flags `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF | any hit means blocked, so the first ends the ray: "once the first hit is confirmed, the ray trace is terminated" (the specification, "Ray Closest Hit Determination"). Without it all eight passed (lines 314 to 323): the flag saves work and cannot change the count.
a ray is open when its query commits nothing | `gl_RayQueryCommittedIntersectionNoneEXT`: nothing within 0.3.
== The colour
the pixel: the base colour times open / 16, alpha 1 | open floor stays 153 (the check at (64, 19)); near the arrow, (45, 54) came out 76 to 115 over 16,384 rotations (`renders/sweep.out`) and 92 from 1,024 rays, and its check accepts 62 to 122. The mean stays 0.563, inside the check's 0.555 to 0.572.

@checks

@hint
GLSL's `bitfieldReverse` reverses a `uint`'s bits, and 2.3283064365386963e-10 is 1 / 2^32, which turns 32 bits into a
fraction from 0 to 1; `fract` wraps. For the hash, any integer mix of xor-shifts and multiplies does: the reference
app's is the "lowbias32" mix, three xor-shifts and two multiplies, of a different sum of multiples of the pixel's x and y for each of the two numbers. `6.2831853` is 2 pi. The trap: the loop's own query is a new `rayQueryEXT` variable each time round,
started from the hit point, not the eye.

@pseudo
kSamples = 16, kTmin = 0.001, kRadius = 0.3
Hash(x): three xor-shifts and two multiplies (lowbias32)
Radical(i) = float(bitfieldReverse(i)) * 2.3283064365386963e-10

in main, in place of Step 8's last imageStore:
    rotate = (Hash(a sum of px.x and px.y), Hash(another sum))
             * 2.3283064365386963e-10
    open = 0
    for i in 0 .. kSamples - 1:
        u = fract(((i + 0.5) / kSamples, Radical(i)) + rotate)
        r = sqrt(u.x); phi = 6.2831853 * u.y
        d = (r * cos(phi), r * sin(phi), sqrt(1.0 - u.x))
        a: rayQueryInitialize(scene, Opaque | TerminateOnFirstHit, 0xFF,
                              hit, kTmin, d, kRadius)
        while Proceed(a): nothing
        if the committed type is none: open += 1
    ao = float(open) / float(kSamples)
    imageStore(frame, px, (base * ao, 1.0))

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 126           # Linux: ./RunApps.sh 126
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 8 of 8 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's changes (the arrow stored first, the radius's and the rotation's checks, the check near the arrow centred on 92, and the shader [[moved]] out of the folder for you to write), so it has not been repeated on Windows.

@box At work
Ray-traced ambient occlusion in a real renderer usually starts from the rasterised depth buffer rather than a camera ray, uses
one to four rays a pixel, and hands the grain to a denoiser that averages across neighbours and frames. The choices
measured here are the same there: a tmin or an offset so a [[surface]] does not shade itself, a short radius, directions
rotated a pixel, and the closest hit wherever what a pixel sees is asked.
@end

# Where this shows up next

- [Lesson 127](lesson:127) is when inline beats a pipeline.
