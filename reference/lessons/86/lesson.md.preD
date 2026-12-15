lesson: 86
title: Hierarchical depth and occlusion
emoji: 🏗
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 85, about ten minutes. A colleague's model of GPU culling draws objects it did not keep, from
the second frame on. Before you open a hint, say what the culling shader does to the count, and what sets it back to 0.

@fixit 85a

# Before you start

@outcome
Culling what is on the screen but hidden behind something nearer, twice over, on your framework, and `RunApps` checks
both. App A draws a wall, builds a pyramid of the wall's depth with a compute shader, each level a quarter of the one
below, and asks it about every building of a city behind the wall, with at most four reads a building: is anything here
farther than this building's nearest point? The buildings it culls are drawn as red stripes through the wall. App B asks
the rasteriser about the same city: each building is drawn inside two occlusion queries, coloured by the share of its
samples that are seen, and skipped on the GPU when none is. Measured first, on the course's GPU: a pyramid that keeps the
farthest depth of each four texels and one that keeps the nearest; which level a test reads; the comparison turned
round; and the barriers between the levels left out.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pyramid of depths {background}

Lesson 85 left out what is off the screen. Most of what a dense scene hides is on the screen, behind something nearer:
a wall, a hill, a building. The depth buffer knows what is in front, but an object that covers a large part of the
screen covers thousands of its texels: thousands of reads to test one object, every frame.

A pyramid answers with a few reads. Level 0 is the depth buffer; each texel of level 1 stands for 2 by 2 texels of
level 0, each of level 2 for 2 by 2 of level 1, and so on to one texel. Lesson 29 made a mip level from the one below
by averaging four texels; here each texel keeps one of the four depths instead, because an average of a near depth and
a far one is a depth nothing is at. Which of the four it keeps is Step 2's measurement.

An object is then tested at one level: the finest at which its rectangle covers no more than two texels on each axis,
so at most four reads. It is culled when it is behind every depth those texels hold.

Steps 2 to 4 measure a small pyramid, in a program of plain Vulkan (`renders/measure86.cpp`). One workgroup builds the
whole pyramid in its shared memory, from a 32 by 32 depth buffer the shader makes itself: an occluder at depth 0.3 over
texels 8 to 23, with a hole of 2 by 2 texels in its middle, and the far plane, 1.0, around it. Six objects are tested: A
and E behind the occluder, B in front of it, C behind it but partly over the hole, D in the open, and F behind the
occluder just beside the hole. C is placed so that the first of the texels its test reads holds only the occluder (Step
3); F so that every texel it covers is occluder, while the texels of its level take in the hole beside it (Steps 2 and
3). The program's shader, in order:

@figure shader

## Step 2 · Measured: the farthest or the nearest {background}

The pyramid built with each texel the farthest of the four below it, then the nearest; levels 1 and 2 of each
(`renders/measure86.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-29

@figure pyramid

Keeping the farthest, the hole is still in level 1, 2 by 2, and in level 2, where each texel stands for 4 by 4 of
level 0. Keeping the nearest, it is gone at level 1: each texel over the hole also stands for some of the occluder,
and the occluder is nearer. The six objects against each pyramid:

@terminal renders/make.out 30-45

Against the farthest, A and E were culled and the other four kept. Against the nearest, C was culled as well, though
it can be seen through the hole, and so was F. A region with any far depth in it has something visible through it,
and only the farthest of its depths says so: culling with it may keep an object that is hidden, and never culls one
that is seen. F is the first: it is hidden, every texel it covers is the occluder's, but two of its four level-1 texels
stand for 2 by 2 texels that take in the hole beside it, and so hold 1.0, the farthest of the four. It is kept.

## Step 3 · Measured: which level, and which way round {background}

Every object tested at the top level, then at level 0, reading every texel it covers; then the comparison turned
round; and last, one texel read at the right level, the rectangle's first, instead of every texel it covers there:

@terminal renders/make.out 46-69

@terminal renders/make.out 150-157

@figure test

At the top level, every object was kept: its one texel is the farthest depth in the whole buffer, the far plane, and
nothing is behind that. At level 0, every texel an object covers, up to 16 reads instead of 4, F was culled, the exact
answer, and the other five verdicts were Step 2's. So the pyramid's level gave the same answer as the exact test for
five objects, for a quarter of the reads, and for F kept what the exact test culls: never the other way. Turned round,
every verdict was the opposite one: the occluded objects drawn and the visible ones culled. With one texel read, C was
culled: of its four texels at level 1, two take in the hole and hold 1.0, but the first, (6, 7), stands for texels 12
and 13 across and 14 and 15 down, all occluder, and holds 0.3. The other five verdicts were right: F's first texel, (8,
7), takes in the hole, and each of the other objects' texels at level 1 holds one depth.

## Step 4 · Measured: the barriers {background}

Each level reads what the level below it wrote, by other invocations. Five runs with the [[barrier]] after level 0 only,
and five with no [[barrier]] at all; for each run, the texels of each level unlike the right pyramid's, then the first run
that had any:

@terminal renders/make.out 70-149

The result changed from run to run in both cases, and from one run of the whole program to the next. On the course's
GPU, a texel read before another invocation had written it read 0 (shown as 0), the nearest depth there is, or another
value (shown as ?), whatever the shared memory held. Both did harm. In case 8, C, which can be seen through the hole,
read 0, which hides everything, and was culled; A, behind the occluder, read a value that is no depth at all, which
hides nothing, and was kept. Shared memory starts undefined, so on another GPU such a read may give anything. In case
7, level 1 was right at the end of the run (0 texels wrong), yet A, B and F read values that are no depth at all from
it, and E read 0: with no [[barrier]] between level 1's writes and the tests, the tests read it before it was finished.
The validation layer said nothing. This program runs the layer with its default checks, synchronization validation
off; with it on the layer says nothing either, because a `barrier()` is the shader's own, inside one dispatch, and the
layer's synchronization checks look at commands, not inside a shader: Step 6's runs a20 and a25 leave [[barriers]] out of
the app's tree with synchronization validation on, and a20 fails one check of the picture, a25 two, with no word from the
layer. A run that comes out right is no proof the [[barriers]] are there; reading the shader is.

The program was built and run again on 15 November (`renders/make.15nov.out`) and on 22 November
(`renders/make.22nov.out`). The 22 November run is with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318): `renders/make.sh` takes the course's Vulkan before it builds. Every case but the two races came out as
before: lines 1 to 69 and 150 to 157 of what each run printed are those of `renders/make.out`, the run of 11 November
that this page quotes. Cases 7 and 8 differed again, as they do from one run to the next. In the 22 November run the
layer said nothing: each of the nine cases ends with "the layer: nothing", and the file its words would have gone to
(`renders/words.22nov.out`) is empty. Which version of the layer the runs of 11 and 15 November loaded was not
recorded.

## Step 5 · Two apps: one city, asked twice {background}

Both apps draw the same scene, given in their READMEs: a wall 5 high with a gate in it, seen from in front, and a city
of 24 buildings: 22 behind the wall, a palace far behind those, and a sentry box in front, beside the gate. The ground
and the wall are the occluders. They are drawn first, and their depth is what hides a building or does not. Both apps
answer one question for every building, can any of it be seen?, and each draws what it found.

**App A asks a pyramid.** A renderer's pyramid differs from the one Steps 2 to 4 measured in three ways, and App A has
all three.

- **It is an image.** Its levels are the mip levels of one image (Lesson 29, Step 1: each level half the one before),
  `R32_SFLOAT`, one depth a texel. A shader writes a level through a view of that level alone, and reads any level by
  its number.
- **It is too large for one workgroup.** Level 0 is 256 by 256 texels, half the depth buffer each way. So every group of
  8 by 8 invocations makes one 8 by 8 piece of a level from the image below it, and then, by a tree in its shared
  memory (Lesson 58, Step 2), the 4 by 4, 2 by 2 and 1 by 1 pieces of the next three levels over the same ground. One
  dispatch makes four levels; a second, which reads the last of them, makes four more: 256 down to 2.
- **What it tests is a box in a scene.** A building's rectangle on the screen and its nearest depth come from the eight
  corners of its box, each through the camera's matrix.

@figure frame_a

The test itself is Step 3's: the finest level at which the rectangle spans at most two texels each way, every texel it
touches there, and culled when the building's nearest depth is behind the farthest depth read. Three buildings show
what that does on this picture:

@figure rectangles

The rectangles, levels and depths in the figure are worked out by `renders/model.py`, a model of the scene on the CPU
written apart from the apps: a ray through each pixel's centre for the occluders' depth, the pyramid of the farthest
depths, and Step 3's test. Its whole answer, then what the finished App A logged
(`renders/versus.sh`, everything it printed is in `renders/versus.out`):

@terminal renders/versus.out 1-32

The pyramid on the GPU gave the model's verdict for every building: 18 kept, and the same six culled. On the picture,
the buildings it kept are drawn with the depth test, so the wall hides of them what it hides; the six it culled are
drawn as red stripes with no depth test, through the wall, so every verdict can be seen. Three panels along the bottom
show levels 2, 4 and 6 of the pyramid.

**App B asks the rasteriser.** The same occluders are drawn first. Then each building is drawn twice, each draw alone
inside an occlusion query (Lesson 81): once tested against the occluders' depth, once not tested at all. Neither draw
writes anything. The first query counts the building's samples that are seen, the second all its samples, and the two
together say what share of it is seen. Two readers use the counts. The CPU reads them at the start of the next frame
(Lesson 81, Step 10) and colours each building, and its tile on a heat map, by that share. The GPU copies the first
count into a predicate in the same frame (Lesson 84, Step 10), and each building's draw, and its tile's, is inside a
condition on it: a building of which no sample is seen is skipped, and drawn as blue stripes instead, inside the same
condition inverted.

@figure frame_b

@image 86a-step-13.png,86b-step-18.png App A (left): the kept buildings, six culled ones as red stripes, and levels 2, 4 and 6 of the pyramid. App B (right): each building in the colour of the share of it that is seen, ten hidden ones as blue stripes, and the heat map, a tile a building, a hidden building's tile missing.

**The two answers are not the same.** What the finished App B logged, on the same city:

@terminal renders/versus.out 33-38

The pyramid culled 6 buildings; the queries found 10 with no sample seen. The four between, buildings 0, 1, 13 and 19,
are hidden, and the pyramid kept them: each is tested at a level whose texels take in something far, the sky above the
wall for 0 and 1 (the figure's amber rectangle is building 1), the gate beside them for 13 and 19. That is Step 2's
object F at the size of a city. The pyramid's test is conservative: it may keep what is hidden, and it never culls what
is seen. All 14 buildings the queries saw are among the 18 the pyramid kept.

With the wall 9 high, the same two apps (`--wall 9`):

@terminal renders/versus.out 39-70

@terminal renders/versus.out 71-76

Four of the five towers (4, 7, 12 and 17) are hidden now; the tallest, 20, still shows above the wall. The queries
see 10 buildings. The pyramid still keeps 17. A tower's rectangle reaches from
the ground to above where the wall used to end, so it is tested at level 7, where a texel is 256 pixels wide, and
those texels still take in the sky above the taller wall. Only building 0 changed its verdict. The model
agrees with the pyramid, building by building, and with the queries: its counts are the pixels of each building a ray
through the pixel's centre finds, and the queries' counts are those, to within one sample.

What each way costs. The pyramid is three dispatches whatever the number of buildings, and at most four reads a
building; what it gives up is the buildings it cannot prove hidden. The queries are exact for the depth they were
tested against, and cost a draw a building (here two, for the share; a renderer draws the building's bounding box, once);
the CPU has their answer a frame late, and the GPU can use it in the same frame only as a predicate, which skips the
draw's work on the GPU and not the recording of it. Neither app lets one building hide another: both test against the
ground and the wall alone, so both answers are about the same depth buffer.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). The validation layer is 1.4.357's. First each app as it is:
App A passes 12 of 12, App B 9 of 9.

How to read "stage 4" below. Nothing stops the app there: the framework's own messenger answers `VK_FALSE`, so the layer
reports a call and the call goes on to the driver. When the app ends, the framework counts the layer's reports and
returns exit code 1, and `RunApps` fails stage 4. (The tests' messenger answers `VK_TRUE`: there a reported call is
stopped.) The layer also reports one message at most ten times: a mistake made at every `Begin` of a frame shows as ten
reports.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 86 | each texel the nearest of four, not the farthest | stage 5, 3 of 12 | four kept buildings and all five of the panels: the gate is lost, and every building but the sentry box is culled |
| a02 | 86 | every building tested at the top level | stage 5, 10 of 12 | the two culled buildings: nothing is culled |
| a03 | 86 | one texel read, the rectangle's first | stage 5, 11 of 12 | the house seen through the gate: culled |
| a04 | 86 | the comparison turned round | stage 5, 6 of 12 | six: every verdict is the opposite one |
| a05 | 86 | the level where the rectangle spans one texel, not two | stage 5, 8 of 12 | the tower, the house in the gate, the hall and the palace: the search runs on to a level the image does not have |
| a06 | 86 | level 0, every texel under the rectangle: exact | stage 5, 11 of 12 | the hidden hall: culled |
| a07 | 86 | the depth of the box's farthest corner, not its nearest | passes, 12 of 12 | none |
| a08 | 86 | the second dispatch left out | stage 5, 3 of 12 | nine: levels 4 to 7 are never written, and every building is culled |
| a11 | 86 | no barrier between the two dispatches | passes, 12 of 12 | none |
| a12 | 86 | the pyramid never [[moved]] to `GENERAL` | stage 4 | a validation error at the submission |
| a13 | 86 | the depth buffer read in its attachment [[layout]] | stage 4 | a validation error and a hazard at the first dispatch |
| a14 | 86 | `levels[k]`, indexed by the loop's k | passes, 12 of 12 | none |
| a15 | 86 | no barrier from the verdicts' writes to the vertex shader | stage 4 | a hazard at the buildings' draw |
| a16 | 86 | the pyramid left in `GENERAL` for its readers | stage 4 | a validation error at the test's dispatch |
| a17 | 55 | the test dispatched as one group of 16 | stage 5, 10 of 12 | the sentry box and the palace: buildings 16 to 23 are never tested |
| a20 | 58 | no [[barrier]] after the steps of the tree | stage 5, 11 of 12 | "Level 4 keeps the top of the gate" |
| a21 | 58 | no [[barrier]] at all in the shader | stage 3 | "The tree's steps wait for each other" |
| a22 | 58 | the tree's [[barrier]] inside its `if` | stage 5, 3 of 12 | nine: every building is culled |
| a23 | 58 | a step takes two depths, not four | stage 5, 10 of 12 | "Level 2 keeps the gate's top row" and "Level 4 keeps the top of the gate" |
| a24 | 58 | a stride of 1 at every step | stage 5, 10 of 12 | the tower, and "Level 6 keeps the gate" |
| a25 | 58 | no [[barrier]] before the tree's first step | stage 5, 10 of 12 | "A house behind the wall is culled" and "The third panel shows whole texels of level 6" |
| a30 | 29 | the panels read with `texture()` | stage 5, 9 of 12 | three of the panels' |
| a31 | 29 | the sampler's range of levels 0 to 0 | stage 5, 9 of 12 | the same three |
| a32 | 29 | the pyramid made with one level | stage 4, exit code 1 | the app's own: `ImageView::Create` refuses the view of level 1 |
| a33 | 29 | every level's view a view of level 0 | stage 5, 2 of 12 | ten |
| a34 | 29 | the sampler's filter linear | stage 5, 9 of 12 | three of the panels', "The third panel shows whole texels of level 6" among them |
| a35 | 29 | the sampler's mipmap mode linear | passes, 12 of 12 | none |
| b01 | 86 | the probe drawn with no depth test | stage 5, 2 of 9 | seven: every building is seen whole |
| b02 | 86 | the probe writes depth | stage 5, 6 of 9 | the palace's tile, the faint tower's, and the tower's own colour |
| b10 | 81 | the queries begun without `PRECISE` | passes, 9 of 9 | none |
| b11 | 81 | the device without `occlusionQueryPrecise` | stage 4 | a validation error at `Begin`: ten reports, the layer's limit |
| b12 | 81 | the queries never reset | stage 4 | a validation error at `Begin`: ten reports, the layer's limit |
| b13 | 81 | the share as all over seen | stage 5, 5 of 9 | four: every seen building is pale yellow |
| b16 | 81 | the threshold 500 samples | stage 5, 8 of 9 | "A tower barely above the wall is seen, faintly" |
| b17 | 81 | the queries never read | stage 5, 4 of 9 | five: every building grey |
| b18 | 81 | the colours never written into the buffer | stage 5, 4 of 9 | the same five |
| b19 | 81 | the second query's draw tested too | stage 5, 5 of 9 | four: every seen building is pale yellow |
| b20 | 81 | both draws inside the first query | stage 5, 1 of 9 | eight: no share, and no building hidden |
| b30 | 84 | the tiles outside any condition | stage 5, 8 of 9 | "A hidden building's tile is not drawn" |
| b31 | 84 | the stripes' condition not inverted | stage 5, 6 of 9 | the three of the stripes |
| b32 | 84 | every count copied into the first predicate | stage 4 | a hazard at the second copy |
| b33 | 84 | no copy: the predicates never written | stage 5, 3 of 9 | six: every building skipped, and striped |
| b34 | 84 | the device without the extension | stage 4 | a validation error at the buffer, which is made all the same; `Load` fails |
| b35 | 84 | the extension without its feature | stage 4 | a validation error at a copy's barrier: ten reports, the layer's limit |
| b36 | 84 | the predicates without transfer destination usage | stage 4, exit code 1 | the app's own `ValidatePredicate` |
| b37 | 84 | the counts copied inside the first rendering | stage 4 | validation errors at the copies and their barriers: 40 reports |
| b38 | 84 | the buildings outside any condition | passes, 9 of 9 | none |

The lessons are those each mistake belongs to: this lesson's (86), and the older ones the apps use; run a17 is Lesson
55's rounding of the groups.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught, by a check of the picture, at stage 3, or at stage 4. Six mistakes pass, each said again where the code is
written:

- **The farthest corner's depth** (a07): no building of this scene stands across the wall, so the nearest and the
  farthest corner give the same verdict for all 24.
- **No barrier between the two dispatches** (a11): the picture is right, and the layer, synchronization validation on,
  says nothing. As in Lesson 84, Step 4, its silence is no proof, and the barrier stays.
- **`levels[k]`** (a14): a rule of the SPIR-V the layer does not check here (Step 10).
- **The mipmap mode linear** (a35): every level asked for is a whole number, and a whole level is one level.
- **No `PRECISE`** (b10): the course's GPU counts exactly either way (Lesson 81, Step 2); the specification promises
  the count only with it.
- **The buildings outside any condition** (b38): a hidden building is hidden whether its draw is skipped or not. The
  condition saves the GPU's work, not a pixel; the tiles and the stripes are what make it visible.

Three results of App A's shared memory are this GPU's, not rules. Each was run twice, and came out the same both
times (the second runs are at the end of `renders/appvariants.out`). Without the barriers after the tree's steps (a20),
one check fails, alone. With the barrier inside the `if` (a22), which is undefined behaviour, every building is culled,
where Lesson 58, Step 3 measured the same mistake in its tree passing every check. Without the first barrier (a25),
two checks fail: "A house behind the wall is culled" and "The third panel shows whole texels of level 6".
Both runs of 15 November failed the house alone (`renders/appvariants.15nov.out`); those of 23 November, in
`renders/appvariants.out`, fail the two. What changed between the two days is not known. What a read without its barrier finds depends on the order in which a GPU runs a group's
invocations: Step 4 measured how such reads change from run to run in a plain program. A pass would prove nothing, and neither does the
way each fails here: reading the shader does.

The exact test, level 0 with every texel under the rectangle (a06), culls the hidden hall and three more: its ten
culled buildings are App B's ten hidden ones. That is what the pyramid's four reads give up.

# Part 2 · Where the code goes

## Step 7 · Two apps, nine files and seven {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/86a/Source/` (new) | `main.cpp`, `Rampart.hpp`, `Rampart.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/pyramid.comp`, `Shaders/panel.vert`, `Shaders/panel.frag`, `Shaders/cull.comp` | 8 to 13 |
| `Apps/86b/Source/` (new) | `main.cpp`, `Lookout.hpp`, `Lookout.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/tile.vert`, `Shaders/tile.frag` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, the scene with every number, the options, the
checks, and one block of code to copy, the table of the 24 buildings, which the checks depend on) and `expected.spec`
(the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, `Cleanup` runs once after the last, and `main.cpp` is the one line that runs it. The scene's meshes and
matrices come from the framework's Common module (`Common/Shapes.hpp`, `Common/Maths.hpp`), which is shipped with it
and has no lesson. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 58](lesson:58) (a reduction by a tree in shared memory, a `barrier()` after every step: here the
  tree keeps the farthest of four depths, and each of its steps is a level of the pyramid) and
  [Lesson 29](lesson:29) (a chain of levels, each half the one before; a level read by its number with `textureLod`,
  through a sampler that does not clamp the level away).
