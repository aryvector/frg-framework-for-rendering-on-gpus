lesson: 126
title: Ray queries from a compute shader
emoji: 🌫️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 125, about ten minutes. A colleague's shadow test cuts the stripes in the wrong places. Before
you open a hint, say in which space `arrow.frag` decides where the shaft is cut.

@fixit 125a

# Before you start

@outcome
Two apps of yours on your framework, each made by compute shaders that ask ray queries, and `RunApps` checks both. App
A is nine stones on a floor under an even, overcast sky: each pixel asks one query what it sees and sixteen short ones
how much of the sky above that point is open, which is **ambient occlusion**. The counts go into an image of four
[[layers]], one a frame, the picture is their mean, and a reduction adds them all up for a bar along the bottom. App B is a
map of hills with a lamp hung among them: each texel finds the ground under it with three queries straight down, asks
one more whether the lamp is in sight, and the lit texels are counted a subgroup at a time. Measured first, on the
course's GPU, with a program in plain Vulkan: one occlusion shader with fewer and more rays, and with each of its
choices changed one at a time.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two kinds of query in one invocation {background}

Lesson 115's apps asked one ray query a pixel, or two, and coloured by what they hit. Ambient occlusion asks many, of
two kinds, all from one invocation of a compute shader. Steps 2 to 4 measure them with a program in plain Vulkan and a
small scene: a floor, and Lesson 114's arrow just above it.

- **The camera query**: from the eye through the pixel, flagged only `gl_RayFlagsOpaqueEXT`, so the traversal runs to
  the end and commits the **closest** hit. From it the shader reads the distance along the ray,
  `rayQueryGetIntersectionTEXT`, and what was hit: the [[instance]]'s custom index (in Steps 2 to 4, 0 the floor and
  1 the arrow) and the geometry index, `rayQueryGetIntersectionGeometryIndexEXT` (0 the arrow's head and 1 its shaft);
  each asked of the committed intersection, with `true` as the second argument (Lesson 125, Step 1). No hit: the sky.
- **Sixteen occlusion queries**, from the hit point, the eye plus the direction times that distance, in directions
  spread over the hemisphere above it, each only a short distance long, the **radius** (0.3 in Steps 2 to 4), and ended at its first hit. The
  fraction that found nothing is how open the point is; the colour is the base colour times it.

@figure passes

The directions are **cosine-weighted**: more of them near the normal than near the floor, as light from an even sky
arrives. They are **stratified**, ray `i` of 16 in its own sixteenth of one coordinate and a van der Corput number (`i`'s bits reversed, read as a
fraction) in the other, and **rotated** at each pixel by a hash of the pixel, so neighbouring pixels sample different directions.

@figure hemisphere

## Step 2 · Measured: the frame, and the number of rays {background}

The floor, a square 2.6 wide at z -0.6; Lesson 114's arrow, two geometries, scaled by 2 and [[moved]] to (0.3, 0.35, -0.5),
0.1 above it, and stored first in the top level, so that its place there, 0, is not its custom index, 1; 128 by 128;
and for comparison the same frame from 1,024 rays a pixel. The shader is `renders/part1/shader.comp`, the program
`renders/measure126.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, measured with the
validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), and the file's last line names the
layer. `layer: nothing` under a case means that the layer reported no error to this program's messenger, which listens
to errors only. `open floor` counts the pixels that are exactly the grey of floor with every ray open,
(153, 153, 153):

@terminal renders/make.out 1-10

@image 126-right.png,126-four.png Left: sixteen rays a pixel. Right: four.

The **mean** brightness, (r + g + b) / 3 over every pixel, the measure of `RunApps`' mean check, is 0.563 for 4, 16 and 64 rays alike: fewer rays add
grain, not darkness. The grain is the root mean square difference from 1,024 rays, over every pixel and channel, in
steps of 1/255: 5.1 at 4 rays, 1.9 at 16, 0.6 at 64.
Four times the rays cut it by more than the half that independent random rays would give, as stratified directions
should; no case here measures unstratified ones.

A single pixel near the arrow is an estimate, and [[moves]] with the directions. The same shader with 56 different rotations, its own and 55 others (`renders/rotations.out`): the pixel (45, 54) came out 76, 86, 96 or 105, of 255 (on the floor red, green and blue are equal), and 92 from 1,024 rays; the head, the shaft, the open floor and the sky came out the same every time. The middle line below is a square of floor away from the arrow, (72, 72) to (88, 88), and its spread, the standard deviation of its pixels' brightness: at the radius 0.3 it was one even colour in every rotation, spread 0.0000; at a radius of 100 never, with 13 to 32 of its 256 pixels darker than open floor's 153 (Step 4).

@terminal renders/rotations.out 58-60

And over every rotation at once: the pixel's own ray traced with 16,384 rotations spread evenly over the unit square
(`renders/sweep.out`). With sixteen rays it never came out more than 30 levels from the 92 of 1,024 rays, that is
outside 62 to 122; with four rays it did, for 2.8 per cent of rotations. Sixteen is a count whose answer a single pixel
can be trusted with; App A takes sixteen a frame and averages four frames.

@terminal renders/sweep.out 1-5

## Step 3 · Measured: rays that start on their own surface {background}

@terminal renders/make.out 11-13

@figure tmin

@image 126-tmin.png The occlusion rays with tmin 0: speckles over the floor and the arrow.

With a `tmin` of 0, an occlusion ray can count the [[surface]] it starts on as a hit: the hit point is the camera ray's
eye plus its direction times the distance, on the [[surface]] to within a rounding, and the triangle under it is at
distance 0. Open floor turned speckled, the arrow too, and the mean fell from 0.563 to 0.533, every speckle darker.
The validation layer reported no error to the program's messenger (`layer: nothing` under case 4): a ray that finds the [[surface]] it starts on is legal.

## Step 4 · Measured: three more choices {background}

@terminal renders/make.out 14-28

@image 126-fixed.png,126-radius.png Left: the same four directions at every pixel. Right: a radius of 100.

Without the rotation, every pixel shot the same four directions, and the darkening came out as sharp copies of the
arrow, one a direction, instead of grain: the error from 1,024 rays rose from 5.1 to 6.4, and the mean barely [[moved]],
0.560. A radius of 100 let rays from far across the floor reach the arrow: 9,392 pixels of open floor instead of 10,089.

The camera's ray ended at its first hit gave the same frame here, with the arrow stored first and with the floor stored
first. That is not a rule: the specification (Vulkan-Docs 1.4.357, the chapter on ray traversal) says "Unless the ray was traced with the TerminateOnFirstHitKHR ray flag,
the implementation must track the closest confirmed hit", and with it, "once the first hit is confirmed, the ray trace
is terminated", whichever hit the traversal found first. A camera ray needs the closest, and App A shows why: there
the GPU did reach the floor behind a stone first, and the stone's underside came out as that floor (Step 6, run a12).

## Step 5 · Two apps: pebbles, and a lamp over hills {background}

Steps 1 to 4 measured one occlusion shader with a program in plain Vulkan. Now two apps of yours each ask ray queries
from compute shaders, on your framework. Both build their acceleration structures with Lesson 118's
`BuildBottomLevel` and `BuildTopLevel`: building is Lessons 114 to 118's subject, and asking is this one's.

**App A, pebbles in an even sky.** Nine round stones on a floor 24 across, one of them held 0.1 above it. Two bottom
levels, a plane and a sphere, and ten [[instances]] in one top level: the floor with custom index 0, then the nine
stones with custom index 1, each the sphere scaled by its radius. `ao.comp` does what Step 1 described, with three
changes from the measured shader. A stone is round, so the hemisphere is about each point's own normal: up for the
floor, away from the centre for a stone, and two directions across the normal turn the hemisphere's directions to
stand on it. The radius is 0.5, for stones of 0.13 to 0.6. And the answer is not a colour but a count, 0 to 16, written
into an **ambient-occlusion buffer**: one image of whole numbers with four array [[layers]], one written each frame, each
frame's rays turned by its own rotation. The picture is the mean of the [[layers]] written so far: after four frames, 64
rays a pixel at the cost of 16 a frame. That is the job of [Lesson 48](lesson:48)'s image of [[layers]] with a view of
each. A reduction, [Lesson 58](lesson:58)'s tree in shared memory, adds every count of every layer into one number,
and the picture is drawn as clay, with a bar along the bottom as long as the picture's mean openness.

@figure layers

**App B, a lamp over hills.** A map, seen from straight above, of five hills, and a lamp hung among them at a height of
0.75, below the tops of the two tallest, 0.93 and 0.82 high (`renders/b04where.out`). The terrain is one mesh of 51,200 triangles in one bottom level. One invocation a texel of the
map: three ray queries straight down find the ground under the texel and one texel on in x and in z, which gives the
ground's height and its slope; one more, from the ground towards the lamp, says whether a hill is in the way. Lit
ground is coloured by its height and how squarely it faces the lamp, ground in shadow keeps a blue share of its colour,
and contour lines come from the three heights. The lit texels are counted on the GPU, a subgroup at a time
([Lesson 62](lesson:62)), and a bar over the map's first rows shows their share. The map is 420 by 252, and neither is
a multiple of the group's 8 ([Lesson 56](lesson:56)): an invocation past the edge must neither draw nor count.

@figure probes

@image 126-reference-a.png,126-reference-b.png The two finished apps, as `RunApps` captures them: App A, 400 by 250 after four frames, and App B, 420 by 252.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` said is in `renders/appvariants.out`, without the Why and Hint paragraphs under a failed check, and with the
first ten lines of each run's log that hold an error, a warning or the layer's words; measured with the validation
layer 1.4.357 on lavapipe, through the framework's own messenger, which lets a reported call go on: the run fails at
its end, on the count of errors). A run named a.. changes
App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 126 | the occlusion rays' tmin 0 | stage 5, 2 of 9 | the open floor speckled and darker: rays find the [[surface]] they leave |
| a02 | 126 | a radius of 100 | stage 5, 4 of 9 | the band beyond every stone's radius not one even colour |
| a03 | 126 | the same directions at every pixel, every frame | stage 5, 8 of 9 | neighbouring pixels count the same rays: spread 0.0000 where grain is expected |
| a04 | 126 | the rotation by the pixel only: the same directions every frame | stage 5, 8 of 9 | four [[layers]] alike: the grain of 16 rays |
| a05 | 126 | no occlusion rays: every ray counted open | stage 5, 6 of 9 | every ray open: a flat picture |
| a06 | 126 | the occlusion rays started from the eye, not the hit point | stage 5, 6 of 9 | nothing near the eye: every ray open, a flat picture |
| a07 | 126 | the occlusion queries never walked: no `rayQueryProceedEXT` | stage 5, 6 of 9 | every occlusion query commits nothing: a flat picture |
| a08 | 126 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
| a09 | 126 | a stone's normal taken as the floor's, up | stage 5, 6 of 9 | the stones' faces dark: half of each hemisphere inside the stone |
| a10 | 126 | a stone's normal pointing in, towards its centre | stage 5, 7 of 9 | the stones' faces dark |
| a11 | 126 | the floor told from a stone by the instance [[id]] | stage 3 | "The floor is told from a stone by the custom index" |
| a12 | 126 | the camera's ray ended at its first hit | stage 5, 8 of 9 | the floating stone's underside shows the floor behind it |
| a13 | 126 | the directions uniform over the hemisphere, not cosine-weighted | stage 5, 8 of 9 | the gap under the floating stone lighter: more rays leave sideways |
| a14 | 126 | four rays a pixel | stage 5, 8 of 9 | the grain of 16 rays over four frames |
| a15 | 126 | each ray's second number a hash, not the van der Corput sequence | passes, 9 of 9 | more grain, inside the check: spread 0.0371 where the app as written has 0.0252 and the check allows 0.0385 |
| a16 | 126 | the occlusion rays without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 9 of 9 | none |
| a17 | 126 | the camera's committed intersection read without the test for a hit | passes, 9 of 9 | none: the floor fills the [[view]] |
| a18 | 126 | the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| a19 | 126 | the device without `rayQuery` | stage 4 | a validation error at the shader's module |
| a20 | 48 | every layer's view of layer 0 | stage 5, 2 of 9 | [[layers]] 1 to 3 never written: wrong everywhere |
| a21 | 48 | the image's own view, all four [[layers]], bound for writing | stage 4 | a validation error at each frame's dispatch of `ao.comp`: a 2D array view for a 2D image |
| a22 | 48 | the [[layers]]' views of type `VK_IMAGE_VIEW_TYPE_2D_ARRAY` | stage 4 | a validation error at each frame's dispatch of `ao.comp`: a 2D array view for a 2D image |
| a23 | 48 | the image made with one layer | stage 4, exit code 1 | `ImageView::Create` refuses the view of layer 1; `Setup` fails |
| a24 | 48 | the clay picture reads layer 0 only | stage 5, 8 of 9 | the grain of one [[layer]] |
| a25 | 48 | the image made `R32_SFLOAT`, not `R32_UINT` | stage 4 | two validation errors a frame, one for binding 0 and one for binding 2: a float image where the shaders declare unsigned ones |
| a26 | 48 | the buffer never [[moved]] to `GENERAL` | stage 4 | a validation error at the first submit: the buffer is not in `GENERAL` |
| a27 | 58 | no `barrier()` at the end of each step of the tree | stage 5, 8 of 9 | the bar filled only through x = 71 |
| a28 | 58 | no `barrier()` between writing the values and the tree | passes, 9 of 9 | none |
| a29 | 58 | an invocation past the edge returns before the [[barriers]] | stage 5, 8 of 9 | the bar filled only through x = 358 |
| a30 | 58 | an invocation past the edge brings every ray open, not 0 | stage 5, 8 of 9 | the bar filled through x = 383, too long |
| a31 | 58 | the strides from 64, not 128 | stage 5, 8 of 9 | the bar filled only through x = 191 |
| a32 | 58 | the reduction's groups rounded down | stage 5, 8 of 9 | the bar filled only through x = 358: the last rows never added |
| a33 | 58 | the mean divided by the invocations dispatched, not the pixels | stage 5, 8 of 9 | the bar filled only through x = 365 |
| a34 | 58 | the group's sum stored, not added with `atomicAdd` | stage 5, 8 of 9 | the bar filled through x = 0 alone: one group's sum |
| a35 | 58 | the total not cleared each frame | stage 5, 8 of 9 | the bar the whole width: four frames' sums |
| a36 | 58 | no barrier between the clear and the reduction | stage 4 | "READ_AFTER_WRITE hazard detected" at the reduction |
| a37 | 58 | no barrier between the trace and the reduction | stage 4 | "READ_AFTER_WRITE hazard detected" at the reduction |
| a38 | 58 | no barrier between the reduction and the picture | passes, 9 of 9 | none |
| b01 | 126 | the query towards the lamp never walked | stage 5, 6 of 8 | every texel lit: no shadows |
| b02 | 126 | the ray towards the lamp started where the downward ray did | stage 5, 6 of 8 | every texel lit: no shadows |
| b03 | 126 | the ray towards the lamp with tmin 0 | stage 5, 4 of 8 | lit ground shadowed in patches |
| b04 | 126 | the ray towards the lamp going on past it, to 100 | stage 5, 7 of 8 | two hillsides that face the lamp in shadow |
| b05 | 126 | the direction towards the lamp not normalised | stage 5, 4 of 8 | the shading wrong: the cosine times the distance |
| b06 | 126 | the normal's cross product the other way round: it points down | stage 5, 4 of 8 | every slope faces away from the lamp |
| b07 | 126 | the downward rays started at height 0.5, below the hilltops | stage 5, 6 of 8 | the hilltops black: no ground found |
| b08 | 126 | the lamp pushed as (x, z, height), not (x, height, z) | stage 5, 2 of 8 | the lamp drawn elsewhere, and every shadow [[moved]] |
| b09 | 126 | the ray towards the lamp without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 8 of 8 | none |
| b10 | 126 | the downward query's distance read without the test for a hit | passes, 8 of 8 | none: there is always ground |
| b11 | 126 | the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| b12 | 62 | every lane adds its subgroup's sum: no `subgroupElect` | stage 3 | "One lane of each subgroup adds its subgroup's count" |
| b13 | 62 | `subgroupAdd` called inside the `subgroupElect` branch | stage 5, 7 of 8 | the count an eighth: the bar too short |
| b14 | 62 | `subgroupInclusiveAdd`, not `subgroupAdd` | stage 5, 7 of 8 | the count an eighth: the bar too short |
| b15 | 62 | no subgroup operation: every lane adds its own 0 or 1 | stage 3 | "Each subgroup adds up its lit texels in one operation" |
| b16 | 62 | the subgroup's sum added with `+=`, not `atomicAdd` | stage 3 | "The counts are added to the total atomically" |
| b17 | 62 | the count not cleared each frame | stage 5, 7 of 8 | the count doubled by the second frame: the bar too long |
| b18 | 62 | no barrier between the clear and the count | stage 4 | "READ_AFTER_WRITE hazard detected" at the dispatch |
| b19 | 62 | the device's subgroup operations compared for equality with the two needed, not with `Contains` | stage 4, exit code 1 | the GPU refused: `Setup` fails |
| b20 | 56 | the group counts rounded down | stage 5, 5 of 8 | the last columns and rows never written; the count short |
| b21 | 56 | no test of the map's size in the shader | stage 5, 7 of 8 | the same map; texels past the edge counted: the bar too long |
| b22 | 56 | the texel from `gl_LocalInvocationID` | stage 5, 1 of 8 | every group writes the same 8 by 8 texels |
| b23 | 56 | the groups worked out for 16 by 16 | stage 5, 2 of 8 | a quarter of the map written |
| b24 | 56 | the texel's world position from its corner, not its centre | passes, 8 of 8 | none |
| b25 | 126 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |

