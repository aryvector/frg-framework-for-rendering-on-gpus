lesson: 116
title: Build, update, compaction
emoji: 🔄
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 115, about ten minutes. A colleague's mask test never skips the glass. Before you open a hint,
say which bits 0x01 and 0x02 have in common.

@fixit 115a

# Before you start

@outcome
Two apps of yours on your framework, whose acceleration structures change after they are built, and `RunApps` checks
both. App A is a meadow of 1,024 blades of grass in a gust, and a leaf blown across it: every frame the blades' bottom
level is **refitted** to their new shape, and the top level **updated** over it, the leaf's new place with it. App B is
a lumpy moon in a belt of 150 rocks: three rock meshes built to allow **compaction**, a query asked how small each
could be, each copied into a structure of exactly that size, the originals freed, and the sizes before and after drawn
as bars. Measured first, on the course's GPU: one step of animation with each update left out, both levels built anew,
a refit the structure was not built for, and a compaction.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three ways to keep a structure current {background}

A structure is built from what its input buffers held at the time; writing the buffers afterwards changes nothing in
it. When the scene changes there are three ways to catch up:

- **Build it again**, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR`: always right, at the full cost.
- **Update it**, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`: the same triangles or [[instances]] in the
  same order, with new positions, from a source structure into a destination. Here both are the same structure, an
  update in place; they may also be two structures, as long as their memory does not overlap
  (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03668`). For a bottom level this is a **refit**: as devices commonly do
  it (the specification does not say how), the tree that was built is kept, and its boxes are grown or shrunk round
  the triangles where they are now. It is allowed only for a
  structure built with `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR`, and needs scratch of the sizes'
  `updateScratchSize`.
- **Compact it**, once it is built with `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR`: ask how many bytes
  it needs now, and copy it into a structure of that size.

@figure chain

## Step 2 · Measured: one step of animation {background}

One square, two [[instances]] of it, custom indices 0 and 1, both levels built to allow updates. One step: vertex 3
dragged out, the second [[instance]] [[moved]] right. Then the levels kept current one way or another, and one ray per
pixel coloured by [[instance]], darker on the square's second triangle (`renders/measure116.cpp`, a program in plain
Vulkan, run by `renders/make.sh` with the validation layer 1.4.357 on lavapipe: llvmpipe, a software GPU, with
Vulkan 1.4.318; what it printed is in `renders/make.out`, and its messenger, which listens for the layer's errors
only and lets every call go on, writes the layer's words to `renders/words.out`, which is empty):

@terminal renders/make.out 1-36

@image 116-right.png,116-norefit.png,116-noupdate.png Left: refitted and updated. Middle: updated, not refitted. Right: refitted, not updated. Four times as large.

@figure cases

Refitted and updated, both squares are stretched and the second is in its new place. Built anew: the same pixels. It
needed as much scratch, since on this GPU `updateScratchSize` equals the build's (41,256 bytes for the bottom level,
41,304 for the top). Not refitted, both squares keep their old shape, the second in its new place. Not updated, the
second square stays where it was, and neither is stretched, though the bottom level was refitted: the top level was
built over the bottom level as it was, and nothing told it of the change. The order matters too:

@terminal renders/make.out 51-58

Updated first and refitted after, the top level was again built over the old bottom level, and the stretched parts
were missed as if there had been no refit. The validation layer reported no error for any of them: each structure was valid,
of an old scene. After a mesh changes, refit its bottom level, then update every top level above it.

## Step 3 · Measured: a refit the structure was not built for {background}

@terminal renders/make.out 37-45

The picture is right, and the validation layer 1.4.357 reported no error. The specification forbids the call: "For each
element of pInfos, if its mode member is VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR, its srcAccelerationStructure
member must have previously been constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR set in
VkAccelerationStructureBuildGeometryInfoKHR::flags in the build"
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`, in both the 1.3.275 and the 1.4.357 registries). The
1.3.275 layer, which the course used before, reports that rule for this very program; the 1.4.357 layer, the one the
course uses now, does not. The same program run once more under the older layer (`renders/make275.sh`, which names the
system's 1.3.275 library by its full path; `renders/make275.out` begins with the version the layer reports, 1.3.275,
and ends with the layer's words, which are the rule's text):

@terminal renders/make275.out 40-48

Everything else that run printed is what the 1.4.357 run printed. A right picture here is this GPU's, and a quiet layer is this layer's: what
another GPU makes of the call is not defined. The flag is a promise made at the first build, and only reading the code
checks it.

## Step 4 · Measured: compaction {background}

A grid of 40 by 40 quads built to allow compaction; its compacted size written into a query of type
`VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR` by `vkCmdWriteAccelerationStructuresPropertiesKHR`; a
structure of that size; a copy with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`:

@terminal renders/make.out 46-50

@figure compaction

On the course's GPU the compacted size is the built size, 332,792 bytes: nothing to reclaim. That is this driver's;
the query is how an app finds out on each GPU, and the copy traces the same 1,024 pixels as the original.

## Step 5 · Two apps: a meadow, and an asteroid belt {background}

Steps 1 to 4 measured the updates and the compaction in plain Vulkan. Now two apps of yours do each, and draw
something worth looking at. As in Lesson 115, both build every structure by hand, with the extension's own calls:
Lesson 118 writes the framework's builder, and its memory for structures.

@figure apps

**App A, a meadow.** 1,024 blades of grass, nine points and seven triangles each, all in one bottom level of 7,168
triangles, built once from the first frame's shape with `ALLOW_UPDATE`. A gust runs across the meadow, so every frame
each blade leans by another amount: the CPU works out the frame's points from the frame's own number
([Lesson 37](lesson:37)), copies them into the vertex buffer, and the frame's command buffer **refits** the bottom
level to them. A leaf, a second bottom level of two triangles built once, is carried across the meadow by the wind:
its record in the instance buffer is written again every frame. The top level, two records, is **updated** after the
refit: for the leaf's new place, and for the meadow's new bounds. The trace's two descriptors, the picture and the
top level, are **pushed** into each frame's command buffer, with no pool and no set ([Lesson 32](lesson:32)).
`RunApps` captures frame 30 of 31, 1.25 seconds in.

**App B, an asteroid belt.** Three rocks, spheres made lumpy at three levels of detail: 80, 360 and 1,520 triangles.
Each is built with `ALLOW_COMPACTION`; one query a rock asks for its compacted size, read as 64-bit values with their
availability ([Lesson 81](lesson:81)); each rock is copied into a structure of that size, and the originals are
destroyed, their buffers freed. The top level, 151 records, names only the compacted copies: a moon of rock 2's mesh,
then 150 rocks of the three kinds in a tilted belt. The shader lights each rock by the normal of the very triangle the
ray struck, whose three corners it reads from the rock's own buffers, by the addresses the push constants hold
([Lesson 75](lesson:75)). Over the bottom left, four pairs of bars: each rock's size as built, grey, and compacted,
orange, as a share of it; and the three together.

@image 116-reference-a.png,116-reference-b.png The two finished apps, as `RunApps` captures them, 512 by 512 each: App A's frame 30, and App B.

On the course's GPU every orange bar is exactly as tall as its grey one, as Step 4 found for the grid: the compacted
copies are as large as the originals. The query is asked, the copies are made and the originals freed all the same; on
another GPU the orange bars may be shorter. The two checks of the bars rest on one assumption, a compacted size between
3 and 108 hundredths of the size as built (Step 15); the specification does not promise it, and it was checked on this
GPU only.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`; the validation layer is 1.4.357, on lavapipe: llvmpipe, a
software GPU, with Vulkan 1.4.318). These runs use FRG's own messenger, which logs the layer's report and lets the
call go on to the driver; the run fails at its end on the count of errors. That is why a reported call can still
crash (exit code 139): the tests' messenger of Lesson 32, Step 5 stops such a call, and this one does not. A run named a.. changes
App A, b.. App B; the lessons are those each mistake belongs to: this lesson's (116), and the older ones the apps use
(37, 32, 81, 75), with Lesson 118's topic, a structure's memory, done here by hand:

| Run | The mistake | Lesson | What `RunApps` said |
|---|---|---|---|
| a01 | the bottom level never refitted: no update of it in the frame | 116 | stage 5, 2 of 4 |
| a02 | the top level never updated: no update of it in the frame | 116 | stage 5, 2 of 4 |
| a03 | the frame's new points made but never copied into the vertex buffer | 116 | stage 5, 2 of 4 |
| a04 | the leaf's new record made but never copied into the instance buffer | 116 | stage 5, 2 of 4 |
| a05 | the top level updated first, then the bottom level refitted | 116 | passes, 4 of 4 |
| a06 | the meadow's bottom level built without `ALLOW_UPDATE` | 116 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`; exit code 139 |
| a07 | the top level built without `ALLOW_UPDATE` | 116 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`; exit code 139 |
| a08 | the updates made with `ALLOW_UPDATE` alone, not the flags the structures were built with | 116 | passes, 4 of 4 |
| a09 | the updates' source structure not set | 116 | stage 4: `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630` |
| a10 | both levels built anew every frame, mode `BUILD`, in place of the updates | 116 | passes, 4 of 4 |
| a11 | no barrier between the refit and the update of the top level | 116 | passes, 4 of 4 |
| a12 | no barrier between the update of the top level and the trace | 116 | stage 4: "READ_AFTER_WRITE hazard detected" at the dispatch |
| a13 | the ray query started and never walked: no `rayQueryProceedEXT` | 116 | stage 3: "The shader walks each ray through the top level" |
| a14 | every frame at time 0: the frame's index not used | 37 | stage 5, 0 of 4 |
| a15 | the frame's index taken as seconds, not divided by 24 | 37 | stage 5, 1 of 4 |
| a16 | the frame's points written after the frame's submit, while the GPU may run it | 37 | passes, 4 of 4 |
| a17 | the target left in `TRANSFER_DST_OPTIMAL`, not taken to its final layout | 37 | stage 4: `VUID-vkCmdDraw-None-09600` |
| a18 | the set layout made without the push-descriptor flag | 32 | stage 4: `Setup` fails at "set layout": NotSupported, "the push set layout: the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags" |
| a19 | the same, without the app's `ValidatePushDescriptorLayout` | 32 | stage 4: `VUID-vkCmdDispatch-None-08600`, `VUID-vkCmdPushDescriptorSet-set-00365` |
| a20 | the descriptors pushed as set 1; the layout has only set 0 | 32 | stage 4: `VUID-vkCmdDispatch-None-08600`, `VUID-vkCmdPushDescriptorSet-set-00364`; exit code 139 |
| a21 | the device made without `VK_KHR_push_descriptor` | 32 | stage 4: FeatureUnsupported: vkCmdPushDescriptorSetKHR is not available: the device was made without VK_KHR_push_descriptor; `VUID-VkDescriptorSetLayoutCreateInfo-flags-10354` |
| a22 | the descriptors pushed in the first frame only | 32 | stage 4: `VUID-vkCmdDispatch-None-08600` |
| a23 | only the picture pushed: the top level left out of the push | 32 | stage 4: `VUID-vkCmdDispatch-None-08114` |
| b01 | the rocks built without `ALLOW_COMPACTION` | 116 | passes, 5 of 5 |
| b02 | the compacting copies never recorded: the compacted structures never written | 116 | stage 4: exit code 139 |
| b03 | the copies made in mode `CLONE`, not `COMPACT` | 116 | passes, 5 of 5 |
| b04 | the top level built over the originals, which `Compact` has destroyed | 116 | stage 4: exit code 139 |
| b05 | the originals destroyed before the copies are recorded | 116 | stage 4: `VUID-VkCopyAccelerationStructureInfoKHR-src-parameter`; exit code 139 |
| b06 | no barrier after the compacting copies | 116 | passes, 5 of 5 |
| b07 | each compacted structure made on a buffer of the size as built | 118 | passes, 5 of 5 |
| b08 | the originals kept after compaction: their memory never given back | 118 | passes, 5 of 5 |
| b09 | the query pool never reset before the sizes are written | 81 | stage 4: `VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-queryPool-02494` |
| b10 | the results read with a stride of 8 bytes: one value a query, with availability asked too | 81 | stage 4: `Setup` fails at "compacted sizes": VulkanCallFailed, "rock 2's compacted size did not come back"; `VUID-vkGetQueryPoolResults-stride-08993` |
| b11 | the results read without `VK_QUERY_RESULT_64_BIT`, into 64-bit values | 81 | stage 4: `Setup` fails at "compacted sizes": VulkanCallFailed, "rock 0's compacted size did not come back" |
| b12 | the results read without `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT` | 81 | stage 4: `Setup` fails at "compacted sizes": VulkanCallFailed, "rock 0's compacted size did not come back" |
| b13 | the pool and the command of the serialization-size type, not the compacted size | 81 | passes, 5 of 5 |
| b14 | only the first rock's size written: a count of 1 | 81 | stage 4: `Setup` fails at "compacted sizes": VulkanCallFailed, "rock 1's compacted size did not come back" |
| b15 | the points' block declared `std430`: a vec3 of 16 bytes where the CPU wrote 12 | 75 | stage 5, 2 of 5 |
| b16 | rock 0's points' address pushed for all three rocks | 75 | stage 5, 3 of 5 |
| b17 | the rocks' buffers made without `SHADER_DEVICE_ADDRESS` usage | 75 | stage 4: `Setup` fails at "rocks": InvalidArgument, "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address" |
| b18 | the device made without the `scalarBlockLayout` feature | 75 | stage 4: `VUID-VkShaderModuleCreateInfo-pCode-08737` |
| b19 | the triangle's first index taken at its primitive index, not three times it | 75 | stage 5, 2 of 5 |
| b20 | the normal taken from the rock's centre to the hit, not from the struck triangle | 116 | stage 3: "The shader asks which triangle the ray struck" |
| b21 | the shares never put in the push constants: every bar's share 0 | 116 | stage 5, 4 of 5 |
| b22 | every rock's share divided by rock 0's built size | 116 | stage 5, 4 of 5 |

Four of them, as `RunApps` captured them. In App A, the meadow never refitted: the blades stand in the first frame's
shape, while the leaf has [[moved]] (run a01); and the top level never updated: the blades are bent, since the refit
happened, but the leaf has not left its first place at the left edge (run a02):

@image 116-a01-no-refit.png,116-a02-no-top-level-update.png Left: App A with no refit (run a01). Right: with no update of the top level (run a02).

In App B, every share divided by rock 0's built size: rocks 1 and 2 seem to have grown 4.5 and 19 times, and their
orange bars stand as tall as the shader draws, 1.15 (run b22); and the rocks' points read as `std430`'s 16-byte `vec3`s, where the CPU wrote
12 bytes a point: the corners are other points, and every face's shade is wrong (run b15):

@image 116-b22-shares-over-rock-0.png,116-b15-points-std430.png Left: App B with every share over rock 0's built size (run b22). Right: with the points read as std430 (run b15).

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: Lesson 37's by the picture (a14, a15) and at stage 4 (a17); Lesson 32's at stage 4, where the validation layer,
the engine's `ValidatePushDescriptorLayout` or `PushDescriptors` names each one (a18 to a23); Lesson 81's when `Setup`
stops, with the layer's report or the app's own sentence about a size that did not come back (b09 to b12, b14); Lesson
75's by the picture (b15, b16, b19) and at stage 4 (b17, b18). A mistake about the push descriptors changes no checked pixel:
it stops `RunApps` at stage 4, so no check of the picture is ever read (a19, a22 and a23 still captured a frame).

Eleven mistakes pass, each for a reason measured and said where the code is written. The layer 1.4.357 does not
report two rules of this lesson: an update with other flags than its build (a08), and a structure compacted that was
not built to allow it (b01); Step 3 found the same for a refit. The course's GPU compacts nothing, so a copy in mode
`CLONE` (b03), a copy on a buffer of the built size (b07), the originals kept (b08) and the serialization size asked
for in place of the compacted size (b13, 56 bytes more, a bar one pixel taller) all draw the same picture. Both levels
built anew every frame draw it too, at a higher cost no check measures (a10). The top level updated before the refit
takes the frame before's bounds, which differ too little from one frame to the next to change a checked pixel (a05;
Step 2 saw it over one large step). No barrier between the two updates (a11) or after the copies (b06) passed
synchronization validation; no barrier before the trace did not (a12). And the points written after the frame's
submit passed in this run: that one is a race (a16).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/116a/Source/` (new) | `main.cpp`, `Meadow.hpp`, `Meadow.cpp`, `Shaders/meadow.comp` | 8 to 13 |
| `Apps/116b/Source/` (new) | `main.cpp`, `Asteroids.hpp`, `Asteroids.cpp`, `Shaders/asteroids.comp` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README also gives the meadow: the blades' places, their shape at a time, and their
indices, three short functions to copy; App B's gives the rocks' lumps. The checks read both pictures to the pixel, and
this lesson is about what is done with a mesh after it is built, not about making one. Both READMEs give their
shader's first lines, the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, `Cleanup` gives back what the app made itself, and `main.cpp` is the one line that runs it. Each app also
uses two older lessons, where it needs them:

