lesson: 86
title: Hierarchical depth and occlusion
emoji: 🏗
kind: Shader
shape: 4
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 85, about ten minutes. A colleague's model of GPU culling draws objects it did not keep, from
the second frame on. Before you open a hint, say what the culling shader does to the count, and what sets it back to 0.

@fixit 85a

# Before you start

@outcome
Culling what is on the screen but hidden behind something nearer, twice over, on your framework, and `RunApps` checks
both. App A draws a wall and builds a pyramid of the wall's depth with a compute shader, each level a quarter of the
one below. It asks the pyramid about every building of a city behind the wall, with at most four reads a building: is
anything here farther than this building's nearest point? The buildings it culls are drawn as red stripes through the
wall. App B asks the rasteriser about the same city: each building is drawn inside two occlusion queries, coloured by
the share of its samples seen, and skipped on the GPU when none is. Measured first, on the course's GPU: a pyramid
that keeps the farthest depth of each four texels, and one that keeps the nearest. Then which level a test reads, the
comparison turned round, and the barriers between the levels left out.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pyramid of depths {background}

Lesson 85 left out what is off the screen. Most of what a dense scene hides is on the screen, behind something nearer:
a wall, a hill, a building. The depth buffer knows what is in front, but an object that covers a large part of the
screen covers thousands of its texels: thousands of reads to test one object, every frame.

A **depth pyramid** answers with a few reads. Level 0 is the depth buffer. Each texel of level 1 stands for 2 by 2
texels of level 0, each of level 2 for 2 by 2 of level 1, and so on to one texel. Lesson 29 made a mip level from the
one below by averaging four texels. Here each texel keeps one of the four depths instead, because an average of a near
depth and a far one is a depth nothing is at. Which of the four it keeps is Step 2's measurement.

An object is then tested at one level: the finest at which its rectangle covers at most two texels each way, so at
most four reads. It is culled when it is behind every depth those texels hold.

Steps 2 to 4 measure a small pyramid, in a program of plain Vulkan (`renders/measure86.cpp`). One workgroup builds the
whole pyramid in its shared memory, from a 32 by 32 depth buffer the shader makes itself. The buffer holds an
**occluder** (a nearer thing whose depth hides what is behind it) at depth 0.3 over texels 8 to 23, with a hole of 2
by 2 texels in its middle. The far plane, 1.0, is around it. Six objects are tested:

- A and E behind the occluder;
- B in front of it;
- C behind it but partly over the hole;
- D in the open;
- F behind the occluder just beside the hole.

C is placed so that the first texel its test reads holds only the occluder (Step 3). F is placed so that every texel
it covers is occluder, while the texels of its level take in the hole beside it (Steps 2 and 3). The program's shader,
in order:

@figure shader

## Step 2 · Measured: the farthest or the nearest {background}

The pyramid built with each texel the farthest of the four below it, then the nearest; levels 1 and 2 of each
(`renders/measure86.cpp`, built and run by `renders/make.py`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-29

@figure pyramid

Keeping the farthest, the hole is still in level 1, 2 by 2, and in level 2, where each texel stands for 4 by 4 of
level 0. Keeping the nearest, it is gone at level 1: each texel over the hole also stands for some of the occluder,
and the occluder is nearer. The six objects against each pyramid:

@terminal renders/make.out 30-45

Against the farthest, A and E were culled and the other four kept. Against the nearest, C was culled as well, though
it can be seen through the hole, and so was F. A region with any far depth in it has something visible through it,
and only the farthest of its depths says so. Culling with the farthest may keep a hidden object, and never culls one
that is seen. F is the first. It is hidden: every texel it covers is the occluder's. But two of its four level-1
texels stand for 2 by 2 texels that take in the hole beside it, and so hold 1.0, the farthest of the four. It is kept.

## Step 3 · Measured: which level, and which way round {background}

Every object tested at the top level, then at level 0, reading every texel it covers. Then the comparison turned
round. Last, one texel read at the right level, the rectangle's first, instead of every texel it covers there:

@terminal renders/make.out 46-69

@terminal renders/make.out 150-157

@figure test

At the top level, every object was kept: its one texel is the farthest depth in the whole buffer, the far plane, and
nothing is behind that. At level 0, every texel an object covers, up to 16 reads instead of 4, F was culled, the exact
answer, and the other five verdicts were Step 2's. So the pyramid's level gave the same answer as the exact test for
five objects, for a quarter of the reads, and for F kept what the exact test culls: never the other way. Turned round,
every verdict was the opposite one: the occluded objects drawn and the visible ones culled. With one texel read, C was
culled. Of its four texels at level 1, two take in the hole and hold 1.0. But the first, (6, 7), stands for texels 12
and 13 across and 14 and 15 down, all occluder, and holds 0.3. The other five verdicts were right: F's first texel, (8,
7), takes in the hole, and each of the other objects' texels at level 1 holds one depth.

## Step 4 · Measured: the barriers {background}

Each level reads what the level below it wrote, by other invocations. Five runs with the [[barrier]] after level 0 only,
and five with no [[barrier]] at all; for each run, the texels of each level unlike the right pyramid's, then the
first run
that had any:

@terminal renders/make.out 70-149

The counts changed from run to run in both cases, and change again each time the program is run: this page shows
one run on this machine. A texel read before another invocation had written it read 0 (shown as 0), the nearest depth
there is{os|, or another value (shown as ?), whatever the shared memory held|. Any other value would be shown as ?, and none came up in this run}. With no barrier at all (case 8), B, in
front of the occluder, and C, seen through the hole, read 0, which hides everything, and were culled. With the barrier
after level 0 only (case 7), level 1 was right at the end of the run (0 texels wrong). Yet the tests read it before it
was finished. B read 0 and was culled, and {os|A and E, behind the occluder, read values that are no depth, which hide
nothing, and were kept.|so was F, which Step 2 kept. A and E, behind the occluder, read 0 as well: culled, as they should be, but from a wrong depth.} Shared memory starts undefined, so on another GPU such a read may give anything.

The validation layer, 1.4.357, reported nothing: each case ends with "the layer: nothing", the count of reports that
reached the program's own messenger, which lets every call go on (it answers `VK_FALSE`). This program runs the layer
with its default checks, synchronization validation off. Step 6's runs a20 and a25 leave [[barriers]] out of the app's
tree with synchronization validation on (`RunApps` turns it on). a20 fails a check of the picture in each of its three
runs, a25 in two of its three. The layer reports nothing in any of them. The likely reason, not measured: a
`barrier()` is the shader's own, inside one dispatch, and the layer's synchronization checks look at commands, not
inside a shader. So a run that comes out right does not show the [[barriers]] are there: only reading the shader
does.

## Step 5 · Two apps: one city, asked twice {background}

Both apps draw the same scene, given in their READMEs:

- a wall 5 high with a gate in it, seen from in front;
- a city of 24 buildings: 22 behind the wall, a palace far behind those, and a sentry box in front, beside the gate.

The ground and the wall are the occluders: drawn first, their depth is what hides a building or does not. Both apps
answer one question for every building, can any of it be seen?, and each draws what it found.

**App A asks a pyramid.** A renderer's pyramid differs from the one Steps 2 to 4 measured in three ways, and App A has
all three.

