lesson: 116
title: Build, update, compaction
emoji: 🔄
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 115, about ten minutes. A colleague's mask test never skips the glass. Before you open a hint,
say which bits 0x01 and 0x02 have in common.

@fixit 115a

# Before you start

@outcome
Two apps of yours on your framework, whose acceleration structures change after they are built, and `RunApps` checks
both. App A is a meadow of 1,024 blades of grass in a gust, and a leaf blown across it. Every frame the blades' bottom
level is **refitted** to their new shape, and the top level **updated** over it, with the leaf's new place. App B is a
lumpy moon in a belt of 150 rocks. Three rock meshes are built to allow **compaction**. A query asks how small each
could be. Each is copied into a structure of exactly that size, the originals freed, and the sizes before and after
drawn as bars. Measured first, on the course's GPU: one step of animation with each update left out, both levels
built anew, a refit the structure was not built for, and a compaction.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then twelve steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three ways to keep a structure current {background}

**What it is for.** A game's characters bend, cloth flaps, cars drive off. Lesson 115's structures were built once, from
what their input buffers held at that moment; writing the buffers afterwards changes nothing in a structure. So when
the scene changes, the structures must catch up, every frame, and as cheaply as possible.

**Where it sits.** There are three ways, each a command recorded like Lesson 115's build:

- **Build it again**, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR`: always right, at the full cost.
- **Update it**, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`: the same triangles or [[instances]], in the
  same order, with new positions. An update reads a source structure and writes a destination. Here both are the same
  structure, an update in place; two structures are allowed too, if their memory does not overlap
  (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03668`). It is allowed only for a structure built with
  `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR`. It needs scratch, the working memory a build writes while it
  runs, in a buffer of its own ([Lesson 115](lesson:115#step-11), Step 11). Its size is what
  `vkGetAccelerationStructureBuildSizesKHR` reports in `updateScratchSize`, beside `buildScratchSize` for a build.
- **Compact it**, once it is built with `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR`: ask how many bytes
  it needs now, and copy it into a structure of that size.

Steps 2 to 4 measure them in turn. One new word: an update of a bottom level is called a **refit**, the same triangles
with their corners [[moved]]. How a device refits, the specification does not say.

@figure chain

## Step 2 · Measured: one step of animation {background}

One square, two [[instances]] of it, custom indices 0 and 1, both levels built to allow updates. One step: vertex 3
dragged out, the second [[instance]] [[moved]] right. Then the levels kept current one way or another, and one ray per
pixel coloured by [[instance]], darker on the square's second triangle. The program is `renders/measure116.cpp`, in
plain Vulkan, run by `renders/make.py` with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU, Vulkan
1.4.318). Its messenger listens for the layer's errors only and lets every call go on; "the layer" lines say what it
heard:

@terminal renders/make.out 1-36

@image 116-right.png,116-norefit.png,116-noupdate.png Left: refitted and updated. Middle: updated, not refitted. Right: refitted, not updated. Four times as large.

@figure cases

Refitted and updated, both squares are stretched and the second is in its new place. Built anew: the same counts, and
the same colour at all five pixels. It takes as much scratch, since on this GPU `updateScratchSize` equals the
build's ({os|41,256|332} bytes for the bottom level, {os|41,304|388} for the top). Not refitted, both squares keep their old shape, the
second in its new place. Not updated, the second square stays where it was, and neither is stretched, though the bottom
level was refitted. The top level was built over the old bottom level, and nothing told it of the change. The order
matters too:

@terminal renders/make.out 51-58

Updated first and refitted after, the top level was again built over the old bottom level, and the stretched parts
were missed. The layer reported no error for any of these: each structure was valid, of an old scene. After a mesh
changes, refit its bottom level, then update every top level above it.

## Step 3 · Measured: a refit the structure was not built for {background}

@terminal renders/make.out 37-45

The picture is right, and the layer reported nothing. The specification forbids the call: "For each element of pInfos,
if its mode member is VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR, its srcAccelerationStructure member must have
previously been constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR set in
VkAccelerationStructureBuildGeometryInfoKHR::flags in the build"
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`). A right picture here is this GPU's, and a quiet layer is
this layer's: what another GPU makes of the call is not defined. The flag is a promise made at the first build, and
only reading the code checks it.

## Step 4 · Measured: compaction {background}

