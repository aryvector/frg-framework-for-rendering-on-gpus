lesson: 126
title: Ray queries from a compute shader
emoji: 🌫️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 125, about ten minutes. A colleague's shadow test cuts the stripes in the wrong places. Before
you open a hint, say in which space `arrow.frag` decides where the shaft is cut.

@fixit 125a

# Before you start

@outcome
Two apps of yours on your framework, each made by compute shaders that ask ray queries, and `RunApps` checks both. App
A is nine stones on a floor under an even sky. Each pixel asks one query what it sees, and sixteen short ones how much
of the sky above that point is open: **ambient occlusion**. App B is a map of hills with a lamp hung among them: each
texel asks whether the lamp is in sight, and the lit texels are counted a subgroup at a time. Measured first, with a
program in plain Vulkan: one occlusion shader with each of its choices changed one at a time.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two kinds of query in one invocation {background}

Lesson 115's apps asked one ray query a pixel, or two, and coloured by what they hit. Ambient occlusion asks many, of
two kinds, all from one invocation of a compute shader. Steps 2 to 4 measure them with a program in plain Vulkan and a
small scene: a floor, and Lesson 114's arrow just above it. Lesson 131 comes back to ambient occlusion with one ray a
pixel and a filter that averages neighbours.

@figure passes

- **The camera query**: from the eye through the pixel, flagged only `gl_RayFlagsOpaqueEXT`, so the traversal runs to
  the end and commits the **closest** hit. From it the shader reads the distance along the ray and what was hit: the
  [[instance]]'s custom index (in Steps 2 to 4, 0 the floor and 1 the arrow). No hit: the sky.
- **Sixteen occlusion queries**, from the hit point, the eye plus the direction times that distance, in directions
  spread over the hemisphere above it. Each is only a short distance long, the **radius** (0.3 in Steps 2 to 4), and
  ends at its first hit. The fraction that found nothing is how open the point is; the colour is the base colour times
  it.

@figure hemisphere

The directions are **cosine-weighted**: more of them near the normal than near the floor, as light from an even sky
arrives. A quarter lie within 30 degrees of the normal, against 13 per cent for an even spread (arithmetic). They are
**stratified**: ray `i` of 16 lies in its own sixteenth of one coordinate, ray 8 between 8/16 and 9/16, and in the
other at a van der Corput number (Step 13). And they are **rotated** at each pixel by a hash of the pixel, so
neighbouring pixels sample different directions.

## Step 2 · Measured: the frame, and the number of rays {background}

The floor is a square 2.6 wide at z -0.6. Lesson 114's arrow, two geometries, is scaled by 2 and [[moved]] to
(0.3, 0.35, -0.5), 0.1 above it. The arrow is stored first in the top level, so its place there, 0, is not its
custom index, 1. The frame is 128 by 128; for comparison, the same frame from 1,024 rays a pixel. The shader holds
Step 13's loop, so it and its program are not in your copy; what the program printed is in `renders/make.out`. It ran
with the validation layer 1.4.357 on lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the course's software GPU.
`layer: nothing` under a case means the layer reported no error to this program's messenger, which listens to errors
only. `open floor` counts the pixels that are exactly the grey of floor with every ray open, (153, 153, 153):

@terminal renders/make.out 1-10

@image 126-right.png,126-four.png Left: sixteen rays a pixel. Right: four.

The **mean** brightness, (r + g + b) / 3 over every pixel, the measure of `RunApps`' mean check, is 0.563 for 4, 16 and
64 rays alike: fewer rays add only grain. The grain is the root mean square difference from 1,024 rays, over every
pixel and channel, in steps of 1/255: 5.1 at 4 rays, 1.9 at 16, 0.6 at 64. Four times the rays cut it by more than the
half that independent random rays would give, as stratified directions should; no case here measures unstratified ones.

A single pixel near the arrow is an estimate, and [[moves]] with the directions. Over 56 rotations, its own and 55
others (`renders/rotations.out`), the pixel (45, 54) came out 76, 86, 96 or 105 of 255, against 92 from 1,024 rays. On
the floor red, green and blue are equal. The head, the shaft, the open floor and the sky never changed. The middle line
below is the spread, the standard deviation of brightness, of a square of floor away from the arrow, (72, 72) to
(88, 88). At the radius 0.3, 0.0000 in every rotation; at a radius of 100 never 0, with 13 to 32 of its 256 pixels
darker than open floor's 153 (Step 4).

@terminal renders/rotations.out 58-60

Sixteen is a count a single pixel can be trusted with (the box below); App A takes sixteen a frame and averages four
frames.

@details Deeper: every rotation at once
The pixel's own ray traced with 16,384 rotations spread evenly over the unit square (`renders/sweep.out`). With sixteen
rays it never came out more than 30 levels from the 92 of 1,024 rays, that is outside 62 to 122; with four rays it did,
for 2.8 per cent of rotations.

@terminal renders/sweep.out 1-5
@end

## Step 3 · Measured: rays that start on their own surface {background}

@terminal renders/make.out 11-13

@figure tmin

@image 126-tmin.png The occlusion rays with tmin 0: speckles over the floor and the arrow.

