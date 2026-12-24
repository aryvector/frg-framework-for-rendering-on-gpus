lesson: 111
title: GPU sorting and batching after culling
emoji: 🗂️
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 110, about ten minutes. A colleague's command estimate records two draws before any pipeline is
bound. Before you open a hint, say what is bound when a frame's recording begins.

@fixit 110a

# Before you start

@outcome
Two apps that sort on the GPU every frame, on your framework, and `RunApps` checks both. App A sorts 256 see-through
embers far to near with Lesson 64's wave sort, so they are put over each other in the right order. App B culls 256
toys to the camera and ranks the kept ones by material, then shape, so each material is one pipeline bound and one
multi-draw. Measured first, on the course's GPU: the rank sort over 32
objects against a stable sort on the CPU, and four of its mistakes.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rank for each object {background}

**What it is for.** Lesson 110's frame gives each material its own pipeline and its own indirect draw. Objects that
share a material, and then a mesh, are best drawn together: a pipeline bound once, a mesh drawn once for all its
objects. So after culling, the visible list wants sorting, on the GPU, every frame.

**Where it sits.** Each object gets one number, its **key**, that orders material first: the material in the high bits,
the mesh in the low. Material 1 and mesh 0 is key 256 (1 × 256 + 0); material 0 and mesh 17 is key 17.

@figure key

