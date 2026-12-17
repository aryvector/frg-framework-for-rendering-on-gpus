lesson: 120
title: Ray generation and miss
emoji: 🌅
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 119, about ten minutes. A colleague's groups all name stage 0. Before you open a hint, say what a
`uint32_t` field holds after `Group g{}`.

@fixit 119a

# Before you start

@outcome
Two apps of yours that trace rays through a ray tracing pipeline, on your framework, and `RunApps` checks both. App A
is a plain at sundown: a ray generation shader sends one ray through each pixel, a miss shader paints the sky and the
sun's disc wherever a ray meets nothing, and a closest-hit shader colours the sand and five standing stones and asks a
shadow ray, which has a miss shader of its own, whether the sun is seen. App B is the camera itself: a ring of pillars
seen from its middle through two lenses side by side, a pinhole and a fisheye, both of them ray generation shaders.
Measured first, on the course's GPU, with a small program in plain Vulkan: the frame four such shaders make, then the
camera's rays changed two ways and the shadow ray two ways.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The four shaders {background}

Part 1 measures with a small program of its own, in plain Vulkan: a camera, a sky and three arrows, drawn by four
shaders. What each one does:

- `shader.rgen`, **ray generation**: for each launch [[id]], the pixel's centre in -1 to 1, a direction through it from a
  camera at z 2 with a 60-degree field of [[view]], and one `traceRayEXT` with miss index 0; the payload it gets back, a
  colour, goes into the frame.
- `sky.rmiss`, **miss 0**: the colour of the sky in the ray's direction, warm looking down, blue looking up.
- `hit.rchit`, **closest hit**: the [[instance]]'s colour, and a **shadow ray** toward a light at (1, 1, 2), with flags
  that end it at the first hit and skip its closest hit, and miss index 1. Shadowed, the colour is 35 per cent.
- `shadow.rmiss`, **miss 1**: the light is visible, `lit = 1`.

The pipeline has two miss records, and a ray picks one by its **miss index**: the record at the miss region's address
plus its stride times the index. The camera's rays use 0, the shadow rays 1.

What the shaders share is fixed by the program's set and by one another: which set and binding holds the frame and
the scene, and at which location each ray's **payload** sits, the variable a ray carries out and back. That much is a
contract, and each of this lesson's two apps has one like it, given in its README. A shader that traces declares its
payload `rayPayloadEXT`; the shader the ray then runs declares it `rayPayloadInEXT`:

```
shader.rgen   layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
              layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadEXT vec3 colour;
sky.rmiss     layout(location = 0) rayPayloadInEXT vec3 colour;
hit.rchit     layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadInEXT vec3 colour;
              layout(location = 1) rayPayloadEXT float lit;
shadow.rmiss  layout(location = 1) rayPayloadInEXT float lit;
```

@figure camera

## Step 2 · Measured: the frame the four shaders make {background}

Lesson 114's three arrows and one thing more, a **blocker**: a small square at z 1.5, out of the camera's [[view]], between
the tip of the blue arrow and the light. The three arrows lie in the plane z = 0 and the light is above them, so without
the blocker nothing could stand between an arrow and the light, and no shadow ray would ever meet anything. The arrows
are stored in the top level as custom indices 2, 0, 1, not in the order of their numbers, so that a shader reading an
[[instance]]'s place in place of its custom index would show it. Then the four shaders, four groups, and a binding
table whose miss region holds two records (`renders/measure120.cpp`, run by `renders/make.sh` on lavapipe (llvmpipe,
a software GPU; Vulkan 1.4.318) with validation layer 1.4.357; everything it printed is in `renders/make.out`). The
program's messenger takes the layer's errors, keeps each one and returns `VK_FALSE`, so a call the layer reports goes
on all the same: "layer: nothing" under a case means the layer reported no error in it. The first line's "four shaders" are Step 1's four:

@terminal renders/make.out 1-8

@image 120-right.png The frame, four times as large: the arrows against the sky, and the blue arrow's tip in the blocker's shadow.

243 arrow pixels fully lit, and 33 of the blue arrow's at 35 per cent, rgb(18, 36, 80) at (30, 45): their shadow rays
met the blocker. The sky runs from blue at the top row to warm at the bottom.

## Step 3 · Measured: the camera's rays changed {background}

@terminal renders/make.out 9-18

@image 120-corner.png,120-unflipped.png Left: rays through the pixels' corners. Right: launch y not flipped.

Through the corners, the picture [[moves]] half a pixel, and 3,031 of 4,096 pixels change, the sky's gradient included.
Not flipped, launch y runs down the image as world y runs up, and the picture is upside down: 4,090 pixels. The layer
said nothing: each ray is a valid ray.

## Step 4 · Measured: the shadow ray changed {background}

@figure table

@terminal renders/make.out 19-29

@image 120-missindex.png The shadow ray sent to miss index 0: the sky shader ran for it, and every lit arrow pixel came out darker.

Sent to miss index 0, the shadow ray ran the sky shader, which writes a `vec3` into the payload the ray carries; the
shadow ray's payload is one float. All 243 lit arrow pixels came out at 57 to 66 per cent, and the layer said
nothing; the 33 in the blocker's shadow did not change, since their shadow rays met the blocker and no miss shader ran. The specification forbids it: "The ray payload for a shader invoked by a ray tracing command must
be the same structure for all shader stages using the payload for that ray, and must be declared in the shader even if
it is not referenced." (Vulkan-Docs 1.4.357, Shader Interfaces). Three floats where the ray has one breaks that rule,
and what follows is this GPU's answer, not a rule of Vulkan's.

Starting at distance 0 instead of 0.001, the shadow ray changed nothing here: not one of the 243 lit pixels darkened, so
no shadow ray reported a hit on the arrow it starts from, and the 33 in shadow stayed in shadow. That is this GPU's
answer for a ray that starts exactly on a [[surface]]; another GPU may report that hit and shadow the arrow by its own
[[surface]]. The program's closest-hit shader starts the ray at 0.001, off the [[surface]] it leaves.
## Step 5 · Two apps: stones at sundown, and two lenses {background}

