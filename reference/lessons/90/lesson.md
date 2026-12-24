lesson: 90
title: Mesh and task shaders
emoji: 🔺
kind: Shader
shape: 4
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 89, about ten minutes. A colleague's launch for 2500 meshlets leaves 332 of them undrawn.
Before you open a hint, say how wide each row of the launch `SplitGroupCount` makes is, and where that width comes from
in the shader.

@fixit 89a

# Before you start

@outcome
Two apps in which nothing drawn exists before the frame runs, on your framework, and `RunApps` checks both.
App A is a bunny of eleven spheres, cut into 198 meshlets. A task shader tests each meshlet against the [[view]] and
launches a mesh workgroup only for those worth drawing. The mesh shader writes each one's vertices and triangles,
every triangle in a colour of its own. App B is a meadow of 81 920 plots in the wind: a task shader decides how much
detail each plot is worth at its distance, and a mesh shader makes every blade of grass. Measured first, on the
course's GPU:

- sixteen meshlets culled by one task workgroup;
- a mesh shader that takes its slot for its meshlet;
- a launch of every meshlet, not of the survivors;
- each [[barrier]] left out, five runs each.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A task shader decides {background}

Lesson 89's mesh pipeline had a mesh workgroup for every meshlet, launched by `vkCmdDrawMeshTasksEXT`. With a task
stage, the call launches task workgroups instead, and each task workgroup launches mesh workgroups itself:
`EmitMeshTasksEXT(x, y, z)`, called once, by every invocation, with the same count. Before it, the task shader writes a
payload, a `taskPayloadSharedEXT` variable that every mesh workgroup it launches can read. So a task workgroup can test
its meshlets, as Lesson 85's compute shader tested objects. It can put the survivors' numbers in the payload and
launch one mesh workgroup for each: mesh workgroup k draws the meshlet in slot k.

@figure task

The survivors are counted in shared memory, a slot each from `atomicAdd`, as Lesson 85 counted on the GPU. The count is
read by every invocation at the launch, so the workgroup's invocations must all have counted first: a [[barrier]],
GLSL's `barrier()`, as [Lesson 57](lesson:57) used it for shared memory.

## Step 2 · Measured: sixteen meshlets, one task workgroup {background}

