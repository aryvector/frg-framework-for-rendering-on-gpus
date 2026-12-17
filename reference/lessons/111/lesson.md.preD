lesson: 111
title: GPU sorting and batching after culling
emoji: 🗂️
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two apps, each run.

# Warm-up

One fixit from Lesson 110, about ten minutes. A colleague's command estimate records two draws before any pipeline is
bound. Before you open a hint, say what is bound when a frame's recording begins.

@fixit 110a

# Before you start

@outcome
Two apps that sort on the GPU every frame, on your framework, and `RunApps` checks both. App A turns a vortex of 256
see-through embers beside a stone pillar: see-through colours must be put over each other far to near, so one compute
shader [[moves]] the embers, makes each one's depth into a key and sorts the keys with Lesson 64's wave sort, and the
embers are drawn in the sorted order. App B lays a floor of 256 toys in three materials and four shapes: the GPU culls
them to the camera, ranks the kept ones by material, then shape, and writes one draw command for each pair, so that
each material is one pipeline bound and one multi-draw. Measured first, on the course's GPU: the rank sort over 32
objects against a stable sort on the CPU, and four of its mistakes.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eight steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rank for each object {background}

After culling, Lesson 110's frame draws best sorted by material, then mesh: a material bound once, a mesh drawn once
for all its objects. On the GPU, each visible object can find its own place in the sorted list without any other
writing: its **rank**, the number of visible objects that come before it. Those are the visible objects with a smaller
key, and those with the same key and a smaller index, which makes the sort stable: objects alike stay in the order
culling found them. Every object writes only its own slot, with no atomics, so the same input gives the same list every
frame. Each object compares itself with all the others, which suits a list of dozens or hundreds, not of millions.

The **key** is one number that orders material first: the material in the high bits, the mesh in the low.

@figure key

## Step 2 · Measured: the sort, against the CPU {background}

A file of objects, `objects.bin` (beside `make.sh` in `renders/`): 32 objects, 24 visible, three materials, meshes 0, 1, 16 and 17. Each visible object writes itself at its
rank into a 32 by 2 image, row 0 its key's colour and row 1 its [[id]]; the slots past the visible objects black. Read back,
the slots against a stable sort of the same objects on the CPU (`renders/measure111.cpp`, run by `renders/make.sh`).
Everything it printed is in `renders/make.out`, the run of 22 November with the validation layer 1.4.357 on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318). It printed line for line what the run of 7 November had; the two lines of
case 4 are a race and may come out either way (Step 3, below):

@terminal renders/make.out 1-6

Every slot as the CPU's stable sort has it. The 24 visible objects make 12 runs of equal keys: 12 indirect draws.

@figure order

## Step 3 · Measured: four mistakes {background}

@terminal renders/make.out 7-22

The mesh in 4 bits: meshes 16 and 17 are 10000 and 10001, five bits each, and the top bit lands in the material's, so
material 0's mesh-16 and mesh-17 objects get the keys of material 1's meshes 0 and 1. Slots 3 to 8 hold objects 0, 4,
18, 22, 25 and 27, of materials 1, 1, 0, 1, 0 and 1, all with key 16: 13 slots wrong. Equal keys not broken by index:
the five objects of material 0 and mesh 17 all have rank 5 and write slot 5, which of them is left there not defined,
and four slots stay black; with the eight pairs of equal keys, 12 holes in all. Culled objects counted: ranks pushed up,
6 holes among the first 24, and object 24 at slot 28, past the visible objects. The key built mesh first: the materials
split into pieces, 20 slots wrong.

Where two invocations write one slot, the order of their writes is not defined: the equal keys' shared slots, and, in
the culled case, slots 25 to 28, which objects 9, 13, 11 and 24 write and invocations 25 to 28 also write black, as
every slot past the visible count is. Run five times on 22 November (`renders/again.sh`; `renders/again.out`), three runs
printed what `make.out` shows, black at slots 25 to 27 and object 24 at slot 28; the first and the third put objects 9,
13 and 11 at slots 25 to 27, and 26 slots differed from the CPU's sort (on 19 November it was one run of five, the third: `renders/again-19nov.out`). A race, seen here: another GPU may print either, or slot 28
black too.

## Step 4 · Two apps: embers far to near, toys in batches {background}

Steps 1 to 3 sorted a list on the GPU so that what is alike comes together. The two apps use a sort for its two
everyday jobs: an order the picture depends on, and draws put together.

