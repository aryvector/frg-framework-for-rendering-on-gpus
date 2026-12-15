lesson: 90
title: Mesh and task shaders
emoji: 🔺
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 89, about ten minutes. A colleague's launch for 2500 meshlets leaves 332 of them undrawn.
Before you open a hint, say how wide each row of the launch `SplitGroupCount` makes is, and where that width comes from
in the shader.

@fixit 89a

# Before you start

@outcome
Two apps in which nothing that is drawn exists before the frame runs, on your framework, and `RunApps` checks both.
App A is a bunny of eleven spheres, cut into 198 meshlets: a task shader tests each meshlet against the [[view]] and
launches a mesh workgroup only for those worth drawing, and the mesh shader writes each one's vertices and triangles,
every triangle in a colour of its own. App B is a meadow of 81 920 plots in the wind: a task shader decides how much
detail each plot is worth at its distance, and a mesh shader makes every blade of grass. Measured first, on the
course's GPU: sixteen meshlets culled by one task workgroup; a mesh shader that takes its slot for its meshlet; a
launch of every meshlet, not of the survivors; and each [[barrier]] left out, five runs each.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A task shader decides {background}

Lesson 89's mesh pipeline had a mesh workgroup for every meshlet, launched by `vkCmdDrawMeshTasksEXT`. With a task
stage, the call launches task workgroups instead, and each task workgroup launches mesh workgroups itself:
`EmitMeshTasksEXT(x, y, z)`, called once, by every invocation, with the same count. Before it, the task shader writes a
payload, a `taskPayloadSharedEXT` variable that every mesh workgroup it launches can read. So a task workgroup can test
its meshlets, as Lesson 85's compute shader tested objects, put the survivors' numbers in the payload, and launch one
mesh workgroup for each: mesh workgroup k draws the meshlet in slot k.

@figure task

The survivors are counted in shared memory, a slot each from `atomicAdd`, as Lesson 85 counted on the GPU. The count is
read by every invocation at the launch, so the workgroup's invocations must all have counted first: a [[barrier]],
GLSL's `barrier()`, as [Lesson 57](lesson:57) used it for shared memory.

## Step 2 · Measured: sixteen meshlets, one task workgroup {background}

