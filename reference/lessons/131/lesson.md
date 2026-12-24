lesson: 131
title: Traced ambient occlusion
emoji: 🌫️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 130, about ten minutes. A colleague's Fresnel makes the floor a perfect mirror everywhere. Before
you open a hint, say which way the camera ray's direction points where it meets the floor.

@fixit 130a

# Before you start

@outcome
Two apps of yours on your framework, each made by compute shaders that trace **ambient occlusion**, and `RunApps`
checks both. App A is a city of fifteen boxes in clay. Each frame sends **one** occlusion ray a pixel and adds its
answer to a running sum the GPU keeps from frame to frame. An **edge-aware [[filter]]** averages each pixel only with
neighbours on the same face of the same building, guided by what the camera ray hit and which way it faces. App B is
four stone balls on a cobbled floor. It sends sixteen rays a pixel about the normal a **normal map** gives, and adds
the directions that get out into the **bent normal**. A tree in shared memory takes each tile's mean, drawn as a
needle.
Measured first, on the course's GPU (lavapipe, a software GPU), with a program in plain Vulkan: one ray a pixel against
1,024, and [[filters]] of several kinds.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One ray a pixel, and two passes {background}

**Ambient occlusion** is how much of the sky above a point is open. Lesson 126 measured it as the fraction of short
rays from the point, in directions over the hemisphere about its normal, that meet nothing. Out in the open it is 1;
at the foot of a wall, less. Lesson 126's measured shader asked sixteen such occlusion rays at each pixel and wrote
that fraction. With one ray, each pixel's estimate is 0 or 1: right on average, but a picture of black and white
grains. Neighbouring pixels on the same [[surface]] see almost the same hemisphere, so averaging their estimates gives
back most of what the fifteen missing rays would have.

Averaging needs every pixel's estimate written before any pixel reads its neighbours', so the work is two compute
passes. The first is Lesson 126's shader with one occlusion ray, rotated at each pixel as in Lesson 126. Instead of a
colour it stores three values for each pixel in a buffer. `ao` is the raw estimate. `depth` is the distance along the
camera ray. `id` is a number for the [[surface]] the camera ray hit, `0xFFFF` for the sky. The depth and the [[id]]
are this [[filter]]'s **guides**: what tells it where it must not average across. App A's [[filter]], from Step 14 on,
is guided by the [[id]] and the normal instead; Step 4 says why. The second pass is the [[filter]]: it reads the three
arrays and writes the frame. A barrier between them makes the first pass's writes visible to the second's reads.

@figure passes

## Step 2 · The filter: three weights {background}

For each pixel `k`, pass 2 takes a weighted average of the raw estimates within a radius, and multiplies it by the
[[surface]]'s colour. A neighbour `j`'s weight is three factors: a Gaussian of its distance, so near neighbours count
most; 0 if it is another [[surface]], by `id`; and a fall with the depth difference, `exp(-|depth[j] - depth[k]| /
(0.02 depth[k]))`. A **plain Gaussian [[filter]]** keeps only the first and skips the sky. It is not a box [[filter]],
whose weights are all equal: its weights are Gaussian too. It lacks any sense of edges.

@figure filter

## Step 3 · Measured: rays, and filters {background}

The floor and the arrow, 0.1 above it, as in Lesson 126's measurements; 128 by 128. Each frame against the one from
1,024 rays a pixel: the root mean square difference in steps of 1/255. It is taken over every pixel, and over the 2,558
within 2 pixels of another [[surface]] or the sky. The measuring shaders hold the code of Steps 13 and 14, so they and
their program are not in your copy. What the program printed is in `renders/make.out`, and the layer's own words in
`renders/words.out`. It ran on the course's GPU under the validation layer 1.4.357, as the last
line of `make.out` says, with a messenger of its own that reports each error and lets the call go on.

The program runs two shaders, the two passes of an earlier, single app of this lesson, kept for these measurements.
One is its trace, with two switches the cases set (the number of rays, and one direction everywhere); the other, its
[[filter]], as it is. They are close to what you write in Steps 13 and 14, so leave them unread until you have written
those.

@terminal renders/make.out 1-21

@image 131-truth.png,131-raw.png Left: 1,024 rays a pixel. Right: one ray, no [[filter]].

@image 131-box.png,131-right.png Left: one ray, a plain Gaussian [[filter]] of radius 4. Right: one ray, the edge-aware [[filter]] of radius 4.

One ray raw was 12.7 steps off, 24.4 near the edges. The plain Gaussian [[filter]] brought it to 4.1, but 9.8 near the
edges. At (73, 57), on the arrow, it averaged in the darkened floor around it: (212, 47, 47) instead of the arrow's
(230, 51, 51). The edge-aware [[filter]], 2.7 and 5.7: a sixteenth of the rays for 1.4 times the error of sixteen over
every pixel, and about twice it near the edges (5.7 against 2.9).

## Step 4 · Measured: a wider radius, one direction everywhere, no depth factor {background}

@terminal renders/make.out 22-29

@image 131-fixed.png One ray, the same direction at every pixel, [[filtered]]: a hard shadow on one side.

A radius of 8 averaged away real variation: 3.1, and (63, 62) beside the arrow came out 124, lighter than the 99 of
1,024 rays. With the same direction at every pixel, one ray asks "is anything that way?" everywhere: a hard shadow on
one side, (36, 45) at 52 instead of 129. No [[filter]] can average it away; 8.5.

The mean brightness was 0.563 to 0.565 in every case. A [[filter]] [[moves]] grain around; it hardly changes the
average. So the mean says nothing about a [[filter]], and the apps' checks read pixels and small regions.

And the edge-aware [[filter]] without its depth factor, by [[surface]] alone:

@terminal renders/make.out 30-34

