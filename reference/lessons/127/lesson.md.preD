lesson: 127
title: When inline beats a pipeline
emoji: ⚖️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 126, about ten minutes. A colleague's occlusion rays stop short of their radius. Before you open a
hint, say what `r² + z²` must be for a direction to be one long.

@fixit 126a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A, **twins**, draws one small scene twice in every
frame, side by side: on the left through a ray tracing [[pipeline]] of five shaders, five groups and a binding table, on
the right **inline**, by one compute shader with ray queries. A third shader compares the two [[views]] pixel by pixel and
shows the answer in a tile, and a GPU timer times both ways, shown as bars. App B, **divergence**, traces the same
65,536 rays twice by one compute shader, once in order and once shuffled among the lanes, and draws, under each picture,
how many different branches each subgroup had to take: the price an inline shader pays for branching on what each ray
met. Measured first, on the course's GPU, with a program in plain Vulkan: one scene both ways, compared pixel for pixel,
what each way is made of, and how long each took to make and to run, with what those times can and cannot say.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One scene, two ways {background}

The scene: two [[instances]] of Lesson 114's arrow, a bottom level of two geometries, head and shaft, and a backdrop behind
them that asks, at each point, whether anything lies between it and a light at (0.8, 0.6, 2.0). Lesson 124 laid out
this kind of table: two ray types, and one block of four records at offset 0 shared by its arrows (three there, and no
backdrop). Here the ray types are the camera's and the shadow's, two arrows share the block, and the backdrop's block
is at 4.

Steps 1 to 4 measure it with a program in plain Vulkan. Through a [[pipeline]]: a ray generation shader, a sky miss and
a shadow miss, hit groups for the head, the shaft, the backdrop (whose closest-hit shader traces the shadow ray) and the
shadow, and a binding table of one ray generation, two miss and six hit records. Inline, one compute shader does all of
it (`renders/part1/shader.comp`): the camera's query, then a branch on what it committed, the custom index for the
[[instance]] and the geometry index for the part, and for the backdrop a second query, in a function of its own.

A geometry index counts the geometries of one bottom level, not of the scene: the arrow's head is 0 and its shaft 1, and
the backdrop's only geometry is 0 as well. So the branch asks the custom index first, which [[instance]] was hit, and
only then the geometry index, which part of it, as the binding table's record offset chose the [[instance]]'s block
first.

What the inline shader shares with the program is its set: the frame at set 0, binding 0, and the scene at set 0,
binding 1:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

@figure mapping

## Step 2 · Measured: the same frame {background}

The scene traced both ways on one device, the [[pipeline]]'s shaders from `renders/shaders`, the inline shader
`renders/part1/shader.comp` (`renders/measure127.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`; re-run on 23 November with the validation layer 1.4.357, which its last line names, on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318): the same output as the first run, line for line, and the same three
pictures, pixel for pixel; the same run made Step 3's timings):

@terminal renders/make.out 1-7

@image 127-pipeline.png,127-inline.png Left: through the [[pipeline]]. Right: inline.

Not one of the 4,096 pixels differs. Seven stages became one, seven groups none, the table none: 288 bytes on this
device, whose group [[handles]] are 32 bytes, aligned to 16, in regions aligned to 32 (another GPU's sizes give another
table). The SPIR-V went from 1,763 words over seven modules to 1,027 in one. The same rays, against the same structures, make the same
decisions, whichever code makes them.

## Step 3 · Measured: the time to make each, and to run it {background}

The same comparison, three sets of eighteen runs, each run on a device made afresh: the time to make each way's shader
modules and [[pipeline]], the [[pipeline]]'s table included, on the CPU's clock (the GLSL is compiled before the clock starts);
and one frame's time on the GPU, from timestamps around the trace or the dispatch. The order alternates: in odd runs the
[[pipeline]] is made first, in even runs the inline way (written by `renders/make.sh` to `renders/timing.out`; the first set's
first six runs, then what the sets came to):

@terminal renders/timing.out 1-7

@terminal renders/timing.out 20-25

The order matters too. Made after the [[pipeline]], the inline way was made faster in 9, 9 and 9 runs of 9; made first,
in 8, 8 and 6 of 9. In the first set it took 5.4 to 8.1 ms made second and 6.6 to 7.3 made first, against the
[[pipeline]]'s 8.1 to 9.1 made first and 7.1 to 8.7 made second: each way was mostly made faster second than first. A
comparison that always makes the same one first measures the order as well as the way, which is why the order
alternates. A frame took 1.18 to 1.76 ms inline and 1.34 to 3.37 through the [[pipeline]] in the first set; the inline
frame was the faster in 15, 13 and 9 of the 18 runs, not in all.

These runs are on llvmpipe, a CPU pretending to be a GPU: its times change from run to run, and they say nothing of a
GPU's. On a real GPU the way to know is the same measurement, timestamps around the work, on that GPU. The timings
were measured on 23 November 2026, with nothing else running on the machine, from the same shaders as Step 2's
pictures. App A (Step 5) times both ways in every frame, with the timer of [Lesson 80](lesson:80).

What the two ways give is clearer than their times:

@figure when

When each way is the better one was not measured here: the times above are a CPU's. Microsoft's announcement of the
same two ways in Direct3D (DXR Tier 1.1, the DirectX Developer Blog, 6 November 2019) gives this advice:
"very minimal shading complexity and/or very few shaders might run better with inline raytracing", while "scenarios with
many complex shaders will run better with dynamic-shader-based raytracing", and developers "need to test real content to
find the right balance among tools". So inline suits work already in a compute or fragment shader whose hits need only a
few branches: shadows, ambient occlusion, this lesson's scene. A second ray from a hit is no reason for a [[pipeline]]: the
backdrop's shadow ray is one, and inline it is a function call. A [[pipeline]] earns its pieces when hits need many different
shaders, hundreds of materials chosen by the table instead of one shader with a branch for each, or when the any-hit,
intersection and callable stages are wanted.

## Step 4 · Measured: a branch on the wrong index, and the two queries changed {background}

@terminal renders/make.out 8-10

@image 127-branch.png The backdrop's branch taken for custom index 0: the first arrow drawn as backdrop, the backdrop as an arrow's head.

Inline, the custom index is what the binding table's record offset was. Branch on the wrong one and 3,270 pixels
change: the first arrow takes the backdrop's branch, and the backdrop falls to the arrows' and comes out red. The layer
said nothing: a branch is a branch.

Then the two queries' flags and ranges, each changed alone, against the inline frame as written:

@terminal renders/make.out 11-22

The camera's query ended at its first hit changed 94 pixels, among them (40, 37): an arrow's red as written, (230, 51,
51), it came out the backdrop's lit grey, (153, 153, 153). There the traversal met the backdrop before the arrow in
front of it, and stopped. "Unless the ray was traced with the TerminateOnFirstHitKHR ray
flag, the implementation must track the closest confirmed hit" (the specification, "Ray Closest Hit Determination"):
a camera needs the closest. On this GPU, the shadow query from a `tmin` of 0 met the backdrop it starts on at 260 pixels,
66 of them in the lit region, x from 31 to 58 and y from 5 to 30. The shadow query without its first-hit flag changed nothing: any hit says shadowed, so the flag saves work and cannot change the answer. And a shadow query that goes on past the light changed nothing either: here nothing lies beyond the light.

## Step 5 · Two apps: twins, and a divergence test {background}

Steps 1 to 4 measured one scene both ways with a program in plain Vulkan. Now two apps of yours, on your framework, do
it again where you can watch it. Both build their acceleration structures with Lesson 118's `BuildBottomLevel` and
`BuildTopLevel`: building is Lessons 114 to 118's subject, and the two ways of asking are this one's.

**App A, twins.** A checkered floor and three balls, red, gold and blue, in a low sun, drawn twice in every frame. The
left [[view]] through a ray tracing [[pipeline]], as Lesson 120 made one: a ray generation shader, a miss shader for the sky
and one for shadows, a hit group for the floor and one for the balls, and a binding table of five records, the hit
record of each [[instance]] chosen by its binding table offset. The right [[view]] inline: one compute shader, in which the
miss shaders are branches, the hit groups a branch on the custom index, and the shadow ray a function with a second
query. A third shader, the **panel**, puts the [[views]] side by side, compares every pixel of one with the same pixel of
the other and counts those that differ; a tile under the [[views]] is green when the last frame's count was 0. A GPU timer,
[Lesson 80](lesson:80)'s, times the trace and the dispatch, and two bars show the last frame's times.

@figure twins

**App B, divergence.** Inline, every decision is a branch in one shader: what a [[pipeline]] chose by its table, the
compute shader chooses with `if` and `switch`, and the lanes of a subgroup run together. When the lanes of one subgroup
meet different things, the subgroup runs every branch any of them takes, one after another, each with the lanes that
take it: that is the usual model of how a GPU runs a subgroup. App B does not time it; it counts the branches, and
makes the count visible. A floor and three balls, matte, striped and a mirror whose branch asks a second
query; one compute shader traces the same 65,536 rays twice in one dispatch: on the left **in order**, each lane through
its own pixel, and on the right **shuffled**, each lane tracing the ray a shuffle gives it and storing the colour at that
ray's own pixel, so the picture comes out whole and the same. Before any lane branches, the subgroup votes:
[Lesson 63](lesson:63)'s ballots, one for each branch, say how many different branches its lanes will take, and a heat
map under each picture shows the count at each lane's own place. The shuffle is made on the CPU by `Common::CpuRandom`,
the course's repeatable random numbers ([Lesson 139](lesson:139) makes them on the GPU, later).

@figure lanes

@image 127-reference-a.png,127-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 400 after three frames, and App B, 512 by 512.