- App B uses [Lesson 81](lesson:81) (occlusion queries: a pool, each query begun and ended round one draw, with
  `PRECISE`; read a frame later, with each query's availability; `IsVisible`) and [Lesson 84](lesson:84) (conditional
  rendering: a predicate copied on the GPU from a query's count, and draws inside a condition on it, as it is and
  inverted).

`RunApps 86` runs both apps, App A and then App B, each through the five stages; `RunApps 86a` runs only App A. Run
`RunApps.bat 86a` (Linux: `./RunApps.sh 86a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a dusk sky {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Rampart.hpp` and `Rampart.cpp`. The class
`Apps::Rampart` makes a device that can draw; each frame, it clears the whole target to the sky's colour and leaves it
in the layout the framework expects. Its input is the command line, which the framework reads; its result, a captured
frame of one colour. A device that cannot be made comes back from `Setup` as an error, which the framework logs before
it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to `FRG::Framework::Run`,
   which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame, then `Cleanup`
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can draw.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs
   the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step
   16) that asks for a queue family that can draw. Step 10 will ask it for more.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **The sky, then the layout the framework reads.** `vkCmdClearColorImage` fills the target with the dusk sky,
   `1B2440`, stored as it is: the target is a UNORM image, so the three bytes arrive unchanged. Then the target goes to
   its `FinalLayout()`, the layout the framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Rampart.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Rampart`.
2. `Rampart.hpp`: the class `Rampart`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Rampart.cpp`: a constant `kSky`, `0x1B2440u`, in an unnamed namespace; the constructor passes the name `"Rampart"`
   and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`; return
   `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to the sky's colour, `Common::Colour::FromHex` of `kSky`, over its one level
   and one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Rampart`, derived from `FRG::Framework::App`, in `Source/Rampart.hpp` and `Source/Rampart.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`. Checked only by reading it: Step 9 replaces the clear.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56, Step 5 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 fails.
one `Submit` a frame | "Once per frame: a second Submit is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by ExecuteIteration's caller" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/pyramid.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 76's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape. A
`VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one layer, is "the whole target";
`Colour::AsClearColor()` gives the `VkClearColorValue`. The trap: `DeviceFeatureSet` cannot be copied, so make it, call
its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Rampart>(argc, argv)

kSky = 0x1B2440
Rampart(): App("Rampart", "A city behind a wall, culled against ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         Colour::FromHex(kSky), the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The city, and the wall in front of it {think}

@job
`Rampart.hpp` and `Rampart.cpp` again, and two shaders, `Shaders/scene.vert` and `Shaders/scene.frag`: four more steps
of `Setup`, `"city"`, `"depth"`, `"city set"` and `"scene pipelines"`, and a frame that draws. The app makes the 37
boxes of the README's scene, 13 occluders and 24 buildings, as data for the vertex shader; one cube to draw them all
with; a depth buffer; and a pipeline. Each frame draws every box, with the depth test. Inputs: the README's table and
`--wall`; result: the wall, and what it leaves seen of the city. A target that is not 512 by 512, or a `--wall`
outside 3.5 to 12, is `InvalidArgument`; a buffer, an image, a set or a pipeline that cannot be made comes back as it
was.

@idea
1. **One cube, 37 boxes.** `Common::MakeCube` (`Common/Shapes.hpp`, shipped) returns a mesh: 24 vertices, each a
   position, a normal and a texture coordinate, and 36 indices. A box is that cube scaled by three half sizes and
   [[moved]] to a centre, so the scene is a table of boxes, 48 bytes each: a centre, the half sizes, a colour. The
   table goes into a storage buffer, and `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer holding
   given data in one call, or returns an error.
2. **The [[instance]] says which box.** One draw of 37 [[instances]]: for [[instance]] i the vertex shader's `gl_InstanceIndex`
   ([Lesson 08](lesson:8#step-2), Step 2) is i, and it reads box i from the buffer. Step 10 draws the occluders and
   the buildings apart, so the draw takes a count and a first [[instance]] from the start.
3. **The camera, as one matrix.** `Common::Perspective` times `Common::LookAt` (`Common/Maths.hpp`): 50 degrees, which `Perspective` takes in radians, near 4,
   far 48, the eye 14 in front of the wall and 2.2 above the ground, looking straight at it. Depth comes out 0 at the
   near plane and 1 at the far one, and `Perspective` turns y over, so up in the world is up on the target.
4. **A depth buffer of the app's own.** The framework's target is a colour image. `ImageBuilder`
   ([Lesson 26](lesson:26#step-19), Step 19) makes a `D32_SFLOAT` image of the target's size, with its view; the
   pipeline tests `LESS` and writes ([Lesson 21](lesson:21#step-19), Step 19), so the wall hides what is behind it
   without the app deciding anything. That is the picture Steps 10 to 13 must not change, except by stripes.
5. **The set, and the pipeline.** One storage buffer at binding 0 for the vertex stage
   ([Lesson 30](lesson:30#step-14), Steps 14 and 18; written with `DescriptorWriter`,
   [Lesson 31](lesson:31#step-13), Step 13). `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to
   24): the two shaders, the cube's positions and normals, the target's format and the depth buffer's, and a push
   constant range for the matrix and one more number, the mode, which is 0 until Step 13 gives it a meaning.