**App A, embers far to near.** 256 see-through embers turn round an axis beside a stone pillar, at night. A see-through
colour is put over what is already in the pixel, and over does not commute ([Lesson 44](lesson:44#step-3), Step 3): the
embers must arrive far to near. The vortex turns, so the order changes every frame, and the sort runs every frame, in
one compute shader of one group of 256, one invocation an ember. Each invocation [[moves]] its ember to this frame and
makes its distance in front of the eye into a 16-bit **key**, small for far, so that a sort that puts small keys first
puts the farthest first. The keys are then sorted by [Lesson 64](lesson:64#step-2)'s wave sort: sixteen passes, bit 0
first, each a stable split counted with a ballot. Not Step 1's rank, for two reasons: the wave sort is Lesson 64's,
used again; and its counting is one ballot a pass, where the rank is a loop over all 256 in every invocation
(256 × 256 = 65 536 turns of the loop, which is little at this size: App B sorts that way, Step 13). Both sorts are
stable, so embers at one depth keep their numbers' order either way. The draw of 256 [[instances]] then takes [[instance]] k from slot k of the
sorted list, and the GPU blends a draw's primitives in the order they are given. A strip under the picture shows the
sorted keys, a grey for each slot, darker for farther:

@figure embers

**App B, toys in batches.** A floor of 256 toys, each of three materials, clay, glaze and gilt, and four shapes, ball,
crate, gem and spike, seen from above at the front: 190 of them in front of the camera. Each material is a pipeline of
its own (its own fragment shader), and binding a pipeline is the costly change, by the usual rule (not measured in this
course), so the toys are drawn material by
material. A first compute shader culls each toy by its bounding sphere against the six planes of the camera's volume
([Lesson 85](lesson:85#step-5), Step 5). A second ranks the kept toys as Step 1 ranks objects, by the key material × 4
+ shape, and writes each toy's number at its rank; its invocations 0 to 11 also write one indexed draw command each,
command c for key c: its run of the sorted list (`firstInstance` where the run starts, `instanceCount` its length) and
its shape's place in the pool ([Lesson 83](lesson:83#step-1), Step 1). Because the material is the key's high part,
each material's four commands sit next to each other, and one multi-draw of four draws them all. Three binds and three
draw calls, whatever the camera sees. From the reference run's counts:

@figure batches

Bars along the bottom of the picture show each command's `instanceCount`, so the checks can see the counts the GPU
wrote.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run through `RunApps`' stages 2 to 5 by the maintainer's stand-in
for it (`frgtools/refapp.sh`, not shipped: it builds against the reference framework and has no stage 1), so
`renders/appvariants.sh` cannot be run from the course's folder. The mistakes are `renders/variants/*.patch`, written
by `renders/make_variants.py`; every line of what was said is in `renders/appvariants.out`. The runs were made with the validation layer 1.4.357 on lavapipe (llvmpipe, a software
GPU; Vulkan 1.4.318), through the framework's own messenger, which reports an error and lets the call go on: such a
run fails at its end, on the count of errors, at stage 4. The lines of 19 November do not print the layer's version
(`refapp.sh` loads 1.4.357); the lines added on 22 and 23 November print it. Stage 3 counts only its own checks, the
shader's; stage 5 counts the picture's:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 111 | the embers drawn in their own order, not the sorted list's | stage 5, 4 of 6 | near over far; sorted every frame |
| a02 | 111 | the key growing with the depth: sorted near to far | stage 5, 4 of 6 | near over far; sorted every frame |
| a03 | 111 | the key made from where the ember was at frame 0 | stage 5, 5 of 6 | sorted every frame |
| a16 | 111 | no barrier between the sort and the draws | stage 4 | "READ_AFTER_WRITE hazard detected", at the draws' reads of `sorted` and `now` |
| a17 | 111 | the target not [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` before the rendering | stage 4 | one validation error: the target's layout at `vkQueueSubmit2` |
| a18 | 111 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | one validation error: the target's layout at a `vkQueueSubmit2` |
| a04 | 64 | each pass puts the ones first | stage 5, 3 of 6 | near over far; sorted every frame; the strip |
| a05 | 64 | a zero's place counted with the inclusive count | stage 5, 2 of 6 | near over far; alone; in front of the pillar; the strip |
| a06 | 64 | eight passes, the key's low byte only | stage 5, 5 of 6 | the strip |
| a07 | 64 | no barrier after the keys are [[moved]] | stage 5, 2 of 6 | near over far; sorted every frame; in front of the pillar; the strip |
| a08 | 64 | no barrier in the passes at all | stage 3, 2 of 3 | "The passes wait for each other" |
| a09 | 64 | the zeros counted with `subgroupExclusiveAdd` and `subgroupAdd` | stage 3, 1 of 3 | the ballot; its bit counts |
| a10 | 44 | the blend `AlphaBlend` on premultiplied colour | stage 5, 2 of 6 | near over far; sorted every frame; alone; in front of the pillar |
| a11 | 44 | the blend `Additive` | stage 5, 2 of 6 | the same four |
| a12 | 44 | the colour written straight, not times its alpha | stage 5, 2 of 6 | the same four |
| a13 | 44 | the embers not depth tested | stage 5, 5 of 6 | the pillar hides the ember behind it |
| a14 | 44 | the embers write depth | passes, 6 of 6 | none: below |
| a15 | 44 | the embers drawn before the pillar | stage 5, 5 of 6 | in front of the pillar |
| a19 | 44 | the pillar drawn without writing depth | stage 5, 5 of 6 | the pillar hides the ember behind it |
| b09 | 111 | the commands laid out shape by shape | stage 5, 2 of 7 | the left edge; the spikes; the clay gem; the glaze ball; all 21 |
| b10 | 111 | toys of one key not told apart by their numbers | stage 5, 3 of 7 | the left edge; the spikes; the glaze ball; the gilt spike |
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

The lessons are those each mistake belongs to: this lesson's (111), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. One mistake passes: the embers writing depth (a14). Lesson 44, Step 6 says why a see-through [[surface]] should not
write depth: drawn too early, it throws away one behind it that comes later. Sorted far to near, an ember comes after
a farther one only when the two share a key: one step of the key is 10 / 65535 of a unit of depth, about 0.00015, and
embers of one key keep their numbers' order, not their depths'. With depth written, the later of such a pair, if it is
the farther, would lose the fragments where the two overlap. In this frame none did: run again on 22 November and
compared whole, a14's capture is the reference's, 0 of 262 144 pixels unlike. So the checks, which read this frame, cannot catch this mistake; with
a wrong order it would show, and with the order right the rule is checked only by reading it. Run a07 is a race by Vulkan's rules (a pass may read a key another invocation has not yet
[[moved]]); on the course's GPU it gave the same picture in three runs, and another GPU may give another. Two mistakes
of App B never reach the GPU: the app's own `CheckDraws` refuses the run in `Setup`. For b05 it is
[Lesson 82](lesson:82#step-8)'s `ValidateIndirectDraw` that finds the problem; for b06, the app's own test of the
feature `drawIndirectFirstInstance`.

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/111a/Source/` (new) | `main.cpp`, `Embers.hpp`, `Embers.cpp`, `Shaders/sort.comp`, `Shaders/stone.vert`, `Shaders/colour.frag`, `Shaders/strip.vert`, `Shaders/spark.vert`, `Shaders/spark.frag` | 7 to 10 |
| `Apps/111b/Source/` (new) | `main.cpp`, `Toybox.hpp`, `Toybox.cpp`, `Shaders/ground.vert`, `Shaders/colour.frag`, `Shaders/cull.comp`, `Shaders/batch.comp`, `Shaders/bars.vert`, `Shaders/toy.vert`, `Shaders/clay.frag`, `Shaders/glaze.frag`, `Shaders/gilt.frag` | 11 to 14 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, and a block of
code to copy, the vortex for App A and the toys for App B, which the checks depend on to the pixel and which this lesson
is not about) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your
framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses two
older lessons, where it needs them:

- App A uses [Lesson 44](lesson:44) (over in premultiplied colour, and the see-through group drawn after the opaque
  one, depth tested and not written) and [Lesson 64](lesson:64) (the wave sort: a stable split by one bit a pass,
  counted with a ballot, two [[barriers]] a pass).
- App B uses [Lesson 85](lesson:85) (each toy's bounding sphere against the six planes of the camera's volume, on the
  GPU) and [Lesson 83](lesson:83) (a pool of meshes, indexed commands in a buffer, several in one multi-draw, each
  naming its first [[instance]]).

`RunApps 111` runs both apps, App A and then App B, each through the five stages; `RunApps 111a` runs only App A. Run
`RunApps.bat 111a` (Linux: `./RunApps.sh 111a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a night sky {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Embers.hpp` and `Embers.cpp`. The class
`Apps::Embers` makes a device whose queue family can draw and dispatch; each frame it records one rendering into the
target, which clears it to the night sky, `0B0E1A`, and leaves the target in the layout the framework expects. Its input
is the command line, which the framework reads; its result, a captured frame of one colour (`RunApps` does not show it yet: it stops at stage 3 until Step 9's shader
is there). A device that cannot be
made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to `FRG::Framework::Run`,
   which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can draw and dispatch.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in
   order and logs the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can draw and dispatch: the sort of Step 9
   is a dispatch, recorded in the same command buffer as the draws that read what it wrote.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `COLOR_ATTACHMENT_OPTIMAL`, the layout a rendering draws
   in, and works out the barrier from the two layouts.
4. **One rendering, cleared to the sky.** `vkCmdBeginRendering` with the target's view as its one colour attachment,
   cleared as it loads and stored as it ends. It is empty for now: the pillar, the embers and the strip are drawn inside
   it in Steps 8 to 10.
5. **The layout the framework reads, and one submission.** After the rendering the target goes to its `FinalLayout()`,
   the layout the framework captures it from; the frame's command buffer is ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Embers.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Embers`.
2. `Embers.hpp`: the class `Embers`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Embers.cpp`: the sky's colour as a constant, `0x0B0E1Au`; the constructor passes the name `"Embers"` and a one-line
   brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()` and its
   `ComputeOperations()`; return `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. A `VkRenderingAttachmentInfo` for the target's `View()` in that layout, load op `VK_ATTACHMENT_LOAD_OP_CLEAR`, store
   op `VK_ATTACHMENT_STORE_OP_STORE`, its clear value the sky's, from `Common::Colour::FromHex()` and its
   `AsClearValue()`; a `VkRenderingInfo` over the target's `Area()`, one layer, that one colour attachment. Begin the
   rendering with `vkCmdBeginRendering()` and end it with `vkCmdEndRendering()`.
8. Move the target on to its `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Embers`, derived from `FRG::Framework::App`, in `Source/Embers.hpp` and `Source/Embers.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a queue family that can draw and dispatch | Step 9's dispatch and the draws share one command buffer, so one queue family must do both; `ComputeOperations()` asks for it. The course's GPU has one queue family, which does everything, so leaving it out changes nothing here: checked only by reading it.
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering | the attachment says the image is in `COLOR_ATTACHMENT_OPTIMAL`, and the framework starts every frame with the target in `UNDEFINED` (`Framework/App.hpp`). Measured, the move left out: the layer reports at `vkQueueSubmit2` that the command buffer "expects VkImage ...[Embers target] ... to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (`VUID-vkCmdBeginRendering-pRenderingInfo-09592`). The framework's messenger lets the call go on; the run ends with "The validation layer reported 1 error(s)" and exit code 1, at stage 4 (run a17, 23 November).
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Measured, the last move left out: the layer reports at a `vkQueueSubmit2` that a command buffer "expects VkImage ...[Embers target] ... to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL". The message does not say whose command buffer it is; the app's own never names that layout, so it is read here as the framework's capture. The run ends with "The validation layer reported 1 error(s)" and exit code 1, at stage 4 (run a18).
one `Submit` a frame | the header's "What must hold" (`Framework/App.hpp`, `Frame::Submit`): a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller. No variant of this app does either: checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/sort.comp`, which Step 9 writes: no check is read until then.

@hint
Lesson 85's and Lesson 76's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape.
`GraphicsOperations()` returns the set, so `ComputeOperations()` chains after it. `Common::Colour::FromHex` takes the
colour as one number, `0xRRGGBB`. The trap: `DeviceFeatureSet` cannot be copied, so make it, call its
setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Embers>(argc, argv)

Embers(): App("Embers", "A vortex of see-through embers, ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = attachment: the target's view, COLOR_ATTACHMENT,
             load CLEAR to FromHex(0x0B0E1A), store STORE
    vkCmdBeginRendering(cb, the target's area, 1 layer, colour)
    vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 8 · The pillar: the opaque group first {think}

@job
`Embers.hpp` and `Embers.cpp` again, and two shaders, `Shaders/stone.vert` and `Shaders/colour.frag`. `Setup` makes
the camera, a depth buffer and the pillar: a cube's vertices and indices in two buffers and a pipeline that draws them
opaque, depth tested and written. Each frame draws the pillar inside the rendering, in the scene's viewport, the 512 by
480 pixels at the top. A target of another size than 512 by 512 is refused, `InvalidArgument`; a buffer, an image or a
pipeline that cannot be made comes back from `Setup` as its error.

@idea
1. **The camera.** `Common::LookAt` and `Common::Perspective` (`Common/Maths.hpp`, shipped; each returns a
   `glm::mat4`, and `Perspective` takes its angle in radians): the eye at (0, 2.2, 9) looking at
   (0, 1, 0), 45 degrees, near 1, far 30, and an aspect of 512 / 480, because the picture the camera fills is the
   scene's viewport, not the whole target. The [[view]] and the projection are kept apart, 128 bytes of push constants,
   because Step 10 builds each ember's quad in [[view]] space, between the two.
2. **The pillar's mesh.** `Common::MakeCube(1.f)` (`Common/Shapes.hpp`, shipped) returns a mesh: 24 vertices of `Common::Vertex3D` and 36 indices, uploaded once with
   `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19). The vertex shader scales the cube to (0.5, 3.6, 0.5) and
   [[moves]] it to (2.3, 0.9, 1.8); each face of the cube has its own four vertices and one normal, so lighting once a
   vertex lights each face evenly.
3. **A depth buffer.** An `ImageBuilder` image ([Lesson 26](lesson:26#step-16), Step 16; its `Build()` returns the
   image or an error), `D32_SFLOAT`, made a depth attachment; each frame it [[moves]] from
   `UNDEFINED` to `DEPTH_ATTACHMENT_OPTIMAL` and is cleared to 1, the far end.
4. **The opaque group first** ([Lesson 44](lesson:44#step-6), Step 6). The pillar is drawn before any ember, with the
   depth test (`LESS`) and depth writes on. What it writes is what lets the depth test throw away an ember behind it in
   Step 10; drawn after the embers, it would simply cover the ones in front of it.
5. **The scene's viewport.** The camera's picture is the 480 rows at the top; the 32 under them are for Step 9's strip.

@plan
1. `Embers.hpp`: includes for pipelines, buffers, images and `glm`; a public structure `DrawPush` of two `glm::mat4`,
   `view` and `projection`; private `MakeScene` and `MakePipelines`; members: a `DrawPush`, the pillar's index count,
   two `std::optional` buffers for its vertices and indices, an `std::optional` image for depth, and an
   `std::optional` pipeline for the stone.
2. `Embers.cpp`: constants for the scene's height, `480u`, the depth format `VK_FORMAT_D32_SFLOAT`, the eye and the
   point it looks at.
3. `Setup`: two more steps after `"device"`, `"scene"` and `"pipelines"`, which return `MakeScene` and `MakePipelines`.
4. `MakeScene`: refuse a target that is not 512 by 512 with `Failed()`, `ErrorCode::InvalidArgument`. Make the cube
   with `Common::MakeCube()` of `1.f`, keep its index count, and put its vertices (vertex-buffer usage) and its indices
   (index-buffer usage) into two `HostBuffer()`s. Fill the push constants: the [[view]] from `Common::LookAt()`, the
   projection from `Common::Perspective()` of 45 degrees in radians (`glm::radians()`), the scene's aspect, `1.f` and `30.f`. Last, return the depth
   image from an `ImageBuilder`: the target's size, the depth format, depth-attachment usage.
5. `MakePipelines`: a `GraphicsPipelineBuilder` of `stone.vert` and `colour.frag`; one vertex binding of the vertex's
   size, attributes 0 and 1 the position and the normal, both three floats; back faces culled, front faces
   counter-clockwise; the target's format and the depth format; depth test on with `VK_COMPARE_OP_LESS`, depth writes
   on; a vertex push range of the `DrawPush`'s size. Return an error if it fails, else `Ok()`.
6. `stone.vert`: the given centre, size, stone colour and light (the README); the colour times 0.3 plus 0.7 times the light's dot product with the normal, not below 0; the position through the
   [[view]] and the projection.
7. `colour.frag`: the colour it is given, with alpha 1.
8. `ExecuteIteration`: the depth buffer from `UNDEFINED` to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL` beside the
   target's move; a depth attachment, cleared to 1, not stored, in the rendering; inside it, the scene's viewport and
   scissor, then the stone pipeline, its push constants, the two buffers bound, and one `vkCmdDrawIndexed()` of the
   index count.

@rules
== The scene
a 512 by 512 target, else `InvalidArgument` | every check of the picture is a pixel at a fixed place (the README). No run here used another size: checked only by reading it.
the camera: the eye at (0, 2.2, 9), looking at (0, 1, 0); 45 degrees, aspect 512 / 480, near 1, far 30 | the checks' pixels are where these put the embers and the pillar.
the scene's viewport and scissor, 512 by 480 from (0, 0) | the strip is drawn under it (Step 9), and the camera's aspect is this viewport's. No variant changes it: checked only by reading it.
== The opaque group
the pillar's pipeline: depth test `LESS`, depth writes on | the embers' pipeline tests against what the pillar wrote. Measured, the pillar's depth writes off: ember 5 shows over the stone, and "The pillar hides the ember behind it" fails (run a19).
the pillar drawn before the embers | over puts a colour over what is already there: the embers in front of the pillar must find the stone there. Measured, the embers drawn first: the stone covers ember 4, and "An ember in front of the pillar is put over the stone" fails (run a15).
the depth buffer cleared to 1, from `UNDEFINED` to `DEPTH_ATTACHMENT_OPTIMAL` each frame | a depth test reads what is stored, and nothing is kept from the frame before (its store op is `DONT_CARE`). No variant leaves the clear out: checked only by reading it.

@checks Stage 3 still looks for `Source/Shaders/sort.comp`, which Step 9 writes.

@hint
Lesson 85's App A drew its rocks from a pool the same way: `AddVertexBinding` and two `AddVertexAttribute` calls with
`offsetof(Common::Vertex3D, position)` and `normal`. `glm::radians(45.f)` turns degrees into what `Perspective` takes.
The trap: the aspect is the scene's viewport's, 512 / 480, not the target's.

@pseudo
MakeScene:
    if TargetWidth() != 512 or TargetHeight() != 512:
        return Failed(InvalidArgument, "the picture is 512 x 512: ...")
    cube = MakeCube(1); stoneIndices = its index count
    stoneVertices = HostBuffer(cube.vertices, VERTEX_BUFFER)
    stoneIndexBuffer = HostBuffer(cube.indices, INDEX_BUFFER)
    drawPush.view = LookAt(eye, lookAt)
    drawPush.projection = Perspective(radians(45), 512 / 480, 1, 30)
    return depth = ImageBuilder: target's size, D32_SFLOAT, DEPTH_STENCIL

MakePipelines:
    stone = GraphicsPipelineBuilder: stone.vert, colour.frag,
        binding 0 of sizeof(Vertex3D): position, normal;
        cull back, front counter-clockwise; colour and depth formats;
        depth test LESS, depth write on; push range sizeof(DrawPush)
    return Ok()

ExecuteIteration, after the target's move:
    TransitionImage(cb, depth, depth aspect, UNDEFINED -> DEPTH_ATTACHMENT)
    depth attachment: CLEAR to 1, DONT_CARE; rendering.pDepthAttachment
    after vkCmdBeginRendering:
        viewport and scissor: 512 x 480 from (0, 0)
        stone.Bind; push drawPush; bind the two buffers
        vkCmdDrawIndexed(cb, stoneIndices, 1, 0, 0, 0)

@mine

@seen Still stage 3: the spec names `Shaders/sort.comp`, the next step's, and `RunApps` checks it before it runs the app.

## Step 9 · The sort: keys by depth, sixteen passes, and a strip {think}

@job
The embers, the sort and a picture of it: `Shaders/sort.comp`, `Shaders/strip.vert`, and `Embers.hpp` and
`Embers.cpp` again. `Setup` puts the README's vortex into a storage buffer, makes the buffers the sort writes, one set
of three bindings, the sort's compute pipeline and the strip's pipeline; it refuses, `NotSupported`, a GPU whose
subgroups cannot take a ballot or which cannot run one group of 256 invocations. Each frame, before the rendering, one
dispatch of one group [[moves]] every ember to this frame and sorts the embers far to near by their depth; inside the
rendering the strip shows the sorted keys under the scene. The app gains its option, `--seed`.

@idea
1. **The embers, and what the sort writes.** The vortex is a `HostBuffer` of 256 `Ember`s, written once. The sort
   writes two buffers the CPU never reads, made with a `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) of
   storage usage: `now`, where each ember is this frame (a `vec4`: the place and the size), and `sorted`, 256 pairs of
   a key and the ember it belongs to, in order.
2. **One set for every shader.** Binding 0 the embers, 1 `now`, 2 `sorted`, each a storage buffer seen by the compute
   and vertex stages: a `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-11), Step 11), an allocator of one set
   ([Lesson 30](lesson:30#step-17), Step 17), and a `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11).
3. **One group of 256.** A pass [[moves]] keys between invocations through shared memory, which belongs to one group: all
   256 keys must be in one. Vulkan promises only 128 invocations a group (`Pipelines/Compute.hpp`, `ComputeLimits`),
   so `Setup` asks this GPU with `QueryComputeLimits` and `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11);
   the course's GPU allows 1024 (Lesson 55's `renders/make.out`: "maxComputeWorkGroupInvocations 1024"). `ValidateDispatch`
   returns a list of problems, empty when there are none. And `Setup` asks `DescribePhysicalDevice` ([Lesson 10](lesson:10#step-27), Step 27) for
   subgroups that can take a ballot, as [Lesson 64](lesson:64#step-9), Step 9 does: on the course's GPU, 32 subgroups of
   8 in the group (the app logs "subgroups of 8: 32 in the group of 256"; `renders/appvariants.out`, the reference run
   of 22 November).
4. **Move, then key.** Each invocation takes its place, `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID`
   ([Lesson 62](lesson:62#step-2), Step 2), [[moves]] that ember to the frame's angle, writes `now`, and works out how far
   in front of the eye it is: minus row 2 of the [[view]] matrix times the place, pushed with the frame's number. The depth
   becomes a 16-bit key over the depths 4 to 14, where the vortex is: 65535 at 4 or nearer, 0 at 14 or further. Far is
   small, because the sort puts small keys first.
5. **Sixteen passes** ([Lesson 64](lesson:64#step-1), Steps 1 and 2). Each a stable split by one bit, bit 0 first: a
   ballot of "my bit is 0", its exclusive bit count for the zeros before me in my subgroup, each subgroup's total in
   shared memory, and two [[barriers]] a pass ([Lesson 64](lesson:64#step-4), Step 4). After the last, slot k holds the
   k-th farthest ember; embers of one key stay in their numbers' order.
6. **A barrier, then the strip.** The draws read `now` and `sorted` in their vertex shaders: one memory barrier
   ([Lesson 26](lesson:26#step-25), Step 25) from the compute shader's writes to the vertex shader's reads. The strip is
   256 quads through the whole target's viewport, slot k at x = 2k, grey by its key's high byte: sorted, it brightens
   from left to right.

@figure embers

@plan
1. `Embers.hpp`: the descriptor include; the structures `Ember` (six members, the README's) and `SortPush`, a
   `glm::vec4` `depthRow`, a `uint32_t` `frame` and three unused; private `MakeSet` and `MakeSort`; members: `seed_`,
   `111u`; a `SortPush`; three more buffers, `embers_`, `now_`, `sorted_`; the descriptor allocator, the set layout and
   the set; the sort's and the strip's pipelines.
2. `Embers.cpp`: `kEmbers`, `256u`; the pillar's centre; the README's `MakeVortex`, copied as it is. The constructor
   adds the option `"seed"` into `seed_`.
3. `MakeScene`: also row 2 of the [[view]] matrix into the push's `depthRow`. glm indexes a matrix by
   column, so row 2 of the matrix is column 2 of its `glm::transpose()`: index the transpose with 2.
4. `Setup`: a step `"subgroups"` after `"device"`: `DescribePhysicalDevice()` of the device's physical handle, with
   `VK_NULL_HANDLE` for the surface it also takes (no window is asked about); unless its
   `subgroupOps` contain `Basic` and `Ballot`, return `Failed()` with `ErrorCode::NotSupported`; log the subgroup size.
   Then steps `"set"` and `"sort"` before `"pipelines"`.
5. `MakeSet`: a `HostBuffer()` of `MakeVortex()` of the seed, storage usage; two `BufferBuilder` buffers, `now` of 256
   times 16 bytes and `sorted` of 256 times 8, storage usage; a set layout of three storage-buffer bindings, compute and
   vertex stages; an allocator of one set and three storage buffers; the set allocated; a `DescriptorWriter` with the
   three buffers, whole, then `Update()`.
6. `MakeSort`: `QueryComputeLimits()`, then `ValidateDispatch()` of one group of 256 by 1 by 1; its first problem, if
   any, returned as `NotSupported`. Then a `ComputePipelineBuilder` of `sort.comp`, the set layout, a compute push range
   of the `SortPush`'s size ([Lesson 55](lesson:55#step-12), Step 12); its `Build()` returns the pipeline or an error.
7. `MakePipelines`: the strip's, `strip.vert` and `colour.frag`, no culling, the target's format and the depth format
   (the rendering has both attachments, and every pipeline drawn in it names both), depth test and writes off, the set
   layout.
8. `ExecuteIteration`, before the target's move: the frame's `Index()` into the push's `frame`; bind the sort, the set
   (compute bind point) and the push; `vkCmdDispatch()` of 1, 1, 1; `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`. After the pillar: the whole target's
   viewport with the frame's `SetViewportAndScissor()` ([Lesson 37](lesson:37#step-12), Step 12), the strip bound with the set, `vkCmdDraw()` of 6 vertices and 256 [[instances]].
9. `sort.comp`: the README's declarations; the key as the README gives it (my code calls its function `DepthKey`); the place, the move, `now`, the key into shared memory
   with the ember's number; the sixteen passes of Lesson 64's split; `sorted` at the place.
10. `strip.vert`: slot `gl_InstanceIndex`, corner `gl_VertexIndex` of two triangles; the grey from `sorted`; the pixel
    into clip space over the whole 512 by 512 target.

@rules
== The group and the device
one group of 256, `ValidateDispatch` asked first | all 256 keys live in one group's shared memory. A group larger than the device's `maxComputeWorkGroupInvocations` breaks `VUID-RuntimeSpirv-x-06432` (Vulkan-Docs 1.4.357), and Vulkan promises only 128 for that limit (`Pipelines/Compute.hpp`, `ComputeLimits`). The course's GPU allows 1024, so the check never fires here: checked only by reading it.
subgroups with `Basic` and `Ballot`, else `NotSupported` | the passes use `subgroupBallot` and its bit counts, and `subgroupElect`. Every GPU here has them: checked only by reading it.
== The key
the place `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID` | Vulkan promises that formula, when the subgroups are full, not `gl_LocalInvocationID.x` ([Lesson 62](lesson:62#step-2), Step 2). In Lesson 62's measurement on the course's GPU the two agreed for all 64 invocations of its group; where they also agree in this group of 256, a shader that uses `gl_LocalInvocationID.x` passes. Not measured here: checked only by reading it.
the key from where the ember is this frame: its angle plus its spin times the frame's number | the vortex turns, and the order with it. Measured, the key made from where the ember was at frame 0: only "The order is sorted again every frame" fails, 5 of 6 (run a03).
the key `65535 - round(t × 65535)`, `t` the depth from 4 to 14, clamped | far is small, so the sort puts the farthest first. Measured, the key growing with the depth: near over far and the turning pair, embers 2 and 3, both fail, 4 of 6 (run a02).
== The passes
sixteen passes, bit 0 first | the key has sixteen bits, and a pass orders only by its own bit: the passes before carry the lower bits' order through it because each split is stable ([Lesson 64](lesson:64#step-2), Step 2). Measured, eight passes: the strip turns back where the high byte was never sorted, 5 of 6 (run a06).
a zero goes to the zeros before it; a one after every zero, to the ones before it | the stable split of [Lesson 64](lesson:64#step-1), Step 1. Measured, the ones first: the list runs near to far, 3 of 6 (run a04).
a zero's place among its subgroup's zeros, `subgroupBallotExclusiveBitCount` | the zeros before it, not itself. Measured, the inclusive count: keys land on each other's places and some embers are lost, 2 of 6 (run a05).
a ballot and its bit counts | stage 3's first two checks look for `OpGroupNonUniformBallot` and `OpGroupNonUniformBallotBitCount`. Measured, the same counts with `subgroupExclusiveAdd` and `subgroupAdd`: stage 3 stops, 1 of 3, so the app is never run and its picture is not checked (run a09).
two [[barriers]] a pass | stage 3's third check looks for `OpControlBarrier`. Measured, the second left out: stage 5, 2 of 6 (run a07, a race: the same in three runs here); both left out: stage 3, 2 of 3 (run a08).
== The frame
a memory barrier from the compute shader's writes to the vertex shader's reads | the draws read `now` and `sorted`. Measured, left out: stage 4, "READ_AFTER_WRITE hazard detected" at the draws' reads of `sorted` and `now` (run a16).
the strip: slot k from x = 2k, 2 wide, rows 488 to 503, grey `key >> 8` over 255 | the check reads row 495 from x = 0 to 511.

@checks

@hint
Lesson 64's App B sorted 256 bars in one group the same way: its pass is this pass, with `fromAt` called `emberAt`
here. `Ember`'s `vec3 colour` then `float size` take 16 bytes together in `std430`, so the C++ structure of six members,
`glm::vec3` among them, is 32 bytes as the shader reads it. The trap: the key must come from the place the ember is
[[moved]] to, the same `p` that goes into `now`.

@pseudo
sort.comp, local size 256:
    place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
    e = embers[place]; a = e.angle + e.spin * frame
    p = (e.radius cos a, e.height, e.radius sin a)
    now[place] = (p, e.size)
    keyAt[place] = DepthKey(-dot(depthRow, (p, 1))); emberAt[place] = place
    for b from 0 while b < 16:
        key = keyAt[place]; ember = emberAt[place]
        zero = bit b of key is 0
        mask = subgroupBallot(zero)
        before = subgroupBallotExclusiveBitCount(mask)
        if subgroupElect():
            zeros[gl_SubgroupID] = subgroupBallotBitCount(mask)
        barrier()
        zerosBefore = before + zeros of the subgroups before mine
        allZeros = zeros of every subgroup
        to = zero ? zerosBefore : allZeros + (place - zerosBefore)
        keyAt[to] = key; emberAt[to] = ember
        barrier()
    sorted[place] = (keyAt[place], emberAt[place])

ExecuteIteration, first:
    sortPush.frame = frame.Index()
    sort.Bind; bind set (COMPUTE); push sortPush; vkCmdDispatch(cb, 1, 1, 1)
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE -> VERTEX, STORAGE_READ)

@mine

@seen Every stage runs now. No ember is drawn yet: the strip passes, brightening from left to right, and so does the pillar hiding ember 5, which is not there; the four checks that read embers fail, reading the sky and the stone.

## Step 10 · The embers, far to near {think}

@job
The embers themselves: `Shaders/spark.vert`, `Shaders/spark.frag`, their pipeline, and one draw of 256 [[instances]],
after the pillar and before the strip. Each [[instance]] is the ember in its slot of the sorted list, a disc facing the
camera, written in premultiplied colour and put over what is there; depth tested against the pillar, never written.

@idea
1. **Instance k is slot k.** The draw has 256 [[instances]] of 6 vertices, two triangles each, and no vertex buffer. The
   vertex shader takes ember `sorted[k].y` for [[instance]] k. Vulkan blends a draw's [[instances]] in their order, lowest first,
   so the farthest is put down first and the nearest last.
2. **A [[quad]] that faces the camera.** The ember's place through the [[view]] matrix is in [[view]] space, where x is across the
   picture and y up it; [[moving]] the corner by its size there, then through the projection, gives a square that always
   faces the camera, as big as the ember.
3. **A soft disc.** The fragment shader knows how far it is from the middle: 0 at the middle, 1 at the middle of each
   edge, up to 1.41 in the corners. Past 1 it is discarded, inside
   three quarters its alpha is 0.55, and it fades to 0 at the rim.
4. **Premultiplied over** ([Lesson 44](lesson:44#step-2), Steps 2 and 5). The shader writes the colour already times
   its alpha; the blend `PremultipliedAlpha` adds what is there times one minus that alpha:
   `out = src + dst × (1 - src.a)`, over.
5. **Tested, not written** ([Lesson 44](lesson:44#step-6), Step 6). The depth test throws away the fragments behind the
   pillar; no ember writes depth, so an ember drawn early never hides one drawn after it.

@plan
1. `Embers.hpp`: an `std::optional` pipeline for the embers.
2. `MakePipelines`, between the stone's and the strip's: a `GraphicsPipelineBuilder` of `spark.vert` and `spark.frag`;
   no culling; the colour attachment with `AddColorAttachment()` ([Lesson 21](lesson:21#step-15), Step 15), the target's format and
   `Pipelines::BlendMode::PremultipliedAlpha`; the depth format; depth test on with `VK_COMPARE_OP_LESS`, depth writes
   off; the set layout; a vertex push range of the `DrawPush`'s size.
3. `ExecuteIteration`, after the pillar's draw: bind the embers' pipeline, the set (graphics bind point) and the push
   constants; `vkCmdDraw()` of 6 vertices and 256 [[instances]].
4. `spark.vert`: the ember of slot `gl_InstanceIndex`; its place from `now` through the [[view]]; the corner of
   `gl_VertexIndex`, times the size, added to x and y; through the projection; the corner and the colour out.
5. `spark.frag`: `r` the corner's length; discard past 1; alpha `0.55` times one minus `smoothstep()` from `0.75` to
   `1.0` of `r`; the colour times alpha, and alpha.

@rules
the ember of [[instance]] k: slot k of `sorted` | the order is in the [[instances]]: measured, the embers drawn in their own order, 4 of 6 (run a01).
the colour written times its alpha, and the blend `PremultipliedAlpha` | over in premultiplied colour, `ONE` and `ONE_MINUS_SRC_ALPHA` ([Lesson 44](lesson:44#step-5), Step 5). Measured: `AlphaBlend` on the same colour, the colour times alpha twice, 2 of 6 (run a10); `Additive`, 2 of 6 (run a11); the colour not multiplied, 2 of 6 (run a12).
depth test `LESS` | an ember behind the pillar must not show. Measured, the test off: ember 5 shows over the stone, 5 of 6 (run a13).
no depth writes | a see-through [[surface]] drawn early must not throw away one drawn after it ([Lesson 44](lesson:44#step-6), Step 6). Here every ember is drawn after every farther one, unless two share a key (Step 5). Measured, depth written: all six checks pass, and the whole capture is the reference's, 0 of 262 144 pixels unlike (run a14, 22 November). No check catches it: checked only by reading it.

@checks

@hint
The six corners as a `const vec2` array of (-1, -1), (1, -1), (1, 1), (-1, -1), (1, 1), (-1, 1), indexed by
`gl_VertexIndex`. `sorted[gl_InstanceIndex].y` is the ember; `.x` is its key. The trap: add the corner in [[view]] space,
after the [[view]] matrix and before the projection, or the quad turns with the world.

@pseudo
spark.vert:
    ember = sorted[gl_InstanceIndex].y; corner = corners[gl_VertexIndex]
    centre = view * (now[ember].xyz, 1)
    centre.xy += corner * now[ember].w
    local = corner; colour = embers[ember].colour
    gl_Position = projection * centre

spark.frag:
    r = length(local); if r > 1: discard
    alpha = 0.55 * (1 - smoothstep(0.75, 1.0, r))
    result = (colour * alpha, alpha)

MakePipelines, the embers: spark.vert, spark.frag, no culling,
    AddColorAttachment(target's format, PremultipliedAlpha),
    depth test LESS, depth write off, set layout, push sizeof(DrawPush)
ExecuteIteration, after the pillar:
    sparks.Bind; bind set (GRAPHICS); push drawPush
    vkCmdDraw(cb, 6, 256, 0, 0)

@mine

@seen

## Step 11 · App B: the app, the camera and the floor {quick}

@job
The three C++ files of App B in a first form that runs, `main.cpp`, `Toybox.hpp` and `Toybox.cpp`, and two shaders,
`Shaders/ground.vert` and `Shaders/colour.frag`. The class `Apps::Toybox` makes a device that can draw and dispatch and
has the two features the batches need; `Setup` makes the camera, a depth buffer and the floor's pipeline; each frame
clears the target to the evening sky, `10141C`, and draws the floor in the scene's viewport, the 448 rows at the top. A
target of another size than 512 by 512 is refused, `InvalidArgument`; a GPU without the two features is not chosen,
and anything that cannot be made comes back from `Setup` as its error.

@idea
1. **The class, and one line of `main`,** as App A's (Step 7).
2. **A device for batches.** `GraphicsOperations()` and `ComputeOperations()`, and two features required:
   `multiDrawIndirect`, so that one call may read four commands, and `drawIndirectFirstInstance`, so that a command's
   `firstInstance` may be other than 0 ([Lesson 83](lesson:83#step-8), Step 8). Required, each is a must: the
   framework chooses a GPU that has both ([Lesson 37](lesson:37#step-15), Step 15).
3. **The camera.** The eye at (0, 9, 16) looking at (0, 0, 1), 50 degrees, near 1, far 60, the aspect of the scene's
   viewport, 512 / 448: one matrix, projection times [[view]], pushed to every vertex shader. Step 12 takes the culling's
   planes from its rows.
4. **The floor, and depth.** A depth buffer as App A's; the floor is one [[quad]] of 6 vertices made in its vertex shader,
   25 across at y = 0, darker towards the back, depth tested and written: the toys stand on it.

@plan
1. `main.cpp` and `Toybox.hpp` as App A's, for `Apps::Toybox`; in the class, private `MakeCamera` and `MakePipelines`,
   a `glm::mat4` `viewProjection_`, an `std::optional` image for depth and an `std::optional` pipeline for the floor.
2. `Toybox.cpp`: the sky, `0x10141Cu`; the scene's height, `448u`; the depth format; the eye and the point it looks at.
   The constructor passes `"Toybox"` and a brief.
3. `Setup`: `RunSteps` of `"device"` (a `DeviceFeatureSet`, `GraphicsOperations()`, `ComputeOperations()`, then
   `Require()` of `multiDrawIndirect` and `drawIndirectFirstInstance` of `VkPhysicalDeviceFeatures`; `CreateDevice`
   given the set, moved in), `"camera"` and `"pipelines"`.
4. `MakeCamera`: refuse a target that is not 512 by 512; `viewProjection_` from `Common::Perspective()` (50 degrees, in
   radians) times `Common::LookAt()`; return the depth image, as App A's.
5. `MakePipelines`: the floor's, `ground.vert` and `colour.frag`, no culling, the target's and the depth format, depth
   test `VK_COMPARE_OP_LESS` and writes on, a vertex push range of one `glm::mat4`; return `Ok()`.
6. `ExecuteIteration`: as App A's frame with its depth buffer (Steps 7 and 8), cleared to the sky; inside the rendering,
   the scene's viewport and scissor of 512 by 448, the floor bound, its push, `vkCmdDraw()` of 6 vertices.
7. `ground.vert`: corner `gl_VertexIndex` of two triangles; the README's two greens, mixed by how far forward the corner
   is; the corner at x and z times `12.5`, y 0, through the camera.

@rules
`multiDrawIndirect` and `drawIndirectFirstInstance` required | each batch is one call of four commands, and each command's `firstInstance` is where its run starts: without the features, both are against Vulkan's rules ([Lesson 83](lesson:83#step-8), Step 8). Measured, `multiDrawIndirect` left out: the app's own check stops `Setup`, "4 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", exit code 1 at stage 4 (run b05). Measured, `drawIndirectFirstInstance` left out: the app's own test of the feature stops `Setup`, "drawIndirectFirstInstance is needed", exit code 1 at stage 4 (run b06).
a 512 by 512 target, else `InvalidArgument` | every check of the picture is a pixel at a fixed place. No run here used another size: checked only by reading it.
the camera: the eye at (0, 9, 16), looking at (0, 0, 1); 50 degrees, aspect 512 / 448, near 1, far 60 | the checks' pixels, and the culling's planes (Step 12), are where these put them.
the scene's viewport and scissor, 512 by 448 from (0, 0) | the bars are drawn under it (Step 12). No variant changes it: checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/batch.comp`, which Step 12 writes.

@hint
`Require` takes a pointer to a member, `&VkPhysicalDeviceFeatures::multiDrawIndirect`, and returns the set, so the
calls chain after `ComputeOperations()`. The floor needs no vertex buffer and no set: its pipeline has only the push
range. The trap: the aspect is 512 / 448, the scene's.

@pseudo
Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
                  .Require(multiDrawIndirect)
                  .Require(drawIndirectFirstInstance)
              return CreateDevice(move(features)),
    "camera": MakeCamera(), "pipelines": MakePipelines() })

MakeCamera:
    refuse a target that is not 512 x 512 (InvalidArgument)
    viewProjection = Perspective(radians(50), 512 / 448, 1, 60)
                     * LookAt((0, 9, 16), (0, 0, 1))
    return depth = ImageBuilder: target's size, D32_SFLOAT, DEPTH_STENCIL

ExecuteIteration: as App A's, depth too; the sky 0x10141C;
    viewport and scissor 512 x 448; ground.Bind; push viewProjection
    vkCmdDraw(cb, 6, 1, 0, 0)

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/batch.comp`, Step 12's.

## Step 12 · The toys, the culling, and twelve commands {think}

@job
The toys and the GPU's work on them, up to the commands: `Shaders/cull.comp`, `Shaders/batch.comp` (its first half),
`Shaders/bars.vert`, and `Toybox.hpp` and `Toybox.cpp` again. `Setup` makes the pool of four shapes, the README's toys,
the culling's planes, the buffers the shaders write and one set of five bindings, the two compute pipelines and the
bars' pipeline. Each frame, before the rendering, the culling writes every toy's flag, kept or culled, and the batching
writes twelve draw commands, one for each pair of material and shape; after the floor, the bars show each command's
count. At the end the app reads the commands back and logs the counts. The app gains `--seed`.

@idea
1. **The pool.** Four shapes, each inside a sphere of radius 1, one after another in one vertex buffer and one index
   buffer; where each lies is a table of four (`indexCount`, `firstIndex`, `vertexOffset`), a storage buffer the
   batching copies into the commands ([Lesson 83](lesson:83#step-1), Step 1).
2. **Six planes** ([Lesson 85](lesson:85#step-5), Step 5). Each a row of the camera's matrix added to row 3 or taken
   from it, or row 2 alone for the near plane, divided by the length of its xyz so that its value at a point is a
   distance. Worked out once, pushed to the culling, 96 bytes.
3. **The culling.** One invocation a toy: culled when its centre is more than its radius outside any plane, kept
   otherwise; its flag, 1 or 0, into a buffer of 256.
4. **A barrier, then the commands.** The batching reads every toy's flag, so a memory barrier from the culling's writes
   to the batching's reads. Its invocations 0 to 11 each write command c, for key c = material × 4 + shape: the kept
   toys of a smaller key are where its run will start, `firstInstance`; the kept toys of key c, `instanceCount`; and
   shape c % 4's place in the pool. No atomics: each command has its own invocation.
5. **The bars.** The commands live in a host-visible buffer that is also an indirect buffer; the bars' vertex shader
   reads each command's `instanceCount`, 2 pixels a toy; the CPU reads them at the end, after `RecordHostReadBarrier`
   ([Lesson 26](lesson:26#step-15), Step 15), a barrier from the compute shader's writes to the host's reads, and the
   buffer's `Invalidate()` ([Lesson 16](lesson:16#step-13), Step 13), which makes the GPU's writes visible to the CPU.

@figure batches

@plan
1. `Toybox.hpp`: the structures `Toy`, `Shape` and `Frustum` (the README's); `Cleanup`; private `MakePool`, `MakeToys`,
   `MakeSet`, `MakeCompute`; members: `seed_`, the frustum, the four shapes, a flag that a frame has run, seven
   buffers (vertices, indices, toys, shapes, flags, sorted list, commands), the descriptor allocator, [[layout]] and set,
   and three pipelines, cull, batch and bars.
2. `Toybox.cpp`: `kToys`, `kGroup` (`64u`), `kMaterials`, `kShapes`, `kCommands`; the README's `ToysFor`, copied as it
   is, and `Plane`, a row divided by the length of its xyz. The constructor adds `"seed"`.
3. `Setup`: steps `"pool"`, `"toys"`, `"set"` and `"compute"` after `"camera"`.
4. `MakeCamera`: the six planes, from the rows of `viewProjection_`. glm indexes a matrix by column, so row k of
   the matrix is column k of its `glm::transpose()`: index the transpose with k.
5. `MakePool`: the four shapes of the README; for each, its place (index count, first index, vertex offset), then its
   vertices and indices appended; two `HostBuffer()`s. `MakeToys`: a `HostBuffer()` of `ToysFor()`, storage usage.
6. `MakeSet`: the shapes' table (`HostBuffer()`, storage); the flags and the sorted list (`BufferBuilder`, 256 times 4
   bytes, storage); the commands, a `HostBuffer()` of twelve zeroed `VkDrawIndexedIndirectCommand`s, indirect and
   storage usage. A set layout of five storage buffers, 0, 3 and 4 seen by compute and vertex shaders, 1 and 2 by
   compute; one set; the five written, whole.
7. `MakeCompute`: two `ComputePipelineBuilder`s ([Lesson 55](lesson:55#step-12), Step 12), each with the set layout:
   `cull.comp` with a push range of the `Frustum`'s size, and `batch.comp`. `MakePipelines`: the bars', `bars.vert` and
   `colour.frag`, the target's format and the depth format, no depth test, the set layout.
8. `ExecuteIteration`, before the target's move: `DispatchFor()` of 256 by groups of 64 ([Lesson 55](lesson:55#step-9), Step 9: it
   returns the groups to dispatch, 4 by 1 by 1 here); the culling bound with the
   set and its push, dispatched; `RecordMemoryBarrier()` from the compute shader's storage writes to its storage reads;
   the batching bound and dispatched; a barrier from the compute shader's writes to `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT`
   and the vertex shader, `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT` and storage reads; `RecordHostReadBarrier()`. After
   the floor: the whole target's viewport, the bars bound with the set, `vkCmdDraw()` of 6 vertices and 12 [[instances]].
   Then mark that a frame has run.
9. `Cleanup`: unless a frame has run, `Ok()`; `Invalidate()` the commands, copy the twelve out, log the kept toys and
   each material's four counts.
10. The three shaders, as the README says: `cull.comp`, local size 64, one flag a toy; `batch.comp`, local size 64,
    the commands only for now: each invocation below 12 writes command c; `bars.vert`, one bar a command, 2 pixels a toy.

@rules
== The culling
culled when `dot(plane.xyz, centre) + plane.w` is less than minus the radius, for any plane | a sphere is out only when all of it is: its centre more than its radius outside one plane ([Lesson 85](lesson:85#step-5), Step 5). Measured, the centre alone: toy 0 is culled and the gilt balls' bar is a toy short, 5 of 7 (run b01).
the six planes, each normal pointing in | a toy is inside where every plane's value is at least minus its radius. Measured, the left plane pointing out: only toys at the left edge or past it are kept, 2 of 7 (run b03); the test's answer not used: the bar grows past 21, 6 of 7 (run b02).
a barrier from the culling's writes to the batching's reads | the batching reads all 256 flags. Measured, left out: stage 4, "READ_AFTER_WRITE hazard detected" (run b13).
== The commands
command c for key c = material × 4 + shape: `firstInstance` the kept toys of a smaller key, `instanceCount` those of key c, the rest from shape c % 4 | Step 13's ranks put the toys of key c from slot `firstInstance` on, and each material's four commands sit next to each other for Step 14's one multi-draw. Measured, the commands laid out shape by shape: 2 of 7 (run b09); every `firstInstance` 0: every command draws the first toys of the list, 2 of 7 (run b07).
a barrier from the batching's writes to the indirect reads and the vertex shader's reads | the draws read the commands as their parameters, and the bars read them in a vertex shader. Measured, left out: stage 4, "READ_AFTER_WRITE hazard detected" (run b14).
== The bars
command c's bar from x = 16 + 41c, 33 wide, on row 506, 2 pixels a toy | the checks read the gilt balls' bar, command 8, at x = 360.

@checks

@hint
`MakePool` is Lesson 85's: a loop over the four meshes that keeps each one's place before it appends it. The commands'
buffer must have both `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` and storage usage: the shader writes it, the draw reads it.
In GLSL the command is a `struct` of five 32-bit members in the order of `VkDrawIndexedIndirectCommand`, `int` for the
vertex offset. The trap: count only the kept toys, `visible[k]` not 0, in both counts.

@pseudo
cull.comp, local size 64:
    t = gl_GlobalInvocationID.x; if t >= 256: return
    kept = 1
    for each of the 6 planes p:
        if dot(p.xyz, toys[t].centre) + p.w < -toys[t].radius: kept = 0
    visible[t] = kept

batch.comp, local size 64:
    Key(t) = toys[t].material * 4 + toys[t].shape
    t = gl_GlobalInvocationID.x; if t >= 256: return
    if t < 12:
        before = 0; count = 0
        for k from 0 while k < 256, visible[k] not 0:
            if Key(k) < t: before += 1, else if Key(k) == t: count += 1
        s = shapes[t % 4]
        commands[t] = (s.indexCount, count, s.firstIndex,
                       s.vertexOffset, before)

ExecuteIteration, first:
    groups = DispatchFor({256, 1, 1}, {64, 1, 1})
    cull.Bind; set; push frustum; vkCmdDispatch(groups)
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE -> COMPUTE, STORAGE_READ)
    batch.Bind; set; vkCmdDispatch(groups)
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE ->
        DRAW_INDIRECT | VERTEX, INDIRECT_COMMAND_READ | STORAGE_READ)
    RecordHostReadBarrier(cb, COMPUTE, STORAGE_WRITE)

@mine

@seen Every stage runs. The bars stand at their counts and both bar checks pass; no toy is drawn yet, so the five checks of toys read the floor.

## Step 13 · The ranks, and one draw of twelve commands {think}

@job
The sort, and the toys drawn by it: the second half of `Shaders/batch.comp`, `Shaders/toy.vert`, `Shaders/clay.frag`,
and `Toybox.hpp` and `Toybox.cpp` again. Every kept toy works out its rank and writes its number at that slot of the
sorted list. `Setup` asks the indirect limits about the draw and makes one toy pipeline, clay's; each frame binds it
once and draws all twelve commands with one `vkCmdDrawIndexedIndirect`. Every toy is drawn as clay for now: Step 14
gives each material its own. A GPU or device that cannot take this draw is refused, `NotSupported`, with the first
problem `ValidateIndirectDraw` found.

@idea
1. **Each toy finds its own slot** (Step 1). A kept toy counts the kept toys that come before it: a smaller key, or the
   same key and a smaller number. That count is its rank; it writes its number there. No two toys get one slot, no toy
   writes another's, and no atomics: the list is the same every frame, toys alike in the order of their numbers. At most
   256 × 256 = 65 536 comparisons a frame, which is little at this size (Step 1).
2. **The runs match the commands.** The toys of key c take the slots from the number of kept toys with a smaller key,
   which is command c's `firstInstance`, and there are `instanceCount` of them: each command's run is its toys.
3. **`gl_InstanceIndex` counts on from `firstInstance`** ([Lesson 08](lesson:08#step-2), Step 2: "`firstInstance`, then
   one more for each copy"): [[instance]] i of command c
   is slot `firstInstance + i`, so the vertex shader takes its toy from `sorted[gl_InstanceIndex]`, and the shape is
   the command's own.
4. **One multi-draw.** `vkCmdDrawIndexedIndirect` with a draw count of 12 and a stride of 20 reads the twelve commands
   in turn. `QueryIndirectLimits` and `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Steps 7 and 8) say first
   whether this device may make the call: a draw count of 12 needs `multiDrawIndirect`, and a `firstInstance` other
   than 0, `drawIndirectFirstInstance`.

@plan
1. `batch.comp`: the sorted list's declaration, binding 3; after the commands, a culled toy returns; a kept toy counts
   its rank over the 256 toys, skipping the culled, and writes its number at that slot.
2. `toy.vert`: the README's vertex: the toy in slot `gl_InstanceIndex` of `sorted`, its turn about y, its tint out. `clay.frag`: the
   README's clay.
3. `Toybox.hpp`: private `CheckDraws`; an array of three `std::optional` pipelines, the materials'.
4. `Toybox.cpp`: `kStride`, the size of `VkDrawIndexedIndirectCommand`. A step `"draws"`, `CheckDraws`, before
   `"pipelines"`: `QueryIndirectLimits()`, each feature kept only if the device was made with it (`Features()` and its
   `IsEnabled()`, [Lesson 10](lesson:10#step-37), Step 37: true when that feature was switched on); `ValidateIndirectDraw()` of the commands' size and usage, offset 0, 12 commands, stride and size 20;
   its first problem returned as `NotSupported`; the same without `drawIndirectFirstInstance`.
5. `MakePipelines`, after the floor's: one toy pipeline, `toy.vert` and `clay.frag`, the pool's binding and two
   attributes, back faces culled, the target's format and the depth format, depth test and writes on, the set layout and the camera's push range, into the first
   of the three.
6. `ExecuteIteration`, after the floor: the pool's two buffers bound; the clay pipeline bound with the set and the
   camera; `vkCmdDrawIndexedIndirect()` of the commands from offset 0, a draw count of 12, a stride of 20.

@rules
a kept toy's rank: the kept toys with a smaller key, or the same key and a smaller number | one slot each, and the toys of a key in a row. Measured: ties not broken by number, toys of one key share one slot, most slots are never written, and most toys are not drawn, 3 of 7 (run b10); the culled toys counted, the ranks are pushed on past the commands' runs, and toys are drawn with other keys' shapes and pipelines, 3 of 7 (run b11). Two things in those runs are the GPU's to decide, not Vulkan's: in b10 several invocations write one slot, and which write stays is not defined (a race); in both, the draws read slots of `sorted` that no toy wrote, in a buffer that was never cleared. On the course's GPU b10 failed the same four checks with the same colours in four runs, and the three of 22 November gave one picture (69 498 of 262 144 pixels unlike the reference's each time); another GPU may draw something else.
no atomics in `batch.comp` | stage 3's check forbids `OpAtomicIAdd`: slots taken with `atomicAdd` come in the order invocations reach the counter, not sorted. Measured: stage 3, 0 of 1 (run b12).
the toy from `sorted[gl_InstanceIndex]` | `gl_InstanceIndex` starts at the command's `firstInstance`: the run. No variant reads another slot: checked only by reading it. (Run b07, in Step 12's rules, is the other side of it: every `firstInstance` 0.)
`ValidateIndirectDraw` asked before the first frame, with the device's features | Vulkan forbids a draw count above 1 without `multiDrawIndirect` (`VUID-vkCmdDrawIndexedIndirect-drawCount-02718`) and a `firstInstance` other than 0 without `drawIndirectFirstInstance`; this app says so in `Setup`, before anything is recorded. Measured, the device made without either: the app's own check stops `Setup`, exit code 1 at stage 4 (runs b05, b06).

@checks

@hint
The rank's loop is the commands' loop with one more condition: `other == key && k < t`. In the vertex shader, the turn
about y is a `mat3` of `cos(a)`, `sin(a)` as the README gives it, `a = 1.3 * float(t)`. The trap: skip the culled toys
in the rank too, or every culled toy before a kept one pushes it on a slot.

@pseudo
batch.comp, after the commands:
    if visible[t] is 0: return
    key = Key(t); rank = 0
    for k from 0 while k < 256:
        if visible[k] is 0: skip it
        if Key(k) < key, or Key(k) == key and k < t: rank += 1
    sorted[rank] = t

CheckDraws:
    limits = QueryIndirectLimits(physical)
    limits.multiDrawIndirect &&= Features().IsEnabled(multiDrawIndirect)
    limits.drawIndirectFirstInstance &&=
        IsEnabled(drawIndirectFirstInstance)
    problems = ValidateIndirectDraw(size, usage, 0, 12, 20, 20, limits)
    if problems: return Failed(NotSupported, problems[0])
    if not limits.drawIndirectFirstInstance:
        return Failed(NotSupported, ...)

ExecuteIteration, after the floor:
    vertices.BindAsVertexBuffer(cb); indices.BindAsIndexBuffer(cb, UINT32)
    materials[0].Bind; set; push viewProjection
    vkCmdDrawIndexedIndirect(cb, commands, 0, 12, 20)

@mine

@seen Every kept toy is drawn, each at its place and with its shape, all in clay: the clay gem passes; the glaze and gilt toys, toy 0 among them, fail on their colour.

## Step 14 · Three materials, three batches {think}

@job
Each material its own pipeline: `Shaders/glaze.frag` and `Shaders/gilt.frag`, three toy pipelines made from the same
vertex shader, and three batches a frame: each material's pipeline bound once and one `vkCmdDrawIndexedIndirect` of its
four commands. `CheckDraws` asks about each of the three draws.

@idea
1. **A material is a pipeline.** The three fragment shaders shade differently (clay matte, glaze in three bands, gilt
   with a shine), so they are three pipelines, and binding one is the change a renderer keeps few, by the usual rule (not
   measured in this course).
2. **Material first, so each batch is one call.** Command c is material c / 4: the commands of material m are 4m to
   4m + 3, next to each other, from byte m × 4 × 20. One call with a draw count of 4 from there draws the whole
   material, however many toys each command holds, 0 included.
3. **Three binds, three calls, every frame.** The CPU records the same twelve commands whatever the camera sees, for each
   material its pipeline's bind, the set, the camera and the multi-draw: three binds and three draws among them. What
   changes is in the buffers the GPU wrote.

@plan
1. `glaze.frag` and `gilt.frag`: the README's.
2. `MakePipelines`: the three shaders' names, `"Shaders/clay.frag"`, `"Shaders/glaze.frag"` and `"Shaders/gilt.frag"`, in
   an array of three; one pipeline each, as Step 13's, into the three.
3. `CheckDraws`: `ValidateIndirectDraw()` for each material m, offset m times 4 times 20, 4 commands.
4. `ExecuteIteration`: in place of Step 13's one draw, for each material: its pipeline bound, the set and the camera,
   `vkCmdDrawIndexedIndirect()` from offset m times 4 times 20, a draw count of 4, a stride of 20.

@rules
command m × 4 + s for material m and shape s, and material m's batch from offset m × 80, a draw count of 4 | one material per pipeline: each batch's four commands must be that material's. Measured, a draw count of 1: only the balls are drawn, 4 of 7 (run b04); the stride 16: stage 4, `VUID-vkCmdDrawIndexedIndirect-drawCount-00528` (run b08).
each material its own pipeline, bound once a frame | three binds for three materials; the glaze and gilt checks read their materials' colours.

@checks

@hint
A `constexpr std::array<const char*, 3>` of the three names, indexed by m, in the same loop as the pipelines. The trap:
the offset is in bytes, m × 4 × 20, not in commands.

@pseudo
MakePipelines: shaders = clay.frag, glaze.frag, gilt.frag
    for m from 0 while m < 3: materials[m] = as Step 13's, shaders[m]

ExecuteIteration, after the floor and the pool's buffers:
    for m from 0 while m < 3:
        materials[m].Bind; set; push viewProjection
        vkCmdDrawIndexedIndirect(cb, commands, m * 4 * 20, 4, 20)

@mine

@seen

# Run it

## Step 15 · Run it {quick}

```
REM Linux: ./RunApps.sh 111
RunApps.bat 111
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (llvmpipe, Vulkan
1.4.318) and the reference framework: both apps passed all five stages, App A with 3 of 3 shader checks and 6 of 6 picture checks, App B with 1 of 1 and 7 of 7 (19 November). No window was opened (this
machine has no display), neither app was run on another GPU, and neither was built with MSVC or run on Windows here.

@box At work
A GPU-driven renderer sorts its visible list each frame, by keys that pack what costs most to change into the highest
bits: the pass, the pipeline, the material, then the mesh; see-through draws get a key of their own, with the depth
inverted so that the farthest comes first. Long lists are commonly sorted with a radix sort over the keys' bits, each
pass a prefix sum (general practice, not measured in this course), App A's sort grown past one group. App B's rank does the same job, sorting the visible list every frame, at the size
where every object against every other is simplest; and the stable order is what keeps a frame like the last.
@end

# Where this shows up next

- [Lesson 112](lesson:112) is verifying GPU-driven results.