The lessons are those each mistake belongs to: this lesson's (126), and the older ones the apps use (48 and 58 in App
A, 62 and 56 in App B).

Four of them, as `RunApps` captured them. In App A, the same sixteen directions at every pixel and every frame: the
darkening comes out as sharp, overlapping copies of each stone's shadow instead of grain (run a03); and the directions spread evenly over
the hemisphere instead of cosine-weighted: the gap under the floating stone is lighter, since more rays leave sideways
through it (run a13):

@image 126-a03-no-rotation.png,126-a13-uniform-hemisphere.png Left: App A with no rotation (run a03). Right: with directions uniform over the hemisphere (run a13).

In App B, the ray towards the lamp going on past it: two hillsides that face each other across the lamp each put the
other in shadow, 454 texels in two patches, near texel (128, 100) and near (290, 174) (run b04;
`renders/b04where.out`); and the group counts rounded down: the last four columns and the last four rows are never
written, and show whatever the map's memory held (run b20):

@image 126-b04-shadow-past-lamp.png,126-b20-groups-rounded-down.png Left: App B with the ray towards the lamp going on to 100 (run b04): look near (128, 100), up and to the left of the lamp, and near (290, 174), down and to its right. Right: with the group counts rounded down (run b20): look at the right edge and the bottom edge.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4.

Eight mistakes pass, each for a reason measured and said where the code is written: the second number of each ray from a hash instead of `bitfieldReverse` (a15: more grain, a spread of 0.0371 against 0.0252, inside the check's 0.0385, Step 13); the occlusion rays and the ray towards the lamp without their first-hit flag (a16, b09: the same answer after a longer walk, Steps 13 and 20); the camera's and the downward queries read without the test for a hit (a17, b10: the floor fills App A's view, and the terrain is under every texel of App B's map, Steps 11 and 17); no `barrier()` before the tree (a28: undefined behaviour that this GPU runs right, Step 14); no barrier between the reduction and the picture (a38: the layer reported nothing, Step 14); and the texel's point at its corner (b24: half a texel [[moves]] no pixel a check reads past its tolerance, Step 17).

# Part 2 · Where the code goes

## Step 7 · Two apps, six files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/126a/Source/` (new) | `main.cpp`, `Pebbles.hpp`, `Pebbles.cpp`, `Shaders/ao.comp`, `Shaders/clay.comp`, `Shaders/average.comp` | 8 to 14 |
| `Apps/126b/Source/` (new) | `main.cpp`, `Beacon.hpp`, `Beacon.cpp`, `Shaders/visibility.comp`, `Shaders/bar.comp` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Both READMEs give their main shader's first lines: the bindings and push constants are
the contract between a shader and its app, and the constants are the numbers the checks read the picture by. App B's
README also gives the terrain's height, a sum of five bumps and a swell: the checks read the map to the texel, and this
lesson is about asking a scene, not about making one.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 48](lesson:48) (one image of four array [[layers]], a 2D view of each made with
  `ImageView::Create`, and the image's own view of all four) and [Lesson 58](lesson:58) (a tree in shared memory, a
  `barrier()` at every step, invocations past the edge that bring 0, one atomic a group).
- App B uses [Lesson 62](lesson:62) (the device asked what its subgroups can do; a subgroup's count in one
  `subgroupAdd`, and one lane, `subgroupElect`, adding it with one atomic) and [Lesson 56](lesson:56) (a map whose
  sides are not multiples of the group, the counts rounded up, and invocations past the edge that return).

`RunApps 126` runs both apps, App A and then App B, each through the five stages; `RunApps 126a` runs only App A. Run
`RunApps.bat 126a` (Linux: `./RunApps.sh 126a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Pebbles.hpp` and `Pebbles.cpp`. The class
`Apps::Pebbles` makes a device that can build acceleration structures and ask ray queries, and each frame clears the
whole target to the clay's lightest colour and leaves it in the layout the framework expects. Its result: a captured
frame of one colour (seen from Step 11 on: until then `RunApps` stops at stage 3, which looks for the shader). A GPU without one of the three extensions or the three features is not chosen, and a device that
cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21). `Setup` is named steps given to `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11), which runs them in order and returns the first failure, or success: a
   `Result<void>`.
2. **Three extensions, three features.** Lesson 115's apps asked for the same, for the same reasons
   ([Lesson 115](lesson:115#step-8), Step 8): `VK_KHR_acceleration_structure` for the structures and their builds,
   `VK_KHR_ray_query` for the queries, and `VK_KHR_deferred_host_operations`, which the first requires. An extension
   enabled is not its feature on: `accelerationStructure`, `rayQuery`, and Vulkan 1.2's `bufferDeviceAddress`, since
   every input of a build is named by an address. A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16)
   collects them, each setter returning the set, and `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) chooses
   a GPU that has them all and makes the device, returning a `Result<void>`.
3. **A queue that computes.** The queries run in compute shaders: `ComputeOperations()` asks for a queue family that
   can dispatch. Drawing (graphics operations), on by default, stays
   asked for: Step 12's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   (0.95, 0.91, 0.85), the colour of clay that every ray leaves; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Pebbles.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Pebbles`.
2. `Pebbles.hpp`: the class `Pebbles`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides `Setup` and `ExecuteIteration`.
3. `Pebbles.cpp`: the constructor passes the name `"Pebbles"` and a one-line brief to `App`.
4. In an unnamed namespace, a constant `kClay`, a `VkClearColorValue` of `0.95f`, `0.91f`, `0.85f` and `1.f`.
5. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayQuery` of
   `VkPhysicalDeviceRayQueryFeaturesKHR` and `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`; return
   `CreateDevice()` given that set, moved in.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `kClay`, over its one level and one
   layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Pebbles`, derived from `FRG::Framework::App`, in `Source/Pebbles.hpp` and `Source/Pebbles.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features | the app builds structures and its shaders ask queries. Measured without `rayQuery`: the layer reports the shader's module, "SPIR-V Capability RayQueryKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)", and stage 4 stops (`renders/appvariants.out`, run a19). Lesson 115, Step 6 measured the device without `accelerationStructure`, without `bufferDeviceAddress` and without `VK_KHR_deferred_host_operations`: stage 4 stops each time (its runs a08, a11 and a10). The other two extensions left out: checked only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/ao.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 115's Step 8 made the same device; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`Require` takes a pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set
returns the set, so the seven calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its
setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Pebbles>(argc, argv)

Pebbles(): App("Pebbles", "Stones on a floor in an even sky: ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray query)
                  .Require(accelerationStructure)
                  .Require(rayQuery)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kClay, the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · Two meshes, ten instances {think}

@job
A step of `Setup`, `"scene"`, and the function it calls, `BuildScene`: two bottom levels, the floor and a stone, and a
top level of ten [[instances]]: the floor, then the nine stones of the README's table. Its result: three
`RayTracing::AccelerationStructure`s kept as members, and a log line with the top level's size. A mesh the build cannot
read, or an [[instance]] `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails comes back as
it was.