The error was the same to a tenth, 2.7 and 5.7, and 553 pixels of 16,384 changed, by at most 4 of 255. Here each
[[surface]] is flat and faces the camera. So a neighbour on the same [[surface]] is at nearly the same depth, and the
factor is close to 1: here the depth adds almost nothing to the [[id]]. In a city, a building's roof and its walls are
one [[instance]], with one custom index (the number each [[instance]] carries for its shaders,
[Lesson 115](lesson:115#step-12), Step 12). They meet at a fold: there the **normal** tells them apart, and App A
guides its [[filter]] by the [[id]] and the normal.

Last, case 4 with the barrier between the passes left out, and synchronization validation on:

@terminal renders/make.out 35-47

In case 8 the layer said nothing about the missing barrier, and its numbers are case 4's, digit for digit: on lavapipe
the second dispatch ran after the first anyway. The reason the layer was silent: layer 1.4.357 judges a shader's reads
and writes only when its setting `syncval_shader_accesses_heuristic` is on. Case 9 turns it on, as the framework does
for every app, and the layer reports the [[filter]]'s read after the trace's write (its words are in
`renders/words.out`). Case 10, the barrier back, shows the layer is on at all: a fill and then a copy into one buffer,
with nothing between them, reported.

## Step 5 · Two apps: a clay city, and bent normals in a courtyard {background}

Steps 1 to 4 measured one-ray occlusion and its [[filter]] with a program in plain Vulkan. Now two apps of yours trace
ambient occlusion from compute shaders, on your framework, each built with Lesson 118's `BuildBottomLevel` and
`BuildTopLevel`, as Lesson 126's apps were.

**App A, a clay city.** Fifteen buildings on open ground under an even sky, each one box scaled and [[moved]] by its
[[instance]]: [Lesson 115](lesson:115)'s one mesh, many [[instances]]. Each frame sends one occlusion ray a pixel and
adds its answer, 0 or 1, to the pixel's **running sum** in a buffer the GPU keeps from frame to frame. After sixteen
frames, sixteen rays a pixel, at the cost of one a frame. Adding frames up so is accumulation, which
[Lesson 138](lesson:138) teaches in full. `filter.comp` averages each pixel's mean with its neighbours on the same
[[surface]] and the same face (Steps 8 to 14).

@figure frame_a

**App B, bent normals in a courtyard.** Four stone balls on a cobbled floor, the cobbles a **normal map**,
[Lesson 33](lesson:33)'s. Each pixel sends sixteen occlusion rays; the count that get out is its openness, and the sum
of their directions points along its **bent normal**, the way the open sky lies. [Lesson 58](lesson:58)'s tree in
shared memory takes each tile's mean bent normal, drawn as a needle (Steps 15 to 20).

@image 131-reference-a.png,131-reference-b.png The two finished apps, as `RunApps` captures them: App A, 480 by 320 after sixteen frames, and App B, 528 by 336.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`. Each run's messenger is the framework's own, which logs what the
layer reports and lets the call go on. So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for, or does not compile.
- **Stage 4** stops: the layer reported something, the app ran on to its end, and the run fails on the count of
  errors.
- **Stage 5** fails some of the checks of the picture (7 for App A, 8 for App B), and names them.

One run, a11, the plain Gaussian [[filter]], the guides off:

@terminal renders/appvariants.out 262-276

Two of them, as `RunApps` captured them:

- App A with no [[filter]], the raw grain of sixteen rays (run a10).
- With the plain Gaussian [[filter]] (run a11). Each roof's edge takes in its wall's shade, and building 11's wall the
  shade of building 6 above it in the picture.

@image 131-a10-no-filter.png,131-a11-plain-gaussian.png Left: App A with no [[filter]] (run a10). Right: with the plain Gaussian [[filter]] (run a11): look at the edges of the roofs.

Three more, from their runs again with the captures kept (`renders/captures.out`):

- the camera ray ended at its first hit, so each building shows its far walls and the ground inside it (run a16);
- each instance's matrix copied row by row, every building in one pile at the city's middle (run a24);
- the building [[moved]] first and scaled after, the buildings scattered and some off the ground (run a25).

@image 131-a16-eye-first-hit.png,131-a24-transform-transposed.png Left: the camera ray ended at its first hit (run a16). Right: each instance's matrix copied row by row (run a24).

@image 131-a25-scale-then-move-swapped.png The building [[moved]] first and scaled after (run a25).

Seven mistakes pass every check, each for a reason said where its code is written. Runs a29, a30 and b27 swap the hash
for another and pass too, so the checks do not read the [[reference]] app's own grain. The By-hand answers name the
runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (131), or an older one the apps use (126 and 115 in App
A, 33 and 58 in App B). A run named a.. changes App A, b.. App B. What each check reads in the two [[reference]]
captures, the values the rows are compared with, is in `renders/refvalues.out`.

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
| b05 | 131 | the occlusion rays 100 long, not 0.8 | stage 5, 5 of 8 | rays meet balls far off: the big ball's underside at 0.08, both leans off; the picture looks much the same |
| b06 | 131 | a ball's normal taken as the floor's, up | stage 5, 7 of 8 | the big ball's underside open: 0.38 |
| b07 | 131 | the same sixteen directions at every pixel | passes, 8 of 8 | none: each tile averages 1,024 pixels |
| b08 | 131 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Every ray query is walked through the scene" |
| b09 | 131 | `ao.comp` at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| b10 | 131 | the normal map read with `texture()` in place of `textureLod()` at level 0 | passes, 8 of 8 | none: the same code (`renders/texture.out`) |
| b11 | 33 | the map read as it is stored, not times 2 less 1 | stage 5, 1 of 8 | every normal leans towards (1, 1, 1): the open tile's dot (154, 214, 155) |
| b12 | 33 | B taken as `cross(N, T)`, (0, 0, -1): the way v grows reversed | stage 5, 4 of 8 | the cobbles' front and back swapped: the far side at 0.54 |
| b13 | 33 | the map's x along B and its y along T | stage 5, 5 of 8 | the cobbles' left and front swapped: the lit side at 0.44, the far side at 0.69 |
| b14 | 33 | the normal map made `VK_FORMAT_R8G8B8A8_SRGB` | stage 5, 1 of 8 | the numbers turned as colours: the lit side at 0.48 |
| b15 | 33 | the map's normal not made unit length after the turn | passes, 8 of 8 | none: the turned normals are near length 1 (Step 18) |
| b16 | 33 | the normal map left in `TRANSFER_DST_OPTIMAL` after the copy | stage 4 | the layer at the submit: the map not in `SHADER_READ_ONLY_OPTIMAL` |
| b17 | 58 | no `barrier()` at the end of each step of the tree | stage 5, 4 of 8 | the sums lose their parts: the open tile's dot (23, 46, 24) |
| b18 | 58 | no `barrier()` between writing the values and the tree | stage 5, {os|5|6} of 8 | the cut tile's dot (184, 255, 187) |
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

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:
by a check of the picture, at stage 3, or at stage 4. Three of the runs that fail show this GPU's answer to
what Vulkan leaves undefined, a `barrier()` left out or skipped inside a shader (b17, b18, b20), and another GPU may
answer otherwise.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, five files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/131a/Source/` (new) | `main.cpp`, `ClayCity.hpp`, `ClayCity.cpp`, `Shaders/trace.comp`, `Shaders/filter.comp` | 8 to 14 |
| `Apps/131b/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/ao.comp`, `Shaders/tiles.comp`, `Shaders/picture.comp` | 15 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its option, its checks), and
`expected.spec`, the checks. Both READMEs give their main shader's first lines: the bindings and push constants are
the contract between a shader and its app, and the constants are the numbers the checks read the picture by. App A's
README gives the table of the fifteen buildings, and App B's the formula of the cobble. Both are given because the
checks read the picture to the pixel, and this lesson is about tracing occlusion, not making a scene.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it.

`RunApps.bat 131` runs App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6), Step 6;
`RunApps.bat 131a` runs only App A. Run `RunApps.bat 131a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {quick sim=8}

App A's first form runs, with a device that can build acceleration structures and ask ray queries. Until there is a
picture (Step 12), its frame clears the whole target to the clay's lightest colour:

```
VkClearColorValue kClay{{0.95f, 0.91f, 0.85f, 1.f}};    // the clay where every ray gets out: bytes 242, 232, 217
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** `Setup` runs one step, `"device"`: Lesson 126's device, three extensions and three features, made
with `CreateDevice`. Each frame clears `all` of the target to `kClay`, leaves it in `FinalLayout()`, and submits once.

The device is the one Lesson 126's apps made ([Lesson 126](lesson:126#step-8), Step 8):

- a `DeviceFeatureSet` with `ComputeOperations()`, a queue family that can dispatch, since every shader here is a
  compute shader;
- the extensions `VK_KHR_acceleration_structure` for the structures, `VK_KHR_ray_query` for the queries, and
  `VK_KHR_deferred_host_operations`, which the first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

Drawing, on by default, stays asked for: Step 12's blit needs a queue that can draw
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). A GPU without one of them is not chosen. A device that cannot be made
comes back from `Setup` as an error, which the framework logs before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21). Lesson 126 measured the device without `rayQuery`: the layer reports the
shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::ClayCity`, final, in `Source/ClayCity.hpp` and `Source/ClayCity.cpp`, `main.cpp`
only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No run here
left a transition out, so they are checked only by reading.

**Write** `main.cpp`, `ClayCity.hpp` and `ClayCity.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · The city: one box, sixteen instances {think sim=9}

`Setup` gains a step `"city"`, which builds what the rays will meet. Two bottom levels, the ground and a box, and one
top level of sixteen [[instances]]: the fifteen buildings of the README's table, in its order, then the ground. Every
building is the same box, `Common::MakeCube(1)`, the cube of side 1 centred on the origin, scaled to the building's
width, height and depth and then [[moved]] so its foot stands on the ground. The tower, building 7, as its
transform takes the box:

```
const glm::mat4 one{1.f};
glm::mat4 place = glm::translate(one, {3.6f, 2.5f, -1.2f}) * glm::scale(one, {1.f, 5.f, 1.f});  // building 7, the tower
glm::vec4 corner = place * glm::vec4{0.5f, -0.5f, 0.5f, 1.f};  // (4.1, 0, -0.7): the cube's corner, on the ground
glm::vec4 roof = place * glm::vec4{0.f, 0.5f, 0.f, 1.f};       // (3.6, 5, -1.2): the middle of its roof, 5 high
const float* columns = glm::value_ptr(place);                  // columns[12], [13], [14]: 3.6, 2.5, -1.2, the move
```

A matrix product acts on a point from the right: the scale first, then the move to (x, height / 2, z). `glm::mat4`
keeps its 16 floats column by column, the move in the last column, and `AsInstanceDesc` takes them in that order:
`MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs them into the record's rows.

**The contract.** `"city"` builds one bottom level of `Common::MakePlane(1, 1)`, the ground, and one of
`Common::MakeCube(1)`, the box. It builds one top level of sixteen records: building k (k from 1) the box with its
transform and custom index k, then the ground scaled by 400 with custom index 0. It keeps the three structures as
members, logs `the city: 15 buildings of one box, a top level of N bytes`, and returns `InvalidArgument` for a mesh
`ValidateTriangles` finds a problem in or a record `MakeInstance` refuses, and a failed build as it was.

Each mesh is built as Lesson 126's App A built its plane and sphere ([Lesson 126](lesson:126#step-9), Step 9):

- its vertices and indices in two `HostBuffer`s with the usages build input, read only, and shader device address;
- a `TriangleMeshDesc` of their addresses, the counts and a stride of 32 bytes, `sizeof(Common::Vertex3D)`;
- `ValidateTriangles`;
- `DescribeTriangles`;
- `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10), which builds it and waits, so the buffers can be
  locals.

The custom index names the [[surface]]: `trace.comp` keeps it as the pixel's `id`, the [[filter]]'s first guide. The
ground is stored last, so its place in the top level, the [[instance]] [[id]], is 15, not its custom index 0.

@byhand
Q: Each matrix copied row by row into `AsInstanceDesc`?
A: The tower's move, 3.6, 2.5 and -1.2, then sits in floats 3, 7 and 11, and the record's move is 0. Every building is in one pile at the city's middle, and "The tower stands at (3.6, -1.2), 5 high" fails, 2 of 7 (run a24, pictured in Step 6). Lesson 114, Step 3 measured a transform copied as it lies.
Q: Building 1, at (-3.6, -3.6), 1.6 by 2.2 by 1.6, [[moved]] first and scaled after: where is its centre?
A: At (-5.76, 2.42, -5.76): the scale acts on the move too. The buildings are scattered, some off the ground, 2 of 7 (run a25).
Q: Each building [[moved]] to (x, 0, z), not lifted by half its height?
A: Its centre is on the ground: the tower runs from -2.5 to 2.5, half of it under the ground. The tower's pixel is open ground, 3 of 7 (run a26).
Q: Every building given custom index 1?
A: Two buildings side by side in the picture share their shade. Building 11's wall takes building 6's, (141, 133, 125), and "Where two buildings meet in the picture, neither takes the other's shade" fails, 6 of 7 (run a27).
Q: A stride of 12, the size of a position alone?
A: The build reads normals and texture coordinates as positions. No run here measured it; Lesson 115 did: the meshes are splinters ([Lesson 115](lesson:115), its run b12).