Steps 1 to 4 measured a ray tracing pipeline with a program in plain Vulkan. Now two apps of yours each build one on
your framework: the acceleration structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`, the pipeline
with Lesson 119's `RtPipelineBuilder`, and the shader binding table laid out by hand, as Step 2's program lays it out.
The framework's own table comes in Lesson 123; after doing it yourself twice, you will know what it does, byte for
byte. Each app traces with `vkCmdTraceRaysKHR`, one ray for each pixel, into an image of its own, and blits that onto
the target: with a window, the target is a swapchain's image, `B8G8R8A8_UNORM`, made without storage usage
([Lesson 37](lesson:37#step-16), Step 16).

**App A, stones at sundown.** A plain of sand, 4,000 across, and five standing stones on it, the sun setting behind
them, 4 degrees above the horizon and 12 to the right. Every ray from the camera that meets nothing runs the sky's
miss shader, miss index 0, which reads the ray's direction twice: how high it points, for the blend from a warm
horizon to a deep blue zenith, and how far it is from the sun's direction, for the sun's disc, 2.2 degrees in
radius, and a glow around it. Every ray that meets the sand or a stone runs the closest-hit shader: the material by the
[[instance]]'s custom index, then a shadow ray from the point hit towards the sun, with miss index 1. If that ray meets
nothing, its own miss shader writes 1, the sun is seen; if it meets a stone, no shader writes at all, and the 0 the
closest-hit shader wrote before tracing stays: in shadow. The stones' shadows reach towards the camera, and the faces
the camera sees are in their own shadow, lit by the sky alone. Every shader works in light; the ray generation shader
stores each pixel encoded by the sRGB curve ([Lesson 46](lesson:46#step-2), Step 2), so the dark faces are where a
shortcut for the curve would show.

@figure sky

**App B, two lenses.** A ring of eight coloured pillars, 5 from its middle, on a floor of squares a metre across, and
the camera in the middle, turned 20 degrees to the right. The picture is two [[views]] side by side, each 384 by 384, and
the ray generation shader is both cameras. On the left a pinhole, 70 degrees across: a pixel's ray goes through a flat
screen one unit in front of the eye, so straight lines stay straight, and nothing at 90 degrees or more from the centre
can ever be seen. On the right a fisheye, 200 degrees across: a pixel's ray turns from the [[view]]'s centre by an angle in
proportion to the pixel's distance from the circle's centre, so the fisheye sees directions beside the camera and a
little behind it, as far as 100 degrees from the [[view]]'s centre: here the pillars 65 degrees to the left and 70 to the
right, which the pinhole cannot see; the next two, at 110 and 115 degrees, are outside its circle, and with
`--fisheye_fov 360` (Step 18) all eight are in it. It bends every straight line that does not pass through its centre. Outside its circle no direction belongs
to a pixel, and no ray is traced. Where the camera stands, where it looks and how wide each lens sees is a uniform
block, written once from the app's options and read by the ray generation shader through the set.

@figure lenses

@image 120-reference-a.png,120-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 360, and App B, 768 by 384.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`;
`renders/appvariants.out` has what `RunApps` printed for each, without the "Why this matters" and "Hint" paragraphs
under a failed check, then the first ten lines of the app's log that name an error, a warning or the validation
layer, the log's last five lines where the app failed, the app's own log lines and the VUIDs the layer named; the GPU is lavapipe, the validation layer 1.4.357). The framework's messenger reports what the layer
says and returns `VK_FALSE`: the call goes on, and the run fails at its end, at stage 4, on the count of errors. A run named a.. changes
App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 120 | the sky reads the direction as traced, not normalised | stage 3 | "The sky makes the ray's direction a unit vector" |
| a29 | 120 | the angle's cosine from the distance between the directions | stage 3 | "The sun is found by its angle to the ray" |
| a28 | 120 | the sky's miss shader at `#version 450` | stage 3 | "ray tracing shaders require non-es profile with version 460 or above" |
| a02 | 120 | the disc where the dot product is less than the cosine | stage 5, 3 of 7 | the whole sky the sun's colour |
| a03 | 120 | the disc's radius given as 2.2, degrees | stage 5, 6 of 7 | no disc |
| a04 | 120 | the blend weight without its square root | stage 5, 4 of 7 | the sky's three checks |
| a05 | 120 | the horizon's and the zenith's colours the other way round | stage 5, 4 of 7 | the sky's three checks |
| a13 | 120 | the camera's direction not normalised | passes, 7 of 7 | none: the sky normalises again |
| a06 | 120 | the shadow ray sent to miss index 0 | stage 5, 6 of 7 | the sand in the sun darker |
| a07 | 120 | the shadow miss shader writes nothing | stage 5, 6 of 7 | the sand in the sun in shadow |
| a08 | 120 | `sunSeen` not set before the shadow ray | stage 5, 5 of 7 | the shadow and the stone's face lit |
| a09 | 120 | the shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT` | stage 5, 5 of 7 | the shadow and the stone's face lit |
| a10 | 120 | the shadow ray without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 7 of 7 | none |
| a11 | 120 | the shadow ray from distance 0 | stage 5, 6 of 7 | the sand in the sun in shadow |
| a12 | 120 | the shadow ray away from the sun | stage 5, 6 of 7 | the stone's shadow lit |
| a22 | 120 | the shadow miss's record left empty | stage 5, 6 of 7 | the sand in the sun in shadow |
| a23 | 120 | the miss region's size one record, not two | passes, 7 of 7 | none |
| a24 | 120 | the table at the buffer's own address, not [[moved]] up to 32 | passes, 7 of 7 | none |
| a25 | 120 | the ray generation region two records long, its stride one | stage 4 | "pRaygenShaderBindingTable->size (64) is not equal to stride (32)" |
| a26 | 120 | the device without `rayTracingPipeline` | stage 4 | the shaders' modules and the pipeline reported |
| a27 | 120 | the device without `ComputeOperations()` | passes, 7 of 7 | none |
| a30 | 114 | each stone [[moved]] first and turned after | stage 5, 5 of 7 | the shadow and the face: sand |
| a14 | 119 | the two miss groups added the other way round | stage 5, 2 of 7 | the sky pure red |
| a15 | 119 | the pipeline without the set's [[layout]] | stage 4 | "the binding was not declared", then a crash |
| a16 | 119 | recursion depth 1 | passes, 7 of 7 | none |
| a17 | 119 | the closest-hit stage in a general group | stage 4, exit code 1 | the builder's own sentence |
| a18 | 46 | the light stored as it is | stage 5, 0 of 7 | every check of the picture |
| a19 | 46 | the power 1/2.2 in place of the curve | stage 5, 5 of 7 | the two checks near black |
| a20 | 46 | decoded, not encoded | stage 5, 0 of 7 | every check of the picture |
| a21 | 46 | the picture made `R8G8B8A8_SRGB` | stage 4 | no storage for that format, then a crash |
| b15 | 120 | the fisheye by the tangent, no sine or cosine | stage 3 | both of the shader's checks |
| b01 | 120 | the rays through the pixels' corners | passes, 7 of 7 | none |
| b02 | 120 | the pinhole's y not turned over | stage 5, 6 of 7 | the floor near the feet: sky |
| b07 | 120 | the pinhole's direction not normalised | passes, 7 of 7 | none |
| b03 | 120 | the fisheye's whole angle in the block, not half | stage 5, 4 of 7 | the three fisheye checks off the centre |
| b04 | 120 | no test of the circle | stage 5, 6 of 7 | the corner: sky |
| b05 | 120 | the fisheye's y not turned over | stage 5, 6 of 7 | below the centre: sky |
| b06 | 120 | the fisheye's sine and cosine the other way round | stage 5, 4 of 7 | the three fisheye checks off the centre |
| b08 | 30 | the C++ block with its four `vec3`s first | stage 5, 3 of 7 | every pillar check |
| b09 | 30 | the block's binding for the miss stage | stage 4 | the binding's stage flags reported |
| b10 | 30 | the block's binding a storage buffer | stage 4, exit code 1 | the allocator's own sentence |
| b11 | 30 | the pool without a uniform buffer | stage 4, exit code 1 | the allocator's own sentence |
| b12 | 30 | the block's buffer with storage usage | stage 4 | the write reported |
| b13 | 115 | the pillar's colour by its instance [[id]] | stage 5, 3 of 7 | every pillar check |
| b14 | 115 | each pillar's custom index its place | stage 5, 3 of 7 | every pillar check |

The lessons are those each mistake belongs to: this lesson's (120), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Eight mistakes pass, each for a reason measured and said
where the code is written: the camera's direction not normalised, in both apps (a13, b07: the sky normalises, and a
hit's distance is counted in lengths of the direction, Steps 10 and 16); the ray through the pixel's corner (b01: half
a pixel [[moves]] no pixel a check reads, Step 16); the shadow ray without its first-hit flag (a10: the same answer, a
longer walk, Step 13); the miss region one record long and the table not [[moved]] up to 32 (a23, a24: this GPU read past
the region; and the layer reported nothing about the buffer's own address, from which its being a multiple of 32
already is inferred, since no run prints the address, Steps 13 and 11); no `ComputeOperations()` (a27: one queue
family, Step 8); and recursion depth 1 (a16: this GPU traced deeper than it was told, Step 13).

Four of the runs that fail show this GPU's answers to what Vulkan leaves undefined, and another GPU may answer
otherwise: a payload of the wrong type (a06, a09, a14), a payload never set (a08), and shaders run deeper than the
pipeline's recursion depth (a09, Step 13). The shadow ray from distance 0 shows another: here it met the plain it
leaves (a11), where Step 4's program measured rays that left an arrow without a hit.

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/120a/Source/` (new) | `main.cpp`, `Sunset.hpp`, `Sunset.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/surface.rchit` | 8 to 13 |
| `Apps/120b/Source/` (new) | `main.cpp`, `Lens.hpp`, `Lens.cpp`, `Shaders/lens.rgen`, `Shaders/sky.rmiss`, `Shaders/scene.rchit` | 14 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Both READMEs give their shaders' declarations and constants: the sets, bindings, payload
locations and types are the contract between the shaders and the app, and between one shader and the next, and the
checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an
object of the framework's, which gives back what it holds when the app is destroyed. Each app also uses two older
lessons, where it needs them:

- App A uses [Lesson 119](lesson:119) (`RtPipelineBuilder`: four stages, four groups added in the order the binding
  table names them, a recursion depth of 2 for the shadow ray, and the set's [[layout]]) and [Lesson 46](lesson:46) (the
  sRGB curve, which the ray generation shader applies to the light before it stores it).