A grid of 40 by 40 quads built to allow compaction; its compacted size written into a query of type
`VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR` by `vkCmdWriteAccelerationStructuresPropertiesKHR`; a
structure of that size; a copy with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`:

@terminal renders/make.out 46-50

@figure compaction

On the course's GPU the compacted size is the built size, 332,792 bytes: nothing to reclaim. That is this driver's;
the query is how an app finds out on each GPU, and the copy traces the same 1,024 pixels as the original.

## Step 5 · Two apps: a meadow, and an asteroid belt {background}

Steps 1 to 4 measured the updates and the compaction in plain Vulkan. Now two apps of yours do each, in a scene. As in
Lesson 115, both build every structure by hand, with the extension's own calls: Lesson 118 writes the framework's
builder, and its memory for structures.

@figure apps

**App A, a meadow.** 1,024 blades of grass, nine points and seven triangles each, all in one bottom level of 7,168
triangles, built once from the first frame's shape with `ALLOW_UPDATE`. A gust runs across the meadow. Every frame the
CPU works out the blades' points for the frame's own time ([Lesson 37](lesson:37)) and copies them into the vertex
buffer. The frame's command buffer **refits** the bottom level to them. A leaf, a second bottom level of two
triangles built once, is carried across by the wind: its record in the instance buffer is written again every frame.
The top level, two records, is **updated** after the refit. The trace's two descriptors are **pushed** into each frame's
command buffer, with no pool and no set ([Lesson 32](lesson:32)). `RunApps` captures frame 30 of 31, 1.25 seconds in.

**App B, an asteroid belt.** Three rocks, spheres made lumpy at three levels of detail: 80, 360 and 1,520 triangles.
Each is built with `ALLOW_COMPACTION`. A query asks each rock's compacted size, read as 64-bit values with their
availability ([Lesson 81](lesson:81)). Each rock is copied into a structure of that size, and the originals are
destroyed. The top level, 151 records, names only the copies: a moon of rock 2's mesh, then 150 rocks in a tilted
belt. The shader lights each rock by the normal of the triangle the ray struck, whose corners it reads from the rock's
own buffers by address ([Lesson 75](lesson:75)). Over the bottom left, four pairs of bars: each rock's size as built,
grey, and compacted, orange, as a share of it; and the three together.

@image 116-reference-a.png,116-reference-b.png The two finished apps, as `RunApps` captures them, 512 by 512 each: App A's frame 30, and App B.

On the course's GPU every orange bar is as tall as its grey one, as Step 4 found for the grid.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. Each run's messenger is FRG's own, which logs what the layer reports and lets the call
go on (the tests' messenger of [Lesson 32](lesson:32#step-5) would stop it). So a mistake shows in one of three ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for.
- **Stage 4** stops: the layer reported something and the run fails at its end on the count of errors; or `Setup`
  refused; or the app crashed. A crash here is an access violation, which Windows reports as `exit code -1073741819`
  (0xC0000005): the driver was handed an address it could not read, and the app died there.
- **Stage 5** fails some of the checks of the picture (4 for App A, 5 for App B), and names them.

One run, a01, the meadow never refitted:

@terminal renders/appvariants.out 26-45

Eleven mistakes pass every check: a05, a08, a10, a11 and a16 (a race) in App A, b01, b03, b06, b07, b08 and b13 in App
B. Each run is answered in the step that writes its code; the table finds the step.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (116), or an older one the apps use (37, 32, 81, 75), with
Lesson 118's topic, a structure's memory, done here by hand.

| Run | Lesson | The change | Where `RunApps` stops | Worked in |
|---|---|---|---|---|
| a01 | 116 | the bottom level never refitted | stage 5, 2 of 4 | Step 13 |
| a02 | 116 | the top level never updated | stage 5, 2 of 4 | Step 13 |
| a03 | 116 | the frame's points made but never copied into the vertex buffer | stage 5, 2 of 4 | Step 13 |
| a04 | 116 | the leaf's record made but never copied into the instance buffer | stage 5, 2 of 4 | Step 13 |
| a05 | 116 | the top level updated first, then the bottom level refitted | passes, 4 of 4 | Step 13 |
| a06 | 116 | the meadow's bottom level built without `ALLOW_UPDATE` | stage 4 | Step 10 |
| a07 | 116 | the top level built without `ALLOW_UPDATE` | stage 4 | Step 11 |
| a08 | 116 | the updates made with `ALLOW_UPDATE` alone, not the build's flags | passes, 4 of 4 | Step 10 |
| a09 | 116 | the updates' source structure not set | stage 4 | Step 13 |
| a10 | 116 | both levels built anew every frame, mode `BUILD` | passes, 4 of 4 | Step 13 |
| a11 | 116 | no barrier between the refit and the top level's update | passes, 4 of 4 | Step 13 |
| a12 | 116 | no barrier between the top level's update and the trace | stage 4 | Step 13 |
| a13 | 116 | the ray query started and never walked | stage 3, 0 of 1 | Step 9 |
| a14 | 37 | every frame at time 0 | stage 5, 0 of 4 | Step 13 |
| a15 | 37 | the frame's index taken as seconds | stage 5, 1 of 4 | Step 13 |
| a16 | 37 | the frame's points written after the frame's submit | passes, 4 of 4 | Step 13 |
| a17 | 37 | the target left in `TRANSFER_DST_OPTIMAL` | stage 4 | Step 8 |
| a18 | 32 | the set layout made without the push flag | stage 4 | Step 12 |
| a19 | 32 | the same, without the app's `ValidatePushDescriptorLayout` | stage 4 | Step 12 |
| a20 | 32 | the descriptors pushed as set 1; the layout has only set 0 | stage 4 | Step 12 |
| a21 | 32 | the device made without `VK_KHR_push_descriptor` | stage 4 | Step 8 |
| a22 | 32 | the descriptors pushed in the first frame only | stage 4 | Step 12 |
| a23 | 32 | only the picture pushed, not the top level | stage 4 | Step 12 |
| b01 | 116 | the rocks built without `ALLOW_COMPACTION` | passes, 5 of 5 | Step 16 |
| b02 | 116 | the compacting copies never recorded | {os|stage 4|stage 5, 2 of 5} | Step 19 |
| b03 | 116 | the copies made in mode `CLONE`, not `COMPACT` | passes, 5 of 5 | Step 19 |
| b04 | 116 | the top level built over the originals, destroyed by then | stage 4 | Step 19 |
| b05 | 116 | the originals destroyed before the copies are recorded | stage 4 | Step 19 |
| b06 | 116 | no barrier after the compacting copies | passes, 5 of 5 | Step 19 |
| b07 | 118 | each compacted structure on a buffer of the size as built | passes, 5 of 5 | Step 16 |
| b08 | 118 | the originals kept after compaction | passes, 5 of 5 | Step 19 |
| b09 | 81 | the query pool never reset | stage 4 | Step 18 |
| b10 | 81 | the results read with a stride of 8 bytes | stage 4 | Step 18 |
| b11 | 81 | the results read without `VK_QUERY_RESULT_64_BIT` | stage 4 | Step 18 |
| b12 | 81 | the results read without `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT` | stage 4 | Step 18 |
| b13 | 81 | the serialization-size type in place of the compacted size | passes, 5 of 5 | Step 18 |
| b14 | 81 | only the first rock's size written: a count of 1 | stage 4 | Step 18 |
| b15 | 75 | the points' block declared `std430` | stage 5, 2 of 5 | Step 15 |
| b16 | 75 | rock 0's points' address pushed for all three rocks | stage 5, 3 of 5 | Steps 15, 17 |
| b17 | 75 | the rocks' buffers made without the address usage | stage 4 | Step 16 |
| b18 | 75 | the device made without `scalarBlockLayout` | stage 4 | Step 14 |
| b19 | 75 | the triangle's first index at its primitive index, not three times it | stage 5, 2 of 5 | Step 15 |
| b20 | 116 | the normal from the rock's centre to the hit | stage 3, 0 of 1 | Step 15 |
| b21 | 116 | the shares never put in the push constants | stage 5, 4 of 5 | Step 15 |
| b22 | 116 | every rock's share divided by rock 0's built size | stage 5, 4 of 5 | Step 18 |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. A mistake about the push descriptors changes no checked pixel: it stops `RunApps` at stage 4 (a19, a22 and a23
still captured a frame).
@end

Four captures. In App A, with no refit the blades stand in the first frame's shape, while the leaf has [[moved]]
(a01). With the top level never updated, the blades are bent, but the leaf has not left the left edge (a02):

@image 116-a01-no-refit.png,116-a02-no-top-level-update.png Left: App A with no refit (run a01). Right: with no update of the top level (run a02).

In App B, with every share over rock 0's built size, rocks 1 and 2 seem to have grown 4.5 and 19 times. Their
orange bars stand as tall as the shader draws (b22). With the points read as `std430`'s 16-byte `vec3`s where the CPU
wrote 12 bytes a point, the corners are other points, and every face's shade is wrong (b15):

@image 116-b22-shares-over-rock-0.png,116-b15-points-std430.png Left: App B with every share over rock 0's built size (run b22). Right: with the points read as std430 (run b15).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/116a/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`, `Shaders/meadow.comp` | 8 to 13 |
| `Apps/116b/Source/` (new) | `main.cpp`, `Asteroids.hpp`, `Asteroids.cpp`, `Shaders/asteroids.comp` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. App A's README also gives the meadow, three short functions to copy (the blades' places,
their shape at a time, their indices); App B's gives the rocks' lumps. The checks read both pictures to the pixel, and
this lesson is about what is done with a mesh after it is built, not about making one. Both READMEs give their
shader's first lines, the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses; `ExecuteIteration` records and
submits one frame. `Cleanup` gives back what the app made itself, and `main.cpp` is the one line that runs it. App A
also uses [Lesson 37](lesson:37)'s frame loop and [Lesson 32](lesson:32)'s push descriptors; App B
[Lesson 81](lesson:81)'s queries and [Lesson 75](lesson:75)'s buffer device addresses, each where a step needs it.

`RunApps.bat 116` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 116a` runs only App A. Run `RunApps.bat 116a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device for traces and pushed descriptors {quick sim=8}

App A's first form runs. It refuses a wind it cannot draw, makes a device, and each frame clears the target to the
sky's colour at the horizon:

```
VkClearColorValue sky{{0.80f, 0.88f, 0.95f, 1.f}};   // the horizon's colour: bytes 204, 224, 242 in the capture
float wind = 1.5f;                                    // --wind 1.5 on the command line
bool drawable = wind >= 0.f && wind <= 1.f;           // false: InvalidArgument, before any device (run option-wind)
```

**The contract.** `Setup` first refuses a `--wind` outside 0 to 1 with `InvalidArgument`, naming the option and the
value; then runs one step, `"device"`. Each frame clears the whole target to the sky, leaves it in `FinalLayout()`, and
submits once.