In order, a subgroup on the course's GPU, 8 lanes, a row of 8 pixels, took 1.04 branches on average; shuffled, 2.93
(App B's log, `renders/appvariants.out`). The same rays, the same work for each ray, the same picture: only the way the
rays are dealt to the lanes changed. Branches that cost little, as here, cost little whichever lanes take them; a branch
that costs a lot, as the mirror's second query, holds up every lane of a subgroup that one of its lanes sent there.
That cost is the model's, not a measurement of this lesson: App B counts branches and times nothing, and the course's
GPU is a CPU.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` said is in `renders/appvariants.out`, without the "Why this matters" and "Hint" paragraphs under a failed
check and without blank lines, and after it the app's own log lines and each VUID the layer named; the validation layer
is 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), with FRG's messenger, which reports and lets the call
go on). A run named a.. changes
App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 127 | the floor told from a ball by the [[instance]]'s place, not its custom index | stage 3 | "The inline [[view]] tells the floor from a ball by the custom index" |
| a02 | 127 | the inline camera's query never walked | stage 5, 8 of 13 | the inline [[view]] all sky: 60,220 pixels differ |
| a03 | 127 | the inline camera's query ended at its first hit | stage 5, 12 of 13 | 5,726 pixels differ: the tile red |
| a04 | 127 | the inline shadow query from tmin 0 | stage 5, 12 of 13 | 24,918 pixels differ: the tile red |
| a05 | 127 | the inline shadow query never walked | stage 5, 11 of 13 | no shadows inline; 4,937 pixels differ |
| a06 | 127 | the inline shadow query without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 13 of 13 | none: 0 pixels differ |
| a07 | 127 | the inline balls' normal taken as the floor's, up | stage 5, 10 of 13 | the balls lit from above; 5,159 pixels differ |
| a08 | 127 | no barrier between the two ways and the panel | stage 4 | "READ_AFTER_WRITE hazard detected" at the panel's dispatch |
| a09 | 127 | the panel compares the [[pipeline]]'s [[view]] with itself | passes, 13 of 13 | none: the [[views]] are the same anyway |
| a10 | 123 | the balls' [[instances]] with binding table offset 0 | stage 5, 10 of 13 | the balls drawn by the floor's hit shader: 11,279 pixels differ |
| a11 | 123 | the hit records in the other order | stage 5, 8 of 13 | the floor and the balls drawn by each other's hit shaders: the balls checkered, the floor black (the balls' shader reads its table of colours at custom index 0 less 1, outside it); every pixel but the sky's differs, 60,220 |
| a12 | 123 | the miss records in the other order | stage 5, 8 of 13 | the sky black with cyan stripes, and everything in shadow |
| a13 | 120 | the shadow rays with miss index 0, the sky's | stage 5, 9 of 13 | everything in shadow: 49,161 pixels differ |
| a14 | 119 | the [[pipeline]] made with a recursion depth of 1 | passes, 13 of 13 | none |
| a15 | 119 | the shadow rays without `gl_RayFlagsSkipClosestHitShaderEXT` | passes, 13 of 13 | none |
| a16 | 119 | the push constant range for the ray generation stage, not closest hit | stage 4 | `VUID-VkRayTracingPipelineCreateInfoKHR-layout-07987` |
| a17 | 119 | the [[pipeline]]'s shadow rays without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 13 of 13 | none |
| a18 | 80 | the [[pipeline]]'s region ended before it began | stage 5, 12 of 13 | the upper bar red: no time |
| a19 | 80 | the inline region never ended | stage 5, 12 of 13 | the lower bar red: no time |
| a20 | 80 | the timer's queries never reset | stage 4 | "query not reset", `VUID-vkCmdWriteTimestamp2-None-03864` |
| a21 | 80 | the frame's region never ended | stage 5, 11 of 13 | both bars red |
| a22 | 80 | a18, and `ValidateTimings` left out | stage 5, 12 of 13 | the log: `the pipeline 18446744073689.633 ms`; the lower bar shrunk to 4 pixels |
| a23 | 127 | the inline [[view]] starts no query: no `rayQueryInitializeEXT` | stage 3 | "The inline [[view]] asks ray queries" |
| a24 | 127 | the inline sky branch gives the horizon's colour at every height | stage 5, 11 of 13 | the inline sky flat; 42,180 pixels differ, the tile red |
| b01 | 127 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Each ray query is walked through the scene" |
| b02 | 127 | a shuffled lane's colour stored at its own pixel, not its ray's | stage 5, 8 of 9 | the right picture confetti |
| b03 | 127 | the right half traces its own pixels: the shuffle never read | stage 5, 8 of 9 | the right heat map as dark as the left: 1.04 branches |
| b04 | 127 | the mirror's second query from tmin 0 | stage 5, 7 of 9 | the mirror ball changed: its second query can meet the ball it leaves |
| b05 | 63 | the ballots taken inside the branches, after the lanes have parted | stage 5, 8 of 9 | every subgroup counts 1 branch: 1.00 |
| b06 | 63 | `subgroupBallotInclusiveBitCount`, not `subgroupBallotBitCount` | stage 5, 8 of 9 | each lane counts only the lanes up to itself; the log 1.00 |
| b07 | 63 | no ballot: each lane counts only its own branch | stage 3 | "The subgroup votes with a ballot" |
| b08 | 63 | every lane adds its subgroup's count: no `subgroupElect` | passes, 9 of 9 | the log's counts 8 times too many: 65,536 subgroups |
| b09 | 127 | no barrier between the clear and the dispatch | stage 4 | "READ_AFTER_WRITE hazard detected" on the counts |
| b11 | 139 | `Below(i)`, not `Below(i + 1)`: no place keeps its own ray | passes, 9 of 9 | none |
| b12 | 139 | each lane a ray drawn at random, with repeats: not a shuffle | stage 5, 8 of 9 | magenta holes in the right picture |
| b13 | 139 | the shuffle run upwards, each place swapped with any place | passes, 9 of 9 | none |
| b14 | 127 | the sky's branch gives the horizon's colour at every height | stage 5, 7 of 9 | the sky flat, on both sides |
| b15 | 127 | the matte ball's branch without the light's cosine | stage 5, 6 of 9 | the matte ball unshaded, on both sides |
| b16 | 127 | the striped ball's bands the other way round | stage 5, 8 of 9 | white where green belongs |
| b17 | 63 | each ballot asks which lanes do not take the branch | stage 5, 7 of 9 | the left heat map bright: 4.04 branches in order, 5.00 shuffled |

There is no run b10. App B as it is, with `--seed 1`: all nine checks passed; the shuffle's first lane traces ray 45162,
the shuffled half took 24,001 branches for seed 127's 24,035, 2.93 each either way, and the in-order half, which never
reads the shuffle, 8,496, 1.04 each (run reference-b-seed-1).

The lessons are those each mistake belongs to: this lesson's (127), and the older ones the apps use (in App A, 119 for the
[[pipeline]]'s builder, 120 for the shadow ray, 123 for the binding table and 80 for the timer; in App B, 63 and the
random numbers of `CpuRandom`, written 139 above since Lesson 139 is where the course makes
random numbers its subject).

Two of them, as `RunApps` captured them. In App A, the balls' [[instances]] with binding table offset 0: the
[[pipeline]] took the floor's hit record for them, and drew them checkered (run a10); and the miss records the other way
round: the camera's rays ran the shadow's miss shader, which wrote its own payload, the number 0, where the camera's colour
is, and the shadow rays the sky's, which wrote a colour where the shadow ray's number is. The sky came out black with
cyan stripes, and no point lit (run a12). A shader that takes another ray's payload for its own breaks a rule of the
specification (Step 10 quotes it), and what comes out is undefined: this is what this GPU drew. The inline [[view]], on the right of each, did not change: only the binding table did.

@image 127-a10-balls-offset-0.png,127-a12-miss-records-swapped.png Left: App A with the balls' binding table offset 0 (run a10). Right: with the miss records the other way round (run a12).

In App B, a shuffled lane's colour stored at its own pixel: the same colours, dealt to the wrong places (run b02); and
the ballots taken inside the branches: each sees only the lanes that took it, and every subgroup counts one branch
(run b05).

@image 127-b02-stored-at-lane.png,127-b05-ballot-after-branching.png Left: App B with each shuffled colour stored at the lane's own pixel (run b02). Right: with the ballots taken inside the branches (run b05).

Every check of both apps fails for at least one mistake aimed at it (a23, a24 and b14 to b17 were added on 22
November for the seven checks no earlier run failed), and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4.

Eight mistakes pass, each for a reason measured and said where the code is written: the shadow queries and rays without
their first-hit flag (a06, a17: any hit means shadow, Steps 10 and 12); the panel comparing a [[view]] with itself (a09:
the [[views]] are the same anyway, Step 13); a recursion depth of 1 and shadow rays that run the hit shaders (a14, a15:
rules of the specification the layer did not report and this GPU drew right, Step 10); every lane adding its subgroup's
count (b08: only the log sees it, Step 19); and two shuffles that are permutations but not Fisher and Yates' (b11, b13:
every ray still once, so the picture is whole; only the odds of each order differ, Step 17).

# Part 2 · Where the code goes

## Step 7 · Two apps, ten files and four {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/127a/Source/` (new) | `main.cpp`, `Twins.hpp`, `Twins.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/floor.rchit`, `Shaders/ball.rchit`, `Shaders/inline.comp`, `Shaders/panel.comp` | 8 to 14 |
| `Apps/127b/Source/` (new) | `main.cpp`, `Divergence.hpp`, `Divergence.cpp`, `Shaders/divergence.comp` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Both READMEs give the shaders' first lines: the bindings and push constants are the
contract between a shader and its app. App A's README gives every number both ways use, since the panel compares them
to the last bit.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 119](lesson:119) (a ray tracing [[pipeline]] by `RtPipelineBuilder`: five stages, five groups in the
  order the binding table names them, a recursion depth of 2) and [Lesson 80](lesson:80) (a `GpuTimer` of three
  regions, reset and written in each frame's command buffer, read at the start of the next, checked with
  `ValidateTimings`). Its binding table is laid out with Lesson 123's functions.
- App B uses [Lesson 63](lesson:63) (a ballot for each branch, its bits counted, one elected lane adding the count) and
  `Common::CpuRandom`, the CPU's repeatable random numbers, for a Fisher and Yates shuffle (Step 17 explains it; random numbers are
  [Lesson 139](lesson:139)'s subject, on the GPU, later in the course).