Sixteen meshlets, each a [[quad]] inset in its cell of a 4 by 4 grid, its red channel its number plus 1. One task
workgroup of 16 invocations tests each meshlet's bounds, a circle of radius 0.2, against the region from -0.5 to 0.5
(`renders/measure90.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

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

The course's GPU's subgroups are 8 invocations (case 1). Without the [[barrier]] before the launch, the count was read as 2
in every run: meshlets 5 and 6 are tested by the first 8 invocations, 9 and 10 by the second 8, which had not counted
yet when the count was read. Without the [[barrier]] after the count was set to 0, every run was right. With every
invocation setting it to 0 and no [[barrier]] after it, 9 and 10 were drawn and 5 and 6 lost, every run: the second 8
set the count back to 0 after the first 8 had counted 5 and 6. With every invocation setting it and the [[barrier]] kept,
every run was right: the [[barrier]] after the 0 is what keeps a late 0 from wiping a count. The layer reported no error
for any of them.

Each missing [[barrier]] leaves a race: two invocations touch the count with nothing to order them, and Vulkan leaves
the result undefined. What a GPU does then depends on how it runs a workgroup's invocations. Every run here came out as if this one ran
the 8 that hold invocation 0 first (the order itself was not observed), which would be why one invocation setting
the 0 with no [[barrier]] after it came out right in every run. App A's task shader has 32 invocations, four subgroups of 8, and the same two [[barriers]]; Step 5 leaves each out
of the finished app, and then [[moves]] the 0 to the last invocation: without the [[barrier]] after it, the app crashes
in every run. A run that comes out right says nothing of the next GPU: both [[barriers]] stay.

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
asks whether that sphere reaches into the [[view]]; the workgroup counts the meshlets it keeps, as in Step 1, and launches
that many mesh workgroups. A mesh workgroup writes its meshlet: 25 vertices, its triangles, and for each triangle a
colour of its own, the meshlet's tint in the light that triangle's facet gets. That colour cannot go through the
vertices. A meshlet's triangles share their vertices, and a `flat` output gives a triangle the value of its provoking
vertex ([Lesson 22](lesson:22#step-4), Step 4), which is also another triangle's. A mesh shader has outputs that
belong to the triangle instead: `perprimitiveEXT`.

What is culled is, by its nature, not in the picture. So each mesh workgroup also lights one cell of a map in the
corner, its meshlet's: a row for each task workgroup, a cell for each meshlet. The cell's colour says how many mesh
workgroups its task workgroup launched, from a dull blue for few to amber for all 32: that is what tells culling in
the task shader from launching every meshlet and throwing some away later. The finished reference app, from its log
and its picture (`renders/appvariants.sh`, of which more in Step 5; `renders/appvariants.out`):

@terminal renders/appvariants.out 1-11

157 of the 198 meshlets are kept. The fifth task workgroup keeps 16 of its 32 and culls the tail's; the seventh, whose
six meshlets are the last of the hind foot, keeps none and launches nothing.

**App B, a meadow in the wind.** A field of 320 by 256 plots of grass, each half a metre square: 81 920 plots, 160 m by
128 m, seen from the middle of its south edge. One task workgroup is one plot. It asks whether the plot is in the [[view]],
with App A's test, and then how far away it is, because a blade 40 m away is narrower than a pixel and does not need
seven vertices:

@figure field

A plot's task workgroup launches 4, 2 or 1 mesh workgroups by that level of detail, and each mesh workgroup makes 16
blades out of nothing but the plot's number: a hash of the number gives every blade its place, its height and its
shade, the same every frame. Past 56 m a plot is one mesh workgroup that makes the ground and no grass; outside the
[[view]] it launches nothing at all. The wind is a gust that crosses the field, a wave of the place and the time, and the
time comes from a uniform buffer the app writes every frame ([Lesson 30](lesson:30)). A map in the corner, one pixel
for every second plot each way, shows each plot's level.

And 81 920 task workgroups are more than one axis of a launch holds: on the course's GPU "an axis holds 65536 groups"
(Lesson 89, Step 2). The app trusts the x axis no further than 65 535, the least Vulkan promises (Step 17).
`SplitGroupCount` (Lesson 89, Step 9) spreads them over two rows, and each workgroup makes its
plot's number from its place in both. The reference app's log and three of its picture's regions, which Step 5
explains:

@terminal renders/appvariants.out 567-576

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework and the
validation layer 1.4.357 (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by
`renders/make_variants.py`; every line of what was said is in `renders/appvariants.out`). Four of App A's changes are
races between a workgroup's invocations, and one of App B's is a race with the GPU itself: each of those five was run
five times, with Mesa's shader cache off (as in Step 3's program), and every run that left a picture had it put to
the same checks:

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
| a10 | 90 | the count set to 0 by invocation 31, no [[barrier]] after it | stage 4 | a crash, exit code 139, in each of five runs |
| a11 | 90 | the slot from a plain addition, not `atomicAdd` | stage 3 | "Each meshlet kept takes a slot of its own" |
| a12 | 90 | the task shader never calls `EmitMeshTasksEXT` | stage 3 | "The task shader launches the mesh workgroups" |
| a13 | 90 | the invocation's number alone taken as the meshlet | stage 5, 3 of 7 | every workgroup tests meshlets 0 to 31: 26 cells, all in the first row |
| a15 | 90 | the device without `taskShader` | stage 4 | a validation error at the pipeline |
| a16 | 90 | the mesh shader never calls `SetMeshOutputsEXT` | stage 5, 2 of 7 | nothing drawn |
| a17 | 90 | `SetMeshOutputsEXT` told 32 triangles for every block | passes, 7 of 7 | none |
| a34 | 90 | the pipeline made without the depth test | passes, 7 of 7 | none |
| a14 | 89 | no test against the count of meshlets | stage 5, 6 of 7 | a cell lit past the last meshlet, number 207's |
| a20 | 89 | `maintenance4` never asked for | stage 4 | a validation error at each shader's module |
| a21 | 89 | the push-constant range, and the push, for `VERTEX` | stage 4 | two validation errors at the pipeline, then a crash, exit code 139 |
| a22 | 89 | `SplitGroupCount` told there is no task shader | passes, 7 of 7 | none |
| a23 | 89 | one task workgroup launched, not seven | stage 5, 3 of 7 | meshlets 0 to 31 alone |
| a24 | 89 | the stages said to hold a vertex shader too | stage 4, exit code 1 | the app's own check: `Setup` fails at `"pipeline"` |
| a30 | 22 | the colour a `flat` output of the vertices, written at each triangle's first vertex | stage 5, 5 of 7 | the head's two triangles each in the colour of the square to their right |
| a31 | 22 | every triangle clockwise seen from outside | stage 5, 4 of 7 | the outer faces culled: the inside of each sphere's far half shows |
| a32 | 22 | the pipeline told that clockwise faces are the front | stage 5, 2 of 7 | the same inside, and no map: its cells are culled too |
| a33 | 22 | the normal from the two edges in the other order | stage 5, 4 of 7 | the light on the wrong side of every facet |
| a35 | 22 | the map cell's two triangles clockwise on the screen | stage 5, 5 of 7 | no map: every cell culled |
| b01 | 90 | every plot in the [[view]] given level 2 | stage 5, 4 of 8 | the map's wedge all one colour; the nearest plots thin |
| b02 | 90 | one mesh workgroup a plot, whatever its level | stage 5, 6 of 8 | 16 blades where 64 are due: the nearest plots' mean 0.194, not 0.323 |
| b03 | 90 | no plot tested against the [[view]] | stage 5, 7 of 8 | the map lit outside the [[view]] |
| b04 | 90 | every blade one triangle, whatever the level | passes, 8 of 8 | none |
| b05 | 90 | the mesh shader never calls `SetMeshOutputsEXT` | stage 3 | "The mesh shader says how many vertices and triangles it makes" |
| b06 | 90 | every mesh workgroup of a plot makes blades 0 to 15 | stage 5, 6 of 8 | b02's picture: the same 16 blades four times |
| b07 | 90 | a task workgroup whose plot is out of the [[view]] returns without `EmitMeshTasksEXT` | stage 5, 1 of 8 | nothing drawn: the sky alone |
| b08 | 90 | the mesh shader makes no blade | stage 5, 5 of 8 | the ground alone: its pixels do not scatter |
| b09 | 90 | the levels changed at 8, 16 and 32 m, not at 8, 24 and 56 | stage 5, 6 of 8 | the plot 18 m away drawn at level 2, the plot 40 m away as its ground alone |
| b10 | 30 | the uniform buffer written in `Setup` alone | stage 5, 7 of 8 | frame 10 drawn with frame 0's wind |
| b11 | 30 | the set layout's binding for the task stage alone | stage 4 | a validation error at the pipeline, then a crash, exit code 139 |
| b12 | 30 | the set never written | stage 4 | a validation error at the draw, 10 reports in all |
| b13 | 30 | the set layout says storage buffer | stage 4, exit code 1 | the framework's allocator refuses the set: `Setup` fails at `"scene"` |
| b14 | 30 | the buffer made with storage usage | stage 4 | a validation error at the set's write |
| b15 | 30 | the set never bound | stage 4 | a validation error at the draw, then a crash, exit code 139 |
| b16 | 30 | the C++ block's `eye` three floats, not four | stage 5, 7 of 8 | the wind read 4 bytes off, the time past the buffer's end: the nearest plots' mean 0.250 |
| b17 | 30 | each frame's time written after its `Submit` | passes, 8 of 8, in each of five runs | none |
| b20 | 89 | the plot's number from `gl_WorkGroupID.x` alone | stage 5, 2 of 8 | the north half of the field twice, and nothing near the camera |
| b21 | 89 | all 81 920 task workgroups on x | stage 4 | a validation error at the draw, 10 reports in all |
| b22 | 89 | `maintenance4` never asked for | stage 4 | a validation error at each shader's module |
| b23 | 89 | `SplitGroupCount` told there is no task shader | passes, 8 of 8 | none |
| b24 | 90 | the x axis not capped at 65 535 | passes, 8 of 8 | none here; on the learner's AMD GPU, 7 of 8 checks failed (Step 17) |

The lessons are those each mistake belongs to: this lesson's (90), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Eight mistakes pass, each for a reason measured and said
where the code is written. One passes because the cap changes no number on this GPU: the x axis not capped (b24). Two are one mistake, made in both apps: the launch worked out from the mesh limits (a22,
b23), which on this GPU are the task limits too (Lesson 89, Step 2). Two are races that this GPU happens to win every
time: the [[barrier]] after the count's 0 (a07), and the uniform buffer written after the frame is submitted (b17). And
three draw what no check reads: four triangles too many at a pole (a17), spheres without a depth test (a34), and every
blade a single triangle (b04).

The [[barriers]] once more, now with 32 invocations in four subgroups. Run a06 is Step 3's first case: a workgroup's
first 8 invocations reach the launch before the other 24 have counted. Run a07 passes, as its like did in Step 3, and
run a10 shows what that is worth: with the 0 written by invocation 31, in the last subgroup, the same missing
[[barrier]] crashed the app in every run. Why it crashes was not measured; likely the invocations before it counted on
from whatever the shared memory held, and `atomicAdd` then handed out slots far past the payload's 32. `RunApps` can
check that a [[barrier]] is there (stage 3), not that both are.

Run a05 is the mistake the map's colours are for. Its bunny passes every check of the reference app's, and its map
lights the same 157 cells, cell for cell (its map is in `renders/appvariants.out`, the reference app's in
`renders/numbers.out`), after launching every meshlet: only the size of the launch, which a mesh shader reads as `gl_NumWorkGroups`, says that nothing was
culled before the mesh stage.

At stage 4 the layer names the rule that was broken. Your framework's messenger answers the layer with `VK_FALSE`, so
a reported call still goes on to the driver, and what the driver then does with it is its own affair (the tests'
messenger answers `VK_TRUE`, and there the layer stops the call). Three of these runs end in a crash after the
layer's report (a21, b11, b15), and one crashes with no report at all (a10). Two more are stopped by your framework
before the call that would fail: the stages by `ValidateMeshStages` (a24), and the set's [[layout]] by its allocator
(b13).

# Part 2 · Where the code goes

## Step 6 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/90a/Source/` (new) | `main.cpp`, `Bunny.hpp`, `Bunny.cpp`, `Shaders/bunny.task`, `Shaders/bunny.mesh`, `Shaders/bunny.frag` | 7 to 12 |
| `Apps/90b/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`, `Shaders/meadow.task`, `Shaders/meadow.mesh`, `Shaders/meadow.frag` | 13 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, and a block
of GLSL to copy, which the checks depend on to the number and which this lesson is not about: for App A the bunny's
spheres with `GridPoint`, `MeshletBound`, `Tint` and `kLight`; for App B the field's numbers, its colours and
`Random`) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`,
derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every
frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app
also uses two older lessons, where it needs them:

- App A uses [Lesson 89](lesson:89) (what a mesh pipeline needs before it is made: its stages checked, `maintenance4`
  when the SPIR-V needs it, the stages its push constants are for, a launch within the limits, and nothing done past
  the last meshlet) and [Lesson 22](lesson:22) (a triangle's three vertices in order, which decides its front face and
  its normal; and the provoking vertex, which is why a triangle's colour cannot go through shared vertices).
- App B uses [Lesson 30](lesson:30) (a uniform buffer behind a set: a set layout that agrees with the shaders' block
  in type, binding and stages, a pool, a set written before it is used) and [Lesson 89](lesson:89) again (a launch
  spread over two axes, and a workgroup's number made from its place in both).

`RunApps 90` runs both apps, App A and then App B, each through the five stages; `RunApps 90a` runs only App A. Run
`RunApps.bat 90a` (Linux: `./RunApps.sh 90a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a device for mesh shaders {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Bunny.hpp` and `Bunny.cpp`. The class
`Apps::Bunny` makes a device that can run task and mesh shaders; each frame, it clears the whole target to the
picture's background and leaves it in the layout the framework expects. Its input is the command line, which the
framework reads; its result, a captured frame of one colour. A GPU without the extension or either of its two features
is not chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework logs before
it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that has both stages.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order
   and logs the first that fails. The first is `"device"`: a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step
   16) that asks for a queue family that can draw, requires the extension `VK_EXT_mesh_shader`, and requires two
   features of its `VkPhysicalDeviceMeshShaderFeaturesEXT`: `meshShader` and `taskShader`. The task and mesh stages are
   the extension's, each with a feature of its own (Lesson 89, Step 1). Required, each is a must: the framework
   chooses a GPU that has them all ([Lesson 37](lesson:37#step-15), Step 15). The course's GPU has both (Lesson 89,
   Step 2).
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **The background, then the layout the framework reads.** `vkCmdClearColorImage` fills it with the background,
   (0.055, 0.065, 0.095): until Step 10 draws, that is the whole picture. Then the target goes to its `FinalLayout()`,
   the layout the framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: `main` alone, which returns what `FRG::Framework::Run` (declared in `Framework/Run.hpp`) gives for
   `Apps::Bunny`.
2. `Bunny.hpp`: the class `Bunny`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides, `Setup` and `ExecuteIteration`, and a private function `MakeDevice`.
3. `Bunny.cpp`: in an unnamed namespace, the constant `kBackground`, a `VkClearColorValue` of `0.055f`, `0.065f`,
   `0.095f` and `1.f`. The constructor passes the name `"Bunny"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which calls `MakeDevice()`.
5. `MakeDevice`: a `DeviceFeatureSet`; its `GraphicsOperations()`, then `RequireExtension()` of
   `VK_EXT_MESH_SHADER_EXTENSION_NAME`, then `Require()` of the two members of
   `VkPhysicalDeviceMeshShaderFeaturesEXT`, `meshShader` and `taskShader`; return `CreateDevice` given that set, moved
   in: a feature set cannot be copied.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect; clear it with `vkCmdClearColorImage` to `kBackground`, over its one level and one
   layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Bunny`, derived from `FRG::Framework::App`, in `Source/Bunny.hpp` and `Source/Bunny.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the extension `VK_EXT_mesh_shader` and its features `meshShader` and `taskShader`, all three required | a pipeline may hold a task stage only with the feature: "If the taskShaders feature is not enabled, stage must not be VK_SHADER_STAGE_TASK_BIT_EXT" (`VUID-VkPipelineShaderStageCreateInfo-stage-02092`). Measured in the finished app, `taskShader` left out: the layer reports the pipeline, "pStages include Task Shader but taskShader feature was not enabled", the run ends with code 1, and stage 4 stops (run a15).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | "Once per frame: a second Submit is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by ExecuteIteration's caller" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/bunny.task`, which Step 8 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape of the class. `Require` takes a pointer to a member,
`&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader`, and returns the set, as `RequireExtension` does, so the calls
chain after `GraphicsOperations()`. A `VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one
layer, is "the whole target". The trap: `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Bunny>(argc, argv)

kBackground = (0.055, 0.065, 0.095, 1)
Bunny(): App("Bunny", "A bunny of spheres in meshlets: ...")

Setup: return RunSteps("Setup", { "device": MakeDevice() })

MakeDevice:
    features = DeviceFeatureSet
    features.GraphicsOperations()
        .RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(meshShader).Require(taskShader)
            (members of VkPhysicalDeviceMeshShaderFeaturesEXT)
    return CreateDevice(move(features))

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kBackground,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/bunny.task`, which Step 8 writes.

## Step 8 · The task shader {think}

@job
`Shaders/bunny.task`, new: the shader of a task workgroup of 32 invocations. Invocation i of workgroup g tests meshlet
32 g + i against the [[view]]. The workgroup counts the meshlets it keeps, writes each one's number into a slot of the
payload, and launches one mesh workgroup for each. Its inputs: the push constants, a matrix and the number of
meshlets, and the README's scene. Its results: the payload and the launch. No C++ changes in this step: the app does
not use the shader until Step 10, so only stage 3 reads it.

@idea
1. **One invocation, one meshlet.** The workgroup's number is its place in the launch on both axes,
   `gl_WorkGroupID.x + gl_WorkGroupID.y × gl_NumWorkGroups.x` (Lesson 89, Step 2): this launch is one row of 7, but
   `SplitGroupCount` may spread a launch over rows on another GPU. The meshlet is that number times 32, plus
   `gl_LocalInvocationIndex`, the invocation's number in its workgroup, 0 to 31.
2. **Past the last meshlet, nothing.** Seven workgroups of 32 are 224 invocations for 198 meshlets. Lesson 89's
   `SplitGroupCount` warns of it (Step 9): a launch can hold more than there is work, and the shader must do nothing
   past the count. The count comes with the push constants. It is tested first, before anything is read for that
   meshlet: the scene has no sphere 11.
3. **A sphere round the meshlet.** `MeshletBound` (the README's) gives the block's middle point and the distance from
   it to the farthest of its four corners: everything the meshlet draws is inside that sphere.
4. **The [[view]]'s four sides, as planes.** A clip position is inside the [[view]] when x and y are each between -w and w
   ([Lesson 24](lesson:24#step-2), Step 2). x is the matrix's first row times the point, y its second, w its fourth.
   So "w + x is not negative", the left side's test, is the fourth row plus the first, times the point: four numbers
   times (x, y, z, 1), which is a plane. The right side is the fourth row minus the first; the bottom and the top, the
   fourth plus and minus the second. Divided by the length of the plane's first three numbers, its value at a point is
   that point's distance from the side, in the world's units, positive inside.
5. **Kept unless whole outside one side.** A sphere is out of the [[view]] when its centre is further outside one side
   than its radius: the distance is below minus the radius. The centre alone is the wrong test: Lesson 85, Step 2
   measured it culling objects that were partly in the region, and here it would cut holes at the picture's edge.
6. **Counted in shared memory, with a slot each.** The count is a `shared uint`, which holds whatever was there
   ([Lesson 57](lesson:57#step-5), Step 5): invocation 0 sets it to 0, then a `barrier()` so that nobody adds before
   that. Each invocation that keeps its meshlet takes the slot `atomicAdd` returns, the count before its own 1 (Lesson
   85, Step 3), and writes the meshlet's number into the payload there.
7. **Counted, then launched.** A second `barrier()`: every meshlet kept is counted and written before anyone reads the
   count (Step 3). Then every invocation calls `EmitMeshTasksEXT` with the count, 1 and 1.

@figure sides

@plan
1. `Shaders/bunny.task`: GLSL version 460, the extension `GL_EXT_mesh_shader` required; a local size of 32 on x.
2. The push-constant block `View`: a `mat4`, `viewProjection`, then a `uint`, `meshletCount`.
3. The struct `Payload`, one array of 32 `uint` called `meshlet`; a variable of it, `payload`, declared
   `taskPayloadSharedEXT`. A `shared` `uint`, `kept`.
4. The README's scene: `kSpheres`, `kStacks`, `kSlices`, `kBlock`, `GridPoint`, and under them `MeshletBound`.
5. A function `InView` of a `vec4`, the sphere: the matrix's rows from `transpose()`; the four sides, the fourth row
   plus and minus the first, and plus and minus the second; for each, if the side's `dot()` with the centre and 1 is
   below minus the radius times the `length()` of the side's first three numbers, return `false`; after all four,
   `true`.
6. `main`: if `gl_LocalInvocationIndex` is `0u`, set `kept` to `0u`; then `barrier()`.
7. The workgroup's number from `gl_WorkGroupID` and `gl_NumWorkGroups`; the meshlet, that times `32u` plus
   `gl_LocalInvocationIndex`.
8. If the meshlet is below `meshletCount` and `InView()` of `MeshletBound()` of it: write the meshlet into the
   payload at the slot `atomicAdd()` of `kept` and `1u` returns.
9. `barrier()`; then `EmitMeshTasksEXT()` of `kept`, `1u` and `1u`, outside every `if`.

@rules
`Source/Shaders/bunny.task`, `#version 460`, the extension `GL_EXT_mesh_shader` required | stage 3 checks this file (the spec's `shader` line), and the extension is what gives GLSL its task and mesh stages. 460 is the app's choice, not the compiler's rule: glslang compiled all three shaders at 450 as well, to SPIR-V of the same size (`renders/glsl.out`, case 3).
a local size of 32; the payload a struct of one array of 32 `uint`, declared `taskPayloadSharedEXT`; the push block a `mat4` then a `uint` | the mesh shader declares the same payload and the same block (Step 9), and the app pushes a matrix and a count laid out so (Step 10). 32 slots for 32 invocations: each can keep its meshlet.
the meshlet is the workgroup's number times 32 plus `gl_LocalInvocationIndex` | Measured, the invocation's number alone: every workgroup tests meshlets 0 to 31: 26 cells of the map's first row are lit and none of any other, and the head is not drawn: 3 of 7 (run a13).
a number at or past `meshletCount` keeps nothing | Lesson 89, Step 9's warning. Measured, no such test: 224 invocations test 224 numbers, and the scene has no sphere for number 207: on the course's GPU a meshlet was kept and drawn for it all the same, and its cell, the sixteenth of the map's last row, is lit: 6 of 7 (run a14, whose map `renders/appvariants.out` prints cell by cell). What a shader reads past the end of `kSpheres` is not defined.
kept when the sphere is not whole outside any of the four sides: distance no less than minus the radius | Measured, every meshlet kept: the tail's cells are lit, and a full launch where 16 were due: 5 of 7 (run a03). Measured, the centre alone: 141 meshlets kept, not 157; meshlet 0, on the body, is gone from the picture's right edge: 5 of 7 (run a04).
`kept` set to 0 by invocation 0 alone, then a `barrier()` | shared memory starts with whatever was there (Lesson 57, Step 5). Measured, no [[barrier]] after the 0: 7 of 7, in each of five runs (run a07): the runs came out as if this GPU ran the 8 invocations that hold invocation 0 first (Step 3). It is a race all the same. Measured, the 0 set by invocation 31 and no [[barrier]] after it: a crash, exit code 139, in each of five runs (run a10). Measured, the 0 set by every invocation and no [[barrier]] after it: each workgroup launches only what its last 8 invocations kept, 29 meshlets in all, in each of five runs (run a09). This [[barrier]], the one after the 0, is checked only by reading it: stage 3 finds an `OpControlBarrier` as long as either [[barrier]] is there.
each meshlet kept takes its slot from `atomicAdd` | stage 3 requires `OpAtomicIAdd`. Measured, a plain `kept++`: stage 3 stops (run a11). What two invocations that are handed one slot draw was not run.
a `barrier()` after the tests, then `EmitMeshTasksEXT` of the count, 1 and 1, by every invocation | stage 3 requires `OpControlBarrier` and `OpEmitMeshTasksEXT`. Measured, no [[barrier]] before the launch: in each of five runs every workgroup launched what its first 8 invocations had kept, 46 mesh workgroups in all, not 157: 3 of 7 (run a06). Measured, no [[barrier]] at all: stage 3 stops (run a08). Measured, the call left out: the shader still compiles (`renders/glsl.out`, case 4), and stage 3 stops (run a12).
the launch is the count, not 32 | Measured, 32 launched: the picture is right but the fifth workgroup's cells are the colour of a full launch: 6 of 7 (run a02); the slots past the count are never written, and Step 2 measured such mesh workgroups drawing meshlet 0.

@checks The three checks of stage 3 are this file's. The app still only clears the target, so of the picture's seven checks the two that expect the background pass.

@hint
`gl_LocalInvocationIndex` is a `uint` from 0 to 31; `gl_WorkGroupID` and `gl_NumWorkGroups` are `uvec3`. In GLSL a
matrix is indexed by column: `transpose(m)[k]` is row k of m. `vec4[4](a, b, c, d)` makes an array of four.
`atomicAdd` on a `shared uint` returns the value before the add. The trap: `EmitMeshTasksEXT` must not sit inside the
`if` that keeps a meshlet; every invocation calls it.

@pseudo
#version 460, extension GL_EXT_mesh_shader : require
local size x 32
push constants View { mat4 viewProjection; uint meshletCount; } view
struct Payload { uint meshlet[32]; }; taskPayloadSharedEXT payload
shared uint kept
the README's scene, and MeshletBound

InView(bound):
    rows = transpose(view.viewProjection)
    sides = rows[3] + rows[0], rows[3] - rows[0],
            rows[3] + rows[1], rows[3] - rows[1]
    for each side:
        if dot(side, (bound.xyz, 1)) < -bound.w * length(side.xyz):
            return false
    return true

main:
    if gl_LocalInvocationIndex == 0: kept = 0
    barrier()                    (the count is 0 before anyone adds)
    group = gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x
    meshlet = group * 32 + gl_LocalInvocationIndex
    if meshlet < view.meshletCount and InView(MeshletBound(meshlet)):
        payload.meshlet[atomicAdd(kept, 1)] = meshlet
    barrier()                    (every meshlet kept counted and written)
    EmitMeshTasksEXT(kept, 1, 1)              (every invocation)

@mine

@seen Stage 3 passes: the task shader launches, takes its slots from `atomicAdd` and has a [[barrier]]. The app runs and draws its background alone, which is all that two of the seven checks expect.

## Step 9 · The mesh shader and the fragment shader {think}

@job
`Shaders/bunny.mesh` and `Shaders/bunny.frag`, new. A mesh workgroup, one invocation, reads which meshlet it draws
from the payload, at the slot that is its own workgroup number, and writes that meshlet as a small mesh: its 25
vertices, and its 28 or 32 triangles, each with a colour of its own, which for now is the meshlet's tint. The fragment
shader gives every pixel of a triangle that triangle's colour. Inputs: the payload, the push constants and the README's
scene. Result: one meshlet's mesh. The app does not use them yet: Step 10 builds the pipeline.

@idea
1. **A slot, not a meshlet.** A mesh workgroup knows its place in the launch, `gl_WorkGroupID`, and the payload of the
   task workgroup that launched it. Its number, k, is a slot: slot k holds the k-th meshlet kept (Step 2 measured the
   mesh shader that took k for the meshlet). From the meshlet's number come its sphere, its block, and the block's
   first stack and slice.
2. **How much, before anything.** `SetMeshOutputsEXT` says how many vertices and triangles this workgroup writes
   (Lesson 89, Step 1): 25 vertices, and 32 triangles, or 28 for a block that touches a pole. The declaration at the
   top says the most any workgroup may write, `max_vertices` and `max_primitives`.
3. **The vertices.** Vertex 5r + c is the block's point at row r and column c: `GridPoint` (the README's) gives it in
   the world; times the matrix, it is the vertex's position. The points in the world are kept in an array: Step 11
   needs them for the light.
4. **The triangles, each in order.** A square's corners: a top left, b below a, d right of a, c below d. Its two
   triangles are (a, b, d) and (d, b, c): each goes round counter-clockwise seen from outside the sphere, which is
   what makes it a front face ([Lesson 08](lesson:8#step-4), Step 4 teaches it, and [Lesson 22](lesson:22#step-3),
   Step 3 uses it; the pipeline of Step 10 culls the back faces).
   A square is named by the stack of its top edge. On stack 0 that edge's points are all the pole, so a square there
   has no (a, b, d): a and d are one point. A square on stack 11 has its bottom edge on stack 12, the other pole, and
   no (d, b, c).
5. **The colour belongs to the triangle.** `perprimitiveEXT` makes an output an array with one entry a triangle,
   written beside the triangle's three vertex numbers, and the fragment shader declares its input the same way. A
   `flat` output of the vertices could not do it: it gives a triangle its provoking vertex's value, its first vertex's
   here (Lesson 22, Step 4), and the 12 inner vertices of a block's top four rows are each the first vertex of two
   triangles: of the second triangle of one square and of the first triangle of the square to its right.

@figure square

@plan
1. `Shaders/bunny.mesh`: version 460, the extension required; a local size of 1 on x; the output [[layout]]: `triangles`,
   `max_vertices` 25, `max_primitives` 32.
2. The same `View` block and the same `Payload`, declared `taskPayloadSharedEXT`, as the task shader.
3. The output `pColour`, an array of `vec3` at location 0, declared `perprimitiveEXT`.
4. The README's scene, without `MeshletBound`, and `Tint`. Two globals: `gPoint`, an array of 25 `vec3`, and
   `gTriangles`, a `uint`.
5. A function `Triangle` of three vertex numbers and a tint: write the three numbers into
   `gl_PrimitiveTriangleIndicesEXT` at `gTriangles`, the tint into `pColour` at `gTriangles`, and add 1 to
   `gTriangles`.
6. `main`: the meshlet, the payload's entry at `gl_WorkGroupID.x`; its sphere and block; the block's first stack and
   first slice.
7. The triangle count: 28 if the first stack is `0u` or the block ends at `kStacks`, else 32.
   `SetMeshOutputsEXT()` of 25 and that count.
8. For each vertex v from 0 to 24: `GridPoint()` of the sphere, the first stack plus v over 5, the first slice plus v
   modulo 5, into `gPoint`; `gl_MeshVerticesEXT` of v gets `gl_Position`, the matrix times the point with w 1.
9. `gTriangles` to `0u`. For each row and column of squares, with a, b, c, d as above: unless the square's stack is 0,
   `Triangle()` of a, b, d; unless its next stack is `kStacks`, `Triangle()` of d, b, c; both with `Tint()` of the
   meshlet.
10. `Shaders/bunny.frag`: version 460, the extension required; the input `pColour`, a `vec3` at location 0, declared
    `perprimitiveEXT`; the output a `vec4` at location 0: the colour with alpha 1.

@rules
the meshlet is the payload's entry at `gl_WorkGroupID.x` | Step 2. Measured in the finished app, the workgroup's number taken as the meshlet: every task workgroup's mesh workgroups draw meshlets 0, 1, 2 and on, up to 31, the body's and the haunch's, and only the map's first row is lit, all 32 cells of it: 3 of 7 (run a01).
`SetMeshOutputsEXT` before any output is written, with the counts this workgroup writes: 25, and 28 or 32 | it says how much of the output is the mesh. Measured in the finished app, never called: nothing is drawn, not one cell of the map: 2 of 7 (run a16). SPIR-V's mesh-shader extension (SPV_EXT_mesh_shader) says of `OpSetMeshOutputsEXT`: "Behavior is undefined if there is any control flow path to an output write that is not preceded by this instruction", so nothing drawn is only what this GPU did. Measured, 32 triangles for every block: 7 of 7 (run a17). A block at a pole writes 28, and the other 4 are triangles of whatever the memory held; on this GPU they drew nothing a check reads. Checked only by reading it.
the output declared as triangles, with `max_vertices` 25 and `max_primitives` 32, and a local size of 1 | the most this shader writes, checked against the GPU in Step 10; one invocation writes the whole meshlet. Step 12 raises both for the map's cell.
the triangles (a, b, d) and (d, b, c), with a top left, b below a, d right of a, c below d | counter-clockwise seen from outside (Lesson 22, Step 3). Measured in the finished app, each triangle's last two vertices swapped: every outer face is culled as a back face, and what shows is the inside of each sphere's far half: the two triangles of the head and the one at the picture's edge are wrong, 4 of 7 (run a31).
the colour a `perprimitiveEXT` output, one entry a triangle, in the mesh shader and in the fragment shader | Lesson 22, Step 4: a `flat` output is the provoking vertex's. Measured in the finished app, the colour a `flat` output written at each triangle's first vertex: each of the two triangles the checks read shows the colour of the square to its right, rgb(109, 49, 26) where rgb(140, 63, 34) is due, and rgb(77, 35, 19) where rgb(109, 49, 26) is: 5 of 7 (run a30).
`bunny.frag` requires `GL_EXT_mesh_shader` too | `perprimitiveEXT` is the extension's word. Measured, the line left out: glslang refuses the shader, "syntax error, unexpected IN" at the input's line (`renders/glsl.out`, case 1).

@checks The app draws with these shaders from Step 10 on.

@hint
`gl_MeshVerticesEXT[v].gl_Position` takes vertex v's position, a `vec4`; `gl_PrimitiveTriangleIndicesEXT[t]` takes
triangle t's three vertex numbers, a `uvec3`. A global array, `vec3 gPoint[25];`, can be written in `main` and read in
`Triangle`. The square at row qi, column qj of the block: a is `qi × 5 + qj`, b is a + 5, c is b + 1, d is a + 1.

@pseudo
bunny.mesh:
  #version 460, extension GL_EXT_mesh_shader : require
  local size x 1; out triangles, max_vertices 25, max_primitives 32
  View and Payload as in bunny.task
  location 0: perprimitiveEXT out vec3 pColour[]
  the README's scene, and Tint
  vec3 gPoint[25]; uint gTriangles

  Triangle(a, b, c, tint):
      gl_PrimitiveTriangleIndicesEXT[gTriangles] = (a, b, c)
      pColour[gTriangles] = tint
      gTriangles += 1

  main:
      meshlet = payload.meshlet[gl_WorkGroupID.x]
      sphere = meshlet / 18; block = meshlet % 18
      i0 = (block / 6) * 4; j0 = (block % 6) * 4
      triangles = (i0 == 0 or i0 + 4 == kStacks) ? 28 : 32
      SetMeshOutputsEXT(25, triangles)
      for v from 0 below 25:
          gPoint[v] = GridPoint(sphere, i0 + v / 5, j0 + v % 5)
          gl_MeshVerticesEXT[v].gl_Position =
              view.viewProjection * (gPoint[v], 1)
      gTriangles = 0
      for qi, qj from 0 below 4:
          a = qi * 5 + qj; b = a + 5; c = b + 1; d = a + 1
          if i0 + qi != 0:           Triangle(a, b, d, Tint(meshlet))
          if i0 + qi + 1 != kStacks: Triangle(d, b, c, Tint(meshlet))

bunny.frag:
  #version 460, extension GL_EXT_mesh_shader : require
  location 0: perprimitiveEXT in vec3 pColour
  location 0: out vec4 colour
  main: colour = (pColour, 1)

@mine

@seen As after Step 8: the shaders are there, and the app does not draw with them yet.

## Step 10 · The pipeline, the launch, and the draw {think}

@job
`Bunny.hpp` and `Bunny.cpp` again: five more steps of `Setup`, two options, and a frame that draws. `"shaders"`
compiles the task and the mesh shader before there is a device; `"device"` now also asks for `maintenance4` when their
SPIR-V needs it; `"depth"` makes a depth image; `"pipeline"` checks the stages and builds the pipeline; `"launch"`
works out how many task workgroups one draw launches, within the GPU's limits; `"camera"` makes the matrix. Each frame
clears the target and the depth, pushes the matrix and the count, and launches. Inputs: the three shaders, `--pan` and
`--turn`. Result: the bunny, each meshlet in its tint. A shader that does not compile, stages that do not go together,
a GPU whose mesh shaders cannot write a meshlet, or a launch that does not fit: each is an error from `Setup`.

@idea
1. **The shaders before the device.** Compiled for Vulkan 1.3, a task or mesh shader declares its workgroup size with
   `LocalSizeId`, which needs the `maintenance4` feature (Lesson 89, Step 4), and nothing in the GLSL says so.
   `LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10) compiles a file with no device and returns its SPIR-V
   in a `ShaderCode`; `NeedsMaintenance4` (Lesson 89, Step 10) reads the SPIR-V and answers. So `"shaders"` comes
   first, and `MakeDevice` requires `maintenance4`, a member of `VkPhysicalDeviceVulkan13Features`, when either shader
   needs it.
2. **A depth image.** The spheres overlap, and a meshlet drawn later must not cover a nearer one drawn before.
   `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes an image of the target's size, `D32_SFLOAT`, usable
   as a depth attachment.
3. **The stages, checked before the pipeline.** `ValidateMeshStages` (Lesson 89, Step 8) takes a
   `MeshPipelineStages` and returns a sentence for each rule broken, none here. It costs one call, and Lesson 89, Step
   3 measured what the driver did with a wrong combination let through the validation layer: a crash inside pipeline
   creation.
4. **The pipeline.** `GraphicsPipelineBuilder` (Lesson 21): `AddShader` of the two `ShaderCode`s already compiled, so
   nothing is compiled twice, and of the fragment shader's path; back faces culled, counter-clockwise front faces;
   the target's format; the depth format, the depth test and the depth write. No vertex input: there are no vertices
   until the mesh shader makes them.
5. **Push constants for the stages that exist.** `PushConstantStages` (Lesson 89, Step 8) gives the stage flags a
   range shared by this pipeline's stages must cover: task, mesh and fragment, never `VERTEX`. The same flags go to
   `vkCmdPushConstants`.
6. **A launch within the limits.** `QueryMeshSupport` (Lesson 89, Step 7) returns the device's `MeshLimits`: what one
   mesh workgroup may write, and how many workgroups an axis of a launch holds. 198 meshlets at 32 a task workgroup,
   rounded up, are 7. `SplitGroupCount` (Lesson 89, Step 9), told there is a task shader, returns the launch: 7 by 1
   by 1 here, or 0 by 0 by 0 when one launch cannot hold them.
7. **An extension's command.** `vkCmdDrawMeshTasksEXT` is the extension's, so the framework loaded it when it made
   the device: `Functions()` holds it, and its `Require` says plainly if it is missing
   ([Lesson 10](lesson:10#step-38), Step 38).
8. **The camera.** `Common::Perspective` and `Common::LookAt` (`Common/Maths.hpp`, shipped ready-made) make the matrix
   that takes the world to clip space, y up on the screen. The camera aims left of the bunny, which is what puts the
   bunny's back past the right edge.

@figure setup_a

@plan
1. `Bunny.hpp`: the struct `View`, public: a `glm::mat4`, `viewProjection`, then a `uint32_t`, `meshletCount`. The
   functions `LoadShaders`, `MakeDepth`, `MakePipeline`, `MakeLaunch` and `MakeCamera`. The options `pan_` (`0.f`) and
   `turn_` (`-15.f`). The members `taskCode_` and `meshCode_`, each an `std::optional` of `Shaders::ShaderCode`;
   `stages_`, a `MeshPipelineStages`; `launch_`, a `GroupCount`; `depth_`, an `std::optional` of `Resources::Image`;
   `pipeline_`, an `std::optional` of `Pipelines::Pipeline`; `view_`, a `View`.
2. `Bunny.cpp`: the constants `kMeshlets` (`198u`), `kTaskGroup` (`32u`),
   `kMeshVertices` (`25u`), `kMeshTriangles` (`32u`) and `kDepthFormat` (`VK_FORMAT_D32_SFLOAT`); in the constructor,
   `AddOption()` of `"pan"` and `"turn"`.
3. `Setup`: the steps `"shaders"`, `"device"`, `"depth"`, `"pipeline"`, `"launch"`, `"camera"`, in that order.
4. `LoadShaders`: `LoadShaderCode()` of `ShaderPath()` of `"Shaders/bunny.task"`, moved into `taskCode_`; on failure
   return it; the same for `"Shaders/bunny.mesh"` and `meshCode_`.
5. `MakeDevice`, before `CreateDevice`: if `NeedsMaintenance4()` of either code's SPIR-V, `Require()` of the member
   `maintenance4` of `VkPhysicalDeviceVulkan13Features`; log whether it is on.
6. `MakeDepth`: `ImageBuilder` with the target's width and height, `kDepthFormat`, the usage
   `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`, the name `"depth"`; moved into `depth_`.
7. `MakePipeline`: set `stages_`' task, mesh and fragment to `true`; if `ValidateMeshStages()` returns any sentence,
   return `Failed` with `ErrorCode::InvalidArgument` and the first. Then `GraphicsPipelineBuilder`: `AddShader()` of
   both codes and of the path of `"Shaders/bunny.frag"`; `CullMode::Back`; `FrontFace::CounterClockwise`;
   `AddColorAttachment()` of `TargetFormat()`; the depth format, the depth test with `VK_COMPARE_OP_LESS`, depth
   write; `AddPushConstantRange()` for `PushConstantStages()` of `stages_`, offset `0u`, the size of `View`; moved into
   `pipeline_`.
8. `MakeLaunch`: `QueryMeshSupport()` of the device's physical handle. If its limits' `maxMeshOutputVertices` is below
   `kMeshVertices` or `maxMeshOutputPrimitives` below `kMeshTriangles`: `Failed` with `ErrorCode::NotSupported`. Then
   `Require()` of `"vkCmdDrawMeshTasksEXT"`, asked of `Functions()`; on failure return it.
9. The task workgroups: `kMeshlets` over `kTaskGroup`, rounded up. `launch_` is `SplitGroupCount()` of that, the
   limits and `true`. If its x is `0u`: `Failed` with `ErrorCode::NotSupported`. Log the meshlets, the workgroups and
   the launch.
10. `MakeCamera`: the aim, x `-0.80f` plus `pan_`, y `1.07f`, z `0.f`; the eye, the aim plus 3 times the sine of the
    turn, `0.05f`, and its cosine, the turn in radians; `view_`'s matrix, `Common::Perspective()` of 40 degrees in
    radians, the target's width over its height, `0.1f` and `20.f`, times `Common::LookAt()` of the eye and the aim;
    its count, `kMeshlets`.
11. `ExecuteIteration`, in place of the clear: the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, the depth image, through its depth aspect, to
    `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`; `vkCmdBeginRendering()` on the target's view, cleared to `kBackground`
    and stored, and the depth image's view, cleared to 1.
12. Bind the pipeline; the frame's `SetViewportAndScissor()`; `vkCmdPushConstants()` of `view_`, with `pipeline_`'s `Layout()`, for the
    stages `PushConstantStages()` gives; `Functions()`' `vkCmdDrawMeshTasksEXT` with `launch_`'s x, y and z;
    `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
== The shaders and the device
both shaders compiled before the device; `maintenance4` required when `NeedsMaintenance4` says either's SPIR-V needs it | "If Execution Mode LocalSizeId is used, maintenance4 must be enabled" (`VUID-RuntimeSpirv-LocalSizeId-06434`). The reference app logs "maintenance4 on" (Step 4). Measured, never asked for: the layer reports it at each of the two shader modules, "OpExecutionMode LocalSizeId is used but maintenance4 feature was not enabled", the run ends with code 1, and stage 4 stops (run a20).
== The pipeline
the stages checked with `ValidateMeshStages` before the pipeline is made; a sentence is a failure | Lesson 89, Step 3. Measured, the stages said to hold a vertex shader too: `Setup` fails at `"pipeline"` with the sentence "a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)", exit code 1, and no pipeline is made (run a24).
back faces culled, counter-clockwise front faces | the mesh shader's triangles are counter-clockwise seen from outside (Step 9). Measured, `FrontFace::Clockwise`: every outer face is culled, and the map's cells with them: 2 of 7 (run a32).
the depth test `LESS`, depth write, the depth image cleared to 1 | the spheres overlap, and without the test whatever is drawn last covers what is nearer. Measured, the pipeline made without the depth test: 7 of 7 (run a34): no check reads a pixel where a sphere drawn later covers a nearer one. Checked only by reading it.
one push-constant range of 68 bytes, the size of `View`, for the stages `PushConstantStages` gives, and the push for the same stages | "If a push constant block is declared in a shader and [[layout]] is not VK_NULL_HANDLE, a push constant range in [[layout]] must match the shader stage" (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`, as Vulkan-Docs 1.4.357 words it); Lesson 89, Step 3 measured a `VERTEX` range read by a mesh shader. Measured here, the range and the push for `VERTEX`: the layer reports the task and the mesh stage, each as "using push constants, but VkPipelineLayout ... doesn't set any with" its stage, and then the app crashes, exit code 139: stage 4 stops (run a21).
`View`: the matrix, then the count, as the shaders' block | the task shader finds the count at byte 64, after the matrix's 16 floats. Checked only by reading it: no run here changed the order.
== The launch
7 task workgroups, through `SplitGroupCount` with the device's limits and `true`; a launch of 0 on x is `NotSupported` | the draw launches task workgroups, so the task limits are the ones that apply (Lesson 89, Step 9). Measured, one task workgroup launched: meshlets 32 to 197 are never tested: 3 of 7 (run a23). Measured, `false`, the mesh limits: 7 of 7 (run a22), because this GPU's task and mesh limits are the same (Lesson 89, Step 2): checked only by reading it.
a GPU whose mesh shaders cannot write 25 vertices and 32 triangles is refused | `max_vertices` and `max_primitives` above `maxMeshOutputVertices` and `maxMeshOutputPrimitives` are not the GPU's to run. The course's GPU allows 256 of each (`renders/numbers.out`), so this was not run: checked only by reading it.
`vkCmdDrawMeshTasksEXT` from `Functions()`, after its `Require` | it is an extension's command: the loader's library does not export it (Lesson 10, Step 38).
== The frame
the target in `COLOR_ATTACHMENT_OPTIMAL` and the depth image in `DEPTH_ATTACHMENT_OPTIMAL` while they are drawn into; the target left in `FinalLayout()`; one `Submit` | as Step 7, with the layouts a rendering writes in.

@checks The bunny is drawn, but each meshlet is one flat tint: the three checks of the triangles' colours expect the light of Step 11, and the map is Step 12's.

@hint
`MeshShading/MeshPipeline.hpp` has Lesson 89's five names; `Shaders::LoadShaderCode` is in `Shaders/ShaderModule.hpp`,
`GraphicsPipelineBuilder` in `Pipelines/GraphicsPipelineBuilder.hpp`, `ImageBuilder` in `Resources/Image.hpp`.
`Device().PhysicalHandle()` is the `VkPhysicalDevice`. `Functions().vkCmdDrawMeshTasksEXT(cb, x, y, z)` calls the
command. `(a + b - 1) / b` rounds a division up. The trap: `MakeDevice` now reads `taskCode_`, so `"shaders"` must be
the first step of `Setup`.

@pseudo
Setup: "shaders", "device", "depth", "pipeline", "launch", "camera"

LoadShaders:
    LoadShaderCode(ShaderPath("Shaders/bunny.task")) -> taskCode_
    LoadShaderCode(ShaderPath("Shaders/bunny.mesh")) -> meshCode_

MakeDevice, before CreateDevice:
    if NeedsMaintenance4(taskCode_->spirv) or ...(meshCode_->spirv):
        features.Require(maintenance4 of VkPhysicalDeviceVulkan13Features)
    log "maintenance4 on" or "maintenance4 off"

MakeDepth: ImageBuilder: target's size, D32_SFLOAT,
           DEPTH_STENCIL_ATTACHMENT usage, "depth" -> depth_

MakePipeline:
    stages_: task, mesh, fragment = true
    problems = ValidateMeshStages(stages_)
    if any: return Failed(InvalidArgument, problems[0])
    GraphicsPipelineBuilder: AddShader(*taskCode_), AddShader(*meshCode_),
        AddShader(ShaderPath("Shaders/bunny.frag")),
        SetCullMode(Back), SetFrontFace(CounterClockwise),
        AddColorAttachment(TargetFormat()), SetDepthFormat(D32_SFLOAT),
        SetDepthTest(true, LESS), SetDepthWrite(true),
        AddPushConstantRange(PushConstantStages(stages_), 0, sizeof(View))
        Build(Device()) -> pipeline_

MakeLaunch:
    support = QueryMeshSupport(Device().PhysicalHandle())
    if limits.maxMeshOutputVertices < 25 or ...Primitives < 32:
        return Failed(NotSupported, ...)
    Functions().Require("vkCmdDrawMeshTasksEXT")    (failure: return it)
    groups = (198 + 32 - 1) / 32
    launch_ = SplitGroupCount(groups, support.limits, true)
    if launch_.x == 0: return Failed(NotSupported, ...)
    log "198 meshlets, 7 task workgroups of 32: a launch of 7 x 1 x 1"

MakeCamera:
    aim = (-0.80 + pan_, 1.07, 0); turn = radians(turn_)
    eye = aim + 3 * (sin(turn), 0.05, cos(turn))
    view_.viewProjection = Perspective(radians(40), width / height,
                                       0.1, 20) * LookAt(eye, aim)
    view_.meshletCount = 198

ExecuteIteration: begin
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    TransitionImage(depth, DEPTH aspect: UNDEFINED -> DEPTH_ATTACHMENT)
    vkCmdBeginRendering(target's view: CLEAR to kBackground, STORE;
                        depth's view: CLEAR to 1)
    pipeline_->Bind(cb); frame.SetViewportAndScissor(cb)
    vkCmdPushConstants(cb, layout, PushConstantStages(stages_),
                       0, sizeof(View), &view_)
    Functions().vkCmdDrawMeshTasksEXT(cb, launch_.x, launch_.y, launch_.z)
    vkCmdEndRendering(cb)
    TransitionImage(target -> FinalLayout()); end; Submit

@mine

@seen The bunny looks in from the right, every meshlet in a tint of its own and flat as paper: one colour a meshlet. The two checks that expect the background still pass; the others wait for the light and the map.

## Step 11 · A colour for each triangle {think}

@job
`Shaders/bunny.mesh` again: `Triangle` gives each triangle the colour of its own facet. It works out the facet's
normal from the triangle's three points in the world, and the colour is the meshlet's tint times the light that normal
gets. Input: the points kept in Step 9, and the README's `kLight`. Result: a bunny of facets.

@idea
1. **A facet's normal, from its own three points.** Two edges of the triangle, from its first point to its second and
   from its first to its third, lie in the facet; their cross product stands at right angles to both, so to the
   facet. Made of length 1, it is the facet's normal.
2. **Which of the two sides it points to is the order's doing.** The cross product of the edges of a triangle that
   goes counter-clockwise seen from outside points out of the sphere; with the edges in the other order it points in.
   That is the same order that makes the triangle a front face (Lesson 22, Step 3): the triangles of Step 9 are right
   for both.
3. **The light.** `kLight` is the way to the light. The dot product of the normal and `kLight` is 1 for a facet that
   faces the light and 0 or less for one turned away: 0.25 of the tint for every facet, and 0.75 more times that dot
   product where it is above 0.
4. **Once a triangle, into the triangle's own output.** The colour goes where the tint went in Step 9, the
   per-primitive output's entry for this triangle. Nothing is blended across a triangle, and nothing is shared with
   its neighbours: that is why the spheres look cut like gems.

@plan
1. `Shaders/bunny.mesh`: the README's `kLight` under `Tint`.
2. In `Triangle`, before the colour is written: the normal, `normalize()` of `cross()` of the second point minus the
   first and the third point minus the first, from `gPoint`.
3. The colour written into `pColour`: the tint times 0.25 plus 0.75 times the larger of `0.0` and `dot()` of the
   normal and `kLight`.

@rules
the normal is the cross product of the edge from the first vertex to the second and the edge from the first to the third, in that order, of length 1 | with the vertices counter-clockwise seen from outside, it points out. Measured, the two edges in the other order: the normal points into the sphere, the light comes from the wrong side, and all three triangles the checks read are wrong: 4 of 7 (run a33).
the colour: the tint times (0.25 + 0.75 × the larger of 0 and the dot product with `kLight`) | the checks read two triangles of the head and one of the body: rgb(140, 63, 34), rgb(109, 49, 26) and rgb(229, 76, 76), each to within 3.
written into the per-primitive output, once a triangle | Step 9's rule, and the run that breaks it (run a30).

@checks

@hint
`cross(u, v)` and `normalize(v)` are GLSL's own, as `max(x, 0.0)` and `dot(u, v)` are. The points are in `gPoint`:
`gPoint[b] - gPoint[a]` is the edge from vertex a to vertex b.

@pseudo
const vec3 kLight = (-0.4205, 0.7476, 0.5140)        (the README's)

Triangle(a, b, c, tint):
    normal = normalize(cross(gPoint[b] - gPoint[a],
                             gPoint[c] - gPoint[a]))
    gl_PrimitiveTriangleIndicesEXT[gTriangles] = (a, b, c)
    pColour[gTriangles] = tint * (0.25 + 0.75 * max(dot(normal, kLight), 0))
    gTriangles += 1

@mine

@seen Every square of every meshlet has its own shade now: light where it faces up and to the left, dark below. The three checks of the triangles' colours pass. The map is still missing.

## Step 12 · The map {think}

@job
`Shaders/bunny.mesh` once more, and two constants of `Bunny.cpp`: every mesh workgroup also lights its meshlet's cell
of the map in the top left corner. The cell is 4 vertices and 2 triangles more, written straight in clip space, in a
colour that says how many mesh workgroups the task workgroup launched. Result: the finished picture, and with it a
way to see what was culled.

@idea
1. **What is culled cannot be seen, so what is kept says so.** A meshlet that is drawn lights its cell. A cell that
   stays dark is a meshlet no mesh workgroup was launched for: culled, or past the last.
2. **The cell is the meshlet's, not the slot's.** Column `meshlet % 32`, row `meshlet / 32`: a row is one task
   workgroup's 32 meshlets, in order. The slot would pack each row's lit cells to the left and say nothing of which
   meshlets they are.
3. **Straight into clip space.** The map is not in the world. Clip space runs from -1 to 1 over the picture's 512
   pixels, so pixel p is at p / 256 - 1 ([Lesson 24](lesson:24#step-5), Step 5), and with w 1 and z 0 the cell lies at
   depth 0: nearer than anything the camera sees, whose depths are above 0.
4. **Counter-clockwise on the screen.** The pipeline culls back faces, the map's too. On the screen y grows
   downwards: top left, bottom left, bottom right goes round counter-clockwise, and so does top left, bottom right,
   top right.
5. **The launch's size, as a colour.** In a mesh shader, `gl_NumWorkGroups` is the launch its task workgroup asked
   for with `EmitMeshTasksEXT`: here, x is the count of meshlets kept. Over 32, it mixes the cell's colour from a dull
   blue to amber. A row of 16 lit cells in the amber of 32 is a task shader that launched everything.
6. **More output, declared and checked.** 29 vertices and 34 triangles at most now: in the shader's [[layout]], in
   `SetMeshOutputsEXT`, and in the app's two constants, which `MakeLaunch` compares with the GPU's limits.

@plan
1. `Shaders/bunny.mesh`: the output [[layout]]'s `max_vertices` 29 and `max_primitives` 34. `SetMeshOutputsEXT()` of 25
   plus 4, and the triangle count plus 2.
2. After the meshlet's triangles: the cell's corner in clip space, 12 plus 6 times the meshlet modulo 32, and 12 plus
   6 times the meshlet over 32, both over 256, minus 1; its side, 5 over 256.
3. Vertices 25 to 28, each with z `0.0` and w `1.0`: the corner; the corner one side down; the corner one side right
   and down; the corner one side right.
4. The cell's colour: `mix()` of the README's two colours by `gl_NumWorkGroups.x` as a `float` over 32.
5. Two more triangles, at `gTriangles` and the entry after it: vertices 25, 26, 27 and 25, 27, 28, each with the
   cell's colour in `pColour`.
6. `Bunny.cpp`: `kMeshVertices` is `29u` and `kMeshTriangles` `34u`.

@rules
the cell of meshlet m: 5 pixels square, its top left corner at pixel (12 + 6 × (m % 32), 12 + 6 × (m / 32)) | the checks read the middles of three cells, those of meshlets 40, 130 and 150, and the whole strip of the 26 cells of numbers 198 to 223, which are no meshlets.
its colour `mix(vec3(0.30, 0.36, 0.50), vec3(1.00, 0.86, 0.35), gl_NumWorkGroups.x / 32)` | a full launch is rgb(255, 219, 89) and a launch of 16 rgb(166, 156, 108), each read to within 2. Measured, culling [[moved]] into the mesh shader, with every meshlet launched and an empty mesh for each one out of [[view]]: the bunny's checks pass, the same 157 cells are lit, and every lit cell is rgb(255, 219, 89), a full launch's colour, the fifth row's 16 with the rest: 6 of 7 (run a05). Only the launch's size tells where the culling was done.
its two triangles counter-clockwise on the screen: top left, bottom left, bottom right; top left, bottom right, top right | back faces are culled (Step 10). Measured, both clockwise: every cell is culled as a back face, and the map is gone: 5 of 7 (run a35).
`max_vertices = 29, max_primitives = 34`, and `SetMeshOutputsEXT` of 4 vertices and 2 triangles more | Measured, the [[layout]] left at 25 and 32: glslang refuses the shader at the cell's first vertex, "array index out of range '25'" (`renders/glsl.out`, case 2).
`kMeshVertices` 29 and `kMeshTriangles` 34 | what `MakeLaunch` compares with the GPU's limits is what the shader declares (Step 10): checked only by reading it.

@checks

@hint
`vec2(meshlet % 32u, meshlet / 32u)` makes a `vec2` of two `uint`s. The four corners are plain `vec4`s: no matrix.
`float(gl_NumWorkGroups.x) / 32.0` is the launch as a number from 0 to 1.

@pseudo
layout(triangles, max_vertices = 29, max_primitives = 34) out
...
SetMeshOutputsEXT(25 + 4, triangles + 2)
... the meshlet's vertices and triangles, as before ...
corner = (12 + 6 * (meshlet % 32, meshlet / 32)) / 256 - 1
size = 5 / 256
vertex 25: (corner, 0, 1)
vertex 26: (corner.x, corner.y + size, 0, 1)
vertex 27: (corner + size, 0, 1)
vertex 28: (corner.x + size, corner.y, 0, 1)
cell = mix((0.30, 0.36, 0.50), (1.00, 0.86, 0.35),
           float(gl_NumWorkGroups.x) / 32)
triangle gTriangles:     (25, 26, 27), pColour = cell
triangle gTriangles + 1: (25, 27, 28), pColour = cell

Bunny.cpp: kMeshVertices = 29, kMeshTriangles = 34

@mine

@seen

## Step 13 · App B: the app, and a device for mesh shaders {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Meadow.hpp` and `Meadow.cpp`. The class
`Apps::Meadow` makes a device that can run task and mesh shaders and, each frame, clears the whole target to the sky's
colour. Input: the command line; result: a captured frame of one colour. A GPU without the extension or its two
features is not chosen; a device that cannot be made comes back from `Setup` as an error, logged by the framework,
exit code 1.

@idea
1. **The same start as App A.** The class, one line of `main`, `Setup` as named steps, a device with
   `VK_EXT_mesh_shader`, `meshShader` and `taskShader`, and a frame that begins, [[moves]] the target, clears it,
   [[moves]] it to `FinalLayout()` and submits once: Step 7's shape, with another name and another colour.
2. **The sky is the clear colour.** (0.62, 0.78, 0.92): everything above the horizon stays as the clear left it, and
   Step 16's haze fades the far ground into the same colour.

@plan
1. `main.cpp`: `main` alone, which returns what `FRG::Framework::Run` (declared in `Framework/Run.hpp`) gives for
   `Apps::Meadow`.
2. `Meadow.hpp`: the class `Meadow`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration` and a private `MakeDevice`.
3. `Meadow.cpp`: the constant `kSky`, a `VkClearColorValue` of `0.62f`, `0.78f`, `0.92f` and `1.f`; the constructor
   passes `"Meadow"` and a one-line brief to `App`; `Setup` is `RunSteps` of `"device"`, which calls `MakeDevice()`.
4. `MakeDevice`: as App A's in Step 7: `GraphicsOperations()`, `RequireExtension()` of
   `VK_EXT_MESH_SHADER_EXTENSION_NAME`, `Require()` of `meshShader` and of `taskShader`; `CreateDevice` of the set,
   moved in.
5. `ExecuteIteration`: begin; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`;
   clear it to `kSky`; to `FinalLayout()`; end; return the frame's `Submit()`.

@rules
the class `Apps::Meadow` in `Source/Meadow.hpp` and `Source/Meadow.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` (stage 2), and the README asks for these names.
the extension and its features `meshShader` and `taskShader` required | Step 7's rule (`VUID-VkPipelineShaderStageCreateInfo-stage-02092`), measured in App A (run a15).
the target cleared from `TRANSFER_DST_OPTIMAL`, then left in `FinalLayout()`; one `Submit` | as in Step 7.

@checks Stage 3 first looks for `Source/Shaders/meadow.mesh`, which Step 16 writes.

@hint
Step 7 is the model, line for line; only the names and the colour change.

@pseudo
main(argc, argv): return Run<Apps::Meadow>(argc, argv)

kSky = (0.62, 0.78, 0.92, 1)
Meadow(): App("Meadow", "A meadow in the wind: ...")
Setup: RunSteps("Setup", { "device": MakeDevice() })
MakeDevice: as Step 7's
ExecuteIteration: as Step 7's, the clear colour kSky

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/meadow.mesh`, Step 16's.

## Step 14 · The scene's uniform buffer {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: a second step of `Setup`, `"scene"`, three options, and one thing more in every
frame. `"scene"` fills a struct with what the two shaders need of the app, the camera's matrix, its place, the wind's
direction and strength and the time; puts it in a uniform buffer; and makes the set through which the shaders will
find that buffer. Each frame then writes the frame's time into the buffer. Inputs: `--strength`, `--direction` and
`--step`. Results: the buffer, the set's [[layout]] and the set, kept as members. A buffer, a [[layout]] or a set that cannot
be made comes back as it was.

@idea
1. **One block for both shaders.** The task shader needs the matrix and the camera's place; the mesh shader the
   matrix, the place, the wind and the time. One uniform block, declared the same in both, read through one binding.
2. **Laid out as the shader lays it out.** A uniform block's members sit where std140 puts them
   ([Lesson 88](lesson:88#step-3), Step 3): the `mat4` at byte 0, the `vec4` at 64, the `vec2` at 80, the two floats
   at 88 and 92: 96 bytes. A C++ struct of a `glm::mat4`, a `glm::vec4`, a `glm::vec2` and two floats, in that order,
   has the same bytes at the same places. The camera's place is a `vec4` for that reason: a `vec3` there would end at
   byte 76, and C++ would put the next member at 76 where std140 puts it at 80.
3. **A host-visible buffer.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer the CPU can write,
   with the usage given, here `UNIFORM_BUFFER`, and copies the struct in. It is written again every frame, so it
   stays host-visible: no staging.
4. **A set layout that says what the shaders say.** One binding, number 0, a uniform buffer, for the task and the
   mesh stage: the type, the number and the stages each have to agree with the shaders' declaration, or the layer
   reports the pipeline ([Lesson 30](lesson:30#step-3), Step 3). Through your framework's messenger a reported call
   still goes on to the driver: in run b11 the pipeline was built all the same, and the app then crashed. `DescriptorSetLayoutBuilder` (Lesson 30, Steps 11
   and 14) makes it.
5. **A pool, a set, and the set written before it is used.** `DescriptorAllocatorBuilder` (Lesson 30, Steps 17 and
   18) makes an allocator of one set with one uniform buffer; `Allocate` gives the set, which holds nothing yet
   (Lesson 30, Step 4); `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Steps 11 to 13) writes the buffer into
   binding 0. Once: the set names the buffer, and the buffer does not change, only its bytes.
6. **Every frame, the time.** The frame's number times `--step` is the time; `Write`
   ([Lesson 15](lesson:15#step-15), Step 15) copies the whole struct into the buffer again, and `Flush`
   ([Lesson 16](lesson:16#step-13), Step 13) makes the bytes the GPU's on memory that is not coherent. It is safe to
   write the one buffer because the framework has waited for the frame before: nothing is reading it. With two
   frames in flight it would take a buffer for each slot ([Lesson 37](lesson:37#step-2), Step 2).

@figure uniform

@plan
1. `Meadow.hpp`: the struct `Scene`, public: `viewProjection` (a `glm::mat4`), `eye` (a `glm::vec4`),
   `windDirection` (a `glm::vec2`), `windStrength` and `time` (floats), in that order. The function `MakeScene`. The
   options `strength_` (`1.f`), `direction_` (`20.f`) and `step_` (`0.1f`). The members `scene_`, a `Scene`;
   `sceneBuffer_`, an `std::optional` of `Resources::Buffer`; `setLayout_`, of `DescriptorSetLayout`; `sets_`, of
   `DescriptorAllocator`; and `set_`, a `VkDescriptorSet`, null at first.
2. `Meadow.cpp`: the constants `kEye`, a `glm::vec3` of 0, 1.5 and 1, and `kAim`, of 0, 0.6 and -10; in the
   constructor, `AddOption()` of `"strength"`, `"direction"` and `"step"`; `Setup`: `"scene"` after `"device"`.
3. `MakeScene`: the matrix, `Common::Perspective()` of 50 degrees in radians, the target's width over its height,
   `0.05f` and `300.f`, times `Common::LookAt()` of `kEye` and `kAim`; the eye, `kEye` with a fourth number; the
   wind's direction, the cosine and the sine of `direction_` in radians; its strength, `strength_`; the time, `0.f`.
4. `HostBuffer()` of a span of that one `Scene`, with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, named `"scene"`, moved
   into `sceneBuffer_`.
5. `DescriptorSetLayoutBuilder`: `AddBinding()` of `0`, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` and the stages
   `VK_SHADER_STAGE_TASK_BIT_EXT` and `VK_SHADER_STAGE_MESH_BIT_EXT`; built, moved into `setLayout_`.
6. `DescriptorAllocatorBuilder`: one set a pool, one `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` a set; built into `sets_`;
   `Allocate()` of the [[layout]] into `set_`.
7. `DescriptorWriter`: `WriteBuffer()` of binding `0`, the buffer's handle, offset `0`, the size of `Scene` and
   `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER`; `Update()` of the device and `set_`. Each failure on the way is returned.
8. `ExecuteIteration`, first of all: `scene_`'s time is the frame's index, as a `float`, times `step_`; `Write()` of
   the struct's bytes into `sceneBuffer_`, then `Flush()`; a failure of either is returned.

@rules
`Scene`: a `mat4`, a `vec4`, a `vec2` and two floats, in that order, 96 bytes | the shaders read each member where std140 puts it (Lesson 88, Step 3). Measured, the camera's place a `glm::vec3` in the C++ struct: the C++ struct is 92 bytes, and so are the buffer and the set's range, while the shaders' block is 96. Everything after the camera's place is read 4 bytes off: the shaders' `windDirection` is the C++ direction's second number and the strength, their `windStrength` is the C++ time, and their `time`, at byte 92, lies past the end of the 92 bytes, a read Vulkan does not define. The blades lean and shine by numbers that are not the wind's, and the check of the nearest plots fails: 7 of 8 (run b16). The layer reported no error.
the buffer made with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT` | the set names it as a uniform buffer. Measured, storage usage instead: the layer reports the set's write, "was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER" (`VUID-VkWriteDescriptorSet-descriptorType-00330`), and stage 4 stops (run b14).
the set layout: binding 0, a uniform buffer, for `TASK` and `MESH` | it must say what the shaders say (Lesson 30, Step 3). Measured, the task stage alone: the layer reports the mesh shader's block at the pipeline (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`), then the app crashes, exit code 139: stage 4 stops (run b11). Measured, a storage buffer in the [[layout]]: your framework's allocator refuses the set before Vulkan sees it, "one set of this [[layout]] needs 1 storage buffer descriptors, and a pool holds 0", and `Setup` fails at `"scene"` (run b13).
the set written with the buffer before the first frame | "all descriptors are undefined" until then (Lesson 30, Step 4). Measured, never written: the layer reports the draw, "is being used in draw but has never been updated" (`VUID-vkCmdDrawMeshTasksEXT-None-08114`), ten times and then no more (ten is the layer's limit for one message), and stage 4 stops (run b12).
each frame's time written, and flushed, before the frame is recorded | the frame draws with what the buffer holds when the GPU runs it. Measured, written in `Setup` alone: every frame draws with time 0, and at frame 10 the part of the meadow the last check reads is as calm as at frame 0, a mean of 0.297 where 0.459 is due: 7 of 8 (run b10). Measured, written after the frame's `Submit`: 8 of 8, in each of five runs (run b17). The picture is frame 10's own each time, so on the course's GPU the write landed before the frame read the buffer: a race with the GPU, won here every time. Checked only by reading it.

@checks Still stage 3: nothing reads the buffer until Step 17 draws.

@hint
`std::span<const Scene>(&scene_, 1u)` is a span of the one struct, which is what `HostBuffer` takes;
`std::as_bytes()` of it is what `Write` takes. `glm::vec4{kEye, 1.f}` puts a fourth number after a `vec3`. The
descriptor builders are in `Descriptors/DescriptorSetLayout.hpp`, `HostBuffer` in `Resources/Buffer.hpp`.

@pseudo
struct Scene { mat4 viewProjection; vec4 eye; vec2 windDirection;
               float windStrength; float time; }          (96 bytes)

MakeScene:
    scene_.viewProjection = Perspective(radians(50), width / height,
                                        0.05, 300) * LookAt(kEye, kAim)
    scene_.eye = (kEye, 1)
    scene_.windDirection = (cos(radians(direction_)),
                            sin(radians(direction_)))
    scene_.windStrength = strength_; scene_.time = 0
    HostBuffer(Device(), Allocator(), span(&scene_, 1),
               UNIFORM_BUFFER, "scene") -> sceneBuffer_
    DescriptorSetLayoutBuilder.AddBinding(0, UNIFORM_BUFFER, TASK | MESH)
        .Build(Device()) -> setLayout_
    DescriptorAllocatorBuilder.SetSetsPerPool(1)
        .SetDescriptorsPerSet(UNIFORM_BUFFER, 1).Build(Device()) -> sets_
    sets_->Allocate(*setLayout_) -> set_
    DescriptorWriter.WriteBuffer(0, sceneBuffer_->Handle(), 0,
        sizeof(Scene), UNIFORM_BUFFER).Update(Device(), set_)

ExecuteIteration, first:
    scene_.time = frame.Index() * step_
    sceneBuffer_->Write(as_bytes(span(&scene_, 1)))   (failure: return it)
    sceneBuffer_->Flush()                             (failure: return it)

@mine

@seen Still stage 3: `RunApps` checks the mesh shader before it runs the app.

## Step 15 · The task shader: in view, and how far {think}

@job
`Shaders/meadow.task`, new: the shader of a task workgroup of one invocation, which is one plot of the field. It
works out which plot it is from its place in the launch; whether the plot is in the [[view]]; and, if it is, its level of
detail from its distance. It writes the plot's number and its level into the payload and launches the mesh workgroups
that make the plot: 4, 2 or 1 by the level, or none. Inputs: the uniform block and the README's field. Results: the
payload and the launch.

@idea
1. **Which plot, from two axes.** The launch of Step 17 has two rows. A workgroup's place is
   (`gl_WorkGroupID.x`, `gl_WorkGroupID.y`), and its number is x plus y times the row's width, which is
   `gl_NumWorkGroups.x` (Lesson 89, Step 2). That number is the plot's.
2. **Past the last plot, nothing.** Rows times width can be more than the plots (Lesson 89, Step 9): a number of
   81 920 or more launches nothing.
3. **In the [[view]].** A sphere round the plot and its grass: its centre the plot's middle, 0.3 m above the ground, its
   radius 1 m. That holds the half-metre square and, in the default wind, every blade that leans out of it: the
   tallest is 0.58 m and its tip leans at most 0.52 m. With `--strength 2`, which the README suggests, the lean
   reaches 0.96 m and a tip can leave the sphere: a plot just out of the [[view]] may then drop blades that lean into
   it. `InView` is App A's (Step 8), with this app's matrix. Out of
   the [[view]], the plot launches nothing: that is most of the field.
4. **How far.** The distance over the ground from the plot's middle to the camera gives the level: under 8 m, 0; under
   24 m, 1; under 56 m, 2; beyond, 3. Each level halves the blades and takes a piece off each: a blade 40 m away is
   narrower than a pixel and does not need seven vertices.
5. **The payload: what the mesh workgroups need.** The plot's number and its level: two `uint`. The payload is the
   same for all the mesh workgroups this task workgroup launches; each tells itself apart by its own number.
6. **The launch is the level of detail.** 4 mesh workgroups at level 0, 2 at level 1, 1 at level 2, and 1 at level 3,
   for the ground. Every task workgroup calls `EmitMeshTasksEXT`, with 0 when it launches nothing. Measured
   without it for the plots out of the [[view]]: the course's GPU drew nothing at all (Step 5, run b07).

@figure field

@plan
1. `Shaders/meadow.task`: version 460, the extension required; a local size of 1 on x.
2. The uniform block `Scene` at set 0, binding 0: `viewProjection`, `eye`, `windDirection`, `windStrength`, `time`,
   with the types of Step 14's struct.
3. The struct `Payload`, two `uint`: `plot` and `lod`; a variable of it declared `taskPayloadSharedEXT`.
4. The README's field: `kFieldWidth`, `kFieldDepth`, `kPlotSide`, `kPlots` and `PlotCorner`. `InView`, as Step 8's,
   with the block's matrix.
5. `main`: the plot's number from `gl_WorkGroupID` and `gl_NumWorkGroups`; a count of mesh workgroups, `0u` at first.
6. If the number is below `kPlots`: the plot's middle, `PlotCorner()` of it plus half of `kPlotSide`; if `InView()`
   of the sphere at the middle's x, `0.3` and the middle's y, with radius `1.0`: the `distance()` from the middle to
   the eye's x and z; the level, 0, 1, 2 or 3 by 8, 24 and 56; the plot and the level into the payload; the count, 1
   at level 3, else 4 shifted right by the level.
7. Last, outside every `if`: `EmitMeshTasksEXT()` of the count, `1u` and `1u`.

@rules
the plot is `gl_WorkGroupID.x + gl_WorkGroupID.y × gl_NumWorkGroups.x` | the launch has two rows (Step 17). Measured, x alone: both rows make plots 0 to 40 959, the north half of the field, 64 m and more from the camera, and nothing nearer is drawn at all: 2 of 8 (run b20).
a number at or past `kPlots` launches nothing | Lesson 89, Step 9. Here two rows of 40 960 are exactly the 81 920 plots, so no workgroup is past the last: checked only by reading it. App A's last task workgroup is where a check sees this rule (Step 8).
a plot whose sphere is out of the [[view]] launches nothing | Measured, no test: every plot of the field launches, the one 70 m to the west too, and its pixel of the map is lit: 7 of 8 (run b03). The grass in the picture is the same: what is made outside the [[view]] costs time and changes no pixel inside it.
the level from the distance over the ground: 8, 24, 56 | the map's checks read a plot of each level. Measured, level 2 whatever the distance: the map's wedge is one colour, three of its checks fail, and so does the check of the nearest plots: 4 of 8 (run b01). Measured, the levels changed at 8, 16 and 32 m: the plot 18 m away has level 2 and the plot 40 m away level 3, and the two checks that read them fail: 6 of 8 (run b09).
4, 2, 1 and 1 mesh workgroups for levels 0 to 3 | Measured, one mesh workgroup whatever the level: 16 blades where 64 are due, the ground shows between them, and the nearest plots' mean falls from 0.323 to 0.194: 6 of 8 (run b02).
`EmitMeshTasksEXT` called once by every task workgroup, with 0 for nothing | Measured, a task workgroup that returns without the call when its plot is out of the [[view]]: on the course's GPU nothing at all was drawn, in the [[view]] or out of it, and the picture is the sky: 1 of 8 (run b07). SPIR-V's mesh-shader extension (SPV_EXT_mesh_shader) says of `OpEmitMeshTasksEXT`: "Behaviour is undefined if any invocation terminates without executing this instruction". So the sky is one outcome among many, and another GPU may draw something else: the call is made by every task workgroup on every GPU.

@checks Still stage 3, which checks the mesh shader: Step 16 writes it.

@hint
A `uvec3`'s x and y are `uint`s. `scene.eye.xz` is the camera's place over the ground, a `vec2`, as `PlotCorner`
returns. `4u >> lod` is 4, 2 or 1 for 0, 1 or 2. A chain of `? :` reads as the ladder it is.

@pseudo
#version 460, extension GL_EXT_mesh_shader : require
local size x 1
set 0, binding 0: uniform Scene { mat4 viewProjection; vec4 eye;
    vec2 windDirection; float windStrength; float time; } scene
struct Payload { uint plot; uint lod; }; taskPayloadSharedEXT payload
the README's field; InView as App A's, with scene.viewProjection

main:
    plot = gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x
    groups = 0
    if plot < kPlots:
        middle = PlotCorner(plot) + 0.5 * kPlotSide
        if InView((middle.x, 0.3, middle.y), radius 1):
            away = distance(middle, scene.eye.xz)
            lod = away < 8 ? 0 : away < 24 ? 1 : away < 56 ? 2 : 3
            payload.plot = plot; payload.lod = lod
            groups = lod == 3 ? 1 : 4 >> lod
    EmitMeshTasksEXT(groups, 1, 1)

@mine

@seen Still stage 3.

## Step 16 · The mesh shader: the ground and the map {think}

@job
`Shaders/meadow.mesh` and `Shaders/meadow.frag`, new. The mesh shader, in its first form, makes no grass yet: the
first mesh workgroup of a plot makes the plot's square of ground and, for every second plot each way, its pixel of the
map, coloured by the plot's level. The fragment shader gives each pixel the colour its triangle's vertices blend to.
Inputs: the payload, the uniform block, the README's field and colours. Result: per mesh workgroup, 0, 4 or 8
vertices. The app does not draw with them until Step 17.

@idea
1. **One of up to four.** A plot of level 0 has four mesh workgroups, numbered 0 to 3 by `gl_WorkGroupID.x`. The
   ground and the map's pixel are made once a plot: by the first.
2. **How much, first.** `SetMeshOutputsEXT` before anything is written: 4 vertices and 2 triangles for the ground if
   this is the first workgroup, 4 and 2 more if it also makes the map's pixel, else none. A workgroup may write
   nothing: `SetMeshOutputsEXT` of 0 and 0.
3. **Two counters and two small functions.** Vertices and triangles are written in order, so two global counters say
   where the next one goes: `Vertex` writes a point in the world, `Triangle` three vertex numbers. Step 18's blades
   use the same two.
4. **Haze.** A vertex's colour is mixed towards the sky's by its distance from the camera, 1 - exp(-0.00035 d²): none
   at the camera's feet, a third at 34 m, nearly all at 128 m. The far ground melts into the sky instead of ending in
   a line.
5. **The map, one pixel for every second plot.** 320 by 256 pixels would cover a third of the picture; every second
   plot each way is 160 by 128. A pixel is one over 256 of clip space wide, and the cell is written straight in clip
   space at depth 0, as App A's (Step 12), without haze: `Corner`.
6. **The colour, blended.** The colour is an output of the vertices here, not of the triangles: a blade shades from
   its root to its tip, and the fragment shader gets the blend.

@plan
1. `Shaders/meadow.mesh`: version 460, the extension required; a local size of 1 on x; the output [[layout]]:
   `triangles`, `max_vertices` 120, `max_primitives` 84.
2. The same `Scene` block and `Payload` as the task shader; the output `vColour`, an array of `vec3` at location 0.
3. The README's field and, under it, its colours and `Random`. Two globals, `gVertices` and `gTriangles`.
4. `Haze` of a point: 1 minus `exp()` of -0.00035 times the square of its `distance()` from the eye.
5. `Vertex` of a point and a colour: `gl_Position` of vertex `gVertices` is the matrix times the point; its `vColour`,
   `mix()` of the colour and `kHaze` by `Haze()`; add 1 to `gVertices`. `Corner` of a clip position and a colour: the
   position with z `0.0` and w `1.0`, the colour as it is; add 1.
6. `Triangle` of three numbers: into `gl_PrimitiveTriangleIndicesEXT` at `gTriangles`; add 1.
7. `main`: the level from the payload; whether this is the first workgroup, `gl_WorkGroupID.x` being `0u`; the plot's
   column and row; whether it is on the map: first, and column and row both even.
8. `SetMeshOutputsEXT()`: 4 vertices if first, plus 4 if on the map; 2 triangles if first, plus 2 if on the map. Both
   counters to `0u`.
9. If first: four `Vertex()` of the plot's corners at y 0, in `kGround`: the corner, one side along z, one side along
   both, one side along x; two `Triangle()`: the first three, then the first, third and fourth.
10. If on the map: the pixel 16 plus half the column, 16 plus half the row, over 256, minus 1; four `Corner()` in
    `kLodColour` of the level; two `Triangle()`.
11. `Shaders/meadow.frag`: version 460; `vColour` in, a `vec3` at location 0; the output a `vec4`: the colour, alpha 1.

@rules
`Source/Shaders/meadow.mesh`; the output declared as triangles, with `max_vertices` 120 and `max_primitives` 84 | stage 3 checks this file. 120 and 84 are what Step 18's fullest workgroup writes: 16 blades of 7 vertices and 5 triangles, the ground and the map's pixel.
`SetMeshOutputsEXT` once, before any output, with what this workgroup writes | stage 3 requires `OpSetMeshOutputsEXT`. Measured, never called: stage 3 stops (run b05).
the ground and the map's pixel by the plot's first mesh workgroup alone | made by all four, a near plot's ground would be drawn four times over. Checked only by reading it: four squares in one place look like one.
the map's pixel for plot (column, row) at (16 + column / 2, 16 + row / 2), for even columns and rows, in `kLodColour[level]`, with no haze | the checks read five of the map's pixels, each to within 2.
the ground in `kGround`, through `Vertex` | the haze is in `Vertex`. The checks read no pixel of bare ground: checked only by reading it.

@checks

@hint
`bool first = gl_WorkGroupID.x == 0u;` and `first ? 4u : 0u` keep the counts readable. `column / 2u` is a `uint`
division: plot 161 would land on plot 160's pixel, which is why only even columns and rows are drawn.

@pseudo
meadow.mesh:
  #version 460, extension GL_EXT_mesh_shader : require
  local size x 1; out triangles, max_vertices 120, max_primitives 84
  Scene and Payload as in meadow.task
  location 0: out vec3 vColour[]
  the README's field, colours and Random
  uint gVertices, gTriangles

  Haze(p): away = distance(p, scene.eye.xyz)
           return 1 - exp(-0.00035 * away * away)
  Vertex(p, colour):
      gl_MeshVerticesEXT[gVertices].gl_Position =
          scene.viewProjection * (p, 1)
      vColour[gVertices] = mix(colour, kHaze, Haze(p)); gVertices += 1
  Corner(clip, colour):
      gl_MeshVerticesEXT[gVertices].gl_Position = (clip, 0, 1)
      vColour[gVertices] = colour; gVertices += 1
  Triangle(a, b, c):
      gl_PrimitiveTriangleIndicesEXT[gTriangles] = (a, b, c)
      gTriangles += 1

  main:
      lod = payload.lod; first = gl_WorkGroupID.x == 0
      column = payload.plot % kFieldWidth; row = payload.plot / kFieldWidth
      onMap = first and column % 2 == 0 and row % 2 == 0
      SetMeshOutputsEXT((first ? 4 : 0) + (onMap ? 4 : 0),
                        (first ? 2 : 0) + (onMap ? 2 : 0))
      gVertices = 0; gTriangles = 0
      corner = PlotCorner(payload.plot)
      if first:
          g = gVertices
          Vertex((corner.x, 0, corner.y), kGround)
          Vertex((corner.x, 0, corner.y + kPlotSide), kGround)
          Vertex((corner.x + kPlotSide, 0, corner.y + kPlotSide), kGround)
          Vertex((corner.x + kPlotSide, 0, corner.y), kGround)
          Triangle(g, g + 1, g + 2); Triangle(g, g + 2, g + 3)
      if onMap:
          at = (16 + (column / 2, row / 2)) / 256 - 1; size = 1 / 256
          m = gVertices
          Corner(at, kLodColour[lod])
          Corner((at.x, at.y + size), kLodColour[lod])
          Corner(at + size, kLodColour[lod])
          Corner((at.x + size, at.y), kLodColour[lod])
          Triangle(m, m + 1, m + 2); Triangle(m, m + 2, m + 3)

meadow.frag:
  #version 460
  location 0: in vec3 vColour; location 0: out vec4 colour
  main: colour = (vColour, 1)

@mine

@seen Stage 3 passes: the mesh shader says how much it makes. The app runs and still only clears the target to the sky, which is what the one check of a plot outside the [[view]] expects.

## Step 17 · The pipeline, and a launch of two rows {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: four more steps of `Setup` and a frame that draws. `"shaders"`, `"depth"` and
`"pipeline"` are App A's (Step 10), with this app's three shaders, no face culled, and the set's [[layout]] in place of
push constants. `"launch"` spreads 81 920 task workgroups, one a plot, over the axes of one launch. Each frame, after
its time is written, clears the sky and the depth, binds the set, and launches. Result: the ground of every plot in
the [[view]], fading into the haze, and the map of their levels. A launch that one draw cannot hold is `NotSupported`.

@idea
1. **Step 10 again, for the shaders, the device and the depth.** The task and the mesh shader compiled first, with
   `LoadShaderCode`; `maintenance4` required when `NeedsMaintenance4` says so; a depth image, because a blade in front
   must hide one behind, whichever is drawn first.
2. **The pipeline, with a set and no push constants.** The stages checked with `ValidateMeshStages`; the three
   shaders; no face culled, since a blade is seen from both sides; the target's format and the depth state; and
   `AddDescriptorSetLayout` ([Lesson 30](lesson:30#step-16), Step 16) of Step 14's [[layout]], which is what the pipeline
   is made to expect at set 0.
3. **81 920 do not fit one axis.** `QueryMeshSupport` gives the limits; on the course's GPU an axis of a launch holds
   65 536 task workgroups.
4. **A GPU's own figure is trusted only as far as Vulkan promises.** Vulkan promises every GPU with task shaders
   65 535 task workgroups on each axis. A GPU may report more and not deliver it. The learner's AMD Radeon RX 9070 XT
   reports 4 294 967 295. Yet a row of 81 920 ran only workgroups 0 to 16 383 there. So the app copies the limits and
   lowers x to 65 535 at most.
5. **The fewest rows.** `SplitGroupCount` (Lesson 89, Step 9) takes the count, that copy and `true`. It returns the
   fewest rows that hold the count: 81 920 over 65 535, rounded up, is 2 rows, and 81 920 over 2 is 40 960 across.
   Every GPU gets these same two rows.
6. **The set, bound before the draw.** `vkCmdBindDescriptorSets` puts Step 14's set at set 0 of this pipeline's
   [[layout]]: from then on the task and the mesh shader find the buffer at binding 0.
7. **One call.** `vkCmdDrawMeshTasksEXT` with the launch's three counts. The same call every frame: which plots are
   drawn, and how finely, is decided on the GPU.

@figure launch

@plan
1. `Meadow.hpp`: the functions `LoadShaders`, `MakeDepth`, `MakePipeline` and `MakeLaunch`; the members `taskCode_`,
   `meshCode_`, `stages_`, `launch_`, `depth_` and `pipeline_`, as App A's.
2. `Meadow.cpp`: the constants `kPlots` (320 times 256), `kMeshVertices` (`120u`),
   `kMeshTriangles` (`84u`), `kAxisPromised` (`65535u`) and `kDepthFormat`; `Setup`: `"shaders"` first, and `"depth"`, `"pipeline"` and `"launch"`
   after `"scene"`.
3. `LoadShaders`, `MakeDepth`, and the two lines of `MakeDevice` that require `maintenance4`: as Step 10's, with
   `"Shaders/meadow.task"` and `"Shaders/meadow.mesh"`.
4. `MakePipeline`: the stages set and checked as in Step 10; `GraphicsPipelineBuilder` with the two codes and the
   path of `"Shaders/meadow.frag"`, `CullMode::None`, the target's format, the depth format, test and write, and
   `AddDescriptorSetLayout()` of `setLayout_`; moved into `pipeline_`.
5. `MakeLaunch`: `QueryMeshSupport()`; the limits against `kMeshVertices` and `kMeshTriangles`, and the `Require()`
   asked of `Functions()`, as in Step 10; a copy of the limits, its task count on x lowered to `kAxisPromised` at
   most with `std::min()`; `launch_` is `SplitGroupCount()` of `kPlots`, that copy and `true`; x of `0u` is
   `Failed` with `ErrorCode::NotSupported`; log the plots, the launch and what an axis holds (the GPU's own figure).
6. `ExecuteIteration`, in place of the clear: Step 10's rendering, cleared to `kSky`; bind the pipeline; the viewport
   and scissor; `vkCmdBindDescriptorSets()` of `set_` at set `0` of the pipeline's [[layout]], for graphics;
   `vkCmdDrawMeshTasksEXT` with `launch_`'s x, y and z; end the rendering; the target to `FinalLayout()`.

@rules
the launch from `SplitGroupCount` of 81 920, the capped copy of the limits and `true` | "groupCountX must be less than or equal to VkPhysicalDeviceMeshShaderPropertiesEXT::maxTaskWorkGroupCount[0]" (`VUID-vkCmdDrawMeshTasksEXT-TaskEXT-07322`). The reference app logs "a launch of 40960 x 2 x 1; an axis holds 65536" (Step 4). Measured, all 81 920 on x: the layer reports the draw, "groupCountX (81920), must be less than or equal to VkPhysicalDeviceMeshShaderPropertiesEXT::maxTaskWorkGroupCount[0] (65536)", ten times in the 11 frames and then no more (ten is the layer's limit for one message), and stage 4 stops (run b21). Measured, `false`, the mesh limits: 8 of 8 (run b23): this GPU's two sets of limits are the same. Checked only by reading it.
the x axis lowered to 65 535 at most, in a copy of the limits, before `SplitGroupCount` | a GPU's own figure can be wrong. Vulkan's Required Limits table gives `maxTaskWorkGroupCount` the minimum (65535,65535,65535): every GPU with task shaders holds that much. Measured on the learner's AMD Radeon RX 9070 XT ("AMD proprietary driver, 26.10.1 (LLPC)", 24 November), by the maintainers' probe (`renders/meshlaunch-rx9070xt.out`): it reports 4294967295, and a row of 81 920 ran workgroups 0 to 16 383 only. Every shape tried with no axis past 65 535 ran in full, two rows of 40 960 among them. 81 920 − 65 536 is 16 384: the driver behaves as if it kept only the low 16 bits of the count. Without the cap, that GPU drew the sky and part of the map, and 7 of the 8 checks failed (the learner's run, 24 November; the capture stays in the maintainers' folder, and checks 1 of 8 here too: `renders/amd90.out`). On this GPU, which holds 65 536, the cap changes nothing: 8 of 8 without it (run b24). Checked here only by reading it.
`maintenance4` when the SPIR-V needs it | as Step 10. Measured, never asked for: the layer reports both shader modules (`VUID-RuntimeSpirv-LocalSizeId-06434`), and stage 4 stops (run b22).
the set's [[layout]] given to the pipeline, and the set bound at set 0 before the draw | the shaders' block is found through it. Measured, never bound: the layer reports the draw, "statically uses descriptor set 0, but because a descriptor was never bound, the VkPipelineLayouts are not compatible" (`VUID-vkCmdDrawMeshTasksEXT-None-08600`), then the app crashes, exit code 139: stage 4 stops (run b15).
no face culled | a blade has two faces, and either may be the one turned to the camera. Checked only by reading it: no run here culled a face.
the depth test `LESS`, depth write, the depth cleared to 1 | blades overlap on the screen, and one behind must not cover one in front, whichever is drawn first. Checked only by reading it: no run here drew the meadow without it.

@checks

@hint
Step 10's functions carry over nearly word for word; `MakePipeline` loses the push-constant range and
`SetFrontFace`, sets `CullMode::None` in place of `Back` (the builder culls back faces unless told otherwise), and gains
`.AddDescriptorSetLayout(*setLayout_)`. The cap is a `std::min`; change the copy, not
`support.limits`, so the log still says what the GPU reports. `vkCmdBindDescriptorSets` takes the bind point, the
pipeline's [[layout]], the first set's number, a count and a pointer to the sets, then no dynamic offsets: 0 and null.

@pseudo
Setup: "shaders", "device", "scene", "depth", "pipeline", "launch"

LoadShaders, MakeDepth, maintenance4 in MakeDevice: as Step 10's

MakePipeline:
    stages_: task, mesh, fragment; ValidateMeshStages, as Step 10
    GraphicsPipelineBuilder: AddShader(*taskCode_), AddShader(*meshCode_),
        AddShader(ShaderPath("Shaders/meadow.frag")),
        SetCullMode(None), AddColorAttachment(TargetFormat()),
        SetDepthFormat(D32_SFLOAT), SetDepthTest(true, LESS),
        SetDepthWrite(true), AddDescriptorSetLayout(*setLayout_)
        Build(Device()) -> pipeline_

MakeLaunch:
    support = QueryMeshSupport(Device().PhysicalHandle())
    the limits against 120 and 84; Functions().Require(...)
    limits = support.limits
    limits.maxTaskWorkGroupCount[0] = min(that, 65535)
    launch_ = SplitGroupCount(81920, limits, true)
    if launch_.x == 0: return Failed(NotSupported, ...)
    log "81920 plots, one task workgroup each: a launch of
         40960 x 2 x 1; an axis holds 65536"

ExecuteIteration, after the time is written:
    begin; the rendering as Step 10's, cleared to kSky
    pipeline_->Bind(cb); frame.SetViewportAndScissor(cb)
    vkCmdBindDescriptorSets(cb, GRAPHICS, pipeline_->Layout(),
                            0, 1, &set_, 0, null)
    Functions().vkCmdDrawMeshTasksEXT(cb, launch_.x, launch_.y, launch_.z)
    vkCmdEndRendering(cb); target -> FinalLayout(); end; Submit

@mine

@seen The ground of every plot in the [[view]], dark green at the camera's feet and paler into the distance, and the map: a wedge that opens to the north, yellow at its point where the plots are level 0, then two greens, then the dark of the ground alone. Five of the eight checks pass, all of them the map's.

## Step 18 · The blades {think}

@job
`Shaders/meadow.mesh` again: the grass. Each mesh workgroup makes 16 blades of its plot: workgroup g, blades 16 g to
16 g + 15. A blade is a strip of 3, 2 or 1 pieces by the plot's level, narrowing to a point, bent the way the wind
blows, dark at its root and light at its tip, and everything about it comes from the plot's number and the blade's.
Inputs: the payload, the block and the README's recipe. Result: up to 112 vertices and 80 triangles more a workgroup.
No wind yet: this step's air is still.

@idea
1. **Made from a number.** Nothing stores a blade. `Random` (the README's hash) turns a number into a value from 0 to
   1, always the same for the same number. The blade's seed is the plot's number times 64, plus the blade's, times 4:
   four numbers of its own, for its place in the plot, its height and its shade. The same meadow every frame, with no
   buffer.
2. **Which blades are mine.** The plot's mesh workgroups share one payload; `gl_WorkGroupID.x` is what tells them
   apart. Workgroup g makes blades 16 g to 16 g + 15, so a plot of level 0 gets 64 different blades, not the same 16
   four times.
3. **Fewer pieces further away.** 3 pieces at level 0, 2 at level 1, 1 at level 2: a piece is two vertices, and the
   tip one more, so 7, 5 or 3 vertices and 5, 3 or 1 triangles a blade. At level 3 there is no blade. The blade is
   widened as its plot has fewer, so the meadow does not thin out with distance.
4. **How much, first.** The counts for `SetMeshOutputsEXT` are now the blades' share plus Step 16's: 16 times the
   blade's vertices, 16 times its triangles.
5. **A blade's shape.** Up the blade, t goes from 0 at the root to 1 at the tip. The middle rises by the height
   times t and leans by the bend times t squared: little near the ground, most at the tip, a curve. The two vertices
   of a piece sit half a width to each side of the middle, across the line from the camera, so the blade shows its
   face; the width narrows by 0.6 of itself towards the tip.
6. **The triangles of a strip.** Each piece but the last is a [[quad]] to the next piece's two vertices, two
   triangles; the last piece and the tip are one.

@figure blade

@plan
1. `Shaders/meadow.mesh`: a function `Blade` of the blade's number, the plot's corner, the pieces and a widening.
2. In it: the seed, the plot's number times 64 plus the blade's, times 4; the place, the corner plus `kPlotSide`
   times `Random()` of the seed and of the seed plus 1; the height, 0.28 plus 0.30 times `Random()` of the seed plus
   2; the shade, 0.80 plus 0.40 times `Random()` of the seed plus 3.
3. The gust, `0.0` for now. The lean, the height times 0.15 plus 0.75 times the wind's strength times the gust. The
   root, the place on the ground; the bend, the wind's direction on the ground times the lean.
4. The half width: the direction from the eye to the place, over the ground, of length 1, turned a quarter turn, times
   0.011 and the widening. The tip's colour: `kTip` times the shade times 0.75 plus 0.65 times the strength times the
   gust.
5. For each piece s, with t its number over the pieces: the middle, the root plus the height times t upwards plus the
   bend times t squared; the colour, `mix()` of `kRoot` and the tip's colour by t; two `Vertex()`, the middle minus and
   plus the half width times 1 minus 0.6 t. Then one `Vertex()` at the root plus the height upwards plus the bend, in
   the tip's colour.
6. For each piece but the last, with a its first vertex: `Triangle()` of a, a + 1, a + 2 and of a + 1, a + 3, a + 2.
   For the last: its two vertices and the tip.
7. `main`: the blades, 16, or 0 at level 3; the pieces, 3 minus the smaller of the level and 2.
   `SetMeshOutputsEXT()` gains the blades times twice the pieces plus 1 vertices, and the blades times twice the
   pieces minus 1 triangles.
8. Before the ground: for b from 0 to the blades, `Blade()` of `gl_WorkGroupID.x` times 16 plus b, the corner, the
   pieces, and 1 plus 0.8 times the level.

@rules
workgroup g makes blades 16 g to 16 g + 15 | Measured, every workgroup making blades 0 to 15: a plot of level 0 has the same 16 blades four times over, and the picture is the one of a single workgroup a plot, to the last digit of its regions' means: 6 of 8 (run b06).
16 blades a mesh workgroup, none at level 3; 3, 2 or 1 pieces by the level | the counts given to `SetMeshOutputsEXT` are what is written: at level 0, 16 × 7 + 8 = 120 vertices and 16 × 5 + 4 = 84 triangles at most, the [[layout]]'s two numbers. Measured, one piece a blade whatever the level: 8 of 8 (run b04). The near blades are straight where they should curve, and no check reads a blade's shape: checked only by reading it.
the blade's four random numbers from `Random` of (plot × 64 + blade) × 4 and the three numbers after it | every blade its own, the same every frame. The checks read the meadow by regions, not blade by blade: another hash that scatters as well would pass them.
the colour from `kRoot` at the ground to the tip's colour, through `Vertex` | the check of the near meadow reads how much its pixels scatter: 0.057 with the blades in still air (`renders/numbers.out`), 0.0002 with the ground alone (run b08).

@checks

@hint
`normalize(place - scene.eye.xz)` is the direction over the ground from the camera to the blade, a `vec2` (x, z); a
quarter turn of (x, z) is (z, -x). `min(lod, 2u)` keeps `3u - ...` from wrapping below 0 at level 3. Keep the number
of the blade's first vertex before writing any: the triangles count from it.

@pseudo
Blade(k, corner, pieces, widen):
    seed = (payload.plot * 64 + k) * 4
    place = corner + kPlotSide * (Random(seed), Random(seed + 1))
    height = 0.28 + 0.30 * Random(seed + 2)
    shade = 0.80 + 0.40 * Random(seed + 3)
    gust = 0                                    (still air, until Step 19)
    lean = height * (0.15 + 0.75 * scene.windStrength * gust)
    root = (place.x, 0, place.y)
    bend = (scene.windDirection.x, 0, scene.windDirection.y) * lean
    v = normalize(place - scene.eye.xz)
    side = (v.y, 0, -v.x) * 0.011 * widen
    tip = kTip * shade * (0.75 + 0.65 * scene.windStrength * gust)
    first = gVertices
    for s from 0 below pieces:
        t = s / pieces
        p = root + (0, height * t, 0) + bend * t * t
        c = mix(kRoot, tip, t)
        Vertex(p - side * (1 - 0.6 * t), c)
        Vertex(p + side * (1 - 0.6 * t), c)
    Vertex(root + (0, height, 0) + bend, tip)
    for s from 0 below pieces - 1:
        a = first + 2 * s
        Triangle(a, a + 1, a + 2); Triangle(a + 1, a + 3, a + 2)
    last = first + 2 * (pieces - 1)
    Triangle(last, last + 1, last + 2)

main:
    blades = lod == 3 ? 0 : 16; pieces = 3 - min(lod, 2)
    SetMeshOutputsEXT(blades * (2 * pieces + 1) + Step 16's vertices,
                      blades * (2 * pieces - 1) + Step 16's triangles)
    ...
    for b from 0 below blades:
        Blade(gl_WorkGroupID.x * 16 + b, corner, pieces, 1 + 0.8 * lod)
    the ground and the map's pixel, as before

@mine

@seen A meadow of still grass, every blade leaning a little to the right. The near meadow is made of blades now, and that check passes; the two that need the wind do not.

## Step 19 · The wind {quick}

@job
`Shaders/meadow.mesh` one last time: the gust. A function gives the gust at a blade's place and this frame's time,
from 0 to 1, and `Blade` uses it in place of 0: a blade in the gust leans further and its tip is lighter. Input: the
uniform block's wind and time, which the app has been writing since Step 14. Result: a band of light that crosses the
meadow from frame to frame.

@idea
1. **A wave over the ground.** The gust is a sine wave of how far the blade's place lies along the wind's direction,
   12 m from crest to crest: places in a line across the wind are in the gust together.
2. **It travels.** Taking the time, times π, off the wave's angle [[moves]] the crests downwind: half a wave a second, 6
   m. Frame 10 is one second after frame 0: where there was a crest at frame 0 there is a trough at frame 10, and the
   other way round.
3. **From 0 to 1.** Half of the sine plus a half: 0 in the calm, 1 at the crest. Step 18's two formulas already use
   it: the lean grows from 0.15 of the height to 0.9, and the tip's colour from 0.75 of its shade to 1.4.
4. **The time is the buffer's.** The shader has no clock. It reads the block's time, which is whatever the app wrote
   before the frame (Step 14): the picture of frame 10 is right only if frame 10 wrote its own.

@plan
1. `Shaders/meadow.mesh`: a function `Gust` of a place on the ground: 0.5 plus 0.5 times `sin()` of the `dot()` of
   the wind's direction and the place, times 2 π over 12, minus the block's time times π.
2. In `Blade`: the gust is `Gust()` of the blade's place, in place of `0.0`.

@rules
the gust: 0.5 + 0.5 sin(dot(direction, place) × 2π / 12 - time × π) | the last check reads a part of the meadow that is calm at frame 0, a mean of 0.297, and in the gust at frame 10, 0.459 (`renders/numbers.out`); in still air, at frame 10, it is 0.282.
the time from the uniform block | Step 14's rules, and the runs that break them (runs b10 and b17).

@checks

@hint
`dot(scene.windDirection, place)` is how far along the wind the place lies, in metres. 2π is 6.2831853.

@pseudo
Gust(place):
    return 0.5 + 0.5 * sin(dot(scene.windDirection, place)
                           * (6.2831853 / 12) - scene.time * 3.14159265)

Blade: ... gust = Gust(place) ...

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 90
RunApps.bat 90
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). No window was opened: this
machine has no display. On Windows, App B without the cap ran on the learner's AMD GPU and failed 7 of 8 checks
(Step 17). The capped App B has not run on Windows or on a hardware GPU yet. The nearest it comes: both finished apps ran
with `--headless_surface`, which makes the framework draw into a swapchain's images, as it does with a window, and
passed every check of their [[specs]]. The validation layer 1.4.357 was on, and reported no error and no hazard:

@terminal renders/window.out

Three things in these runs are this GPU's, and may differ on yours. Its subgroups are 8 invocations, and the runs of
Steps 3 and 5 came out as if it ran a workgroup's subgroups one after another, the first first: the races of Step 5
may fall another way elsewhere. An axis of its launches holds 65 536 task workgroups. App B trusts the x axis
no further than 65 535 (Step 17), so its launch is two rows of 40 960 on every GPU. And one mesh
workgroup may write 256 vertices and 256 triangles here (`renders/numbers.out`), more than either app asks for: 29
and 34, and 120 and 84.

Then play: App A's README suggests `--pan 0.6`, `--pan -0.8` and `--turn 60`, which keep 186, 98 and 140 of the 198
meshlets; App B's, `--strength 0`, `--strength 2 --direction 100` and `--frames 40 --capture_frame 25`. Each of these
ran here with the validation layer 1.4.357 on, and it reported no error and no hazard (`renders/numbers.out`).

@box At work
Renderers that draw by meshlets give each task workgroup a group of them, one an invocation, and test each against the
frustum, against the cone of its triangles' normals (Lesson 91), and, with Lesson 86's pyramid, against what is in
front. The survivors' numbers go in the payload, and one call draws the scene: the CPU never sees which meshlets were
drawn. Fine detail such as grass can be made the way App B makes its blades: a task shader picks the detail a patch
is worth, and a mesh shader makes the geometry, so that none of it is ever stored.
@end

# Where this shows up next

- [Lesson 91](lesson:91) is meshlet generation and culling.
