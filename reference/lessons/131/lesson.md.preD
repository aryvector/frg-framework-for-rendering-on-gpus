lesson: 131
title: Traced ambient occlusion
emoji: 🌫️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 130, about ten minutes. A colleague's Fresnel makes the floor a perfect mirror everywhere. Before
you open a hint, say which way the camera ray's direction points where it meets the floor.

@fixit 130a

# Before you start

@outcome
Two apps of yours on your framework, each made by compute shaders that trace **ambient occlusion**, and `RunApps`
checks both. App A is a city of fifteen boxes in clay: each frame sends **one** occlusion ray a pixel, adds its answer
to a running sum the GPU keeps from frame to frame, and an **edge-aware [[filter]]** averages each pixel only with
neighbours on the same face of the same building, guided by what the camera ray hit and which way it faces. App B is
four stone balls on a cobbled floor: sixteen rays a pixel about the normal a **normal map** gives, the directions that
get out added up into the **bent normal**, and a tree in shared memory that takes each tile's mean, drawn as a needle.
Measured first, on the course's GPU (lavapipe, a software GPU), with a program in plain Vulkan: one ray a pixel against 1,024, and [[filters]] of
several kinds.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One ray a pixel, and two passes {background}

Lesson 126's measured shader asked sixteen occlusion rays at each pixel and wrote the fraction that found nothing. With
one ray, each pixel's estimate is 0 or 1: right on average, but a picture of black and white grains. Neighbouring
pixels on the same [[surface]] see almost the same hemisphere, so averaging their estimates gives back most of what the
fifteen missing rays would have.

Averaging needs every pixel's estimate written before any pixel reads its neighbours', so the work is two compute
passes. The first is Lesson 126's shader with one occlusion ray, rotated at each pixel as in Lesson 126; instead of a
colour it stores three values for each pixel in a buffer: the raw estimate `ao`, the `depth` along the camera ray, and
`id`, which [[surface]] it is (custom index × 2 + geometry index, `0xFFFF` for the sky). The depth and the [[id]] are the
**guides**: what tells the [[filter]] where it must not average across. The second pass is the [[filter]]: it reads the three arrays and
writes the frame. A barrier between them makes the first pass's writes visible to the second's reads.

@figure passes

## Step 2 · The filter: three weights {background}

For each pixel `k`, pass 2 takes a weighted average of the raw estimates within a radius, and multiplies it by the
[[surface]]'s colour. A neighbour `j`'s weight is three factors: a Gaussian of its distance, so near neighbours count
most; 0 if it is another [[surface]], by `id`; and a fall with the depth difference, `exp(-|depth[j] - depth[k]| / (0.02
depth[k]))`. A **plain Gaussian [[filter]]** keeps only the first and skips the sky. It is not a box [[filter]], whose weights
are all equal: its weights are Gaussian too. What it lacks is any sense of edges.

@figure filter

## Step 3 · Measured: rays, and filters {background}

The floor and the arrow, 0.1 above it, as in Lesson 126's measurements; 128 by 128; each frame against the one from
1,024 rays a pixel, the root mean square difference in steps of 1/255, over every pixel and over the 2,558 within 2
pixels of another [[surface]] or the sky (`renders/measure131.cpp`, run by `renders/make.sh`; what it printed is in
`renders/make.out`, and the layer's own words in `renders/words.out`). It was run on 22 November on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318) with the validation layer 1.4.357, as the last line of `make.out` says, and a messenger of
its own that reports each error and lets the call go on. It runs two shaders kept beside it in `renders/shaders/`: the
two passes of this lesson's earlier single app (11 November), kept for these measurements. One is its trace,
`trace.comp`, with two switches the cases set, the number of rays and one direction everywhere; the other is its
[[filter]], `denoise.comp`, as it is. App A's passes, later on, differ from these: its [[filter]] averages a running sum
over frames, and is guided by the [[surface]] and the normal, where `denoise.comp` is guided by the [[surface]] and the
depth.

@terminal renders/make.out 1-21

@image 131-truth.png,131-raw.png Left: 1,024 rays a pixel. Right: one ray, no [[filter]].

@image 131-box.png,131-right.png Left: one ray, a plain Gaussian [[filter]] of radius 4. Right: one ray, the edge-aware [[filter]] of radius 4.

One ray raw was 12.7 steps off, 24.4 near the edges. The plain Gaussian [[filter]] brought it to 4.1, but 9.8 near the
edges: at (73, 57), on the arrow, it averaged in the darkened floor around it, (212, 47, 47) instead of the arrow's (230,
51, 51). The edge-aware [[filter]], 2.7 and 5.7: a sixteenth of the rays for 1.4 times the error of sixteen over every pixel,
and about twice it near the edges (5.7 against 2.9).

## Step 4 · Measured: a wider radius, one direction everywhere, no depth factor {background}

@terminal renders/make.out 22-29

@image 131-fixed.png One ray, the same direction at every pixel, [[filtered]]: a hard shadow on one side.

A radius of 8 averaged away real variation: 3.1, and (63, 62) beside the arrow came out 124, lighter than the 99 of
1,024 rays. With the same direction at every pixel, one ray asks "is anything that way?" everywhere: a hard shadow on
one side, (36, 45) at 52 instead of 129, and no [[filter]] can average it away; 8.5.

The mean brightness was 0.563 to 0.565 in every case. A [[filter]] [[moves]] grain around; it hardly changes the average. So
the mean says nothing about a [[filter]], and the apps' checks read pixels and small regions.

And the edge-aware [[filter]] without its depth factor, by [[surface]] alone:

@terminal renders/make.out 30-34

The error was the same to a tenth, 2.7 and 5.7, and 553 pixels of 16,384 changed, by at most 4 of 255. Here each
[[surface]] is flat and faces the camera, so a neighbour on the same [[surface]] is at nearly the same depth and the factor
is close to 1. A guide earns its place where it tells apart what the others cannot. In a city, a building's roof and
its walls are one [[instance]], with one custom index, and they meet at a fold: there the **normal** tells them apart,
and App A guides its [[filter]] by the [[surface]] and the normal.

Last, case 4 with the barrier between the passes left out, and synchronization validation on:

@terminal renders/make.out 35-47

In case 8 the layer said nothing about the missing barrier, and its numbers are case 4's, digit for digit: on
lavapipe the second dispatch ran after the first anyway. The reason the layer was silent: layer 1.4.357 judges a shader's reads and
writes only when its setting `syncval_shader_accesses_heuristic` is on. Case 9 turns it on, as the framework does for
every app, and the layer reports the [[filter]]'s read after the trace's write (its words are in `renders/words.out`).
Case 10, the barrier back, shows the layer is on at all: a fill and then a copy into one buffer, with nothing between
them, reported. So with the framework's settings a missing barrier stops `RunApps` at stage 4 even when the picture is
right (runs a19, b25 and b26, Step 6).

## Step 5 · Two apps: a clay city, and bent normals in a courtyard {background}

Steps 1 to 4 measured one-ray occlusion and its [[filter]] with a program in plain Vulkan. Now two apps of yours trace
ambient occlusion from compute shaders, on your framework, each built with Lesson 118's `BuildBottomLevel` and
`BuildTopLevel`, as Lesson 126's apps were.

**App A, a clay city.** Fifteen buildings on open ground under an even sky, each the one box of a bottom level, scaled
and [[moved]] by its [[instance]]'s transform, with its own custom index: [Lesson 115](lesson:115)'s one mesh, many [[instances]]. Each
frame, `trace.comp` sends one camera ray and **one** occlusion ray a pixel, in a cosine-weighted direction about the
hit's normal, turned by a hash of the pixel and the frame: [Lesson 126](lesson:126)'s directions, at one ray instead of
sixteen. Its answer, 0 or 1, is added to the pixel's **running sum** in a buffer the GPU keeps from frame to frame: after
sixteen frames, sixteen rays a pixel, at the cost of one a frame. That is accumulation, done here by hand. Beside the
sum the shader keeps the guides: the [[surface]]'s custom index, its normal, its depth. `filter.comp` divides each sum by
the frames so far and averages it with its neighbours of the same [[surface]] and the same face, then draws clay, a little
brighter on faces turned towards a faint light.

@figure frame_a

**App B, bent normals in a courtyard.** Four stone balls on a cobbled floor. The cobbles are a **normal map**,
[Lesson 33](lesson:33)'s: one dome, its normals stored as colours, repeated over the floor and turned into the world by
the floor's tangent frame. Each pixel sends sixteen occlusion rays about the mapped normal. A direction that leaves below
the floor itself is blocked by it; any other is traced. The count of open rays is the pixel's openness; the **sum of the
open directions** points along its **bent normal**: the way the open sky lies, leaning away from whatever hides the
rest. Near a ball it leans away from the ball. One pixel's sixteen rays give a ragged direction; a tile of 32 by 32
pixels gives some 16,000, and their mean needs no [[filter]]. `tiles.comp` takes it with [Lesson 58](lesson:58)'s tree in shared
memory, one group a tile, and the picture draws each tile's mean bent normal as a needle, with a dot of its colour.
The picture is 528 by 336, so the last column and the last row of tiles are cut short, and their invocations past the
edge must bring nothing.

@figure bent