- App A uses [Lesson 37](lesson:37) (the frame loop: each frame's work worked out from its own index; data the CPU
  writes for a frame written while the GPU is not reading it, which the framework's one frame in flight allows,
  [Step 19](lesson:37#step-19)) and [Lesson 32](lesson:32) (push descriptors: a set layout made for pushing, checked
  against the device's limit, and the descriptors recorded into each frame's command buffer, Steps 5, 6, 13 and 14).
- App B uses [Lesson 81](lesson:81) (queries: a pool reset before it is written, and the results read as 64-bit values,
  each with its availability, without waiting, [Step 10](lesson:81#step-10)) and [Lesson 75](lesson:75) (buffer device
  addresses: a block reached by an address, whose [[layout]] must be the CPU's, [Step 3](lesson:75#step-3)).

`RunApps 116` runs both apps, App A and then App B, each through the five stages; `RunApps 116a` runs only App A. Run
`RunApps.bat 116a` (Linux: `./RunApps.sh 116a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device for traces and pushed descriptors {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Meadow.hpp` and `Meadow.cpp`. The class
`Apps::Meadow` declares its one option, refuses a wind it cannot draw, makes a device that can build acceleration
structures, trace ray queries and push descriptors, and each frame clears the whole target to the colour of the sky
at the horizon and leaves it in the layout the framework expects. Its input is the command line, which the framework
reads; its result, a captured frame of one colour. A `--wind` below 0 or above 1 comes back from `Setup` as
`InvalidArgument` before any device is made. A GPU without one of the four extensions or the three features is not
chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends
the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21), which makes it, parses the options, calls `Setup`
   once and `ExecuteIteration` once a frame, then `Cleanup`.
2. **One option, checked before anything is made.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), called in
   the constructor, declares `--wind` and the variable it is written into. The wind is how far a blade's tip leans, as
   a share of its height: past 1 a blade lies down flatter than the README's shape is meant for, and below 0 it leans
   upwind. `Setup` checks it first, where a wrong one costs nothing.
3. **Four extensions.** `VK_KHR_acceleration_structure` brings the structures, their builds and their updates;
   `VK_KHR_ray_query` lets a compute shader trace; the first requires `VK_KHR_deferred_host_operations` with it
   (Lesson 115, Step 8 measured that). The fourth is new here: `VK_KHR_push_descriptor`, whose command records
   descriptors straight into a command buffer ([Lesson 32](lesson:32#step-5), Step 5). Vulkan 1.4 made it core, and
   the framework reaches it by the extension's name, so the extension is asked for.
4. **Three features.** `accelerationStructure`, `rayQuery`, and Vulkan 1.2's `bufferDeviceAddress`, as Lesson 115's
   apps have them: an extension enabled is not its feature on, and everything a build reads is named by an address.
5. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with the horizon's colour, (0.80, 0.88, 0.95),
   and it goes on to its `FinalLayout()`. One command buffer, begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Meadow.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Meadow`.
2. `Meadow.hpp`: the class `Meadow`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and one member: `wind_`, a `float`, `0.6f` at first.
3. `Meadow.cpp`: the constructor passes the name `"Meadow"` and a one-line brief to `App`, then calls `AddOption()`:
   `"wind"` into `wind_`, with a line of help.
4. In an unnamed namespace, a constant `kSky`, a `VkClearColorValue` of `0.80f`, `0.88f`, `0.95f` and `1.f`.
5. `Setup`: unless `wind_` is from `0.f` to `1.f`, return `Failed()` with `ErrorCode::InvalidArgument` and a sentence
   that names the option and the value given.
6. Then return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; `RequireExtension()`
   of the four names, `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`, `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME`,
   `VK_KHR_RAY_QUERY_EXTENSION_NAME` and `VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME`; `Require()` of `accelerationStructure`,
   `rayQuery` and `bufferDeviceAddress`, as Lesson 115's apps do; return `CreateDevice()` given that set, moved in.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
8. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `kSky`, over its one level and one
   layer.
9. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Meadow`, derived from `FRG::Framework::App`, in `Source/Meadow.hpp` and `Source/Meadow.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`--wind` from 0 to 1, tested at the top of `Setup`; otherwise `InvalidArgument`, with the option and the value in the sentence | the README's range. Measured, `--wind 1.5`: "InvalidArgument: --wind must be from 0 to 1; it is 1.500000", exit code 1 (run option-wind). No check of `RunApps` runs with another wind: checked only by reading it, and by trying it.
the four extensions, `VK_KHR_push_descriptor` among them | `PushDescriptors` looks up `vkCmdPushDescriptorSetKHR` on the device, and returns `FeatureUnsupported` when the device was made without the extension (Lesson 32, Step 14). Measured without it: `PushDescriptors` returned "FeatureUnsupported: vkCmdPushDescriptorSetKHR is not available: the device was made without VK_KHR_push_descriptor", the frame failed with it, and stage 4 stops; the layer also reported the push set layout, made on a device with neither the extension nor 1.4's `pushDescriptor` feature (`VUID-VkDescriptorSetLayoutCreateInfo-flags-10354`) (run a21).
the three features | Lesson 115, Step 8 measured each one left out: stage 4 stops.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | the framework starts every frame with the target in `UNDEFINED`, reads it from its final layout after the frame, and checks that a frame submitted once (Lesson 37, Step 19). Measured with the target left in `TRANSFER_DST_OPTIMAL`: at the framework's submit that copies the captured frame out, the layer reported that it was expected "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" (the layer 1.4.357 files it under `VUID-vkCmdDraw-None-09600`, whose own text is about the layouts of images in descriptors), once, since only frame 30 is captured, and stage 4 stops (run a17).

@checks Stage 3 first looks for `Source/Shaders/meadow.comp`, which Step 9 writes: no check is read until then.

@hint
Lesson 115's App A started the same way: its Step 8 is this step with another option and three extensions. `Require`
takes a pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the
set, so the calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Meadow>(argc, argv)

Meadow(): App("Meadow", "A field of grass swaying in the wind: ...")
    AddOption("wind", "How far the wind bends a blade's tip, ...", wind_)

Setup:
    if not (0 <= wind_ <= 1):
        return Failed(InvalidArgument,
                      "--wind must be from 0 to 1; it is " W)
    return RunSteps("Setup", {
        "device": features = DeviceFeatureSet
                  features.ComputeOperations()
                      .RequireExtension(acceleration structure)
                      .RequireExtension(deferred host operations)
                      .RequireExtension(ray query)
                      .RequireExtension(push descriptor)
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

## Step 9 · The shader: one ray for each pixel, a blade or a leaf {think}

@job
`Shaders/meadow.comp`, new: the whole trace, before there is anything to trace. One invocation for each pixel. It finds
the two points of the camera's view volume under its pixel's centre, on the near plane and on the far plane, sends one
ray from the first towards the second through the top level with a ray query, and writes the pixel: the leaf's colour
for a hit on custom index 1; a blade's colour, by how far up the blade the ray struck, for any other hit; the ground,
where the ray goes down and meets y = 0 within its reach; the sky otherwise. Its inputs: the picture and the top level
in set 0, and the camera's inverse matrix in the push constants. Its result: one pixel each. An invocation past the
picture's edge writes nothing.

@idea
1. **The ray is Lesson 115's.** A pixel's centre in clip space; the points at depth 0 and 1 under it, through the
   inverse of projection times [[view]], each divided by its w; a ray from the first towards the second, its greatest
   distance the distance between them ([Lesson 115](lesson:115#step-9), Step 9). Nothing in this lesson changes how a
   ray is made: what changes is the scene it is traced through, frame by frame.
2. **Walk it.** `rayQueryInitializeEXT` with the top level, the opaque flag and the cull mask 0xFF (every record keeps
   `AsInstanceDesc`'s mask, 0xFF); `rayQueryProceedEXT` until it returns false.
3. **Which object: the custom index.** The leaf's record has custom index 1, the meadow's 0 (Step 11). A leaf has two
   sides of one diamond, its two triangles: primitive 0 at the full colour, primitive 1 at three quarters, so its turn
   shows.
4. **A blade: how far up it was struck.** The hit point is the origin plus t times the direction, in the world. Its
   height over 0.65, the tallest blade, mixes the root's dark green into the tip's yellow-green. Seven triangles make a
   blade, so the primitive index over 7 is the blade's number, and a fraction of the golden ratio times it gives each
   blade a slightly different shade.
5. **No hit: the ground or the sky.** The ground is not a structure: it is the plane y = 0, met at the distance
   origin.y over minus direction.y, when the ray goes down and that is within its reach. Anything else is sky, paler at
   the horizon.

@figure bounds

@plan
1. The README's first lines: GLSL 4.60, the ray query extension, the 8 by 8 group, the picture at binding 0, the scene
   at binding 1, the push constants with `clipToWorld`.
2. The README's colours and numbers, as constants: `kSkyLow`, `kSkyHigh`, `kGround`, `kRoot`, `kTip`, `kLeaf`, the tallest blade `0.65`
   and the seven triangles a blade.
3. `main`: the pixel from `gl_GlobalInvocationID`; return if it is outside `imageSize()`.
4. The ray, as Lesson 115's App A makes it: the clip-space centre, the near and far points divided by their w, the
   reach and the direction.
5. A `rayQueryEXT`; `rayQueryInitializeEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, `0xFF`, the origin, `0.0`, the
   direction and the reach; `rayQueryProceedEXT()` in a loop until it returns false.
6. A committed triangle whose `rayQueryGetIntersectionInstanceCustomIndexEXT()` is 1: `kLeaf`, times three quarters on
   primitive 1.
7. Any other committed triangle: the hit point from `rayQueryGetIntersectionTEXT()`; the blade's number from
   `rayQueryGetIntersectionPrimitiveIndexEXT()` over 7; the README's mix of `kRoot` and `kTip`, times the blade's shade.
8. Else, a ray going down that meets y = 0 within its reach: `kGround`, lighter with the distance from the middle.
   Otherwise the sky's mix. `imageStore()` the colour, alpha 1.

@rules
the first lines exactly as the README gives them | they are the contract with the app: set 0, binding 0 the picture, binding 1 the scene, and 64 bytes of push constants (Step 12 makes the [[layout]] that matches them).
`rayQueryProceedEXT` called until it returns false | the walk is what finds the hit. Measured without it: stage 3 stops, "The shader walks each ray through the top level" (run a13): no hit is ever committed.
the leaf by custom index 1, a blade by any other hit | Step 11 gives the meadow's record 0 and the leaf's 1. The checks at (208, 182) and (11, 176) read the leaf's orange, rgb(230, 97, 20), and the ground where it was.
a blade's colour by the world height of the hit over 0.65, its shade by the primitive index over 7 | the README's colours: the check at (183, 301) expects a blade's rgb(55, 95, 25) within 8.
the ground where the ray meets y = 0 within its reach, else the sky | the checks at (477, 295) and (11, 176) expect the ground, rgb(65, 53, 32) and rgb(84, 69, 41): darker near the middle, lighter further out.
an invocation outside the picture returns | the group is 8 by 8; a picture whose sides are not multiples of 8 has invocations past its edge (Lesson 56). At 512 by 512 there are none, so no check sees it: checked only by reading it.

@checks

@hint
The shader is Lesson 115's App A's `chain.comp` up to the walk; after it, three cases where that shader had one. `-origin.y
/ direction.y` is the distance to the ground along the ray, positive when the ray goes down from above it, or up from below
it; the shader asks for a ray going down.
`fract(x)` is x less its whole part.

@pseudo
pixel = gl_GlobalInvocationID.xy; outside imageSize: return
clip = (pixel + 0.5) / size * 2 - 1
near = clipToWorld * (clip, 0, 1); far = clipToWorld * (clip, 1, 1)
origin = near.xyz / near.w; end = far.xyz / far.w
reach = length(end - origin); direction = (end - origin) / reach
rayQueryInitializeEXT(q, scene, Opaque, 0xFF, origin, 0, direction, reach)
while rayQueryProceedEXT(q): nothing
if committed triangle and committed custom index == 1:
    colour = kLeaf * (committed primitive == 0 ? 1.0 : 0.75)
else if committed triangle:
    hit = origin + committed t * direction
    blade = committed primitive / 7
    colour = mix(kRoot, kTip, clamp(hit.y / 0.65, 0, 1))
             * (0.8 + 0.2 * fract(blade * 0.618034))
else if direction.y < 0 and -origin.y / direction.y < reach:
    ground = origin + (-origin.y / direction.y) * direction
    colour = kGround * (0.7 + 0.3 * clamp(length(ground.xz) / 8, 0, 1))
else:
    colour = mix(kSkyLow, kSkyHigh, clamp(direction.y * 3, 0, 1))
imageStore(picture, pixel, (colour, 1))

@mine

@seen Every stage runs now. Stage 3 finds the walk in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky, and all four checks of the picture fail.

## Step 10 · The meadow, built to be refitted {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: the meadow's mesh, where a build can read it and the CPU can write it again, and
its bottom level, built with the flag that allows updates. Two steps of `Setup`: `"meadow"`, done by `MakeMeadow`, and
`"meadow's bottom level"`, done by `BuildGrass`, which uses a new `BuildStructure` that also makes the scratch every
later update of the structure needs. Its result: the blades, their points, the two buffers, the geometry, and the
structure, kept as members, and a line in the log. A mesh that `ValidateTriangles` refuses is `InvalidArgument`; a
failed buffer or build comes back as its error. `Cleanup` destroys the structure.

@idea
1. **The meadow, given.** The README's three functions: `PlantBlades` places 1,024 blades with four draws each from
   `Common::CpuRandom`; `ShapeBlades` works out every blade's nine points at a time; `BladeIndices` gives seven
   triangles a blade. The bottom level is built from the first frame's shape, time 0.
2. **The points stay where the CPU can write them.** Every frame Step 13 writes new points into the same buffer.
   `Resources::HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes it host-visible and mapped, and its memory is
   coherent, so a write needs no flush. The usages are Lesson 115's: build input, read only, and shader device address.
3. **The indices never change.** A refit keeps the triangles and [[moves]] their corners: same count, same order, same
   index buffer. That is what makes an update an update and not a build (Step 1).
4. **The geometry is kept.** `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) gives the geometry and its
   range; the build reads them, and so will every refit, with the same buffers' addresses. So the result is a member,
   not a local.
5. **A build that plans for its updates.** `BuildStructure` is Lesson 115's ([Lesson 115](lesson:115#step-11),
   Step 11) with the flags passed in. `vkGetAccelerationStructureBuildSizesKHR` reports two scratch sizes:
   `buildScratchSize` for a build, `updateScratchSize` for an update, and nothing promises they are equal. When the
   flags allow updates, a second scratch buffer of the update's size is made now and kept with the structure: every
   frame's refit uses it, and a frame should not allocate. The flags are kept too: an update must name the same ones.
6. **Updatable and fast to build.** `ALLOW_UPDATE` is a promise made at the first build: a structure built without it
   may never be updated. `PREFER_FAST_BUILD` asks the device to spend less on the tree, since it is refitted every
   frame. Lesson 115's structures had `PREFER_FAST_TRACE`: built once, traced often.

@plan
1. `Meadow.hpp`: the README's struct `Blade`, public; a struct `Structure`, public: Lesson 115's four members, plus
   `flags`, a `VkBuildAccelerationStructureFlagsKHR`, `updateScratch`, an `std::optional` of `Resources::Buffer`, and
   `updateScratchAddress`, a `VkDeviceAddress`. The override `Cleanup`.
2. The functions `MakeMeadow`, `BuildStructure` (Lesson 115's, with one more parameter, the flags, before the
   structure) and `BuildGrass`; the members `blades_`, a vector of `Blade`; `points_`, a vector of `glm::vec3`;
   `vertices_` and `indices_`, optional buffers; `grassGeometry_`, a `RayTracing::BlasGeometry`; `grass_`, a `Structure`.
3. `Meadow.cpp`: the README's constants and functions in the unnamed namespace; then `kUpdatable`, the flags
   `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR` and `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR`.
4. `MakeMeadow`: `blades_` from `PlantBlades()`; `ShapeBlades()` of them for time `0.f` into `points_`;
   `BladeIndices()` for the blades' count.
5. Two `HostBuffer()`s, the points into `vertices_`, the indices into `indices_`, both with the usages build input,
   read only, and shader device address.
6. A `TriangleMeshDesc` of the two `DeviceAddress()`es, the counts and a stride of 12 bytes, the size of a `glm::vec3`;
   `ValidateTriangles()`: a sentence back returns `Failed()` with `InvalidArgument`; `DescribeTriangles()` into
   `grassGeometry_`.
7. `BuildStructure`: Lesson 115's, with `info.flags` the flags given, and the flags kept in the structure.
8. After the build's scratch, if the flags have `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR`, a second
   scratch buffer the same way, of `updateScratchSize` plus the alignment, into `updateScratch`; its address rounded up
   with `AlignUp()` into `updateScratchAddress`.
9. Log the level, its primitives, its size and both scratch sizes. `BuildGrass`: `BuildStructure()` of a bottom level,
   the meadow's geometry and count, `kUpdatable`, into `grass_`.
10. `Cleanup`: destroy `grass_` if it exists. `Setup`: the steps `"meadow"` and `"meadow's bottom level"`.

@rules
== The mesh
the README's three functions, as given, and the bottom level built from the shape at time 0 | the checks read the blades to the pixel; and Step 13's frames reshape the same blades, so the first shape must be one of theirs.
the points and the indices in `HostBuffer`s, usages build input, read only, and shader device address | the build reads them by address (Lesson 115, Step 10), and the CPU writes the points again each frame: host-visible, coherent memory needs no flush (Lesson 11, Step 5).
the geometry kept as a member | every refit is described by the same geometry over the same buffers.
== The build
the flags passed to `BuildStructure`, set in the info, and kept | an update's flags "must have the same value which was specified when srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03759`). Measured with the updates made with `ALLOW_UPDATE` alone: all five stages pass (run a08). The layer 1.4.357 does not report this rule, and this GPU drew the same picture: checked only by reading it.
the meadow built with `ALLOW_UPDATE` | an update's source "must have previously been constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`). Measured without it: `BuildStructure` then made no update scratch, the refit was recorded with a scratch address of 0, the layer reported that (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12260`), FRG's messenger let the call go on to the driver (Step 6), and the app crashed there, exit code 139: stage 4 stops (run a06). The rule itself, 03667, the layer 1.4.357 did not report, as in Step 3.
a second scratch buffer of `updateScratchSize`, made when the flags allow updates, its address rounded up | an update's scratch must hold `updateScratchSize` bytes from its address (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12259`; 1.3.275 named it pInfos-03672) and be a multiple of `minAccelerationStructureScratchOffsetAlignment` (pInfos-03710), from a buffer made with the storage-buffer usage (pInfos-12260, new in the 1.4.357 registry: 1.3.275 does not have it). On the course's GPU the two sizes are equal (the log below), and no other GPU was measured: the specification promises no relation between them.
`PREFER_FAST_BUILD` for the meadow | a hint: the device may build a worse tree faster. Nothing checks it: no measurement here compares build times.
`Cleanup` destroys the structure, asking for the device only where one exists | the structure is a Vulkan handle the app made itself, and `Cleanup` also runs after a `Setup` that failed before there was a device (Lesson 115, Step 11 measured the leak the layer reports).

@checks No check of the picture reads this step yet: the picture is still the sky. Stage 4 runs the build under the validation layer.

@hint
Lesson 115's `MakeLink` and `BuildLink` are this step's `MakeMeadow`, with the README's functions in place of the
torus. In `BuildStructure`, the scratch is made twice the same way: a small lambda inside the function that makes a
buffer and returns its aligned address, called once for each size, keeps the two the same. The trap: the update's
scratch is the structure's, and must live as long as it does: a local buffer would be freed when `BuildStructure`
returns.

@pseudo
MakeMeadow:
    blades_ = PlantBlades(); ShapeBlades(blades_, wind_, 0, points_)
    indices = BladeIndices(blades_'s count)
    vertices_ = HostBuffer(points_, BUILD_INPUT_READ_ONLY | ADDRESS)
    indices_  = HostBuffer(indices, BUILD_INPUT_READ_ONLY | ADDRESS)
    mesh = {vertices_'s address, points_'s count, stride 12,
            indices_'s address, indices' count}
    ValidateTriangles(mesh): a sentence: Failed(InvalidArgument, ...)
    grassGeometry_ = DescribeTriangles(mesh)

BuildStructure(type, geometry, primitives, flags, out):
    Lesson 115's, with info.flags = flags and out.flags = flags
    scratch(size, buffer, address):
        buffer = size + alignment bytes, STORAGE_BUFFER | ADDRESS
        address = AlignUp(buffer's address, alignment)
    scratch(buildScratchSize, a local buffer, buildAddress)
    if flags has ALLOW_UPDATE:
        scratch(updateScratchSize, out.updateScratch,
                out.updateScratchAddress)
    the build with buildAddress, the barrier, the address: Lesson 115's
    log "a bottom level of N triangles: B bytes; scratch S bytes for
         a build, U for an update"

BuildGrass: BuildStructure(BOTTOM_LEVEL, grassGeometry_.geometry,
                           its primitiveCount, kUpdatable, grass_)

@mine

@seen The same picture. The app's log, `Apps/116a/Output/RunApps/Meadow.log`, has its first line of its own, which on the course's GPU reads (the time and the source line left out, here and at the later steps):

@terminal renders/appvariants.out 9-9

## Step 11 · The leaf, and a top level built to be updated {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: the leaf's mesh and its bottom level, built once; where the leaf is at a time;
and the top level of two records, the meadow and the leaf, built with the flag that allows updates. Three more steps
of `Setup`: `"leaf"`, `"leaf's bottom level"` and `"top level"`. Its result: the leaf's buffers, geometry and structure,
the records kept in a vector and in a host-visible buffer, where they start, the [[instances]]' geometry and the top
level, all members, and two more lines in the log. A record `MakeInstance` refuses is `InvalidArgument`.

@idea
1. **The leaf is built once.** Four points, two triangles, never reshaped: its bottom level has no reason to allow
   updates, so it is built with `PREFER_FAST_TRACE` alone, like Lesson 115's.
2. **Where the leaf is, at a time.** The wind carries it from x = -2.2 to the right, 1.4 a second, bobbing up and down
   and swaying in z; it turns about y as it goes, and is tipped 0.6 radians about x so that its face catches the eye.
   `LeafInstance(t)` gives the description for a time: the transform, read from the right as matrices apply, copied
   column by column with `glm::value_ptr` ([Lesson 115](lesson:115#step-12), Step 12; the order is that of
   [Lesson 114](lesson:114#step-9), Step 9); custom index 1; the leaf's
   address. Step 13 asks for it every frame; this step, for time 0.
3. **Two records, kept twice.** The meadow at the identity, custom index 0; the leaf at time 0. Kept in a
   `std::vector`, so that a frame can replace record 1 and copy the whole vector; and in a host-visible buffer, where
   the build reads them, so that the CPU can write them again.
4. **An updatable top level.** The leaf [[moves]] every frame, and the meadow's bounds change with every refit (Step 13):
   the top level is updated every frame, so it is built with `ALLOW_UPDATE` and `PREFER_FAST_BUILD`, and
   `BuildStructure` makes its update scratch too. The [[instances]]' geometry is kept: every update describes the same
   records at the same address.
5. **The records' address, a multiple of 16.** As in [Lesson 115](lesson:115#step-12), Step 12: the buffer made 15
   bytes larger than the records, which go at its first address that is a multiple of 16. Where that is, the offset
   from the buffer's start, is kept as a member: every frame writes the records there again (Step 13). On the
   course's GPU every buffer's address was a multiple of 16 (an earlier version of the app checked, and the check never
   failed here), so the offset is 0; on your AMD RX 9070 XT this app's was not, and that earlier version stopped
   `Setup` there.

@plan
1. `Meadow.hpp`: the functions `LeafInstance`, const, taking the seconds and returning a `RayTracing::AsInstanceDesc`;
   `MakeLeaf`, `BuildLeaf` and `BuildField`; the members `leafVertices_` and `leafIndices_`, optional buffers;
   `leafGeometry_`; `leaf_`, a `Structure`; `records_`, a vector of `VkAccelerationStructureInstanceKHR`;
   `instances_`, an optional buffer; `recordsAt_`, a `VkDeviceSize`, `0u`; `fieldGeometry_`, a
   `VkAccelerationStructureGeometryKHR`; `field_`, a `Structure`.
2. `MakeLeaf`: the README's four points and six indices, in two `HostBuffer()`s with Step 10's usages; a
   `TriangleMeshDesc`, `ValidateTriangles()`, `DescribeTriangles()` into `leafGeometry_`.
3. `BuildLeaf`: `BuildStructure()` of a bottom level, the leaf's geometry and count, the flag
   `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`, into `leaf_`.
4. `LeafInstance`: the place `at`, (-2.2 + 1.4 t, 1.05 + 0.12 sin 3t, 0.3 cos t); `glm::translate()` of it, times
   `glm::rotate()` by 2t about y, times `glm::rotate()` by `0.6f` about x; its 16 floats into `transform`;
   `customIndex` `1u`; `blas` the leaf's address.
5. `BuildField`: a description of the meadow, the identity and the meadow's address; for it and `LeafInstance()` of
   `0.f`, `MakeInstance()`, an empty result returns `Failed()` with `InvalidArgument`, else push the record onto
   `records_`.
6. As Lesson 115's Step 12: a `std::span` of `records_`; `BufferBuilder()` of its `size_bytes()` plus `15u`, usage
   build input, read only, and shader device address, host visible, into `instances_`; its `DeviceAddress()` rounded
   up to `16u` with `RayTracing::AlignUp()`, the records' address; `recordsAt_`, that less the buffer's address;
   `Write()` the span's bytes at `recordsAt_`.
7. `fieldGeometry_`: type `VK_GEOMETRY_TYPE_INSTANCES_KHR`, its `instances` part's `sType` set, its data the records'
   address. Return `BuildStructure()` of a top level, that geometry, the records' count, `kUpdatable`, into `field_`.
8. `Cleanup`: the top level, the leaf and the meadow. `Setup`: the steps `"leaf"`, `"leaf's bottom level"` and
   `"top level"`.

@rules
== The leaf
the leaf's bottom level with `PREFER_FAST_TRACE` alone | it is never updated; `BuildStructure` then makes no update scratch for it, since its flags do not allow updates.
the leaf at `translate(at) * rotate(2t, y) * rotate(0.6, x)`, custom index 1 | the README's path: the checks at (208, 182) and (11, 176) read the leaf where frame 30 and frame 0 put it. Step 9's shader tells the leaf from a blade by its custom index.
== The records and the top level
the two records kept in a vector, and in a host-visible buffer with the usages build input, read only, and shader device address | Step 13 replaces record 1 and copies the vector into the buffer every frame; the build reads the buffer by address.
the buffer 15 bytes larger than the records, the records at its first address that is a multiple of 16, and that offset kept in `recordsAt_` | "For each element of pInfos[i].pGeometries or pInfos[i].ppGeometries with a geometryType of VK_GEOMETRY_TYPE_INSTANCES_KHR, if geometry.arrayOfPointers is VK_FALSE, geometry.[[instances]].data.deviceAddress must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`, the 1.4.357 registry's text), and nothing promises a buffer's address is one: on your AMD RX 9070 XT, this app's was not. Lesson 115, Step 12 measured the records 4 bytes past the rounded address: the layer reports the rule. Here every buffer's address is a multiple of 16, so `recordsAt_` is 0 and a wrong offset changes nothing: checked only by reading it.
the top level built with `ALLOW_UPDATE`, its geometry kept | Step 13 updates it every frame. Measured without it: the same, the layer's pInfos-12260 for the top level's update, the call let through by FRG's messenger, then the crash, exit code 139 (run a07).
`Cleanup` destroys all three structures | as Step 10's rule, for each of them.

@checks No check of the picture reads this step yet: nothing traces the top level until Step 12. Stage 4 runs the three builds.

@hint
Lesson 115's `BuildChain` is the model, with two records in place of a loop. A brace list of two descriptions,
`{meadow, LeafInstance(0.f)}`, can be walked by a range `for`. `glm::rotate(glm::mat4(1.f), angle, axis)` turns by
`angle` radians. The trap: the vector of records must be a member, not a local: every frame changes one record and
copies the vector.

@pseudo
MakeLeaf: points (-0.25, 0, 0), (0, -0.13, 0), (0.25, 0, 0), (0, 0.13, 0)
          indices 0, 1, 2, 0, 2, 3; buffers, mesh, Validate, Describe
BuildLeaf: BuildStructure(BOTTOM_LEVEL, leafGeometry_.geometry,
                          its primitiveCount, PREFER_FAST_TRACE, leaf_)

LeafInstance(t):
    at = (-2.2 + 1.4 t, 1.05 + 0.12 sin(3 t), 0.3 cos(t))
    place = translate(at) * rotate(2 t, about y) * rotate(0.6, about x)
    desc.transform = place's 16 floats; customIndex 1; blas leaf_'s
    return desc

BuildField:
    meadow: the identity, blas grass_.address (custom index 0)
    for desc in {meadow, LeafInstance(0)}:
        record = MakeInstance(desc); empty: Failed(InvalidArgument, ...)
        records_ += record
    instances_ = BufferBuilder: records_'s bytes + 15,
        BUILD_INPUT_READ_ONLY | ADDRESS, HostVisible; Build()
    start = instances_'s DeviceAddress(); address = AlignUp(start, 16)
    recordsAt_ = address - start; instances_.Write(records_, recordsAt_)
    fieldGeometry_: INSTANCES, sType set, data = address
    return BuildStructure(TOP_LEVEL, fieldGeometry_, records_'s count,
                          kUpdatable, field_)

@mine

@seen The same picture: the scene is built, and nothing looks at it yet. Two more lines of the app's:

@terminal renders/appvariants.out 10-11

## Step 12 · The picture: a push set layout, and the trace {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: the picture the shader writes, a set layout made for push descriptors, the compute
pipeline, and the trace in every frame in place of the clear. Three more steps of `Setup`: `"picture"`, `"set layout"`
and `"pipeline"`. Each frame: the camera, the picture taken to `GENERAL`, the pipeline bound, the two descriptors
pushed, the push constants, the dispatch, the picture taken to `TRANSFER_SRC_OPTIMAL`, then blitted onto the target. A
set layout that `ValidatePushDescriptorLayout` refuses is `NotSupported`; a push that fails comes back from the frame as
its error, and ends the run.

@idea
1. **A picture of the app's own.** The target cannot be the storage image when there is a window ([Lesson 37](lesson:37#step-16), Step 16): the shader
   writes an `R8G8B8A8_UNORM` image of the target's size, and a blit copies it onto the target, pixel for pixel.
2. **Descriptors in the command buffer.** Lesson 115's apps allocated a set from a pool and wrote it once. A push set
   layout, made with `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`, has no sets: each command buffer pushes
   the descriptors its dispatches need, with `vkCmdPushDescriptorSetKHR`, and "When a command buffer begins recording,
   all push descriptors are undefined" ([Lesson 32](lesson:32#step-5), Step 5). The frame's command buffer is reset
   and begun again each frame (Lesson 37, Step 19), so every frame pushes them. No pool, no set to keep, nothing to update when a resource changes.
3. **The [[layout]] checked before Vulkan sees it.** `ValidatePushDescriptorLayout` ([Lesson 32](lesson:32#step-13),
   Step 13) reads the builder's description: the push flag there, no dynamic buffer, no more descriptors than
   `MaxPushDescriptors` (32 on the course's GPU, Lesson 32, Step 6). Two descriptors here; a sentence back stops
   `Setup`.
4. **The push.** `PushDescriptors` ([Lesson 32](lesson:32#step-14), Step 14) records a `DescriptorWriter`'s writes as
   set 0 of the pipeline's [[layout]]: the picture in `GENERAL` at binding 0, the top level at binding 1. Set 0 because the
   [[layout]] has only that set: the number is the caller's to keep (Lesson 32, Step 5).
5. **The camera, as push constants.** The eye at (0, 1.5, 5.2) looking at (0, 0.2, 0); `Common::Perspective` times
   `Common::LookAt`, inverted for the shader: 64 bytes, one `mat4`.
6. **The order in the frame.** The trace reads the top level; for now Setup's build is the last thing that wrote it,
   and its barrier made the writes visible to the compute shader. The frame's own updates come in Step 13.

@plan
1. `Meadow.hpp`: a struct `Camera`, public, of one `glm::mat4` `clipToWorld`; the functions `MakePicture`,
   `MakeSetLayout` and `MakePipeline`; the members `picture_`, an optional `Resources::Image`; `setLayout_`, an optional
   `Descriptors::DescriptorSetLayout`; `pipeline_`, an optional `Pipelines::Pipeline`; `groups_`, a
   `Pipelines::DispatchSize`.
2. `Meadow.cpp`: the camera's constants (`kEye`, `kLookAt`, `kFovY` `50.f`, `kNear` `1.f`, `kFar` `30.f`) and
   `kGroup`, `8u`. `MakePicture`: Lesson 115's, `R8G8B8A8_UNORM`, usages storage and transfer source.
3. `MakeSetLayout`: a `DescriptorSetLayoutBuilder` with binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 1,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for the compute stage, and `AddFlags()` of
   `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`.
4. `ValidatePushDescriptorLayout()` of the builder's `Desc()` and `MaxPushDescriptors()` of the device: a sentence back
   returns `Failed()` with `NotSupported`. Then `Build()` into `setLayout_`.
5. `MakePipeline`: Lesson 115's, with `"Shaders/meadow.comp"` and a push-constant range of the size of `Camera`, 64 bytes.
6. `ExecuteIteration`, after the begin: the camera's matrix, `Common::Perspective()` of `kFovY` in radians
   (`glm::radians()`: the function takes radians, and `kFovY` is in degrees) times `Common::LookAt()`, inverted into a
   `Camera`. The picture from `UNDEFINED` to `GENERAL`; the pipeline's `Bind()`.
7. A `DescriptorWriter`: `WriteImage()` of binding 0, the picture's view, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, type
   storage image; `WriteAccelerationStructure()` of binding 1, `field_.handle`. `PushDescriptors()` with the device,
   the command buffer, `VK_PIPELINE_BIND_POINT_COMPUTE`, the pipeline's `Layout()`, set `0u` and the writer: a failure
   returns its error.
8. `vkCmdPushConstants()` of the camera; `vkCmdDispatch()` of `groups_`; the picture to `TRANSFER_SRC_OPTIMAL`.
9. In place of the clear: the blit of the picture onto the target, as Lesson 115's apps do; then the target to its
   final layout, as before. `Setup`: the steps `"picture"`, `"set layout"` and `"pipeline"`.

@rules
== The push set layout
the set layout made with `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR` | only a push set layout's set may be pushed: `set` "must be the unique set number in the pipeline layout that uses a descriptor set layout that was created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT" (`VUID-vkCmdPushDescriptorSet-set-00365`). Measured without the flag and without the app's check: the layer reported the push (`VUID-vkCmdPushDescriptorSet-set-00365`) and the dispatch with nothing bound (`VUID-vkCmdDispatch-None-08600`), and stage 4 stops (run a19).
the layout checked with `ValidatePushDescriptorLayout` first; a sentence back is `NotSupported` | the engine's check reads the description before Vulkan sees it (Lesson 32, Step 13). Measured without the flag: `Setup` fails at "set layout" with "NotSupported: the push set layout: the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags" (run a18).
== The push, every frame
the two descriptors pushed as set 0 in every frame's command buffer | "When a command buffer begins recording, all push descriptors are undefined" (Lesson 32, Step 5). Measured pushed in the first frame only: from the second frame on, the dispatch had nothing bound (`VUID-vkCmdDispatch-None-08600`), and stage 4 stops (run a22).
set 0, the only set of the pipeline's [[layout]] | `set` "must be less than VkPipelineLayoutCreateInfo::setLayoutCount" (`VUID-vkCmdPushDescriptorSet-set-00364`). Measured with set 1: the layer reported `VUID-vkCmdPushDescriptorSet-set-00364` and the dispatch with nothing bound (`VUID-vkCmdDispatch-None-08600`), then, the calls let through by FRG's messenger (Step 6), the app crashed, exit code 139 (run a20). Lesson 32, Step 5 saw the same crash.
both bindings written: the picture and the top level | the dispatch uses both. Measured with only the picture written: the layer reported binding 1 used by the dispatch and never written (`VUID-vkCmdDispatch-None-08114`), and stage 4 stops (run a23).
`PushDescriptors` returns its error, and the frame returns it | a device without the extension, or a writer with no writes, comes back as an error, not a crash (Lesson 32, Step 14). Run a21 is that case.
== The picture
the picture `R8G8B8A8_UNORM`, storage and transfer source; in `GENERAL` for the dispatch, `TRANSFER_SRC_OPTIMAL` for the blit | Lesson 115, Step 13's rules, for the same reasons.
the camera's matrix inverted, 64 bytes of push constants, the range `sizeof(Camera)` | the shader's block is one `mat4` at byte 0. Checked only by reading it, as in Lesson 115, Step 13: no run here changed the range.

@checks No check passes yet: the meadow and the leaf are in the picture, but as the first frame has them, and every check reads frame 30.

@hint
Lesson 115's `MakeSet` made a layout, a pool and a set; here only the layout is made, with one more call on the
builder, and the set's writes move into the frame. `builder.Desc()` is the description the builder holds; keep the
builder in a variable, so that it can be checked and then built. The trap: `PushDescriptors` returns a `Result`, and a
frame that ignores it would dispatch with no descriptors.

@pseudo
MakeSetLayout:
    builder = DescriptorSetLayoutBuilder()
        .AddBinding(0, STORAGE_IMAGE, COMPUTE)
        .AddBinding(1, ACCELERATION_STRUCTURE, COMPUTE)
        .AddFlags(PUSH_DESCRIPTOR)
    problems = ValidatePushDescriptorLayout(builder.Desc(),
                                            MaxPushDescriptors(device))
    any: return Failed(NotSupported, "the push set layout: " first)
    return builder.Build(device) into setLayout_

ExecuteIteration(frame), after the begin:
    camera.clipToWorld = inverse(Perspective(radians(50), aspect, 1, 30)
                                 * LookAt(kEye, kLookAt))
    TransitionImage(picture, UNDEFINED -> GENERAL); pipeline_->Bind(cb)
    writer.WriteImage(0, picture view, no sampler, GENERAL, STORAGE_IMAGE)
          .WriteAccelerationStructure(1, field_.handle)
    pushed = PushDescriptors(device, cb, COMPUTE, layout, 0, writer)
    failed: return its error
    vkCmdPushConstants(camera); vkCmdDispatch(groups_)
    TransitionImage(picture, GENERAL -> TRANSFER_SRC)
    target: UNDEFINED -> TRANSFER_DST; the blit; -> FinalLayout()
    end cb; return frame.Submit(cb)

@mine

@seen The meadow and the leaf, as the first frame has them, in every frame: the blades bent as at time 0, the leaf at the left edge. Every check reads frame 30, and none passes yet.

## Step 13 · Every frame: the wind, the refit, the update {think}

@job
`Meadow.hpp` and `Meadow.cpp` again: what makes the meadow move. Each frame, before anything is recorded, the frame's
time from its index, the blades shaped for it and their points copied into the vertex buffer, the leaf's record made
for it and the records copied into the instance buffer. Then, recorded before the trace: the meadow's bottom level
refitted, a barrier, the top level updated, a barrier. A record `MakeInstance` refuses ends the frame with
`InvalidArgument`.

@idea
1. **The frame's own time.** `frame.Index()` counts the frames from 0; frame N is at N / 24 seconds. Taken from the
   frame, not from a clock, every run draws the same frame 30, which a check of its picture needs; and taken from the
   frame, not left at 0, each frame is a new moment ([Lesson 37](lesson:37#step-2), Step 2: per-frame data is the
   frame's own).
2. **Write the inputs while nothing reads them.** The framework has one frame in flight: it waited for the last
   frame's fence before this frame began ([Lesson 37](lesson:37#step-19), Step 19). So the GPU is reading neither the
   vertex buffer nor the instance buffer now, and both can be written in place. With two frames in flight each slot
   would need its own copy of both, as Lesson 37, Step 2 measured for a buffer shared by two frames.
3. **A buffer written is not a structure changed.** The points in the buffer are new; the bottom level still holds
   boxes round the old ones until it is updated (Step 2). The refit is a build command with
   `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`: the structure as both source and destination, the flags it was
   built with, the same geometry over the same buffers, and its own update scratch. `RecordUpdate` records one, for
   either level.
4. **Bottom first, then top.** The top level keeps a box round each bottom level, worked out when it was last built or
   updated: after the refit it is stale, though no record changed. So the top level is updated after the refit, which
   also takes the leaf's new record. The figure is those boxes.
5. **A barrier between, and one after.** The top level's update reads the refitted bottom level: a barrier from the
   build stage's acceleration-structure writes to the build stage's reads. The trace reads the updated top level: a
   barrier from those writes to the compute shader's reads. All in this frame's one command buffer.

@figure frame

@plan
1. `Meadow.hpp`: the function `RecordUpdate`, const, taking the command buffer, the type, the geometry, the
   primitives and the structure.
2. `Meadow.cpp`: a constant `kFramesPerSecond`, `24.f`. `RecordUpdate`: an info of the type, the structure's `flags`,
   mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`, `srcAccelerationStructure` and `dstAccelerationStructure`
   both the structure's handle, one geometry, the scratch address the structure's `updateScratchAddress`; a range of
   the primitives; `vkCmdBuildAccelerationStructuresKHR()` through `Functions()`.
3. `ExecuteIteration`, before the begin: `seconds`, the frame's `Index()` over `kFramesPerSecond`. `ShapeBlades()` for
   `seconds` into `points_`; `std::memcpy()` of `points_` into the vertex buffer's `MappedData()`.
4. `MakeInstance()` of `LeafInstance()` for `seconds`: an empty result returns `Failed()` with `InvalidArgument`; else
   it replaces record 1 of `records_`, and `records_` is written into the instance buffer with `Write()` at
   `recordsAt_`, where Step 11 put the records; a failure is returned.
5. After the begin: `RecordUpdate()` of the meadow's bottom level, `grassGeometry_` and its count, `grass_`.
6. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR` and
   `VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR` to the same stage and
   `VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR`.
7. `RecordUpdate()` of the top level, `fieldGeometry_`, the records' count, `field_`.
8. `RecordMemoryBarrier()` from the same writes to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and the
   acceleration-structure reads. Then the trace of Step 12, as it is.

@rules
== The frame's data
the time `frame.Index()` over 24 | the README's clock: frame 30 is 1.25 seconds in. Measured with the time always 0: the first frame drawn thirty-one times, 0 of 4 (run a14). With the index taken as seconds, frame 30 at 30 seconds: 1 of 4 (run a15).
the points shaped for the frame and copied into the vertex buffer before the refit is recorded | a refit reads the vertex buffer as it is when it runs. Measured with the points made and never copied: the refit read the first frame's points, 2 of 4 (run a03).
the leaf's record made for the frame and the records copied into the instance buffer | the top level reads its records from the buffer when it is updated. Measured with the record made and never copied: the leaf stayed where it started, 2 of 4 (run a04).
both written before the frame's submit | the GPU reads neither buffer before the submit, and the framework waited for the last frame's fence. Measured with the points written after the submit: all five stages passed (run a16). It is a race: the CPU writes the buffer while the GPU may be refitting from it, and nothing says which comes first. Checked only by reading it.
== The updates
the meadow refitted every frame: mode `UPDATE`, source and destination the same structure | an update in place: source and destination "must either be the same VkAccelerationStructureKHR, or not have any memory aliasing" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03668`). Measured with no refit: the blades stand in the first frame's shape, 2 of 4 (run a01).
the update's source set | "its srcAccelerationStructure member must not be VK_NULL_HANDLE" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630`). Measured without it: the layer reported that rule, ten times and then no more (ten is the layer's `duplicate_message_limit`, as its tenth report says), and stage 4 stops (run a09).
the top level updated every frame, after the refit | it takes the leaf's new record and the meadow's new box (Step 2). Measured with no update: the leaf stays where it started, 2 of 4 (run a02). Updated before the refit: all five stages pass (run a05). The top level then takes the meadow's bounds as the frame before left them, and from one frame to the next the gust [[moves]] the blades too little for a checked pixel to change; Step 2 measured the same order over one large step, where it showed. Checked only by reading it.
an update, not a build | the lesson's point is the cheaper way. Measured with both levels built anew every frame, mode `BUILD`: all five stages pass (run a10), since a rebuild of the new data draws the same picture. The difference is the work, which no check measures: checked only by reading it.
== The barriers
a barrier between the refit and the top level's update: build-stage writes to build-stage reads | the update reads the bottom level the refit wrote. Measured without it: all five stages pass, and synchronization validation said nothing (run a11). The update still reads what the refit wrote: checked only by reading it.
a barrier between the update and the trace: build-stage writes to the compute shader's reads | the shader reads the top level the update wrote. Measured without it: synchronization validation reported "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT traces rays against VkAccelerationStructureKHR ..." at the dispatch, and stage 4 stops (run a12).

@checks

@hint
`std::memcpy(dst, src, bytes)` copies; `MappedData()` is a `void*` (Lesson 15, Step 15). `Write()` takes
bytes, `std::as_bytes()` of a span, and an offset into the buffer. The barriers are
`Sync::RecordMemoryBarrier`, as in Lesson 115's builds, but here inside the frame's own command buffer. The trap: the
order. The top level's update must come after the refit, though nothing in the top level's input says the meadow
changed.

@pseudo
RecordUpdate(cb, type, geometry, primitives, s):
    info: type, flags = s.flags, mode UPDATE,
          src = dst = s.handle, 1 geometry, scratch s.updateScratchAddress
    range = {primitives}; vkCmdBuildAccelerationStructuresKHR(cb, 1, ...)

ExecuteIteration(frame):
    seconds = frame.Index() / 24
    ShapeBlades(blades_, wind_, seconds, points_)
    memcpy(vertices_'s MappedData, points_, their bytes)
    leaf = MakeInstance(LeafInstance(seconds)); empty: Failed(...)
    records_[1] = leaf; instances_.Write(records_, recordsAt_)
    begin cb
    RecordUpdate(cb, BOTTOM_LEVEL, grassGeometry_, its count, grass_)
    barrier: BUILD stage AS writes -> BUILD stage AS reads
    RecordUpdate(cb, TOP_LEVEL, fieldGeometry_, records_'s count, field_)
    barrier: BUILD stage AS writes -> COMPUTE SHADER AS reads
    the trace and the blit of Step 12; end cb; return frame.Submit(cb)

@mine

@seen App A is done: all five stages, 4 of 4.

## Step 14 · App B: the app, a device for addresses, and empty space {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Asteroids.hpp` and `Asteroids.cpp`. The class
`Apps::Asteroids` declares its two options, refuses a count of rocks it cannot draw, makes a device that can build
acceleration structures, trace ray queries and read scalar blocks by address, and each frame clears the target to the
colour of empty space and leaves it in the layout the framework expects. Its result: a captured frame of one colour.
A `--count` below 30 or above 300 comes back from `Setup` as `InvalidArgument` before any device is made.

@idea
1. **The same start as App A.** A class in `Apps`, one line of `main`, a `DeviceFeatureSet` with compute, Lesson
   115's three extensions and three features. Written again, not shared: each app is whole in its own folder. No push
   descriptors here: App B makes its set once, as Lesson 115's apps do.
2. **One more feature: `scalarBlockLayout`.** Step 15's shader reads a rock's points as `vec3`s of 12 bytes, as the
   CPU wrote them: a block declared `scalar` ([Lesson 75](lesson:75#step-3), Step 3), which needs Vulkan 1.2's feature
   `scalarBlockLayout`.
3. **Two options.** `--count`, the rocks in the belt, 30 to 300: fewer is no belt, and more than 300 would crowd it;
   `--tilt`, the degrees the belt leans about x, any number.
4. **A frame of empty space.** The target cleared to (0.01, 0.012, 0.03), Step 15's colour where no star is.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Asteroids.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Asteroids`.
2. `Asteroids.hpp`: the class `Asteroids`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor,
   `Setup`, `ExecuteIteration`, and two members: `count_`, a `uint32_t`, `150u` at first; `tilt_`, a `float`, `14.f`.
3. `Asteroids.cpp`: the constructor passes `"Asteroids"` and a brief to `App`, and calls `AddOption()` twice:
   `"count"` and `"tilt"`.
4. A constant `kSpace`, a `VkClearColorValue` of `0.01f`, `0.012f`, `0.03f` and `1.f`.
5. `Setup`: if `count_` is below `30u` or above `300u`, return `Failed()` with `InvalidArgument` and a sentence that
   names the option and the value. Then `RunSteps()` of one step, `"device"`: App A's, without the push-descriptor
   extension, with one more `Require()`: `scalarBlockLayout` of `VkPhysicalDeviceVulkan12Features`.
6. `ExecuteIteration`: as App A's Step 8, clearing to `kSpace`.

@rules
the class `Apps::Asteroids` in `Source/Asteroids.hpp` and `Source/Asteroids.cpp`; `main.cpp` only runs it | as App A's: `RunApps` builds every `.cpp` of `Source/`, and the README asks for these names.
`--count` from 30 to 300, tested at the top of `Setup`; otherwise `InvalidArgument`, with the option and the value | the README's range. Measured, `--count 20`: "InvalidArgument: --count must be from 30 to 300; it is 20", exit code 1 (run option-count). Checked only by reading it, and by trying it.
the feature `scalarBlockLayout` | a shader that declares a `scalar` block needs it. Measured without it: the layer reported the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08737`), and stage 4 stops (run b18).
the target cleared, left in `FinalLayout()`, and one `Submit` a frame | Step 8's rules.

@checks Stage 3 first looks for `Source/Shaders/asteroids.comp`, which Step 15 writes: no check is read until then.

@hint
Your `Meadow.cpp` after Step 8 is this file with other names and another test of the option. A `uint32_t` option
takes a whole number.

@pseudo
main(argc, argv): return Run<Apps::Asteroids>(argc, argv)

Asteroids(): App("Asteroids", "A moon in a belt of rocks; ...")
    AddOption("count", "How many rocks in the belt: from 30 to 300", count_)
    AddOption("tilt", "Degrees the belt is tilted about x", tilt_)

Setup:
    if count_ < 30 or count_ > 300:
        return Failed(InvalidArgument,
                      "--count must be from 30 to 300; it is " N)
    return RunSteps("Setup", { "device": App A's three extensions and
        three features, and Require(scalarBlockLayout, of Vulkan 1.2) })

ExecuteIteration(frame): as App A's Step 8, the clear to kSpace

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 15 writes.

## Step 15 · The shader: corners by address, and the bars {think}

@job
`Shaders/asteroids.comp`, new: the trace, the light and the bars, before there is anything to trace. One invocation
for each pixel: the ray of Step 9; no hit, empty space or a star; a hit, the rock's material by its custom index, lit
by the normal of the very triangle the ray struck, whose three corners are read from the rock's own buffers by the
addresses in the push constants; then, over the bottom left, the panel of bars, from the four shares in the push
constants. Its inputs: the picture and the top level in set 0; the camera, the shares and six addresses in 128 bytes of
push constants.

@idea
1. **A pointer, in GLSL.** A `buffer_reference` block is a type of pointer: a push constant of that type holds a
   buffer's device address, and `points[rock].p[i]` reads the buffer at that address, plus i times the element's size
   ([Lesson 75](lesson:75#step-1), Step 1). No descriptor is needed for the rocks' buffers: three addresses of points,
   three of indices, 48 bytes of push constants.
2. **The [[layout]] is the CPU's.** The CPU wrote the points as `glm::vec3`, 12 bytes each. In `std430` a `vec3` in an
   array takes 16 bytes, so point 1 would be read from the 5th float ([Lesson 75](lesson:75#step-3), Step 3, measured
   it). The block of points is declared `scalar`: 12 bytes a `vec3`, as on the CPU. The indices are `uint`s, 4 bytes in
   either [[layout]].
3. **The struck triangle's corners.** The committed hit's primitive index p says which triangle of its mesh the ray
   struck; its indices are numbers 3p, 3p + 1 and 3p + 2 of the index buffer, and they name its three points. Which
   rock's buffers: the custom index says the material, 0 to 3, and the moon, 3, is made of rock 2's mesh, so the rock
   is the smaller of the material and 2. The figure is that path.
4. **A face's normal, in the world.** `cross(b - a, c - a)` is at right angles to the face, in the rock's own space;
   the first three columns of the object-to-world matrix take it to the world (the transforms here turn and scale
   evenly, so this is enough), and it is turned round if it faces away from the eye. Lit from one direction, each face
   is one shade: the coarse rock shows its facets, the fine one is nearly smooth.
5. **The bars, over everything.** A panel of the README's size; four pairs, 40 pixels apart; each grey bar always 100
   pixels, the size as built; each orange bar 100 pixels times its share, drawn up to 1.15 so that a share above 1,
   a mistake, shows. The shares come from Step 18.

@figure corners

@figure bars

@plan
1. The README's first lines: GLSL 4.60, the three extensions (ray query, buffer reference, scalar block [[layout]]), the 8
   by 8 group, the two bindings, the blocks `Points` (scalar) and `Indices` (std430), and the push constants:
   `clipToWorld`, `kept`, `points` and `indices`, three each.
2. The constants: `kLight`; `kColours`, the four materials; `kBuilt`, `kCompacted`, `kPanel`.
3. `main`: the pixel and its test; the ray and the walk, as in Step 9.
4. No hit: the README's hash of the pixel; a star where it modulo 997 is below 3, empty space otherwise.
5. A committed triangle: the material from `rayQueryGetIntersectionInstanceCustomIndexEXT()`; the rock, the smaller of
   it and `2u`; `first`, three times `rayQueryGetIntersectionPrimitiveIndexEXT()`; the three corners through `indices`
   and `points` of the rock.
6. The normal: the cross product, through `mat3()` of `rayQueryGetIntersectionObjectToWorldEXT()`, normalised, turned
   round if its dot product with the direction is above 0. The colour: the material's, times the README's light.
7. The bars: inside the panel, `kPanel`; in a pair's grey part below 100 pixels, `kBuilt`; in its orange part below
   100 times the share (at most 1.15), `kCompacted`. `imageStore()`, alpha 1.

@rules
== The blocks
the block of points declared `scalar`, with the feature `scalarBlockLayout` | the CPU wrote 12 bytes a point. Measured as `std430`: the corners are other points, and three checks fail, 2 of 5 (run b15).
the push constants in the README's order: `clipToWorld` at 0, `kept` at 64, `points` at 80, `indices` at 104: 128 bytes | Step 17's `Frame` must match, byte for byte; 128 bytes is the least `maxPushConstantsSize` any GPU allows, so this fits everywhere. Checked only by reading it: no run here [[moved]] a member.
== The corners
`first` three times the primitive index; the corners at indices `first`, `first + 1`, `first + 2` | three indices a triangle. Measured with the first index at the primitive index: 2 of 5 (run b19).
the corners through the rock's own two addresses, the rock the smaller of the material and 2 | the moon is rock 2's mesh. Measured with rock 0's points for all three rocks: 3 of 5 (run b16).
the normal from the struck triangle, not from the rock's centre | the check "The shader asks which triangle the ray struck" reads the shader for `OpRayQueryGetIntersectionPrimitiveIndexKHR`. Measured with the normal from the rock's centre to the hit: stage 3 stops (run b20).
== The bars
the panel and the bars where the README puts them; the orange bar drawn up to 1.15 | the checks read (160, 485), the foot of the fourth orange bar, and (80, 380), in rock 1's orange column, 108 pixels above the base: there the panel's rgb(13, 13, 20), unless rock 1's share is above 1.08.

@checks

@hint
A `buffer_reference` block declared with `layout(buffer_reference, scalar, ...)` before the push constants is a type
the push constants can hold, like any other. `frame.points[rock].p[i]` follows the pointer. `uint(x)` makes an `int` a
`uint`. The trap: the indices' block is `std430` and the points' `scalar`, and they must stay so: an array of `uint` is
4 bytes an element in both, an array of `vec3` is not.

@pseudo
the ray and the walk: Step 9's
hash = (pixel.x * 73856093) ^ (pixel.y * 19349663), as uint
colour = hash % 997 < 3 ? (0.85, 0.85, 0.85) : (0.01, 0.012, 0.03)
if committed triangle:
    m = committed custom index; rock = min(m, 2)
    first = 3 * committed primitive index
    a = points[rock].p[indices[rock].i[first]]; b, c: first + 1, + 2
    normal = normalize(mat3(committed object-to-world)
                       * cross(b - a, c - a))
    if dot(normal, direction) > 0: normal = -normal
    colour = kColours[m] * (0.06 + 0.94 * max(dot(normal, light), 0))
base = size.y - 24
if 8 <= x < 172 and base - 124 <= y < size.y - 12:
    colour = kPanel; pair = (x - 20) / 40; along = (x - 20) % 40
    up = base - y
    if x >= 20 and pair < 4 and up >= 0:
        share = min(kept[pair], 1.15)
        if along < 12 and up < 100: colour = kBuilt
        else if 14 <= along < 26 and up < 100 * share: colour = kCompacted
imageStore(picture, pixel, (colour, 1))

@mine

@seen Every stage runs now. Stage 3 finds the primitive index in the shader. The app does not use the shader yet: the picture is Step 14's empty space, and every check of the picture fails.

## Step 16 · Three rocks, built to be compacted {think}

@job
`Asteroids.hpp` and `Asteroids.cpp` again: the three rocks' meshes, where a build and the shader can read them, and
their bottom levels, built with the flag that allows compaction. Two steps of `Setup`: `"rocks"`, done by `MakeRocks`,
and `"bottom levels"`, done by `BuildRocks`. Two functions do the building: `MakeStructure` makes a structure of a
given size on a buffer of its own, and `BuildStructure` builds one through it, so that Step 19 can make a structure of
the compacted size the same way. A mesh `ValidateTriangles` refuses is `InvalidArgument`; a failed buffer or build
comes back as its error. `Cleanup` destroys what exists.

@idea
1. **Three rocks, given.** `Common::MakeSphere` at 10 by 5, 20 by 10 and 40 by 20, each point pushed out or in by the
   README's `Lumps`: 80, 360 and 1,520 triangles. Three sizes, so the bars have three different structures to show.
2. **Two readers of the same buffers.** The build reads the points and indices by address; so does the shader, every
   frame, for the struck triangle's corners. So both addresses are kept with the rock, and the buffers live as long as
   the app, as Lesson 115's did; what is new is that the shader reads them too. Each a `HostBuffer` with the usages build input,
   read only, and shader device address.
3. **A structure of any size.** A structure is made on a buffer: usage acceleration-structure storage, the size given,
   then `vkCreateAccelerationStructureKHR` and the structure's address. A build asks the sizes first and passes the
   built size; Step 19 will pass the compacted size. One function, `MakeStructure`, for both: Lesson 118's topic, a
   structure's memory, done by hand.
4. **The flag at the build.** Compaction is allowed only for a structure built with `ALLOW_COMPACTION`: the flag
   is the rule; a likely reason, which the specification does not give, is that the device then keeps what it needs to
   work the compacted size out. `PREFER_FAST_TRACE` too: the rocks are built once and traced
   every frame.

@figure compact

@plan
1. `Asteroids.hpp`: Lesson 115's struct `Structure`; a struct `Rock`: `points` and `indices`, optional buffers;
   `pointsAddress` and `indicesAddress`, `VkDeviceAddress`es; `triangles`, a `uint32_t`; `built`, a `Structure`. The
   override `Cleanup`.
2. The functions `MakeRocks`, `BuildStructure` (with the flags), `MakeStructure` (type, bytes, structure) and
   `BuildRocks`; the member `rocks_`, an array of three `Rock`.
3. `Asteroids.cpp`: the README's constants and `Lumps` in the unnamed namespace; then `kCompactable`, the flags
   `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR` and `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`.
4. `MakeRocks`: for each k, `MakeSphere()` of radius `1.f` and the k-th slices and stacks; each vertex's position times
   `Lumps()` of it into a vector of points; two `HostBuffer()`s with the usages build input, read only, and shader
   device address; both `DeviceAddress()`es and the triangles kept in the rock.
5. `MakeStructure`: a `BufferBuilder` of the bytes, usages acceleration-structure storage and shader device address,
   device-local, into the structure's `storage`; `vkCreateAccelerationStructureKHR()` on it, of that size and type;
   `bytes`; the address from `vkGetAccelerationStructureDeviceAddressKHR()`.
6. `BuildStructure`: Lesson 115's, with the flags given, and `MakeStructure()` of `accelerationStructureSize` in place
   of its own buffer and create.
7. `BuildRocks`: for each rock, a `TriangleMeshDesc` of its two addresses, a stride of 12 bytes;
   `ValidateTriangles()`; `DescribeTriangles()`; `BuildStructure()` of a bottom level, `kCompactable`, into `built`.
8. `Cleanup`: every rock's `built` that still exists. `Setup`: the steps `"rocks"` and `"bottom levels"`.

@rules
the rocks as the README makes them | the checks read faces of the moon, of a rock 0 and of a rock 1 to the pixel.
the points and indices kept, with their addresses, for the life of the app | the shader reads them every frame (Step 15). Measured without the address usage: `Setup` fails at "rocks", "InvalidArgument: this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address" (run b17).
`MakeStructure` makes the buffer of exactly the size it is given | Step 19 makes the compacted copies with it. Measured with each copy on a buffer of the built size: all five stages pass (run b07), since here the two sizes are equal. On another GPU the bytes compaction should give back would stay taken: checked only by reading it.
the rocks built with `ALLOW_COMPACTION` | the query's structures "must have been built with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR" (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-accelerationStructures-03431`), and so must a compacting copy's source (`VUID-VkCopyAccelerationStructureInfoKHR-src-03411`). Measured without the flag: all five stages pass (run b01). The layer 1.4.357 reported neither rule, and this GPU answered the query and made the copies. Checked only by reading it.
`Cleanup` destroys every structure that still exists | each is a Vulkan handle the app made itself; Step 19 destroys some earlier, and sets their handles to null.

@checks No check of the picture reads this step yet: the picture is still empty space. Stage 4 runs the three builds.

@hint
Lesson 115's `BuildStructure` split in two: the part its code comments as 2, the buffer and the create, becomes
`MakeStructure`, which also asks for the address, so the part commented 5 [[moves]] there. `Common::Vertex3D`'s `position` is a `glm::vec3`. The trap: the
buffers of a rock must be members of the rock, not locals: the shader reads them long after the build.

@pseudo
MakeRocks: for k in 0, 1, 2:
    sphere = MakeSphere(1, kSlices[k], kStacks[k])
    points = each vertex's position * Lumps(position)
    rock.points  = HostBuffer(points, BUILD_INPUT_READ_ONLY | ADDRESS)
    rock.indices = HostBuffer(sphere.indices, the same usages)
    rock.pointsAddress, rock.indicesAddress = their DeviceAddress()
    rock.triangles = the indices' count / 3

MakeStructure(type, bytes, out):
    out.storage = a buffer of bytes, AS_STORAGE | ADDRESS, device-local
    vkCreateAccelerationStructureKHR(on it, size bytes, type) -> out.handle
    out.bytes = bytes; out.address = its device address

BuildStructure(type, geometry, primitives, flags, out):
    the sizes, with info.flags = flags
    MakeStructure(type, sizes.accelerationStructureSize, out)
    scratch, the build and its barrier: Lesson 115's

BuildRocks: for each rock: mesh, Validate, Describe;
    BuildStructure(BOTTOM_LEVEL, geometry, count, kCompactable, rock.built)

@mine

@seen The same picture: the rocks are built, and no record names them yet.

## Step 17 · The belt, and the picture {think}

@job
`Asteroids.hpp` and `Asteroids.cpp` again: the top level of the moon and the belt, over the rocks as they were built;
the picture, the set and the pipeline; and the trace in every frame in place of the clear. Four more steps of `Setup`:
`"top level"`, `"picture"`, `"set"` and `"pipeline"`. The push constants carry the camera, the four shares, all 0
until Step 18, and the six addresses. A record `MakeInstance` refuses is `InvalidArgument`.

@idea
1. **The moon, then the belt.** The moon first: rock 2's structure, scaled 0.9, tilted with the belt, custom index 3.
   Then 150 rocks, rock i of kind i % 3, its custom index its kind; five draws each from one `Common::CpuRandom` with
   its default seed, in the README's order: an angle round the belt, a distance from the middle, a height, a size and a
   turn. The turn is about an axis between straight up and the way out from the middle, so the rocks tumble in
   different directions.
2. **Over the originals, for now.** Each record names `built.address`, the structure as built. Step 19 will make the
   compacted copies and name them instead; this step makes a picture to see first.
3. **A set made once.** The picture and the top level never change: Lesson 115's pool and set, written once in
   `Setup`. No pushed descriptors here; App A pushed them because its frames are where its work is.
4. **128 bytes of push constants.** The `Frame` struct is the shader's block, member for member: a `glm::mat4`, a
   `glm::vec4` of the shares, then three `VkDeviceAddress`es of points and three of indices. The shares start at 0,
   so the orange bars are not drawn yet.

@figure apps

@plan
1. `Asteroids.hpp`: a struct `Frame`, public: `clipToWorld`, a `glm::mat4`; `kept`, a `glm::vec4`; `points` and
   `indices`, three `VkDeviceAddress` each. The functions `BuildBelt`, `MakePicture`, `MakeSet` and `MakePipeline`;
   the members `instances_`, `belt_`, `kept_` (a `glm::vec4`, all 0), and Lesson 115's picture, set layout, pool, set,
   pipeline and groups.
2. `Asteroids.cpp`: the camera's constants, `kEye` (0, 1.7, 5.6), `kFovY` `50.f`, `kNear` `1.f`, `kFar` `12.f`, and
   `kGroup`.
3. `BuildBelt`: `tilt`, `glm::rotate()` about x by `tilt_` turned into radians (`glm::radians()`: the option is in
   degrees, and `glm::rotate()` takes radians). A small function that adds a record: the
   transform's 16 floats, the custom index, `blas` the rock's `built.address`; `MakeInstance()`; refused, `Failed()`.
4. The moon: `tilt` times `glm::scale()` of `0.9f`, custom index `3u`, rock 2.
5. A `CpuRandom`; for i from 0 to `count_`: the five draws in the README's order; the centre; the transform `tilt`
   times `glm::translate()` times `glm::rotate()` by the turn about the README's axis times `glm::scale()`; custom
   index and rock both i modulo 3.
6. The records in a buffer 15 bytes larger than they are, at its first address that is a multiple of `16u`, as in
   App A's Step 11 (no offset to keep: nothing writes them again); the [[instances]]' geometry at that address;
   `BuildStructure()` of a top level, the records' count, `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`,
   into `belt_`.
7. `MakePicture`, `MakeSet` and `MakePipeline`: Lesson 115's, with `"Shaders/asteroids.comp"` and a range of
   the size of `Frame`, 128 bytes.
8. `ExecuteIteration`: a `Frame`: the inverse of the camera's matrix (`Common::Perspective()` of `kFovY` in radians,
   as in App A), `kept_`, each rock's two addresses; the picture
   to `GENERAL`, the pipeline, the set, `vkCmdPushConstants()` of the frame, the dispatch, the picture to
   `TRANSFER_SRC_OPTIMAL`; the blit in place of the clear. `Cleanup` and `Setup`: the top level and the four steps.

@rules
== The records
the moon first, then the rocks, the draws in the README's order | the checks read the moon and two rocks where those numbers put them.
custom index: 3 for the moon, the kind for a rock; the moon's bottom level rock 2's | Step 15's shader takes the material from the custom index and the rock from it.
the buffer 15 bytes larger, the records at its first address that is a multiple of 16 | as App A's Step 11. On your AMD RX 9070 XT this app's records' buffer was not at a multiple of 16.
== The push constants
`Frame` of the shader's members in the shader's order, 128 bytes; the range `sizeof(Frame)` | the block is read by its offsets: 0, 64, 80 and 104. Checked only by reading it.
each rock's own addresses at its own place | Measured with rock 0's points' address for all three: the moon and rock 1 shaded from other points, 3 of 5 (run b16).
the shares pushed from `kept_` | until Step 18 sets it, all four are 0, and no orange bar is drawn.

@checks

@hint
A lambda inside `BuildBelt` that takes the transform, the custom index and the rock, and pushes one record or returns
the failure, keeps the moon and the belt the same. `glm::scale(glm::mat4(1.f), glm::vec3{s})` scales by s on all three
axes. The trap: the moon's custom index is 3, but its mesh is rock 2's: two numbers, given separately.

@pseudo
BuildBelt:
    tilt = rotate(radians(tilt_), about x)
    add(place, customIndex, rock): desc = place's 16 floats, customIndex,
        blas = rocks_[rock].built.address; MakeInstance; refused: Failed
    add(tilt * scale(0.9), 3, 2)
    random = CpuRandom(); for i in 0 .. count_ - 1:
        angle, radius, height, size, turn = the five draws, in order
        at = (radius cos(angle), height, radius sin(angle))
        place = tilt * translate(at) * rotate(turn, normalize(at + up))
                * scale(size)
        add(place, i % 3, i % 3)
    instances_ = BufferBuilder: records' bytes + 15, ...; Build()
    address = AlignUp(its DeviceAddress(), 16); Write records there
    BuildStructure(TOP_LEVEL, the instances, records' count,
                   PREFER_FAST_TRACE, belt_)

ExecuteIteration(frame):
    constants = {inverse(Perspective(radians(50), aspect, 1, 12)
                         * LookAt(kEye, 0)),
                 kept_, the rocks' points' addresses, their indices'}
    picture -> GENERAL; Bind; the set; vkCmdPushConstants(constants)
    vkCmdDispatch; picture -> TRANSFER_SRC; the blit; target -> final

@mine

@seen The moon and the belt, lit face by face, and the panel with its four grey bars. Every check passes but one: the foot of the fourth orange bar, since every share is still 0 and no orange bar is drawn.

## Step 18 · How small they could be: a query {think}

@job
`Asteroids.hpp` and `Asteroids.cpp` again: one more step of `Setup`, `"compacted sizes"`, between the bottom levels and
the top level, done by `AskCompactedSizes`. A pool of three queries; one submit that resets them and writes the three
rocks' compacted sizes into them; the results read back with their availability; the pool destroyed; each size kept,
logged beside the built size, and the four shares the bars show worked out. A query that has no answer, or answers 0,
ends `Setup` with `VulkanCallFailed`, and so does a failed read; a failed submit comes back as its error.

@idea
1. **Only the device knows, and only after the build.** How small a built structure could be is a property of the
   structure the device made, so it is asked as a query, written by a command on the GPU timeline, like Lesson 80's
   timestamps and Lesson 81's counts: `vkCmdWriteAccelerationStructuresPropertiesKHR` of the type
   `VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR`, into a pool of that type.
2. **Reset first.** A query must be unavailable when it is written, and a new pool's queries are in no known state
   until they are reset, as Lesson 81's `Reset` resets its pools before a query is begun ([Lesson 81](lesson:81#step-10), Step 10). `vkCmdResetQueryPool` of the three, in the
   same command buffer, before the write.
3. **One command, three structures.** The command takes an array of structures and writes query `firstQuery + k` for
   structure k: queries 0, 1, 2 for rocks 0, 1, 2. The builds' barrier, from their writes to the build stage's reads,
   covers this command: the specification lets its reads of the structures be synchronized with the build stage (or
   with synchronization2's copy stage), and the builds' barrier names the build stage.
4. **Read as Lesson 81 reads.** `vkGetQueryPoolResults` with `VK_QUERY_RESULT_64_BIT`, since a size is a
   `VkDeviceSize`, and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`: after each query's value, "directly after", its
   availability. Two 64-bit words a query, so the stride is 16 bytes ([Lesson 81](lesson:81#step-10), Step 10). No wait
   is asked: `ImmediateSubmit` has already waited for the command, and an answer not available is a failure to report,
   not something to wait for. The figure is the six words.
5. **The shares.** Each rock's compacted size over its built size, and the three compacted sizes added up over the
   three built sizes added up: the four numbers the bars draw.

@figure results

@plan
1. `Asteroids.hpp`: the function `AskCompactedSizes`; the member `compactedBytes_`, an array of three `VkDeviceSize`.
2. `Asteroids.cpp`, `AskCompactedSizes`: `Require()` of `"vkCmdWriteAccelerationStructuresPropertiesKHR"` from
   `Functions()`.
3. A `VkQueryPoolCreateInfo` of `VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR`, 3 queries;
   `vkCreateQueryPool()` through `Core::Call()` of the call's name and a lambda that makes the call.
4. An array of the three rocks' `built.handle`s. `ImmediateSubmit()`: `vkCmdResetQueryPool()` of queries 0 to 2, then
   `vkCmdWriteAccelerationStructuresPropertiesKHR()` of the three structures, that type, the pool, from query 0.
5. If the submit succeeded, `vkGetQueryPoolResults()` of the three queries into an array of three pairs of `uint64_t`,
   its size, a stride of one pair, the flags `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`.
6. `vkDestroyQueryPool()`, whatever happened. A failed submit returns its error; a read that is not `VK_SUCCESS` returns
   `Failed()` with `VulkanCallFailed`.
7. For each rock: an availability of 0, or a size of 0, returns `Failed()` with `VulkanCallFailed`, "rock K's
   compacted size did not come back"; else the size into `compactedBytes_`.
8. Log each rock's triangles, built bytes and compacted bytes; `kept_`'s four shares. `Setup`: the step
   `"compacted sizes"` before `"top level"`.

@rules
== The pool and the command
a pool of the compacted-size type, and the command of the same type | the type says what is written. Measured with the serialization-size type: all five stages pass (run b13). Each size came back 56 bytes larger than built, so each orange bar stands one pixel taller than its grey one, which no check reads. Checked only by reading it.
the queries reset before they are written, in the same command buffer | "The queries identified by queryPool and firstQuery must be unavailable" (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-queryPool-02494`). Measured without the reset: the layer reported that rule, `ImmediateSubmit` returned `ValidationFailed`, and `Setup` fails at "compacted sizes" (run b09).
all three structures in one command, count 3, from query 0 | query k holds rock k's size. Measured with a count of 1: queries 1 and 2 were never written, and `Setup` fails with "rock 1's compacted size did not come back" (run b14).
== The read
`VK_QUERY_RESULT_64_BIT` | a size is a `VkDeviceSize`; without the flag each value is 32 bits. Measured without it: "rock 0's compacted size did not come back" (run b11). Why, from how the specification lays the results out (the run did not print the words): each value is then written as 32 bits, its availability in the 4 bytes after it, and the 64-bit word the app reads as the availability is never written and stays 0.
`VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`, and a stride of 16 bytes: each value, then its availability | Lesson 81, Step 10. Measured with a stride of 8: the layer reported `VUID-vkGetQueryPoolResults-stride-08993`, and "rock 2's compacted size did not come back" (run b10). Measured without the availability flag: "rock 0's compacted size did not come back" (run b12). Why, again worked out and not printed by the run: nothing is then written where the app reads the availability, and the array began as zeros.
no wait asked | `ImmediateSubmit` waited for the command (Lesson 15, Step 16). Checked only by reading it: no run here asked the wait.
the pool destroyed on every path | it is a Vulkan handle the app made, and a handle never destroyed is a leak. Not measured here for a query pool: Lesson 115, Step 11 measured the layer's report of the leak for structures. Checked only by reading it.

@checks

@hint
`vkCreateQueryPool`, `vkCmdResetQueryPool`, `vkGetQueryPoolResults` and `vkDestroyQueryPool` are core Vulkan, called
directly; only the write is the extension's, through `Functions()`. `uint64_t results[3][2]` is three pairs: its
`sizeof` is the whole array's, and `sizeof(results[0])` is one pair's, the stride. The trap: the command takes the
structures as an array and a count, not one at a time.

@pseudo
AskCompactedSizes:
    Functions().Require("vkCmdWriteAccelerationStructuresPropertiesKHR")
    pool = vkCreateQueryPool(type COMPACTED_SIZE, 3 queries)
    structures = {rocks_[0].built.handle, [1], [2]}
    asked = ImmediateSubmit: vkCmdResetQueryPool(pool, 0, 3)
        writeProperties(3, structures, COMPACTED_SIZE, pool, 0)
    if asked: read = vkGetQueryPoolResults(pool, 0, 3, results, stride 16,
                                         64_BIT | WITH_AVAILABILITY)
    vkDestroyQueryPool(pool)
    asked failed: return it; read not VK_SUCCESS: Failed(VulkanCallFailed)
    for k: results[k] = {size, available}; 0 in either:
           Failed(VulkanCallFailed, "rock k's compacted size did not ...")
        compactedBytes_[k] = size; log it beside built.bytes
    kept_ = each compacted / built, and the sums' share

@mine

@seen All five stages. The orange bars stand as tall as the grey ones: on the course's GPU every compacted size is exactly the built size. The app's log has the three sizes:

@terminal renders/appvariants.out 20-22

## Step 19 · The compacted copies, and the originals freed {think}

@job
`Asteroids.hpp` and `Asteroids.cpp` again: one more step of `Setup`, `"compaction"`, between the compacted sizes and
the top level, done by `Compact`. For each rock, a structure of exactly its compacted size; one submit of the three
copies in compact mode, with a barrier after them; then the originals destroyed and their buffers freed, and the
memory before and after logged. The top level's records now name the compacted copies. A failed buffer, structure or
submit comes back as its error.

@idea
1. **The copy is the compaction.** The query only said how small a structure can be. `vkCmdCopyAccelerationStructureKHR`
   with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR` writes the structure, compacted, into one made of that
   size: `MakeStructure` of the compacted bytes (Step 16).
2. **A barrier after the copies.** The top level's build reads every bottom level it names, and the shader reads them
   through it: the copies' writes must be visible to the build stage's and the compute shader's reads, as a build's
   are (Lesson 115, Step 11). The specification lets a copy's accesses be synchronized with the build stage (or with
   synchronization2's copy stage); the barrier uses the build stage.
3. **Then free the originals.** That is what the compaction was for: after the copies, the originals are destroyed
   with `vkDestroyAccelerationStructureKHR` and their buffers freed, and only the copies hold memory. The log says how
   many bytes of buffers the rocks' structures took before and after: Lesson 118's topic, a structure's memory, by
   hand.
4. **The top level names the copies.** Its records take each rock's `compacted.address`; it is built after the
   compaction, so `"compaction"` goes before `"top level"` in `Setup`. A record naming a destroyed structure would be
   an address of freed memory.
5. **On the course's GPU, the same bytes.** The copies are as large as the originals (Step 4 found that for the grid),
   and they trace the same picture. On another GPU the copies may be smaller and the orange bars shorter, with the
   picture the same: not measured, since only this GPU was run.

@figure compact

@plan
1. `Asteroids.hpp`: the function `Compact`; in `Rock`, one more `Structure`, `compacted`.
2. `Asteroids.cpp`, `Compact`: `Require()` of `"vkCmdCopyAccelerationStructureKHR"`.
3. For each rock, `MakeStructure()` of a bottom level, its `compactedBytes_`, into `compacted`.
4. `ImmediateSubmit()`: for each rock, a `VkCopyAccelerationStructureInfoKHR` from `built.handle` to `compacted.handle`,
   mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`, and `vkCmdCopyAccelerationStructureKHR()`; then the builds'
   barrier, from the build stage's acceleration-structure writes to the build and compute stages' reads.
5. For each rock: add its two buffers' `Size()`s to the bytes before and after; `vkDestroyAccelerationStructureKHR()`
   of `built.handle`, the handle set to null, `built.storage` reset. Log the two sums.
6. `BuildBelt`: `blas` is now the rock's `compacted.address`. `Cleanup`: each rock's `compacted` too. `Setup`: the
   step `"compaction"` before `"top level"`.

@rules
the copies in mode `COMPACT`, into structures of the compacted size | the copy is the compaction. Measured in mode `CLONE`: all five stages pass (run b03): a clone into a structure as large as its source is valid, and here the compacted size is the built size. Measured on buffers of the built size: the same (run b07). On another GPU both would keep the bytes compaction gives back: checked only by reading it.
the copies recorded | Measured with the copies not recorded: the compacted structures were never written, and tracing them crashed the app, exit code 139 (run b02).
a barrier after the copies | Measured without it: all five stages pass, and synchronization validation said nothing (run b06): the submit was waited for before the top level's build. The barrier is what makes the copies' writes visible to it: checked only by reading it.
the originals destroyed after the copies, not before | Measured with the originals destroyed first: the layer reported the copies' source as a destroyed handle (`VUID-VkCopyAccelerationStructureInfoKHR-src-parameter`), FRG's messenger let the copy go on to the driver (Step 6), and the app crashed there, exit code 139 (run b05).
the originals destroyed, their buffers freed | the point of compacting. Measured with the originals kept: all five stages pass (run b08), and the log is the same, since its sums count the buffers made. The memory compaction is for stays taken: checked only by reading it.
the top level built over the compacted copies, after the compaction | Measured with the records naming the originals, destroyed by then: the app crashed, exit code 139 (run b04).

@checks

@hint
`rock.built.storage.reset()` frees the buffer: it is an `std::optional`, and the buffer's destructor gives the memory
back. Set the handle to `VK_NULL_HANDLE` after destroying it, so that `Cleanup` does not destroy it again. The trap:
the order in `Setup`. The top level must come after the compaction, and must name the copies.

@pseudo
Compact:
    Functions().Require("vkCmdCopyAccelerationStructureKHR")
    for k: MakeStructure(BOTTOM_LEVEL, compactedBytes_[k],
                         rocks_[k].compacted)
    ImmediateSubmit: for each rock:
        copyAs({src rock.built.handle, dst rock.compacted.handle,
                mode COMPACT})
        then the builds' barrier
    for each rock: before += built's buffer size; after += compacted's
        destroy rock.built.handle; handle = null; storage reset
    log "the rocks' structures: " before " bytes of buffers before
         compaction, " after " after"

BuildBelt: blas = rocks_[rock].compacted.address

@mine

@seen App B is done: all five stages, 5 of 5. The picture is Step 18's: here the copies are as large as the originals and trace the same. The log's last line:

@terminal renders/appvariants.out 23-23

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 116
RunApps.bat 116
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). This machine has not run it on Windows or
on a hardware GPU, and no window was opened: this machine has no display, and neither app was run on the window path
here. On a hardware GPU App B's orange bars may be shorter than here, and its log's compacted sizes smaller: read
them against Step 4. The checks of the bars hold wherever a compacted size is between 3 and 108 hundredths of the size
as built, which the specification does not promise and only this GPU showed; the colours the other checks read are this GPU's, within
their tolerances, and were not measured anywhere else.

On your AMD RX 9070 XT, on 23 November, an earlier version of the course's reference apps was run through `RunApps.bat`: each stopped in
`Setup` at "top level" with "NotSupported: the [[instances]]' address is not a multiple of 16", because its records'
buffer was not at a multiple of 16 (Step 11). The version here, with the records at the buffer's first multiple of 16,
has not run there.
Here the records always land at offset 0 in their buffer. A run here forced them 16 bytes in, in all six apps of
Lessons 115 to 117, and every app built, ran and passed every check of its spec ([Lesson 115](lesson:115), `lessons/renders/115/offset16.out`). In the same run, two apps that then wrote their
records each frame at offset 0 crashed, exit code 139: a wrong offset does show. No GPU has yet given this version a
non-zero offset of its own. So run both there again. Run the course's reference apps as before, with
`VerifyWindows.bat --references` and the folder of the maintainer references: its test 22 is the run that failed. Run
your own apps with `RunApps.bat 116`.

Then play. App A: `--wind 1` carries each blade's tip, at the gust's crest, as far to the side as the blade is tall, 45 degrees
from upright (worked out from `ShapeBlades`; not run here), `--wind 0` stands it still, and
`--frames 48 --capture_frame 12` shows the gust a quarter of a sway in. App B: `--count 300 --tilt 30` crowds the
belt and leans it. In App A each frame changes only the inputs of the two updates; in App B nothing changes after
`Setup` at all, and every frame traces the same compacted structures.

@box At work
A renderer refits the bottom levels of meshes that deform, skinned characters and cloth, each frame, and updates the
top level for everything that [[moves]]. An update keeps the tree that was built for the old positions, which may suit
the new ones less well, so deforming meshes are also rebuilt now and then, a few each frame. Structures that never
change are built once, compacted where the GPU reclaims anything, and the uncompacted copies freed. This is common
practice, not measured here: the lesson measured pictures and sizes on the course's GPU, not tracing times.
@end

# Where this shows up next

- [Lesson 117](lesson:117) is why build cost dominates.
- [Lesson 118](lesson:118) writes the framework's builder, and its memory for structures, which both apps did by hand.
