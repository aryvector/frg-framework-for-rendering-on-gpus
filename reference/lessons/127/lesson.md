lesson: 127
title: When inline beats a pipeline
emoji: ⚖️
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 126, about ten minutes. A colleague's occlusion rays stop short of their radius. Before you open a
hint, say what `r² + z²` must be for a direction to be one long.

@fixit 126a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A, **twins**, draws one small scene twice in every
frame: on the left through a ray tracing [[pipeline]], on the right **inline**, by one compute shader with ray queries.
A third shader compares the two [[views]] pixel by pixel, and a GPU timer times both ways. App B, **divergence**,
traces the same 65,536 rays twice, once in order and once shuffled among the lanes. It draws how many different
branches each subgroup had to take: the price an inline shader pays for branching. First, a program in plain Vulkan
measures one scene both ways.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then twelve steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One scene, two ways {background}

**What it is for.** A ray that meets something must run some code: colour the point, ask whether the light reaches it.
Lessons 119 to 123 built one way to choose that code, the ray tracing [[pipeline]]: shaders in groups, and a binding
table of records, one group's [[handle]] in each. A hit or a miss picks the record to run from that table
([Lesson 123](lesson:123#step-1), Step 1). Lesson 126 built the other way, the **ray query**. An ordinary compute
shader starts one with `rayQueryInitializeEXT` and walks it through the scene with `rayQueryProceedEXT` until that
returns false. Then it reads what it **committed**, the hit it kept, if any ([Lesson 126](lesson:126#step-11),
Step 11). Asked from inside the shader like that, tracing is called **inline**: there is no table and no other shader,
and what the table chose, the shader chooses with `if`.

**Where it sits.** The figure shows each piece of a [[pipeline]] and the line of an inline shader that does its work:

@figure mapping

**One scene, by numbers.** Steps 1 to 4 trace one scene both ways with a program in plain Vulkan. Two [[instances]] of
Lesson 114's arrow, each a bottom level of two geometries, the head and the shaft. Behind them, a backdrop asks, at
each point, whether anything lies between it and a light at (0.8, 0.6, 2.0). The [[pipeline]] has seven stages: a
ray generation shader, a sky miss and a shadow miss, and closest-hit shaders for the head, the shaft, the backdrop
(which traces the shadow ray) and the shadow. Its table holds one ray generation, two miss and six hit records. Inline,
one compute shader does all of it, `renders/part1/shader.comp`.

A geometry's index counts within its own bottom level: the arrow's head is 0, its shaft 1, and the backdrop's only
geometry is 0 as well. So the inline branch first asks the **custom index**, a number each [[instance]] carries for its
shaders to read ([Lesson 114](lesson:114#step-9), Step 9): which [[instance]] was hit. Only then the geometry index:
which part of it. The table did the same in that order: an [[instance]]'s record offset chose its block of records
first. Here the arrows have custom indices 0 and 1 and the backdrop 2; the arrows' record offset is 0, the backdrop's 4.

The inline shader shares one set with the program: the frame at binding 0, the scene at binding 1.

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

## Step 2 · Measured: the same frame {background}

The scene traced both ways on one device by `renders/measure127.cpp` (run by `renders/make.py`; all it printed is in
`renders/make.out`). The course's GPU is lavapipe, a software GPU that runs on the CPU; the apps' logs name it
`llvmpipe (LLVM 21.1.7, 256 bits)` (`renders/appvariants.out`). The program runs under the validation layer 1.4.357,
which the output's last line names, with a messenger of its own that only records: "layer: nothing" means it
recorded no message.

@terminal renders/make.out 1-7

@terminal renders/make.out 23-23

@image 127-pipeline.png,127-inline.png Left: through the [[pipeline]]. Right: inline.

Not one of the 4,096 pixels differs. Seven stages became one, seven groups none, and the table, 288 bytes on this GPU,
none. The SPIR-V went from 1,764 words over seven modules to 1,027 in one. The same rays, against the same
structures, make the same decisions, whichever code makes them.

## Step 3 · Measured: the time to make each, and to run it {background}

The same program times both ways, three sets of eighteen runs, each on a device made afresh. On the CPU's clock it
times making each way's shader modules and [[pipeline]] (the table included). On the GPU it times one frame, from
timestamps around the trace or the dispatch. The order alternates. Odd runs make the [[pipeline]] first, even runs the
inline way (`renders/timing.out`; the first set's first six runs, then what the sets came to):

@terminal renders/timing.out 1-7

@terminal renders/timing.out 20-25

Which way was made faster depends on the order more than on the way. In the first set, each way was made faster second
than first, in every run. The [[pipeline]] took {os|4.1 to 5.3 ms against 9.7 to 14.6|3.4 to 3.6 ms against 6.8 to 7.1}, the inline way {os|3.3 to 4.7 against
8.6 to 9.5|2.8 to 2.9 against
6.1 to 6.4}. So in every run of all three sets, the way made second was faster. A comparison that always makes
the same one first measures the order as well as the way, which is why the order alternates. A frame took {os|43.73 to
62.45 ms inline and 57.99 to 91.90|29.90 to
31.51 ms inline and 38.90 to 41.32} through the [[pipeline]] in the first set, and inline was the faster in all 18 runs
of each set. Each of those frames is the first its device ran, and on this GPU a first frame is far slower than the
next. App A's log (run [[reference]]-a) gives the [[pipeline]] {os|139.062 ms and inline 108.979 ms|9.162 ms and inline 80.260 ms} in its first frame,
and {os|4.564 and 5.051 ms in its second, where the [[pipeline]] was the faster|4.415 and 4.168 ms in its second}.

These are a CPU's times: lavapipe runs every shader on the CPU, its times change from run to run, and they say nothing
of a GPU's. On a real GPU the way to know is the same measurement, timestamps around the work, on that GPU. They were
measured on 18 December 2026, in one run of the program, with no other measurement running beside it.

@figure when

When each way is the better one was not measured here: the times above are a CPU's. Microsoft's announcement of the
same two ways in Direct3D (DXR Tier 1.1, the DirectX Developer Blog, 6 November 2019) advises:

- "very minimal shading complexity and/or very few shaders might run better with inline raytracing";
- "scenarios with many complex shaders will run better with dynamic-shader-based raytracing";
- developers "need to test real content to find the right balance among tools".

So inline suits work already in a compute or fragment shader whose hits need few branches: shadows, ambient occlusion,
this lesson's scene. A second ray from a hit is no reason for a [[pipeline]]: inline it is a function call. A
[[pipeline]] earns its pieces when:

- hits need many different shaders, hundreds of materials chosen by the table instead of one shader with a branch for
  each; or
- the any-hit, intersection and callable stages are wanted.

## Step 4 · Measured: a branch on the wrong index, and the two queries changed {background}

@terminal renders/make.out 8-10

@image 127-branch.png The backdrop's branch taken for custom index 0: the first arrow drawn as backdrop, the backdrop as an arrow's head.

Inline, the custom index does the work of the table's record offset. Branch on the wrong one and 3,270 pixels change:
the first arrow takes the backdrop's branch, and the backdrop falls to the arrows' branch and comes out red. The
program's messenger recorded nothing: a branch is a branch.

Then each query's flags and range, one change at a time, against the inline frame as written:

@terminal renders/make.out 11-22

The camera's query ended at its first hit changed 94 pixels, among them (40, 37): the arrow's red, (230, 51, 51), as
written, the backdrop's lit grey, (153, 153, 153), changed. There the walk met the backdrop before the arrow in front of
it, and stopped. The specification says: "Unless the ray was traced with the TerminateOnFirstHitKHR ray flag, the
implementation must track the closest confirmed hit until all geometries have been tested and either confirmed or
dropped" (Vulkan-Docs 1.4.357, "Ray Closest Hit Determination"). A camera needs the closest. The shadow query from a
`tmin` of 0 met the backdrop it starts on at {os|260 pixels, 66|699 pixels, 143} of them in the lit region. Without its
first-hit flag the shadow query changed nothing: any hit means shadow, so the flag saves work and cannot change the
answer. Nor did a shadow query that goes on past the light: here nothing lies beyond it.

## Step 5 · Two apps: twins, and a divergence test {background}

Now two apps of yours do it again where you can watch it. Both build their acceleration structures with Lesson 118's
`BuildBottomLevel` and `BuildTopLevel`: building is Lessons 114 to 118's subject, and the two ways of asking are this
one's.

**App A, twins.** A checkered floor and three balls, red, gold and blue, in a low sun, drawn twice in every frame. The
left [[view]] through a ray tracing [[pipeline]], as Lesson 120 made one. It has a ray generation shader, a miss shader
for the sky and one for shadows, a hit group for the floor and one for the balls, and a binding table of five records.
The right [[view]] inline: one compute shader. A third shader, the **panel**, puts the [[views]] side by side, counts
the pixels where they differ, and shows the last frame's count in a tile, green for 0. A GPU timer,
[Lesson 80](lesson:80)'s, times the trace and the dispatch, and two bars show the last frame's times.

@figure twins

**App B, divergence.** Inline, every decision is a branch in one shader, and the lanes of a subgroup run together
([Lesson 02](lesson:2#step-5), Step 5). When the lanes of one subgroup meet different things, the subgroup runs every
branch any of them takes, one after another: that is the usual model of how a GPU runs a subgroup. App B counts those
branches, and makes the count visible. A floor and three balls, matte, striped and a mirror whose branch asks a second
query; one compute shader traces the same 65,536 rays twice in one dispatch. On the left **in order**, each lane through
its own pixel. On the right **shuffled**: each lane traces the ray a shuffle gives it and stores the colour at that
ray's own pixel, so the picture comes out whole and the same. Before any lane branches, the subgroup votes with
[Lesson 63](lesson:63)'s ballots, and a **heat map** under each picture, each lane's pixel coloured by a number,
shows how many branches its subgroup will take.

@figure lanes

@image 127-reference-a.png,127-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 400 after three frames, and App B, 512 by 512.

In order, a subgroup on the course's GPU (8 lanes, a row of 8 pixels) took 1.04 branches on average; shuffled, 2.93 (App
B's log, `renders/appvariants.out`, run [[reference]]-b). The same rays, the same work for each ray, the same picture:
only the way the rays are dealt to the lanes changed. A branch that costs a lot, as the mirror's second query, holds up
every lane of a subgroup that one of its lanes sent there. App B counts branches and times nothing, so that cost is
the model's.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's reference framework in
place of yours. `renders/appvariants.out` holds what `RunApps` said, then the app's own log lines, each VUID the layer
named, and, for App A, the colours at the foot of each bar and in the tile. A run named a.. changes App A, b.. App B. A
mistake shows in one of three places:

- **stage 3**, before the app runs: the shader lacks an instruction a check looks for;
- **stage 4**: the validation layer 1.4.357 reported an error (FRG's messenger lets the call go on, and the run fails
  at its end on the count), the app crashed, or `Setup` failed;
- **stage 5**: a check of the captured picture failed.

Two of them, as `RunApps` captured them. In App A, the balls' [[instances]] with binding table offset 0: the
[[pipeline]] ran the floor's hit shader for them, and drew them checkered (run a10). And the miss records the other way
round: the sky on the left lost under cyan stripes, every point in shadow, a result the specification leaves undefined
(run a12, Step 11). The inline [[view]], on the right of each, did not change: only the binding table did.

@image 127-a10-balls-offset-0.png,127-a12-miss-records-swapped.png Left: App A with the balls' binding table offset 0 (run a10). Right: with the miss records the other way round (run a12).

In App B, a shuffled lane's colour stored at its own pixel: the same colours, dealt to the wrong places (run b02). And
the ballots taken inside the branches: each sees only the lanes that took it, and every subgroup counts one branch
(run b05).

@image 127-b02-stored-at-lane.png,127-b05-ballot-after-branching.png Left: App B with each shuffled colour stored at the lane's own pixel (run b02). Right: with the ballots taken inside the branches (run b05).

Every check of both apps fails for at least one mistake aimed at it. Eight mistakes pass all five stages, each for a
reason measured and given where the code is written (Steps 10, 12, 13, 17 and 19).

@details Deeper: every mistake measured
The Lesson column names the lesson each mistake belongs to: this one (127), or an older one the apps use. Lesson 139 is
where the course makes random numbers its subject; App B's shuffle uses the CPU's, `Common::CpuRandom`.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 127 | the floor told from a ball by the [[instance]]'s place, not its custom index | stage 3 | "The inline [[view]] tells the floor from a ball by the custom index" |
| a02 | 127 | the inline camera's query never walked | stage 5, 8 of 13 | the inline [[view]] all sky: 60,220 pixels differ |
| a03 | 127 | the inline camera's query ended at its first hit | stage 5, 12 of 13 | 5,726 pixels differ: the tile red |
| a04 | 127 | the inline shadow query from tmin 0 | stage 5, {os|12|11} of 13 | {os|24,918 pixels differ: the tile red|23,892 pixels differ: the tile red, and the inline floor in shadow} |
| a05 | 127 | the inline shadow query never walked | stage 5, 11 of 13 | no shadows inline; 4,937 pixels differ |
| a06 | 127 | the inline shadow query without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 13 of 13 | none: 0 pixels differ |
| a07 | 127 | the inline balls' normal taken as the floor's, up | stage 5, 10 of 13 | the balls lit from above; 5,159 pixels differ |
| a08 | 127 | no barrier between the two ways and the panel | stage 4 | "READ_AFTER_WRITE hazard detected" at the panel's dispatch |
| a09 | 127 | the panel compares the [[pipeline]]'s [[view]] with itself | passes, 13 of 13 | none: the [[views]] are the same anyway |
| a10 | 123 | the balls' [[instances]] with binding table offset 0 | stage 5, 10 of 13 | the balls drawn by the floor's hit shader: 11,279 pixels differ |
| a11 | 123 | the hit records in the other order | stage 5, 8 of 13 | the floor and the balls drawn by each other's hit shaders: 60,220 pixels differ |
| a12 | 123 | the miss records in the other order | stage 5, 8 of 13 | the sky lost and every point in shadow: 91,341 pixels differ |
| a13 | 120 | the shadow rays with miss index 0, the sky's | stage 5, 9 of 13 | everything in shadow: 49,161 pixels differ |
| a14 | 119 | the [[pipeline]] made with a recursion depth of 1 | passes, 13 of 13 | none |
| a15 | 119 | the shadow rays without `gl_RayFlagsSkipClosestHitShaderEXT` | passes, 13 of 13 | none |
| a16 | 119 | the push constant range for the ray generation stage, not closest hit | stage 4 | `VUID-VkRayTracingPipelineCreateInfoKHR-layout-07987` |
| a17 | 119 | the [[pipeline]]'s shadow rays without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 13 of 13 | none |
| a18 | 80 | the [[pipeline]]'s region ended before it began | stage 5, 12 of 13 | the upper bar red: no time |
| a19 | 80 | the inline region never ended | stage 5, 12 of 13 | the lower bar red: no time |
| a20 | 80 | the timer's queries never reset | stage 4 | "query not reset", `VUID-vkCmdWriteTimestamp2-None-03864` |
| a21 | 80 | the frame's region never ended | stage 5, 11 of 13 | both bars red |
| a22 | 80 | a18, and `ValidateTimings` left out | stage 5, 12 of 13 | the log: `the pipeline 18446744073704.148 ms`; the lower bar's foot track |
| a23 | 127 | the inline [[view]] starts no query: no `rayQueryInitializeEXT` | stage 3 | "The inline [[view]] asks ray queries" |
| a24 | 127 | the inline sky branch gives the horizon's colour at every height | stage 5, 11 of 13 | the inline sky flat; 42,180 pixels differ, the tile red |
| b01 | 127 | no query walked: no `rayQueryProceedEXT` at all | stage 3 | "Each ray query is walked through the scene" |
| b02 | 127 | a shuffled lane's colour stored at its own pixel, not its ray's | stage 5, 8 of 9 | the right picture confetti |
| b03 | 127 | the right half traces its own pixels: the shuffle never read | stage 5, 8 of 9 | the right heat map as dark as the left: 1.04 branches |
| b04 | 127 | the mirror's second query from tmin 0 | stage 5, 7 of 9 | the mirror ball changed: its second query can meet the ball it leaves |
| b05 | 63 | the ballots taken inside the branches, after the lanes have parted | stage 5, 8 of 9 | every subgroup counts 1 branch: 1.00 |
| b06 | 63 | `subgroupBallotInclusiveBitCount`, not `subgroupBallotBitCount` | stage 5, 8 of 9 | the elected lane counts only itself; the log 1.00 |
| b07 | 63 | no ballot: each lane counts only its own branch | stage 3 | "The subgroup votes with a ballot" |
| b08 | 63 | every lane adds its subgroup's count: no `subgroupElect` | passes, 9 of 9 | the log's counts 8 times too many: 65,536 subgroups |
| b09 | 127 | no barrier between the clear and the dispatch | stage 4 | "READ_AFTER_WRITE hazard detected" on the counts |
| b11 | 139 | `Below(i)`, not `Below(i + 1)`: no place keeps its own ray | passes, 9 of 9 | the log's first lane: ray 49348, not 17692 |
| b12 | 139 | each lane a ray drawn at random, with repeats: not a shuffle | stage 5, 8 of 9 | magenta holes in the right picture |
| b13 | 139 | the shuffle run upwards, each place swapped with any place | passes, 9 of 9 | the log's first lane: ray 4505 |
| b14 | 127 | the sky's branch gives the horizon's colour at every height | stage 5, 7 of 9 | the sky flat, on both sides |
| b15 | 127 | the matte ball's branch without the light's cosine | stage 5, 6 of 9 | the matte ball unshaded, on both sides |
| b16 | 127 | the striped ball's bands the other way round | stage 5, 8 of 9 | white where green belongs |
| b17 | 63 | each ballot asks which lanes do not take the branch | stage 5, 7 of 9 | the left heat map bright: 4.04 branches in order, 5.00 shuffled |

There is no run b10. The eight that pass:

- the first-hit flags (a06, a17) save work and change no answer;
- the panel comparing a [[view]] with itself (a09) sees the same [[views]] anyway;
- a recursion depth of 1 and shadow rays that run the hit shaders (a14, a15) break rules the layer did not report,
  and this GPU drew right;
- every lane adding (b08) shows only in the log;
- two shuffles that are permutations but not Fisher and Yates' (b11, b13) still trace every ray once.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, ten files and four {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/127a/Source/` (new) | `main.cpp`, `Twins.hpp`, `Twins.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/floor.rchit`, `Shaders/ball.rchit`, `Shaders/inline.comp`, `Shaders/panel.comp` | 8 to 14 |
| `Apps/127b/Source/` (new) | `main.cpp`, `Divergence.hpp`, `Divergence.cpp`, `Shaders/divergence.comp` | 15 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. Both READMEs give the shaders' first lines: the bindings and push constants are the
contract between a shader and its app. App A's README gives every number both ways use, since the panel compares them
to the last bit. The checks read the shaders' instructions and the captured picture's pixels, not your names:
the function and member names on this page are the answer's, and yours may differ.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37#step-11), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. App A also uses [Lesson 119](lesson:119)'s
`RtPipelineBuilder`, [Lesson 123](lesson:123)'s binding table functions and [Lesson 80](lesson:80)'s `GpuTimer`; App B,
[Lesson 63](lesson:63)'s ballots and `Common::CpuRandom`, the CPU's repeatable random numbers.

`RunApps.bat 127` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 127a` runs only App A. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace both ways {quick sim=8}

App A's first form runs. It checks the target's size and makes a device that can trace both ways. It clears each frame
to the strip's dark grey, (0.07, 0.08, 0.10), `kStrip` in the answer, until the [[views]] draw (Steps 11 and 12):

```
uint32_t width = 640u, height = 400u;                      // the checks' target: --width 640 --height 400
uint32_t view = width / 2u;                                 // 320: each view's side, half the width
bool fits = width % 16u == 0u && height >= view + 74u;      // true: 640 is 40 sixteens, and 400 is at least 394
VkClearColorValue strip{{0.07f, 0.08f, 0.10f, 1.f}};        // kStrip: the strip's dark grey, alpha 1
```

**The contract.** `Setup` runs two steps. `"layout"` refuses a width that is not a multiple of 16, or a height under
half the width plus 74, with `InvalidArgument`, before any device; otherwise `view_` is half the width. `"device"`
makes a device that computes, with the four extensions and four features below. Each frame clears the whole target to
`kStrip`, leaves it in `FinalLayout()`, and submits once.

Why 16 and 74: each [[view]] must be a multiple of the compute shaders' group of 8 (Step 12's dispatch). The strip
under the [[views]] needs 74 rows: the bars and the tile fill its rows 14 to 59 (Step 13), and 14 more stay empty
below. The extensions: `VK_KHR_ray_tracing_pipeline` (the [[pipeline]] and its trace), `VK_KHR_ray_query` (the
queries), `VK_KHR_acceleration_structure` (what both trace) and `VK_KHR_deferred_host_operations`, which it requires.
An extension enabled is not its feature on: the features are `rayTracingPipeline`, `rayQuery`, `accelerationStructure`
and Vulkan 1.2's `bufferDeviceAddress`. A `DeviceFeatureSet` asks for each with `RequireExtension` and `Require`
([Lesson 06](lesson:6#step-16), Step 16); Lesson 126's Step 8 made the same device without the [[pipeline]]'s pair. The
target is transitioned ([Lesson 26](lesson:26#step-14), Step 14) from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the
layout `vkCmdClearColorImage` writes in, then to `FinalLayout()`.

**Also required.** The class `Apps::Twins`, final, in `Source/Twins.hpp` and `Source/Twins.cpp`, `main.cpp` only running
it through `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21). The checks run at 640 x 400, which fits, so
the size test is checked only by reading. Each feature was measured left out in an earlier lesson, and each time
stage 4 stopped:

- `accelerationStructure` and `bufferDeviceAddress` by Lesson 115 (its runs a08 and a11);
- `rayTracingPipeline` by Lesson 120 (Step 8);
- `rayQuery` by Lesson 126 (its run a19).

**Write** `main.cpp`, `Twins.hpp` and `Twins.cpp`.

@details Need a reminder? A lambda's return type
A lambda that returns `Failed(...)` in one place and `Ok()` in another returns two different types, and C++ cannot
pick one. Write the type after the parameters: `[&]() -> Result<void> { ... }`. Both then convert to it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 9 · A floor and three balls: two numbers for each {think sim=9}

One more step of `Setup`, `"scene"`, builds what both ways will trace: two bottom levels, the floor's square and a
ball's sphere, and a top level of four [[instances]]. Each [[instance]] carries two numbers, one for each way of
choosing how it is shaded. The **custom index** is what the inline shader reads (Step 12). The **binding table
offset** is what the [[pipeline]] reads: a hit runs record `offset + geometry index × stride + the ray's offset` of the
hit region ([Lesson 123](lesson:123#step-1), Step 1), and here every ray gives stride 0 and offset 0. The red ball,
worked:

```
glm::mat4 one(1.f);
glm::mat4 place = glm::translate(one, {-1.05f, 0.5f, 0.2f}) * glm::scale(one, glm::vec3{0.5f});   // the red ball
glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (-1.05, 1, 0.2): the unit sphere's top, halved, then moved
glm::vec4 centre = place[3];                                 // (-1.05, 0.5, 0.2, 1): the last column, the move alone
uint32_t customIndex = 1u, sbtOffset = 1u;                   // the red ball's two numbers
uint32_t record = sbtOffset + 0u * 0u + 0u;                  // 1: its offset, + geometry 0 x stride 0, + the ray's 0
```

A transform is read from the right, as matrices apply to a point: the unit sphere is scaled to the radius first, then
[[moved]] to the centre. The last column holds the move alone: both ways will read a ball's centre from it.

**The contract.** `"scene"` builds a bottom level of `Common::MakePlane(1, 1)` and one of
`Common::MakeSphere(1, 48, 24)`, then a top level of four records in the README's order:

- the floor scaled by 12, custom index 0, offset 0;
- ball k of the README's table scaled by its radius and [[moved]] to its centre, custom index k + 1, offset 1.

It logs `the scene: a floor and 3 balls, a top level of N bytes`; a failed build is `Setup`'s error.

The tools are older lessons': a bottom level is [Lesson 118](lesson:118#step-10)'s `BuildBottomLevel` (Step 10) of
[Lesson 114](lesson:114#step-8)'s `DescribeTriangles` (Step 8), after `ValidateTriangles`; a record is
[Lesson 114](lesson:114#step-9)'s `MakeInstance` (Step 9). The three structures are members: every frame traces them.

@byhand
Q: Where are the floor's corners?
A: At x and z of 6 and -6: the square from -0.5 to 0.5, scaled by 12.
Q: The gold ball's two numbers?
A: Custom index 2 and offset 1: inline, the second ball's colour; through the [[pipeline]], hit record 1, the balls'.
Q: The balls' offset 0, like the floor's?
A: Every ball runs hit record 0, the floor's shader: the balls come out checkered, and the [[pipeline]]'s two ball checks and the tile's fail, 10 of 13 (run a10). The inline [[view]] is unchanged: it never reads the offset.
Q: `glm::scale(one, glm::vec3{0.5f}) * glm::translate(one, {-1.05f, 0.5f, 0.2f})`, the move first?
A: The move is scaled too: the red ball's centre lands at (-0.525, 0.25, 0.1). No run here changed it, so this is checked only by reading.

**Also required.** The mesh's two buffers with the usages
`VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` (a build reads them) and
`VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; a vertex stride of `sizeof(Common::Vertex3D)`, 32 bytes (Lesson 115
measured 12: its spheres came out as splinters, its run b12). A mesh `ValidateTriangles` refuses, or an [[instance]]
`MakeInstance` refuses, ends `Setup` with `InvalidArgument`: no run here made either refuse, so that is checked only by
reading.

**Write** the step `"scene"`, its function `BuildScene`, and the members `floor_`, `ball_` and `scene_`.

@details Need a reminder? std::span of one object
`std::span(&x, 1u)` is a [[view]] of one object as a list of one: a function that takes a span of geometries can be
given a single geometry that way, with nothing copied.
@end

@nudge
The floor and the ball differ only in their mesh, their name and the member they fill. How many times do you need to
write the lines of buffers and addresses?

@nudge
glm keeps a `mat4` column by column, as an `AsInstanceDesc`'s 16 floats are. Which glm function gives a pointer to
the first of them?

@mine

@seen Still stage 3: the shader is Step 12's. The new step runs first at Step 12; its log line is then in
`Output/RunApps/Twins.log`: `the scene: a floor and 3 balls, a top level of 712 bytes`.

## Step 10 · The pipeline's five shaders, and the pipeline {think sim=10}

The [[pipeline]]'s half of the work, all but the table: the README's five shaders, the [[pipeline]]'s [[view]], the set
every shader of the app shares, and the [[pipeline]] itself. Nothing traces yet: the frame is still Step 8's grey.

The shaders are Lesson 120's, with this scene's numbers ([Lesson 120](lesson:120#step-10), Steps 10 and 13). The ray
generation shader sends one ray a pixel from the camera and stores what comes back in its payload, a colour at
location 0. A ray that meets nothing runs miss record 0, the sky; one that hits runs the floor's or the balls' hit
shader. Each hit shader asks for sunlight with a **shadow ray** of its own, which carries one number, `shadowed`, at
location 1, set to 1 first: miss index 1 runs `shadow.rmiss`, which sets it to 0. The sun's direction comes as push
constants, worked out once in `Setup` from `--sun_azimuth`. The sun, and one pixel of sky, worked on the CPU:

```
float azimuth = glm::radians(-75.f), elevation = glm::radians(30.f);   // --sun_azimuth -75, the sun 30 degrees up
glm::vec3 toSun{std::cos(elevation) * std::sin(azimuth), std::sin(elevation),
                -std::cos(elevation) * std::cos(azimuth)};             // (-0.837, 0.5, -0.224): left, ahead, up
glm::vec3 eye{0.f, 1.3f, 4.f}, lookAt{0.f, 0.45f, 0.f};
glm::vec3 forward = glm::normalize(lookAt - eye);                      // (0, -0.208, -0.978): ahead, a little down
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));   // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                             // (0, 0.978, -0.208)
glm::vec2 screen = (glm::vec2{160.f, 20.f} + 0.5f) / 320.f * 2.f - 1.f;   // (0.003, -0.872): middle column, near the top
glm::vec3 dir = glm::normalize(forward + screen.x * 0.6f * right - screen.y * 0.6f * up);   // (0.002, 0.269, -0.963)
float weight = std::clamp(dir.y * 2.f + 0.3f, 0.f, 1.f);               // 0.838: most of the way to the upper colour
glm::vec3 sky = glm::mix(glm::vec3{0.95f, 0.85f, 0.70f}, glm::vec3{0.35f, 0.55f, 0.85f}, weight);   // bytes 114 153 211
```

The [[view]] is `R8G8B8A8_UNORM`: each channel stored as a byte, the value times 255, rounded. 114 153 211 is what the
spec's sky check reads at (160, 20).

**The contract.** The five shaders do the README's arithmetic ("The sun, and what both ways draw"), a ball's colour
the README's `kBalls[gl_InstanceCustomIndexEXT - 1]`. `Setup` works out `toSun_`, then makes the [[view]], the set and
the [[pipeline]] as "The pipeline's way" lists them: groups camera, sky, shadow, floor, balls; recursion depth 2.

The tools: `RtPipelineBuilder`'s `AddShader`, `AddGeneralGroup` and `AddTriangleHitGroup`
([Lesson 119](lesson:119#step-8), Steps 8 and 9) and its setters (Step 10). The groups' numbers, 0 to 4, are what Step
11 fills the table with. The set: binding 0 the top level, for the ray generation, closest-hit and compute stages (Step
12's shader reads it too); binding 1 the [[view]], a storage image, for ray generation. The recursion depth is 2 because
a hit shader traces from inside the camera's trace: the hit shaders run at depth 1, the shadow ray's miss shader at
depth 2 ([Lesson 120](lesson:120#step-13), Step 13).

@byhand
Q: `--sun_azimuth 0`?
A: `toSun` is (0, 0.5, -0.866): straight ahead, 30 degrees up, so the shadows fall towards the camera.
Q: The floor's facing, its normal straight up?
A: 0.5, the sun's y, whatever the azimuth. A light square in the sun is (0.80, 0.78, 0.72) × (0.25 + 0.75 × 0.5), bytes 128 124 115 (the spec's floor in the sun); in shadow the ambient quarter, 51 50 46.
Q: The shadow ray traced with miss index 0, the sky's?
A: The shadow rays that meet nothing run the sky's shader, which writes a colour into a payload that is a number. So `shadowed` is not 0 afterwards, and every point comes out in shadow, 9 of 13 (run a13). The specification forbids it: "The ray payload for a shader invoked by a ray tracing command must be the same structure for all shader stages using the payload for that ray" (Vulkan-Docs 1.4.357, "Ray Tracing Pipeline Interface"). The layer did not report it; what comes out is undefined, and this is what this GPU drew.
Q: The [[pipeline]] made with a recursion depth of 1?
A: All five stages pass, and the layer says nothing (run a14). It breaks the rule that a trace "must not cause a shader call instruction to be executed from a shader invocation with a recursion depth greater than the value of maxPipelineRayRecursionDepth used to create the bound ray tracing pipeline" (`VUID-vkCmdTraceRaysKHR-maxPipelineRayRecursionDepth-03679`, Vulkan-Docs 1.4.357), as Lesson 120's run a16 did. No run here can show it: checked only by reading.
Q: The push constant range for the ray generation stage, not closest hit?
A: Stage 4: the layer reports at `vkCreateRayTracingPipelinesKHR` that the closest-hit shader uses push constants the pipeline layout does not give it (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07987`), once for each hit shader. FRG's messenger lets the call go on, and the run fails at its end on the count of 2 errors (run a16).
Q: The shadow ray without `gl_RayFlagsTerminateOnFirstHitEXT`, or without `gl_RayFlagsSkipClosestHitShaderEXT`?
A: All five stages pass either way (runs a17 and a15). Any hit means shadow, so the first-hit flag only saves work. Without skip closest hit, the hit shaders run inside the shadow ray, at depth 2, with a colour for a payload that is a number, and trace again. The shaders that second trace invokes are at depth 3, one deeper than the [[pipeline]] was made for. In all, that breaks two rules the layer did not report, and this GPU drew the same picture. Both flags are checked only by reading.

**Also required.** The shaders' first lines and constants exactly as the README gives them: the panel (Step 13)
compares this [[view]] with the inline one bit for bit. `ball.rchit` reads a ball's centre from `gl_ObjectToWorldEXT[3]`
and the point from `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT`.

**Write** the five shaders, `MakeResources`, `MakeRayTracingPipeline`, their steps, the option `--sun_azimuth` and
`toSun_`.

@details Deeper: traceRayEXT's eleven arguments
In order:

- the top level, the ray flags, the cull mask;
- the record offset and the record stride, the miss index;
- the origin, the least distance, the direction, the greatest distance;
- the location of the payload this ray carries.

The camera's: `gl_RayFlagsOpaqueEXT`, `0xFF`, 0, 0, miss index 0, the eye (0, 1.3, 4), 0.001, the direction, 100,
location 0. The shadow ray's: opaque, first hit and skip closest hit, `0xFF`, 0, 0, miss index 1, the point, 0.001,
`toSun`, 100, location 1.
@end

@nudge
A closest-hit shader both receives a payload and sends one. Which location is its incoming colour at, and which must
its own outgoing `shadowed` use?

@nudge
A shadow ray that meets something runs no shader at all. So what must `shadowed` hold before the trace, for "met
something" to read as shadow?

@mine

@seen Still stage 3. `Setup` now compiles the five shaders and builds the [[pipeline]]; nothing traces yet.

## Step 11 · The binding table, and the trace {think sim=11}

`MakeTable`, a step of `Setup`, lays out and fills the binding table with Lesson 123's functions; then each frame
traces n by n rays and copies the [[view]] onto the target's left half. `PlanSbt` lays out the four regions from the
device's three numbers ([Lesson 123](lesson:123#step-9), Step 9); `limits` is an `RayTracing::SbtLimits`:

```
limits.handleSize      = 32u;                         // this GPU's handles: 32 bytes
limits.handleAlignment = 16u;                         // every stride a multiple of 16
limits.baseAlignment   = 32u;                         // every region's address a multiple of 32
RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 2u, 0u);   // 2 miss records, 2 hit, no callable
// layout.raygen: offset 0,  stride 32, size 32
// layout.miss:   offset 32, stride 32, size 64
// layout.hit:    offset 96, stride 32, size 64
// layout.totalSize: 160
VkDeviceAddress start = RayTracing::AlignUp(0x10010u, limits.baseAlignment);   // 0x10020: 16 bytes into the buffer
```

The three numbers are lavapipe's (`renders/make.out`, line 4; `QuerySbtLimits` reads them, Lesson 123, Step 8). A
buffer's address need not be a multiple of 32. So the buffer is made `baseAlignment` bytes larger than the table, and
the table starts at its address rounded up with `AlignUp` ([Lesson 114](lesson:114#step-10), Step 10).

**The contract.** A step of `Setup` makes, checks and fills the table as "The pipeline's way" lists it (miss
records groups 1 and 2, hit records 3 and 4), and logs
`the binding table: 160 bytes; miss records at 32, hit records at 96, 32 bytes apart`. Each frame traces n by n rays
into the [[view]] and blits it to the target's left half.

`ValidateSbt` and `FillSbt` are Lesson 123's Steps 10 and 11. The order of the miss records is what makes miss index 0
the sky and 1 the shadow; the order of the hit records makes offset 0 the floor and 1 the balls. `vkCmdTraceRaysKHR`
and `vkGetRayTracingShaderGroupHandlesKHR` are an extension's commands, reached through `Functions()`; the second
returns a `VkResult`, which `Core::Call` turns into a `Result`.

@byhand
Q: The miss records in the other order, shadow then sky?
A: The camera's rays run the shadow's miss shader and the shadow rays the sky's, each writing into another ray's payload: the sky is lost and every point is in shadow, 8 of 13 (run a12). The same rule of the specification as Step 10's miss index 0; the layer did not report it.
Q: The hit records in the other order?
A: The floor and the balls are drawn by each other's hit shaders, 8 of 13 (run a11). The floor comes out black on this GPU, since the balls' shader reads its table of colours at custom index 0 less 1, outside it.
Q: A buffer whose address is 0x1001F?
A: The table starts at 0x10020, one byte in; at 0x10001 it would start 31 bytes in. 32 bytes more than the table always leave room.
Q: A table not on a multiple of `baseAlignment`?
A: "pRayGenShaderBindingTable->deviceAddress must be a multiple of VkPhysicalDeviceRayTracingPipelinePropertiesKHR::shaderGroupBaseAlignment" (`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`). [Lesson 123](lesson:123#step-4), Step 4 measured a table placed 16 bytes off. No run of Step 6 does it here.

**Also required.** The [[view]] in `GENERAL` while the shader writes it, then `TRANSFER_SRC_OPTIMAL` for the blit, and
a barrier from the target's clear to the blit. No run of Step 6 gets these wrong, so they are checked only by reading.
Step 13 replaces the blit.

**Write** `MakeTable`, its step and members, and the frame's trace and blit.

@details Need a reminder? A span over raw bytes
`std::span<std::byte>(pointer, count)` is a [[view]] of `count` bytes starting at `pointer`; nothing is copied. A
mapped buffer's `MappedData()` is a `void*`: cast it to `std::byte*` and add how far the table starts into the buffer.
@end

@nudge
`FillSbt` takes the miss and hit groups as lists of group numbers. In which order must each list be, for miss index 0
to be the sky and offset 1 the balls?

@nudge
The table's start is an address; the mapped pointer is the buffer's first byte. How many bytes into the buffer does the
table start?

@mine

@seen Still stage 3. The trace runs from now on, but `RunApps` does not run the app until the shader it checks exists.

## Step 12 · The inline way: one compute shader {think sim=12}

`Source/Shaders/inline.comp`, new, the topic of this lesson: one compute shader that draws the same [[view]] as the five
shaders and the table, with ray queries. The app runs it after the trace and copies its [[view]] onto the target's right
half.

**The maths, whole.** Every piece of the [[pipeline]] becomes a line of the shader:

| The [[pipeline]] | Inline |
|---|---|
| `camera.rgen`, one invocation a launch [[ID]] | `main`, one invocation a pixel, `gl_GlobalInvocationID.xy`; one outside `imageSize` returns |
| the camera's `traceRayEXT` | `rayQueryInitializeEXT` with the same flags, cull mask, origin, tmin, direction and tmax, then `rayQueryProceedEXT` until it returns false |
| miss record 0, `sky.rmiss` | the branch where the committed type, `rayQueryGetIntersectionTypeEXT(camera, true)`, is `gl_RayQueryCommittedIntersectionNoneEXT` |
| a hit record by the [[instance]]'s offset | a branch on `rayQueryGetIntersectionInstanceCustomIndexEXT(camera, true)`: 0 the floor, any other a ball |
| `gl_HitTEXT`, `gl_ObjectToWorldEXT[3]` | `rayQueryGetIntersectionTEXT(camera, true)`, `rayQueryGetIntersectionObjectToWorldEXT(camera, true)[3]` |
| the shadow ray, miss index 1, `shadowed` | a function with a second query, opaque and first hit: lit when it commits nothing |
| a recursion depth of 2, payload locations | nothing: a function call |

The point is the eye plus the direction times the committed distance, as it was the ray's origin plus its direction
times `gl_HitTEXT`. The `true` in each call asks for the committed intersection, not the one the walk is looking at.
The same rays against the same structures meet the same triangles, and the same arithmetic on them gives the same bytes.

@question 2.223 0.002
**The distance.** Pixel (380, 290) of the picture is pixel (60, 290) of the inline [[view]]. Its ray's direction is
(-0.3178, -0.5847, -0.7464), from the eye at (0, 1.3, 4); the query commits the floor, at y 0. What distance does
`rayQueryGetIntersectionTEXT` give?
@hint
The point's y is 1.3 plus the direction's y times the distance, and the floor is at y 0.
@worked
1.3 / 0.5847 = 2.223. The point is (0, 1.3, 4) + 2.223 × the direction = (-0.707, 0, 2.340).
@end

@question 0 0
**The square.** At that point, x -0.707 and z 2.340, what is `(floor(2x) + floor(2z)) & 1`?
@hint
2x is -1.413 and 2z is 4.681. `floor` rounds down, also below 0.
@worked
floor(-1.413) is -2 and floor(4.681) is 4; -2 + 4 = 2, and 2 & 1 = 0: a light square, (0.80, 0.78, 0.72).
@end

@question 128 0
**The byte.** The shadow query from that point towards the sun commits nothing. What is the red byte stored there?
@hint
Sunlight is the facing, `dot(up, toSun)`, which is the sun's y. Then 0.80 × (0.25 + 0.75 × sunlight), times 255.
@worked
The facing is 0.5, so 0.80 × (0.25 + 0.375) = 0.5, and 0.5 × 255 = 127.5, stored as 128: the spec's "The inline
[[view]]: the floor in the sun", 128 124 115.
@end

@question 0.6 0
**The centre.** Pixel (200, 135) of each [[view]] meets the blue ball, custom index 3. What is the y of
`rayQueryGetIntersectionObjectToWorldEXT(camera, true)[3]`?
@hint
Step 9: the last column of a ball's transform is its move alone.
@worked
0.6: the blue ball's centre is (1.05, 0.6, 0.35). Its colour is `kBalls[3 - 1]`.
@end

**Write** `inline.comp` as the README declares it, and the app's side. Its edge cases:

- the sky's branch reads nothing of a hit, since there is none;
- a ball's normal from its centre to the point, the floor's straight up;
- the shadow query from the point with tmin 0.001, walked, lit only when it commits nothing;
- facing 0 or less is 0, with no second query.

The app's side is the README's "The inline way":

- the inline [[view]], binding 2;
- a compute [[pipeline]] by `ComputePipelineBuilder` ([Lesson 21](lesson:21) made it;
  [Lesson 55](lesson:55#step-12), Step 12, finished it);
- the dispatch checked by `ValidateDispatch` ([Lesson 55](lesson:55#step-9), Steps 9 to 11; a problem is
  `NotSupported`);
- in each frame, after the trace, the dispatch and a second blit, to (n, 0):

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({320u, 320u, 1u}, {8u, 8u, 1u});   // 40 x 40 x 1: one lane a pixel
```

@byhand
Q: The floor told from a ball by `rayQueryGetIntersectionInstanceIdEXT`, the [[instance]]'s place in the top level?
A: Here each [[instance]]'s place is its custom index, so the picture would be the same (reasoned, not measured). Stage 3 is what stops it: "The inline [[view]] tells the floor from a ball by the custom index", 1 of 2 (run a01).
Q: The camera's query never walked?
A: It commits nothing, and the whole [[view]] is sky: 60,220 pixels differ, 8 of 13 (run a02).
Q: The camera's query ended at its first hit?
A: 5,726 pixels differ and the tile is red, 12 of 13 (run a03): no check of the [[view]] itself saw it; the panel's comparison did. Step 4 measured why.
Q: The shadow query from tmin 0?
A: It meets the [[surface]] it starts on: {os|24,918 pixels differ, the tile red, 12 of 13|23,892 pixels differ and the tile is red. The pixel that "The inline view: the floor in the sun" reads is in shadow too, 11 of 13} (run a04).
Q: The shadow query never walked?
A: It commits nothing: no shadows inline, 4,937 pixels differ, 11 of 13 (run a05).
Q: The shadow query without `gl_RayFlagsTerminateOnFirstHitEXT`?
A: All five stages pass and 0 pixels differ (run a06): any hit means shadow, so the flag saves work and changes nothing. Checked only by reading.
Q: A ball's normal taken as the floor's, up?
A: The balls are lit from above: 5,159 pixels differ, 10 of 13 (run a07).
Q: The sky's colour taken at the horizon's height for every ray?
A: The inline sky is flat: 42,180 pixels differ, the tile red, 11 of 13 (run a24).

@nudge
The [[pipeline]] ran a different shader for the sky, the floor and the balls. Inline, what does the shader test first,
before it may read anything of a hit?

@nudge
`Sunlight` in the hit shaders traced a ray and read `shadowed`. Inline it declares its own `rayQueryEXT`: what does it
read after the walk, instead of a payload?

@mine

@seen Stage 3 passes, and from here on the app runs. The two [[views]] are side by side, and every check of both
passes; the strip is still one colour, so the tile and the two bars fail: 10 of 13.

## Step 13 · The panel: the views compared, and the picture {think sim=13}

`Source/Shaders/panel.comp`, new, makes the app's picture. Dispatched over the whole target, it copies the two
[[views]] side by side and counts the pixels where they differ. It draws the strip under them: the two bars, empty for
now, and a tile that shows the **last frame's** count. The strip's numbers, at the checks' size:

```
int width = 640, view = 320;                                // the picture and one view, at the checks' size
int length = width - 160;                                   // 480: each bar's whole length, from x = 16
int coloured = std::max(4, int(0.75f * float(length)));     // 360: a share of 0.75, the first 360 pixels coloured
int least = std::max(4, int(0.001f * float(length)));       // 4: a time near 0 still shows 4 pixels
glm::vec3 same{0.20f, 0.75f, 0.35f};                        // the tile for a count of 0: bytes 51 191 89
```

The panel adds 1 with `atomicAdd` for each differing pixel into a buffer, and the CPU reads it after the frame. A
number read after a frame can only be drawn in a later one, so the tile shows the last frame's count, passed back in
the push constants. Before the first count it is the bars' empty grey, **track**. The framework waits for each frame
before the next begins (one frame in flight, [Lesson 37](lesson:37#step-19), Step 19), so at the start of
`ExecuteIteration` the last frame's count is final.

**The contract.** `panel.comp` draws the picture and counts each pixel where the [[views]] differ; the app reads the
last frame's count before it clears it, and logs `N pixels differ` each frame after the first. The shader, the images,
the set and the frame's order: the README's "The panel and the picture" and "The timer and every frame" (the timer
is Step 14's).

The barriers: the trace wrote one [[view]] at the ray tracing stage, and the dispatch the other at the compute stage.
So one memory barrier goes from both stages' storage writes to the compute shader's reads and writes. The fill is a
clear, which the panel's atomics must follow: a barrier from `VK_PIPELINE_STAGE_2_CLEAR_BIT` to the compute shader.
The host's read is `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), and the CPU reads after
`Invalidate` ([Lesson 16](lesson:16#step-13), Step 13).

@byhand
Q: Where do the spec's checks read the bars and the tile?
A: The bars at (24, 345) and (24, 370): x = 8, near each bar's foot, rows 25 and 50 of the strip. The tile at (568, 357): x from 512 to 623, row 37.
Q: No barrier between the two ways and the panel?
A: Stage 4: "READ_AFTER_WRITE hazard detected" at the panel's dispatch, on both [[views]] (run a08).
Q: The panel comparing the [[pipeline]]'s [[view]] with itself?
A: All five stages pass (run a09): the [[views]] are the same here anyway. Checked only by reading.
Q: A run of one frame?
A: The tile stays track: the count is read at the start of the next frame, and there is none.

**Also required.** The count read before this frame clears it; the fill's barrier; the host read barrier. No run of
Step 6 leaves them out or reads elsewhere: checked only by reading.

**Write** `panel.comp`, `Twins::Panel`, `ReadLastFrame`, and the frame's fill, barriers, panel and blit.

@details Need a reminder? Comparing two vectors in GLSL
`imageLoad` of an `rgba8` image gives a `vec4`. Two `vec4`s compared with `!=` give one `bool`: true when any
component differs.
@end

@nudge
The tile must show a number the GPU counts during a frame. When can the CPU first read it, and so which frame's count
can a frame draw?

@nudge
The panel reads both [[views]]. Which two pipeline stages wrote them, and what must happen between those writes and the
panel's reads?

@mine

@seen The picture is the finished one but for the bars, which are empty track: there are no times yet. The tile is
green from the second frame on: every pixel of the two [[views]] was the same. 11 of 13: both bars' checks fail.

## Step 14 · Both ways timed {think sim=14}

A `GpuTimer` of three regions ([Lesson 80](lesson:80#step-9), Step 9): region 0 the whole frame, region 1 the
[[pipeline]]'s trace, region 2 the inline dispatch. Each region is two timestamps; its time is their difference. A
region ended before it began wraps, since the timestamps are unsigned:

```
uint64_t begin = 1'000'000u, end = 980'082u;                // region 1's two timestamps: End written first
uint64_t ticks = end - begin;                               // 18446744073709531698: unsigned, so it wraps
std::vector<std::string> problems =
    Profiling::ValidateTimings({{"the pipeline", double(ticks)}}, 2'500'000.0);   // one problem, in a frame of 2.5 ms
// problems[0]: "the pipeline: longer than the frame containing it; suspect a counter wrap"
```

**The contract.** A step `"timer"` makes a `GpuTimer` of 3 regions, the frame, the trace and the dispatch, and each
frame times them. A way's bar shows its time only when its region and the frame's came back and `ValidateTimings`
finds nothing; otherwise it is red. The log lines and the order: the README's "The timer and every frame".

The tools are Lesson 80's:

- `QueryTimestampProperties` (Step 8; on this GPU 1 ns a tick and 64 valid bits);
- `Create`, `Reset`, `Begin` and `End` (Step 9);
- `Read` (Step 10: each region's nanoseconds, or nothing when its queries are not both available);
- `ValidateTimings` (Step 11).

A query must be reset before every write, so `Reset` comes first.

The bars' lengths change from frame to frame (Step 3), so no check reads a length, only the colour at each bar's foot.

@byhand
Q: No `Reset`?
A: Stage 4: the layer reports "query not reset" for each of the six queries (`VUID-vkCmdWriteTimestamp2-None-03864`), and the framework counts the 6 errors (run a20).
Q: Region 1's `End` before its `Begin`?
A: The difference wraps, `ValidateTimings` calls it longer than the frame, and the upper bar is red, 12 of 13 (run a18).
Q: The same, and `ValidateTimings` left out?
A: The log says `the pipeline 18446744073704.148 ms`, the wrapped difference. The inline bar, a share of that, shrinks to its least, 4 pixels (Step 13's arithmetic). So its foot reads track, (51, 51, 56), and "The inline dispatch was timed" fails, 12 of 13 (run a22).
Q: Region 2 never ended?
A: Its second query never comes back: the lower bar is red, 12 of 13 (run a19).
Q: Region 0 never ended?
A: Each way's time is checked inside the frame's, which has none: both bars red, 11 of 13 (run a21).

**Write** `MakeTimer`, its step, the timer's member, and the timing in `ReadLastFrame` and `ExecuteIteration`.

@details Need a reminder? std::optional's value_or
`Read()` gives a `std::optional<double>` for each region: empty when there is no time. `t.value_or(0.0)` is the time
when there is one and 0 when not, which is handy when taking the longer of two.
@end

@nudge
`ReadLastFrame` runs at the start of a frame. Which frame's timestamps does it read, and why have they all been written
by then?

@nudge
A way's time came back, but is longer than the frame that holds it. What must it count as?

@mine

@seen All five stages pass, 13 of 13. Both bars are drawn; their lengths are this run's times and change from run to
run.

## Step 15 · App B: the app, and subgroups that can vote {think sim=15}

App B's first form runs: it checks the target, makes a device that can ask ray queries, and asks the GPU whether its
compute shaders can take a ballot. Each frame clears the target to magenta, the colour Step 18 gives a pixel no ray
wrote. A GPU says which classes of subgroup operation it has in a mask; `SubgroupOps::FromMask` turns the mask into a
set:

```
uint32_t mask = VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT | VK_SUBGROUP_FEATURE_BALLOT_BIT;   // 0b1011
Devices::SubgroupOps ops = Devices::SubgroupOps::FromMask(mask);                 // basic, vote and ballot
bool enough = ops.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot);   // true: more than asked is fine
bool same = ops == (Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot);           // false: == wants the same set
```

**The contract.** `"layout"` refuses a target that is not square or whose width is not a multiple of 16, with
`InvalidArgument`; otherwise `view_` is half the width. `"device"` is as in Lesson 126's App A: compute, the
extensions for structures and queries and the one they require, `accelerationStructure`, `rayQuery`,
`bufferDeviceAddress`; no [[pipeline]] extension. `"subgroups"` reads `VkPhysicalDeviceSubgroupProperties` and refuses, with `NotSupported`, a GPU
without subgroup operations in compute shaders or without basic and ballot; it logs `subgroups: N lanes`. Each frame
clears the target to magenta, (1, 0, 1).

The properties structure is chained behind a `VkPhysicalDeviceProperties2` with `LinkExtensionStructs`, as
[Lesson 126](lesson:126#step-15), Step 15, did ([Lesson 63](lesson:63#step-9), Step 9, asked the same question through
`DescribePhysicalDevice`). Its `supportedStages` says where the operations work, and `supportedOperations` which.

@byhand
Q: A GPU whose mask is basic and arithmetic only?
A: `Contains` gives false: no ballot, so `Setup` ends with `NotSupported`. The course's GPU has both in compute shaders, 8 lanes, so the refusal is checked only by reading.
Q: 512 by 256?
A: Refused, `InvalidArgument`: the pictures over the heat maps need a square. The checks run at 512 by 512, so this is checked only by reading.

**Also required.** The class `Apps::Divergence`, final, in `Source/Divergence.hpp` and `Source/Divergence.cpp`;
`main.cpp` only running it. `rayQuery` left out was measured by Lesson 126 (its run a19): stage 4.

**Write** `main.cpp`, `Divergence.hpp` and `Divergence.cpp`: `"layout"`, `"device"`, `"subgroups"` with `AskSubgroups`,
and the frame.

@details Need a reminder? Testing a bit of a mask
`(mask & BIT) == 0u` is true when the bit is not set: `&` keeps only the bits both sides have. `supportedStages` is a
mask of shader stages, so `VK_SHADER_STAGE_COMPUTE_BIT` is tested that way.
@end

@nudge
Your GPU may offer more subgroup operations than the two you need. Which comparison accepts that, and which refuses it?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/divergence.comp`, which Step 18
writes.

## Step 16 · The scene {quick sim=16}

The floor and the three balls of App B's README, built as App A's Step 9. One number each, the custom index: 0
the floor, 1 the matte ball, 2 the striped, 3 the mirror. There is no [[pipeline]], so no binding table offset: the
shader turns each custom index into a branch, the index plus 1, and the sky is branch 0.

```
glm::mat4 one(1.f);
glm::mat4 place = glm::translate(one, {1.f, 0.4f, 0.5f}) * glm::scale(one, glm::vec3{0.4f});   // the mirror ball
glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (1, 0.8, 0.5): its top, 0.8 up
uint32_t customIndex = 3u;                                  // the third ball
uint32_t branch = customIndex + 1u;                         // 4: the shader's mirror case
```

**The contract.** `"scene"` builds the same two bottom levels as App A, and a top level of four records:

- the floor scaled by 12, custom index 0;
- ball k scaled by its radius and [[moved]] to its centre, custom index k + 1.

It logs `the scene: a floor and 3 balls, a top level of N bytes`.

**Write** `BuildScene`, its step and its three members.

@mine

@seen Still stage 3.

## Step 17 · The shuffle {quick sim=17}

The right half must trace the same rays as the left, dealt to other lanes: a **permutation** of the rays, each exactly
once. Fisher and Yates' method makes one: for each place `i` from the last down to 1, swap it with a place chosen from
0 to `i`. Four rays, with three choices worked:

```
std::vector<uint32_t> rays{0u, 1u, 2u, 3u};                 // four rays, in order
std::swap(rays[3], rays[1]);                                // i = 3: Below(4) gave 1             0 3 2 1
std::swap(rays[2], rays[2]);                                // i = 2: Below(3) gave 2, it stays   0 3 2 1
std::swap(rays[1], rays[0]);                                // i = 1: Below(2) gave 0             3 0 2 1
```

The choices come from `Common::CpuRandom`, PCG32: `Below(bound)` gives a whole number from 0 to `bound - 1`. The same
seed gives the same numbers on every machine and compiler, unlike the standard library's distributions, whose output
the C++ standard leaves to each library. The GPU's random numbers are [Lesson 139](lesson:139)'s.

**The contract.** The constructor declares `--seed` (default 127) with `AddOption`. `"shuffle"` fills a vector of the
n² rays, 0 to n² - 1. It shuffles them with Fisher and Yates' method and `CpuRandom(seed)`, `Below(i + 1)` from the
last place down. It logs `the shuffle: 65536 rays, seed 127; the first lane traces ray 17692`, and keeps them in
a `HostBuffer` with the storage buffer usage, named `"shuffle"`.

**Also required.** Exactly that method: `Below(i)` never leaves a ray in its own place, and swapping each place with any
place, from the first up, favours some orders over others. Both are still permutations, so the picture cannot tell:
all five stages pass (runs b11 and b13), and only the log's first ray, 17692 with seed 127, shows it. Checked only by
reading. Rays drawn at random with repeats are not a permutation: magenta holes, 8 of 9 (run b12).

**Write** `MakeShuffle`, its step, the option and the member.

@details Need a reminder? std::iota
`std::iota(first, last, 0u)` writes 0, 1, 2 and so on into the range, one more each time.
@end

@mine

@seen Still stage 3. The new step runs first at Step 19; its log line is then in `Output/RunApps/Divergence.log`.

## Step 18 · The shader: every lane its ray, every ray its branch {think sim=18}

`Source/Shaders/divergence.comp`, new, in its first form, and what the app needs to run it: one invocation a lane, both
halves in one dispatch of 2n by n.

**The maths, whole.** One lane at each (x, y), x from 0 to 2n - 1 and y from 0 to n - 1, with n = 256. A lane's
**side** is 0 when x is below n, 1 from n on: lane (256, 0) is on side 1. Its own place in its half is
`own = (x - side n, y)`: (0, 0) for that lane. Its **ray**, on the left, is the one through its own place,
`own.y n + own.x`; on the right, the shuffle's entry at that index. Ray r goes through pixel `(r % n, r / n)`, its
**home**. The camera is App A's with App B's numbers, eye (0, 1.0, 3.6) and tangent 0.55, through the home pixel: so a
shuffled lane traces exactly the ray the left half traces for that pixel. The query commits nothing (**branch** 0, the
sky) or an [[instance]] (branch = its custom index + 1: the floor, the matte ball, the striped ball, the mirror). A
`switch` on the branch colours it; the mirror's case asks a second query along the [[reflection]] of the ray, the
costly branch. The colour goes to the home pixel, n to the right on the right half: `home + (side n, 0)`. Every ray is
traced once (Step 17), so every pixel of the right picture is written once, and it is the left picture again.

@question 69 0
**A shuffled lane's home.** Lane (256, 0) is the right half's first. With seed 127 the shuffle's first entry is ray
17692 (the log). Which row is its home?
@hint
n is 256: the lane's own place is (0, 0), so its ray is the shuffle's entry 0. Home is (r % n, r / n).
@worked
17692 / 256 = 69, remainder 28: home (28, 69).
@end

@question 284 0
**Where it stores.** At which x does lane (256, 0) store its colour?
@hint
Its home's x, [[moved]] n to the right for side 1.
@worked
28 + 256 = 284: pixel (284, 69) of the picture.
@end

@question 32828 0
**An ordered lane's ray.** Lane (60, 128), on the left, is where the spec reads "In order: the matte ball". Which ray
does it trace?
@hint
On the left, `own.y n + own.x`.
@worked
128 × 256 + 60 = 32828, whose home is (60, 128): its own pixel.
@end

@question 0.855 0.002
**The sky's weight.** The ray of left pixel (128, 20) has the direction (0.0020, 0.2774, -0.9607) and meets nothing.
What is `clamp(dir.y × 2 + 0.3, 0, 1)`?
@hint
2 × 0.2774 + 0.3.
@worked
0.855. The sky is `mix((0.93, 0.86, 0.74), (0.32, 0.50, 0.82), 0.855)`, bytes 104 141 206: the spec's "In order: the
sky".
@end

**Write** `divergence.comp` as the README declares it, without the ballot's extension and the counts for now, and the
app's side. Its edge cases:

- the camera through the home pixel, not the lane's;
- the store at home plus the side's offset;
- a ball's normal from its centre, the floor's up;
- the mirror's second query from the point with tmin 0.001.

The app's side is the README's "The frame" without the counts (Step 19): the picture, the set's bindings 0 to 2, the
dispatch of 2n by n, logged `the dispatch: 64 x 32 groups of 8 x 8, 131072 rays`, and the frame's clear to magenta.

@byhand
Q: A shuffled lane's colour stored at its own pixel, not its ray's?
A: The right half is confetti: "Shuffled: each colour goes to its own ray's pixel" fails, 8 of 9 (run b02). Its mean does not move: the same colours, in other places.
Q: The right half tracing its own pixels, the shuffle never read?
A: The right picture is right, but its heat map comes out as dark as the left: 1.04 branches, 8 of 9 (run b03, Step 19).
Q: The mirror's second query from tmin 0?
A: It can meet the ball it leaves: "In order: the mirror ball shows the sky" fails and the right half's mean leaves its range, 7 of 9 (run b04).
Q: No `rayQueryProceedEXT` at all?
A: Stage 3: "Each ray query is walked through the scene" (run b01).
Q: The sky's colour taken at the horizon's height for every ray, the matte ball without the light's cosine, or the stripes the other way round?
A: The sky flat on both sides, 7 of 9 (run b14); the matte ball unshaded, 6 of 9 (run b15); white where green belongs, 8 of 9 (run b16).

@nudge
On the right half, which pixel's ray does a lane trace: the one at its own place, or the one at its ray's home?

@nudge
The mirror's second query starts on the ball's [[surface]]. What would a tmin of 0 let it meet first?

@mine

@seen Stage 3 runs and stops: the shader takes no ballot yet, and two of its three checks, the ballot and its count,
fail. The app does not run.

## Step 19 · The vote: how many branches each subgroup takes {think sim=19}

`divergence.comp` again, and the app's counts: before the `switch`, where every lane of the subgroup still is, the
subgroup votes once for each branch, and each lane draws the result under its half.

**The maths, whole.** `subgroupBallot(condition)` gives every lane of the subgroup the same mask, bit i set when lane
i's condition is true ([Lesson 63](lesson:63#step-1), Step 1); `subgroupBallotBitCount` counts its bits. The subgroup
takes branch b when the count of `subgroupBallot(branch == b)` is above 0. Five ballots, one for each branch, and
**taken** counts those above 0: from 1 to 5. A ballot counts only the lanes that take part in it, so the votes come
before the `switch`: inside it, each case's ballot would see only the lanes in that case. Each lane stores
`kHeat[taken - 1]`, the README's five colours from dark to bright, at its own place [[moved]] n down,
`lane + (0, n)`: the heat map shows the lanes as dealt, the left in order, the right shuffled. One lane,
`subgroupElect()`, adds `taken` to its half's branches and 1 to its half's subgroups, with `atomicAdd`; after the run,
the mean is branches over subgroups.

@question 3 0
**One ballot.** A subgroup of 8 lanes, a row of 8 pixels, meets the floor and the matte ball: its branches are 1, 1, 1,
2, 2, 2, 1, 1. What does `subgroupBallotBitCount(subgroupBallot(branch == 2))` give?
@hint
The ballot sets a bit for each lane whose branch is 2.
@worked
Lanes 3, 4 and 5: the mask 0b00111000, three bits.
@end

@question 2 0
**Taken.** How many branches does that subgroup take?
@hint
Count the branches b from 0 to 4 whose ballot has at least one bit.
@worked
Branches 1 and 2: `taken` is 2, and the eight lanes store `kHeat[1]`, (0.35, 0.20, 0.55).
@end

@question 8192 0
**Subgroups.** One half is 256 by 256 lanes in subgroups of 8. How many subgroups is that?
@hint
65,536 lanes over 8.
@worked
8,192: the log's `in order: 8192 subgroups took 8496 branches`.
@end

@question 1.04 0.005
**The mean.** In order, the subgroups took 8,496 branches. How many each, to two places?
@hint
Branches over subgroups.
@worked
8496 / 8192 = 1.037, logged as 1.04. Shuffled, 24,035 / 8,192 = 2.93.
@end

**Write** the vote in `divergence.comp` (the ballot's extension, the counts at binding 3 as the README declares them,
and `kHeat`), and the app's counts. Its edge cases: no `return` and no branch between the query and the vote, so every
lane takes part in every ballot; `kHeat` at `taken - 1`; only the elected lane adds. The app's side is the rest of the
README's "The frame": the counts, filled with 0 each frame before the clear's barrier, read for the host, and logged
by `Cleanup` with M to two places. `Cleanup` also runs after a failed `Setup`, when there may be no counts.

@byhand
Q: The ballots taken inside the branches?
A: Each sees only the lanes that took its branch: every subgroup counts 1, the log says 1.00, and "Shuffled, the subgroups take many branches" fails, 8 of 9 (run b05).
Q: `subgroupBallotInclusiveBitCount`, which counts the set bits of lanes up to the one asking?
A: The elected lane is lane 0: it counts only its own bit, so 1 for its own branch and 0 for the others. `taken` is 1, the log 1.00, 8 of 9 (run b06).
Q: No ballot: each lane counts only its own branch?
A: Stage 3: "The subgroup votes with a ballot" (run b07).
Q: Every lane adds, no `subgroupElect`?
A: All five stages pass, and the log counts 65,536 subgroups, 8 times too many (run b08): no check reads the counts, so only the log shows it.
Q: No barrier between the fill and the dispatch?
A: Stage 4: "READ_AFTER_WRITE hazard detected" on the counts (run b09).
Q: Each ballot asking which lanes do not take the branch?
A: Nearly every branch has a lane that does not take it: 4.04 branches in order, 5.00 shuffled, the left heat map bright, 7 of 9 (run b17).

@nudge
Where in the shader is every lane of the subgroup still together, before any `if` or `switch` has parted them?

@nudge
Every lane of a subgroup holds the same `taken`. How many of them should add it to the counts?

@mine

@seen All five stages pass, 9 of 9. The left heat map is dark blue with thin streaks along the balls' edges; the right
one is confetti of purple, red, orange and the odd yellow.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 127
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on Windows
with lavapipe, with the course's reference framework in place of yours. In a window, `RunApps.bat 127a window` and
`RunApps.bat 127b window`; both finished apps ran so here, each capture checked against its spec, with no error from
the validation layer (`renders/window.out`):

@terminal renders/window.out

These apps ran only on lavapipe. App B's subgroups there have 8 lanes; on a GPU of 32 or 64 lanes the heat maps would
be brighter, and the checks are meant to allow it, but no such GPU was run. App A's bars are this machine's times: on
your GPU the two ways will take other times, and that is the measurement this lesson asks you to make.

App A's README suggests `--frames 30`, which logs the times of twenty-nine frames (a frame's times are read at the
start of the next), and `--sun_azimuth -20`, which brings the shadows towards you; neither was run here. App B:
`--seed 1` deals the rays another way. The right picture is the same and its heat map another confetti. The in-order
mean stays 1.04, since that half never reads the shuffle, and the shuffled one is 24,001 branches for seed 127's
24,035, still 2.93 (run [[reference]]-b-seed-1).

@box At work
Renderers use both. Shadows, ambient occlusion and reflections that only need what was hit can be traced inline, from
the compute or fragment shaders the frame already runs. Path tracers and scenes of many materials keep a [[pipeline]]
and its table. App B counts one reason: inline, a subgroup runs every branch any of its lanes takes, and a shader with
hundreds of materials has hundreds of branches. The choice is measured, on the GPUs that will run it, with timestamps
around both ways.
@end

# Where this shows up next

- [Lesson 128](lesson:128) is hybrid pass orchestration.