@image 131-reference-a.png,131-reference-b.png The two finished apps, as `RunApps` captures them: App A, 480 by 320 after sixteen frames, and App B, 528 by 336.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`; the validation layer is 1.4.357). A run named a.. changes App A,
b.. App B; the counts are of the picture's checks, 7 in App A and 8 in App B. Runs a16, a24, a25 and b05 were run
again with their captures kept, to see what they drew (`renders/captures.out`); three of them are pictured below:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 131 | the occlusion ray's tmin 0 | stage 5, 1 of 7 | open ground speckled and dark, (142, 133, 124): rays find the ground they leave |
| a02 | 131 | the occlusion ray 100 long, not 1 | stage 5, 1 of 7 | open ground darkened by buildings far off, (217, 208, 194) |
| a03 | 131 | the same direction at every pixel and every frame | stage 5, 5 of 7 | hard shadows: the ground beside building 10 at 0.13, building 1's wall at 0.77 |
| a04 | 131 | the rotation by the pixel only: the same direction every frame | stage 5, 5 of 7 | one ray added sixteen times: grain 0.0737, and the roof's edge (209, 200, 186) |
| a05 | 131 | the occlusion ray started from the eye, not the hit point | stage 5, 5 of 7 | nothing near the eye: every ray open, no shade at all |
| a06 | 131 | no running sum: each frame overwrites it, and the [[filter]] still divides by the frames | stage 5, 1 of 7 | every pixel a sixteenth as bright: open ground (50, 43, 40) |
| a07 | 131 | the running sum not divided by the frames | stage 5, 1 of 7 | every mean up to sixteen: white |
| a08 | 131 | no running sum, and no division: the last frame alone | stage 5, 6 of 7 | the grain of one ray, filtered: 0.0768 |
| a09 | 131 | frame 0 adds to what the buffer held, not to 0 | passes, 7 of 7 | none: this memory held zeros |
| a10 | 131 | no [[filter]]: the radius 0 | stage 5, 6 of 7 | the grain of sixteen rays: 0.0875 |
| a11 | 131 | the plain Gaussian [[filter]]: no guides | stage 5, 5 of 7 | the walls' shade on the roof's edge, (182, 173, 161), and building 6's on building 11, (149, 142, 132) |
| a12 | 131 | the [[filter]] by [[surface]] alone: no normal guide | stage 5, 6 of 7 | the wall's shade on the roof's edge, (182, 173, 161) |
| a13 | 131 | the [[filter]] by normal alone: no [[surface]] guide | stage 5, 6 of 7 | building 6's shade on building 11's wall, (141, 133, 125) |
| a14 | 131 | a neighbour that is sky not left out | passes, 7 of 7 | none: the sky's [[id]] already leaves it out |
| a15 | 131 | the Gaussian's width the radius, not half of it | passes, 7 of 7 | none: no check reads the width |
| a16 | 131 | the camera's ray ended at its first hit | stage 5, 4 of 7 | the buildings drawn hollow, their far walls and the ground inside them showing: the first face met, not the nearest |
| a17 | 131 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
| a18 | 131 | `trace.comp` at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| a19 | 131 | no barrier between the trace and the [[filter]] | stage 4 | "READ_AFTER_WRITE hazard detected" at the [[filter]]'s dispatch, on the pixels |
| a20 | 131 | a building's normal taken as the ground's, up | stage 5, 3 of 7 | walls whose rays leave along them: building 1's wall at 0.49 |
| a21 | 126 | the direction uniform over the hemisphere, not cosine-weighted | stage 5, 5 of 7 | more rays along the street: building 1's wall at 0.66 |
| a22 | 126 | the direction about +z, not turned to stand on the normal | stage 5, 5 of 7 | the roof's edge (127, 119, 111); the ground beside building 10 at 0.66 |
| a23 | 126 | r = u.x, not its square root | stage 5, 6 of 7 | the rays lean to the normal: the ground beside building 10 at 0.58 |
| a24 | 115 | each instance's matrix copied row by row | stage 5, 2 of 7 | every building in one pile at the city's middle, none where the table puts it |
| a25 | 115 | the building [[moved]] first and scaled after | stage 5, 2 of 7 | the buildings scattered, some off the ground, the tower not at (3.6, -1.2) |
| a26 | 115 | each building [[moved]] to (x, 0, z): half of it under the ground | stage 5, 3 of 7 | every building half its height: the tower's pixel is open ground |
| a27 | 115 | every building given custom index 1 | stage 5, 6 of 7 | building 6's shade on building 11's wall, (141, 133, 125) |
| a28 | 115 | the [[surface]] told by the instance [[id]], its place, not the custom index | stage 3 | "The [[surface]] is told by the custom index" |
| a29 | 131 | another hash, PCG, in place of lowbias32 (not a mistake) | passes, 7 of 7 | none (not a mistake) |
| a30 | 131 | other multipliers for the pixel and the frame (not a mistake) | passes, 7 of 7 | none (not a mistake) |
| a31 | 131 | the occlusion ray without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 7 of 7 | none: the same answer after a longer walk |
| b01 | 131 | each open ray adds the normal, not its own direction | stage 5, 6 of 8 | the dots no longer lean: blue 91 in front of the big ball, red 103 beside the small one |
| b02 | 131 | every traced direction added to the sum, open or blocked | stage 5, 6 of 8 | the dots no longer lean: blue 89 in front of the big ball |
| b03 | 131 | a direction below the [[surface]] itself traced like any other | stage 5, 2 of 8 | rays into the floor count as open: the open tile's dot (127, 255, 130) |
| b04 | 131 | the occlusion rays' tmin 0 | stage 5, 0 of 8 | the floor finds itself: the floor beside the big ball at 0.15 |
| b05 | 131 | the occlusion rays 100 long, not 0.8 | stage 5, 5 of 8 | by reasoning, rays meet balls far off: the big ball's underside at 0.08, both leans off; the picture looks much the same |
| b06 | 131 | a ball's normal taken as the floor's, up | stage 5, 7 of 8 | the big ball's underside open: 0.38 |
| b07 | 131 | the same sixteen directions at every pixel | passes, 8 of 8 | none: each tile averages 1,024 pixels |
| b08 | 131 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
| b09 | 131 | `ao.comp` at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| b10 | 131 | the normal map read with `texture()` in place of `textureLod()` at level 0 | passes, 8 of 8 | none: in a compute shader the compiler makes `texture()` a read at level 0, the same code (`renders/texture.out`); and the map has one level |
| b11 | 33 | the map read as it is stored, not times 2 less 1 | stage 5, 1 of 8 | every normal leans towards (1, 1, 1): the open tile's dot (154, 214, 155) |
| b12 | 33 | B taken as `cross(N, T)`, (0, 0, -1): the way v grows reversed | stage 5, 4 of 8 | the cobbles' front and back swapped: the far side at 0.54 |
| b13 | 33 | the map's x along B and its y along T | stage 5, 5 of 8 | the cobbles' left and front swapped: the lit side at 0.44, the far side at 0.69 |
| b14 | 33 | the normal map made `VK_FORMAT_R8G8B8A8_SRGB` | stage 5, 1 of 8 | the numbers turned as colours: the lit side at 0.48 |
| b15 | 33 | the map's normal not made unit length after the turn | passes, 8 of 8 | none; why, by reasoning: the turned normals are near length 1 (Step 18) |
| b16 | 33 | the normal map left in `TRANSFER_DST_OPTIMAL` after the copy | stage 4 | the layer at the submit: the map not in `SHADER_READ_ONLY_OPTIMAL` |
| b17 | 58 | no `barrier()` at the end of each step of the tree | stage 5, 4 of 8 | the sums lose their parts: the open tile's dot (23, 46, 24) |
| b18 | 58 | no `barrier()` between writing the values and the tree | stage 5, 5 of 8 | the cut tile's dot (184, 255, 187) |
| b19 | 58 | the strides from 64, not 128 | stage 5, 4 of 8 | half of each sum: the open tile's dot (61, 122, 62) |
| b20 | 58 | an invocation with no pixel inside returns before the barriers | stage 5, 7 of 8 | the cut tile's dot white, (255, 255, 255) |
| b21 | 58 | a cut tile's openness divided by a whole tile's 1024 pixels | stage 5, 7 of 8 | the cut tile's openness halved: (61, 122, 62) |
| b22 | 58 | the reduction's groups rounded down | stage 5, 5 of 8 | the cut tiles never written, every index [[moves]]: (105, 191, 113) |
| b23 | 58 | each invocation brings one pixel, not its square of four | stage 5, 4 of 8 | a quarter of each sum: the open tile's dot (30, 61, 31) |
| b24 | 58 | the tile's index counted down the columns, not along the rows | stage 5, 5 of 8 | the needles on the wrong tiles: (120, 238, 116) in front of the big ball |
| b25 | 58 | no barrier between `ao.comp` and `tiles.comp` | stage 4 | "READ_AFTER_WRITE hazard detected" at `tiles.comp`, on the pixels |
| b26 | 58 | no barrier between `tiles.comp` and `picture.comp` | stage 4 | "READ_AFTER_WRITE hazard detected" at `picture.comp`, on the tiles |
| b27 | 131 | another hash, PCG, in place of lowbias32 (not a mistake) | passes, 8 of 8 | none (not a mistake) |
| b28 | 131 | the floor told from a ball by the instance [[id]], its place, not the custom index | stage 3 | "The floor is told from a ball by the custom index" |
| b29 | 131 | no occlusion ray traced: every direction above the [[surface]] counted open | stage 5, 4 of 8 | every ray above the floor open: the floor beside the big ball at 0.46 |

The lessons are those each mistake belongs to: this lesson's (131), and the older ones the apps use (126 and 115 in
App A, 33 and 58 in App B). Runs a29, a30 and b27 are not mistakes: they swap the hash for another, to show that the
checks do not read the reference app's own grain. What each check reads in the two reference captures, the values
the rows above are compared with, is in `renders/refvalues.out` (made by `renders/refvalues.sh`).

Two of them, as `RunApps` captured them: App A with no [[filter]], the raw grain of sixteen rays (run a10); and with the
plain Gaussian [[filter]], the guides off, where each roof's edge takes in its wall's shade and building 11's wall the
shade of building 6 above it in the picture (run a11):

@image 131-a10-no-filter.png,131-a11-plain-gaussian.png Left: App A with no [[filter]] (run a10). Right: with the plain Gaussian [[filter]] (run a11): look at the edges of the roofs.

Three more, from their runs again with the captures kept: the camera ray ended at its first hit, so each building shows its far walls and the ground inside it (run a16); each instance's
matrix copied row by row, every building in one pile at the city's middle (run a24); and the building [[moved]] first and
scaled after, the buildings scattered and some off the ground (run a25):

@image 131-a16-eye-first-hit.png,131-a24-transform-transposed.png Left: the camera ray ended at its first hit (run a16). Right: each instance's matrix copied row by row (run a24).

@image 131-a25-scale-then-move-swapped.png The building [[moved]] first and scaled after (run a25).

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4.

Seven mistakes pass, each for a reason said where the code is written: frame 0 adding to what the buffer
held (a09: this memory held zeros, Step 10); a sky neighbour not left out (a14: with the edge flag the sky's [[id]] already
leaves it out, Step 14); a `sigma` of the radius (a15: no check reads the width, Step 14); the occlusion ray without its
first-hit flag (a31: the same answer after a longer walk, Step 13); the same sixteen directions at every pixel of App B
(b07: each tile averages 1,024 pixels, and App A catches the mistake, Step 18); the map read with `texture()` (b10: the
compiler makes it the same read at level 0, measured, Step 18); and the map's normal not made of length 1 (b15: by
reasoning, its numbers are near length 1, Step 18).

# Part 2 · Where the code goes

## Step 7 · Two apps, five files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/131a/Source/` (new) | `main.cpp`, `ClayCity.hpp`, `ClayCity.cpp`, `Shaders/trace.comp`, `Shaders/filter.comp` | 8 to 14 |
| `Apps/131b/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/ao.comp`, `Shaders/tiles.comp`, `Shaders/picture.comp` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks) and
`expected.spec` (the checks). Both READMEs give their main shader's first lines: the bindings and push constants are the
contract between a shader and its app, and the constants are the numbers the checks read the picture by. App A's README
gives the table of the fifteen buildings, and App B's the formula of the cobble: the checks read the picture to the
pixel, and this lesson is about tracing occlusion, not about making a scene.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 126](lesson:126) (cosine-weighted directions about a normal, turned by two directions across it,
  Lesson 126, Step 13) and [Lesson 115](lesson:115) (one bottom level, many [[instances]], each with its own transform,
  column by column, and its own custom index, Lesson 115, Step 12).
- App B uses [Lesson 33](lesson:33) (a normal map decoded from its colour, times 2 less 1, and turned by T, B and N,
  with B the way v grows) and [Lesson 58](lesson:58) (a tree in shared memory, a `barrier()` at every step, invocations
  past the edge that bring 0).

`RunApps 131` runs both apps, App A and then App B, each through the five stages; `RunApps 131a` runs only App A. Run
`RunApps.bat 131a` (Linux: `./RunApps.sh 131a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `ClayCity.hpp` and `ClayCity.cpp`. The class
`Apps::ClayCity` makes a device that can build acceleration structures and ask ray queries, and each frame clears the
whole target to the clay's lightest colour and leaves it in the layout the framework expects. Its result: a captured
frame of one colour. A GPU without one of the three extensions or the three features is not chosen, and a device that
cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The device Lesson 126's apps made.** `VK_KHR_acceleration_structure` for the structures,
   `VK_KHR_ray_query` for the queries, and `VK_KHR_deferred_host_operations`, which the first requires; and their
   features, `accelerationStructure`, `rayQuery`, and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its inputs
   by address ([Lesson 126](lesson:126#step-8), Step 8). `ComputeOperations()` asks for a queue family that can
   dispatch: every shader here is a compute shader. Drawing (graphics operations), on by default, stays
   asked for: Step 12's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   (0.95, 0.91, 0.85), the clay where every ray gets out; it goes on to its `FinalLayout()`. One command buffer, begun,
   recorded, ended and given to `Submit` once. Step 12 replaces the clear with the picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `ClayCity.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::ClayCity`.
2. `ClayCity.hpp`: the class `ClayCity`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides `Setup` and `ExecuteIteration`.
3. `ClayCity.cpp`: the constructor passes the name `"ClayCity"` and a one-line brief to `App`.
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
the class `Apps::ClayCity`, derived from `FRG::Framework::App`, in `Source/ClayCity.hpp` and `Source/ClayCity.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features | the app builds structures and its shaders ask queries. Lesson 126 measured `rayQuery` left out: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/trace.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 126's Step 8 made the same device; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`Require` takes a pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set
returns the set, so the seven calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its
setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::ClayCity>(argc, argv)

ClayCity(): App("ClayCity", "A city of boxes in an even sky ...")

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

## Step 9 · The city: one box, sixteen instances {think}

@job
A step of `Setup`, `"city"`, and the function it calls, `BuildCity`: two bottom levels, the ground and a box, and a top
level of sixteen [[instances]]: the fifteen buildings of the README's table, in its order, then the ground. Its result:
three `RayTracing::AccelerationStructure`s kept as members, and a log line with the top level's size. A mesh the build
cannot read, or an [[instance]] `MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails comes back
as it was.

@idea
1. **Two meshes where a build can read them.** `Common::MakePlane(1, 1)`, a square of side 1 in the xz plane, and
   `Common::MakeCube(1)`, the cube of side 1 centred on the origin. Their vertices and indices go into `HostBuffer`s with
   the usages build input, read only, and shader device address; `TriangleMeshDesc`, `ValidateTriangles` and
   `DescribeTriangles` turn each into a geometry, and `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10)
   builds it and waits. All as Lesson 126's App A did with its plane and sphere ([Lesson 126](lesson:126#step-9), Step 9).