The wind is how far a blade's tip leans, as a share of its height: past 1 a blade lies flatter than the README's shape
is meant for, and below 0 it leans upwind. The device is Lesson 115's ([Lesson 115](lesson:115#step-8), Step 8): the
extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` (the first needs it) and
`VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`. One more
extension is new here: `VK_KHR_push_descriptor`, whose command records descriptors straight into a command buffer
([Lesson 32](lesson:32#step-5), Step 5). Vulkan 1.4 made it core, but the framework looks the command up by the
extension's name, so the extension is asked for.

@details Deeper: the frame, from UNDEFINED
The target is in `UNDEFINED` at the start of every frame. `TransitionImage` takes it to `TRANSFER_DST_OPTIMAL`,
`vkCmdClearColorImage` fills its one level and one layer, and it goes on to `FinalLayout()`, the layout the framework
captures it from ([Lesson 37](lesson:37#step-19), Step 19). One command buffer, begun, recorded, ended and given to the
frame's `Submit` once.
@end

**Also required.** The class `Apps::Meadow`, final, in `Source/Meadow.hpp` and `Source/Meadow.cpp`, `main.cpp` only
running it (the README's names); `AddOption` in the constructor declares `--wind` into `wind_`, 0.6 when not given
([Lesson 37](lesson:37#step-17), Step 17). A run with `--wind 1.5` stopped with "InvalidArgument: --wind must be from 0
to 1; it is 1.500000", exit code 1 (run option-wind). No check of `RunApps` runs another wind, so the range is checked
only by trying it. Without `VK_KHR_push_descriptor`, Step 12's push fails and stage 4 stops (run a21); without the
transition to `FinalLayout()`, stage 4 stops on the captured frame's layout (run a17).

**Write** `main.cpp`, `Meadow.hpp` and `Meadow.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be [[moved]]. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The shader: one ray for each pixel, a blade or a leaf {think sim=9}

`Shaders/meadow.comp`, new: the whole trace, before there is anything to trace. One invocation for each pixel sends one
ray through the top level and writes one of four colours. The ray is Lesson 115's ([Lesson 115](lesson:115#step-9),
Step 9):

- the pixel's centre in clip space;
- the points at depth 0 and 1 under it, through `clipToWorld`, the inverse of projection times [[view]], each divided
  by its w;
- a ray from the first towards the second, its reach the distance between them.

`rayQueryInitializeEXT` starts the query, and `rayQueryProceedEXT`, called until it returns false, walks it. One
blade's colour, worked on the CPU:

```
glm::vec3 root{0.06f, 0.22f, 0.04f}, tip{0.62f, 0.80f, 0.25f};  // a blade's colour at its foot and at its tip
float up = std::clamp(0.325f / 0.65f, 0.f, 1.f);                // 0.5: struck at height 0.325, half of 0.65
uint32_t blade = 30u / 7u;                                       // 4: primitive 30 is one of blade 4's triangles
float shade = 0.8f + 0.2f * glm::fract(blade * 0.618034f);       // 0.894: blade 4's own shade
glm::vec3 colour = glm::mix(root, tip, up) * shade;              // bytes 78, 116, 33
```

**The contract.** One invocation for each pixel; one past the picture's edge writes nothing. The ray walked to its end,
then the colour by what it found, as the table gives it, with alpha 1.

| What the ray found | Its colour (the README's) | A check that reads it |
|---|---|---|
| a triangle of custom index 1, the leaf | (0.90, 0.38, 0.08) on primitive 0, three quarters of it on primitive 1 | (208, 182): rgb(230, 97, 20) |
| any other triangle, a blade | the trace's: `mix(root, tip, height / 0.65)` times the blade's shade | (183, 301): rgb(55, 95, 25) |
| nothing; the ray goes down and meets y = 0 within its reach | (0.33, 0.27, 0.16) times `0.7 + 0.3 clamp(length(ground.xz) / 8, 0, 1)` | (477, 295) and (11, 176) |
| nothing else | the sky, `mix((0.80, 0.88, 0.95), (0.35, 0.55, 0.85), clamp(3 direction.y, 0, 1))` | none |

The blade's height is the hit point's y, where the hit point is the origin plus t times the direction. Seven triangles
make a blade, so the primitive index over 7 is the blade's number. The ground is not in any structure: it is the plane
y = 0, met at the distance `-origin.y / direction.y`, which is positive when the ray goes down from above it.

@byhand
Q: The ray through the picture's centre starts at (0, 1.257, 4.230) and goes in the direction (0, -0.2425, -0.9701), with a reach of 29. Where does it meet y = 0, and how far is that from the middle?
A: At t = 1.257 / 0.2425 = 5.185, inside the reach: the point (0, 0, -0.8), 0.8 from the middle. Where no blade stands, its colour is 0.7 + 0.3 × 0.1 = 0.73 of the ground's: rgb(61, 50, 30).
Q: The ground far out, 8 or more from the middle?
A: The whole of (0.33, 0.27, 0.16): rgb(84, 69, 41), the check at (11, 176). Right under the middle it is 0.7 of that: rgb(59, 48, 29).
Q: The leaf's second triangle?
A: Three quarters of (0.90, 0.38, 0.08): rgb(172, 73, 15). Its first is rgb(230, 97, 20), the check at (208, 182).
Q: The query started and never walked?
A: No hit is ever committed, so every pixel is ground or sky. Stage 3 stops first: "The shader walks each ray through the top level" looks for `OpRayQueryProceedKHR`, 0 of 1 (run a13).

**Also required.** The README's first lines, exactly: set 0, binding 0 the picture and binding 1 the scene, and 64 bytes
of push constants, which Step 12 matches. The cull mask 0xFF and the flag `gl_RayFlagsOpaqueEXT`. At 512 by 512 no
invocation is past the edge, so the return is checked only by reading.

**Write** `meadow.comp`.

@nudge
After the walk, the query holds one committed hit or none. Which call says whether it is a triangle, and which says
whose record it came from?

@nudge
The ground is met where the ray's y is 0. What must hold of the direction's y, and of that distance, for the ray to
reach it?

@mine

@seen Every stage runs now. Stage 3 finds the walk in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky, and all four checks of the picture fail.

## Step 10 · The meadow, built to be refitted {think sim=10}

Two more steps of `Setup`: `"meadow"`, the blades' mesh in buffers the CPU can write again, and `"meadow's bottom
level"`, its structure, built with the flag that allows updates. Both use the README's three functions:

```
std::vector<Meadow::Blade> blades = PlantBlades();           // 1024 blades: 32 rows of 32
std::vector<glm::vec3> shape;
ShapeBlades(blades, 0.6f, 0.f, shape);                        // 9216 points, nine a blade: the first frame's shape
std::vector<uint32_t> indices = BladeIndices(blades.size());  // 21504 indices: 7168 triangles, seven a blade
VkBuildAccelerationStructureFlagsKHR flags = VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
bool second = (flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0;  // true: an update scratch too
flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;                  // the leaf's flags, in Step 11
second = (flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0;       // false: no update scratch
```

**The contract.** `"meadow"` keeps the blades' points and indices in host-visible buffers, and their geometry;
`"meadow's bottom level"` builds it with `ALLOW_UPDATE`, and keeps its flags and an update scratch buffer.

@details Deeper: the meadow, part by part
- **The points stay where the CPU can write them.** Every frame Step 13 writes new points into the same buffer.
  `Resources::HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes it in `HostVisible` memory, which is
  host-visible and coherent ([Lesson 11](lesson:11#step-5), Step 5), so a write needs no flush. The usages are Lesson
  115's: build input, read only, and shader device address.
- **The indices and the geometry never change.** A refit keeps the triangles and [[moves]] their corners: same count,
  same order, same index buffer. `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) gives the geometry,
  and every refit describes the same geometry over the same buffers, so it is a member.
- **A build that plans for its updates.** `BuildStructure` is Lesson 115's ([Lesson 115](lesson:115#step-11), Step 11)
  with the flags passed in. `vkGetAccelerationStructureBuildSizesKHR` reports `buildScratchSize` for a build and
  `updateScratchSize` for an update; nothing promises they are equal. When the flags allow updates, a second scratch
  buffer of the update's size is made now and kept with the structure: every frame's refit uses it, and a frame should
  not allocate. Its address is rounded up with `AlignUp` as the build's is.
- **`PREFER_FAST_BUILD`.** A hint that the device may build a worse tree faster, since this one is refitted every frame.
  Lesson 115's structures had `PREFER_FAST_TRACE`: built once, traced often. Nothing here measures the difference.
@end