**One object, by numbers.** On the GPU each visible object can find its own place in the sorted list without asking any
other: its **rank**, the number of visible objects that come before it. Those are the visible objects with a smaller
key, and those with the same key and a smaller index. The second half makes the sort stable
([Lesson 64](lesson:64#step-1), Step 1): objects with equal keys stay in the order culling found them. Five objects:

| Object | Visible | Material | Mesh | Key | Rank: the visible objects before it |
|---|---|---|---|---|---|
| 0 | yes | 1 | 0 | 256 | 2: objects 1 and 4 have smaller keys |
| 1 | yes | 0 | 17 | 17 | 1: object 4 |
| 2 | no | 0 | 1 | 1 | none: a culled object takes no slot |
| 3 | yes | 1 | 0 | 256 | 3: objects 1 and 4, and object 0, same key, smaller index |
| 4 | yes | 0 | 1 | 1 | 0: no visible object comes before it |

Each object writes itself at its rank, so the list reads 4, 1, 0, 3. Every object writes only its own slot, with no
atomics, so the same input gives the same list every frame. Each object compares itself with all the others: 256
objects make 256 × 256 = 65 536 comparisons, which suits a list of dozens or hundreds, not millions.

## Step 2 · Measured: the sort, against the CPU {background}

A file of objects, `renders/objects.bin`: 32 objects, 24 visible, three materials, meshes 0, 1, 16 and 17. A program in
plain Vulkan, `renders/measure111.cpp` (built and run by `renders/make.py`), runs Step 1's rank in a compute shader.
Each visible object writes itself at its rank into a 32 by 2 image: row 0 its key's colour, row 1 its [[id]]. The
image is cleared to black first, so a slot that no object writes reads black, printed `-`; and invocation o, when o is
past the visible count, writes black into its own slot o. Read back, the slots are compared with a stable sort of the
same objects on the CPU. Run on the course's GPU, lavapipe (a software GPU, Vulkan 1.4.318), with the validation layer
1.4.357, which reported no warning or error in any case (the last line of `renders/make.out`):

@terminal renders/make.out 1-6

Every slot is as the CPU's stable sort has it. The 24 visible objects make 12 runs of equal keys: 12 indirect draws.

@figure order

## Step 3 · Measured: four mistakes {background}

The same program, its shader changed one way at a time:

@terminal renders/make.out 7-22

**The mesh in 4 bits.** Meshes 16 and 17 are 10000 and 10001 in binary, five bits each, and the top bit lands in the
material's bits. So material 0's mesh-16 and mesh-17 objects get the keys of material 1's meshes 0 and 1: 13 slots
wrong.

**Equal keys not broken by index.** Objects of one key all get one rank: the five objects of material 0 and mesh 17
all write slot 5, and eight pairs each share a slot, so 12 slots are never written.

**Culled objects counted.** Every rank is pushed up by the culled objects before it: 6 holes among the first 24, and
objects 9, 13, 11, 24, 17 and 23 get ranks 25 to 30, past the 24 visible.

**The key built mesh first.** The materials split into pieces: 20 slots wrong.

Two of these cases have a race, as in [Lesson 71](lesson:71#step-1), Step 1: here two invocations write one slot, and
Vulkan does not say which write stays. In five runs (`renders/again.out`) the holes came out the same, 12 and 6; which
object stayed in a shared slot did not.

@details Deeper: the two races, run five times
With ties not broken, the objects that share a slot race. With culled objects counted, slots 25 to 30 are written by
those six objects and also by invocations 25 to 30. Past the visible count, invocation o writes black into its own
slot o (Step 2). `renders/again.py` ran `make.py` five times and kept the lines of these two cases
(`renders/again.out`). Run 4:

@terminal renders/again.out 28-36

{os|In runs 1, 2, 3 and 5|In all five runs} every shared slot of case 3 kept the higher-numbered object (21 slots unlike the CPU's). In {os|run
4|the run at the top of this step}, slots 5, 15 and 20 kept a lower one (19 unlike). In case 4, object 24 was at slot 28 in all five runs. Objects 17
and 23 were at slots 29 and 30 in runs {os|3|2} and 4 only, and slots 25 to 27 were black every time. Another GPU may print
others.
@end

## Step 4 · Two apps: embers far to near, toys in batches {background}

Steps 1 to 3 sorted a list on the GPU so what is alike comes together. The two apps use a sort for its two
everyday jobs: an order the picture depends on, and draws put together.

**App A, embers far to near.** 256 see-through embers turn round an [[axis]] beside a stone pillar, at night. A
see-through colour is put over what is already in the pixel, and over does not commute ([Lesson 44](lesson:44#step-3),
Step 3): the embers must arrive far to near. The vortex turns, so the order changes every frame, and the sort runs every
frame. One compute shader, one invocation an ember, makes each ember's depth into a key and sorts the keys with
[Lesson 64](lesson:64#step-2)'s wave sort (the maths is Step 9's).

One draw then takes the embers in the sorted order (Step 10). A strip under the picture shows the sorted keys, a grey
for each slot, darker for farther:

@figure embers

@details Deeper: why not Step 1's rank
Two reasons: the wave sort is Lesson 64's, used again; and its counting is one ballot a pass, where the rank is a loop
over all 256 in every invocation. Both sorts are stable, so embers at one depth keep their numbers' order either way.
@end

**App B, toys in batches.** A floor of 256 toys, each of three materials, clay, glaze and gilt, and four shapes, ball,
crate, gem and spike, seen from above at the front: 190 of them inside the camera's volume. Each material is a pipeline
of its own (its own fragment shader), and binding a pipeline is the costly change (stated, not measured here), so the
toys are drawn material by material. A first compute shader culls the toys to the camera
([Lesson 85](lesson:85#step-5), Step 5). A second ranks the kept toys by material, then shape, and writes one indexed
draw command for each pair ([Lesson 83](lesson:83#step-1), Step 1). So each material is one pipeline bound and one
multi-draw: three binds and three draw calls, whatever the camera sees (Steps 12 to 14). From the [[reference]] app's
counts:

@figure batches

Bars along the bottom of the picture show each command's `instanceCount`, so the checks can see the counts the GPU
wrote.

## Step 5 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. Each run's messenger is FRG's own, which logs what the layer reports and lets the call
go on (the tests' messenger would stop the call). So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for, or has one it forbids.
- **Stage 4** stops: the layer reported something, the frame was drawn anyway, and the run fails at its end on the
  count of errors; or the app refused to run in `Setup`.
- **Stage 5** fails some of the checks of the picture (6 for App A, 7 for App B), and names them.

One run, a03, the key made from where each ember was at frame 0:

@terminal renders/appvariants.out 56-70

One mistake passes every check, for a reason said where its code is written (a14, Step 10), and two are races (a07,
b10), each run three times with the same result here. The By-hand answers name the runs; the table has them all.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (111), or an older one the apps use. Each capture was also
compared whole with its app's [[reference]] capture (piccmp, every channel; the last line of each run).

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 111 | the embers drawn in their own order, not the sorted list's | stage 5, 4 of 6 | near over far; sorted every frame |
| a02 | 111 | the key growing with the depth: sorted near to far | stage 5, 4 of 6 | near over far; sorted every frame |
| a03 | 111 | the key made from where the ember was at frame 0 | stage 5, 5 of 6 | sorted every frame |
| a16 | 111 | no barrier between the sort and the draws | stage 4 | "READ_AFTER_WRITE hazard detected", at the draws' reads of `sorted` and `now` |
| a17 | 111 | the target not transitioned to `COLOR_ATTACHMENT_OPTIMAL` before the rendering | stage 4 | one validation error: the target's layout at `vkQueueSubmit2` |
| a18 | 111 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | one validation error: the target's layout at a `vkQueueSubmit2` |
| a04 | 64 | each pass puts the ones first | stage 5, 3 of 6 | near over far; sorted every frame; the strip |
| a05 | 64 | a zero's place counted with the inclusive count | stage 5, 2 of 6 | near over far; alone; in front of the pillar; the strip |
| a06 | 64 | eight passes, the key's low byte only | stage 5, 5 of 6 | the strip |
| a07 | 64 | no barrier after the keys are written to their new places | stage 5, 2 of 6 | near over far; sorted every frame; in front of the pillar; the strip |
| a08 | 64 | no barrier in the passes at all | stage 3, 2 of 3 | "The passes wait for each other" |
| a09 | 64 | the zeros counted with `subgroupExclusiveAdd` and `subgroupAdd` | stage 3, 1 of 3 | the ballot; its bit counts |
| a10 | 44 | the blend `AlphaBlend` on premultiplied colour | stage 5, 2 of 6 | near over far; sorted every frame; alone; in front of the pillar |
| a11 | 44 | the blend `Additive` | stage 5, 2 of 6 | the same four |
| a12 | 44 | the colour written straight, not times its alpha | stage 5, 2 of 6 | the same four |
| a13 | 44 | the embers not depth tested | stage 5, 5 of 6 | the pillar hides the ember behind it |
| a14 | 44 | the embers write depth | passes, 6 of 6 | none: Step 10 |
| a15 | 44 | the embers drawn before the pillar | stage 5, 5 of 6 | in front of the pillar |
| a19 | 44 | the pillar drawn without writing depth | stage 5, 5 of 6 | the pillar hides the ember behind it |
| b09 | 111 | the commands laid out shape by shape | stage 5, 2 of 7 | the left edge; the spikes; the clay gem; the glaze ball; all 21 |
| b10 | 111 | toys of one key not told apart by their numbers | stage 5, 2 of 7 | the left edge; the spikes; the clay gem; the glaze ball; the gilt spike |
| b11 | 111 | the culled toys counted in the ranks | stage 5, 3 of 7 | the left edge; the spikes; the clay gem; the gilt spike |
| b12 | 111 | each kept toy takes the next slot with `atomicAdd` | stage 3, 0 of 1 | "no atomics" |
| b14 | 111 | no barrier between the batching and the draws | stage 4 | "READ_AFTER_WRITE hazard detected" |
| b01 | 85 | a toy culled when its centre is outside: the radius left out | stage 5, 5 of 7 | the left edge; all 21 |
| b02 | 85 | every toy kept | stage 5, 6 of 7 | no more than 21 |
| b03 | 85 | the left plane's normal pointing out | stage 5, 2 of 7 | the spikes; the three toys; all 21 |
| b13 | 85 | no barrier between the culling and the batching | stage 4 | "READ_AFTER_WRITE hazard detected" |
| b04 | 83 | each batch a draw count of 1 | stage 5, 4 of 7 | the spikes; the clay gem; the gilt spike |
| b05 | 83 | the device made without `multiDrawIndirect` | stage 4, exit code 1 | the app's own check: "4 draws without the multiDrawIndirect feature" |
| b06 | 83 | the device made without `drawIndirectFirstInstance` | stage 4, exit code 1 | the app's own check |
| b07 | 83 | every command's `firstInstance` 0 | stage 5, 2 of 7 | the left edge; the spikes; the three toys |
| b08 | 83 | the multi-draw's stride 16, not 20 | stage 4 | `VUID-vkCmdDrawIndexedIndirect-drawCount-00528` |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. The three missing barriers, a16, b13 and b14, change no pixel on this GPU: each capture is identical to the
[[reference]]'s. Stage 4 is their check, and it catches all three. Run a07 is a race by Vulkan's rules (a pass may read
a place before another invocation has written its key there), and so is b10 (several toys write one slot). Each gave
the same checks and the same capture in three runs here, and another GPU may draw something else.
@end

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/111a/Source/` (new) | `main.cpp`, `Embers.hpp`, `Embers.cpp`, `Shaders/sort.comp`, `Shaders/stone.vert`, `Shaders/colour.frag`, `Shaders/strip.vert`, `Shaders/spark.vert`, `Shaders/spark.frag` | 7 to 10 |
| `Apps/111b/Source/` (new) | `main.cpp`, `Toybox.hpp`, `Toybox.cpp`, `Shaders/ground.vert`, `Shaders/colour.frag`, `Shaders/cull.comp`, `Shaders/batch.comp`, `Shaders/bars.vert`, `Shaders/toy.vert`, `Shaders/clay.frag`, `Shaders/glaze.frag`, `Shaders/gilt.frag` | 11 to 14 |

Given: each app's `README.md`, the whole assignment, and `expected.spec`, the checks. The README says what the app
draws, its numbers, its options, its checks, and has a block of code to copy: the vortex for App A, the toys for App B.
The checks depend on it to the pixel; this lesson is not about it. Each app is a class of yours in `namespace Apps`,
derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what
every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each
app also uses two older lessons, each where a step needs it: App A [Lesson 44](lesson:44) and
[Lesson 64](lesson:64), App B [Lesson 85](lesson:85) and [Lesson 83](lesson:83).

`RunApps.bat 111` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 111a` runs only App A. Run `RunApps.bat 111a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a night sky {quick sim=7}

App A's first form runs. It makes a device, and each frame clears the target to the night sky, `0B0E1A`:

```
Common::Colour sky = Common::Colour::FromHex(0x0B0E1A);   // r 11, g 14, b 26: one byte each, over 255
VkClearValue clear = sky.AsClearValue();                  // clear.color.float32: 0.043, 0.055, 0.102, 1
```

**The contract.** `Setup` runs one step, `"device"`: a device whose queue family can draw and dispatch. Each frame
clears the whole target to `0B0E1A` in one rendering, leaves it in `FinalLayout()`, and submits once.

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `COLOR_ATTACHMENT_OPTIMAL`, the layout a rendering draws in, before one rendering clears it. Then it goes to
`FinalLayout()`, the layout the framework captures it from.

@details Deeper: the steps, and a queue family that draws and dispatches
`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. The
device's `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16; [Lesson 37](lesson:37#step-16), Step 16) asks
with `GraphicsOperations()` and `ComputeOperations()` for a queue family that can draw and dispatch. Both are needed:
Step 9's sort is a dispatch, recorded in the same command buffer as the draws that read what it wrote.
@end

**Also required.** The class `Apps::Embers`, final, in `Source/Embers.hpp` and `Source/Embers.cpp`, `main.cpp` only
running it (the README's names). One `Submit` a frame (`Framework/App.hpp` refuses a second). Without the transition to
`COLOR_ATTACHMENT_OPTIMAL`, stage 4 stops on one validation error (run a17); without the one to `FinalLayout()`, on one
too (run a18). The course's GPU has one queue family, which does everything, so leaving out `ComputeOperations()`
changes nothing here: checked only by reading.

**Write** `main.cpp`, `Embers.hpp` and `Embers.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 8 · The pillar: the opaque group first {think sim=8}

`Setup` gains the camera, a depth buffer and the pillar: a cube's vertices and indices in two buffers, and a pipeline
that draws them opaque, depth tested and written. Each frame draws the pillar inside the rendering, in the scene's
viewport, the 512 by 480 pixels at the top; the 32 rows under it are for Step 9's strip. Two shaders: `stone.vert`,
plumbing, and `colour.frag`, which writes the colour it is given with alpha 1. The camera's aspect, and the pillar's
face towards the eye, by numbers:

```
float aspect = 512.f / 480.f;                                    // 1.067: the scene's viewport, not the target
glm::vec3 light = glm::normalize(glm::vec3(0.4f, 0.5f, 0.75f));  // (0.406, 0.507, 0.761)
glm::vec3 front{0.f, 0.f, 1.f};                                  // the normal of the face towards the eye
float lit = 0.3f + 0.7f * std::max(glm::dot(front, light), 0.f); // 0.832
glm::vec3 stone = glm::vec3(140.f, 128.f, 112.f) * lit;          // 116.5, 106.5, 93.2: bytes 117, 107, 93
```

**The contract.** `Setup` runs `"device"`, `"scene"` and `"pipelines"`. `"scene"` refuses a target that is not 512 by
512 with `InvalidArgument`, makes the cube's two buffers, the [[view]] and the projection, and a `D32_SFLOAT` depth
image of the target's size. Each frame clears depth to 1 and draws the pillar's 36 indices once, depth tested (`LESS`)
and written.

The [[view]] and the projection are kept apart, a struct `DrawPush` of two `glm::mat4`, 128 bytes of push constants,
because Step 10 builds each ember's square between the two.

@details Deeper: the camera, the cube and the depth buffer, by the README's names
The camera is `Common::LookAt` from (0, 2.2, 9) to (0, 1, 0), and `Common::Perspective` of 45 degrees
(`glm::radians(45.f)`, since it takes radians), aspect 512 / 480, near 1, far 30 (`Common/Maths.hpp`).
`Common::MakeCube(1.f)` (`Common/Shapes.hpp`) returns 24 vertices of `Common::Vertex3D` and 36 indices; `HostBuffer`
([Lesson 15](lesson:15#step-19), Step 19) puts them in a vertex buffer and an index buffer. `stone.vert` scales the cube
by (0.5, 3.6, 0.5), [[moves]] it to (2.3, 0.9, 1.8), and lights each vertex as the trace does. A face has its own four
vertices and one normal, so the face is one colour. The depth buffer is an `ImageBuilder` image
([Lesson 26](lesson:26#step-16), Step 16) with depth-attachment usage; each frame it is transitioned from `UNDEFINED` to
`DEPTH_ATTACHMENT_OPTIMAL` beside the target and cleared to 1, the far end, not stored. The pipeline's vertex binding
is `sizeof(Common::Vertex3D)`, attributes 0 and 1 the position and the normal; back faces culled, front faces
counter-clockwise; a vertex push range of `sizeof(DrawPush)`. The scene's viewport and scissor are 512 by 480 from
(0, 0).
@end

The pillar is the opaque group, drawn before any ember ([Lesson 44](lesson:44#step-6), Step 6): its depth writes let
Step 10's depth test throw away an ember behind it.

@byhand
Q: The face pointing away from the light, normal (-1, 0, 0). Its colour?
A: The dot product is below 0, so `max` gives 0: 0.3 × (140, 128, 112) = (42, 38, 34). The face opposite it, normal (1, 0, 0), is (82, 75, 65).
Q: The aspect taken as the target's, 512 / 512?
A: 1 for 1.067: the picture is stretched across, and every check that reads an ember or the stone reads another place. Checked only by reading: no run here changed it.
Q: The pillar's pipeline without depth writes?
A: Ember 5, behind the pillar, shows over the stone: "The pillar hides the ember behind it" fails, 5 of 6 (run a19).
Q: The embers drawn first, the pillar after?
A: The stone covers ember 4, which hangs in front of it: "An ember in front of the pillar is put over the stone" fails, 5 of 6 (run a15).

**Also required.** `stone.vert` and `colour.frag` as the README gives them: the stone colour (140, 128, 112) / 255 and
the light `normalize(vec3(0.4, 0.5, 0.75))`, worked once a vertex; the pipeline as in the box above. A target of
another size is refused: no run here used one, so that is checked only by reading.

**Write** the steps `"scene"` and `"pipelines"`, `stone.vert` and `colour.frag`, and the pillar's part of the frame.

@details Need a reminder? offsetof
`offsetof(Common::Vertex3D, normal)` is the number of bytes from the start of a `Vertex3D` to its member `normal`. A
vertex attribute names that offset, so the pipeline knows where in each vertex the value starts.
@end

@nudge
The camera fills the scene's viewport, not the whole target. Which two numbers make the aspect?

@nudge
The depth buffer is cleared each frame and never read after it. What load op and store op does its attachment take?

@mine

@seen Still stage 3: the spec names `Shaders/sort.comp`, the next step's, and `RunApps` checks it before it runs the app.

## Step 9 · The sort: keys by depth, sixteen passes, and a strip {think sim=9}

A new shader, `Shaders/sort.comp`, the lesson's own; `Shaders/strip.vert`, which shows its result; and in `Embers.cpp`
the buffers, the set and the pipelines they need. Each frame, before the rendering, one dispatch of one group of 256
[[moves]] every ember to this frame and sorts the embers far to near. Inside the rendering, the strip shows the sorted
keys under the scene.

**The maths, whole.** Ember e at frame f is at `(radius cos a, height, radius sin a)`, with `a = angle + spin × f`. Its
depth, the distance in front of the eye, is `d = -dot(depthRow, (p, 1))`, where `depthRow` is row 2 of the [[view]]
matrix. The [[view]] matrix puts the eye at the origin looking down -z, so its row 2 gives a point's z there, and minus
that is the distance. The key spans the depths 4 to 14, where the vortex is: `t = clamp((d - 4) / 10, 0, 1)` and key
`65535 - round(t × 65535)`. Far is small, because the sort puts small keys first: depth 4 or nearer is 65535, depth 14
or further is 0.

The sort is Lesson 64's ([Lesson 64](lesson:64#step-1), Steps 1 and 2): sixteen passes, bit 0 first. Each pass is a
stable split by one bit: the keys whose bit is 0 first, in the order they had, then those whose bit is 1, in theirs.
An invocation's **place** is `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID`
([Lesson 62](lesson:62#step-2), Step 2); its key and its ember sit at that place in shared memory. In one pass a zero
goes to `zerosBefore`, the number of zeros at smaller places: those of its own subgroup, counted with a ballot, plus
every zero of the subgroups before its own. Shared memory keeps each subgroup's count. A one goes after every zero,
to the ones before it: `allZeros + (place - zerosBefore)`, where `allZeros` is every subgroup's zeros. Each key and its
ember are written at their new place, where the next pass reads them. The ballot counts are Lesson 64's
([Lesson 64](lesson:64#step-1), Step 1), and so are its two barriers a pass ([Lesson 64](lesson:64#step-4), Step 4).

After the sixteenth pass, slot k holds the k-th farthest ember, and the invocation at each place writes
`sorted[place]`, the key and the ember. One key and one pass, worked on the CPU:

```
glm::vec4 depthRow = glm::transpose(Common::LookAt(kEye, kLookAt))[2];  // (0, 0.132, 0.991, -9.212)
glm::vec3 p{-2.8f, 3.f, 1.f};                         // ember 0: still, at the same place every frame
float depth = -glm::dot(depthRow, glm::vec4(p, 1.f)); // 7.824 in front of the eye
uint32_t key = DepthKey(depth);                       // 40474: t = 0.382, 65535 - 25061
std::vector<uint32_t> keys{5, 2, 7, 4, 3, 6, 1, 0};   // eight keys, two subgroups of 4
std::vector<uint32_t> to = SplitPass(keys, 0u, 4u);   // bit 0: to = 4, 0, 5, 1, 6, 2, 7, 3
std::vector<uint32_t> after = Apply(keys, to);        // 2, 4, 6, 0, 5, 7, 3, 1: the evens, then the odds
```

(`DepthKey` is the key above, `SplitPass(keys, bit, subgroupSize)` the pass above, giving each place's `to`, and
`Apply(keys, to)` puts each key at its `to`. glm indexes a matrix by column, so row 2 is column 2 of the transpose.)

@question 27655 0
**Another key.** Ember 1 is still too, 9.780 in front of the eye. Its key?
@hint
t = (9.780 - 4) / 10, then 65535 minus t × 65535, rounded.
@worked
t = 0.578; 0.578 × 65535 = 37880, and 65535 - 37880 = 27655. Farther than ember 0, so smaller: it comes first.
@end

@question 4 0
**The second pass.** After bit 0 the keys are 2, 4, 6, 0, 5, 7, 3, 1. In the pass of bit 1, where does key 2, at place
0, go?
@hint
Count the zeros of bit 1 among all eight keys: a one goes after all of them.
@worked
Bit 1 is 0 for 4, 0, 5 and 1: four zeros. Key 2's bit 1 is 1, the first one: 4 + (0 - 0) = 4. The list becomes 4, 0,
5, 1, 2, 6, 7, 3, and bit 2 then sorts it 0 to 7.
@end

@question 194 0
**The strip.** At frame 59 the nearest ember is ember 4, key 49915, in slot 255. What grey, 0 to 255, does its quad of
the strip get?
@hint
The strip's grey is the key's high byte.
@worked
49915 >> 8 = 194: 49915 / 256 = 194.98, and the shift drops the fraction. Slot 0, ember 5 behind the pillar, key 15252,
is 59.
@end

@question 1 0
**Every frame.** Ember 3 turns. At frame 0 its key put it in slot 222. In which slot is it at frame 59, when it has
passed behind the [[axis]]?
@hint
Its key at frame 59 is 18301; only ember 5's, 15252, is smaller.
@worked
Slot 1: one key is smaller. This is why the key is made from where the ember is this frame.
@end

**Write** `sort.comp` as the README declares it (its `Ember`, the three bindings, the push block of `depthRow` and
`frame`, shared memory for 256 keys, 256 embers and 256 subgroup counts, local size 256). Its edge cases: the key from
where the ember is [[moved]] to this frame, the same `p` that goes into `now`; a depth outside 4 to 14 clamped;
each pass as the maths gives it. And `strip.vert`, plumbing: slot `gl_InstanceIndex` a quad from x = 2k, 2 pixels wide,
rows 488 to 503, two triangles from `gl_VertexIndex`, grey `(key >> 8) / 255`, into clip space over the whole 512 by
512 target. And in `Embers.cpp` the steps `"subgroups"`, `"set"` and `"sort"`, the strip's pipeline and the frame's
dispatch, part by part in the box:

@details Deeper: Embers.cpp, part by part, with the README's names
- `Ember` (the README's six members, 32 bytes) and `SortPush` (`depthRow`, `frame` and three unused, 32 bytes); the
  option `--seed`, 111 when not given; `depthRow` filled in `"scene"`.
- A step `"subgroups"` after `"device"`: `NotSupported` unless the GPU's subgroups have the basic and ballot operations
  ([Lesson 10](lesson:10#step-27), Step 27); it logs "subgroups of S: N in the group of 256".
- A step `"set"`: the vortex, `now` (256 × 16 bytes) and `sorted` (256 × 8), three storage buffers in one set seen by
  the compute and vertex stages ([Lesson 30](lesson:30#step-11), Step 11).
- A step `"sort"`: one group of 256 checked by `ValidateDispatch` against the GPU's limits
  ([Lesson 55](lesson:55#step-11), Step 11), its first problem as `NotSupported`; then the sort's pipeline, with a
  compute push range of `SortPush`.
- The strip's pipeline in `"pipelines"`: no culling, no depth test or writes, but the depth format named (every
  pipeline drawn in a rendering with a depth attachment names it).
- The frame, before the rendering: the frame's index pushed, the sort dispatched as one group, then a barrier from its
  storage writes to the vertex shader's storage reads. After the pillar: the whole target as the viewport, and the
  strip, 6 vertices and 256 [[instances]].
@end

@byhand
Q: The ones put first in each pass?
A: The list runs near to far: near over far, sorted every frame and the strip fail, 3 of 6 (run a04).
Q: The zeros counted with `subgroupBallotBitCount`'s inclusive form, counting the key itself?
A: Each zero counts itself, so it goes one place too far: near over far, alone, in front of the pillar and the strip fail, 2 of 6 (run a05).
Q: Eight passes?
A: Only the low byte is sorted, so the strip, grey by the high byte, turns back: "The strip is sorted far to near" fails, 5 of 6 (run a06).
Q: The second barrier left out? Both?
A: The second: a pass may read a place before another invocation has written its key there, a race; here 2 of 6 in three runs (run a07). Both: stage 3 stops, "The passes wait for each other", 2 of 3 (run a08), and the app is never run.
Q: The counts made with `subgroupExclusiveAdd` and `subgroupAdd` in place of the ballot?
A: The same numbers, but stage 3 looks for the ballot's instructions: 1 of 3 (run a09).
Q: The barrier after the dispatch left out?
A: Stage 4 stops: the layer reports "READ_AFTER_WRITE hazard detected" at the draws' reads of `sorted` and `now` (run a16). The picture is identical to the [[reference]]'s here: only the layer sees it.
Q: Why can `ValidateDispatch` never refuse here?
A: Vulkan promises only 128 invocations a group (`Pipelines/Compute.hpp`, `ComputeLimits`); the course's GPU allows 1024 (Lesson 55's `renders/make.out`), so one group of 256 passes. Every GPU here also has ballots. Both refusals are checked only by reading.

**Also required.** The place from `gl_SubgroupID`, not `gl_LocalInvocationID.x`.

@details Deeper: why not gl_LocalInvocationID.x
Lesson 62 says Vulkan promises the place from `gl_SubgroupID` when the subgroups are full. On the course's GPU the two
agree for a group of 64 (Lesson 62's measurement), so a shader using the other may pass here; checked only by reading.
@end

@details Need a reminder? glm::transpose
`glm::transpose(m)` swaps a matrix's rows and columns. glm's `m[k]` is column k, so `glm::transpose(m)[2]` is row 2 of
`m`, as a `glm::vec4`.
@end

@nudge
The key must come from where the ember is this frame. Which variable already holds that, before `now` is written?

@nudge
A zero's place counts the zeros before it. Which ballot function counts only the lanes below this one?

@nudge
After the counts are written, every invocation reads all of them. What must stand between the write and the reads?

@mine

@seen Every stage runs now. No ember is drawn yet: the strip passes, brightening from left to right, and so does the pillar hiding ember 5, which is not there; the four checks that read embers fail, reading the sky and the stone.

## Step 10 · The embers, far to near {think sim=10}

The embers themselves: `Shaders/spark.vert`, `Shaders/spark.frag`, their pipeline, and one draw of 256 [[instances]],
after the pillar and before the strip. Each [[instance]] k is the ember in slot k of the sorted list, a disc facing the
camera, written in premultiplied colour and put over what is there. One pixel of ember 1, where only it covers the sky:

```
float r = 0.5f;                                                    // halfway out from the middle
float alpha = 0.55f * (1.f - glm::smoothstep(0.75f, 1.f, r));      // 0.55: inside three quarters
glm::vec3 orange = Common::Colour::FromHex(0xFF5030).AsVec3();     // ember 1: 255, 80, 48 over 255
glm::vec3 sky = Common::Colour::FromHex(0x0B0E1A).AsVec3();        // 11, 14, 26 over 255
glm::vec4 src{orange * alpha, alpha};                              // what spark.frag writes: premultiplied
glm::vec3 over = glm::vec3(src) + sky * (1.f - src.a);             // bytes 145, 50, 38: the check's pixel
```

**The contract.** One draw of 6 vertices and 256 [[instances]], no vertex buffer: [[instance]] k takes ember
`sorted[k].y`. Its colour is written times its alpha and put over what is there with `PremultipliedAlpha`; depth tested
(`LESS`), never written.

Vulkan blends a draw's [[instances]] in their order, lowest first, so the farthest ember is put down first and the
nearest last. The depth test throws away the fragments behind the pillar; an ember writes no depth, so an ember drawn
early never hides one drawn after it ([Lesson 44](lesson:44#step-6), Step 6).

@details Deeper: the square, its alpha, and the blend
The square faces the camera: the ember's place through the [[view]] matrix is in [[view]] space, where x is across the
picture and y up it. A corner of (±1, ±1) times the ember's size is added there, then the projection. `spark.frag`
gets the corner: its length `r` is 0 at the middle, 1 at the middle of each edge and up to 1.41 in the corners. Past 1
the fragment is discarded; the alpha is 0.55 times one minus `smoothstep(0.75, 1.0, r)`. `PremultipliedAlpha`
([Lesson 44](lesson:44#step-5), Step 5) is `ONE` and `ONE_MINUS_SRC_ALPHA`: out = src + dst × (1 - src.a), the trace's
last line. The pipeline: no culling, the colour attachment with
`AddColorAttachment(TargetFormat(), Pipelines::BlendMode::PremultipliedAlpha)` ([Lesson 21](lesson:21#step-15),
Step 15), the depth format, the set layout, a vertex push range of `sizeof(DrawPush)`.
@end

@byhand
Q: At r = 0.875, what alpha?
A: 0.275: `smoothstep` is 0.5 halfway from 0.75 to 1, and 0.55 × 0.5 = 0.275. At r = 1 it is 0.
Q: The embers drawn in their own order, [[instance]] k as ember k?
A: Ember 1, orange and farther, is drawn after ember 0 and ends on top: near over far and sorted every frame fail, 4 of 6 (run a01).
Q: The blend `AlphaBlend`, on the same premultiplied colour?
A: The colour is multiplied by alpha twice: the check's pixel (74, 103) is not (145, 50, 38), and four checks fail, 2 of 6 (run a10). `Additive`, 2 of 6 (run a11); the colour not multiplied by alpha, 2 of 6 (run a12).
Q: The depth test off?
A: Ember 5, behind the pillar, shows over the stone: 5 of 6 (run a13).
Q: The embers writing depth?
A: All six checks pass, and the whole capture is identical to the [[reference]]'s (run a14). Lesson 44, Step 6 says why a see-through [[surface]] should not write depth: drawn early, it throws away one behind it that comes later. Sorted far to near, an ember comes after a nearer one only when the two share a key. One step of the key is 10 / 65535 of a unit of depth, about 0.00015. At frame 59 one pair of neighbours shares a key. With depth written, the later of such a pair, if it is the farther, would lose the fragments where the two overlap; in this frame none did. No check catches it: checked only by reading.

**Also required.** `spark.vert` reads `now` and `embers` through the set; the six corners (-1, -1), (1, -1), (1, 1),
(-1, -1), (1, 1), (-1, 1) by `gl_VertexIndex`; the pipeline as in the box above.

**Write** `spark.vert`, `spark.frag`, the embers' pipeline in `"pipelines"`, and their draw between the pillar and the
strip.

@nudge
Where is the corner added: before the [[view]] matrix, between the two, or after the projection? Which keeps the
square facing the camera?

@nudge
`sorted[k]` holds two numbers. Which is the ember?

@mine

@seen

## Step 11 · App B: the app, the camera and the floor {quick sim=11}

App B's first form runs: a device with the two features the batches need, the camera, a depth buffer and the floor,
cleared to the evening sky, `10141C`. Its camera, by numbers:

```
float aspect = 512.f / 448.f;                                                  // 1.143: the scene's viewport
glm::mat4 viewProjection = Common::Perspective(glm::radians(50.f), aspect, 1.f, 60.f) *
                           Common::LookAt({0.f, 9.f, 16.f}, {0.f, 0.f, 1.f});
glm::vec4 clip = viewProjection * glm::vec4(0.f, 0.f, 1.f, 1.f);               // the point looked at
glm::vec3 ndc = glm::vec3(clip) / clip.w;                                      // x 0, y 0: the viewport's middle
```

**The contract.** `Setup` runs `"device"`, `"camera"` and `"pipelines"`. The device asks for drawing, dispatching, and
requires `multiDrawIndirect` and `drawIndirectFirstInstance`; `"camera"` refuses a target that is not 512 by 512 and
makes `viewProjection_` and the depth image. Each frame clears to `10141C` and depth 1, and draws the floor in the
512 by 448 viewport.

`Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)` on the `DeviceFeatureSet` makes a feature a must: the framework
then chooses only a GPU that has it ([Lesson 37](lesson:37#step-15), Step 15). `multiDrawIndirect` lets one call read
more than one command, and `drawIndirectFirstInstance` lets a command's `firstInstance` be other than 0
([Lesson 82](lesson:82#step-1), Step 1). The camera is one matrix, projection times [[view]], pushed to every vertex
shader; Step 12 takes the culling's planes from its rows.

@details Deeper: the floor, by the README
The floor is one square of 6 vertices made in `ground.vert` from `gl_VertexIndex`, x and z from -12.5 to 12.5 at
y = 0. Its colour is the README's two greens mixed from the back to the front. It is depth tested and written, so the
toys stand on it.
@end

**Also required.** The class `Apps::Toybox` in `Source/Toybox.hpp` and `Source/Toybox.cpp`, `main.cpp` only running it.
The floor's pipeline: no culling, a vertex push range of one `glm::mat4`, no set.

**Write** `main.cpp`, `Toybox.hpp`, `Toybox.cpp`, `ground.vert` and `colour.frag`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/batch.comp`, Step 12's.

## Step 12 · The toys, the culling, and twelve commands {think sim=12}

The GPU's work on the toys, up to the commands: `Shaders/cull.comp` (plumbing, Lesson 85's test used again),
`Shaders/batch.comp`'s first half, the lesson's own, and `Shaders/bars.vert`, which shows the counts. Each frame,
before the rendering, the culling writes every toy's flag, 1 kept or 0 culled, and the batching writes twelve draw
commands, one for each pair of material and shape.

**The maths, whole.** The culling is Lesson 85's ([Lesson 85](lesson:85#step-5), Step 5): a toy is culled when all of
its bounding sphere is outside one of the six planes of the camera's volume.

@details Deeper: the six planes, from the camera's matrix
With the camera's matrix M and its rows r0 to r3, the six planes are r3 + r0, r3 - r0, r3 + r1, r3 - r1, r2 and
r3 - r2 (left, right, top, bottom, near, far). Each is divided by the length of its xyz, so
`dot(plane.xyz, point) + plane.w` is a distance, positive inside. A toy is culled when, for any plane, that distance of
its centre is less than minus its radius.
@end

The commands. A toy's key is `material × 4 + shape`, 0 to 11, material first. Command c draws the kept toys of key c,
in the order the ranks will put them (Step 13). `instanceCount` is the number of kept toys with key c.
`firstInstance` is the number of kept toys with a smaller key, where their run will start. Its `indexCount`,
`firstIndex` and `vertexOffset` are shape c % 4's place in the pool. Each of invocations 0 to 11 writes one command,
so no two invocations write one place and no atomics are needed. By numbers:

```
std::vector<Toybox::Toy> toys = ToysFor(111);                     // 256 toys
std::array<glm::vec4, 6> planes = Planes(ToyCamera());            // left first: (0.883, -0.242, -0.403, 8.630)
float out = glm::dot(glm::vec3(planes[0]), toys[0].centre) + planes[0].w;   // -0.350: toy 0, radius 0.7: kept
std::vector<uint32_t> visible = Cull(toys, planes);               // 190 of the 256 are 1
Run gems = RunOf(2, toys, visible);                               // command 2, clay gems: from 29, 20 toys
```

(`Planes(camera)` makes the six planes above from Step 11's camera, `Cull(toys, planes)` is `cull.comp` on the CPU, and
`RunOf(c, toys, visible)` gives command c's `firstInstance` and `instanceCount`.)

@question 125 0
**A command.** The kept toys of keys 0 to 7 number 125. What is command 8's `firstInstance`?
@hint
Its run starts after every kept toy of a smaller key.
@worked
125. Command 8 is gilt (material 2) balls (shape 0): 2 × 4 + 0.
@end

@question 85 0
**Another.** The clay counts are 16, 13, 20 and 20, and command 4, the glaze balls, holds 16. Where does command 5
start?
@hint
Add every count before it.
@worked
16 + 13 + 20 + 20 + 16 = 85.
@end

@question 42 0
**A bar.** Command 8 holds 21 toys. Its bar stands 2 pixels for each toy: how many pixels tall?
@hint
Two pixels a toy.
@worked
42, from x = 16 + 41 × 8 = 344, 33 wide; the checks read it at x = 360.
@end

@question 780 0
**The pool.** The ball has 672 indices, the crate 36 and the gem 72, in that order in one index buffer. What is the
spike's `firstIndex`?
@hint
The indices of every shape before it.
@worked
672 + 36 + 72 = 780.
@end

**Write** `batch.comp` as the README declares it, the commands only for now: its `Toy`, `Shape` and a struct for one
command, bindings 0, 1, 2 and 4, local size 64. The struct holds five 32-bit members in the order of
`VkDrawIndexedIndirectCommand`, `int` for the vertex offset. Its edge cases: an invocation of 256 or more returns; only
invocations below 12 write a command. A culled toy, flag 0, is counted in neither number; key equal to c counts in
`instanceCount`, smaller in `firstInstance`. And `cull.comp`, plumbing: Lesson 85's test, one invocation a toy, local
size 64, the six planes pushed. And `bars.vert`, plumbing: command c a bar from x = 16 + 41c, 33 wide, standing on row
506, 2 pixels a toy, in its material's colour. And in `Toybox.cpp` the steps `"pool"`, `"toys"`, `"set"` and
`"compute"`, the frame's two dispatches, and `Cleanup`'s log line, part by part in the box:

@details Deeper: Toybox.cpp, part by part, with the README's names
- The structs `Toy` (the README's six members, 32 bytes), `Shape` (16 bytes) and `Frustum` (six `glm::vec4`, 96
  bytes); `--seed`, 111 when not given; the six planes made in `"camera"`, as above.
- A step `"pool"`: the four shapes one after another in one vertex and one index buffer, each one's place kept.
- A step `"toys"`: `ToysFor`'s toys in a storage buffer.
- A step `"set"`: the shapes' table, the flags and the sorted list (256 `uint32_t` each), and the twelve commands,
  zeroed, in a buffer the draws and the shaders both read. One set holds the five: 0, 3 and 4 seen by the compute and
  vertex stages, 1 and 2 by compute.
- A step `"compute"`: the culling's pipeline, with the planes pushed, and the batching's.
- The frame, before the rendering: the culling, 256 toys in groups of 64 ([Lesson 55](lesson:55#step-9), Step 9);
  a barrier; the batching. Then a barrier from its writes to the draws' reads of the commands and the vertex shader's
  storage reads. After the floor: the whole target as the viewport, and the bars, 6 vertices and 12 [[instances]].
- `Cleanup`, once a frame has run: the twelve commands the GPU wrote, read on the CPU and logged as "kept K of 256
  toys; the commands' counts: clay a b c d, glaze ..., gilt ...". [Lesson 26](lesson:26#step-15), Step 15, and
  [Lesson 16](lesson:16#step-13), Step 13, say what that read needs.
@end

@byhand
Q: A toy culled when its centre alone is outside, the radius left out?
A: Toy 0's centre is 0.350 outside the left plane, so it is culled: "A toy across the left edge is kept" and the gilt balls' bar, 20 for 21, fail, 5 of 7 (run b01).
Q: The left plane's normal pointing out?
A: Only toys at the left edge or past it are kept: 2 of 7 (run b03). Every toy kept, the test's answer not used: the gilt balls' bar grows past 21, 6 of 7 (run b02).
Q: The commands laid out shape by shape, command s × 3 + m?
A: A material's four commands are no longer next to each other, and Step 14's batches draw other materials' toys with their pipelines: 2 of 7 (run b09).
Q: Every `firstInstance` 0?
A: Every command draws the first toys of the list: 2 of 7 (run b07).
Q: No barrier between the culling and the batching? Between the batching and the draws?
A: Stage 4 stops on "READ_AFTER_WRITE hazard detected" (runs b13 and b14). Both pictures are identical to the [[reference]]'s here: only the layer sees them.

**Also required.** The kept count and the twelve counts in the log line, as the README words it. The [[reference]]
app logs "kept 190 of 256 toys; the commands' counts: clay 16 13 20 20, glaze 16 9 17 14, gilt 21 20 11 13".

@details Need a reminder? std::array
`std::array<glm::vec4, 6>` is six `glm::vec4` side by side, a fixed size known when the program is compiled; it can be
filled with a braced list `{a, b, c, d, e, f}` and copied as one value, as a push block wants.
@end

@nudge
`firstInstance` and `instanceCount` come from one loop over the 256 toys. Which toys does it skip, and what two
counts does it keep?

@nudge
The commands buffer is read by the draws as parameters and by `bars.vert` as data. Which two usages must it have?

@nudge
`Cleanup` reads what the GPU wrote. What two things must come before the CPU's read?

@mine

@seen Every stage runs. The bars stand at their counts and both bar checks pass; no toy is drawn yet, so the five checks of toys read the floor.

## Step 13 · The ranks, and one draw of twelve commands {think sim=13}

The sort, and the toys drawn by it: `batch.comp`'s second half, the lesson's own; `Shaders/toy.vert` and
`Shaders/clay.frag`, the README's, plumbing; and `CheckDraws` in `Toybox.cpp`. Every kept toy works out its rank and
writes its number at that slot of the sorted list. Each frame binds clay's pipeline once and draws all twelve commands
with one `vkCmdDrawIndexedIndirect`; Step 14 gives each material its own.

**The maths, whole.** Step 1's rank: a kept toy counts the kept toys that come before it, those with a smaller key, or
the same key and a smaller number, and writes its own number into `sorted[rank]`. The toys of key c take the slots
from the number of kept toys with a smaller key, command c's `firstInstance`, and there are `instanceCount` of them:
each command's run is its toys.
`gl_InstanceIndex` counts on from `firstInstance` ([Lesson 08](lesson:08#step-2), Step 2): [[instance]] i of command c
is slot `firstInstance + i`, so `toy.vert` takes its toy from `sorted[gl_InstanceIndex]`. By numbers:

```
std::vector<Toybox::Toy> toys = ToysFor(111);
std::vector<uint32_t> visible = Cull(toys, Planes(ToyCamera()));
uint32_t rank = Rank(214, toys, visible);    // 48: toy 214, a clay gem (key 2), the last of command 2's run, 29 to 48
```

(`Rank(t, toys, visible)` is the rank above, on the CPU.)

@question 125 0
**Toy 0.** Toy 0 is a gilt ball, key 8, and the lowest-numbered of the 21 kept toys of that key. Its slot?
@hint
Command 8's `firstInstance`, from Step 12.
@worked
125: no kept toy of key 8 has a smaller number, so it is first in its run.
@end

@question 126 0
**Toy 22.** Toy 22 is the second gilt ball by number. Its slot?
@hint
One more kept toy of its key comes before it.
@worked
126: toy 0 is before it, with the same key and a smaller number.
@end

@question 188 0
**Toy 200.** A gilt spike, key 11, the last key. Command 11 starts at 177 and holds 13; toy 200 is the second highest
number among them. Its slot?
@hint
The last slot of the run is 177 + 13 - 1.
@worked
189 is the last, toy 200 one before it: 188.
@end

**Write** the rest of `batch.comp`: the sorted list's declaration, binding 3, and after the commands, the rank. Its edge
cases: a culled toy returns without writing; culled toys are skipped in the count, as in the commands; a tie is broken
by number, `k < t`, never `k <= t`; no atomics. And `toy.vert` and `clay.frag` as the README gives them: the toy from
`sorted[gl_InstanceIndex]`, `centre + radius × (turn × position)` with a turn of `1.3 × t` radians about y.

And in `Toybox.cpp` a step `"draws"`, `CheckDraws`, that asks `ValidateIndirectDraw`
([Lesson 82](lesson:82#step-8), Step 8) about the commands' buffer; clay's pipeline; and the draw, part by part in the
box:

@details Deeper: Toybox.cpp, part by part
- `kStride`, the size of one command, 20.
- A step `"draws"`, `CheckDraws`, before `"pipelines"`. It checks the GPU's indirect limits
  ([Lesson 82](lesson:82#step-7), Step 7), each of the two features counted only if the device was made with it
  ([Lesson 10](lesson:10#step-37), Step 37). It asks `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8)
  about the commands' buffer, 12 commands from offset 0 with stride 20, its first problem as `NotSupported`. It
  also returns `NotSupported` without `drawIndirectFirstInstance`, which `ValidateIndirectDraw` cannot see from these
  numbers.
- One toy pipeline, clay's: the pool's vertex binding and two attributes, back faces culled, depth tested and written,
  the set layout and the camera's push range.
- The frame, after the floor: the pool's buffers bound, the clay pipeline with the set and the camera, and one indirect
  draw of the 12 commands from offset 0, stride 20.
@end

@byhand
Q: Ties not broken by number?
A: Toys of one key share one slot, and most slots are never written. The draws read slots no toy wrote, in a buffer never cleared: 2 of 7 in three runs here, each capture the same (run b10). Several toys write one slot, a race, so another GPU may draw something else.
Q: The culled toys counted in the ranks?
A: Ranks are pushed on past their commands' runs, and toys are drawn with other keys' shapes and pipelines: 3 of 7 (run b11). 37 culled toys come before toy 214 alone.
Q: Each kept toy takes the next slot with `atomicAdd`?
A: Slots come in the order invocations reach the counter, not sorted. Stage 3 forbids `OpAtomicIAdd`: 0 of 1 (run b12).
Q: The device made without `multiDrawIndirect`? Without `drawIndirectFirstInstance`?
A: `CheckDraws` stops `Setup`: "4 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)" (run b05, with Step 14's batches), and "each command's firstInstance is its run's first slot: drawIndirectFirstInstance is needed" (run b06); exit code 1 at stage 4. Nothing is recorded.
Q: The toy read from slot `gl_InstanceIndex - firstInstance`?
A: That draws every command's first toys again, as run b07 does with every `firstInstance` 0. Checked only by reading: no run changed the vertex shader.

@nudge
The rank's loop is the commands' loop with one more condition. Which?

@nudge
A culled toy must neither take a slot nor push another's. Where does each of those two rules live in the shader?

@mine

@seen Every kept toy is drawn, each at its place and with its shape, all in clay: the clay gem passes; the glaze and gilt toys, toy 0 among them, fail on their colour.

## Step 14 · Three materials, three batches {think sim=14}

Each material its own pipeline, with `Shaders/glaze.frag` and `Shaders/gilt.frag`, the README's. There are
three toy pipelines from the same vertex shader, and three batches a frame, each one pipeline bound and one multi-draw
of four commands:

```
uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);   // 20: five 32-bit numbers
uint32_t glaze = 1 * 4 * stride;                           // 80: command 4, the glaze balls, starts here
```

**The contract.** For each material m: its pipeline bound, the set and the camera, then `vkCmdDrawIndexedIndirect` of
4 commands from byte m × 4 × 20, stride 20. `CheckDraws` asks `ValidateIndirectDraw` about each of the three draws.

The three fragment shaders shade differently (clay matte, glaze in three bands, gilt with a shine), so they are three
pipelines (Step 4). The commands of material m are 4m to 4m + 3. So one call with a draw count of 4 draws the whole
material, however many toys each command holds, 0 included, whatever the camera sees.

@byhand
Q: The gilt batch's offset?
A: 2 × 4 × 20 = 160 bytes: command 8.
Q: Each batch a draw count of 1?
A: Only each material's first command, its balls, is drawn: the spikes, the clay gem and the gilt spike fail, 4 of 7 (run b04).
Q: The stride 16, not 20?
A: Stage 4 stops: the layer reports "stride 16 is invalid or less than sizeof(VkDrawIndexedIndirectCommand) 20" at each of the three calls, `VUID-vkCmdDrawIndexedIndirect-drawCount-00528` (run b08).

**Write** `glaze.frag`, `gilt.frag`, the three pipelines in `"pipelines"`, the three checks in `CheckDraws`, and the
three batches in the frame.

@nudge
`vkCmdDrawIndexedIndirect`'s offset is in bytes. How many bytes is one material's four commands?

@mine

@seen

# Run it

## Step 15 · Run it {quick}

```
RunApps.bat 111
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours: App A passes 6 of 6 picture checks, App B 7 of 7. Then play: App A's
`--frames 200` turns the vortex further, and `--seed 7` makes another; App B's `--seed 7` lays another floor. Neither
app was run here on another GPU: the races of Steps 3 and 5 may come out otherwise there.

@box At work
A GPU-driven renderer sorts its visible list each frame, by keys that pack what costs most to change into the highest
bits: the pass, the pipeline, the material, then the mesh. See-through draws get a key of their own, with the depth
inverted so the farthest comes first. Long lists are commonly sorted with a radix sort over the keys' bits, each
pass a prefix sum (stated, not measured here), App A's sort grown past one group. App B's rank does the same job at
the size where every object against every other is simplest, and the stable order gives the same list for the same
input, every frame.
@end

# Where this shows up next

- [Lesson 112](lesson:112) is verifying GPU-driven results.