With a least distance, `tmin`, of 0, an occlusion ray can count the [[surface]] it starts on as a hit. The hit point is
the camera ray's eye plus its direction times the distance, on the [[surface]] to within a rounding. The triangle under
it is at distance 0. Open floor turned speckled, the arrow too, and the mean fell from 0.563 to {os|0.533|0.464 (the figure has the Windows recording's 0.533)}. The layer
reported nothing (case 4): a ray that finds the [[surface]] it starts on is legal.

## Step 4 · Measured: three more choices {background}

@terminal renders/make.out 14-28

@image 126-fixed.png,126-radius.png Left: the same four directions at every pixel. Right: a radius of 100.

Without the rotation, every pixel shot the same four directions. The darkening came out as sharp copies of the arrow,
one a direction, instead of grain. The error from 1,024 rays rose from 5.1 to 6.4, and the mean barely [[moved]],
0.560. A radius of 100 let rays from far across the floor reach the arrow: 9,392 pixels of open floor instead of 10,089.

The camera's ray ended at its first hit gave the same frame here, with the arrow stored first and with the floor stored
first; the two runs agree by chance. A camera ray needs the closest hit: App A shows the floor through a stone
without it (run a12, Step 11).

@details Deeper: what the specification promises
The specification (Vulkan-Docs 1.4.357, the section "Ray Closest Hit Determination") says: "Unless the ray was traced
with the TerminateOnFirstHitKHR ray flag, the implementation must track the closest confirmed hit until all geometries
have been tested and either confirmed or dropped." And with the flag: "once the first hit is confirmed, the ray trace
is terminated", whichever hit the traversal happened to confirm first.
@end

## Step 5 · Two apps: pebbles, and a lamp over hills {background}

Both apps build their acceleration structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`: building is
Lessons 114 to 118's subject, and asking is this one's.

**App A, pebbles in an even sky.** Nine round stones on a floor 24 across, one of them held 0.1 above it, in one top
level of ten [[instances]] (Step 9). `ao.comp` does what Step 1 described, with three changes. A stone is round, so
the hemisphere is about each point's own normal. The radius is 0.5, for stones of 0.13 to 0.6. And the answer is a
count, 0 to 16, in one of four [[layers]], one a frame (Step 10). The picture is their mean: after four frames, 64
rays a pixel at the cost of 16 a frame. A reduction (Step 14) adds every count into one number, and the picture is
drawn as clay, with a bar along the bottom as long as the picture's mean openness.

**App B, a lamp over hills.** A map, seen from straight above, of five hills, and a lamp hung among them at a height of
0.75. The terrain is one mesh in one bottom level. One invocation a texel of the map: three ray queries straight down
find the ground and its slope; one more, from the ground towards the lamp, says whether a hill is in the way. The lit
texels are counted a subgroup at a time (Step 18), and a bar over the map's first rows shows their share.

@image 126-reference-a.png,126-reference-b.png The two finished apps, as `RunApps` captures them: App A, 400 by 250 after four frames, and App B, 420 by 252.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`. What each run printed is
in `renders/appvariants.out`, without the Why and Hint paragraphs under a failed check. The file also has the app's log lines
with an error, a warning or the layer's words. Each run's messenger is FRG's own, which logs what the layer
reports and lets the call go on. A run named a.. changes App A, b.. App B. A mistake shows in one of three ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for, or does not compile.
- **Stage 4** stops: the layer reported something and the run fails at its end on the count of errors; or `Setup`
  refused to go on.
- **Stage 5** fails some of the checks of the picture (9 for App A, 8 for App B), and names them.

One run, a36, with no barrier between the clear of App A's total and the reduction that adds into it:

@terminal renders/appvariants.out 796-820

Every check of both apps fails for at least one mistake aimed at it; eight mistakes pass every check. The By-hand
answers name the runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (126), or an older one the apps use (48 and 58 in App A,
62 and 56 in App B). The Step column is the step that writes the code.

| Run | Lesson | Step | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|---|
| a01 | 126 | 13 | the occlusion rays' tmin 0 | stage 5, 2 of 9 | the open floor speckled and darker: rays find the [[surface]] they leave |
| a02 | 126 | 13 | a radius of 100 | stage 5, 4 of 9 | the band beyond every stone's radius not one even colour |
| a03 | 126 | 13 | the same directions at every pixel, every frame | stage 5, 8 of 9 | neighbouring pixels count the same rays: spread 0.0000 where grain is expected |
| a04 | 126 | 13 | the rotation by the pixel only: the same directions every frame | stage 5, 8 of 9 | four [[layers]] alike: the grain of 16 rays |
| a05 | 126 | 13 | no occlusion rays: every ray counted open | stage 5, 6 of 9 | every ray open: a flat picture |
| a06 | 126 | 13 | the occlusion rays started from the eye, not the hit point | stage 5, 6 of 9 | nothing near the eye: every ray open, a flat picture |
| a07 | 126 | 13 | the occlusion queries never walked: no `rayQueryProceedEXT` | stage 5, 6 of 9 | every occlusion query commits nothing: a flat picture |
| a08 | 126 | 11 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
| a09 | 126 | 11 | a stone's normal taken as the floor's, up | stage 5, 6 of 9 | the stones' faces dark: half of each hemisphere inside the stone |
| a10 | 126 | 11 | a stone's normal pointing in, towards its centre | stage 5, 7 of 9 | the stones' faces dark |
| a11 | 126 | 11 | the floor told from a stone by the instance [[id]] | stage 3 | "The floor is told from a stone by the custom index" |
| a12 | 126 | 11 | the camera's ray ended at its first hit | stage 5, 8 of 9 | the floating stone's underside shows the floor behind it |
| a13 | 126 | 13 | the directions uniform over the hemisphere, not cosine-weighted | stage 5, 8 of 9 | the gap under the floating stone lighter: more rays leave sideways |
| a14 | 126 | 13 | four rays a pixel | stage 5, 8 of 9 | the grain of 16 rays over four frames |
| a15 | 126 | 13 | each ray's second number a hash, not the van der Corput sequence | passes, 9 of 9 | more grain, inside the check: spread 0.0371 where the app as written has 0.0252 and the check allows 0.0385 |
| a16 | 126 | 13 | the occlusion rays without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 9 of 9 | none |
| a17 | 126 | 11 | the camera's committed intersection read without the test for a hit | passes, 9 of 9 | none: the floor fills the [[view]] |
| a18 | 126 | 11 | the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| a19 | 126 | 8 | the device without `rayQuery` | stage 4 | a validation error at the shader's module |
| a20 | 48 | 10 | every layer's view of layer 0 | stage 5, 2 of 9 | [[layers]] 1 to 3 never written: wrong everywhere |
| a21 | 48 | 12 | the image's own view, all four [[layers]], bound for writing | stage 4 | a validation error at each frame's dispatch of `ao.comp`: a 2D array view for a 2D image |
| a22 | 48 | 10 | the [[layers]]' views of type `VK_IMAGE_VIEW_TYPE_2D_ARRAY` | stage 4 | a validation error at each frame's dispatch of `ao.comp`: a 2D array view for a 2D image |
| a23 | 48 | 10 | the image made with one layer | stage 4, exit code 1 | `ImageView::Create` refuses the view of layer 1; `Setup` fails |
| a24 | 48 | 12 | the clay picture reads layer 0 only | stage 5, 8 of 9 | the grain of one [[layer]] |
| a25 | 48 | 10 | the image made `R32_SFLOAT`, not `R32_UINT` | stage 4 | two validation errors a frame, one for binding 0 and one for binding 2 |
| a26 | 48 | 10 | the [[buffer]] never [[moved]] to `GENERAL` | stage 4 | a validation error at the first submit: the [[buffer]] is not in `GENERAL` |
| a27 | 58 | 14 | no `barrier()` at the end of each step of the tree | stage 5, 8 of 9 | the bar filled only through x = 71 |
| a28 | 58 | 14 | no `barrier()` between writing the values and the tree | passes, 9 of 9 | none |
| a29 | 58 | 14 | an invocation past the edge returns before the [[barriers]] | stage 5, 8 of 9 | the bar filled only through x = 358 |
| a30 | 58 | 14 | an invocation past the edge brings every ray open, not 0 | stage 5, 8 of 9 | the bar filled through x = 383, too long |
| a31 | 58 | 14 | the strides from 64, not 128 | stage 5, 8 of 9 | the bar filled only through x = 191 |
| a32 | 58 | 14 | the reduction's groups rounded down | stage 5, 8 of 9 | the bar filled only through x = 358: the last rows never added |
| a33 | 58 | 12 | the mean divided by the invocations dispatched, not the pixels | stage 5, 8 of 9 | the bar filled only through x = 365 |
| a34 | 58 | 14 | the group's sum stored, not added with `atomicAdd` | stage 5, 8 of 9 | the bar filled through x = 0 alone: one group's sum |
| a35 | 58 | 14 | the total not cleared each frame | stage 5, 8 of 9 | the bar the whole width: four frames' sums |
| a36 | 58 | 14 | no barrier between the clear and the reduction | stage 4 | "READ_AFTER_WRITE hazard detected" at the reduction |
| a37 | 58 | 12 | no barrier between the trace and the reduction | stage 4 | "READ_AFTER_WRITE hazard detected" at the reduction |
| a38 | 58 | 14 | no barrier between the reduction and the picture | passes, 9 of 9 | none |
| b01 | 126 | 20 | the query towards the lamp never walked | stage 5, 6 of 8 | every texel lit: no shadows |
| b02 | 126 | 20 | the ray towards the lamp started where the downward ray did | stage 5, 6 of 8 | every texel lit: no shadows |
| b03 | 126 | 20 | the ray towards the lamp with tmin 0 | stage 5, {os|4|3} of 8 | lit ground shadowed in patches |
| b04 | 126 | 20 | the ray towards the lamp going on past it, to 100 | stage 5, 7 of 8 | two hillsides that face the lamp in shadow |
| b05 | 126 | 17 | the direction towards the lamp not normalised | stage 5, 4 of 8 | the shading wrong: the cosine times the distance |
| b06 | 126 | 17 | the normal's cross product the other way round: it points down | stage 5, 4 of 8 | every slope faces away from the lamp |
| b07 | 126 | 17 | the downward rays started at height 0.5, below the hilltops | stage 5, 6 of 8 | the hilltops black: no ground found |
| b08 | 126 | 19 | the lamp pushed as (x, z, height), not (x, height, z) | stage 5, 2 of 8 | the lamp drawn elsewhere, and every shadow [[moved]] |
| b09 | 126 | 20 | the ray towards the lamp without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 8 of 8 | none |
| b10 | 126 | 17 | the downward query's distance read without the test for a hit | passes, 8 of 8 | none: there is always ground |
| b11 | 126 | 17 | the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| b12 | 62 | 18 | every lane adds its subgroup's sum: no `subgroupElect` | stage 3 | "One lane of each subgroup adds its subgroup's count" |
| b13 | 62 | 18 | `subgroupAdd` called inside the `subgroupElect` branch | stage 5, 7 of 8 | the count about an eighth: the bar too short |
| b14 | 62 | 18 | `subgroupInclusiveAdd`, not `subgroupAdd` | stage 5, 7 of 8 | the count about an eighth: the bar too short |
| b15 | 62 | 18 | no subgroup operation: every lane adds its own 0 or 1 | stage 3 | "Each subgroup adds up its lit texels in one operation" |
| b16 | 62 | 18 | the subgroup's sum added with `+=`, not `atomicAdd` | stage 3 | "The counts are added to the total atomically" |
| b17 | 62 | 19 | the count not cleared each frame | stage 5, 7 of 8 | the count doubled by the second frame: the bar too long |
| b18 | 62 | 19 | no barrier between the clear and the count | stage 4 | "READ_AFTER_WRITE hazard detected" at the dispatch |
| b19 | 62 | 15 | the device's subgroup operations compared for equality with the two needed, not with `Contains` | stage 4, exit code 1 | the GPU refused: `Setup` fails |
| b20 | 56 | 19 | the group counts rounded down | stage 5, 5 of 8 | the last columns and rows never written; the count short |
| b21 | 56 | 17 | no test of the map's size in the shader | stage 5, 7 of 8 | the same map; texels past the edge counted: the bar too long |
| b22 | 56 | 17 | the texel from `gl_LocalInvocationID` | stage 5, 1 of 8 | every group writes the same 8 by 8 texels |
| b23 | 56 | 19 | the groups worked out for 16 by 16 | stage 5, 2 of 8 | a quarter of the map written |
| b24 | 56 | 17 | the texel's world position from its corner, not its centre | passes, 8 of 8 | none |
| b25 | 126 | 17 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
@end

@details Deeper: four of the mistakes, as RunApps captured them
In App A, with the same sixteen directions at every pixel and every frame, the darkening comes out as sharp,
overlapping copies of each stone's shadow instead of grain (run a03). With the directions
spread evenly over the hemisphere instead of cosine-weighted, the gap under the floating stone is lighter, since more
rays leave sideways through it (run a13):

@image 126-a03-no-rotation.png,126-a13-uniform-hemisphere.png Left: App A with no rotation (run a03). Right: with directions uniform over the hemisphere (run a13).

In App B, with the ray towards the lamp going on past it, two hillsides that face each other across the lamp each put
the other in shadow. The shadow is 454 texels in two patches, near texel (128, 100) and near (290, 174) (run b04;
`renders/b04where.out`). And the group counts rounded down (run b20, Step 19):

@image 126-b04-shadow-past-lamp.png,126-b20-groups-rounded-down.png Left: App B with the ray towards the lamp going on to 100 (run b04): look near (128, 100), up and to the left of the lamp, and near (290, 174), down and to its right. Right: with the group counts rounded down (run b20): look at the right edge and the bottom edge.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, six files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/126a/Source/` (new) | `main.cpp`, `Pebbles.hpp`, `Pebbles.cpp`, `Shaders/ao.comp`, `Shaders/clay.comp`, `Shaders/average.comp` | 8 to 14 |
| `Apps/126b/Source/` (new) | `main.cpp`, `Beacon.hpp`, `Beacon.cpp`, `Shaders/visibility.comp`, `Shaders/bar.comp` | 15 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Both READMEs give their main shader's first lines, the bindings, push constants and
constants the checks read the picture by. App B's also gives the terrain's height, since the checks read the map to the
texel.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons:

- App A uses [Lesson 48](lesson:48) (an image of array [[layers]], and a view of each) and [Lesson 58](lesson:58) (a
  tree in shared memory, one atomic a group).
- App B uses [Lesson 62](lesson:62) (subgroups) and [Lesson 56](lesson:56) (a map whose sides are not multiples of the
  group).

`RunApps.bat 126` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 126a` runs only App A. Run `RunApps.bat 126a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {think sim=8}

App A's first form makes a device that can build acceleration structures and ask ray queries, and each frame clears
the target to the clay of open floor in the finished picture:

```
VkClearColorValue clay{{0.95f, 0.91f, 0.85f, 1.f}};   // clay where every ray gets out, each channel from 0 to 1
long red = std::lround(clay.float32[0] * 255.f);      // 242: the byte the capture holds; green 232, blue 217
```

**The contract.** `Setup` runs one step, `"device"`: a device whose queue family computes, with the three extensions
and the three features below. Each frame clears the whole target to that clay, leaves it in `FinalLayout()`, and
submits once.

The device is Lesson 115's ([Lesson 115](lesson:115#step-8), Step 8). There an **extension** was a set of calls and
types added to Vulkan, and a **feature** a switch inside one, off until the device is made with it on:

| Asked for | Kind | Why |
|---|---|---|
| `VK_KHR_acceleration_structure` | extension | the structures and their builds |
| `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_ray_query` | extension | any shader may ask a ray query |
| `rayQuery` of `VkPhysicalDeviceRayQueryFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_deferred_host_operations` | extension | the first extension requires it |
| `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features` | feature | a build reads every input by its address |

`RequireExtension` and `Require` of a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) ask for them, each
returning the set. `ComputeOperations()` asks for a queue family that can dispatch, since every shader of both apps is
a compute shader. `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) chooses a GPU that has all of it and makes
the device, or returns the error, which ends `Setup`.

@byhand
Q: The device made without `rayQuery`?
A: Stage 4 stops once Step 11's shader exists: the layer reports at the shader's module "SPIR-V Capability RayQueryKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)" (run a19).
Q: Without `accelerationStructure`, `bufferDeviceAddress` or `VK_KHR_deferred_host_operations`?
A: Lesson 115 measured each on its own apps: stage 4 stops every time (its runs a08, a11 and a10). Not run on this lesson's apps.
Q: The other two extensions left out?
A: Checked only by reading: no run here leaves them out.

**Also required.** The class `Apps::Pebbles`, final, in `Source/Pebbles.hpp` and `Source/Pebbles.cpp`, `main.cpp`
only running it. Drawing stays asked for, as it is by default: Step 12's blit needs a queue that draws
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). The target is in `UNDEFINED` at the start of every frame. It is
transitioned ([Lesson 26](lesson:26#step-14), Step 14) to `TRANSFER_DST_OPTIMAL` for `vkCmdClearColorImage`, which
takes only that layout, `GENERAL` or a shared present one (`VUID-vkCmdClearColorImage-imageLayout-01394`), and to
`FinalLayout()` after it.

**Write** `main.cpp`, `Pebbles.hpp` and `Pebbles.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
`Require` takes a pointer to a member. How do you write a pointer to the member `rayQuery` of its structure?

@nudge
`Framework/App.hpp`'s comment has the shape of an app's class. Which two functions must yours override?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · Two meshes, ten instances {think sim=9}

A step of `Setup`, `"scene"`, builds what the rays will ask: two bottom levels, the floor and a stone, and one top
level of ten [[instances]]. One stone is the unit sphere scaled by its radius and then [[moved]], so it rests on the
floor:

```
Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // 2145 vertices, 11904 indices: 3968 triangles
size_t stride = sizeof(Common::Vertex3D);                  // 32: a position, a normal and a uv, the position first
glm::mat4 one(1.f);
glm::mat4 seventh = glm::translate(one, glm::vec3(1.45f, 0.5f, -0.95f)) * glm::scale(one, glm::vec3(0.4f));
glm::vec3 centre = glm::vec3(seventh * glm::vec4(0.f, 0.f, 0.f, 1.f));   // (1.45, 0.5, -0.95): the radius 0.4 plus 0.1
glm::vec3 lowest = glm::vec3(seventh * glm::vec4(0.f, -1.f, 0.f, 1.f));  // (1.45, 0.1, -0.95): the gap under it
```

**The contract.** `"scene"` builds the floor, `Common::MakePlane(1, 1)`, and the stone, `Common::MakeSphere(1, 64,
32)`, each into a bottom level of its own. Then a top level of ten records: first the floor, scaled by 24, custom index
0; then the nine stones of the README's table, in its order, custom index 1. It logs the top level's size. A mesh a
build would refuse, or a record `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails comes
back as it was.

Each bottom level is made as in Lesson 115. The mesh's vertices and indices go into `HostBuffer`s
([Lesson 15](lesson:15#step-19), Step 19) with the usages build input, read only, and shader device address, each
asked for its `DeviceAddress()` ([Lesson 15](lesson:15#step-18), Step 18); both are `Result`s. A `TriangleMeshDesc`
names the two addresses, the counts and the stride; `ValidateTriangles` lists what a build would refuse, and
`DescribeTriangles` turns it into a geometry ([Lesson 114](lesson:114#step-8), Step 8). `BuildBottomLevel`
([Lesson 118](lesson:118#step-10), Step 10) asks the sizes, makes the storage and the scratch, records the build and
its barrier, and waits, so the buffers can be locals. `BuildTopLevel` does the same for the records, each packed by
`MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) from its transform, column by column as glm keeps it, its
custom index and its bottom level's `Address()`. Each build returns a `Result` of an `AccelerationStructure`, which
owns its buffer; `MoveInto` ([Lesson 10](lesson:10#step-35), Step 35) moves it into a `std::optional` member and
returns `Ok()`, or the failure.

@byhand
Q: The floor's place in the top level, its instance [[id]], is 0, the same as its custom index. Why read the custom index?
A: The custom index is the number the app chose for "what this is"; the place is only the order of the records. Here both give the same picture, so stage 3 is what tells them apart: it looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`, and a shader that reads the instance [[id]] stops there (run a11).
Q: The stride given as 12, the size of a position alone?
A: The build would read a position every 12 bytes, mostly normals and uvs: Lesson 115 measured it on these meshes, and the meshes came out as splinters (its run b12). Not run on this app.
Q: Scaled by 24, how far out does the floor reach? Does any pixel of the camera's see past it?
A: 12 either way from the middle. No: the camera's highest rays still point down, and the farthest meet the floor near (-6.5, 0, -6.9) (Step 11's trace). Checked only by reading.

**Also required.** The log line `the scene: 9 stones on a floor, a top level of N bytes`, as the README gives it.
Three members for the three structures; they are made in `Setup` and live as long as the app.

**Write** the step `"scene"` and the function it calls, `BuildScene`.

@details Need a reminder? A lambda that captures by reference
`auto add = [&](int x) { total += x; };` makes a small function on the spot; `[&]` lets its body use the variables
around it, such as `total`, by reference, so what it changes stays changed. A lambda called twice saves writing the
same ten lines twice.
@end

@details Need a reminder? glm's scale, then move
`glm::translate(m, v)` returns `m` times a matrix that moves by `v`; `glm::scale(m, s)` likewise for a scale. In a
product the right-hand matrix acts first: `T * S` scales a point, then moves it.
@end

@nudge
The two meshes need the same five calls. How would one lambda, given the mesh, a name and the member to fill, save you
writing them twice?

@nudge
The seventh stone lifts 0.1. Where does that 0.1 go in its record's transform?

@mine

@seen Still stage 3: the shader is Step 11's. The new step runs first at Step 11; its log line is then in
`Output/RunApps/Pebbles.log`.

## Step 10 · The buffer of four layers, a view of each {think sim=10}

A step `"images"` makes App A's three resources. The **ambient-occlusion [[buffer]]** holds each pixel's count, a whole
number from 0 to 16, one frame's answer in each of its four array [[layers]] ([Lesson 48](lesson:48#step-1), Step 1):
frame f writes layer f % 4. Kept as whole numbers, the counts add up exactly in Step 14's reduction, and the colour is
decided once, by `clay.comp`.

@figure layers

The shader that writes declares a plain 2D image, so each layer gets a 2D view of its own, made by
`ImageView::Create` ([Lesson 48](lesson:48#step-12), Step 12). It judges a view against the image's description first,
with `ImageViewProblems` ([Lesson 48](lesson:48#step-10), Step 10):

```
Resources::ImageDesc buffer;                       // a 2D image of one layer, the defaults
buffer.extent = {400u, 250u};
buffer.format = VK_FORMAT_R32_UINT;
Resources::ImageViewDesc second;
second.type = VK_IMAGE_VIEW_TYPE_2D;
second.range = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 1u, 1u};   // mip 0, one level; layer 1, one layer
std::vector<std::string> problems = Resources::ImageViewProblems(buffer, second, Devices::DeviceFeatures{});
// 2 problems: the view starts at layer 1, and sees layers 1 to 1, of an image of 1
buffer.arrayLayers = 4u;
problems = Resources::ImageViewProblems(buffer, second, Devices::DeviceFeatures{});   // none: layer 1 of 4
```

**The contract.** `"images"` makes the [[buffer]], the target's size, `R32_UINT`, four [[layers]], storage usage; a 2D
view of each layer; and [[moves]] the [[buffer]] once from `UNDEFINED` to `GENERAL`, where it stays. Then the picture,
the target's size, `R8G8B8A8_UNORM`, storage and transfer source; and the total, one `uint32_t` of 0 in a `HostBuffer`,
storage and transfer destination. Any failure comes back from `Setup` as it was.

A storage image is used in `GENERAL`. The [[buffer]] is written and read every frame and never leaves it, so one
transition in `Setup` is enough. It is recorded through `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16),
which records into a command buffer of the pool given, submits, waits, and returns a `Result<void>`. The picture is an
image of the app's own because with a window the target is a swapchain's image, made without storage usage
([Lesson 37](lesson:37#step-16), Step 16). `clay.comp` writes the picture, and a blit copies it onto the target, as in
Lesson 115. An `ImageBuilder` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) describes an image setter by setter.
Its `Desc()` is the description `ImageView::Create` needs. Its `Build` returns a `Result` of an `Image`, whose own view
sees all four [[layers]] as a 2D array.

@byhand
Q: The [[buffer]] made with one layer?
A: `ImageView::Create` refuses the view of layer 1, "the image view 'occlusion layer 1' breaks 2 rules", and `Setup` ends at step 3 of 5, `images`: exit code 1 (run a23).
Q: The [[layers]]' views of type `VK_IMAGE_VIEW_TYPE_2D_ARRAY`?
A: `ImageView::Create` accepts them, but `ao.comp` declares a `uimage2D`. At each frame's dispatch the layer reports "VkImageViewType is VK_IMAGE_VIEW_TYPE_2D_ARRAY but the OpTypeImage has (Dim = 2D) and (Arrayed = 0)", 4 errors in the 4 frames, and stage 4 stops (run a22).
Q: Every layer's view made of layer 0?
A: Each frame overwrites layer 0, [[layers]] 1 to 3 are never written, and the picture is wrong everywhere: 2 of 9 (run a20).
Q: The [[buffer]] `R32_SFLOAT`? Never [[moved]] to `GENERAL`?
A: The first: twice a frame, for binding 0 and for binding 2, the layer reports that the image "requires UINT component type, but bound descriptor format is VK_FORMAT_R32_SFLOAT", 8 errors in 4 frames (run a25). The second: at the first submit the layer reports that the command buffer expects each layer "to be in layout VK_IMAGE_LAYOUT_GENERAL" (run a26). Stage 4 stops on both.

**Also required.** The log line `the occlusion buffer: 4 layers of W x H counts`. A public constant `kLayers`, 4, which
Step 12's sets use too. The picture's and the total's usages have no check of their own: checked only by reading.

**Write** the step `"images"` and its function, `MakeImages`.

@details Need a reminder? std::array of std::optional
`std::array<T, 4>` is four `T`s side by side, with a size fixed when it is compiled. A `std::optional<T>` holds a `T`
or nothing, so an array of four of them can be made empty with the app and filled one by one in `Setup`.
@end

@nudge
`ImageView::Create` wants the image's description. Where can you take it from before `Build` turns the builder into an
image?

@nudge
The view of layer k: which two numbers of its subresource range does k decide?

@mine

@seen Still stage 3.

## Step 11 · The shader: what each pixel sees {think sim=11}

`Shaders/ao.comp`, new, in its first form: one invocation for each pixel sends the camera query, walked to the closest
hit, and finds the hit point and its normal. Until Step 13 it stores a stand-in count, so you can see the normals
are right before any occlusion ray is sent.

**The maths, whole.** The camera is a pinhole at `kEye` looking at `kLookAt`, as in Lesson 115's App B
([Lesson 115](lesson:115#step-16), Step 16). `forward` points from the eye to the point it looks at, `right` is
across it and the world's up, and the camera's `up` is across those two. The pixel's centre, half a pixel in from its
corner, over the size, times 2, less 1, runs from -1 to 1. Its x is stretched by the aspect, width over height, and its
y is subtracted, since rows run down. The direction is `forward` plus those two, each times `kTanHalf`, along `right`
and `up`, normalised. The README gives each line.

The query walks to the end and its committed intersection is the closest hit (Step 4). Its distance t gives the hit
point, the eye plus t times the direction. The floor's normal is up. A stone is the unit sphere scaled and [[moved]],
so its centre is where its transform sends the origin: the transform's fourth column. The normal points from the centre
to the hit point. The stand-in is light from straight overhead: 16 times the normal's y, no lower than 0, plus 0.5,
rounded down by the conversion to a whole number. For pixel (0, 0), and for the seventh stone's top:

```
glm::vec3 eye{0.f, 2.7f, 3.3f}, lookAt{0.f, 0.2f, 0.05f};                          // the README's kEye and kLookAt
glm::vec3 forward = glm::normalize(lookAt - eye);                                  // (0, -0.610, -0.793)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.793, -0.610)
glm::vec2 screen = (glm::vec2(0.f, 0.f) + 0.5f) / glm::vec2(400.f, 250.f) * 2.f - 1.f;   // (-0.9975, -0.996)
glm::vec3 ray = glm::normalize(forward + screen.x * 1.6f * 0.42f * right - screen.y * 0.42f * up);
// ray: (-0.526, -0.218, -0.822): down, even at the top left
float t = -eye.y / ray.y;                                     // 12.37: where it meets the floor, y = 0
glm::vec3 floorPoint = eye + t * ray;                         // (-6.51, 0, -6.87): inside the floor's 12 either way
glm::vec3 centre{1.45f, 0.5f, -0.95f};                        // the seventh stone's: its transform's fourth column
glm::vec3 normal = glm::normalize(glm::vec3(1.45f, 0.9f, -0.95f) - centre);    // its top: (0, 1, 0)
uint32_t count = uint32_t(16.f * std::max(normal.y, 0.f) + 0.5f);               // 16: the stand-in, all open
```

**The query's calls** (GLSL 4.60 with `GL_EXT_ray_query`, as in Lesson 115). A `rayQueryEXT` is a local variable;
`rayQueryInitializeEXT(query, scene, flags, cullMask, origin, tMin, direction, tMax)` starts it; `rayQueryProceedEXT`
walks it and returns false when the walk is over. Asked with a second argument `true`, of the committed intersection:

- `rayQueryGetIntersectionTypeEXT` is `gl_RayQueryCommittedIntersectionTriangleEXT` for a hit;
- `rayQueryGetIntersectionTEXT` the distance;
- `rayQueryGetIntersectionInstanceCustomIndexEXT` the custom index, an `int`;
- `rayQueryGetIntersectionObjectToWorldEXT` the [[instance]]'s transform as a `mat4x3`, four columns of three, so
  `[3]` is the fourth.

@question 0.9975 0.0001
**Another pixel.** The picture is 400 wide. What is the screen x of pixel 399's centre?
@hint
The pixel plus 0.5, over the width, times 2, less 1.
@worked
399.5 / 400 = 0.99875; times 2 less 1 is 0.9975. Pixel 0's is -0.9975: the centres never reach -1 and 1.
@end

@question 13 0
**A slope.** A point of a stone whose normal is (0.6, 0.8, 0). Its stand-in count?
@hint
16 times the normal's y, plus 0.5, then the whole part.
@worked
16 × 0.8 = 12.8; plus 0.5 is 13.3; the whole part is 13.
@end

@question 0 0
**A side.** The second stone, radius 0.45, has its centre at (0.40, 0.45, -0.45). The camera hits it at
(0.85, 0.45, -0.45). Its stand-in count?
@hint
The normal points from the centre to the hit point.
@worked
The difference is (0.45, 0, 0); normalised, (1, 0, 0). Its y is 0, so 16 × 0 + 0.5 = 0.5, whose whole part is 0: a
stone's side gets no overhead light.
@end

**Write** `ao.comp`:

- the README's first lines (version 460, `GL_EXT_ray_query`, this frame's layer at binding 0, the top level at binding
  1, the push constants `frame` and `layers`) and its constants;
- local size 8 by 8;
- `main` as the maths gives it, with the camera's query from `kEye`, least distance 0.001, greatest 100,
  `gl_RayFlagsOpaqueEXT` alone, cull mask 0xFF.

Its edge cases:

- an invocation whose pixel is outside the image returns;
- the query walked until `rayQueryProceedEXT` returns false;
- a pixel whose query committed no triangle stores 16, all open, and returns before anything reads a hit that is not
  there;
- the normal chosen by the committed custom index, up for `kFloor`;
- one `imageStore` of the count as a `uvec4`.

@byhand
Q: The camera's query flagged `gl_RayFlagsTerminateOnFirstHitEXT` as well?
A: On this GPU the floating stone's underside came out as the floor behind it, region mean 0.35, and "The camera sees the closest [[surface]]" fails: 8 of 9 (run a12).
Q: The query never walked: no `rayQueryProceedEXT` anywhere?
A: Stage 3 stops: it looks for `OpRayQueryProceedKHR`, "Every ray query is walked through the scene" (run a08).
Q: The floor told from a stone by the instance [[id]]? The stone's normal taken as up? Pointing in, towards the centre?
A: Stage 3 stops on the first (run a11). The second: half of each hemisphere is inside the stone, the big stone's face comes out at 0.70, and "A stone's face is lit by its own normal" fails (run a09). The third fails it at 0.77 (run a10). Both show only once Step 13's rays count.
Q: The committed intersection read without the test for a hit?
A: All five stages pass (run a17): every pixel's ray meets the floor, as the trace showed for the top left. Checked only by reading.
Q: `#version 450`?
A: Stage 3 stops: "'rayQueryEXT' : undeclared identifier" (run a18).

@nudge
Which of the query's calls must come before you may ask the committed intersection anything at all?

@nudge
The committed object-to-world matrix is four columns of three. Which column is where the sphere's origin lands?

@mine

@seen From here on the app runs, but nothing dispatches the shader yet: the capture is Step 8's one colour. Five checks pass by it: clay's lightest colour is what open floor, the band beyond the radius, the stone's face and its underside are allowed to be, and one colour has no grain over the limit.

## Step 12 · The set, two pipelines, and the picture {think sim=12}

`Shaders/clay.comp`, new, and three things in `Pebbles`: the sets, two compute pipelines, and a frame that runs them.
Frame f binds set f % 4, whose binding 0 is layer f % 4's view, so the shader writes that layer without knowing which
it is. Frame f also pushes how many [[layers]] hold an answer so far:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({400u, 250u, 1u}, {8u, 8u, 1u});   // 50 x 32: 250 / 8 rounded up
uint32_t frame = 5u;
uint32_t written = frame % 4u;                  // 1: set 1 is bound, and ao.comp writes layer 1
uint32_t averaged = std::min(frame + 1u, 4u);   // 4: the readers average all four layers
glm::vec3 shade{0.16f, 0.13f, 0.12f}, light{0.95f, 0.91f, 0.85f};   // clay where no ray gets out, and where all do
glm::vec3 half = glm::mix(shade, light, 32.f / 64.f);              // (0.555, 0.52, 0.485): 32 of 64 rays open
```

**The contract.** `"sets"` makes one set layout of the README's five bindings, all for the compute stage, and four sets
of it. Set k has layer k's view at binding 0, and the same top level, [[buffer]], total and picture in the rest.
`"pipelines"` builds the pipelines of `ao.comp` and `clay.comp`, each with 8 bytes of push constants. Each frame runs
`ao.comp`, a barrier, `clay.comp` into the picture, and blits the picture onto the target in place of Step 8's clear.

`clay.comp` reads every layer written so far through the [[buffer]]'s own view, adds the counts, and mixes the dark clay
towards the light one by that sum over 16 times the number of [[layers]]. Its bottom 10 rows are the bar, filled where
the pixel's x plus 0.5 is below the mean openness times the width. The mean is the total over the width times the
height times 16 times the [[layers]]. Until Step 14 the total stays 0, so the bar is all track.

@figure frame_a

The parts, each from an older lesson. `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-11), Step 11) makes the
set [[layout]] and `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-17), Step 17) the allocator the sets come
from; a `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) fills each set. `DispatchFor`
([Lesson 55](lesson:55#step-9), Step 9) rounds the groups up, `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step
11) checks them against the limits `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10) reads from the GPU. A
`ComputePipelineBuilder` ([Lesson 55](lesson:55#step-12), Steps 12 and 13) takes `ShaderPath` of the file
([Lesson 37](lesson:37#step-13), Step 13), the set layout and the push-constant range. `clay.comp` reads what `ao.comp`
has just written in the same command buffer: a memory barrier from the compute shader's storage writes to its storage
reads ([Lesson 26](lesson:26#step-25), Step 25). The frame before is over by then: the framework waited for its fence.

@byhand
Q: Set k's binding 0 the [[buffer]]'s own view, all four [[layers]]?
A: At each frame's dispatch of `ao.comp` the layer reports the `2D_ARRAY` view for its `uimage2D`, and stage 4 stops (run a21).
Q: `clay.comp` reading layer 0 alone?
A: "Four frames' [[layers]] are averaged" reads the grain of 16 rays at frame 3, 0.0496 over the 0.0385 it allows: 8 of 9 (run a24).
Q: No barrier between the trace and what reads it?
A: Once Step 14 puts the reduction between them: stage 4 stops on "READ_AFTER_WRITE hazard detected" at the reduction (run a37).
Q: The bar's mean over the invocations dispatched, 400 by 256, not the pixels?
A: The bar ends short, at x = 365, and "filled before it" fails (run a33).

**Also required.** `clay.comp` as the README gives it: version 450, local size 8 by 8, bindings 2, 3 and 4, the same
push constants, its colours and its 10 rows of bar. Each frame the picture goes from `UNDEFINED` to `GENERAL` for the
shader, then to `TRANSFER_SRC_OPTIMAL` for a blit of the whole of it onto the whole target with `VK_FILTER_NEAREST`;
the blit also converts the format. With a window: checked only by reading here, and by Step 21's
run in a window. The log line `the picture: W x H, X x Y groups of 8 x 8`.

**Write** `clay.comp`, the steps `"sets"` and `"pipelines"`, and the frame.

@details Need a reminder? % and std::min
`a % b` is the remainder of `a` divided by `b`: 5 % 4 is 1, 8 % 4 is 0, so it counts 0, 1, 2, 3 and starts again.
`std::min(a, b)` is the smaller of the two; both must be of one type, so write `4u` beside a `uint32_t`.
@end

@nudge
Four sets, one [[layout]]. What is the only binding whose contents differ from set to set?

@nudge
One lambda can bind a pipeline, bind the frame's set, push the constants and dispatch. What does it need to be told?

@mine

@seen The picture is the stand-in: the floor the lightest clay, each stone shaded from its top. The checks that fail read what the stand-in does not make (the dark floor under the floating stone, the stone's face, its underside, the grain) and the bar, which has no total yet.

## Step 13 · The occlusion rays {think sim=13}

`ao.comp` again: the stand-in becomes the number of open rays. Sixteen short ray queries leave the hit point in
directions spread over the hemisphere about its normal, turned by a rotation of this pixel's and this frame's. A ray
that meets nothing within 0.5 is open.

@figure directions

**The maths, whole.** Ray i of 16 starts as a point u of the unit square: across, (i + 0.5) / 16, its own sixteenth.
Down, i's 32 bits reversed and read as a fraction, its **radical inverse** (the van der Corput number of Step 1). Both
are [[moved]] by the pixel's rotation and wrapped back into 0 to 1 by `fract`. Then the square becomes a direction about
+z: r = the square root of u.x is how far out on a disc, and the angle is a whole turn times u.y. The height above the
disc is the square root of 1 less u.x, which makes the length 1 and puts more rays near the normal: cosine-weighted.

A point's normal can point anywhere, so two more directions are made at right angles to it and to each other, a
**basis**, `tangent` and `other`. A direction (a, b, c) about +z becomes a times `tangent`, plus b times `other`, plus c
times the normal. The README's formula (Duff and others, 2017) has one special case, a
sign. The rotation is two numbers from 0 to 1: the README's integer hash of sums of x, y and the frame, each times one
over 2 to the 32. For the floor, ray 8, with no rotation:

```
glm::vec3 normal{0.f, 1.f, 0.f};                         // the floor's
float sign = normal.z >= 0.f ? 1.f : -1.f;                // 1
float a = -1.f / (sign + normal.z);                       // -1
float b = normal.x * normal.y * a;                        // 0
glm::vec3 tangent{1.f + sign * normal.x * normal.x * a, sign * b, -sign * normal.x};   // (1, 0, 0)
glm::vec3 other{b, sign + normal.y * normal.y * a, -normal.y};                         // (0, 0, -1)
float across = (8u + 0.5f) / 16.f;                        // 0.53125: ray 8's sixteenth
float around = Radical(8u);                               // 0.0625: 8 is 1000 in binary; reversed, 0.0001, a sixteenth
float r = std::sqrt(across);                              // 0.729
float phi = 6.2831853f * around;                          // 0.393: a sixteenth of a turn
glm::vec3 d = r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - across) * normal;
// d: (0.673, 0.685, -0.279), length 1
```

Each ray is a new query from the hit point:

- least distance `kTmin`, 0.001, so it does not find the [[surface]] it starts on (Step 3);
- greatest `kRadius`, 0.5, so only what is near counts;
- flags `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`: anything within the radius blocks it, so the
  first hit ends the walk.

It is open if it commits nothing: `gl_RayQueryCommittedIntersectionNoneEXT`.

@question 0.177 0.001
**The flattest ray.** Ray 15 of the floor, with no rotation. Its height above the floor, the normal's share?
@hint
u.x is (15 + 0.5) / 16; the height is the square root of 1 less it.
@worked
15.5 / 16 = 0.96875; 1 - 0.96875 = 0.03125, whose square root is 0.177. Ray 0's is 0.984: the first column stands
nearly upright, the last lies nearly flat.
@end

@question 0.625 0.001
**A radical inverse.** What is ray 5's u.y before the rotation?
@hint
5 is 101 in binary. Reverse the bits about the point: 0.101 in binary.
@worked
0.101 in binary is 1/2 + 1/8 = 0.625.
@end

@question 0 0
**Pixel (0, 0), frame 0.** Every sum the README hashes is 0 here. What is the rotation's first number?
@hint
Follow the README's three xor-shifts and two multiplies from 0.
@worked
0 shifted is 0, 0 xor 0 is 0, 0 times anything is 0: the hash of 0 is 0, so this pixel's rays in frame 0 are not
turned at all. In frame 1 its first number is 0.651.
@end

**Write** the occlusion rays in `ao.comp`, in place of the stand-in:

- the constants `kTmin` and `kRadius`;
- the README's `Hash` and a `Radical` of `bitfieldReverse` times one over 2 to the 32;
- the basis, the rotation and the sixteen rays as the maths gives them;
- one `imageStore` of the count of open rays.

Its edge cases:

- `uint` arithmetic wraps, as a hash wants;
- each ray is a new `rayQueryEXT`, started at the hit point, not the eye;
- each is walked until `rayQueryProceedEXT` returns false before its committed type is read.

@byhand
Q: Least distance 0? Started from the eye?
A: The first: the open floor turns speckled and darker, 2 of 9 (run a01). The second: nothing is near the eye, every ray is open, and the picture is flat, 6 of 9 (run a06).
Q: Greatest distance 100?
A: Rays reach stones from far across the floor, the band beyond every stone's radius is no longer one even colour, and its check fails: 4 of 9 (run a02).
Q: Uniform over the hemisphere: the height `u.x` and r the square root of 1 less it?
A: The floor under the floating stone, whose sky is mostly the stone straight above, comes out at 0.62, lighter, as more rays leave sideways through the gap, and its check fails (run a13).
Q: No rotation? The rotation without the frame?
A: The first: neighbouring pixels count the same rays blocked, and the region of "Each pixel turns its directions by its own rotation" is one even grey, spread 0.0000 (run a03). The second: the four [[layers]] alike, the grain of 16 rays, 0.0496 where the check allows 0.0385 (run a04).
Q: Four rays a pixel? A hash in place of `bitfieldReverse`?
A: The first: the grain of 16 rays over four frames, 0.0602, and the grain check fails (run a14). The second: more grain, a spread of 0.0371 where the app as written has 0.0252, inside the 0.0385 allowed. All five stages pass (run a15). Stratified rays are the better estimate, and no check holds the app to them: checked only by reading.
Q: Without `gl_RayFlagsTerminateOnFirstHitEXT`? The query never walked?
A: The first: all five stages pass (run a16), the same count after a longer walk. Checked only by reading. The second: it commits nothing, every ray is open, and the picture is flat (run a07).

@nudge
The README's basis works for any normal. Work it out for the floor's (0, 1, 0) first: what are `tangent` and `other`?

@nudge
Where in the loop does each ray's own `rayQueryEXT` live, so that no ray sees another's walk?

@mine

@seen The stones stand in their own soft shadows, the floor darkens towards each contact, and the gap under the floating stone is dark. Only the bar's first check fails: there is no total yet.

## Step 14 · The reduction, and the bar {think sim=14}

`Shaders/average.comp`, new, its pipeline, and its place in the frame. One invocation a pixel, in groups of 16 by 16.
Each brings its pixel's counts over the [[layers]] written so far. A tree in shared memory adds the group's 256, and
one invocation adds the group's sum to the total with `atomicAdd`. This is [Lesson 58](lesson:58#step-12)'s tree, with
a sum where it kept the largest. The same tree on eight numbers, the last two past the edge:

```
uint32_t sums[8] = {16u, 12u, 0u, 16u, 9u, 16u, 0u, 0u};   // eight invocations' values; the last two brought 0
for (uint32_t stride = 4u; stride > 0u; stride >>= 1u)      // strides 4, 2, 1: three steps for eight entries
    for (uint32_t lane = 0u; lane < stride; ++lane)
        sums[lane] += sums[lane + stride];                  // each lower entry adds the one a stride further on
// sums[0]: 69, the sum of all eight
Pipelines::DispatchSize groups = Pipelines::DispatchFor({400u, 250u, 1u}, {16u, 16u, 1u});   // 25 x 16: 256 rows for 250
```

**The contract.** `average.comp` adds into the total every count of every layer written so far, over every pixel, once.
Each frame clears the total to 0, runs the reduction after the trace, and `clay.comp` after the reduction, with a
barrier between each.

On the GPU each step of the tree is done at once by all the invocations below the stride, and each step reads entries
other invocations wrote. So a `barrier()` after the values are written, and one at the end of every step, outside the
`if`, which every invocation of the group must reach ([Lesson 58](lesson:58#step-3), Step 3). 250 is not a multiple of
16, so the last row of groups has invocations with no pixel: they cannot return early, and each brings 0, which changes
no sum. Invocation 0 adds entry 0, the group's sum: 25 by 16 groups meet at the total, with no data race between
them ([Lesson 58](lesson:58#step-6), Step 6). The counts are whole numbers, so the total is the same in whatever order
the groups arrive: at most 64 a pixel, 6,400,000 for the picture, far inside a `uint`.

@figure tree

Around it, in the frame:

- `vkCmdFillBuffer` writes 0 into the total each frame, since atomics only add;
- a barrier from that clear (`VK_PIPELINE_STAGE_2_CLEAR_BIT`, transfer write) to the shader's storage reads and
  writes;
- the reduction after Step 12's barrier, which now makes the layer readable to it;
- the same barrier again, from its writes to `clay.comp`'s reads.

`SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11) checks the group's 1024 bytes
against the device first.

@byhand
Q: No `barrier()` at the end of each step of the tree?
A: The bar is filled only through x = 71, where the app as written reaches 374, and "filled before it" fails (run a27).
Q: No `barrier()` between writing the values and the tree?
A: All five stages pass here (run a28): undefined behaviour that this GPU happens to run right. Checked only by reading.
Q: An invocation past the edge returning early? Bringing every ray open, 16 a layer, instead of 0?
A: The first: the bar is filled only through x = 358 (run a29), undefined behaviour shown this way here. The second: through x = 383, too long, and "empty after it" fails (run a30).
Q: The strides from 64? The groups rounded down, 25 by 15?
A: The first: half of each group's numbers are never added, the bar is filled only through x = 191 (run a31). The second: the last 10 rows are never added, through x = 358 (run a32).
Q: The group's sum stored with `=`, not added with `atomicAdd`?
A: The total keeps one group's sum, and the bar is filled through x = 0 alone (run a34).
Q: The total never cleared? No barrier after the clear?
A: The first: by frame 3 the total is four frames' sum, the bar runs the whole width, and "empty after it" fails (run a35). The second: stage 4 stops on "READ_AFTER_WRITE hazard detected" at the reduction (run a36, in Step 6).
Q: No barrier between the reduction and `clay.comp`?
A: All five stages pass (run a38): the layer reported nothing, as in Lesson 58, Step 15 (its run a11). Needed all the same: checked only by reading.

**Also required.** `average.comp` as the README gives it: version 450, local size 16 by 16, bindings 2 and 3, the push
constants, a `shared` array of 256 `uint`. Its groups from `DispatchFor` and `ValidateDispatch` with the same limits;
`SharedMemoryFits` false ends `Setup` with `NotSupported`. The log line `the average: X x Y groups of 16 x 16`.

**Write** `average.comp`, its pipeline, and its place in the frame.

@nudge
An invocation with no pixel still has a part to play in the tree. Which part, and with what value?

@nudge
The total must start at 0 each frame. What must stand between the clear and the first `atomicAdd`?

@mine

@seen The bar is filled through x = 374 of 400: the picture's mean openness after four frames is about 0.94.

## Step 15 · App B: the app, its options, and the subgroups asked {think sim=15}

App B's first form: the same device as App A's, three options for where the lamp hangs, and a question to the device
about its subgroups. Step 18's shader counts with `subgroupAdd`, of the subgroup operations called arithmetic, and
`subgroupElect`, of those called basic ([Lesson 62](lesson:62#step-3), Step 3); a GPU must offer both, in compute
shaders:

```
Devices::SubgroupOps wanted = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;   // subgroupElect's and subgroupAdd's
Devices::SubgroupOps three = Devices::SubgroupOps::FromMask(0x7u);   // a GPU with basic, vote and arithmetic
bool enough = three.Contains(wanted);                                 // yes: more than asked for is fine
bool same = (three == wanted);                                        // no: a test of == would refuse it
```

**The contract.** The constructor declares `--lamp_x`, `--lamp_z` and `--lamp_height`, with the defaults -0.1, 0.15
and 0.75. `Setup` runs `"device"`, as App A's, then `"subgroups"`. A GPU whose compute shaders have no subgroup
operations, or lack basic and arithmetic among them, ends `Setup` with `NotSupported` and a sentence. Otherwise the
subgroup size is kept and logged. Each frame clears the target to the night's colour, (0.08, 0.09, 0.14).

The device answers through a **pNext chain**: `vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2`
and every structure chained behind it, here `VkPhysicalDeviceSubgroupProperties`, with `subgroupSize`,
`supportedStages` and `supportedOperations`. `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14) makes the
chain, as Lesson 62's App A did ([Lesson 62](lesson:62#step-10), Step 10). `SubgroupOps::FromMask`
([Lesson 06](lesson:6#step-8), Step 8) makes the mask a set of flags, and `Contains` answers "is every operation asked
for there?". `AddOption` ([Lesson 37](lesson:37#step-17), Step 17) declares an option with its name, its help and the
member it is read into before `Setup`.

@byhand
Q: The course's GPU: which operations, and how many lanes?
A: Ten operations, basic and arithmetic among them, in four stages, compute among them, and 8 lanes (`renders/subgroups.out`, from `vulkaninfo`). The log line reads `subgroups: 8 lanes` (`renders/steplogs.out`). Another GPU may print other numbers.
Q: The test written as `==` against basic and arithmetic?
A: The course's GPU, with ten, is refused, "this GPU's compute shaders lack the subgroup operations basic and arithmetic": `Setup` ends, exit code 1, and stage 4 stops (run b19).
Q: A GPU without subgroup operations in compute shaders?
A: `Setup` refuses it. Every GPU this course has met has them: the refusal is checked only by reading.

**Also required.** The class `Apps::Beacon`, final, in `Source/Beacon.hpp` and `Source/Beacon.cpp`, `main.cpp` only
running it. The three options as `float` members with those defaults: the checks run with them. None needs a check of
its own: any place is a place, and a lamp inside a hill sees nothing. The log line `subgroups: N lanes`.

**Write** `main.cpp`, `Beacon.hpp` and `Beacon.cpp`.

@details Need a reminder? A structure's first member set where it is made
`VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};` gives the first
member, `sType`, that value and sets every other member to zero, `pNext` included.
@end

@nudge
Two structures, one chain. Which one's `pNext` points at the other, and which one do you hand to Vulkan?

@nudge
`supportedStages` is a mask too. How do you ask it whether the compute stage is in it?

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 17 writes.

## Step 16 · The terrain {quick sim=16}

The README's ground, sampled every 0.05 from -4 to 4 in x and z, as one mesh in one bottom level:

```
uint32_t points = (160u + 1u) * (160u + 1u);   // 25921: 161 a row, 161 rows
uint32_t triangles = 160u * 160u * 2u;         // 51200: two a square
float top = Height(1.5f, 0.8f);                // 0.930: the centre of the tallest hill
```

**The contract.** `"terrain"` builds the README's points and triangles, positions only, a stride of 12, into one bottom
level, and one record of it with the identity transform into a top level. It logs the triangles and the bottom
level's size. A mesh a build would refuse, or a refused record, ends `Setup` with `InvalidArgument`.

It is App A's Step 9 with one mesh and one record. The terrain covers -4 to 4; the map covers -3.5 to 3.5 across and
-2.1 to 2.1 down, so every texel, and every point one texel on from it, has ground under it. The README's height,
points and triangles have no check of their own but the map: checked only by reading.

@mine

@seen Still stage 3.

## Step 17 · The shader: the ground under each texel {think sim=17}

`Shaders/visibility.comp`, new, in its first form: one invocation a texel of the map finds the ground under it with
ray queries straight down, works out its slope, and colours it as lit by the lamp. For now every texel counts as lit:
Step 20 asks whether the lamp is in sight.

@figure probes

**The maths, whole.** The map is 7 wide, x from -3.5 to 3.5, so a texel's side t is 7 over the width. The map is
centred on z = 0: texel (x, y)'s centre is (-3.5, -t times the height / 2) plus ((x, y) + 0.5) times t. A ray query
from high above, (x, 10, z), straight down, (0, -1, 0), meets the ground first: the height is 10 less its committed
distance. Two more queries, one texel on in x and one in z, give two more heights, hx and hz. The steps from the point
to those two, (t, hx - h, 0) and (0, hz - h, t), lie along the ground. Their cross product, z step first, is at right
angles to both: the normal, pointing up. The direction to the lamp, normalised, against the normal gives the
cosine of how squarely the ground faces it. The colour is the height's tint, from the README's three colours, times
0.45 plus 0.55 times that cosine, no lower than 0.

For texel (216, 136), with the README's `Height` in place of the three queries (the mesh is that function sampled
every 0.05 and flat between the samples; here the bytes come out as the check's):

```
float t = 7.f / 420.f;                                                                    // 0.0167: a texel's side
glm::vec2 xz = glm::vec2(-3.5f, -0.5f * t * 252.f) + (glm::vec2(216.f, 136.f) + 0.5f) * t;  // (0.108, 0.175)
float h = Height(xz.x, xz.y);                                         // 0.057: 10 less the downward query's distance
float hx = Height(xz.x + t, xz.y), hz = Height(xz.x, xz.y + t);       // one texel on in x, and in z
glm::vec3 n = glm::normalize(glm::cross(glm::vec3(0.f, hz - h, t), glm::vec3(t, hx - h, 0.f)));   // (-0.150, 0.989, -0.004)
glm::vec3 toward = glm::normalize(glm::vec3(-0.1f, 0.75f, 0.15f) - glm::vec3(xz.x, h, xz.y));    // (-0.288, 0.957, -0.035)
glm::vec3 tint = glm::mix(glm::vec3(0.42f, 0.62f, 0.30f), glm::vec3(0.82f, 0.71f, 0.46f), h / 0.5f);   // h below 0.5
glm::vec3 lit = tint * (0.45f + 0.55f * std::max(glm::dot(n, toward), 0.f));
// lit: bytes (118, 160, 81), the colour "Flat ground next to the lamp is lit" expects there
```

@question 0.0167 0.0001
**A texel's side.** At the README's 420 by 252, what is t?
@hint
The map is 7 wide.
@worked
7 / 420 = 0.0167, a sixtieth. The map's height is 252 × 0.0167 = 4.2: z from -2.1 to 2.1.
@end

@question 0.75 0
**A height.** A query straight down from 10 commits a hit at t = 9.25. How high is the ground?
@hint
The ray starts at y = 10 and goes straight down.
@worked
10 - 9.25 = 0.75: the lamp's own height.
@end

@question 1 0
**Flat ground.** Where h, hx and hz are all equal, what is the normal's y?
@hint
The two steps are (t, 0, 0) and (0, 0, t). Their cross product, z step first.
@worked
(0, 0, t) × (t, 0, 0) = (0 × 0 - t × 0, t × t - 0 × 0, 0 × 0 - 0 × t) = (0, t², 0). Normalised, (0, 1, 0): up. The
other order gives (0, -t², 0): down.
@end

**Write** `visibility.comp`:

- the README's first lines and constants, without the count's buffer and its extension (Step 18) and without `kTmin`
  and `kShadow` (Step 20);
- a function `Ground` that asks one query straight down from `kAbove`, least distance 0, greatest twice `kAbove`,
  `gl_RayFlagsOpaqueEXT`, cull mask 0xFF. It gives the height through an `out` parameter, and whether there was
  ground as its result;
- `main` as the maths gives it, with the README's contour line and lamp.

Its edge cases:

- an invocation outside the map returns at once;
- each query walked until `rayQueryProceedEXT` returns false;
- a texel where any of the three queries finds no ground is black;
- a variable `seen`, 1 for now, that Steps 18 and 20 use;
- one `imageStore`, alpha 1.

@byhand
Q: The downward rays started at 0.5, below the hilltops?
A: Those rays start inside the hills, find no ground, and the hilltops come out black: 6 of 8 (run b07).
Q: The cross product the other way round?
A: The normal points down, every texel faces away from the lamp, and the lit ground darkens: 4 of 8 (run b06).
Q: The direction towards the lamp not normalised?
A: The dot product is the cosine times the distance to the lamp, and the shading is wrong: 4 of 8 (run b05). The same change reaches Step 20's ray, whose direction is then not of length 1 either: the count [[moves]] from {os|61,144 to 61,149|61,142 to 61,146}.
Q: The texel's place from its corner, not its centre? The downward query's distance read without the test for a hit?
A: All five stages pass on both: half a texel [[moves]] nothing a check reads past its tolerance (run b24), and the map lies inside the terrain, so there is always ground (run b10). Checked only by reading.
Q: No `rayQueryProceedEXT` at all? `#version 450`?
A: Stage 3 stops on both: "Every ray query is walked through the scene" (run b25), and "'rayQueryEXT' : undeclared identifier" (run b11).
Q: The texel from `gl_LocalInvocationID`?
A: Every group writes the same 8 by 8 texels: 1 of 8 (run b22).

@nudge
`&&` stops at the first call that is false. If the first `Ground` finds nothing, which of `hx` and `hz` were never
written, and where may you read them?

@nudge
`distance` is a GLSL function. What happens to the lamp's ring if you give a variable that name?

@mine

@seen Stage 3 stops: the shader has no count yet, so the checks of the subgroup's sum, the elected lane and the atomic fail.

## Step 18 · Counting the lit texels, a subgroup at a time {think sim=18}

`visibility.comp` again: the count. Every invocation that has a texel gives its `seen`, 1 or 0; its subgroup adds them
in one operation; one lane adds that sum to a total at binding 2 with `atomicAdd`. One subgroup of the course's GPU,
8 lanes, by hand:

```
uint32_t seen[8] = {1u, 1u, 0u, 1u, 1u, 1u, 0u, 0u};   // eight lanes' texels: lit or not
uint32_t sum = std::accumulate(seen, seen + 8, 0u);    // 5: what subgroupAdd hands every lane
uint32_t total = 0u;
total += sum;                                          // 5: the elected lane alone adds it, once
```

**The contract.** After the store, every lane still running calls `subgroupAdd` with its `seen`; inside an `if` of
`subgroupElect()`, one lane adds the sum to `lit.texels` with `atomicAdd`. The total is the number of lit texels of
the whole map.

@figure count

`subgroupAdd` gives every lane of a subgroup the sum of the values of the lanes that call it
([Lesson 62](lesson:62#step-3), Step 3); `subgroupElect` is true in one lane only. With 8 lanes a subgroup, that is an
eighth as many atomics as texels ([Lesson 62](lesson:62#step-19), Step 19 did the same for tiles). An invocation outside
the map has returned at the top, and a subgroup's operations run over the lanes still there: unlike Lesson 58's tree,
there is no `barrier()` here that every invocation must reach. The total is the same with subgroups of 8, 32 or 64: each
texel is in exactly one subgroup, and each subgroup adds once.

@byhand
Q: `subgroupAdd` called inside the `if` of `subgroupElect`?
A: Only the elected lane takes part, and the sum is its own 0 or 1. The count is 7,658, about an eighth, and the bar, read from the capture along row 4, is filled only through x = 29: 7 of 8 (run b13).
Q: `subgroupInclusiveAdd` in place of `subgroupAdd`?
A: The same, 7 of 8 (run b14): the elected lane is the first, whose inclusive sum is its own value.
Q: Every lane adding the sum? No subgroup operation at all? `+=` in place of `atomicAdd`?
A: Stage 3 stops on each: it looks for `OpGroupNonUniformElect` (run b12), `OpGroupNonUniformIAdd` (run b15) and `OpAtomicIAdd` (run b16). Two subgroups that add at once with `+=` can both read the same old total: a data race, which loses a count.

**Also required.** The extension `GL_KHR_shader_subgroup_arithmetic`, `require`, after the ray query's: enabling it
enables basic too, whose `subgroupElect` the shader uses ([Lesson 62](lesson:62#step-19), Step 19). The buffer `Lit`
at binding 2 as the README gives it.

**Write** the count at the end of `visibility.comp`'s `main`.

@nudge
Which lanes must call `subgroupAdd` for the elected one to hold the whole subgroup's sum?

@nudge
`atomicAdd` returns the old total. Does anything here need it?

@mine

@seen Nothing dispatches the shader yet: the capture is Step 15's night, and one check passes by it, the bar's empty track.

## Step 19 · The map, the bar, and a dispatch that reaches every texel {think sim=19}

`Shaders/bar.comp`, new, and four things in `Beacon`: the map image and the count's buffer, the set, two compute
pipelines, and the frame; and `Cleanup`. 420 by 252 is not a multiple of 8 either way:

```
Pipelines::DispatchSize map = Pipelines::DispatchFor({420u, 252u, 1u}, {8u, 8u, 1u});   // 53 x 32: 424 x 256 invocations
Pipelines::DispatchSize bar = Pipelines::DispatchFor({420u, 8u, 1u}, {8u, 8u, 1u});     // 53 x 1: the first 8 rows
float side = 2.f * 3.5f / 420.f;               // 0.0167: the push constants' texel
float share = 61144.f / (420.f * 252.f);       // 0.578: the lit texels once Step 20 is done
float filled = share * 420.f;                  // 242.6: the bar's pixels with x + 0.5 below it, x = 0 to 242
```

**The contract.** `"resources"` makes the map, the target's size, `R8G8B8A8_UNORM`, storage and transfer source; the
count, one `uint32_t` of 0 in a `HostBuffer`, storage and transfer destination; and one set of the README's three
bindings. `"pipelines"` builds the pipelines of `visibility.comp` and `bar.comp`, each with 16 bytes of push
constants. Each frame: the count cleared, a barrier, the map, a barrier, the bar, the host-read barrier, the map
blitted onto the target.
`Cleanup` reads the count and logs it.

@figure frame_b

`DispatchFor` rounds up to 53 by 32 groups, and the 4 columns and 4 rows of invocations past the edge return
([Lesson 56](lesson:56#step-4), Step 4). The terrain reaches past the map (Step 16), so they too would find ground and
be counted. The push constants are the lamp's x, height and z as a `glm::vec3`, then the texel's side: 16 bytes, the
shader's `vec3` and `float` in the same order. `bar.comp` writes where `visibility.comp` wrote and reads what it
counted: one barrier from the map's writes to the bar's reads and writes covers both. The count is cleared each frame
with `vkCmdFillBuffer`, then a barrier before the shader's atomics, as App A's total
([Lesson 58](lesson:58#step-15), Step 15).
After the bar, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) makes the count visible to the host;
after the last frame's fence, `Cleanup` invalidates and reads it ([Lesson 16](lesson:16#step-4), Step 4).

@byhand
Q: The map's groups rounded down, 52 by 31?
A: Columns 416 to 419 and rows 248 to 251 are never written and show whatever the map's memory held. "The last columns are traced" and "The last rows are traced" fail, and the count is short, {os|59,869|59,866} (run b20; Step 6 shows it).
Q: The groups worked out for 16 by 16?
A: A quarter of the map is written: 2 of 8 (run b23).
Q: No test of the map's size in the shader?
A: The picture is the same, since a store outside an image has no effect. But 1,330 invocations past the edge see the lamp and are counted, {os|62,474|62,472} in all, and the bar is filled through x = 247: "empty after it" fails (run b21).
Q: The count never cleared? No barrier after the clear?
A: The first: by the second frame the count is twice the lit texels, and the bar runs the whole width (run b17). The second: stage 4 stops on "READ_AFTER_WRITE hazard detected" (run b18).
Q: The lamp pushed as (x, z, height)?
A: The lamp's dot is drawn elsewhere and every shadow [[moves]]: 2 of 8 (run b08).
Q: No host-read barrier before `Cleanup` reads the count?
A: Not run here. Lesson 58, Step 15 measured its app without it: all five stages passed, and the layer reported nothing (its run a15). The GPU's writes reach the host through a barrier to the host stage, the fence, then an invalidate (Lesson 16, Step 4): checked only by reading.

**Also required.** `bar.comp` as the README gives it: version 450, local size 8 by 8, the map at binding 0, the count at
binding 2 `readonly`, its two colours. An invocation outside the width or past row 7 returns. The log lines `the map:
W x H, X x Y groups of 8 x 8; the bar: X x Y` and `lit: N of M texels`. `Cleanup` also runs after a `Setup` that
failed, before the count was made: it then returns `Ok()`.

**Write** `bar.comp`, the steps `"resources"` and `"pipelines"`, the frame and `Cleanup`.

@details Need a reminder? std::memcpy
`std::memcpy(&value, source, sizeof(value))` copies that many bytes from `source` into `value`. It reads a number
from mapped memory, where a pointer to `void` points at the bytes, without any cast of the pointer.
@end

@nudge
The bar's groups cover the width and only the first 8 rows. What size do you give `DispatchFor`?

@nudge
`Cleanup` runs after the last frame. What must it ask before it may touch the count at all?

@mine

@seen The map appears: hills in contour lines, the lamp's dot in its ring. Every texel counts as lit, so there are no shadows and the bar runs the whole width: "Behind a hill, the lamp is hidden" and "empty after it" fail. The log ends `lit: 105840 of 105840 texels` (`renders/steplogs.out`).

## Step 20 · The ray towards the lamp {think sim=20}

`visibility.comp` again: the stand-in "always lit" becomes a ray query from the ground point towards the lamp, no
farther than the lamp. A texel is lit if that query commits nothing; otherwise it keeps only shadow's blue share of its
colour, and it is not counted.

**The maths, whole.** Is anything between this point and the lamp? The difference from the point to the lamp, `toLamp`,
has a length, the **reach**; divided by it, it is the direction, of length 1. A ray from the point in that direction,
ending at the reach, meets whatever is in the way. The ray must stop there: the lamp hangs at 0.75, below the tops of
the two tallest hills, 0.93 and 0.82 high (`renders/b04where.out`). A ray that went on past it could meet one of
them. Any hit will do, so `gl_RayFlagsTerminateOnFirstHitEXT` ends the walk at the first. A least distance of `kTmin`,
0.001, keeps the ray from finding the triangle it starts on (Step 3). For texel (131, 101), on the hillside that faces
the lamp:

```
float t = 7.f / 420.f;
glm::vec2 xz = glm::vec2(-3.5f, -0.5f * t * 252.f) + (glm::vec2(131.f, 101.f) + 0.5f) * t;   // (-1.308, -0.408)
glm::vec3 ground{xz.x, Height(xz.x, xz.y), xz.y};          // (-1.308, 0.687, -0.408)
glm::vec3 toLamp = glm::vec3(-0.1f, 0.75f, 0.15f) - ground;  // (1.208, 0.063, 0.558)
float reach = glm::length(toLamp);                         // 1.333: the ray ends at the lamp
glm::vec3 dir = toLamp / reach;                            // (0.907, 0.047, 0.419): length 1
```

@question 1.59 0.01
**Across the lamp.** Texel (290, 174) has its ground at (1.34, 0.88, 0.81). How far is the lamp?
@hint
The lamp is at (-0.1, 0.75, 0.15). The length of the difference.
@worked
The difference is (-1.44, -0.13, -0.66); 1.44² + 0.13² + 0.66² = 2.0736 + 0.0169 + 0.4356 = 2.526, whose square root
is 1.59. `renders/b04where.out` has the same, 1.59.
@end

@question -0.082 0.002
**Downhill.** The same texel: the direction's y?
@hint
The difference's y over the reach.
@worked
-0.13 / 1.59 = -0.082: the ground there is higher than the lamp, so the ray goes slightly down to it.
@end

@question 242 0
**The bar.** Once shadows are in, the log reads {os|`lit: 61144 of 105840 texels`|`lit: 61142 of 105840 texels`}. Through which x is the bar filled?
@hint
Filled where x + 0.5 is below the share times 420.
@worked
{os|61144|61142} / 105840 = 0.5777; times 420 is 242.6. x + 0.5 < 242.6 holds up to x = 242. The checks read x = 239, filled,
and x = 247, empty.
@end

**Write** the ray towards the lamp in `visibility.comp`, in place of the stand-in:

- the constants `kTmin` and `kShadow` as the README gives them;
- the reach and the direction;
- a `rayQueryEXT` from the ground point with least distance `kTmin`, greatest the reach, both flags, cull mask 0xFF,
  walked to the end;
- `seen` 1 if it committed nothing, else 0;
- the colour lit as before where `seen` is 1, else the tint times `kShadow`.

@byhand
Q: Least distance 0?
A: Rays find the ground they leave, and lit ground turns shadowed in patches: the count falls to {os|30,574, 4|31,566, 3} of 8 (run b03).
Q: Greatest distance 100?
A: The hillside that faces the lamp comes out shadowed. Past the lamp, texel (131, 101)'s ray meets the ground at (1.27, 0.82, 0.78), on the hill whose top is at (1.5, 0.8), 2.84 from its start (`renders/b04where.out`). "A hillside facing the lamp sees it, past nothing" fails: 7 of 8 (run b04; Step 6 shows it).
Q: The query never walked? Started from (x, 10, z), above the texel, where the downward ray did?
A: The first commits nothing, every texel is lit, and the hill's shadow is gone (run b01). The second: nothing up there is in the way, the same (run b02). 6 of 8 on both.
Q: Without `gl_RayFlagsTerminateOnFirstHitEXT`?
A: All five stages pass (run b09): the same answer after a longer walk. Checked only by reading.

@nudge
`reach` is used twice: once to make the direction and once more. Where?

@nudge
Which committed type means "nothing in the way"?

@mine

@seen The hills cast long shadows away from the lamp, and the log ends {os|`lit: 61144 of 105840 texels`|`lit: 61142 of 105840 texels`} (`renders/steplogs.out`).

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 126
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 126a window` and `RunApps.bat 126b
window`. Both finished apps ran so here, on the course's GPU, each capture checked against its spec, with no
validation error (validation layer 1.4.357, through the framework's own messenger). The last line of each run counts
the error lines in its log; warnings are not counted:

@terminal renders/window.out

Neither app was run here on a hardware GPU. Their checks read pictures made from whole-number hashes and fixed
directions, so another GPU should come close.

@details Deeper: then try the options
App A: `--frames 1` shows the grain of sixteen rays, one layer; `--frames 8` keeps the last four. App B:
`--lamp_height 1.5` lifts the lamp above every hill, and the shadows shrink; `--lamp_x 2 --lamp_z -0.3` hangs it
between the two hills on the right.
@end

@box At work
Ray-traced ambient occlusion in a real renderer usually starts from the rasterised depth [[buffer]] rather than a camera
ray, and uses one to four rays a pixel. It hands the grain to a denoiser that averages across neighbours and across
frames, as App A's four [[layers]] do in their plain way. A game bakes a visibility map like App B's once for a lamp
that does not move.
@end

# Where this shows up next

- [Lesson 127](lesson:127) is when inline beats a pipeline.