@byhand
Q: One blade at x = 0, 0.5 tall, facing along x, at time 0 with the wind 0.6. Where is its tip?
A: At (0.165, 0.5): the bend is 0.6 × (0.55 + 0.45 × sin 0) = 0.33, and the tip leans 0.33 × 0.5 = 0.165 to the side. Its two root points are 0.022 either side of x = 0.
Q: The meadow built without `ALLOW_UPDATE`?
A: `BuildStructure` then makes no update scratch, and the refit is recorded with a scratch address of 0. The layer reports "pInfos[0].scratchData.deviceAddress is zero" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`), FRG's messenger lets the call go on, and the app dies of an access violation, `exit code -1073741819`: stage 4 stops (run a06). The rule the flag itself is for, pInfos-03667, the layer did not report, as in Step 3.
Q: The flags kept with the structure, and every update made with `ALLOW_UPDATE` alone?
A: All five stages pass (run a08). The specification says an update's flags "must have the same value which was specified when srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03759`); the layer 1.4.357 did not report it, and this GPU drew the same picture. Checked only by reading.
Q: The update scratch made as a local buffer inside `BuildStructure`?
A: It is freed when `BuildStructure` returns, and every frame's refit would write into freed memory. No run here made that mistake: checked only by reading.

**Also required.** The flags `ALLOW_UPDATE` and `PREFER_FAST_BUILD`; a mesh `ValidateTriangles` refuses is
`InvalidArgument`. The update scratch is made from the storage-buffer usage and the address usage, of
`updateScratchSize` plus the alignment, as the build's is. Logged after each build:
"a bottom level of N triangles: B bytes; scratch S bytes for a build, U for an update". `Cleanup` destroys the
structure, asking for the device only where a structure exists (it also runs after a `Setup` that failed before any
device).

**Write** the steps `"meadow"` and `"meadow's bottom level"` (`MakeMeadow`, `BuildStructure`, `BuildGrass`), and
`Cleanup`.

@details Need a reminder? A lambda inside a function
`auto make = [&](VkDeviceSize bytes) { ... };` defines a small function in the middle of another, which can use the
outer function's variables (`[&]`). Called twice with different arguments, it keeps two jobs written once.
@end

@nudge
The update's scratch is used every frame, long after `BuildStructure` returns. Where must its buffer live?

@nudge
Which of the build's own values must every later update name again?

@mine

@seen The same picture. The app's log, `Apps/116a/Output/RunApps/Meadow.log`, has its first line about a structure, which on the course's GPU reads (the time and the source line left out, here and at the later steps):

@terminal renders/appvariants.out 10-10

## Step 11 · The leaf, and a top level built to be updated {think sim=11}

Three more steps of `Setup`: `"leaf"` and `"leaf's bottom level"`, built once, and `"top level"`, two records built with
the flag that allows updates. Where the leaf is at a time is a function, `LeafInstance`, because Step 13 asks for it
every frame:

```
RayTracing::AsInstanceDesc desc = LeafInstance(0.f);   // transform[12], [13], [14]: -2.2, 1.05, 0.3: the left edge
desc = LeafInstance(30.f / 24.f);                     // -0.45, 0.981, 0.095: frame 30, 1.75 to the right
size_t bytes = 2 * sizeof(VkAccelerationStructureInstanceKHR) + 15;  // 143: two records of 64 bytes, and 15
VkDeviceSize at = RayTracing::AlignUp(0x10008u, 16u);  // 0x10010: the records go 8 bytes into a buffer at 0x10008
```

The transform is column-major, so floats 12 to 14 are its last column: the place it moves to.

**The contract.** The leaf is built once with `PREFER_FAST_TRACE`; the top level from the meadow's record (custom index
0) and `LeafInstance(0)` (custom index 1), to allow updates, keeping the records and their offset.