6. **A face's colour.** The fragment shader multiplies the box's colour by the light on its face, from the face's
   normal; on a building's walls it draws a grid of windows from the position in the world, some lit. The wall and
   the ground have no windows: the alpha of a box's colour says which it is.
7. **The frame: one rendering.** The target and the depth buffer go to their attachment layouts; `vkCmdBeginRendering`
   clears both, the sky and depth 1; one draw; the target goes to `FinalLayout()`.

@plan
1. `Rampart.hpp`: the structs `Box` (three `glm::vec4`: `centre`, `halfSize`, `colour`) and `Draw` (`viewProjection`, a
   `glm::mat4`, and `mode`, a `uint32_t`), public; the four functions `MakeCity`, `MakeDepth`, `MakeCitySet` and
   `MakeScenePipelines`; the option's member `wall_`, `5.f`; the matrix, the index count, the three buffers, the depth
   image, the allocator, the set's [[layout]], the set and the pipeline, as members.
2. `Rampart.cpp`: the constants of the README (`kSide`, `512u`; `kDepthFormat`; `kOccluders`, `13u`; `kBuildings`,
   `24u`; the gate; the eye and where it looks) and the README's table `kCity`, copied; the constructor adds the option
   `"wall"` with `AddOption`; `Setup` gains the four steps.
3. `MakeCity`: return `InvalidArgument` unless the target is `kSide` each way, and unless `wall_` is from `3.5f` to
   `12.f`. Fill a vector of `Box`: the ground, the wall's two sides, the lintel and the nine merlons from the README's
   table of occluders, alpha `0.f`; then each building of `kCity` standing on the ground, alpha `1.f`.
4. Make three buffers with `HostBuffer`: the boxes (`VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`), and the vertices and the
   indices of `MakeCube()` of `2.f` (vertex and index buffer usage). Keep the index count. Work out the matrix.
5. `MakeDepth`: `ImageBuilder`, `kSide` each way, `kDepthFormat`, usage `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`.
6. `MakeCitySet`: a `DescriptorAllocatorBuilder` with room for three sets (this one, and Step 10's two), and in each set
   room for two `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, one `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and four
   `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, each named with `SetDescriptorsPerSet()`. The reason: this set comes to hold two
   storage buffers (Step 12) and a sampled image (Step 11), and each of Step 10's sets a sampled image and four storage
   images, where the builder allows one storage image a set unless it is told. Then a layout of one
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` at binding 0 for the vertex stage; allocate the set; write the boxes' buffer.
7. `MakeScenePipelines`: `GraphicsPipelineBuilder` with both shaders by `ShaderPath()`; one vertex binding of the size
   of `Common::Vertex3D`, with attribute 0 its position and attribute 1 its normal; no culling; `TargetFormat()` and
   `kDepthFormat`; the depth test `VK_COMPARE_OP_LESS`, the depth written; the set's [[layout]]; a push constant range for
   the vertex and fragment stages, the size of `Draw`.
8. `Shaders/scene.vert`: the two inputs; the struct `Box` and the buffer `Boxes` at set 0, binding 0; the push block
   `Draw`; out, the position in the world, the face's normal and the box's colour, the last two `flat`. The box is the
   one of `gl_InstanceIndex`; the position in the world is its centre plus the vertex times its half sizes.
9. `Shaders/scene.frag`: the colour times the light, as the README gives it; on a building's walls, the windows.
10. `ExecuteIteration`, in place of the clear: both images to their attachment layouts; a small function that begins a
    rendering on both with a load operation given, and sets the viewport and scissor; another that binds a pipeline,
    the set, pushes a `Draw`, binds the two buffers and draws a count of boxes from a first one. Then: begin with
    `VK_ATTACHMENT_LOAD_OP_CLEAR`, draw all 37 with mode `0u`, `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
the boxes as the README gives them: 13 occluders, then building b at box 13 + b; `Box` 48 bytes, three `vec4` | the shaders read the buffer with the same struct, and every check is worked out for this scene. `std430` lays three `vec4` 16 bytes apart, where three `glm::vec4` lie in C++.
the depth buffer cleared to 1, tested `LESS` and written | 0 is near and 1 far (`Common/Maths.hpp`). Steps 10 and 12 read this depth: turned round here, everything after is.
`Draw`: the matrix at byte 0, the mode at byte 64, the range for both stages | the vertex shader reads the matrix, and from Step 13 the fragment shader the mode: "a push constant range in [[layout]] must match the shader stage" (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`, in the words of Vulkan-Docs 1.4.357), and `vkCmdPushConstants` must name every stage of the range it writes (`VUID-vkCmdPushConstants-offset-01796`).
attributes 0 and 1 only | the vertex shader has two inputs, the position and the normal. The cube's vertices have a third part, a texture coordinate, which this shader does not read: it is left out of the pipeline's attributes. Checked only by reading it.
the target and the depth buffer in their attachment layouts while they are drawn into; the target left in `FinalLayout()` | the rendering names `COLOR_ATTACHMENT_OPTIMAL` and `DEPTH_ATTACHMENT_OPTIMAL`, and the layer checks at the submission that each image is in the layout its use names. Checked only by reading it at this step: Step 6 measures a layout that does not match for the pyramid (runs a12 and a16).

@checks Still stage 3: the shader the spec names is Step 10's.

