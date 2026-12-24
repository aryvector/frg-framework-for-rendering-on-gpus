lesson: 117
title: When build cost dominates
emoji: ⚖️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 116, about ten minutes. A colleague's update plan leaves a stretched mesh missed. Before you open
a hint, say which levels must be brought up to date when only a mesh's vertices changed.

@fixit 116a

# Before you start

@outcome
Two apps of yours on your framework, each about what a build costs, and `RunApps` checks both. App A is a sunflower
whose head grows a ring of seeds every second frame and swirls every frame. Its one bottom level must be **rebuilt**
when it grows and can be **refitted** when it only swirls. Each is timed on the GPU with your Lesson 80 timer, the
times drawn as a bar chart under the flower. App B is a city of 256 towers that never [[moves]], with six drones flying
through it. The towers are in a top level **built once**. The drones are in a second, **rebuilt every frame**, in a
ring of two slots, so the last frame's drones are still there to draw as a trail. Measured first, on the course's
GPU: the work a trace's rays are handed, against the triangles a build must read.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a ray query can show of its work {background}

**What it is for.** A build is paid for so that rays can be traced. Before weighing what a build costs, this step counts
the work on the other side, the trace's. A ray query ([Lesson 115](lesson:115#step-9), Step 9) walks the tree of a top
level and its bottom levels for the shader.

**Where it sits.** The boxes the walk visits are not visible to the shader. What is visible is each triangle the ray
crosses, when the geometry is not opaque. From the specification: "Opaque geometries continue through traversal as
normal, whereas non-opaque geometries need to be either confirmed or discarded by shader code". This step's quotes of
the specification's chapters were not compared here with version 1.4.357's text; the VUIDs the page quotes were.

**One new word: candidate.** Each such triangle is a **candidate**: `rayQueryProceedEXT` returns true and stops there.
Do nothing with it, and the next `rayQueryProceedEXT` goes on to the next candidate. Count the candidates and confirm
none, and on the course's GPU the count is the triangles each ray crosses (Step 2).

**Confirm.** `rayQueryConfirmIntersectionEXT` makes the candidate the query's committed hit, the one the shader reads
once the walk is over.

**Terminate.** `rayQueryTerminateEXT` ends the walk at once: the next `rayQueryProceedEXT` returns false. Step 3
measures the two together, the first candidate confirmed and the query terminated.

@figure loop

"There is no ordering guarantee between operations performed on different intersection candidates": a count does not
depend on the order they come in.

@details Deeper: why the measurement flags its geometry against duplicates
The specification allows a candidate to come twice. Of the step that hands a candidate over, it says: "This operation
may be executed multiple times for the same intersection candidate unless
VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR was specified for the intersected geometry". Your
`DescribeTriangles` sets no such flag, so the measurement sets it on the panel's geometry itself: without it, another
GPU could hand one triangle over twice. The flag's own definition speaks only of the any-hit shader, which a ray
tracing [[pipeline]] runs ("must only call the any-hit shader a single time for each primitive"). The traversal
chapter's sentence, quoted above, covers the candidates a ray query is handed.
@end

## Step 2 · Measured: the count {background}

One panel of two triangles, not opaque and flagged against duplicates; three [[instances]] of it at three depths,
overlapping; one ray per pixel straight down, ray flags `gl_RayFlagsNoneEXT`, each candidate counted. The program is
`renders/measure117.cpp`, run by `renders/make.py`, which compiles it with MSVC 19.51; what it printed is in
`renders/make.out`. It ran with the validation layer 1.4.357 on lavapipe, a software GPU,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as the first lines of `renders/make.py` say:

@terminal renders/make.out 1-9

@image 117-right.png The count as grey, 60 a candidate, four times as large: brighter where more panels overlap.

1,160 rays crossed one panel, 560 two and 264 three: 3,072 candidates for the 4,096 rays of the frame. The panels each
ray passes through, counted from the geometry alone on the CPU, are the same at all 4,096 pixels: here every candidate
was a [[surface]] the ray passed through, handed over once.

## Step 3 · Measured: three ways to count nothing, or less {background}

@terminal renders/make.out 10-24

@image 117-first.png The first candidate confirmed and the query terminated: every ray that crossed a panel counts 1.

With `gl_RayFlagsOpaqueEXT` the ray overrides the geometry's opacity. With the panel built opaque, the geometry is
opaque to begin with. Either way the traversal commits each hit itself: the loop has nothing to hand the shader, and
every count is 0. Confirming the first candidate and terminating stops the loop after one: 1,984 in all, one for every
ray that crossed anything. The validation layer reported no error (the program's own messenger listens for errors
only, and lets every call go on): each is a valid query, asking a different question.

## Step 4 · A build's side of the work {background}

A build cannot skip a triangle: to bound every triangle it has to read every one, at least once. That needs no timer to
be certain, and it is the build's least work. The candidates are the trace's least triangle work in the same way. A ray
also tests triangles it does not cross, in every leaf whose box it enters. It visits the boxes too, none of which a
ray query shows (Step 1).

@figure work