@details Deeper: the leaf and the top level, part by part
- **Where the leaf is.** The README's path: at (-2.2 + 1.4 t, 1.05 + 0.12 sin 3t, 0.3 cos t), turned by 2t about y,
  and before that 0.6 radians about x so that its face catches the eye. With glm, read from the right as matrices
  apply, it is `translate(at) * rotate(2t, y) * rotate(0.6, x)`, copied column by column with `glm::value_ptr`
  ([Lesson 115](lesson:115#step-12), Step 12).
- **Two records, kept twice.** In a `std::vector`, so that a frame can replace record 1 and copy the whole vector; and
  in a host-visible buffer, where the build reads them, so that the CPU can write them again.
- **The records at a multiple of 16.** A build reads the records at an address that must be a multiple of 16
  (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`), and nothing promises a buffer's own address is one. As in
  Lesson 115, Step 12, the buffer is made 15 bytes larger and the records written at its first multiple of 16. The
  offset from the buffer's start is kept: every frame writes the records there again.
- **An updatable top level.** The leaf [[moves]] every frame, and the meadow's bounds change with every refit: the top
  level is updated every frame, so it is built with `ALLOW_UPDATE`, and `BuildStructure` makes its update scratch too.
@end

@byhand
Q: The records' buffer starts at an address that is already a multiple of 16. Where do the records go?
A: At offset 0: `AlignUp` leaves a multiple as it is. Every buffer here was so, so a wrong offset changes nothing on the course's GPU: checked only by reading. Lesson 115, Step 12 measured the records 4 bytes past the rounded address: the layer reports pInfos-03715.
Q: The worst start, 1 past a multiple of 16?
A: 15 bytes skipped, and the 128 bytes of records end exactly at byte 143: the 15 spare bytes are just enough.
Q: The top level built without `ALLOW_UPDATE`?
A: As the meadow in Step 10: no update scratch, the layer's pInfos-12260 at the top level's update, the call let through, and the access violation (run a07).

**Also required.** The leaf's mesh from the README: points (-0.25, 0, 0), (0, -0.13, 0), (0.25, 0, 0), (0, 0.13, 0),
indices 0, 1, 2 and 0, 2, 3, in buffers with Step 10's usages. The meadow's record at the identity; the top level's
flags `ALLOW_UPDATE` and `PREFER_FAST_BUILD`. A record `MakeInstance` refuses is `InvalidArgument`. `Cleanup` destroys
all three structures. Logged as in Step 10, "a top level of N instances: ..." for the top level.

**Write** the steps `"leaf"`, `"leaf's bottom level"` and `"top level"` (`MakeLeaf`, `BuildLeaf`, `LeafInstance`,
`BuildField`).

@details Need a reminder? glm::rotate and glm::translate
`glm::rotate(glm::mat4(1.f), angle, axis)` is a turn by `angle` radians about `axis`; `glm::translate(glm::mat4(1.f),
at)` moves by `at`. In `A * B * p`, B acts on the point first: the rightmost matrix is applied first.
@end

@nudge
Every frame replaces one record and writes all of them again. Which of the records, and which offset, must outlive
`Setup`?

@nudge
The meadow's record is built over the meadow's bottom level. Whose address goes into it?

@mine

@seen The same picture: the scene is built, and nothing looks at it yet. Two more lines of the app's:

@terminal renders/appvariants.out 11-12

## Step 12 · The picture: a push set layout, and the trace {think sim=12}

Three more steps of `Setup`, `"picture"`, `"set layout"` and `"pipeline"`, and the trace in every frame in place of the
clear. The picture is Lesson 115's ([Lesson 115](lesson:115#step-13), Step 13): an `R8G8B8A8_UNORM` image of the
target's size that the shader writes, then blitted onto the target. What is new is where its descriptors live. A
**push set layout**, made with `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`, has no sets: each command
buffer records the descriptors its dispatches need ([Lesson 32](lesson:32#step-5), Step 5). The engine's
`ValidatePushDescriptorLayout` ([Lesson 32](lesson:32#step-13), Step 13) checks the builder's description first:

```
Descriptors::DescriptorSetLayoutBuilder layout;
layout.AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
    .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT);
std::vector<std::string> problems = Descriptors::ValidatePushDescriptorLayout(layout.Desc(), 32u);  // 1: no push flag
VkDescriptorSetLayoutCreateFlags push = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
problems = Descriptors::ValidatePushDescriptorLayout(layout.AddFlags(push).Desc(), 32u);  // none: 2 descriptors, 32 at most
```

The first problem's words: "the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with
AddFlags". 32 is `MaxPushDescriptors` on the course's GPU ([Lesson 32](lesson:32#step-6), Step 6).

**The contract.** `"set layout"` makes a push set layout of the two bindings, `NotSupported` if
`ValidatePushDescriptorLayout` finds a problem. Each frame pushes both, returns a failed push's error, and traces.

Every frame pushes them again: each frame's command buffer is begun anew ([Lesson 37](lesson:37#step-19), Step 19), and
nothing pushed into an earlier recording is kept (run a22, in the By hand below).

@details Deeper: the frame's order
The frame's order:

- the picture from `UNDEFINED` to `GENERAL`;
- the pipeline bound;
- the push;
- the camera as 64 bytes of push constants, one 4 by 4 matrix, `clipToWorld`. It is the inverse of
  `Common::Perspective` of 50 degrees (in radians, with `glm::radians`), aspect width over height, near 1 and far 30,
  times `Common::LookAt` from (0, 1.5, 5.2) to (0, 0.2, 0);
- the dispatch for groups of 8 by 8;
- the picture to `TRANSFER_SRC_OPTIMAL`;
- then the blit and the target's transitions.
@end

@byhand
Q: A GPU whose `MaxPushDescriptors` is 1?
A: `ValidatePushDescriptorLayout` gives one problem (two descriptors are too many), and `Setup` stops at "set layout" with `NotSupported`. Vulkan promises at least 32, so no GPU here can show it: worked from the engine's check only.
Q: The set layout made without the push flag?
A: `Setup` fails at "set layout": "NotSupported: the push set layout: the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags" (run a18). Without the app's check too, the layer reports the push (`VUID-vkCmdPushDescriptorSet-set-00365`) and the dispatch with nothing bound (`VUID-vkCmdDispatch-None-08600`), and stage 4 stops (run a19).
Q: The descriptors pushed as set 1?
A: The layer reports `VUID-vkCmdPushDescriptorSet-set-00364` ("set (1) is indexing outside the range for VkPipelineLayout ... (which had a setLayoutCount of only 1)") and the dispatch with nothing bound; the calls let through, the app dies of an access violation (run a20). Set 0 because the [[layout]] has only that set: the number is the caller's to keep.
Q: Pushed in the first frame only? Only the picture pushed?
A: From the second frame on the dispatch has nothing bound, `VUID-vkCmdDispatch-None-08600`: stage 4 (run a22). With the top level left out, binding 1 is used and never written, `VUID-vkCmdDispatch-None-08114`: stage 4 (run a23).

**Also required.** No pool and no set are made: the picture is pushed as binding 0 in `GENERAL`, the top level as
binding 1, both in set 0. The pipeline is Lesson 115's, with `"Shaders/meadow.comp"` and a push-constant range of
`sizeof(Camera)`, 64 bytes; no run here changed the range, so it is checked only by reading.

**Write** the steps `"picture"`, `"set layout"` and `"pipeline"`, and the trace in the frame.

@details Need a reminder? A builder kept in a variable
`builder.AddBinding(...).AddFlags(...)` chains because each call returns the builder itself. Kept in a variable, the
same builder can be checked with its `Desc()` first and built after: one description, read twice.
@end

@nudge
`PushDescriptors` returns a result. What happens to the dispatch after it if a frame ignores a failure?

@nudge
The layout has one set. What number does the push name?

@mine

@seen The meadow and the leaf, as the first frame has them, in every frame: the blades bent as at time 0, the leaf at the left edge. Every check reads frame 30, and none passes yet.

## Step 13 · Every frame: the wind, the refit, the update {think sim=13}

What makes the meadow move. Each frame, before anything is recorded, the blades are shaped for the frame's time and
copied into the vertex buffer, and the leaf's record is made again and copied into the instance buffer. Then, recorded
before Step 12's trace: the meadow's bottom level refitted, a barrier, the top level updated, a barrier. The time is
the frame's own:

```
uint32_t index = 30u;                                     // frame 30: the one RunApps captures
float seconds = static_cast<float>(index) / 24.f;         // 1.25
std::vector<Meadow::Blade> one{{{0.f, 0.f}, 0.5f, 0.f}};  // one blade at x = 0, 0.5 tall
std::vector<glm::vec3> shape;
ShapeBlades(one, 0.6f, 0.f, shape);                       // its tip, shape[8], 0.165 to the side: frame 0
ShapeBlades(one, 0.6f, seconds, shape);                   // 0.070 to the side: frame 30, the gust has passed
```

**The contract.** At `frame.Index()` / 24 seconds, before recording: the points and the leaf's record written. Then the
bottom level updated, a barrier, the top level updated, a barrier, and the trace.

@figure bounds

Bottom first, then top. On this GPU the top level acts as if it kept a box round each bottom level, from when it was
last built or updated. Step 2's runs that refitted the bottom level and then left the top level alone, or updated it
first, missed the stretched parts (`renders/make.out` 20-27 and 51-58). After a refit that box is stale, though no
record changed. The figure is those boxes.

@details Deeper: the time, the writes, the update and the barriers
- **The frame's own time.** Taken from the frame, not from a clock, every run draws the same frame 30, which a check
  needs; and not left at 0, each frame is a new moment ([Lesson 37](lesson:37#step-2), Step 2).
- **Written while nothing reads them.** The framework has one frame in flight: it waited for the last frame's fence
  before this frame began ([Lesson 37](lesson:37#step-19), Step 19). So the GPU reads neither buffer now, and both are
  written in place. With two frames in flight each would need its own copy.
- **An update is a build command.** `vkCmdBuildAccelerationStructuresKHR` with mode `UPDATE`: the structure as both
  source and destination, the flags it was built with, the same geometry and primitive count, and its update scratch.
  One function, `RecordUpdate`, records it for either level.
- **Two barriers.** From the build stage's acceleration-structure writes to the build stage's acceleration-structure
  reads, between the two updates; and from the same writes to the compute shader's acceleration-structure reads,
  before the trace.
@end

@figure frame

@byhand
Q: The time always 0? The frame's index taken as seconds?
A: Always 0: the first frame drawn 31 times, 0 of 4 (run a14). As seconds: frame 30 is at 30 s, 15 whole sways of 2 s. So the blades stand as at frame 0, while the leaf has flown far off the right, 1 of 4 (run a15).
Q: The points made and never copied? The leaf's record made and never copied?
A: The refit reads the first frame's points from the buffer: the blade and ground checks fail, 2 of 4 (run a03). The top level reads the old record: the leaf stays at the left edge, 2 of 4 (run a04).
Q: No refit? No update of the top level?
A: No refit: the blades stand in the first frame's shape, 2 of 4 (run a01). No update: the leaf stays where it started, 2 of 4 (run a02).
Q: The top level updated before the refit?
A: All five stages pass (run a05). The top level takes the meadow's bounds as the frame before left them, and no checked pixel changed; no run measured how far those bounds lag. Step 2 measured the same order over one large step, where it showed. Checked only by reading.
Q: The updates' source not set?
A: The layer reports "pInfos[0].mode is VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR, but srcAccelerationStructure is VK_NULL_HANDLE" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630`) ten times, then says it will report it no more (ten is its `duplicate_message_limit`): stage 4 (run a09).
Q: No barrier before the trace? None between the two updates?
A: Before the trace, synchronization validation reports "READ_AFTER_WRITE hazard detected" at the dispatch ten times, the layer's limit: stage 4 (run a12). Between the updates, all five stages pass and synchronization validation said nothing (run a11). The barrier is still what makes the refit's writes visible to the update: checked only by reading.
Q: Both levels built anew every frame, mode `BUILD`? The points written after the frame's submit?
A: Both pass all five stages. Built anew draws the same picture at a higher cost no check measures (run a10). Written after the submit is a race: the CPU writes the buffer while the GPU may be refitting from it; this run did not lose it (run a16). Checked only by reading.

**Also required.** `std::memcpy` of the points into the vertex buffer's `MappedData()`; `Write()` of the records at the
offset Step 11 kept; a record `MakeInstance` refuses returns `InvalidArgument`.

**Write** `RecordUpdate` and the new start of `ExecuteIteration`.

@details Need a reminder? std::memcpy and a mapped buffer
`std::memcpy(dst, src, bytes)` copies `bytes` bytes from `src` to `dst`. A host-visible buffer's `MappedData()` is a
`void*` to its memory ([Lesson 15](lesson:15#step-15), Step 15): bytes copied there are what the GPU reads.
@end

@nudge
After the refit the meadow's box in the top level is stale. Which command makes it current, and must it come before or
after the refit?

@nudge
Each update reads what the command before it wrote. What does each barrier wait for, and what does it let go?

@mine

@seen App A is done: all five stages, 4 of 4.

## Step 14 · App B: the app, a device for addresses, and empty space {quick sim=14}

App B's first form runs. It refuses a count of rocks it cannot draw, makes a device, and each frame clears the target
to the colour of empty space:

```
VkClearColorValue space{{0.01f, 0.012f, 0.03f, 1.f}};  // bytes 3, 3, 8: nearly black, a little blue
uint32_t count = 20u;                                  // --count 20 on the command line
bool drawable = count >= 30u && count <= 300u;         // false: Setup returns InvalidArgument (run option-count)
```

**The contract.** `Setup` first refuses a `--count` outside 30 to 300 with `InvalidArgument`, naming the option and the
value; then runs one step, `"device"`. Each frame clears the target to space, leaves it in `FinalLayout()`, and submits
once.

The device is App A's without the push-descriptor extension, and with one more feature, Vulkan 1.2's
`scalarBlockLayout`. Step 15's shader reads a rock's points as `vec3`s of 12 bytes, as the CPU wrote them, a block
declared `scalar` ([Lesson 75](lesson:75#step-3), Step 3). The second option, `--tilt`, is the degrees the belt leans
about x, 14 when not given; any number.

**Also required.** The class `Apps::Asteroids`, final, in `Source/Asteroids.hpp` and `Source/Asteroids.cpp`; `--count`
150 when not given. A run with `--count 20` stopped with "InvalidArgument: --count must be from 30 to 300; it is 20",
exit code 1 (run option-count); no check of `RunApps` runs another count. Without `scalarBlockLayout`, the layer
reports the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08737`), and stage 4 stops (run b18).

**Write** `main.cpp`, `Asteroids.hpp` and `Asteroids.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 15 writes.

## Step 15 · The shader: corners by address, and the bars {think sim=15}

`Shaders/asteroids.comp`, new: the trace, the light and the bars. The ray and the walk are Step 9's. What is new is the
normal: the very triangle the ray struck, its three corners read from the rock's own buffers. A `buffer_reference`
block is a type of pointer. A push constant of that type holds a buffer's device address. `points[rock].p[i]` reads
the buffer at that address plus i times the element's size ([Lesson 75](lesson:75#step-1), Step 1). The README declares
two, `Points` (`scalar`) and `Indices` (`std430`), and the push constants hold three addresses of each. Which rock, and
which corners:

```
uint32_t material = 3u;                          // the moon's custom index
uint32_t rock = std::min(material, 2u);          // 2: the moon is made of rock 2's mesh
uint32_t first = 3u * 5u;                        // 15: primitive 5's corners are indices 15, 16 and 17
glm::vec3 a{0.f, 0.f, 0.f}, b{1.f, 0.f, 0.f}, c{0.f, 1.f, 0.f};
glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));  // (0, 0, 1): square to the face
```

@figure corners

**The contract.** No hit: space, or the README's star. A hit: the material's colour, lit by the struck triangle's normal
in the world, facing the eye. Then the four shares' bars over all of it.

@details Deeper: the star, the light and the normal, by the README
No hit: space, or a star where the README's hash of the pixel, modulo 997, is below 3. A hit: the material's colour
times `0.06 + 0.94 max(dot(normal, light), 0)`.

The steps of the normal: the material m is the committed custom index, 0 to 3, and the rock the smaller of m and 2.
The struck triangle is the committed primitive index p. Its indices are numbers 3p, 3p + 1 and 3p + 2 of the index
buffer, and they name its three points. `cross(b - a, c - a)` is square to the face in the rock's own space. The first
three columns of the object-to-world matrix take it to the world (the transforms here turn and scale evenly, so that is
enough). Then it is turned round if its dot product with the ray's direction is above 0. Lit from one direction, each
face is one shade: the coarse rock shows its facets.
@end

@figure bars

The bars: base is the picture's height less 24; pair p is 40 pixels wide from x = 20 + 40p, "up" is base - y. The grey
bar is x 0 to 11 into the pair, up 0 to 99, always; the orange bar x 14 to 25, up while up < 100 × share. The share is
taken as 1.15 if it is larger, so a share above 1, a mistake, shows.

@byhand
Q: The check at (80, 380), "Rock 1's share is its own compacted size over its own built size". Which pair, which column, how far up, and when is it orange?
A: (80 - 20) / 40 = pair 1, 20 pixels in: the orange column. Up = 488 - 380 = 108. Orange only if 108 < 100 × share: a share of more than 1.08. Here the share is 1, and the pixel is the panel's rgb(13, 13, 20).
Q: The check at (160, 485)?
A: Pair 3, the three together, 3 up: orange for any share above 0.03. Orange there means the compacted sizes came back and reached the push constants; with the shares never pushed, that check fails, 4 of 5 (run b21).
Q: The points' block declared `std430`?
A: `std430` gives a `vec3` in an array 16 bytes, so point 1 is read from byte 16 where the CPU wrote it at byte 12 ([Lesson 75](lesson:75#step-3), Step 3). The corners are other points, and the moon and both rocks fail, 2 of 5 (run b15).
Q: The first index at the primitive index, not three times it? Rock 0's points for all three rocks?
A: Other triangles' corners: 2 of 5 (run b19). Rock 0's points: the moon and the rock of the second kind fail, 3 of 5 (run b16).
Q: The normal taken from the rock's centre to the hit?
A: The shader then never asks for the primitive index, and stage 3 stops: "The shader asks which triangle the ray struck" looks for `OpRayQueryGetIntersectionPrimitiveIndexKHR`, 0 of 1 (run b20).

**Also required.** The README's first lines exactly: the three extensions, the 8 by 8 group, the two bindings and the
two blocks. The push constants in order, which Step 17's struct matches: `clipToWorld` at byte 0, `kept` at 64,
`points` at 80, `indices` at 104, 128 bytes. The colours and the light from the README. The star hash is checked by
no pixel: checked only by reading.

**Write** `asteroids.comp`.

@details Need a reminder? The cross product
`cross(u, v)` is a vector square to both `u` and `v`, as long as the area of the parallelogram they span. Its direction
follows the order: `cross(v, u)` points the other way.
@end

@nudge
The moon's custom index is 3, and there are three rocks. Which number picks the colour, and which the buffers?

@nudge
A triangle has three indices. Where, in the index buffer, does triangle p's first one sit?

@mine

@seen Every stage runs now. Stage 3 finds the primitive index in the shader. The app does not use the shader yet: the picture is Step 14's empty space, and every check of the picture fails.

## Step 16 · Three rocks, built to be compacted {think sim=16}

Two more steps of `Setup`: `"rocks"`, the three meshes in buffers that both a build and the shader read, and `"bottom
levels"`, their structures, built with the flag that allows compaction. One rock, by numbers:

```
Common::Mesh sphere = Common::MakeSphere(1.f, 10u, 5u);      // rock 0: 66 vertices, 240 indices: 80 triangles
float lump = Lumps(glm::vec3{0.f, 1.f, 0.f});                 // 0.904: its top pulled in to 0.904 of the radius
size_t bytes = sphere.vertices.size() * sizeof(glm::vec3);   // 792 bytes of points, 12 a point
```

**The contract.** Each rock keeps its two buffers, both addresses and its triangle count, and is built to allow
compaction through `MakeStructure`, which makes a structure of exactly the bytes given, on a buffer of its own.

@details Deeper: the rocks, part by part
- **The rocks.** Rock k is `Common::MakeSphere(1, kSlices[k], kStacks[k])`, each point times `Lumps` of it: 10 by 5,
  20 by 10 and 40 by 20 give 80, 360 and 1,520 triangles.
- **Two readers.** The build reads the points and indices by address, and so does the shader, every frame. So the
  buffers live as long as the app, each a `HostBuffer` with the usages build input, read only, and shader device
  address.
- **A structure of any size.** Lesson 115's `BuildStructure` made its buffer and its structure inside. Here that part
  is `MakeStructure`: a device-local buffer of exactly the bytes given, usages acceleration-structure storage and
  shader device address; `vkCreateAccelerationStructureKHR` on it; its address. `BuildStructure` calls it with the
  built size; Step 19 will call it with the compacted size. That is Lesson 118's topic, a structure's memory, by hand.
- **The flag at the build.** Compaction is allowed only for a structure built with `ALLOW_COMPACTION`. A likely reason,
  which the specification does not give, is that the device then keeps what it needs to work the compacted size out.
@end

@byhand
Q: Rocks 1 and 2?
A: 20 by 10 gives 360 triangles, 40 by 20 gives 1,520 (861 vertices).
Q: The rocks' buffers made without the address usage?
A: `Setup` fails at "rocks": "InvalidArgument: this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address" (run b17).
Q: The rocks built without `ALLOW_COMPACTION`?
A: All five stages pass (run b01). The query's structures "must have been built with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR" (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-accelerationStructures-03431`), and so must a compacting copy's source (`VUID-VkCopyAccelerationStructureInfoKHR-src-03411`); the layer 1.4.357 reported neither, and this GPU answered the query and made the copies. Checked only by reading.
Q: Each compacted structure made on a buffer of the built size?
A: All five stages pass (run b07): here the two sizes are equal. On another GPU the bytes compaction gives back would stay taken: checked only by reading.

**Also required.** The flags `ALLOW_COMPACTION` and `PREFER_FAST_TRACE`; a mesh `ValidateTriangles` refuses is
`InvalidArgument`. `Cleanup` destroys every structure that still exists: Step 19 destroys some earlier and sets their
handles to null.

**Write** the steps `"rocks"` and `"bottom levels"` (`MakeRocks`, `MakeStructure`, `BuildStructure`, `BuildRocks`),
and `Cleanup`.

@details Need a reminder? std::array
`std::array<int, 3> counts{};` holds three `int`s in one variable, each reached as `counts[k]`, all 0 to start; a
range `for` walks them in order.
@end

@nudge
The shader reads the rocks' buffers every frame. Which members must the buffers be, and which addresses must be kept?

@nudge
Which part of Lesson 115's `BuildStructure` depends only on a size, and could take any size?

@mine

@seen The same picture: the rocks are built, and no record names them yet.

## Step 17 · The belt, and the picture {think sim=17}

Four more steps of `Setup`, `"top level"`, `"picture"`, `"set"` and `"pipeline"`, and the trace in every frame in place
of the clear. The top level is built, for now, over the rocks as built; the push constants carry the camera, the four
shares (all 0 until Step 18) and the six addresses. Their struct, `Frame`, is the shader's block, member for member. The
offsets are arithmetic, the README's struct laid out as std430 lays out push constants; no run here compares them with
the shader:

```
size_t kept = offsetof(Asteroids::Frame, kept);         // 64: after the 4 x 4 floats of clipToWorld
size_t points = offsetof(Asteroids::Frame, points);     // 80: after the four shares
size_t indices = offsetof(Asteroids::Frame, indices);   // 104: three addresses of 8 bytes later
size_t whole = sizeof(Asteroids::Frame);                // 128: as std430 lays out the shader's block
```

**The contract.** The top level holds the moon, then `--count` rocks in the README's order; each frame pushes a `Frame`
of the camera's inverse, the shares and each rock's two addresses, and dispatches.

@details Deeper: the belt, part by part
- **The moon, then the belt.** The moon: rock 2's structure, `tilt * scale(0.9)`, custom index 3. Then rock i of kind
  i % 3, custom index its kind. Each takes five draws from one `Common::CpuRandom` with its default seed, in the
  README's order: an angle, a distance from the middle, a height, a size and a turn. The turn is about an [[axis]]
  between straight up and the way out from the middle, so the rocks tumble in different directions.
- **The records.** In a buffer 15 bytes larger than they are, at its first multiple of 16, as in App A's Step 11; no
  offset is kept, since nothing writes them again.
- **A set made once.** The picture and the top level never change, so Lesson 115's pool and set, written once in
  `Setup`, do.
- **The camera.** The eye at (0, 1.7, 5.6) looking at the origin; `Common::Perspective` of 50 degrees, near 1, far 12.
@end

@byhand
Q: The default count. How many records, and how large is their buffer?
A: 151, the moon and 150 rocks, 64 bytes each: 9,664 bytes. With 15 more, 9,679.
Q: Rock 149?
A: Kind 149 % 3 = 2: custom index 2, rock 2's structure.
Q: Rock 0's points' address pushed for all three rocks?
A: The moon and rock 1 are shaded from other points: 3 of 5 (run b16).

**Also required.** The top level built with `PREFER_FAST_TRACE`; a record `MakeInstance` refuses is `InvalidArgument`.
`Frame` in the shader's order; a push range of `sizeof(Frame)`, 128 bytes, the least `maxPushConstantsSize` any GPU
allows. No run here [[moved]] a member: checked only by reading.

**Write** the steps `"top level"`, `"picture"`, `"set"` and `"pipeline"` (`BuildBelt`, `MakePicture`, `MakeSet`,
`MakePipeline`), and the trace in the frame.

@details Need a reminder? offsetof
`offsetof(Asteroids::Frame, kept)` is the number of bytes from the start of a `Frame` to its member `kept`. The shader
reads each member at its own offset, so the two must agree.
@end

@nudge
The moon's custom index is 3, but its mesh is rock 2's. Where does each number go in its record?

@nudge
The README's five draws come in one order. What happens to every rock after one draw taken out of turn?

@mine

@seen The moon and the belt, lit face by face, and the panel with its four grey bars. Every check passes but one: the foot of the fourth orange bar, since every share is still 0 and no orange bar is drawn.

## Step 18 · How small they could be: a query {think sim=18}

One more step of `Setup`, `"compacted sizes"`, between the bottom levels and the top level. How small a built structure
could be is a property of the structure the device made. So it is asked as a query, written by a command on the GPU,
like Lesson 81's counts: `vkCmdWriteAccelerationStructuresPropertiesKHR` of the type
`VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR`, into a pool of that type. The results are read as Lesson 81
reads them ([Lesson 81](lesson:81#step-10), Step 10), with `VK_QUERY_RESULT_64_BIT`, since a size is a `VkDeviceSize`,
and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`. Each query's value, then one word, its availability:

```
uint64_t results[3][2] = {{8328u, 1u}, {37448u, 1u}, {158072u, 1u}};  // as read here: a size, then 1: available
VkDeviceSize stride = sizeof(results[0]);                             // 16: one size and its availability
float share = static_cast<float>(results[1][0]) / 37448.f;            // 1: rock 1 is as large compacted as built
```

@figure results

**The contract.** One submit resets three queries and writes the three rocks' compacted sizes; read without a wait, a
size not available, or 0, is `VulkanCallFailed`, "rock K's compacted size did not come back".

@details Deeper: why each part
- **Reset first.** A query must be unavailable when it is written, and a new pool's queries are in no known state
  until they are reset: `vkCmdResetQueryPool` of the three, in the same command buffer, before the write.
- **One command, three structures.** It takes an array of structures and writes query `firstQuery + k` for structure
  k. The builds' barrier, from their writes to the build stage's reads, covers it: the specification lets its reads be
  synchronized with the build stage.
- **No wait.** `ImmediateSubmit` has already waited for the command ([Lesson 15](lesson:15#step-16), Step 16), and an
  answer not available is a failure to report, not something to wait for.
@end

@byhand
Q: Every share divided by rock 0's built size?
A: Rock 1's is 37,448 / 8,328 = 4.5, rock 2's 19: both orange bars stand as tall as the shader draws, 1.15. The check at (80, 380) fails, 4 of 5 (run b22).
Q: The pool and the command of the serialization-size type?
A: Each size came back 56 bytes larger than built: a share of 1.0067, and an orange bar of 101 rows where the grey has 100, which no check reads. All five stages pass (run b13): checked only by reading.
Q: The queries never reset?
A: The layer reports "query not reset" (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-queryPool-02494`), `ImmediateSubmit` returns `ValidationFailed`, and `Setup` fails at "compacted sizes" (run b09).
Q: A count of 1? A stride of 8?
A: A count of 1: queries 1 and 2 are never written, "rock 1's compacted size did not come back" (run b14). A stride of 8: the layer reports `VUID-vkGetQueryPoolResults-stride-08993`, and "rock 2's compacted size did not come back" (run b10).
Q: Without `VK_QUERY_RESULT_64_BIT`? Without the availability flag?
A: Both: "rock 0's compacted size did not come back" (runs b11, b12). Why, from how the specification lays the results out (the runs do not print it): without 64 bits each value and its availability are 4 bytes each. So the 64-bit word the app reads as the availability is never written and stays 0. Without the flag, nothing at all is written there.

**Also required.** `vkCreateQueryPool`, `vkCmdResetQueryPool`, `vkGetQueryPoolResults` and `vkDestroyQueryPool` are core
Vulkan, called directly; only the write is the extension's, through `Functions()`. Each size kept and logged,
"rock K, T triangles: built B bytes, compacted C", and the four shares set: each rock's, and the three together's. The
pool destroyed on every path; one not destroyed is a leak, which no run here measured for a pool: checked only by
reading.

**Write** the step `"compacted sizes"` (`AskCompactedSizes`), before `"top level"`.

@nudge
A pool's queries are in no known state at first. What must the same command buffer do before the write?

@nudge
Two 64-bit words a query. What stride does the read take, and which word says whether the first is an answer?

@mine

@seen All five stages. The orange bars stand as tall as the grey ones: on the course's GPU every compacted size is exactly the built size. The app's log has the three sizes:

@terminal renders/appvariants.out 22-24

## Step 19 · The compacted copies, and the originals freed {think sim=19}

One more step of `Setup`, `"compaction"`, between the compacted sizes and the top level. The query only said how small a
structure can be: `vkCmdCopyAccelerationStructureKHR` with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR` writes
it, compacted, into a structure made of that size. Then the originals are destroyed and their buffers freed, which is
what compaction is for. The log adds up the rocks' buffers before and after (its line is at this step's end); the sums
here are arithmetic of Step 18's sizes:

```
VkDeviceSize before = 8328u + 37448u + 158072u;   // 203848: the three originals' buffers
VkDeviceSize after = 8328u + 37448u + 158072u;    // 203848: the copies', each of its compacted size
```

On the course's GPU the two are equal, as Step 4 found for the grid.

@figure compact

**The contract.** Each rock copied in mode `COMPACT` into a structure of its compacted size, one submit, a barrier
after; then each original destroyed, its handle nulled, its buffer freed. The top level names the copies.

@details Deeper: the barrier after the copies
The barrier: the top level's build reads every bottom level it names, and the shader reads them through it. So the
copies' writes must be visible to the build stage's and the compute shader's reads, as a build's are
([Lesson 115](lesson:115#step-11), Step 11). The specification lets a copy's accesses be synchronized with the build
stage.
@end

@byhand
Q: The copies never recorded?
A: The compacted structures are never written, and {os|tracing them kills the app with an access violation, `exit code -1073741819`: stage 4 (run b02).|the rays hit nothing: the moon's pixel and both rocks' are the colour of space, 2 of 5 (run b02). What tracing a structure never written does is not defined: on Windows it killed the app.}
Q: The originals destroyed before the copies are recorded?
A: The layer reports the copies' source as a destroyed handle ("src must be a valid VkAccelerationStructureKHR handle", `VUID-VkCopyAccelerationStructureInfoKHR-src-parameter`), FRG's messenger lets the copy go on, and the app dies of an access violation (run b05).
Q: The top level built over the originals, after they are destroyed?
A: Its records name freed memory, and the app dies of an access violation (run b04).
Q: The copies in mode `CLONE`? The originals kept?
A: Both pass all five stages. A clone into a structure as large as its source is valid, and here the compacted size is the built size (run b03). Kept, the log is the same, since its sums count the buffers made, and the memory compaction is for stays taken (run b08). Checked only by reading.
Q: No barrier after the copies?
A: All five stages pass, and synchronization validation said nothing (run b06): `ImmediateSubmit` waits for its work before the top level's build is submitted. The barrier is still what makes the copies' writes visible: checked only by reading.

**Also required.** Logged: "the rocks' structures: B bytes of buffers before compaction, C after". `Cleanup` destroys
each rock's copy too.

**Write** the step `"compaction"` (`Compact`), and the records' change in `BuildBelt`.

@details Need a reminder? std::optional's reset
`storage.reset()` destroys what a `std::optional` holds and leaves it empty; a buffer's destructor gives its memory
back. Setting a handle to `VK_NULL_HANDLE` after destroying it tells later code there is nothing left to destroy.
@end

@nudge
Three things happen to each original. In which order, and which must wait for the copies?

@nudge
After the compaction, which structure's address should each record name?

@mine

@seen App B is done: all five stages, 5 of 5. The picture is Step 18's: here the copies are as large as the originals and trace the same. The log's last line:

@terminal renders/appvariants.out 25-25

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 116
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours: App A passes 4 of 4 picture checks, App B 5 of 5. In a window,
`RunApps.bat 116a window` and `RunApps.bat 116b window`; both finished apps ran so here:

@terminal renders/window.out 1-24

On another GPU App B's orange bars may be shorter than here, and its log's compacted sizes smaller: read them against
Step 4. The checks of the bars hold wherever a compacted size is between 3 and 108 hundredths of the size as built (Step
15's By hand), which the specification does not promise. The colours the other checks read are this GPU's, within their
tolerances.

Then try the options. App A: `--wind 1` carries each blade's tip, at the gust's crest, as far to the side as the blade
is tall, 45 degrees from upright (worked out from `ShapeBlades`, not run here). `--wind 0` stands it still.
`--frames 48 --capture_frame 12` shows the gust a quarter of a sway in. App B: `--count 300 --tilt 30` crowds the belt
and leans it. In App A each frame changes only the inputs of the two updates; in App B nothing changes after `Setup`,
and every frame traces the same compacted structures.

@box At work
A renderer refits the bottom levels of meshes that deform, skinned characters and cloth, each frame, and updates the
top level for everything that [[moves]]. An update keeps the tree that was built for the old positions, which may suit
the new ones less well, so deforming meshes are also rebuilt now and then, a few each frame. Structures that never
change are built once, compacted where the GPU reclaims anything, and the uncompacted copies freed. This is common
practice, not measured here: the lesson measured pictures and sizes on the course's GPU, not tracing times.
@end

# Where this shows up next

- [Lesson 117](lesson:117) times what a build costs: a mesh rebuilt or refitted as it grows, structures built once
  or every frame.
- [Lesson 118](lesson:118) writes the framework's builder, and its memory for structures, which both apps did by hand.