`RunApps 127` runs both apps, App A and then App B, each through the five stages; `RunApps 127a` runs only App A. Run
`RunApps.bat 127a` (Linux: `./RunApps.sh 127a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace both ways {think}

@job
The three C++ files of App A in a first form that runs: `main.cpp`, `Twins.hpp` and `Twins.cpp`. The class
`Apps::Twins` first checks the target's size: two square [[views]] side by side and at least 74 rows under them. Then it
makes a device that can build acceleration structures, run a ray tracing [[pipeline]] and ask ray queries, all four.
Each frame clears the whole target to the strip's dark colour and leaves it in the layout the framework expects. Its
result: a captured frame of one colour. A size that does not fit ends `Setup` with `InvalidArgument` before any device
is made; a GPU without one of the extensions or features is not chosen.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The layout first.** Each [[view]] is half the target's width, square, and the strip is the rest of the height. The
   size is known before any device: `Standard()` gives the parsed `--width` and `--height`. The width must be a multiple
   of 16, so that each [[view]] is a multiple of the compute shaders' group of 8, and the height at least half the width
   plus the strip's 74 rows (Step 13 draws them).
3. **Both ways on one device.** The [[pipeline]] needs `VK_KHR_ray_tracing_pipeline` and its feature
   `rayTracingPipeline` (Lesson 120's apps asked the same); the queries need `VK_KHR_ray_query` and `rayQuery` (Lesson
   126's). Both trace acceleration structures: `VK_KHR_acceleration_structure`, the `VK_KHR_deferred_host_operations`
   it requires, `accelerationStructure`, and Vulkan 1.2's `bufferDeviceAddress`. The course's GPU has all of them
   (`vulkaninfo`: `rayTracingPipeline = true`, `rayQuery = true`).
4. **A frame of one colour.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   (0.07, 0.08, 0.10), the strip's colour; it goes on to its `FinalLayout()`. One command buffer, begun, recorded, ended
   and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Twins.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Twins`.
2. `Twins.hpp`: the class `Twins`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and a private member `view_`, a `uint32_t`.
3. `Twins.cpp`: the constructor passes the name `"Twins"` and a one-line brief to `App`.
4. In an unnamed namespace: `kStrip`, a `VkClearColorValue` of `0.07f`, `0.08f`, `0.10f` and `1.f`; `kGroup`, `8u`;
   `kStripRows`, `74u`.
5. `Setup`: return `RunSteps()` of two steps. `"layout"`: from `Standard()`, if the width is not a multiple of twice
   `kGroup`, or the height is under half the width plus `kStripRows`, return `Failed()` with
   `ErrorCode::InvalidArgument` and a sentence that names both options; otherwise `view_` is half the width.
6. `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; `RequireExtension()` of
   `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`, `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME`,
   `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayTracingPipeline`, `rayQuery` and `bufferDeviceAddress`, each of its own features
   structure; return `CreateDevice()` given that set, moved in.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `kStrip`, over its one level and one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Twins`, derived from `FRG::Framework::App`, in `Source/Twins.hpp` and `Source/Twins.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a width that is a multiple of 16 and a height of at least half the width plus 74, or `InvalidArgument` before the device | the [[views]] must be multiples of the group of 8 (Step 12's dispatch), and the bars and the tile reach row 59 of the strip (Step 13): 74 rows leave them the same margin of 14 rows below as above. Checked only by reading it: the checks run at 640 x 400, which fits.
the four extensions and the four features | the app builds structures, makes a ray tracing [[pipeline]] and its shaders ask queries. Each feature was measured left out in an earlier lesson, and each time stage 4 stopped: `accelerationStructure` and `bufferDeviceAddress` by Lesson 115 (its runs a08 and a11), `rayTracingPipeline` by Lesson 120 (Step 8), `rayQuery` by Lesson 126 (its run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/inline.comp`, which Step 12 writes: no check is read until then.

@hint
Lesson 126's Step 8 made a device for queries; this one asks for the [[pipeline]] as well. `Require` takes a pointer to
a member, `&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline`, and every setter of the set returns
the set, so the calls chain. A step of `RunSteps` whose lambda returns `Failed(...)` in one place and `Ok()` in another
needs its return type written, `-> Result<void>`.

@pseudo
main(argc, argv): return Run<Apps::Twins>(argc, argv)

Twins(): App("Twins", "One scene twice: ...")

Setup: return RunSteps("Setup", {
    "layout": s = Standard()
              if s.width % 16 != 0 or s.height < s.width / 2 + 74:
                  return Failed(InvalidArgument, "--width ... --height")
              view_ = s.width / 2
    "device": features = DeviceFeatureSet; ComputeOperations()
              RequireExtension x 4: structures, deferred, pipeline, query
              Require x 4: accelerationStructure, rayTracingPipeline,
                           rayQuery, bufferDeviceAddress (Vulkan 1.2)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kStrip, all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 9 · A floor and three balls: two numbers for each {think}

@job
A step of `Setup`, `"scene"`, and the function it calls, `BuildScene`: two bottom levels, the floor's square and a
ball's sphere, and a top level of four [[instances]], the floor and the three balls of the README's table. Each
[[instance]] carries two numbers that will choose how it is shaded: its **custom index**, which the inline shader reads,
and its **binding table offset**, which the [[pipeline]] reads. Its result: three `RayTracing::AccelerationStructure`s
kept as members, and a log line with the top level's size. A mesh the build cannot read, or an [[instance]]
`MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails comes back as it was.

@idea
1. **Two meshes, built in one call each.** `Common::MakePlane(1, 1)` and `Common::MakeSphere(1, 48, 24)` go into
   `HostBuffer`s with the usages a build reads from and a device address; `TriangleMeshDesc`, `ValidateTriangles` and
   `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) describe each; `BuildBottomLevel`
   ([Lesson 118](lesson:118#step-10), Step 10) builds it and waits. One lambda does both meshes.
2. **Two numbers, two ways of choosing.** A [[pipeline]] chooses the hit shader by the binding table: the record at
   the hit region's start plus the [[instance]]'s offset, plus the geometry's index times the ray's stride, plus the
   ray's own offset ([Lesson 123](lesson:123#step-1), Step 1). Here every ray gives stride 0 and offset 0, so the
   [[instance]]'s offset alone picks the record: 0 the floor's, 1 the balls'. Inline there is no table: the shader
   reads the custom index and branches, 0 the floor and 1 to 3 a ball, whose colour it also picks. The two numbers are
   set side by side, and the figure shows where each one goes.
3. **Four records.** `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs an `AsInstanceDesc`: the
   transform, column by column as glm keeps it; `customIndex`; `sbtOffset`; the bottom level's address. A ball is the
   unit sphere scaled by its radius, then [[moved]] to its centre: read the product from the right.
4. **The top level.** `BuildTopLevel` (Lesson 118, Step 10) builds over the records and waits; the structures are
   members, since both ways trace them in every frame.

@figure twins

@plan
1. `Twins.hpp`: a private function `BuildScene`; members `floor_`, `ball_` and `scene_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `Twins.cpp`, in the unnamed namespace: `kFloor`, `0u`, the floor's custom index; `kFloorRecord` and `kBallRecord`,
   `0u` and `1u`, the binding table offsets; a struct `BallDesc` of four floats, `x`, `y`, `z` and `radius`; an array
   `kBalls` of the README's three rows, in its order.
3. `Setup`: a third step, `"scene"`, that calls `BuildScene()`.
4. `BuildScene`: a lambda that takes a `Common::Mesh`, a name and the member to fill: two `HostBuffer()`s with the
   usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; their `DeviceAddress()`es; a `TriangleMeshDesc` with a stride of the
   size of `Common::Vertex3D`; `ValidateTriangles()`, whose first problem ends it with `ErrorCode::InvalidArgument`;
   `BuildBottomLevel()` of `DescribeTriangles()` of it, moved into the member. Each failure comes back as it is.
5. Call it for `MakePlane()` of `1.f` and `1u` into `floor_`, then for `MakeSphere()` of `1.f`, `48u` and `24u` into
   `ball_`.
6. A second lambda that makes an `AsInstanceDesc` from a matrix, a custom index, a record and a structure, gives it to
   `MakeInstance()`, and keeps the record in a vector, or returns `Failed()` with `ErrorCode::InvalidArgument`.
7. The floor first: scaled by `12.f`, `kFloor`, `kFloorRecord`. Then ball k of `kBalls`: scaled by its radius, then
   [[moved]] to its centre; custom index k plus 1; `kBallRecord`.
8. `BuildTopLevel()` of the records, moved into `scene_`; log the README's line with the top level's `Size()`.

@rules
== The two numbers
the floor's custom index 0 and the balls' 1, 2 and 3, in the README's order | the inline shader branches on it and takes a ball's colour from it (Step 12); stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`. Each [[instance]]'s place in the top level is its custom index here, so reading the place instead would draw the same picture (reasoned, not measured: the app never ran), and stage 3 is what stops it (run a01).
the floor's binding table offset 0 and every ball's 1 | the [[pipeline]] picks a hit record by it (Step 11). Measured with the balls' offset 0: the balls are drawn by the floor's hit shader, checkered, and the [[pipeline]]'s ball checks fail, 10 of 13 (run a10).
== The scene
the floor scaled by 12; each ball the sphere scaled by its radius, then [[moved]] to its centre | the checks read the shadows and the balls where these numbers put them.
a stride of the size of `Common::Vertex3D`, 32 bytes | the build reads a position every 32 bytes; Lesson 115 measured a stride of 12 on its meshes: the build took normals and uvs for positions, and the spheres were splinters (its run b12).

@checks Still stage 3.

@hint
`std::copy_n(glm::value_ptr(place), 16, desc.transform.begin())` copies a `glm::mat4` into an `AsInstanceDesc`.
`glm::translate(one, centre) * glm::scale(one, glm::vec3{radius})` scales first and moves second. `BuildBottomLevel`
takes a span of geometries, `std::span(&triangles, 1u)` for one. The trap: `customIndex` and `sbtOffset` are two
fields; set both.

@pseudo
bottom(mesh, name, out):
    vertices = HostBuffer(mesh.vertices, usage); indices likewise
    their addresses                         (each failure: return it)
    desc = TriangleMeshDesc: addresses, counts, stride sizeof(Vertex3D)
    if ValidateTriangles(desc) not empty: Failed(InvalidArgument, ...)
    return BuildBottomLevel(..., span(&DescribeTriangles(desc), 1),
                            name) into out
bottom(MakePlane(1, 1), "floor", floor_)
bottom(MakeSphere(1, 48, 24), "ball", ball_)
add(place, customIndex, record, mesh): AsInstanceDesc of them;
    MakeInstance; keep the record, or Failed(InvalidArgument, ...)
add(scale(12), kFloor, kFloorRecord, floor_)
for k, b in kBalls: add(translate(b.x, b.y, b.z) * scale(b.radius),
                        k + 1, kBallRecord, ball_)
BuildTopLevel(records) into scene_; log its size

@mine

@seen Still stage 3: the shader is Step 12's. The new step runs first at Step 12; its log line is then in
`Output/RunApps/Twins.log`: `the scene: a floor and 3 balls, a top level of 712 bytes`.

## Step 10 · The pipeline's five shaders, and the pipeline {think}

@job
The [[pipeline]]'s half of the work, all but the table: the README's five shaders, `camera.rgen`, `sky.rmiss`,
`shadow.rmiss`, `floor.rchit` and `ball.rchit`; the [[pipeline]]'s [[view]], an image of the app's own; the set every shader of
the app will share, for now its first two bindings; and the ray tracing [[pipeline]] itself, by Lesson 119's builder,
with its five groups in the order the table will name them, a recursion depth of 2 and the sun's push constants. The
sun's direction is worked out once in the `"layout"` step from `--sun_azimuth`. Its result: the [[pipeline]], the
[[view]], the set. Nothing traces yet: the frame is still Step 8's one colour.

@idea
1. **Five shaders, one job each.** As Lesson 120's App A ([Lesson 120](lesson:120#step-13), Steps 10 to 13): the
   ray generation shader sends one camera ray a pixel and stores what comes back in its payload, a colour at location 0;
   a ray that meets nothing runs miss record 0, the sky; one that hits runs a closest-hit shader, the floor's or the
   balls'. Each hit shader asks for sunlight with a second ray of its own, the **shadow ray**: payload `shadowed` at
   location 1, set to 1 first; flags opaque, first hit and skip closest hit, so that a ray that meets anything ends
   there and runs nothing; **miss index 1**, so that a ray that meets nothing runs `shadow.rmiss`, which sets it to 0.
2. **The groups, in the table's order.** `RtPipelineBuilder` ([Lesson 119](lesson:119#step-9), Steps 8 and 9) adds
   each stage, then a group for each: three general groups, the camera (0), the sky (1) and the shadow (2), then two
   triangle hit groups, the floor (3) and the balls (4). The numbers are what Step 11 fills the table with.
3. **Two levels deep.** A hit shader traces from inside the camera's trace: a recursion depth of 2
   (`SetMaxRecursionDepth`, Lesson 119, Step 10). A deeper trace than the [[pipeline]] was made for breaks a rule of the
   specification that the layer did not report, and this GPU drew it right with a depth of 1 (run a14): a rule checked
   only by reading.
4. **The sun, pushed.** The hit shaders read the sun's direction from 16 bytes of push constants, a range for the
   closest-hit stage. Worked out once, in Setup: 30 degrees up, `--sun_azimuth` degrees round from straight ahead.
5. **One set for everything.** Binding 0 the top level, read by the ray generation, closest-hit and (from Step 12)
   compute stages; binding 1 the [[pipeline]]'s [[view]], a storage image. Steps 12 and 13 add bindings 2 to 4. The [[view]] is
   n x n, `R8G8B8A8_UNORM`, storage and, until Step 13's panel, transfer source: Step 11 copies it onto the target.

@plan
1. The five shaders, as the README gives them: the contract lines, the camera, the sky, the floor's and the balls'
   colours, and `Sunlight()`, a function of each hit shader that traces the shadow ray.
2. `Twins.hpp`: an option member `sunAzimuth_`, `-75.f`; `toSun_`, a `glm::vec4`; members `pipelineView_`, an image;
   `setLayout_`, `sets_` and `set_`; `rayTracing_`, a `Pipelines::Pipeline`; functions `MakeResources` and
   `MakeRayTracingPipeline`.
3. The constructor: `AddOption()` of `"sun_azimuth"`. In the unnamed namespace, the five group numbers `kRaygenGroup`
   to `kBallGroup`, `kGroups`, `5u`, and `kElevation`, `30.f`.
4. The `"layout"` step: `toSun_` from the azimuth and the elevation, in radians, as the README gives it, w `0.f`.
5. Two more steps, `"resources"` and one for the ray tracing [[pipeline]]. `MakeResources`: a lambda that makes an
   image of a size, a usage and a name, `R8G8B8A8_UNORM`, with `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` added; the [[pipeline]]'s [[view]], n by n,
   `VK_IMAGE_USAGE_STORAGE_BIT`.
6. The set layout: binding 0, `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, for the ray generation, closest-hit
   and compute stages; binding 1, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, ray generation. An allocator of one set, one
   descriptor of each type; the set; written with `WriteAccelerationStructure()` and `WriteImage()` in `GENERAL`.
7. `MakeRayTracingPipeline`: an `RtPipelineBuilder`; `AddShader()` of each of the five by `ShaderPath()`;
   `AddGeneralGroup()` of the camera, the sky and the shadow; `AddTriangleHitGroup()` of the floor and the ball.
8. Build it with `SetMaxRecursionDepth()` of `2u`, the set's [[layout]], and `AddPushConstantRange()` for
   `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`, 16 bytes from 0; moved into `rayTracing_`.

@rules
== The [[pipeline]]
the groups in the order camera, sky, shadow, floor, balls | the table's records name groups by these numbers (Step 11).
the shadow ray: `shadowed` set to 1 before it; the flags opaque, first hit and skip closest hit; miss index 1, payload location 1 | a ray that meets nothing runs `shadow.rmiss`, the only shader that says "lit". Measured with miss index 0: the shadow rays ran the sky shader, which wrote its colour into the shadow ray's payload, a number, so `shadowed` was not 0 afterwards and every point came out in shadow; three checks of the [[pipeline]]'s [[view]] and the tile's failed, 9 of 13 (run a13). A shader's incoming payload is the payload of the ray that ran it, whatever its location says, and "The ray payload for a shader invoked by a ray tracing command must be the same structure for all shader stages using the payload for that ray" (Vulkan-Docs 1.4.357, Interfaces, "Ray Tracing Pipeline Interface"). The layer did not report it, and the result is undefined: this is what this GPU drew. Measured without the first-hit flag, and without skip closest hit: all five stages passed (runs a17, a15). A shadow ray asks only whether something is there, so the first-hit flag saves work. Skip closest hit is more than a saving: without it the hit shaders run inside the shadow ray, with a colour for their payload where the ray's is a number (the same rule), and trace again from depth 2, one deeper than the [[pipeline]] was made for (the next rule). The layer reported neither, and this GPU drew the same picture. Both flags are checked only by reading.
a recursion depth of 2 | a hit shader traces from inside the camera's trace: the hit shaders run at depth 1 and the shadow ray's miss shader at depth 2 (Lesson 120, Step 13), and "Applications must not invoke a shader with a recursion depth greater than the value of maxPipelineRayRecursionDepth specified in the pipeline" (Vulkan-Docs 1.4.357, Ray Tracing). Measured with 1: all five stages passed, and the layer said nothing (run a14), as in Lesson 120. Checked only by reading it.
a push constant range of 16 bytes for the closest-hit stage | the hit shaders read the sun from it. Measured for the ray generation stage instead: the layer reported it at `vkCreateRayTracingPipelinesKHR`, "shader [VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR] is using push constants, but VkPipelineLayout ... doesn't set any with VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07987`), once for each hit shader. FRG's messenger lets the call go on: this GPU made the [[pipeline]] and drew three frames, and the framework's count of validation errors, 2, failed the run at its end, at stage 4 (run a16).
== The shaders
the camera, the sky, the floor's squares, the balls' colours and the sunlight exactly as the README gives them | the checks read the colours these numbers make, and Step 13's panel compares them with the inline [[view]]'s, which must do the same arithmetic.

@checks Still stage 3.

@hint
The payloads are declared by location: `rayPayloadEXT` in the shader that traces, `rayPayloadInEXT` in the one that
receives. `traceRayEXT`'s arguments, in order: the top level, the flags, the cull mask, the record offset, the record
stride, the miss index, the origin, tmin, the direction, tmax, and the payload's location. A ball's centre is
`gl_ObjectToWorldEXT[3]`. The trap: a closest-hit shader that traces must declare its own outgoing payload at a
location other than its incoming one.

@pseudo
camera.rgen: dir from gl_LaunchIDEXT and gl_LaunchSizeEXT, as the README
    traceRayEXT(scene, opaque, 0xFF, 0, 0, 0, kEye, 0.001, dir, 100, 0)
    imageStore(pipelineView, pixel, (colour, 1))
sky.rmiss:    colour = the sky of gl_WorldRayDirectionEXT
shadow.rmiss: shadowed = 0
Sunlight(point, normal), in each rchit:
    facing = dot(normal, toSun); if facing <= 0: return 0
    shadowed = 1
    traceRayEXT(scene, opaque | first hit | skip closest hit, 0xFF,
                0, 0, 1, point, 0.001, toSun, 100, 1)
    return facing if shadowed == 0, else 0
floor.rchit: point = origin + dir * gl_HitTEXT; base = its square
    colour = base * (0.25 + 0.75 * Sunlight(point, up))
ball.rchit:  normal = normalize(point - gl_ObjectToWorldEXT[3])
    base = kBalls[gl_InstanceCustomIndexEXT - 1]; colour as the floor

MakeRayTracingPipeline: rt.AddShader x 5; AddGeneralGroup camera, sky,
    shadow; AddTriangleHitGroup floor, ball
    return rt.SetMaxRecursionDepth(2).AddDescriptorSetLayout(set)
             .AddPushConstantRange(closest hit, 0, 16).Build(Device())

@mine

@seen Still stage 3. Setup now compiles the five shaders and builds the [[pipeline]]; nothing traces yet.

## Step 11 · The binding table, and the trace {think}

@job
`MakeTable`, a step of `Setup`: the shader binding table of one ray generation record, two miss records and two hit
records, laid out, checked and filled with Lesson 123's functions, and the four regions `vkCmdTraceRaysKHR` takes.
Then the frame: the [[pipeline]]'s [[view]] to `GENERAL`, the [[pipeline]] bound with the set and the sun pushed, one trace of
n by n rays, and the [[view]] copied onto the target's left half, over the strip's colour. Its result: the left [[view]] drawn.
A table that `ValidateSbt` or `FillSbt` refuses ends `Setup` with `InvalidArgument`. Logged:
`the binding table: B bytes; miss records at M, hit records at H, S bytes apart`.

@idea
1. **The table's plan.** `QuerySbtLimits` reads the device's handle size and alignments; `PlanSbt` lays out the four
   regions for 2 miss and 2 hit records ([Lesson 123](lesson:123#step-8), Steps 8 and 9). On this GPU: 160 bytes, the
   miss records from byte 32, the hit records from byte 96, 32 bytes apart.
2. **Each group's handle.** `vkGetRayTracingShaderGroupHandlesKHR`, through `Functions()`, copies the five groups'
   [[handles]], one after another, in group order: what each record starts with.
3. **A buffer on the base alignment.** Every region's address must be a multiple of `baseAlignment`. The buffer is made
   that much larger, and the table starts at its address rounded up with `AlignUp` ([Lesson 114](lesson:114#step-10),
   Step 10). `ValidateSbt` (Lesson 123, Step 10) checks the plan at that address.
4. **Filling.** `FillSbt` (Lesson 123, Step 11) writes the camera's handle into the ray generation record, the sky's and
   the shadow's into the two miss records, in that order, so that miss index 0 is the sky and 1 the shadow, and the
   floor's and the balls' into the two hit records, so that offset 0 is the floor and 1 the balls. Then `Flush`, and
   `StridedRegion` turns each planned region into what the trace takes.
5. **The trace, and the [[view]] onto the target.** The [[view]] to `GENERAL`; bind the [[pipeline]], the set at the ray
   tracing bind point, the sun; `vkCmdTraceRaysKHR` of n by n by 1. The [[view]] to `TRANSFER_SRC_OPTIMAL`, the target
   cleared as before, a barrier from the clear to the copy, and a blit of the [[view]] to the target's left half. Step 13
   replaces the copies with the panel's picture.

@plan
1. `Twins.hpp`: a function `MakeTable`; members `table_`, a buffer, and four `VkStridedDeviceAddressRegionKHR`,
   `raygenRegion_`, `missRegion_`, `hitRegion_` and `callableRegion_`.
2. `Setup`: a step for the binding table after the [[pipeline]]'s.
3. `MakeTable`: the limits by `QuerySbtLimits()`; the [[layout]] by `PlanSbt()` of 2, 2 and 0; a vector of `kGroups` times
   the handle size bytes, filled by `vkGetRayTracingShaderGroupHandlesKHR()` through
   `Core::Call()` of the call's name and a lambda that makes the call.
4. A `BufferBuilder()` buffer of the table's size plus `baseAlignment`, the usages
   `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, host-visible, into
   `table_`; its `DeviceAddress()`; the start, `AlignUp()` of it to `baseAlignment`.
5. `ValidateSbt()` of the [[layout]] at the start: its first problem ends it, `ErrorCode::InvalidArgument`.
6. `FillSbt()` into the mapped bytes from the start: `kRaygenGroup`; the miss groups `kSkyGroup` and `kShadowGroup`;
   the hit groups `kFloorGroup` and `kBallGroup`; no callables. Refused: `ErrorCode::InvalidArgument`. Then `Flush()`.
7. The four regions by `StridedRegion()`; the README's log line.
8. `ExecuteIteration`: the [[view]] to `GENERAL`; `Bind()` the [[pipeline]]; `vkCmdBindDescriptorSets()` at
   `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR`; `vkCmdPushConstants()` of `toSun_` for the closest-hit stage;
   `vkCmdTraceRaysKHR()`, an extension's command and so reached through `Functions()`, of the four regions and n, n, 1; the [[view]] to `TRANSFER_SRC_OPTIMAL`.
9. After the target's clear, a barrier from `VK_PIPELINE_STAGE_2_CLEAR_BIT` writes to `VK_PIPELINE_STAGE_2_BLIT_BIT`
   writes, and `vkCmdBlitImage()` of the [[view]] to the target from (0, 0), n by n, `VK_FILTER_NEAREST`.

@rules
the miss records in the order sky, shadow; the hit records in the order floor, balls | a ray's miss index and an [[instance]]'s offset count records in these regions. Measured with the miss records the other way round: the camera's rays ran the shadow's miss shader, which wrote its number, 0, into the camera's colour, and the shadow rays the sky's, which wrote a colour into the shadow ray's number; the sky came out black with cyan stripes and every point in shadow, 8 of 13 (run a12). Each shader took another ray's payload for its own, which the specification forbids (Step 10's rule on the shadow ray quotes it); the layer did not report it, and the result is undefined. With the hit records the other way round: 8 of 13 (run a11).
the table's start on a multiple of `baseAlignment`, and `ValidateSbt` before the trace | "pRayGenShaderBindingTable->deviceAddress must be a multiple of VkPhysicalDeviceRayTracingPipelinePropertiesKHR::shaderGroupBaseAlignment" (`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`). Lesson 123, Step 4 measured a table placed 16 bytes off.
the [[view]] in `GENERAL` while the shaders write it, then `TRANSFER_SRC_OPTIMAL` for the copy; the target in `TRANSFER_DST_OPTIMAL` | a storage image is written in `GENERAL`; a blit reads and writes in the transfer layouts. Step 13 replaces the copy. No run of Step 6 gets a layout wrong: not measured here.

@checks Still stage 3.

@hint
`std::span<std::byte>(start, layout.totalSize)` over the mapped memory from the start, `MappedData()` plus the start
less the address. `FillSbt` takes spans of group numbers: a `const uint32_t miss[] = {kSkyGroup, kShadowGroup};`
converts to one. The trace's last three arguments are the launch's width, height and depth.

@pseudo
limits = QuerySbtLimits(physical); layout = PlanSbt(limits, 2, 2, 0)
handles = kGroups * handleSize bytes
Core::Call("vkGetRayTracingShaderGroupHandlesKHR", a lambda returning
    vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, 0,
                                         kGroups, handles))
a failure: return it
table_ = BufferBuilder: totalSize + baseAlignment, SBT | address,
         host-visible
start = AlignUp(table_.DeviceAddress(), baseAlignment)
if ValidateSbt(layout, limits, start) not empty: Failed(...)
FillSbt(mapped from start, layout, limits, handles, raygen,
        {sky, shadow}, {floor, ball}, {}) or Failed(...)
Flush; the four regions = StridedRegion(layout.x, start)

each frame, after begin:
    view: UNDEFINED -> GENERAL
    bind pipeline, set (ray tracing), push toSun (closest hit)
    Functions().vkCmdTraceRaysKHR(regions, n, n, 1)
    view: GENERAL -> TRANSFER_SRC
    target: clear as before; barrier clear -> blit
    blit view -> target at (0, 0), n x n

@mine

@seen Still stage 3. The trace runs from now on, but `RunApps` does not run the app until the shader it checks exists.

## Step 12 · The inline way: one compute shader {think}

@job
`Source/Shaders/inline.comp`, new, the topic of this lesson: one compute shader that draws the same [[view]] as the five
shaders and the table, with ray queries. The app gives it the inline [[view]], binding 2 of the set, a compute
[[pipeline]] with the sun's push constants, and a dispatch of one invocation a pixel; its [[view]] is copied onto the
target's right half. Its result: two [[views]], side by side, that should be the same picture. Logged:
`two views of n x n: the trace n x n rays, the dispatch G x G groups of 8 x 8`.

@idea
1. **Every piece of the [[pipeline]] becomes a line of code.** The ray generation shader is `main`, one invocation a pixel
   instead of one a launch [[id]]. The camera's trace is a query, `rayQueryInitializeEXT`, walked by `rayQueryProceedEXT`
   until it returns false (Lesson 126, Step 11). The sky's miss record is the branch where the query committed nothing.
   The two hit records are a branch on the committed custom index: what the table chose by the offset, the shader
   chooses by the number the app gave each [[instance]] for it (Step 9). The shadow ray's miss shader and its payload
   are a function that returns a number: a second query, ended at its first hit, lit when it commits nothing. The
   figure of Step 1 is the same list, for Part 1's scene.
2. **The same arithmetic, to the last digit.** The panel (Step 13) compares the [[views]] pixel for pixel. The same rays
   against the same structures meet the same triangles; the same camera, the same tmin and tmax, the same colours,
   computed the same way, give the same bytes. A ball's centre is the committed object-to-world matrix's last column,
   as `gl_ObjectToWorldEXT[3]` was; the point is the eye plus the direction times the committed distance, as it was
   the ray's origin plus its direction times `gl_HitTEXT`.
3. **No recursion, no payloads.** The shadow query is asked from inside the floor's or the balls' branch like any other
   function call. Nothing is declared at a location; nothing has a depth.
4. **The app's side is small.** One more image, the inline [[view]]; binding 2, a storage image for the compute stage; a
   compute [[pipeline]] by `ComputePipelineBuilder` with the set's [[layout]] and the same 16 bytes of push constants, for
   the compute stage; `DispatchFor` of n by n in groups of 8 by 8, checked by `ValidateDispatch` against the
   device's limits, which `QueryComputeLimits` reads ([Lesson 55](lesson:55#step-9), Steps 9 to 11); in each frame the dispatch after the trace, and the [[view]] copied to the right half.

@plan
1. The shader's first lines as the README gives them: version 460, `GL_EXT_ray_query`, local size 8 by 8, the top
   level at binding 0, the inline [[view]] at binding 2 as `rgba8` `writeonly` `image2D`, the push block `Sun`.
2. The constants: the eye, the point looked at, the tangent `0.6`, the ambient `0.25`, the three balls' colours.
3. `Sunlight()`: the facing; 0 when not above 0; a query from the point towards the sun, the flags
   `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, `0xFF`, tmin `0.001`, tmax `100.0`; walked; the
   facing when `rayQueryGetIntersectionTypeEXT()` of the committed intersection is
   `gl_RayQueryCommittedIntersectionNoneEXT`, else 0.
4. `main`: the pixel from `gl_GlobalInvocationID`; one outside `imageSize()` returns; the direction as the README.
5. The camera's query, `gl_RayFlagsOpaqueEXT` only, tmin `0.001`, tmax `100.0`, walked.
6. Nothing committed: the sky. Otherwise the point, from `rayQueryGetIntersectionTEXT()`; the custom index from
   `rayQueryGetIntersectionInstanceCustomIndexEXT()`; 0, the floor's square and up; any other, `kBalls` at the index
   less 1 and the normal from `rayQueryGetIntersectionObjectToWorldEXT()`'s last column; each times
   0.25 plus 0.75 times the sunlight.
7. `imageStore()` of the colour, alpha 1.
8. The app: `inlineView_`, `inline_`, `inlineGroups_` and `MakeComputePipelines`; the [[view]] in `MakeResources`; binding
   2 in the set [[layout]], two storage images in the allocator, `WriteImage()` of binding 2; a step for the compute [[pipelines]]:
   `DispatchFor()`, `QueryComputeLimits()` of the device's `PhysicalHandle()`, `ValidateDispatch()` against those
   limits (a problem: `ErrorCode::NotSupported`), the [[pipeline]], the log line.
9. Each frame: both [[views]] to `GENERAL`; after the trace, bind the compute [[pipeline]] and the set, push `toSun_`,
   `vkCmdDispatch()`; both [[views]] to `TRANSFER_SRC_OPTIMAL`; a second blit, to (n, 0).

@rules
== The topic
the camera's query with `gl_RayFlagsOpaqueEXT` and no other flag, walked to the end | the closest hit, as the [[pipeline]]'s trace keeps it. Measured never walked: the query committed nothing and the whole [[view]] was sky, 60,220 pixels unlike the [[pipeline]]'s, 8 of 13 (run a02). Measured ended at its first hit: 5,726 pixels differed, the tile red, 12 of 13 (run a03); no check of the [[view]] itself saw it, the panel's comparison did.
the floor told from a ball by the committed custom index | stage 3: "The inline [[view]] tells the floor from a ball by the custom index" (run a01: read by the [[instance]]'s place, stage 3 stopped, 1 of 2 passing; the picture would have been the same, Step 9).
the shadow query from the point, tmin 0.001, walked, lit only when it commits nothing | the [[pipeline]]'s shadow ray. Measured from tmin 0: 24,918 pixels differed, the tile red (run a04): the query meets the [[surface]] it starts on, as Step 4 measured. Measured never walked: no shadows, 4,937 pixels differed, and the shadow check of the inline [[view]] failed, 11 of 13 (run a05). Without the first-hit flag: all five stages passed, 0 pixels differed (run a06): any hit means shadow, so the flag saves work and changes nothing.
a ball's normal from its centre, the committed object-to-world matrix's last column | measured with the floor's normal, up: the balls lit from above, 5,159 pixels differed, 10 of 13 (run a07).
== The app's side
binding 2 the inline [[view]], storage image, compute; a compute [[pipeline]] with 16 bytes of push constants for the compute stage; `DispatchFor` n by n in groups of 8 by 8 | the shader's declarations; 320 is a multiple of 8, so no invocation is outside the [[view]] at the checks' size, and the test in the shader is checked only by reading it.

@checks

@hint
`rayQueryGetIntersectionObjectToWorldEXT(camera, true)` is a `mat4x3`; `[3]` is its last column.
`rayQueryGetIntersectionInstanceCustomIndexEXT` returns an `int`. A `rayQueryEXT` is a local variable: `Sunlight`
declares its own. The trap: the sky's branch must not read anything of a hit, since there is none.

@pseudo
Sunlight(point, normal):
    facing = dot(normal, toSun); if facing <= 0: return 0
    rayQueryInitializeEXT(shadow, scene, opaque | first hit, 0xFF,
                          point, 0.001, toSun, 100)
    while rayQueryProceedEXT(shadow): nothing
    return facing if committed type is none, else 0

main:
    pixel = global id .xy; if outside imageSize(inlineView): return
    dir: as camera.rgen
    rayQueryInitializeEXT(camera, scene, opaque, 0xFF, kEye, 0.001,
                          dir, 100); while Proceed(camera): nothing
    if committed type is none: colour = the sky of dir
    else:
        point = kEye + dir * committed t
        index = committed custom index
        if index == 0: base = the square; normal = up
        else: base = kBalls[index - 1]
              normal = normalize(point - committed object-to-world[3])
        colour = base * (0.25 + 0.75 * Sunlight(point, normal))
    imageStore(inlineView, pixel, (colour, 1))

@mine

@seen Stage 3 passes, and from here on the app runs. The two [[views]] are side by side, and every check of both passes;
the strip is still one colour, so the tile and the two bars fail.

## Step 13 · The panel: the views compared, and the picture {think}

@job
`Source/Shaders/panel.comp`, new, and the app's picture: one compute shader, dispatched over the whole target, that
copies the two [[views]] side by side, compares each pixel of one with the same pixel of the other and counts those that
differ, and draws the strip under them: the two bars, empty for now, and the tile, which shows the **last frame's**
count, green for 0. The app gives it the picture, binding 3, and the count, binding 4, a host-visible buffer cleared
each frame and read by the CPU at the start of the next. The [[views]] are no longer copied: the picture is blitted
whole. Logged each frame after the first: `N pixels differ`.

@idea
1. **A check made visible.** Whether the two ways agree is not in either [[view]]: it is a number, the count of pixels that
   differ. The panel counts it on the GPU, one `atomicAdd` for each differing pixel, and the CPU reads it after the
   frame. A number read after the frame can only be drawn in a later frame, so the tile shows the last frame's count,
   passed back as push constants; before the first count it is track grey, the grey of a bar's empty background (its track).
2. **When to read.** The framework waits for each frame's fence before the next frame begins (one frame in
   flight, [Lesson 37](lesson:37#step-16), Step 16). So at the start of `ExecuteIteration`, before this frame clears the count, the last frame's count is
   final: `Invalidate` the buffer ([Lesson 16](lesson:16#step-13), Step 13) and read it. A barrier for the host to
   read it, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), is recorded after the panel.
3. **A barrier between the ways and the panel.** The panel reads both [[views]]; the trace wrote one at the ray tracing
   shader stage and the dispatch the other at the compute shader stage. One memory barrier from both stages' storage
   writes to the compute shader's reads and writes, before the panel. And one from the fill of the count, a clear, to
   the compute shader, before anything counts.
4. **Three images, in their places.** The [[views]] are only storage images now, read by the panel; the picture is
   storage and transfer source, blitted onto the target pixel for pixel. Why not let the panel write the target: with
   `--window` the target is a swapchain image, made without storage usage ([Lesson 37](lesson:37#step-16), Step 16).

@plan
1. `panel.comp`, as the README gives its first lines: the two [[views]] `readonly`, the picture `writeonly`, the count's
   buffer, the push block `Panel`; the colours of the strip.
2. A function `Bar()`: track for kind 0, red for kind 2, for kind 1 its colour for as many pixels as the share of the
   length, at least 4, and track after.
3. `main`: outside the picture, return. Over the [[views]]' rows: in the left half, load both [[views]]' pixel, `atomicAdd()`
   1 when they differ, store the [[pipeline]]'s; in the right half, store the inline [[view]]'s pixel n to the left; return.
4. Under them: the bars' and the tile's rectangles as the README gives them, each from `Bar()` or the last count;
   elsewhere the strip's colour; `imageStore()`.
5. `Twins.hpp`: the struct `Panel` of the push block; members `picture_`, `differing_`, `panel_`, `panelGroups_`,
   `pending_` and `shown_`; a function `ReadLastFrame`.
6. `MakeResources`: the [[views]] without the transfer usage; the picture; the count, a `HostBuffer()` of one zero with
   the usages `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`; bindings 3 and 4, binding 1
   for the compute stage as well; three images and one buffer in the allocator.
7. `MakeComputePipelines`: the panel's groups over the target; both dispatches validated; the panel's [[pipeline]] with
   20 bytes of push constants.
8. `ReadLastFrame`: `Invalidate()` the count, copy it out, keep it in `shown_`, log it. `ExecuteIteration`: if
   `pending_`, `ReadLastFrame()` first; the fill and its barrier; the three images to `GENERAL`; after the dispatch,
   the barrier from both ways, the panel and its dispatch, the host read barrier, the picture to
   `TRANSFER_SRC_OPTIMAL`; one blit of the picture over the target; `pending_` set before the submit.

@rules
== The comparison
each pixel of the [[pipeline]]'s [[view]] compared with the same pixel of the inline [[view]], every difference counted with `atomicAdd`, the count cleared every frame | "The two [[views]] are the same, pixel for pixel" reads the tile. Every mistake of runs a02 to a05, a07 and a10 to a13 changed one [[view]] and not the other, and turned the tile red. Measured comparing the [[pipeline]]'s [[view]] with itself: all five stages passed (run a09), since the [[views]] are the same here anyway: checked only by reading it.
the count read at the start of the next frame, after `Invalidate`, before this frame clears it | the framework waited for the last frame's fence, so its count is final; read later, this frame's fill has cleared it. No run of Step 6 reads it elsewhere: checked only by reading it.
== The barriers
a barrier from the ray tracing and compute shader stages' storage writes to the compute shader's reads and writes, before the panel | measured without it: "READ_AFTER_WRITE hazard detected" at the panel's dispatch, on both [[views]], stage 4 (run a08).
a barrier from the count's fill to the compute shader; a host read barrier after the panel | the fill is a clear the panel's atomics must follow, and the CPU reads what the panel wrote. No run of Step 6 leaves either out: not measured here.

@checks

@hint
`imageLoad` of an `rgba8` image gives a `vec4`; two `vec4`s compare with `!=`, true when any component differs. The
push block's C++ struct has the same five members of 4 bytes, 20 bytes; `vkCmdPushConstants` takes `sizeof(Panel)`.
The trap: the tile shows the last frame's count, so a run of one frame never shows green.

@pseudo
panel main:
    pixel, size = imageSize(picture), n = imageSize(pipelineView).x
    if pixel outside size: return
    if pixel.y < n:
        if pixel.x < n:
            a = imageLoad(pipelineView, pixel)
            if a != imageLoad(inlineView, pixel):
                atomicAdd(differing.pixels, 1)
            imageStore(picture, pixel, a)
        else: imageStore(picture, pixel,
                         imageLoad(inlineView, pixel - (n, 0)))
        return
    x = pixel.x - 16; y = pixel.y - n; length = size.x - 160
    the pipeline's bar, the inline bar, the tile; else the strip's colour

ExecuteIteration: if pending_: ReadLastFrame()
    fill the count 0; barrier clear -> compute
    the three images UNDEFINED -> GENERAL; trace; dispatch
    barrier ray tracing + compute writes -> compute reads and writes
    the panel: bind, set, push shown_, dispatch
    host read barrier; picture -> TRANSFER_SRC; blit over the target
    pending_ = true; submit

@mine

@seen The picture is the finished one but for the bars, which are empty track: there are no times yet. The tile is
green from the second frame on: every pixel of the two [[views]] was the same. 11 of 13: both bars' checks fail.

## Step 14 · Both ways timed {think}

@job
A `GpuTimer` of three regions ([Lesson 80](lesson:80)): region 0 the whole frame, region 1 the [[pipeline]]'s trace,
region 2 the inline dispatch, reset and written in every frame's command buffer, and read at the start of the next,
with the count. A way's time is drawn as its bar's share of the longer of the two, in its colour; a time that is not a
time, red. Logged each frame after the first: `the pipeline T ms, inline T ms; N pixels differ`. Its result: the
finished app.

@idea
1. **The device's timer.** `QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) of the GPU and the
   graphics queue's family: on this GPU 1 ns a tick and 64 valid bits, so every timestamp can be written and none
   wraps in a frame. `GpuTimer::Create` (Step 9) makes a pool of two queries a region.
2. **Reset, then regions.** `Reset` first in the command buffer, since a query must be reset before every write; then
   `Begin` and `End` around each piece of work: region 1 around `vkCmdTraceRaysKHR`, region 2 around `vkCmdDispatch`,
   region 0 around everything, its `End` last.
3. **Read when the work has run.** At the start of the next frame, the fence of the last one has been waited for:
   `Read` (Lesson 80, Step 10) gives each region's nanoseconds, or nothing for a region whose queries are not both
   available.
4. **A time is checked before it is believed.** `ValidateTimings` (Lesson 80, Step 11) says when a region is not a
   duration or is longer than the frame that holds it: a region ended before it began wraps round to a huge number.
   Only a region that came back and passed is a time, kind 1; anything else is no time, kind 2, a red bar.
5. **What the bars say, and do not.** Each bar is its way's share of the longer of the two times. On this GPU a CPU runs
   both, and the times change from frame to frame and run to run (Step 3): the bars show the measurement working, not
   which way is faster on yours. No check reads a length, only the colour at each bar's foot.

@plan
1. `Twins.hpp`: include `Profiling/Timestamps.hpp`; a member `timer_`, an `std::optional` of `Profiling::GpuTimer`; a
   function `MakeTimer`.
2. `Twins.cpp`: a helper `Milliseconds()` that writes nanoseconds as milliseconds with three decimals.
3. A step `"timer"`: `QueryTimestampProperties()` of the GPU and the graphics queue's `FamilyIndex()`, or its
   error; the README's log line; `GpuTimer::Create()` of 3 regions into `timer_`.
4. `ReadLastFrame`, first: `Read()` the timer, or its error. The frame's region and the two ways' regions.
5. For each way: its time stays only if it came back, the frame's came back, and `ValidateTimings()` of it inside the
   frame is empty. The longer of the two; each kind, 1 or 2; each share, the time over the longer, or 1.
6. Then the count, as before, and one log line of both times (the words no time for none) and the count.
7. `ExecuteIteration`, after `vkBeginCommandBuffer()`: `Reset()`, `Begin()` of 0. `Begin()` of 1 before the
   [[pipeline]] is bound, `End()` of 1 after the trace; `Begin()` of 2 before the compute [[pipeline]] is bound,
   `End()` of 2 after the dispatch; `End()` of 0 after the target's last transition.

@rules
== The timer
`Reset` before any `Begin` or `End` in the command buffer | "All queries used by the command must be unavailable" (`VUID-vkCmdWriteTimestamp2-None-03864`). Measured without it: the layer reported "query not reset" for each of the six queries, and the framework counted those 6 errors; the run ended with no times logged and no capture, and failed at stage 4 (run a20).
region 1 begun before the trace and ended after it; region 2 likewise around the dispatch | measured with region 1's `End` before its `Begin`: the difference of the two timestamps wrapped to a huge number (run a22 logs it), `ValidateTimings` reports such a region as longer than the frame containing it, and the upper bar was red, 12 of 13 (run a18). With region 2 never ended: its second query never came back, the lower bar red (run a19).
region 0 around the whole frame, ended last | each way's time is checked inside it. Measured never ended: both bars red, 11 of 13 (run a21).
== The reading
read at the start of the next frame; a time only when both queries came back and `ValidateTimings` says nothing | measured with region 1 reversed and `ValidateTimings` left out: the log said `the pipeline 18446744073689.633 ms`, the wrapped difference, and the inline bar, a share of that, shrank to its least, 4 pixels: "The inline dispatch was timed" failed, 12 of 13 (run a22).

@checks

@hint
`Read()` gives a vector of `std::optional<double>`, one a region, in nanoseconds. `ValidateTimings` takes a vector of
`TimedRegion`, a name and nanoseconds, and the frame's nanoseconds; empty means fine. `std::optional::value_or(0.0)`
gives 0 for a way with no time when taking the longer.

@pseudo
MakeTimer:
    props = QueryTimestampProperties(physical, graphics family)
    log "the timer: ..."; timer_ = GpuTimer::Create(Device(), 3, props)

ReadLastFrame, first:
    times = timer_.Read(); frame = times[0]
    took = {times[1], times[2]}
    for each k: if took[k] and (no frame or
                   ValidateTimings({{name, took[k]}}, frame) not empty):
                    took[k] = none
    longest = max of took, 0 for none
    kinds: 1 if a time, else 2; shares: time / longest, else 1
    then the count; log "the pipeline ..., inline ...; N pixels differ"

ExecuteIteration: Reset; Begin 0 ... Begin 1, trace, End 1;
    Begin 2, dispatch, End 2 ... End 0 after the target's last move

@mine

@seen All five stages pass, 13 of 13. Both bars are drawn; their lengths are this run's times and change from run to
run.

## Step 15 · App B: the app, and subgroups that can vote {think}

@job
The three C++ files of App B in a first form that runs: `main.cpp`, `Divergence.hpp` and `Divergence.cpp`. The class
`Apps::Divergence` checks the target is square, with a width that is a multiple of 16; makes a device that can build
acceleration structures and ask ray queries; and asks the GPU what its subgroups can do, refusing one whose compute
shaders cannot take a ballot. Each frame clears the target to magenta, the colour Step 18 gives a pixel no ray wrote.
Logged: `subgroups: N lanes`. A size that does not fit ends `Setup` with `InvalidArgument`; a GPU without ballots in
compute shaders, `NotSupported`.

@idea
1. **The [[layout]].** The upper half of the target holds the two pictures, each half its width and square; the lower
   half the two heat maps. So the target is square, and each picture's side a multiple of 8, the group's.
2. **The device, as Lesson 126's App A.** Compute; the extensions for structures and queries and the one they require;
   `accelerationStructure`, `rayQuery`, `bufferDeviceAddress`. No [[pipeline]] extension: this app is inline only.
3. **Ask before you vote.** A ballot is a subgroup operation of the ballot class; a GPU says which classes its
   subgroups have, and in which stages, in `VkPhysicalDeviceSubgroupProperties`, chained behind
   `VkPhysicalDeviceProperties2` as [Lesson 126](lesson:126#step-15), Step 15, chained it
   ([Lesson 63](lesson:63#step-9), Step 9, asked the same question through `DescribePhysicalDevice`). `SubgroupOps::FromMask` turns
   its mask into a set whose `Contains` says whether every bit asked for is there. The size is logged: 8 lanes here.
4. **A frame of one colour**, as App A's Step 8, in magenta.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Divergence.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Divergence`.
2. `Divergence.hpp`: the class `Divergence`, final, in the namespace `Apps`, derived from `FRG::Framework::App`; a
   constructor, `Setup`, `ExecuteIteration`; private: `AskSubgroups` and `view_`, a `uint32_t`.
3. `Divergence.cpp`: the constructor passes `"Divergence"` and a one-line brief. In an unnamed namespace `kGroup`,
   `8u`, and `kHole`, a `VkClearColorValue` of `1.f`, `0.f`, `1.f` and `1.f`.
4. `Setup`: `RunSteps()` of three steps. `"layout"`: a width not a multiple of twice `kGroup`, or a height that is not
   the width, ends it with `ErrorCode::InvalidArgument`; otherwise `view_` is half the width.
5. `"device"`: as Lesson 126's App A: `ComputeOperations()`, the three extensions, the three features, `CreateDevice()`.
6. `"subgroups"`: `AskSubgroups()`: a `VkPhysicalDeviceSubgroupProperties` linked by `LinkExtensionStructs()` behind a
   `VkPhysicalDeviceProperties2`; `vkGetPhysicalDeviceProperties2()`; no `VK_SHADER_STAGE_COMPUTE_BIT` in its stages,
   or `SubgroupOps::FromMask()` of its operations not `Contains()` basic and ballot: `ErrorCode::NotSupported`.
   Log the size.
7. `ExecuteIteration`: as App A's Step 8, with `kHole`.

@rules
a square target with a side a multiple of 16, or `InvalidArgument` before the device | the pictures and the heat maps share it in four quarters, each a multiple of the group's 8. Checked only by reading it: the checks run at 512 by 512.
a GPU whose compute shaders have the subgroup operations basic and ballot, or `NotSupported` | the shader takes ballots and elects a lane. The course's GPU has both in compute shaders (`vulkaninfo`), so the refusal is checked only by reading it.
the three extensions and the three features | as Lesson 126's App A, which measured `rayQuery` left out: stage 4 (its run a19).

@checks Stage 3 first looks for `Source/Shaders/divergence.comp`, which Step 18 writes: no check is read until then.

@hint
Lesson 126's App B asked for subgroups the same way, with arithmetic where this asks for ballot:
`Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot`. The trap: compare with `Contains`, not `==`: a GPU with
more operations than asked is fine.

@pseudo
Setup: RunSteps("Setup", {
    "layout": if width % 16 != 0 or height != width:
                  Failed(InvalidArgument, ...); view_ = width / 2
    "device": as Lesson 126's App A
    "subgroups": AskSubgroups() })

AskSubgroups:
    subgroups = VkPhysicalDeviceSubgroupProperties
    properties2.pNext = LinkExtensionStructs({&subgroups})
    vkGetPhysicalDeviceProperties2(physical, &properties2)
    if no compute stage, or not FromMask(ops).Contains(Basic | Ballot):
        Failed(NotSupported, ...)
    log "subgroups: N lanes"

ExecuteIteration: as App A's Step 8, cleared to kHole

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/divergence.comp`, which Step 18
writes.

## Step 16 · The scene {quick}

@job
A step of `Setup`, `"scene"`, and `BuildScene`: the floor and the three balls of the README's table, built as App A's
Step 9, with only custom indices: 0 the floor, 1 the matte ball, 2 the striped, 3 the mirror. The shader turns each into
a branch, the custom index plus 1, and the sky is branch 0. Logged:
`the scene: a floor and 3 balls, a top level of 712 bytes`.

@idea
1. **The same function as App A's.** Two bottom levels by one lambda, four records by another, one top level.
2. **Only one number an [[instance]].** There is no [[pipeline]] here and so no binding table offset to set: every
   choice is the shader's, by the custom index.

@plan
1. `Divergence.hpp`: `BuildScene`; `floor_`, `ball_` and `scene_`, `std::optional`s of
   `RayTracing::AccelerationStructure`.
2. `Divergence.cpp`: a `BallDesc` and the README's three balls, `kBalls`.
3. A step `"scene"`; `BuildScene` as App A's (Step 9), without the binding table offsets: the floor scaled by `12.f`,
   custom index 0; ball k scaled by its radius, then [[moved]] to its centre, custom index k plus 1; the log line.

@rules
the floor's custom index 0 and the balls' 1, 2 and 3 in the README's order | the shader's branches: 1 the floor, 2 matte, 3 striped, 4 mirror. The checks read each ball's colour where it stands.

@checks Still stage 3.

@hint
Copy App A's `BuildScene` and leave out `sbtOffset`, which then stays 0.

@pseudo
as App A's Step 9, with add(place, customIndex, mesh) and no record

@mine

@seen Still stage 3.

## Step 17 · The shuffle {quick}

@job
A step of `Setup`, `"shuffle"`, and `MakeShuffle`: the list of every ray of one picture, 0 to n² - 1, put in an order by
`Common::CpuRandom` seeded with `--seed` (default 127), with Fisher and Yates' method, and kept in a host-visible storage
buffer for the shader. Logged: `the shuffle: 65536 rays, seed 127; the first lane traces ray 17692`.

@idea
1. **Every ray exactly once.** The right half must trace the same rays as the left, only dealt to other lanes: a
   permutation of 0 to n² - 1. Then every pixel of the right picture is written exactly once (Step 18).
2. **Fisher and Yates.** Start from 0, 1, 2 and so on; for each place `i` from the last down to 1, swap it with a place
   chosen from 0 to `i`, `Below(i + 1)`. Every order comes out equally likely. Choosing from 0 to `i - 1` instead
   (Sattolo's method) never leaves a ray in its own place; choosing from all places at every step favours some orders
   over others. Both are still permutations: the picture cannot tell them apart (runs b11 and b13 pass), but they are
   not the README's shuffle.
3. **Repeatable random numbers.** `Common::CpuRandom` is PCG32: the same seed gives the same numbers on every machine
   and compiler, unlike the standard library's distributions, whose output the C++ standard leaves to each library (`Common/CpuRandom.hpp` says so of `std::uniform_real_distribution`). `Below`
   gives a whole number under its bound without the bias of `Next() % bound`. The GPU's random numbers are Lesson 139's.
4. **An option.** `--seed`, a `uint32_t`, declared in the constructor with `AddOption`.

@plan
1. `Divergence.hpp`: `MakeShuffle`; `seed_`, a `uint32_t`, `127u`; `shuffle_`, an `std::optional` of
   `Resources::Buffer`.
2. The constructor: `AddOption()` of `"seed"`.
3. A step `"shuffle"`. `MakeShuffle`: a vector of `view_` times `view_` `uint32_t`, filled with `std::iota()` from 0.
4. A `Common::CpuRandom` of `seed_`; for `i` from the last index down to 1, `std::swap()` of the entries at `i` and at
   `Below()` of one more than `i`.
5. Log the README's line; a `HostBuffer()` of the vector, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named
   `"shuffle"`, moved into `shuffle_`.

@rules
the shuffle a permutation of every ray | each ray traced once, each pixel of the right picture written once. Measured with each lane's ray drawn at random, with repeats: magenta holes, and "Shuffled: every pixel is written once" failed, 8 of 9 (run b12).
Fisher and Yates' method with `Below(i + 1)`, from the last place down | the README's shuffle, each order equally likely. Measured with `Below(i)`, and with every place swapped with any place from the first up: all five stages passed (runs b11 and b13): the picture shows only that every ray is there. Checked only by reading it.
`Common::CpuRandom` of the seed | the same shuffle on every machine; the log's first lane, ray 17692 with seed 127, is how to compare.

@checks Still stage 3.

@hint
`std::iota(rays.begin(), rays.end(), 0u)` writes 0, 1, 2 and so on. A loop counting down with an unsigned index:
`for (uint32_t i = count - 1u; i > 0u; --i)`, where count is the number of rays, n². The trap: `Below(i)`, not `Below(i + 1)`, quietly makes another shuffle.

@pseudo
rays = 0, 1, ..., view² - 1
random = CpuRandom(seed_)
for i from view² - 1 down to 1: swap(rays[i], rays[random.Below(i + 1)])
log "the shuffle: ... the first lane traces ray rays[0]"
shuffle_ = HostBuffer(rays, storage buffer, "shuffle")

@mine

@seen Still stage 3. The new step runs first at Step 19; its log line is then in `Output/RunApps/Divergence.log`.

## Step 18 · The shader: every lane its ray, every ray its branch {think}

@job
`Source/Shaders/divergence.comp`, new, in its first form, and what the app needs to run it. One invocation a lane,
both halves in one dispatch of 2n by n: a lane of the left half traces the ray through its own pixel, one of the right
half the ray the shuffle gives it; each walks a query, turns what it committed into a branch, and the branch, a
`switch`, colours it. The colour goes to the ray's own pixel, in the lane's half. The app gives it a picture of its own,
cleared to magenta every frame, the set of three bindings, and the dispatch; the picture is blitted onto the target.
Logged: `the dispatch: 64 x 32 groups of 8 x 8, 131072 rays`. The vote is Step 19's.

@idea
1. **A lane, a ray, a pixel.** Lane (x, y), x from 0 to 2n - 1: its side is 0 below n, 1 from n on; its own place in
   its half is (x - side n, y). Its ray: on the left, the one through that place, `y n + x`; on the right, the shuffle's
   entry there. The ray's own pixel is (ray % n, ray / n), its **home**.
2. **The camera, built as App A's**, with its own numbers (eye (0, 1.0, 3.6) and tangent 0.55, for App A's (0, 1.3, 4.0) and 0.6) through the home pixel's centre: so a shuffled lane
   traces exactly the ray the left half traces for that pixel.
3. **Branches, not records.** Committed nothing: branch 0, the sky. Otherwise the custom index plus 1: the floor, the
   matte ball, the striped ball, the mirror. A `switch` runs one case for each lane. The mirror's case asks a second
   query along the [[reflection]], the costly branch: a lane there keeps its subgroup waiting.
4. **Stored at home.** The colour goes to the home pixel, [[moved]] n to the right on the right half. Every ray is traced
   once (Step 17), so every pixel of the right picture is written once, and it comes out the left picture again: a
   check of the shuffle and of the store at once. The picture is cleared to magenta first, so a pixel no ray wrote
   shows.
5. **The app's side.** The picture: the target's size, storage, transfer source and transfer destination (for the
   clear). The set: 0 the top level, 1 the picture, 2 the shuffle. The clear, then a barrier from it to the compute
   shader, the picture to `GENERAL`, the dispatch, the picture to `TRANSFER_SRC_OPTIMAL`, the blit.

@plan
1. The shader's first lines as the README gives them, without the ballot's extension and the counts for now: version
   460, `GL_EXT_ray_query`, local size 8 by 8; the top level at binding 0, the picture at 1, the shuffle at 2.
2. The constants: eye, point looked at, tangent, light; functions `Sky()`, `Checker()` and `Lambert()` as the README.
3. `main`: the lane, `view` half the picture's width, the side, the own place, the ray, the home.
4. The direction through the home pixel; the camera's query, `gl_RayFlagsOpaqueEXT`, `0xFF`, tmin `0.001`, tmax
   `100.0`, walked; the branch: 0 for none committed, else `rayQueryGetIntersectionInstanceCustomIndexEXT()` plus 1.
5. The point and, for a ball, the normal from the committed object-to-world matrix's last column; a `switch` on the
   branch with the README's five cases, the mirror's with its own query from the point along `reflect()`.
6. `imageStore()` of the colour at home plus the side times n in x.
7. The app: `MakeResources` (the picture; the set layout of three bindings; an allocator of one acceleration structure,
   one storage image and one storage buffer; the set written), `MakePipeline` (`DispatchFor()` of the target's width by
   n, `ValidateDispatch()` against `QueryComputeLimits()` of the device's `PhysicalHandle()`, the log line, the compute [[pipeline]]); two steps, `"resources"` and `"pipeline"`.
8. `ExecuteIteration`: the picture to `TRANSFER_DST_OPTIMAL`, cleared to `kHole`; a barrier from the clear to the
   compute shader's reads and writes; the picture to `GENERAL`; bind, set, `vkCmdDispatch()`; the picture to
   `TRANSFER_SRC_OPTIMAL`; the target and the blit, as App A's Step 13.

@rules
== The rays
a shuffled lane traces the shuffle's ray, through the ray's own pixel, and stores at that pixel in its half | the right picture is the left one again. Measured storing at the lane's own pixel: the right half confetti, and "Shuffled: each colour goes to its own ray's pixel" failed, 8 of 9 (run b02). Its mean did not move: the same colours, in other places. Measured never reading the shuffle: the right half traced its own pixels, and its heat map came out as dark as the left (run b03, Step 19).
the camera's query walked to the end; every query walked | stage 3: "Each ray query is walked through the scene" (run b01).
the mirror's query from the point with tmin 0.001 | measured from 0: "In order: the mirror ball shows the sky" failed, and the right half's mean left its range, 7 of 9 (run b04).
== The frame
the picture cleared to magenta, then a barrier from the clear to the compute shader | a pixel no ray wrote shows magenta (run b12). Step 19 adds the counts, cleared by the same kind of command.

@checks

@hint
`int(ray) % view` and `int(ray) / view` give the home pixel. `reflect(dir, normal)` is GLSL's. `switch (branch)` on a
`uint` takes `case 0u:`; the mirror's case declares its own `rayQueryEXT` inside braces. The trap: the camera ray goes
through the home pixel, not the lane's.

@pseudo
main:
    lane = global id .xy; view = imageSize(picture).x / 2
    side = 1 if lane.x >= view else 0; own = (lane.x - side * view, lane.y)
    ray = own.y * view + own.x on the left, shuffle.rays[that] on the right
    home = (ray % view, ray / view); dir through home, as App A
    camera query, opaque, walked; branch = 0, or custom index + 1
    point = kEye + dir * t; normal from the ball's centre (branch >= 2)
    switch branch: sky, checker, matte, stripes, mirror (second query)
    imageStore(picture, home + (side * view, 0), (colour, 1))

ExecuteIteration: picture -> TRANSFER_DST; clear kHole; barrier clear ->
    compute; picture -> GENERAL; bind, set, dispatch 2n x n;
    picture -> TRANSFER_SRC; blit onto the target as before

@mine

@seen Stage 3 runs and stops: the shader takes no ballot yet, and two of its three checks, the ballot and its count,
fail. The app does not run.

## Step 19 · The vote: how many branches each subgroup takes {think}

@job
`divergence.comp` again: before the `switch`, where every lane of the subgroup still is, one ballot for each branch;
the number of branches whose ballot has a bit set is what the subgroup takes. Each lane draws it under its half, at its
own place, in the heat map's colours; one lane of each subgroup adds it, and 1, to its half's counts with `atomicAdd`.
The app gives the counts, binding 3, clears them each frame, and logs them in `Cleanup`:
`in order: S subgroups took B branches, M each` and `shuffled: ...`.

@idea
1. **A ballot is the whole subgroup's answer.** `subgroupBallot(branch == b)` gives every lane the same mask, a bit for
   each lane whose branch is b ([Lesson 63](lesson:63#step-1), Step 1). The subgroup takes branch b when any bit is
   set: `subgroupBallotBitCount` of the mask above 0. Five ballots, one for each branch, and `taken` counts those that
   are set.
2. **Before anyone branches.** A ballot counts only the lanes that take part in it. Taken inside the `switch`, each
   case's ballot would see only the lanes in that case, and every subgroup would count one branch: the figure of Step 5
   is the vote, before the parting.
3. **Drawn where the lane is.** The heat map is the lane's own place, not its ray's: under the left picture, the lanes
   in order; under the right, the shuffled lanes. A subgroup here is 8 lanes, a row of 8 pixels: a short streak of one
   colour. The colours rise in brightness from 1 branch to 5, so the checks' bright-side ranges are meant to allow a GPU of 32
   or 64 lanes, which counts more lanes at once (only 8 lanes were run, Step 20).
4. **One lane adds.** Every lane holds the same `taken`; `subgroupElect` picks one to add it, and 1 for the subgroup,
   to its half's two counts. The counts are cleared by `vkCmdFillBuffer` each frame, with a barrier to the compute
   shader; after the frame, `Cleanup` reads them (the framework waited for the last frame) and logs the mean of each
   half: 1.04 in order, 2.93 shuffled, on the course's GPU.

@figure lanes

@plan
1. The ballot's extension, `GL_KHR_shader_subgroup_ballot`; the counts at binding 3 as the README gives them;
   `kBranches`, `5u`, and the README's five heat colours, `kHeat`.
2. After the branch is known and before the `switch`: `taken` from 0; for each b below `kBranches`, if
   `subgroupBallotBitCount()` of `subgroupBallot()` of the branch equal to b is above 0, one more.
3. `imageStore()` of `kHeat` at `taken` less 1, at the lane [[moved]] down by n.
4. If `subgroupElect()`: `atomicAdd()` of `taken` to the branches of the lane's side, and of 1 to its subgroups.
5. The app: `counts_`, a `HostBuffer()` of four zeros, usages `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and
   `VK_BUFFER_USAGE_TRANSFER_DST_BIT`; binding 3, a second storage buffer in the allocator; `WriteBuffer()` of it.
6. `ExecuteIteration`: `vkCmdFillBuffer()` of the counts with 0 before the clear; the same barrier after the clear
   covers both; after the dispatch, `RecordHostReadBarrier()` for the compute shader's writes.
7. `Cleanup`: nothing if there are no counts yet; `Invalidate()`; copy the four numbers out; for each half, the log
   line with the mean to two places.

@rules
== The vote
one `subgroupBallot` for each branch and `subgroupBallotBitCount` of each, in every lane, before the `switch` | stage 3 looks for both ("The subgroup votes with a ballot", "The votes are counted"); measured with each lane counting only its own branch, stage 3 stopped (run b07). Measured with the ballots inside the branches: every subgroup counted 1, the log said 1.00, and "Shuffled, the subgroups take many branches" failed, 8 of 9 (run b05). Measured with `subgroupBallotInclusiveBitCount`, which counts only the lanes up to the one asking: the elected lane, the first, counted 1 every time, and the same check failed, 8 of 9 (run b06).
the heat map at the lane's own place, `kHeat` at `taken` less 1 | the checks read the lower halves: a subgroup of open sky takes one branch, in order nearly all take one, shuffled most take two or more.
== The counts
one lane of each subgroup adds, `subgroupElect` | measured with every lane adding: all five stages passed, and the log counted 65,536 subgroups, 8 times too many (run b08): no check reads the counts, so this is checked only by reading it, and by the log.
the counts filled with 0 before the dispatch, a barrier from the fill and the clear to the compute shader | measured without the barrier: "READ_AFTER_WRITE hazard detected" on the counts, stage 4 (run b09).
read in `Cleanup` after `Invalidate` | the framework waited for the last frame's fence; `Cleanup` also runs after a `Setup` that failed, before there are counts. No run of Step 6 reads them elsewhere: checked only by reading it.

@checks

@hint
`subgroupBallot` returns a `uvec4`; `subgroupBallotBitCount` takes it and returns a `uint`. The trap: no `return` and no
branch between the query and the vote, so that every lane of the subgroup takes part in every ballot.

@pseudo
#extension GL_KHR_shader_subgroup_ballot : require
the counts at binding 3; kBranches = 5; kHeat[5]

after the branch is known, before the switch:
    taken = 0
    for b in 0 .. 4:
        if subgroupBallotBitCount(subgroupBallot(branch == b)) > 0:
            taken += 1
    imageStore(picture, lane + (0, view), (kHeat[taken - 1], 1))
    if subgroupElect():
        atomicAdd(counts.branches[side], taken)
        atomicAdd(counts.subgroups[side], 1)

Cleanup: if no counts_: Ok; Invalidate; c = the four numbers
    for each half: log "<name>: c[2+h] subgroups took c[h] branches,
                        c[h] / c[2+h] each"

@mine

@seen All five stages pass, 9 of 9. The left heat map is dark blue with thin streaks along the balls' edges; the right
one is confetti of purple, red, orange and the odd yellow.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 127
RunApps.bat 127
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. App B's heat maps are lavapipe's, whose subgroups
have 8 lanes; on a GPU of 32 or 64 lanes they would be brighter, and the checks are meant to allow it, but no such GPU
was run. App A's bars are this machine's times: on your GPU the two ways will take other times, and that is the
measurement this lesson asks you to make.

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed. These two apps have not been.

Then play. App A: `--frames 30` logs the times of twenty-nine frames (a frame's times are read at the start of the next), and shows how much they move; `--sun_azimuth -20` brings the
shadows towards you. App B: `--seed 1` deals the rays another way: the right picture is the same, its heat map another
confetti; the in-order mean stays 1.04, since that half never reads the shuffle, and the shuffled one stays 2.93 (24,001
branches for 24,035; Step 6).

@box At work
Renderers use both. Shadows, ambient occlusion and reflections that only need what was hit can be traced inline,
from the compute or fragment shaders the frame already runs; path tracers and scenes of many materials keep a [[pipeline]]
and its table. App B counts one reason: inline, a subgroup runs every branch any of its lanes takes (the model of Step 5, whose cost
was not timed here), and a shader with hundreds of materials has hundreds of branches. The choice is measured, on the GPUs that will run it, with
timestamps around both ways.
@end

# Where this shows up next

- [Lesson 128](lesson:128) is hybrid pass orchestration.