2. **One box, fifteen buildings.** Each building is an [[instance]] of the same bottom level: its transform scales the cube
   to the building's width, height and depth, then [[moves]] it to (x, height / 2, z), so that its foot stands on the
   ground. glm writes that as the move times the scale; read from the right, as matrices apply, the scale comes first
   ([Lesson 115](lesson:115#step-12), Step 12).
3. **Column by column.** `AsInstanceDesc` takes the transform as 16 floats, column by column, which is how a
   `glm::mat4` keeps them: `glm::value_ptr` gives them in that order, and `MakeInstance`
   ([Lesson 114](lesson:114#step-9), Step 9) packs them into the record's rows. Lesson 114, Step 3 measured what
   copying a transform as it lies does.
4. **The custom index names the [[surface]].** Building k gets k, counted from 1; the ground 0. `trace.comp` keeps it as
   the pixel's `id`, the [[filter]]'s first guide: two buildings side by side in the picture must not share their shade.
5. **The ground last.** It is stored after the buildings, so its place in the top level, the [[instance]] [[id]], is 15, not 0:
   a shader that read the place instead of the custom index would take the ground for a building, and the checks see
   it.

@plan
1. `ClayCity.hpp`: a private function `BuildCity`; members `ground_`, `box_` and `city_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `ClayCity.cpp`: in the unnamed namespace, a struct `BuildingDesc` of five floats, `x`, `z`, `width`, `depth` and
   `height`; an array `kBuildings` of the README's fifteen rows, in its order.
3. `Setup`: a second step, `"city"`, that calls `BuildCity()`.
4. `BuildCity`: a lambda that takes a `Common::Mesh`, a name and the member to fill. It makes two `HostBuffer()`s of the
   vertices and the indices with the usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, asks each for its `DeviceAddress()`, and returns any failure.
5. In it, a `TriangleMeshDesc`: the two addresses, the vertex count, a stride of the size of `Common::Vertex3D`, the
   index count. If `ValidateTriangles()` lists a problem, return `Failed()` with `ErrorCode::InvalidArgument` and the
   first. Return `BuildBottomLevel()` of `DescribeTriangles()` of it, moved into the member.
6. Call the lambda for `MakePlane()` of `1.f` and `1u` into `ground_`, then for `MakeCube()` of `1.f` into `box_`.
7. A second lambda that makes an `AsInstanceDesc` from a matrix, a structure and a custom index, gives it to
   `MakeInstance()`, and keeps the record in a vector, saying whether it was made.
8. Each building, counting from 1: `glm::translate()` to its x, half its height and its z, times `glm::scale()` by its
   width, height and depth; the box; the count as its custom index. Then the ground: scaled by `400.f`, custom index
   `0u`. Any refusal: `Failed()` with `ErrorCode::InvalidArgument`.
9. `BuildTopLevel()` of the records, moved into `city_`; log the line the README gives, with the top level's `Size()`.

@rules
each building the box scaled to its size, then moved to (x, height / 2, z), its matrix copied column by column | the checks read the buildings where the table puts them. Measured, each in its own run, with the matrix copied row by row, with the move first and the scale after, and with no lift of half the height: the tower is gone from its place, and "The tower stands at (3.6, -1.2), 5 high" fails (runs a24, a25, a26).
building k given custom index k, the ground 0 | the custom index is the [[filter]]'s first guide. Measured with every building given 1: two buildings side by side in the picture share their shade, and "Where two buildings meet in the picture, neither takes the other's shade" fails (run a27).
the ground stored last | its place, 15, is then not its custom index, and stage 3's check that `trace.comp` reads the custom index means something: read by the place, by reasoning, the ground would be told from a building by 15, not 0, and take a building's normal (run a28 reads the place and stops at stage 3, so nothing was drawn).
a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes; Lesson 115 measured a stride of 12: the meshes become splinters.

@checks Still stage 3.

@hint
`std::copy_n(glm::value_ptr(place), 16, desc.transform.begin())` copies a `glm::mat4` column by column into an
`AsInstanceDesc`. `glm::translate(one, ...) * glm::scale(one, ...)` scales first and [[moves]] second. `BuildBottomLevel`
takes a span of geometries, `std::span(&triangles, 1u)` for one. The trap: a counter that starts at 1 for the first
building, so that no building shares the ground's 0.

@pseudo
bottom(mesh, name, out):
    vertices = HostBuffer(mesh.vertices, usage); indices likewise
    addresses of both                       (each failure: return it)
    desc = TriangleMeshDesc: addresses, counts, stride sizeof(Vertex3D)
    if ValidateTriangles(desc) not empty: Failed(InvalidArgument, ...)
    return BuildBottomLevel(..., span(&DescribeTriangles(desc), 1),
                            name) into out
bottom(MakePlane(1, 1), "ground", ground_)
bottom(MakeCube(1), "box", box_)
add(place, mesh, customIndex): AsInstanceDesc of them; MakeInstance;
    keep the record; return whether it was made
k = 0
for each building b: k += 1
    add(translate(b.x, b.height / 2, b.z)
        * scale(b.width, b.height, b.depth), box_, k)
add(scale(400), ground_, 0)
BuildTopLevel(records) into city_; log its size

@mine

@seen Still stage 3: the shader is Step 11's. The new step runs first at Step 11; its log line is then in `Output/RunApps/ClayCity.log`: `the city: 15 buildings of one box, a top level of 2840 bytes`.

## Step 10 · The pixels' buffer, and the picture {quick}

@job
A step of `Setup`, `"buffers"`, done by `MakeBuffers`: the **pixels**, one record of 32 bytes for each pixel of the
target, in device-local memory, which `trace.comp` writes and `filter.comp` reads, and which keeps its contents from one
frame to the next; and the **picture**, an image the target's size that `filter.comp` writes and the frame blits onto
the target. A buffer or an image that cannot be made ends `Setup` with its error.

@idea
1. **A record a pixel.** Each pixel keeps four things: its normal, its depth, its running sum, its [[surface]]. In GLSL's
   std430 a `vec3` is aligned to 16 bytes and takes 12, so the depth fits in the four after it; the sum and the
   [[surface]] take 8 more, and a `vec2` that nothing reads fills the record to 32. The README gives the struct; the app
   only needs its size.
2. **The GPU's memory, kept.** Only shaders read and write the records, never the CPU, so they live in device-local
   memory (`MemoryUsage::DeviceLocal`, through `BufferBuilder`). The buffer is made once, in `Setup`, and nothing
   clears it between frames: what frame f writes, frame f + 1 finds. That is what makes the sum a running sum.
3. **The picture of its own.** With `--window` the target is a swapchain image without storage usage, so a compute
   shader cannot write it ([Lesson 37](lesson:37#step-16), Step 16): `filter.comp` writes an `R8G8B8A8_UNORM` image of
   the app's own, with storage and transfer-source usage, and a blit puts it on the target.

@plan
1. `ClayCity.hpp`: a private function `MakeBuffers`; members `pixels_`, an `std::optional` of `Resources::Buffer`, and
   `picture_`, an `std::optional` of `Resources::Image`.
2. `ClayCity.cpp`: in the unnamed namespace, `kPixelBytes`, a `VkDeviceSize` of `32u`. `Setup`: a third step,
   `"buffers"`, that calls `MakeBuffers()`.
3. `MakeBuffers`: a `BufferBuilder` of the target's width times its height times `kPixelBytes` bytes, the usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, the memory `GpuMemory::MemoryUsage::DeviceLocal`, the name `"pixels"`; build it
   into `pixels_`, returning any failure. Log the line the README gives.
4. Return an `ImageBuilder` of the target's extent, `VK_FORMAT_R8G8B8A8_UNORM`, the usages
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"picture"`, built into `picture_`.

@rules
32 bytes a pixel | the size of the std430 record both shaders declare (the README's `Pixel`); a smaller buffer would end before the last pixels' records, and a shader writing past a buffer's end is undefined behaviour.
the buffer device-local, made once and never cleared | its contents are the running sums, kept from frame to frame (Step 13). Frame 0 does not read what it held before, so whatever the new memory holds does not matter: measured with frame 0 adding to it instead, all five stages passed (run a09): this memory happened to hold zeros, which Vulkan does not promise. Checked only by reading it.
the picture `R8G8B8A8_UNORM`, storage and transfer-source usage | `filter.comp` declares it `rgba8`; the blit reads it.

@checks Still stage 3.

@hint
`BufferBuilder` has `SetSize`, `AddUsage`, `SetMemory` and `SetDebugName`, then `Build(Device(), Allocator())`;
`MoveInto` puts its result into the member, as every builder here does. Multiply in `VkDeviceSize`: the width times
the height times 32 is a 64-bit number from the start.

@pseudo
MakeBuffers:
    BufferBuilder: size width * height * kPixelBytes,
                   usage STORAGE_BUFFER, memory DeviceLocal, "pixels"
                   build into pixels_          (a failure: return it)
    log "the pixels: W x H records of 32 bytes"
    return ImageBuilder: the target's extent, R8G8B8A8_UNORM,
                         STORAGE | TRANSFER_SRC, "picture"
                         build into picture_

@mine

@seen Still stage 3. From Step 11 on, the log also says `the pixels: 480 x 320 records of 32 bytes`.

## Step 11 · trace.comp: what each pixel sees, and its guides {think}

@job
`Source/Shaders/trace.comp`, new, in its first form. One invocation for each pixel: a ray from the eye through the
pixel's centre, walked to the closest hit. For the sky, the record's `id` is `kSky` and nothing else is written. For a
hit, the record gets the guides, the committed custom index as `id`, the [[surface]]'s normal and the distance as `depth`,
and its running sum: 0 on frame 0, else what the record held, plus this frame's `open`. For now `open` is always 1, a
stand-in: Step 13 makes it the occlusion ray's answer. Inputs: the top level at binding 0, the pixels at binding 1,
the push constants `width`, `height` and `frame`.

@idea
1. **The contract.** Version 460 and `GL_EXT_ray_query`; the top level as an `accelerationStructureEXT`; the records as
   an std430 buffer of `Pixel`; three `uint`s of push constants. The shader has no image to ask its size of, so the
   app pushes it. The README gives these lines and the constants.
2. **A pinhole, the closest hit.** As Lesson 126's `ao.comp` ([Lesson 126](lesson:126#step-11), Step 11): `forward`,
   `right`, `up`, the pixel's centre from -1 to 1, and a query flagged `gl_RayFlagsOpaqueEXT` alone, walked to the end,
   so that it keeps the nearest hit.
3. **The face, in the box's own space.** A building is the cube of side 1, scaled and [[moved]] but never turned. The
   query gives the ray in the [[instance]]'s own space, `rayQueryGetIntersectionObjectRayOriginEXT` and
   `rayQueryGetIntersectionObjectRayDirectionEXT` of the committed intersection: the origin plus t times the direction
   is the hit point there, between -0.5 and 0.5 on each axis. The face it lies on is the axis where it is farthest from
   the centre, at 0.5; the normal is that axis, with that coordinate's sign. Unturned, the box's axes are the world's.
   The ground's normal is up.
4. **The record.** Element `y × width + x` of the buffer, the order `filter.comp` reads them in. The running sum is the
   one line that reads the record before it writes it: frame 0 starts from 0, every later frame adds.

@plan
1. The contract, as the README gives it: version 460; `GL_EXT_ray_query`, `require`; local size 8 by 8; the top level
   at set 0, binding 0; the struct `Pixel` and the std430 buffer `Pixels` of them at binding 1; a `push_constant` block
   of three `uint`, `width`, `height` and `frame`.
2. The README's constants: `kEye`, `kLookAt`, `kTanHalf` and `kSky`.
3. `main`: the pixel from `gl_GlobalInvocationID`; the size from the push constants; an invocation outside it returns.
   The record's index, the pixel's y times `width` plus its x.
4. `forward`, `right`, `up`, the pixel's centre from -1 to 1, the aspect and the direction, as the README gives them.
5. A query: `rayQueryInitializeEXT()` with the top level, `gl_RayFlagsOpaqueEXT`, `0xFF`, `kEye`, `0.001`, the
   direction and `100.0`; `rayQueryProceedEXT()` until it returns false.
6. If the committed type is not `gl_RayQueryCommittedIntersectionTriangleEXT`: the record's `id` is `kSky`; return.
7. `t` from `rayQueryGetIntersectionTEXT()` of the committed intersection; `id`, `rayQueryGetIntersectionInstanceCustomIndexEXT()`
   of it, as a `uint`.
8. The normal starts as up. If `id` is not `0u`: the local point, `rayQueryGetIntersectionObjectRayOriginEXT()` plus `t`
   times `rayQueryGetIntersectionObjectRayDirectionEXT()`, both of the committed intersection; its `abs()`; the normal is
   the x, y or z axis, whichever of the three is largest (x on a tie with y or z, then y), times the `sign()` of that
   coordinate.
9. For now, `open` is `1.0`. The sum: `0.0` if `frame` is `0u`, else the record's `sum`; plus `open`, stored as the
   record's `sum`. Then the record's `normal`, `depth` (that is `t`) and `id`.

@rules
== The contract
the file's first lines and its constants as the README gives them | Step 12's set and push constants match the declarations, and the checks read the picture these numbers give. Measured at `#version 450`: stage 3 stops, the compiler not knowing `rayQueryEXT` (run a18).
the record's index y × `width` + x | `filter.comp` reads its neighbours by that index (Step 14).
== The camera's query
`gl_RayFlagsOpaqueEXT` and no other flag; `rayQueryProceedEXT` until it returns false | the camera must see the closest [[surface]]. Measured with `gl_RayFlagsTerminateOnFirstHitEXT` as well: the camera kept the first face the traversal met, often one behind the nearest, the buildings came out hollow, and three picture checks failed (run a16, pictured in Step 6). Measured with no `rayQueryProceedEXT` anywhere: stage 3 stops, "Every ray query is walked through the scene" (run a17).
the sky: `id` `kSky`, and nothing more | the [[filter]] draws the sky for `kSky` and leaves its neighbours out of every average (Step 14); a sky record's sum is never read.
== The guides
`id`, the committed custom index | stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` (run a28 reads the [[instance]] [[id]] and stops there).
the normal from the face the local hit point lies on; the ground's up | the [[filter]]'s second guide (Step 14), and the hemisphere the occlusion ray stands on (Step 13). Measured with every normal up: a wall's rays then leave along it, half of them into the building, and four picture checks failed (run a20).
the running sum: 0 on frame 0, else the record's sum, plus `open` | the sum is over every frame so far. Measured with no running sum, each frame writing its own `open` while the [[filter]] still divides by the frames: every pixel a sixteenth as bright, and six picture checks failed (run a06).

@checks The grain check passes here only because the picture is one colour: it fails again at Step 13, and passes for good at Step 14.

@hint
`rayQueryGetIntersectionObjectRayOriginEXT(q, true)` and `rayQueryGetIntersectionObjectRayDirectionEXT(q, true)` are
`vec3`s in the [[instance]]'s own space; t is the same there as in the world. `rayQueryGetIntersectionInstanceCustomIndexEXT`
returns an `int`: `uint(...)` makes it the record's type. The trap: return after writing `kSky` for a pixel that sees
nothing, so that the rest never reads a hit that is not there.

@pseudo
the README's first lines and constants

main:
    px = ivec2(global id .xy); size = (width, height)
    if px is outside size: return
    k = px.y * width + px.x
    forward, right, up, screen, aspect, direction: as the README
    eyeRay: rayQueryInitializeEXT(city, gl_RayFlagsOpaqueEXT, 0xFF,
                                  kEye, 0.001, direction, 100.0)
    while rayQueryProceedEXT(eyeRay): nothing
    if the committed type is not a triangle:
        pixel[k].id = kSky; return
    t = the committed distance; id = uint(the committed custom index)
    normal = (0, 1, 0)
    if id != 0:
        local = object-space origin + t * object-space direction
        a = abs(local)
        normal = the axis of the largest of a.x, a.y, a.z,
                 times sign(that coordinate of local)
    open = 1.0                                (until Step 13)
    before = frame == 0 ? 0.0 : pixel[k].sum
    pixel[k].sum = before + open
    pixel[k].normal = normal; .depth = t; .id = id

@mine

@seen Stage 3 passes, and from here on the app runs. Nothing dispatches the shader yet: the capture is Step 8's one colour, the clay's lightest, and only the grain check passes by it: a picture of one colour has no grain. Open ground fails too, (242, 232, 217) where the check wants (229, 219, 205): the faint light on the faces, which the picture has not got yet, is part of the colour it expects.

## Step 12 · The set, two pipelines, and the picture {think}

@job
`Source/Shaders/filter.comp`, new, in its first form, and three things in `ClayCity`: the set, two compute pipelines,
and a frame that runs them. One set layout of three bindings and one set of it; `trace.comp`'s pipeline and
`filter.comp`'s, each with 12 bytes of push constants; and each frame: `trace.comp`, a barrier, `filter.comp` into the
picture, the picture blitted onto the target. For now `filter.comp` draws each pixel's own mean, its sum over the
frames run, as clay: no [[filter]] yet, and with Step 11's stand-in every mean is 1.

@idea
1. **One [[layout]], one set.** Both shaders take their bindings from one set layout: 0 the top level, 1 the pixels, 2 the
   picture. A shader that does not declare a binding ignores it: `trace.comp` has no picture, `filter.comp` no top
   level.
2. **The push constants.** `width` and `height`, since `trace.comp` has no image to ask, and `frame`, the frame's
   number: Step 13's rotation needs it, and the mean is the sum over `frame + 1`. Both pipelines get the same range, so
   the one struct is pushed to each.
3. **The groups.** One invocation a pixel in groups of 8 by 8: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9)
   rounds up, `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks the counts against the device's
   limits. 480 by 320 is 60 by 40 groups, the same for both shaders.
4. **One barrier between them.** `filter.comp` reads what `trace.comp` has just written in the same command buffer: a
   memory barrier from the compute shader's storage writes to its storage reads ([Lesson 26](lesson:26#step-25),
   Step 25). The frame before is over by then: the framework waited for its fence.
5. **The picture.** `filter.comp`: the sky, a blend from (0.45, 0.58, 0.78) at the top to (0.85, 0.87, 0.90) at the
   bottom; any other pixel, `mix` of the dark clay towards the light one by its mean, times a face light,
   0.72 + 0.28 times how squarely the normal faces `kSun`, so that roofs and walls differ in an even sky.

@figure frame_a

@plan
1. `filter.comp`: GLSL 450, local size 8 by 8; the struct `Pixel` and an std430 `readonly` buffer of them at binding 1;
   the picture, an `rgba8` `writeonly` `image2D` at binding 2; the push constants `width`, `height` and `frame`; `kSky`;
   and the README's colours as constants: `kShade`, `kClay`, `kSun`, and the sky's two, `kZenith` and `kHaze`.
2. Its `main`: the pixel; one outside the picture returns; the record's index. If its `id` is `kSky`: store `mix()` of
   `kZenith` and `kHaze` by the pixel's y over the height, alpha `1.0`, and return.
3. Otherwise: the mean, the record's `sum` over `frame` plus one, as a `float`; the face, `0.72` plus `0.28` times the
   larger of `dot()` of the normal and `kSun` and `0.0`; store `mix()` of `kShade` and `kClay` by the mean, times the
   face, alpha `1.0`.
4. `ClayCity.hpp`: a public struct `Push` of three `uint32_t`, `width`, `height` and `frame`; private `MakeSets` and
   `MakePipelines`; members `setLayout_`, `sets_`, `set_` (a `VkDescriptorSet`), `trace_` and `filter_` (each an
   `std::optional` of `Pipelines::Pipeline`), `groups_`.
5. `Setup`: steps `"sets"` and `"pipelines"`.
6. `MakeSets`: the set [[layout]] of the three bindings, all `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set of one
   acceleration structure, one storage buffer and one storage image; allocate `set_`; write the top level, the whole
   pixels buffer (`VK_WHOLE_SIZE`) and the picture's `View()` in `VK_IMAGE_LAYOUT_GENERAL`.
7. `MakePipelines`: the device's limits from `QueryComputeLimits()` of the physical device (`Device()`'s
   `PhysicalHandle()`; [Lesson 55](lesson:55#step-10), Step 10); `groups_` from `DispatchFor()` of the target's size for
   8 by 8; return `ValidateDispatch()`'s first problem, against those limits, as `NotSupported`; log it. A lambda that builds a `ComputePipelineBuilder` of `ShaderPath()` of a file, the
   set layout and a push-constant range for the compute stage of the size of `Push`. Build `"Shaders/trace.comp"` into
   `trace_` and `"Shaders/filter.comp"` into `filter_`.
8. `ExecuteIteration`, after begin: `Push` of the width, the height and the frame's index. A lambda that binds a
   pipeline, binds the set with that pipeline's `Layout()`, pushes the constants and dispatches the groups.
9. Run `trace_`; `RecordMemoryBarrier()` from the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the
   compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`; the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; run `filter_`; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
10. In place of the clear: `vkCmdBlitImage()` of the whole picture onto the whole target, `VK_FILTER_NEAREST`.

@rules
== The set
the three bindings as the README gives them, all for the compute stage | each shader declares the bindings it uses at these numbers.
== The frame
the push constants `width`, `height` and `frame`, with `frame` the frame's index | the mean is the sum over `frame + 1`. Measured with the [[filter]] not dividing by it: by frame 15 every mean is up to sixteen, every pixel white, and six picture checks fail (run a07).
a barrier from the trace's storage writes to the [[filter]]'s storage reads | `filter.comp` reads the records `trace.comp` has just written. Measured without it: stage 4 stops on "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][pixels], which was previously written by another vkCmdDispatch command" (run a19).
the picture from `UNDEFINED` to `GENERAL` each frame, then to `TRANSFER_SRC_OPTIMAL` for the blit | its contents need not be kept, and a storage image is written in `GENERAL`. With a window the target is a swapchain image without storage usage (Lesson 37, Step 16): the blit is the way onto it, and it converts the format.

@checks

@hint
`DescriptorWriter().WriteBuffer(1, pixels_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)` writes the
whole buffer; `WriteAccelerationStructure` and `WriteImage` the others. A blit of the whole image: both regions from
(0, 0, 0) to (width, height, 1). `max(dot(normal, kSun), 0.0)` is the face's share of the light.

@pseudo
filter.comp main:
    px; size = (width, height); outside: return
    k = px.y * width + px.x; id = pixel[k].id
    if id == kSky:
        imageStore(picture, px, (mix(kZenith, kHaze, px.y / height), 1))
        return
    open = pixel[k].sum / float(frame + 1)
    face = 0.72 + 0.28 * max(dot(pixel[k].normal, kSun), 0)
    imageStore(picture, px, (mix(kShade, kClay, open) * face, 1))

MakeSets: layout (0 scene, 1 buffer, 2 image); allocator of 1 set
    set_ = Allocate; write the scene, the pixels, the picture
MakePipelines: groups_ = DispatchFor(size, 8 x 8); validate; log
    trace_ = pipeline(trace.comp); filter_ = pipeline(filter.comp)
ExecuteIteration: push = {width, height, frame index}
    run(trace_); barrier(shader write -> shader read)
    picture UNDEFINED -> GENERAL; run(filter_); -> TRANSFER_SRC
    target -> TRANSFER_DST; blit picture onto it; -> FinalLayout()

@mine

@seen The city stands in an even light with no shade at all: every ray counts as open, each face a little brighter or darker by the faint light. Five checks pass by it, the open ground, the roof's edge, the two buildings, the grain and the tower: none of them needs a shadow to pass. The two that read occlusion fail: the ground beside building 10 is 0.85 and building 1's wall 0.77, both open.

## Step 13 · One occlusion ray a pixel, a frame {think}

@job
`trace.comp` again: the stand-in `open` becomes the answer of one occlusion ray. From the hit point, one short ray in a
direction drawn from the hemisphere about the normal, cosine-weighted, turned by a hash of this pixel and this frame; it
is open if it meets nothing within 1. Each frame adds its 0 or 1 to the pixel's running sum, so the picture after
sixteen frames is the mean of sixteen rays. This is the step that traces the occlusion.

@idea
1. **The hemisphere about the normal.** Lesson 126's basis ([Lesson 126](lesson:126#step-13), Step 13): two more
   directions at right angles to the normal and to each other, so that a direction (a, b, c) about +z becomes a times
   the first, b times the second and c times the normal. A building's walls face four ways and its roof up: the basis
   stands each pixel's hemisphere on its own face.
2. **One cosine-weighted direction.** A point (u.x, u.y) of the unit square gives r, the square root of u.x, the angle a
   whole turn times u.y, and the height, the square root of 1 less u.x: more directions near the normal, as light from
   an even sky counts (Lesson 126, Step 13). With one ray there is no stratification to do: the point is the hash.
3. **A point per pixel, per frame.** Two numbers from the lowbias32 hash of the pixel's x and y and the frame, each
   times 1 / 2^32. Neighbouring pixels ask other directions, so the error is grain, not one hard shadow (Step 4); and
   each frame asks other directions again, so the sum over sixteen frames is sixteen different rays.
4. **The ray.** From the hit point, least distance 0.001, greatest 1, `gl_RayFlagsOpaqueEXT` with
   `gl_RayFlagsTerminateOnFirstHitEXT`: anything at all within the radius blocks it, so the first hit ends the walk.
   Open, 1, if it commits nothing; else 0.

@plan
1. The constants `kTmin`, `0.001`, and `kRadius`, `1.0`; `Hash`, the README's lowbias32 mix of a `uint`.
2. In `main`, the hit point: `kEye` plus `t` times the direction.
3. In place of the stand-in: `s`, `1.0` if the normal's z is at least `0.0`, else `-1.0`; `a`, `b`, `tangent` and
   `other` as the README gives them.
4. `u`: two `Hash()`es of the README's sums of the pixel's x and y and the push constants' `frame`, each times
   one over 2 to the 32. `r`, `sqrt()` of `u.x`; `phi`, `6.2831853` times `u.y`; the direction, `r` times `cos()` of
   `phi` times `tangent`, plus `r` times `sin()` of `phi` times `other`, plus `sqrt()` of one less `u.x` times the
   normal.
5. A second `rayQueryEXT`: `rayQueryInitializeEXT()` with the top level, both flags, `0xFF`, the hit point, `kTmin`, the
   direction and `kRadius`; `rayQueryProceedEXT()` until false; `open` is `1.0` if the committed type is
   `gl_RayQueryCommittedIntersectionNoneEXT`, else `0.0`.

@rules
== The direction
the hemisphere about the pixel's normal, through the basis | a wall's rays must leave the wall. Measured with the direction about +z, not turned: two picture checks fail, "A roof's edge keeps the roof's colour", (127, 119, 111), and "The ground beside a building darkens with the cosine's share of the sky", 0.66 (run a22).
cosine-weighted: r = the square root of u.x, the height the square root of 1 - u.x | light from an even sky counts most near the normal. Measured uniform over the hemisphere: the east wall of building 1, facing a taller building across a street, comes out at 0.66 instead of 0.56, more rays leaving along the street, and "A wall facing a tall neighbour is as dark as its cosine says" fails; the ground at the foot of building 10 comes out at 0.40, below the 0.43 its check needs, and "The ground beside a building darkens with the cosine's share of the sky" fails too (run a21). Measured with r = u.x: the ground at the foot of building 10 comes out at 0.58 instead of 0.47 (run a23). The reference's values, 0.56 and 0.47, are in `renders/refvalues.out`.
the point from the pixel and the frame | measured with one direction everywhere: hard shadows, the ground beside building 10 at 0.13 and building 1's wall at 0.77, and two picture checks fail (run a03). Without the frame in the hash, the same direction every frame: sixteen frames add up one ray sixteen times, and the grain check reads 0.074, above the 0.05 it allows (run a04).
any hash of x, y and the frame | the checks were measured with two others: the PCG hash in place of lowbias32, and other multipliers; both pass all five stages (runs a29, a30).
== The ray
from the hit point, least distance 0.001 | Step 3 of Lesson 126: with 0, a ray can count the [[surface]] it starts on. Measured: the open ground turns speckled and dark, (142, 133, 124), and six of the seven picture checks fail (run a01). Started from the eye instead: nothing is near the eye, every ray is open, the picture has no shade at all (run a05).
greatest distance 1, the radius | occlusion is of what is near. Measured with 100: open ground far from every building darkens, (217, 208, 194), and six of the seven picture checks fail (run a02).
both flags; walked to the end; open if it commits nothing | any hit blocks. Measured without `gl_RayFlagsTerminateOnFirstHitEXT`: all five stages pass (run a31), the same answer after a longer walk: checked only by reading it.

@checks

@hint
`uint` arithmetic wraps, which is what a hash wants: `x * 1973u + y * 9277u + f * 26699u`. The occlusion query is a
second `rayQueryEXT`, not the camera's used again. The trap: the ray starts from the hit point, not the eye, and it is
the hit point of this pixel's closest hit, the eye plus `t` times the camera's direction.

@pseudo
Hash(x): the README's three xor-shifts and two multiplies

in main, after t:  hit = kEye + t * direction
in place of the stand-in:
    s = normal.z >= 0 ? 1 : -1; a = -1 / (s + normal.z)
    b = normal.x * normal.y * a
    tangent = (1 + s * normal.x² * a, s * b, -s * normal.x)
    other = (b, s + normal.y² * a, -normal.y)
    u = (Hash(x * 1973 + y * 9277 + f * 26699),
         Hash(x * 26699 + y * 3181 + f * 1973)) * 2^-32
    r = sqrt(u.x); phi = 6.2831853 * u.y
    d = r cos(phi) tangent + r sin(phi) other + sqrt(1 - u.x) normal
    occlusionRay: initialise (both flags, 0xFF, hit, kTmin, d, kRadius)
    walk it to the end
    open = the committed type is none ? 1.0 : 0.0

@mine

@seen The city stands in its own shade, the streets darkening towards every wall: one ray a pixel a frame, sixteen frames, and no [[filter]], so the shade is grainy. Six of seven pass; the grain check fails, 0.0875, above the 0.05 it allows.

## Step 14 · The edge-aware filter {think}

@job
`filter.comp` again, and the app's two options. Each pixel's mean becomes a weighted average of its neighbours'
means within a radius: a neighbour's weight is a Gaussian of its distance, 0 if it is sky, and, with the edge flag,
0 if it is another [[surface]] or another face of this one. The app gains `--radius` (0 to 8, 3 by default; anything else
ends `Setup` with `InvalidArgument`) and `--plain`, which turns the edge flag off; both reach the shader as two more
push constants. This is the lesson's [[filter]], on a running sum instead of one ray.

@idea
1. **Two sums.** A weighted average keeps two sums side by side, the weights times the values and the weights alone,
   and divides at the end; so the weights need not add up to 1, and a neighbour that does not count adds nothing to
   either. A neighbour outside the picture is skipped: a pixel near the border averages fewer.
2. **The distance.** `exp(-(dx² + dy²) / (2 sigma²))`, `sigma` half the radius, at least 0.5: the window reaches two
   widths out, where a weight has fallen to about an eighth (Step 2).
3. **The guides.** The [[id]]: another building, or the ground, weighs 0, so that a roof beside another building's wall in
   the picture does not take its shade. The normal: a neighbour whose normal's dot product with the pixel's is below
   0.9 is another face, and weighs 0: the roof and the wall of one building share an [[id]], and only the
   normal tells them apart (Step 4). The sky has no estimate, and weighs 0 always.
4. **Sum, then divide.** The neighbours' sums are averaged and the result divided by the frames run: the same as
   averaging their means, with one division a pixel.
5. **The options.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17) declares each in the constructor, and the framework writes the
   value given into the member before `Setup`; a step `"options"` checks the radius first. `--plain` is a flag:
   present or not.

@figure guides

@plan
1. `filter.comp`: two more push constants after `frame`, an `int` `radius` and a `uint` `edges`; the constant `kFace`,
   `0.9`.
2. In `main`, in place of the pixel's own mean: `sigma`, the larger of `radius` times `0.5` and `0.5`; two sums at
   `0.0`. For `dy` and `dx` from minus `radius` to `radius`: the neighbour `q`, the pixel plus (`dx`, `dy`); if it is
   outside the picture, skip it (`lessThan()`, `greaterThanEqual()`, `any()`); its index `j`.
3. Its weight `w`, `exp()` of minus `dx` squared plus `dy` squared, over two `sigma` squared. If the neighbour's `id` is
   `kSky`, `w` is `0.0`; else if `edges` is not `0u` and the neighbour's `id` is not the pixel's, or `dot()` of the two
   normals is below `kFace`, `w` is `0.0`. Add `w` times the neighbour's `sum` to the first sum, and `w` to the second.
4. The mean: the first sum over the larger of the second and a millionth, over `frame` plus one. Then the colour as before.
5. `ClayCity.hpp`: two more fields of `Push`, an `int32_t` `radius` and a `uint32_t` `edges`; private members
   `radius_`, an `int32_t` of `3`, and `plain_`, a `bool` of `false`.
6. `ClayCity.cpp`: the constructor calls `AddOption()` for `"radius"` with `radius_` and for `"plain"` with `plain_`,
   each with its help line from the README.
7. `Setup`: a first step, `"options"`: a radius below `0` or above `8` is `Failed()` with `ErrorCode::InvalidArgument`
   and a sentence that says so.
8. `ExecuteIteration`: the push constants gain `radius_`, and `0u` if `plain_` is set, else `1u`.

@rules
== The weights
the Gaussian of the distance, `sigma` half the radius | Step 2's [[filter]]. Measured with `sigma` the radius itself: all five stages pass (run a15): no check reads the width; half the radius is what Step 3 measured.
with the edge flag: another [[id]] weighs 0 | measured with the normal alone as the guide: building 11's south wall takes building 6's shade above it in the picture, (141, 133, 125) instead of (199, 190, 178), and "Where two buildings meet in the picture, neither takes the other's shade" fails (run a13).
with the edge flag: a normal whose dot product with the pixel's is below 0.9 weighs 0 | measured with the [[id]] alone: the edge of building 10's roof takes its wall's shade, (182, 173, 161) instead of (227, 218, 203), and "A roof's edge keeps the roof's colour" fails (run a12). The plain Gaussian [[filter]], both guides off, fails both (run a11).
a neighbour that is sky weighs 0 | it has no estimate. With the edge flag its [[id]], `kSky`, already leaves it out: measured without the rule, all five stages pass (run a14). It matters for `--plain`, which no check runs: checked only by reading it.
== The result
the first sum over the second, kept from 0 by at least 1e-6, over `frame + 1` | the pixel itself always weighs 1, so the guard never acts here: checked only by reading it. Measured with no [[filter]], the radius 0: the grain of sixteen rays, spread 0.0875 where "Sixteen frames' rays, filtered: the grain is gone" allows 0.05 (run a10).
== The options
`--radius` 0 to 8, else `Setup` fails with `InvalidArgument`; `--plain` the edge flag 0 | the README's table. The checks run with the defaults, radius 3 and the edge flag 1.

@checks

@hint
`any(lessThan(q, ivec2(0)))` is true if either coordinate is below 0; `any(greaterThanEqual(q, size))` if either is
past the edge. The push constants are read through the block's name: `push.radius`. The trap: the pixel itself is one
of the window's neighbours, at distance 0 with weight 1; a loop that skips it averages only the others.

@pseudo
filter.comp, in place of the pixel's own mean:
    sigma = max(radius * 0.5, 0.5); sum = 0; weights = 0
    for dy, dx from -radius to radius:
        q = px + (dx, dy); if q is outside the picture: next
        j = q.y * width + q.x
        w = exp(-(dx * dx + dy * dy) / (2 * sigma * sigma))
        if pixel[j].id == kSky: w = 0
        else if edges != 0 and (pixel[j].id != id
                 or dot(pixel[j].normal, normal) < kFace): w = 0
        sum += w * pixel[j].sum; weights += w
    open = sum / max(weights, 1e-6) / float(frame + 1)

ClayCity(): AddOption("radius", ..., radius_)
            AddOption("plain", ..., plain_)
Setup, first: "options": radius outside 0 .. 8: Failed(InvalidArgument)
push = {width, height, frame, radius_, plain_ ? 0 : 1}

@mine

@seen All five stages pass, 7 of 7. The grain is gone, and each roof stays clean to its edge while the wall below it is shaded.

## Step 15 · App B: the app, and the floor's colour {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`. The class
`Apps::Courtyard` makes the same device as App A, and each frame clears the target to the floor's stone colour,
(0.80, 0.76, 0.70), and leaves it in the layout the framework expects. Its result: a captured frame of one colour; a
device that cannot be made comes back from `Setup` as an error.

@idea
1. **App A's shape again.** One class in `namespace Apps`, one line of `main`, a `Setup` of named steps
   ([Lesson 37](lesson:37#step-21), Step 21), and a frame that begins, records, ends and submits one command buffer.
2. **The same device.** The three extensions and the three features of Step 8: App B builds structures and asks ray
   queries from compute shaders too. Its normal map needs nothing more: a sampled image and a sampler are core Vulkan.
3. **A clear until there is a picture.** As in Step 8, the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, cleared,
   then to its `FinalLayout()`. Step 19 replaces the clear with the picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Courtyard.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Courtyard`.
2. `Courtyard.hpp`: the class `Courtyard`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides.
3. `Courtyard.cpp`: the constructor passes `"Courtyard"` and a one-line brief to `App`; in an unnamed namespace,
   `kStoneColour`, a `VkClearColorValue` of `0.80f`, `0.76f`, `0.70f` and `1.f`.
4. `Setup`: `RunSteps()` of one step, `"device"`, as Step 8's.
5. `ExecuteIteration`: as Step 8's, with `kStoneColour`.

@rules
the class `Apps::Courtyard` in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the three extensions and the three features | as Step 8: the app builds structures and asks queries.
the target to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()` | `VUID-vkCmdClearColorImage-imageLayout-01394`, as in Step 8.

@checks Stage 3 first looks for `Source/Shaders/ao.comp`, which Step 18 writes.

@hint
Copy Step 8's `Setup` and `ExecuteIteration`; only the names and the colour change.

@pseudo
main(argc, argv): return Run<Apps::Courtyard>(argc, argv)
Courtyard(): App("Courtyard", "Stone balls on cobbles ...")
Setup: RunSteps("Setup", { "device": Step 8's device })
ExecuteIteration(frame): begin; target UNDEFINED -> TRANSFER_DST;
    clear to kStoneColour; -> FinalLayout(); end; Submit

@mine

@seen The framework and the app build. Stage 3 needs `Source/Shaders/ao.comp`, which Step 18 writes.

## Step 16 · A floor and four balls {quick}

@job
A step of `Setup`, `"scene"`, done by `BuildScene`: two bottom levels, a plane and a sphere, and a top level of five
[[instances]]: the floor first, scaled by 200, custom index 0; then the four balls of the README's table, each the sphere
scaled by its radius and [[moved]] to (x, r, z), custom index 1. Its result: three acceleration structures kept as
members, and a log line. Failures as in Step 9.

@idea
1. **Step 9 with other meshes.** The same two lambdas: one makes a bottom level from a mesh, one an [[instance]] record
   from a matrix. `Common::MakeSphere(1, 64, 32)` is a sphere of radius 1, fine enough that its triangles do not show
   in the occlusion.
2. **A ball rests on the floor.** Its centre at height r: the sphere scaled by r, then [[moved]] to (x, r, z), the move
   times the scale.
3. **Two custom indices.** 0 the floor, 1 a ball: `ao.comp` maps the floor's normal and takes a ball's from its centre
   by it. Every ball is the same kind of thing, so they share one.
4. **A floor beyond the picture.** 200 across: the camera looks down at the courtyard and every pixel meets the floor
   or a ball, so `ao.comp` has no sky to draw.

@plan
1. `Courtyard.hpp`: a private `BuildScene`; members `floor_`, `ball_` and `scene_`.
2. `Courtyard.cpp`: in the unnamed namespace, a struct `BallDesc` of three floats, `x`, `z` and `radius`; an array
   `kBalls` of the README's four rows.
3. `Setup`: a second step, `"scene"`, that calls `BuildScene()`.
4. `BuildScene`: Step 9's bottom-level lambda, for `MakePlane()` of `1.f` and `1u` into `floor_` and `MakeSphere()` of
   `1.f`, `64u` and `32u` into `ball_`; Step 9's [[instance]] lambda.
5. The floor: scaled by `200.f`, custom index `0u`. Each ball: `glm::translate()` to its x, its radius and its z, times
   `glm::scale()` by its radius, custom index `1u`. Any refusal: `Failed()` with `ErrorCode::InvalidArgument`.
6. `BuildTopLevel()` of the records into `scene_`; log the line the README gives.

@rules
the floor custom index 0, a ball 1 | `ao.comp` chooses the normal by it; stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`. Here the floor is stored first, so its place in the top level is 0 too, and reading the place would, by reasoning, draw the same picture: stage 3 is what stops it (run b28 stops there, so nothing was drawn).
each ball the sphere scaled by r, then [[moved]] to (x, r, z) | each rests on the floor, and the checks read the shade around where it touches.

@checks Still stage 3.

@hint
Step 9's `BuildCity` is the model: the meshes, the table and the transforms change, nothing else.

@pseudo
bottom(MakePlane(1, 1), "floor", floor_)
bottom(MakeSphere(1, 64, 32), "ball", ball_)
add(scale(200), floor_, 0)
for each ball b: add(translate(b.x, b.radius, b.z) * scale(b.radius),
                     ball_, 1)
BuildTopLevel(records) into scene_; log its size

@mine

@seen Still stage 3. The new step runs first at Step 18; its log line is then `the scene: 4 balls on a floor, a top level of 880 bytes`.

## Step 17 · The normal map {think}

@job
A step of `Setup`, `"normal map"`, done by `MakeNormalMap`: a 64 by 64 image, `R8G8B8A8_UNORM`, whose texels are the
normals of one cobble, worked out on the CPU from the README's formula and stored as colours; copied in through a
staging buffer and left in `SHADER_READ_ONLY_OPTIMAL`; and a sampler, linear and repeating, that tiles it over the
floor. Its result: the image and the sampler kept as members, and a log line. A build, an upload or a copy that fails
ends `Setup` with its error.

@idea
1. **A normal as a colour.** A direction has three numbers from -1 to 1, a texel three channels from 0 to 255, which
   the shader reads as 0 to 1. So n is stored as (n + 1) / 2 and read back as the colour times 2 less 1
   ([Lesson 33](lesson:33#step-1), Step 1).
2. **One cobble.** Inside a circle of radius 0.42 of the map's square, a dome: the normal leans out from the middle,
   by up to 0.75 at the rim; outside it, the mortar, straight out, (0, 0, 1). x of the map is the way u grows, y the way
   v grows, down the rows, as Lesson 33's map.
3. **UNORM, not sRGB.** An sRGB format converts what it reads as a colour, and would bend every direction: the numbers
   must reach the shader as they were stored (Lesson 33, Step 1).
4. **Up, by a staging buffer.** The texels go into a `HostBuffer` with transfer-source usage; one `ImmediateSubmit`
   [[moves]] the image to `TRANSFER_DST_OPTIMAL`, copies the buffer into it, `MakeBufferImageCopy`
   ([Lesson 48](lesson:48#step-11), Step 11) describing the one level, and [[moves]] it on to `SHADER_READ_ONLY_OPTIMAL`,
   where a shader may sample it.
5. **A sampler that repeats.** Linear between texels, so the dome is smooth between them; repeat on every axis, so that
   u and v beyond 1 tile the cobble over the whole floor (a sampler, [Lesson 26](lesson:26#step-24), Step 24).

@plan
1. `Courtyard.hpp`: a private `MakeNormalMap`; members `cobbles_`, an `std::optional` of `Resources::Image`, and
   `sampler_`, an `std::optional` of `Resources::Sampler`.
2. `Courtyard.cpp`: in the unnamed namespace, `kMapSide`, `64u`, and a function `CobbleTexel` of a texel's x and y that
   returns its 32 bits: the README's `dx`, `dy` and `r`; the normal (0, 0, 1), or, inside the dome, the README's lean;
   each of its three numbers stored as `std::lround()` of (n + 1) / 2 times 255, red in the lowest byte, then green, then
   blue, alpha 255 in the top byte.
3. `Setup`: a third step, `"normal map"`, that calls `MakeNormalMap()`.
4. `MakeNormalMap`: a vector of 64 times 64 `uint32_t`, each from `CobbleTexel()`, row after row. An `ImageBuilder` of
   64 by 64, `VK_FORMAT_R8G8B8A8_UNORM`, the usages `VK_IMAGE_USAGE_SAMPLED_BIT` and `VK_IMAGE_USAGE_TRANSFER_DST_BIT`;
   build it; a `HostBuffer()` of the texels with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`; any failure returned.
5. `ImmediateSubmit()`: `TransitionImage()` from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`;
   `vkCmdCopyBufferToImage()` with one region, `MakeBufferImageCopy()` of the image's description, level `0u`, layer `0u`,
   one layer, offset `0u`; `TransitionImage()` on to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. Return a failure.
6. Keep the image in `cobbles_`; log the line the README gives.
7. Return a `SamplerBuilder` with `Filter::Linear` and `AddressMode::Repeat`, built into `sampler_`.

@rules
each number n stored as round((n + 1) / 2 × 255) | `ao.comp` reads it back as the colour times 2 less 1. The checks read cobbles lit on the lamp's side and dark on the far side, which these normals make.
the format `R8G8B8A8_UNORM` | measured `R8G8B8A8_SRGB`: the shader receives the numbers converted as colours, every normal bent, and seven of the eight picture checks fail, among them "A cobble is lit on the lamp's side", 0.48, below the 0.63 it needs (run b14).
the image in `SHADER_READ_ONLY_OPTIMAL` before any frame samples it | the set says so (Step 19), and the layer checks it. Measured with the last move left out: stage 4 stops (run b16).
the sampler linear, repeating | repeat makes one cobble of the map tile the floor: (u, v) is the floor's (x, z) over 0.5, far beyond 1.

@checks Still stage 3.

@hint
Lesson 121's App A uploaded its leaf the same way: a staging `HostBuffer`, an `ImmediateSubmit` of two transitions and
a copy. `std::lround(((n + 1.f) * 0.5f) * 255.f)` rounds to the nearest whole number. The trap: red is the lowest
byte of the `uint32_t`, as the bytes of `R8G8B8A8` lie in memory.

@pseudo
CobbleTexel(x, y):
    dx = (x + 0.5) / 64 - 0.5; dy = (y + 0.5) / 64 - 0.5
    r = sqrt(dx * dx + dy * dy); n = (0, 0, 1)
    if r < 0.42: lean = 0.75 * r / 0.42
        n = (dx / r * lean, dy / r * lean, sqrt(1 - lean * lean))
    stored(v) = lround((v + 1) / 2 * 255)
    return stored(n.x) | stored(n.y) << 8 | stored(n.z) << 16 | 255 << 24

MakeNormalMap:
    texels = CobbleTexel of every (x, y), row after row
    image = ImageBuilder 64 x 64, UNORM, SAMPLED | TRANSFER_DST: build
    staging = HostBuffer(texels, TRANSFER_SRC)
    ImmediateSubmit: UNDEFINED -> TRANSFER_DST; vkCmdCopyBufferToImage(
        staging, image, MakeBufferImageCopy(desc, 0, 0, 1, 0));
        TRANSFER_DST -> SHADER_READ_ONLY
    cobbles_ = image; log
    return SamplerBuilder: Linear, Repeat: build into sampler_

@mine

@seen Still stage 3. From Step 18 on, the log also says `the normal map: 64 x 64 texels, one cobble`.

## Step 18 · ao.comp: sixteen rays about the mapped normal, and the bent sum {think}

@job
`Source/Shaders/ao.comp`, new and whole. One invocation for each pixel: the camera's ray to the closest hit; on the
floor, the normal the map gives, turned into the world; on a ball, the normal from its centre. Sixteen occlusion rays
about that normal; the count that get out, and the sum of their directions, stored in the pixel's record with the
normal and which [[surface]] it is. Inputs: the top level at binding 0, the normal map at binding 1, the records at
binding 2, the push constants `width` and `height`.

@idea
1. **The camera, as App A's.** The README's constants give another eye and another angle; the query, its flags and
   its walk are Step 11's. The floor fills the [[view]], so every pixel hits.
2. **The floor's normal, from the map.** The floor's (u, v) is its (x, z) over 0.5, one cobble every 0.5. `textureLod`
   at level 0 reads the map's colour, the map's one level; times 2 less 1 gives the normal in tangent space
   ([Lesson 33](lesson:33#step-1), Step 1). Its x goes along T, the way u grows, (1, 0, 0); its y along B, the way v
   grows, (0, 0, 1); its z along N, (0, 1, 0) ([Lesson 33](lesson:33#step-4), Step 4). On this floor `cross(N, T)` is
   (0, 0, -1), the other way from v: B is not that cross product ([Lesson 33](lesson:33#step-6), Step 6). The sum is
   made of length 1.
3. **Two normals.** The floor's own, up, and the mapped one, leaning on a cobble's side. The rays stand on the mapped
   one, so a cobble's side is shaded by the sky it faces; but a direction that leaves below the floor's own normal
   would go into the floor, and is blocked without being traced.
4. **Sixteen rays, Lesson 126's.** The basis, the stratified points, the rotation by a hash of the pixel, the cosine
   weighting, tmin and both flags, as in [Lesson 126](lesson:126#step-13), Step 13, and Step 13 here; the radius here is
   the README's 0.8.
5. **The bent sum.** A ray that gets out adds its direction `d` to a sum and 1 to the count. The sum points along the
   bent normal: where a ball hides part of the sky, its directions are missing from the sum, and the sum leans away.
   The record keeps the sum as it is: `tiles.comp` adds many of them before it makes the result of length 1.

@figure bent

@plan
1. The README's first lines: version 460, `GL_EXT_ray_query`, local size 8 by 8; the top level at binding 0; a
   `sampler2D` `cobbles` at binding 1; the struct `Pixel` of two `vec4`, `bent` and `normal`, and an std430
   `writeonly` buffer of them at binding 2; the push constants `width` and `height`; the README's constants.
2. `Hash` and `Radical`, as Lesson 126's.
3. `main`: the pixel; outside the picture, return; the record's index. The camera's ray as Step 11's; `t`, the hit
   point.
4. `surface`, up; `normal`, the same; `what`, `kFloor`. If the committed custom index is `kFloor` as an `int`: `tn`,
   `textureLod()` of `cobbles` at the hit's `xz` over `kCobble`, level `0.0`, its `rgb` times `2.0` less `1.0`; the
   normal, `normalize()` of `tn.x` times (1, 0, 0) plus `tn.y` times (0, 0, 1) plus `tn.z` times `surface`. Otherwise:
   `surface`, `normalize()` of the hit less the fourth column of `rayQueryGetIntersectionObjectToWorldEXT()`; the normal,
   the same; `what`, `kBall`.
5. The basis about the normal, as in Step 13. The rotation from the pixel's x and y alone.
6. A sum of three zeros, and a count, `0.0`. For `i` from `0u` to `kSamples` less one: `u`, `r`, `phi` and the
   direction `d` as Lesson 126's; if `dot()` of `d` and `surface` is at most `0.0`, go on to the next; else a query from
   the hit, both flags, `kTmin`, `d`, `kRadius`, walked; if it commits nothing, add `d` to the sum and `1.0` to the
   count.
7. The record's `bent`, the sum and the count; its `normal`, the normal and `what`.

@rules
== The map
the colour times 2 less 1 | the map stores (n + 1) / 2. Measured read as it is stored: every normal leans towards (1, 1, 1), the open tile's dot comes out (154, 214, 155), and seven of the eight picture checks fail (run b11).
x along T (1, 0, 0), y along B (0, 0, 1), z along N | measured with B taken as `cross(N, T)`, (0, 0, -1): the cobbles' front and back swap, "A cobble is dark on the far side from the lamp" reads 0.54, above the 0.42 it allows (run b12). Measured with x along B and y along T: the left and the front swap, and both cobble checks fail, 0.44 and 0.69 (run b13).
`normalize` after the turn | the map's numbers are 8 bits, and linear filtering between two texels shortens a normal (Lesson 33, Step 10). Measured without it: all five stages pass (run b15): checked only by reading it. Why it passes, by reasoning: each texel is of length 1 to within its 8-bit rounding and the turn by T, B and N keeps a length, so only where filtering blends two unlike texels, at a cobble's rim, is the normal much shorter.
`textureLod` at level 0 | `textureLod` names the level outright. In a compute shader the compiler makes `texture()` level 0 anyway: compiled here, both give `OpImageSampleExplicitLod` at `Lod %float_0`, and the two modules are identical (`renders/texture.out`); and the map has one level. Measured with `texture()`: the same picture, all five stages pass (run b10): checked only by reading it.
== The rays
a direction below the floor's own normal is blocked, not traced | it leaves into the floor. Measured traced like any other: a ray from the floor going down finds nothing past tmin and counts as open, and the open tile's dot and the cobbles come out lighter, (127, 255, 130) (run b03).
the ball's normal from its centre | measured with the floor's up for the balls too: the underside of the big ball reads 0.38, above the 0.21 it allows (run b06).
tmin 0.001, the radius 0.8, both flags | Step 13's reasons. Measured with tmin 0: the floor finds itself, and every picture check fails (run b04); with a radius of 100: rays meet balls far off (by reasoning), and three checks fail, among them both leans (run b05).
the rotation by a hash of the pixel | measured with no rotation, the same sixteen directions at every pixel: all five stages pass (run b07), since each tile averages 1,024 pixels and no check here reads the grain. App A's checks catch the same mistake (run a03): here it is checked only by reading it.
== The bent sum
an open ray adds its own direction `d` | measured adding the normal instead: the tiles' bent normals no longer lean away from the balls, and both lean checks fail (run b01). Measured adding every traced direction, open or blocked: the same (run b02).

@checks

@hint
`textureLod(cobbles, hit.xz / kCobble, 0.0).rgb` reads the map at level 0, said outright; in a compute shader `texture()`
gets level 0 anyway (the compiler makes it level 0).
`rayQueryGetIntersectionObjectToWorldEXT(q, true)[3]` is a ball's centre. The trap: test `dot(d, surface)`, the floor's
own normal, not the mapped one; every `d` is above the mapped one by construction.

@pseudo
main:
    px; outside: return; k = px.y * width + px.x
    camera ray, as Step 11; t; hit = kEye + t * direction
    surface = (0, 1, 0); normal = surface; what = kFloor
    if the committed custom index == kFloor:
        tn = textureLod(cobbles, hit.xz / kCobble, 0).rgb * 2 - 1
        normal = normalize(tn.x * (1, 0, 0) + tn.y * (0, 0, 1)
                           + tn.z * surface)
    else:
        surface = normalize(hit - object-to-world[3])
        normal = surface; what = kBall
    tangent, other: the basis about normal
    rotate = (Hash(x * 1973 + y * 9277), Hash(x * 26699 + y * 3181)) * 2^-32
    sum = 0; open = 0
    for i in 0 .. 15:
        u = fract(((i + 0.5) / 16, Radical(i)) + rotate)
        d = cosine-weighted direction of u about normal
        if dot(d, surface) <= 0: next
        a query from hit, both flags, kTmin, d, kRadius; walk it
        if it committed nothing: sum += d; open += 1
    pixel[k].bent = (sum, open); pixel[k].normal = (normal, what)

@mine

@seen Stage 3 passes, and the app runs, but nothing dispatches the shader yet: the capture is Step 15's one colour, and all eight checks of the picture fail.

## Step 19 · The set, two pipelines, and the picture {think}

@job
`Source/Shaders/picture.comp`, new, in its first form, and in `Courtyard`: the pixels' buffer and the picture, the
set, the pipelines of `ao.comp` and `picture.comp`, and a frame that runs them. Each frame: `ao.comp`, a barrier,
`picture.comp`, the picture blitted onto the target. The picture: each pixel's colour lit by the even sky, by its
openness, and by a low lamp on the left, by its mapped normal. The needles come in Step 20.

@idea
1. **The records.** 32 bytes a pixel, two `vec4`s, in device-local memory, as App A's pixels (Step 10); here they are
   written and read within one frame, nothing kept.
2. **One set for the three shaders.** 0 the top level; 1 the normal map and its sampler, one combined image sampler, in
   `SHADER_READ_ONLY_OPTIMAL`; 2 the pixels; 4 the picture. Binding 3, the tiles, joins in Step 20: the numbers are the
   README's from the start.
3. **The light.** `0.55` of it from the even sky, times the pixel's openness, the count over 16; `0.45` from a lamp low
   on the left and in front, (-0.55, 0.65, 0.52) made of length 1, times how squarely the mapped normal faces it. On
   the floor the lamp shows the cobbles, lit on their left and front, dark behind; the sky shows the shade of the balls.
4. **The frame.** App A's, with one shader more to come: a barrier after `ao.comp`'s writes, so that `picture.comp`
   reads them.

@plan
1. `picture.comp`: GLSL 450, local size 8 by 8; the struct `Pixel` and an std430 `readonly` buffer at binding 2; the
   picture, `rgba8` `writeonly` `image2D`, at binding 4; the push constants `width` and `height`; the README's
   numbers as constants: `kSamples`, the floor's colour `kStone`, the balls' `kClay`, the lamp's direction `kLamp`, and the
   sky's share of the light, `0.55`, as `kSky`.
2. Its `main`: the pixel; outside, return; the record. `open`, the count over `kSamples`; `lamp`, the larger of `dot()`
   of the normal and `normalize()` of `kLamp`, and `0.0`; the albedo, `kStone` where the record's w is `0.0`, else
   `kClay`; store the albedo times `kSky` times `open` plus one less `kSky` times `lamp`, alpha `1.0`.
3. `Courtyard.hpp`: the struct `Push` of two `uint32_t`, `width` and `height`; private `MakeBuffers`, `MakeSets` and
   `MakePipelines`; members `pixels_`, `picture_`, `setLayout_`, `sets_`, `set_`, `ao_`, `paint_` and `pixelGroups_`.
4. `MakeBuffers`: the pixels, the width times the height times `32u` bytes, storage, `DeviceLocal`, `"pixels"`; the
   picture as App A's.
5. `MakeSets`: the [[layout]] of bindings 0, 1 (`VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`), 2 and 4; an allocator of one
   set with one acceleration structure, one combined image sampler, one storage buffer and one storage image; write the
   top level; the map's `View()` with `sampler_`'s `Handle()` in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; the whole
   pixels buffer; the picture in `VK_IMAGE_LAYOUT_GENERAL`.
6. `MakePipelines`: `pixelGroups_` for 8 by 8, validated against the device's limits from `QueryComputeLimits()` as in
   Step 12, logged; `"Shaders/ao.comp"` into `ao_`,
   `"Shaders/picture.comp"` into `paint_`, each with the set layout and a push-constant range of the size of `Push`.
7. `ExecuteIteration`: `Push` of the width and the height; run `ao_`; the storage barrier; the picture to `GENERAL`;
   run `paint_`; the picture to `TRANSFER_SRC_OPTIMAL`; the blit in place of the clear.

@rules
the bindings as the README numbers them, binding 1 a combined image sampler in `SHADER_READ_ONLY_OPTIMAL` | `ao.comp` declares a `sampler2D` there. Measured with the map left in `TRANSFER_DST_OPTIMAL`, the layout the set names wrong: stage 4 stops (run b16).
a barrier from `ao.comp`'s storage writes to the next shader's reads | measured without it, once Step 20 puts `tiles.comp` there: stage 4 stops on "READ_AFTER_WRITE hazard detected" (run b25).
the lamp on the mapped normal, the sky on the openness | the cobble checks read the lamp's light on the map's normals; the ball and floor checks read the sky's on the openness.

@checks

@hint
`WriteImage(1, cobbles_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)` writes a combined image
sampler: the descriptor type defaults to it. Step 12's lambda that binds, pushes and dispatches serves again with a
group count of its own.

@pseudo
picture.comp main:
    px; outside: return; me = pixel[px.y * width + px.x]
    open = me.bent.w / 16
    lamp = max(dot(me.normal.xyz, normalize(kLamp)), 0)
    albedo = me.normal.w == 0 ? kStone : kClay
    imageStore(picture, px, (albedo * (kSky * open + (1 - kSky) * lamp), 1))

MakeBuffers: pixels = 32 bytes a pixel, DeviceLocal; picture
MakeSets: layout (0 scene, 1 map + sampler, 2 pixels, 4 picture); write all
MakePipelines: pixelGroups_; ao_ = ao.comp; paint_ = picture.comp
ExecuteIteration: push = {width, height}
    run(ao_); barrier(shader write -> shader read)
    picture -> GENERAL; run(paint_); -> TRANSFER_SRC; blit; FinalLayout()

@mine

@seen The courtyard: cobbles lit on their left and front by the lamp, dark behind, each ball in a soft shade on the floor and dark beneath. Four checks pass: the two of the cobbles, the big ball's underside and the floor beside it. The four that read the tiles' dots fail: there are no dots yet.

## Step 20 · The tiles: a tree, and a needle each {think}

@job
`Source/Shaders/tiles.comp`, new, its buffer, binding 3 and pipeline, and `picture.comp` again. One group of 16 by 16
invocations for each tile of 32 by 32 pixels, the counts rounded up; each invocation brings the bent sums and counts of
its four pixels, a square of 2 by 2; a tree in shared memory adds the 256; invocation 0 writes the tile's mean bent
normal, made of length 1, and its openness, over the tile's own pixels. In the frame, `tiles.comp` runs between the two
others, a barrier after it. `picture.comp` draws each tile's needle and dot over the picture, unless `--hide_needles`
is given, which reaches it as a third push constant.

@idea
1. **The tree.** As [Lesson 58](lesson:58#step-2)'s, a sum of `vec4`s: 256 values in shared memory, strides 128, 64
   down to 1, each step adding the entry a stride further on into the lower half; a `barrier()` after the values are
   written, and one at the end of every step, outside the `if`, since each step reads what other invocations wrote
   ([Lesson 58](lesson:58#step-3), Step 3).
2. **Four pixels an invocation.** A group may hold 1024 invocations on this GPU ([Lesson 55](lesson:55#step-5), Step 5 measured it), but the tree wants a power of two and
   a tile of 32 by 32 is 1024 pixels: 256 invocations of four pixels each keeps the tree at 256 and the shared memory at
   4096 bytes, which `SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11) checks.
3. **Past the edge: present, with nothing.** 528 by 336 is 16 tiles and a half across, 10 and a half down. In a cut
   tile, a pixel outside the picture is not read, and an invocation with none of its four inside still writes its zero
   and reaches every `barrier()`: every invocation of a group must.
4. **The mean.** xyz, the summed directions, made of length 1: the mean bent normal of some 16,000 rays, steady without
   a [[filter]]. w, the open rays over 16 times the tile's own pixels, its width inside the picture times its height inside
   it: a cut tile is averaged over what it has.
5. **The needle.** At the centre of the tile's part inside the picture, a line 14 pixels times the bent normal's
   projection on the camera's right and up, `right` and `up` as `ao.comp` makes them; and a dot of radius 3 in the
   colour (m × 0.5 + 0.5) times the openness: straight up is pale green, leaning right is redder, leaning towards the
   camera bluer.

@figure tiles

@plan
1. `tiles.comp`: GLSL 450, local size 16 by 16; the records at binding 2, `readonly`; an std430 `writeonly` buffer
   `Tiles` of an array of `vec4`, `tile`, at binding 3; the push constants `width` and `height`; `kSamples`; a `shared` array of 256
   `vec4`, `part`.
2. Its `main`: `lane`, `gl_LocalInvocationIndex`. `value`, four zeros; for `i` from `0u` to `3u`: the pixel, twice
   the invocation's global x and y, plus the low bit of `i` across and its next bit down; if it is inside the picture, add its record's `bent`.
   `part` at `lane` is `value`; `barrier()`.
3. A loop: `stride` from `128u` while above `0u`, halved each pass; inside, if `lane` is below `stride`, `part` at
   `lane` adds `part` at `lane` plus `stride`; then, outside that `if`, `barrier()`.
4. If `lane` is `0u`: the corner, the group's [[id]] times `32u`; `count`, `min()` of `32u` and the width less the corner's
   x, times the same for the height; the sum's xyz, `normalize()`d if its `length()` is above `0.0`, else zero; store at
   the group's y times `gl_NumWorkGroups.x` plus its x, with w the sum's w over `count` times `kSamples`.
5. `picture.comp`: binding 3, `readonly`; a third push constant `needles`; `ao.comp`'s `kEye` and `kLookAt`; and the
   README's numbers as constants: the tile's side `kTile`, the ink `kInk`, the needle's `kNeedle`, the dot's `kDot`. With `needles` not `0u`, after the colour: the tile, the pixel over `kTile`; its
   mean; the tile's size inside the picture and its centre; the camera's `forward`, `right` and `up`; the tip; the
   distance from the pixel's centre to the segment, the projection clamped to 0 to 1; within `0.6`, `kInk`; within
   `kDot` of the centre, the mean's xyz times `0.5` plus `0.5`, times its w.
6. `Courtyard.hpp`: `kTile`, `32u`, public; `needles` in `Push`; `hideNeedles_`, a `bool` of `false`; members `tiles_`,
   `average_` and `tileGroups_`.
7. `Courtyard.cpp`: `kTreeSide`, `16u`; the constructor's `AddOption()` of `"hide_needles"`. `MakeBuffers`: the
   tiles, the number across times the number down, each rounded up, times `16u` bytes; log it. `MakeSets`: binding 3 a
   storage buffer, two storage buffers a set, the tiles written. `MakePipelines`: `tileGroups_` from `DispatchFor()` of
   the target's size for `kTile` by `kTile`, `ValidateDispatch()` with `kTreeSide` by `kTreeSide`,
   `SharedMemoryFits()` of 16 times 16 times 16 bytes, both against the same limits, else `NotSupported`; the log line; `"Shaders/tiles.comp"` into
   `average_`.
8. `ExecuteIteration`: the push constants gain `0u` with `hideNeedles_`, else `1u`; after `ao.comp`'s barrier, run
   `average_` over `tileGroups_`, and the same barrier again.

@rules
== The tree
a `barrier()` after the values are written, and at the end of every step, outside the `if` | each step reads entries other invocations wrote. Measured without the one in the loop: the sums lose their parts, every dot nearly black, (23, 46, 24) on open floor, and the four checks of the dots fail (run b17). Without the first one: the cut tile's dot comes out (184, 255, 187), and three checks fail (run b18): undefined behaviour, which this GPU happens to show there.
strides from 128, halving to 1 | 256 entries need 8 steps. Measured from 64: half of each group's values are never added, the dots half as bright, (61, 122, 62) on open floor (run b19).
four pixels an invocation | a tile is 1024 pixels and the group 256 invocations. Measured with one pixel each: a quarter of each tile is added, the openness a quarter, and every dot check fails (run b23).
an invocation with no pixel brings 0 and reaches every `barrier()` | measured returning early instead: the cut tiles' dots came out white, (255, 255, 255), and "A tile cut short by the picture's edge is averaged over its own pixels" fails (run b20): undefined behaviour, which this GPU happens to show this way.
== The mean
w over the tile's own pixels times 16 | measured over a whole tile's 1024 pixels: the cut tile's openness is halved, its dot (61, 122, 62) (run b21).
the tile's index, its row times the groups across plus its column | `picture.comp` reads tile t at t.y times the tiles across plus t.x. Measured counted down the columns instead: the needles are drawn on the wrong tiles, and three checks of the dots fail (run b24).
== The frame
the groups rounded up, `DispatchFor` | measured rounded down, 16 by 10: the cut tiles are never written, and the groups across, `gl_NumWorkGroups.x`, is 16, not 17, so every tile's index [[moves]]: three checks fail (run b22).
a barrier after `tiles.comp`, before `picture.comp` | `picture.comp` reads the tiles. Measured without it: stage 4 stops on "READ_AFTER_WRITE hazard detected ... reads VkBuffer [...][tiles]" (run b26).

@checks

@hint
`shared vec4 part[256];` is shared memory of `vec4`s; `gl_LocalInvocationIndex` numbers the group's 256 invocations
from 0, `gl_WorkGroupID` and `gl_NumWorkGroups` say which group and how many. The distance from a point p to the segment
from c to tip: h = clamp(dot(p - c, tip - c) / dot(tip - c, tip - c), 0, 1), then the length of p - c - h (tip - c).
The trap: the `barrier()` in the loop is outside the `if`; inside it, the invocations that skip the add would skip the
barrier too.

@pseudo
tiles.comp main:
    lane = local index; value = vec4(0)
    for i in 0 .. 3:
        p = global id * 2 + (i & 1, i >> 1)
        if p is inside the picture: value += pixel[p.y * width + p.x].bent
    part[lane] = value; barrier()
    for stride = 128, while stride > 0, stride halves:
        if lane < stride: part[lane] += part[lane + stride]
        barrier()                                  (every invocation)
    if lane == 0:
        corner = group id * 32
        count = min(32, width - corner.x) * min(32, height - corner.y)
        mean = length(part[0].xyz) > 0 ? normalize(part[0].xyz) : 0
        tile[group.y * groups across + group.x] =
            (mean, part[0].w / (count * 16))

picture.comp, after the colour, if needles != 0:
    t = px / 32; m = tile[t.y * tiles across + t.x]
    inside = min(32, size - t * 32); centre = t * 32 + inside / 2
    tip = centre + 14 * (dot(m.xyz, right), -dot(m.xyz, up))
    if the pixel's centre is within 0.6 of centre..tip: colour = kInk
    if it is within kDot of centre: colour = (m.xyz * 0.5 + 0.5) * m.w

@mine

@seen All five stages pass, 8 of 8. Over every tile a needle: upright on open floor, leaning away from each ball beside it, and on the balls pointing out from them.

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 131
RunApps.bat 131
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran with
`--headless_surface`, the framework's window path on a surface that needs no display, and passed every check of their
specs with no validation error. That is all the run printed: it logged neither a swapchain nor a present, so this page
does not claim them:

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed. These two apps have not been. Their checks read pictures made from whole-number hashes and fixed
directions; App A's were measured with two other hashes as well (runs a29 and a30), and App B's with one (run b27), and
passed every time, so another GPU should come close.

Then play. App A: `--frames 1` shows one ray a pixel, [[filtered]]; `--radius 0 --frames 1`, its raw grain; `--plain`, the
walls' shade creeping onto the roofs; `--frames 64` and `--radius 1`, a finer picture from more rays and less
averaging. App B: `--hide_needles` shows the courtyard alone; `--width 1024 --height 640`, more tiles, each the same
32 by 32.

@box At work
Real-time renderers trace one or two occlusion rays a pixel, as App A does, and hand the grain to a denoiser that
averages across neighbours, guided by depth and normals as App A's [[filter]] is, and across frames, reprojecting last
frame's result onto this frame's pixels where App A's camera simply stands still. Bent normals are stored beside
ambient occlusion in many engines: the light of the sky, or of a probe, is then looked up along the bent normal, the way
the open sky lies, rather than along the [[surface]]'s normal.
@end

# Where this shows up next

- [Lesson 132](lesson:132) is where the seams show: rays that start on a [[surface]], as every occlusion ray here does,
  and what goes wrong where that [[surface]] is only an approximation, or where they leave it at a grazing angle.