This frame's rays were handed 3,072 candidates. A build of the panel reads its 2 triangles; a build of
[Lesson 116](lesson:116#step-4)'s grid of 40 by 40 quads, 3,200. Rebuild that grid each frame, and its build alone
reads more triangles than this whole frame's trace was handed. The two grow with different things: the trace's
candidates with the rays and the [[surfaces]] each one crosses, a build's reads with the triangles of everything it
rebuilds, whether any ray reaches them or not. This frame is 64 by 64. At 1920 by 1080, with the same 0.75 candidates
a ray, the same scene would hand its rays about 1,555,200 (arithmetic): the grid's 3,200 would be small beside them.
At every size, a rebuild pays for every triangle it rebuilds, every frame, seen or not: hence refitting, rebuilding
rarely, and building what does not move once. How long either takes depends on the GPU: App A times it (Step 5).

## Step 5 · Two apps: a sunflower, and a city {background}

Steps 1 to 4 counted the work. Now two apps of yours do the two things a renderer does about it. As in Lessons 115 and
116, both build every structure by hand, with the extension's own calls: Lesson 118 writes the framework's builder.

**App A, a sunflower.** A head of seeds facing you, each seed a low cone of 32 triangles, all in one bottom level. The
head **grows** by 80 seeds every second frame, from 80 to 640, and **swirls** every frame, its outer seeds faster than
its inner ones. A frame that added seeds must **rebuild** the bottom level, mode `BUILD`, for a reason Step 12 gives.
A frame that only swirled, with the same seeds, **refits** it, mode `UPDATE`. So the structure is made once for the
largest head, and each frame decides which it does:

@figure grow

Each frame's rebuild or refit is timed with your [Lesson 80](lesson:80) timer, and read a frame later, once the work
has run. Under the flower, one bar a frame: orange for a rebuild, blue for a refit, its height its time as a share of
the longest. The bottom level is traced through a top level of one record, as [Lesson 115](lesson:115)'s apps did.
`RunApps` captures frame 15 of 16.

**App B, a city.** 256 towers that never move, each a record naming one cube, scaled and stood in its place; six
drones, each a record naming one sphere, on circles through the city. The towers are one top level, **built once** in
`Setup`; the drones a second, **rebuilt every frame**. A rebuild of the city each frame would draw the same picture, at
the price of a build over 256 records for 6 that [[moved]]. The drones' top level lives in a **ring** of two slots
([Lesson 37](lesson:37#step-8), Step 8). Frame f builds into slot `SlotFor(f)`, and the other slot still holds the
last frame's drones, which the shader draws faintly, as a trail. The records are [Lesson 114](lesson:114#step-9)'s,
each made by `MakeInstance` from a transform and a custom index, its colour.

@figure split

@image 117-reference-a.png,117-reference-b.png The two finished apps, as `RunApps` captures them, 512 by 512 each: App A's frame 15, and App B's frame 11.

The times under the flower come from the course's GPU, and no check reads them. One run, the [[reference]] app's in
`renders/appvariants.out`, one line for each frame read:

@terminal renders/appvariants.out 13-27

{os|In this run the first rebuild, of 2,560 triangles, took 704.766 ms. It was also the first build the app ever ran; in the
file's other runs the first rebuild took from 676.901 ms (run a05) to 867.658 ms (run a01). Every later rebuild or refit
took from 0.714 ms to 3.241 ms. Beside the first bar every other is drawn at its least, 3 rows, as the picture shows.
From 5,120 triangles on, each refit took within 0.2 ms of the rebuild of the same seeds, two of them longer than the
rebuild. The machine ran other work while these apps ran, and the times|In this run the first rebuild, of 2,560 triangles, took 186.153 ms. It was also the first build the app ever ran. Every
later rebuild or refit took from 0.870 ms to 2.962 ms, and each refit took less time than the rebuild of the same seeds,
by less than 0.2 ms. The picture above is from the Windows recording: there the first rebuild took 704.766 ms, and beside
its bar every other is drawn at its least, 3 rows. The times} change from run to run. The course's GPU is a
CPU, and nothing here says how it refits; on another GPU the bars will stand otherwise.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. Each run's messenger is FRG's own, which logs what the layer reports and lets the call
go on. So a mistake shows in one of three ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for.
- **Stage 4** stops: the layer reported something and the run fails at its end on the count of errors; or `Setup`
  failed; or the app crashed.
- **Stage 5** fails some of the checks of the picture (7 for App A, 6 for App B), and names them.

One run, a03, the geometry described every frame for the first growth's 80 seeds:

@terminal renders/appvariants.out 103-117

Two crash codes appear, each a Windows exception number as a signed integer. Code -1073741819 is 0xC0000005, an
access violation (a read or write of memory the process does not own). Code -1073740791 is 0xC0000409, how Windows
ends a program that called `std::abort()`, as an assertion does ([Lesson 05](lesson:5#step-18), Step 18).

Eight mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (117), or an older one the apps use (115, 80, 114, 37).
"Shown in" is the step whose By-hand question gives where `RunApps` stops and what fails.

| Run | Lesson | The change | Shown in |
|---|---|---|---|
| a01 | 117 | a head that grew refitted, mode `UPDATE`, with its new count: only frame 0 rebuilt | Step 12 |
| a02 | 117 | the head rebuilt every frame, mode `BUILD`, even when it only swirled | Step 12 |
| a03 | 117 | the geometry described every frame for the first growth's seeds | Step 11 |
| a04 | 117 | the frame's points placed but never copied into the vertex buffer | Step 11 |
| a05 | 117 | the bottom level made for the first growth's seeds, not the largest head | Step 10 |
| a06 | 117 | the top level built in frame 0 only | Step 11 |
| a07 | 117 | the bottom level made without `ALLOW_UPDATE` | Step 10 |
| a08 | 117 | the refit's source structure not set | Step 12 |
| a20 | 117 | every refit given the build's scratch, not the update's | Step 12 |
| a09 | 115 | no barrier between the bottom level's build or refit and the top level's build | Step 11 |
| a10 | 115 | no barrier between the top level's build and the trace | Step 11 |
| a11 | 115 | the head's record made without the bottom level's address | Step 10 |
| a12 | 115 | the ray query started and never walked: no `rayQueryProceedEXT` | Step 9 |
| a13 | 115 | the points read by a stride of 16 bytes, where a point is 12 | Step 11 |
| a14 | 80 | the timer's queries never reset before they are written | Step 13 |
| a15 | 80 | region 1's `End` written before the work, its `Begin` after | Step 13 |
| a16 | 80 | each frame's times read in the same frame, before its submit | Step 13 |
| a17 | 80 | region 1 begun and never ended | Step 13 |
| a18 | 80 | a timer of one region, where the frame uses two | Step 13 |
| a19 | 80 | as a15, and every available region taken as a time, without `ValidateTimings` | Step 13 |
| b01 | 117 | the city's binding given this slot's drones: the towers never traced | Step 17 |
| b02 | 117 | the drones' top level built in `Setup` only, never in a frame | Step 18 |
| b03 | 117 | the drones' query as far as the city's, its hit drawn even behind a tower | Step 15 |
| b04 | 117 | the city's top level rebuilt every frame too | Step 16 |
| b05 | 117 | no barrier between the drones' build and the trace | Step 18 |
| b17 | 117 | the three queries started and never walked | Step 15 |
| b18 | 117 | the drones' query started and never walked, the other two walked | Step 15 |
| b19 | 117 | the trail's query as far as the city's | Step 15 |
| b21 | 115 | no barrier after a build in `Setup` | Step 16 |
| b06 | 114 | the towers' custom index left 0 | Step 16 |
| b07 | 114 | the records' transforms copied row by row | Step 16 |
| b08 | 114 | the towers [[moved]] into place but never scaled | Step 16 |
| b09 | 114 | the towers scaled after they are [[moved]]: scale times translate | Step 16 |
| b10 | 114 | the shader colours by the instance's index among the records | Step 15 |
| b11 | 37 | slot 0 for every frame: written, built and traced | Step 17 |
| b12 | 37 | the frame's slot built, the other slot's set bound for the trace | Step 18 |
| b13 | 37 | the frame's records written into the other slot's buffer | Step 18 |
| b14 | 37 | both slots' top levels built from slot 0's records | Step 18 |
| b15 | 37 | the slots made in `Setup` but not built there | Step 17 |
| b16 | 37 | a ring of one slot | Step 17 |
| b20 | 37 | each slot's set binds its own slot at binding 3, the trail's | Step 17 |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:

- Lesson 115's at stages 3, 4 and 5 (a10 to a13)
- Lesson 80's by the chart's colours (a15, a17) and at stage 4 (a14, a16, a18)
- Lesson 114's at stage 3 and by the picture (b06 to b10)
- Lesson 37's by the drone and the trail (b11 to b14, b16, b20)
@end

Four of them, as `RunApps` captured them. In App A, with the points never copied (run a04), frame 15's 640 seeds all
stand where `MakeHead` placed them for frame 0. The chart, which reads only times, is right. With region 1's two
timestamps swapped (run a15), every bar is red, no time, though the flower is right:

@image 117-a04-points-not-copied.png,117-a15-begin-end-swapped.png Left: App A with the points never copied (run a04). Right: with region 1's timestamps swapped (run a15).

In App B, with slot 0 for every frame (run b11), the trail stays where frame 0 put the drones, since the other slot,
built in `Setup`, is never built again. With the drones' query as far as the city's (run b03), drone 2 shows through
the tower in front of it, at the top left. So do parts of the red and green drones:

@image 117-b11-one-slot.png,117-b03-drones-reach-everything.png Left: App B with one slot for every frame (run b11). Right: with the drones' query reaching past the towers (run b03).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/117a/Source/` (new) | `main.cpp`, `Sunflower.hpp`, `Sunflower.cpp`, `Shaders/sunflower.comp` | 8 to 13 |
| `Apps/117b/Source/` (new) | `main.cpp`, `Skyline.hpp`, `Skyline.cpp`, `Shaders/skyline.comp` | 14 to 18 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. App A's README also gives the head: how many seeds a frame has, where each one is in a
frame, and its triangles, three short functions to copy. App B's gives the city's towers and where each drone is in a
frame. The checks read both pictures to the pixel, and this lesson is about what a build costs, not about making a
mesh. Both READMEs give their shader's first lines, the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, `Cleanup` gives back what the app made itself. `main.cpp` is the one line that runs it. Each app also
uses two older lessons, each where a step needs it: App A [Lesson 80](lesson:80) and [Lesson 115](lesson:115), App B
[Lesson 114](lesson:114) and [Lesson 37](lesson:37).

`RunApps.bat 117` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 117a` runs only App A. Run `RunApps.bat 117a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {quick sim=8}

App A's first form runs: it checks its one option, makes a device that can build structures and trace ray queries, and
each frame clears the target to the sky's colour. The numbers its option sets:

```
uint32_t growth = 80u;                              // --growth not given: the README's default
uint32_t most = growth * 8u;                        // 640 seeds: the head after its eighth growth
uint32_t triangles = most * 32u;                    // 20480, 32 a seed: what Step 10 makes room for
VkClearColorValue sky{{0.26f, 0.48f, 0.78f, 1.f}};  // until Step 11's picture: bytes 66, 122, 199 in the capture
```

**The contract.** `Setup` refuses a `--growth` outside 16 to 160 with `InvalidArgument` before any device is made, then
runs one step, `"device"`: a compute device with three extensions and three features. Each frame clears the whole
target to the sky, leaves it in `FinalLayout()`, and submits once.

The option is declared in the constructor with `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), which writes the
value given into `growth_`. Below 16 the chart has little to show; above 160 the largest head would pass 40,960
triangles. The target is in `UNDEFINED` at the start of every frame: it is transitioned to `TRANSFER_DST_OPTIMAL` for
`vkCmdClearColorImage`, then to `FinalLayout()`, the layout the framework captures it from.

@details Deeper: the three extensions and the three features
`VK_KHR_acceleration_structure` brings the structures and their builds, `VK_KHR_ray_query` lets a compute shader
trace, and the first requires `VK_KHR_deferred_host_operations` with it. The features `accelerationStructure`,
`rayQuery` and Vulkan 1.2's `bufferDeviceAddress` turn them on, as Lesson 115's apps do
([Lesson 115](lesson:115#step-8), Step 8). `Require` takes a pointer to a member,
`&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and each setter of the `DeviceFeatureSet` returns the set, so the
calls chain.
@end

**Also required.** The class `Apps::Sunflower`, final, in `Source/Sunflower.hpp` and `Source/Sunflower.cpp`, with
`main.cpp` only running it through `FRG::Framework::Run` (the README's names). The refusal's sentence names the option
and the value: measured with `--growth 10`, "InvalidArgument: --growth must be from 16 to 160; it is 10", exit code 1
(run option-growth). No check of `RunApps` runs with another growth: checked only by reading, and by trying it.

**Write** `main.cpp`, `Sunflower.hpp` and `Sunflower.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The shader: the seeds, the petals, and the chart {think sim=9}

`Shaders/sunflower.comp`, new: the whole picture, one invocation for each pixel. It has two parts, both plumbing; the
lesson's point, what is built and when, is in the C++ of Steps 12 and 13.

**The chart.** The bottom 100 rows, drawn in pixels, one bar a frame. Its numbers, for the pixel at the foot of bar 14:

```
float slot = (512.f - 32.f) / 16.f;            // 30: the width of a slot, from x = 16
float along = (451.f - 16.f) / slot;           // 14.5: x = 451 is halfway across slot 14, in its middle three fifths
float rows = std::max(3.f, 0.125f * 76.f);     // 9.5 rows up from row 500, for a time an eighth of the longest
```

**The ray.** Every other pixel sends one ray from a pinhole eye with a ray query, through the top level, and colours
what it meets. The ray of pixel (256, 75) in frame 15, the check of the newest seeds:

```
glm::vec2 screen = (glm::vec2(256.f, 75.f) + 0.5f) / 512.f * 2.f - 1.f;          // (0.002, -0.705): near the top
glm::vec3 direction = glm::normalize(glm::vec3(screen.x * 0.56f, -screen.y * 0.56f, -1.f));  // (0.001, 0.367, -0.930)
glm::vec3 eye{0.f, -0.42f, 3.5f};                                                 // the pinhole
glm::vec3 plane = eye + (eye.z / -direction.z) * direction;                       // (0.004, 0.962, 0): on z = 0
float spacing = 1.f / std::sqrt(640.f);                                           // 0.0395: 640 seeds fill radius 1
float radius = spacing * (std::sqrt(640.f - 0.5f) + 0.85f);                       // 1.033: 0.962 is inside the head
float age = 584.f / (640.f - 1.f);                                                // 0.914: seed 584, struck here
glm::vec3 centre = glm::mix(kOld, kNew, age) * (0.45f + 0.55f * 1.f);             // bytes 234, 171, 38
glm::vec3 rim = glm::mix(kOld, kNew, age) * (0.45f + 0.55f * 0.f);                // bytes 105, 77, 17
```

(`kOld` is the oldest seed's colour, (0.26, 0.13, 0.04), and `kNew` the newest's, (0.98, 0.72, 0.16). Seed 584 is
the one seed of frame 15 whose cone holds the point `plane`, 0.3 of its radius from its centre. The check at
(256, 75) expects rgb(202, 147, 33), within 8: between the centre's bytes and the rim's, where the ray strikes the
dome partway out.)

**The contract.** An invocation outside the picture returns. In the bottom 100 rows: the panel's colour, and in the
middle three fifths of slot k, bar k's colour by its kind from row 500 up, `max(3, share × 76)` rows. Elsewhere, a ray
through the pixel's centre, walked to its end. A seed's colour by its age, times its dome's shade. With no
seed: the head's backing within the radius, a petal just past it, or the sky.

**The ray, from a pinhole.** The eye looks straight down -z at the head, which faces it. So the direction is the
pixel's place on the screen, scaled by 0.56, the tangent of half the angle of [[view]], with z -1. The query is
started with `rayQueryInitializeEXT` over the top level, with the opaque flag: nothing is handed to the shader on the
way (Step 3), and the walk commits the nearest hit itself. `rayQueryProceedEXT` walks it a step and returns false when
the walk is over ([Lesson 115](lesson:115#step-9), Step 9).

**Which seed, and its dome.** Every seed has 32 triangles, in the order of the seeds, so the committed primitive index
over 32 is the seed. Its age is the seed over the frame's seeds less one: 0 for the first, at the middle, 1 for the
newest, at the rim. Each triangle's first corner is the seed's centre, which stands towards the eye.
`rayQueryGetIntersectionBarycentricsEXT` gives the weights u and v of the second and third corners, so the centre's is
1 - u - v, 1 at the centre and 0 on the rim. The shade `0.45 + 0.55 × weight` makes each flat cone look like a dome.

@details Deeper: where no seed is struck
The point where the ray meets the head's plane, z = 0, is the eye plus `eye.z / -direction.z` times the direction, at
r from the middle. Within the head's radius, from the push constants, is the backing, the oldest colour halved. Past
it, `reach = (r - radius) / 0.42`; a petal where `reach` is below 1 and the angle's place within its petal,
`fract(atan(y, x) / 2π × 21) - 0.5`, is within `0.45 sin(π clamp(0.15 + 0.85 reach, 0, 1))` of 0: 21 petals,
narrow at the head and the tip. Otherwise the sky, a mix by the pixel's height. All of it is in the README, to the
constant.
@end

@byhand
Q: Pixel (39, 500), and pixel (40, 500): which of them is bar 0?
A: (39, 500): `along` is 23 / 30 = 0.767, below 0.8. At x = 40 it is 0.8, not below: the panel. Bar 0 spans x 22 to 39.
Q: A bar whose time is a fiftieth of the longest?
A: 0.02 × 76 = 1.52 rows, so the least, 3: rows 498 to 500. A bar always shows its colour at its foot, row 500, where the checks read it.
Q: What colour does the check at (322, 112), inside the head where no seed is, expect?
A: The backing, `kOld` halved: (0.13, 0.065, 0.02), bytes 33, 17, 5.
Q: A ray that misses the head and meets the plane at reach 0.5, in the middle of a petal?
A: The petal's half-width there is 0.438; its colour (1.00, 0.80, 0.08) × (1 - 0.35 × 0.5), bytes 210, 168, 17.
Q: The query started and never walked?
A: Stage 3 stops: "The shader walks each ray through the top level", 0 of 1 (run a12). The spec looks for `OpRayQueryProceedKHR`, what `rayQueryProceedEXT` compiles to.

**Also required.** The README's first lines exactly: they are the contract with Step 11's set and push constants. The
bar colours: orange (0.95, 0.45, 0.12) for kind 1, a rebuild; blue (0.20, 0.70, 0.85) for kind 2, a refit; red
(0.85, 0.10, 0.10) for kind 3, no time; nothing for kind 0. The checks read each bar's foot, at (31, 500), (61, 500),
(421, 500) and (451, 500), and nothing of its height. A head of one seed takes age 1. At 512 by 512 no invocation is
past the edge, so the early return is checked only by reading.

**Write** `sunflower.comp`.

@nudge
The chart's rows never send a ray. Where in `main` must its test go, and how does it end?

@nudge
The age divides by the frame's seeds less one. What does that give for a head of one seed?

@mine

@seen Every stage runs now. Stage 3 finds the walk in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky, and every check of the picture fails.

## Step 10 · The head, and two structures made for the largest {think sim=10}

`Setup` gains two steps. `"head"` makes the head's two buffers, once, for the largest head. `"structures"` makes the
bottom level and the top level, each with its scratch, for the most it will ever hold, and builds neither: every frame
builds. The numbers, at the default growth:

```
uint32_t most = 80u * 8u;                                   // 640 seeds: the largest head
float spacing = 1.f / std::sqrt(static_cast<float>(most));  // 0.0395: the full head has radius 1
std::vector<glm::vec3> points;
PlaceSeeds(most, 0u, spacing, points);                      // 21120 points; seed 0's centre (0.028, 0, 0.010)
std::vector<uint32_t> indices = SeedIndices(most);          // 61440 indices: 20480 triangles
RayTracing::TriangleMeshDesc part;
part.vertexCount = 80u * 33u;                               // 2640: the first growth's points only
part.indexCount = 80u * 96u;                                // 7680: its triangles' corners
RayTracing::BlasGeometry first = RayTracing::DescribeTriangles(part);  // 2560 primitives, maxVertex 2639
VkDeviceAddress start = 0x10008;                            // say the records' buffer starts here
VkDeviceAddress at = RayTracing::AlignUp(start, 16u);       // 0x10010: its first multiple of 16, 8 bytes in
```

(`PlaceSeeds` and `SeedIndices` are the README's. `DescribeTriangles` is [Lesson 114](lesson:114#step-8)'s, Step 8:
the geometry and its range for a mesh; `AlignUp` is its [Step 10](lesson:114#step-10).)

**The contract.** `"head"` places the largest head's points for frame 0 and makes two host-visible buffers, the points
and all the indices. `"structures"` makes the bottom level for 20,480 triangles with `ALLOW_UPDATE` and
`PREFER_FAST_BUILD`, and the top level for one record with `PREFER_FAST_BUILD`; logs the README's line for each; builds
nothing. `Cleanup` destroys both.

**Buffers for the largest head, once.** Every frame writes its own seeds' points into the same vertex buffer, and a
smaller head uses its first seeds. That works because the indices of seed k name only seed k's points: the first N
seeds' indices are a whole mesh of N seeds. `Resources::HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes
each buffer, host-visible and mapped, so the CPU can write the points again.

**Sizes for the most it will hold.** `vkGetAccelerationStructureBuildSizesKHR` takes the most primitives a build will
have, and the sizes it gives hold for every build of as many or fewer. A head that grows needs a structure that fits
its largest self from the start. So the structure, its buffer and both scratch buffers are made once, here, and no
frame allocates.

**The flags.** A structure built without `ALLOW_UPDATE` may never be updated, and the head is refitted on the frames it
only swirls (Step 12). `PREFER_FAST_BUILD` asks for a quicker build at some cost to the tree, since it is rebuilt or
refitted every frame.

@byhand
Q: The bottom level made for the first growth's 2,560 triangles, not the largest head's?
A: Frame 2 rebuilds with 5,120. The layer reports `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-10126`, "was created with size (266264), but an acceleration structure build with corresponding ppBuildRangeInfos[0] requires a minimum size of (532488)", and the build scratch's rule, `-12258`{os||; then, at the next refit, the update scratch's, `-12259`}. Then the app crashes, exit code -1073741819, an access violation. Stage 4 (run a05).
Q: The bottom level made without `ALLOW_UPDATE`?
A: It then has no update scratch, so frame 1's refit is recorded with a scratch address of 0: the layer reports "scratchData.deviceAddress is zero" (`-12260`), and the app crashes, exit code -1073741819 (run a07). The rule the flag exists for, `-03667` ("must have previously been constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR"), the layer 1.4.357 did not report ([Lesson 116](lesson:116#step-3), Step 3).
Q: The record made without the bottom level's address?
A: `MakeInstance` refuses a `blas` of 0 and returns nothing; `Setup` stops at "structures" with "MakeInstance refused the head's record" (run a11).
Q: A buffer whose address is already a multiple of 16, 0x10010?
A: `AlignUp` leaves it: the record goes at offset 0. From 0x10001, the worst case, it skips 15 bytes: why the buffer is 15 bytes larger.
Q: At `--growth 160`?
A: 1,280 seeds, 40,960 triangles: every size is asked for that, once.

**Also required.** One line each:

- `CreateStructure(type, geometry, most, flags, out)`: [Lesson 115](lesson:115#step-11)'s build by hand, Step 11,
  stopped before the build. The sizes for `most` primitives, the structure on a device-local buffer of its size, and
  `out.flags` kept for every later build. The build scratch and, with `ALLOW_UPDATE`, the update scratch of
  `updateScratchSize`. Then the structure's address and the README's log line.
- Each scratch: a buffer of its size plus the GPU's `minAccelerationStructureScratchOffsetAlignment` (8 on the
  course's GPU), its address rounded up with `AlignUp`.
- `DescribeSeeds(vertices, indices, seeds, out)`, a function of the file: the `TriangleMeshDesc` of N seeds (N × 33
  points at a stride of 12 bytes, N × 96 indices), refused with `InvalidArgument` where `ValidateTriangles` refuses
  it, then `DescribeTriangles`.
- The record: `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) of the identity transform and the bottom
  level's address, which exists once the structure is made. The record goes in a buffer 15 bytes larger than itself,
  at the buffer's first address that is a multiple of 16, since a build reads records only there
  ([Lesson 115](lesson:115#step-12), Step 12). No run here logs where the record went: the rounding is checked only
  by reading.
- `Cleanup` destroys each structure with `vkDestroyAccelerationStructureKHR`, asking for the device only where a
  structure exists: it also runs after a `Setup` that failed before there was a device.

**Write** the steps `"head"` and `"structures"`, `DescribeSeeds`, `CreateStructure` and `Cleanup`.

@details Need a reminder? std::optional
`std::optional<T>` holds a `T` or nothing. `if (record)` asks which; `*record` is the `T`. A buffer kept as
`std::optional<Resources::Buffer>` can be made later than the app itself, in `Setup`.
@end

@nudge
`vkGetAccelerationStructureBuildSizesKHR` takes a pointer to a count of primitives. Which head's count must it be?

@nudge
Which of the two structures needs a second scratch buffer, and which flag says so?

@mine

@seen The same picture. The app's log, `Apps/117a/Output/RunApps/Sunflower.log`, has its first lines of its own, which on the course's GPU read (from the finished app's run: these lines do not change after this step; in the log each also has the time, the level and the file):

@terminal renders/appvariants.out 10-11

## Step 11 · Every frame: the seeds, a rebuild, and the trace {think sim=11}

Every frame places its seeds, copies them into the vertex buffer, describes their geometry,
rebuilds the bottom level, rebuilds the top level over it, and traces. In this step every frame rebuilds: Step 12
decides when a refit is enough. Frame 3, by numbers:

```
float spacing = 1.f / std::sqrt(640.f);                       // 0.0395, as in Step 10
std::vector<glm::vec3> points;
uint32_t seeds = SeedsAt(3u, 80u);                            // 160: frame 3 comes after the second growth
PlaceSeeds(seeds, 3u, spacing, points);                       // 5280 points to copy: 160 seeds of 33
float radius = spacing * (std::sqrt(seeds - 0.5f) + 0.85f);   // 0.533: the last seed's rim, for the push constants
```

**The contract.** Each frame: its seeds placed and copied into the vertex buffer's mapping, their geometry described.
Then the bottom level built (mode `BUILD`), a barrier, the top level built over its record, a barrier. Then the
dispatch with `{seeds, radius}` pushed, the picture blitted onto the target. `Setup` gains `"picture"`, `"set"` and
`"pipeline"`.

**The top level after it.** The top level keeps a box round its bottom level, worked out when it was built. A bottom
level that changed leaves that box stale, though the one record did not change. So the top level is built again every
frame, after the bottom level.

**Two barriers.** The top level's build reads the bottom level, and the trace reads the top level: each read must
wait for the build before it. Lesson 115's builds recorded such a barrier after each build
([Lesson 115](lesson:115#step-11), Step 11); here one goes between the two builds and one before the dispatch.
`Sync::RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) records one barrier from a stage and its accesses
to a stage and its accesses.

**No wait for the buffers.** The framework waited for the last frame's fence before this frame began
([Lesson 37](lesson:37#step-19), Step 19), so the GPU reads neither buffer while the CPU writes the points.

@byhand
Q: The points placed for the frame but never copied into the vertex buffer?
A: The head stays as `MakeHead` placed it for frame 0, and the three checks of the seeds fail: 4 of 7 (run a04).
Q: The geometry described every frame for the first growth's 80 seeds?
A: Only those are built, the two checks of the outer seeds fail: 5 of 7 (run a03). Its later rebuilds are short ones: 0.611 ms for frame 14's in that run.
Q: The top level built in frame 0 only?
A: Its box is frame 0's head: rays miss whatever grew past it. The newest seeds and the swirled seed fail, 5 of 7 (run a06).
Q: The barrier between the two builds left out? The one before the trace?
A: Between the builds, all five stages pass, and synchronization validation said nothing (run a09). Checked only by reading. Before the trace: "READ_AFTER_WRITE hazard detected" at the dispatch, and stage 4 stops (run a10).
Q: The points read by a stride of 16 bytes?
A: A point is 3 floats, 12 bytes: the build reads the wrong floats, and the three checks of the seeds fail, 4 of 7 (run a13).

**Also required.** One line each:

- `RecordBuild(cb, type, geometry, primitives, mode, structure)`, const: records one build of `structure`, from
  `geometry` and a range of `primitives`, in `mode`, with the structure's own `flags` and its build scratch, through
  `Functions()`.
- `"picture"`: an image of the app's own, `R8G8B8A8_UNORM`, storage and transfer source, blitted onto the target as
  Lesson 115's apps do ([Lesson 115](lesson:115#step-13), Step 13). With `--window` the target is a swapchain image,
  made without storage usage.
- `"set"`: the chart, a `HostBuffer` of 16 `ChartBar`s (one `glm::vec4` each), all 0 for now. One set of three
  compute bindings from a pool of one: the picture in `GENERAL`, the top level, the chart.
- `"pipeline"`: the shader, the set's layout and a push range of `sizeof(Head)`, a `uint32_t` and a `float`, 8 bytes.
  Each frame's dispatch is `DispatchFor` the target's size in groups of 8 by 8, checked by `ValidateDispatch`.
- The set is written once, in `Setup`: the structures are made once and only built again, so the handles it names
  never change. No check reads that: checked only by reading.

**Write** `RecordBuild`, the steps `"picture"`, `"set"` and `"pipeline"`, and the frame.

@nudge
The top level's one record never changes. What in it goes stale when the bottom level is built again?

@nudge
Which buffer must the frame's points reach before the build is recorded, and through what pointer?

@mine

@seen The flower, as frame 15 has it, rebuilt from its points in every frame. The three checks of the seeds pass; the chart is empty, since no time has been written into it yet, and its four checks fail.

## Step 12 · Rebuild when it grew, refit when it swirled {think sim=12}

Each frame compares its seeds with those of the last build. A head that grew is
rebuilt; one with the same seeds is refitted. Three frames:

```
uint32_t built = 0u;                    // the seeds of the last build: none before frame 0
uint32_t seeds = SeedsAt(0u, 80u);      // 80, not 0: grew, so frame 0 rebuilds
built = seeds;                          // built 80
seeds = SeedsAt(1u, 80u);               // 80, the same: frame 1 refits, mode UPDATE
seeds = SeedsAt(2u, 80u);               // 160: grew again, frame 2 rebuilds
```

**The contract.** A frame whose seeds differ from `builtSeeds_` describes the geometry again, rebuilds (mode `BUILD`,
the build scratch) and keeps the count. Any other frame refits: mode `UPDATE`, the structure as its own source, the
update scratch, the geometry kept from the last build.

**What a refit may not do.** An update keeps the triangles the structure was last built with, and [[moves]] their boxes
to the points the buffers hold now. Its primitive count "must have the same value which was specified when
srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-primitiveCount-03769`). A head with
more seeds has more triangles: it must be rebuilt.

**What a refit is for.** The same seeds, swirled: the same triangles at new places. A refit [[moves]] the boxes
and keeps the tree, which is less work than a rebuild where the GPU is made for it. The swirl turns the outer seeds
faster than the inner ones, so the head does not keep its shape: no transform of the record could do it, and the
bottom level itself must change. Step 5's first figure draws the frames.

@byhand
Q: Of App A's 16 frames, which rebuild?
A: Frames 0, 2, 4 and so on to 14, each after a growth: 8 rebuilds and 8 refits. With `--frames 24`, frames 16 to 23 keep 640 seeds: all refits.
Q: Every frame refitted after frame 0, with each frame's own count?
A: All five stages pass, 7 of 7 (run a01): the layer 1.4.357 does not report `-03769`, and the course's GPU drew the grown head right all the same. A rule of the specification, checked only by reading.
Q: Every frame rebuilt?
A: The picture is right, and the bars of frames 1 and 13 are orange: 5 of 7 (run a02).
Q: A refit with no source structure set?
A: "pInfos[0].mode is VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR, but srcAccelerationStructure is VK_NULL_HANDLE", `-04630`, at each refit, and stage 4 stops (run a08).
Q: Every refit given the build's scratch?
A: All five stages pass and the layer said nothing (run a20): on the course's GPU the two scratch sizes are equal, {os|2,949,144|2,867,252} bytes (Step 10's log). An update's scratch must hold `updateScratchSize` (`-12259`): checked only by reading.
Q: How many triangles does frame 13's refit keep?
A: 560 seeds × 32 = 17,920, those of frame 12's rebuild.

**Also required.** The refit names the structure's own flags, the ones it was built with. Its geometry is the one kept
from the last build: an update's triangles must keep their `maxVertex` (`-03764`) and their count.

**Write** `builtSeeds_`, the decision, and the refit's half of `RecordBuild`.

@details Need a reminder? The conditional operator
`a ? b : c` is `b` when `a` is true, else `c`, and is a value: `grew ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR
: VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR` can be passed straight to a call.
@end

@nudge
What must `builtSeeds_` start at for frame 0 to rebuild without a case of its own?

@nudge
In mode `UPDATE`, which two members of the build info change?

@mine

@seen The same picture: a refit of the swirled seeds draws what their rebuild drew. Nothing in it shows which the frame did yet; the chart, which will, is still empty.

## Step 13 · The timer: each frame's work, timed and read a frame later {think sim=13}

The chart's bars come from a `GpuTimer` of two regions: region 0 round the whole frame, region 1 round the bottom
level's rebuild or refit. Each frame's times are read at the start of the next. One region, timed, and one with its
timestamps swapped:

```
Profiling::TimestampProperties props;                                   // 1 ns a tick, 64 valid bits, as here
double work = Profiling::ElapsedNanoseconds(4000000u, 5500000u, props);  // 1500000: 1.5 ms between Begin and End
double swapped = Profiling::ElapsedNanoseconds(5500000u, 4000000u, props);  // 1.8e19: End first wraps round 2^64
auto fine = Profiling::ValidateTimings({{"the bottom level's work", work}}, 9.0e6);  // empty: a time, in a 9 ms frame
auto wrong = Profiling::ValidateTimings({{"the bottom level's work", swapped}}, 9.0e6);  // one sentence: red
```

(`ElapsedNanoseconds` is [Lesson 80](lesson:80#step-7)'s, Step 7; `ValidateTimings`, its
[Step 11](lesson:80#step-11), returns what cannot be a time, here "the bottom level's work: longer than the frame
containing it; suspect a counter wrap". Its second argument is the frame's own time in nanoseconds, here 9 ms; the
app passes region 0's: a region longer than its frame cannot be a time.)

**The contract.** `Setup` gains `"timer"`, after `"structures"`: the graphics family's timer properties, logged, and a
timer of 2 regions. Each frame resets it and writes both regions. The next frame first reads them. It keeps region 1
as a bar of the last frame's work if `ValidateTimings` says nothing, else a red bar. It logs the bar and writes the
last 16 bars into the chart.

**The timer, Lesson 80's.** `QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) of the GPU and the
graphics queue's family gives the nanoseconds a tick and the valid bits; `GpuTimer::Create`
([Step 9](lesson:80#step-9)) a pool of two queries a region. `Reset` records the reset of every query; `Begin` and
`End` write a region's two timestamps.

**A time exists once its work has run.** After `Submit` the work has not run yet. The framework waits for the frame's
fence before the next frame begins. So the next frame's start is the first place the times are certainly there
and, before its own `Reset`, a place where they still are. `Read` ([Step 10](lesson:80#step-10)) asks without waiting:
a region with a query unavailable comes back empty. So frame N's bar is drawn by frame N + 1, and frame 15 shows
frames 0 to 14.

@figure timer

@byhand
Q: The queries never reset in the frame's command buffer?
A: "query not reset", `VUID-vkCmdWriteTimestamp2-None-03864` ("All queries used by the command must be unavailable"), for each query, and stage 4 stops (run a14).
Q: Region 1's `End` written before the work and its `Begin` after?
A: Every region comes back longer than its frame, as the trace's `swapped`; `ValidateTimings` says so, and every bar is red: 3 of 7 (run a15).
Q: As that, and every available region taken as a time, without `ValidateTimings`?
A: All five stages pass: every bar as tall as the others, and the log gives each a time of 18 million million milliseconds (run a19). Checked only by reading the log.
Q: Region 1 begun and never ended?
A: Its second query is never available, so it is no time: every bar red, 3 of 7 (run a17).
Q: Each frame's times read in the same frame, before its submit?
A: Frame 0 reads queries never reset: `VUID-vkGetQueryPoolResults-None-09401` ("must not be uninitialized"), and stage 4 stops (run a16).
Q: A timer of one region?
A: `Begin` of region 1 is the assertion "a region past the timer's last", and the app ends with exit code -1073740791 (run a18).
Q: At which x is the foot of frame 14's bar read?
A: Slot 14's middle, 16 + 30 × 14 + 15 = 451.

**Also required.** One line each:

- `Work`, an enum, `Rebuild` 1 and `Refit` 2; `Bar`, a struct: `work`, `triangles`, and `nanoseconds`, an
  `std::optional<double>`.
- `pending_`: set once the frame's commands are ended, to the frame's work and its seeds × 32 triangles, no time yet.
- `ReadLastFrame`: takes `pending_`, reads, decides, and logs "a rebuild of N triangles: T ms" (three decimals; "a
  refit of  N" with two spaces) or "...: no time: " and why. It pushes the bar on `bars_`, dropping the oldest past
  16.
- `WriteChart`: bar k's `vec4` has x its kind, its `work` or 3 without a time, and y its time over the longest of the
  bars, or 1. The 16 go into the chart's `MappedData()` with `std::memcpy`.
- The bar keeps the work of the frame that wrote the timer: kept with the next frame's work instead, every bar would
  be one frame off. No run made that mistake: checked only by reading.

**Write** the step `"timer"`, `ReadLastFrame`, `WriteChart`, and the timer's calls in the frame.

@details Need a reminder? std::deque
`std::deque<T>` is a sequence that grows and shrinks cheaply at both ends: `push_back` adds at the end, `pop_front`
drops the first. Kept to 16 that way, it holds the last 16 bars, oldest first.
@end

@nudge
At the start of a frame, what must come first: reading the times, or this frame's `Reset`?

@nudge
`pending_` holds the last frame's work until its times are read. When is it set, and when emptied?

@mine

@seen App A is done: all five stages, 7 of 7. The log has one line a frame read; on the course's GPU, in one run, they began (in the log each line also has the time, the level and the file):

@terminal renders/appvariants.out 13-17

## Step 14 · App B: the app, and a device that can trace {quick sim=14}

App B's first form: Step 8 again, with its own class, option and sky. Its option counts the drones:

```
uint32_t drones = 12u;                              // --drones 12, the most: two of each of the 6 colours
uint32_t colour = 7u % 6u;                          // 1: drone 7 wears drone 1's colour
VkClearColorValue sky{{0.70f, 0.78f, 0.88f, 1.f}};  // the horizon, until Step 17: bytes 178, 199, 224
```

**The contract.** `Setup` refuses a `--drones` outside 1 to 12 with `InvalidArgument` before any device is made, then
runs `"device"`, App A's. Each frame clears the target to the horizon's colour, leaves it in `FinalLayout()`, and
submits once.

**Also required.** The class `Apps::Skyline` in `Source/Skyline.hpp` and `Source/Skyline.cpp`, `main.cpp` only running
it; `drones_` 6 at first. Measured with `--drones 13`: "InvalidArgument: --drones must be from 1 to 12; it is 13",
exit code 1 (run option-drones).

**Write** `main.cpp`, `Skyline.hpp` and `Skyline.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 15 writes.

## Step 15 · The shader: three queries, each nearer than the last {think sim=15}

`Shaders/skyline.comp`, new. This is App B's method in the GPU's hands: two top levels, one built once and one built
every frame, and the last frame's drones in a third, drawn as one picture. A ray query walks one top level, so each
pixel walks three, and keeps the nearest hit.

**The maths, whole.** The eye is at (0, 7, 7.5), looking at (0, 0, 0.3). `forward` points from the eye there; `right`
is `forward` crossed with (0, 1, 0); `up` is `right` crossed with `forward`. A pixel's ray is `forward + screen.x ×
0.42 × right - screen.y × 0.42 × up`, normalized: the pinhole of [Lesson 115](lesson:115#step-16)'s App B, Step 16.
The README's ray also multiplies `screen.x` by `aspect`, the width over the height: 1 at 512 by 512.

1. **The city.** Its query reaches from 0 to 100. A committed triangle is a tower: `nearest` is its distance, `t`. The
   ray in the [[instance]]'s own space meets the unit cube. So the struck point's largest part, x, y or z, names the
   face, and its sign which side, as Lesson 115's App B found its squares ([Lesson 115](lesson:115#step-20), Step 20).
   The towers are never turned, so that [[axis]] is the face's normal in the world too. No tower and a ray going
   down: the ground, at `t = -7 / direction.y`, if that is below 100.
2. **The drones.** Their query reaches from 0 to `nearest`. A drone behind a tower or the ground is then never
   committed, and one it does find is nearer, so it is drawn, and `nearest` becomes its distance. The struck point in
   the sphere's own space is its normal there. `mat3` of `rayQueryGetIntersectionObjectToWorldEXT` turns it into the
   world. A drone is scaled the same in every direction, so that vector, normalized, is its normal.
3. **The trail.** The last frame's drones, from 0 to `nearest` after the drones: a hit mixes 0.45 of its drone colour
   into what is there.

Each colour is lit by the sun, `(0.48, 0.80, 0.36)`, as `0.30 + 0.70 × max(dot(normal, sun), 0)`. A tower's colour is
the README's tower colour number `c % 4`, of four, and a drone's its drone colour `d % 6`, of six. Here c and d are
the records' custom index, asked of the committed hit with `rayQueryGetIntersectionInstanceCustomIndexEXT`
([Lesson 114](lesson:114#step-9), Step 9). The ray of pixel (252, 255), a street, on the CPU:

```
glm::vec3 eye{0.f, 7.f, 7.5f};                                                     // above the city, behind it
glm::vec3 forward = glm::normalize(glm::vec3(0.f, 0.f, 0.3f) - eye);               // (0, -0.697, -0.717)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.717, -0.697)
glm::vec2 screen = (glm::vec2(252.f, 255.f) + 0.5f) / 512.f * 2.f - 1.f;           // (-0.014, -0.002)
glm::vec3 direction = glm::normalize(forward + screen.x * 0.42f * right - screen.y * 0.42f * up);
float ground = -eye.y / direction.y;                                               // 10.05: where y reaches 0
glm::vec3 lit = glm::vec3(0.20f, 0.22f, 0.21f) * (0.30f + 0.70f * 0.80f);          // bytes 44, 48, 46
```

(`direction` is (-0.006, -0.696, -0.718). The ground's normal is (0, 1, 0), so its dot with the sun is 0.80.)

@figure reach

@question 171 1
**A roof.** A tower of colour 2, (0.78, 0.56, 0.44), struck on its roof. What is the red byte of its pixel?
@hint
A roof's normal is (0, 1, 0): its dot with the sun is the sun's y.
@worked
0.30 + 0.70 × 0.80 = 0.86, and 0.78 × 0.86 = 0.6708, × 255 = 171. The check at (210, 203) expects rgb(171, 123, 96).
@end

@question 0.636 0.001
**A wall.** A tower struck at own-space point (0.5, 0.2, -0.1). By what factor is its colour lit?
@hint
The largest part names the face; the sign, which side.
@worked
x, 0.5, is the largest, and positive: the normal is (1, 0, 0). Its dot with the sun is 0.48, so 0.30 + 0.70 × 0.48 =
0.636. The face at -x gets only the 0.30.
@end

@question 10.05 0.01
**The drones' reach.** The ray of pixel (252, 255) above strikes no tower. Up to what distance does its drones' query
reach?
@hint
The city's query found nothing, so `nearest` is the ground's distance.
@worked
`-7 / -0.6965` = 10.05. A drone farther than that along this ray would be under the ground: not committed.
@end

@question 217 1
**The trail.** A trail hit over a roof of colour 0, whose red is 0.731 (byte 186). The drone's colour, lit, has red 1.0.
What red byte does the pixel get?
@hint
`mix(a, b, 0.45)` is a + 0.45 × (b - a).
@worked
0.731 + 0.45 × (1.0 - 0.731) = 0.852, × 255 = 217.
@end

**Write** `skyline.comp`, starting with the README's first lines: the picture at binding 0, the city, the drones and
the trail at bindings 1, 2 and 3. Its edge cases:

- each query walked with `rayQueryProceedEXT` until it returns false
- `nearest` set where each hit is taken, the city's, the ground's and a drone's, before the next query starts
- the ground only for a ray going down and nearer than 100
- an invocation outside the picture returns

@byhand
Q: The three queries started and never walked?
A: Stage 3 stops: "The shader walks each ray through the top levels", 1 of 2 (run b17). Stage 3's check passes as soon as one query is walked.
Q: Only the drones' query never walked?
A: Stage 3 passes, and no drone is drawn: the check of drone 3 fails, 5 of 6 (run b18).
Q: The colours by the instance's index among the records, in place of the custom index?
A: Stage 3 stops: "The shader colours by the instance's custom index" (run b10). It looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`.
Q: The drones' query reaching as far as the city's, 100?
A: Drone 2, behind a tower, shows through it: "A drone behind a tower is hidden by it" fails, 5 of 6 (run b03).
Q: The trail's query reaching as far as the city's?
A: All five stages pass, 6 of 6: no pixel a check reads changed (run b19). A trail behind a drone would show through it: checked only by reading.

**Also required.** The README's constants, to the digit: the checks read the colours, within their tolerances.

@nudge
Which value does each query after the first take as its greatest distance, and where is it set?

@nudge
The sphere's own-space point is its normal there. What turns it into the world's?

@mine

@seen Every stage runs now. Stage 3 finds both its methods in the shader. The app does not use the shader yet: the picture is Step 14's sky, and every check of the picture fails.

## Step 16 · Two shapes, and the city: a top level built once {think sim=16}

Two steps of `Setup`: `"shapes"`, a cube's bottom level and a sphere's, and `"city"`, one record a tower and their top
level. All three are built once, in `Setup`, and never again. Tower 0, by numbers:

```
std::vector<Skyline::Tower> city = PlanCity();                     // 256 towers
Skyline::Tower t = city[0];                                        // at (-3.75, -3.75), 0.268 tall, colour 1
glm::mat4 m = glm::translate(glm::mat4(1.f), glm::vec3(t.at.x, 0.5f * t.height, t.at.y)) *
              glm::scale(glm::mat4(1.f), glm::vec3(0.3f, t.height, 0.3f));   // scaled first, then moved
glm::vec4 corner = m * glm::vec4(0.5f, 0.5f, 0.5f, 1.f);           // (-3.6, 0.268, -3.6): its top corner
RayTracing::AsInstanceDesc plan;
plan.transform = Columns(m);                                       // floats 12 to 14: -3.75, 0.134, -3.75
plan.customIndex = t.colour;                                       // 1: the README's tower colour 1
plan.blas = 0x20000;                                               // say the cube's address
std::optional<VkAccelerationStructureInstanceKHR> record = RayTracing::MakeInstance(plan);  // matrix[0][3] -3.75
```

(`PlanCity` and `Skyline::Tower` are the README's. `Columns(m)` is yours: the 16 floats of a `glm::mat4` in the order
glm keeps them, column by column, as `AsInstanceDesc::transform` wants them.)

**The contract.** `"shapes"` makes and builds a bottom level of `MakeCube(1.f)` and one of `MakeSphere(1.f, 16u, 8u)`;
`"city"` makes 256 records, each the cube scaled then [[moved]], its colour as custom index, and builds their top level.
All with `PREFER_FAST_TRACE`, each build waited for and followed by a barrier. `Cleanup` destroys the three.

**One cube for 256 towers.** A bottom level holds a shape once; each record places it. A tower is the unit cube
scaled to 0.3 wide and its height tall, then [[moved]] to stand on the ground. In glm, read from the right as matrices
apply: `translate` times `scale`. The record keeps the transform column by column, as glm does
([Lesson 114](lesson:114#step-9), Step 9), so it is copied as glm holds it.

**Built once, for tracing.** The city never [[moves]], so its top level is built once, in `Setup`, with
`PREFER_FAST_TRACE`: every frame traces it, and none builds it again. The shapes too.

@byhand
Q: The towers moved into place but never scaled?
A: Each is the unit cube: tower 0's top corner is at (-3.25, 0.634, -3.25), not (-3.6, 0.268, -3.6). Three checks fail, 3 of 6 (run b08).
Q: Scaled after they are moved, `scale` times `translate`?
A: The move is scaled too: tower 0 stands at (-1.125, 0.036, -1.125), and the city lies in a smaller square. 1 of 6 (run b09).
Q: Each transform copied row by row?
A: The translation lands in floats 3, 7 and 11, the row a record does not keep: every tower stands at the middle, piled on the others, and so do the drones. 0 of 6 (run b07).
Q: Every tower's custom index left 0?
A: Every tower is the first colour, and the trail falls on a roof of another colour: 4 of 6 (run b06).
Q: The city rebuilt every frame as well?
A: All five stages pass, 6 of 6 (run b04): the same picture, at the cost of a build over 256 records a frame. Checked only by reading.
Q: No barrier after a build in `Setup`?
A: All five stages pass, 6 of 6 (run b21): checked only by reading.

**Also required.** One line each:

- `Structure`, a struct: `handle`, `storage`, `address`, `flags`, `scratch` and `scratchAddress`. `CreateStructure` is
  App A's with one scratch; `RecordBuild` is App A's, mode `BUILD` only.
- `BuildNow`: records one build and the barrier after it into an `ImmediateSubmit`, and waits, as Lesson 115's builds
  did ([Lesson 115](lesson:115#step-11), Step 11). The barrier makes the build's writes visible to later builds and
  to the compute shader.
- `MakeShape`: a mesh's points and indices in two `HostBuffer`s, kept in `shapeBuffers_`. `Common::MakeCube` and
  `MakeSphere` give `Vertex3D`s, 32 bytes each with the position first, so the build reads positions by a stride of
  32, as Lesson 115's App B did.
- `DescribeInstances`, a function of the file: given a records buffer 15 bytes larger than its records, a geometry of
  type [[instances]] at its address rounded up to 16, and the offset where the records go. Checked only by reading.
- `"city"`: the records written at that offset, the README's log line, their top level made for 256 and built.
- `Cleanup` destroys the three structures, asking for the device only where one exists.

**Write** `Columns`, `CreateStructure`, `RecordBuild`, `BuildNow`, `MakeShape`, `DescribeInstances`, the steps
`"shapes"` and `"city"`, and `Cleanup`.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` is a pointer to the first of a `glm::mat4`'s 16 floats, as glm stores them.
`std::copy_n(from, n, to)` copies n values starting at `from` to `to`; `out.begin()` is where an `std::array` starts.
@end

@nudge
The cube's points are scaled first. On which side of the product does `scale` go?

@nudge
What does the shader read to colour a tower, and which field of the record carries it?

@mine

@seen The same picture: the city is built, and nothing looks at it yet.

## Step 17 · The ring: two slots of drones, and the trace {think sim=17}

The drones' ring and the picture. A `FrameRing` of 2 and two slots, each holding a buffer of the drones' records, a top
level made for them, and a descriptor set. Frame 11, the frame `RunApps` captures:

```
Presentation::FrameRing ring{2u};                   // two slots
uint32_t now = ring.SlotFor(11u);                   // 1: frame 11 builds and traces slot 1
uint32_t last = (now + 1u) % ring.Slots();          // 0: slot 0 still holds frame 10's drones, the trail
glm::vec3 at = DroneAt(3u, 11u);                    // (0.568, 1.5, 2.486): drone 3, the yellow one
glm::mat4 m = glm::translate(glm::mat4(1.f), at) * glm::scale(glm::mat4(1.f), glm::vec3(0.16f));  // radius 0.16
```

(`DroneAt` is the README's. `FrameRing` and `SlotFor` are [Lesson 37](lesson:37#step-8)'s, Step 8: frame f's slot is
f modulo the slots.)

**The contract.** `Setup` gains `"ring"`, which makes both slots and builds each from frame 0's records, then
`"picture"`, `"sets"` and `"pipeline"`. Each frame traces with the set of slot `SlotFor(frame)`, which binds that slot's
drones at binding 2 and the other slot's at binding 3. The drones do not fly yet: Step 18 rebuilds them.

**Why a ring.** The trail is the last frame's drones. If frame f built its drones into the only top level, the last
frame's would be gone. With two, frame f builds into slot `SlotFor(f)`, and the other slot is the one frame f - 1
built, untouched. What a frame writes is the frame's own, once per slot, as [Lesson 37](lesson:37#step-2), Step 2 had
it for a buffer. Step 5's second figure draws the two top levels and the ring.

**Both built before the first frame.** Frame 0 traces slot 1 as the last frame's, and a top level must be built before
it is traced. So `Setup` writes both slots' records for frame 0 and builds both: at frame 0 the trail lies under the
drones.

@byhand
Q: Slot 0 for every frame: written, built and traced?
A: The trail stays where frame 0 put the drones, since slot 1, built in `Setup`, is never built again: none lies where frame 10 had drone 3, 5 of 6 (run b11).
Q: A ring of one slot?
A: `SlotFor` is then 0 for every frame: the trail is this frame's own top level, under its drones. 5 of 6 (run b16).
Q: Each slot's set binding its own slot at binding 3?
A: The same: the trail under the drones, 5 of 6 (run b20).
Q: The city's binding, 1, given this slot's drones?
A: The towers are never traced: five checks fail, 1 of 6 (run b01).
Q: The slots made in `Setup` but not built there?
A: All five stages pass (run b15): the layer 1.4.357 said nothing of frame 0's trace of a slot never built, and by frame 11 both slots are built. Checked only by reading.
Q: In which slot are drone 3's records of frame 10, and where is it?
A: Slot 0, at (0.155, 1.5, 2.545): the trail's check, at (268, 296), reads it there.

**Also required.** One line each:

- `Slot`, a struct: `records`, an optional buffer; `recordsAt`, where in it the records start; `geometry`; `drones`, a
  structure; `set`.
- `WriteDrones(frame, slot)`, const: each drone's record, `MakeInstance` of `Columns(translate × scale(0.16))` with
  its number as custom index and the sphere's address, written into the slot's buffer at `recordsAt`.
- `"ring"`, for each slot: a buffer of `drones_` records plus 15 bytes, `DescribeInstances`, `CreateStructure` of a
  top level for `drones_`, `WriteDrones` of frame 0, `BuildNow`; then the README's log line.
- The drones' top levels made with `PREFER_FAST_BUILD`: a hint, since each is built every second frame; nothing
  checks it.
- `"sets"`: a [[layout]] of a storage image and three acceleration structures, a pool of two sets, slot s's set
  written once with the picture, the city, slot s's drones and slot `(s + 1) % 2`'s.
- `"picture"` and `"pipeline"` as App A's, with `Shaders/skyline.comp` and no push range; the frame: App A's trace and
  blit, with the slot's set, in place of the clear.

**Write** the struct `Slot`, `WriteDrones`, the steps `"ring"`, `"picture"`, `"sets"` and `"pipeline"`, the trace in
the frame, and both slots in `Cleanup`.

@nudge
The sets are written once, in `Setup`. Which slot's drones must slot s's set name at binding 3?

@nudge
Frame 0 traces the other slot as its trail. What must already have happened to it?

@mine

@seen The city and its drones, all where frame 0 put them, in every frame, with the trail under each drone. Four checks pass; the drone and its trail are both checked where frame 11 and frame 10 put them, and both fail.

## Step 18 · Every frame: the drones rebuilt in their slot {quick sim=18}

Each frame writes its drones' records into its slot and rebuilds that slot's top level, a build over 6 records while
the city's 256 are not read. The other slot is untouched:

```
uint32_t slot = ring.SlotFor(11u);                  // 1: frame 11's records go into slot 1's buffer
glm::vec3 was = DroneAt(3u, 10u);                   // (0.155, 1.5, 2.545): drone 3 in slot 0, untouched
```

**The contract.** Each frame, before anything is recorded, `WriteDrones` of the frame into slot `SlotFor(frame)`. Then,
first in the command buffer, that slot's top level built, and a barrier from the build stage's writes to the compute
shader's reads before the trace.

@byhand
Q: The drones' top level built in `Setup` only, never in a frame?
A: The drones never leave frame 0's places: the drone and its trail fail, 4 of 6 (run b02).
Q: The frame's records written into the other slot's buffer?
A: The slot built holds the last frame's records, and the trail those of two frames before: three checks fail, 3 of 6 (run b13).
Q: Both slots' top levels built from slot 0's records?
A: Two checks fail, 4 of 6 (run b14).
Q: The frame's slot built, and the other slot's set bound for the trace?
A: The drone and its trail fail, 4 of 6 (run b12).
Q: No barrier between the drones' build and the trace?
A: "READ_AFTER_WRITE hazard detected" at the dispatch, and stage 4 stops (run b05).

**Also required.** A record `MakeInstance` refuses ends the frame with `InvalidArgument`. The framework waited for the
last frame's fence, so neither slot is being read while the CPU writes.

**Write** the drones' records, their build and the barrier in the frame.

@mine

@seen App B is done: all five stages, 6 of 6.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 117
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours: App A passes 7 of 7 picture checks, App B 6 of 6. The bars and the
log's times come from the course's GPU (Step 5). The colours the checks read are this GPU's, within their tolerances.

Then play. App A: `--growth 160` doubles the head, to 1,280 seeds and 40,960 triangles; `--frames 24` runs on after the
head is full, every frame from 15 on a refit. App B: `--drones 12`, and `--frames 40` with `--capture_frame` at a few
values.

@box At work
A renderer refits what deforms, characters and cloth, each frame, and rebuilds them now and then, a few each frame,
since an update keeps the tree built for the old positions. What appears or disappears, and anything whose
triangles change, is rebuilt. Scenery that never [[moves]] sits in structures built once, often in a top level of its
own, apart from the few things that do move, whose top level is small enough to rebuild every frame. This is common
practice, not measured here.
@end

# Where this shows up next

- [Lesson 118](lesson:118) is AS memory management: the framework's builder, and many structures' memory, which both
  apps made by hand.
