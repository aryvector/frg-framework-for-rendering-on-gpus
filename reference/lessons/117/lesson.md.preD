lesson: 117
title: When build cost dominates
emoji: ⚖️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 116, about ten minutes. A colleague's update plan leaves a stretched mesh missed. Before you open
a hint, say which levels must be brought up to date when only a mesh's vertices changed.

@fixit 116a

# Before you start

@outcome
Two apps of yours on your framework, each about what a build costs, and `RunApps` checks both. App A is a sunflower
whose head grows a ring of seeds every second frame and swirls every frame: one bottom level that must be **rebuilt**
when it grows and can be **refitted** when it only swirls, each one timed on the GPU with your Lesson 80 timer, and the
times drawn as a bar chart under the flower. App B is a city of 256 towers that never [[moves]], with six drones flying
through it: the towers in a top level **built once**, the drones in a second top level **rebuilt every frame**, in a
ring of two slots so that the last frame's drones are still there to draw as a trail. Measured first, on the course's
GPU: the work a trace's rays are handed, against the triangles a build must read.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a ray query can show of its work {background}

A ray query walks the tree for the shader, and the boxes it visits on the way are not visible through it. What is
visible is the triangles the ray actually crosses, when the geometry is not opaque: the specification, "Opaque
geometries continue through traversal as normal, whereas non-opaque geometries need to be either confirmed or
discarded by shader code". Each such triangle is a **candidate**: `rayQueryProceedEXT` returns true and stops there,
and the shader may confirm it with `rayQueryConfirmIntersectionEXT`, end the query with `rayQueryTerminateEXT`, or do
neither and let the loop go on. Count the candidates and confirm none, and on the course's GPU the count is the
triangles each ray crosses (Step 2). The specification allows more. Of the step that hands a candidate over, it says:
"This operation may be executed multiple times for the same intersection candidate unless
VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR was specified for the intersected geometry". Your
`DescribeTriangles` sets no such flag, so the measurement sets it on the panel's geometry itself: without it, another
GPU could hand one triangle over twice. The flag's own definition speaks only of the any-hit shader, which a ray
tracing [[pipeline]] runs ("must only call the any-hit shader a single time for each primitive"); it is the traversal
chapter's sentence, quoted above, that covers the candidates a ray query is handed.

@figure loop

"There is no ordering guarantee between operations performed on different intersection candidates": a count does not
depend on the order they come in.

## Step 2 · Measured: the count {background}

One panel of two triangles, not opaque and flagged against duplicates, three [[instances]] of it at three depths,
overlapping; one ray per pixel straight down, ray flags `gl_RayFlagsNoneEXT`, each candidate counted
(`renders/measure117.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`; measured with
the validation layer 1.4.357 on lavapipe: llvmpipe, a software GPU, Vulkan 1.4.318):

@terminal renders/make.out 1-9

@image 117-right.png The count as grey, 60 a candidate, four times as large: brighter where more panels overlap.

1,160 rays crossed one panel, 560 two and 264 three: 3,072 candidates for the 4,096 rays of the frame. The panels each
ray passes through, counted from the geometry alone on the CPU, are the same at all 4,096 pixels: here every candidate
was a [[surface]] the ray passed through, handed over once.

## Step 3 · Measured: three ways to count nothing, or less {background}

@terminal renders/make.out 10-24

@image 117-first.png The first candidate confirmed and the query terminated: every ray that crossed a panel counts 1.

With `gl_RayFlagsOpaqueEXT` the ray overrides the geometry's opacity, and with the panel built opaque the geometry is
opaque to begin with: either way the traversal commits each hit itself, the loop has nothing to hand the shader, and
every count is 0. Confirming the first candidate and terminating stops the loop after one: 1,984 in all, one for every
ray that crossed anything. The validation layer reported no error (the program's own
messenger listens for errors only, and lets every call go on): each is a valid query, asking a different question.

## Step 4 · A build's side of the work {background}

A build cannot skip a triangle: to bound every triangle it has to read every one, at least once. That needs no timer to
be certain, and it is the build's least work. The candidates are the trace's least triangle work in the same way: a ray
also tests triangles it does not cross, in every leaf whose box it enters, and it visits the boxes, none of which a ray
query shows (Step 1).

@figure work