- App B uses [Lesson 30](lesson:30) (a set layout whose third binding is the camera's uniform block, for the ray
  generation stage, and a pool that holds one of each kind) and [Lesson 115](lesson:115) (each pillar's colour by its
  [[instance]]'s custom index, the pillars stored in the top level in another order).

`RunApps 120` runs both apps, App A and then App B, each through the five stages; `RunApps 120a` runs only App A. Run
`RunApps.bat 120a` (Linux: `./RunApps.sh 120a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Sunset.hpp` and `Sunset.cpp`. The class
`Apps::Sunset` makes a device that can build acceleration structures and run a ray tracing pipeline, and each frame
clears the whole target to the horizon's colour and leaves it in the layout the framework expects. Its input is the
command line, which the framework reads; its result, a captured frame of one colour. A GPU without one of the three
extensions or the three features is not chosen, and a device that cannot be made comes back from `Setup` as an error,
which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Three extensions.** `VK_KHR_acceleration_structure` brings the structures and their builds;
   `VK_KHR_ray_tracing_pipeline` brings the pipeline, its groups' [[handles]] and the trace; and the first requires
   `VK_KHR_deferred_host_operations` to be enabled with it. `RequireExtension` of a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) asks for each. Lesson 115's apps asked for `VK_KHR_ray_query` in place of
   the second: a ray query is traced from any shader, a ray tracing pipeline's rays only from its own stages.
3. **Three features.** An extension enabled is not its feature on: `accelerationStructure` and `rayTracingPipeline`
   are each a member of a feature structure of their extension, and `Require` asks for a member by its name. The third
   is Vulkan 1.2's `bufferDeviceAddress`: everything a build reads, and the binding table a trace reads, is named by a
   device address.
4. **A queue that computes.** A trace is recorded into a command buffer whose pool "must support
   VK_QUEUE_COMPUTE_BIT operations" (`VUID-vkCmdTraceRaysKHR-commandBuffer-cmdpool`, Vulkan-Docs 1.4.357):
   `ComputeOperations()` asks for a queue family that can.
5. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   the horizon's colour, and it goes on to its `FinalLayout()`, the layout the framework captures it from. One command
   buffer, begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Sunset.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Sunset`.
2. `Sunset.hpp`: the class `Sunset`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Sunset.cpp`: the constructor passes the name `"Sunset"` and a one-line brief to `App`.
4. In an unnamed namespace, a constant `kHorizon`, a `VkClearColorValue` of `1.00f`, `0.42f`, `0.12f` and `1.f`: the
   sky's horizon colour in light, until the rays draw (Step 11).
5. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; `Require()` of
   `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayTracingPipeline` of
   `VkPhysicalDeviceRayTracingPipelineFeaturesKHR` and `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`;
   return `CreateDevice()` given that set, moved in.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `kHorizon`, over its one level and
   one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Sunset`, derived from `FRG::Framework::App`, in `Source/Sunset.hpp` and `Source/Sunset.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions required: `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`, `VK_KHR_ray_tracing_pipeline` | the first and the third are what the app uses; the second is required by the first, and "All required device extensions for each extension in the VkDeviceCreateInfo::ppEnabledExtensionNames list must also be present in that list" (`VUID-vkCreateDevice-ppEnabledExtensionNames-01387`), which [Lesson 115](lesson:115#step-6) measured (its run a10).
the feature `rayTracingPipeline` required | an extension enabled is not its feature on. Measured without it: the layer reported each of the four ray tracing shaders' modules, "SPIR-V Capability RayTracingKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)", and the pipeline, "the rayTracingPipeline feature was not enabled". The framework's messenger lets a reported call go on (it returns `VK_FALSE`): the app ran to its capture, and stage 4 failed at the end, "The validation layer reported 5 error(s)", exit code 1 (run a26).
the features `accelerationStructure` and `bufferDeviceAddress` required | the builds and the addresses: Lesson 115 measured each left out, and stage 4 stopped (its runs a08 and a11).
`ComputeOperations()` | the trace's pool "must support VK_QUEUE_COMPUTE_BIT operations" (`VUID-vkCmdTraceRaysKHR-commandBuffer-cmdpool`). The course's GPU has one queue family, which can: measured without it, all five stages passed (run a27). Checked only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()`; one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework reads the target from that layout after the frame. Once per frame, the header's rule (`Framework/App.hpp`): a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller. Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.

@checks Stage 3 first looks for `Source/Shaders/sky.rmiss`, which Step 10 writes: no check is read until then.

@hint
Lesson 115's apps started the same way, with a ray query in place of the pipeline. `Require` takes a pointer to a
member, `&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline`, and every setter of the set returns the
set, so the seven calls chain. A `VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one
layer, is "the whole target". The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then
`std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Sunset>(argc, argv)

Sunset(): App("Sunset", "Standing stones at sundown: ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray tracing pipeline)
                  .Require(accelerationStructure)
                  .Require(rayTracingPipeline)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kHorizon,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The plain and the stones {think}

@job
`Sunset.hpp` and `Sunset.cpp` again: one more step of `Setup`, `"scene"`, which builds what the rays will meet. Two
bottom levels, the plain's square and a stone's cube, and one top level of six [[instances]]: the plain, 4,000 across,
and the five stones of the README's table, each sized, turned and stood on the plain, with the custom index the
closest-hit shader will read as its material, 0 for the sand and 1 for stone. Logged:
`the plain and 5 stones: a top level of N bytes`. A build or a record that fails comes back from `Setup` as its error.

@idea
1. **A bottom level in one call.** [Lesson 118](lesson:118#step-10)'s `BuildBottomLevel` (Step 10) asks the sizes,
   makes the structure's buffer and its scratch, records the build through `SetupPool()`, waits, and gives the
   structure, an `AccelerationStructure` that owns its buffer, or an error. What it is given is the geometry:
   [Lesson 114](lesson:114#step-8)'s `DescribeTriangles` (Step 8) of a `TriangleMeshDesc`, which names the mesh's
   vertices and indices by their device addresses. So the mesh goes into two `HostBuffer`s first
   ([Lesson 15](lesson:15#step-19), Step 19), with the usage a build reads from and a device address. The build reads
   them only while it runs, and `BuildBottomLevel` waits for it: the two buffers may go when it returns.
2. **One small function, used twice.** The plain and the stone differ only in their mesh, `Common::MakePlane(1, 1)`
   and `Common::MakeCube(1)`, so one lambda does both, and the six lines of buffers and addresses are written once.
3. **Six records.** [Lesson 114](lesson:114#step-9)'s `MakeInstance` (Step 9) packs an `AsInstanceDesc`: a transform,
   16 floats column by column, as glm keeps a `mat4`; a custom index; and the bottom level's address, `Address()` of
   the structure. A transform is read from the right, as matrices apply to a point: a stone's cube, 1 across, is first
   scaled to the stone's size, then turned about the vertical, then [[moved]] to its place, its centre half its height
   up, so that it stands on the plain.
4. **A top level in one call.** `BuildTopLevel` (Lesson 118, Step 10) copies the records into a buffer at an address
   that is a multiple of 16, builds and waits. The structures are members: the set will name the top level (Step 11),
   and every trace reads all three.

@plan
1. `Sunset.hpp`: include `RayTracing/AsBuild.hpp` and `Resources/Buffer.hpp`; a private `BuildScene()`;
   three members, each a `std::optional` of `FRG::RayTracing::AccelerationStructure`: `ground_`, `stone_` and
   `scene_`.
2. `Sunset.cpp`: in the unnamed namespace, the custom indices `kGround`, `0u`, and `kStone`, `1u`; a struct
   `StoneDesc` of six floats, `x`, `z`, `width`, `height`, `depth` and `turn`; and `kStones`, the README's five rows.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: a lambda, `bottom`, given a mesh, a name and the member to fill. Two `HostBuffer()`s, of the mesh's
   vertices and of its indices, each with `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; each one's `DeviceAddress()`; any failure returned.
5. A `TriangleMeshDesc` of the two addresses, the counts, and the stride `sizeof()` of `Common::Vertex3D`; its
   `DescribeTriangles()`; return `BuildBottomLevel()` of that one geometry, with the name, moved into the member.
6. Call `bottom` for `Common::MakePlane()` of `1.f` and `1u` into `ground_`, then `Common::MakeCube()` of `1.f` into
   `stone_`; return a failure as it is.
7. A second lambda, `add`, given a transform, a custom index and a structure: an `AsInstanceDesc` of the transform's
   16 floats, the index and the structure's `Address()`; `MakeInstance()`; if it refuses, return `Failed()` with
   `ErrorCode::InvalidArgument`; otherwise push the record into a vector.
8. Add the plain: the scale by `4000.f`, `kGround`, `ground_`. Then for each stone: a translate to its `x`, half its
   `height` and its `z`, times a turn of `turn` degrees about the y axis, times a scale by its width, height and depth;
   `kStone`, `stone_`.
9. `BuildTopLevel()` of the records, named `"plain"`, moved into `scene_`; log the line with the number of stones and
   the top level's `Size()`.

@rules
each stone's transform: the scale, then the turn, then the [[move]], its centre at half its height | the checks read a stone's face and its shadow on the sand where these numbers put them. Measured with each stone [[moved]] first and turned after, about the plain's centre: the stones stood elsewhere, and both checks read sand in the sun there, 5 of 7 (run a30).
the custom index 0 for the plain and 1 for each stone | the closest-hit shader reads it as the material (Step 10): the sand's colour and the stones'. "Sand in the sun" and "The stone's dark face" read one of each.
the mesh's two buffers with the usages build input, read only, and shader device address | "The buffers from which the buffer device addresses for all of the geometry.triangles.vertexData, geometry.triangles.indexData ... are queried must have been created with the VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR usage flag set" (`VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673`), and a buffer has a device address only with the second (`VUID-VkBufferDeviceAddressInfo-buffer-02601`). [Lesson 115](lesson:115#step-6) measured each left out (its runs a07 and a12): stage 4 stopped.

@checks Still stage 3: `Shaders/sky.rmiss` is Step 10's.

@hint
Lesson 115's App B built two bottom levels and a top level by hand: here each is one call of Lesson 118's. `std::span`
of one object is `std::span(&geometry, 1u)`; `std::copy_n` of `glm::value_ptr` of the matrix fills the
`AsInstanceDesc`'s transform. `MoveInto` moves a result's value into an optional and returns success, or returns the
error untouched (`Core/Result.hpp`). The trap: glm's `translate(one, ...) * rotate(...) * scale(...)` applies
the scale first, the order the README gives.

@pseudo
bottom(mesh, name, out):
    vertices = HostBuffer(mesh.vertices, BUILD_INPUT_READ_ONLY | ADDRESS)
    indices  = HostBuffer(mesh.indices, the same usages)
    desc = TriangleMeshDesc{vertex address, vertex count,
                            stride sizeof(Vertex3D), index address,
                            index count}
    return BuildBottomLevel(Device(), Allocator(), SetupPool(),
                            Functions(), {DescribeTriangles(desc)}, name)
               .MoveInto(out)
bottom(MakePlane(1, 1), "ground", ground_)
bottom(MakeCube(1), "stone", stone_)

add(place, material, mesh):
    record = MakeInstance({place's 16 floats, material, mesh.Address()})
    none: Failed(InvalidArgument, ...); else records.push(record)
add(scale(4000), kGround, ground_)
for s in kStones:
    add(translate(s.x, s.height / 2, s.z) * rotate(s.turn, y)
            * scale(s.width, s.height, s.depth), kStone, stone_)
BuildTopLevel(..., records, "plain").MoveInto(scene_)
log "the plain and 5 stones: a top level of " scene_->Size() " bytes"

@mine

@seen Still stage 3. The scene is built when the app first runs, at Step 10.

## Step 10 · The camera, the sky and what a ray meets: three shaders {think}

@job
Three shaders, new, in `Source/Shaders/`: `camera.rgen`, the ray generation shader, which sends one ray through the
centre of each pixel and stores the colour it brings back; `sky.rmiss`, miss index 0, which gives a ray that meets
nothing the sky's colour in its direction, or the sun's on its disc; and `surface.rchit`, the closest-hit shader,
which gives a ray that meets the plain or a stone its material lit by the sky and the sun, for now everywhere: the
shadows are Step 13's. Their declarations and constants are the README's. Nothing loads them until Step 11 builds the
pipeline, but `RunApps` checks `sky.rmiss`'s methods from now on, and runs the app.

@idea
1. **One invocation a pixel.** A trace of width by height runs the ray generation shader once for each launch
   [[id]], `gl_LaunchIDEXT`, out of `gl_LaunchSizeEXT`. Step 1's camera: the pixel's centre, half a pixel in from its
   corner, from -1 to 1; y turned over, since launch y runs down the picture and world y up; and a direction from the
   eye through a screen one unit in front, `kTanHalf` up at the top edge, the width's share of that across.
2. **The payload is the answer.** The ray generation shader sets its payload, `colour`, and traces with miss index
   0; `traceRayEXT` returns once the hit or miss shader the ray ran has written into it, and the value is stored.
3. **The sky reads one direction twice.** A miss shader knows the ray's direction, `gl_WorldRayDirectionEXT`, as the
   ray was traced: whatever its length. The sky normalises it first, since both questions it asks need length 1. How
   high it points is its y, 0 at the horizon and 1 straight up; the square root of 2.5 times it, clamped, spreads the
   blend from the horizon's warm colour to the zenith's blue over the lower sky. How close it is to the sun: the dot
   product of two unit vectors is the cosine of the angle between them, so the disc is where it is more than the
   cosine of 2.2 degrees, 0.99926; elsewhere, a glow of the dot product to the power 400 is added to the sky.
4. **The [[surfaces]], by custom index.** The closest-hit shader runs for the nearest hit only, and knows which
   [[instance]] it hit: `gl_InstanceCustomIndexEXT`, the 0 or 1 of Step 9, picks the material. For now it is lit by
   the sky's light and the sun's together, everywhere.

@figure sky

@plan
1. `camera.rgen`: GLSL version 460 and the extension `GL_EXT_ray_tracing`, required; the README's two bindings, the
   outgoing payload `colour` at location 0, and the constants `kEye` and `kTanHalf`.
2. Its `main`: the launch size as floats; `screen`, the launch [[id]]'s x and y plus `0.5`, over the size, times `2.0`,
   less `1.0`; `direction`, normalised, of `screen.x` times the width over the height times `kTanHalf`, minus
   `screen.y` times `kTanHalf`, and `-1.0`.
3. Set `colour` to zero; `traceRayEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, cull mask `0xFF`, record offset `0`,
   record stride `1`, miss index `0`, `kEye`, `0.001`, `direction`, `10000.0` and payload location `0`; `imageStore()`
   of `colour` at the launch [[id]], alpha `1.0`.
4. `sky.rmiss`: the same version and extension; the incoming payload `colour` at location 0; the README's constants.
5. Its `main`: `direction`, the normalised `gl_WorldRayDirectionEXT`; `toSun`, its `dot()` with `kSunDirection`. If
   `toSun` is more than `kSunCosRadius`, `colour` is `kSunColour`, and return.
6. Otherwise `up`, the `sqrt()` of `direction.y` times `2.5` clamped to `0.0` and `1.0`; `colour`, the `mix()` of
   `kHorizon` and `kZenith` by `up`, plus `kSunColour` times `0.6` times the `pow()` of `toSun`, at least `0.0`, to
   `kGlowPower`.
7. `surface.rchit`: the same version and extension; the incoming payload `colour` at location 0; `kMaterial`,
   `kSkyLight` and `kSunLight`. Its `main`: `base`, `kMaterial` at the smaller of `gl_InstanceCustomIndexEXT` and `1`;
   `colour`, `base` times the sum of `kSkyLight` and `kSunLight`.

@rules
`#version 460` and `GL_EXT_ray_tracing` in each | the compiler refuses a ray tracing shader below 460: "ray tracing shaders require non-es profile with version 460 or above". Measured, `sky.rmiss` at 450: stage 3 stops on that line (run a28).
the files and their names, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/surface.rchit` | the app loads them by those paths (Step 11), and stage 3 checks `Shaders/sky.rmiss`.
the payloads: the camera's outgoing `vec3` at location 0, the sky's and the [[surface's]] incoming `vec3` at location 0 | "The ray payload for a shader invoked by a ray tracing command must be the same structure for all shader stages using the payload for that ray, and must be declared in the shader even if it is not referenced." (Step 4). A shader may declare only one incoming payload: "Any shader with an incoming ray payload, incoming callable data, or hit attribute must only declare one variable of that type." (both Vulkan-Docs 1.4.357, Shader Interfaces).
the ray through the pixel's centre, y turned over, the direction normalised | Step 3 measured the corner (3,031 pixels changed) and y not turned over (the picture upside down). Not normalised, nothing a check reads changed (run a13): the sky normalises again, and a hit's distance is counted in lengths of the direction, so the point hit is the same. App B's checks read the camera closely (Step 16).
the sky's `normalize()` of the direction | stage 3's "The sky makes the ray's direction a unit vector" (run a01: GLSL.Normalize is not in the shader). Vulkan hands on the direction as it was traced.
the disc where `dot()` of the two directions is more than `kSunCosRadius`, the cosine of 2.2 degrees | stage 3's "The sun is found by its angle to the ray" looks for the dot product; the cosine worked out from the distance between the two directions, 1 less half that distance squared, is the same number for two unit vectors, so it would draw the same picture; run a29 stopped at stage 3 on that check alone, 1 of 2, before the app ran, so no picture of it was measured: the README asks for the dot product. The other way round, every direction but the disc's is the sun's colour: 3 of 7 (run a02). The radius given as 2.2, a number of degrees where a cosine is wanted: no direction is in the disc, and "The sun's disc" fails (run a03).
`up`, the square root of 2.5 times the height, clamped; `mix()` from `kHorizon` to `kZenith` by it; the glow added | the sky's three checks read the colours these give: without the square root, 4 of 7 (run a04); the two colours the other way round, 4 of 7 (run a05).
the material by `gl_InstanceCustomIndexEXT` | Step 9's numbers: the sand 0, the stones 1. Checked only by reading it here; App B's runs b13 and b14 measure the custom index (Step 15).

@checks

@hint
The built-ins are `gl_LaunchIDEXT` and `gl_LaunchSizeEXT`, each a `uvec3`: take `.xy` and turn them into a `vec2`.
`traceRayEXT` takes eleven arguments, in this order: the scene, the flags, the cull mask, the record offset, the record
stride, the miss index, the origin, the least distance, the direction, the greatest distance, and the payload's
location. `mix(a, b, w)` is `a` at a weight of 0 and `b` at 1. The trap: `gl_WorldRayDirectionEXT` is not normalised
for you.

@pseudo
camera.rgen:
    the README's declarations and constants
    main:
        size = vec2(launch size .xy)
        screen = (vec2(launch id .xy) + 0.5) / size * 2.0 - 1.0
        direction = normalize((screen.x * size.x / size.y * kTanHalf,
                               -screen.y * kTanHalf, -1.0))
        colour = vec3(0.0)
        traceRayEXT(scene, Opaque, 0xFF, 0, 1, 0, kEye, 0.001,
                    direction, 10000.0, 0)
        imageStore(picture, ivec2(launch id .xy), vec4(colour, 1.0))

sky.rmiss:
    direction = normalize(world ray direction)
    toSun = dot(direction, kSunDirection)
    if toSun > kSunCosRadius: colour = kSunColour; return
    up = sqrt(clamp(direction.y * 2.5, 0.0, 1.0))
    colour = mix(kHorizon, kZenith, up)
             + kSunColour * 0.6 * pow(max(toSun, 0.0), kGlowPower)

surface.rchit:
    base = kMaterial[min(custom index, 1)]
    colour = base * (kSkyLight + kSunLight)

@mine

@seen Every stage runs now. The app still clears the target to the horizon's colour, which Step 11 replaces with the
rays' picture, so every check reads that one colour: 0 of 7.

## Step 11 · The pipeline, the binding table and the trace {think}

@job
`Sunset.hpp` and `Sunset.cpp` again: four more steps of `Setup`, and a frame that traces. `"picture"` makes the image
the rays write; `"set"` its set, the picture and the top level; `"pipeline"` the ray tracing pipeline of Step 10's
three shaders in three groups, with Lesson 119's builder; `"binding table"` the buffer of records a trace finds the
groups by, laid out by hand. Each frame then traces one ray for each pixel into the picture and blits it onto the
target. Logged: `the binding table: 96 bytes, the miss record at 32, the hit record at 64`, with this GPU's numbers. A
pipeline the builder refuses, a buffer that cannot be made or [[handles]] that cannot be read come back from `Setup` as
their errors.

@idea
1. **A picture of the app's own.** With a window, the target is a swapchain's image, made without storage usage
   (Lesson 37, Step 16), so the rays write an image of the target's size, `R8G8B8A8_UNORM`, with storage usage, and
   a blit copies it across, converting the format where the target's is another.
2. **The set: what the shaders name.** Binding 0, the picture, for the ray generation stage; binding 1, the top level,
   for the ray generation stage and, from Step 13, the closest-hit stage, which will trace too. Lesson 30's set layout
   builder and allocator, and Lesson 31's writer, as Lesson 115's apps used them.
3. **Stages, then groups.** [Lesson 119](lesson:119#step-9)'s `RtPipelineBuilder`: `AddShader` gives each stage its
   index, and each `Add...Group` names stages by index and gives the group its own index, the order it was added in.
   The camera and the sky are each a general group; the [[surface]] a triangle hit group. The recursion depth is 1 for
   now: only the camera traces. The set's [[layout]] goes in with `AddDescriptorSetLayout`, and `Build` checks the groups
   against the rules first (Lesson 119, Step 12).
4. **The binding table: where a trace finds the groups.** A trace does not take the groups from the pipeline: it
   reads, for each ray, a record in memory, the group's [[handle]], 32 bytes here, from
   `vkGetRayTracingShaderGroupHandlesKHR`, which gives every group's [[handle]] in group order. The table has a region for
   each kind of shader: ray generation, one record; miss, a record a miss index; hit, a record for the one hit group.
   Every region starts at a multiple of `shaderGroupBaseAlignment`, 32 here, and the records inside one are a stride
   apart, a multiple of `shaderGroupHandleAlignment`, 16 here: the stride is the [[handle]] size rounded up to it, 32
   (Lesson 119, Step 2 measured all three). The buffer's own address need not be a multiple of 32, so it is made 32
   bytes larger than the table and the table placed at the first multiple of 32 in it.
5. **The trace.** The picture to `GENERAL`, the layout a storage image is written in; the pipeline and the set bound
   at the ray tracing bind point; `vkCmdTraceRaysKHR` of the four regions, the callable one empty, over the picture's
   width and height; the picture to `TRANSFER_SRC_OPTIMAL`; then the target, the blit, and its final layout.

@figure table3

@plan
1. `Sunset.hpp`: include `Descriptors/DescriptorSetLayout.hpp`, `Pipelines/Pipeline.hpp` and `Resources/Image.hpp`;
   four private functions, `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`; the members `picture_`,
   `setLayout_`, `sets_`, `set_`, `pipeline_`, `table_`, and four `VkStridedDeviceAddressRegionKHR`, `raygenRegion_`,
   `missRegion_`, `hitRegion_` and `callableRegion_`, all zero.
2. `Sunset.cpp`: in the unnamed namespace, the group numbers `kRaygenGroup`, `0u`, `kSkyGroup`, `1u`, and `kHitGroup`,
   `2u`; `kGroups`, `3u`, and `kMissRecords`, `1u`. `Setup`: the steps `"picture"`, `"set"`, `"pipeline"` and
   `"binding table"`, in that order.
3. `MakePicture`: `ImageBuilder()` of the target's width and height, `VK_FORMAT_R8G8B8A8_UNORM`, storage and
   transfer-source usage, named `"picture"`, moved into `picture_`.
4. `MakeSet`: a layout of binding `0`, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, for `VK_SHADER_STAGE_RAYGEN_BIT_KHR`, and
   binding `1`, `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, for that stage and `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`;
   an allocator of one set holding one of each; the set; `WriteImage()` of the picture's view in
   `VK_IMAGE_LAYOUT_GENERAL` and `WriteAccelerationStructure()` of the top level's `Handle()`, then `Update()`.
5. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of `ShaderPath()` of `Shaders/camera.rgen`,
   `Shaders/sky.rmiss` and `Shaders/surface.rchit`; `AddGeneralGroup()` of the camera, then of the sky;
   `AddTriangleHitGroup()` of the [[surface]]; `SetMaxRecursionDepth()` of `1u`, `AddDescriptorSetLayout()` of the set's
   layout, `Build()`, moved into `pipeline_`.
6. `MakeTable`: the device's `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, through
   `vkGetPhysicalDeviceProperties2()`. `stride`, the [[handle]] size rounded up to the [[handle]] alignment with `AlignUp()`;
   `raygenSize`, the stride rounded up to the base alignment; `missAt`, `raygenSize`; `hitAt`, `missAt` plus
   `kMissRecords` strides, rounded up to the base alignment; `bytes`, `hitAt` plus one stride.
7. The [[handles]]: a vector of `kGroups` [[handle]] sizes of bytes, filled by `vkGetRayTracingShaderGroupHandlesKHR()` from
   group `0u`, through `Core::Call()` of the call's name and a lambda that makes the call.
8. The buffer: `BufferBuilder()` of `bytes` plus the base alignment, with `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR`
   and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, `GpuMemory::MemoryUsage::HostVisible`, named `"binding table"`,
   moved into `table_`. `start`, its `DeviceAddress()` rounded up to the base alignment; the table's first byte, the
   mapping's `MappedData()` plus `start` less the buffer's own address.
9. Copy group `kRaygenGroup`'s [[handle]] to offset 0, `kSkyGroup`'s to `missAt`, `kHitGroup`'s to `hitAt`; `Flush()`.
   The regions: ray generation, `start`, `raygenSize`, `raygenSize`; miss, `start` plus `missAt`, `stride`,
   `kMissRecords` strides; hit, `start` plus `hitAt`, `stride`, `stride`. Log the line.
10. `ExecuteIteration`, in place of the clear: the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` of the pipeline; `vkCmdBindDescriptorSets()` at
   `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR`; `vkCmdTraceRaysKHR()` from `Functions()` of the four regions and the
   target's width and height, depth `1u`; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
11. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the
   whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`, as before.

@rules
== The pipeline
the pipeline built with the set's [[layout]] | "If a resource variable is declared in a shader and layout is not VK_NULL_HANDLE, the corresponding descriptor set in layout must match the shader stage" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`). Measured without it: the layer reported, for each of the shaders' bindings, "uses descriptor [Set 0, Binding 1, variable "scene"] but the binding was not declared in the VkPipelineLayoutCreateInfo::pSetLayouts[0]". The framework's messenger lets a reported call go on (it returns `VK_FALSE`), so `vkCreateRayTracingPipelinesKHR` went on to the GPU's driver, and the app crashed before its binding table was logged: a segmentation fault, exit code 139, stage 4 (run a15).
the [[surface]] in a triangle hit group, the camera and the sky each in a general group | a general group's stage "must be ray generation, miss or callable" (Lesson 119, Step 12). Measured with the [[surface]] in a general group: `Build` refused, "group 3: a general group's stage must be ray generation, miss or callable; stage 3 is a closest-hit stage", and `Setup` failed at its pipeline step, exit code 1, stage 4 (run a17).
the groups added in the order the table names them: `kRaygenGroup`, `kSkyGroup`, `kHitGroup` | the table's records are found by group number: `vkGetRayTracingShaderGroupHandlesKHR` gives group k's [[handle]] at k [[handle]] sizes. Step 13 measures the two miss groups the other way round.
== The binding table
every region at a multiple of `shaderGroupBaseAlignment`, the records a multiple of `shaderGroupHandleAlignment` apart | `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `-pMissShaderBindingTable-03685`, `-pHitShaderBindingTable-03689`; `VUID-vkCmdTraceRaysKHR-stride-03686` and `-stride-03690`. Measured with the table used from the buffer's own address: all seven checks passed, and the layer reported nothing (run a24). No run prints the buffer's address: that it came at a multiple of 32 already is inferred from the layer's silence. Another allocator, or another GPU, need not give one: checked only by reading it.
the ray generation region's size its stride | "The size member of pRayGenShaderBindingTable must be equal to its stride member" (`VUID-vkCmdTraceRaysKHR-size-04023`). Measured with its size two records: the layer reported "pRaygenShaderBindingTable->size (64) is not equal to stride (32)", and stage 4 stopped (run a25).
the table's buffer with the shader binding table usage and a device address | "pMissShaderBindingTable->deviceAddress must be a device address allocated to the application from a buffer created with the VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR usage flag set" (`VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03684`, and the same for the other regions): checked only by reading it.
the callable region all zeros | there is no callable shader to find. `RunApps`, which fails a run with any validation error, passed it.
== The picture and the frame
the picture `R8G8B8A8_UNORM`, with storage usage, written in `GENERAL` | the shader's `rgba8` is this format, and a storage image is written in `GENERAL`. Measured as `R8G8B8A8_SRGB`: the layer reported "VK_FORMAT_R8G8B8A8_SRGB with tiling VK_IMAGE_TILING_OPTIMAL doesn't support VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT". The framework's messenger let the image and its view be made all the same (it returns `VK_FALSE`), `Setup` ran to its end, and the app crashed in its first frame: a segmentation fault, exit code 139, stage 4 (run a21).
the picture to `TRANSFER_SRC_OPTIMAL` before the blit, the target to `TRANSFER_DST_OPTIMAL` | the layouts a blit reads and writes in (Lesson 26); every run here passed stage 4, sync validation on.

@checks

@hint
`ImageBuilder`, `DescriptorSetLayoutBuilder`, `DescriptorAllocatorBuilder` and `DescriptorWriter` as Lesson 115's App
B used them, with the ray tracing stages in place of compute. `RtPipelineBuilder`'s `AddShader` takes the stage from
the file's extension. `AlignUp` is Lesson 114's. `VkStridedDeviceAddressRegionKHR` is three numbers: an address, a
stride and a size. The trap: the [[handles]] go into the mapping at `start` less the buffer's own address, not at the
mapping's first byte.

@pseudo
MakePipeline:
    rt = RtPipelineBuilder
    camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"))
    sky = ... "Shaders/sky.rmiss"; surface = ... "Shaders/surface.rchit"
    rt.AddGeneralGroup(camera); rt.AddGeneralGroup(sky)
    rt.AddTriangleHitGroup(surface)
    return rt.SetMaxRecursionDepth(1).AddDescriptorSetLayout(layout)
             .Build(Device()).MoveInto(pipeline_)

MakeTable:
    rt = ray tracing pipeline properties, by vkGetPhysicalDeviceProperties2
    stride = AlignUp(handle size, handle alignment)
    raygenSize = AlignUp(stride, base); missAt = raygenSize
    hitAt = AlignUp(missAt + kMissRecords * stride, base)
    bytes = hitAt + stride
    handles = kGroups * handle size bytes, from
              vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, 0,
                                                   kGroups, ...)
    table_ = buffer(bytes + base, SHADER_BINDING_TABLE | ADDRESS,
                    host visible)
    start = AlignUp(its address, base)
    at = MappedData() + (start - its address)
    copy handle kRaygenGroup to at, kSkyGroup to at + missAt,
         kHitGroup to at + hitAt; Flush
    raygen {start, raygenSize, raygenSize}
    miss {start + missAt, stride, kMissRecords * stride}
    hit {start + hitAt, stride, stride}

ExecuteIteration, after begin:
    TransitionImage(picture, UNDEFINED -> GENERAL)
    pipeline_->Bind(cb); vkCmdBindDescriptorSets(RAY_TRACING, set_)
    vkCmdTraceRaysKHR(cb, raygen, miss, hit, callable, W, H, 1)
    TransitionImage(picture, GENERAL -> TRANSFER_SRC)
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdBlitImage(picture -> target, the whole image, NEAREST)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())

@mine

@seen The rays draw: the sky, the sun's disc and its glow, the plain and the stones, every face lit by the sun, since
nothing casts a shadow yet. The light is stored as it is, not as the numbers the picture needs: everything is too dark
and too red, and every check fails. Step 12 encodes it.

## Step 12 · Light, stored as numbers {quick}

@job
`camera.rgen` again: before it stores a pixel, the ray generation shader turns each channel of the light the ray
brought back into the number the picture stores for it, by the sRGB curve. A function of its own, `Encode`, given an
amount of light, gives the number, both from 0 to 1.

@idea
1. **Every shader works in light.** The sky's mix, the glow added to it, the sand lit by the sky and the sun: each is
   a sum or a blend, and light is what sums and blends ([Lesson 46](lesson:46#step-4), Step 4).
2. **The picture holds numbers.** It is `R8G8B8A8_UNORM`, and the PNG it ends up in is shown as sRGB: a stored 0.5 is
   only 0.214 of the light ([Lesson 46](lesson:46#step-1), Step 1). So the light must be encoded once, at the very
   end, where it is stored.
3. **The curve, not the shortcut.** [Lesson 46](lesson:46#step-2)'s Step 2: up to 0.0031308, 12.92 times the light;
   above, 1.055 times its power 1/2.4, less 0.055. The power 1/2.2 is near it in the middle, and furthest from it near
   black, where the stones' faces are.
4. **Why not an `_SRGB` picture?** An `_SRGB` image encodes on the way in for you ([Lesson 46](lesson:46#step-5), Step
   5), but a shader's `imageStore` into a storage image does not go through that: the course's GPU does not let
   `R8G8B8A8_SRGB` be a storage image at all. Measured, with the picture made `R8G8B8A8_SRGB` (run a21): "VK_FORMAT_R8G8B8A8_SRGB with tiling VK_IMAGE_TILING_OPTIMAL doesn't support VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT"; the framework's messenger lets the reported call go on, and the app crashed in its first frame (Step 11's rule has the run).

@plan
1. `camera.rgen`: a function `Encode()`, given a `float` of light: clamp it to `0.0` and `1.0`; return `12.92` times it
   where it is at most `0.0031308`, otherwise `1.055` times its `pow()` to `1.0` over `2.4`, less `0.055`.
2. The `imageStore()`: each of `colour`'s three channels through `Encode()`, alpha `1.0`.

@rules
the curve, in its two parts | "The stone's dark face is stored by the curve, not by 2.2" reads a face lit by the sky alone, (0.025, 0.032, 0.053) in light, 44, 50, 65 stored. With the power 1/2.2 in its place, this pixel was rgb(48, 53, 67), and the shadow's rgb(54, 51, 50): 5 of 7, the two checks near black failing (run a19). At this step those two checks fail with the right curve too, since both read a place that waits for Step 13's shadows: the power 1/2.2 shows only after Step 13, where they keep failing.
encoded once, where it is stored | Stored as it is, the light, every check of the picture failed, 0 of 7 (run a18); decoded, the curve the wrong way round, 0 of 7 too (run a20).
alpha not encoded | "The value of A is never sRGB encoded" (Lesson 46, Step 5): it is 1 here, which the curve leaves as it is.

@checks

@hint
GLSL's `pow(x, y)` and the ternary `a ? b : c` are all `Encode` needs. Clamp first: the curve is for light from 0 to 1,
and the sun's glow added to the sky can pass 1.

@pseudo
float Encode(float light):
    light = clamp(light, 0.0, 1.0)
    return light <= 0.0031308 ? 12.92 * light
                              : 1.055 * pow(light, 1.0 / 2.4) - 0.055

main, the store:
    imageStore(picture, ivec2(launch id .xy),
               vec4(Encode(colour.r), Encode(colour.g),
                    Encode(colour.b), 1.0))

@mine

@seen The colours are right where nothing needs a shadow: the sky, the sun, the glow and the sand in the sun. The
stone's shadow and its dark face are still lit, since nothing yet asks whether the sun is seen: Step 13.

## Step 13 · Shadows: a second miss shader, and a second record {think}

@job
`shadow.rmiss`, new, miss index 1: a shadow ray that meets nothing sets its payload to 1, the sun is seen.
`surface.rchit` again: from the point hit, a shadow ray towards the sun, and the sun's light only where it is seen.
`Sunset.cpp` again: the fourth stage and group, a miss region of two records, and a recursion depth of 2, since the
closest-hit shader now traces from inside a trace. Logged: `the binding table: 128 bytes, 2 miss records at 32, the hit
record at 96`.

@idea
1. **A yes-or-no question.** Is anything between this point and the sun? The answer needs no colour and no closest
   hit: the shadow ray stops at the first thing it meets (`gl_RayFlagsTerminateOnFirstHitEXT`) and skips the
   closest-hit shader (`gl_RayFlagsSkipClosestHitShaderEXT`), so only its miss shader ever writes.
2. **The answer is in the default.** For a shadow ray that meets a stone, no shader runs at all, and its payload keeps
   what it held. So the closest-hit shader sets `sunSeen` to 0, in shadow, before it traces, and the shadow miss shader
   says otherwise: 1, seen. The payload is a `float` at location 1, the closest-hit shader's own outgoing payload, while
   its incoming one at location 0 is the camera ray's.
3. **Miss index 1, the second record.** The ray's miss index picks the record at the miss region's start plus the
   stride times the index (Step 1): the shadow miss's group goes second in the region, group 2's [[handle]] at `missAt`
   plus one stride, and the region's size is two strides.
4. **Two levels deep.** The camera's ray is level 1, the shadow ray traced from its closest-hit shader level 2:
   `SetMaxRecursionDepth(2u)`. The hit group [[moves]] to group 3, since the groups are numbered as they are added.
5. **The sun is far.** The shadow ray goes towards `kSunDirection`, the sky's, as far as 10,000: a direction, not a
   point, so every shadow on the plain falls the same way. It starts 0.001 along the ray, off the [[surface]] it leaves.

@figure table

@plan
1. `shadow.rmiss`: GLSL version 460 with `GL_EXT_ray_tracing`; the incoming payload `sunSeen`, a `float` at location 1;
   `main` sets it to `1.0`.
2. `surface.rchit`: the top level at set 0, binding 1; the outgoing payload `sunSeen`, a `float` at location 1;
   `kSunDirection`, the README's.
3. Its `main`: `point`, `gl_WorldRayOriginEXT` plus `gl_WorldRayDirectionEXT` times `gl_HitTEXT`; `sunSeen` to `0.0`;
   `traceRayEXT()` with the scene, the flags `gl_RayFlagsOpaqueEXT`, `gl_RayFlagsTerminateOnFirstHitEXT` and
   `gl_RayFlagsSkipClosestHitShaderEXT`, cull mask `0xFF`, record offset `0`, record stride `1`, miss index `1`,
   `point`, `0.001`, `kSunDirection`, `10000.0` and payload location `1`; `colour`, `base` times `kSkyLight` plus
   `kSunLight` times `sunSeen`.
4. `Sunset.cpp`: `kShadowGroup`, `2u`, and `kHitGroup` now `3u`; `kGroups`, `4u`, and `kMissRecords`, `2u`.
5. `MakePipeline`: `AddShader()` of `Shaders/shadow.rmiss` after the sky's; its general group after the sky's, before
   the hit group; `SetMaxRecursionDepth()` of `2u`.
6. `MakeTable`: copy `kShadowGroup`'s [[handle]] to `missAt` plus one `stride`; the rest follows from the two constants.
7. The log line: after the bytes, the number of miss records, `kMissRecords`, then `" miss records at "` in place of
   `"the miss record at "`.

@rules
== The shadow ray
miss index 1, and its payload at location 1 | Sent to miss index 0, the sky's shader ran for it, the shadow ray aimed at the sun's disc, and wrote a `vec3` where the ray carries one `float`: the sand in the sun came out darker, rgb(188, 132, 84), 6 of 7 (run a06), which is the sand lit by 0.90 of the sun, the disc's red, in place of 1.0. That is this GPU's answer to a payload of another type, not a rule of Vulkan's (Step 4).
`sunSeen` set to `0.0` before the trace, and `shadow.rmiss` setting it to `1.0` | Not set before the trace, `sunSeen` held whatever it held: here the shadow on the sand came out fully lit, rgb(197, 137, 87), and the stone's face rgb(174, 144, 118), 5 of 7 (run a08). An unset payload holds no defined value, so another GPU may give another colour there. With the shadow miss writing nothing, the sand in the sun came out in shadow, rgb(51, 47, 47), 6 of 7 (run a07).
the flags: `gl_RayFlagsSkipClosestHitShaderEXT` and `gl_RayFlagsTerminateOnFirstHitEXT` | Without the first, the closest-hit shader ran for every shadow ray that met a stone, wrote its colour, a `vec3`, into the shadow ray's one float and traced again: the shadow came out rgb(103, 76, 57), the stone's face rgb(122, 104, 92), 5 of 7, and the layer reported nothing (run a09). That is undefined twice over, and this GPU's answer: a payload of another type, as run a06's, and shaders run deeper than the pipeline's depth of 2. Worked back from the two colours, the stone's face was lit by 0.42 of the sun and the shadow's sand by 0.19. Both are a stone's red as a closest-hit shader writes it, 0.42 times (0.06 + 0.95 times what its own shadow ray brought back): 0.42 when that was 1, and 0.19 when that was 0.42. So a shadow ray's closest-hit shader traced a ray whose closest-hit shader traced another: shaders at depths 3 and 4, in a pipeline made for 2. Without the second, all seven checks passed (run a10): the trace looks on for the nearest hit, but a hit is still a hit, and no miss shader runs. The flag saves work; no check can see it.
from the point hit, `0.001` on, towards `kSunDirection`, to `10000.0` | From distance 0, the shadow ray of the sand in the sun reported a hit on the plain it leaves, and the sand came out in shadow, rgb(51, 47, 47), 6 of 7 (run a11): unlike Step 4's program, whose rays left an arrow's face without one. Traced away from the sun, the stone's shadow came out fully lit, 6 of 7 (run a12).
== The pipeline and the table
recursion depth 2 | the closest-hit shader traces from inside the camera's trace. The camera's closest-hit shader runs at recursion depth 1 and the shadow ray's miss shader at depth 2: "Shaders directly invoked from the API always have a recursion depth of 0", a shader invoked by a trace "has a recursion depth one higher than the recursion depth of the shader which invoked it", and "Applications must not invoke a shader with a recursion depth greater than the value of maxPipelineRayRecursionDepth specified in the pipeline" (Vulkan-Docs 1.4.357, Ray Tracing); `maxPipelineRayRecursionDepth` "is the maximum recursion depth of shaders executed by this pipeline" (the same, Pipelines, where the pipeline's description lists its members). Measured with 1: all seven checks passed, and the layer said nothing (run a16): this GPU traced deeper than the pipeline was told. Checked only by reading it.
the groups in the table's order: the sky's general group before the shadow's | Measured with the shadow's group added before the sky's, the table as it is: the camera's rays ran the shadow miss, which wrote 1.0 into the first float of their `vec3`, and the sky came out pure red, rgb(255, 0, 0); the shadow rays ran the sky's, and the sand in the sun came out rgb(188, 132, 84): 2 of 7 (run a14).
the shadow miss's record written, and the miss region two records long | The shadow miss's record left all zeros: no shader ran for a shadow ray that met nothing, and the sand in the sun came out in shadow, 6 of 7 (run a22). This one is Vulkan's rule, not this GPU's answer: a record of "all zeros" refers "to a zero shader group", which "behaves as though it is a shader group consisting entirely of VK_SHADER_UNUSED_KHR" (Vulkan-Docs 1.4.357, Ray Tracing). The region's size one record: all seven checks passed and the layer said nothing (run a23); the trace read the second record all the same. The size is what the trace is told it may read: checked only by reading it.

@checks

@hint
The three flags combine with `|`. `traceRayEXT`'s last argument is the payload's location: the shadow ray's is 1. The
trap: setting `sunSeen` to 1 before tracing, and to 0 in the miss shader, reads the same in words and is the wrong way
round: for a ray that meets a stone, nothing runs to change it.

@pseudo
shadow.rmiss:
    layout(location = 1) rayPayloadInEXT float sunSeen
    main: sunSeen = 1.0

surface.rchit:
    base = kMaterial[min(custom index, 1)]
    point = world ray origin + world ray direction * hit distance
    sunSeen = 0.0                (in shadow, unless the shadow miss runs)
    traceRayEXT(scene, Opaque | TerminateOnFirstHit | SkipClosestHit,
                0xFF, 0, 1, 1, point, 0.001, kSunDirection, 10000.0, 1)
    colour = base * (kSkyLight + kSunLight * sunSeen)

Sunset.cpp:
    kShadowGroup = 2, kHitGroup = 3, kGroups = 4, kMissRecords = 2
    MakePipeline: shadow = AddShader("Shaders/shadow.rmiss")
        groups: camera, sky, shadow, then the hit group
        SetMaxRecursionDepth(2)
    MakeTable: copy kShadowGroup's handle to at + missAt + stride
        log "... bytes, " kMissRecords " miss records at " missAt ...

@mine

@seen App A is finished. Each stone now throws a long shadow over the sand, towards the camera and away from the low
sun behind the stones, and the faces of the stones the camera sees are dark: the sun does not reach them, and the
sky's light alone does.

## Step 14 · App B: the app, its options, and the camera's block {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Lens.hpp` and `Lens.cpp`. The class
`Apps::Lens` declares three options, the pinhole's angle of [[view]], the fisheye's and the camera's turn; makes App A's
device; and writes the camera, worked out from the options, into a uniform block of 64 bytes, laid out as the shader
will read it. Each frame clears the target to the sky's colour at the horizon. Logged:
`the camera: a pinhole of 70 degrees, a fisheye of 200, turned 0; its block 64 bytes`, with the defaults; `RunApps`
passes `--yaw 20`, and its runs log "turned 20". An angle out of range ends
`Setup` with `InvalidArgument` and the README's sentence, before any buffer is made.

@idea
1. **Three options.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), called in the constructor, declares each
   and the variable it is written into before `Setup` runs. A pinhole's screen is one unit in front of the eye, so its
   edge is at the tangent of half its angle, which grows without end towards 90: an angle of 180 or more has no
   pinhole. A fisheye's rim is half its angle from the centre, and 360 is every direction there is.
2. **The camera, worked out once.** The yaw turns the camera about the vertical: looking along (sin a, 0, -cos a),
   with its right (cos a, 0, sin a) and up (0, 1, 0), three vectors at right angles. The pinhole needs the tangent of
   its half-angle, the fisheye the half-angle itself, in radians. The shader needs nothing else, and nothing of it
   changes from frame to frame.
3. **A block laid out as std140 lays it out.** The shader reads the camera as a uniform block, and a uniform block's
   members sit where std140 puts them: a `vec3` starts on a multiple of 16 bytes, and a `float` after it fills its
   fourth slot ([Lesson 88](lesson:88#step-2), Steps 2 and 3 measured where members sit, the second under std140). A C++ struct of `glm::vec3` then `float`, four
   times, puts every member where the shader reads it: 0, 12, 16, 28, and so on.
4. **Written once.** A `HostBuffer` of the one block ([Lesson 15](lesson:15#step-19), Step 19), with uniform buffer
   usage: host-visible memory the GPU reads, written once in `Setup`, before any frame.

@figure block

@plan
1. `main.cpp`, `Lens.hpp` and `Lens.cpp` as App A's at Step 8, with `Lens` for `Sunset` and the brief of your own;
   `kHorizon`, the clear colour, is `0.80f`, `0.86f`, `0.92f` and `1.f`.
2. `Lens.hpp`: include `Resources/Buffer.hpp` and `glm/glm.hpp`; a public struct
   `CameraBlock`, final: `eye`, a `glm::vec3`; `pinholeTan`, a `float`; `forward` and `fisheyeHalf`; `right` and
   `unused0`; `up` and `unused1`, in that order.
3. Private: `MakeCamera()`; the options `pinholeFov_`, `70.f`, `fisheyeFov_`, `200.f`, and `yaw_`, `0.f`; and
   `camera_`, a `std::optional` of `FRG::Resources::Buffer`.
4. The constructor: `AddOption()` of `"pinhole_fov"`, `"fisheye_fov"` and `"yaw"`, each with the README's help.
5. `Setup`: the device step as App A's; then `"camera"`, which returns `MakeCamera()`.
6. `MakeCamera`: if `pinholeFov_` is not more than `0.f` and less than `180.f`, return `Failed()` with
   `ErrorCode::InvalidArgument` and "--pinhole_fov must be more than 0 and less than 180"; if `fisheyeFov_` is not
   more than `0.f` and at most `360.f`, the same with "--fisheye_fov must be more than 0 and at most 360".
7. A `CameraBlock`: `eye` (0, 1.5, 0); `pinholeTan`, the `std::tan()` of half the pinhole's angle in radians;
   `forward`, `right` and `up` from the yaw in radians; `fisheyeHalf`, half the fisheye's angle in radians.
8. `HostBuffer()` of a span of that one block, `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, named `"camera"`, moved into
   `camera_`; log the line, with the three options and `sizeof()` of the block.

@rules
`CameraBlock` in the shader's order, a `float` after each of the first two `glm::vec3`s and an unused one after the other two | the block is read by std140's rules. With the four `vec3`s first and the two floats after them, the shader read every member after `eye` from the wrong bytes: 3 of 7, every pillar check failing (run b08).
the buffer with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT` | the set writes it as a uniform buffer (Step 16). Measured with storage usage in its place: the layer reported "buffer was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER" at the write, and stage 4 stopped (run b12).
the angles checked before the block is made, each with the README's sentence | the options' ranges; no check of `RunApps` runs with another value: measured with `--pinhole_fov 180` and `--fisheye_fov 0`, each sentence, exit code 1 (`renders/options.out`). Checked only by reading it, and by trying it.

@checks Stage 3 first looks for `Source/Shaders/lens.rgen`, which Step 16 writes.

@hint
App A's Step 8 is most of it. `glm::radians` takes degrees. The block's size is a check of its own: `sizeof` of it is
64, four times 16, and the log line says so. The trap: `glm::vec3` is 12 bytes, not 16, so the floats are what keeps
the next `vec3` on 16.

@pseudo
Lens(): App("Lens", "A ring of pillars seen from its middle: ...")
    AddOption("pinhole_fov", "Degrees the pinhole sees across, ...",
              pinholeFov_)
    AddOption("fisheye_fov", ..., fisheyeFov_)
    AddOption("yaw", "Degrees the camera is turned to the right", yaw_)

Setup: RunSteps("Setup", {"device": as App A's,
                          "camera": MakeCamera()})

MakeCamera:
    unless 0 < pinholeFov_ < 180: Failed(InvalidArgument, "--pinhole_fov
        must be more than 0 and less than 180")
    unless 0 < fisheyeFov_ <= 360: Failed(InvalidArgument, ...)
    a = radians(yaw_)
    block.eye = (0, 1.5, 0); block.pinholeTan = tan(radians(pin) / 2)
    block.forward = (sin a, 0, -cos a); block.right = (cos a, 0, sin a)
    block.up = (0, 1, 0); block.fisheyeHalf = radians(fish) / 2
    camera_ = HostBuffer({block}, UNIFORM_BUFFER, "camera")
    log "the camera: a pinhole of ... its block " sizeof(block) " bytes"

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/lens.rgen`, Step 16's.

## Step 15 · The floor and the pillars {quick}

@job
`Lens.hpp` and `Lens.cpp` again: one more step of `Setup`, `"scene"`. Two bottom levels, the floor's square and a
pillar's cube, and one top level of nine [[instances]]: the floor, 400 across, custom index 0; then pillar k, for k from
0 to 7, standing 5 from the camera, k times 45 degrees to the right of straight ahead, with custom index 8 - k. Logged:
`the floor and 8 pillars: a top level of N bytes`.

@idea
1. **App A's scene, again.** The same lambda for a bottom level from a mesh, the same lambda for a record, and Lesson
   118's two builds: only the meshes, the transforms and the numbers change.
2. **A number that is not a place.** Each pillar's colour is its custom index, 1 to 8, which the closest-hit shader
   reads; its place in the top level is 1 to 8 too, but in the other order: pillar k is record k + 1 and has custom
   index 8 - k. A shader that read the record's place, the [[instance]]'s [[id]], would colour every pillar wrongly
   ([Lesson 115](lesson:115#step-2), Step 2 measured the same mistake).
3. **A ring around the camera.** Pillar k stands at (5 sin 45k°, 1.5, -5 cos 45k°): straight ahead for k = 0, to the
   right for k = 2, behind for k = 4. The cube, 1 across, scaled to 0.6 by 3 by 0.6, stands on the floor with its
   centre at 1.5, the eye's height.

@plan
1. `Lens.hpp`: include `RayTracing/AsBuild.hpp`; a private `BuildScene()`; `floor_`, `pillar_` and `scene_`, each a
   `std::optional` of `FRG::RayTracing::AccelerationStructure`.
2. `Lens.cpp`: in the unnamed namespace, `kPillars`, `8u`, and `kRing`, `5.f`. `Setup`: a step `"scene"` after
   `"camera"`.
3. `BuildScene`: App A's `bottom` lambda, for `Common::MakePlane()` of `1.f` and `1u` into `floor_`, named `"floor"`,
   and `Common::MakeCube()` of `1.f` into `pillar_`, named `"pillar"`.
4. App A's `add` lambda. The floor: a scale by `400.f`, custom index `0u`. For k from `0u` to `7u`: the angle, 45
   degrees times k in radians; a translate to `kRing` times its sine, `1.5f`, and minus `kRing` times its cosine, times
   a scale by `0.6f`, `3.f` and `0.6f`; custom index `kPillars` less k.
5. `BuildTopLevel()` of the nine records, named `"ring"`, moved into `scene_`; log the line.

@rules
pillar k's custom index 8 - k, and the floor's 0 | the closest-hit shader colours by it, and both pinhole checks and both fisheye checks of a pillar read its colour. Measured with each pillar's custom index its place, k + 1: every pillar check read another pillar's colour, 3 of 7 (run b14).
the pillars in the order k = 0 to 7, after the floor | stored so, a pillar's place is never its custom index: the instance's [[id]] in place of the custom index gives the wrong colours. Measured, the colour by `gl_InstanceID`: 3 of 7, the same four checks failing (run b13).

@checks Still stage 3.

@hint
Copy App A's two lambdas as they are. `glm::radians(45.f * k)` with k as a `float`; `std::sin` and `std::cos` for the
circle.

@pseudo
bottom(MakePlane(1, 1), "floor", floor_)
bottom(MakeCube(1), "pillar", pillar_)
add(scale(400), 0, floor_)
for k in 0 to 7:
    a = radians(45 k)
    add(translate(5 sin a, 1.5, -5 cos a) * scale(0.6, 3, 0.6),
        8 - k, pillar_)
BuildTopLevel(..., records, "ring").MoveInto(scene_)
log "the floor and 8 pillars: a top level of " scene_->Size() " bytes"

@mine

@seen Still stage 3. The scene is first built when the app first runs, at Step 17.

## Step 16 · The set, the pipeline, the table, and the pinhole {think}

@job
`Lens.hpp` and `Lens.cpp` again, and three shaders, new. `Setup` gains App A's steps `"picture"`, `"set"`,
`"pipeline"` and `"binding table"`, with a third binding in the set, the camera's block, and three groups: the
pinhole and fisheye shader `lens.rgen`, the sky `sky.rmiss` and the [[surfaces]] `scene.rchit`. Each frame traces and
blits as App A's. `lens.rgen` draws the left half for now, the pinhole's [[view]], and stores black in the right half:
the fisheye is Step 17's. The sky and the [[surfaces]] are written whole.

@idea
1. **The block through the set.** [Lesson 30](lesson:30#step-11)'s set layout names, for each binding, its type and
   the stages that may read it (Step 11): binding 2 is a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` for the ray generation
   stage, the one shader that reads the camera. The pool must hold one of each kind of descriptor the set has
   ([Lesson 30](lesson:30#step-17), Step 17), and the writer's `WriteBuffer` ([Lesson 31](lesson:31#step-11), Step 11)
   points the binding at the buffer, from offset 0, the block's 64 bytes.
2. **Three groups, one record each.** The same pipeline and table as App A's at Step 11: the camera's general group,
   the sky's, a triangle hit group; recursion 1, since no hit shader traces; three regions of one record.
3. **Two [[views]] in one launch.** The launch covers the whole picture, 768 by 384; its left half, x less than half the
   width, is the pinhole's [[view]], its right half the fisheye's. `q` is the pixel's place in its own [[view]], from -1 to 1
   across the height, y running down, the [[view]]'s width over its height across: here both [[views]] are square.
4. **The pinhole.** A screen one unit in front of the eye, along `forward`, as App A's camera, now in the block's
   terms: `forward + q.x t right - q.y t up`, with t the block's `pinholeTan`, normalised.
5. **The sky and the [[surfaces]].** The sky's miss shader blends from the horizon's colour to the zenith's by the
   direction's height. The closest-hit shader colours a pillar by its custom index; the floor, custom index 0, by the
   square the point hit is in: light where the two whole metres of its x and z add up to an even number. Everything
   fades into the horizon's colour by its distance, over 30.
6. **Stored as they are.** App A's shaders worked in light and encoded it where it was stored (Step 12). App B's do
   not: its README says "The colours are stored as they are: this app does not encode them (App A does)", and its
   checks read those stored numbers. No `Encode` in `lens.rgen`.

@figure lenses

@plan
1. `Lens.hpp`, `Lens.cpp`: App A's picture, set, pipeline and table, and its frame, with these changes.
2. `MakeSet`: a third binding, `2`, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER`, for `VK_SHADER_STAGE_RAYGEN_BIT_KHR`; the top
   level's binding for the ray generation stage alone; the pool one of each of the three types; `WriteBuffer()` of
   binding `2`, the camera's `Handle()`, offset `0u`, `sizeof()` of `CameraBlock`, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER`.
3. `MakePipeline`: `Shaders/lens.rgen`, `Shaders/sky.rmiss` and `Shaders/scene.rchit`; two general groups and a
   triangle hit group; recursion `1u`. `MakeTable`: three regions of one record, groups `kRaygenGroup`, `kMissGroup`
   and `kHitGroup`, `0u`, `1u` and `2u`.
4. `lens.rgen`: the README's declarations, the block at set 0, binding 2. In `main`: `halfWidth`, the launch's width
   over `2u`; `fisheye`, whether the launch's x is at least `halfWidth`; `local`, the x within its [[view]] and the y, each
   plus `0.5`; `view`, `halfWidth` by the height; `q`, `local` over `view` times `2.0` less `1.0`, its x times the [[view]]'s
   width over its height.
5. The pinhole, where `fisheye` is false: `direction`, the `normalize()` of `forward` plus `q.x` times `pinholeTan`
   times `right`, minus `q.y` times `pinholeTan` times `up`. Where `fisheye` is true, for now: `imageStore()` black,
   alpha `1.0`, and return.
6. Set `colour` to zero; `traceRayEXT()` from `eye` as App A's camera ray, greatest distance `1000.0`; store `colour`.
7. `sky.rmiss`: `colour`, the `mix()` of `kHorizon` and `kZenith` by the normalised direction's y, clamped to `0.0`
   and `1.0`.
8. `scene.rchit`: custom index `0`: the point hit; `kLightSquare` where the `floor()` of its x and of its z, as `int`s,
   add up to an even number, `kDarkSquare` otherwise. Else `kPillar` at the custom index, clamped to `1` and `8`,
   less `1`. Then the `mix()` of that and `kHorizon` by the distance, `gl_HitTEXT` times the `length()` of the
   direction, over `30.0`, clamped to `0.0` and `1.0`.

@rules
== The block, through the set
binding 2 a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` | the shader declares a `uniform` block there, and a set layout that disagrees with the shader is the layer's to report (Lesson 30, Step 3). Measured with the binding declared a storage buffer: the framework's allocator refused the set first, "one set of this [[layout]] needs 1 storage buffer descriptors, and a pool holds 0", and `Setup` failed, exit code 1, stage 4 (run b10).
binding 2 for `VK_SHADER_STAGE_RAYGEN_BIT_KHR` | the stage that reads it. Measured with the miss stage in its place: the layer reported, at the pipeline, "uses descriptor [Set 0, Binding 2, variable "camera"] (VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_MISS_BIT_KHR", and stage 4 stopped (run b09).
the pool holding one uniform buffer | a set is allocated from what its pool was made to hold (Lesson 30, Step 5). Measured with none: "one set of this [[layout]] needs 1 uniform buffer descriptors, and a pool holds 0", from the framework's allocator, and `Setup` failed, exit code 1, stage 4 (run b11).
`WriteBuffer()` of the camera buffer, from 0, the block's size | the shader reads the block's 64 bytes from where the binding points. Checked only by reading it.
== The pinhole
the ray through the pixel's centre | Measured through the corners: all seven checks passed (run b01). Half a pixel [[moves]] no pixel a check reads: checked only by reading it here, as Step 3 measured.
`- q.y` | launch y runs down the picture, the world's up up. Not turned over, the floor near the camera's feet came out sky, rgb(121, 153, 204), 6 of 7 (run b02).
the direction normalised | Not normalised, all seven checks passed (run b07): the sky normalises, and `gl_HitTEXT` is counted in lengths of the direction, which the fade multiplies by that length to get the distance. Checked only by reading it.

@checks

@hint
App A's Step 11, and Step 10's camera, are most of it: copy them, then change what this step lists. `halfWidth` is
a `uint`, and `gl_LaunchIDEXT.x` too: `half` is a word GLSL keeps for itself, and will not compile as a name. The trap:
the right half needs its own store and `return`, or its pixels trace with a direction never set.

@pseudo
lens.rgen:
    halfWidth = launch size .x / 2; fisheye = launch id .x >= halfWidth
    local = vec2(launch id .x - (fisheye ? halfWidth : 0), launch id .y)
            + 0.5
    view = vec2(halfWidth, launch size .y)
    q = (local / view * 2.0 - 1.0) * vec2(view.x / view.y, 1.0)
    if not fisheye:
        direction = normalize(forward + q.x * pinholeTan * right
                                      - q.y * pinholeTan * up)
    else: imageStore(black); return             (Step 17: the fisheye)
    colour = vec3(0.0)
    traceRayEXT(scene, Opaque, 0xFF, 0, 1, 0, eye, 0.001, direction,
                1000.0, 0)
    imageStore(picture, ivec2(launch id .xy), vec4(colour, 1.0))

scene.rchit:
    if custom index == 0:
        p = world origin + world direction * hit distance
        base = (floor(p.x) + floor(p.z)) even ? kLightSquare : kDarkSquare
    else: base = kPillar[clamp(custom index, 1, 8) - 1]
    d = hit distance * length(world direction)
    colour = mix(base, kHorizon, clamp(d / 30.0, 0.0, 1.0))

@mine

@seen Stage 3 stops at the fisheye's two checks, the sine and the cosine of Step 17. `RunApps` checks a shader's
methods before it runs the app, so the pinhole is first drawn at Step 17 too.

## Step 17 · The fisheye {think}

@job
`lens.rgen` again: the right half of the picture becomes the fisheye's [[view]], a circle as wide as the [[view]], 200 degrees
across. A pixel's ray turns away from `forward` by an angle in proportion to its distance from the circle's centre,
from 0 at the centre to half the angle of [[view]] at the rim, in the direction of the pixel from the centre. Outside the
circle, the pixel is black and no ray is traced.

@idea
1. **Distance becomes angle.** For an equidistant fisheye, `r = length(q)`: 0 at the circle's centre, 1 at its rim.
   The ray's angle from `forward` is `theta = r` times the block's `fisheyeHalf`: 0 to 100 degrees here. The pinhole's
   tangent grows without end towards 90 degrees; this angle just keeps going, past 90, a little behind the camera.
2. **Which way.** The ray leans towards the pixel: `around = q / r`, a unit vector in the [[view]], x to the right and y
   down, turned into the world as `around.x right - around.y up`, the same minus as the pinhole's.
3. **Cosine forward, sine across.** A unit direction `theta` from `forward` is `cos(theta) forward` plus
   `sin(theta)` times a unit vector at right angles to it: `forward`, `right` and `up` are at right angles, so the
   direction has length 1 without a `normalize`.
4. **The edges of the formula.** Outside the circle, r is more than 1, and the formula would give rays past the
   lens's angle: no such pixel belongs to the lens, so it is black and nothing is traced. At the centre r is 0 and
   `q / r` has no value: `around` is set to 0 there, and the ray is `forward`. The centre of a [[view]] of an even number
   of pixels falls between pixels, so no pixel here has r exactly 0; checked only by reading it.

@plan
1. `lens.rgen`, where `fisheye` is true, in place of the black store: `r`, the `length()` of `q`. If `r` is more than
   `1.0`, `imageStore()` black, alpha `1.0`, and return.
2. `theta`, `r` times the block's `fisheyeHalf`; `around`, `q` over `r` where `r` is more than `0.0`, otherwise a zero
   `vec2`.
3. `direction`, the `cos()` of `theta` times `forward`, plus the `sin()` of `theta` times `around.x` times `right`
   minus `around.y` times `up`.

@rules
`r > 1.0`: black, and no ray | "Outside the fisheye's circle, no ray" reads a corner. Measured with no test: the corner came out sky, rgb(136, 165, 210), 6 of 7 (run b04).
`theta = r` times `fisheyeHalf`, half the angle, in radians | "The fisheye sees 70 degrees to the right" reads the ray 0.70 of the radius out. Measured with the whole angle in the block: both fisheye pillar checks read the horizon's colour, and the floor below the centre came out paler, 4 of 7 (run b03).
`- around.y` | launch y runs down. Not turned over, the floor below the centre came out sky, rgb(52, 98, 179), 6 of 7 (run b05).
`cos(theta)` along `forward`, `sin(theta)` across | stage 3's two checks look for both. The two the other way round: 4 of 7, the three fisheye checks off the circle's centre failing (run b06). With the tangent in their place, a pinhole of the fisheye's angle, stage 3 stopped on both checks (run b15).

@checks

@hint
`length`, `cos` and `sin` are GLSL's. A `vec2(0.0)` is the zero vector. The trap: the block's `fisheyeHalf` is half
the angle already; do not halve it again.

@pseudo
else (the fisheye):
    r = length(q)
    if r > 1.0: imageStore(picture, ..., vec4(0, 0, 0, 1)); return
    theta = r * fisheyeHalf
    around = r > 0.0 ? q / r : vec2(0.0)
    direction = cos(theta) * forward
                + sin(theta) * (around.x * right - around.y * up)

@mine

@seen Both [[views]] are drawn now. On the left the pinhole: two pillars, their edges straight, on a floor whose lines stay
straight. On the right the fisheye, a circle with black corners: four pillars, the two the pinhole shows near its
middle and one more at each side, the outer two bent, and the floor's squares curving towards the rim.

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 120
RunApps.bat 120
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
with `--headless_surface`, the option of [Lesson 37](lesson:37#step-14), Step 14: the window path on a surface with
no screen. Each passed every check of its spec, with no error from the validation layer. What was kept of each run is
below: the framework's own line names the headless surface; its swapchain and its presents are Lesson 37's code, and
no line of theirs was kept here:

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed. These two apps have not been: on another GPU, the [[handle]] size and the two alignments may be
other numbers, and the binding table is laid out from the device's own, so its offsets change with them; the shadow
ray sent to the wrong miss index (Step 13) may give another wrong answer there, or the same.

Then play. App A has no options of its own: its sun is `kSunDirection`, in `sky.rmiss` and `surface.rchit`, and a
higher sun gives shorter shadows, a stone of height h casting one h over the tangent of the sun's height long. App B:
`--fisheye_fov 360 --width 768 --height 384` sees every direction at once, all eight pillars, the one behind the
camera spread around the circle's rim:

@image 120-fisheye360.png App B with `--fisheye_fov 360` (`renders/options.out`): the pillar behind the camera, at the rim, fills the circle's edge.

@box At work
A renderer's ray generation shaders are its cameras: one for the primary [[view]], often jittered within the pixel a
little each frame for antialiasing, and others for reflections or for baking light. Its miss shaders are as many as its
kinds of ray: the sky for what the camera sees, "nothing in the way" for shadows, an environment for reflections, each
reached by its own miss index. Lens models beyond the pinhole, fisheyes for domes and virtual reality, panoramas, are
a ray generation shader each: what a rasteriser cannot do with one matrix, a ray tracer does with a few lines.
@end

# Where this shows up next

- [Lesson 121](lesson:121) is closest hit and any hit.
- [Lesson 123](lesson:123) puts the binding table both apps lay out by hand into the framework.