@hint
`Common::Vertex3D` is in `Common/Vertices.hpp`; `offsetof` of its `position` and `normal` are the attributes' offsets.
`Buffer::BindAsVertexBuffer` and `BindAsIndexBuffer` ([Lesson 21](lesson:21#step-26), Step 26) bind the cube;
`vkCmdDrawIndexed` takes the index count, the [[instance]] count, and, last, the first [[instance]]. `Frame::SetViewportAndScissor`
sets both for the whole target. In GLSL, `half` is a reserved word: the box's half sizes are `halfSize`.

@pseudo
MakeCity:
    target not 512 x 512, or wall outside 3.5 .. 12: InvalidArgument
    boxes = ground, wall left, wall right, lintel, 9 merlons   (alpha 0)
    for b in kCity: box(centre (x, h / 2, z), half (hx, h / 2, hz),
                        colour, alpha 1)
    boxes_    = HostBuffer(boxes, STORAGE_BUFFER)
    cube = Common::MakeCube(2)
    vertices_ = HostBuffer(cube.vertices, VERTEX_BUFFER)
    indices_  = HostBuffer(cube.indices, INDEX_BUFFER)
    viewProjection_ = Perspective(50 degrees in radians, 1, 4, 48)
                      * LookAt((0, 2.2, 14), (0, 2.2, 0))

scene.vert:
    box = boxes[gl_InstanceIndex]
    world = box.centre.xyz + position * box.halfSize.xyz
    gl_Position = draw.viewProjection * vec4(world, 1)

scene.frag:
    c = colour.rgb * (0.55 + 0.45 * max(dot(faceNormal, sun), 0))
    a building's wall: cell = (along / 0.8, world.y)
        in the middle of the cell: lit ? window colour : c * 0.45

ExecuteIteration:
    target -> COLOR_ATTACHMENT; depth -> DEPTH_ATTACHMENT
    beginRendering(CLEAR)          (the sky, and depth 1)
    drawBoxes(scene_, mode 0, 37 boxes from box 0)
    vkCmdEndRendering; target -> FinalLayout()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app. Run the app yourself to see this step: `Apps/86a/Build/app` (on Windows `Apps\86a\Build\app.exe`), built by stage 2, writes its capture into `Apps/86a/Output`.

## Step 10 · The pyramid {think}

@job
`Shaders/pyramid.comp`, new, and `Rampart.hpp` and `Rampart.cpp` again: one more step of `Setup`, `"pyramid"`, and a
frame in four parts. The app makes the pyramid's image, 256 by 256 with eight levels, a view of each level, a sampler,
and the compute pipeline with its two sets. Each frame draws the occluders alone first, then runs the shader twice: it
reads the depth buffer and writes levels 0 to 3, then reads level 3 and writes levels 4 to 7. Then the buildings are
drawn as before. Inputs: the depth the occluders left; result: the eight levels, each texel the farthest depth of the
four under it. A GPU whose limits the dispatch or the shared array passes is `NotSupported`.

@idea
1. **Occluders first.** This app's pyramid holds the depth of the ground and the wall alone. That is the lesson's
   choice, made in Step 5: both apps test against that one depth buffer, so their answers can be compared, and every
   check is worked out for it. With the buildings in it too, one building could hide another, and the verdicts would
   be other ones. So the frame's one rendering becomes two, the occluders in the first, and the pyramid is built
   between them.
2. **An image with eight levels.** `ImageBuilder` with `SetMipLevels` ([Lesson 26](lesson:26#step-16), Steps 16 and 19):
   `R32_SFLOAT`, a float a texel, usage storage and sampled. Level 0 is 256 by 256, half the depth buffer, and the
   last, level 7, is 2 by 2: a test reads up to 2 by 2 texels, so a level of one texel could tell it nothing the four
   do not. `MipLevelCount` ([Lesson 26](lesson:26#step-12), Step 12) would say 9 for 256; this chain stops one short.
3. **A view of each level, to write it.** A storage image in a shader is one level. `ImageView::Create`
   ([Lesson 48](lesson:48#step-12), Step 12) makes a view of a range of an image that someone else owns: here level k
   alone, eight times. The image's own view, made with it, holds all eight: Steps 11 and 12 read through that one.
4. **Farthest of four, read by number.** One invocation a texel of the first level a dispatch writes. Its four texels
   of the source are read with `texelFetch` ([Lesson 27](lesson:27#step-6), Step 6): whole texels, no filter, so
   nothing is blended. 0 is near and 1 far, so the farthest is the largest: `max` (Step 2).
5. **A tree, whose every step is a level.** The group's 64 depths go into a `shared` array, and a `barrier()` holds
   every invocation until all are written. Then Lesson 58's tree ([Lesson 58](lesson:58#step-2), Step 2), in two
   dimensions and from the neighbours outward: at step 1 the invocations whose cell is even each way keep the farthest
   of their own depth and the three one cell away, right, below, and both. Those 16 values are a 4 by 4 piece of the
   next level. At step 2 the multiples of 4 do the same two cells away, at step 3 the multiple of 8, four away. In
   Lesson 58 only the last value mattered, so the strides could run from large to small; here each step's values are
   written out as a level, so each step must leave the farthest of a square, 2, 4, then 8 texels wide.
6. **A [[barrier]] after every step, outside the `if`.** Each step reads what the step before wrote, by other invocations
   ([Lesson 58](lesson:58#step-3), Step 3), and every invocation of the group must reach the same `barrier()`, the
   ones that keep nothing in this step too ([Lesson 57](lesson:57#step-3), Step 3).
7. **Four levels out, an array of four images, each named by a constant.** The set gives the shader four storage
   images, `levels`, one a level. The tree's step k would like to write `levels[k]`, and may not: an array of storage
   images may be indexed by a number worked out as the shader runs only if the device has the feature
   `shaderStorageImageArrayDynamicIndexing` switched on and the compiled shader declares the capability that goes with
   it, which the GLSL compiler does not do for this shader. So a small function writes level 1, 2 or 3 through an
   index written out as a constant in each of its three branches.
8. **The same shader twice.** The first dispatch reads the depth buffer, 512 wide, and writes levels 0 to 3: 32 by 32
   groups. The second reads level 3, 32 wide, and writes levels 4 to 7: 2 by 2 groups. Only the set differs: what
   `source` is, and which four views `levels` are. `ValidateDispatch` and `SharedMemoryFits`
   ([Lesson 55](lesson:55#step-11), Step 11) check the larger dispatch and the tree's 256 bytes against
   `QueryComputeLimits` (Step 10 there) before anything is recorded.
9. **Layouts, and one barrier between.** The depth buffer goes from its attachment layout to
   `SHADER_READ_ONLY_OPTIMAL`, and back before the second rendering. The pyramid goes from `UNDEFINED` to `GENERAL`, which
   lets an image be written as a storage image and sampled at once: the second dispatch samples level 3
   and writes levels 4 to 7 of the same image. Between the dispatches, `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25): the first one's writes before the second one's reads. At the end the
   pyramid goes to `SHADER_READ_ONLY_OPTIMAL`, for the readers to come.

@figure tree

@plan
1. `Rampart.hpp`: the function `MakePyramid`; the members `pyramid_`, the vector `levelViews_`, `sampler_`,
   `pyramidLayout_`, the two sets `fromDepth_` and `fromLevel3_`, and `pyramidPass_`.
2. `Rampart.cpp`: the constants `kLevels`, `8u`, and `kPyramidGroup`, `8u`. The device's features gain
   `ComputeOperations()`. The depth buffer's usage gains `VK_IMAGE_USAGE_SAMPLED_BIT`. `Setup` gains `"pyramid"`.
3. `MakePyramid`: an `ImageBuilder`, half of `kSide` each way, `VK_FORMAT_R32_SFLOAT`, `SetMipLevels()` of `kLevels`,
   usage storage and sampled; build it. For each level, an `ImageViewDesc` whose range is that one level, and
   `ImageView::Create()` with the builder's description; keep the eight views.
4. A sampler with `SamplerBuilder`: `Filter::Nearest`, `MipmapMode::Nearest`, `AddressMode::ClampToEdge`.
5. A set layout for the compute stage: a combined image sampler at binding 0, and at binding 1 four storage images.
   Allocate two sets. Write the first: the depth buffer's view with the sampler, in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, and the views of levels 0 to 3, in `VK_IMAGE_LAYOUT_GENERAL`, with
   `WriteImages()`. Write the second: the view of level 3, in `VK_IMAGE_LAYOUT_GENERAL`, and the views of levels 4 to 7.
6. Ask `QueryComputeLimits()`; return `NotSupported` with the first problem of `ValidateDispatch()` for 32 by 32
   groups of 8 by 8, and unless `SharedMemoryFits()` 64 floats. Build the pipeline with `ComputePipelineBuilder`, the
   shader and the layout.
7. `Shaders/pyramid.comp`: local size 8 by 8; `source`, a `sampler2D`, at binding 0; `levels`, four `writeonly`
   `image2D` with the format `r32f`, at binding 1; a `shared` array of 64 floats. A function `StoreLevel` of a level,
   a texel and a depth: `imageStore()` into image 1 of `levels` when the level is 1, into image 2 when it is 2, into
   image 3 otherwise, each index a constant.
8. `main`: the texel is the global invocation's x and y, the cell the local one's, the slot the cell's row times 8 plus
   its column. The farthest of the four texels of `source` at twice the texel, and one more across, down, and both:
   into the slot, and into the first image of `levels` at the texel. A `barrier()`.
9. For k from 1 to 3, with a stride of 1, 2, then 4: if the cell is a multiple of twice the stride each way, the
   farthest of the slot and of the slots a stride on, 8 strides on, and both; into the slot, and, with `StoreLevel()`,
   into level k at the texel shifted right by k. After the `if`, a `barrier()`.
10. `ExecuteIteration`: the first rendering draws the `kOccluders` boxes from box 0. Then the depth buffer to
    `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; the pyramid from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the first set, dispatch 32 by 32 groups; `RecordMemoryBarrier()`
    from the compute stage's storage writes to the compute stage's sampled reads; bind the second set, dispatch 2 by 2;
    the pyramid to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
11. The depth buffer back to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`; a second rendering, begun with
    `VK_ATTACHMENT_LOAD_OP_LOAD`, draws the `kBuildings` boxes from box `kOccluders`.

@rules
== The shader
each texel the farthest of four: `max`, in the first read and in every step of the tree | 0 is near and 1 far. Step 2: the nearest of four loses a hole at level 1. Measured in the app: the gate is lost, every building but the sentry box is culled, and nine checks fail (run a01).
a step keeps the farthest of four slots: its own, and those a stride to the right, below, and both | a texel of the level above stands for 2 by 2 of the level below. Measured, its own and the one to the right only: a row of every two is left out, and "Level 2 keeps the gate's top row" and "Level 4 keeps the top of the gate" fail (run a23).
the stride 1, 2, then 4 | step k's keepers are 2 to the power k apart, and the values they combine half that apart. Measured, a stride of 1 at every step: the tower right of the gate is culled, and its check and "Level 6 keeps the gate" fail (run a24).
a `barrier()` after the first writes, and after every step of the tree, outside the `if` | each step reads slots other invocations wrote in the step before ([Lesson 58](lesson:58#step-3), Step 3). Stage 3's check, "The tree's steps wait for each other", looks for `OpControlBarrier`: with no barrier at all, stage 3 stops (run a21). Measured, the barriers after the steps left out and the first one kept: "Level 4 keeps the top of the gate" fails, alone (run a20). Measured, the first one left out and the others kept: "A house behind the wall is culled" and "The third panel shows whole texels of level 6" fail (run a25). Inside the `if`, where only the keepers reach it, it is undefined behaviour ([Lesson 57](lesson:57#step-3), Step 3): here every building is culled and nine checks fail (run a22), where Lesson 58, Step 3 measured the same mistake in its tree passing every check. Undefined behaviour is not one behaviour.
each image of `levels` named by a constant index | "If the StorageImageArrayDynamicIndexing capability is not declared, and an instruction accesses memory through a storage image, the storage image through which that memory is accessed must be determined by constant integral expressions" (`VUID-StandaloneSpirv-StorageImageArrayDynamicIndexing-10130`, a rule of 1.4.357's registry). Written as `levels[k]` with the loop's k, the shader still compiles to SPIR-V that declares only the capability Shader (`renders/capability.out`), and so breaks this rule. Measured, written that way: all 12 checks pass, and the layer says nothing (run a14). Checked only by reading it.
== The image and its sets
8 levels, `R32_SFLOAT`, usage storage and sampled; a view a level | the dispatches write levels through `levels`, and read level 3 and, from Step 11, every level through a sampler. Measured, the image left at one level: the app stops in `Setup`: `ImageView::Create` refuses the view of level 1, "the view starts at mip level 1; the image has 1" (`VUID-VkImageViewCreateInfo-subresourceRange-01478`), and stage 4 reports exit code 1 (run a32). Measured, every view a view of level 0: ten checks fail, and every building is culled (run a33).
the sampler: nearest filter, nearest mipmap mode, clamp to edge | `texelFetch` reads whole texels whatever the sampler says; the sampler's filter matters from Step 11, where the reason is given.
== The frame
the occluders alone in the first rendering | both apps test against the depth of the ground and the wall alone (Step 5), and every check is worked out for that depth. Not measured with the buildings drawn there too.
the depth buffer in `SHADER_READ_ONLY_OPTIMAL` while the shader reads it, and back in `DEPTH_ATTACHMENT_OPTIMAL` for the second rendering | the set names the layout the image is read in, and the image must be in it. Measured, both [[moves]] left out: stage 4 fails: the layer reports the first dispatch, "Cannot use VkImage ...[depth] ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDispatch-imageLayout-00344`, a rule of 1.4.357's registry), and a hazard, the shader reading what the rendering wrote; the app runs on to its end (run a13).
the pyramid in `GENERAL` for both dispatches | a storage image is written in `GENERAL`, and the second dispatch samples level 3 of the image it writes. Measured, the move from `UNDEFINED` left out: stage 4 fails: the layer reports the submission, "expects VkImage ...[pyramid] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED", once a level (run a12).
a barrier between the two dispatches | the second reads what the first wrote. Measured without it: all 12 checks pass, and the layer says nothing. Checked only by reading it (run a11).
both dispatches | measured, the second left out: levels 4 to 7 are never written, every building is culled, and nine checks fail (run a08).

@checks

@hint
`gl_GlobalInvocationID.xy` is the texel, `gl_LocalInvocationID.xy` the cell. A cell is a multiple of twice the stride
when its low bits are 0: `cell.x & (2 * stride - 1)`. A stride on is `slot + stride`; a stride down is `slot + 8 *
stride`, because a row of the group is 8 slots. `imageStore` takes an `ivec2` and a `vec4`. `Pipelines::ValidateDispatch` and
the limits are in `Pipelines/Compute.hpp`, `Sync::RecordMemoryBarrier` in `Sync/Sync.hpp`. The trap in the sets:
`WriteImages` takes four `VkDescriptorImageInfo`, each with a null sampler, a level's view, and `GENERAL`.

@pseudo
pyramid.comp:   local size 8 x 8
  sampler2D source; writeonly image2D levels[4] (r32f)
  shared float tree[64]
  main:
    texel = global id .xy; cell = local id .xy; slot = cell.y * 8 + cell.x
    under = 2 * texel
    farthest = max of texelFetch(source, under + (0,0) (1,0) (0,1) (1,1))
    tree[slot] = farthest; imageStore(levels[0], texel, farthest)
    barrier()
    for k = 1 to 3:
        stride = 1 << (k - 1)
        if cell.x and cell.y are multiples of 2 * stride:
            farthest = max of tree[slot], tree[slot + stride],
                       tree[slot + 8 * stride], tree[slot + 9 * stride]
            tree[slot] = farthest
            StoreLevel(k, texel >> k, farthest)
        barrier()                      (outside the if: all 64 reach it)

  StoreLevel(k, at, depth):
    k == 1: imageStore(levels[1], at, depth)
    k == 2: imageStore(levels[2], at, depth)
    else:   imageStore(levels[3], at, depth)

ExecuteIteration:
    beginRendering(CLEAR); drawBoxes(scene_, 0, 13 from 0); end
    depth: DEPTH_ATTACHMENT -> SHADER_READ_ONLY
    pyramid: UNDEFINED -> GENERAL
    bind pyramidPass_, fromDepth_;   vkCmdDispatch(32, 32, 1)
    RecordMemoryBarrier(compute storage write -> compute sampled read)
    bind fromLevel3_;                vkCmdDispatch(2, 2, 1)
    pyramid: GENERAL -> SHADER_READ_ONLY
    depth: SHADER_READ_ONLY -> DEPTH_ATTACHMENT
    beginRendering(LOAD); drawBoxes(scene_, 0, 24 from 13); end

@mine

@seen Every stage runs now, and the picture is Step 9's: the pyramid is built, and nothing reads it yet. The five checks that pass are the buildings that must be seen or kept; the two of the stripes and the five of the panels wait for Steps 11 to 13. Those five pass because every building is drawn, not because the pyramid is right: nothing tests the pyramid until Step 13 culls with it.

## Step 11 · The panels: three levels on the picture {quick}

@job
`Shaders/panel.vert` and `Shaders/panel.frag`, new, and `Rampart.hpp` and `Rampart.cpp` again: a step of `Setup`,
`"panel"`, an option, and one more draw. Three squares along the bottom of the picture show three levels of the
pyramid, each texel's depth as a brightness: level `--first_level` (2), then two and four above it. Inputs: the pyramid
the frame built; result: the picture with the panels over it. `--first_level` above 3 is `InvalidArgument`.

@idea
1. **Seeing the pyramid.** Until something reads it, a wrong pyramid looks like a right one. The panels read it the way
   Step 12's test will depend on: a given level, whole texels.
2. **A level by its number.** `textureLod` ([Lesson 29](lesson:29#step-7), Step 7) takes the level from the shader, not
   from how fast the coordinate changes: panel p reads at level first + 2p, and a panel 128 pixels wide then shows
   level 6's four texels across as four squares of 32 pixels.
3. **The sampler still has a say.** With `textureLod`, "the sampler's bias and `minLod`/`maxLod` still apply"
   (Lesson 29, Step 7), and so does its filter. `SamplerBuilder`'s range of levels is the whole chain unless it is
   set; a range of 0 to 0 would show level 0 in every panel. And the filter must be nearest, with the mipmap mode
   nearest: a linear filter blends a texel with its neighbour, and a depth blended from two is a depth nothing is at
   (Step 1).
4. **One triangle, three squares.** As Lesson 76's map: one triangle over the whole target, no vertex buffer; the
   fragment shader finds which panel its pixel is in from `gl_FragCoord`, and discards the pixels in none.
5. **The pyramid in the city's set.** The panel's pipeline uses the city's set: its [[layout]] gains a combined image
   sampler at binding 2, the pyramid's own view, which holds every level, in `SHADER_READ_ONLY_OPTIMAL`, the layout
   Step 10 left the pyramid in.

@plan
1. `Rampart.hpp`: the struct `Panel`, one `float`, `firstLevel`; the function `MakePanel`; the members `firstLevel_`,
   `2u`, and `panel_`.
2. `Rampart.cpp`: the constructor adds the option `"first_level"`; the city set's [[layout]] gains binding 2, a
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` for the fragment stage; `Setup` gains `"panel"`.
3. `MakePanel`: return `InvalidArgument` if `firstLevel_` is above `3u`. Write the pyramid's own view and the sampler
   at the city set's binding 2, in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. Build a pipeline: the two panel shaders,
   no culling, the target's format and the depth buffer's, no depth test and no depth write, the city set's [[layout]], a
   push constant range for the fragment stage of the size of `Panel`.
4. `Shaders/panel.vert`: three corners that cover the target, x and y of -1 and -1, of -1 and 3, and of 3 and -1, by
   `gl_VertexIndex`.
5. `Shaders/panel.frag`: `pyramid`, a `sampler2D` at set 0, binding 2; the push block. For each of three panels, 128
   pixels square at x 32, 192 and 352, y 372: a pixel within 2 of the square and outside it is the frame's colour;
   inside, `textureLod()` of the pyramid at the pixel's place in the square over 128, at the level `firstLevel` plus
   twice the panel's number; the colour is the README's mix of two colours by the depth to the fourth power. A pixel in
   no panel: `discard`.
6. `ExecuteIteration`, in the second rendering, after the buildings: bind the panel's pipeline and the city's set,
   push the first level, `vkCmdDraw()` of 3 vertices.

@rules
the pyramid read with `textureLod` at the panel's level | the checks read level 4 in the second panel and level 6 in the third. Measured, read with `texture()`, where the GPU chooses the level from the coordinate's change: three checks of the panels fail, "The second panel shows level 4" among them (run a30).
the sampler's range of levels left as it is made, the whole chain | measured, set to 0 to 0: every read is clamped to level 0 (Lesson 29, Step 6), and the same three checks fail (run a31).
the filter nearest | measured, linear: three checks of the panels fail, "The third panel shows whole texels of level 6" among them (run a34). The mipmap mode: measured, linear, with whole levels asked for: all 12 checks pass: every level asked for is a whole one. Checked only by reading it (run a35).
the pyramid in `SHADER_READ_ONLY_OPTIMAL` when it is read | the set names that layout. Measured, left in `GENERAL`: stage 4 fails: the layer reports the test's dispatch, "Cannot use VkImage ...[pyramid] ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdDispatch-imageLayout-00344`, a rule of 1.4.357's registry) (run a16).
the panels' places, sizes and colours as the README gives them | the checks read pixels of the panels: (93, 427), (250, 423), (244, 440), (382, 452) and (400, 452).

@checks

@hint
`gl_FragCoord.xy` is the pixel's centre: x and y each end in .5. Work in pixels relative to the panel's corner:
`inPanel = gl_FragCoord.xy - corner`, and `inPanel / 128.0` is the coordinate from 0 to 1. `Rampart::Panel` holds a
float because `textureLod` takes one. The pipeline needs the depth buffer's format though it tests nothing: it draws
inside a rendering that has a depth attachment.

@pseudo
panel.vert: gl_Position = (corners[gl_VertexIndex], 0, 1)

panel.frag:
    for p = 0 to 2:
        inPanel = gl_FragCoord.xy - (32 + 160 p, 372)
        if inPanel is within (-2, -2) .. (130, 130):
            if outside (0, 0) .. (128, 128): colour = frame; return
            depth = textureLod(pyramid, inPanel / 128,
                               firstLevel + 2 p).r
            colour = mix(near colour, far colour, depth^4); return
    discard

MakePanel:
    firstLevel_ > 3: InvalidArgument
    write binding 2: pyramid_->View(), sampler, SHADER_READ_ONLY
    panel_ = pipeline(panel.vert, panel.frag, no depth test,
                      cityLayout_, push range FRAGMENT, sizeof(Panel))

ExecuteIteration, in the second rendering:
    panel_->Bind; bind citySet_; push Panel{firstLevel_}
    vkCmdDraw(cb, 3, 1, 0, 0)

@mine

@seen The three panels: level 2, where the wall, its merlons and the gate can still be told; level 4, 16 texels across; and level 6, four across. Bright is far. The gate stays bright at every level, because each texel keeps the farthest depth under it. The two checks of the stripes wait for Step 13.

## Step 12 · The test {think}

@job
`Shaders/cull.comp`, new, and `Rampart.hpp` and `Rampart.cpp` again: a step of `Setup`, `"test"`, a dispatch in the
frame, and `Cleanup`. The shader runs one invocation a building: from the box's eight corners, its rectangle on the
picture and its nearest depth; from the rectangle, a level of the pyramid and up to four texels of it; the verdict,
1 for kept and 0 for culled, into a buffer of 24. `Cleanup` reads the buffer and logs what was kept. Inputs: the boxes,
the camera's matrix and the pyramid; result: 24 verdicts, and one line in the log. Nothing is drawn differently yet.

@idea
1. **A box becomes a rectangle and a depth.** Each corner of the box, through the camera's matrix and divided by its
   w, is a place on the picture and a depth. The rectangle is the least and the greatest x and y of the eight; the
   building's nearest depth is the least of the eight depths. Nearest, because the question is whether *any* of it can
   be in front of what is there.
2. **In texels of level 0.** A texel of level 0 is two pixels wide: the rectangle's first and last texels are its
   pixels over 2, rounded down, and kept from 0 to 255, since a box may reach past the picture's edge.
3. **The level.** A texel of level l is the texel of level 0 shifted right by l. The level is the finest at which the
   last texel, shifted, is at most one more than the first, across and down: the rectangle then touches at most 2 by 2
   texels (Step 3). At level 7 the pyramid is 2 by 2, so the search always ends.
4. **Every texel it touches.** The farthest of those texels is the farthest depth anywhere under them. `texelFetch`
   ([Lesson 27](lesson:27#step-6), Step 6) reads a texel of a level by its number, through the pyramid's own view.
   Reading only the first would miss what the others take in: Step 3's object C.
5. **The verdict.** Culled when the building's nearest depth is greater than the farthest read: behind everything
   there. Kept otherwise. It may keep a building that is hidden, and never culls one that is seen (Step 5).
6. **One invocation a building.** 24 buildings in groups of 16: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9)
   rounds up to 2 groups, and the 8 invocations past the last building return at once
   ([Lesson 56](lesson:56#step-4), Step 4).
7. **The verdicts, where the next draw and the CPU can read them.** A `HostBuffer` of 24 `uint32_t`, storage usage, at
   the city set's binding 1. After the dispatch, `RecordMemoryBarrier` to the vertex shader's reads, for Step 13, and
   `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) for the CPU. `Cleanup` runs after the last frame,
   with the device idle (`Framework/App.hpp`): it reads the 24 through the buffer's mapping and logs the count.

@plan
1. `Rampart.hpp`: the override `Cleanup`; the function `MakeCullPass`; the members `verdicts_`, `tested_` (false at
   first), `cullPass_` and `cullGroups_`.
2. `Rampart.cpp`: the constant `kCullGroup`, `16u`. The city set's [[layout]]: bindings 0
   and 1 are storage buffers for the vertex and compute stages, and binding 2 gains the compute stage. `Setup` gains
   `"test"`.
3. `MakeCullPass`: a `HostBuffer` of 24 zeros, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`; write it at binding 1 of the
   city's set. The groups are `DispatchFor()` of `kBuildings` for groups of `kCullGroup`. Build a compute pipeline with the
   shader, the city set's [[layout]], and a push constant range for the compute stage of the size of a `glm::mat4`.
4. `Shaders/cull.comp`: local size 16; the struct `Box` and the buffer `Boxes` at binding 0, `Verdicts`, an array of
   `uint`, at binding 1, `pyramid`, a `sampler2D`, at binding 2; the push block, one `mat4`.
5. `main`: the building is the global invocation's x; return if it is not below `24u`. Its box is box 13 plus the
   building.
6. For each of the eight corners (the centre plus or minus each half size): the matrix times the corner; its xyz over
   its w; the pixel, x and y times a half plus a half, times 512. Keep the least and the greatest pixel, and the least
   depth.
7. The first and the last texel: the least and the greatest pixel over 2, rounded down, each kept from 0 to 255.
8. The level: from 0, one more while the last texel shifted right by the level, less the first shifted right by it,
   is above 1, across or down.
9. The farthest: the largest of `texelFetch()` of the pyramid at every texel from the first to the last, both shifted
   right by the level, at that level.
10. The verdict: `0u` if the nearest depth is greater than the farthest, `1u` otherwise, into the building's place.
11. `ExecuteIteration`, after the pyramid: bind the pipeline and the city's set, push the matrix, dispatch the groups;
    `RecordMemoryBarrier()` from the compute stage's storage writes to the vertex stage's storage reads;
    `RecordHostReadBarrier()` for the same writes. Before `Submit`, set `tested_`.
12. `Cleanup`: return success unless a frame has run; `Invalidate()` the buffer; copy 24 `uint32_t` from its
    `MappedData()`; log how many are not 0, and the numbers of those that are 0.

@rules
the nearest depth: the least over the eight corners | a building is hidden only if its nearest point is. Checked only by reading it: measured, with the farthest corner's depth, every verdict here is the same (run a07), because no building of this scene stands across the wall.
the level: the finest at which the rectangle spans at most two texels each way | Step 3. Measured, always the top level: nothing is culled, and the two checks of the stripes fail (run a02). Measured, the level where it spans one texel: a rectangle that crosses the middle of the picture spans two texels at every level up to 7, so the search goes on to level 8, which the image does not have: 19 of the 24 buildings are tested there, and every one of them is culled on this GPU. With the three culled rightly at finer levels, 22 of the 24 are culled, and four checks fail (run a05). Measured, level 0 with every texel under the rectangle: exact, hundreds of reads, and "A hidden hall the pyramid cannot prove hidden is kept" fails, the hall culled; its verdicts are App B's queries' (run a06).
every texel from the first to the last | measured, the first alone: building 8, seen through the gate, is culled, and its check fails (run a03).
culled when the nearest depth is greater than the farthest | 0 is near. Measured, turned round: every verdict is the opposite one, the six buildings that should be culled are the only ones kept, and six checks fail (run a04).
the groups from `DispatchFor`, and the return past the last building | measured, one group: buildings 16 to 23 keep the 0 their verdicts were made with, and the sentry box and the palace are culled with them, and their two checks fail (run a17). The return: an invocation past the last building would read boxes and write verdicts that are not there. Checked only by reading it.
the barrier from the test's writes to the vertex shader's reads | Step 13's draws read the verdicts in the same frame. Measured without it: stage 4 fails on a hazard the layer reports, "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer ...[verdicts], which was previously written by vkCmdDispatch." (run a15).
the log line `the pyramid kept K of 24 buildings; culled: ...` | the README asks for it; Step 5 compares it with App B's.

@checks

@hint
Corner c of 8: bit 0 of c chooses plus or minus the half size along x, bit 1 along y, bit 2 along z. `clip.xyz /
clip.w` is the position after the divide: x and y from -1 to 1, z the depth. `floor` before the conversion to `ivec2`;
`clamp` keeps both texels inside 0 to 255. The loops over the texels use `<=`: the last texel is read too.
`std::memcpy` from `MappedData()` after `Invalidate()` is how Lesson 58's App A read its result.

@pseudo
cull.comp:   local size 16
  building = global id .x;  if building >= 24: return
  box = boxes[13 + building]
  low = (+inf, +inf); high = (-inf, -inf); nearest = 1
  for corner = 0 to 7:
      clip = viewProjection * (box.centre + sign(corner) * box.halfSize, 1)
      ndc = clip.xyz / clip.w
      pixel = (ndc.xy * 0.5 + 0.5) * 512
      low = min(low, pixel); high = max(high, pixel)
      nearest = min(nearest, ndc.z)
  first = clamp(floor(low / 2), 0, 255)
  last  = clamp(floor(high / 2), 0, 255)
  level = 0
  while (last.x >> level) - (first.x >> level) > 1
     or (last.y >> level) - (first.y >> level) > 1:  level = level + 1
  farthest = 0
  for y = first.y >> level to last.y >> level:
      for x = first.x >> level to last.x >> level:
          farthest = max(farthest, texelFetch(pyramid, (x, y), level).r)
  kept[building] = nearest > farthest ? 0 : 1

ExecuteIteration, after the pyramid:
    bind cullPass_, citySet_; push viewProjection_
    vkCmdDispatch(cullGroups_)                      (2 groups of 16)
    RecordMemoryBarrier(compute storage write -> vertex storage read)
    RecordHostReadBarrier(compute, storage write)

Cleanup:
    no frame has run: return Ok
    verdicts_->Invalidate(); copy 24 uint32_t from MappedData()
    log "the pyramid kept K of 24 buildings; culled: ..."

@mine

@seen The picture is Step 11's: the verdicts are in their buffer, and no draw reads them yet. The app's log has them. The finished app, whose verdicts are these, logged `the pyramid kept 18 of 24 buildings; culled: 5 6 10 11 16 18` (`renders/versus.out`), the model's answer in Step 5.

## Step 13 · Kept, and culled as stripes {quick}

@job
`Shaders/scene.vert`, `Shaders/scene.frag`, `Rampart.hpp` and `Rampart.cpp`, a last time: the buildings are drawn by
their verdicts. The ones the test culled are drawn first, as red stripes with no depth test, so they show through the
wall; then the ones it kept, with the depth test, as before. Inputs: the verdicts; result: the finished picture.

@idea
1. **Why draw what was culled.** A building the test culls is one the wall hides: left out, the picture would not
   change, and neither a right verdict nor a wrong one could be seen. Stripes through the wall make every culled
   building visible, and a wrongly culled one obvious: stripes where a building should be.
2. **The vertex shader reads the verdict.** The draw is still one draw of 24 [[instances]]; the mode says which buildings
   it is for: 1, the kept ones, 2, the culled ones. A building of the other kind gets a position beyond the far plane
   for every vertex, so all its triangles are clipped away ([Lesson 24](lesson:24#step-2), Step 2). A renderer would
   let the test write the draws themselves, as Lesson 85's culling did; here the picture is the point.
3. **A second pipeline, for the stripes.** The same two shaders with no depth test and no depth write: the making of the
   scene's pipeline becomes a small function of whether the depth is tested, called twice.
4. **Stripes, in the fragment shader.** With mode 2: a pixel is red where its x plus its y, from `gl_FragCoord`, leaves
   less than 3 when divided by 8, and discarded elsewhere: stripes three pixels wide, eight apart, the wall showing
   between them.
5. **Stripes first.** The kept buildings are drawn after the stripes, with the depth test: where a kept building is
   seen, it covers the stripes of a culled one behind it.

@plan
1. `Rampart.hpp`: the member `stripes_`, a second pipeline; `Draw`'s `mode` now means 0, every box asked for, 1, only
   the kept buildings, 2, only the culled ones, as stripes.
2. `MakeScenePipelines`: turn the builder's chain into a small function of one `bool`, the depth test, which also
   decides the depth write; build `scene_` with `true` and `stripes_` with `false`.
3. `Shaders/scene.vert`: the buffer `Verdicts`, an array of `uint`, at binding 1, and the constant `kOccluders`, `13u`.
   After the position is worked out: if the mode is not `0u`, the building is the [[instance]]'s index less `kOccluders`;
   if it is kept and the mode is not `1u`, or it is not kept and the mode is `1u`, the position becomes one beyond the
   far plane.
4. `Shaders/scene.frag`: the push block `Draw`; the stripes' colour, from the README. First in `main`: with mode `2u`,
   `discard` unless the sum of `gl_FragCoord`'s x and y, modulo 8, is below 3; else the stripes' colour, and return.
5. `ExecuteIteration`, the second rendering: draw the buildings with `stripes_` and mode `2u`; then with `scene_` and
   mode `1u`; then the panels.

@rules
a building drawn in exactly one of the two draws, by its verdict | measured through every check of a verdict: a culled building's stripes, a kept one's colour, and the wall's own colour where a kept, hidden building would have stripes.
the stripes: no depth test, no depth write, the README's colour and pattern | "A house behind the wall is culled" and "A small shed far behind is culled at a finer level" read a stripe's pixel through the wall: (446, 250) and (16, 280), each on a stripe. With the depth test on, the wall would hide them.
the vertex shader reads the verdicts at binding 1, which Step 12's [[layout]] gave the vertex stage | Step 12's barrier is what lets it: the test wrote them in the same frame.
the stripes before the kept buildings | a kept building in front covers them. Checked only by reading it: no check reads such a pixel in this scene.

@checks

@hint
A position of `vec4(0.0, 0.0, 2.0, 1.0)` has a depth of 2 after the divide, beyond the far plane's 1: clipped. In
GLSL, `!=` between two `bool` values is "one or the other, not both". `mod(gl_FragCoord.x + gl_FragCoord.y, 8.0)` is
the place along the diagonal; the sum of two numbers that end in .5 is a whole number.

@pseudo
scene.vert, after gl_Position:
    if draw.mode != 0:
        isKept = kept[gl_InstanceIndex - 13] != 0
        if isKept != (draw.mode == 1):
            gl_Position = (0, 0, 2, 1)            (beyond the far plane)

scene.frag, first:
    if draw.mode == 2:
        if mod(gl_FragCoord.x + gl_FragCoord.y, 8) >= 3: discard
        outColour = stripe colour; return

MakeScenePipelines:
    builder(depthTest) = the scene's builder, SetDepthTest(depthTest),
                         SetDepthWrite(depthTest)
    scene_   = builder(true).Build
    stripes_ = builder(false).Build

ExecuteIteration, the second rendering:
    drawBoxes(stripes_, mode 2, 24 from 13)
    drawBoxes(scene_,   mode 1, 24 from 13)
    the panels

@mine

@seen

## Step 14 · App B: the app, and the same sky {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Lookout.hpp` and `Lookout.cpp`. The class
`Apps::Lookout` makes a device that can draw, and each frame clears the target to the sky's colour, as App A's first
form did. Its result: a captured frame of one colour. A device that cannot be made comes back from `Setup` as an error.

@idea
1. **A second app, from nothing.** App B shares App A's scene, not its code: its folder starts empty, and its class
   has its own name. This step is Step 8's, again.
2. **No shader named in the spec.** App B's `expected.spec` has no `shader` line: stage 3 has nothing to check, and
   `RunApps` goes on to run the app from this step on. Every step of App B shows a picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Lookout.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Lookout`.
2. `Lookout.hpp`: the class `Lookout`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Lookout.cpp`: the constant `kSky`, `0x1B2440u`; the constructor passes the name `"Lookout"` and a one-line brief
   to `App`.
4. `Setup`: `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`, moved into
   `CreateDevice`.
5. `ExecuteIteration`: begin the frame's command buffer; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to the sky; the target to its `FinalLayout()`; end;
   return what `Submit` returns.

@rules
the class `Apps::Lookout`, in `Source/Lookout.hpp` and `Source/Lookout.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
the target left in `FinalLayout()`, and one `Submit` a frame | as Step 8's: the framework reads the target from that layout, and counts on one submission.

@checks No check passes yet: every one reads a pixel of the city or of the heat map.

@hint
Step 8's code with the names changed. Write it again rather than copy it: it is short, and the second time shows what
you remember.

@pseudo
main(argc, argv): return Run<Apps::Lookout>(argc, argv)

kSky = 0x1B2440
Lookout(): App("Lookout", "A city behind a wall, each building ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    begin cb; target: UNDEFINED -> TRANSFER_DST
    vkCmdClearColorImage(the sky)
    target: TRANSFER_DST -> FinalLayout(); end cb; Submit

@mine

@seen All five stages run: the framework and the app build, there is no shader to check, the app runs, and its picture is the sky. None of the nine checks passes.

## Step 15 · The city again, in grey {think}

@job
`Lookout.hpp` and `Lookout.cpp` again, and `Shaders/scene.vert` and `Shaders/scene.frag`: two steps of `Setup`, `"city"`
and `"scene"`, and a frame that draws every box with the depth test. The scene is App A's, box for box; the buildings
are grey, the colour of a building no query has answered for yet. Inputs: the README's table and `--wall`; result: the
wall, and what it leaves seen of a grey city. A target that is not 512 by 512, or a `--wall` outside 3.5 to 12, is
`InvalidArgument`.

@idea
1. **The same boxes, kept on the CPU too.** Step 9's table of 37 boxes, in a `HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19) with storage usage. This app changes the buildings' colours every frame,
   from Step 16 on, so the vector of boxes stays a member, and the buffer is written again from it.
2. **No windows, no alpha.** A building's colour here is a measurement, so nothing is drawn over it: the fragment
   shader is the colour times the light on the face, and nothing else.
3. **Back faces left out.** A query will count a building's samples. With both the front and the back faces of a box
   drawn, every pixel of it would be counted twice. `Common/Shapes.hpp` says a mesh's triangles are counter-clockwise
   seen from outside, on the target too: front face counter-clockwise, cull mode back
   ([Lesson 21](lesson:21#step-17), Step 17), and each pixel of a box is drawn once.
4. **Depth, set, pipeline, frame: Step 9's.** A `D32_SFLOAT` image; one storage buffer at binding 0 for the vertex
   stage; `GraphicsPipelineBuilder` with the depth test `LESS` and the depth written; one rendering that clears, draws
   the 37 boxes, and ends.

@plan
1. `Lookout.hpp`: the structs `Box` and `Draw`, as App A's; the functions `MakeCity` and `MakeScene`; the members:
   `wall_`, the matrix, the index count, `boxes_`, a vector of `Box`, the three buffers, the depth image, the set's
   [[layout]], the allocator, the set, and `scene_`.
2. `Lookout.cpp`: the README's constants and its table `kCity`, and `kUnknown`, a grey of `0.6f` three times; the option
   `"wall"`; `Setup` gains `"city"` and `"scene"`.
3. `MakeCity`: the two checks of Step 9, each `InvalidArgument`; fill `boxes_` with the 13 occluders in their colours,
   then the 24 buildings, each `kUnknown`; the three `HostBuffer`s; the matrix.
4. `MakeScene`: the depth image; a set layout of one storage buffer at binding 0 for the vertex stage; an allocator
   for one set; the set, written with the boxes' buffer.
5. Then the pipeline, with `GraphicsPipelineBuilder`: the two shaders; the cube's positions and normals;
   `FrontFace::CounterClockwise` and `CullMode::Back`; the two formats; the depth test `VK_COMPARE_OP_LESS`, the
   depth written; the set's [[layout]]; the push constant range of `Draw` for the vertex and fragment stages.
6. `Shaders/scene.vert`: as App A's first form, with the normal and the colour out, both `flat`.
7. `Shaders/scene.frag`: the colour times the README's light, `0.55` plus `0.45` times how far the face is turned
   towards the sun, never below 0.
8. `ExecuteIteration`, in place of the clear: both images to their attachment layouts; the function that begins a
   rendering with a load operation given, sets the viewport and scissor and binds the cube's two buffers; the function
   that draws a count of boxes from a first one with a pipeline and a mode. Begin with `VK_ATTACHMENT_LOAD_OP_CLEAR`,
   draw all 37, `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
the scene as the README gives it, the buildings `kUnknown` | every check is worked out for this scene; grey is what "The tower itself is drawn in its heat" reads when no count was ever read.
front face counter-clockwise, cull mode back | the counts of Step 16 are of pixels drawn once. Measured there: the sentry box, all of it seen, counts 5238 in both its queries (`renders/versus.out`), the model's count of its pixels. Checked only by reading it: the checks read shares, and a share is the same when both counts double.
the depth cleared to 1, tested `LESS` and written, for what is drawn to be seen | Step 16's probes are tested against this depth.

@checks

@hint
Write Step 9 again from memory, then look at what differs: no alpha in `MakeBox`'s colour to mean anything, no world
position passed to the fragment shader, a vector kept as a member, the two calls about faces. `SetFrontFace` and
`SetCullMode` are `GraphicsPipelineBuilder`'s; the names of their values are in `Pipelines/GraphicsPipelineBuilder.hpp`.

@pseudo
MakeCity:
    the two checks: InvalidArgument
    boxes_ = 13 occluders (ground, stone), then 24 buildings (kUnknown)
    boxBuffer_ = HostBuffer(boxes_, STORAGE_BUFFER); the cube; the matrix

MakeScene:
    depth_ = ImageBuilder 512 x 512, D32_SFLOAT, DEPTH_STENCIL_ATTACHMENT
    setLayout_: binding 0, STORAGE_BUFFER, VERTEX; one set, written
    scene_ = GraphicsPipelineBuilder: scene.vert, scene.frag,
        attributes 0 and 1, front face CCW, cull back,
        depth test LESS, depth written, the set's layout,
        push range VERTEX | FRAGMENT, sizeof(Draw)

scene.frag:
    outColour = colour * (0.55 + 0.45 * max(dot(faceNormal, sun), 0))

ExecuteIteration:
    target -> COLOR_ATTACHMENT; depth -> DEPTH_ATTACHMENT
    beginRendering(CLEAR); drawBoxes(scene_, 0, 37 from 0)
    vkCmdEndRendering; target -> FinalLayout()

@mine

@seen The wall, and a grey city behind it. One check passes: "A building that is seen has no stripes" reads the wall's own colour, and nothing draws stripes yet.

## Step 16 · The queries, and the heat {think}

@job
`Lookout.hpp` and `Lookout.cpp` again: a step of `Setup`, `"queries"`, the option `--threshold`, a function that reads
the counts, and a frame that counts. The app makes a pool of 48 occlusion queries and two more pipelines. Each frame,
after the occluders, every building is drawn twice, each draw inside a query of its own: tested against the depth, and
not tested. At the start of the next frame the app reads the 48 counts, works out each building's share seen, and
writes its colour: from violet, almost nothing seen, through orange to pale yellow, all of it. Inputs: the depth the
occluders left; result: the buildings in their heat, and two lines in the log. A pool that cannot be made, or a read
that fails, comes back as it was.

@idea
1. **A count is a query round a draw.** An occlusion query counts the samples of its draws that pass the depth test
   ([Lesson 81](lesson:81#step-2), Step 2). `QueryPool::CreateOcclusion` ([Lesson 81](lesson:81#step-8), Step 8) makes
   a pool, or returns an error; `Begin` and `End` ([Lesson 81](lesson:81#step-10), Step 10) go round the draw, inside
   the rendering.
2. **Two counts make a share.** Query 2b is round building b drawn with the depth test, against the depth the
   occluders left: the samples seen. Query 2b + 1 is round the same draw with no depth test: all its samples. Seen
   over all is the share, whatever the building's size or distance.
3. **A probe writes nothing.** Both draws are for counting: no colour (a colour write mask of 0,
   [Lesson 21](lesson:21#step-15), Step 15) and no depth. If a probe wrote depth, a building probed later would be
   tested against the buildings probed before it, and the answer would depend on the order of the draws. So three
   pipelines of the same shaders now: the scene's, the probe's (test, no writes) and the count's (no test, no writes).
   The scene's pipeline becomes a function of three switches.
4. **`PRECISE`, for a count.** Without it a query promises only zero or not zero ([Lesson 81](lesson:81#step-2), Step
   2). A share needs the number: `Begin` with `precise`, and the device made with `occlusionQueryPrecise`
   ([Lesson 81](lesson:81#step-4), Step 4).
5. **Reset, every frame.** A query is reset before it is begun, outside the rendering: `Reset`
   ([Lesson 81](lesson:81#step-10), Step 10), once for the pool, before the rendering.
6. **Read a frame later.** `Read` ([Lesson 81](lesson:81#step-10), Step 10) returns, for each query, its values or
   nothing when it is not available, without waiting. Frame k reads before it records anything: frame k - 1 recorded
   the queries, and the framework has waited for its fence, so they are available. Frame 0 reads nothing: its
   buildings stay grey.
7. **`IsVisible` decides hidden.** `IsVisible` ([Lesson 81](lesson:81#step-9), Step 9) of the count seen and
   `--threshold`: false when the count is below the threshold, true when it is not, and true when there is no answer.
   A hidden building is cold blue; a seen one gets `Heat` of its share; one with no answer stays grey.
8. **The colours go where the shader reads.** The boxes' colours change in the app's vector, and `Buffer::Write`
   ([Lesson 15](lesson:15#step-15), Step 15) writes the vector into the buffer again. No frame is running: the
   framework waits for each frame's fence before the next.

@figure counts

@plan
1. `Lookout.hpp`: the static function `Heat`, a `glm::vec3` from a share; the functions `MakeQueries` and
   `ReadQueries`; the members `threshold_`, `1u`, `queries_`, and the pipelines `probe_` and `count_`.
2. `Lookout.cpp`: the constant `kCold`, the README's cold blue; the option `"threshold"`;
   the device's features gain a `Require()` of `occlusionQueryPrecise`; `Setup` gains `"queries"`.
3. `Heat`: the share kept from 0 to 1; below a half, the README's violet mixed towards its orange by twice the share;
   from a half, the orange towards the pale yellow by twice the share less one.
4. A function `ScenePipeline`, in the unnamed namespace: the builder of Step 15's pipeline, given the two shaders'
   paths, the colour format, the set's [[layout]] and three `bool`: the depth test, the depth write, the colour write.
   When the colour is not written, `SetColorWriteMask()` of attachment `0u` to `0u`. `MakeScene` now builds `scene_`
   with it: `true`, `true`, `true`.
5. `MakeQueries`: `QueryPool::CreateOcclusion()` of twice `kBuildings`; `probe_` with `true`, `false`, `false`;
   `count_` with `false`, `false`, `false`.
6. `ReadQueries`, given the frame's number: `Read()` the pool; on failure return its error. For each building b: its
   count seen is the first value of query 2b, when there is one, and all its samples the first value of query 2b + 1.
   If `IsVisible()` of the count seen and `threshold_` is false: `kCold`, and the building is listed as hidden.
   Otherwise, with both counts and the second not 0: `Heat()` of the first over the second, and one more building
   seen. Otherwise `kUnknown`. Set the box's colour.
7. Log the frame, how many buildings were seen and which are hidden; log every building's two counts. Return what
   `Write()` of the whole vector into the boxes' buffer returns.
8. `ExecuteIteration`: first, if the frame's index is at least `1u`, `ReadQueries()`; on failure return it. After the
   two layout [[moves]], `Reset()` the pool.
9. In the rendering: the `kOccluders` boxes; then for each building, `Begin()` query 2b with `precise`, draw it with
   `probe_`, `End()`; `Begin()` query 2b + 1 with `precise`, draw it with `count_`, `End()`. Then the 24 buildings
   with `scene_`, as before.

@rules
query 2b round the building tested against the occluders' depth, `LESS`; query 2b + 1 round it untested | the share is the first over the second. Measured, the probe not tested: both count everything, every building is pale yellow, and seven checks fail (run b01). Measured, the second query's draw tested too: both count the samples seen, every seen building is pale yellow, and four checks fail (run b19). Measured, the share the other way up: a share above 1 is drawn as 1, every seen building is pale yellow, and four checks fail (run b13). Measured, both draws inside the first query: the second query counts nothing, no share can be worked out, no building is hidden, and eight checks fail (run b20).
the probes write nothing | "The palace is counted against the wall alone": measured, the probe writing depth, the palace, behind every other building, counts fewer samples, and three checks fail: it, the faint tower's tile and the tower's own colour (run b02).
`Begin` with `precise`, and the feature required | "an implementation may generate any non-zero result value for the query if the count of passing samples is non-zero" (Lesson 81, Step 2). Measured without `PRECISE`: all nine checks pass: the course's GPU counts exactly either way (Lesson 81, Step 2). Checked only by reading it (run b10). Measured, the feature left out and `PRECISE` asked for: stage 4 fails: the layer reports `Begin` ten times, its limit for one message, "flags includes VK_QUERY_CONTROL_PRECISE_BIT, but occlusionQueryPrecise feature was not enabled" (`VUID-vkCmdBeginQuery-queryType-00800`) (run b11).
every query reset, each frame, before the rendering | a query must be reset before it is begun. Measured without the reset: stage 4 fails: the layer reports `Begin` ten times, its limit for one message, "query not reset. After query pool creation, each query must be reset (with vkCmdResetQueryPool or vkResetQueryPool) before it is used. Queries must also be reset between uses." (`VUID-vkCmdBeginQuery-None-00807`) (run b12).
read from frame 1 on, before anything is recorded; the colours written into the buffer | measured, never read: every building stays grey, and five checks fail (run b17). Measured, worked out and never written: the same five checks fail (run b18).
hidden by `IsVisible` of the count and `--threshold`, 1 by default | "A tower barely above the wall is seen, faintly": 411 samples are not hidden. Measured with a threshold of 500: the far tower's tile is cold blue, and that check fails alone (run b16).
the colours `kUnknown`, `kCold` and `Heat` as the README gives them | the checks read the heat map's tiles, Step 17's, to within 3.

@checks

@hint
`Read()` returns a vector of 48 `std::optional`, each a vector of values: `results[2 * b]` is true when query 2b has an
answer, and `(*results[2 * b])[0]` is its count. `IsVisible` takes a `std::optional<uint64_t>`: leave it empty when the
query has no answer. `glm::mix(a, b, t)` mixes two `glm::vec3`. `Buffer::Write` takes bytes: `std::as_bytes` of a
`std::span` of the boxes. The trap: `SetColorWriteMask` asserts that the attachment exists, so call it after
`SetColorFormat`.

@pseudo
Heat(share): f = clamp(share, 0, 1)
    f < 0.5 ? mix(violet, orange, f / 0.5)
            : mix(orange, yellow, (f - 0.5) / 0.5)

ScenePipeline(vertex, fragment, format, set, depthTest, depthWrite, colour):
    Step 15's builder, with SetDepthTest(depthTest),
    SetDepthWrite(depthWrite)
    if not colour: SetColorWriteMask(0, 0)

MakeQueries:
    queries_ = QueryPool::CreateOcclusion(Device(), 48)
    probe_ = ScenePipeline(..., true, false, false)
    count_ = ScenePipeline(..., false, false, false)

ReadQueries(frame):
    results = queries_->Read()                 (failure: return it)
    for b = 0 to 23:
        seen = results[2b], all = results[2b + 1]
        if not IsVisible(seen's count, threshold_): colour = kCold; hidden
        else if both, and all's count != 0:
            colour = Heat(seen's count / all's count); one more seen
        else colour = kUnknown
        boxes_[13 + b].colour = colour
    log "frame F: the queries saw S of 24 buildings; hidden: ..."
    log every building's two counts
    return boxBuffer_->Write(bytes of boxes_)

ExecuteIteration:
    if frame.Index() >= 1: ReadQueries(frame.Index())
    ... the two layout moves ...
    queries_->Reset(cb)
    beginRendering(CLEAR); drawBoxes(scene_, 0, 13 from 0)
    for b = 0 to 23:
        Begin(2b, precise)
        drawBoxes(probe_, 0, 1 from 13 + b); End(2b)
        Begin(2b + 1, precise)
        drawBoxes(count_, 0, 1 from 13 + b); End(2b + 1)
    drawBoxes(scene_, 0, 24 from 13)

@mine

@seen The towers above the wall and the buildings through the gate, each in its heat: frame 1 shows what frame 0's queries counted. The hidden buildings are cold blue, and hidden: the picture cannot show them yet. The two checks that pass are the tower's colour and the wall where no stripe is.

## Step 17 · The heat map {quick}

@job
`Shaders/tile.vert` and `Shaders/tile.frag`, new, and `Lookout.hpp` and `Lookout.cpp` again: a step of `Setup`,
`"tiles"`, and two more draws. Along the bottom of the picture, a board, and on it a tile a building, six a row, in
the building's colour as stored, without the light. Inputs: the boxes' colours; result: the picture with the heat map,
all 24 tiles, the hidden buildings' in cold blue.

@idea
1. **A colour that can be read exactly.** On a building the heat is dimmed by the light, and part of it is behind the
   wall. A flat tile shows the colour itself, where a check, and you, can read the share from it.
2. **A rectangle an [[instance]], no buffer.** As the panels of Step 11 needed no vertices: six corners from
   `gl_VertexIndex`, two triangles, and the rectangle's place from `gl_InstanceIndex`
   ([Lesson 08](lesson:8#step-2), Step 2): tile b at column b modulo 6, row b over 6. Instance 24 is the board.
3. **The colour from the boxes.** The tile's vertex shader reads the same buffer as the scene's: building b's colour is
   box 13 + b's. The set and its [[layout]] are Step 15's, unchanged.
4. **Pixels to the clip volume.** A pixel p of a 512 target is at `p / 256 - 1` in x and in y: 0 is the left or the top
   edge, 512 the right or the bottom one.

@plan
1. `Lookout.hpp`: the function `MakeTiles`; the member `tiles_`.
2. `Lookout.cpp`: the constant `kBoard`, the [[instance]] after the last building, `kBuildings`; `Setup` gains `"tiles"`.
3. `MakeTiles`: a pipeline of the two tile shaders: no culling, the two formats, no depth test and no depth write, the
   set's [[layout]].
4. `Shaders/tile.vert`: the struct `Box` and the buffer `Boxes`; the constants `kOccluders` and `kBuildings`; out, a
   `flat` colour. The rectangle is the board's, from (60, 368), 392 by 136, in the README's colour for it; for an
   [[instance]] b below `kBuildings`, the tile's: 56 by 24, its left edge at 68 plus 64 times b modulo 6, its top at 376
   plus 32 times b over 6, in the colour of box `kOccluders` plus b. The position is the rectangle's corner of `gl_VertexIndex`, over 256, less 1.
5. `Shaders/tile.frag`: the colour, alpha 1.
6. `ExecuteIteration`, after the buildings: bind `tiles_` and the set; `vkCmdDraw()` of 6 vertices, one [[instance]], from
   [[instance]] `kBoard`; then 6 vertices, `kBuildings` [[instances]], from [[instance]] 0.

@rules
tile b at `(68 + 64 * (b % 6), 376 + 32 * (b / 6))`, 56 by 24, in building b's colour as stored | the checks read the middles of tiles 4, 11, 17, 22 and 23.
the board first, then the tiles | a tile is drawn over the board, and the checks read the tiles' middles. Not measured the other way round.
no depth test | the heat map lies over the picture, whatever depth is under it.

@checks

@hint
The six corners of two triangles of a unit square: (0, 0), (0, 1), (1, 1), then (0, 0), (1, 1), (1, 0). `uint(gl_InstanceIndex)`
makes the modulo and the division whole-number ones. `vkCmdDraw`'s last argument is the first [[instance]].

@pseudo
tile.vert:
    tile = gl_InstanceIndex
    origin = (60, 368); size = (392, 136); colour = board
    if tile < 24:
        origin = (68 + 64 * (tile % 6), 376 + 32 * (tile / 6))
        size = (56, 24); colour = boxes[13 + tile].colour.rgb
    pixel = origin + corners[gl_VertexIndex] * size
    gl_Position = (pixel / 256 - 1, 0, 1)

ExecuteIteration, after the buildings:
    tiles_->Bind; bind set_
    vkCmdDraw(cb, 6, 1, 0, kBoard)         (the board)
    vkCmdDraw(cb, 6, 24, 0, 0)             (every tile)

@mine

@seen The heat map: 14 tiles from violet to pale yellow, and 10 in cold blue, the hidden buildings'. The four checks of the tiles' colours pass now. Three remain: a hidden building's tile must not be drawn at all, and the two of the stripes.

## Step 18 · The GPU decides: predicates and conditions {think}

@job
`Lookout.hpp`, `Lookout.cpp` and `Shaders/scene.frag`, a last time: a step of `Setup`, `"predicates"`, and the frame's
last form. The app makes a buffer of 24 predicates and loads the two commands of conditional rendering. Each frame,
between two renderings, every building's count seen is copied on the GPU into its predicate. In the second rendering
each building is drawn inside a condition on its predicate, and so is its tile; inside the same condition inverted,
the building is drawn as blue stripes with no depth test. Inputs: this frame's queries; result: the finished picture.
A predicate's place that breaks a rule, or a device without the extension, stops `Setup`.

@idea
1. **The answer is on the GPU already.** The CPU has a building's count a frame late. The GPU has it as soon as the
   query has run: `vkCmdCopyQueryPoolResults` copies it into a buffer without the CPU reading anything, and a draw
   inside `vkCmdBeginConditionalRenderingEXT` runs only if the 32-bit value there is not 0
   ([Lesson 84](lesson:84#step-1), Step 1).
2. **Where the predicates live.** One buffer of 24 values of 32 bits, building b's 4b bytes in. Its usage: conditional
   rendering, and transfer destination, because a copy writes it. `ValidatePredicate`
   ([Lesson 84](lesson:84#step-8), Step 8) returns what is wrong with a usage, a size and an offset: asked for all 24
   places before the buffer is made, with the copy named.
3. **The device.** The two commands are an extension's, `VK_EXT_conditional_rendering`, and the barrier to the
   condition's read needs its `conditionalRendering` feature ([Lesson 84](lesson:84#step-4), Step 4): both asked of the
   `DeviceFeatureSet`. `ConditionalRendering::Load` ([Lesson 84](lesson:84#step-9), Step 9) then gives the two
   commands, or `FeatureUnsupported`.
4. **The copy, between two renderings.** `RecordPredicateFromOcclusion` ([Lesson 84](lesson:84#step-10), Step 10)
   records the copy of one query's count as 32 bits, waiting for it on the GPU, and the barrier from the copy's write
   to the condition's read. It is recorded outside any rendering, so the frame's rendering ends after the probes and a
   second one begins after the 24 copies, loading what the first left.
5. **Conditions, three times.** Building b's draw between `Begin` with predicate b and `End`: skipped when no sample of
   it was seen. Its tile's draw likewise. And its stripes inside `Begin` with `inverted`: run only when the predicate
   is 0. The stripes and the missing tile are how the picture shows what the GPU decided: a skipped draw of a hidden
   building changes no pixel by itself.
6. **Stripes: a fourth pipeline of the scene's.** No depth test, no depth write, colour written; the fragment shader
   draws the stripes when the mode is 1, as App A's did with its mode 2, in pale blue.
7. **What is saved, and what is not.** The GPU skips a hidden building's vertices and fragments. The CPU still records
   its draw every frame: the decision is made after recording.

@plan
1. `Lookout.hpp`: the function `MakePredicates`; the members `stripes_`, `predicates_` and `conditional_`; `Draw`'s
   `mode` now means 0, the box, lit, and 1, stripes.
2. `Lookout.cpp`: the constant `kPredicateUsage`, `VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT` with
   `VK_BUFFER_USAGE_TRANSFER_DST_BIT`. The device's features gain `RequireExtension()` of
   `VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME` and a `Require()` of `conditionalRendering`, a member of
   `VkPhysicalDeviceConditionalRenderingFeaturesEXT`. `MakeScene` also builds `stripes_`: `false`, `false`, `true`.
   `Setup` gains `"predicates"`.
3. `MakePredicates`: the size is 24 times 4 bytes. For each building, `ValidatePredicate()` of the usage, the size, its
   offset and `true`, the copy; return `InvalidArgument` with the first problem. Build the buffer with `BufferBuilder`.
   Return `ConditionalRendering::Load()` moved into `conditional_`.
4. `Shaders/scene.frag`: the push block `Draw`; the stripes' colour. First in `main`, with mode `1u`: `discard` unless
   the sum of `gl_FragCoord`'s x and y, modulo 8, is below 3; else the stripes' colour.
5. `ExecuteIteration`: after the probes, `vkCmdEndRendering()`. For each building, `RecordPredicateFromOcclusion()` of
   query 2b into the predicates' buffer at 4b bytes.
6. Begin a second rendering with `VK_ATTACHMENT_LOAD_OP_LOAD`. For each building: `Begin()` with its predicate and
   `inverted`, draw it with `stripes_` and mode `1u`, `End()`.
7. For each building: `Begin()` with its predicate, draw it with `scene_`, `End()`.
8. The board, as before. For each building: `Begin()` with its predicate, `vkCmdDraw()` of its tile, `End()`.

@rules
== The predicates
usage conditional rendering and transfer destination; each predicate 4 bytes on from the one before | Lesson 84, Step 4. Measured without transfer destination: the app's own `ValidatePredicate` stops `Setup`, exit code 1 (run b36). Measured, every count copied to offset 0: stage 4 fails on a hazard the layer reports, "WRITE_AFTER_WRITE hazard detected. vkCmdCopyQueryPoolResults writes to dstBuffer ...[predicates], which was previously written by another vkCmdCopyQueryPoolResults command." (run b32).
the extension and its feature required | measured without the extension: stage 4 fails: the layer reports the buffer's usage, "requires the extensions VK_EXT_conditional_rendering" (`VUID-VkBufferCreateInfo-None-09499`), and lets the call through (the framework's messenger answers `VK_FALSE`); then `ConditionalRendering::Load` stops `Setup`: it returns `FeatureUnsupported`, "the device was made without VK_EXT_conditional_rendering" (run b34). Measured with the extension and without the feature: stage 4 fails: the layer reports the copies' barrier ten times, its limit for one message, "dstStageMask includes VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT when the device does not have conditionalRendering feature enabled" (`VUID-VkMemoryBarrier2-dstStageMask-03931`) (run b35).
the copies after the first rendering has ended, before the second begins | a copy of query results is not a command of a rendering. Measured, copied before the rendering ended: stage 4 fails: the layer reports the copies, "It is invalid to issue this call inside an active render pass instance begun with vkCmdBeginRendering" (`VUID-vkCmdCopyQueryPoolResults-renderpass`), and their barriers, 40 reports in all (run b37). Measured, no copy at all: the predicates hold what the buffer's memory held, 0 on this GPU: every building is skipped and striped, and six checks fail (run b33).
== The conditions
a tile's draw inside a condition on its building's predicate | "A hidden building's tile is not drawn". Measured, the tiles outside any condition: the hidden buildings' tiles are drawn, cold blue, and that check fails alone (run b30).
the stripes inside the condition inverted, with no depth test | "A hidden building is drawn as stripes", "A building that is seen has no stripes" and "A hall the pyramid kept is hidden, to a query". Measured, not inverted: the stripes are drawn for the buildings that are seen and not for the hidden ones, and all three checks fail (run b31).
the buildings inside a condition | this is what the GPU's work is saved by, and no check can see it: measured, drawn outside any condition, hidden or not, all nine checks pass (run b38). The wall hides them either way. Checked only by reading it.
every `Begin` with its `End`, inside the same rendering | "If conditional rendering was made active within a subpass it must be ended in the same subpass" (`VUID-vkCmdEndConditionalRenderingEXT-None-01987`); a rendering begun with `vkCmdBeginRendering` is one. Checked only by reading it.

@checks

@hint
`Commands::ValidatePredicate`, `ConditionalRendering` and `RecordPredicateFromOcclusion` are in
`Commands/ConditionalRendering.hpp`; the pool's `Handle()` and the buffer's are what the copy takes. `Begin`'s last
argument is `inverted`, false unless given. The trap: the copies cannot be recorded inside the rendering, so the
rendering that held the probes must end first, and the draws that depend on the predicates need a rendering of their
own, begun with `LOAD` so the wall and the depth are still there.

@pseudo
MakePredicates:
    size = 24 * 4
    for b = 0 to 23:
        problems = ValidatePredicate(kPredicateUsage, size, 4b, true)
        any: return InvalidArgument, the first
    predicates_ = BufferBuilder: size, kPredicateUsage
    return ConditionalRendering::Load(Device()) into conditional_

scene.frag, first:
    if draw.mode == 1:
        if mod(gl_FragCoord.x + gl_FragCoord.y, 8) >= 3: discard
        outColour = stripe colour; return

ExecuteIteration, after the probes:
    vkCmdEndRendering
    for b: RecordPredicateFromOcclusion(cb, pool, 2b, predicates, 4b)
    beginRendering(LOAD)
    for b: Begin(predicates, 4b, inverted)
           drawBoxes(stripes_, 1, 1 from 13 + b); End
    for b: Begin(predicates, 4b)
           drawBoxes(scene_, 0, 1 from 13 + b); End
    tiles_->Bind; bind set_; vkCmdDraw(cb, 6, 1, 0, kBoard)
    for b: Begin(predicates, 4b); vkCmdDraw(cb, 6, 1, 0, b); End
    vkCmdEndRendering

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 86
RunApps.bat 86
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each
frame, and passed every check of their [[specs]], with nothing from the validation layer:

@terminal renders/window.out

The expected colours of both [[specs]] are the reference apps' on this GPU. Every check reads a flat colour, to within 3
of 255, at a pixel chosen away from an edge; a GPU that puts an edge of a box one pixel elsewhere should still pass, but
that has not been tried.

Then play. App A: `--wall 9`, and `--wall 3.5`; `--first_level 0`, where the first panel is level 0 itself. App B:
`--wall 9` beside App A's, `--threshold 1000`, and `--frames 1`, where no query has answered yet and the city is grey. Each
of these was run here on the finished apps (`renders/options.sh`, `renders/options.out`): no error, and an option out of
its range refused with `InvalidArgument`.

@box At work
A renderer builds the pyramid from the depth it has: often last frame's, [[moved]] to this frame's camera, or this frame's
after drawing what was visible last frame, and then tests everything else against it and draws what passes. The
single pass that makes several levels through shared memory is how AMD's FidelityFX Single Pass Downsampler makes a
whole chain in one dispatch. The test is usually a part of the culling shader of Lesson 85, after the frustum's planes,
and its verdict goes into the draw's count, not into a vertex shader. With reverse-Z (Lesson 43), 1 is near and the
farthest of four is the smallest: the same pyramid with `min`. Occlusion queries are older and exact; engines keep them
for a few large things whose answer may come a frame late, and for measuring, as App B does, how much of something is
seen.
@end

# Where this shows up next

- [Lesson 87](lesson:87) is transform feedback: the vertices a draw makes, written into a buffer as the GPU makes
  them.