@idea
1. **A mesh where a build can read it.** `Common::MakePlane(1, 1)`, a square of side 1 in the xz plane, and
   `Common::MakeSphere(1, 64, 32)`, of radius 1. A build reads each by address, so its vertices and indices go into
   `HostBuffer`s ([Lesson 15](lesson:15#step-19), Step 19: a `Result` of a `Buffer`) with the usages build input, read
   only, and shader device address, and each is asked for its `DeviceAddress()` ([Lesson 15](lesson:15#step-18),
   Step 18: a `Result` of the address). They are needed only during the
   build, which is waited for: locals of the function.
2. **The description, checked.** `TriangleMeshDesc` gives the two addresses, the counts and the stride: a `Vertex3D`
   is 32 bytes, its position the first 12. `ValidateTriangles` lists what a build would refuse, and
   `DescribeTriangles` turns it into a geometry and its range ([Lesson 114](lesson:114#step-8), Step 8).
3. **One call a level.** `BuildBottomLevel` and `BuildTopLevel` ([Lesson 118](lesson:118#step-10), Step 10) ask the
   sizes, make the storage and the scratch, record the build and its barrier, and wait: what Lesson 115's apps wrote by
   hand. Each returns a `Result` of an `AccelerationStructure`, which owns its buffer and destroys itself, so no `Cleanup` is
   needed. `MoveInto` ([Lesson 10](lesson:10#step-35), Step 35) moves a `Result`'s value into a member and returns
   `Ok()`, or returns the failure.
4. **Ten records.** `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs each: its transform, column by
   column as glm keeps it; its custom index, 0 for the floor and 1 for a stone, the number `ao.comp` reads to choose
   the normal; and its bottom level's address. A stone is the sphere scaled by its radius, then [[moved]] to rest on the
   floor: its centre at y = radius, plus 0.1 for the one held above the floor.

@plan
1. `Pebbles.hpp`: a private function `BuildScene`; members `floor_`, `stone_` and `scene_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `Pebbles.cpp`: in the unnamed namespace, `kFloor` and `kStone`, `0u` and `1u`; a struct `StoneDesc` of four floats,
   `x`, `z`, `radius` and `lift`; an array `kStones` of the README's nine rows, in its order.
3. `Setup`: a second step, `"scene"`, that calls `BuildScene()`.
4. `BuildScene`: a lambda that takes a `Common::Mesh`, a name and the member to fill. It makes two `HostBuffer()`s of
   the vertices and the indices with the usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`
   and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, asks each for its `DeviceAddress()`, and returns any failure.
5. In it, a `TriangleMeshDesc`: the two addresses, the vertex count, a stride of the size of `Common::Vertex3D`, the
   index count. If `ValidateTriangles()` lists a problem, return `Failed()` with `ErrorCode::InvalidArgument` and the
   first. Return `BuildBottomLevel()` of `DescribeTriangles()` of it, moved into the member.
6. Call the lambda for `MakePlane()` of `1.f` and `1u`, then for `MakeSphere()` of `1.f`, `64u` and `32u`.
7. A second lambda that makes an `AsInstanceDesc` from a matrix, a structure and a custom index, gives it to
   `MakeInstance()`, and keeps the record in a vector, saying whether it was made.
8. The floor first: scaled by `24.f`, `kFloor`. Then each stone: scaled by its radius, then moved to its x, its radius plus
   its lift, its z (the product translate times scale), `kStone`. Any refusal: `Failed()` with `ErrorCode::InvalidArgument`.
9. `BuildTopLevel()` of the records, moved into `scene_`; log the line the README gives, with the top level's `Size()`.

@rules
the floor stored first with custom index 0, the stones with custom index 1 | `ao.comp` chooses the normal by the custom index: up for 0, away from the centre for any other. Stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`; the floor's place in the top level is 0 as well, so the [[instance]] [[id]] would draw the same picture, and stage 3 is what stops it (run a11).
a stone: the sphere scaled by its radius, then moved to (x, radius + lift, z) | each rests on the floor, the seventh 0.1 above it; the checks read the shadows those places give, and "The floor under the floating stone is dark" reads the gap.
the floor scaled by 24 | the camera sees floor everywhere, out to the top of the picture: no pixel shows the sky. Checked only by reading it.
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes; Lesson 115 measured a stride of 12 on these meshes: the stones become splinters.

@checks Still stage 3.

@hint
`std::copy_n(glm::value_ptr(place), 16, desc.transform.begin())` copies a `glm::mat4` column by column into an
`AsInstanceDesc`. `glm::translate(one, ...) * glm::scale(one, ...)` scales first and moves second: read a product from
the right. `BuildBottomLevel` takes a span of geometries, `std::span(&triangles, 1u)` for one.

@pseudo
bottom(mesh, name, out):
    vertices = HostBuffer(mesh.vertices, usage); indices likewise
    addresses of both                       (each failure: return it)
    desc = TriangleMeshDesc: addresses, counts, stride sizeof(Vertex3D)
    if ValidateTriangles(desc) not empty: Failed(InvalidArgument, ...)
    return BuildBottomLevel(..., span(&DescribeTriangles(desc), 1),
                            name) into out
bottom(MakePlane(1, 1), "floor", floor_)
bottom(MakeSphere(1, 64, 32), "stone", stone_)
add(place, mesh, customIndex): AsInstanceDesc of them; MakeInstance;
    keep the record; return whether it was made
add(scale(24), floor_, kFloor)
for each stone s: add(translate(s.x, s.radius + s.lift, s.z)
                      * scale(s.radius), stone_, kStone)
BuildTopLevel(records) into scene_; log its size

@mine

@seen Still stage 3: the shader is Step 11's. The new step runs first at Step 11; its log line is then in
`Output/RunApps/Pebbles.log`: `the scene: 9 stones on a floor, a top level of 1776 bytes`.

## Step 10 · The buffer of four layers, a view of each {think}

@job
A step of `Setup`, `"images"`, and its function, `MakeImages`: the ambient-occlusion buffer, an image of the target's
size, `R32_UINT`, with four array [[layers]] and storage usage; a 2D view of each layer; the buffer [[moved]] once to
`GENERAL`; then the picture, `R8G8B8A8_UNORM`, storage and transfer source; and the total, one `uint32_t` in a host
buffer, storage and transfer destination. A view the image cannot have, or any failure to make one, comes back from
`Setup` as it was.

@idea
1. **A count, not a colour.** What a pixel's sixteen rays found is a whole number, 0 to 16. Kept as one, it adds up
   exactly in Step 14's reduction, and the colour is decided once, by `clay.comp`. `R32_UINT` is a format every GPU can
   use as a storage image. An `ImageBuilder` ([Lesson 26](lesson:26#step-16), Steps 16 and 19) describes an image
   setter by setter, and its `Build` returns a `Result` of an `Image`.
2. **One image of four [[layers]].** Four frames' answers are four images of one size and format, so they are one image of
   four array [[layers]] ([Lesson 48](lesson:48#step-1), Step 1). Frame f writes layer f % 4; the picture is the mean
   of the [[layers]] written so far.
3. **A view of each layer.** The shader that writes declares a plain 2D image. `ImageView::Create`
   ([Lesson 48](lesson:48#step-12), Step 12) makes a view of one layer: type `VK_IMAGE_VIEW_TYPE_2D`, colour, mip 0,
   one level, layer k, one layer. It judges the view against the image's description first (`ImageViewProblems`,
   [Lesson 48](lesson:48#step-10), Step 10), so the builder's `Desc()` is kept. The image's own view, made with it, sees
   all four [[layers]] as a 2D array: what the readers use.
4. **`GENERAL`, once.** A storage image is used in `GENERAL`. The buffer is written and read every frame and never
   leaves it, so one transition in `Setup`, through `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16: it records into
   a command buffer of the pool given, submits, waits, and returns a `Result<void>`), is enough.
5. **The picture and the total.** With a window the target is a swapchain's `B8G8R8A8_UNORM` image, made without
   storage usage ([Lesson 37](lesson:37#step-16), Step 16), so `clay.comp` draws into an image of the app's own,
   blitted onto the target, as in Lesson 115. The total is one number, cleared each frame by
   `vkCmdFillBuffer`, which needs transfer-destination usage.

@plan
1. `Pebbles.hpp`: a public constant `kLayers`, a `uint32_t` known at compile time, `4u`; a private function `MakeImages`; members
   `occlusionDesc_` (a `Resources::ImageDesc`), `occlusion_` and `picture_` (each an `std::optional` of
   `Resources::Image`), `layer_` (an `std::array` of `kLayers` `std::optional` of `Resources::ImageView`), `total_` (an
   `std::optional` of `Resources::Buffer`).
2. `Setup`: a step `"images"` after `"scene"`.
3. `MakeImages`: an `ImageBuilder`: the target's width and height, `VK_FORMAT_R32_UINT`, `SetArrayLayers()` of
   `kLayers`, usage `VK_IMAGE_USAGE_STORAGE_BIT`, the name `"occlusion"`. Keep its `Desc()`; build it into
   `occlusion_`, returning a failure.
4. For k from 0 to 3: an `ImageViewDesc` of type `VK_IMAGE_VIEW_TYPE_2D`, range colour, mip 0, one level, layer k, one
   layer, and a name; `ImageView::Create()` with the device, the buffer's `Handle()`, the kept description and it, into
   `layer_` of k, returning a failure.
5. `ImmediateSubmit()` through `SetupPool()` of one `TransitionImage()` of the buffer from `VK_IMAGE_LAYOUT_UNDEFINED`
   to `VK_IMAGE_LAYOUT_GENERAL`, returning a failure; log the README's line.
6. The picture: an `ImageBuilder` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, usage
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, into `picture_`.
7. The total: `HostBuffer()` of one `uint32_t`, `0u`, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and
   `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, named `"total"`, into `total_`.

@rules
the buffer `R32_UINT`, 4 [[layers]], usage storage | the shaders declare `r32ui` images. Measured `R32_SFLOAT`: the layer reports twice a frame, for binding 0 and for binding 2, that the image "requires UINT component type, but bound descriptor format is VK_FORMAT_R32_SFLOAT", 8 errors in the 4 frames, and stage 4 stops (run a25). With one layer, `ImageView::Create` refuses the view of layer 1, "the view starts at layer 1; the image has 1", and `Setup` ends (run a23).
each layer's view of type `VK_IMAGE_VIEW_TYPE_2D`, of its own layer | `ao.comp` declares a `uimage2D`. Measured as `2D_ARRAY` views: the layer reports at each frame's dispatch of `ao.comp` that the view type "is VK_IMAGE_VIEW_TYPE_2D_ARRAY but the OpTypeImage has (Dim = 2D) and (Arrayed = 0)", 4 errors in the 4 frames, and stage 4 stops (run a22). Every view of layer 0: each frame overwrites layer 0, [[layers]] 1 to 3 are never written, and the picture is wrong everywhere: 2 of 9 (run a20).
`occlusionDesc_` kept from the builder | `ImageView::Create` judges a view against the image's description (Lesson 48, Step 12).
the buffer [[moved]] from `UNDEFINED` to `GENERAL` in `Setup`, and kept there | the shaders use it in `GENERAL`, the layout the sets name. Measured without the move: at the first submit the layer reports that the command buffer "expects" each layer "to be in layout VK_IMAGE_LAYOUT_GENERAL", and stage 4 stops (run a26).
the picture: storage and transfer source; the total: storage and transfer destination | `clay.comp` writes the picture and the blit reads it; `average.comp` adds into the total and `vkCmdFillBuffer` clears it. Checked only by reading it.

@checks Still stage 3.

@hint
`ImageView` and `ImageViewDesc` are in `Resources/ImageView.hpp`, `ImmediateSubmit` in `Commands/Command.hpp`. Make
the `ImageBuilder`, call its setters, take `Desc()`, then `Build`: one expression would leave nothing to take the
description from. An `ImageViewDesc`'s `range` is a `VkImageSubresourceRange`: aspect, first level, level count, first
layer, layer count.

@pseudo
MakeImages:
    occlusion = ImageBuilder: target's size, R32_UINT, kLayers layers,
                usage STORAGE, name "occlusion"
    occlusionDesc_ = occlusion.Desc(); Build into occlusion_
    for k in 0 .. kLayers - 1:
        view = ImageViewDesc: 2D, range (colour, mip 0, 1 level, k, 1 layer)
        ImageView::Create(Device(), occlusion_.Handle(), occlusionDesc_,
                          view) into layer_[k]
    ImmediateSubmit: TransitionImage(occlusion, UNDEFINED -> GENERAL)
    log "the occlusion buffer: 4 layers of W x H counts"
    picture_ = ImageBuilder: target's size, R8G8B8A8_UNORM,
               STORAGE | TRANSFER_SRC, "picture"; Build
    return HostBuffer({0}, STORAGE_BUFFER | TRANSFER_DST, "total")
           into total_

@mine

@seen Still stage 3.

## Step 11 · The shader: what each pixel sees {think}

@job
`Source/Shaders/ao.comp`, new, in its first form. One invocation for each pixel: a ray from the eye through the
pixel's centre, walked to the closest hit; from the hit, the point and its normal. The count it stores in this frame's
layer is a stand-in for now: 16 where the camera sees nothing, else as many of the 16 as the normal faces straight up,
16 times its y, rounded. Inputs: this frame's layer at binding 0, the top level at binding 1, the push constants
`frame` and `layers`. Step 13 replaces the stand-in with the occlusion rays.

@idea
1. **The contract.** Version 460 and `GL_EXT_ray_query`, as Lesson 115's shaders; the layer as an `r32ui`
   `uimage2D`; the top level as an `accelerationStructureEXT`; two `uint`s of push constants. The README gives these
   lines and the constants.
2. **A pinhole.** As Lesson 115's App B ([Lesson 115](lesson:115#step-16), Step 16): `forward` from the eye to the
   point it looks at, `right` across it and the world's up, and the camera's `up` across those two; the pixel's centre
   from -1 to 1, x times the aspect, y subtracted, since rows run down.
3. **The closest hit.** `gl_RayFlagsOpaqueEXT` and nothing else, so the traversal runs to the end and keeps the
   nearest hit (Step 4). `rayQueryProceedEXT` until it returns false, then the committed intersection: its type, its
   distance t, its custom index.
4. **The hit, and its normal.** The point is the eye plus t times the direction. The floor's normal is up. A stone is
   the unit sphere scaled and [[moved]], so its centre is where the transform sends the origin: the fourth column of
   `rayQueryGetIntersectionObjectToWorldEXT`, a `mat4x3`: four columns of three. The normal points from that centre to the hit point.
5. **A stand-in count.** Light from straight overhead: 16 times the normal's y, no lower than 0, rounded. The floor
   gets 16 and a stone is shaded from its top down, which shows the normals are right before any occlusion ray is
   sent.

@plan
1. The contract, as the README gives it: version 460; `GL_EXT_ray_query`, `require`; local size 8 by 8; the layer, an
   `r32ui` `writeonly` `uimage2D` at set 0, binding 0; the top level at binding 1; a `push_constant` block of two
   `uint`, `frame` and `layers`.
2. The README's constants: `kEye`, `kLookAt`, `kTanHalf`, `kFloor` and `kSamples`.
3. `main`: the pixel from `gl_GlobalInvocationID`; the size from `imageSize()`; an invocation outside it returns.
4. `forward`, `right`, `up`, the pixel's centre from -1 to 1, the aspect and the direction, as the README gives them.
5. A query: `rayQueryInitializeEXT()` with the top level, `gl_RayFlagsOpaqueEXT`, `0xFF`, `kEye`, `0.001`, the
   direction and `100.0`; `rayQueryProceedEXT()` until it returns false.
6. If the committed type is not `gl_RayQueryCommittedIntersectionTriangleEXT`: store `kSamples` and return.
7. `t` from `rayQueryGetIntersectionTEXT()` of the committed intersection; the hit, `kEye` plus `t` times the
   direction.
8. The normal starts as up; if `rayQueryGetIntersectionInstanceCustomIndexEXT()` of the committed intersection is not
   `kFloor`, it is `normalize()` of the hit less the fourth column of `rayQueryGetIntersectionObjectToWorldEXT()`.
9. For now: `imageStore()` of `kSamples` times the normal's y, no lower than `0.0`, plus `0.5`, as a `uint`.

@rules
== The contract
the file's first lines and its constants as the README gives them | Step 12's set and push constants match the declarations, and the checks read the picture these numbers give. Measured at `#version 450`: stage 3 stops on "'rayQueryEXT' : undeclared identifier" (run a18).
the pixel from `gl_GlobalInvocationID`; one outside the image returns | 400 is a multiple of 8, 250 is not: 32 rows of groups reach row 255, and the last six rows of invocations have no pixel (Lesson 56, Step 4). A store outside an image has no effect, so the return is not checked here; it is there for what comes after it.
== The camera's query
`gl_RayFlagsOpaqueEXT` and no other flag; `rayQueryProceedEXT` until it returns false | the camera must see the closest [[surface]]. Measured with `gl_RayFlagsTerminateOnFirstHitEXT` as well: the underside of the floating stone came out as the floor behind it, region mean 0.35, and "The camera sees the closest [[surface]]" fails (run a12). Measured with no `rayQueryProceedEXT` anywhere: stage 3 stops, "Every ray query is walked through the scene" (run a08).
no committed triangle: 16, all open, and nothing more | a pixel of sky has nothing to occlude. The floor fills the [[view]], so no pixel here takes this branch: measured without the test, all five stages pass (run a17). The values of a committed intersection are read only once there is one: checked only by reading it.
== The hit
the normal chosen by the committed custom index: up for `kFloor`, else from the stone's centre | stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` (run a11). Measured with the floor's normal for the stones too: the big stone's face comes out at 0.70, and "A stone's face is lit by its own normal" fails (run a09); with the normal pointing in, towards the centre, it fails at 0.77 (run a10).
the centre: the fourth column of the committed object-to-world matrix | the transform's translation is where it puts the sphere's origin, the stone's centre, whatever its scale. Checked only by reading it.

@checks Two of these, "A stone's face is lit by its own normal" and "The camera sees the closest [[surface]]", pass only because nothing is dispatched yet: they fail again at Step 12, when the stand-in picture is drawn, and pass for good at Step 13.

@hint
`rayQueryGetIntersectionObjectToWorldEXT(q, true)` is a `mat4x3`: four columns of three, and `[3]` is the fourth.
`rayQueryGetIntersectionInstanceCustomIndexEXT` returns an `int`: compare it with `int(kFloor)`. `imageStore` of a
`uimage2D` takes a `uvec4`. The trap: return after the store for a pixel that sees nothing, so that the rest never
reads a hit that is not there.

@pseudo
the README's first lines and constants

main:
    pixel = ivec2(global id .xy); size = imageSize(layer)
    if pixel is outside size: return
    forward, right, up, screen, aspect, direction: as the README
    a rayQueryEXT eyeRay
    rayQueryInitializeEXT(eyeRay, scene, gl_RayFlagsOpaqueEXT, 0xFF,
                          kEye, 0.001, direction, 100.0)
    while rayQueryProceedEXT(eyeRay): nothing
    if the committed type is not a triangle:
        imageStore(layer, pixel, uvec4(kSamples)); return
    t = the committed distance; hit = kEye + t * direction
    normal = (0, 1, 0)
    if the committed custom index != kFloor:
        normal = normalize(hit - the committed object-to-world[3])
    imageStore(layer, pixel,
               uvec4(uint(kSamples * max(normal.y, 0.0) + 0.5)))

@mine

@seen Stage 3 passes, and from here on the app runs. Nothing dispatches the shader yet: the capture is Step 8's one colour. Five checks pass by it: clay's lightest colour is what open floor, the band beyond the radius, the stone's face and the stone's underside are allowed to be, and a picture of one colour has no grain over the limit. The floor under the floating stone, the rotation's grain and both of the bar's checks fail.

## Step 12 · The set, two pipelines, and the picture {think}

@job
`Source/Shaders/clay.comp`, new, and three things in `Pebbles`: the sets, two compute pipelines, and a frame that
runs them. One set layout of five bindings, four sets of it, one for each layer; `ao.comp`'s pipeline and
`clay.comp`'s, each with 8 bytes of push constants; and each frame: `ao.comp` into this frame's layer, a barrier,
`clay.comp` into the picture, the picture blitted onto the target. The picture shows the stand-in now; the bar stays
dark until Step 14 makes a total.

@idea
1. **One [[layout]], four sets.** All three shaders take their bindings from one set layout: 0 a layer, written; 1 the top
   level; 2 every layer, read; 3 the total; 4 the picture. A shader that does not declare a binding ignores it. Set k
   has layer k's view at binding 0; the rest is the same in all four. Frame f binds set f % 4: the layer it writes is
   chosen by which set is bound, with no change to the shader. `DescriptorSetLayoutBuilder`
   ([Lesson 30](lesson:30#step-11), Step 11) makes the [[layout]] and `DescriptorAllocatorBuilder`
   ([Lesson 30](lesson:30#step-17), Step 17) the allocator the sets come from, each `Build` a `Result`; a
   `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) writes each set.
2. **The push constants.** `frame`, which Step 13's rotation needs, and `layers`, how many [[layers]] hold an answer so
   far: 1 at frame 0, up to 4 from frame 3 on. The readers average only those.
3. **The groups.** One invocation a pixel in groups of 8 by 8: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9)
   rounds up, `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks the counts against the device's
   limits, which `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10) reads from the GPU: a
   `ComputeLimits`. 400 by 250 is 50 by 32 groups. A `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-12), Steps
   12 and 13) takes the shader's file, the set layout and the push-constant range, and its `Build` returns a `Result`
   of a `Pipeline`; `ShaderPath` ([Lesson 37](lesson:37#step-13), Step 13) gives a file's path inside the app's
   `Source` folder.
4. **One barrier between them.** `clay.comp` reads what `ao.comp` wrote in the same command buffer: a memory barrier
   from the compute shader's storage writes to its storage reads ([Lesson 26](lesson:26#step-25), Step 25). The frame
   before is over by then: the framework waited for its fence.
5. **The picture.** `clay.comp`: the counts of the [[layers]] written so far, added up, over 16 times their number, mix a
   dark clay towards a light one. The bottom 10 rows are the bar, filled as far as the total says.

@figure frame_a

@plan
1. `clay.comp`: GLSL 450, local size 8 by 8; binding 2, an `r32ui` `readonly` `uimage2DArray`, `occlusion`; binding 3,
   a `readonly` std430 buffer `Total` of one `uint`, `open`; binding 4, an `rgba8` `writeonly` `image2D`, `picture`; the
   push constants as `ao.comp`'s; the README's constants.
2. Its `main`: the pixel; one outside the picture returns. In the bottom 10 rows: the mean, `open` over the width, the
   height, `kSamples` and `layers`, multiplied; the bar's colour where the pixel's x plus `0.5` is below the mean times
   the width, else the track's. Any other pixel: the counts of [[layers]] 0 to `layers` less one, added; `mix()` of the dark
   and the light clay by that over `kSamples` times `layers`. Store it, alpha `1.0`.
3. `Pebbles.hpp`: a public struct `Push` of two `uint32_t`, `frame` and `layers`; private `MakeSets` and
   `MakePipelines`; members `setLayout_`, `sets_`, `set_` (an `std::array` of `kLayers` `VkDescriptorSet`), `trace_`
   and `clay_` (each an `std::optional` of `Pipelines::Pipeline`), `pixelGroups_`.
4. `Setup`: steps `"sets"` and `"pipelines"`.
5. `MakeSets`: the set [[layout]] of the five bindings, all `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of `kLayers` sets of
   three storage images, one acceleration structure and one storage buffer. For each k: allocate `set_` of k, and
   write layer k's view, the top level, the buffer's own `View()`, the total and the picture's `View()`, each image in
   `VK_IMAGE_LAYOUT_GENERAL`.
6. `MakePipelines`: the limits, `QueryComputeLimits()` of the device's `PhysicalHandle()`; `pixelGroups_` from
   `DispatchFor()` of the target's size for 8 by 8; return the first problem of `ValidateDispatch()`, given the groups,
   the group's size and the limits, as `NotSupported`; log the groups. A lambda that builds a `ComputePipelineBuilder` of `ShaderPath()` of a file,
   the set layout and a push-constant range for the compute stage of the size of `Push`. Build `"Shaders/ao.comp"` into
   `trace_` and `"Shaders/clay.comp"` into `clay_`.
7. `ExecuteIteration`, after begin: the frame's index; the layer, the index modulo `kLayers`; `Push` of the index and
   `min()` of the index plus one and `kLayers`. A lambda that binds a pipeline, binds set `layer`, pushes the constants
   and dispatches the groups.
8. Run `trace_`; `RecordMemoryBarrier()` from the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the
   compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`; the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; run `clay_`; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
9. In place of the clear: `vkCmdBlitImage()` of the whole picture onto the whole target, `VK_FILTER_NEAREST`.

@rules
== The sets
the five bindings as the README gives them, all for the compute stage | each shader declares the bindings it uses at these numbers. Measured with set k's binding 0 the image's own view of all four [[layers]]: the layer reports the `2D_ARRAY` view at each frame's dispatch of `ao.comp`, and stage 4 stops (run a21).
set f % 4 bound in frame f | each frame writes its own layer. Measured with every layer's view of layer 0, the same in effect: 2 of 9 (run a20).
== The frame
the push constants `frame` and `layers`, with `layers` = min(f + 1, 4) | the readers average only the [[layers]] written so far. "Four frames' [[layers]] are averaged" reads the grain of 64 rays at frame 3: measured with `clay.comp` reading layer 0 alone, it is 0.0496, over the 0.0385 the check allows (run a24).
a barrier from the trace's storage writes to the reads after it | `clay.comp` reads the layer `ao.comp` has just written. Step 14 puts the reduction between them; measured without this barrier there, stage 4 stops on "READ_AFTER_WRITE hazard detected" (run a37).
the picture from `UNDEFINED` to `GENERAL` each frame, then to `TRANSFER_SRC_OPTIMAL` for the blit | its contents need not be kept, and a storage image is written in `GENERAL`. With a window the target is a swapchain image without storage usage (Lesson 37, Step 16): the blit is the way onto it, and it converts the format. Checked only by reading it; Step 21's run on the window path shows the blit onto a swapchain image.

@checks

@hint
`DescriptorWriter().WriteImage(binding, view, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)`
writes a storage image; `WriteAccelerationStructure` and `WriteBuffer` the others. `imageLoad(occlusion, ivec3(pixel,
k)).r` reads layer k of an array view. A blit of the whole image: both regions from (0, 0, 0) to (width, height, 1).

@pseudo
clay.comp main:
    pixel; size = imageSize(picture); outside: return
    if pixel.y >= size.y - 10:
        mean = open / (size.x * size.y * kSamples * layers)
        colour = (pixel.x + 0.5 < mean * size.x) ? kBar : kTrack
    else:
        n = the counts of layers 0 .. layers - 1, added
        colour = mix(kShade, kClay, n / (kSamples * layers))
    imageStore(picture, pixel, (colour, 1.0))

MakeSets: layout (0 image, 1 scene, 2 image, 3 buffer, 4 image)
    allocator of 4 sets; for k: set_[k], writes as above
MakePipelines: pixelGroups_ = DispatchFor(size, 8 x 8); validate; log
    trace_ = pipeline(ao.comp); clay_ = pipeline(clay.comp)
ExecuteIteration: layer = index % 4; push = {index, min(index + 1, 4)}
    run(trace_); barrier(shader write -> shader read)
    picture UNDEFINED -> GENERAL; run(clay_); -> TRANSFER_SRC
    target -> TRANSFER_DST; blit picture onto it; -> FinalLayout()

@mine

@seen The picture is the stand-in: the floor clay's lightest colour, a cream, each stone shaded from its top, as light from straight above would leave it. Four checks pass. Five fail: four read what the stand-in does not make (the dark floor under the floating stone, the stone's face, its underside, the grain from pixel to pixel), and the bar's first, since there is no total yet.

## Step 13 · The occlusion rays {think}

@job
`ao.comp` again: the stand-in count becomes the number of open rays. Sixteen short ray queries leave the hit point in
directions spread over the hemisphere about its normal, turned by a rotation of this pixel's and this frame's; a ray
that meets nothing within 0.5 is open. This is the step that teaches the technique.

@idea
1. **The hemisphere about the normal.** Step 1's directions stand on +z. Here a point's normal can point anywhere, so
   two more directions are made at right angles to it and to each other, a **basis**: a direction (a, b, c) about +z
   becomes a times the first, b times the second and c times the normal. The README's formula (Duff and others,
   2017) needs no square root and no special case but one sign.
2. **Which directions.** As Step 1: ray i's point of the unit square is (i + 0.5) / 16 across and i's bits reversed
   down, plus the rotation, wrapped; r is the square root of the first, the angle a whole turn times the second, and
   the height the square root of 1 less the first: cosine-weighted, length 1.
3. **A rotation per pixel and per frame.** Two numbers from an integer hash of the pixel's x and y and the frame.
   Neighbouring pixels ask other directions, so the error is grain, not copies of the stones; and each frame asks other
   directions again, so four frames' [[layers]] average 64 different rays.
4. **Each ray.** From the hit point, least distance 0.001, greatest 0.5, `gl_RayFlagsOpaqueEXT` with
   `gl_RayFlagsTerminateOnFirstHitEXT`: anything at all within the radius blocks it, so the first hit ends the walk.
   Open if it commits nothing.

@figure directions

@plan
1. The constants `kTmin`, `0.001`, and `kRadius`, `0.5`; `Hash`, the README's lowbias32 mix of a `uint`; `Radical` of
   `i`, `bitfieldReverse()` of it as a `float`, times the README's one over 2 to the 32.
2. In `main`, in place of the stand-in: `sign`, `1.0` if the normal's z is at least `0.0`, else `-1.0`; `a`, `b`,
   `tangent` and `other` as the README gives them.
3. The rotation: two `Hash()`es of the README's sums of x, y and the push constants' `frame`, each times
   the same one over 2 to the 32.
4. A counter `open`, `0u`. For `i` from `0u` to `kSamples` less one: `u`, `fract()` of ((`i` plus `0.5`) over
   `kSamples`, `Radical()` of `i`) plus the rotation; `r`, `sqrt()` of `u.x`; `phi`, `6.2831853` times `u.y`; the
   direction, `r` times `cos()` of `phi` times `tangent`, plus `r` times `sin()` of `phi` times `other`, plus `sqrt()` of
   one less `u.x` times the normal.
5. A new `rayQueryEXT` each time: `rayQueryInitializeEXT()` with the top level, both flags, `0xFF`, the hit, `kTmin`,
   the direction and `kRadius`; `rayQueryProceedEXT()` until false; if the committed type is
   `gl_RayQueryCommittedIntersectionNoneEXT`, add one to `open`.
6. `imageStore()` of `open`.

@rules
== The directions
the hemisphere about the point's normal, through the basis | a stone's point faces sideways or down as often as up. Measured with the floor's normal, up, for the stones too: "A stone's face is lit by its own normal" fails, 0.70 (run a09).
cosine-weighted: r = the square root of u.x, the height the square root of 1 - u.x | light from an even sky counts most near the normal. Measured uniform over the hemisphere: the floor under the floating stone, whose sky is mostly the stone straight above it, comes out at 0.62, lighter, as more rays leave sideways through the gap, and its check fails (run a13).
the rotation from the pixel and the frame | measured with no rotation: neighbouring pixels count the same rays blocked, and the region of "Each pixel turns its directions by its own rotation" is one even grey, spread 0.0000 (run a03). Without the frame in the hash: four [[layers]] alike, the grain of 16 rays, 0.0496 where the check allows 0.0385 (run a04).
sixteen rays a frame | measured with four: the grain of 16 rays over four frames, 0.0602, and the grain check fails (run a14). The hash in place of `bitfieldReverse` for the second number: more grain, the region of "Four frames' [[layers]] are averaged" at a spread of 0.0371 where the app as written has 0.0252, inside the 0.0385 the check allows, so all five stages pass (run a15; each run's `the grain:` line in `renders/appvariants.out`). Stratified rays are the better estimate here, and no check holds the app to them.
== Each ray
from the hit point, least distance 0.001 | Step 3: with 0, a ray can count the [[surface]] it starts on. Measured: the open floor turns speckled and darker, and 7 of 9 checks fail (run a01). Started from the eye instead: nothing is near the eye, every ray is open, and the picture is flat (run a06).
greatest distance 0.5, the radius | occlusion is of what is near. Measured with 100: the band of floor beyond every stone's radius is no longer one even colour, and its check fails (run a02).
both flags; walked to the end; open if it commits nothing | any hit blocks. Measured without `gl_RayFlagsTerminateOnFirstHitEXT`: all five stages pass (run a16), the same count after a longer walk. Measured with the occlusion query never walked: it commits nothing, every ray is open, and the picture is flat (run a07).

@checks

@hint
`uint` arithmetic wraps, which is what a hash wants: `x * 1973u + y * 9277u + f * 26699u`. `fract` of a `vec2` wraps
each part into 0 to 1. The trap: the occlusion query is a new `rayQueryEXT` each time round the loop, started from the
hit point, not the eye.

@pseudo
Hash(x): the README's three xor-shifts and two multiplies
Radical(i) = float(bitfieldReverse(i)) * 2.3283064365386963e-10

in main, in place of the stand-in:
    sign = normal.z >= 0 ? 1 : -1; a = -1 / (sign + normal.z)
    b = normal.x * normal.y * a
    tangent = (1 + sign * normal.x² * a, sign * b, -sign * normal.x)
    other = (b, sign + normal.y² * a, -normal.y)
    rotate = (Hash(the first sum), Hash(the second)) * 2^-32
    open = 0
    for i in 0 .. kSamples - 1:
        u = fract(((i + 0.5) / kSamples, Radical(i)) + rotate)
        r = sqrt(u.x); phi = 6.2831853 * u.y
        d = r cos(phi) tangent + r sin(phi) other + sqrt(1 - u.x) normal
        a new rayQueryEXT: initialise (both flags, 0xFF, hit, kTmin,
                           d, kRadius); walk to the end
        if the committed type is none: open += 1
    imageStore(layer, pixel, uvec4(open))

@mine

@seen The stones stand in their own soft shadows, the floor darkens towards each contact, and the gap under the floating stone is dark. Every check of the picture passes but the bar's first: there is no total yet, so the bar is all track.

## Step 14 · The reduction, and the bar {think}

@job
`Source/Shaders/average.comp`, new, its pipeline, and its place in the frame. One invocation a pixel, in groups of 16 by
16: each brings its pixel's counts over the [[layers]] written so far, a tree in shared memory adds the group's 256, and
one invocation adds the group's sum to the total with `atomicAdd`. In the frame: the total cleared to 0, the reduction
between the trace and the picture, and a barrier after each. The bar then reaches the picture's mean openness.

@idea
1. **The tree.** As [Lesson 58](lesson:58#step-12)'s App A, with a sum instead of a largest: 256 numbers in shared
   memory, strides 128, 64 down to 1, each step adding the entry a stride further on into the lower half; a
   `barrier()` after the numbers are written, and one at the end of every step, outside the `if`, since each step reads
   what other invocations wrote ([Lesson 58](lesson:58#step-3), Step 3).
2. **Past the edge: present, with 0.** 250 is not a multiple of 16: the last row of groups has invocations with no
   pixel. They cannot return early, since every invocation of the group must reach every `barrier()`; each brings 0,
   which no sum is changed by.
3. **One atomic a group.** Entry 0 then holds the group's sum, and invocation 0 adds it to the total with `atomicAdd`:
   25 by 16 groups meet there, with no data race between them ([Lesson 58](lesson:58#step-6), Step 6).
4. **Whole numbers add exactly.** The counts are integers, so the total is the same in whatever order the groups
   arrive: at most 64 a pixel, 6,400,000 for the whole picture, far inside a `uint`.
5. **Around it, in the frame.** `vkCmdFillBuffer` writes 0 into the total each frame, since atomics only add; a
   barrier from that clear (`VK_PIPELINE_STAGE_2_CLEAR_BIT`, transfer write) to the shader's reads and writes; the
   reduction after the trace's barrier, which now makes the layer readable to it; another barrier from its writes to
   `clay.comp`'s reads. `SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11) checks the group's 1024 bytes
   against the device first.

@figure tree

@plan
1. `average.comp`: GLSL 450, local size 16 by 16; binding 2 as `clay.comp`'s; binding 3, a std430 buffer `Total` of one
   `uint`, `open`; the push constants; a `shared` array `part` of 256 `uint`.
2. Its `main`: the pixel; the size from `imageSize()`, its x and y; `lane`, `gl_LocalInvocationIndex`. `value` starts at
   `0u`; if the pixel is inside, it adds the counts of [[layers]] 0 to `layers` less one.
3. `part` at `lane` is `value`; `barrier()`. A loop: `stride` from `128u` while above `0u`, halved each pass; inside, if
   `lane` is below `stride`, `part` at `lane` adds `part` at `lane` plus `stride`; then, outside that `if`, `barrier()`.
4. After the loop, if `lane` is `0u`: `atomicAdd()` of `total.open` and `part` at `0`.
5. `Pebbles.hpp`: members `average_` and `averageGroups_`. `Pebbles.cpp`: `kAverageGroup`, `16u`.
6. `MakePipelines`, after the picture's log line: `averageGroups_` from `DispatchFor()` for 16 by 16;
   `ValidateDispatch()` as before, with the same limits; if `SharedMemoryFits()` of 16 times 16 times the size of a
   `uint32_t` and those limits is false,
   `Failed()` with `ErrorCode::NotSupported`; log the groups. Build `"Shaders/average.comp"` into `average_`.
7. `ExecuteIteration`, after the trace: `vkCmdFillBuffer()` of the total, offset 0, 4 bytes, `0u`;
   `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute
   shader stage with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
8. After the trace's barrier: run `average_` over `averageGroups_`; then the same barrier from the shader's writes to
   its reads again, before the picture.

@rules
== The tree
a `barrier()` after the values are written, and at the end of every step, outside the `if` | each step reads entries other invocations wrote. Measured without the one in the loop: the bar is filled only through x = 71, and its check fails (run a27). Without the first one, all five stages pass here (run a28): undefined behaviour that this GPU happens to run right, so checked only by reading it.
an invocation past the edge brings 0 and reaches every `barrier()` | measured returning early instead: the bar is filled only through x = 358, and its check fails (run a29): undefined behaviour, which this GPU happens to show this way. Bringing all its rays open instead of 0: the bar is filled through x = 383, too long, and "empty after it" fails (run a30).
strides from 128, halving to 1 | 256 entries need 8 steps. Measured from 64: half of each group's numbers are never added, the bar is filled only through x = 191 (run a31).
`atomicAdd` by invocation 0 | measured with a plain store: the total keeps one group's sum, and the bar is filled through x = 0 alone (run a34). 400 writes of one place with nothing ordering them are a data race (Lesson 58, Step 6).
== The frame
the reduction's groups from `DispatchFor`, rounded up | measured rounded down, 25 by 15: the last 10 rows are never added, the bar is filled only through x = 358 (run a32).
the mean over the width times the height times 16 times `layers`, in `clay.comp` | measured over the invocations dispatched, 256 rows instead of 250: the bar is filled only through x = 365 (run a33).
the total cleared each frame, and a barrier from the clear to the reduction | atomics only add. Measured without the clear: by frame 3 the total is four frames' sum, the bar runs the whole width, and "empty after it" fails (run a35). Without the barrier: stage 4 stops on "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][total], which was previously written by vkCmdFillBuffer" (run a36).
a barrier from the reduction's writes to `clay.comp`'s reads | `clay.comp` reads the total. Measured without it: all five stages pass (run a38): the layer reported nothing, as in Lesson 58, Step 15, where it seemed not to count the atomics as writes. Needed all the same: checked only by reading it.

@checks

@hint
`shared uint part[256];` is Lesson 57's shared memory; `gl_LocalInvocationIndex` numbers the group's 256 invocations
from 0. `imageSize` of a `uimage2DArray` is an `ivec3`: its `.xy` is the picture's size. Bind the pipeline first, then
the set, with that pipeline's `Layout()`: the lambda of Step 12 does it.

@pseudo
average.comp: #version 450, local size 16 x 16
    binding 2: readonly uimage2DArray occlusion
    binding 3: buffer Total { uint open; } total; shared uint part[256]
main:
    pixel; size = imageSize(occlusion).xy; lane = local index
    value = 0
    if pixel is inside: value = its counts of layers 0 .. layers - 1
    part[lane] = value; barrier()
    for stride = 128, while stride > 0, stride halves:
        if lane < stride: part[lane] += part[lane + stride]
        barrier()                          (every invocation)
    if lane == 0: atomicAdd(total.open, part[0])

MakePipelines: averageGroups_ = DispatchFor(size, 16 x 16); validate
    if !SharedMemoryFits(16 * 16 * 4, limits): Failed(NotSupported)
    average_ = pipeline(average.comp)
ExecuteIteration, after run(trace_):
    vkCmdFillBuffer(total, 0, 4, 0)
    barrier(CLEAR, TRANSFER_WRITE -> shader, STORAGE_READ | WRITE)
    barrier(shader write -> shader read)        (Step 12's)
    run(average_, averageGroups_); barrier(shader write -> shader read)
    then the picture, as in Step 12

@mine

@seen All five stages pass, 9 of 9. The bar is filled through x = 374 of 400: the picture's mean openness after four frames is about 0.94.

## Step 15 · App B: the app, its options, and the subgroups asked {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Beacon.hpp` and `Beacon.cpp`. The class
`Apps::Beacon` declares its three options, makes the same device as App A's, asks the device what its subgroups can do
and refuses one that cannot run the counting of Step 18, and each frame clears the target to the night's colour. Its
result: a captured frame of one colour, and the log line `subgroups: 8 lanes` on the course's GPU (both seen from
Step 18 on: until then `RunApps` stops at stage 3). A GPU whose compute
shaders lack subgroup operations, or lack basic and arithmetic among them, is refused: `Setup` ends with
`NotSupported` and a sentence.

@idea
1. **The same start as App A.** A class in `Apps`, one line of `main`, a `DeviceFeatureSet` with compute, the three
   extensions and the three features of Step 8. Written again, not shared: each app is whole in its own folder.
2. **Three options.** Where the lamp hangs: its x, its z and its height. All three reach the shaders as push
   constants in Step 19. `AddOption` ([Lesson 37](lesson:37#step-17), Step 17) declares each with its name, its help
   and the member it is read into before `Setup`. None needs a check: any place is a place, and a lamp inside a hill sees nothing.
3. **Properties ride a pNext chain.** `vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2` and every
   structure chained behind it: here `VkPhysicalDeviceSubgroupProperties`, with `subgroupSize`, `supportedStages` and
   `supportedOperations`. `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14) makes the chain, as Lesson
   62's App A did ([Lesson 62](lesson:62#step-10), Step 10).
4. **Operations are a set.** `SubgroupOps::FromMask` ([Lesson 06](lesson:6#step-8), Step 8) makes the mask a set of flags, a
   `SubgroupOps`, and `Contains` answers "is every
   operation asked for there?". Step 18's shader uses `subgroupAdd` (arithmetic) and `subgroupElect` (basic); more is
   fine, and the course's GPU has eight.
5. **A frame of night.** The target cleared to (0.08, 0.09, 0.14), the colour of the bar's empty track, and left in its
   `FinalLayout()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Beacon.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Beacon`.
2. `Beacon.hpp`: the class `Beacon`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`; a private function `AskSubgroups`; three `float` members, `lampX_` at `-0.1f`, `lampZ_` at
   `0.15f`, `lampHeight_` at `0.75f`; `lanes_`, a `uint32_t`, `0u`.
3. `Beacon.cpp`: the constructor passes `"Beacon"` and a brief to `App`, and calls `AddOption()` three times:
   `"lamp_x"`, `"lamp_z"` and `"lamp_height"`.
4. A constant `kNight`, a `VkClearColorValue` of `0.08f`, `0.09f`, `0.14f` and `1.f`.
5. `Setup`: `RunSteps()` of two steps: `"device"`, as App A's Step 8; `"subgroups"`, calling `AskSubgroups()`.
6. `AskSubgroups`: a `VkPhysicalDeviceSubgroupProperties` and a `VkPhysicalDeviceProperties2`, each with its `sType`;
   the second's `pNext` is `LinkExtensionStructs()` of the first; `vkGetPhysicalDeviceProperties2()` with the device's
   `PhysicalHandle()`.
7. If `supportedStages` has no `VK_SHADER_STAGE_COMPUTE_BIT`, return `Failed()` with `ErrorCode::NotSupported` and a
   sentence. If `SubgroupOps::FromMask()` of `supportedOperations` does not `Contains()` basic and arithmetic together,
   the same.
8. Keep `subgroupSize` in `lanes_`; log the README's line; return `Ok()`.
9. `ExecuteIteration`: as App A's Step 8, clearing to `kNight`.

@rules
the class `Apps::Beacon`, derived from `FRG::Framework::App`, in `Source/Beacon.hpp` and `Source/Beacon.cpp` | `RunApps` builds every `.cpp` of `Source/`, and the README asks for these names.
the three options, with the defaults -0.1, 0.15 and 0.75 | the checks run with the defaults, and read the map that lamp gives. Measured with the height and z swapped on the way to the shader: the lamp's dot is drawn elsewhere and 6 of 8 checks fail (run b08).
the operations compared with `Contains` | more operations than asked for is fine. Measured with a GPU refused unless its set equals the two exactly: the course's GPU, which has eight, is refused, "this GPU's compute shaders lack the subgroup operations basic and arithmetic", and stage 4 stops (run b19).
basic and arithmetic, in compute shaders | `subgroupElect` is basic's and `subgroupAdd` arithmetic's, in a compute shader. Every GPU this course has met has both: the refusal is checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/visibility.comp`, which Step 17 writes.

@hint
`LinkExtensionStructs` is in `Devices/FeatureChain.hpp`; `SubgroupOps` and `SubgroupOp` in `Devices/PhysicalDevice.hpp`.
`SubgroupOp::Basic | SubgroupOp::Arithmetic` is a `SubgroupOps`. A structure's `sType` can be given where it is made:
`VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_...}` sets the first member and zeroes the rest.

@pseudo
Beacon(): App("Beacon", "A lamp over hills: ...")
    AddOption("lamp_x", ...); AddOption("lamp_z", ...)
    AddOption("lamp_height", ...)
Setup: RunSteps("Setup", { "device": as App A's,
                           "subgroups": AskSubgroups() })
AskSubgroups:
    subgroups = VkPhysicalDeviceSubgroupProperties, its sType
    properties = VkPhysicalDeviceProperties2, its sType
    properties.pNext = LinkExtensionStructs({&subgroups})
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties)
    if no COMPUTE in supportedStages: Failed(NotSupported, ...)
    if !FromMask(supportedOperations).Contains(Basic | Arithmetic):
        Failed(NotSupported, "... lack ... basic and arithmetic")
    lanes_ = subgroupSize; log "subgroups: <lanes_> lanes"
ExecuteIteration: as App A's Step 8, the clear to kNight

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 17 writes.

## Step 16 · The terrain {quick}

@job
A step of `Setup`, `"terrain"`, and its function, `BuildTerrain`: the README's ground as a mesh of 161 by 161 points
and 51,200 triangles, in one bottom level, and one [[instance]] of it, unmoved, in a top level. Its result: two
`AccelerationStructure`s kept as members, and a log line with the bottom level's size. A mesh the build cannot read, or
a refused [[instance]], ends `Setup` with `InvalidArgument`.

@idea
1. **A height field.** The README's `Height(x, z)`, five bumps and a swell, sampled every 0.05 from -4 to 4 in x and
   z: point (i, j) is at (-4 + 8 i / 160, its height, -4 + 8 j / 160). Each square of four points is two triangles.
2. **Positions only.** The build needs nothing but positions: three floats a point, a stride of 12. The shaders never
   read the mesh, only ask the structure.
3. **As App A's Step 9, once.** `HostBuffer`s with the two usages, `ValidateTriangles`, `DescribeTriangles`,
   `BuildBottomLevel`; one record by `MakeInstance` with the identity transform; `BuildTopLevel`.
4. **Wider than the map.** The terrain covers -4 to 4, the map -3.5 to 3.5 across and -2.1 to 2.1 down: every texel,
   and every point one texel on from it, has ground under it. That is also why an invocation past the map's edge would
   find ground too, and must not be counted (Step 19).

@plan
1. `Beacon.hpp`: a private function `BuildTerrain`; members `ground_` and `scene_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `Beacon.cpp`: `kHalfSide`, `4.f`, and `kCells`, `160u`; `Bump` and `Height` as the README gives them.
3. `Setup`: a step `"terrain"` after `"subgroups"`.
4. `BuildTerrain`: a vector of `glm::vec3`, j from 0 to 160 outside, i inside: x and z from i and j, y their
   `Height()`.
5. A vector of `uint32_t`: for each square, `a`, `b`, `c` and `d` as the README gives them, then `a`, `c`, `b`, `b`,
   `c`, `d`.
6. Both into `HostBuffer()`s with the usages of App A's Step 9; their `DeviceAddress()`es; a `TriangleMeshDesc` with a
   stride of the size of `glm::vec3`; `ValidateTriangles()`; `BuildBottomLevel()` of `DescribeTriangles()` of it into
   `ground_`.
7. An `AsInstanceDesc` of the identity matrix and `ground_`'s `Address()`; `MakeInstance()`, refusing as before;
   `BuildTopLevel()` of that one record into `scene_`; log the README's line.

@rules
the README's height, points and triangles, exactly | the checks read the map this ground gives, texel by texel: the hills' shadows, the hillside that faces the lamp. Checked only by reading it.
a stride of 12, the size of `glm::vec3` | the vertices are positions only. Checked only by reading it.

@checks Still stage 3.

@hint
`std::exp`, `std::sin` and `std::cos` do the curves. App A's Step 9 is this function with two meshes and ten
records; `std::span(&*record, 1u)` gives `BuildTopLevel` a span of the one record.

@pseudo
for j in 0 .. 160: for i in 0 .. 160:
    x = -4 + 8 i / 160; z = -4 + 8 j / 160; points += (x, Height(x, z), z)
for j in 0 .. 159: for i in 0 .. 159:
    a = j * 161 + i; b = a + 1; c = a + 161; d = c + 1
    indices += a, c, b, b, c, d
buffers, addresses, TriangleMeshDesc (stride 12), ValidateTriangles
ground_ = BuildBottomLevel(DescribeTriangles(desc))
record = MakeInstance(identity, ground_.Address())
scene_ = BuildTopLevel(record); log the triangles and the bytes

@mine

@seen Still stage 3.

## Step 17 · The shader: the ground under each texel {think}

@job
`Source/Shaders/visibility.comp`, new, in its first form. One invocation a texel of the map: where the texel is in the
world; the ground's height there, and one texel on in x and in z, each from a ray query straight down; from those, the
ground point and its normal; the colour, by height, lit as far as the ground faces the lamp, with contour lines and the
lamp drawn from above. For now every texel is lit: Step 20 asks whether the lamp is in sight. Inputs: the map at
binding 0, the top level at binding 1, the push constants, the lamp and a texel's side.

@idea
1. **A texel's place.** The map is 7 wide, x from -3.5 to 3.5; a texel's side t is 7 over the width, 1 / 60 here, and
   the map is centred on z = 0. Texel (x, y)'s centre: (-3.5, -t height / 2) plus ((x, y) + 0.5) times t.
2. **Asking for the ground.** A ray query from high above, (x, 10, z), straight down: the first thing it meets is the
   ground, and its committed distance says how far down: the height is 10 less it. A small function, `Ground`, does it
   and says whether there was ground at all. One query is one height.
3. **Its slope, from two more.** One texel on in x and one in z, two more heights: the ground point and those two make
   two small steps along the [[surface]], and their cross product is at right angles to both, the normal. The order is
   z step first, x step second: the other order points down.
4. **Lit as far as it faces.** The direction to the lamp, normalised; the cosine between it and the normal is how
   squarely the ground faces it. The colour is the height's tint times a sum: 0.45, plus 0.55 times that cosine.
5. **A map's lines.** Where the next texel across or down has its height in another band of 0.125, a contour line.
   Where the texel is within 0.045 of the lamp's x and z, the lamp's yellow; from 0.07 to 0.095, a white ring.

@figure probes

@plan
1. The contract and constants as the README gives them, without the count's buffer and its extension (Step 18) and
   without `kTmin` and `kShadow` (Step 20).
2. `Ground`: an `out` `float` for the height; a `rayQueryEXT`; `rayQueryInitializeEXT()` from (x, `kAbove`, z),
   least distance `0.0`, direction (0, -1, 0), greatest twice `kAbove`, `gl_RayFlagsOpaqueEXT`, `0xFF`;
   `rayQueryProceedEXT()` until false; the height, `kAbove` less the committed `rayQueryGetIntersectionTEXT()`;
   return whether the committed type is a triangle.
3. `main`: the texel, from `gl_GlobalInvocationID`; the size; one outside returns.
4. The texel's x and z as the README gives them; `h`, `hx` and `hz` from three calls of `Ground()`, the second one
   texel on in x, the third in z; `ground` if all three found it.
5. `seen`, `0u`; `colour`, black. If there is ground: the point; the normal, `normalize()` of `cross()` of
   (0, `hz` less `h`, t) and (t, `hx` less `h`, 0); towards the lamp, `normalize()` of the lamp less the point;
   `seen` is `1u`.
6. The tint from `h` as the README gives it; the colour, the tint times a sum in brackets: `0.45`, plus `0.55` times `max()` of
   the `dot()` and `0.0`. The contour line, then the lamp's dot and ring, as the README gives them.
7. `imageStore()` of the colour, alpha `1.0`.

@rules
== The ground
each height from a query straight down from `kAbove`, 10, with greatest distance 20 | above every hill: the first thing such a ray meets is the ground. Measured from 0.5, below the hilltops: those rays start inside the hills, find no ground, and the hilltops come out black (run b07).
`rayQueryProceedEXT` until false, and the committed type tested | a query not walked finds nothing: measured with no `rayQueryProceedEXT` at all, stage 3 stops (run b25). The map lies inside the terrain, so every query finds ground: measured without the test, all five stages pass (run b10). Checked only by reading it.
the normal: `cross` of the z step, then the x step | measured the other way round: the normal points down, every texel faces away from the lamp, and the lit ground darkens: 4 of 8 checks fail (run b06).
== The colour
the direction towards the lamp normalised | the cosine is a dot product of two lengths of 1. Measured with the unnormalised difference: the dot product is the cosine times the distance to the lamp, the shading is wrong, and 4 of 8 checks fail (run b05). The same change reaches Step 20's ray, whose direction is then not of length 1 either: the count [[moves]] from 61,144 to 61,149.
the texel's centre, its x and y plus 0.5 | the map's grid. Measured from the corner: half a texel [[moves]] nothing a check reads past its tolerance, so all five stages pass (run b24); checked only by reading it.

@checks

@hint
An `out` parameter in GLSL is written by the function: `bool Ground(vec2 xz, out float height)`. `distance(a, b)` is
the length of `a - b`. The trap: `&&` between the three `Ground` calls stops at the first that finds nothing, so `hx` and
`hz` may never have been written: read them only inside the `if` of the ground, the contour line too.

@pseudo
Ground(xz, out height):
    a rayQueryEXT down; initialise from (xz.x, kAbove, xz.y), tmin 0.0,
        (0, -1, 0), tmax 2 kAbove, opaque, 0xFF; walk to the end
    height = kAbove - the committed distance
    return the committed type is a triangle
main:
    texel = global id .xy; size = imageSize(map); outside: return
    xz = (-kMapHalf, -0.5 t size.y) + (texel + 0.5) t
    ground = Ground(xz, h) && Ground(xz + (t, 0), hx)
             && Ground(xz + (0, t), hz)
    seen = 0; colour = black
    if ground:
        point = (xz.x, h, xz.y)
        normal = normalize(cross((0, hz - h, t), (t, hx - h, 0)))
        towards = normalize(lamp - point); seen = 1
        colour = tint(h) * (0.45 + 0.55 max(dot(normal, towards), 0))
        contour line; the lamp's dot and ring
    imageStore(map, texel, (colour, 1))

@mine

@seen Stage 3 runs and stops: the shader has no count yet, and three of its four checks, the subgroup's sum, the elected lane and the atomic, fail.

## Step 18 · Counting the lit texels, a subgroup at a time {think}

@job
`visibility.comp` again: the count. Every invocation that has a texel gives 1 if the texel is lit, else 0; its
subgroup adds them in one operation; one lane of the subgroup adds that sum to a total in a storage buffer at binding 2
with `atomicAdd`. The total is the number of lit texels of the whole map. Nothing dispatches the shader yet: Step 19
does.

@idea
1. **Subgroup, then atomic.** `subgroupAdd` gives every lane of a subgroup the sum of their values
   ([Lesson 62](lesson:62#step-3), Step 3); `subgroupElect` lets one lane go on; it adds the sum to the total with
   `atomicAdd`, which no other add can split. On the course's GPU, 8 lanes a subgroup, that is about an eighth as many
   atomics as texels ([Lesson 62](lesson:62#step-19), Step 19 did the same for tiles).
2. **Every lane, before any branch.** `subgroupAdd` adds over the lanes that call it. Called by every lane with its 0
   or 1, then the `if` of `subgroupElect`: called inside it, only the elected lane would take part, and the sum would be
   its own 0 or 1.
3. **Past the edge: gone before it counts.** An invocation outside the map returns at the top: it neither draws nor
   counts, and a subgroup's operations then run over the lanes still there. This is unlike Lesson 58's tree, which
   needed every invocation at every `barrier()`: there is no `barrier()` here.
4. **Whatever the subgroup size.** The total is the same with subgroups of 8, 32 or 64: each texel is in exactly one
   subgroup, and each subgroup adds once.

@figure count

@plan
1. The extension `GL_KHR_shader_subgroup_arithmetic`, `require`, after the ray query's; the buffer `Lit` at binding 2,
   std430, one `uint`, `texels`, named `lit`, as the README gives it.
2. At the end of `main`, outside the `if` of the ground: `sum`, `subgroupAdd()` of `seen`; inside an `if` of
   `subgroupElect()`, `atomicAdd()` of `lit.texels` and `sum`.

@rules
the extension `GL_KHR_shader_subgroup_arithmetic`, `require` | `subgroupAdd` is arithmetic's, and enabling it enables basic, whose `subgroupElect` the shader uses (Lesson 62, Step 19).
every lane: `subgroupAdd` of its 0 or 1, before any `if` | stage 3's "Each subgroup adds up its lit texels in one operation" looks for `OpGroupNonUniformIAdd`: without it, stage 3 stops (run b15). Measured with `subgroupAdd` inside the `if`: the elected lane adds only its own value, the count is 7,658, an eighth, and the bar, read from the capture along row 4, is filled only through x = 29 (run b13); with `subgroupInclusiveAdd`, the same, since the elected lane is the first (run b14).
one lane of each subgroup, `subgroupElect`, adds | each lane holds the same sum. Stage 3's "One lane of each subgroup adds its subgroup's count" looks for `OpGroupNonUniformElect`: measured with every lane adding, stage 3 stops (run b12).
`atomicAdd`, not `+=` | many subgroups add to one number at once. Stage 3 looks for `OpAtomicIAdd`: measured with `+=`, stage 3 stops (run b16). Two subgroups that add at once can both read the same old total: a data race, which loses a count.

@checks

@hint
`subgroupAdd(seen)` and `subgroupElect()` need no arguments beyond the value; `atomicAdd(lit.texels, sum)` returns the
old total, which nothing here needs.

@pseudo
#extension GL_KHR_shader_subgroup_arithmetic : require
binding 2: buffer Lit { uint texels; } lit

at the end of main, after the store:
    sum = subgroupAdd(seen)            (every lane still here)
    if subgroupElect(): atomicAdd(lit.texels, sum)

@mine

@seen Stage 3 passes; the app runs. Nothing dispatches the shader yet, so the capture is Step 15's night, and one check passes by it: the bar's empty track is the night's colour.

## Step 19 · The map, the bar, and a dispatch that reaches every texel {think}

@job
`Source/Shaders/bar.comp`, new, and four things in `Beacon`: the map image and the count's buffer, the set, two
compute pipelines, and the frame. The map: one invocation a texel, over `DispatchFor` of the target's size, rounded up;
the bar over the first 8 rows. In each frame: the count cleared, a barrier, the map, a barrier, the bar, the host-read
barrier, the map blitted onto the target. And `Cleanup`, which reads the count after the last frame and logs it.

@idea
1. **Every texel, and no more.** 420 by 252 is not a multiple of 8 either way: `DispatchFor`
   ([Lesson 55](lesson:55#step-9), Step 9) rounds up to 53 by 32 groups, so the last columns and rows are reached,
   and 4 columns and 4 rows of invocations past the edge return ([Lesson 56](lesson:56#step-4), Step 4). Here the
   return matters for more than the picture: an invocation past the edge finds ground too (Step 16), and would be
   counted.
2. **The push constants.** The lamp's x, height and z as a `glm::vec3`, then the texel's side, 7 over the width: 16
   bytes, the shader's `vec3` and `float` in the same order.
3. **The bar.** `bar.comp` reads the count and writes the first 8 rows: filled where the texel's x plus 0.5 is below
   the share times the width. It writes where `visibility.comp` wrote, and reads what it counted: one barrier from the
   map's writes to the bar's reads and writes covers both.
4. **The count, from 0.** `vkCmdFillBuffer` clears it each frame, and a barrier from that clear comes before the
   shader's atomics ([Lesson 58](lesson:58#step-15), Step 15 did the same).
5. **And for the CPU.** After the bar, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) makes the
   count visible to the host; after the last frame's fence, `Cleanup` invalidates and reads it
   ([Lesson 16](lesson:16#step-4), Step 4) and logs it.

@figure frame_b

@plan
1. `bar.comp`: GLSL 450, local size 8 by 8; the map at binding 0; the count at binding 2, `readonly`; `kBarRows`, `8`,
   and the two colours of the README. `main`: the texel; one outside the width or past row 7 returns; the share, the
   count over the width times the height; store the bar's colour where x plus `0.5` is below the share times the width,
   else the track's.
2. `Beacon.hpp`: `Cleanup`, an override; a public struct `Push` of a `glm::vec3` `lamp` and a `float` `texel`; private
   `MakeResources` and `MakePipelines`; members `picture_`, `lit_`, `setLayout_`, `sets_`, `set_`, `map_`, `bar_`,
   `mapGroups_` and `barGroups_`.
3. `Beacon.cpp`: `kMapHalf`, `3.5f`; `kGroup`, `8u`; `kBarRows`, `8u`. `Setup`: steps `"resources"` and
   `"pipelines"`.
4. `MakeResources`: the map, an `ImageBuilder` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer
   source; the count, a `HostBuffer()` of one `0u`, storage and transfer destination; the set layout of bindings 0
   (storage image), 1 (acceleration structure) and 2 (storage buffer), compute; one set, written.
5. `MakePipelines`: `mapGroups_`, `DispatchFor()` of the target's size for 8 by 8; `barGroups_`, of the width by
   `kBarRows`; each through `ValidateDispatch()` with the limits, `QueryComputeLimits()` of the device's
   `PhysicalHandle()` as in App A's Step 12; the log line; two pipelines as App A's, `"Shaders/visibility.comp"`
   into `map_` and `"Shaders/bar.comp"` into `bar_`.
6. `ExecuteIteration`: `Push` of the lamp's x, height and z and `2.f` times `kMapHalf` over the width. `vkCmdFillBuffer()`
   of the count with `0u`; `RecordMemoryBarrier()` from the clear to the compute shader's storage reads and writes; the
   map to `VK_IMAGE_LAYOUT_GENERAL`; run `map_` over `mapGroups_`.
7. `RecordMemoryBarrier()` from the compute shader's storage writes to its storage reads and writes; run `bar_` over
   `barGroups_`; `RecordHostReadBarrier()` of the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; the
   map to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the blit in place of the clear, as App A's Step 12.
8. `Cleanup`: if `lit_` holds nothing, return `Ok()`; `Invalidate()` it, returning a failure; copy the `uint32_t` from
   its `MappedData()`; log the README's line.

@rules
== The dispatch
the map's groups from `DispatchFor`, rounded up | measured rounded down, 52 by 31: columns 416 to 419 and rows 248 to 251 are never written, "The last columns are traced" and "The last rows are traced" fail, and the count is short, 59,869 (run b20).
the texel from `gl_GlobalInvocationID` | measured from `gl_LocalInvocationID`: every group writes the same 8 by 8 texels, and 7 of 8 checks fail (run b22). Measured with the groups worked out for 16 by 16: a quarter of the map is written, 6 fail (run b23).
an invocation outside the map returns before it draws or counts | measured without the test: the picture is the same, since a store outside an image has no effect, but invocations past the edge find ground too: 1,330 of them see the lamp and are counted, 62,474 in all, and the bar, read from the capture, is filled through x = 247, where the app as written stops at 242: "empty after it" fails (run b21).
== The count
the count cleared each frame, and a barrier from the clear | atomics only add. Measured without the clear: by the second frame the count is twice the lit texels, and the bar runs the whole width (run b17). Without the barrier: stage 4 stops on "READ_AFTER_WRITE hazard detected" (run b18).
the push constants: the lamp as (x, height, z), then the texel's side | the shader's block is a `vec3` and a `float`, 16 bytes. Measured with the height and z swapped: 6 of 8 checks fail (run b08).
`RecordHostReadBarrier` after the bar, then `Invalidate` in `Cleanup` | Lesson 16, Step 4: the GPU's writes reach the host through a barrier to the host stage, the fence, then an invalidate. Lesson 58, Step 15 measured its app without the barrier: all five stages passed, and the layer reported nothing (its run a15). Not measured here: checked only by reading it.

@checks

@hint
`Cleanup` runs after a `Setup` that failed too, before anything was made: test `lit_` first. `std::memcpy` from
`MappedData()` into a `uint32_t` reads the count. The bar's groups: `DispatchFor({TargetWidth(), kBarRows, 1u}, ...)`.

@pseudo
bar.comp main: texel; outside the width or past row 7: return
    share = texels / (size.x * size.y)
    imageStore(map, texel, x + 0.5 < share * size.x ? kBar : kTrack)
MakeResources: picture_, lit_ = HostBuffer({0}), set layout 0/1/2, set
MakePipelines: mapGroups_ = DispatchFor(size, 8 x 8)
               barGroups_ = DispatchFor((width, 8), 8 x 8); validate
               map_ = visibility.comp; bar_ = bar.comp
ExecuteIteration: push = {(lampX_, lampHeight_, lampZ_), 7 / width}
    fill lit_ with 0; barrier(CLEAR -> shader read, write)
    map UNDEFINED -> GENERAL; run(map_)
    barrier(shader write -> shader read, write); run(bar_)
    RecordHostReadBarrier(shader, STORAGE_WRITE); map -> TRANSFER_SRC
    blit onto the target, as App A's
Cleanup: if !lit_: Ok(); Invalidate; memcpy the count; log it

@mine

@seen The map appears: hills in contour lines, the lamp's dot in its ring. Every texel counts as lit, so there are no shadows and the bar runs the whole width: "Behind a hill, the lamp is hidden" and "empty after it" fail, and the other six pass. The log ends `lit: 105840 of 105840 texels` (`renders/steplogs.out`).

## Step 20 · The ray towards the lamp {think}

@job
`visibility.comp` again: the stand-in "always lit" becomes a ray query from the ground point towards the lamp, no
farther than the lamp. A texel is lit if that query commits nothing; otherwise it keeps only shadow's blue share of its
colour, and it is not counted.

@idea
1. **The question.** Is anything between this point and the lamp? A ray from the point, in the lamp's direction,
   normalised, ending at the lamp's distance: anything it meets on the way is in the way.
2. **No farther than the lamp.** The lamp hangs at 0.75, below the tops of the two tallest hills. A ray that went on
   past it keeps going, and can meet a taller hill beyond it. By the README's height: from the hillside at
   (-1.31, -0.41), 0.69 high, the ray climbs a little, passes the lamp after 1.33 and meets the hill at (1.5, 0.8),
   0.93 high, 2.84 from its start. That hillside would be called shadowed, and so would the one it meets, whose own
   ray comes down past the lamp onto the first (`renders/b04where.out`; measured: run b04).
3. **Any hit will do.** `gl_RayFlagsTerminateOnFirstHitEXT`: the first blocker ends the walk, and the answer is the
   same as with the nearest one.
4. **Off the ground it starts on.** The point comes from a distance along a ray, so it lies on the ground to within a
   rounding: a least distance of 0.001 keeps the ray from finding the triangle it starts on (Step 3).

@figure probes

@plan
1. The constants `kTmin`, `0.001`, and `kShadow`, as the README gives them.
2. In place of Step 17's stand-in: the difference to the lamp; `reach`, its `length()`; `towards`, the difference over
   `reach`.
3. A `rayQueryEXT`: `rayQueryInitializeEXT()` from the point, least distance `kTmin`, `towards`, greatest `reach`,
   `gl_RayFlagsOpaqueEXT` with `gl_RayFlagsTerminateOnFirstHitEXT`, `0xFF`; `rayQueryProceedEXT()` until false;
   `seen` is `1u` if the committed type is `gl_RayQueryCommittedIntersectionNoneEXT`, else `0u`.
4. The colour: lit as before where `seen` is `1u`, else the tint times `kShadow`.

@rules
from the ground point, least distance 0.001 | measured with 0: rays find the ground they leave, and lit ground turns shadowed in patches; the count falls to 30,573 and 4 of 8 checks fail (run b03).
greatest distance the distance to the lamp | measured with 100: the hillside that faces the lamp, at texel (131, 101), comes out shadowed, and "A hillside facing the lamp sees it, past nothing" fails (run b04).
walked to the end; lit if it commits nothing | measured with the query never walked: it commits nothing, every texel is lit, and the hill's shadow is gone (run b01). Started from above the texel, at (x, 10, z), instead: nothing up there is in the way, the same (run b02).
both flags | measured without `gl_RayFlagsTerminateOnFirstHitEXT`: all five stages pass (run b09), the same answer after a longer walk. Checked only by reading it.

@checks

@hint
`length(v)` is the distance; `v / length(v)` the direction. `point` is a fine name in GLSL; `distance` is a built-in
function, so a variable of that name hides it: Step 17's lamp ring calls `distance`.

@pseudo
toLamp = push.lamp - point; reach = length(toLamp)
towards = toLamp / reach
a rayQueryEXT shadowRay
rayQueryInitializeEXT(shadowRay, scene, opaque | terminate on first hit,
                      0xFF, point, kTmin, towards, reach)
while rayQueryProceedEXT(shadowRay): nothing
seen = (the committed type is none) ? 1 : 0
colour = seen ? tint * (0.45 + 0.55 max(dot(normal, towards), 0))
              : tint * kShadow

@mine

@seen All five stages pass, 8 of 8. The hills cast long shadows away from the lamp, and the log ends `lit: 61144 of 105840 texels` (`renders/steplogs.out`).

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 126
RunApps.bat 126
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran on
the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each frame,
and passed every check of their specs, with no validation error (validation layer 1.4.357 on lavapipe, through the
framework's own messenger; the last line of each run counts the error lines in its log; warnings are not counted):

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, is recorded in the earlier version of this page as run on Windows with an AMD
Radeon RX 9070 XT on 10 November, and passing; no output of that run is kept, so this page cannot show it. These two apps have not been. Their checks read pictures made from whole-number hashes and fixed
directions, so another GPU should come close; a GPU whose traversal finds the floor behind the floating stone first
shows what run a12 showed, which only the camera's flags can prevent.

Then play. App A: `--frames 1` shows the grain of sixteen rays, one layer; `--frames 8` keeps the last four. App B:
`--lamp_height 1.5` lifts the lamp above every hill, and the shadows shrink; `--lamp_x 2 --lamp_z -0.3` hangs it
between the two hills on the right.

@box At work
Ray-traced ambient occlusion in a real renderer usually starts from the rasterised depth buffer rather than a camera
ray, uses one to four rays a pixel, and hands the grain to a denoiser that averages across neighbours and across frames,
as App A's four [[layers]] do in their plain way. The choices measured here are the same there: a tmin or an offset so a
[[surface]] does not shade itself, a short radius, directions rotated a pixel and a frame, and the closest hit wherever
what a pixel sees is asked. A visibility map like App B's is the start of light probes and of the shadows a game bakes
for a lamp that does not move.
@end

# Where this shows up next

- [Lesson 127](lesson:127) is when inline beats a pipeline.
