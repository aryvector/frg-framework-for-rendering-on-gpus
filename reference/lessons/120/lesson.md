lesson: 120
title: Ray generation and miss
emoji: 🌅
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 119, about ten minutes. A colleague's groups all name stage 0. Before you open a hint, say what a
`uint32_t` field holds after `Group g{}`.

@fixit 119a

# Before you start

@outcome
Two apps of yours that trace rays through a ray tracing pipeline, on your framework, and `RunApps` checks both. App A
is a plain at sundown. A ray generation shader sends one ray through each pixel. A miss shader paints the sky and the
sun's disc wherever a ray meets nothing. A closest-hit shader colours the sand and five standing stones and asks a
shadow ray whether the sun is seen; the shadow ray has its own miss shader. App B is the camera itself: a ring of
pillars seen from its middle through two lenses side by side, a pinhole and a fisheye, both ray generation shaders.
Measured first, on the course's GPU, with a small program in plain Vulkan: the frame four such shaders make, then the
camera's rays changed two ways and the shadow ray two ways.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The four shaders {background}

**What it is for.** Lesson 119 built a ray tracing pipeline: a list of stages the GPU calls, groups that name them, and
a shader binding table whose records a trace reads ([Lesson 119](lesson:119#step-1), Step 1). This lesson writes the
shaders it runs. The **ray generation** shader starts the rays: it runs once for each pixel and calls `traceRayEXT`. A
**miss** shader runs for a ray that meets nothing: here it paints the sky. A closest-hit shader runs for the nearest
thing a ray meets; here it only colours it, and Lesson 121 is about it. It may send a **shadow ray** of its own
towards a light, to ask whether anything is in the way.

The **miss index** picks which miss shader a ray runs. `traceRayEXT` names it, and the GPU reads the record at the
miss region's address plus the stride times the index. So the pipeline has two miss records: the camera's rays use 0,
the shadow rays 1.

**Where it sits.** Part 1 measures with a small program of its own, in plain Vulkan: a camera, a sky and three arrows,
drawn by four shaders.

| Shader | Its kind | What it does |
|---|---|---|
| `shader.rgen` | ray generation | for each launch [[id]] (its pixel), a ray through the pixel's centre from a camera at z 2, 60 degrees across, with miss index 0; the colour it brings back goes into the frame |
| `sky.rmiss` | miss, index 0 | the sky's colour in the ray's direction: warm looking down, blue looking up |
| `hit.rchit` | closest hit | the [[instance]]'s colour, and a shadow ray towards a light at (1, 1, 2), with miss index 1: shadowed, the colour is 35 per cent |
| `shadow.rmiss` | miss, index 1 | the light is seen: `lit = 1` |

The **payload** is the variable a ray carries out to the shader it runs, and back ([Lesson 119](lesson:119#step-2),
Step 2). The shader that traces declares it `rayPayloadEXT`; a shader the ray runs declares the same variable
`rayPayloadInEXT`, at the same location. `shader.rgen`'s `layout(location = 0) rayPayloadEXT vec3 colour` is the
`rayPayloadInEXT vec3 colour` at location 0 of `sky.rmiss` and `hit.rchit`. The shadow ray's is one `float`, `lit`:
`rayPayloadEXT` at location 1 in `hit.rchit`, `rayPayloadInEXT` at location 1 in `shadow.rmiss`.

**One ray, by numbers.** The ray through pixel (32, 0) meets nothing: `sky.rmiss` runs and the pixel is the sky's
blue, 93, 115, 172. The ray through (19, 19) meets the red arrow: `hit.rchit` runs, sends its shadow ray, which meets
nothing. So `shadow.rmiss` sets `lit` to 1 and the arrow is fully red, 230, 51, 51 (Step 2's first lines).

@figure camera

## Step 2 · Measured: the frame the four shaders make {background}

Lesson 114's three arrows and one thing more, a **blocker**: a small square at z 1.5, out of the camera's [[view]],
between the tip of the blue arrow and the light. The arrows lie in the plane z = 0 and the light is above them, so
without the blocker no shadow ray would ever meet anything. The arrows are stored in the top level as custom indices
2, 0, 1, not in the order of their numbers. That way a shader reading an [[instance]]'s place in place of its custom
index would show it.

The program is `renders/measure120.cpp`, built with MSVC 19.51 and run by `renders/make.py` on lavapipe (llvmpipe,
LLVM 21.1.7, a software GPU; Vulkan 1.4.318) with validation layer 1.4.357; everything it printed is in
`renders/make.out`. Its messenger keeps each error the layer reports and returns `VK_FALSE`, so the call goes on:
"layer: nothing" under a case means the layer reported no error in it.

@terminal renders/make.out 1-8

@image 120-right.png The frame, four times as large: the arrows against the sky, and the blue arrow's tip in the blocker's shadow.

243 arrow pixels fully lit, and 33 pixels of the blue arrow's tip at 35 per cent, (30, 45) among them at 18, 36, 80:
their shadow rays met the blocker. The sky runs from blue at the top row to warm at the bottom.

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

Sent to miss index 0, the shadow ray ran the sky shader, which writes a `vec3` into the payload; the shadow ray's
payload is one `float`. All 243 lit arrow pixels came out at 57 to 66 per cent, and the layer said nothing. The 33 in
the blocker's shadow did not change, since their shadow rays met the blocker and no miss shader ran. Vulkan forbids
it: a shader that declares a payload and traces needs "all shaders which may be invoked as part of that shader call"
to "declare an identical variable in the IncomingRayPayloadKHR Storage Class"
(`VUID-RuntimeSpirv-OpTraceRayKHR-11855`). What follows is this GPU's answer, not a rule of Vulkan's.

Starting at distance 0 instead of 0.001, the shadow ray changed {os|nothing here: no shadow ray reported a hit on the arrow
it starts from. Another GPU may report that hit and shadow the arrow by its own [[surface]].|32 of the 4,096 pixels here, and none
in the Windows recording, with an older lavapipe. The ray starts on the arrow itself, so a GPU may report a hit there and
shadow the arrow by its own [[surface]].} So the closest-hit shader
starts the ray at 0.001, off the [[surface]] it leaves.

## Step 5 · Two apps: stones at sundown, and two lenses {background}

Two apps of yours each build a ray tracing pipeline on your framework:

- the acceleration structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`;
- the pipeline with Lesson 119's `RtPipelineBuilder`;
- the shader binding table laid out by hand, as in Step 2's program.

The framework's own table comes in Lesson 123. Each app traces with `vkCmdTraceRaysKHR`, one ray for each pixel, into
an image of its own, and blits that onto the target.

**App A, stones at sundown.** A plain of sand, 4,000 across, five standing stones on it, the sun setting behind them,
4 degrees above the horizon and 12 to the right. A ray that meets nothing runs the sky's miss shader, miss index 0.
It paints the blend from a warm horizon to a deep blue zenith by how high the ray points, and the sun's disc, 2.2
degrees in radius, with a glow around it. A ray that meets the sand or a stone runs the closest-hit shader: the
material by the [[instance]]'s custom index, then a shadow ray towards the sun, miss index 1. The stones' shadows
reach towards the camera, and the faces the camera sees are in their own shadow, lit by the sky alone. The ray
generation shader stores each pixel encoded by the sRGB curve ([Lesson 46](lesson:46#step-2), Step 2).

@figure sky

**App B, two lenses.** A ring of eight coloured pillars, 5 from its middle, on a floor of squares a metre across, and
the camera in the middle, turned to the right by `--yaw` (20 degrees in the checks). The picture is two [[views]] side
by side, each 384 by 384. On the left, a **pinhole** 70 degrees across keeps straight lines straight and can never see
90 degrees or more from its centre. On the right, a **fisheye** 200 degrees across sees as far as 100 degrees from its
centre, beside and a little behind the camera. The fisheye bends every straight line that does not pass through its
centre. Outside the fisheye's circle no ray is traced. Where the camera stands, where it looks and how wide each lens
sees is a uniform block, read by the ray generation shader through the set.

@figure lenses

@image 120-reference-a.png,120-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 360, and App B, 768 by 384.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. The framework's messenger logs what the layer reports and lets the call go on (it
returns `VK_FALSE`). So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for, or does not compile.
- **Stage 4** stops: the app refused to run in `Setup`, crashed, did not finish, or ran and failed at its end on the
  count of the layer's errors.
- **Stage 5** fails some of the seven checks of the picture, and names them.

One run, a01, the sky's direction not normalised, stopped at stage 3:

@terminal renders/appvariants.out 23-32

The By-hand answers name the runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (120), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 120 | the sky reads the direction as traced, not normalised | stage 3 | "The sky makes the ray's direction a unit vector" |
| a29 | 120 | the angle's cosine from the distance between the directions | stage 3 | "The sun is found by its angle to the ray" |
| a28 | 120 | the sky's miss shader at `#version 450` | stage 3 | "ray tracing shaders require non-es profile with version 460 or above" |
| a02 | 120 | the disc where the dot product is less than the cosine | stage 5, 3 of 7 | the whole sky the sun's colour |
| a03 | 120 | the disc's radius given as 2.2, degrees | stage 5, 6 of 7 | no disc |
| a04 | 120 | the blend weight without its square root | stage 5, 4 of 7 | looking up, the horizon, the glow |
| a05 | 120 | the horizon's and the zenith's colours the other way round | stage 5, 4 of 7 | looking up, the horizon, the glow |
| a13 | 120 | the camera's direction not normalised | passes, 7 of 7 | none: the sky normalises again |
| a06 | 120 | the shadow ray sent to miss index 0 | stage 5, 6 of 7 | the sand in the sun darker |
| a07 | 120 | the shadow miss shader writes nothing | stage 5, 6 of 7 | the sand in the sun in shadow |
| a08 | 120 | `sunSeen` not set before the shadow ray | stage 5, 5 of 7 | the shadow and the stone's face lit |
| a09 | 120 | the shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT` | stage 4 | {os|the app did not finish: stopped after 300 seconds|the app crashed} |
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

Eight mistakes pass, each for a reason said where its code is written: a13 and b07 (Steps 10 and 16), b01 (Step 16),
a10, a16, a23 (Step 13), a24 (Step 11) and a27 (Step 8).
@end

# Part 2 · Where the code goes

## Step 7 · Two apps: App A in seven files, App B in six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/120a/Source/` (new) | `main.cpp`, `Sunset.hpp`, `Sunset.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/surface.rchit` | 8 to 13 |
| `Apps/120b/Source/` (new) | `main.cpp`, `Lens.hpp`, `Lens.cpp`, `Shaders/lens.rgen`, `Shaders/sky.rmiss`, `Shaders/scene.rchit` | 14 to 17 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Both READMEs give their shaders' declarations and constants: the sets, bindings, payload
locations and types are the contract between the shaders and the app, and between one shader and the next.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an
object of the framework's, which gives back what it holds when the app is destroyed. App A also uses
[Lesson 119](lesson:119) and [Lesson 46](lesson:46), App B [Lesson 30](lesson:30) and [Lesson 115](lesson:115), each
where a step needs it.

`RunApps.bat 120` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 120a` runs only App A. Run `RunApps.bat 120a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {quick sim=8}

App A's first form runs and makes a device that can build acceleration structures and run a ray tracing pipeline.
Each frame clears the whole target to the horizon's colour, until the rays draw (Step 11):

```
VkClearColorValue horizon{{1.00f, 0.42f, 0.12f, 1.f}};                 // kHorizon: red 1, green 0.42, blue 0.12, alpha 1
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};   // colour, level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** `Setup` runs one step, `"device"`: a device with the three extensions and the three features below
and a queue family that computes. Each frame clears the whole target to `kHorizon`, leaves it in `FinalLayout()`, and
submits once.

The extensions: `VK_KHR_acceleration_structure` (the structures and their builds), `VK_KHR_ray_tracing_pipeline` (the
pipeline, its groups' [[handles]] and the trace), and `VK_KHR_deferred_host_operations`, which the first requires. An
extension enabled is not its feature on: the features are `accelerationStructure`, `rayTracingPipeline` and Vulkan
1.2's `bufferDeviceAddress`, since a build and a trace name their buffers by device address. A
`DeviceFeatureSet` asks for each with `RequireExtension` and `Require` ([Lesson 06](lesson:6#step-16), Step 16), and
`ComputeOperations()` for a queue family that computes: a trace's command pool "must support VK_QUEUE_COMPUTE_BIT
operations" (`VUID-vkCmdTraceRaysKHR-commandBuffer-cmdpool`).

The target is in `UNDEFINED` at the start of every frame: it is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout `vkCmdClearColorImage` writes in, then to `FinalLayout()`, the layout the
framework captures it from.

**Also required.** The class `Apps::Sunset`, final, in `Source/Sunset.hpp` and `Source/Sunset.cpp`, `main.cpp` only
running it through `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21). One `Submit` a frame
(`Framework/App.hpp` refuses a second). The course's GPU has one queue family, which does everything
([Lesson 10](lesson:10#step-27), Step 27), so without `ComputeOperations()` all five stages pass (run a27): that
requirement is checked only by reading.

**Write** `main.cpp`, `Sunset.hpp` and `Sunset.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The plain and the stones {think sim=9}

One more step of `Setup`, `"scene"`, builds what the rays will meet: two bottom levels, the plain's square and a
stone's cube, and one top level of six [[instances]]. A stone's transform, worked for stone 1, the README's first row:

```
glm::mat4 one(1.f);
glm::mat4 scaled = glm::scale(one, {0.8f, 2.2f, 0.6f});                        // the cube, 1 across, now 0.8 by 2.2 by 0.6
glm::mat4 turned = glm::rotate(one, glm::radians(30.f), {0.f, 1.f, 0.f}) * scaled;   // then turned 30 degrees about y
glm::mat4 place = glm::translate(one, {-6.5f, 1.1f, -12.f}) * turned;          // then moved: its centre 1.1 up
glm::vec4 foot = place * glm::vec4(0.f, -0.5f, 0.f, 1.f);                       // (-6.5, 0, -12): its base on the plain
glm::vec4 side = place * glm::vec4(0.5f, 0.f, 0.f, 1.f);                        // (-6.154, 1.1, -12.2): 0.4 out, turned
```

A transform is read from the right, as matrices apply to a point. The cube, from -0.5 to 0.5, is scaled first, then
turned, then [[moved]], its centre half its height up so that its base is on the plain.
**The contract.** `"scene"` builds a bottom level of `Common::MakePlane(1, 1)` and one of `Common::MakeCube(1)`. Then
a top level of six records: the plain scaled by 4,000, custom index 0, and the README's five stones as above, custom
index 1. It logs `the plain and 5 stones: a top level of N bytes`; a failed build is `Setup`'s error.

The tools are older lessons': a bottom level is [Lesson 118](lesson:118#step-10)'s `BuildBottomLevel` (Step 10) of
[Lesson 114](lesson:114#step-8)'s `DescribeTriangles` (Step 8). That function names the mesh by device addresses, so
the mesh must be in buffers first ([Lesson 15](lesson:15#step-19), Step 19). A record is [Lesson
114](lesson:114#step-9)'s `MakeInstance` (Step 9). The three structures are members: the set names the top level (Step
11), and every trace reads all three.

@byhand
Q: Where are the plain's corners?
A: At x and z of 2,000 and -2,000: the square from -0.5 to 0.5, scaled by 4,000.
Q: Stone 1 with its centre at y 0, not 1.1?
A: Its base is at -1.1: half the stone is under the plain, and the checks that read its face and its shadow read other places. Checked only by reading: no run here changed it.
Q: Each stone [[moved]] first and turned after, `rotate * translate * scale`?
A: The [[move]] is turned too, about the plain's centre: stone 1 stands at (-11.63, 1.1, -7.14), not (-6.5, 1.1, -12). The stones stand elsewhere, and both checks that read a stone's face and its shadow read sand in the sun: 5 of 7 (run a30).
Q: Which custom index do the shaders read as the sand's material, and which as the stones'?
A: 0 and 1: the closest-hit shader picks its colour by it (Step 10). "Sand in the sun" reads one, "The stone's dark face" the other.

**Also required.** The mesh's two buffers with the usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`
(a build reads them) and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` (a buffer has a device address only with it).
[Lesson 115](lesson:115#step-6) measured each left out (its runs a07 and a12): stage 4 stopped.
If `MakeInstance` refuses a record, `Setup` fails with `InvalidArgument`: no run here made it refuse, so that is
checked only by reading.

**Write** the step `"scene"`, its function, and the three members.

@details Need a reminder? std::span of one object
`std::span(&x, 1u)` is a [[view]] of one object as a list of one: a function that takes a span of geometries can be
given a single geometry that way, with nothing copied.
@end

@nudge
The plain and the stone differ only in their mesh, their name and the member they fill. How many times do you need
to write the six lines of buffers and addresses?

@nudge
glm keeps a `mat4` column by column, as an `AsInstanceDesc`'s 16 floats are. Which glm function gives a pointer to
the first of them?

@mine

@seen Still stage 3: `Shaders/sky.rmiss` is Step 10's. The scene is first built when the app first runs, at Step 10.

## Step 10 · The camera, the sky and what a ray meets: three shaders {think sim=10}

Three shaders, new, in `Source/Shaders/`: `camera.rgen`, the ray generation shader; `sky.rmiss`, miss index 0; and
`surface.rchit`, the closest-hit shader. Their declarations and constants are the README's.

**The maths, whole.** A trace of width w by height h runs the ray generation shader once for each **launch [[ID]]**,
`gl_LaunchIDEXT`, out of the **launch size**, `gl_LaunchSizeEXT`. Each pixel gets one invocation, (x, y), with y
running down the picture. The pixel's centre, from -1 to 1, is `screen = ((x + 0.5) / w, (y + 0.5) / h) × 2 - 1`. The
camera at `kEye` looks along -z through a screen one unit in front of it. The screen's top edge is `kTanHalf` up, and
its side edge is the width's share of that across, w / h times `kTanHalf`. So the ray's direction is
`normalize(screen.x (w / h) kTanHalf, -screen.y kTanHalf, -1)`: y turned over, as Step 3 measured. The camera sets its
payload, `colour`, to 0, traces with miss index 0, and stores what came back.

The sky's miss shader reads the ray's direction, `gl_WorldRayDirectionEXT`, which need not have length 1 (checked only
by reading); it normalises it first. How high the ray points is the direction's y: 0 at the horizon, 1 straight up. The
blend weight is `up = sqrt(clamp(2.5 y, 0, 1))`, and the sky `mix(kHorizon, kZenith, up)`: the square root spreads the
blend over the lower sky, and from y = 0.4 up it is all zenith. The sun: the dot product of two unit vectors is the
cosine of the angle between them. So the disc is where `dot(direction, kSunDirection)` is more than the cosine of 2.2
degrees, `kSunCosRadius`. There the colour is `kSunColour`. Elsewhere the glow, `kSunColour × 0.6 ×` the dot product
(at least 0) to the power `kGlowPower`, 400, is added to the sky.

The closest-hit shader colours what the ray met: `kMaterial` by `gl_InstanceCustomIndexEXT`, Step 9's 0 or 1, lit by
the sky's and the sun's light together, everywhere for now. The shadows are Step 13's.

The top row's middle pixel, worked on the CPU in the shaders' steps:

```
glm::vec2 size{640.f, 360.f};                                      // the launch: the picture's width and height
glm::vec2 pixel{320.f, 2.f};                                       // one invocation's launch ID: the top row, the middle
glm::vec2 screen = (pixel + 0.5f) / size * 2.f - 1.f;              // (0.002, -0.986): its centre, -1 to 1, y down
glm::vec3 ray{screen.x * (size.x / size.y) * 0.40f, -screen.y * 0.40f, -1.f};   // (0.001, 0.394, -1): y turned up
glm::vec3 direction = glm::normalize(ray);                         // (0.001, 0.367, -0.930): 21.5 degrees up
float toSun = glm::dot(direction, kSunDirection);                  // 0.934: the cosine of 21 degrees, far from the disc
float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));    // 0.958: most of the way to the zenith
glm::vec3 sky = glm::mix(kHorizon, kZenith, up);                   // (0.081, 0.114, 0.312), in light
```

The glow there is 0.934 to the power 400, nothing. Stored by Step 12's curve, `sky` is the spec's "Looking up, the sky
is deep blue", 80, 95, 151.

@question 0.99926 0.000005
**The disc's edge.** `kSunCosRadius` is the cosine of the disc's radius, 2.2 degrees. To five places?
@hint
A calculator in degrees: cos 2.2.
@worked
0.99926. A direction is in the disc when its dot product with `kSunDirection` is more than this: closer to 1 is a
smaller angle.
@end

@question 0.127 0.002
**Near the horizon.** Pixel (20, 176), four rows above the horizon at the left, has a direction whose y is 0.0065.
What is `up`?
@hint
2.5 times y, clamped to 0 to 1, then its square root.
@worked
2.5 × 0.0065 = 0.01625, and its square root is 0.127: the sky there is almost `kHorizon`. Stored, it is the spec's
"At the horizon, the sky is warm", 241, 166, 106.
@end

@question 415 1
**The sun's column.** `kSunDirection` is (0.2074, 0.0698, -0.9758). Through which column x of the 640 does the ray
that points straight at the sun go?
@hint
Divide the direction by 0.9758 so that its z is -1, as the camera's ray is before `normalize`. Then its x is
`screen.x × (640 / 360) × 0.40`.
@worked
x is 0.2074 / 0.9758 = 0.2125, so `screen.x` = 0.2125 / (1.778 × 0.40) = 0.299, and the column is
(0.299 + 1) / 2 × 640 - 0.5 = 415.1: column 415. Its row works out the same way, 147.3, so the disc is centred near
(415, 148), where the spec's "The sun's disc" reads `kSunColour`, 243, 225, 179.
@end

@question 0.665 0.002
**The glow.** The ray through (415, 126), 22 rows above the disc's centre, is 2.59 degrees from the sun: its dot
product with `kSunDirection` is 0.99898. What is that to the power 400?
@hint
It is less than `kSunCosRadius`, so the pixel is outside the disc and gets the glow.
@worked
0.99898 to the power 400 is 0.665, so the glow adds 0.6 × 0.665 = 0.40 of `kSunColour` to the sky there: the spec's
"Just outside the disc, the glow", 237, 195, 171.
@end

**Write** the three shaders as the README declares them, the trace's arguments included (the box below names each).
Their edge cases:

- the pixel's centre, not its corner;
- `colour` stored as it is, alpha 1, for now (Step 12 encodes it);
- the disc where the dot product is strictly more than `kSunCosRadius`;
- `up` clamped before its square root, since a ray below the horizon has a negative y;
- the dot product at least 0 before the power;
- `base` at the smaller of the custom index and 1.

@details Deeper: traceRayEXT's eleven arguments
In order:

- the top level;
- the ray flags;
- the cull mask;
- the record offset and the record stride (which hit record a hit runs; 0 and 1 here, one hit group);
- the miss index;
- the origin;
- the least distance;
- the direction;
- the greatest distance;
- the location of the payload this ray carries.

`mix(a, b, w)` is `a` at a weight of 0 and `b` at 1. The
built-ins `gl_LaunchIDEXT` and `gl_LaunchSizeEXT` are `uvec3`: take `.xy` and make them a `vec2`.
@end

@byhand
Q: The sky not normalising the direction?
A: Stage 3 stops: "The sky makes the ray's direction a unit vector" looks for `normalize` (run a01), and the app is never run.
Q: The disc where the dot product is less than `kSunCosRadius`?
A: Every direction but the disc's is the sun's colour: looking up, the horizon, the disc and the glow fail, 3 of 7 (run a02).
Q: `kSunCosRadius` given as 2.2, the angle?
A: No dot product of two unit vectors is more than 1, so no direction is in the disc: "The sun's disc" fails, 6 of 7 (run a03).
Q: The blend weight without its square root, or the two colours the other way round?
A: Looking up, the horizon and the glow fail, 4 of 7, either way (runs a04 and a05). At the top row, 0.917 in place of 0.958.
Q: The cosine worked out from the distance between the two directions, 1 less half its square?
A: For unit vectors that is the same number. But stage 3's "The sun is found by its angle to the ray" looks for the dot product: 1 of 2, and the app is never run (run a29).
Q: `sky.rmiss` at `#version 450`?
A: Stage 3 stops: the compiler says "ray tracing shaders require non-es profile with version 460 or above" (run a28).
Q: The camera's direction not normalised?
A: All seven checks pass (run a13): the sky normalises again, and a hit's distance is counted in lengths of the direction, so the point hit is the same. Checked only by reading.

@nudge
Launch y runs down the picture; the world's y runs up. Where does the minus go?

@nudge
A ray just below the horizon has y -0.01. What does `sqrt` of 2.5 times that give, and what keeps it from happening?

@mine

@seen Every stage runs now. The app still clears the target to the horizon's colour, which Step 11 replaces with the
rays' picture, so every check reads that one colour: 0 of 7.

## Step 11 · The pipeline, the binding table and the trace {think sim=11}

Four more steps of `Setup` and a frame that traces:

- `"picture"`, the image the rays write;
- `"set"`, its set;
- `"pipeline"`, Step 10's three shaders in three groups;
- `"binding table"`, the buffer of records a trace finds the groups by, laid out by hand.

The table's offsets, worked with this GPU's numbers:

```
VkDeviceSize handleSize = 32, handleAlignment = 16, base = 32;           // this GPU's numbers (Lesson 119, Step 2)
VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);  // 32: one handle a record
VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);             // 32: the ray generation region, one record
VkDeviceSize missAt = raygenSize;                                        // 32: the miss region starts after it
VkDeviceSize hitAt = RayTracing::AlignUp(missAt + 1 * stride, base);     // 64: one miss record, on a multiple of 32
VkDeviceSize bytes = hitAt + stride;                                     // 96: the log's "96 bytes"
VkDeviceAddress address = 0x10010;                                       // a buffer at an address 16 past a multiple of 32
VkDeviceAddress start = RayTracing::AlignUp(address, base);              // 0x10020: the table starts 16 bytes in
```

A trace does not take the groups from the pipeline. For each ray it reads a record in memory: a group's [[handle]],
32 bytes here, which `vkGetRayTracingShaderGroupHandlesKHR` gives for every group, in group order. The table has a
region for each kind of shader: ray generation, one record; miss, a record a miss index; hit, one record for the one
hit group. Each region starts at a multiple of `shaderGroupBaseAlignment`, and the records inside one are a stride
apart, a multiple of `shaderGroupHandleAlignment` (Lesson 119, Step 2 measured all three). `AlignUp` is
[Lesson 114](lesson:114#step-10)'s (Step 10). The buffer's own address need not be a multiple of 32, so the buffer is
32 bytes larger than the table, and the table starts at the first multiple of 32 in it.

@figure table3

**The contract.** `Setup` runs `"picture"`, `"set"`, `"pipeline"` and `"binding table"` after `"scene"`; the table, laid
out from the device's own numbers, logs `the binding table: 96 bytes, the miss record at 32, the hit record at 64`.
Each frame traces one ray a pixel into the picture and blits it onto the target.

What each step must do, with the README's names (this is the task; the tools are older lessons'):

- `"picture"`: an image of the target's size, `R8G8B8A8_UNORM`, with storage and transfer-source usage
  ([Lesson 26](lesson:26#step-16), Step 16). With a window, the target is a swapchain's image, made without storage
  usage ([Lesson 37](lesson:37#step-16), Step 16), so the rays write an image of their own.
- `"set"`: one set of the README's binding 0, the picture, and binding 1, the top level, both for the ray generation
  stage. Binding 1 also for the closest-hit stage from Step 13, which will trace too
  ([Lesson 30](lesson:30#step-11), Step 11; [Lesson 31](lesson:31#step-11), Step 11).
- `"pipeline"`: Step 10's three shaders through [Lesson 119](lesson:119#step-9)'s `RtPipelineBuilder`, in the groups
  the table names, in its order. Groups 0, the camera, and 1, the sky, are general groups; 2, the [[surface]], is a
  triangle hit group. Recursion depth 1, since only the camera traces, and the set's [[layout]].
- `"binding table"`: a host-visible buffer `base` bytes larger than the table, which a trace can read as a binding
  table and by its device address. Each group's [[handle]] copied to its record. The three regions are the
  figure's, the callable region empty.
- The frame: the picture in the layout a storage image is written in, and the pipeline and the set bound for ray
  tracing. Then one trace over the target's width and height, then the picture blitted onto the target, which ends in
  its `FinalLayout()`.

@byhand
Q: A GPU whose handle is 48 bytes, the alignments 16 and 32 again: the stride, the ray generation region's size, the hit record's offset and the bytes?
A: 48; 64, the next multiple of 32; `AlignUp(64 + 48, 32)` = 128; 128 + 48 = 176. The table is laid out from the device's own numbers, never from 32.
Q: The table used from the buffer's own address, not [[moved]] up to a multiple of 32?
A: All seven checks pass, and the layer reports nothing (run a24). No run prints the address, so that it came at a multiple of 32 is only inferred from the layer's silence. Another allocator need not give one: checked only by reading.
Q: The ray generation region two records long, its stride one?
A: Stage 4 stops: "pRaygenShaderBindingTable->size (64) is not equal to stride (32)" (`VUID-vkCmdTraceRaysKHR-size-04023`, run a25).
Q: The pipeline built without the set's [[layout]]?
A: The layer reports, for each shader's binding, "uses descriptor [Set 0, Binding 1, variable "scene"] but the binding was not declared in the VkPipelineLayoutCreateInfo::pSetLayouts[0]". The call goes on, and the app crashes before its table is logged: `RunApps` prints exit code -1073741819, which is 0xC0000005, an access violation (the program touched memory it may not); stage 4 (run a15).
Q: The [[surface]] in a general group?
A: `Build` refuses: "group 3: a general group's stage must be ray generation, miss or callable; stage 3 is a closest-hit stage", and `Setup` fails at its pipeline step, exit code 1, stage 4 (run a17).

**Also required.** The table's buffer with the shader binding table usage and a device address
(`VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03684`, and the same for the other regions): checked only by
reading. The callable region all zeros: there is no callable shader, and `RunApps`, which fails a run on any validation
error, passes it. Without `rayTracingPipeline` (Step 8), the layer reports the finished app's four shader modules and
its pipeline, and stage 4 fails at the end, "The validation layer reported 5 error(s)" (run a26). The picture made
`R8G8B8A8_SRGB` crashes the app (Step 12, run a21).

**Write** `MakePicture`, `MakeSet`, `MakePipeline`, `MakeTable`, their steps and members, and the frame's trace and
blit in place of the clear.

@details Need a reminder? std::memcpy
`std::memcpy(to, from, n)` copies n bytes from one place in memory to another, whatever they hold. A [[handle]] is
opaque bytes, not a number to convert, so a byte copy is the way to put it into the mapped table.
@end

@nudge
The mapping's first byte is the buffer's own address. Where in the mapping is `start`?

@nudge
Which record does group 1's [[handle]] go to, and where does it sit in the vector the [[handles]] came in?

@mine

@seen The rays draw: the sky, the sun's disc and its glow, the plain and the stones, every face lit by the sun, since
nothing casts a shadow yet. The light is stored as it is, not as the numbers the picture needs: everything is too dark
and too red, and every check fails. Step 12 encodes it.

## Step 12 · Light, stored as numbers {quick sim=12}

`camera.rgen` again: each channel of the light the ray brought back goes through `Encode`, the sRGB curve of
[Lesson 46](lesson:46#step-2), Step 2, before it is stored. Every shader works in light, since light is what sums and
blends; the picture holds the numbers a PNG shown as sRGB needs. `Encode` worked on the CPU for the stone's dark face:

```
float face = 0.0252f;                                 // the stone's dark face, its red in light: 0.42 x 0.06
float stored = Encode(face);                          // 0.172: 1.055 x 0.0252 to the power 1/2.4, less 0.055
long byte = std::lround(stored * 255.f);              // 44: the check's red
float shortcut = std::pow(face, 1.f / 2.2f);          // 0.188: byte 48, four too many
```

**The contract.** `Encode(light)` clamps the light to 0 to 1, then gives `12.92 × light` up to 0.0031308 and
`1.055 × light^(1/2.4) - 0.055` above. The store writes each of `colour`'s three channels through it, alpha 1.

An `_SRGB` image would encode on the way in ([Lesson 46](lesson:46#step-5), Step 5). But the course's GPU does not let
`R8G8B8A8_SRGB` be a storage image: "VK_FORMAT_R8G8B8A8_SRGB with tiling VK_IMAGE_TILING_OPTIMAL doesn't support
VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT", then an access violation in the first frame (run a21). So no run here shows what
a store into one would do, and so the shader encodes, once, where it stores.

**Also required.** The clamp first: the glow added to the sky can pass 1. Alpha not encoded: it is 1. With the power
1/2.2 in place of the curve, the face is 48, 53, 67 and the two checks near black fail, 5 of 7 (run a19). Stored as it
is, 0 of 7 (run a18); decoded, the curve the wrong way round, 0 of 7 (run a20).

**Write** `Encode` and the store through it.

@mine

@seen The colours are right where nothing needs a shadow: the sky, the sun, the glow and the sand in the sun, 5 of 7.
The stone's shadow and its dark face are still lit, since nothing yet asks whether the sun is seen: Step 13.

## Step 13 · Shadows: a second miss shader, and a second record {think sim=13}

- `shadow.rmiss`, new, miss index 1;
- `surface.rchit` again, which now sends a shadow ray towards the sun and lets the sun's light in only where it is
  seen;
- in `Sunset.cpp`, the fourth stage and group, a miss region of two records, and a recursion depth of 2.

**The maths, whole.** A shadow ray asks one question: is anything between this point and the sun? It needs no colour
and no closest hit, so it stops at the first thing it meets (`gl_RayFlagsTerminateOnFirstHitEXT`) and skips the
closest-hit shader (`gl_RayFlagsSkipClosestHitShaderEXT`): only its miss shader can ever write. For a shadow ray that
meets a stone no shader runs, and its payload keeps what it held. So the closest-hit shader sets its own
outgoing payload, `sunSeen`, a `float` at location 1, to 0, in shadow, before it traces, and `shadow.rmiss` says
otherwise: 1, seen. The ray starts at the point hit, `gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT × gl_HitTEXT`,
0.001 along (Step 4), and goes towards `kSunDirection` as far as 10,000: the sun is a direction, not a point, so
every shadow falls the same way. The colour is `base × (kSkyLight + kSunLight × sunSeen)`.

Miss index 1 is the second record of the miss region: the shadow miss's group goes after the sky's, at `missAt` plus
one stride, and the region is two strides long. The groups are numbered as they are added, so the hit group becomes
group 3. The camera's closest-hit shader runs at recursion depth 1 and the shadow ray's miss shader at depth 2, so the
pipeline is built with a depth of 2. The new offsets, and the sand lit both ways:

```
VkDeviceSize stride = 32, missAt = 32;                                   // Step 11's
VkDeviceSize shadowAt = missAt + 1 * stride;                             // 64: miss index 1, the second record
VkDeviceSize hitAt = RayTracing::AlignUp(missAt + 2 * stride, 32);       // 96: after two miss records
glm::vec3 sand{0.55f, 0.36f, 0.20f};                                     // kMaterial[0], the custom index 0
glm::vec3 seen = sand * (kSkyLight + kSunLight * 1.f);                   // (0.556, 0.252, 0.096): the shadow miss ran
glm::vec3 hidden = sand * (kSkyLight + kSunLight * 0.f);                 // (0.033, 0.029, 0.028): sunSeen kept its 0
```

@figure table

@question 128 0
**The log line.** How many bytes does the table now take, which the log names with `2 miss records at 32`?
@hint
The hit record after two miss records, at the next multiple of 32, and one stride for it.
@worked
`hitAt` is 96, and 96 + 32 = 128: `the binding table: 128 bytes, 2 miss records at 32, the hit record at 96`.
@end

@question 51 0
**The shadow, stored.** `hidden`'s red is 0.033 in light. Which byte does Step 12's curve store for it?
@hint
0.033 is above 0.0031308: `1.055 × 0.033^(1/2.4) - 0.055`, times 255.
@worked
0.033 to the power 1/2.4 is 0.241; 1.055 × 0.241 - 0.055 = 0.200, and 0.200 × 255 = 51. The whole pixel is 51, 47,
47: the spec's "A stone's shadow on the sand".
@end

@question 188 0
**The wrong miss index.** Sent to miss index 0, the shadow ray runs the sky's shader. It is aimed along
`kSunDirection`, inside the disc, so the sky writes `kSunColour`, and its first float, 0.90, lands in the shadow ray's
one `float`. Which red byte is the sand in the sun then?
@hint
`sunSeen` is 0.90 in place of 1: `0.55 × (0.06 + 0.95 × 0.90)`, then the curve.
@worked
0.55 × 0.915 = 0.503 in light, stored 188. Run a06 measured 188, 132, 84 where the spec wants 197, 137, 87: "Sand in
the sun" fails, 6 of 7. A `vec3` written into a `float` breaks Step 4's rule.
@end

@question 42.9 0.1
**A shadow's length.** The sun is 4 degrees above the horizon. How long is the shadow of a stone 3 tall?
@hint
The height over the tangent of the sun's height.
@worked
3 / tan 4° = 3 / 0.0699 = 42.9: long shadows, reaching towards the camera.
@end

**Write** `shadow.rmiss` and the shadow ray in `surface.rchit` as the README declares them. Their edge cases: `sunSeen`
set to 0 before the trace, never after; the three flags together; miss index 1 and payload location 1. And in
`Sunset.cpp`, the maths' second paragraph:

- the shadow miss's stage and general group after the sky's;
- the hit group now group 3;
- a miss region of two records;
- depth 2;
- the log line of the first question.

@byhand
Q: The shadow miss shader writing nothing?
A: Every shadow ray leaves `sunSeen` at 0: the sand in the sun is in shadow, 51, 47, 47, and "Sand in the sun" fails, 6 of 7 (run a07).
Q: `sunSeen` not set before the trace?
A: It holds whatever it held: here the shadow came out fully lit, 197, 137, 87, and the stone's face 174, 144, 118, 5 of 7 (run a08). An unset payload has no defined value.
Q: The shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT`?
A: By the flags, the closest-hit shader would run for each shadow ray that meets a stone, write its `vec3` into the shadow ray's one `float`, and trace again from there. A payload of the wrong type, and shaders deeper than the depth of 2: both undefined. That is reasoning; no run shows it. What was measured: {os|the app never finished its first frame. `RunApps` stopped it after 300 seconds, stage 4 (run a09), and a run given 1,500 seconds, while other runs shared the machine, finished `Setup` and no frame either (`renders/a09long.out`).|the app finished `Setup` and then crashed with a segmentation fault, stage 4 (run a09). On Windows it did not crash, but it never finished its first frame, not even in 1,500 seconds.}
Q: Without `gl_RayFlagsTerminateOnFirstHitEXT`?
A: All seven checks pass (run a10): the trace looks on for the nearest hit, but a hit is still a hit, and no miss shader runs. The flag saves work; no check can see it.
Q: The shadow ray from distance 0, or traced away from the sun?
A: From 0, the sand's shadow ray reported a hit on the plain it leaves: the sand in the sun is in shadow, 6 of 7 (run a11){os|, unlike Step 4's arrows|}. Away from the sun, the stone's shadow is lit, 6 of 7 (run a12).
Q: The shadow's group added before the sky's, the table as it is?
A: The camera's rays run the shadow miss, which writes 1.0 into the first float of their `vec3`: the sky is pure red, 255, 0, 0. And the shadow rays run the sky's, as run a06's: 2 of 7 (run a14).
Q: The shadow miss's record left all zeros?
A: No shader runs for a shadow ray that meets nothing: the sand in the sun is in shadow, 6 of 7 (run a22). The specification's Ray Tracing chapter says a record of all zeros acts as a group with no shaders; no rule of the registry and no run here checks that sentence, only that no shader ran.
Q: The miss region one record long, or the recursion depth left at 1?
A: Both pass all seven checks, and the layer says nothing (runs a23 and a16): this GPU read past the region, and traced deeper than it was told. The size is what the trace may read. A trace "must not cause a shader call instruction to be executed from a shader invocation with a recursion depth greater than the value of maxPipelineRayRecursionDepth used to create the bound ray tracing pipeline" (`VUID-vkCmdTraceRaysKHR-maxPipelineRayRecursionDepth-03679`): checked only by reading.

@nudge
For a shadow ray that meets a stone, which shader runs and writes `sunSeen`? So which value must it hold before the
trace?

@nudge
The shadow ray's payload is at location 1 in `surface.rchit`. Which argument of `traceRayEXT` names it?

@nudge
Group numbers follow the order the groups are added. If the shadow's group comes third, what number does the hit
group get, and which constant must change?

@mine

@seen App A is finished. Each stone throws a long shadow over the sand, towards the camera and away from the low sun
behind the stones, and the faces of the stones the camera sees are dark: the sun does not reach them, and the sky's
light alone does.

## Step 14 · App B: the app, its options, and the camera's block {think sim=14}

App B's first form: `main.cpp`, `Lens.hpp` and `Lens.cpp`. The class `Apps::Lens` declares three options: the
pinhole's angle, the fisheye's and the camera's turn. It makes App A's device and writes the camera, worked out from
the options, into a uniform block of 64 bytes, laid out as the shader reads it. Each frame clears the target to the
sky's colour at the horizon, `0.80f, 0.86f, 0.92f`. The block, and the camera at `--yaw 20`, the spec's:

```
Lens::CameraBlock sample{};                                         // 64 bytes: four times 16
size_t pinholeTanAt = offsetof(Lens::CameraBlock, pinholeTan);      // 12: right after eye's three floats
size_t forwardAt = offsetof(Lens::CameraBlock, forward);            // 16: a vec3 starts on a multiple of 16
size_t upAt = offsetof(Lens::CameraBlock, up);                      // 48: after right and an unused float
float turn = glm::radians(20.f);                                    // --yaw 20: 0.349 radians
glm::vec3 forward{std::sin(turn), 0.f, -std::cos(turn)};            // (0.342, 0, -0.940): 20 degrees right of -z
glm::vec3 right{std::cos(turn), 0.f, std::sin(turn)};               // (0.940, 0, 0.342): at right angles to it
float pinholeTan = std::tan(glm::radians(70.f) * 0.5f);             // 0.700: the tangent of 35 degrees
float fisheyeHalf = glm::radians(200.f) * 0.5f;                     // 1.745: 100 degrees, in radians
```

A uniform block's members sit where std140 puts them: a `vec3` starts on a multiple of 16 bytes, and a `float` after
it fills its last 4. [Lesson 88](lesson:88#step-2), Steps 2 and 3, measured where members sit, the second under
std140. So a C++ struct of `glm::vec3`, `float`, four times, puts every member where the shader reads it.

@figure block

**The contract.** The constructor declares `--pinhole_fov` (70), `--fisheye_fov` (200) and `--yaw` (0) with `AddOption`
([Lesson 37](lesson:37#step-17), Step 17). `Setup` runs `"device"`, as App A's, then `"camera"`. It refuses an angle
out of range with `InvalidArgument` and the README's sentence before any buffer is made. Then it puts the block in a
uniform `HostBuffer` and logs `the camera: a pinhole of 70 degrees, a fisheye of 200, turned 20; its block 64
bytes`.

A pinhole's screen is one unit in front of the eye, so its edge is at the tangent of half its angle. That tangent
grows without end towards 90 degrees: an angle of 180 or more has no pinhole. A fisheye's rim is half its angle from
the centre, and 360 is every direction there is.

@byhand
Q: `CameraBlock` with its four `vec3`s first and the two floats after them?
A: C++ puts `forward` at 12, `right` at 24, `up` at 36, the floats at 48 and 52, 56 bytes; the shader reads `forward` from 16 and `right` from 32. Every pillar check fails, 3 of 7 (run b08), and the log says "its block 56 bytes".
Q: `--pinhole_fov 180`, and `--fisheye_fov 0`?
A: Each ends `Setup` with its sentence, "--pinhole_fov must be more than 0 and less than 180" and "--fisheye_fov must be more than 0 and at most 360", exit code 1 (`renders/options.out`). No check of `RunApps` uses another value: checked by that run only.
Q: An unturned camera, `--yaw 0`? And `--yaw 90`?
A: `forward` (0, 0, -1) and `right` (1, 0, 0); at 90, `forward` (1, 0, 0) and `right` (0, 0, 1).
Q: The buffer made with storage usage, not uniform?
A: The layer reports the set's write, "buffer was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER", and stage 4 stops (run b12).

**Also required.** The class `Apps::Lens`, final, its block public as `Lens::CameraBlock`, members in the shader's
order: `eye`, `pinholeTan`, `forward`, `fisheyeHalf`, `right`, `unused0`, `up`, `unused1`. `eye` (0, 1.5, 0) and `up`
(0, 1, 0). The angles in the block in radians.

**Write** `main.cpp`, `Lens.hpp` and `Lens.cpp`: the options, `"device"`, `"camera"` and the clear.

@details Need a reminder? offsetof
`offsetof(T, m)` is the number of bytes from the start of a `T` to its member `m`, worked out by the compiler. It is
how you read where C++ put a member, to compare with where the shader reads it.
@end

@nudge
`glm::vec3` is 12 bytes. After `eye`, where would `forward` start if nothing filled the 4 bytes before 16?

@nudge
`std::tan` and `std::sin` take radians. Which of the three options must be turned into radians, and which is halved?

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/lens.rgen`, Step 16's.

## Step 15 · The floor and the pillars {quick sim=15}

One more step of `Setup`, `"scene"`: App A's two lambdas again, for a floor and a ring of eight pillars. Pillar 2, by
numbers:

```
uint32_t k = 2;                                                       // pillar 2
float around = glm::radians(45.f * static_cast<float>(k));            // 1.571: 90 degrees to the right of straight ahead
glm::vec3 at{5.f * std::sin(around), 1.5f, -5.f * std::cos(around)};  // (5, 1.5, 0): to the camera's right
uint32_t customIndex = 8u - k;                                        // 6: its colour, kPillar[5]
uint32_t record = 1u + k;                                             // 3: its place in the top level, after the floor
```

**The contract.** `"scene"` builds a bottom level of `Common::MakePlane(1, 1)` and one of `Common::MakeCube(1)`. Then
a top level of nine records, in this order:

- the floor, scaled by 400, custom index 0;
- then pillar k for k from 0 to 7, the cube scaled by (0.6, 3, 0.6) and [[moved]] to `at`, custom index 8 - k.

It logs `the floor and 8 pillars: a top level of N bytes`.

A pillar's colour is its custom index, which the closest-hit shader reads; its record's place in the top level, the
[[instance]]'s [[id]], is never the same number ([Lesson 115](lesson:115#step-2), Step 2 measured the difference).

**Also required.** Measured with each pillar's custom index its place, k + 1: every pillar check reads another
pillar's colour, 3 of 7 (run b14); with the colour by `gl_InstanceID` in the shader, the same (run b13).

**Write** the step `"scene"`, its function and its three members.

@mine

@seen Still stage 3. The scene is first built when the app first runs, at Step 17.

## Step 16 · The pinhole, and the set, the pipeline and the table {think sim=16}

`Lens.cpp` gains App A's `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, with a third binding in the set,
and three shaders, new: `lens.rgen`, the two lenses, of which this step writes the pinhole; `sky.rmiss`; and
`scene.rchit`.

**The maths, whole.** The launch covers the whole picture, 768 by 384. Its left half, x less than `halfWidth`, the
width over 2, is the pinhole's [[view]]; its right half the fisheye's. `q` is the pixel's place in its own [[view]]:
the column within the [[view]] (x, or x - `halfWidth`) and the row, each plus 0.5, over the [[view]]'s size, times 2,
less 1. Its x is then multiplied by the [[view]]'s width over its height (1 here: both [[views]] are square). The
pinhole is App A's camera in the block's terms: a screen one unit along `forward`, `q.x pinholeTan` across along
`right` and `q.y pinholeTan` down. So `direction = normalize(forward + q.x pinholeTan right - q.y pinholeTan up)`,
traced from the block's `eye` to 1,000. For now the right half stores black, alpha 1, and returns.

The sky is `mix(kHorizon, kZenith, y)`, y the normalised direction's, clamped to 0 to 1. The closest-hit shader
colours a pillar `kPillar` at its custom index less 1 (clamped to 1 to 8). It colours the floor, custom index 0, by
the square the point hit is in: `kLightSquare` where `floor(x) + floor(z)`, as integers, is even, `kDarkSquare` where
it is odd. Then everything fades into `kHorizon` with its distance, `gl_HitTEXT × length(gl_WorldRayDirectionEXT)`,
over 30. App B stores its colours as they are: its README says "this app does not encode them (App A does)", and its
checks read the stored numbers.

The spec's first pixel, worked on the CPU:

```
uint32_t width = 768, height = 384, halfWidth = width / 2;            // 384: each view 384 by 384
glm::vec2 local{92.f + 0.5f, 200.f + 0.5f};                           // pixel (92, 200), in the left view: the pinhole's
glm::vec2 view{static_cast<float>(halfWidth), static_cast<float>(height)};   // (384, 384)
glm::vec2 q = local / view * 2.f - 1.f;                               // (-0.518, 0.044): left of centre, a little below
glm::vec3 direction = glm::normalize(forward + q.x * pinholeTan * right - q.y * pinholeTan * up);   // 19.9 degrees left
```

(`forward`, `right`, `up` and `pinholeTan` are Step 14's, at `--yaw 20`.) The ray is 19.9 degrees left of `forward`,
which is 20 degrees right of the ring's front. It meets pillar 0, custom index 8, 4.70 away. The spec's "The
pinhole sees the pillar ahead" reads `kPillar[7]` faded by 4.70 / 30: 226, 110, 177.

@question 0.669 0.001
**The next pillar.** The spec's second pixel is (320, 200). What is its `q.x`?
@hint
(320 + 0.5) / 384 × 2 - 1.
@worked
320.5 / 384 = 0.835, × 2 - 1 = 0.669. The ray is `atan(0.669 × 0.700)` = 25.1 degrees right of `forward`: pillar 1,
45 degrees right of the ring's front, custom index 7, stored in the top level as record 2.
@end

@question 32.8 0.1
**The feet.** Pixel (230, 370) has `q` = (0.201, 0.930). How many degrees below level does its ray point?
@hint
Work the direction with the trace's numbers and read its y: the angle is the arcsine of y.
@worked
`forward + 0.140 right - 0.651 up`, normalised, has y = -0.542, and arcsin 0.542 is 32.8 degrees: down, towards the
floor 1.5 below the eye.
@end

@question -2 0
**The square.** That ray meets the floor at x 1.092, z -2.055. What is `floor(x) + floor(z)`?
@hint
`floor` goes down: `floor(-2.055)` is -3.
@worked
1 + (-3) = -2, even: a light square, faded by its distance, 2.77 over 30. The spec's "The floor near the camera's
feet" reads 216, 217, 207.
@end

**Write** the pinhole's half of `lens.rgen` as the README declares it (the block at set 0, binding 2, `uniform Camera`,
read as `camera.eye` and the rest), the right half black for now, `sky.rmiss` and `scene.rchit`. The edge cases: the
pixel's centre; the right half's store followed by a `return`, or its pixels trace with a direction never set; no
variable named `half`, a word GLSL reserves (checked only by reading). And in `Lens.cpp`, App A's `"picture"`,
`"pipeline"`, `"binding table"` and frame (Step 11), with App B's three shaders, one record a region. Also its
`"set"`, with a third binding, the README's binding 2, the camera's uniform buffer ([Lesson 30](lesson:30#step-11),
Step 11; [Lesson 31](lesson:31#step-11), Step 11). All three bindings are for the ray generation stage only: it is the
one shader that reads the camera, and no shader of App B traces from a hit.

@byhand
Q: The rays through the pixels' corners?
A: All seven checks pass (run b01): half a pixel [[moves]] no pixel a check reads. Step 3 measured what it [[moves]]: checked only by reading here.
Q: `+ q.y` in place of `- q.y`?
A: The ray through (230, 370) goes 32.8 degrees up, into the sky: the floor near the feet comes out sky, 121, 153, 204, 6 of 7 (run b02).
Q: The pinhole's direction not normalised?
A: All seven checks pass (run b07): `gl_HitTEXT` is counted in lengths of the direction, which the fade multiplies by that length to get the distance. Checked only by reading.
Q: Binding 2 declared for the miss stage, not ray generation?
A: The layer reports, at the pipeline, "uses descriptor [Set 0, Binding 2, variable "camera"] (VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_MISS_BIT_KHR", and stage 4 stops (run b09).
Q: Binding 2 a storage buffer, or a pool with no uniform buffer?
A: The framework's allocator refuses the set: "OutOfMemory: one set of this [[layout]] needs 1 storage buffer descriptors, and a pool holds 0: raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet" (run b10). Run b11's message is the same with "1 uniform buffer descriptors". `Setup` fails, exit code 1, stage 4.

@nudge
Both halves of the launch run the same shader. Which number tells an invocation which half it is in?

@nudge
`q` runs from -1 to 1 down the [[view]]. Which sign puts a pixel below the centre below `forward`?

@mine

@seen Stage 3 stops at the fisheye's two checks, the sine and the cosine of Step 17. `RunApps` checks a shader's
methods before it runs the app, so the pinhole is first drawn at Step 17 too.

## Step 17 · The fisheye {think sim=17}

`lens.rgen` again: the right half becomes the fisheye's [[view]], a circle as wide as the [[view]], 200 degrees across.

**The maths, whole.** An equidistant fisheye turns each pixel's ray away from `forward` by an angle in proportion to
the pixel's distance from the circle's centre. That distance is `r = length(q)`: 0 at the centre, 1 at the rim. The
angle is `theta = r × fisheyeHalf`: 0 to 100 degrees here. Where the pinhole's tangent grows without end towards 90
degrees, this angle keeps going, past 90, a little behind the camera.

The ray leans towards the pixel: `around = q / r`, a unit vector in the [[view]], x to the right and y down, turned
into the world as `around.x right - around.y up`, the same minus as the pinhole's. A unit direction `theta` from
`forward` is `cos(theta) forward + sin(theta)` times a unit vector at right angles to it; `forward`, `right` and `up`
are at right angles, so the direction has length 1 with no `normalize`.

Two edges. Outside the circle r is more than 1: no direction belongs to that pixel, so it is black, alpha 1, and no ray
is traced. At the centre r is 0 and `q / r` has no value: `around` is 0 there, and the ray is `forward`. The centre of
a [[view]] of an even number of pixels falls between pixels, so no pixel here has r exactly 0: checked only by reading.

The spec's pixel 70 degrees to the right, worked on the CPU:

```
glm::vec2 local{710.f - 384.f + 0.5f, 192.f + 0.5f};                  // pixel (710, 192), in the right view: the fisheye's
glm::vec2 q = local / 384.f * 2.f - 1.f;                              // (0.701, 0.003): right of the circle's centre
float r = glm::length(q);                                             // 0.701: 0 at the centre, 1 at the rim
float theta = r * fisheyeHalf;                                        // 1.223 radians: 70 degrees from forward
glm::vec2 around = q / r;                                             // (1.000, 0.004): towards the pixel, y down
glm::vec3 direction = std::cos(theta) * forward + std::sin(theta) * (around.x * right - around.y * up);   // length 1
```

`forward` points 20 degrees right of the ring's front, so this ray points 90 degrees right of it: pillar 2, custom
index 6, which the pinhole cannot see. The spec's "The fisheye sees 70 degrees to the right" reads 75, 120, 230.

@question 64.8 0.1
**To the left.** Pixel (451, 192) has r = 0.648. How many degrees from `forward` is its ray?
@hint
`theta` is r times 100 degrees.
@worked
0.648 × 100 = 64.8 degrees, to the left: 45 degrees left of the ring's front, pillar 7, custom index 1, which the spec's
"and 65 degrees to the left" reads.
@end

@question 82.6 0.1
**Below the centre.** Pixel (576, 350) has `q` = (0.003, 0.826). Its angle from `forward`?
@hint
r is the length of `q`, almost its y.
@worked
r = 0.826, so 82.6 degrees, and `- around.y up` turns it downwards: it meets the floor 1.51 away, a dark square, the
spec's "Below the fisheye's centre, the floor", 71, 76, 84.
@end

@question 1.41 0.01
**The corner.** Pixel (767, 0), the top right corner. What is its r?
@hint
`q` is (0.997, -0.997).
@worked
The square root of 2 × 0.997², 1.41: outside the circle, so it is black and nothing is traced, the spec's "Outside the
fisheye's circle, no ray".
@end

**Write** the fisheye in place of the black store: r, the test of the circle and its black store and `return`,
`theta`, `around` with its 0 at the centre, and `direction`. The block's `fisheyeHalf` is half the angle already.

@byhand
Q: The whole angle in the block, not half?
A: At r = 0.70, `theta` is 140 degrees, behind the camera: both fisheye pillar checks read the horizon's colour and the floor below the centre comes out paler, 4 of 7 (run b03).
Q: No test of the circle?
A: The corner traces a ray 141 degrees from `forward` and comes out sky, 136, 165, 210, 6 of 7 (run b04).
Q: `+ around.y up`?
A: The pixel below the centre looks 82.6 degrees up and comes out sky, 52, 98, 179, 6 of 7 (run b05).
Q: Sine and cosine the other way round?
A: Near the centre the ray points 90 degrees out, not along `forward`: the three fisheye checks off the centre fail, 4 of 7 (run b06).
Q: The tangent in their place, a pinhole of the fisheye's angle?
A: Stage 3 stops on both of its checks, which look for `sin` and `cos` (run b15).
Q: `--fisheye_fov 360`?
A: `fisheyeHalf` is 180 degrees: the rim's rays point straight behind, `-forward`, and all eight pillars are in the circle (Step 18's picture).

@nudge
What does `q / r` give where r is 0, and what direction should the centre's ray have?

@nudge
Which of `cos(theta)` and `sin(theta)` must be 1 at the centre?

@mine

@seen Both [[views]] are drawn now. On the left the pinhole: two pillars, their edges straight, on a floor whose lines
stay straight. On the right the fisheye, a circle with black corners. It has four pillars: the two the pinhole shows
near its middle and one more at each side, the outer two bent. The floor's squares curve towards the rim.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 120
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on Windows
with lavapipe, with the course's [[reference]] framework in place of yours. In a window, `RunApps.bat 120a window` and
`RunApps.bat 120b window`; both finished apps ran so here, each capture checked against its spec, with no error from
the validation layer (`renders/window.out`):

@terminal renders/window.out

These apps ran only on lavapipe. On another GPU the [[handle]] size and the two alignments may be other numbers; the
table is laid out from the device's own, so its offsets change with them.

Then play. App A has no options of its own: its sun is `kSunDirection`, in `sky.rmiss` and `surface.rchit`. A higher
sun gives shorter shadows: a stone of height h casts one h over the tangent of the sun's height long. App B with
`--fisheye_fov 360 --width 768 --height 384` sees every direction at once: all eight pillars, the one behind the
camera spread around the circle's rim.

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