This frame's rays were handed 3,072 candidates. A build of the panel reads its 2 triangles; a build of
[Lesson 116](lesson:116#step-4)'s grid, 3,200. Rebuild that grid each frame, and its build alone reads more triangles
than this whole frame's trace was handed. The two grow with different things: the trace's candidates with the rays and
the [[surfaces]] each one crosses, a build's reads with the triangles of everything it rebuilds, whether any ray
reaches them or not. Which is larger depends on those counts. This frame is 64 by 64; at 1920 by 1080, with the same
0.75 candidates a ray, the same scene would hand its rays about 1,555,200, and the grid's 3,200 would be small beside
them. What holds at every size is that a rebuild pays for every triangle it rebuilds, every frame, seen or not: hence
refitting, rebuilding rarely, and building what does not move once. How long either takes depends on the GPU. App A
times it on the course's GPU (Step 5), which runs its work on the CPU: those times stand for no other GPU.

## Step 5 · Two apps: a sunflower, and a city {background}

Steps 1 to 4 counted the work. Now two apps of yours do the two things a renderer does about it, and draw something
worth looking at. As in Lessons 115 and 116, both build every structure by hand, with the extension's own calls:
Lesson 118 writes the framework's builder.

**App A, a sunflower.** A head of seeds facing you, each seed a low cone of 32 triangles, all in one bottom level. The
head **grows** by 80 seeds every second frame, from 80 to 640, and **swirls** every frame, its outer seeds faster than
its inner ones. A frame that added seeds must **rebuild** the bottom level, mode `BUILD`: an update keeps the triangles
the structure was built with and may not add one (the specification's rule, in Step 12). A frame that only swirled, with the same seeds, **refits** it, mode
`UPDATE`. So the structure is made once for the largest head, and each frame decides which it does:

@figure grow

Each frame's rebuild or refit is timed with your [Lesson 80](lesson:80) timer, and read a frame later, once the work
has run. Under the flower, one bar a frame: orange for a rebuild, blue for a refit, its height its time as a share of
the longest. The bottom level is built by hand, and traced through a top level of one record, as
[Lesson 115](lesson:115)'s apps did. `RunApps` captures frame 15 of 16.

**App B, a city.** 256 towers that never move, each a record naming one cube, scaled and stood in its place; six
drones, each a record naming one sphere, on circles through the city. The towers are one top level, **built once** in
`Setup`; the drones a second, **rebuilt every frame**. A rebuild of the city each frame would draw the same picture, at
the price of a build over 256 records for 6 that [[moved]]. The drones' top level lives in a **ring** of two slots
([Lesson 37](lesson:37)): frame f builds into slot `SlotFor(f)`, and the other slot still holds the last frame's drones,
which the shader draws faintly, as a trail. The records are [Lesson 114](lesson:114)'s, each made by `MakeInstance`
from a transform and a custom index, its colour.

@figure split

@image 117-reference-a.png,117-reference-b.png The two finished apps, as `RunApps` captures them, 512 by 512 each: App A's frame 15, and App B's frame 11.

The times under the flower are the course's GPU's, and no check reads them: on this busy two-core machine they change
from run to run. One run, the reference app's in `renders/appvariants.out`, one line for each frame read:

@terminal renders/appvariants.out 11-26

In this run the first refit, of 2,560 triangles, took about a third of the first rebuild's time (2.615 ms against
8.063 ms); from 5,120 triangles on, each refit took within 1.1 ms of the rebuild of the same seeds, two of them longer
than the rebuild, the one of 12,800 by 1.074 ms. The first rebuild is also the first build the app ever ran. The course's GPU is a CPU, and
nothing here says how it refits; on another GPU the bars will stand otherwise. What the app does depends on no time:
a head that grew is rebuilt because it must be, and one that only swirled is refitted because it may be.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`; the validation layer is 1.4.357, on lavapipe, with the
framework's own messenger, which reports and lets the call go on). Run a14 was made again on 23 November, with the reference framework of that
day, and is at the end of the file. A run named a.. changes
App A, b.. App B; the lessons are those each mistake belongs to: this lesson's (117), and the older ones the apps use
(115, 80, 114, 37):

| Run | The mistake | Lesson | What `RunApps` said |
|---|---|---|---|
| a01 | a head that grew refitted, mode `UPDATE`, with its new count: only frame 0 rebuilt | 117 | passes, 7 of 7 |
| a02 | the head rebuilt every frame, mode `BUILD`, even when it only swirled | 117 | stage 5, 5 of 7 |
| a03 | the geometry described every frame for the first growth's seeds | 117 | stage 5, 5 of 7 |
| a04 | the frame's points placed but never copied into the vertex buffer | 117 | stage 5, 4 of 7 |
| a05 | the bottom level made for the first growth's seeds, not the largest head | 117 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-10126`, `-12258`, `-12259`; exit code 139 |
| a06 | the top level built in frame 0 only | 117 | stage 5, 5 of 7 |
| a07 | the bottom level made without `ALLOW_UPDATE` | 117 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`; exit code 139 |
| a08 | the refit's source structure not set | 117 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630` |
| a09 | no barrier between the bottom level's build or refit and the top level's build | 115 | passes, 7 of 7 |
| a10 | no barrier between the top level's build and the trace | 115 | stage 4: "READ_AFTER_WRITE hazard detected" at the dispatch |
| a11 | the head's record made without the bottom level's address | 115 | stage 4: `Setup` fails at "structures": InvalidArgument, "MakeInstance refused the head's record" |
| a12 | the ray query started and never walked: no `rayQueryProceedEXT` | 115 | stage 3: "The shader walks each ray through the top level" |
| a13 | the points read by a stride of 16 bytes, where a point is 12 | 115 | stage 5, 4 of 7 |
| a14 | the timer's queries never reset before they are written | 80 | stage 4: `VUID-vkCmdWriteTimestamp2-None-03864`, for each query |
| a15 | region 1's `End` written before the work, its `Begin` after | 80 | stage 5, 3 of 7: every bar red |
| a16 | each frame's times read in the same frame, before its submit | 80 | stage 4: `VUID-vkGetQueryPoolResults-None-09401` |
| a17 | region 1 begun and never ended | 80 | stage 5, 3 of 7: every bar red |
| a18 | a timer of one region, where the frame uses two | 80 | stage 4: the assertion "a region past the timer's last"; exit code 134 |
| a19 | as a15, and every available region taken as a time, without `ValidateTimings` | 80 | passes, 7 of 7 |
| a20 | every refit given the build's scratch, not the update's | 117 | passes, 7 of 7 |
| b01 | the city's binding given this slot's drones: the towers never traced | 117 | stage 5, 1 of 6 |
| b02 | the drones' top level built in `Setup` only, never in a frame | 117 | stage 5, 4 of 6 |
| b03 | the drones' query as far as the city's, its hit drawn even behind a tower | 117 | stage 5, 5 of 6 |
| b04 | the city's top level rebuilt every frame too | 117 | passes, 6 of 6 |
| b05 | no barrier between the drones' build and the trace | 117 | stage 4: "READ_AFTER_WRITE hazard detected" at the dispatch |
| b17 | the three queries started and never walked | 117 | stage 3: "The shader walks each ray through the top levels" |
| b18 | the drones' query started and never walked, the other two walked | 117 | stage 5, 5 of 6 |
| b19 | the trail's query as far as the city's | 117 | passes, 6 of 6 |
| b21 | no barrier after a build in `Setup` | 115 | passes, 6 of 6 |
| b06 | the towers' custom index left 0 | 114 | stage 5, 4 of 6 |
| b07 | the records' transforms copied row by row | 114 | stage 5, 0 of 6 |
| b08 | the towers [[moved]] into place but never scaled | 114 | stage 5, 3 of 6 |
| b09 | the towers scaled after they are [[moved]]: scale times translate | 114 | stage 5, 1 of 6 |
| b10 | the shader colours by the instance's index among the records | 114 | stage 3: "The shader colours by the instance's custom index" |
| b11 | slot 0 for every frame: written, built and traced | 37 | stage 5, 5 of 6 |
| b12 | the frame's slot built, the other slot's set bound for the trace | 37 | stage 5, 4 of 6 |
| b13 | the frame's records written into the other slot's buffer | 37 | stage 5, 3 of 6 |
| b14 | both slots' top levels built from slot 0's records | 37 | stage 5, 4 of 6 |
| b15 | the slots made in `Setup` but not built there | 37 | passes, 6 of 6 |
| b16 | a ring of one slot | 37 | stage 5, 5 of 6 |
| b20 | each slot's set binds its own slot at binding 3, the trail's | 37 | stage 5, 5 of 6 |

Four of them, as `RunApps` captured them. In App A, the points never copied: frame 15's 640 seeds
stand every one where `MakeHead` placed it for frame 0, while the chart, which reads only times, is right (run a04);
and region 1's two timestamps swapped: every bar is red, no time, though the flower is right (run a15):

@image 117-a04-points-not-copied.png,117-a15-begin-end-swapped.png Left: App A with the points never copied (run a04). Right: with region 1's timestamps swapped (run a15).

In App B, slot 0 for every frame: the trail stays where frame 0 put the drones, since the other slot, built in
`Setup`, is never built again (run b11); and the
drones' query as far as the city's: drone 2 shows through the tower in front of it, at the top left, and so do parts of the red and green drones (run b03):

@image 117-b11-one-slot.png,117-b03-drones-reach-everything.png Left: App B with one slot for every frame (run b11). Right: with the drones' query reaching past the towers (run b03).

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: Lesson 115's at stage 3, 4 and 5 (a10 to a13); Lesson 80's by the chart's colours (a15, a17) and at stage 4
(a14, a16, a18); Lesson 114's at stage 3 and by the picture (b06 to b10); Lesson 37's by the drone and the trail (b11 to b14, b16, b20).

Eight mistakes pass, each for a reason measured and said where the code is written. The layer 1.4.357 does not report
a refit whose count differs from its build's (`VUID-vkCmdBuildAccelerationStructuresKHR-primitiveCount-03769`), and
the course's GPU drew it right (a01): that is a rule of the specification, checked only by reading it, as Lesson 116,
Step 3 found for another rule of updates. No barrier between the two levels' builds passed synchronization
validation (a09), as in Lesson 116 (its run a11). Without `ValidateTimings`, the swapped region's times, 2 to the 64
less a few million nanoseconds, are taken as times: every bar is as tall as every other, and the log says 18 million
million milliseconds (a19). The city rebuilt every frame draws the same picture, at a cost no check measures (b04).
And slots never built before frame 0 traced one of them: the layer said nothing, and by frame 11 both had been built
(b15). A refit given the build's scratch: on the course's GPU the two scratch sizes are equal, and the layer reported
nothing (a20). The trail's query walked as far as the city's changed no pixel a check reads (b19). And no barrier
after a build in `Setup` passed all five stages, as in Lesson 115 (its run a14) (b21).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/117a/Source/` (new) | `main.cpp`, `Sunflower.hpp`, `Sunflower.cpp`, `Shaders/sunflower.comp` | 8 to 13 |
| `Apps/117b/Source/` (new) | `main.cpp`, `Skyline.hpp`, `Skyline.cpp`, `Shaders/skyline.comp` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README also gives the head: how many seeds a frame has, where each one is in a
frame, and its triangles, three short functions to copy; App B's gives the city's towers and where each drone is in a
frame. The checks read both pictures to the pixel, and this lesson is about what a build costs, not about making a
mesh. Both READMEs give their shader's first lines, the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, `Cleanup` gives back what the app made itself, and `main.cpp` is the one line that runs it. Each app also
uses two older lessons, where it needs them:

- App A uses [Lesson 80](lesson:80) (timestamps: `QueryTimestampProperties` and a `GpuTimer` of regions, reset, begun
  and ended in the frame's command buffer, [Steps 8](lesson:80#step-8) and [9](lesson:80#step-9); read without
  waiting, a region with either query unavailable no time, [Step 10](lesson:80#step-10); checked with
  `ValidateTimings`, [Step 11](lesson:80#step-11)) and [Lesson 115](lesson:115) (a bottom level and a top level built
  by hand, [Steps 11](lesson:115#step-11) and [12](lesson:115#step-12), and traced with a ray query).
- App B uses [Lesson 114](lesson:114) ([[instances]]: `MakeInstance` of a transform kept column by column and a custom
  index, [Step 9](lesson:114#step-9)) and [Lesson 37](lesson:37) (a ring: `FrameRing` and `SlotFor`,
  [Step 8](lesson:37#step-8), and what a slot holds for its frame, [Step 2](lesson:37#step-2)).

`RunApps 117` runs both apps, App A and then App B, each through the five stages; `RunApps 117a` runs only App A. Run
`RunApps.bat 117a` (Linux: `./RunApps.sh 117a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Sunflower.hpp` and `Sunflower.cpp`. The class
`Apps::Sunflower` declares its one option, refuses a growth it cannot draw, makes a device that can build acceleration
structures and trace ray queries, and each frame clears the whole target to the sky's colour and leaves it in the
layout the framework expects. Its input is the command line, which the framework reads; its result, a captured frame
of one colour. A `--growth` below 16 or above 160 comes back from `Setup` as `InvalidArgument` before any device is
made. A GPU without one of the three extensions or the three features is not chosen, and a device that cannot be made
comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21), which makes it, parses the options, calls `Setup`
   once and `ExecuteIteration` once a frame, then `Cleanup`.
2. **One option, checked before anything is made.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), called in
   the constructor, declares `--growth` and the variable it is written into: the seeds the head gains every second
   frame. Below 16 the chart has little to show; above 160 the largest head, 8 growths, would pass 40,960 triangles.
   `Setup` checks it first, where a wrong one costs nothing.
3. **Three extensions, three features.** `VK_KHR_acceleration_structure` brings the structures and their builds,
   `VK_KHR_ray_query` lets a compute shader trace, and the first requires `VK_KHR_deferred_host_operations` with it;
   `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress` turn them on, as Lesson 115's apps do
   ([Lesson 115](lesson:115#step-8), Step 8).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with the sky's colour, (0.26, 0.48, 0.78), and
   it goes on to its `FinalLayout()`. One command buffer, begun, recorded, ended and given to `Submit` once. Step 11
   replaces the clear with the picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Sunflower.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Sunflower`.
2. `Sunflower.hpp`: the class `Sunflower`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and one member: `growth_`, a `uint32_t`, `80u` at
   first.
3. `Sunflower.cpp`: the constructor passes the name `"Sunflower"` and a one-line brief to `App`, then calls
   `AddOption()`: `"growth"` into `growth_`, with a line of help.
4. In an unnamed namespace, a constant `kSky`, a `VkClearColorValue` of `0.26f`, `0.48f`, `0.78f` and `1.f`.
5. `Setup`: unless `growth_` is from `16u` to `160u`, return `Failed()` with `ErrorCode::InvalidArgument` and a
   sentence that names the option and the value given.
6. Then return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; `RequireExtension()`
   of the three names; `Require()` of `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`; return
   `CreateDevice()` given that set, moved in.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `kSky`, over its one level and one layer; move it on to its `FinalLayout()`; end the
   command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Sunflower`, derived from `FRG::Framework::App`, in `Source/Sunflower.hpp` and `Source/Sunflower.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`--growth` from 16 to 160, tested at the top of `Setup`; otherwise `InvalidArgument`, with the option and the value in the sentence | the README's range. Measured, `--growth 10`: "InvalidArgument: --growth must be from 16 to 160; it is 10", exit code 1 (run option-growth). No check of `RunApps` runs with another growth: checked only by reading it, and by trying it.
the three extensions and the three features | Lesson 115, Step 8 measured the third extension, `VK_KHR_deferred_host_operations`, and each feature left out: stage 4 stops. The other two extensions are the ones whose calls and shader instructions the app uses.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | the framework starts every frame with the target in `UNDEFINED`, reads it from its final layout after the frame, and checks that a frame submitted once (Lesson 37, Step 19). Lesson 116, Step 6 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.

@checks Stage 3 first looks for `Source/Shaders/sunflower.comp`, which Step 9 writes: no check is read until then.

@hint
Lesson 116's App A started the same way: its Step 8 is this step with another option and a fourth extension. `Require`
takes a pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the
set, so the calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Sunflower>(argc, argv)

Sunflower(): App("Sunflower", "A sunflower that grows and swirls: ...")
    AddOption("growth", "How many seeds the head gains ...", growth_)

Setup:
    if not (16 <= growth_ <= 160):
        return Failed(InvalidArgument,
                      "--growth must be from 16 to 160; it is " N)
    return RunSteps("Setup", {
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
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kSky, the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The shader: the seeds, the petals, and the chart {think}

@job
`Shaders/sunflower.comp`, new: the whole picture, before there is anything to trace. One invocation for each pixel. In
the bottom 100 rows it draws the chart: sixteen slots, each with the bar the app wrote for it, coloured by what the
frame did. Everywhere else it sends one ray from the eye through the top level with a ray query and writes the pixel:
a seed's colour by its age, shaded as a low dome; where no seed is struck, the head's dark backing, a petal, or the
sky. Its inputs: the picture, the top level and the chart in set 0, and the frame's seed count and head radius in the
push constants. Its result: one pixel each. An invocation past the picture's edge writes nothing.

@idea
1. **The chart first, by rows.** The chart is drawn in pixels, not traced: the bottom 100 rows are the panel, and
   slot k spans one sixteenth of the width less 32, from x = 16. A bar stands in the middle three fifths of its slot,
   12 rows up from the bottom, as tall as its share of 76 rows, and never less than 3, so a short time still shows its
   colour. The colour is the bar's kind: what the frame did, or that it has no time.
2. **The ray, from a pinhole.** Lesson 115's App B made its ray from a pinhole camera written into the shader
   ([Lesson 115](lesson:115#step-16), Step 16). Here the eye looks straight down -z at the head, which faces it, so
   the direction is the pixel's place on the screen, scaled by the tangent of half the angle of [[view]], and -1.
3. **Walk it.** `rayQueryInitializeEXT` with the top level, the opaque flag and the cull mask 0xFF starts a query;
   `rayQueryProceedEXT` walks it a step and returns false when the walk is over, so it is called until it does
   ([Lesson 115](lesson:115#step-9), Step 9). Opaque: nothing is handed to the shader on the way, as Step 3
   measured, and the walk commits the nearest hit itself.
4. **Which seed, and how old.** Every seed has 32 triangles, in the order of the seeds, so the primitive index over 32
   is the seed's number. Seed 0 is the first the head had, at its middle; the newest are at its rim. The age, the seed
   over the frame's seeds less one, mixes a dark brown into a gold.
5. **A dome, from the barycentrics.** Each triangle's first corner is the seed's centre, which stands towards the eye.
   `rayQueryGetIntersectionBarycentricsEXT` gives the weights u and v of the second and third corners; the first's is
   1 - u - v, 1 at the centre and 0 on the rim. Brightness from it shades each flat cone like a dome.
6. **No seed: where the ray meets the head's plane.** z = 0, at the distance 3.5 along a direction whose z is -1
   before it is normalized. Inside the head's radius, the backing; just past it, 21 petals, each as wide as a sine of
   how far out it is; beyond, the sky.

@plan
1. The README's first lines: GLSL 4.60, the ray query extension, the 8 by 8 group, the picture at binding 0, the
   scene at binding 1, the chart's block of 16 `vec4` at binding 2, the push constants with `seeds` and `radius`.
2. The README's constants: the eye, the tangent `0.56`, `32u` triangles a seed, the colours, the petals' reach `0.42`
   and count `21.0`, the chart's `100` rows and its four colours.
3. `main`: the pixel from `gl_GlobalInvocationID`; return if it is outside `imageSize()`.
4. If the pixel is in the bottom 100 rows: the panel's colour; the slot's width, the slot and the place in it; in the
   middle three fifths of a slot below 16, the bar's kind and height; if the kind is not 0 and the row is within the
   bar, the kind's colour. `imageStore()` and return.
5. The ray: the screen position of the pixel's centre, the aspect, the direction, normalized.
6. A `rayQueryEXT`; `rayQueryInitializeEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the eye, `0.0`, the
   direction and `100.0`; `rayQueryProceedEXT()` in a loop until it returns false.
7. A committed triangle: the seed from `rayQueryGetIntersectionPrimitiveIndexEXT()` over 32; the age; the centre's
   weight from `rayQueryGetIntersectionBarycentricsEXT()`; the README's mix, times the dome's shade.
8. Otherwise: the point on the plane z = 0, its distance from the middle, how far past the head it is as a share of
   the petals' reach, and the angle's place within its petal; the backing, a petal or the sky. `imageStore()` the
   colour, alpha 1.

@rules
the first lines exactly as the README gives them | they are the contract with the app: set 0, binding 0 the picture, binding 1 the scene, binding 2 the chart, and 8 bytes of push constants (Step 11 makes the [[layout]] that matches them).
`rayQueryProceedEXT` called until it returns false | the walk is what finds the hit. Measured without it: stage 3 stops, "The shader walks each ray through the top level" (run a12).
a bar's colour by its kind: 1 orange, 2 blue, 3 red; nothing for 0 | the four checks of the chart read each bar's foot, at row 500 (12 above the bottom): (31, 500) and (451, 500) orange, rgb(242, 115, 31); (61, 500) and (421, 500) blue, rgb(51, 178, 217).
a bar at least 3 rows tall | the foot is read whatever the time: the shortest bar still shows its colour. The heights are this machine's times, and no check reads them.
the seed as the primitive index over 32, its age over the frame's seeds less one, its shade from the first corner's weight | the README's colours: the checks at (256, 75) and (273, 93) expect a seed's rgb(202, 147, 33) and rgb(177, 126, 29), within 8.
the backing inside the head's radius, from the push constants | the check at (322, 112) expects the backing, rgb(33, 17, 5), where a seed was in frame 14.
an invocation outside the picture returns | the group is 8 by 8; a picture whose sides are not multiples of 8 has invocations past its edge (Lesson 56). At 512 by 512 there are none, so no check sees it: checked only by reading it.

@checks

@hint
The ray is simpler than Lesson 115's App B's: the eye looks straight down -z, so there is no `forward`, `right` and
`up` to work out. `fract(x)` is x less its whole part, and `atan(y, x)` is the angle of the point (x, y). The trap: the
chart's test comes first and returns, so no ray is sent for its rows.

@pseudo
pixel = gl_GlobalInvocationID.xy; outside imageSize: return
if pixel.y >= size.y - 100:
    colour = kPanel; slot = (size.x - 32) / 16
    along = (pixel.x - 16) / slot; k = floor(along); in = fract(along)
    if pixel.x >= 16 and k < 16 and 0.2 <= in < 0.8:
        kind = chart.bars[k].x; base = size.y - 12
        height = max(3, chart.bars[k].y * 76)
        if kind != 0 and pixel.y <= base and base - pixel.y < height:
            colour = kRebuild, kRefit or kNotATime, by kind
    imageStore(picture, pixel, (colour, 1)); return
screen = (pixel + 0.5) / size * 2 - 1
direction = normalize(screen.x * aspect * 0.56, -screen.y * 0.56, -1)
rayQueryInitializeEXT(q, scene, Opaque, 0xFF, kEye, 0, direction, 100)
while rayQueryProceedEXT(q): nothing
if committed triangle:
    seed = committed primitive / 32
    age = seeds > 1 ? seed / (seeds - 1) : 1
    centre = 1 - bary.x - bary.y, bary the committed barycentrics
    colour = mix(kOld, kNew, age) * (0.45 + 0.55 * centre)
else:
    plane = kEye + (kEye.z / -direction.z) * direction; r = length(plane.xy)
    reach = (r - radius) / 0.42
    around = fract(atan(plane.y, plane.x) / 2 pi * 21) - 0.5
    r <= radius: kOld * 0.5
    reach < 1 and |around| < 0.45 sin(pi clamp(0.15 + 0.85 reach)):
        kPetal * (1 - 0.35 reach)
    else: mix(kSkyLow, kSkyHigh, clamp(0.5 - 0.6 * screen.y, 0, 1))
imageStore(picture, pixel, (colour, 1))

@mine

@seen Every stage runs now. Stage 3 finds the walk in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky, and every check of the picture fails.

## Step 10 · The head, and two structures made for the largest {think}

@job
`Sunflower.hpp` and `Sunflower.cpp` again: the head's buffers, where a build can read them and the CPU can write the
points again, and the two structures, made but not built. Two steps of `Setup`: `"head"`, done by `MakeHead`, and
`"structures"`, done by `MakeStructures`, which uses a new `CreateStructure`: the sizes, the structure's buffer, the
structure, its scratch for builds and for updates, and its address, for the most primitives it will ever hold. Its
result: the buffers, the geometry of the largest head, the two structures and the one record, kept as members, and two
lines in the log. A mesh that `ValidateTriangles` refuses, or a record `MakeInstance` refuses, is `InvalidArgument`.
`Cleanup` destroys both structures.

@idea
1. **The head, given.** The README's three functions: `SeedsAt` says how many seeds a frame has, `PlaceSeeds` where
   each one's 33 points are in that frame, `SeedIndices` the 32 triangles of each. The spacing between seeds is 1 over
   the square root of the largest head's seeds, so the full head has radius 1 whatever `--growth` is.
2. **Buffers for the largest head, once.** 640 seeds at the default: 21,120 points, 20,480 triangles. Every frame
   writes its own seeds' points into the same buffer, and a smaller head uses its first seeds: the indices of seed k
   name only seed k's points, so the first N seeds' indices are a whole mesh of N seeds. `Resources::HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19) makes both, host-visible and mapped.
3. **The geometry of the first N seeds.** A `TriangleMeshDesc` over the buffers' addresses, with N x 33 points and
   N x 96 indices: `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) gives the geometry and its range.
   `DescribeSeeds` makes it for any N; this step asks it for the largest.
4. **Sizes for the most it will hold.** `vkGetAccelerationStructureBuildSizesKHR` takes the most primitives a build
   will have, and the sizes it gives hold for any build of as many or fewer. A head that grows needs a structure that
   fits its largest self from the start: one made for the first frame's 80 seeds would be too small for the second
   growth. So the structure, its buffer and both scratch buffers are made once, here, for 20,480 triangles, and no
   frame allocates.
5. **Made, not built.** `CreateStructure` is Lesson 115's build by hand ([Lesson 115](lesson:115#step-11), Step 11),
   stopped before the build: every frame builds or refits, so `Setup` builds nothing. Its update scratch, of
   `updateScratchSize`, is made when the flags allow updates, as Lesson 116's apps made theirs.
6. **The flags.** The head's bottom level is refitted on the frames it only swirls, so it is made with `ALLOW_UPDATE`:
   a structure built without it may never be updated. `PREFER_FAST_BUILD` asks for a quicker build at some cost to the
   tree, since it is rebuilt or refitted every frame. The top level, one record, is built anew every frame, and needs
   no update.
7. **One record.** The head where it is: the identity transform, the bottom level's address, which exists from the
   moment the structure is made, before any build. `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) writes the
   record. The build reads it at an address that must be a multiple of 16, and a buffer's own address need not be
   one: so, as Lesson 115's apps do ([Lesson 115](lesson:115#step-12), Step 12), the buffer is 15 bytes larger than
   the record, which goes at its first address that is a multiple of 16.

@plan
1. `Sunflower.hpp`: a struct `Structure`, public: `handle`, `storage`, `address` and `flags` as Lesson 116's, then
   `buildScratch` and `updateScratch`, each an `std::optional` of `Resources::Buffer` with its `VkDeviceAddress`
   beside it. The override `Cleanup`.
2. The functions `MakeHead`, `CreateStructure` (the type, the geometry, the most primitives, the flags, the structure
   to fill) and `MakeStructures`; the members `points_`, a vector of `glm::vec3`; `vertices_`, `indices_` and
   `instances_`, optional buffers; `headGeometry_`, a `RayTracing::BlasGeometry`; `head_` and `field_`, structures;
   `fieldGeometry_`, a `VkAccelerationStructureGeometryKHR`.
3. `Sunflower.cpp`: the README's constants and functions in the unnamed namespace; then `kHeadFlags`, the flags
   `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR` and `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR`,
   and `kFieldFlags`, `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR` alone.
4. `MakeHead`: the most seeds, `growth_` times `kGrowths`; `PlaceSeeds()` of them for frame `0u` into `points_`, with
   the spacing 1 over their square root; `SeedIndices()` of them; two `HostBuffer()`s, usages build input, read only,
   and shader device address.
5. `DescribeSeeds`, a function of the file: the two buffers' `DeviceAddress()`es, a mesh of N seeds' points (stride 12
   bytes) and indices, `ValidateTriangles()` (a sentence back: `Failed()` with `InvalidArgument`), `DescribeTriangles()`
   into the geometry it is given.
6. `CreateStructure`: Lesson 115's, with the sizes asked for the most primitives and the flags given; the build
   scratch into `buildScratch`; if the flags have `ALLOW_UPDATE`, an update scratch of `updateScratchSize` the same way;
   both addresses rounded up with `AlignUp()`; no build; the address; the log line of the README.
7. `MakeStructures`: `DescribeSeeds()` of the most seeds into `headGeometry_`; `CreateStructure()` of a bottom level,
   its primitives, `kHeadFlags`, into `head_`.
8. One record through `MakeInstance()`: the identity transform, `blas` the head's address; an empty result returns
   `Failed()` with `InvalidArgument`. A `BufferBuilder()` of its size plus `15u`, usage build input, read only, and
   shader device address, host visible, into `instances_`; its `DeviceAddress()` rounded up to `16u` with
   `RayTracing::AlignUp()`; `Write()` the record at that address less the buffer's. `fieldGeometry_` of type
   [[instances]] at the rounded address; `CreateStructure()` of a top level, 1 primitive,
   `kFieldFlags`, into `field_`.
9. `Cleanup`: destroy `field_` and `head_` where each exists. `Setup`: the steps `"head"` and `"structures"`.

@rules
== The head's buffers
the README's three functions, as given | the checks read the seeds to the pixel, and Steps 11 to 13 place the same seeds every frame.
the buffers made for the largest head, `--growth` x 8 seeds, once | every frame writes its seeds into the same buffers, and a build reads them by address (Lesson 115, Step 10).
== The structures
the bottom level's sizes asked for the largest head's triangles | a build's structure must be at least the size the sizes query gave for that build's primitives (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-10126`). Measured with the structure made for the first growth's seeds: the layer reported `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-10126` and the build's scratch rule `-12258` at frame 2's build, then the update's scratch rule `-12259` at the refits after it, and the app crashed, exit code 139 (run a05).
the bottom level made with `ALLOW_UPDATE` | an update's source "must have previously been constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`). Measured without it: it then had no update scratch, the first refit was recorded with a scratch address of 0, the layer reported that (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`), and the app crashed, exit code 139. The rule itself, 03667, the layer 1.4.357 did not report, as Lesson 116, Step 3 found (run a07).
a scratch buffer for builds and one for updates, each of its own size, made once, its address rounded up | a build's scratch must hold `buildScratchSize` bytes from its address, an update's `updateScratchSize` (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12258` and `-12259`), at a multiple of `minAccelerationStructureScratchOffsetAlignment` (`-03710`). On the course's GPU the two sizes are equal (the log below), and the alignment is 8.
the record's `blas` the bottom level's address | `MakeInstance` refuses a record without one (Lesson 114, Step 9). Measured: `Setup` stops at "structures", InvalidArgument, "MakeInstance refused the head's record" (run a11).
the record at the instance buffer's first address that is a multiple of 16, the buffer 15 bytes larger | "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`, Lesson 115, Step 12); nothing promises a buffer's address is one. On the course's GPU every one was, and the rounding changes nothing; on your AMD RX 9070 XT, three apps of Lessons 115 and 116 (115b, 116a, 116b) each had one that was not. Checked only by reading it here.
`Cleanup` destroys both structures, asking for the device only where one exists | each is a Vulkan handle the app made itself, and `Cleanup` also runs after a `Setup` that failed before there was a device (Lesson 115, Step 11 measured the leak the layer reports).

@checks No check of the picture reads this step yet: the picture is still the sky. Stage 4 runs `Setup` under the validation layer.

@hint
Lesson 116's App A's `BuildStructure` is this step's `CreateStructure` with the build taken out: keep its scratch
lambda, and call it for the build's size and, with `ALLOW_UPDATE`, for the update's. The sizes take a pointer to the
most primitives, one number a geometry. The trap: `DescribeSeeds` is asked for the largest head here, so the sizes are
the largest head's; the frames ask it for their own seeds.

@pseudo
MakeHead:
    most = growth_ * kGrowths
    PlaceSeeds(most, 0, 1 / sqrt(most), points_)
    vertices_ = HostBuffer(points_, BUILD_INPUT_READ_ONLY | ADDRESS)
    indices_  = HostBuffer(SeedIndices(most), the same usages)

DescribeSeeds(vertices, indices, seeds, out):
    mesh = {vertices' address, seeds * 33, stride 12,
            indices' address, seeds * 96}
    ValidateTriangles(mesh): a sentence: Failed(InvalidArgument, ...)
    out = DescribeTriangles(mesh)

CreateStructure(type, geometry, most, flags, out):
    sizes for most primitives, flags, mode BUILD
    out.storage, out.handle on it: Lesson 115's; out.flags = flags
    scratch(sizes.buildScratchSize, out.buildScratch, its address)
    if flags has ALLOW_UPDATE:
        scratch(sizes.updateScratchSize, out.updateScratch, its address)
    out.address; log the README's line. No build.

MakeStructures:
    DescribeSeeds(vertices_, indices_, most, headGeometry_)
    CreateStructure(BOTTOM_LEVEL, headGeometry_, its primitives,
                    kHeadFlags, head_)
    record = MakeInstance({identity, blas head_.address}); empty: Failed
    instances_ = BufferBuilder: the record's bytes + 15, ...; Build()
    address = AlignUp(its DeviceAddress(), 16); Write the record there
    fieldGeometry_ = instances at that address
    CreateStructure(TOP_LEVEL, fieldGeometry_, 1, kFieldFlags, field_)

@mine

@seen The same picture. The app's log, `Apps/117a/Output/RunApps/Sunflower.log`, has its first lines of its own, which on the course's GPU read (from the finished app's run: these lines do not change after this step; in the log each also has the time, the level and the file):

@terminal renders/appvariants.out 9-10

## Step 11 · Every frame: the seeds, a rebuild, and the trace {think}

@job
`Sunflower.hpp` and `Sunflower.cpp` again: what makes the picture. Three more steps of `Setup`: the picture and the
chart's buffer, the set, the pipeline. And every frame, in place of the clear: the frame's seeds placed and copied into
the vertex buffer, their geometry described, the bottom level built, a barrier, the top level built, a barrier, the
trace, the picture blitted onto the target. In this step every frame rebuilds: Step 12 decides when a refit is enough.
A geometry `ValidateTriangles` refuses ends the frame with `InvalidArgument`.

@idea
1. **The frame's seeds.** `SeedsAt` of the frame's index, `PlaceSeeds` for it, and the points copied into the vertex
   buffer's mapping. The framework waited for the last frame's fence before this frame began
   ([Lesson 37](lesson:37#step-19), Step 19), so the GPU reads neither buffer now.
2. **A build in the frame.** `RecordBuild` records one command of the type, the geometry, its primitives and a mode,
   into the structure the app made, with the scratch kept for it. This step always gives mode `BUILD`, so the
   bottom level is built anew from the frame's points: whatever the seeds did, it is right, at a rebuild's cost.
3. **The top level after it.** The top level keeps a box round its bottom level, worked out when it was built: a
   bottom level that changed leaves it stale, though its one record did not change. So it is built again every frame,
   after the bottom level. A barrier between, from the build stage's acceleration-structure writes to its reads, and
   one after, to the compute shader's reads: the two builds and the trace each read what the one before wrote.
   `Sync::RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) records one barrier from a stage and its
   accesses to a stage and its accesses, and returns nothing.
4. **The picture, the set, the pipeline.** An image of the app's own, `R8G8B8A8_UNORM`, storage and transfer source,
   blitted onto the target, as Lesson 115's apps do ([Lesson 115](lesson:115#step-13), Step 13): the target is a
   swapchain image with `--window`, made without storage usage. The chart's buffer, 16 `vec4`s, all 0 for now: no bar.
   One set of three bindings, written once; a pipeline of the shader and its 8 bytes of push constants.
5. **The push constants.** The frame's seeds, for the age, and the head's radius, the spacing times the square root of
   the seeds less a half, plus the seed's own 0.85 of the spacing: where the last seed's rim is.

@plan
1. `Sunflower.hpp`: the function `RecordBuild`, const: the command buffer, the type, the geometry, the primitives,
   the mode and the structure. The struct `ChartBar`, public, one `glm::vec4` named `value`; the struct `Head`, public,
   `seeds` a `uint32_t` and `radius` a `float`. The functions `MakePicture`, `MakeSet` and `MakePipeline`; the members
   `picture_`, `chart_`, `setLayout_`, `sets_`, `set_`, `pipeline_` and `groups_`, as Lesson 115's.
2. `Sunflower.cpp`: `kGroup`, `8u`, and `kChartBars`, `16u`. `RecordBuild`: an info of the type, the structure's
   `flags`, the mode given, the structure as destination, one geometry, the build scratch's address; a range of the
   primitives; `vkCmdBuildAccelerationStructuresKHR()` through `Functions()`.
3. `MakePicture`: the picture, as Lesson 115's; then a `HostBuffer()` of `kChartBars` empty `ChartBar`s, usage storage
   buffer, into `chart_`.
4. `MakeSet`: a [[layout]] of three bindings for the compute stage, a storage image, an acceleration structure, a storage
   buffer; a pool of one set with one of each; the set; `DescriptorWriter()` of the picture in `GENERAL`, `field_`'s
   handle and the chart's whole buffer.
5. `MakePipeline`: `DispatchFor()`, and `ValidateDispatch()` against `QueryComputeLimits()`, as Lesson 115's; the shader
   `Shaders/sunflower.comp`, the [[layout]], a push constant range of the size of `Head`.
6. `ExecuteIteration`, before the begin: `SeedsAt()` of the frame's `Index()`; the spacing; `PlaceSeeds()` into
   `points_`; `std::memcpy()` of them into the vertex buffer's `MappedData()`; `DescribeSeeds()` of the frame's seeds
   into `headGeometry_`, returning its error.
7. After the begin: `RecordBuild()` of the bottom level, `headGeometry_`, its primitives, mode `BUILD`, `head_`; a
   `RecordMemoryBarrier()` from the build stage's acceleration-structure writes to its reads; `RecordBuild()` of the top
   level, `fieldGeometry_`, `1u`, mode `BUILD`, `field_`; a barrier from the same writes to the compute shader's reads.
8. The trace: the picture to `GENERAL`, the pipeline and the set bound, the `Head` pushed, the dispatch, the picture to
   `TRANSFER_SRC_OPTIMAL`; the blit onto the target and its final layout, as Lesson 115's. `Setup`: the steps
   `"picture"`, `"set"` and `"pipeline"`.

@rules
== The frame's data
the points placed for the frame's index and copied into the vertex buffer before the build is recorded | a build reads the vertex buffer when it runs. Measured with the points placed and never copied: the head stays as `MakeHead` placed it for frame 0, and the three checks of the seeds fail: 4 of 7 (run a04).
the geometry described for the frame's seeds | the build's primitives are the seeds' triangles. Measured with the first growth's seeds described every time: only the first 80 seeds were built, and the two checks of the outer seeds fail: 5 of 7 (run a03).
== The builds
the top level built every frame, after the bottom level | it keeps the bottom level's bounds as they were at its own build. Measured with the top level built in frame 0 only: the newest seeds and the swirled seed at the rim are missed, 5 of 7 (run a06). The rays miss whatever has grown past the head of frame 0.
a barrier between the two builds: build-stage writes to build-stage reads | the top level's build reads the bottom level. Measured without it: all five stages pass, and synchronization validation said nothing (run a09). Checked only by reading it.
a barrier between the top level's build and the trace: build-stage writes to the compute shader's reads | the shader reads the top level. Measured without it: synchronization validation reported "READ_AFTER_WRITE hazard detected" at the dispatch, and stage 4 stops (run a10).
== The picture
the picture blitted onto the target, the set written once | as Lesson 115, Step 13; the set never changes, since the structures are made once and only rebuilt. Until this step blits, every check of the picture fails: Step 10's 0 of 7. That the set is written once and not every frame, no check reads: checked only by reading it.
the push constants the frame's seeds and the head's radius | the shader's age and backing: the check at (322, 112) reads the backing inside the radius.

@checks

@hint
`DescribeSeeds` is the function of Step 10; now each frame calls it for its own seeds. The barriers are
`Sync::RecordMemoryBarrier`, as in Lesson 116's frames. The trap: the top level. Its record never changes, so it looks
as if it could be built once; but it holds its bottom level's bounds, and those grow with the head.

@pseudo
RecordBuild(cb, type, geometry, primitives, mode, s):
    info: type, flags s.flags, mode, dst s.handle, 1 geometry,
          scratch s.buildScratchAddress
    range = {primitives}; vkCmdBuildAccelerationStructuresKHR(cb, 1, ...)

ExecuteIteration(frame):
    seeds = SeedsAt(frame.Index(), growth_)
    spacing = 1 / sqrt(growth_ * kGrowths)
    PlaceSeeds(seeds, frame.Index(), spacing, points_)
    memcpy(vertices_'s MappedData, points_, their bytes)
    DescribeSeeds(vertices_, indices_, seeds, headGeometry_)
    begin cb
    RecordBuild(cb, BOTTOM_LEVEL, headGeometry_, its primitives,
                BUILD, head_)
    barrier: BUILD stage AS writes -> BUILD stage AS reads
    RecordBuild(cb, TOP_LEVEL, fieldGeometry_, 1, BUILD, field_)
    barrier: BUILD stage AS writes -> COMPUTE SHADER AS reads
    picture to GENERAL; bind the pipeline and set_
    push {seeds, spacing * (sqrt(seeds - 0.5) + 0.85)}; dispatch
    picture to TRANSFER_SRC; blit onto the target, as Lesson 115's
    end cb; return frame.Submit(cb)

@mine

@seen The flower, as frame 15 has it, rebuilt from its points in every frame. The three checks of the seeds pass; the chart is empty, since no time has been written into it yet, and its four checks fail.

## Step 12 · Rebuild when it grew, refit when it swirled {think}

@job
`Sunflower.hpp` and `Sunflower.cpp` again: the decision this lesson is about. Each frame compares its seeds with
those of the last build. A head that grew has its geometry described again and its bottom level rebuilt, mode
`BUILD`; one with the same seeds is refitted, mode `UPDATE`, the structure its own source, with the update's scratch.
`RecordBuild` takes either mode.

@idea
1. **What a refit may not do.** An update keeps the triangles the structure was last built with, and [[moves]] their
   boxes to the points the buffers hold now. Its primitives "must have the same value which was specified when
   srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-primitiveCount-03769`). A head
   with more seeds has more triangles: it must be rebuilt.
2. **What a refit is for.** The same seeds, swirled: the same triangles at new places. A refit [[moves]] the boxes and
   keeps the tree, which is less work than a rebuild where the GPU is made for it. The swirl turns the outer seeds
   faster than the inner ones, so the head does not keep its shape: no transform of the record could do it, and the
   bottom level itself must change.
3. **The decision, from a count.** `builtSeeds_` is the seeds of the last build, 0 before the first, so frame 0
   rebuilds. A frame whose seeds differ grew: describe the geometry again, rebuild, and remember the count. Otherwise
   the geometry kept from the last build is the right one, since the indices and the counts are the same, and the
   refit reads the new points through it.
4. **The refit's command.** `RecordBuild` with mode `UPDATE` sets the structure as its own source, and the update's
   scratch in place of the build's; the flags are the structure's, the ones it was built with, which an update must
   name again.

@figure grow

@plan
1. `Sunflower.hpp`: the member `builtSeeds_`, a `uint32_t`, `0u` at first.
2. `RecordBuild`: if the mode is `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`, the structure's handle as
   `srcAccelerationStructure` and its update scratch's address; otherwise the build scratch's, as before.
3. `ExecuteIteration`: `grew`, whether the frame's seeds differ from `builtSeeds_`. Only if it grew: `DescribeSeeds()`
   of the frame's seeds into `headGeometry_`, returning its error, and `builtSeeds_` the frame's seeds.
4. The bottom level's `RecordBuild()`: mode `BUILD` if it grew, `UPDATE` otherwise.

@rules
a rebuild, mode `BUILD`, on a frame whose seeds differ from the last build's | a refit keeps the primitives of the last build (`VUID-vkCmdBuildAccelerationStructuresKHR-primitiveCount-03769`). Measured with a refit after each growth, the geometry described for the new seeds: all five stages pass, 7 of 7: the layer 1.4.357 does not report this rule, and the course's GPU drew the grown head right all the same. Checked only by reading it (run a01).
a refit, mode `UPDATE`, on a frame with the same seeds | the lesson's point: the cheaper of the two where the GPU is made for it. Measured with a rebuild every frame: the picture is right, and the bars of frames 1 and 13 are orange: 5 of 7 (run a02).
the refit's source the structure itself | "its srcAccelerationStructure member must not be VK_NULL_HANDLE" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630`). Measured without it: the layer reported that rule, and stage 4 stops (run a08).
the refit's scratch the update scratch | an update's scratch must hold `updateScratchSize` bytes (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12259`). On the course's GPU it is as large as the build's (Step 10's log). Measured with the build's scratch given to every refit: all five stages pass, 7 of 7, and the layer reported nothing. Checked only by reading it (run a20).
the geometry kept from the last build for a refit | an update's triangles must keep their `maxVertex` (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03764`) and their count; the points it reads are the buffer's, written this frame.

@checks

@hint
The decision is one comparison and one `if`; the mode is chosen with `?:` in the call. The trap: frame 0. With
`builtSeeds_` starting at 0, the first frame differs and rebuilds, which it must, since nothing was built before it.

@pseudo
RecordBuild: ...
    if mode == UPDATE:
        info.src = s.handle; scratch = s.updateScratchAddress
    else:
        scratch = s.buildScratchAddress

ExecuteIteration(frame):
    seeds, spacing, PlaceSeeds, memcpy: as before
    grew = seeds != builtSeeds_
    if grew:
        DescribeSeeds(vertices_, indices_, seeds, headGeometry_)
        builtSeeds_ = seeds
    ...
    RecordBuild(cb, BOTTOM_LEVEL, headGeometry_, its primitives,
                grew ? BUILD : UPDATE, head_)
    the rest as before

@mine

@seen The same picture: a refit of the swirled seeds draws what their rebuild drew. Nothing in it shows which the frame did yet; the chart, which will, is still empty.

## Step 13 · The timer: each frame's work, timed and read a frame later {think}

@job
`Sunflower.hpp` and `Sunflower.cpp` again: the bars. One more step of `Setup`, `"timer"`: the timer's properties for
the graphics queue's family, logged, and a `GpuTimer` of two regions. Each frame's command buffer resets the timer and
writes region 0 round the whole frame and region 1 round the bottom level's rebuild or refit. At the start of the next
frame, the times are read; region 1, checked against region 0 with `ValidateTimings`, becomes a bar, with what the
frame did, and is logged. The chart's buffer is written from the last 16 bars before each frame. A failed read ends the
frame with its error; a region that is no time is a red bar.

@idea
1. **The timer, Lesson 80's.** `QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) of the GPU and the
   graphics queue's family gives the nanoseconds a tick and the valid bits; `GpuTimer::Create`
   ([Step 9](lesson:80#step-9)) a pool of two queries a region. On the course's GPU: 1 ns a tick and 64 valid bits.
2. **Reset, then write, in the frame.** `Reset` records the reset of every query in the frame's command buffer,
   before any of them is written in it (Lesson 80, Step 4 measured a timestamp written into a query never reset). Then
   `Begin` and `End` of each region: region 1 round the one command that rebuilds or refits, region 0 round everything
   the frame records.
3. **A time exists once its work has run.** After `Submit` the work has not run yet. The framework waits for the
   frame's fence before the next frame begins, so the next frame's start is the first place where the times are
   certainly there, and before its own `Reset` the place where they still are. `Read` ([Step 10](lesson:80#step-10))
   asks without waiting, with availability: a region with a query unavailable comes back empty. So frame N's bar is
   frame N + 1's to draw, and the last frame's is never drawn: frame 15 shows frames 0 to 14.
4. **A time, or not a time.** `ValidateTimings` ([Step 11](lesson:80#step-11)) of region 1 inside region 0 says what
   cannot be a time: at or below 0, or longer than the frame that holds it, which a counter that wrapped,
   or two timestamps swapped, would give. Only a region that passes is a bar of its kind; any other is red.
5. **What the bar keeps.** The work of the frame that wrote the timer: `pending_` is set when the frame is recorded,
   and taken when its times are read. Kept with the next frame's work instead, every bar would be one frame off.
6. **The chart.** The last 16 bars, oldest first; each one's share of the longest time on the chart, so the tallest
   is always 76 rows; written into the chart's buffer before the frame's commands, while the GPU reads nothing.

@figure timer

@plan
1. `Sunflower.hpp`: the enum `Work`, `Rebuild` 1 and `Refit` 2, as `uint32_t`; the struct `Bar`, public: `work`,
   `triangles`, and `nanoseconds`, an `std::optional` of `double`. The functions `MakeTimer`, `ReadLastFrame` and
   `WriteChart` (only this one const); the members `timer_`, an optional `Profiling::GpuTimer`; `pending_`, an optional `Bar`; `bars_`,
   an `std::deque` of `Bar`.
2. `Sunflower.cpp`: a function `Milliseconds` of the file, nanoseconds to a text of three decimals.
3. `MakeTimer`: `QueryTimestampProperties()` of the device's `PhysicalHandle()` and the graphics queue's
   `FamilyIndex()`, returning its error; log the README's line; `GpuTimer::Create()` of `2u` regions into `timer_`.
4. `ReadLastFrame`: `Read()` the timer, returning its error; take `pending_` as the bar and empty it. If both regions
   came back, `ValidateTimings()` of region 1, named, inside region 0: nothing said makes region 1 the bar's
   `nanoseconds`; otherwise keep what it said. Log the README's line. Push the bar on `bars_`; past 16, drop the first.
5. `WriteChart`: the longest time among the bars; for each bar, its kind (its `work`, or 3 without a time) and its
   share (its time over the longest, or 1); `std::memcpy()` of the 16 into the chart's `MappedData()`.
6. `ExecuteIteration`, first: if `pending_` holds a bar, `ReadLastFrame()`, returning its error; then `WriteChart()`.
7. After the begin: `Reset()`, `Begin()` of region 0; `Begin()` of region 1 before the bottom level's `RecordBuild()`,
   `End()` of region 1 after it. After the target's final layout: `End()` of region 0.
8. After the end: `pending_` the frame's work (`Rebuild` if it grew), its triangles (the seeds times 32), no time yet.
   `Setup`: the step `"timer"`, after `"structures"`.

@rules
== Writing the times
the timer from `QueryTimestampProperties` of the graphics queue's family | the valid bits belong to the family the work runs on (Lesson 80, Step 8).
the timer `Reset` in the frame's command buffer before its `Begin`s | "All queries used by the command must be unavailable" (`VUID-vkCmdWriteTimestamp2-None-03864`). Measured without the reset: the layer reported `VUID-vkCmdWriteTimestamp2-None-03864`, "query not reset", for each query, and stage 4 stops (run a14, 23 November).
region 1 begun before the bottom level's build or refit and ended after it | a region is the time between its `Begin` and its `End`. Measured with the two swapped: every region came back longer than its frame, `ValidateTimings` said so, and every bar is red: 3 of 7 (run a15). Measured with the region never ended: its second query was never available, and every bar is red: 3 of 7 (run a17).
a timer of two regions | `Begin` and `End` of a region past the last are an assertion (Lesson 80, Step 9). Measured with one region: `Begin` of region 1 is the assertion "a region past the timer's last", and the app ended with exit code 134 (run a18).
== Reading them
the times read at the start of the next frame, before its `Reset` | a time exists once its work has run, and the framework waited for the last frame's fence. Measured with each frame's times read in the same frame, before its submit: frame 0 read queries never reset, and the layer reported `VUID-vkGetQueryPoolResults-None-09401`: stage 4 stops (run a16).
a region a time only when `ValidateTimings` says nothing of it | a region longer than its frame is no time. Measured with the two timestamps swapped and every available region taken as a time: all five stages pass: every bar is as tall as the others, and the log gives each a time of 18 million million milliseconds. Checked only by reading the log (run a19).
the bar kept with the work of the frame that wrote the timer | the time is that frame's. No run made this mistake: checked only by reading it.
== What no check reads
the times themselves | this machine's, and they change from run to run (Step 5). The checks read each bar's colour at its foot, and nothing of its height.

@checks

@hint
`std::deque` takes `push_back` and `pop_front`, which keep the last 16 in order. `ValidateTimings` takes a vector of
`TimedRegion`s, each a name and nanoseconds, and the frame's nanoseconds: one region in braces will do. The trap: the
order at the start of a frame. Read first, while the queries still hold the last frame's times; this frame's `Reset`,
once it runs, makes them unavailable.

@pseudo
MakeTimer:
    props = QueryTimestampProperties(PhysicalHandle(), graphics family)
    log "the timer: " period " ns a tick, " validBits " valid bits"
    timer_ = GpuTimer::Create(Device(), 2, props)

ReadLastFrame:
    times = timer_->Read(); bar = *pending_; pending_ = none
    if times[0] and times[1]:
        problems = ValidateTimings({{"the bottom level's work",
                                     times[1]}}, times[0])
        if no problems: bar.nanoseconds = times[1]
    log "a rebuild of N triangles: T ms" (or a refit, or no time)
    bars_.push_back(bar); more than 16: bars_.pop_front()

WriteChart:
    longest = the largest time among bars_
    chart[k] = time ? (work, time / longest) : (3, 1)
    memcpy(chart_'s MappedData, chart, 16 * 16 bytes)

ExecuteIteration:
    if pending_: ReadLastFrame(); WriteChart()
    ... begin cb; timer_->Reset(cb); timer_->Begin(cb, 0)
    timer_->Begin(cb, 1); the bottom level's build or refit
    timer_->End(cb, 1); ... the final layout; timer_->End(cb, 0)
    end cb; pending_ = {grew ? Rebuild : Refit, seeds * 32}
    return frame.Submit(cb)

@mine

@seen App A is done: all five stages, 7 of 7. The log has one line a frame read; on the course's GPU, in one run, they began (in the log each line also has the time, the level and the file):

@terminal renders/appvariants.out 11-15

## Step 14 · App B: the app, and a device that can trace {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Skyline.hpp` and `Skyline.cpp`. The class
`Apps::Skyline` declares its one option, refuses a number of drones it cannot draw, makes the same device as App A,
and each frame clears the target to the sky's colour at the horizon. A `--drones` below 1 or above 12 comes back from
`Setup` as `InvalidArgument` before any device is made.

@idea
1. **App A's first step, again.** The class and `main`, one option checked first, the three extensions and three
   features, and a frame that clears the target and leaves it in its final layout (Step 8).
2. **The option.** `--drones`, 6 at first: how many drones fly. The README's palette has 6 colours, used again from
   the seventh; 12, the README's limit, is two drones of each colour.
3. **The horizon's colour.** (0.70, 0.78, 0.88), until Step 17 draws the picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Skyline.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Skyline`.
2. `Skyline.hpp`: the class `Skyline`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`, and `drones_`, a `uint32_t`, `6u` at first.
3. `Skyline.cpp`: the constructor passes `"Skyline"` and a brief, then `AddOption()`: `"drones"` into `drones_`.
   `kSky`, a `VkClearColorValue` of `0.70f`, `0.78f`, `0.88f` and `1.f`, in an unnamed namespace.
4. `Setup`: unless `drones_` is from `1u` to `12u`, `Failed()` with `ErrorCode::InvalidArgument`, naming the option and
   the value; then `RunSteps()` of `"device"`, App A's.
5. `ExecuteIteration`: App A's of Step 8, with this `kSky`.

@rules
the class `Apps::Skyline` in `Source/Skyline.hpp` and `Source/Skyline.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
`--drones` from 1 to 12, tested at the top of `Setup`; otherwise `InvalidArgument` | the README's range. Measured, `--drones 13`: "InvalidArgument: --drones must be from 1 to 12; it is 13", exit code 1 (run option-drones). Checked by trying it.
the device of App A | the same structures and queries (Step 8).

@checks Stage 3 first looks for `Source/Shaders/skyline.comp`, which Step 15 writes: no check is read until then.

@hint
Copy Step 8 and change the names, the option and the colour.

@pseudo
Skyline(): App("Skyline", "A city built once and drones ...")
    AddOption("drones", "How many drones fly ...: from 1 to 12", drones_)
Setup:
    if not (1 <= drones_ <= 12):
        return Failed(InvalidArgument,
                      "--drones must be from 1 to 12; it is " N)
    return RunSteps("Setup", {"device": App A's})
ExecuteIteration: App A's of Step 8, with this kSky

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 15 writes.

## Step 15 · The shader: three queries, each nearer than the last {think}

@job
`Shaders/skyline.comp`, new. One invocation for each pixel: a ray from the eye, walked through the city's top level;
then through this frame's drones, only as far as what the city put there; then through the last frame's drones, only
as far as that, mixed faintly over what is there. A tower is lit by its face's normal and coloured by its custom
index; a drone lit by its sphere's normal and coloured by its custom index; where nothing is struck, the ground or the
sky. Its inputs: the picture and three top levels in set 0. An invocation past the picture's edge writes nothing.

@idea
1. **Two levels, one picture.** A ray query walks one top level. The city and the drones are two, so a ray is walked
   through each, and the nearer hit wins. The trail is a third: the last frame's drones, in the ring's other slot.
2. **Each query reaches only as far as the nearest so far.** The city's query from 0 to 100; its hit, or the ground's,
   is the nearest. The drones' query from 0 to that nearest: a drone behind a tower is then never committed, and a drone
   it does find is nearer, so it is drawn. This should be cheaper than walking each to 100 and comparing (not measured here), and it leaves no
   comparison to get wrong. The trail's query from 0 to the nearest after that.
3. **A tower's face, in its own space.** The record turned the unit cube into the tower: scaled, then [[moved]]. The ray in
   the instance's own space, `rayQueryGetIntersectionObjectRayOriginEXT` and `...DirectionEXT`, meets the unit cube, so
   the struck point's largest part names the face, as Lesson 115's App B found its squares in the instance's own space
   ([Lesson 115](lesson:115#step-20), Step 20). The towers are never turned, so the face's normal is that axis in the
   world too.
4. **A drone's normal.** The struck point in the sphere's own space is its normal there; `mat3` of
   `rayQueryGetIntersectionObjectToWorldEXT` turns it into the world. A drone is scaled the same way in every direction,
   so the turned vector, normalized, is its normal.
5. **The colours by custom index.** The record's custom index is the tower's colour, 0 to 3, or the drone's number;
   `rayQueryGetIntersectionInstanceCustomIndexEXT` asks it of the committed hit ([Lesson 114](lesson:114#step-9)).

@figure reach

@plan
1. The README's first lines: GLSL 4.60, the ray query extension, the 8 by 8 group, the picture at binding 0, `city`,
   `drones` and `trail` at bindings 1, 2 and 3.
2. The README's constants: the eye, where it looks, the tangent `0.42`, the reach `100.0`, the sun, the ambient
   `0.30`, the four towers' and six drones' colours, the ground, the sky's two, the trail's `0.45`.
3. A function `DroneColour` of a committed query and the direction: the struck point in its own space, its normal in
   the world, the colour by custom index modulo 6, lit.
4. `main`: the pixel; return outside `imageSize()`. The ray as Lesson 115's App B makes it, from `forward`, `right`
   and `up`.
5. `nearest` 100, the colour the sky's. The city's query, walked: a committed triangle sets `nearest` from
   `rayQueryGetIntersectionTEXT()`, the face from the own-space point, the colour by custom index modulo 4, lit. Else,
   a ray going down: the ground's distance as `nearest`, the ground lit from above.
6. The drones' query, from `0.0` to `nearest`, walked: a committed triangle, `DroneColour()`, and `nearest` its
   distance.
7. The trail's query, from `0.0` to `nearest`, walked: a committed triangle mixes `0.45` of its `DroneColour()` into
   the colour. `imageStore()` the colour, alpha 1.

@rules
the first lines exactly as the README gives them | the contract with the app's set: three top levels at bindings 1 to 3 (Step 17 makes the [[layout]]).
each query walked with `rayQueryProceedEXT` until it returns false | a query not walked commits nothing. Stage 3's first check looks for `OpRayQueryProceedKHR`, and fails only when no query is walked (run b17). Measured with the drones' query alone not walked: stage 3 passes, and the pixel of drone 3 is the wall behind it, 5 of 6 (run b18).
the colours by `rayQueryGetIntersectionInstanceCustomIndexEXT` | the records' custom index is the colour (Steps 16 and 17). Measured with the instance's index among the records in its place: stage 3 stops (run b10). Stage 3's second check looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`.
the drones' query from 0 to the city's nearest hit | a drone behind a tower is not committed. Measured with the drones' query as far as the city's: the blue drone behind a tower shows through it, 5 of 6 (run b03).
the trail's query from 0 to the nearest after the drones | a trail behind a tower or a drone is not drawn. Measured with the trail's query as far as the city's: all five stages pass, 6 of 6: no pixel a check reads changed. Checked only by reading it (run b19).
the ground where the ray going down meets y = 0, else the sky | the check at (252, 255) expects a street's ground, rgb(44, 48, 46).

@checks

@hint
`DroneColour` takes the `rayQueryEXT` as a parameter; it is asked only after the query's walk. The trap:
`nearest` must be set where each hit is taken, the city's, the ground's and a drone's, before the next query starts.

@pseudo
DroneColour(q, direction):
    t = committed t; own = q's own origin + t * own direction
    normal = normalize(mat3(committed object-to-world) * own)
    d = committed custom index % 6
    return kDrones[d] * (0.30 + 0.70 * max(dot(normal, kSun), 0))

main:
    pixel; outside: return; the ray from forward, right, up
    nearest = 100; colour = the sky's mix
    city query, 0 .. 100, walked
    committed: nearest = t; own = own origin + t * own direction
        axis = the largest of |own|; normal = axis * sign of own
        colour = kTowers[custom index % 4] * light(normal)
    else if direction.y < 0 and -kEye.y / direction.y < 100:
        nearest = -kEye.y / direction.y
        colour = kGround * light(up)
    drones query, 0 .. nearest, walked
    committed: colour = DroneColour(q, direction); nearest = t
    trail query, 0 .. nearest, walked
    committed: colour = mix(colour, DroneColour(q, direction), 0.45)
    imageStore(picture, pixel, (colour, 1))

@mine

@seen Every stage runs now. Stage 3 finds both its methods in the shader. The app does not use the shader yet: the picture is Step 14's sky, and every check of the picture fails.

## Step 16 · Two shapes, and the city: a top level built once {think}

@job
`Skyline.hpp` and `Skyline.cpp` again: the two shapes and the city. `CreateStructure` makes a structure and keeps its
scratch, `RecordBuild` records a build of it, `BuildNow` runs one at once in `Setup`. Two steps of `Setup`:
`"shapes"`, a cube's bottom level and a sphere's, built once; `"city"`, one record a tower and their top level, built
once. A mesh `ValidateTriangles` refuses, or a record `MakeInstance` refuses, is `InvalidArgument`. `Cleanup` destroys
the three structures.

@idea
1. **One cube for 256 towers.** A bottom level holds a shape once; each record places it. A tower is the unit cube
   scaled to 0.3 wide and its height tall, then [[moved]] to stand on the ground at its place: in glm, read from the right
   as matrices apply, `translate` times `scale`. The record keeps the transform column by column, as glm does
   ([Lesson 114](lesson:114#step-9), Step 9), so it is copied as glm holds it.
2. **The colour in the record.** The tower's colour, 0 to 3, is its record's custom index: the shader asks it of the
   hit. The records' order is the city's; the custom index is what the shader trusts, not where a record lies.
3. **Built once, for tracing.** The city never [[moves]], so its top level is built once, in `Setup`, with
   `PREFER_FAST_TRACE`: every frame traces it, and none builds it again. The shapes too.
4. **Three small functions.** `CreateStructure` is App A's without the update scratch; `RecordBuild` App A's of mode
   `BUILD`; `BuildNow` records one build and a barrier into an `ImmediateSubmit` and waits, as Lesson 115's builds did
   ([Lesson 115](lesson:115#step-11), Step 11); the barrier is `Sync::RecordMemoryBarrier`'s
   ([Lesson 26](lesson:26#step-25), Step 25), which records one from a stage and its accesses to another's. App B builds the drones in its frames too (Step 18), with the same
   `RecordBuild`.
5. **The shapes' points, by a stride.** `Common::MakeCube` and `MakeSphere` give `Vertex3D`s, 32 bytes each, with the
   position first: the build reads the positions by a stride of 32, as Lesson 115's App B did.

@plan
1. `Skyline.hpp`: the README's `Tower`; a struct `Structure`: `handle`, `storage`, `address`, `flags`, `scratch` and
   `scratchAddress`. The override `Cleanup`; the functions `CreateStructure`, `RecordBuild` (const), `BuildNow`,
   `MakeShape` (a mesh, a name, the structure), `MakeShapes` and `MakeCity`; the members `shapeBuffers_`, a vector of
   buffers; `cube_`, `sphere_` and `city_`, structures; `cityRecords_`, `cityGeometry_` and `towers_`.
2. `Skyline.cpp`: the README's city, `PlanCity`; `kTraceOften`, `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`;
   `Columns`, a `glm::mat4` to the 16 floats of a description, by `glm::value_ptr()`.
3. `CreateStructure`: App A's, with one scratch, `scratch`. `RecordBuild`: App A's, mode `BUILD`.
4. `BuildNow`: `ImmediateSubmit()` of `RecordBuild()` and a `RecordMemoryBarrier()` from the build stage's writes to
   the build stage's and the compute shader's acceleration-structure reads.
5. `MakeShape`: the mesh's points and indices in `HostBuffer()`s; a `TriangleMeshDesc` with a stride of the size of
   `Vertex3D`; `ValidateTriangles()`, `DescribeTriangles()`; the two buffers kept in `shapeBuffers_`; `CreateStructure()`
   with `kTraceOften` and `BuildNow()`. `MakeShapes`: the cube, `MakeCube()` of `1.f`, into `cube_`; the sphere,
   `MakeSphere()` of `1.f`, `16u`, `8u`, into `sphere_`.
6. `DescribeInstances`, a function of the file, given a records buffer made 15 bytes larger than its records: its
   `DeviceAddress()` rounded up to `16u` with `RayTracing::AlignUp()` into a geometry of type [[instances]], and the
   rounded address less the buffer's into an offset it is given, where the records go.
7. `MakeCity`: for each tower of `PlanCity()`, `MakeInstance()` of its transform through `Columns()`, its colour as
   `customIndex`, `blas` the cube's address; a refusal returns `Failed()`. A `BufferBuilder()` of the records' size
   plus `15u`, usage build input, read only, and shader device address, host visible, into `cityRecords_`;
   `DescribeInstances()`; `Write()` the records at the offset it gave; `CreateStructure()` of a top level of 256 with `kTraceOften`; the README's log line;
   `BuildNow()`.
8. `Cleanup`: destroy `city_`, `sphere_` and `cube_` where each exists. `Setup`: the steps `"shapes"` and `"city"`.

@rules
== The records
each tower `translate` times `scale`: scaled, then [[moved]] | a record's transform applies to the shape's own points. Measured with the towers never scaled: the towers are unit cubes, 3 of 6 (run b08). Measured scaled after they are [[moved]]: the city lies elsewhere, 1 of 6 (run b09).
the transform copied column by column | `AsInstanceDesc::transform` is column-major, as glm keeps a matrix (Lesson 114, Step 3 measured one copied as it lies). Measured with each transform copied row by row: the translation falls into the row a record does not keep, so every tower stands at the middle, piled on the others, and the drones are there too, 0 of 6 (run b07).
the tower's colour as its custom index | the shader colours by it. Measured with it left 0: every tower is the first colour, and a trail falls on a roof of another colour: 4 of 6 (run b06).
== The builds
the shapes and the city built once, in `Setup`, with `PREFER_FAST_TRACE` | nothing in them ever changes, and every frame traces them. Measured with the city rebuilt every frame as well: all five stages pass, 6 of 6 (run b04). The picture is the same, the work is not: checked only by reading it.
a barrier after each build in `Setup` | the next build or the trace reads what it wrote; as Lesson 115's builds. Measured without it: all five stages pass, 6 of 6, as Lesson 115's run a14 found there. Checked only by reading it (run b21).
`Cleanup` destroys the three structures, asking for the device only where one exists | as App A's.
== The records' buffer
the buffer 15 bytes larger than the records, which go at its first address that is a multiple of 16 | as App A's Step 10, and Lesson 115, Step 12: a build reads them there (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`), and a buffer's own address need not be one. Here every buffer's address is one, and the rounding changes nothing: checked only by reading it.

@checks No check of the picture reads this step yet: the picture is still the sky. Stage 4 runs the builds under the validation layer.

@hint
`std::copy_n(glm::value_ptr(m), 16, out.begin())` copies a matrix as glm keeps it. `glm::translate` and `glm::scale`
each take the matrix to apply them to first: start both from `glm::mat4(1.f)` and multiply. The trap: the order. The
cube's points are scaled first, so the scale is on the right.

@pseudo
Columns(m): copy_n(value_ptr(m), 16, out)

BuildNow(type, geometry, primitives, s):
    ImmediateSubmit: RecordBuild(...); barrier: BUILD writes ->
                     BUILD | COMPUTE SHADER AS reads

MakeShape(mesh, name, out):
    points = HostBuffer(mesh.vertices, BUILD_INPUT_READ_ONLY | ADDRESS)
    indices = HostBuffer(mesh.indices, the same)
    desc = {points' address, count, stride 32, indices' address, count}
    ValidateTriangles(desc): a sentence: Failed(InvalidArgument, ...)
    geometry = DescribeTriangles(desc); keep both buffers
    CreateStructure(BOTTOM_LEVEL, geometry, primitives, kTraceOften, out)
    BuildNow(BOTTOM_LEVEL, geometry, primitives, out)

MakeCity:
    for tower in PlanCity():
        record = MakeInstance({Columns(translate(at.x, h / 2, at.y)
                                * scale(0.3, h, 0.3)),
                               customIndex tower.colour, blas cube_})
    cityRecords_ = BufferBuilder: the records' bytes + 15, ...; Build()
    DescribeInstances(cityRecords_, cityGeometry_, at); Write records at at
    CreateStructure(TOP_LEVEL, cityGeometry_, 256, kTraceOften, city_)
    log "the city: 256 towers, one top level, built once"
    BuildNow(TOP_LEVEL, cityGeometry_, 256, city_)

@mine

@seen The same picture: the city is built, and nothing looks at it yet.

## Step 17 · The ring: two slots of drones, and the trace {think}

@job
`Skyline.hpp` and `Skyline.cpp` again: the drones' ring and the picture. A `FrameRing` of 2 and two slots, each a
buffer of the drones' records, a top level made for them, and a descriptor set. Four more steps of `Setup`: `"ring"`,
which writes both slots' records for frame 0 and builds both; `"picture"`, `"sets"` and `"pipeline"`. Every frame: the
trace with the set of the frame's slot, in place of the clear. The drones do not fly yet: Step 18 rebuilds them.

@idea
1. **Why a ring.** The trail is the last frame's drones. Frame f builds its drones into a top level; if it were the
   only one, it would hold this frame's and the last frame's would be gone. Two top levels, and frame f builds into
   slot `SlotFor(f)` ([Lesson 37](lesson:37#step-8), Step 8): the other slot is the one frame f - 1 built, untouched.
   What a frame writes is the frame's own, once per slot, as Lesson 37, Step 2 had it for a buffer.
2. **A slot owns what its frame writes.** Its records' buffer, the CPU's to write; its top level, made for the drones
   with `PREFER_FAST_BUILD`, since it is rebuilt every second frame; and a set that binds it at binding 2, as this
   frame's, and the other slot's at binding 3, as the last frame's.
3. **Both built before the first frame.** Frame 0 traces slot 1 as the last frame's, and a top level must be built
   before it is traced. So `Setup` writes both slots' records for frame 0 and builds both: at frame 0 the trail lies
   under the drones.
4. **A drone's record.** The sphere scaled to 0.16 and [[moved]] where `DroneAt` puts it in a frame; its number as its
   custom index, for its colour.
5. **The picture.** As App A's: the picture blitted onto the target; one pool of two sets, each written once; the
   pipeline of the shader, with no push constants; each frame binds the set of its slot.

@figure split

@plan
1. `Skyline.hpp`: the struct `Slot`: `records`, an optional buffer; `recordsAt`, a `VkDeviceSize`, `0u`, where in it
   the records start; `geometry`; `drones`, a structure; `set`. The
   functions `MakeRing`, `WriteDrones` (the frame, a slot; const), `MakePicture`, `MakeSets`, `MakePipeline`; the members
   `ring_`, a `Presentation::FrameRing` of `2u`; `slots_`, an `std::array` of two `Slot`s; `picture_`, `setLayout_`,
   `sets_`, `pipeline_`, `groups_`.
2. `Skyline.cpp`: the README's `kDroneRadius` and `DroneAt`; `kGroup`, `8u`; `kBuildOften`,
   `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR`.
3. `WriteDrones`: for each drone, `MakeInstance()` of its transform through `Columns()`, its number as `customIndex`,
   `blas` the sphere's address (a refusal returns `Failed()`); return `Write()` of the records into the slot's buffer,
   at its `recordsAt`.
4. `MakeRing`: for each slot, a `BufferBuilder()` of `drones_` records' size plus `15u`, usage build input, read
   only, and shader device address, host visible; `DescribeInstances()` into its geometry and `recordsAt`;
   `CreateStructure()`
   of a top level of `drones_` with `kBuildOften`; `WriteDrones()` of frame `0u`; `BuildNow()`. The README's log line.
5. `MakePicture`: as App A's. `MakeSets`: a [[layout]] of a storage image and three acceleration structures; a pool of 2
   sets with one image and three structures each; for each slot, its set, written with the picture, the city, the
   slot's drones at binding 2 and the other slot's at binding 3.
6. `MakePipeline`: App A's, with `Shaders/skyline.comp` and no push constant range.
7. `ExecuteIteration`: the slot `SlotFor()` of the frame's `Index()`. In place of the clear, the trace with that slot's
   set, and the blit, as App A's.
8. `Cleanup`: both slots' structures too. `Setup`: `"ring"`, `"picture"`, `"sets"` and `"pipeline"`.

@rules
== The ring
frame f's slot `SlotFor(f)`, and its set bound for the trace | the set of slot s binds slot s as this frame's. Measured with slot 0 for every frame: the trail stays where frame 0 put the drones, since the other slot, built in `Setup`, is never built again, and none lies where frame 10 had drone 3: 5 of 6 (run b11). Measured with a ring of one slot: the trail is this frame's own top level, under its drones, and none lies there either: 5 of 6 (run b16).
slot s's set binds the other slot at binding 3 | the trail is the last frame's top level, the one this frame does not build. Measured with each set binding its own slot there: the trail is this frame's own top level, under its drones, and none lies where frame 10 had drone 3: 5 of 6 (run b20).
both slots built in `Setup`, from frame 0's records | a top level must be built before it is traced. Measured with the slots made but not built: all five stages pass: the layer 1.4.357 said nothing of frame 0's trace of a slot never built, and by frame 11 both slots are built. Checked only by reading it (run b15).
== The drones
each drone `translate` times `scale(0.16)`, column by column, its number as its custom index | as the towers (Step 16): the checks read drone 3's yellow.
the drones' top level with `PREFER_FAST_BUILD` | a hint: it is built every second frame, and traced in two frames each time: as this frame's drones, then as the next frame's trail. Nothing checks it.

@checks

@hint
`ring_.SlotFor(frame.Index())` is the slot; `(s + 1) % ring_.Slots()` the other one, for slot s's set. The trap: the
sets are written once, in `Setup`, so each one must already name the right structures: slot s's drones at binding 2,
the other slot's at binding 3.

@pseudo
WriteDrones(frame, slot):
    for d in 0 .. drones_ - 1:
        record = MakeInstance({Columns(translate(DroneAt(d, frame))
                                * scale(0.16)), customIndex d,
                               blas sphere_.address})
    return slot.records.Write(records, slot.recordsAt)

MakeRing: for slot in slots_:
    slot.records = BufferBuilder: drones_ records' bytes + 15, ...
    DescribeInstances(slot.records, slot.geometry, slot.recordsAt)
    CreateStructure(TOP_LEVEL, slot.geometry, drones_, kBuildOften,
                    slot.drones)
    WriteDrones(0, slot); BuildNow(TOP_LEVEL, ..., slot.drones)

MakeSets: layout {0 image, 1, 2, 3 structures}; pool of 2 sets
    for s in 0, 1: slots_[s].set = Allocate(layout)
        write {picture, city_, slots_[s].drones,
               slots_[(s + 1) % 2].drones}

ExecuteIteration:
    slot = slots_[ring_.SlotFor(frame.Index())]
    begin cb; the trace with slot.set; the blit; end; Submit

@mine

@seen The city and its drones, all where frame 0 put them, in every frame, with the trail under each drone. Four checks pass; the drone and its trail are both checked where frame 11 and frame 10 put them, and both fail.

## Step 18 · Every frame: the drones rebuilt in their slot {quick}

@job
`Skyline.cpp` again: what makes the drones fly. Each frame, before anything is recorded, the frame's drones' records
written into its slot's buffer; then, the first command of the frame, that slot's top level built, and a barrier
before the trace. A record `MakeInstance` refuses ends the frame with `InvalidArgument`.

@idea
1. **A small build every frame.** Six records: the build reads six, and the city's 256 are not read at all. That is
   the split: what [[moves]] is rebuilt, and what does not is never built again.
2. **The frame's slot only.** The records written into `SlotFor(f)`'s buffer and its top level built; the other slot is
   the last frame's, and stays so. The framework waited for the last frame's fence, so neither slot is being read.
3. **A barrier before the trace.** From the build stage's acceleration-structure writes to the compute shader's reads:
   the shader reads the top level the build wrote.

@plan
1. `ExecuteIteration`, after the slot: `WriteDrones()` of the frame's `Index()` into the slot, returning its error.
2. After the begin: `RecordBuild()` of a top level, the slot's `geometry`, `drones_`, the slot's `drones`; a
   `RecordMemoryBarrier()` from the build stage's acceleration-structure writes to the compute shader's reads. Then the
   trace, as before.

@rules
the frame's records written into the frame's slot, and that slot built | the trace reads this frame's drones. Measured with the drones built in `Setup` only: the drones never leave frame 0's places, 4 of 6 (run b02). Measured with the records written into the other slot's buffer: the slot built holds the last frame's records, and the trail those of two frames before, 3 of 6 (run b13). Measured with both slots built from one buffer: slot 1 is built from slot 0's records, 4 of 6 (run b14).
the other slot's set never bound for the trace | it would show the last frame's drones as this frame's. Measured: 4 of 6 (run b12).
a barrier between the drones' build and the trace | the shader reads the top level the build wrote. Measured without it: synchronization validation reported "READ_AFTER_WRITE hazard detected" at the dispatch, and stage 4 stops (run b05).

@checks

@hint
Two calls and a barrier: the slot was chosen in Step 17. The trap: build the slot you wrote, not the other.

@pseudo
ExecuteIteration:
    slot = slots_[ring_.SlotFor(frame.Index())]
    WriteDrones(frame.Index(), slot)
    begin cb
    RecordBuild(cb, TOP_LEVEL, slot.geometry, drones_, slot.drones)
    barrier: BUILD stage AS writes -> COMPUTE SHADER AS reads
    the trace with slot.set, the blit; end cb; return frame.Submit(cb)

@mine

@seen App B is done: all five stages, 6 of 6.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 117
RunApps.bat 117
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). This machine has not run it on Windows or
on a hardware GPU, and no window was opened: this machine has no display, and neither app was run on the window path
here. On a hardware GPU App A's bars will stand otherwise, and its log's times be other numbers: no check reads them.
The colours the checks read are this GPU's, within their tolerances, and were not measured anywhere else.

On your AMD RX 9070 XT, on 23 November, an earlier version of the course's reference apps was run through `RunApps.bat`, and both passed all
five stages. That version only checked that its records' buffer was at a multiple of 16; the version here puts the
records at the buffer's first multiple of 16 (Steps 10 and 16), as Lessons 115 and 116's apps must, since three of theirs
stopped there. It has not run there.
Here the records always land at offset 0 in their buffer. A run here forced them 16 bytes in, in all six apps of
Lessons 115 to 117, and every app built, ran and passed every check of its spec ([Lesson 115](lesson:115), `lessons/renders/115/offset16.out`). In the same run, two apps that then wrote their
records each frame at offset 0 crashed, exit code 139: a wrong offset does show. No GPU has yet given this version a
non-zero offset of its own. So run both there again. Run the course's reference apps as before, with
`VerifyWindows.bat --references` and the folder of the maintainer references: its test 22 is the run that failed. Run
your own apps with `RunApps.bat 117`.

Then play. App A: `--growth 160` doubles the head, to 1,280 seeds and 40,960 triangles, and the bars with it;
`--frames 24` runs on after the head is full, every frame from 15 on a refit. App B: `--drones 12`, and `--frames 40`
with `--capture_frame` at a few values.

@box At work
A renderer refits what deforms, characters and cloth, each frame, and rebuilds them now and then, a few each frame,
since an update keeps the tree that was built for the old positions. What appears or disappears, and anything whose
triangles change, is rebuilt. Scenery that never [[moves]] sits in structures built once, often in a top level of its own,
apart from the few things that do move, whose top level is small enough to rebuild every frame. This is common
practice, not measured here: the lesson measured counts, pictures and the course's GPU's times, not a hardware GPU's.
@end

# Where this shows up next

- [Lesson 118](lesson:118) is AS memory management: the framework's builder, and many structures' memory, which both
  apps made by hand.