Sixteen meshlets, each a [[quad]] inset in its cell of a 4 by 4 grid, its red channel its number plus 1. One task
workgroup of 16 invocations tests each meshlet's bounds, a circle of radius 0.2, against the region from -0.5 to 0.5
(`renders/measure90.cpp`, run by `renders/make.py`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-12

It ran on the course's GPU (lavapipe: llvmpipe, a software GPU, Vulkan 1.4.318) with the validation layer 1.4.357,
which the last line of `renders/make.out` names. The program's own messenger hears the layer's errors and nothing
else, so "the layer: nothing" means that the layer reported no error.

@figure grid

The four in the centre were kept and drawn, one mesh workgroup each. A mesh shader that took its workgroup's number,
the slot, as its meshlet drew meshlets 0 to 3: four mesh workgroups ran, as the culling said, and drew the wrong four. A
task shader that launched 16 mesh workgroups, not one a survivor, drew meshlet 0 as well: slots 4 to 15 of the payload
were never written, and those workgroups drew meshlet 0. The layer reported no error for either.

## Step 3 · Measured: the barriers {background}

Each [[barrier]] left out, five runs each; then the count set to 0 by every invocation instead of one, without the
[[barrier]] after it and with it:

@terminal renders/make.out 13-41

On the course's GPU, subgroups are 8 invocations (case 1). Without the [[barrier]] before the launch, the count was
read as 2 in every run. Meshlets 5 and 6 are tested by the first 8 invocations, 9 and 10 by the second 8, which had
not counted yet when the count was read. Without the [[barrier]] after the count was set to 0, every run was right.
With every invocation setting it to 0 and no [[barrier]] after it, 9 and 10 were drawn and 5 and 6 lost, every run.
The second 8 set the count back to 0 after the first 8 had counted 5 and 6. With every invocation setting it and the
[[barrier]] kept, every run was right: the [[barrier]] after the 0 is what keeps a late 0 from wiping a count. The layer
reported no error for any of them.

Each missing [[barrier]] leaves a race: two invocations touch the count with nothing to order them, and Vulkan leaves
the result undefined. What a GPU does then depends on how it runs a workgroup's invocations. Every run here came out as
if this one ran the 8 that hold invocation 0 first (the order itself was not observed). That would be why one
invocation setting the 0 with no [[barrier]] after it came out right in every run. App A's task shader has 32
invocations, four subgroups of 8, and the same two [[barriers]]; Step 5 leaves each out of the finished app, and then
[[moves]] the 0 to the last invocation. A run that comes out right says nothing of the next GPU: both [[barriers]] stay.

## Step 4 · Two apps: a bunny in meshlets, a meadow of blades {background}

Steps 2 and 3 launched sixteen [[quads]]. The two apps launch real work, and neither has a vertex buffer: everything
they draw is made by a mesh workgroup while the frame runs.

**App A, a bunny of spheres.** Eleven spheres make a bunny that looks in at the right edge of the picture, its back
past the edge. Each sphere is cut as `Common::MakeSphere` cuts one (`Common/Shapes.hpp`): 24 squares round and 12 from
pole to pole. A meshlet is a block of 4 by 4 of those squares, so a sphere is 18 meshlets and the bunny 198, each of 25
vertices and at most 32 triangles:

@figure meshlets

A task workgroup here has 32 invocations and tests 32 meshlets, so one draw launches 7 task workgroups: 224
invocations for 198 meshlets, the last 26 with nothing to test. Each invocation puts a sphere round its meshlet and
asks whether that sphere reaches into the [[view]]; the workgroup counts the meshlets it keeps, as in Step 1, and
launches that many mesh workgroups. A mesh workgroup writes its meshlet: 25 vertices, its triangles, and for each
triangle a colour of its own, the meshlet's tint in the light that triangle's facet gets. That colour cannot go through
the vertices, for a reason Step 9 shows with numbers; a mesh shader has outputs that belong to the triangle instead.

What is culled is, by its nature, not in the picture. So each mesh workgroup also lights one cell of a map in the
corner, its meshlet's: a row for each task workgroup, a cell for each meshlet. The cell's colour says how many mesh
workgroups its task workgroup launched, from a dull blue for few to amber for all 32. That colour tells culling in the
task shader from launching every meshlet and throwing some away later. The finished [[reference]] app, from its log
and its picture (`renders/appvariants.out`, of which more in Step 5):

@terminal renders/appvariants.out 1-18

157 of the 198 meshlets are kept. The fifth task workgroup keeps 16 of its 32 and culls the tail's; the seventh, whose
six meshlets are the last of the hind foot, keeps none and launches nothing.

**App B, a meadow in the wind.** A field of 320 by 256 plots of grass, each half a metre square: 81 920 plots, 160 m by
128 m, seen from the middle of its south edge. One task workgroup is one plot. It asks whether the plot is in the
[[view]] (App A's test), then how far away it is, because a blade 40 m away is narrower than a pixel and does not need
seven vertices:

@figure field

A plot's task workgroup launches 4, 2 or 1 mesh workgroups by that level of detail. Each mesh workgroup makes 16
blades out of nothing but the plot's number. A hash of the number gives every blade its place, its height and its
shade, the same every frame. Past 56 m a plot is one mesh workgroup that makes the ground and no grass; outside the
[[view]] it launches nothing. The wind is a gust that crosses the field, a wave of the place and the time, and
the time comes from a uniform buffer the app writes every frame ([Lesson 30](lesson:30)). A map in the corner, one
pixel for every second plot each way, shows each plot's level.

81 920 task workgroups are more than one [[axis]] of a launch holds (Lesson 89, Step 2). So `SplitGroupCount`
(Lesson 89, Step 9) spreads them over two rows (Step 17), and each workgroup makes its plot's number from its place in
both. The [[reference]] app's log and three of its picture's regions, which Step 5 explains:

@terminal renders/appvariants.out 572-581

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357. The mistakes are `renders/variants/*.patch`; every line of what was said is in
`renders/appvariants.out`. Four of App A's changes are races between a workgroup's invocations, and one of App B's is
a race with the GPU itself. Each of those five was run five times, and every run that left a picture had it put to the
same checks.

A crash shows in `RunApps` as an exit code: -1073741819 is 0xC0000005, an access violation, a read or a write of
memory the program does not own.

@details Deeper: every run, by lesson
| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 90 | the mesh shader takes its workgroup's number, a slot, as its meshlet | stage 5, 3 of 7 | every workgroup's mesh workgroups draw meshlets 0 to 31, the body's and the haunch's: no head, and only the map's first row lit |
| a02 | 90 | the task shader launches 32, not its count | stage 5, 6 of 7 | the same picture; meshlet 130's cell in the colour of a full launch |
| a03 | 90 | every meshlet kept, none tested | stage 5, 5 of 7 | all 198 cells lit, the tail's too |
| a04 | 90 | a meshlet's centre tested, its radius ignored | stage 5, 5 of 7 | 141 kept, not 157: meshlet 0 gone from the picture's edge |
| a05 | 90 | every meshlet launched, then culled in the mesh shader, with an empty mesh | stage 5, 6 of 7 | the same 157 cells lit, every one in the colour of a full launch |
| a06 | 90 | no [[barrier]] before the launch | stage 5, 3 of 7, in each of five runs | each workgroup launches what its first 8 invocations kept: 46 cells |
| a07 | 90 | no [[barrier]] after the count is set to 0 | passes, 7 of 7, in each of five runs | none |
| a08 | 90 | no [[barrier]] at all | stage 3 | "The workgroup waits before the count is read" |
| a09 | 90 | the count set to 0 by every invocation, no [[barrier]] after it | stage 5, 2 of 7, in each of five runs | each workgroup launches what its last 8 invocations kept: 29 cells |
| a10 | 90 | the count set to 0 by invocation 31, no [[barrier]] after it | stage 4 | a crash, exit code -1073741819, in four of five runs; the other drew a09's 29 cells |
| a11 | 90 | the slot from a plain addition, not `atomicAdd` | stage 3 | "Each meshlet kept takes a slot of its own" |
| a12 | 90 | the task shader never calls `EmitMeshTasksEXT` | stage 3 | "The task shader launches the mesh workgroups" |
| a13 | 90 | the invocation's number alone taken as the meshlet | stage 5, 3 of 7 | every workgroup tests meshlets 0 to 31: 26 cells, all in the first row |
| a15 | 90 | the device without `taskShader` | stage 4 | a validation error at the pipeline |
| a16 | 90 | the mesh shader never calls `SetMeshOutputsEXT` | stage 5, 2 of 7 | nothing drawn |
| a17 | 90 | `SetMeshOutputsEXT` told 32 triangles for every block | passes, 7 of 7 | none |
| a34 | 90 | the pipeline made without the depth test | passes, 7 of 7 | none |
| a14 | 89 | no test against the count of meshlets | stage 5, 6 of 7 | a cell lit past the last meshlet, number 207's |
| a20 | 89 | `maintenance4` never asked for | stage 4 | a validation error at each shader's module |
| a21 | 89 | the push-constant range, and the push, for `VERTEX` | stage 4 | two validation errors at the pipeline, then {os|a crash, exit code -1073741819|the right 157 cells drawn all the same, exit code 1} |
| a22 | 89 | `SplitGroupCount` told there is no task shader | passes, 7 of 7 | none |
| a23 | 89 | one task workgroup launched, not seven | stage 5, 3 of 7 | meshlets 0 to 31 alone |
| a24 | 89 | the stages said to hold a vertex shader too | stage 4, exit code 1 | the app's own check: `Setup` fails at `"pipeline"` |
| a30 | 22 | the colour a `flat` output of the vertices, written at each triangle's first vertex | stage 5, 5 of 7 | the head's two triangles each in the colour of the square to their right |
| a31 | 22 | every triangle clockwise seen from outside | stage 5, 4 of 7 | the head's two checked pixels rgb(21, 126, 77) and rgb(17, 103, 63) |
| a32 | 22 | the pipeline told that clockwise faces are the front | stage 5, 2 of 7 | the head's two checked pixels both rgb(10, 59, 36), and no map: its cells are culled too |
| a33 | 22 | the normal from the two edges in the other order | stage 5, 4 of 7 | the light on the wrong side of every facet |
| a35 | 22 | the map cell's two triangles clockwise on the screen | stage 5, 5 of 7 | no map: every cell culled |
| b01 | 90 | every plot in the [[view]] given level 2 | stage 5, 4 of 8 | the map's wedge all one colour; the nearest plots thin |
| b02 | 90 | one mesh workgroup a plot, whatever its level | stage 5, 6 of 8 | 16 blades where 64 are due: the nearest plots' mean 0.194, not 0.323 |
| b03 | 90 | no plot tested against the [[view]] | stage 5, 7 of 8 | the map lit outside the [[view]] |
| b04 | 90 | every blade one triangle, whatever the level | passes, 8 of 8 | none |
| b05 | 90 | the mesh shader never calls `SetMeshOutputsEXT` | stage 3 | "The mesh shader says how many vertices and triangles it makes" |
| b06 | 90 | every mesh workgroup of a plot makes blades 0 to 15 | stage 5, 6 of 8 | b02's picture: the same 16 blades four times |
| b07 | 90 | a task workgroup whose plot is out of the [[view]] returns without `EmitMeshTasksEXT` | {os|stage 5, 1 of 8|passes, 8 of 8} | {os|nothing drawn: the sky alone|none, though the behaviour is undefined (Step 15)} |
| b08 | 90 | the mesh shader makes no blade | stage 5, 5 of 8 | the ground alone: its pixels do not scatter |
| b09 | 90 | the levels changed at 8, 16 and 32 m, not at 8, 24 and 56 | stage 5, 6 of 8 | the plot 18 m away drawn at level 2, the plot 40 m away as its ground alone |
| b10 | 30 | the uniform buffer written in `Setup` alone | stage 5, 7 of 8 | frame 10 drawn with frame 0's wind |
| b11 | 30 | the set layout's binding for the task stage alone | stage 4 | a validation error at the pipeline, then a crash, exit code -1073741819 |
| b12 | 30 | the set never written | stage 4 | a validation error at the draw, 10 reports in all |
| b13 | 30 | the set layout says storage buffer | stage 4, exit code 1 | the framework's allocator refuses the set: `Setup` fails at `"scene"` |
| b14 | 30 | the buffer made with storage usage | stage 4 | a validation error at the set's write |
| b15 | 30 | the set never bound | stage 4 | a validation error at the draw, then a crash, exit code -1073741819 |
| b16 | 30 | the C++ block's `eye` three floats, not four | stage 5, 7 of 8 | the wind read 4 bytes off, the time past the buffer's end: the nearest plots' mean 0.250 |
| b17 | 30 | each frame's time written after its `Submit` | passes, 8 of 8, in each of five runs | none |
| b20 | 89 | the plot's number from `gl_WorkGroupID.x` alone | stage 5, 2 of 8 | the north half of the field twice, and nothing near the camera |
| b21 | 89 | all 81 920 task workgroups on x | stage 4 | a validation error at the draw, 10 reports in all |
| b22 | 89 | `maintenance4` never asked for | stage 4 | a validation error at each shader's module |
| b23 | 89 | `SplitGroupCount` told there is no task shader | passes, 8 of 8 | none |
| b24 | 90 | the x [[axis]] not capped at 65 535 | passes, 8 of 8 | none here (Step 17) |

The lessons are those each mistake belongs to: this lesson's (90), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:
by a check of the picture, at stage 3, or at stage 4. {os|Eight|Nine} mistakes pass, each for a reason measured and said
where the code is written. One is the x [[axis]] not capped (b24). {os||One is a task workgroup that returns without its launch (b07), which failed on Windows. }Two are one mistake, made in both apps: the launch
worked out from the mesh limits (a22, b23). Two are races that this GPU happens to win every time: the [[barrier]]
after the count's 0 (a07), and the uniform buffer written after the frame is submitted (b17). And three draw what no
check reads: four triangles too many at a pole (a17), spheres without a depth test (a34), and every blade a single
triangle (b04).
@end

The [[barriers]] once more, now with 32 invocations in four subgroups. Run a06 is Step 3's first case: a workgroup's
first 8 invocations reach the launch before the other 24 have counted. Run a07 passes, as its like did in Step 3, and
run a10 shows what that is worth. With the 0 written by invocation 31, in the last subgroup, the same missing
[[barrier]] crashed the app in four of five runs. In the fifth it drew what a09 draws. Why it crashes was not
measured; likely the invocations before it counted on from whatever the shared memory held, and `atomicAdd` then
handed out slots far past the payload's 32. `RunApps` can check that a [[barrier]] is there (stage 3), not that both
are.

At stage 4 the layer names the rule that was broken. Your framework's messenger answers the layer with `VK_FALSE`, so
a reported call still goes on to the driver. What the driver then does with it is its own affair. The tests'
messenger answers `VK_TRUE`, and there the layer stops the call. {os|Three|Two} of these runs end in a crash after the
layer's report ({os|a21, b11, b15|b11, b15; a21 crashes on Windows only}), and one crashes with no report (a10). Two more are stopped by your framework
before the call that would fail: the stages by `ValidateMeshStages` (a24), and the set's [[layout]] by its allocator
(b13).

# Part 2 · Where the code goes

## Step 6 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/90a/Source/` (new) | `main.cpp`, `Bunny.hpp`, `Bunny.cpp`, `Shaders/bunny.task`, `Shaders/bunny.mesh`, `Shaders/bunny.frag` | 7 to 12 |
| `Apps/90b/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`, `Shaders/meadow.task`, `Shaders/meadow.mesh`, `Shaders/meadow.frag` | 13 to 19 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, its
numbers, its options, its checks, and a block of GLSL to copy. The checks depend on that block to the number;
this lesson is not about it. For App A, the bunny's spheres with `GridPoint`, `MeshletBound`, `Tint` and `kLight`; for App
B, the field's numbers, its colours and `Random`. Each app is a class of yours in `namespace Apps`, derived from your
framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses two
older lessons, where it needs them:

- App A uses [Lesson 89](lesson:89) for what a mesh pipeline needs before it is made. That is its stages checked,
  `maintenance4` when the SPIR-V needs it, the stages its push constants are for, a launch within the limits, and
  nothing done past the last meshlet. It also uses [Lesson 22](lesson:22): a triangle's three vertices in order, which
  decides its front face and its normal, and the provoking vertex, which is why a triangle's colour cannot go through
  shared vertices.
- App B uses [Lesson 30](lesson:30) for a uniform buffer behind a set. That is a set layout that agrees with the
  shaders' block in type, binding and stages, a pool, a set written before it is used. It uses
  [Lesson 89](lesson:89) again for a launch spread over two [[axes]], and a workgroup's number made from its place in
  both.

`RunApps.bat 90` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 90a` runs only App A. Run `RunApps.bat 90a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a device for mesh shaders {quick sim=7}

App A's first form runs and clears the target to the picture's background, and draws nothing. The colour, as the
code will give it:

```
VkClearColorValue background{{0.055f, 0.065f, 0.095f, 1.f}};  // the clear colour: r 0.055, g 0.065, b 0.095, alpha 1
long red = std::lround(background.float32[0] * 255.f);        // 14: the target keeps a byte, the value times 255, rounded
```

**The contract.** `Setup` makes, in one named step `"device"`, a device with the extension `VK_EXT_mesh_shader` and its
two features `meshShader` and `taskShader`, all three required. Each frame clears the whole target to the background,
leaves it in `FinalLayout()`, and submits once.

The background is stored as rgb(14, 17, 24), the colour the checks read wherever nothing is drawn. `RunSteps`
([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for a queue family that can draw with
`GraphicsOperations()`, for an extension with `RequireExtension`, and for a feature with `Require`, given the member.
The framework then chooses a GPU that has them all ([Lesson 37](lesson:37#step-15), Step 15). The task and mesh stages
are the extension's, each with a feature of its own (Lesson 89, Step 1), and the course's GPU has both (Lesson 89,
Step 2). The frame starts with the target in `UNDEFINED`. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
[[moves]] it to `TRANSFER_DST_OPTIMAL`, the layout `vkCmdClearColorImage` writes in
(`VUID-vkCmdClearColorImage-imageLayout-01394`), and after the clear to `FinalLayout()`, the layout the framework
captures it from.

@byhand
Q: The device made without `taskShader`. Where does `RunApps` stop, once Step 10 builds the pipeline?
A: Stage 4, exit code 1 (run a15): the layer reports the pipeline, "vkCreateGraphicsPipelines(): pCreateInfos[0] pStages include Task Shader but taskShader feature was not enabled.", and the framework ends the run on the count of errors.

**Also required.** The class `Apps::Bunny` in `Source/Bunny.hpp` and `Source/Bunny.cpp`; `main.cpp` only runs it (the
README's names). One `Submit` a frame (`Framework/App.hpp`: a second is refused). Both checked only by reading.

**Write** `main.cpp`, `Bunny.hpp` and `Bunny.cpp`.

@details Need a reminder? A pointer to a member, and a move
`&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader` names a member of the structure, not of any one object. `Require`
takes it, and returns the set, so calls chain. `std::move(features)` hands the set to `CreateDevice`: a
`DeviceFeatureSet` owns its structures and cannot be copied.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/bunny.task`,
which Step 8 writes.

## Step 8 · The task shader {think sim=8}

A new file, `Shaders/bunny.task`: the task shader, and the heart of App A. A task workgroup of 32 invocations tests 32
meshlets against the [[view]], counts the ones it keeps, writes their numbers into the payload, and launches one mesh
workgroup for each.

**The maths, whole.** The workgroup's number is its place in the launch on both [[axes]],
`gl_WorkGroupID.x + gl_WorkGroupID.y × gl_NumWorkGroups.x` (Lesson 89, Step 2): this launch is one row of 7, but
`SplitGroupCount` may spread a launch over rows on another GPU. Invocation `gl_LocalInvocationIndex`, 0 to 31, tests
meshlet 32 × the workgroup's number + its index. Seven workgroups of 32 are 224 invocations for 198 meshlets. An
invocation at or past the count (it comes with the push constants) keeps nothing, before anything is read for it: the
scene has no sphere 11 (Lesson 89, Step 9).

**The test.** `MeshletBound` (the README's) gives a sphere round the meshlet: the block's middle point, and the distance
from it to the farthest of its four corners. A clip position is inside the [[view]] when x and y are each between -w
and w ([Lesson 24](lesson:24#step-2), Step 2). Here x is the matrix's first row times the point, w its fourth.
So "w + x is not negative", the left side's test, is the fourth row plus the first, times (x, y, z, 1): four numbers
that make a plane. The right side is the fourth row minus the first; the top and the bottom, the fourth plus and minus
the second. In GLSL a matrix is indexed by column, so `transpose(m)[k]` is row k. A plane's value at a point, divided
by the length of its first three numbers, is the point's distance from that side in the world's units, positive
inside. A sphere is out of the [[view]] when its centre is further outside one side than its radius: the distance is
below minus the radius. The centre alone is the wrong test: Lesson 85, Step 2 measured it culling objects that were
partly in.

@figure sides

**The count.** The workgroup counts what it keeps in a `shared uint`, which starts with whatever was there
([Lesson 57](lesson:57#step-5), Step 5): invocation 0 sets it to 0, then a `barrier()`, so nobody adds before that.
`atomicAdd(kept, 1u)` adds 1 as one step ([Lesson 57](lesson:57#step-8), Step 8) and returns the count as it was before
([Lesson 85](lesson:85#step-12), Step 12): a number no other invocation gets, the meshlet's **slot**. The invocation
writes its meshlet's number into the payload there. A second `barrier()`: every meshlet kept is counted and written
before anyone reads the count (Step 3). Then every invocation, outside any `if`, calls `EmitMeshTasksEXT(kept, 1u, 1u)`.
One invocation, and meshlet 0 against the right side, worked on the CPU with the README's `MeshletBound`, the app's
matrix and the defaults. A function SideDistance gives one side's plane at a point, divided by its length:

```
uint32_t group = 4, invocation = 5;                         // the fifth task workgroup's sixth invocation
uint32_t meshlet = group * 32 + invocation;                 // 133: sphere 133 / 18 = 7, the far ear's upper half
glm::vec4 bound = MeshletBound(0);                          // meshlet 0: centre (0.355, 1.157, 0.268), radius 0.384
float right = SideDistance(view, 1, glm::vec3(bound));      // -0.074: the centre is 0.074 outside the right side
bool kept = right >= -bound.w;                              // true: the sphere still reaches 0.310 into the view
```

@question 26 0
**The idle invocations.** How many of the launch's invocations have no meshlet to test?
@hint
How many invocations do 7 workgroups of 32 make?
@worked
7 × 32 = 224 invocations for 198 meshlets: 224 - 198 = 26, all in the last workgroup. Each keeps nothing.
@end

@question 197 0
**The last meshlet.** Which meshlet does invocation 5 of workgroup 6 test?
@hint
The workgroup's number times 32, plus the invocation's.
@worked
6 × 32 + 5 = 197, the last of the 198. Invocations 6 to 31 of that workgroup are the 26 with nothing.
@end

@question 0.686 0.002
**Meshlet 150.** Its centre is 0.806 outside the right side, and its radius is 0.120. How far outside the right side is
the nearest point of its sphere?
@hint
The sphere reaches its radius nearer to the [[view]] than its centre.
@worked
0.806 - 0.120 = 0.686: the whole sphere is outside, so meshlet 150, on the tail, is culled. Its cell, on the map's fifth
row, stays dark.
@end

@question 3 0
**A slot.** Three invocations of a workgroup have kept their meshlets when invocation 25 keeps its own. What does
`atomicAdd(kept, 1u)` return to it?
@hint
The count before its own 1.
@worked
3: the count was 3. Invocation 25 writes its meshlet at slot 3, and the count is 4.
@end

**Write** `bunny.task` as the README declares it:

- `#version 460`, `GL_EXT_mesh_shader` required, local size 32;
- the push-constant block `View` (a `mat4`, then a `uint`);
- a payload struct of one array of 32 `uint` declared `taskPayloadSharedEXT`;
- a `shared uint`;
- the README's scene copied as it is.

Its edge cases:

- a meshlet at or past the count keeps nothing, tested before `MeshletBound` is called;
- a meshlet whose sphere is not whole outside any side is kept, even when its centre is outside;
- the count is 0 before anyone adds, and complete before anyone reads it;
- every invocation launches, with the count, not 32.

@byhand
Q: The meshlet taken from the invocation's number alone?
A: Every workgroup tests meshlets 0 to 31: 26 cells of the map's first row are lit and none of any other, and the head is not drawn, 3 of 7 (run a13).
Q: No test against the count?
A: 224 numbers are tested, and the scene has no sphere for number 207. On the course's GPU a meshlet was kept and drawn for it all the same. Its cell, the sixteenth of the map's last row, is lit, 6 of 7 (run a14). What a shader reads past the end of `kSpheres` is not defined.
Q: The centre alone tested, the radius ignored?
A: 141 meshlets kept, not 157; meshlet 0, whose centre is 0.074 outside, is gone from the picture's right edge, 5 of 7 (run a04).
Q: A plain `kept++` in place of `atomicAdd`?
A: `RunApps` stops at stage 3: "Each meshlet kept takes a slot of its own" finds no `OpAtomicIAdd` (run a11).
Q: No `barrier()` before the launch?
A: In each of five runs every workgroup launched what its first 8 invocations had kept, 46 mesh workgroups in all, not 157, 3 of 7 (run a06). With no `barrier()` at all, stage 3 stops (run a08).
Q: No `barrier()` after the 0?
A: 7 of 7 in each of five runs (run a07), as in Step 3: a race this GPU won every time. Stage 3 finds an `OpControlBarrier` as long as either is there, so this one is checked only by reading. Step 5's run a10 moves the 0 to invocation 31.
Q: `EmitMeshTasksEXT(32u, 1u, 1u)`?
A: The bunny is right, but the fifth workgroup's cells are the colour of a full launch, 6 of 7 (run a02). Slots 16 to 31 were never written, and Step 2 measured such mesh workgroups drawing meshlet 0.

@nudge
Which invocations must set the count to 0, and what must the others wait for before they add to it?

@nudge
`EmitMeshTasksEXT` inside the `if` that keeps a meshlet: which invocations would never call it?

@mine

@seen Stage 3 passes: the task shader launches, takes its slots from `atomicAdd` and has a [[barrier]]. The app runs
and draws its background alone, which is all two of the seven checks expect.

## Step 9 · The mesh shader and the fragment shader {think sim=9}

Two new files, `Shaders/bunny.mesh` and `Shaders/bunny.frag`. A mesh workgroup, one invocation, reads which meshlet
it draws from the payload. It writes that meshlet as a small mesh: its 25 vertices, and its 28 or 32 triangles, each
with a colour of its own, the meshlet's tint for now. The fragment shader gives every pixel of a triangle that
triangle's colour.

**The maths, whole.** A mesh workgroup's number, `gl_WorkGroupID.x`, is a slot: slot k holds the k-th meshlet kept
(Step 2 measured the mesh shader that took k for the meshlet). From meshlet m come its sphere, m / 18, its block,
m % 18, and the block's first stack, (block / 6) × 4, and first slice, (block % 6) × 4. Vertex v, 0 to 24, is the
block's point at row v / 5 and column v % 5. `GridPoint` (the README's) gives it in the world, and times the matrix it
is the vertex's position. The points in the world are kept in a global array of 25: Step 11 needs them for the light.

A square at row qi and column qj of the block has four corners:

- a at qi × 5 + qj, the top left;
- b = a + 5, below a;
- d = a + 1, right of a;
- c = b + 1, below d.

Its two triangles are (a, b, d) and (d, b, c). Each goes round counter-clockwise seen from outside the sphere, which
makes it a front face. [Lesson 08](lesson:8#step-4), Step 4 teaches it, and [Lesson 22](lesson:22#step-3), Step 3
uses it; Step 10's pipeline culls back faces. A square is named by the stack of its top edge. On stack 0 that edge's
points are all the pole, so a and d are one point and (a, b, d) is no triangle. A square on stack 11 has its bottom
edge on stack 12, the other pole, and no (d, b, c). So a block that touches a pole has 28 triangles, and any other 32.

`SetMeshOutputsEXT(25u, triangles)` says how many vertices and triangles this workgroup writes, before any is written
(Lesson 89, Step 1); `layout(triangles, max_vertices = 25, max_primitives = 32) out` at the top says the most any
workgroup may write. `gl_MeshVerticesEXT[v].gl_Position` takes vertex v's position, and
`gl_PrimitiveTriangleIndicesEXT[t]` triangle t's three vertex numbers, a `uvec3`.

**The colour.** A `flat` output of the vertices gives a triangle its provoking vertex's value, its first vertex's
([Lesson 22](lesson:22#step-4), Step 4). Here d is the first vertex of one square's (d, b, c) and also a of the square
to its right, the first vertex of its (a, b, d): two triangles, one value. `perprimitiveEXT` makes an output belong to
the triangle instead: an array with one entry a triangle, written beside the triangle's three vertex numbers, and the
fragment shader declares its input `perprimitiveEXT` the same way.

@figure square

Meshlet 133's block, one vertex and one square, worked on the CPU:

```
uint32_t meshlet = 133;                                     // from the payload, at this workgroup's slot
uint32_t sphere = meshlet / 18, block = meshlet % 18;       // sphere 7, block 7
uint32_t i0 = (block / 6) * 4, j0 = (block % 6) * 4;        // the block starts at stack 4 and slice 4
uint32_t triangles = (i0 == 0 || i0 + 4 == 12) ? 28 : 32;   // 32: the block touches neither pole
uint32_t v = 13;                                            // vertex 13: row 13 / 5 = 2, column 13 % 5 = 3
uint32_t a = 1 * 5 + 2, b = a + 5, c = b + 1, d = a + 1;    // the square at row 1, column 2: a 7, b 12, c 13, d 8
```

@question 28 0
**Meshlet 0.** How many triangles does meshlet 0's workgroup write?
@hint
Block 0's first stack is 0.
@worked
Its first stack is (0 / 6) × 4 = 0: its top row of four squares touches the pole and loses its four (a, b, d). 32 - 4 =
28.
@end

@question 8 0
**Meshlet 14.** What is its block's first stack?
@hint
Its block is 14 % 18.
@worked
Block 14: (14 / 6) × 4 = 2 × 4 = 8. It ends at stack 12, the bottom pole, so it too writes 28.
@end

@question 24 0
**A corner.** The square at row 3, column 3 of a block: what is its c?
@hint
a = qi × 5 + qj; b = a + 5; c = b + 1.
@worked
a = 18, b = 23, c = 24: the block's last vertex, its bottom right point.
@end

**Write** `bunny.mesh` as the README declares it:

- `#version 460`, the extension required, local size 1;
- the output [[layout]] `triangles` with `max_vertices = 25, max_primitives = 32`;
- the same `View` block and payload as the task shader;
- the output `perprimitiveEXT out vec3 pColour[]` at location 0;
- the README's scene without `MeshletBound`, and `Tint`.

Its edge cases:

- the meshlet is the payload's entry at `gl_WorkGroupID.x`;
- `SetMeshOutputsEXT` comes before any output is written, with 28 for a block at a pole;
- a square on stack 0 has no (a, b, d), one on stack 11 no (d, b, c).

And `bunny.frag`, plumbing: `#version 460`, the extension required (`perprimitiveEXT` is its word), the input
`perprimitiveEXT in vec3 pColour` at location 0, the colour out with alpha 1.

@byhand
Q: The workgroup's number taken as the meshlet?
A: Every task workgroup's mesh workgroups draw meshlets 0, 1, 2 and on, up to 31, the body's and the haunch's. Only the map's first row is lit, all 32 cells of it: 3 of 7 (run a01).
Q: `SetMeshOutputsEXT` never called?
A: Nothing is drawn, not one cell of the map: 2 of 7 (run a16). The SPIR-V extension `SPV_EXT_mesh_shader` is in the SPIR-V registry's text, not in the SDK, so this is checked only by reading. It says of `OpSetMeshOutputsEXT`: "Behavior is undefined if there is any control flow path to an output write that is not preceded by this instruction". So nothing drawn is only what this GPU did.
Q: 32 triangles told for every block?
A: 7 of 7 (run a17). A block at a pole writes 28, and the other 4 are triangles of whatever the memory held; on this GPU they drew nothing a check reads. Checked only by reading.
Q: Each triangle's last two vertices swapped?
A: Every outer face is culled as a back face. The head's two pixels the checks read are rgb(21, 126, 77) and rgb(17, 103, 63), where rgb(140, 63, 34) and rgb(109, 49, 26) are due, 4 of 7 (run a31). What shows there instead was not measured.
Q: The colour a `flat` output of the vertices, written at each triangle's first vertex?
A: Each of the two triangles the checks read shows the colour of the square to its right. That is rgb(109, 49, 26) where rgb(140, 63, 34) is due, and rgb(77, 35, 19) where rgb(109, 49, 26) is: 5 of 7 (run a30).
Q: `bunny.frag` without its `#extension` line?
A: glslang 16.4.0, the SDK's, refuses it at the input's line: `ERROR: noext.frag:4: '' :  syntax error, unexpected IN, expecting COMMA or SEMICOLON` (`renders/glsl.out`, case 1).

@nudge
Before you write any vertex, what must the workgroup tell the GPU, and which two numbers does it need for it?

@nudge
For the square on stack 0, which two of a, b, d are the same point?

@mine

@seen As after Step 8: the shaders are there, and the app does not draw with them yet.

## Step 10 · The pipeline, the launch, and the draw {think sim=10}

Five more steps of `Setup`, two options, and a frame that draws.

- `"shaders"` compiles the task and the mesh shader before there is a device;
- `"device"` asks for `maintenance4` when their SPIR-V needs it;
- `"depth"` makes a depth image;
- `"pipeline"` checks the stages and builds the pipeline;
- `"launch"` works out the task workgroups one draw launches;
- `"camera"` makes the matrix.

The launch, the stages and the push, by numbers, with your Lesson 89 functions and the limits of the course's GPU
(65 536 task workgroups on each [[axis]]):

```
uint32_t groups = (198 + 32 - 1) / 32;                          // 7 task workgroups: 224 invocations for 198 meshlets
GroupCount launch = SplitGroupCount(groups, limits, true);      // {7, 1, 1}: one row
MeshPipelineStages stages{true, true, true, false};             // task, mesh, fragment; no vertex
std::vector<std::string> problems = ValidateMeshStages(stages); // empty: these stages go together
VkShaderStageFlags push = PushConstantStages(stages);           // TASK | MESH | FRAGMENT, never VERTEX
size_t bytes = sizeof(View);                                    // 68: the matrix's 64 bytes, then the count's 4
```

**The contract.** `Setup` runs `"shaders"`, `"device"`, `"depth"`, `"pipeline"`, `"launch"` and `"camera"`, in that
order, and returns the first failure. Each frame draws inside one rendering, the target and the depth cleared, with the
matrix and the count pushed, and launches `launch_`.

@figure setup_a

| Step of `Setup` | What it makes | From |
|---|---|---|
| `"shaders"` | `taskCode_` and `meshCode_`, the two shaders' SPIR-V | `LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10): it needs no device |
| `"device"` | the device, with `maintenance4` when `NeedsMaintenance4` (Lesson 89, Step 10) says either SPIR-V needs it | Step 7, and `VkPhysicalDeviceVulkan13Features::maintenance4` |
| `"depth"` | a `D32_SFLOAT` image of the target's size, depth-attachment usage | `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) |
| `"pipeline"` | the pipeline: the two codes and `bunny.frag`, back faces culled, counter-clockwise front faces, the depth test `LESS` and write, one push-constant range | `ValidateMeshStages`, `GraphicsPipelineBuilder` ([Lesson 21](lesson:21)), `PushConstantStages` |
| `"launch"` | `launch_`, after the limits are checked and `vkCmdDrawMeshTasksEXT` is found | `QueryMeshSupport`, `SplitGroupCount` (Lesson 89, Steps 7 and 9) |
| `"camera"` | `view_`: the matrix, and the count 198 | `Common::Perspective` and `Common::LookAt` (`Common/Maths.hpp`) |

The shaders come first because a task or mesh shader compiled for Vulkan 1.3 declares its workgroup size with
`LocalSizeId`, which needs `maintenance4` (Lesson 89, Step 4). Nothing in the GLSL says so; the [[reference]] app logs
"maintenance4 on". The stages are checked before the pipeline because of what Lesson 89, Step 3 measured. A task
shader with no mesh shader crashed inside pipeline creation, and a vertex stage beside a mesh shader was made and
drawn. Either way it is a pipeline the Vulkan specification forbids. The pipeline has no vertex input: there are no
vertices until the mesh shader makes them. `View` is the struct the shaders' block reads, a `glm::mat4`
`viewProjection` then a `uint32_t` `meshletCount`; the same stage flags go to `vkCmdPushConstants`.
`vkCmdDrawMeshTasksEXT` is the extension's command, so the framework loaded it with the device: `Functions()` holds
it, and its `Require` says plainly if it is missing ([Lesson 10](lesson:10#step-38), Step 38). The camera is the
README's, aimed left of the bunny, which puts its back past the right edge.

@details Deeper: the frame, in order
The target goes to `COLOR_ATTACHMENT_OPTIMAL` and the depth image, through its depth aspect, to
`DEPTH_ATTACHMENT_OPTIMAL`. `vkCmdBeginRendering` takes both, cleared; then the pipeline, the viewport and scissor,
the push and the launch. Then the rendering ends, and the target goes to `FinalLayout()`.
@end

@byhand
Q: `maintenance4` never asked for?
A: The layer reports both shader modules, "vkCreateShaderModule(): shader [VK_SHADER_STAGE_TASK_BIT_EXT] OpExecutionMode LocalSizeId is used but maintenance4 feature was not enabled.", and the mesh shader's the same. The run ends with code 1, and stage 4 stops (run a20).
Q: The stages said to hold a vertex shader too?
A: `ValidateMeshStages` returns "a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)": `Setup` fails at `"pipeline"`, exit code 1, and no pipeline is made (run a24).
Q: The push-constant range, and the push, for `VERTEX`?
A: The layer reports the task and the mesh stage at the pipeline, each "is using push constants, but VkPipelineLayout ... doesn't set any with" its stage. Then the app {os|crashes, exit code -1073741819|draws its frames all the same, and ends with exit code 1}: stage 4 stops (run a21).
Q: `SplitGroupCount` given `false`, the mesh limits?
A: 7 of 7 (run a22): this GPU's task and mesh limits are the same (Lesson 89, Step 2). Checked only by reading.
Q: One task workgroup launched, not seven?
A: Meshlets 32 to 197 are never tested: 3 of 7 (run a23).
Q: `FrontFace::Clockwise`?
A: Every outer face is culled, and the map's cells with them: 2 of 7 (run a32).
Q: The pipeline made without the depth test?
A: 7 of 7 (run a34): no check reads a pixel where a sphere drawn later covers a nearer one. Checked only by reading.

**Also required.** The options `--pan` (0) and `--turn` (-15) with `AddOption`. `View`'s order, the matrix then the
count: the task shader finds the count at byte 64. `"launch"` returns `NotSupported` for a launch of 0 on x, and for a
GPU that allows fewer than 25 vertices or 32 triangles a mesh workgroup. Keep those two numbers as constants of
`Bunny.cpp`, here `kMeshVertices` and `kMeshTriangles`, which Step 12 raises. The course's GPU allows 256 of each
(`renders/numbers.out`) and launches 7 on x, so both refusals are checked only by reading.

**Write** the steps `"shaders"`, `"depth"`, `"pipeline"`, `"launch"` and `"camera"`, the two lines of the `"device"`
step that require `maintenance4`, and the frame that draws.

@nudge
The `"device"` step now reads `taskCode_`. Which step must come before it?

@nudge
198 meshlets at 32 a workgroup: how do you divide so that the last, part-filled workgroup is counted?

@mine

@seen The bunny looks in from the right, every meshlet in a tint of its own and flat as paper: one colour a meshlet. The
two checks that expect the background still pass; the others wait for the light and the map.

## Step 11 · A colour for each triangle {think sim=11}

`Shaders/bunny.mesh` again: `Triangle` gives each triangle the colour of its own facet, the meshlet's tint times the
light that facet gets. The spheres come out cut like gems.

**The maths, whole.** Two edges of a triangle, from its first point to its second and from its first to its third, lie
in its facet. Their cross product stands at right angles to both, so to the facet; made of length 1, it is the facet's
normal. Which of the facet's two sides it points to is the order's doing. For a triangle that goes counter-clockwise
seen from outside, it points out of the sphere; with the edges in the other order, in. That is the order that already
makes the triangle a front face (Lesson 22, Step 3), so Step 9's triangles are right for both. `kLight` (the README's)
is the way to the light, of length 1. The dot product of the normal and `kLight` is 1 for a facet that faces the light
and 0 or less for one turned away. The colour is the tint times (0.25 + 0.75 × the larger of that dot product and 0):
a quarter of the tint in the shade, up to the whole tint in the light. It goes into Step 9's per-primitive output,
once a triangle. One facet worked on the CPU, a square of the page with a at its top left, b below a and d to its
right:

```
glm::vec3 a{0.f, 1.f, 0.f}, b{0.f, 0.f, 0.f}, d{1.f, 1.f, 0.f};  // a square's top left, the point below it, the one right of it
glm::vec3 normal = glm::normalize(glm::cross(b - a, d - a));     // (0, 0, 1): towards you, out of the page
glm::vec3 light{-0.4205f, 0.7476f, 0.5140f};                     // kLight, the README's: the way to the light
float lit = 0.25f + 0.75f * std::max(glm::dot(normal, light), 0.f);  // 0.636: the dot product is the light's z, 0.514
glm::vec3 colour = Tint(0) * lit;                                // meshlet 0's tint (1, 0.333, 0.333) times it: rgb(162, 54, 54)
```

@question 0.25 0
**Turned away.** A facet's normal has a dot product of -0.3 with `kLight`. What does its tint get multiplied by?
@hint
The larger of 0 and the dot product.
@worked
0.25 + 0.75 × 0 = 0.25: a quarter of the tint, the same for every facet in the shade.
@end

@question 1 0.001
**Facing the light.** A facet's normal is `kLight` itself. What is the factor?
@hint
`kLight` is of length 1: its dot product with itself.
@worked
0.25 + 0.75 × 1 = 1: the whole tint.
@end

@question -1 0
**The other order.** `cross(d - a, b - a)` for the trace's square: what is its z?
@hint
Swapping the two edges of a cross product turns it round.
@worked
-1: the normal points into the page, which for a sphere is into it. Its light is then that of the facet on the far
side.
@end

**Write** the README's `kLight` under `Tint`, and the new `Triangle`: the normal from `gPoint`, then the colour into
`pColour`. Its edge cases: the edges in the order first to second, first to third; the dot product clamped at 0.

@byhand
Q: The two edges in the other order?
A: The normal points into the sphere, the light comes from the wrong side, and all three triangles the checks read are wrong: 4 of 7 (run a33).
Q: Which pixels do the checks read?
A: Two triangles of the head and one of the body, rgb(140, 63, 34), rgb(109, 49, 26) and rgb(229, 76, 76), each to within 3: `Apps/90a/expected.spec`.

@nudge
`gPoint[b] - gPoint[a]` is the edge from vertex a to vertex b. Which two edges does the normal need, in which order?

@nudge
Where does the dot product go below 0, and what should those facets get?

@mine

@seen Every square of every meshlet has its own shade now: light where it faces up and to the left, dark below. The
three checks of the triangles' colours pass. The map is still missing.

## Step 12 · The map {think sim=12}

`Shaders/bunny.mesh` once more, and the two constants of `Bunny.cpp` (Step 10). Every mesh workgroup also lights its
meshlet's cell of the map in the top left corner. Its colour says how many mesh workgroups its task workgroup
launched. What is culled cannot be seen, so what is kept says so: a cell that stays dark is a meshlet no mesh workgroup
was launched for. Meshlet 130's cell:

```
uint32_t meshlet = 130;                                         // workgroup 4's third meshlet
uint32_t column = meshlet % 32, row = meshlet / 32;             // column 2, row 4
float x = 12.f + 6.f * column, y = 12.f + 6.f * row;            // pixel (24, 36): the cell's top left corner
float clipX = x / 256.f - 1.f, clipY = y / 256.f - 1.f;         // (-0.906, -0.859) in clip space
float launched = 16.f / 32.f;                                   // workgroup 4 launched 16 mesh workgroups of 32
glm::vec3 cell = glm::mix(glm::vec3(0.30f, 0.36f, 0.50f), glm::vec3(1.00f, 0.86f, 0.35f), launched);  // rgb(166, 156, 108)
```

**The contract.** After its meshlet, each mesh workgroup writes the meshlet's cell: vertices 25 to 28 and two more
triangles, both counter-clockwise on the screen, in the mix of `gl_NumWorkGroups.x` over 32. The most it writes, 29
vertices and 34 triangles, is in the output [[layout]], in `SetMeshOutputsEXT` and in `Bunny.cpp`'s two constants.

The cell is the meshlet's, not the slot's: column `meshlet % 32`, row `meshlet / 32`, so a row is one task workgroup's
32 meshlets in order. Cells are 5 pixels square, one every 6, from pixel (12, 12): cell m's top left corner is pixel
(12 + 6 × column, 12 + 6 × row). The map is not in the world, so its corners are written straight in clip space, which
runs from -1 to 1 over the picture's 512 pixels. Pixel p is at p / 256 - 1 ([Lesson 24](lesson:24#step-5), Step 5).
With z 0 and w 1 the cell lies at depth 0, nearer than anything the camera sees. The pipeline culls back faces,
the map's too: on the screen y grows downwards, and top left, bottom left, bottom right goes round counter-clockwise,
as does top left, bottom right, top right.

**The colour.** In a mesh shader `gl_NumWorkGroups` is the launch its task workgroup asked for with
`EmitMeshTasksEXT`: x is the count kept. Over 32, it mixes from a dull blue, (0.30, 0.36, 0.50), to amber, (1.00,
0.86, 0.35): a row of 16 lit cells in the amber of 32 is a task shader that launched everything.

@byhand
Q: Meshlet 40: which pixel's x is the middle of its cell, 2 pixels in from the corner?
A: Its column is 40 % 32 = 8: 12 + 6 × 8 + 2 = 62. Its row is 1, so y is 12 + 6 + 2 = 20: pixel (62, 20), which a check reads.
Q: A workgroup that keeps all 32: what colour are its cells?
A: The amber whole: 0.86 × 255 = 219.3, stored as 219, so rgb(255, 219, 89), each byte read to within 2.
Q: The top edge of row 6's cells, in clip space?
A: (12 + 6 × 6) / 256 - 1 = 48 / 256 - 1 = -0.8125. That row stays dark: workgroup 6 keeps nothing.
Q: Culling [[moved]] into the mesh shader: every meshlet launched, an empty mesh for each one out of [[view]]?
A: The bunny's checks pass and the same 157 cells are lit (its map in `renders/appvariants.out`, the [[reference]] app's in `renders/numbers.out`). But every lit cell is rgb(255, 219, 89), the fifth row's 16 with the rest: 6 of 7 (run a05). Only the launch's size tells where the culling was done.
Q: Both triangles clockwise?
A: Every cell is culled as a back face, and the map is gone: 5 of 7 (run a35).
Q: The [[layout]] left at 25 and 32?
A: glslang 16.4.0 refuses the shader at the cell's first vertex: `ERROR: small.mesh:106: '[' :  array index out of range '25'` (`renders/glsl.out`, case 2).
Q: `kMeshVertices` and `kMeshTriangles` left at 25 and 32?
A: Nothing changes here: `"launch"` compares them with this GPU's 256. Checked only by reading.

**Write** the map's cell in `bunny.mesh`, and the two constants in `Bunny.cpp`.

@nudge
Which number gives the cell its place, and which its colour?

@nudge
Which pixel is the corner one side down and one side right, and in which order do the two triangles take the corners?

@mine

@seen

## Step 13 · App B: the app, and a device for mesh shaders {quick sim=13}

App B's first form, Step 7's shape with another name and another colour: the class `Apps::Meadow` makes a device that
can run task and mesh shaders and clears the target to the sky. The colour:

```
VkClearColorValue sky{{0.62f, 0.78f, 0.92f, 1.f}};  // the clear colour: stored as rgb(158, 199, 235)
```

**The contract.** `Setup` makes, in one step `"device"`, a device with `VK_EXT_mesh_shader`, `meshShader` and
`taskShader` required. Each frame clears the whole target to the sky, leaves it in `FinalLayout()`, and submits once.

The sky is the clear colour: everything above the horizon stays as the clear left it, and Step 16's haze fades the far
ground into the same colour.

**Also required.** The class in `Source/Meadow.hpp` and `Source/Meadow.cpp`; `main.cpp` only runs it. Checked only by
reading.

**Write** `main.cpp`, `Meadow.hpp` and `Meadow.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/meadow.mesh`, Step 16's.

## Step 14 · The scene's uniform buffer {think sim=14}

A second step of `Setup`, `"scene"`, three options, and one thing more in every frame. `"scene"` fills a struct with
what the two shaders need of the app: the camera's matrix, its place, the wind's direction and strength, and the time.
It puts the struct in a uniform buffer and makes the set through which the shaders find it. Each frame then writes its
time into the buffer. The struct's bytes:

```
size_t bytes = sizeof(Scene);                     // 96: as many as the shaders' std140 block
size_t wind = offsetof(Scene, windDirection);     // 80: after the matrix's 64 bytes and the eye's 16
size_t time = offsetof(Scene, time);              // 92: the last 4 bytes
float frame10 = 10 * 0.1f;                        // frame 10's time with --step 0.1: one second
```

**The contract.** `Scene` holds `viewProjection` (a `glm::mat4`), `eye` (a `glm::vec4`), `windDirection` (a
`glm::vec2`), `windStrength` and `time` (floats), in that order. `"scene"` puts it in a host-visible uniform buffer
behind one set, binding 0, for the task and the mesh stage; each frame writes its time and flushes before it records.

One uniform block, declared the same in both shaders, read through one binding. Its members sit where std140 puts them
([Lesson 88](lesson:88#step-3), Step 3): the `mat4` at byte 0, the `vec4` at 64, the `vec2` at 80, the two floats at 88
and 92. A C++ struct of the same types in the same order has the same bytes at the same places; the camera's place is a
`vec4` for that reason. Written again every frame, the buffer stays host-visible, with no staging. The set layout
says what the shaders say, in type, number and stages, or the layer reports the pipeline
([Lesson 30](lesson:30#step-3), Step 3). The set is written once: it names the buffer, and only the buffer's bytes
change. One buffer is enough because the framework has waited for the frame before: nothing is reading it. With two
frames in flight it would take a buffer for each slot ([Lesson 37](lesson:37#step-2), Step 2).

@details Need a reminder? The buffer and the set
`HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer the CPU writes, with the usage you give it.
`Write` ([Lesson 15](lesson:15#step-15), Step 15) copies bytes in, and `Flush` ([Lesson 16](lesson:16#step-13), Step
13) makes them the GPU's on memory that is not coherent. `DescriptorSetLayoutBuilder` (Lesson 30, Steps 11 and 14)
makes a set layout. `DescriptorAllocatorBuilder` with `Allocate` (Lesson 30, Steps 17 and 18) makes a set that holds
nothing yet. `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Steps 11 to 13) makes its contents.
@end

@figure uniform

@byhand
Q: The camera's place a `glm::vec3` in the C++ struct?
A: The C++ struct is 92 bytes, and so are the buffer and the set's range, while the shaders' block is 96. Everything after the place is read 4 bytes off, and the shaders' `time`, at byte 92, lies past the end: the nearest plots' mean is 0.250, and that check fails, 7 of 8 (run b16). The layer reported no error.
Q: The buffer made with storage usage?
A: The layer reports the set's write, "was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER" (`VUID-VkWriteDescriptorSet-descriptorType-00330`), and stage 4 stops (run b14).
Q: The binding for the task stage alone?
A: The layer reports the mesh shader's block at the pipeline (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`), then the app crashes, exit code -1073741819: stage 4 stops (run b11).
Q: A storage buffer in the set layout?
A: Your framework's allocator refuses the set before Vulkan sees it, "one set of this [[layout]] needs 1 storage buffer descriptors, and a pool holds 0", and `Setup` fails at `"scene"` (run b13).
Q: The set never written?
A: The layer reports the draw, "is being used in draw but has never been updated" (`VUID-vkCmdDrawMeshTasksEXT-None-08114`), ten times and then no more. Ten is the layer's limit for one message. Stage 4 stops (run b12).
Q: The time written in `Setup` alone?
A: Every frame draws with time 0. At frame 10 the part of the meadow the last check reads is as calm as at frame 0, a mean of 0.297 where 0.459 is due, 7 of 8 (run b10).
Q: The time written after the frame's `Submit`?
A: 8 of 8, in each of five runs (run b17): the write landed before the GPU read the buffer, a race won here every time. Checked only by reading.

**Also required.** The options `--strength` (1), `--direction` (20 degrees) and `--step` (0.1 s). The camera at (0,
1.5, 1) aiming at (0, 0.6, -10), with a 50-degree [[field of view]], near 0.05 and far 300; the wind's direction the
cosine and sine of `--direction`.

**Write** the step `"scene"`, with the members `scene_`, `sceneBuffer_`, `setLayout_`, `sets_` and `set_`, and the
frame's first lines.

@details Need a reminder? A span of one, and its bytes
`std::span<const Scene>(&scene_, 1u)` is a view of one `Scene` in place, with no copy: what `HostBuffer` takes.
`std::as_bytes()` of a span is the same memory seen as `std::byte`s, what `Write` takes.
@end

@nudge
Which of the struct's members would std140 and C++ place differently if it were three floats?

@nudge
The set is written once. What, then, must each frame change for the wind to move?

@mine

@seen Still stage 3: `RunApps` checks the mesh shader before it runs the app.

## Step 15 · The task shader: in view, and how far {think sim=15}

A new file, `Shaders/meadow.task`: a task workgroup of one invocation, which is one plot. It works out which plot it
is, whether the plot is in the [[view]], and, if it is, its level of detail from its distance; then it launches the
mesh workgroups that make the plot.

**The maths, whole.** The launch of Step 17 has two rows, so the plot's number is the workgroup's place on both
[[axes]], `gl_WorkGroupID.x + gl_WorkGroupID.y × gl_NumWorkGroups.x` (Lesson 89, Step 2). A number of 81 920 or
more launches nothing (Lesson 89, Step 9). `PlotCorner` (the README's) gives plot n's north-west corner on the
ground, (x, z); the middle is a quarter of a metre further each way. The test is App A's `InView` (Step 8) with this
app's matrix, on a sphere round the plot and its grass: its centre the middle, 0.3 m above the ground, its radius 1 m.

@details Deeper: why a radius of 1 m
The sphere holds the half-metre square and, in the default wind, every blade that leans out of it: the tallest is 0.58 m
and its tip leans at most 0.52 m. With `--strength 2`, which the README suggests, the lean reaches 0.96 m and a tip can
leave the sphere: a plot just out of the [[view]] could then drop blades that lean into it (not measured).
@end

**The level.** The distance over the ground from the middle to the camera's place (x, z) gives it: under 8 m, 0; under
24 m, 1; under 56 m, 2; beyond, 3. The payload holds what the mesh workgroups need, the plot's number and its level, two
`uint`s; it is the same for all, and each tells itself apart by its own number. The launch is the level: 4 mesh
workgroups at level 0, 2 at level 1, 1 at level 2, and 1 at level 3, for the ground alone. Out of the [[view]], 0.
Every task workgroup calls `EmitMeshTasksEXT`, with 0 when it launches nothing. The plot at the camera's feet:

```
uint32_t x = 40480, y = 1, width = 40960;                       // a workgroup's place in the launch, and a row's width
uint32_t plot = x + y * width;                                  // 81440: column 160, row 254, at the camera's feet
glm::vec2 middle = PlotCorner(plot) + 0.25f;                    // (0.25, -0.75): the plot's middle on the ground
float away = glm::distance(middle, glm::vec2(0.f, 1.f));        // 1.768: metres to the camera's place, (0, 1)
uint32_t lod = away < 8 ? 0 : away < 24 ? 1 : away < 56 ? 2 : 3; // 0, the finest
uint32_t groups = lod == 3 ? 1 : 4 >> lod;                      // 4 mesh workgroups
```

@question 71200 0
**Plot (160, 222).** Plots are numbered row by row, 320 a row. What is its number?
@hint
Row times 320, plus the column.
@worked
222 × 320 + 160 = 71200.
@end

@question 30240 0
**Its place.** In the launch of two rows of 40 960, what is its workgroup's x?
@hint
71200 is past the first row.
@worked
71200 - 40960 = 30240, on row 1.
@end

@question 2 0
**Its launch.** Its middle is 17.75 m from the camera. How many mesh workgroups does it launch?
@hint
Which level is under 24 m?
@worked
Level 1, and 4 >> 1 = 2: 32 blades.
@end

**Write** `meadow.task` as the README declares it:

- `#version 460`, the extension required, local size 1;
- the uniform block `Scene` at set 0, binding 0, with the types of Step 14's struct;
- a payload of two `uint`s, `plot` and `lod`, declared `taskPayloadSharedEXT`;
- the README's field, and `InView` as App A's.

Its edge cases:

- a number at or past `kPlots` launches nothing;
- a plot out of the [[view]] launches nothing;
- every task workgroup calls `EmitMeshTasksEXT`, outside every `if`, with 0 for nothing.

@byhand
Q: The plot's number from `gl_WorkGroupID.x` alone?
A: Both rows make plots 0 to 40 959, the north half of the field, 65 m and more from the camera, and nothing nearer is drawn at all: 2 of 8 (run b20).
Q: No test against `kPlots`?
A: Here two rows of 40 960 are exactly the 81 920 plots, so no workgroup is past the last: checked only by reading. App A's last task workgroup is where a check sees this rule (Step 8).
Q: No plot tested against the [[view]]?
A: Every plot of the field launches, the one 70 m to the west too, and its pixel of the map is lit: 7 of 8 (run b03).
Q: Level 2 whatever the distance?
A: The map's wedge is one colour, three of its checks fail, and so does the check of the nearest plots: 4 of 8 (run b01).
Q: The levels changed at 8, 16 and 32 m?
A: The plot 18 m away has level 2 and the plot 40 m away level 3, and the two checks that read them fail: 6 of 8 (run b09).
Q: One mesh workgroup a plot, whatever its level?
A: 16 blades where 64 are due, the ground shows between them, and the nearest plots' mean falls from 0.323 to 0.194: 6 of 8 (run b02).
Q: A task workgroup that returns without the call when its plot is out of the [[view]]?
A: {os|On the course's GPU nothing at all was drawn, in the [[view]] or out of it: the sky, 1 of 8 (run b07).|On Linux the picture was right, 8 of 8 (run b07, Mesa 26.3.3). On Windows, with Mesa 25.2.8, nothing at all was drawn: the sky, 1 of 8. So a run that passes does not show the call is there.} `SPV_EXT_mesh_shader`, in the SPIR-V registry's text (checked only by reading), says of `OpEmitMeshTasksEXT`: "Behaviour is undefined if any invocation terminates without executing this instruction", so another GPU may draw something else.

@nudge
`4u >> lod` is 4, 2 or 1 for levels 0, 1 and 2. What should level 3 launch, and what should a plot out of the [[view]]?

@nudge
Where must `EmitMeshTasksEXT` sit, so that every task workgroup reaches it?

@mine

@seen Still stage 3.

## Step 16 · The mesh shader: the ground and the map {think sim=16}

Two new files, `Shaders/meadow.mesh` and `Shaders/meadow.frag`. The mesh shader, in its first form, makes no grass
yet. The first mesh workgroup of a plot makes the plot's square of ground and, for every second plot each way, its
pixel of the map, coloured by the plot's level. The fragment shader gives each pixel the colour its triangle's
vertices blend to.

**The maths, whole.** A plot of level 0 has four mesh workgroups, numbered 0 to 3 by `gl_WorkGroupID.x`; the ground and
the map's pixel are made once a plot, by the first. `SetMeshOutputsEXT` comes before anything is written: 4 vertices
and 2 triangles for the ground if this is the first workgroup, 4 and 2 more if it also makes the map's pixel, else
none. A workgroup may write nothing, `SetMeshOutputsEXT(0u, 0u)`. Vertices and triangles are written in order, so two
global counters say where the next goes: `Vertex` writes a point in the world, `Triangle` three vertex numbers, and
Step 18's blades use the same two.

**The haze.** A vertex's colour is mixed towards the sky's by its distance d from the camera, 1 - exp(-0.00035 d²):
none at the camera's feet, a third at 34 m, nearly all at 128 m. So the far ground melts into the sky.

**The map.** 320 by 256 pixels would cover a third of the picture, so it shows every second plot each way, 160 by 128.
Plot (column, row), both even, is pixel (16 + column / 2, 16 + row / 2). It is written straight in clip space at depth
0, as App A's cell (Step 12), in `kLodColour` of its level and with no haze: `Corner`. The colour here is an output of
the vertices, not of the triangles: a blade shades from its root to its tip, and the fragment shader gets the blend.
The plot at the camera's feet:

```
uint32_t plot = 81440, column = plot % 320, row = plot / 320;   // column 160, row 254
bool first = true;                                              // gl_WorkGroupID.x is 0: the plot's first mesh workgroup
bool onMap = first && column % 2 == 0 && row % 2 == 0;          // true: column and row both even
uint32_t vertices = (first ? 4 : 0) + (onMap ? 4 : 0);          // 8: the ground's 4 and the map pixel's 4
uint32_t px = 16 + column / 2, py = 16 + row / 2;               // pixel (96, 143): this plot's pixel of the map
float haze = 1 - std::exp(-0.00035f * 34 * 34);                 // 0.333: a third of the sky's colour at 34 m
```

@question 0 0
**The second workgroup.** How many vertices does the same plot's mesh workgroup 1 write, in this step?
@hint
Is it the first?
@worked
0: neither the ground nor the map's pixel. Step 18 gives it blades.
@end

@question 4 0
**Plot 81441.** Its first workgroup: how many vertices?
@hint
Its column is 161.
@worked
4: the ground. 161 is odd, so it has no pixel of the map.
@end

**Write** `meadow.mesh` in its first form as the README declares it:

- `#version 460`, the extension required, local size 1;
- the output [[layout]] `triangles` with `max_vertices = 120, max_primitives = 84` (what Step 18's fullest workgroup
  writes);
- the same block and payload as the task shader;
- the output `vColour` at location 0;
- the README's field, colours and `Random`, `Haze`, `Vertex`, `Corner` and `Triangle`.

Its edge cases:

- `SetMeshOutputsEXT` once, before any output;
- the ground and the pixel by the first workgroup alone;
- the pixel only for even columns and rows;
- no haze on the map.

And `meadow.frag`, plumbing: `#version 460`, `vColour` in at location 0, the colour out with alpha 1.

@byhand
Q: `SetMeshOutputsEXT` never called?
A: `RunApps` stops at stage 3: "The mesh shader says how many vertices and triangles it makes" (run b05).
Q: The ground made by all four workgroups of a plot?
A: A near plot's ground drawn four times over in one place looks like one. Checked only by reading.
Q: Which pixels do the map's checks read?
A: Five, each to within 2 (`Apps/90b/expected.spec`). They are (96, 143) at level 0, (96, 127) at level 1 (plot (160, 222): 16 + 222 / 2 = 127), (96, 105) at level 2 and (96, 55) at level 3. The fifth, (26, 136), is plot (20, 240) far outside the [[view]], which stays the sky.

@nudge
`column / 2u` is a division of `uint`s: which plot's pixel would plot 161 land on, and why does that rule out odd
columns?

@nudge
What does the second, third and fourth workgroup of a plot write in this step?

@mine

@seen Stage 3 passes: the mesh shader says how much it makes. The app runs and still only clears the target to the sky,
which is what the one check of a plot outside the [[view]] expects.

## Step 17 · The pipeline, and a launch of two rows {think sim=17}

Four more steps of `Setup` and a frame that draws. `"shaders"`, `"depth"` and `"pipeline"` are App A's (Step 10), with
this app's three shaders, no face culled, and the set's [[layout]] in place of push constants. `"launch"` spreads 81 920
task workgroups, one a plot, over the [[axes]] of one launch. The launch, with your Lesson 89 function and the limits
of the course's GPU:

```
uint32_t axis = std::min(limits.maxTaskWorkGroupCount[0], 65535u);  // 65535: this GPU's 65536, lowered to what Vulkan promises
GroupCount launch = SplitGroupCount(81920, limits, true);            // {40960, 2, 1}: the fewest rows that hold 81 920
```

(Between the two lines, the copy's x limit is set to `axis`.)

**The contract.** `Setup` runs `"shaders"`, `"device"`, `"scene"`, `"depth"`, `"pipeline"` and `"launch"`;
`"launch"` splits 81 920 over a copy of the limits whose x [[axis]] is at most 65 535, and returns `NotSupported` for 0
on x. Each frame, after its time is written, binds Step 14's set and launches `launch_` in a rendering cleared to the
sky.

Vulkan promises every GPU with task shaders 65 535 task workgroups on each [[axis]] (the Required Limits table gives
`maxTaskWorkGroupCount` the minimum (65535,65535,65535)). A GPU may report more and not deliver it (Deeper, below).
So the app trusts the x [[axis]] only as far as Vulkan promises, in a copy, so its log still says what the GPU
reports. `SplitGroupCount` (Lesson 89, Step 9) returns the fewest rows that hold the
count: 81 920 over 65 535, rounded up, is 2 rows, and 81 920 over 2 is 40 960 across. Every GPU gets these same two
rows. The pipeline is Step 10's with no face culled, since a blade is seen from both sides, and Step 14's set
[[layout]] in place of the push constants. `AddDescriptorSetLayout` ([Lesson 30](lesson:30#step-16), Step 16) gives
the pipeline's [[layout]] what it expects at set 0. The frame binds the set there with `vkCmdBindDescriptorSets`.
Then one call, `vkCmdDrawMeshTasksEXT`, the same every frame: which plots are drawn, and how finely, is decided on the
GPU.

@figure launch

@details Deeper: what one GPU did with its own figure
The learner's AMD Radeon RX 9070 XT ("AMD proprietary driver, 26.10.1 (LLPC)", 24 November) reports 4 294 967 295.
A row of 81 920 ran only workgroups 0 to 16 383 there (`renders/meshlaunch-rx9070xt.out`, the maintainers' probe).
Every shape tried with no [[axis]] past 65 535 ran in full, two rows of 40 960 among them. 81 920 - 65 536 is 16 384:
the driver behaves as if it kept only the low 16 bits of the count.
@end

@byhand
Q: All 81 920 on x?
A: The layer reports the draw, "groupCountX (81920), must be less than or equal to VkPhysicalDeviceMeshShaderPropertiesEXT::maxTaskWorkGroupCount[0] (65536)" (`VUID-vkCmdDrawMeshTasksEXT-TaskEXT-07322`), ten times in the 11 frames and then no more, and stage 4 stops (run b21).
Q: No cap, on this GPU?
A: 8 of 8 (run b24): `SplitGroupCount` gives the same two rows from 65 536. Without the cap the learner's AMD GPU drew the sky and part of the map, and 7 of the 8 checks failed (the learner's run, 24 November). Its capture checks 1 of 8 here too (`renders/amd90.out`). Checked here only by reading: the capped app has not run on a hardware GPU.
Q: `SplitGroupCount` given `false`?
A: 8 of 8 (run b23), as run a22 in Step 10. Checked only by reading.
Q: `maintenance4` never asked for?
A: The layer reports both shader modules (`VUID-RuntimeSpirv-LocalSizeId-06434`), and stage 4 stops (run b22).
Q: The set never bound?
A: The layer reports the draw, "statically uses descriptor set 0, but because a descriptor was never bound, the VkPipelineLayouts are not compatible" (`VUID-vkCmdDrawMeshTasksEXT-None-08600`), then the app crashes, exit code -1073741819: stage 4 stops (run b15).

**Also required.** No face culled, and the depth test `LESS` with depth write and the depth cleared to 1: a blade behind
must not cover one in front, whichever is drawn first. No run here culled a face or left the test out: checked only by
reading. The log line gives the plots, the launch and what an [[axis]] holds, the GPU's own figure: "81920 plots, one
task workgroup each: a launch of 40960 x 2 x 1; an [[axis]] holds 65536".

**Write** the steps `"shaders"`, `"depth"`, `"pipeline"` and `"launch"`, the two lines of the `"device"` step that
require `maintenance4`, and the frame that draws.

@nudge
Step 10's steps carry over nearly word for word. What does `"pipeline"` lose, and what does it gain?

@nudge
Which copy of the limits should the cap change, and which should the log read?

@mine

@seen The ground of every plot in the [[view]], dark green at the camera's feet and paler into the distance, and the
map: a wedge that opens to the north, yellow at its point where the plots are level 0, then two greens, then the dark
of the ground alone. Five of the eight checks pass, all of them the map's.

## Step 18 · The blades {think sim=18}

`Shaders/meadow.mesh` again: the grass. Each mesh workgroup makes 16 blades of its plot. Each is a strip of 3, 2 or 1
pieces by the plot's level, narrowing to a point, bent the way the wind blows, dark at its root and light at its tip.
Nothing stores a blade: everything about it comes from the plot's number and its own. No wind yet: this step's air is
still.

**The maths, whole.** `Random` (the README's hash) turns a number into a value from 0 to 1, always the same for the
same number. A blade's seed is (plot × 64 + blade) × 4: four numbers of its own. They give its place in the plot (x
and z), its height, 0.28 + 0.30 × the third, and its shade, 0.80 + 0.40 × the fourth. Workgroup g makes blades 16 g to
16 g + 15, so a plot of level 0 gets 64 different blades. A piece is two vertices and the tip one more: 3 pieces at
level 0, 2 at level 1, 1 at level 2. So 7, 5 or 3 vertices and 5, 3 or 1 triangles a blade, and at level 3 no blade.
The blade is widened by 1 + 0.8 × the level, so the meadow does not thin out with distance. `SetMeshOutputsEXT` now
gets the blades' share plus Step 16's: 16 times a blade's vertices, 16 times its triangles.

The shape. Up the blade, t goes from 0 at the root to 1 at the tip: piece s is at t = s / pieces. The middle rises by
the height times t and leans by the bend times t², little near the ground, most at the tip. The bend is the wind's
direction on the ground times the lean, the height × (0.15 + 0.75 × strength × gust), with the gust 0 for now. The
piece's two vertices sit half a width to each side of the middle, across the line from the camera, so the blade shows
its face. The half width is 0.011 × the widening, narrowed by 1 - 0.6 t. The colour goes from `kRoot` at the ground to
the tip's, `kTip` × the shade × (0.75 + 0.65 × strength × gust). Each piece but the last is a [[quad]] to the next
piece's two vertices, two triangles; the last piece and the tip are one.

@figure blade

A plot 18 m away, and one blade of the plot at the camera's feet:

```
uint32_t lod = 1;                                    // a plot 18 m away
uint32_t pieces = 3 - std::min(lod, 2u);             // 2 pieces a blade
uint32_t vertices = 16 * (2 * pieces + 1) + 8;       // 88: 16 blades of 5, and the first workgroup's ground and pixel
uint32_t seed = (81440 * 64 + 17) * 4;               // blade 17 of plot 81440: its second workgroup's second blade
float height = 0.28f + 0.30f * Random(seed + 2);     // 0.374 m: from 0.28 to 0.58, by the third number
```

@question 120 0
**The fullest workgroup.** A level-0 plot's first workgroup, on the map: how many vertices?
@hint
16 blades of 7, then Step 16's 8.
@worked
16 × 7 + 8 = 120, the [[layout]]'s `max_vertices`; its triangles, 16 × 5 + 4 = 84, the [[layout]]'s `max_primitives`.
@end

@question 3 0
**Level 1.** How many triangles is one blade?
@hint
Two a piece but the last, and one for the last piece and the tip.
@worked
2 × 2 - 1 = 3.
@end

@question 48 0
**Workgroup 3.** Which blade number does its first blade have?
@hint
Workgroup g makes 16 g to 16 g + 15.
@worked
3 × 16 = 48: blades 48 to 63, the last 16 of a level-0 plot's 64.
@end

**Write** the function `Blade` and its calls in `main`, before the ground, for blade `gl_WorkGroupID.x * 16 + b`. Its
edge cases: no blade at level 3; `3u - min(lod, 2u)` pieces, so `uint` arithmetic never wraps; the triangles counted
from the blade's first vertex, kept before any is written.

@byhand
Q: Every workgroup making blades 0 to 15?
A: A plot of level 0 has the same 16 blades four times over. The picture is the one of a single workgroup a plot, to the last digit of its regions' means: 6 of 8 (run b06).
Q: One piece a blade, whatever the level?
A: 8 of 8 (run b04): the near blades are straight where they should curve, and no check reads a blade's shape. Checked only by reading.
Q: Another hash that scatters as well?
A: It would pass: the checks read the meadow by regions, not blade by blade.
Q: The mesh shader making no blade?
A: The ground alone: the near meadow's pixels scatter by 0.0002 where 0.03 at least is due, 5 of 8 (run b08). With the blades in still air they scatter by 0.0572 (`renders/numbers.out`).

@nudge
`normalize(place - scene.eye.xz)` is the direction over the ground from the camera to the blade. What turns it a
quarter turn, so the width lies across it?

@nudge
Before the blade writes its first vertex, which number must you keep for its triangles?

@mine

@seen A meadow of still grass, every blade leaning a little to the right. The near meadow is made of blades now, and
that check passes; the two that need the wind do not.

## Step 19 · The wind {think sim=19}

`Shaders/meadow.mesh` one last time: the gust. A function gives the gust at a blade's place and this frame's time, from
0 to 1. `Blade` uses it in place of 0: a blade in the gust leans further and its tip is lighter.

**The maths, whole.** The gust is a sine wave of how far the blade's place lies along the wind's direction,
`dot(windDirection, place)` metres, 12 m from crest to crest. Places in a line across the wind are in the gust
together. Taking the time × π off the wave's angle [[moves]] the crests downwind: half a wave a second. Half of the
sine plus a half is 0 in the calm and 1 at the crest: gust = 0.5 + 0.5 sin(dot × 2π / 12 - time × π). Step 18's two
formulas already use it: the lean grows from 0.15 of the height to 0.9, and the tip's colour from 0.75 of its shade to
1.4. The shader has no clock: it reads the block's time, which the app wrote before the frame (Step 14). One place, at
frames 0 and 10:

```
glm::vec2 wind{std::cos(glm::radians(20.f)), std::sin(glm::radians(20.f))};  // the default wind's direction
glm::vec2 place = 3.f * wind;                                                // a place 3 m downwind of (0, 0)
float atFrame0 = 0.5f + 0.5f * std::sin(glm::dot(wind, place) * (6.2831853f / 12.f) - 0.f * 3.14159265f);  // 1: a crest
float atFrame10 = 0.5f + 0.5f * std::sin(glm::dot(wind, place) * (6.2831853f / 12.f) - 1.f * 3.14159265f);  // 0: a trough
```

@question 0.5 0.001
**The origin.** The gust at place (0, 0), at frame 0?
@hint
The dot product is 0, and so is the time.
@worked
0.5 + 0.5 sin(0) = 0.5: halfway.
@end

@question 0.9 0.001
**At the crest.** With the default strength 1 and the gust 1, how much of the height does a blade lean?
@hint
0.15 + 0.75 × strength × gust.
@worked
0.15 + 0.75 = 0.9 of its height.
@end

@question 6 0.001
**How fast.** How many metres does a crest move in one second?
@hint
Half a wave a second, and a wave is 12 m.
@worked
6 m: frame 10 is one second after frame 0, so a crest at frame 0 is a trough there at frame 10, as the trace shows.
@end

**Write** `Gust`, and use it in `Blade`. Its edge cases: the time from the uniform block; 2π / 12 per metre along the
wind; the time taken off, not added, so the crests move downwind.

@byhand
Q: Which part of the picture does the last check read?
A: Region (64, 272) to (256, 320): calm at frame 0, a mean of 0.297, and in the gust at frame 10, 0.459; in still air at frame 10 it is 0.282 (`renders/numbers.out`).
Q: The time written in `Setup` alone, or after the `Submit`?
A: Step 14's runs b10 (7 of 8) and b17 (8 of 8 in each of five runs).

@nudge
`dot(scene.windDirection, place)`: in what unit is it, and what turns it into an angle of the wave?

@nudge
Which sign of the time makes the crests move with the wind, not against it?

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 90
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on Windows
11 with MSVC 19.51 and the course's GPU (lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`), with the course's [[reference]]
framework in place of yours. In a window, `RunApps.bat 90a window` and `RunApps.bat 90b window`; both finished apps ran
so here, each capture checked against its spec, with the validation layer 1.4.357 on, and it reported no error and no
hazard (`renders/window.out`):

@terminal renders/window.out

Two things in these runs are this GPU's, and may differ on yours. Its subgroups are 8 invocations. The runs of
Steps 3 and 5 came out as if it ran a workgroup's subgroups one after another, the first first: the races of Step 5 may
fall another way elsewhere. And one mesh workgroup may write 256 vertices and 256 triangles here
(`renders/numbers.out`), more than either app asks for: 29 and 34, and 120 and 84.

Then play: App A's README suggests `--pan 0.6`, `--pan -0.8` and `--turn 60`, which keep 186, 98 and 140 of the 198
meshlets; App B's, `--strength 0`, `--strength 2 --direction 100` and `--frames 40 --capture_frame 25`. Each of these
ran here with the validation layer 1.4.357 on, and it reported no error and no hazard (`renders/numbers.out`).

@box At work
Renderers that draw by meshlets give each task workgroup a group of them, one an invocation. They test each against
the frustum, against the cone of its triangles' normals (Lesson 91), and, with Lesson 86's pyramid, against what is in
front. The survivors' numbers go in the payload, and one call draws the scene: the CPU never sees which meshlets were
drawn. Fine detail such as grass can be made the way App B makes its blades. A task shader picks the detail a patch
is worth, and a mesh shader makes the geometry, so none of it is ever stored.
@end

# Where this shows up next

- [Lesson 91](lesson:91) is meshlet generation and culling.