**Also required.** The ground stored last: stage 3's check that `trace.comp` reads the custom index means something
only when the place and the custom index differ (Step 11's By hand).

**Write** the step `"city"`, a private `BuildCity()`, the members `ground_`, `box_` and `city_`, and the table as
`kBuildings` in the unnamed namespace.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` gives a pointer to the first of a matrix's 16 floats, in the order glm keeps them.
`std::copy_n(from, n, to)` copies `n` elements from `from` onward to `to`, as a loop of `n` assignments would.
@end

@nudge
Read the product from the right. Which matrix acts on the box first, and which last?

@nudge
The custom index and the place in the top level are two numbers. Which one does each building's `k` go into?

@mine

@seen Still stage 3: the shader is Step 11's. The new step runs first at Step 11; its log line is then in `Output/RunApps/ClayCity.log`: `the city: 15 buildings of one box, a top level of 2840 bytes`.

## Step 10 · The pixels' buffer, and the picture {quick sim=10}

`Setup` gains a step `"buffers"`:

- the **pixels**, one record of 32 bytes for each pixel of the target, which `trace.comp` writes and `filter.comp`
  reads;
- the **picture**, an image the target's size that `filter.comp` writes and the frame blits onto the target.

At 480 by 320:

```
VkDeviceSize bytes = VkDeviceSize{480u} * 320u * 32u;   // 4915200: 153600 records of 32 bytes, one a pixel
```

**The contract.** `"buffers"` makes the pixels with `BufferBuilder`, the target's width times its height times 32
bytes, storage-buffer usage, `GpuMemory::MemoryUsage::DeviceLocal`, named `"pixels"`, and logs
`the pixels: W x H records of 32 bytes`. It makes the picture with `ImageBuilder`, the target's extent,
`R8G8B8A8_UNORM`, storage and transfer-source usage, named `"picture"`. A failure of either is returned.

The record is the README's `Pixel`. Its offsets follow GLSL's std430 rules, worked out here by arithmetic (the C++
needs only the 32):

| Member | Offset | Bytes | Why there |
|---|---|---|---|
| `vec3 normal` | 0 | 12 | a `vec3` is aligned to 16 but takes 12 |
| `float depth` | 12 | 4 | fits in the four after it |
| `float sum` | 16 | 4 | |
| `uint id` | 20 | 4 | |
| `vec2 unused` | 24 | 8 | fills the record to 32 |

Only shaders read and write the records, so they live in device-local memory. The buffer is made once and nothing
clears it: what frame f writes, frame f + 1 finds, and that makes the sum a running sum. With `--window` the
target is a swapchain image without storage usage ([Lesson 37](lesson:37#step-16), Step 16), so `filter.comp` writes a
picture of the app's own and a blit puts it on the target.

**Also required.** Frame 0 does not read what the buffer held (Step 11), so its first contents do not matter. Measured
with frame 0 adding to them instead, all five stages passed (run a09): this memory happened to hold zeros, which Vulkan
does not promise. Checked only by reading.

**Write** the step `"buffers"`, a private `MakeBuffers()`, the members `pixels_` and `picture_`, and `kPixelBytes`.

@mine

@seen Still stage 3. From Step 11 on, the log also says `the pixels: 480 x 320 records of 32 bytes`.

## Step 11 · trace.comp: what each pixel sees, and its guides {think sim=11}

`Source/Shaders/trace.comp`, new, in its first form: one invocation for each pixel finds what the pixel sees and
writes the guides and the running sum into its record. `RunApps` checks it from now on (stage 3) and runs the app.

**The maths, whole.** The camera is Lesson 126's pinhole ([Lesson 126](lesson:126#step-11), Step 11):

- `forward` from the eye to the point looked at, `right` and `up` across it;
- the pixel's centre from -1 to 1 on each [[axis]], and a ray through it.

The query is flagged `gl_RayFlagsOpaqueEXT` alone and walked to the end, so it keeps the nearest hit.

The face: a building is the cube of side 1, scaled and [[moved]], never turned. The query gives the ray in the
[[instance]]'s own space (`rayQueryGetIntersectionObjectRayOriginEXT` and
`rayQueryGetIntersectionObjectRayDirectionEXT` of the committed intersection). There the origin plus t times the
direction is the hit point, between -0.5 and 0.5 on each [[axis]]. The face it lies on is the [[axis]] on which it is
farthest from the centre, at 0.5; the normal is that [[axis]], with that coordinate's sign. Unturned, the box's [[axes]]
are the world's. The ground's normal is up.

The running sum: frame 0 starts from 0, every later frame adds what the record held, and the mean so far is the sum
over the frames run, `frame + 1`. Until Step 13 every frame's `open` is 1.

The tower's pixel, (370, 120), worked on the CPU (the hit point in the box's own space is the hit less the box's
centre, over its size, since the box is never turned):

```
glm::vec3 eye{5.5f, 6.5f, 8.5f}, lookAt{0.f, 0.8f, 0.f};                         // kEye, kLookAt
glm::vec3 forward = glm::normalize(lookAt - eye);                                // (-0.473, -0.491, -0.732)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));  // (0.840, 0, -0.543)
glm::vec3 up = glm::cross(right, forward);                                       // (-0.267, 0.871, -0.412)
glm::vec2 screen = (glm::vec2{370.f, 120.f} + 0.5f) / glm::vec2{480.f, 320.f} * 2.f - 1.f;  // (0.544, -0.247): pixel (370, 120)
glm::vec3 direction = glm::normalize(forward + screen.x * 1.5f * 0.5f * right - screen.y * 0.5f * up);  // (-0.151, -0.352, -0.924)
float t = (-0.7f - eye.z) / direction.z;                                         // 9.961: where the ray reaches z = -0.7
glm::vec3 hit = eye + t * direction;                                             // (3.998, 2.990, -0.700): the tower's south wall
glm::vec3 local = (hit - glm::vec3{3.6f, 2.5f, -1.2f}) / glm::vec3{1.f, 5.f, 1.f};  // (0.398, 0.098, 0.500): z is farthest out
glm::vec3 normal{0.f, 0.f, 1.f};                                                 // z's axis, with z's sign: the wall faces south
```

(1.5 is the aspect, 480 over 320, and 0.5 `kTanHalf`. The tower's south face is the plane z = -0.7. The trace assumes
this ray meets nothing before it; the check "The tower stands at (3.6, -1.2), 5 high" reads this pixel and finds the
tower's wall there in the [[reference]] app.)

@question 1 0
**The roof's edge.** Pixel (229, 202) meets building 10 at the point (-0.128, 0.500, 0.493) of the box's own space. The
normal's y?
@hint
Which of the three coordinates is farthest from 0?
@worked
0.500 against 0.493 and 0.128: the y [[axis]], with y's sign, (0, 1, 0). The pixel is on the roof, a hair from its south
wall: the pixel "A roof's edge keeps the roof's colour" reads.
@end

@question 57970 0
**The record.** Which record of the buffer does pixel (370, 120) write, at 480 wide?
@hint
Element y × width + x.
@worked
120 × 480 + 370 = 57970.
@end

@question 0.75 0
**The mean.** A pixel's ray got out on frames 0, 1 and 3, not on frame 2. Its mean after frame 3?
@hint
The sum after frame 3, over how many frames?
@worked
The sum is 1 + 1 + 0 + 1 = 3, over frame + 1 = 4 frames: 0.75.
@end

**Write** `trace.comp`: the README's first lines and constants, then `main`. Its edge cases:

- an invocation outside the picture returns;
- a pixel whose ray commits no triangle gets `id` `kSky` and nothing else, and returns, so nothing reads a hit that
  is not there;
- `id` is the committed custom index as a `uint` (the function returns an `int`);
- a tie between the largest coordinates goes to x, then y;
- on frame 0 the sum is `open` alone, whatever the record held;
- `open` is `1.0` for now.

@byhand
Q: The camera's ray flagged `gl_RayFlagsTerminateOnFirstHitEXT` as well?
A: The query keeps the first face the traversal meets, often one behind the nearest. The buildings come out hollow, their far walls and the ground inside them showing, 4 of 7 (run a16, pictured in Step 6).
Q: No `rayQueryProceedEXT` at all?
A: Stage 3 stops: "Every ray query is walked through the scene" (run a17).
Q: `#version 450`?
A: Stage 3 stops: the compiler does not know the type, "'rayQueryEXT' : undeclared identifier" (run a18).
Q: The [[surface]] told by `rayQueryGetIntersectionInstanceIdEXT`, its place in the top level?
A: Stage 3 stops: "The [[surface]] is told by the custom index" looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` (run a28). Had it run, the ground, place 15, would be told from a building by 15, not 0, and take a building's normal: by reasoning, since nothing was drawn.
Q: Every normal up, the ground's?
A: A wall's rays then leave along the wall, half of them into the building: building 1's wall at 0.49, 3 of 7 (run a20).
Q: No running sum: each frame writes its own `open`, and the [[filter]] still divides by `frame + 1`?
A: Every pixel a sixteenth as bright: open ground (50, 43, 40), 1 of 7 (run a06).

@nudge
The local point of the tower's pixel has one coordinate at exactly 0.5. Why must one of them be?

@nudge
Which line of `main` reads the record before writing it, and on which frame must it not?

@mine

@seen Stage 3 passes, and from here on the app runs. Nothing dispatches the shader yet: the capture is Step 8's one colour, the clay's lightest, and only the grain check passes by it: a picture of one colour has no grain. Open ground fails too, (242, 232, 217) where the check wants (229, 219, 205): the faint light on the faces, which the picture has not got yet, is part of the colour it expects.

## Step 12 · The set, two pipelines, and the picture {think sim=12}

`Source/Shaders/filter.comp`, new, in its first form, and in `ClayCity` the set, two compute pipelines and a frame
that runs them: `trace.comp`, a barrier, `filter.comp` into the picture, the picture blitted onto the target. For now
`filter.comp` draws each pixel's own mean as clay, with no [[filter]] yet; with Step 11's stand-in every mean is 1. Open
ground, as `filter.comp` colours it:

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({480u, 320u, 1u}, {8u, 8u, 1u});  // 60 x 40 x 1
glm::vec3 kShade{0.16f, 0.13f, 0.12f}, kClay{0.95f, 0.91f, 0.85f}, kSun{0.48f, 0.80f, 0.36f};  // the README's
float face = 0.72f + 0.28f * std::max(glm::dot(glm::vec3{0.f, 1.f, 0.f}, kSun), 0.f);  // 0.944: the ground faces up
glm::vec3 open = glm::mix(kShade, kClay, 1.f) * face;                                   // bytes 229, 219, 205: open ground
```

`DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the groups up. `glm::mix(a, b, m)` is a + (b - a) m: the
dark clay at a mean of 0, the light one at 1. The face light, 0.72 plus 0.28 times how squarely the normal faces
`kSun`, makes roofs and walls differ in an even sky.

**The contract.** `"sets"` makes one set layout and one set of it. `"pipelines"` makes the compute pipelines of
`trace.comp` and `filter.comp` with that [[layout]] and 12 bytes of push constants, `width`, `height` and `frame`.
That step works over the groups `DispatchFor` gives for 8 by 8, checked by `ValidateDispatch`, and logs
`the picture: W x H, X x Y groups of 8 x 8`. Each frame records the four above in one command buffer, with the layouts
the README's "Frame f" gives, and submits once. `filter.comp` draws `kSky`'s pixels as the sky,
`mix(kZenith, kHaze, y / height)`, and every other one as `mix(kShade, kClay, sum / (frame + 1)) * face`.

| Binding | What | Type | Read by |
|---|---|---|---|
| 0 | the top level | acceleration structure | `trace.comp` |
| 1 | the pixels, the whole buffer | storage buffer | both |
| 2 | the picture, in `GENERAL` | storage image | `filter.comp` |

All three are for the compute stage. A shader that does not declare a binding ignores it. `trace.comp` has no image to
ask its size of, so the app pushes it; `frame` is the frame's index, which Step 13's rotation needs and the mean
divides by. Both pipelines get the same range, so the one struct is pushed to each. `filter.comp` reads what
`trace.comp` has just written in the same command buffer, hence the barrier ([Lesson 26](lesson:26#step-25), Step 25);
the frame before is over, since the framework waited for its fence. The device's limits for `ValidateDispatch` come
from `QueryComputeLimits` of the device's `PhysicalHandle()` ([Lesson 55](lesson:55#step-10), Step 10); a problem it
lists is returned as `NotSupported`.

@byhand
Q: Building 1's east wall, normal (1, 0, 0), with every ray open: its bytes?
A: The face is 0.72 + 0.28 × 0.48 = 0.8544, and `kClay` times it is (207, 198, 185). A west wall faces away from `kSun`: 0.72, its darkest.
Q: A picture 481 wide?
A: 61 groups across: `DispatchFor` rounds up, and the invocations past the edge return.
Q: `filter.comp` not dividing by `frame + 1`?
A: By frame 15 every mean is up to sixteen, every pixel white, 1 of 7 (run a07).
Q: No barrier between the two dispatches?
A: Stage 4 stops. The layer, 1.4.357, reports "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0x1a000000001a[pixels], which was previously written by another vkCmdDispatch command." 10 times, its limit for one message, and the framework counts 10 errors (run a19).

**Also required.** The picture from `UNDEFINED` each frame: its old contents need not be kept, and a storage image is
written in `GENERAL`. No run here left a transition out: checked only by reading.

**Write** `filter.comp`, the steps `"sets"` and `"pipelines"` with `MakeSets()` and `MakePipelines()`, the struct
`Push`, their members, and the frame's dispatches and blit in place of the clear.

@details Need a reminder? A lambda that uses the function's locals
`auto run = [&](const Pipelines::Pipeline& p) { ... };` is a small function written inside another; `[&]` lets its
body use the enclosing function's locals, by [[reference]]. Calling `run(*trace_)` then `run(*filter_)` records the same
commands for two pipelines.
@end

@nudge
`trace.comp` declares bindings 0 and 1, `filter.comp` 1 and 2. How many set layouts does that need?

@nudge
Which command must the barrier sit between, and what does each side of it do to the buffer?

@mine

@seen The city stands in an even light with no shade at all: every ray counts as open, each face a little brighter or darker by the faint light. Five checks pass by it, the open ground, the roof's edge, the two buildings, the grain and the tower: none of them needs a shadow to pass. The two that read occlusion fail: the ground beside building 10 is 0.85 and building 1's wall 0.77, both open.

## Step 13 · One occlusion ray a pixel, a frame {think sim=13}

`trace.comp` again: the stand-in `open` becomes the answer of one occlusion ray. This is the step that traces the
occlusion.

**The maths, whole.** From the hit point, one short ray in a direction drawn from the hemisphere about the normal. It
is open if it meets nothing within 1, and its 0 or 1 goes into the running sum (Step 11).

The hemisphere about the normal: Lesson 126's basis ([Lesson 126](lesson:126#step-13), Step 13), two more directions
at right angles to the normal and to each other, `tangent` and `other`. So a direction (a, b, c) about +z becomes
a `tangent` + b `other` + c `normal`. A building's walls face four ways and its roof up: the basis stands each pixel's
hemisphere on its own face.

One cosine-weighted direction: a point u = (u.x, u.y) of the unit square gives r, the square root of u.x, and the
angle phi, a whole turn times u.y. The height is the square root of 1 - u.x. More directions lie near the normal, as
light from an even sky counts (Lesson 126, Step 13). With one ray there is no stratification to do: the point is the
hash.

A point per pixel, per frame: two numbers from the lowbias32 hash of sums of the pixel's x and y and the frame, each
times 1 / 2^32. Neighbouring pixels ask other directions, so the error is grain, not one hard shadow (Step 4); each
frame asks other directions again, so the sum over sixteen frames is sixteen different rays.

The ray: from the hit point, least distance 0.001, greatest 1, flagged `gl_RayFlagsOpaqueEXT` and
`gl_RayFlagsTerminateOnFirstHitEXT`. Anything within the radius blocks it, so the first hit ends the walk. Open,
1, if it commits nothing; else 0.

The tower's pixel on frame 0, worked on the CPU (`Hash` is the README's lowbias32, the same three xor-shifts and two
multiplies on a `uint32_t`):

```
glm::vec3 normal{0.f, 0.f, 1.f};                                             // the tower's south wall, Step 11's pixel
float s = normal.z >= 0.f ? 1.f : -1.f;                                      // 1
float a = -1.f / (s + normal.z);                                             // -0.5
float b = normal.x * normal.y * a;                                           // 0
glm::vec3 tangent{1.f + s * normal.x * normal.x * a, s * b, -s * normal.x};  // (1, 0, 0): east
glm::vec3 other{b, s + normal.y * normal.y * a, -normal.y};                  // (0, 1, 0): up
uint32_t x = 370u, y = 120u, f = 0u;                                         // the pixel, frame 0
glm::vec2 u = glm::vec2(Hash(x * 1973u + y * 9277u + f * 26699u), Hash(x * 26699u + y * 3181u + f * 1973u)) * 2.3283064365386963e-10f;  // (0.492, 0.906)
float r = std::sqrt(u.x);                                                    // 0.701
float phi = 6.2831853f * u.y;                                                // 5.690: 326 degrees round
glm::vec3 d = r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * normal;  // (0.581, -0.392, 0.713)
```

`d` is of length 1 and leans out of the wall, south, as every direction of this hemisphere does; it also leans east
and down.

@question -1 0
**The ground's basis.** For the ground's normal, (0, 1, 0), what is the z of `other`?
@hint
s is 1 (z is 0, at least 0), and a is -1 / (1 + 0).
@worked
`other` = (b, s + 1 × 1 × a, -normal.y) = (0, 1 - 1, -1) = (0, 0, -1); `tangent` is (1, 0, 0). Both lie flat on the
ground, at right angles.
@end

@question 0.866 0.001
**One point about up.** u = (0.25, 0.5) on the ground. The direction's y?
@hint
r, phi, and the height, in turn.
@worked
r = 0.5, phi = π, height the square root of 0.75: d = 0.5 cos π (1, 0, 0) + 0 + 0.866 (0, 1, 0) = (-0.5, 0.866, 0).
@end

@question 0.75 0
**The cosine's share.** What share of the cosine-weighted directions lies higher than 0.5 above the [[surface]]?
@hint
The height is the square root of 1 - u.x, and u.x is spread evenly from 0 to 1.
@worked
Higher than 0.5 when 1 - u.x > 0.25, that is u.x < 0.75: three quarters. Directions spread evenly over the hemisphere
would give a half (the height then spread evenly from 0 to 1): fewer near the normal, more along the street.
@end

@question 0.324 0.001
**The next frame.** The tower's pixel on frame 1: u.x?
@hint
Only f changes, from 0 to 1.
@worked
The first sum is 370 × 1973 + 120 × 9277 + 26699 = 1869949; its hash times 1 / 2^32 is 0.324. Another direction, as
each frame must give.
@end

**Write** in `trace.comp`:

- `kTmin`, `kRadius` and `Hash` as the README gives them;
- the hit point, `kEye` plus `t` times the camera's direction;
- the basis;
- `u`, `r`, `phi` and `d`;
- a second `rayQueryEXT` from the hit point, both flags, `0xFF`, `kTmin`, `d` and `kRadius`, walked to the end;
- `open` from whether it committed nothing.

Its edge cases:

- a normal with z exactly 0 takes s = 1;
- the sums are in `uint`, which wraps, as a hash wants;
- the ray starts from this pixel's hit point, not from the eye;
- the occlusion query is a query of its own, not the camera's used again.

@byhand
Q: The occlusion ray's least distance 0, not 0.001?
A: A ray can count the [[surface]] it starts on: the open ground turns speckled and dark, (142, 133, 124), 1 of 7 (run a01).
Q: Its greatest distance 100, not 1?
A: Open ground far from every building darkens, (217, 208, 194), 1 of 7 (run a02): occlusion is of what is near.
Q: The ray started from the eye?
A: Nothing is near the eye: every ray is open and the picture has no shade at all, 5 of 7 (run a05).
Q: The same u at every pixel and every frame?
A: Hard shadows: the ground beside building 10 at 0.13 and building 1's wall at 0.77, 5 of 7 (run a03).
Q: The frame left out of the hash?
A: Sixteen frames add one ray sixteen times: the grain check reads 0.0737, above the 0.05 it allows, 5 of 7 (run a04).
Q: The direction uniform over the hemisphere?
A: Building 1's east wall, facing a taller building across a street, comes out at 0.66 instead of 0.56. The ground at the foot of building 10 comes out at 0.40, below the 0.43 its check needs: 5 of 7 (run a21). The [[reference]]'s values are in `renders/refvalues.out`.
Q: The direction about +z, not turned by the basis?
A: The roof's edge comes out (127, 119, 111), and the ground beside building 10 at 0.66: 5 of 7 (run a22).
Q: r = u.x, not its square root?
A: The rays lean to the normal: the ground beside building 10 at 0.58 instead of 0.47, 6 of 7 (run a23).
Q: Another hash, or other multipliers?
A: Both pass all five stages (runs a29, a30): the checks do not read one hash's grain.
Q: The occlusion ray without `gl_RayFlagsTerminateOnFirstHitEXT`?
A: All five stages pass (run a31): the same answer after a longer walk. Checked only by reading.

@nudge
The basis turns a direction about +z. Which of `tangent`, `other` and `normal` takes the place of +z?

@nudge
Where does the occlusion ray start, and which variable already holds that point's distance along the camera's ray?

@mine

@seen The city stands in its own shade, the streets darkening towards every wall: one ray a pixel a frame, sixteen frames, and no [[filter]], so the shade is grainy. Six of seven pass; the grain check fails, 0.0875, above the 0.05 it allows.

## Step 14 · The edge-aware filter {think sim=14}

`filter.comp` again, and the app's two options: each pixel's mean becomes a weighted average of its neighbours' means
within a radius. This is the lesson's [[filter]], on a running sum instead of one ray.

**The maths, whole.** A weighted average keeps two sums side by side, the weights times the values and the weights
alone, and divides at the end. So the weights need not add up to 1, and a neighbour that does not count adds nothing
to either. A neighbour outside the picture is skipped: a pixel near the border averages fewer. The pixel itself is one
of the neighbours, at distance 0, weight 1.

A neighbour (dx, dy) away weighs `exp(-(dx² + dy²) / (2 sigma²))`, with `sigma` half the radius and at least 0.5: the
window reaches two widths out (the `filter` figure, Step 2). Then the guides:

- The sky has no estimate, and weighs 0 always.
- With the edge flag, another [[id]], another building or the ground, weighs 0, so a roof beside another
  building's wall in the picture does not take its shade.
- With the edge flag, a neighbour whose normal's dot product with the pixel's is below 0.9 is another face, and weighs
  0. A roof and a wall of one building share an [[id]], and only the normal tells them apart (Step 4).

Sum, then divide: the neighbours' sums are averaged and the result divided by `frame + 1`, which is the same as
averaging their means, with one division a pixel.

@figure guides

At the default radius, 3:

```
int radius = 3;                                                            // the default
float sigma = std::max(radius * 0.5f, 0.5f);                               // 1.5
float w1 = std::exp(-(1.f * 1.f + 0.f * 0.f) / (2.f * sigma * sigma));     // 0.801: a neighbour 1 across
float w3 = std::exp(-(3.f * 3.f + 0.f * 0.f) / (2.f * sigma * sigma));     // 0.135: 3 across, the window's edge
float wCorner = std::exp(-(3.f * 3.f + 3.f * 3.f) / (2.f * sigma * sigma));  // 0.018: the window's corner
float faces = glm::dot(glm::vec3{0.f, 1.f, 0.f}, glm::vec3{0.f, 0.f, 1.f});  // 0: a roof and a wall, below 0.9
```

@question 4 0
**The widest.** `sigma` at radius 8?
@hint
Half the radius, at least 0.5.
@worked
8 × 0.5 = 4. At radius 1 it is 0.5, and at radius 0 the floor 0.5 keeps the division from 0.
@end

@question 0.329 0.001
**A neighbour off the [[axis]].** At radius 3, the weight of the neighbour 2 across and 1 down?
@hint
dx² + dy², over 2 sigma².
@worked
exp(-(4 + 1) / 4.5) = exp(-1.111) = 0.329.
@end

@question 0.970 0.001
**Three in a row.** Suppose only three pixels count, in a row, at radius 1 and frame 15. This pixel's sum is 16; its
left neighbour's 12, on the same face; its right neighbour's 4, on another building. The edge-aware mean?
@hint
The weight 1 across at radius 1 is exp(-1 / 0.5). Which neighbour weighs 0?
@worked
1 across weighs 0.135; the right neighbour is another [[id]], 0. (16 × 1 + 12 × 0.135) / (1 + 0.135) = 15.52, over 16
frames: 0.970.
@end

@question 0.893 0.001
**The same, plain.** The same three pixels with the edge flag off?
@hint
Now both neighbours weigh 0.135.
@worked
(16 + 12 × 0.135 + 4 × 0.135) / (1 + 2 × 0.135) = 14.30, over 16: 0.893. The other building's shade has crept in.
@end

**Write** in `filter.comp`: two more push constants after `frame`, an `int` `radius` and a `uint` `edges`, and `kFace`,
0.9; the loop over the window in place of the pixel's own mean. Its edge cases:

- a neighbour outside the picture is skipped, on either side;
- the sky weighs 0 with the flag on or off;
- the dot product's limit is below 0.9, not at or below;
- the second sum is kept from 0 by at least 1e-6;
- the pixel itself is not skipped.

**And in C++.** `Push` gains `radius`, an `int32_t`, and `edges`, a `uint32_t`: 20 bytes. The app's two options are
declared with `AddOption` in the constructor ([Lesson 37](lesson:37#step-17), Step 17), which writes the value given
into a member before `Setup`. `--radius` goes into `radius_`, 3 by default, and `--plain`, a flag, present or not,
into `plain_`. A first step of `Setup`, `"options"`, returns `InvalidArgument` for a radius below 0 or above 8. Each
frame pushes `radius_`, and `edges` 0 with `--plain`, else 1.

@byhand
Q: No [[filter]], the radius 0?
A: The grain of sixteen rays: a spread of 0.0875 where "Sixteen frames' rays, filtered: the grain is gone" allows 0.05, 6 of 7 (run a10, pictured in Step 6).
Q: The plain Gaussian, both guides off?
A: The walls' shade on the roof's edge, (182, 173, 161), and building 6's on building 11's wall, (149, 142, 132): 5 of 7 (run a11, pictured).
Q: The [[id]] alone as the guide?
A: The edge of building 10's roof takes its wall's shade, (182, 173, 161) instead of (227, 218, 203), and "A roof's edge keeps the roof's colour" fails, 6 of 7 (run a12).
Q: The normal alone as the guide?
A: Building 11's south wall takes building 6's shade above it in the picture, (141, 133, 125) instead of (199, 190, 178). The check "Where two buildings meet in the picture, neither takes the other's shade" fails, 6 of 7 (run a13).
Q: A sky neighbour not left out?
A: All five stages pass (run a14): with the edge flag its [[id]], `kSky`, already leaves it out. It matters for `--plain`, which no check runs: checked only by reading.
Q: `sigma` the radius itself?
A: All five stages pass (run a15): no check reads the width. Half the radius is what Step 3's measured [[filter]] used (the `filter` figure, Step 2).
Q: `--radius 9`?
A: `Setup` fails at `"options"` with `InvalidArgument`, and the run ends with code 1 before any frame. No run here gave it: checked only by reading.

**Also required.** The first sum over the second, kept from 0: the pixel itself always weighs 1, so the guard never
acts here; checked only by reading. The checks run with the defaults, radius 3 and the edge flag 1.

@nudge
The pixel itself is in the window. At what distance, and with what weight?

@nudge
A neighbour on the same building, round the corner on its wall: which guide sends its weight to 0?

@mine

@seen All five stages pass, 7 of 7. The grain is gone, and each roof stays clean to its edge while the wall below it is shaded.

## Step 15 · App B: the app, and the floor's colour {quick sim=15}

App B's first form is App A's three files as they stood after Step 8, the class renamed `Courtyard`. It clears to the
floor's stone colour until there is a picture (Step 19):

```
VkClearColorValue kStoneColour{{0.80f, 0.76f, 0.70f, 1.f}};   // the floor's stone: red 0.80, green 0.76, blue 0.70
```

**The contract.** `Setup` runs App A's `"device"`. Each frame clears the whole target to `kStoneColour`, leaves it in
`FinalLayout()`, and submits once.

App B builds structures and asks ray queries from compute shaders too, so it needs the same device. Its normal map
needs nothing more: a sampled image and a sampler are core Vulkan.

**Also required.** The class `Apps::Courtyard`, final, in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`, `main.cpp`
only running it.

**Write** `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Source/Shaders/ao.comp`, which Step 18 writes.

## Step 16 · A floor and four balls {quick sim=16}

`Setup` gains a step `"scene"`: Step 9's two lambdas with other meshes, `Common::MakePlane(1, 1)` and
`Common::MakeSphere(1, 64, 32)`, a sphere of radius 1 fine enough that its triangles do not show in the occlusion. A
ball rests on the floor with its centre at height r: the sphere scaled by r, then [[moved]] to (x, r, z). The big ball:

```
const glm::mat4 one{1.f};
glm::mat4 place = glm::translate(one, {-1.7f, 0.75f, -0.6f}) * glm::scale(one, glm::vec3{0.75f});  // the big ball, r 0.75
glm::vec4 bottom = place * glm::vec4{0.f, -1.f, 0.f, 1.f};   // (-1.7, 0, -0.6): it rests on the floor
glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};       // (-1.7, 1.5, -0.6)
```

**The contract.** `"scene"` builds the floor's bottom level and the ball's, and one top level of five records. First
the floor, scaled by 200, custom index 0; then the README's four balls, in its order, custom index 1. It keeps the
three structures, logs `the scene: 4 balls on a floor, a top level of N bytes`, and fails as Step 9 does.

The custom index is the floor's 0 or a ball's 1: `ao.comp` maps the floor's normal and takes a ball's from its centre.
The floor, 200 across, reaches past the picture's every edge, so `ao.comp` has no sky to draw. Here the floor is stored
first, so its place in the top level is 0 too. Reading the place would, by reasoning, draw the same picture, and stage
3 is what stops it (run b28 stops there).

**Write** the step `"scene"`, a private `BuildScene()`, the members `floor_`, `ball_` and `scene_`, and the table as
`kBalls`.

@mine

@seen Still stage 3. The new step runs first at Step 18; its log line is then `the scene: 4 balls on a floor, a top level of 880 bytes`.

## Step 17 · The normal map {think sim=17}

`Setup` gains a step `"normal map"`: a 64 by 64 image whose texels are the normals of one cobble, and a sampler that
tiles it over the floor. The normals are worked out on the CPU from the README's formula and stored as colours. A
direction has three numbers from -1 to 1, a texel three channels from 0 to 255, which a shader reads as 0 to 1. So each
number n is stored as (n + 1) / 2 and read back as the colour times 2 less 1 ([Lesson 33](lesson:33#step-1), Step 1).
Inside a circle of radius 0.42 of the map's square the cobble is a dome, its normal leaning out from the middle by up
to 0.75 at the rim. Outside, it is the mortar, straight out, (0, 0, 1). One texel on the dome:

```
float dx = (40.f + 0.5f) / 64.f - 0.5f, dy = (32.f + 0.5f) / 64.f - 0.5f;   // 0.133, 0.008: texel (40, 32)
float r = std::sqrt(dx * dx + dy * dy);                                     // 0.133: under 0.42, on the dome
float lean = 0.75f * r / 0.42f;                                             // 0.237
glm::vec3 n{dx / r * lean, dy / r * lean, std::sqrt(1.f - lean * lean)};    // (0.237, 0.014, 0.971): leans towards +x
long red = std::lround((n.x + 1.f) / 2.f * 255.f);                          // 158
long green = std::lround((n.y + 1.f) / 2.f * 255.f);                        // 129
long blue = std::lround((n.z + 1.f) / 2.f * 255.f);                         // 251
uint32_t texel = uint32_t(red) | uint32_t(green) << 8 | uint32_t(blue) << 16 | 255u << 24;  // 0xFFFB819E: red the lowest byte
```

x of the map is the way u grows, y the way v grows, down the rows, as Lesson 33's map. Red is the lowest byte, as the
bytes of `R8G8B8A8` lie in memory.

**The contract.** `"normal map"` makes the image, 64 by 64, `R8G8B8A8_UNORM`, sampled and transfer-destination usage,
fills it from a staging `HostBuffer` of the 4096 texels, row after row, in one `ImmediateSubmit`, leaves it in
`SHADER_READ_ONLY_OPTIMAL`, and logs `the normal map: 64 x 64 texels, one cobble`. It makes a sampler, linear and
repeating on every [[axis]]. A failure of the image, the staging buffer or the copy is returned.

`ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) records:

- the image's move to `TRANSFER_DST_OPTIMAL`;
- one `vkCmdCopyBufferToImage` of one region, `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) of
  level 0, layer 0, one layer, offset 0;
- the move to `SHADER_READ_ONLY_OPTIMAL`, where a shader may sample it.

It waits, so the staging buffer may go when it returns. Lesson 121's App A uploaded its leaf the same way. Linear
filtering keeps the dome smooth between texels; repeat makes u and v beyond 1 tile the cobble over the whole floor (a
sampler, [Lesson 26](lesson:26#step-24), Step 24).

@byhand
Q: Texel (0, 0)?
A: Its corner is 0.696 from the middle, beyond 0.42: the mortar, (0, 0, 1), stored as bytes 128, 128, 255.
Q: Texel (16, 32), on the dome's other side: its red byte?
A: 72: the normal leans towards -x, so its x is below 0 and its byte below 128.
Q: The map made `VK_FORMAT_R8G8B8A8_SRGB`?
A: The shader receives the numbers converted as colours, every normal bent: "A cobble is lit on the lamp's side" reads 0.48, below the 0.63 it needs, 1 of 8 (run b14).
Q: The image left in `TRANSFER_DST_OPTIMAL` after the copy?
A: At the submit the layer reports that the map is not in `SHADER_READ_ONLY_OPTIMAL`, the layout the set names, and stage 4 stops (run b16).

**Also required.** The sampler repeating: the floor's (u, v) is its (x, z) over 0.5, far beyond 1. No run here
clamped it: checked only by reading.

**Write** the step `"normal map"`, a private `MakeNormalMap()`, the members `cobbles_` and `sampler_`, and `kMapSide`
and `CobbleTexel` in the unnamed namespace.

@details Need a reminder? std::lround, and shifts
`std::lround(x)` rounds to the nearest whole number, a half away from zero, and returns a `long`. `v << 8` [[moves]]
`v`'s bits up by 8 places, one byte; `|` keeps every bit set in either side, so four bytes shifted to 0, 8, 16 and 24
make one `uint32_t`.
@end

@nudge
What does the texel hold for a number of -1, of 0, and of 1?

@nudge
Between the copy and the first frame, which layout must the image reach, and in which submission?

@mine

@seen Still stage 3. From Step 18 on, the log also says `the normal map: 64 x 64 texels, one cobble`.

## Step 18 · ao.comp: sixteen rays about the mapped normal, and the bent sum {think sim=18}

`Source/Shaders/ao.comp`, new and whole: one invocation for each pixel finds what it sees, the normal the rays stand
on, its sixteen occlusion rays, and the sum of the directions that get out. `RunApps` checks it from now on (stage 3).

**The maths, whole.** The camera is App A's, with the README's other eye and angle; the floor fills the [[view]], so
every pixel hits.

The floor's normal, from the map: the floor's (u, v) is its (x, z) over 0.5, one cobble every 0.5. `textureLod` at
level 0, the map's one level, reads its colour; times 2 less 1 is the normal in tangent space
([Lesson 33](lesson:33#step-1), Step 1). Its x goes along T, the way u grows, (1, 0, 0); its y along B, the way v
grows, (0, 0, 1); its z along N, (0, 1, 0) ([Lesson 33](lesson:33#step-4), Step 4). On this floor `cross(N, T)` is
(0, 0, -1), the other way from v: B is not that cross product ([Lesson 33](lesson:33#step-6), Step 6). The sum is made
of length 1. A ball's normal is the hit less its centre, the fourth column of the instance's object-to-world matrix,
made of length 1.

Two normals: the floor's own, up, and the mapped one, leaning on a cobble's side. The rays stand on the mapped one, so a
cobble's side is shaded by the sky it faces. But a direction that leaves below the floor's own normal would go into the
floor, and is blocked without being traced.

Sixteen rays, Lesson 126's ([Lesson 126](lesson:126#step-13), Step 13). Ray i's point is ((i + 0.5) / 16, the radical
inverse of i), turned by a rotation from a hash of the pixel's x and y, then Step 13's direction about the normal.
Each takes tmin, both flags, and here the README's radius 0.8.

The bent sum: a ray that gets out adds its direction `d` to a sum and 1 to the count. Where something hides part of
the sky, its directions are missing from the sum, and the sum leans away. The record keeps the sum as it is:
`tiles.comp` adds many of them before it makes the result of length 1.

@figure bent

Step 17's texel read back and turned, and the first four of the sixteen rays about up with the rotation 0 (`Radical`
is Lesson 126's radical inverse, the README's, on a `uint32_t`):

```
glm::vec3 tn = glm::vec3{158.f, 129.f, 251.f} / 255.f * 2.f - 1.f;          // (0.239, 0.012, 0.969): Step 17's texel read back
glm::vec3 normal = glm::normalize(tn.x * glm::vec3{1.f, 0.f, 0.f} + tn.y * glm::vec3{0.f, 0.f, 1.f} + tn.z * glm::vec3{0.f, 1.f, 0.f});  // (0.240, 0.971, 0.012)
glm::vec3 up{0.f, 1.f, 0.f}, tangent{1.f, 0.f, 0.f}, other{0.f, 0.f, -1.f};  // the basis about up (Step 13's By hand)
auto ray = [&](uint32_t i) {                                                 // ray i of 16 about up, rotation 0
    glm::vec2 u{(i + 0.5f) / 16.f, Radical(i)};
    float r = std::sqrt(u.x), phi = 6.2831853f * u.y;
    return r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * up;
};
glm::vec3 d0 = ray(0u), d1 = ray(1u), d2 = ray(2u), d3 = ray(3u);           // the first four of the sixteen
glm::vec3 bent = d0 + d2 + d3;                                               // (0.177, 2.787, 0.072): d1, to the left, blocked
glm::vec3 lean = glm::normalize(bent);                                       // (0.063, 0.998, 0.026): leans right, away
```

The four are (0.177, 0.984, 0), (-0.306, 0.952, 0), (0, 0.919, -0.395) and (0, 0.884, 0.468): d1 leans left, towards
-x. With something on the left hiding it, the sum of the three that got out leans right.

@question 0.239 0.001
**Read back.** The red byte 158, as `ao.comp` decodes it?
@hint
The colour is the byte over 255.
@worked
158 / 255 × 2 - 1 = 0.239: the x the texel stored, 0.237, to within its 8-bit rounding.
@end

@question 0.971 0.001
**Turned.** That texel's normal in the world, made of length 1: its y?
@hint
Which of T, B and N is (0, 1, 0), and which of the map's numbers goes along it?
@worked
z goes along N, up: (0.239, 0.969, 0.012) before it is made of length 1, of length 0.998; after, (0.240, 0.971, 0.012).
@end

@question 0.25 0
**Ray 2.** Its point's second number, the radical inverse of 2?
@hint
2 is 10 in binary. Mirror the bits about the point.
@worked
0.01 in binary, a quarter. Ray 2's point is (0.156, 0.25): a quarter turn round the normal.
@end

@question -0.110 0.001
**The other side.** Of the four rays, d0, to the right, is blocked instead of d1. The x of the bent normal from the
other three?
@hint
Add d1, d2 and d3, then make the sum of length 1.
@worked
(-0.306, 2.755, 0.072), made of length 1: (-0.110, 0.994, 0.026). It leans left, away from what blocks the right.
@end

**Write** `ao.comp`: the README's first lines and constants, `Hash`, and `Radical` as Lesson 126's, then `main`. Its
edge cases:

- the custom index is compared as an `int`;
- `textureLod` at level 0, said outright;
- B is (0, 0, 1), not `cross(N, T)`;
- the turned normal is made of length 1;
- a direction is tested against the floor's own normal, not the mapped one, since every `d` is above the mapped one by
  construction;
- the rotation is from the pixel's x and y alone;
- the record keeps the sum, not its direction.

@byhand
Q: Each open ray adds the normal, not its own direction?
A: The tiles' bent normals no longer lean away from the balls: blue 91 in front of the big ball, red 103 beside the small one, 6 of 8 (run b01). Adding every traced direction, open or blocked, does the same (run b02).
Q: A direction below the floor's own normal traced like any other?
A: A ray going down finds nothing past tmin and counts as open: the open tile's dot comes out (127, 255, 130), 2 of 8 (run b03).
Q: The occlusion rays' tmin 0?
A: The floor finds itself: the floor beside the big ball at 0.15, 0 of 8 (run b04).
Q: The rays 100 long, not 0.8?
A: Rays meet balls far off: the big ball's underside at 0.08, both leans off, 5 of 8 (run b05); the picture looks much the same.
Q: A ball's normal taken as the floor's, up?
A: The big ball's underside comes out open, 0.38, above the 0.21 its check allows, 7 of 8 (run b06).
Q: The map read as it is stored, not times 2 less 1?
A: Every normal leans towards (1, 1, 1): the open tile's dot (154, 214, 155), 1 of 8 (run b11).
Q: B taken as `cross(N, T)`?
A: The cobbles' front and back swap: "A cobble is dark on the far side from the lamp" reads 0.54, above the 0.42 it allows, 4 of 8 (run b12). With x along B and y along T, the left and the front swap: 0.44 and 0.69, 5 of 8 (run b13).
Q: The turned normal not made of length 1?
A: All five stages pass (run b15): checked only by reading. Why, by reasoning: each texel is of length 1 to within its rounding (the trace's 0.998), and the turn keeps a length. Only where filtering blends two unlike texels, at a cobble's rim, is the normal much shorter ([Lesson 33](lesson:33#step-10), Step 10).
Q: The map read with `texture()`?
A: All five stages pass (run b10). In a compute shader the compiler makes `texture()` a read at level 0: compiled with glslangValidator 16.4.0, both give `OpImageSampleExplicitLod` at `Lod %float_0`, and the two modules are identical (`renders/texture.out`). Checked only by reading.
Q: The same sixteen directions at every pixel?
A: All five stages pass (run b07): each tile averages 1,024 pixels, and no check here reads the grain. App A's checks catch the same mistake (run a03): here it is checked only by reading.

@nudge
Which of the two normals do the rays stand on, and which one decides that a ray goes into the floor?

@nudge
Where in the loop does a blocked ray end, and what does an open one add, to what?

@mine

@seen Stage 3 passes, and the app runs, but nothing dispatches the shader yet: the capture is Step 15's one colour, and all eight checks of the picture fail.

## Step 19 · The set, two pipelines, and the picture {think sim=19}

`Source/Shaders/picture.comp`, new, in its first form, and in `Courtyard` the pixels' buffer, the picture, the set,
the pipelines of `ao.comp` and `picture.comp`, and a frame that runs them, as App A's frame (Step 12). The picture:
each pixel's colour lit by the even sky, by its openness, and by a low lamp on the left, by its mapped normal. Open
floor with its normal up:

```
glm::vec3 lamp = glm::normalize(glm::vec3{-0.55f, 0.65f, 0.52f});          // (-0.551, 0.651, 0.521)
float light = 0.55f * (16.f / 16.f) + 0.45f * std::max(glm::dot(glm::vec3{0.f, 1.f, 0.f}, lamp), 0.f);  // 0.843: open floor, normal up
glm::vec3 colour = glm::vec3{0.80f, 0.76f, 0.70f} * light;                  // (0.675, 0.641, 0.590)
```

0.55 of the light is the sky's, times the openness, the count over 16; 0.45 is a lamp low on the left and in front,
times how squarely the mapped normal faces it. On the floor the lamp shows the cobbles, lit on their left and front,
dark behind; the sky shows the shade of the balls.

**The contract.** `"buffers"` makes the pixels, 32 bytes a pixel (two `vec4`s), storage, `DeviceLocal`, and the
picture as App A's. `"sets"` makes one [[layout]] and one set. `"pipelines"` makes the two pipelines with 8 bytes of
push constants, `width` and `height`, validated and logged as in Step 12. Each frame is App A's, `ao.comp` and
`picture.comp` in place of its two passes. `picture.comp` stores `albedo * (0.55 * count / 16 + 0.45 * lamp)`, the
albedo `kStone` where the record's w is 0, else `kClay`.

| Binding | What | Type |
|---|---|---|
| 0 | the top level | acceleration structure |
| 1 | the normal map and its sampler, in `SHADER_READ_ONLY_OPTIMAL` | combined image sampler |
| 2 | the pixels, the whole buffer | storage buffer |
| 4 | the picture, in `GENERAL` | storage image |

Binding 3, the tiles, joins in Step 20: the numbers are the README's from the start. Here the records are written and
read within one frame, nothing kept.

@byhand
Q: Step 18's texel, its normal (0.240, 0.971, 0.012), open to all sixteen rays: its light?
A: 0.778: it leans right, away from the lamp on the left. Its mirror, leaning left, gets 0.897: a cobble lit on the lamp's side, dark on the far side.
Q: The lamp's direction used as it is, not made of length 1?
A: (-0.55, 0.65, 0.52) is 0.998 long: every lamp term 0.2% short. No run here measured it: checked only by reading.

**Write** `picture.comp`, the steps `"buffers"`, `"sets"` and `"pipelines"` with their functions, `Push`, the members,
and the frame's dispatches and blit.

@nudge
Which record field says whether a pixel is the floor or a ball?

@nudge
Step 12's lambda binds, pushes and dispatches one pipeline. What changes for App B's?

@mine

@seen The courtyard: cobbles lit on their left and front by the lamp, dark behind, each ball in a soft shade on the floor and dark beneath. Four checks pass: the two of the cobbles, the big ball's underside and the floor beside it. The four that read the tiles' dots fail: there are no dots yet.

## Step 20 · The tiles: a tree, and a needle each {think sim=20}

`Source/Shaders/tiles.comp`, new, its buffer, binding 3 and pipeline, and `picture.comp` again: each tile's mean bent
normal, drawn as a needle.

**The maths, whole.** One group of 16 by 16 invocations for each tile of 32 by 32 pixels, the counts rounded up. Each
invocation brings the bent sums and counts of its four pixels, a square of 2 by 2. A tree in shared memory adds the
256 ([Lesson 58](lesson:58#step-2), Step 2): strides 128, 64 down to 1, each step adding the entry a stride further on
into the lower half. A `barrier()` comes after the values are written, and one at the end of every step, outside the
`if`, since each step reads what other invocations wrote ([Lesson 58](lesson:58#step-3), Step 3).

Four pixels an invocation: a group may hold 1024 invocations on this GPU ([Lesson 55](lesson:55#step-5), Step 5). But
256 of four pixels each keeps the tree at 256 and the shared memory at 4096 bytes, which `SharedMemoryFits`
([Lesson 55](lesson:55#step-11), Step 11) checks.

Past the edge: 528 by 336 is 16 tiles and a half across, 10 and a half down. In a cut tile a pixel outside the picture
is not read, and an invocation with none of its four inside still writes its zero and reaches every `barrier()`: every
invocation of a group must.

The mean:

- xyz, the summed directions, made of length 1, the mean bent normal of some 16,000 rays, steady without a
  [[filter]] (or zero, if the sum is zero);
- w, the open rays over 16 times the tile's own pixels, its width inside the picture times its height inside it, so a
  cut tile is averaged over what it has.

Invocation 0 writes it at the group's row times the groups across, plus its column.

The needle: from the centre of the tile's part inside the picture, a line 14 pixels times the mean's projection on the
camera's right and up, `right` and `up` as `ao.comp` makes them. Its dot, of radius 3, is in the colour
(m × 0.5 + 0.5) times the openness: straight up is pale green, leaning right redder, leaning towards the camera bluer.

@figure tiles

```
uint32_t across = (528u + 31u) / 32u, down = (336u + 31u) / 32u;            // 17 x 11 tiles: the last of each cut short
VkDeviceSize tileBytes = VkDeviceSize{across} * down * 16u;                 // 2992: one vec4 a tile
glm::uvec2 p = glm::uvec2{263u, 87u} * 2u + glm::uvec2{3u & 1u, 3u >> 1};   // (527, 175): invocation (263, 87)'s fourth pixel
uint32_t count = std::min(32u, 528u - 16u * 32u) * std::min(32u, 336u - 5u * 32u);  // 512: tile (16, 5) has 16 by 32
glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.2f, -0.4f} - glm::vec3{0.f, 4.f, 4.6f});  // (0, -0.605, -0.796)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));               // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                                     // (0, 0.796, -0.605)
glm::vec3 m{0.f, 1.f, 0.f};                                                                    // a tile's mean, straight up
glm::vec2 tip = glm::vec2{16.f, 16.f} + 14.f * glm::vec2{glm::dot(m, right), -glm::dot(m, up)};  // (16, 4.854): 11.1 above
```

Invocation (263, 87) is in group (16, 5), the tile cut short at the right edge; its fourth pixel, (527, 175), is the
picture's last column. A needle straight up is drawn 11.1 pixels long, not 14: the camera looks down at the floor, so
up is partly away from it.

@question 32 0
**A wider picture.** Tiles across at 1024 wide?
@hint
Rounded up, as `DispatchFor` does.
@worked
1024 / 32 = 32 exactly: no tile cut short across.
@end

@question 8 0
**The tree.** How many steps, strides 128 down to 1?
@hint
Each step halves the stride.
@worked
128, 64, 32, 16, 8, 4, 2, 1: eight, and 2^8 = 256 entries.
@end

@question 256 0
**The corner.** Tile (16, 10)'s own pixels?
@hint
Its corner is (512, 320).
@worked
min(32, 528 - 512) × min(32, 336 - 320) = 16 × 16 = 256.
@end

@question 0.854 0.001
**A cut tile's openness.** Tile (16, 5)'s rays: 7,000 got out. Its w?
@hint
Over its own pixels times 16.
@worked
7000 / (512 × 16) = 0.854. Over a whole tile's 1024 it would be 0.427: halved.
@end

@question 24.4 0.01
**A leaning needle.** Tile (0, 0)'s mean is (0.6, 0.8, 0). The tip's x?
@hint
The centre is (16, 16), and `right` is (1, 0, 0).
@worked
16 + 14 × 0.6 = 24.4; its y, 16 - 14 × 0.8 × 0.796 = 7.08. The needle leans right.
@end

**Write** `tiles.comp` (GLSL 450, local size 16 by 16; binding 2 `readonly`, binding 3 an std430 `writeonly` buffer
`Tiles` of `vec4 tile[]`; `width`, `height`; `kSamples`; `shared vec4 part[256]`). In `picture.comp`, write binding 3
`readonly`, a third push constant `needles`, `ao.comp`'s `kEye` and `kLookAt`, and the README's `kTile`, `kInk`,
`kNeedle` and `kDot`. Edge cases:

- the barrier in the loop is outside the `if`, or the invocations that skip the add skip it too;
- an invocation with no pixel inside writes zero and does not return;
- the index is the row times the groups across, `gl_NumWorkGroups.x`, not a fixed 17;
- a zero sum gives a zero mean, not a division by 0;
- the needle's centre is that of the tile's part inside the picture.

**And in C++.** `Push` gains `needles`, 12 bytes now: 0 with `--hide_needles`, an `AddOption` flag, else 1. `kTile`,
32, is public in `Courtyard`. `"buffers"` adds the tiles, 16 bytes a tile, `DeviceLocal`, and logs
`the tiles: N of 32 x 32 pixels`. `"sets"` adds binding 3, a storage buffer. `"pipelines"` adds `tiles.comp`'s, one
group a tile, checked by `ValidateDispatch` and `SharedMemoryFits` as the maths above says, and logs
`the picture: W x H, X x Y groups of 8 x 8; the tiles: X x Y groups of 16 x 16`. The frame runs `tiles.comp` after
`ao.comp`, with the storage barrier after each of the two.

@byhand
Q: No `barrier()` at the end of each step of the tree?
A: The sums lose their parts: every dot nearly black, (23, 46, 24) on open floor, and the four checks of the dots fail, 4 of 8 (run b17). Undefined behaviour, which this GPU happens to show this way.
Q: No `barrier()` between writing the values and the tree?
A: The cut tile's dot comes out (184, 255, 187), {os|5|6} of 8 (run b18): undefined behaviour, which this GPU happens to show there.
Q: The strides from 64?
A: Half of each group's values are never added, the dots half as bright, (61, 122, 62) on open floor, 4 of 8 (run b19).
Q: An invocation with no pixel inside returns early?
A: The cut tiles' dots come out white, (255, 255, 255), and "A tile cut short by the picture's edge is averaged over its own pixels" fails, 7 of 8 (run b20). Undefined behaviour, which this GPU happens to show this way.
Q: A cut tile's w over a whole tile's 1024 pixels?
A: Its openness is halved, as the fourth question found: its dot (61, 122, 62), 7 of 8 (run b21).
Q: The groups rounded down, 16 by 10?
A: The cut tiles are never written, and `gl_NumWorkGroups.x` is 16, not 17, so every tile's index [[moves]]: 5 of 8 (run b22).
Q: One pixel an invocation?
A: A quarter of each tile is added, the openness a quarter: the open tile's dot (30, 61, 31), 4 of 8 (run b23).
Q: The tile's index counted down the columns?
A: The needles are drawn on the wrong tiles: (120, 238, 116) in front of the big ball, 5 of 8 (run b24).
Q: No barrier between `ao.comp` and `tiles.comp`, or between `tiles.comp` and `picture.comp`?
A: Stage 4 stops each time: the layer, 1.4.357, reports "READ_AFTER_WRITE hazard detected" at `tiles.comp`'s dispatch, on the pixels (run b25), and at `picture.comp`'s, on the tiles (run b26).

@nudge
Where in the loop must `barrier()` be, so that every invocation of the group reaches it?

@nudge
A cut tile's last column of invocations has pixels on both sides of the edge, or none inside. What does each bring?

@mine

@seen All five stages pass, 8 of 8. Over every tile a needle: upright on open floor, leaning away from each ball beside it, and on the balls pointing out from them.

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 131
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 131a window` and
`RunApps.bat 131b window`. Both finished apps ran so here, each capture checked against its spec, and each run printed
`validation errors: 0` (`renders/window.out`). The framework's messenger, as in Step 6, logs and counts what the layer
reports, the layer 1.4.357 that `renders/make.out`'s last line names:

@terminal renders/window.out

Their checks read pictures made from whole-number hashes and fixed directions. App A's were measured with two other
hashes as well (runs a29 and a30), and App B's with one (run b27), and passed every time. No run here used another GPU.

Then play. App A: `--frames 1` shows one ray a pixel, [[filtered]]; `--radius 0 --frames 1`, its raw grain; `--plain`,
the walls' shade creeping onto the roofs; `--frames 64` and `--radius 1`, a finer picture from more rays and less
averaging. App B: `--hide_needles` shows the courtyard alone; `--width 1024 --height 640`, more tiles, each the same
32 by 32.

@box At work
Real-time renderers trace one or two occlusion rays a pixel, as App A does, and hand the grain to a denoiser
([Lesson 151](lesson:151) builds one). It averages across neighbours, guided by depth and normals as App A's
[[filter]] is, and across frames, reprojecting last frame's result onto this frame's pixels where App A's camera
stands still. Bent normals are stored beside ambient occlusion in many engines. The light of the sky, or of a
probe, is then looked up along the bent normal, the way the open sky lies, rather than along the [[surface]]'s normal.
@end

# Where this shows up next

- [Lesson 132](lesson:132) is where the seams show: rays that start on a [[surface]], as every occlusion ray
  here does. That lesson shows what goes wrong where that [[surface]] is only an approximation, or where the rays
  leave it at a grazing angle.