- **It is an image.** Its levels are the mip levels of one image ([Lesson 26](lesson:26#step-1), Step 1: each level
  half the one before), `R32_SFLOAT`, one depth a texel. A shader writes a level through a view of that level alone,
  and reads any level by its number.
- **It is too large for one workgroup.** Level 0 is 256 by 256 texels, half the depth buffer each way. So every group of
  8 by 8 invocations makes one 8 by 8 piece of a level from the image below it. Then, by a tree in its shared memory
  ([Lesson 58](lesson:58#step-2), Step 2), it makes the 4 by 4, 2 by 2 and 1 by 1 pieces of the next three levels over
  the same ground. One dispatch makes four levels; a second, which reads the last of them, makes four more: 256 down
  to 2.
- **What it tests is a box in a scene.** A building's rectangle on the screen and its nearest depth come from the eight
  corners of its box, each through the camera's matrix.

@figure frame_a

The test itself is Step 3's: the finest level at which the rectangle spans at most two texels each way, and every
texel it touches there. A building is culled when its nearest depth is behind the farthest depth read. Three buildings
show what that does on this picture:

@figure rectangles

The rectangles, levels and depths in the figure are worked out by `renders/model.py` (Python with numpy). It is a
model of the scene on the CPU, written apart from the apps:

- a ray through each pixel's centre for the occluders' depth;
- the pyramid of the farthest depths;
- Step 3's test.

Its whole answer, then what the finished App A logged (everything the comparison
printed is in `renders/versus.out`):

@terminal renders/versus.out 1-32

The pyramid on the GPU gave the model's verdict for every building: 18 kept, and the same six culled. On the picture,
the buildings it kept are drawn with the depth test, so the wall hides of them what it hides. The six it culled are
drawn as red stripes with no depth test, through the wall, so every verdict can be seen. Three panels along the bottom
show levels 2, 4 and 6 of the pyramid.

**App B asks the rasteriser.** The same occluders are drawn first. Then each building is drawn twice, each draw alone
inside an occlusion query ([Lesson 81](lesson:81#step-2), Step 2): once tested against the occluders' depth, once not
tested. Neither draw writes anything. The first query counts the building's samples seen, the second
all its samples, and the two together say what share of it is seen. Two readers use the counts. The CPU reads them at
the start of the next frame ([Lesson 81](lesson:81#step-10), Step 10) and colours each building, and its tile on a
heat map, by that share. The GPU copies the first count into a predicate in the same frame
([Lesson 84](lesson:84#step-10), Step 10). Each building's draw, and its tile's, is inside a condition on that
predicate. A building of which no sample is seen is skipped, and drawn as blue stripes instead, inside the same
condition inverted.

@figure frame_b

@image 86a-step-13.png,86b-step-18.png App A (left): the kept buildings, six culled ones as red stripes, and levels 2, 4 and 6 of the pyramid. App B (right): each building in the colour of the share of it that is seen, ten hidden ones as blue stripes, and the heat map, a tile a building, a hidden building's tile missing.

**The two answers are not the same.** What the finished App B logged, on the same city:

@terminal renders/versus.out 33-38

The pyramid culled 6 buildings; the queries found 10 with no sample seen. The four between, buildings 0, 1, 13 and 19,
are hidden, and the pyramid kept them. Each is tested at a level whose texels take in something far: the sky above the
wall for 0 and 1 (the figure's amber rectangle is building 1), the gate beside them for 13 and 19. That is Step 2's
object F at the size of a city. The pyramid's test is **conservative**: it may keep what is hidden, and it never culls
what is seen. All 14 buildings the queries saw are among the 18 the pyramid kept.

With the wall 9 high, the same two apps (`--wall 9`):

@terminal renders/versus.out 39-70

@terminal renders/versus.out 71-76

Four of the five towers (4, 7, 12 and 17) are hidden now; the tallest, 20, still shows above the wall. The queries
see 10 buildings. The pyramid still keeps 17. A tower's rectangle reaches from the ground to above where the wall used
to end, so it is tested at level 7. There a texel is 256 pixels wide, and those texels still take in the sky above the
taller wall. Only building 0 changed its verdict. The model agrees with the pyramid, building by building, and with the
queries. Its counts are the pixels of each building a ray through the pixel's centre finds; the queries' counts are
those, to within one sample.

What each way costs. The pyramid is three dispatches whatever the number of buildings, and at most four reads a
building; what it gives up is the buildings it cannot prove hidden. The queries are exact for the depth they were
tested against, and cost a draw a building (here two, for the share; a renderer draws the building's bounding box,
once). The CPU has their answer a frame late. The GPU can use it in the same frame only as a predicate, which skips
the draw's work on the GPU, not the recording of it. Neither app lets one building hide another: both test against
the ground and the wall alone, so both answers are about the same depth buffer.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the reference framework
(the mistakes are `renders/variants/*.patch`; every line of what was said is in
`renders/appvariants.out`). First each app as it is: App A passes 12 of 12, App B 9 of 9. The build steps name each
mistake where its code is written, by its run, a01 to b38.

A mistake shows in one of three places. Stage 3 reads App A's compiled pyramid shader for a barrier. Stage 4 fails on
any report of the validation layer, 1.4.357, which `RunApps` runs with synchronization validation on. Nothing stops the
app there: the framework's own messenger answers `VK_FALSE`, so a reported call goes on to the driver, and when the app
ends the framework counts the reports and returns exit code 1. (The tests' messenger answers `VK_TRUE`: there a reported
call is stopped.) The layer reports one message at most ten times, so a mistake made at every `Begin` of a frame shows
as ten reports. Stage 5 reads pixels of the picture: a wrong verdict, a wrong level in a panel, a wrong colour on a
tile.

@details Deeper: every mistake measured, and where `RunApps` stopped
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
| a12 | 86 | the pyramid never [[moved]] to `GENERAL` | stage 4 | a validation error at the submission, once a level |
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
| a25 | 58 | no [[barrier]] before the tree's first step | {os|stage 5, 10 of 12; then 11 of 12; then passes|stage 5, 9 of 12; then passes; then 11 of 12} | {os|changes by run: "Level 6 keeps the gate" twice, "A house behind the wall is culled" once; the third run none|changes by run: first "Level 6 keeps the gate", "A house behind the wall is culled" and "The third panel shows whole texels of level 6"; the second run none; the third "A house behind the wall is culled"} |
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
| b32 | 84 | every count copied into the first predicate | stage 4 | a hazard at the second copy: ten reports, the layer's limit |
| b33 | 84 | no copy: the predicates never written | stage 5, 3 of 9 | six: every building skipped, and striped |
| b34 | 84 | the device without the extension | stage 4 | a validation error at the buffer, which is made all the same; `Load` fails |
| b35 | 84 | the extension without its feature | stage 4 | a validation error at a copy's barrier: ten reports, the layer's limit |
| b36 | 84 | the predicates without transfer destination usage | stage 4, exit code 1 | the app's own `ValidatePredicate` |
| b37 | 84 | the counts copied inside the first rendering | stage 4 | validation errors at the copies and their barriers: the layer reported 40 |
| b38 | 84 | the buildings outside any condition | passes, 9 of 9 | none |

The Lesson column says which lesson each mistake belongs to: this one (86), or an older one the apps use; run a17 is
Lesson 55's rounding of the groups. Every check of both apps fails for at least one mistake aimed at it.

Six mistakes pass, and nothing the learner runs catches them:

- the farthest corner's depth (a07: no building of this scene stands across the wall);
- no barrier between the two dispatches (a11);
- `levels[k]` (a14: a rule of the SPIR-V the layer does not check here);
- the mipmap mode linear (a35: every level asked for is a whole number);
- no `PRECISE` (b10: the course's GPU counts exactly either way);
- the buildings outside any condition (b38: a hidden building is hidden whether its draw is skipped or not).

Each is said again where its code is written.

The three mistakes of the shared memory, a20, a22 and a25, are races: what an invocation reads depends on which
invocations of its group got there first. Each was run three times, the last two at the end of the output. a20 failed
"Level 4 keeps the top of the gate" each time and culled the same six buildings; a22 culled every building each time.
a25 did not repeat: it kept {os|21, then 18, then 19 buildings, and its third|21, then 18, then 20 buildings, and its second} run passed all 12 checks. So a run that passes
says nothing about a missing [[barrier]], and another GPU may race differently from the one measured here.

The exact test, level 0 with every texel under the rectangle (a06), culls the hidden hall and three more: its ten
culled buildings are App B's ten hidden ones. That is what the pyramid's four reads give up.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, nine files and seven {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/86a/Source/` (new) | `main.cpp`, `Rampart.hpp`, `Rampart.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/pyramid.comp`, `Shaders/panel.vert`, `Shaders/panel.frag`, `Shaders/cull.comp` | 8 to 13 |
| `Apps/86b/Source/` (new) | `main.cpp`, `Lookout.hpp`, `Lookout.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/tile.vert`, `Shaders/tile.frag` | 14 to 18 |

Given, for each app:

- `README.md`, the whole assignment: what it draws, the scene with every number, the options, the checks, and one
  block of code to copy, the table of the 24 buildings, which the checks depend on;
- `expected.spec`, the checks.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `Cleanup` runs once after the last. `main.cpp` is the one line that runs it. The scene's meshes and
matrices come from the framework's Common module (`Common/Shapes.hpp`, `Common/Maths.hpp`), which is shipped with it
and has no lesson. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 58](lesson:58): a reduction by a tree in shared memory, a `barrier()` after every step. Here the
  tree keeps the farthest of four depths, and each of its steps is a level of the pyramid. It also uses
  [Lesson 29](lesson:29): a chain of levels, each half the one before; a level read by its number with `textureLod`,
  through a sampler that does not clamp the level away.
- App B uses [Lesson 81](lesson:81), occlusion queries: a pool, each query begun and ended round one draw, with
  `PRECISE`; read a frame later, with each query's availability; `IsVisible`. It also uses [Lesson 84](lesson:84),
  conditional rendering: a predicate copied on the GPU from a query's count, and draws inside a condition on it, as it
  is and inverted.

`RunApps.bat 86` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 86a` runs App A alone. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a dusk sky {quick sim=8}

App A's first form runs and clears the whole target to the dusk sky, `1B2440`. The target is a UNORM image, so the
three bytes arrive as they are stored:

```
Colour sky = Colour::FromHex(0x1B2440);         // sky: r 0.106, g 0.141, b 0.251: each byte over 255
VkClearColorValue clear = sky.AsClearColor();   // clear.float32: 0.106, 0.141, 0.251, 1: stored as 27, 36, 64
```

**The contract.** `Apps::Rampart` makes, in one named step `"device"`, a device that can draw. Each frame moves the
target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, clears it to `1B2440`, leaves it in `FinalLayout()`, and submits
once.

The framework owns the command line, the log, the device, the target and the frame loop. `main.cpp` hands the class
to `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame,
then `Cleanup` ([Lesson 37](lesson:37#step-21), Step 21). `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs
named steps in order and logs the first that fails. First comes `CreateDevice` ([Lesson 37](lesson:37#step-16),
Step 16), given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can
draw. The target is in `UNDEFINED` at the start of every frame, so what it held is gone. `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to a layout a clear may write in, and works out the barrier from
the two layouts. `FinalLayout()` is the layout the framework captures the target from.

@byhand
Q: The clear recorded while the target is still in `UNDEFINED`?
A: A rule of the clear: "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`). No run here made that mistake, and Step 9 replaces the clear: checked only by reading.
Q: `Submit` called a second time in the same frame?
A: Refused: `Frame::Submit` returns `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing (`Framework/App.hpp`, `Frame::Submit`).

**Also required.** The class `Apps::Rampart` in `Source/Rampart.hpp` and `Source/Rampart.cpp`, and `main.cpp` that only
runs it: `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.

**Write** `main.cpp`, the class with its constructor, `Setup` and `ExecuteIteration`.

@details Need a reminder? Moving into a function
`DeviceFeatureSet` cannot be copied, only moved. `std::move(x)` lets the callee take `x`'s contents; `x` is left empty
and is not used again. Make the set, call its setters, then move it into the call.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The city, and the wall in front of it {think sim=9}

Four more steps of `Setup`, `"city"`, `"depth"`, `"city set"` and `"scene pipelines"`, two shaders, `scene.vert` and
`scene.frag`, and a frame that draws. One new thing first: a **box** is the cube `Common::MakeCube(2.f)`
(`Common/Shapes.hpp`,
from -1 to 1 each way) scaled by three half sizes and [[moved]] to a centre. The scene is 37 boxes, the README's 13
occluders, then building b at box 13 + b, 48 bytes each in one storage buffer. Building 11, and where the camera puts
a point of the wall:

```
Box house{{7.5f, 1.5f, -9.f, 1.f}, {1.2f, 1.5f, 1.f, 0.f}, {0.847f, 0.765f, 0.541f, 1.f}};  // building 11: D8C38A, a 1: a building
glm::mat4 camera = Perspective(glm::radians(50.f), 1.f, 4.f, 48.f)
                   * LookAt({0.f, 2.2f, 14.f}, {0.f, 2.2f, 0.f});                       // the README's eye and target
glm::vec4 corner = camera * glm::vec4(6.3f, 3.f, -8.f, 1.f);   // house's front top left corner: centre - half x, + half y, + half z
glm::vec3 ndc = glm::vec3(corner) / corner.w;                 // x 0.614, y -0.078, depth 0.8926
glm::vec4 wall = camera * glm::vec4(0.f, 2.2f, 0.5f, 1.f);    // the wall's front face, straight ahead, 13.5 from the eye
float wallDepth = wall.z / wall.w;                            // 0.7677: less than 0.8926, nearer
```

**The contract.** `"city"` returns `InvalidArgument` unless the target is 512 by 512 and `--wall` is from 3.5 to 12.
Then it makes the buffers of the boxes, the cube's vertices and its indices, and the matrix. `"depth"` makes a
`D32_SFLOAT` image of the target's size; `"city set"` the set, the boxes at binding 0; `"scene pipelines"` the
pipeline. Each frame draws all 37 boxes, depth cleared to 1, tested `LESS` and written.

`Perspective` times `LookAt` (`Common/Maths.hpp`) is the camera: 50 degrees, which `Perspective` takes in radians,
near 4, far 48. Depth comes out 0 at the near plane and 1 at the far one, and `Perspective` turns y over, so up in the
world is up on the target. The vertex shader reads box `gl_InstanceIndex` ([Lesson 08](lesson:8#step-2), Step 2) from
the buffer: one draw of 37 [[instances]], each the same cube. The draw takes a count and a first [[instance]] from the
start, because Step 10 draws the occluders and the buildings apart.

The pieces, each from its lesson:

- `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer holding given data in one call;
- `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) the depth image with its view;
- a `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-17), Step 17), a set [[layout]] and `DescriptorWriter`
  ([Lesson 31](lesson:31#step-11), Step 11) the set;
- `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24) the pipeline, with the depth test of
  [Lesson 21](lesson:21#step-19), Step 19.

The fragment shader is the README's: the box's colour times the light on its face, and on a building's walls a grid of
windows. The alpha of a box's colour says whether it is a building.

| Box | What | Its alpha |
|---|---|---|
| 0 | the ground | 0 |
| 1 to 3 | the wall left and right of the gate, and the lintel, the beam over the gate | 0 |
| 4 to 12 | nine merlons, the teeth along the wall's top | 0 |
| 13 to 36 | buildings 0 to 23, each standing on the ground: centre (x, height / 2, z) | 1 |

@byhand
Q: `sizeof(Box)` in C++, and the stride of `Box` in a `std430` buffer of three `vec4`?
A: 48 and 48: three `glm::vec4` of 16 bytes, and `std430` lays three `vec4` 16 bytes apart. The shaders read the buffer with the same struct, so box i is i × 48 bytes in for both.
Q: The push constants `Draw`: a `glm::mat4` and a `uint32_t` mode. At which byte is the mode, and how big is the range?
A: Byte 64, after the 16 floats of the matrix; 68 bytes. The vertex shader reads the matrix, and from Step 13 the fragment shader the mode, so the range is for both stages: `vkCmdPushConstants` must name every stage of the range it writes (`VUID-vkCmdPushConstants-offset-01796`).
Q: The depth buffer cleared to 0 with the test `LESS`?
A: Nothing is drawn: no depth is less than 0. Steps 10 and 12 read this depth, so a buffer turned round here turns round everything after. No run here made the mistake: checked only by reading.

**Also required.** The allocator with room for three sets (this one and Step 10's two), and in each set two
`VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, one `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and four
`VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, each named with `SetDescriptorsPerSet`. Steps 10 to 12 fill them, and the builder
allows one storage image a set unless it is told. Attributes 0 and 1 only, the cube's position and normal: its texture
coordinate is not read (checked only by reading). The target and the depth buffer in their attachment layouts while
they are drawn into, the target left in `FinalLayout()`. The option `"wall"`, 5 by default, added in the constructor.

**Write** the four steps, the two shaders as the README gives them, and the frame's one rendering.

@nudge
Which two numbers of a building in the README's table give its box's centre height and its half height?

@nudge
The frame will soon have two renderings. What small function of the load operation would let it begin either one?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app. To see this step, run the app
stage 2 built, `Apps\86a\Build\app.exe`; it writes its capture into `Apps\86a\Output`.

## Step 10 · The pyramid {think sim=10}

A new shader, `pyramid.comp`, the lesson's first half, and one more step of `Setup`, `"pyramid"`. The shader makes four
levels of the pyramid in one dispatch; the frame runs it twice.

**The maths, whole.** One invocation a texel of the first level the dispatch writes. Its texel of the source is twice
its own, and the three to the right, below, and both: `texelFetch` ([Lesson 27](lesson:27#step-6), Step 6) reads each
whole, no filter, so nothing is blended. 0 is near and 1 far, so the farthest of four is the largest, `max` (Step 2).
That depth goes into the first level, and into the group's `shared` array of 64, at the invocation's slot,
`cell.y × 8 + cell.x`, where `cell` is the invocation's place in its group of 8 by 8.

Then Lesson 58's tree ([Lesson 58](lesson:58#step-2), Step 2), in two dimensions and from the neighbours outward,
drawn here for one group:

@figure tree

At step k, for k = 1, 2, 3, the stride is 2 to the power k - 1: 1, 2, 4. The invocations whose cell is a multiple of
twice the stride each way keep the farthest of their own slot and the slots a stride to the right, 8 strides below,
and both. They write it back into their slot, and into level k at their texel shifted right by k. After step 1, 16
values are a 4 by 4 piece of the next level; after step 2, 4 values; after step 3, one. In Lesson 58 only the last
value mattered, so the strides could run from large to small. Here each step's values are a level, so each step must
leave the farthest of a square, 2, 4, then 8 texels wide. Each step reads slots other invocations wrote in the step
before, so a `barrier()` follows the first write and every step. It stands outside the `if`: every invocation of the
group must reach the same `barrier()` ([Lesson 57](lesson:57#step-3), Step 3).

The two dispatches. The first reads the depth buffer, 512 wide, and writes levels 0 to 3, 256 to 32 wide: 32 by 32
groups. The second reads level 3 and writes levels 4 to 7, 16 to 2 wide: 2 by 2 groups. Level 7, 2 by 2, is the last:
a test reads up to 2 by 2 texels, so a level of one texel could tell it nothing the four do not. One group's piece of
the gate, worked on the CPU:

```
float under[4] = {0.7677f, 0.7677f, 1.f, 0.7677f};                      // four depth texels: three of the wall, one through the gate
float farthest = std::max({under[0], under[1], under[2], under[3]});    // 1: the far plane, seen through the gate
glm::ivec2 texel(100, 60);                                               // one invocation's texel of level 0
glm::ivec2 cell(texel.x % 8, texel.y % 8);                               // (4, 4): its place in the group
int slot = cell.y * 8 + cell.x;                                          // 36
int stride = 1 << (2 - 1);                                               // 2: the tree's step 2
bool keeps = cell.x % (2 * stride) == 0 && cell.y % (2 * stride) == 0;   // true: 4 is a multiple of 4
int last = slot + 8 * stride + stride;                                   // 54: it reads slots 36, 38, 52 and 54
glm::ivec2 above(texel.x >> 2, texel.y >> 2);                            // (25, 15): where it writes, in level 2
```

@question 65536 0
**The first dispatch.** 32 by 32 groups of 8 by 8 invocations. How many invocations, and is that one a texel of level 0?
@hint
Level 0 is 256 by 256.
@worked
32 × 32 × 64 = 65536 = 256 × 256: one invocation a texel of level 0.
@end

@question 54 0
**The last slot.** The invocation of cell (4, 4) at the tree's step 2. Which is the last slot it reads?
@hint
Its slot is 36, the stride 2: a stride to the right, 8 strides below, and both.
@worked
36 + 8 × 2 + 2 = 54. It reads 36, 38, 52 and 54: cells (4, 4), (6, 4), (4, 6) and (6, 6).
@end

@question 25 0
**Where it writes.** The invocation of texel (100, 60) keeps a value at step 2. Into which texel x of level 2?
@hint
Step k writes at the texel shifted right by k.
@worked
100 >> 2 = 25, and 60 >> 2 = 15: texel (25, 15) of level 2. Its group, (12, 7), covers texels 96 to 103 across, which
are 24 and 25 of level 2.
@end

@question 4 0
**The second dispatch.** It reads level 3, 32 by 32, and writes level 4 and up. How many groups of 8 by 8?
@hint
Level 4 is 16 by 16.
@worked
16 / 8 = 2 each way: 2 × 2 = 4 groups. Their trees make levels 5, 6 and 7: 8, 4 and 2 wide.
@end

**Write** `pyramid.comp` as the README declares it: local size 8 by 8; `source`, a `sampler2D`, at binding 0; `levels`,
four `writeonly` `image2D` of format `r32f`, at binding 1; a `shared` array of 64 floats. Its edge cases:

- the farthest, never the nearest, in the first read and in every step;
- all four slots of each step;
- the strides 1, 2, 4;
- a `barrier()` after the first write and after every step, outside the `if`;
- each image of `levels` named by a constant index (below).

An array of storage images may be indexed by a number worked out as the shader runs only if the device has the feature
`shaderStorageImageArrayDynamicIndexing` on. The compiled shader must also declare the capability that goes with it;
the GLSL compiler does not, for this shader. So step k cannot write `levels[k]`: a small function writes level
1, 2 or 3 through a constant index in each of its three branches.

**The contract.** `"pyramid"` makes:

- the image, 256 by 256, `R32_SFLOAT`, 8 levels, storage and sampled;
- a view of each level;
- a sampler, nearest, nearest, clamp to edge;
- a set [[layout]] of a combined image sampler at binding 0 and four storage images at binding 1, for the compute
  stage;
- two sets;
- the pipeline, or `NotSupported` with the first problem of the dispatch's check.

Each frame draws the occluders alone, builds the pyramid between two renderings, then draws
the buildings.

`ImageBuilder`'s `SetMipLevels` ([Lesson 26](lesson:26#step-16), Step 16) gives the image its levels;
`MipLevelCount` ([Lesson 26](lesson:26#step-12), Step 12) would say 9 for 256, and this chain stops one short. A
storage image in a shader is one level, so each level is written through a view of it alone. `ImageView::Create`
([Lesson 48](lesson:48#step-12), Step 12) makes a view of a range of an image someone else owns. The image's own view,
made with it, holds all eight: Steps 11 and 12 read through that one. The first set holds the depth buffer's view in
`SHADER_READ_ONLY_OPTIMAL` and the views of levels 0 to 3 in `GENERAL`. The second holds level 3's view in `GENERAL`
and the views of levels 4 to 7. `ValidateDispatch` and `SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11)
check the larger dispatch and the tree's 256 bytes against `QueryComputeLimits` ([Lesson 55](lesson:55#step-10),
Step 10) before anything is recorded.

| In the frame | Why |
|---|---|
| the first rendering draws the 13 occluders alone | both apps test against the ground and the wall alone (Step 5) |
| the depth buffer to `SHADER_READ_ONLY_OPTIMAL`; the pyramid from `UNDEFINED` to `GENERAL` | the set names those layouts; `GENERAL` lets the second dispatch sample level 3 of the image it writes |
| dispatch 32 by 32 with the first set; `RecordMemoryBarrier`; dispatch 2 by 2 with the second | the barrier ([Lesson 26](lesson:26#step-25), Step 25): the compute stage's storage writes before its sampled reads |
| the pyramid to `SHADER_READ_ONLY_OPTIMAL`; the depth buffer back to its attachment layout | for the pyramid's readers, and for the second rendering |
| a second rendering, begun with `LOAD`, draws the 24 buildings from box 13 | the wall and its depth are still there |

@byhand
Q: `min` in place of `max`, in the first read and the tree?
A: The gate is lost, as Step 2's hole was: every building but the sentry box is culled, and nine checks fail, 3 of 12 (run a01).
Q: A step that takes its own slot and the one to the right only?
A: A row of every two is left out: "Level 2 keeps the gate's top row" and "Level 4 keeps the top of the gate" fail, 10 of 12 (run a23).
Q: A stride of 1 at every step?
A: The tower right of the gate is culled: its check and "Level 6 keeps the gate" fail, 10 of 12 (run a24).
Q: No `barrier()` at all? The barrier inside the `if`?
A: None at all: stage 3 stops, "The tree's steps wait for each other" finds no `OpControlBarrier` (run a21). Inside the `if`, where only the keepers reach it, is undefined behaviour ([Lesson 57](lesson:57#step-3), Step 3). Here every building is culled and nine checks fail (run a22), where Lesson 58, Step 3 measured the same mistake in its tree passing every check.
Q: `levels[k]` with the loop's k?
A: The shader still compiles, to SPIR-V that declares only `OpCapability Shader` (`renders/capability.out`). So it breaks "If the StorageImageArrayDynamicIndexing capability is not declared, and an instruction accesses memory through a storage image, the storage image through which that memory is accessed must be determined by constant integral expressions" (`VUID-StandaloneSpirv-StorageImageArrayDynamicIndexing-10130`). All 12 checks pass and the layer says nothing (run a14): checked only by reading.
Q: The image made with one level? Every level's view a view of level 0?
A: One level: `Setup` stops at `"pyramid"`, `ImageView::Create` refusing the view of level 1, and stage 4 shows exit code 1 (run a32). Every view of level 0: every building is culled and ten checks fail, 2 of 12 (run a33).
Q: The depth buffer left in its attachment layout for the dispatch? The pyramid never moved to `GENERAL`?
A: The first: stage 4 fails on (handles left out) "Cannot use VkImage ...[depth] ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDispatch-imageLayout-00344`) and a hazard (run a13). The second: stage 4 fails at the submission, "expects VkImage ...[pyramid] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED", once for each of the eight levels (run a12).
Q: No barrier between the dispatches? No second dispatch?
A: No barrier: all 12 checks pass and the layer says nothing (run a11). The second reads what the first wrote, so the barrier stays: checked only by reading. No second dispatch: levels 4 to 7 are never written, every building is culled, nine checks fail (run a08).

**Also required.** The device's features gain `ComputeOperations()`; the depth buffer's usage gains sampled. The
sampler's filter matters from Step 11.

**Write** `pyramid.comp`, the step `"pyramid"`, and the frame's new middle.

@nudge
At step 3, which cell of the group keeps a value, and what does it hold afterwards?

@nudge
`WriteImages` takes four image infos for binding 1. What sampler does a storage image need?

@mine

@seen Every stage runs now, and the picture is Step 9's: the pyramid is built, and nothing reads it yet. Five checks
pass: the buildings that must be seen or kept, because every building is still drawn, not because the pyramid is
right. The two of the stripes and the five of the panels wait for Steps 11 to 13.

## Step 11 · The panels: three levels on the picture {quick sim=11}

Two new shaders, `panel.vert` and `panel.frag`, a step of `Setup`, `"panel"`, the option `--first_level`, and one more
draw. Three squares along the bottom of the picture show levels 2, 4 and 6 of the pyramid, each texel's depth as a
brightness: until something reads it, a wrong pyramid looks like a right one. One pixel of the second panel:

```
glm::vec2 pixel(250.5f, 423.5f);                       // a fragment's gl_FragCoord: the check "Level 4 keeps the top of the gate"
glm::vec2 inPanel = pixel - glm::vec2(192.f, 372.f);   // (58.5, 51.5): from the second panel's corner
glm::vec2 coordinate = inPanel / 128.f;                // (0.457, 0.402)
float level = 2.f + 2.f * 1.f;                         // 4: first_level plus twice the panel's number
glm::ivec2 texelOfLevel(coordinate * 16.f);            // (7, 6): level 4 is 16 by 16, covering columns 224 to 255, rows 192 to 223
float depth = 1.f;                                     // the farthest there: the gate, under the lintel
glm::vec3 colour = glm::mix(glm::vec3(0.05f, 0.07f, 0.15f), glm::vec3(1.f, 0.93f, 0.75f),
                            depth * depth * depth * depth);   // (1, 0.93, 0.75): stored as 255, 237, 191
```

**The contract.** `"panel"` returns `InvalidArgument` if `--first_level` is above 3, writes the pyramid's own view and
the sampler at the city set's binding 2, and builds the panel's pipeline. Each frame, after the buildings, it draws 3
vertices with the first level pushed.

`textureLod` ([Lesson 29](lesson:29#step-7), Step 7) takes the level from the shader, not from how fast the coordinate
changes; the sampler's range of levels and its filter still apply (Lesson 29, Step 6). `SamplerBuilder`'s range is the
whole chain unless it is set. One triangle over the whole target, as Lesson 76's map: no vertex buffer, three corners
from `gl_VertexIndex`, and the fragment shader finds its panel from `gl_FragCoord` and discards the pixels in none.
The panel's pipeline uses the city's set, whose [[layout]] gains binding 2, a combined image sampler for the fragment
stage, read in `SHADER_READ_ONLY_OPTIMAL`, the layout Step 10 left the pyramid in. It needs the depth buffer's format
though it tests nothing: it draws inside a rendering that has a depth attachment.

@byhand
Q: The panels read with `texture()`?
A: The GPU chooses the level from how fast the coordinate changes: three checks of the panels fail, "The second panel shows level 4" among them, 9 of 12 (run a30).
Q: The sampler's range of levels set to 0 to 0?
A: Every read is clamped to level 0 ([Lesson 29](lesson:29#step-6), Step 6): the same three fail (run a31).
Q: The filter linear? The mipmap mode linear?
A: Linear filter: a texel is blended with its neighbour, a depth nothing is at, and three checks fail, "The third panel shows whole texels of level 6" among them (run a34). Linear mipmap mode: all 12 pass, because every level asked for is a whole number (run a35); checked only by reading.
Q: The pyramid left in `GENERAL` for its readers?
A: Stage 4 fails on the test's dispatch, "Cannot use VkImage ...[pyramid] ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdDispatch-imageLayout-00344`) (run a16).
Q: The third panel's pixel (382, 452), in a texel whose farthest depth is the wall's, 0.7677: which colour?
A: 0.7677 to the fourth is 0.347: rgb(97, 94, 91), the check "The third panel shows whole texels of level 6".

**Also required.** The panels' places, frame and colours as the README gives them: the checks read (93, 427),
(250, 423), (244, 440), (382, 452) and (400, 452).

**Write** the two shaders, the step `"panel"`, the option, and the draw.

@mine

@seen The three panels: level 2, where the wall, its merlons and the gate can still be told; level 4, 16 texels across;
and level 6, four across. Bright is far. The gate stays bright at every level, because each texel keeps the farthest
depth under it. Ten checks pass; the two of the stripes wait for Step 13.

## Step 12 · The test {think sim=12}

A new shader, `cull.comp`, the lesson's second half, and a step of `Setup`, `"test"`, a dispatch in the frame, and
`Cleanup`. One invocation a building, its verdict, 1 for kept and 0 for culled, into a buffer of 24.

**The maths, whole.** Each corner of the building's box, centre plus or minus each half size, goes through the
camera's matrix and is divided by its w: x and y from -1 to 1, and the depth. Its pixel is `(ndc.xy × 0.5 + 0.5) ×
512`. The rectangle is the least and the greatest pixel of the eight. The building's **nearest depth** is the least of
the eight depths, because the question is whether any of it can be in front of what is there.

A texel of level 0 is two pixels wide: the rectangle's first and last texels are its pixels over 2, rounded down. They
are kept from 0 to 255, since a box may reach past the picture's edge. A texel of level l is the texel of level 0
shifted right by l. The level is the finest at which the last texel, shifted, is at most one more than the first,
across and down: the rectangle then touches at most 2 by 2 texels (Step 3). At level 7 the pyramid is 2 by 2, so the
search always ends. The farthest of every texel the rectangle touches there, read with `texelFetch` through the
pyramid's own view, is the farthest depth anywhere under it. Reading only the first would miss what the others take
in (Step 3's object C). The building is
culled when its nearest depth is greater than that farthest: behind everything there.

Building 11, the house right of the gate, worked on the CPU with the same arithmetic (`renders/versus.out` has every
building):

```
glm::vec2 low(400.11f, 236.04f), high(473.10f, 310.90f);   // building 11's rectangle in pixels, from its eight corners
float nearest = 0.8926f;                                    // the least of the eight depths
glm::ivec2 first = glm::clamp(glm::ivec2(glm::floor(low / 2.f)), glm::ivec2(0), glm::ivec2(255));    // (200, 118)
glm::ivec2 last = glm::clamp(glm::ivec2(glm::floor(high / 2.f)), glm::ivec2(0), glm::ivec2(255));    // (236, 155)
int level = 0;
while ((last.x >> level) - (first.x >> level) > 1 || (last.y >> level) - (first.y >> level) > 1)
    ++level;                                                // 5: texels (6, 3) to (7, 4), each 64 pixels wide
float farthest = 0.7677f;                                   // all four hold the wall alone
bool culled = nearest > farthest;                           // true: behind everything there
```

@question 6 0
**Building 1's level.** The hall's rectangle is (88.1, 230.2) to (175.1, 327.0). At which level does it span at most
two texels each way?
@hint
Its texels of level 0 are (44, 115) to (87, 163). Try level 5, in y.
@worked
At level 5: 87 >> 5 = 2, 44 >> 5 = 1, across 1; 163 >> 5 = 5, 115 >> 5 = 3, down 2: too many. At level 6: across
1 - 0, down 2 - 1: level 6, texels (0, 1) to (1, 2), each 128 pixels wide. They take in the sky above the wall, so the
hall, hidden, is kept.
@end

@question 4 0
**The shed.** Building 18's rectangle is (8.6, 265.8) to (37.1, 293.3). Its level?
@hint
Its texels of level 0 are (4, 132) to (18, 146).
@worked
At level 3: 18 >> 3 = 2 and 4 >> 3 = 0, too far apart. At level 4: 1 - 0 and 9 - 8: level 4, texels 32 pixels wide,
all wall: culled, the check "A small shed far behind is culled at a finer level".
@end

@question 8 0
**The idle invocations.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds 24 buildings in groups of 16.
How many invocations have no building?
@hint
How many groups, then how many invocations?
@worked
2 groups, 32 invocations: 32 - 24 = 8, numbers 24 to 31, each of which must return before it reads a box.
@end

**Write** `cull.comp` as the README declares it: local size 16; `Boxes` at binding 0, `Verdicts`, an array of `uint`, at
binding 1, `pyramid`, a `sampler2D`, at binding 2; the matrix as a push constant. Its edge cases:

- an invocation of 24 or more returns;
- the building is box 13 plus its number;
- the nearest corner's depth, not the farthest;
- the texels kept from 0 to 255;
- the finest level of two texels, never one;
- every texel from the first to the last, both included;
- culled only when the nearest depth is greater than the farthest.

**The contract.** `"test"` makes a host-visible buffer of 24 zeros with storage usage, writes it at the city set's
binding 1, works out the groups with `DispatchFor`, and builds the compute pipeline. Each frame, after the pyramid, it
dispatches the test, then records two barriers. `Cleanup` logs `the pyramid kept K of 24 buildings; culled: ...`.

The city set's [[layout]] grows: bindings 0 and 1 storage buffers for the vertex and compute stages, binding 2 for the
compute stage too. After the dispatch, `RecordMemoryBarrier` from the compute stage's storage writes to the vertex
shader's storage reads, for Step 13, and `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) for the
CPU. `Cleanup` runs after the last frame, with the device idle: if a frame has run, it invalidates the buffer, copies
the 24 from its mapping, and logs them.

@byhand
Q: Every building tested at the top level?
A: Nothing is culled: the two checks of the stripes fail, 10 of 12 (run a02).
Q: The level where the rectangle spans one texel, not two?
A: A rectangle that crosses the middle of the picture spans two texels at every level up to 7. So the search goes on to level 8, which the image does not have. Of the 24, 19 are tested there, and every one is culled on this GPU. The other five, 3, 5, 16, 18 and 23, are tested at levels 5 and 6, and 5, 16 and 18, all hidden, are culled: 22 in all, and four checks fail (run a05).
Q: Level 0 with every texel under the rectangle?
A: Exact, hundreds of reads: "A hidden hall the pyramid cannot prove hidden is kept" fails; its ten culled are App B's ten hidden (run a06).
Q: The first texel alone?
A: Building 8, seen through the gate, is culled: its first texel at level 5 is all wall. Its check fails, 11 of 12 (run a03).
Q: The comparison turned round? The farthest corner's depth?
A: Turned round: every verdict is the opposite one, six checks fail (run a04). The farthest corner: every verdict here is the same, because no building of this scene stands across the wall (run a07); checked only by reading.
Q: One group in place of `DispatchFor`'s two? No barrier to the vertex shader?
A: One group: buildings 16 to 23 keep the 0 their verdicts were made with, and the sentry box and the palace fail, 10 of 12 (run a17). No barrier: stage 4 fails on "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer ...[verdicts], which was previously written by vkCmdDispatch." (run a15).

**Also required.** The return past the last building. Without it, invocations 24 to 31 read boxes and write verdicts
that are not there. No run here left it out: checked only by reading.

**Write** `cull.comp`, the step `"test"`, the dispatch with its barriers, and `Cleanup`.

@nudge
Corner c of 8: which bit of c could choose plus or minus along x, which along y, which along z?

@nudge
The loops over the texels: what comparison makes sure the last texel is read too?

@mine

@seen The picture is Step 11's: the verdicts are in their buffer, and no draw reads them yet. The app's log has them.
The finished app logged `the pyramid kept 18 of 24 buildings; culled: 5 6 10 11 16 18` (`renders/versus.out`), the
model's answer in Step 5.

## Step 13 · Kept, and culled as stripes {quick sim=13}

The buildings drawn by their verdicts: the culled ones first, as red stripes with no depth test, so they show through
the wall; then the kept ones, with the depth test, as before. A building the test culls is one the wall hides: left
out, the picture would not change, and no verdict could be seen. Stripes make a wrongly culled building obvious. Two
pixels:

```
glm::vec2 pixel(446.5f, 250.5f);                    // "A house behind the wall is culled": building 11's place
float along = std::fmod(pixel.x + pixel.y, 8.f);    // 1: below 3, a stripe, drawn (0.93, 0.18, 0.14): 237, 46, 36
glm::vec2 other(448.5f, 250.5f);
float next = std::fmod(other.x + other.y, 8.f);     // 3: not below 3, discarded: the wall shows between the stripes
glm::vec4 away(0.f, 0.f, 2.f, 1.f);                 // a vertex of a building not in this draw: depth 2, beyond the far plane's 1
```

**The contract.** The mode in `Draw` now means 0, every box asked for; 1, only the kept buildings; 2, only the culled
ones, as stripes. The second rendering draws the 24 buildings with a second pipeline, no depth test and no depth write,
in mode 2, then with the scene's in mode 1, then the panels.

The vertex shader reads the verdicts at binding 1, which Step 12's [[layout]] gave the vertex stage and Step 12's
barrier
made safe to read. A building of the other kind gets a position beyond the far plane for every vertex, so all its
triangles are clipped away ([Lesson 24](lesson:24#step-2), Step 2). A renderer would let the test write the draws
themselves, as Lesson 85's culling did; here the picture is the point. The scene's pipeline becomes a small function of
whether the depth is tested, called twice. The stripes are the README's: where `mod(x + y, 8)` of `gl_FragCoord` is
below 3, the stripes' colour; elsewhere `discard`.

@byhand
Q: Why draw the stripes before the kept buildings?
A: A kept building in front covers the stripes of a culled one behind it. No check reads such a pixel in this scene: checked only by reading.
Q: The stripes drawn with the depth test on?
A: The wall hides them. "A house behind the wall is culled" and "A small shed far behind is culled at a finer level" read a stripe's pixel through the wall at (446, 250) and (16, 280); they would read the wall. No run here made the mistake: checked only by reading.

**Also required.** A building drawn in exactly one of the two draws, by its verdict. Every check of a verdict reads a
culled building's stripe, a kept one's colour, or the wall where a kept, hidden building would have stripes.

**Write** the verdicts' read in `scene.vert`, the stripes in `scene.frag`, the second pipeline, and the two draws.

@mine

@seen

## Step 14 · App B: the app, and the same sky {quick sim=14}

App B shares App A's scene, not its code: its folder starts empty, and its class has its own name, `Apps::Lookout`.
This step is Step 8's again: a device that can draw, and each frame the target cleared to the sky.

```
Colour sky = Colour::FromHex(0x1B2440);   // the same sky: stored as 27, 36, 64
```

**The contract.** `Apps::Lookout` makes, in one step `"device"`, a device that can draw. Each frame clears the target to
`1B2440`, leaves it in `FinalLayout()`, and submits once.

App B's `expected.spec` has no `shader` line: stage 3 has nothing to check, and `RunApps` runs the app from this step
on. Every step of App B shows a picture.

**Also required.** `Source/Lookout.hpp`, `Source/Lookout.cpp`, and `main.cpp` that only runs the class.

**Write** it again rather than copy Step 8: it is short, and the second time shows what you remember.

@mine

@seen All five stages run: the framework and the app build, there is no shader to check, the app runs, and its picture
is the sky. None of the nine checks passes.

## Step 15 · The city again, in grey {think sim=15}

Two steps of `Setup`, `"city"` and `"scene"`, two shaders, and a frame that draws every box with the depth test. The
scene is App A's, box for box, but the buildings are grey, `(0.6, 0.6, 0.6)`, the colour of a building no query has
answered for yet. A building's colour here is a measurement, so nothing is drawn over it: no windows, only the light.
The sentry box's front face:

```
glm::vec3 sun(-0.4f, 0.8f, 0.45f);                                    // the README's, towards the light
glm::vec3 front(0.f, 0.f, 1.f);                                       // the normal of a face turned to the eye
float light = 0.55f + 0.45f * std::max(glm::dot(front, sun), 0.f);    // 0.7525
glm::vec3 blue = Colour::FromHex(0x3C6FB0).AsVec3() * light;          // (0.177, 0.328, 0.519): stored as 45, 84, 132
```

**The contract.** `"city"` refuses the target and the wall as Step 9 does, keeps the 37 boxes in a vector member, the
buildings in grey, and makes the three buffers and the matrix. `"scene"` makes the depth image, a set of the boxes at
binding 0 for the vertex stage, and the pipeline, front face counter-clockwise, cull mode back. Each frame draws all 37.

From Step 16 on, this app changes the buildings' colours every frame, so the vector of boxes stays a member and the
buffer is written again from it. A query will count a building's samples: with both faces of a box drawn, every pixel
of it would be counted twice. `Common/Shapes.hpp` says a mesh's triangles are counter-clockwise seen from outside, so
with the front face counter-clockwise and back faces culled ([Lesson 21](lesson:21#step-17), Step 17), each pixel of a
box is drawn once.

@byhand
Q: Both faces drawn: what does the sentry box count in its two queries?
A: Each pixel of it is drawn twice, by a front face and by a back face, so both counts double: 2 × 5238 = 10476 each, by arithmetic. The share is the same, so no check sees it: checked only by reading. With the back faces culled it counts 5238 in both (`renders/versus.out`), the model's count of its pixels.
Q: Which check passes at this step?
A: "A building that is seen has no stripes": it reads the wall's own colour at (390, 201), and nothing draws stripes yet.

**Also required.** The scene as the README gives it, the buildings `(0.6, 0.6, 0.6)`: grey is what "The tower itself
is drawn in its heat" reads when no count was ever read. The depth cleared to 1, tested `LESS` and written: Step 16's
probes are tested against it.

**Write** the two steps, the two shaders, and the frame's rendering.

@nudge
Write Step 9 again from memory, then list what differs: what is a member now, and which two pipeline calls are new?

@mine

@seen The wall, and a grey city behind it. One check passes: "A building that is seen has no stripes".

## Step 16 · The queries, and the heat {think sim=16}

A step of `Setup`, `"queries"`, the option `--threshold`, a function that reads the counts, and a frame that counts.
Each frame, after the occluders, every building is drawn twice, each draw inside a query of its own: tested against the
depth, and not tested. At the start of the next frame the app reads the 48 counts and colours each building by its
share seen. Building 17, the faint tower:

```
std::optional<uint64_t> seen = 411, all = 7528;              // query 34 and query 35: 2 × 17 and 2 × 17 + 1
bool visible = IsVisible(seen, 1);                           // true: 411 is not below the threshold, 1
float share = float(*seen) / float(*all);                    // 0.0546: about a twentieth of it is seen
glm::vec3 violet(0.38f, 0.12f, 0.50f), orange(0.95f, 0.45f, 0.15f);
glm::vec3 heat = glm::mix(violet, orange, share / 0.5f);     // (0.442, 0.156, 0.462): stored as 113, 40, 118
bool none = IsVisible(std::optional<uint64_t>(0), 1);        // false: 0 samples seen, hidden
```

**The contract.** `"queries"` makes a pool of 48 occlusion queries and two pipelines that write nothing, one tested,
one not. Each frame from frame 1 first reads the counts, colours each building, and writes the colours. Then it resets
the pool before the rendering. There it brackets building b's tested draw with query 2b and its untested one with
query 2b + 1, both `PRECISE`.

An occlusion query counts the samples of its draws that pass the depth test ([Lesson 81](lesson:81#step-2), Step 2).
`QueryPool::CreateOcclusion` ([Lesson 81](lesson:81#step-8), Step 8) makes the pool. `Reset`, `Begin`, `End` and
`Read` are Lesson 81's Step 10. A query is reset outside the rendering before it is begun. `Read` returns each query's
values, or nothing when it is not available, without waiting. Frame k reads before it records anything:
frame k - 1 recorded the queries, and the framework has waited for its fence. Frame 0 reads nothing: its buildings
stay grey. Without `PRECISE` a query promises only zero or not zero; with it, the device must be made with
`occlusionQueryPrecise` ([Lesson 81](lesson:81#step-4), Step 4). `IsVisible` ([Lesson 81](lesson:81#step-9), Step 9) of
the count and `--threshold` decides hidden: a hidden building is cold blue, `(0.16, 0.30, 0.48)`; a seen one, the heat
of its share; one with no answer, grey. `Buffer::Write` ([Lesson 15](lesson:15#step-15), Step 15) writes the vector of
boxes into the buffer again: no frame is running then.

A probe writes nothing: no colour (a colour write mask of 0, [Lesson 21](lesson:21#step-15), Step 15) and no depth.
If a probe wrote depth, a building probed later would be tested against the buildings probed before it, and the answer
would depend on the order of the draws. So the scene's pipeline becomes a function of three switches: the depth test,
the depth write, the colour write.

@figure counts

| Share seen | `Heat` | Stored |
|---|---|---|
| 0.0546 (building 17) | violet towards orange, by 0.109 | 113, 40, 118 |
| 0.2312 (building 4) | violet towards orange, by 0.462 | 164, 70, 86 |
| 1 (building 23) | pale yellow | 255, 242, 153 |

@byhand
Q: The probe not tested? The second query's draw tested too? The share as all over seen?
A: Not tested: both count everything, every building is pale yellow, seven checks fail (run b01). Both tested: both count the samples seen, every seen building is pale yellow, four fail (run b19). Upside down: a share above 1 is drawn as 1, the same four fail (run b13).
Q: Both draws inside the first query?
A: The second query counts nothing, no share can be worked out, no building is hidden: eight checks fail, 1 of 9 (run b20).
Q: The probe writing depth?
A: The palace, behind every other building, counts fewer samples: its tile, the faint tower's and the tower's own colour fail, 6 of 9 (run b02).
Q: No `PRECISE`? `PRECISE` without the feature?
A: Without: all nine pass, the course's GPU counts exactly either way (run b10); checked only by reading. Without the feature: stage 4 fails, the layer reporting `Begin` ten times, its limit, "flags includes VK_QUERY_CONTROL_PRECISE_BIT, but occlusionQueryPrecise feature was not enabled" (`VUID-vkCmdBeginQuery-queryType-00800`) (run b11).
Q: No reset?
A: Stage 4 fails: the layer reports `Begin` ten times, "query not reset. After query pool creation, each query must be reset (with vkCmdResetQueryPool or vkResetQueryPool) before it is used. Queries must also be reset between uses." (`VUID-vkCmdBeginQuery-None-00807`) (run b12).
Q: Never read? Worked out and never written?
A: Every building stays grey, five checks fail, 4 of 9, both ways (runs b17 and b18).
Q: `--threshold 500`?
A: 411 is below it: the faint tower's tile is cold blue, "A tower barely above the wall is seen, faintly" fails alone (run b16).

**Also required.** The colours as the README gives them: the checks read the tiles, Step 17's, to within 3. The log
lines `frame K: the queries saw S of 24 buildings; hidden: ...` and every building's two counts.

**Write** the step `"queries"`, the option, `Heat`, the read, and the frame's counting.

@details Need a reminder? `std::optional`
`std::optional<T>` holds a `T` or nothing. `if (x)` asks which; `*x` is the value. `Read()` gives one for each query:
nothing when that query has no answer yet.
@end

@nudge
Frame 0 has no counts to read. What must `ExecuteIteration` ask before it reads?

@nudge
`SetColorWriteMask` names an attachment. Which call must come first, so that attachment exists?

@mine

@seen The towers above the wall and the buildings through the gate, each in its heat: frame 1 shows what frame 0's
queries counted. The hidden buildings are cold blue, and hidden. Two checks pass: the tower's colour and the wall where
no stripe is.

## Step 17 · The heat map {quick sim=17}

Two new shaders, `tile.vert` and `tile.frag`, a step of `Setup`, `"tiles"`, and two more draws. On a building the heat
is dimmed by the light and partly behind the wall; a flat tile shows the colour itself, where a check, and you, can
read the share. Tile 11:

```
uint32_t tile = 11;                                                // gl_InstanceIndex: building 11's tile
glm::vec2 origin(68.f + 64.f * (tile % 6), 376.f + 32.f * (tile / 6));   // (388, 408): column 5, row 1
glm::vec2 corner = origin + glm::vec2(1.f, 1.f) * glm::vec2(56.f, 24.f); // (444, 432): its far corner
glm::vec2 clip = corner / 256.f - 1.f;                             // (0.734, 0.6875): gl_Position's x and y
```

**The contract.** `"tiles"` builds a pipeline of the two tile shaders, no culling, no depth test, no depth write, the
set's [[layout]]. Each frame, after the buildings, it draws 6 vertices from [[instance]] 24, the board, then 6 vertices
of 24 [[instances]] from [[instance]] 0, the tiles.

As the panels of Step 11 needed no vertices: six corners from `gl_VertexIndex`, two triangles, and the rectangle from
`gl_InstanceIndex` ([Lesson 08](lesson:8#step-2), Step 2). Tile b: column b % 6, row b / 6, 56 by 24 pixels, in
box 13 + b's colour as stored, without the light. Instance 24 is the board, the README's (60, 368) to (452, 504): 392
by 136, 8 pixels round the tiles. A pixel p of a 512 target is at `p / 256 - 1` in x and in y.

@byhand
Q: Which tile does the check at (416, 452) read?
A: (416 - 68) / 64 = 5.44, column 5; (452 - 376) / 32 = 2.375, row 2: tile 2 × 6 + 5 = 17, the faint tower, rgb(113, 40, 118).
Q: The board drawn after the tiles?
A: It covers them. The checks read the tiles' middles; not measured that way round.

**Also required.** The tile's vertex shader reads the same buffer as the scene's: the set and its [[layout]] are Step
15's, unchanged.

**Write** the two shaders, the step `"tiles"`, and the two draws.

@mine

@seen The heat map: 14 tiles from violet to pale yellow, and 10 in cold blue, the hidden buildings'. Six checks pass.
Three remain: a hidden building's tile must not be drawn, and the two of the stripes.

## Step 18 · The GPU decides: predicates and conditions {think sim=18}

A step of `Setup`, `"predicates"`, and the frame's last form. The CPU has a building's count a frame late; the GPU has
it as soon as the query has run. `vkCmdCopyQueryPoolResults` copies it into a buffer, and a draw inside
`vkCmdBeginConditionalRenderingEXT` runs only if the 32-bit value there is not 0 ([Lesson 84](lesson:84#step-1), Step
1). One buffer of 24 predicates, building b's 4b bytes in:

```
VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
VkDeviceSize size = 24 * 4;                                      // 96 bytes: 24 values of 32 bits
std::vector<std::string> fine = ValidatePredicate(usage, size, 17 * 4, true);   // empty: building 17's, at byte 68
std::vector<std::string> bad = ValidatePredicate(VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT, size, 68, true);
                                                                 // one problem: the copy needs transfer destination usage
```

**The contract.** `"predicates"` checks every building's place with `ValidatePredicate`, returns `InvalidArgument` with
the first problem, makes the buffer, and loads the commands. Each frame ends the rendering after the probes and copies
each count seen into its predicate. A second rendering draws:

- each building's stripes inside its condition inverted;
- the building inside its condition;
- the board;
- each tile inside its condition.

`ValidatePredicate` ([Lesson 84](lesson:84#step-8), Step 8) is asked before the buffer is made, with the copy named.
The two commands are an extension's, `VK_EXT_conditional_rendering`, and the barrier to the condition's read needs its
`conditionalRendering` feature ([Lesson 84](lesson:84#step-4), Step 4): both asked of the `DeviceFeatureSet`.
`ConditionalRendering::Load` ([Lesson 84](lesson:84#step-9), Step 9) gives the two commands, or `FeatureUnsupported`.
`RecordPredicateFromOcclusion` ([Lesson 84](lesson:84#step-10), Step 10) records the copy of one query's count as 32
bits, waiting for it on the GPU, and the barrier from the copy's write to the condition's read. A copy is not a command
of a rendering, so the rendering that held the probes ends first, and a second one, begun with `LOAD`, keeps the wall
and its depth. The stripes are a fourth pipeline of the scene's: no depth test, no depth write, colour written. The
fragment shader draws them in mode 1, as App A's did in its mode 2, in pale blue `(0.30, 0.70, 0.95)`.

The stripes and the missing tile are how the picture shows what the GPU decided: a skipped draw of a hidden building
changes no pixel by itself. The GPU skips a hidden building's vertices and fragments; the CPU still records its draw
every frame, because the decision is made after recording.

@byhand
Q: The predicates made without transfer destination usage?
A: The app's own `ValidatePredicate` stops `Setup`, exit code 1 (run b36).
Q: Every count copied to offset 0?
A: Stage 4 fails on a hazard: "WRITE_AFTER_WRITE hazard detected. vkCmdCopyQueryPoolResults writes to dstBuffer ...[predicates], which was previously written by another vkCmdCopyQueryPoolResults command." (run b32).
Q: The device without the extension? With it, without the feature?
A: Without the extension: the layer reports the buffer's usage, "requires the extensions VK_EXT_conditional_rendering" (`VUID-VkBufferCreateInfo-None-09499`), and the framework's messenger lets the call through. Then `Load` stops `Setup` with `FeatureUnsupported`, "the device was made without VK_EXT_conditional_rendering" (run b34). Without the feature: the layer reports the copies' barrier ten times, "dstStageMask includes VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT when the device does not have conditionalRendering feature enabled" (`VUID-VkMemoryBarrier2-dstStageMask-03931`) (run b35).
Q: The copies recorded before the first rendering ended? No copy at all?
A: Inside: stage 4 fails, "It is invalid to issue this call inside an active render pass instance begun with vkCmdBeginRendering" (`VUID-vkCmdCopyQueryPoolResults-renderpass`), with the barriers' errors. The layer reported 40 (run b37). No copy: the predicates hold what the buffer's memory held, 0 on this GPU. Every building is skipped and striped, six checks fail (run b33).
Q: The tiles outside any condition? The stripes' condition not inverted? The buildings outside any condition?
A: Tiles: the hidden buildings' tiles are drawn, cold blue, "A hidden building's tile is not drawn" fails alone (run b30). Not inverted: the stripes fall on the seen buildings, the three checks of the stripes fail (run b31). Buildings: all nine pass (run b38); the wall hides them either way. That condition saves the GPU's work, not a pixel: checked only by reading.

**Also required.** Every `Begin` with its `End` inside the same rendering: "If conditional rendering was made active
within a subpass it must be ended in the same subpass" (`VUID-vkCmdEndConditionalRenderingEXT-None-01987`), and a
rendering begun with `vkCmdBeginRendering` is one. No run here broke it: checked only by reading.

**Write** the step `"predicates"`, the stripes in `scene.frag`, and the frame's two renderings.

@nudge
Which commands of this frame may not be inside a rendering, and where do they go?

@nudge
The stripes of a hidden building are drawn when its predicate is 0. Which argument of `Begin` says so?

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 86
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 86a window` and `RunApps.bat 86b window`;
both finished apps ran so here, each capture checked against its spec, with nothing from the validation layer
(`renders/window.out`):

@terminal renders/window.out

The expected colours of both [[specs]] are the reference apps' on this GPU. Every check reads a flat colour, to within 3
of 255, at a pixel chosen away from an edge. A GPU that puts an edge of a box one pixel elsewhere should still pass,
but no other GPU was tried.

Then play. App A: `--wall 9`, and `--wall 3.5`; `--first_level 0`, where the first panel is level 0 itself. App B:
`--wall 9` beside App A's, `--threshold 1000`, and `--frames 1`, where no query has answered yet. Its log has no
`frame` line. Each of these was run here on the finished apps (`renders/options.out`): no error, and an option out of
its range refused with `InvalidArgument`.

@box At work
A renderer builds the pyramid from the depth it has: often last frame's, [[moved]] to this frame's camera, or this
frame's after drawing what was visible last frame. It then tests everything else against the pyramid and draws what
passes. The single pass that makes several levels through shared memory is how AMD's FidelityFX Single Pass
Downsampler makes a whole chain in one dispatch. The test is usually a part of the culling shader of Lesson 85, after
the frustum's planes, and its verdict goes into the draw's count, not into a vertex shader. With reverse-Z (Lesson 43),
1 is near and the farthest of four is the smallest: the same pyramid with `min`. Occlusion queries are older and exact;
engines keep them for a few large things whose answer may come a frame late, and for measuring, as App B does, how
much of something is seen.
@end

# Where this shows up next

- [Lesson 87](lesson:87) is transform feedback: the vertices a draw makes, written into a buffer as the GPU makes
  them.
