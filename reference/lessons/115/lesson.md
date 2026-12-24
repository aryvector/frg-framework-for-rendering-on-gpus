lesson: 115
title: BLAS and TLAS
emoji: 🌳
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then fourteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 114, about ten minutes. A colleague's conversion piles every instance up at the centre. Before
you open a hint, say which of the sixteen floats holds element (r, c) of a matrix stored column by column.

@fixit 114a

# Before you start

@outcome
The course's first ray-traced frames, from two apps of yours on your framework, and `RunApps` checks both. App A is a
chain of twelve links: one mesh in one bottom-level acceleration structure, and twelve [[instances]] of it in a
top-level one, each with its own place. App B is a chequered planet with a moon, a lamp and shadows: two meshes, two
bottom levels, and four [[instances]]. Each one's custom index is its material, and its mask says which rays may hit
it. Both apps build their structures by hand, with Vulkan's own calls, and trace them from a compute shader with a ray
query. Measured first, on the course's GPU:

- what the top level adds to each [[instance]], read the right way and the wrong way;
- the masks changed;
- the memory one mesh a hundred times takes, instanced and merged.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then fourteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the top level adds {background}

Lesson 114 put one mesh in a BLAS and three [[instances]] of it in a TLAS. A scene has several meshes, so several
BLASes, and the TLAS holds an [[instance]] record for each place one of them appears. Besides its transform and its
BLAS, each record carries two more numbers:

- the **custom index**, 24 bits, any number the application chooses. The specification calls it "a 24-bit
  application-specified index value accessible to ray shaders in the InstanceCustomIndexKHR built-in". Every
  quotation of the specification here is from Vulkan-Docs version 1.4.357. Here, which material the
  [[instance]] has.
- the **mask**, 8 bits. A ray carries a **cull mask**, and "The [[instance]] may only be hit if
  `Cull Mask & instance.mask != 0`". Here, which rays see the [[instance]]. The shader never reads the mask: the
  traversal compares it with the ray's cull mask and skips what shares no bit.

A shader can also ask for the hit's **instance [[id]]**: the [[instance]]'s position in the TLAS's array, which is only
the order the records were written in.

The scene: the arrow and a glass panel, the glass above the arrows at z = 0.5, and four [[instances]] written in an
order that is not the order of their custom indices.

@figure table

## Step 2 · Measured: the material by custom index, and by position {background}

One ray per pixel of a 64 by 64 frame, straight down from z = 1, cull mask 0x01. Each pixel is the material of the
custom index it hits (`renders/measure115.cpp`, plain Vulkan, run by `renders/make.py`; what it printed is in
`renders/make.out`). Validation layer 1.4.357 on lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the course's software
GPU, with MSVC 19.51:

@terminal renders/make.out 1-10

@image 115-right.png,115-id.png Left: the material by custom index, four times as large. Right: by instance [[id]], the position in the top level.

By custom index, each arrow has its own material and the glass is not seen. By instance [[id]], the red arrow, at
position 2, is blue; the blue one, at position 1, green; the green one, at position 3, grey. Nothing reported either:
both are valid numbers to read. Built in another order, the scene would keep its custom indices and change its
positions.

## Step 3 · Measured: the masks {background}

@terminal renders/make.out 11-18

@image 115-cull.png The rays with cull mask 0xFF: the glass, grey, covers the green arrow but for its tail.

@figure masks

With a cull mask of 0xFF, every [[instance]] can be hit, and the rays stop at the glass: 675 grey pixels, 16 of the
green arrow's 128 left, its tail, past the glass's lower edge. The glass with mask 0x03 shares bit 0x01 with the rays,
and the picture is the same. A mask hides an [[instance]] only from rays whose cull mask has none of its bits.

## Step 4 · Measured: one mesh a hundred times {background}

What the device asks for when the same mesh appears 100 times: once in a BLAS and 100 [[instances]] in a TLAS, against
all 100 copies merged into one BLAS. `vkGetAccelerationStructureBuildSizesKHR` reads the counts, not the data, so no
buffer is needed to ask:

@terminal renders/make.out 19-26

@figure sizes

For the arrow, 17,944 bytes instanced against 31,232 merged: 1.7 times. For a mesh of 3,000 triangles, 329,640
against 31,199,992: 94.6 times, since merging stores every triangle a hundred times and the TLAS's 17,624 bytes do not
grow with the mesh. A copy that [[moves]] on its own needs an [[instance]] anyway; one that never [[moves]] can be
merged, at that price.

## Step 5 · Two apps: a chain, and a planet {background}

Steps 1 to 4 measured a top level with a program in plain Vulkan. Now two apps of yours each build one and trace it.
Lesson 118 writes the framework's builder for acceleration structures. Until then there is none, and both apps build
theirs by hand: the sizes asked for, a buffer, the structure made on it, scratch memory, the build, a barrier. That is
on purpose: Lesson 118's builder then does what you have already written.

@figure levels

**App A, a chain.** Twelve links closed into a ring. A link is a torus of 2,304 triangles, and it is in memory once:
one bottom level, 239,608 bytes on the course's GPU. The top level, 2,112 bytes, holds twelve records: each names the
link's bottom level and gives it a place, a turn and a move, with every second link laid flat. A compute shader
traces the picture, a ray for each pixel. The camera is the one a rasteriser would have: the rays run from the near
plane to the far plane of its view volume (Lesson 24). A link is coloured by its custom index, its number around
the chain, lit by a normal the shader works out in the link's own space, and faded with depth.

**App B, a planet.** Two bottom levels: a sphere of 3,968 triangles, 412,704 bytes, and a square of two triangles,
208 bytes. Four records in a top level of 712 bytes: the planet, the lamp, the floor and the moon, stored in that
order. Three of them are the one sphere, at three sizes. Each record's custom index is its material, 1, 3, 0 and 2:
not the order they are stored in, so a shader that reads the position shows it, as in Step 2. And each has a mask.
The shader sends two kinds of ray: from the eye, with cull mask 0x01, and from each point it sees towards the lamp,
with 0x02, to find the shadows. The lamp's sphere has mask 0x01: seen by the first kind, skipped by the second, which
would otherwise always stop at it. The picture is 500 by 300.

@image 115-reference-a.png,115-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 500 by 300.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`, without the Why and Hint paragraphs under a failed check. Each run's messenger is FRG's
own, which logs what the layer reports and lets the call go on (the tests' messenger would stop the call). A run named
a.. changes App A, b.. App B. A mistake shows in one of three ways:

- **Stage 3** stops: the shader lacks an instruction the spec looks for, or has one it forbids.
- **Stage 4** stops: the layer reported something and the run fails at its end on the count of errors; or `Setup`
  refused to go on; or the app crashed.
- **Stage 5** fails some of the checks of the picture (6 for App A, 8 for App B), and names them.

One run, a10, the device made without `VK_KHR_deferred_host_operations`:

@terminal renders/appvariants.out 199-217

Most of the structures' own mistakes stop at stage 4: a usage a buffer lacks, a feature the device lacks, a descriptor
never written, an address off its alignment, a structure never destroyed. Three are stopped before Vulkan is asked,
each with a sentence: `DeviceAddress` refuses a buffer without its usage (a12), and `MakeInstance` refuses a record
(a27, b19). Nine pass every check, each for a reason said where its code is written. The By-hand answers name the
runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (115), or an older one the apps use (114, 24, 56). The
Step column is the step that writes the code.

| Run | Lesson | Step | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|---|
| a01 | 115 | 12 | the top level built with a count of 1 | stage 5, 1 of 6 | only link 0 is traced: the five checks on other links read sky |
| a02 | 115 | 12 | no custom index set: all 0 | stage 5, 1 of 6 | every link is link 0's red |
| a03 | 115 | 9 | the query never walked: no `rayQueryProceedEXT` | stage 3 | "The shader walks each ray through the top level" |
| a04 | 115 | 9 | the colour by [[instance]] [[id]] | stage 3 | "A link's colour comes from its custom index" |
| a05 | 115 | 11 | a structure's buffer without `ACCELERATION_STRUCTURE_STORAGE` usage | stage 4 | a validation error at `vkCreateAccelerationStructureKHR`; `Setup` fails |
| a06 | 115 | 11 | the scratch without `STORAGE_BUFFER` usage | stage 4 | a validation error at each build |
| a07 | 115 | 10 | the mesh's buffers without `BUILD_INPUT_READ_ONLY` usage | stage 4 | two validation errors at the bottom level's build |
| a08 | 115 | 8 | the device without `accelerationStructure` | stage 4 | a validation error at each of the extension's three calls made; `Setup` fails |
| a09 | 115 | 8 | the device without `rayQuery` | stage 4 | a validation error at the shader's module |
| a10 | 115 | 8 | the device without `VK_KHR_deferred_host_operations` | stage 4 | a validation error at `vkCreateDevice` |
| a11 | 115 | 8 | the device without `bufferDeviceAddress` | stage 4 | a validation error at every address asked for |
| a12 | 115 | 10 | the mesh's buffers without `SHADER_DEVICE_ADDRESS` usage | stage 4, exit code 1 | `DeviceAddress` refuses; `Setup` fails |
| a13 | 115 | 13 | the top level not written into the set | stage 4 | a validation error at the dispatch |
| a14 | 115 | 11 | no barrier after a build | passes, 6 of 6 | none |
| a15 | 115 | 11 | the scratch address not rounded up | passes, 6 of 6 | none |
| a16 | 115 | 11 | `Cleanup` destroys nothing | stage 4 | "2 leaked objects" when the device is destroyed |
| a17 | 115 | 12 | the records at the buffer's own address, not rounded up | passes, 6 of 6 | none: every buffer's address here is a multiple of 16 |
| a18 | 115 | 12 | the records 4 bytes past the rounded address | stage 4 | a validation error at the top level's build |
| a19 | 115 | 14 | the normal left in the link's own space | stage 5, 2 of 6 | four checks: links lit as if they lay as the mesh was made |
| a20 | 115 | 14 | the hit taken in the world, not in the link's space | stage 5, 3 of 6 | three checks: links lit wrongly |
| a21 | 115 | 9 | the committed intersection read without the test for a hit | stage 4, exit code -1073741819 | the app crashed: 0xC0000005, an access violation |
| a35 | 115 | 8 | the device without `ComputeOperations()` | passes, 6 of 6 | none |
| a22 | 114 | 12 | the link [[moved]], then turned | stage 5, 0 of 6 | every check: each link swung to another place |
| a23 | 114 | 12 | the matrix given row by row | stage 5, 1 of 6 | every link at the middle: the five checks on links read sky |
| a24 | 114 | 12 | every link laid flat | stage 5, 2 of 6 | four checks |
| a36 | 114 | 12 | no link laid flat | stage 5, 3 of 6 | three checks |
| a25 | 114 | 12 | the turn about y the other way | stage 5, 5 of 6 | the upright link at the side |
| a26 | 114 | 12 | the quarter turn about x made last | stage 5, 4 of 6 | the two checks on link 2 |
| a27 | 114 | 12 | the bottom level's address left out of the record | stage 4, exit code 1 | `MakeInstance` refuses link 0; `Setup` fails |
| a28 | 24 | 13 | glm's `perspective`: OpenGL's clip space | stage 5, 1 of 6 | upside down, and the near part of the view volume missing |
| a29 | 24 | 9 | y flipped again in the shader | stage 5, 2 of 6 | upside down |
| a30 | 24 | 9 | the ray started at clip depth -1 | stage 5, 1 of 6 | every link fainter than it should be |
| a31 | 24 | 9 | no divide by w | stage 5, 1 of 6 | all sky |
| a32 | 24 | 13 | the matrix not inverted | stage 5, 1 of 6 | all sky |
| a33 | 24 | 13 | [[view]] times projection | stage 5, 1 of 6 | all sky |
| a34 | 24 | 9 | the ray through the pixel's corner | passes, 6 of 6 | none |
| b01 | 115 | 18 | the lamp's mask 0x03 | stage 5, 3 of 8 | all in shadow: the lamp's own sphere stops every ray towards it |
| b02 | 115 | 18 | the lamp's mask 0x02 | stage 5, 2 of 8 | all in shadow, and the lamp not seen |
| b03 | 115 | 18 | every mask 0x01 | stage 5, 7 of 8 | no shadow |
| b04 | 115 | 18 | no mask set: every one 0xFF | stage 5, 3 of 8 | all in shadow |
| b05 | 115 | 21 | the rays towards the lamp with cull mask 0xFF | stage 5, 3 of 8 | all in shadow |
| b06 | 115 | 16 | the eye's rays with cull mask 0xFF | passes, 8 of 8 | none |
| b07 | 115 | 21 | no second ray | stage 5, 7 of 8 | no shadow |
| b08 | 115 | 21 | the second query never walked | stage 5, 7 of 8 | no shadow |
| b09 | 115 | 21 | the second ray started on the [[surface]] itself | stage 5, {os|6|5} of 8 | {os|the two checks on the planet: it shadows itself|the two checks on the planet and the moon's: they shadow themselves} |
| b25 | 115 | 21 | the second query without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 8 of 8 | none |
| b10 | 115 | 18 | the top level built with a count of 3 | stage 5, 7 of 8 | no moon |
| b11 | 115 | 18 | every record naming the sphere's bottom level | stage 5, 4 of 8 | the floor's record is a sphere 32 across, the eye inside it |
| b12 | 115 | 17 | the vertex stride 12, not 32 | stage 5, 3 of 8 | the meshes are splinters |
| b13 | 115 | 20 | the planet's squares counted in the world | stage 5, 5 of 8 | the squares do not lean with the planet |
| b14 | 115 | 20 | the normal left in the [[instance]]'s own space | stage 5, 5 of 8 | the planet and the moon lit as if they stood straight |
| b15 | 115 | 18 | the lamp [[moved]], then scaled | stage 5, 7 of 8 | the lamp's sphere is not where the light is |
| b16 | 115 | 19 | the lamp's position never pushed | stage 4 | a validation error at the dispatch |
| b17 | 114 | 18 | each custom index the record's position | stage 5, 1 of 8 | the planet in the floor's material, the lamp not a lamp |
| b18 | 114 | 16 | the material by [[instance]] [[id]] | stage 3 | both of the shader's checks |
| b19 | 114 | 18 | a custom index with bit 24 set | stage 4, exit code 1 | `MakeInstance` refuses [[instance]] 0; `Setup` fails |
| b20 | 114 | 16 | the custom index not limited to 3 | passes, 8 of 8 | none |
| b21 | 56 | 19 | the group counts rounded down | stage 5, 6 of 8 | the last columns and the last rows never written |
| b22 | 56 | 16 | the pixel from `gl_LocalInvocationID` | stage 5, 0 of 8 | every group writes the same 8 by 8 pixels |
| b23 | 56 | 16 | no test of the picture's size in the shader | passes, 8 of 8 | none |
| b24 | 56 | 19 | the groups worked out for 16 by 16 | stage 5, 1 of 8 | a quarter of the picture written |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. Seven more runs, each a change to the same [[reference]] apps with the same layer and GPU, are in
`renders/more.out`; each is quoted in the step it belongs to.
@end

@details Deeper: six of the mistakes, as RunApps captured them
App A with each link [[moved]] before it is turned, so it swings round the origin to another place, two links to each
of six places (run a22). And with glm's own `perspective` in place of `Common::Perspective`. That turns the picture
upside down and starts its rays a good way into the view volume, so the near side of the chain is cut open (run a28):

@image 115-a22-moved-then-turned.png,115-a28-opengl-projection.png Left: App A with each link [[moved]], then turned (run a22). Right: with OpenGL's projection (run a28).

App B with each custom index its record's position: the planet has the floor's material, the lamp's sphere the
planet's, the floor the moon's, and the moon shines (run b17). With the lamp's mask 0x03: every ray towards the lamp
stops at the lamp's own sphere, and nothing is lit (run b01):

@image 115-b17-custom-index-the-position.png,115-b01-lamp-mask-03.png Left: App B with each custom index its record's position (run b17). Right: with the lamp's mask 0x03 (run b01).

The group counts rounded down: the last four columns and the last four rows are never written, and show whatever the
picture's memory held (run b21). And every record naming the sphere's bottom level, the floor's too (run b11). The
floor's record, scaled by 16, is a sphere 32 across with the eye inside it, and its chequered inside is all around:

@image 115-b21-groups-rounded-down.png App B with the group counts rounded down (run b21): look at the right edge and the bottom edge.

@image 115-b11-one-bottom-level.png App B with every record naming the sphere's bottom level (run b11, captured in a second run of the same change, `renders/more.out`).
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/115a/Source/` (new) | `main.cpp`, `Chain.hpp`, `Chain.cpp`, `Shaders/chain.comp` | 8 to 14 |
| `Apps/115b/Source/` (new) | `main.cpp`, `Planet.hpp`, `Planet.cpp`, `Shaders/planet.comp` | 15 to 21 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. App A's README also gives the link's mesh, two short functions to copy: the checks read
its picture to the pixel. And this lesson is about what is built from a mesh, not about making one. Both READMEs give
their shader's first lines: GLSL 4.60, the ray query extension and a uniform that is an acceleration structure are
syntax new to the course. And those lines are the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, and `ExecuteIteration` records and
submits one frame. `Cleanup` gives back what the app made itself, and `main.cpp` is the one line that runs it. Each
app also uses two older lessons, where it needs them:

- App A: [Lesson 114](lesson:114) (the mesh's description, the [[instance]] records, `AlignUp`) and
  [Lesson 24](lesson:24) (clip space and the view volume, gone through backwards, from a pixel to a ray).
- App B: Lesson 114 (the custom index's 24 bits) and [Lesson 56](lesson:56) (a picture whose sides are not multiples
  of the group).

`RunApps.bat 115` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 115a` runs only App A. Run `RunApps.bat 115a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {think sim=8}

App A's first form runs. It checks its options, makes a device that can build acceleration structures and trace ray
queries, and each frame clears the target to the night sky:

```
VkClearColorValue sky{{0.035f, 0.045f, 0.085f, 1.f}};   // the README's sky, each channel from 0 to 1
long red = std::lround(sky.float32[0] * 255.f);         // 9: the byte the capture holds; green 11, blue 22
```

**The contract.** `Setup` refuses a `--links` that is odd, below 6 or above 20 with `InvalidArgument`, before any
device is made. Then it runs one step, `"device"`: a device whose queue family computes, with the three extensions and
the three features below. Each frame clears the whole target to the sky, leaves it in `FinalLayout()`, and submits once.

What the device needs, one new name at a time. An **extension** adds calls and types to Vulkan; a **feature** is a
switch inside one, off until the device is made with it on. Enabling an extension does not turn its feature on.

| Asked for | Kind | Why |
|---|---|---|
| `VK_KHR_acceleration_structure` | extension | the structures and their builds |
| `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_ray_query` | extension | any shader may trace a ray |
| `rayQuery` of `VkPhysicalDeviceRayQueryFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_deferred_host_operations` | extension | the first extension requires it, even in an app that never defers |
| `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features` | feature | a build reads every input by its address |

`RequireExtension` and `Require` of a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) ask for them;
`ComputeOperations()` asks for a queue family that can dispatch, since the trace is a compute shader. `CreateDevice`
([Lesson 37](lesson:37#step-16), Step 16) chooses a GPU that has all of it and makes the device, or returns the error.
The framework sees `bufferDeviceAddress` and makes its allocator hand out memory with addresses
([Lesson 37](lesson:37#step-15), Step 15).

@byhand
Q: `--links 7`?
A: `Setup` returns before any device: "InvalidArgument: --links must be even, from 6 to 20; it is 7", exit code 1 (`renders/options.out`). Flat and upright links take turns, so an odd chain would end with two of a kind side by side. No check of `RunApps` runs another number: checked only by trying it.
Q: The device made without `VK_KHR_deferred_host_operations`?
A: Stage 4 stops: the layer reports at `vkCreateDevice` "Missing extension required to enable device extension VK_KHR_acceleration_structure", `VUID-vkCreateDevice-ppEnabledExtensionNames-01387` (run a10, Step 6).
Q: Without the feature `accelerationStructure`?
A: Stage 4 stops: "accelerationStructure feature was not enabled" at each of the three calls of the extension the app got to make, the sizes, the create and the destroy (run a08).
Q: Without `rayQuery`? Without `bufferDeviceAddress`?
A: The shader's module is reported, "SPIR-V Capability RayQueryKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)", `VUID-VkShaderModuleCreateInfo-pCode-08740` (run a09). Without the second, "The bufferDeviceAddress feature must be enabled." at each of the five `vkGetBufferDeviceAddress` calls (run a11). Stage 4 stops on both.
Q: Without `ComputeOperations()`?
A: All five stages pass (run a35): the course's GPU has one queue family, and it computes. Checked only by reading.

**Also required.** The class `Apps::Chain`, final, in `Source/Chain.hpp` and `Source/Chain.cpp`, `main.cpp` only
running it, and the options `--links` (12 when not given) and `--eye_angle` (0), as the README names them. The target
is in `UNDEFINED` at the start of every frame: transitioned ([Lesson 26](lesson:26#step-14), Step 14) to
`TRANSFER_DST_OPTIMAL` for the clear, and to `FinalLayout()` after it. One `Submit` a frame (`Framework/App.hpp`
refuses a second).

**Write** `main.cpp`, `Chain.hpp` and `Chain.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
`Require` takes a pointer to a member. How do you write a pointer to the member `rayQuery` of its structure?

@nudge
A wrong `--links` should cost nothing. Where in `Setup` is the cheapest place to refuse it?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The shader: one ray for each pixel {think sim=9}

`Shaders/chain.comp`, new, the lesson's own: one invocation for each pixel sends one ray through the top level, and
writes the sky if the ray hits nothing, or the colour the link's custom index picks. No app uses it yet: after this
step `RunApps` compiles it, checks it, and runs the app. Step 14 comes back to it for the shading.

@figure ray

**The maths, whole.** A rasteriser takes a point of the world to clip space with projection times [[view]], divides by
w, and maps x and y from -1 to 1 onto the pixels ([Lesson 24](lesson:24#step-5), Step 5). The shader goes the other
way. The pixel's centre, half a pixel in from its corner, over the size, times 2, less 1, is its clip x and y. No flip
of y: clip space's y already runs down, as the picture's rows do. The view volume keeps depth from 0 at the near plane
to 1 at the far plane ([Lesson 24](lesson:24#step-2), Step 2). So under the pixel lie the clip points (x, y, 0, 1) and
(x, y, 1, 1). The app pushes `clipToWorld`, the inverse of projection times [[view]] (Step 13). It takes each point back
to the world times a w of its own; dividing x, y and z by that w gives the point. The ray starts at the near point;
its direction is the step to the far point over its length, the **reach**; it ends at the reach.

The link's colour is its custom index on a colour wheel: with `turn` the index over the number of links, each channel
is `0.5 + 0.5 cos(2π (turn + offset))`, the offsets 0, 1/3 and 2/3. For the picture's middle, and for link 3:

```
glm::mat4 worldToClip = Common::Perspective(glm::radians(45.f), 1.f, 3.5f, 7.5f)
                        * Common::LookAt(glm::vec3{0.f, 2.6f, 4.6f}, glm::vec3{0.f});
glm::mat4 clipToWorld = glm::inverse(worldToClip);               // what the app pushes (Step 13)
glm::vec4 nearPoint = clipToWorld * glm::vec4(0.f, 0.f, 0.f, 1.f);   // the middle at depth 0: its w is 0.286
glm::vec3 origin = glm::vec3(nearPoint) / nearPoint.w;                // (0, 0.878, 1.553): 3.5 from the eye
glm::vec4 farPoint = clipToWorld * glm::vec4(0.f, 0.f, 1.f, 1.f);    // the middle at depth 1
float reach = glm::length(glm::vec3(farPoint) / farPoint.w - origin); // 4: from the near plane to the far plane
float turn = 3.f / 12.f;                                          // link 3 of 12
glm::vec3 base = 0.5f + 0.5f * glm::cos(6.2831853f * (turn + glm::vec3(0.f, 1.f / 3.f, 2.f / 3.f)));   // purple
```

`base` is (0.5, 0.067, 0.933): half the red, almost no green, almost all the blue.

**The query, in four calls** (GLSL 4.60 with `GL_EXT_ray_query`). A `rayQueryEXT` is a local variable.
`rayQueryInitializeEXT(query, scene, flags, cullMask, origin, tMin, direction, tMax)` starts it: `scene` is the top
level, `gl_RayFlagsOpaqueEXT` says every triangle is opaque, so the walk needs no help from the shader.
`rayQueryProceedEXT(query)` walks it, through the top level and, under each [[instance]] the ray reaches, the bottom
level; it returns false when the walk is over. The walk keeps the nearest hit, the **committed intersection**. Asked
with a second argument `true`, `rayQueryGetIntersectionTypeEXT` is `gl_RayQueryCommittedIntersectionTriangleEXT` for a
hit and something else when there is none. `rayQueryGetIntersectionInstanceCustomIndexEXT` is the hit [[instance]]'s
custom index, an `int`.

@question 0.998 0.001
**Another pixel.** The picture is 512 wide. What is the clip x of pixel 511's centre?
@hint
The pixel plus 0.5, over the width, times 2, less 1.
@worked
511.5 / 512 = 0.99902; times 2 less 1 is 0.998. Pixel 0's is -0.998: the centres never reach the edges, -1 and 1.
@end

@question 238 1
**Another link.** Link 9, the far side's yellow-green. Its green byte?
@hint
turn = 9 / 12 = 0.75; green's offset is 1/3.
@worked
2π (0.75 + 0.333) is 390 degrees, whose cosine is 0.866: 0.5 + 0.433 = 0.933, and 0.933 × 255 = 238. Its blue is
17.
@end

@question 0 0
**Half way round.** Custom index 6 of 12. Its red byte?
@hint
turn = 0.5: the cosine of half a turn.
@worked
cos(π) = -1, so 0.5 - 0.5 = 0. Link 0's red is 255: the wheel puts opposite links in opposite colours.
@end

**Write** `chain.comp`: the README's first lines (version 460, `GL_EXT_ray_query`, the picture at binding 0, the top
level at binding 1, the block of `clipToWorld` and `links`). Add local size 8 by 8, a constant `kSky` of (0.035,
0.045, 0.085), and `main` as the maths gives it, with cull mask 0xFF and least distance 0. Its edge cases:

- an invocation whose pixel is outside the picture returns;
- each point divided by its own w;
- the query walked until `rayQueryProceedEXT` returns false;
- the committed type tested before the custom index is asked for;
- a ray that hits nothing keeps `kSky`;
- one `imageStore` at the pixel, alpha 1.

@details Deeper: the flag, the mask, and why depth 0
`gl_RayFlagsOpaqueEXT` says what is true of the mesh: `TriangleMeshDesc`'s `opaque` starts true (Lesson 114, Step 8).
Every link's mask is the description's 0xFF, and a cull mask of 0xFF shares a bit with any mask that is not 0: nothing
is hidden in this app. Depth -1 is where OpenGL's near plane is, not Vulkan's: a ray started there begins in front of
the near plane. With least distance 0 and direction one long, the distance t of a hit is a length in the world. And t
over the reach is how far the hit is between the two planes, which Step 14 uses.
@end

@byhand
Q: The loop of `rayQueryProceedEXT` left out?
A: Stage 3 stops: it looks for `OpRayQueryProceedKHR`, which the call compiles to (run a03). Run alone, without the stages, every pixel of the picture is the sky, rgb(9, 11, 22) (`renders/more.out`, a-not-walked): a query never walked commits nothing.
Q: The custom index read without the test of the committed type?
A: The app crashed at stage 4, exit code -1073741819: 0xC0000005, an access violation (run a21). A ray that hit nothing has no committed [[instance]] to ask about.
Q: The colour taken from `rayQueryGetIntersectionInstanceIdEXT`, the [[instance]] [[id]]?
A: In this app record i has custom index i, so the picture would be the same. Stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` instead, and stops (run a04).
Q: y flipped again? The ray started at clip depth -1? No divide by w?
A: Upside down, 2 of 6 (run a29). Every hit farther along the ray and every link fainter, 1 of 6 (run a30). No ray meets the chain: all sky, 1 of 6 (run a31).
Q: The ray through the pixel's corner, not its centre?
A: The picture [[moves]] by half a pixel and all six checks pass (run a34): each reads a pixel well inside what it reads. Checked only by reading.

@nudge
Two points of clip space lie under the pixel. What are their third and fourth numbers?

@nudge
The query has walked. What must you know about the committed intersection before you ask it for a custom index?

@mine

@seen Every stage runs now. Stage 3 finds both instructions in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky. One check passes, the one that reads the sky inside the chain; the five that read a link fail.

## Step 10 · One link, where a build can read it {quick sim=10}

`MakeLink`, a step `"link"` after `"device"`, puts the README's link into two buffers a build can read:

```
std::vector<glm::vec3> points = TorusVertices();             // 1152: 48 rings of 24 points
std::vector<uint32_t> indices = TorusIndices();              // 6912: 2 triangles for each of 1152 quads
size_t vertexBytes = points.size() * sizeof(glm::vec3);      // 13824: 12 bytes a point, nothing between
```

**The contract.** `MakeLink` makes two host-visible buffers with `HostBuffer` ([Lesson 15](lesson:15#step-19),
Step 19), the points and the indices, each with the usages `ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
`SHADER_DEVICE_ADDRESS_BIT`, and keeps both and both counts as members. A buffer that cannot be made is its error.

A build reads its inputs by address ([Lesson 114](lesson:114#step-8), Step 8), so each buffer must have one, and must
be allowed to feed a build. The buffers are members because Step 11's build reads them after this function returns.

**Also required.** `TorusVertices` and `TorusIndices` exactly as the README gives them: the checks read the picture to
the pixel. Without the first usage, the layer reports "has no buffer(s) associated that are valid" for both addresses
at Step 11's build, `VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673`, and stage 4 stops (run a07). Without
the second, `DeviceAddress` ([Lesson 15](lesson:15#step-18), Step 18) refuses, "this buffer was made without
VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address", and `Setup` fails at Step 11's step with exit
code 1 (run a12).

**Write** `MakeLink`, the README's two functions, and the step `"link"`.

@details Need a reminder? std::span
`std::span<const T>(v)` [[views]] a vector's elements without copying them: a pointer and a count. `HostBuffer` takes a
span of anything trivially copyable and copies its bytes. `MoveInto` puts a `Result`'s value into a member and returns
a `Result` of nothing: the error, if there was one.
@end

@mine

@seen The same picture. The app's log, `Apps/115a/Output/RunApps/Chain.log`, has one more `Setup: step` line, step 2 of 2, `link`, with its time: the framework logs each step of `Setup` so (`Framework/Steps.hpp`; run a10's log in Step 6 shows `Setup: step 7 of 7, pipeline: 75.0 ms`).

## Step 11 · A build, by hand: the bottom level {think sim=11}

`BuildStructure` builds one acceleration structure from one geometry; `BuildLink`, a step `"bottom level"`, builds the
link's bottom level with it; and `Cleanup` destroys it. The description and the scratch address, worked on the CPU
with Lesson 114's functions (the addresses are made up; a real one comes from `DeviceAddress`):

```
RayTracing::TriangleMeshDesc mesh{0x10000u, 1152u, sizeof(glm::vec3)};   // the points: address, count, stride 12
mesh.indexAddress = 0x20000u;
mesh.indexCount = 6912u;
std::vector<std::string> problems = RayTracing::ValidateTriangles(mesh);   // empty: nothing to refuse
RayTracing::BlasGeometry link = RayTracing::DescribeTriangles(mesh);       // link.range.primitiveCount: 2304
VkDeviceSize alignment = 128u;                                  // a scratch alignment some GPU asks for
VkDeviceAddress scratch = 0x30008u;                             // where a scratch buffer happens to start
VkDeviceAddress used = RayTracing::AlignUp(scratch, alignment); // 0x30080: 120 bytes in, within the 128 added
```

**The contract.** `BuildStructure(type, geometry, primitives, out)` asks the sizes and makes the structure's buffer
and the structure on it. It builds it with scratch at an aligned address and a barrier after, and fills `out`: the
handle, the buffer, the address and the size. `BuildLink` refuses a mesh `ValidateTriangles` refuses with
`InvalidArgument`, builds the bottom level, and logs "one link: 2304 triangles, a bottom level of N bytes"; `Cleanup`
destroys it.

A structure owns no memory: it lives in a buffer made for it. Its size is the driver's business, so the build is first
described. `vkGetAccelerationStructureBuildSizesKHR` reads the description and the count, no data. It answers with two
sizes, the structure's and the **scratch**'s: working memory the build needs only while it runs. Scratch is named
by an address that must be a multiple of the device's `minAccelerationStructureScratchOffsetAlignment`: 8 on the
course's GPU (Lesson 114's `renders/make.out`); the specification allows up to 256. So the scratch buffer is made that
many bytes larger than asked, and its address rounded up with `AlignUp` ([Lesson 114](lesson:114#step-10), Step 10),
as the trace does.

The five calls belong to `VK_KHR_acceleration_structure`, and the Vulkan loader does not export them by name
(`renders/loader.out`). So `DeviceFunctions` ([Lesson 10](lesson:10#step-38), Step 38) asked the device for each when
the framework made it, and `Functions()` lends them ([Lesson 37](lesson:37#step-13), Step 13).

@details Deeper: three choices inside BuildStructure
The README lists every call in order; three of its choices have a reason worth knowing.

- `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR` asks the driver to favour tracing over building: the
  chain is built once and traced every frame.
- The same `VkAccelerationStructureBuildGeometryInfoKHR` is used for the sizes and for the build: sizes asked for
  another description may not be enough.
- `ImmediateSubmit` waits on a fence, but a fence signal's "second access scope is empty" (the specification, "Fence
  Signaling"): the wait makes no write of the build visible to later GPU work. So the barrier after the build, from
  its writes to the structure reads of later builds and of the compute shader, is still needed.
@end

@byhand
Q: The structure's buffer without `ACCELERATION_STRUCTURE_STORAGE` usage?
A: The layer reports `VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614` at `vkCreateAccelerationStructureKHR`, `Core::Call` turns the report into `ValidationFailed`, and `Setup` fails at "bottom level" (run a05).
Q: The scratch without `STORAGE_BUFFER` usage?
A: "pInfos[0].scratchData.deviceAddress [...] has no buffer(s) associated that are valid", `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12261`, once for each build, and stage 4 stops (run a06).
Q: The scratch address not rounded up?
A: All five stages pass here (run a15): every address the allocator gave was a multiple of 8 already. Another GPU's alignment may be 256, and its layer would report `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`. Checked only by reading.
Q: No barrier after the build?
A: All five stages pass, and synchronization validation says nothing (run a14). It works on this GPU and is not right: no check can see it. Checked only by reading.
Q: `Cleanup` destroys nothing?
A: At the device's end the layer reports "has 2 leaked objects that have not been destroyed", both structures of the finished app, `VUID-vkDestroyDevice-device-05137`, and stage 4 stops (run a16).
Q: `--links 7`, now that `Cleanup` exists: `Cleanup` runs after a failed `Setup` too, before there is a device. What must it not do?
A: Call `Device()` or `Functions()` when no structure exists: there is no device yet. Asked only for a handle that is not null, the run ends with its sentence and exit code 1 (`renders/options.out`).

**Also required.** The stride is 12, one `glm::vec3`: `TorusVertices` gives bare positions. No run here changed it:
checked only by reading. The log line is the README's; no check reads the log.

**Write** `BuildStructure`, `BuildLink`, `Cleanup`, the struct `Structure` and the step `"bottom level"`.

@nudge
`vkCmdBuildAccelerationStructuresKHR` takes an array of pointers to arrays of ranges. You have one range: what do you
give it?

@nudge
The sizes come before any buffer. What do they read, and what must stay the same until the build?

@mine

@seen The same picture. The app's log now has its own first line, which on the course's GPU reads:

@terminal renders/appvariants.out 10-10

## Step 12 · Twelve instances, one top level {think sim=12}

`BuildChain`, a step `"top level"`, writes one [[instance]] record for each link and builds the top level from them.
Link 3, nearest the eye, by numbers:

```
float ringRadius = 0.7f / (2.f * std::sin(Common::kPi / 12.f));   // 1.352: twelve links, 0.7 apart
float around = 2.f * Common::kPi * 3.f / 12.f;                      // link 3: a quarter turn round the chain
glm::vec3 centre{ringRadius * std::cos(around), 0.f, ringRadius * std::sin(around)};   // (0, 0, 1.352)
glm::mat4 place = glm::translate(glm::mat4(1.f), centre)
                  * glm::rotate(glm::mat4(1.f), Common::kPi / 2.f - around, glm::vec3{0.f, 1.f, 0.f});   // a turn of 0
RayTracing::AsInstanceDesc link3;
std::copy_n(glm::value_ptr(place), 16, link3.transform.begin());   // column by column: floats 12 to 14 the move
link3.customIndex = 3u;
link3.blas = 0x40000u;                                              // the bottom level's address, made up here
std::optional<VkAccelerationStructureInstanceKHR> record = RayTracing::MakeInstance(link3);   // row 2 ends in 1.352
VkDeviceAddress records = RayTracing::AlignUp(0x50008u, 16u);      // 0x50010: 8 bytes into the records' buffer
```

**The contract.** One record for link i:

- the place is the move to its centre, times the turn about y by a quarter turn less its angle, times, for an even
  link, a quarter turn about x;
- the custom index i;
- the bottom level's address.

The records go at the first multiple of 16 in a buffer 15 bytes larger, and the top level is built from them with a
count of the number of links. A record `MakeInstance` refuses ends `Setup` with `InvalidArgument`.

@figure chain

A link lies in its own xy plane, around z. Read from the right, as matrices apply: an even link is first laid flat.
Every link is then turned so that an upright link's own z [[axis]] points away from the chain's middle, and it stands
along the chain through its neighbours' holes. Then it is [[moved]]. `AsInstanceDesc`'s 16 floats are column by
column, as glm keeps a matrix, and `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) turns them into the
record's 3 by 4 rows. The top level's one geometry has the type `VK_GEOMETRY_TYPE_INSTANCES_KHR`, its `instances`
part's `sType` set and its data at the records' address; its primitives are the records.

Why the extra 15 bytes: the build reads the records at an address the specification asks to be a multiple of 16
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`), and nothing promises that a buffer's address is one. The
rounding adds at most 15, so the records always fit. `HostBuffer` cannot do it: it writes at the buffer's start. So the
buffer comes from `BufferBuilder`, host-visible, with Step 10's two usages, and `Write`
([Lesson 15](lesson:15#step-15), Step 15) puts the records at the rounded address less the buffer's.

@details Deeper: the records at an offset, measured
Every buffer's address on the course's GPU was a multiple of 16, so the finished apps always put their records at
offset 0 (and run a17 passes). A run forced them 16 bytes in, in the six finished apps of Lessons 115 to 117: every one
built, ran and passed every check of its spec. In the same run, two apps that then wrote their records each frame at
offset 0, while the build read them 16 bytes in, crashed: a wrong offset does show (`renders/offset16.out`). On a GPU
whose buffer addresses are not all multiples of 16, the rounding is what keeps the build valid; no such GPU was run
here: checked only by reading.
@end

@byhand
Q: `--links 6`: the ring's radius?
A: 0.7 / (2 sin 30°) = 0.7: six links, each 0.7 from the next, make a hexagon whose corners are 0.7 from the middle.
Q: The link [[moved]], then turned: the product the other way round?
A: Each link swings round the origin to another place, two links to each of six places: 0 of 6 (run a22).
Q: The quarter turn about x made last, on the left?
A: An even link, once placed, swings about the world's x [[axis]], out of the chain's plane: the two checks on link 2 fail, 4 of 6 (run a26). Every link flat, 2 of 6 (run a24); none flat, 3 of 6 (run a36).
Q: The turn about y the angle less a quarter turn?
A: The flat links look the same, since a torus turned about its own [[axis]] is the same torus. Four of the six upright ones stand at another angle to the chain: 5 of 6 (run a25).
Q: The 16 floats given row by row?
A: The [[moves]] are lost and the turns transposed: every link at the middle, 1 of 6 (run a23).
Q: No custom index set? The bottom level's address left out?
A: Every link is link 0's red, 1 of 6 (run a02). "InvalidArgument: MakeInstance refused link 0", exit code 1 (run a27).
Q: The top level built with a count of 1?
A: Only link 0 is in it: 1 of 6 (run a01).
Q: The records written at the buffer's own address, not rounded up? Then 4 bytes past the rounded address?
A: Passes here, 6 of 6 (run a17): every address was a multiple of 16 already, so checked only by reading. 4 bytes past: the layer reports "must be aligned to 16 bytes when geometryType is VK_GEOMETRY_TYPE_INSTANCES_KHR", `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`, and stage 4 stops (run a18).

**Also required.** `Cleanup` destroys both structures, the top level first. The log line "12 links: a top level of N
bytes", the README's.

**Write** `BuildChain`, the step `"top level"`, and the second structure in `Cleanup`.

@details Need a reminder? glm's moves and turns
`glm::translate(glm::mat4(1.f), v)` is a move by `v`; `glm::rotate(glm::mat4(1.f), a, axis)` a turn of `a` radians
about `axis`. A product `A * B` applied to a point does `B` first, then `A`. `glm::value_ptr(m)`
(`glm/gtc/type_ptr.hpp`) is a pointer to `m`'s 16 floats.
@end

@nudge
Which of the three matrices must reach a link's points first, and so stand rightmost?

@nudge
The geometry's `geometry` member is a union of three parts. Which part does a top level fill?

@mine

@seen The same picture: the chain is built, and nothing looks at it yet. The log has a second line of the app's:

@terminal renders/appvariants.out 11-11

## Step 13 · The picture: the camera, the dispatch, the blit {think sim=13}

Three more steps of `Setup`, `"picture"`, `"set"` and `"pipeline"`, and a frame that traces. Each frame works out the
camera, pushes its inverse to Step 9's shader, dispatches, and blits the picture onto the target in place of Step 8's
clear. The camera and the dispatch, by numbers:

```
glm::vec3 eye{4.6f * std::sin(0.f), 2.6f, 4.6f * std::cos(0.f)};     // --eye_angle 0: (0, 2.6, 4.6)
glm::mat4 worldToClip = Common::Perspective(glm::radians(45.f), 512.f / 512.f, 3.5f, 7.5f)
                        * Common::LookAt(eye, glm::vec3{0.f});         // projection times view
glm::vec4 middle = worldToClip * glm::vec4(0.f, 0.f, 0.f, 1.f);      // the chain's middle: depth 0.633, once over w
uint32_t pushBytes = sizeof(Chain::Camera);                          // 68: a mat4, 64 bytes, then a uint32_t
Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 512u, 1u}, {8u, 8u, 1u});   // 64 x 64 x 1: exact
```

**The contract.** `"picture"`: an `R8G8B8A8_UNORM` image of the target's size, usages storage and transfer source.
`"set"`: binding 0 a storage image, binding 1 an acceleration structure, both for the compute stage, both written.
`"pipeline"`: the groups from `DispatchFor`, refused with `NotSupported` by `ValidateDispatch`'s first sentence; then
`chain.comp` with the set's [[layout]] and a compute push range of `sizeof(Camera)`. Each frame pushes a `Camera` of the
inverse of projection times [[view]] and the number of links, dispatches, and blits the whole picture onto the target.

The eye is 2.6 above the chain's plane and 4.6 from its [[axis]], looking at the middle. `Common::Perspective` keeps
depth from 0 at the near plane, 3.5 from the eye, to 1 at the far plane, 7.5. It turns y over so that up in the world
is up on the screen (`Common/Maths.hpp`). `Common::LookAt` is the [[view]] matrix. A rasteriser multiplies every vertex
by their product; a ray tracer goes the other way, so the shader gets the inverse. Nothing of the structures changes
when the eye [[moves]]: the top level is built once, and each frame asks it another question.

A compute shader writes through a storage image, and the target cannot be one when there is a window: a swapchain's
image is `B8G8R8A8_UNORM`, made without storage usage ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes
a picture of the app's own, and a blit carries it onto the target, converting the format where it differs.

@details Deeper: the frame, and the builders, part by part
- `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes the picture with its memory and its view.
- `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14) makes the set's [[layout]].
  `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-18), Step 18) makes one set with one descriptor of each
  type. The set is written with `DescriptorWriter`'s `WriteImage` (no sampler, `VK_IMAGE_LAYOUT_GENERAL`) and
  `WriteAccelerationStructure` ([Lesson 31](lesson:31#step-11), Step 11) of `chain_.handle`, then `Update`.
- `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) and `ValidateDispatch` ([Lesson 55](lesson:55#step-11),
  Step 11) against `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10); `ComputePipelineBuilder`
  ([Lesson 55](lesson:55#step-13), Step 13) with `ShaderPath("Shaders/chain.comp")` ([Lesson 37](lesson:37#step-13),
  Step 13).
- The frame, each change of [[layout]] a `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14). First the
  picture from `UNDEFINED` to `GENERAL`, the layout a storage image is written in. Then the pipeline, the set at the
  compute bind point, `vkCmdPushConstants`, and `vkCmdDispatch` of the groups. Then the picture to
  `TRANSFER_SRC_OPTIMAL`, a transition that waits for the shader's writes. Then the target to `TRANSFER_DST_OPTIMAL`.
  Then `vkCmdBlitImage` of the whole picture onto the whole target with `VK_FILTER_NEAREST` (a `VkImageBlit` whose
  second corners are (width, height, 1)). Last, the target to its `FinalLayout()`.
@end

@byhand
Q: The top level never written into the set?
A: Stage 4 stops: "the descriptor [... Binding 1, Index 0, variable "scene"] is being used in dispatch but has never been updated via vkUpdateDescriptorSets() or a similar call", `VUID-vkCmdDispatch-None-08114` (run a13).
Q: A push range of 64 bytes?
A: The layer reports the pipeline, "has a push constant buffer Block with range [0, 68] which is outside the VkPushConstantRange of [0, 64]", `VUID-VkComputePipelineCreateInfo-layout-10069`, and the push of 68, `VUID-vkCmdPushConstants-offset-01795`: stage 4 stops (`renders/more.out`, a-range-64).
Q: glm's own `perspective` in place of `Common::Perspective`?
A: OpenGL's: depth from -1 to 1, y up. The picture is upside down, and Step 9's depth 0 is then a plane about 4.8 from the eye, so the near part of the view volume is missing: 1 of 6 (run a28).
Q: [[view]] times projection? The product not inverted?
A: No link is under any check either way: 1 of 6 (runs a33, a32).
Q: A copy in place of the blit?
A: With a window the target is `B8G8R8A8_UNORM` and the picture `R8G8B8A8_UNORM`: only a blit converts. On that path, both finished apps passed every check (`renders/window.out`, Step 22). No run here tried a copy: checked only by reading.

**Also required.** `kSky` goes from `Chain.cpp`: the shader has its own. The README's camera: the checks read the chain
where it puts it.

**Write** `MakePicture`, `MakeSet`, `MakePipeline`, the struct `Camera`, the three steps and the frame.

@nudge
The shader goes from a pixel to the world. Which matrix does it need, and in which order are the two multiplied
before it is inverted?

@nudge
A storage image is written in one layout and blitted from another. Which two, and which transition waits for the
shader?

@mine

@seen The chain is there: twelve links, each in the colour its custom index gives it, flat and upright in turn. Still 1 of 6: every check on a link expects it lit and faded with depth, which is Step 14.

## Step 14 · Shading in the link's own space, and depth {think sim=14}

`Shaders/chain.comp` again, inside the test for a hit: the link's colour becomes a lit colour, faded with depth. The
shader needs the [[surface]]'s normal at the point hit, and has no vertex data to read it from. So it works the normal
out in the link's own space, where every link is the same torus, and takes it to the world with the [[instance]]'s
matrix.

**The maths, whole.** To test an [[instance]], the walk takes the ray into the [[instance]]'s own space with the inverse
of its transform. The query hands that ray out: `rayQueryGetIntersectionObjectRayOriginEXT` and
`rayQueryGetIntersectionObjectRayDirectionEXT`, each of the committed intersection. The hit's distance t, from
`rayQueryGetIntersectionTEXT`, is the same number along both rays, so the hit in the link's space is that origin plus
t times that direction. There the link is a tube of radius 0.1 around a circle of radius 0.5 in the xy plane. The
nearest point of that circle to the hit is the hit's x and y made 0.5 long, z 0. From there to the hit is straight out
through the tube's wall: the normal. `rayQueryGetIntersectionObjectToWorldEXT` is the [[instance]]'s transform, four
columns of three numbers; the first three turn a direction of the link's space into the world's. The links are turned
and [[moved]], never stretched, so the normal turns as any direction does. Then the light: the **facing** is how
squarely the normal faces the light, their dot product, never below 0. The colour is multiplied by (0.2 + 0.8 times
the facing); 0.2 is the light that reaches everywhere. And the depth: t over the reach runs from 0 on the near plane to
1 on the far one, evenly along the ray; the colour is mixed towards the sky by 0.85 of it. One point of a link:

```
glm::vec3 hit{0.6f, 0.f, 0.f};                                          // a hit in the link's own space: the outer rim
glm::vec3 onRing = 0.5f * glm::normalize(glm::vec3(hit.x, hit.y, 0.f)); // (0.5, 0, 0): the circle's nearest point
glm::vec3 normal = glm::normalize(hit - onRing);                        // (1, 0, 0): straight out of the tube
glm::vec3 light = glm::normalize(glm::vec3(0.3f, 0.9f, 0.5f));          // (0.280, 0.839, 0.466)
float lit = 0.2f + 0.8f * std::max(glm::dot(glm::vec3(0.f, 1.f, 0.f), light), 0.f);   // 0.871 for a normal straight up
glm::vec3 litPurple = glm::vec3(0.5f, 0.067f, 0.933f) * lit;            // (0.436, 0.058, 0.813): link 3's colour, lit so
float fade = 0.85f * 0.071f;                                            // 0.060: the near check is 0.071 of the way
```

@figure own

@question -1 0
**The inner side.** A hit at (0, 0.45, 0) in the link's own space. The y of its normal?
@hint
The nearest point of the circle is (0, 0.5, 0). The normal points from there to the hit.
@worked
(0, 0.45, 0) less (0, 0.5, 0) is (0, -0.05, 0); made one long, (0, -1, 0). Inside the ring the tube's wall faces the
middle.
@end

@question 0.2 0.001
**Away from the light.** The normal (0, -1, 0). What does the colour get multiplied by?
@hint
The dot product with the light is below 0, and `max` keeps 0.
@worked
0.2 + 0.8 × 0 = 0.2: only the light that is everywhere.
@end

@question 0.597 0.002
**The far check.** Link 9's pixel is 0.702 of the way from the near plane to the far one. How much of the sky is mixed
in?
@hint
0.85 times t over the reach.
@worked
0.85 × 0.702 = 0.597: most of the way to the sky, which is why link 9 is faint.
@end

**Write** the shading inside the test for a hit, with two more constants, `kLight` (0.3, 0.9, 0.5), normalised where it
is used, and `kMajor` 0.5. Its edge cases:

- the hit in the link's own space, from the committed object-space origin and direction;
- the normal through the `mat3` of the committed object-to-world matrix, then normalised;
- the light never below 0;
- the colour mixed towards `kSky` by 0.85 times t over the reach, in place of Step 9's plain colour.

@byhand
Q: The hit taken from the world's ray, `origin + t * direction`?
A: The normals are those of a torus lying at the world's origin, and the links are lit wrongly: 3 of 6 (run a20).
Q: The normal left in the link's own space?
A: Every link is lit as if it lay where its mesh was made: 2 of 6 (run a19). Link 2, laid flat, has its top facing along its own z [[axis]], not up.
Q: Where do 0.071 and 0.702 come from?
A: A run that wrote t over the reach as a grey: 0.702 at the far check's pixel (209, 184), 0.071 at the near one's (402, 379) (`renders/more.out`, a-depth).

@nudge
Which two committed values give the hit in the link's own space, and which one number joins them?

@nudge
`mat3(m)` of a matrix of four columns keeps which of them, and why is that the part a direction needs?

@mine

@seen App A is done: all five stages, 6 of 6.

## Step 15 · App B: the app, and a sky {quick sim=15}

App B's first form runs: the same device as App A's and three options. Each frame clears the target to the sky at the
horizon:

```
VkClearColorValue horizon{{0.56f, 0.68f, 0.86f, 1.f}};   // the README's sky at the horizon
long red = std::lround(horizon.float32[0] * 255.f);       // 143; green 173, blue 219: the check at the right edge
```

**The contract.** `Setup` runs one step, `"device"`, as App A's Step 8. The options `--tilt`, `--spin` and
`--lamp_angle`, floats, 23, 20 and 35 when not given. Each frame clears the target to the horizon, leaves it in
`FinalLayout()`, and submits once.

The three options are how far the planet's [[axis]] leans, how far it has turned about it, and where the lamp is on its
circle. All three end up in [[instance]] transforms in Step 18, and any angle is a place, so none needs a check. The
checks run with the defaults.

**Also required.** The class `Apps::Planet`, final, in `Source/Planet.hpp` and `Source/Planet.cpp`. Written again, not
shared: each app is whole in its own folder.

**Write** `main.cpp`, `Planet.hpp` and `Planet.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 16 writes.

## Step 16 · The shader: a ray from the eye, and a material {think sim=16}

`Shaders/planet.comp`, new: one ray for each pixel from the eye, through its pixel's centre; the sky's colour if it
hits nothing, else the first colour of the material its [[instance]]'s custom index names. Steps 20 and 21 come back to
the file.

**The maths, whole.** App A went from a pixel to the world through the inverse of a rasteriser's matrix. This camera is
built straight from what it is: an eye `kEye`, a point it looks at `kLookAt`, and `kTanHalf`, the tangent of half the
angle it sees from top to bottom. Three directions follow: `forward`, from the eye towards that point; `right`, the
cross product of `forward` and the world's up, at right angles to both; and the camera's own `up`, `right` cross
`forward`. A pixel's centre goes from -1 to 1 across the picture and down it, as in Step 9. Its ray leaves the eye along
`forward`, pushed sideways by x times the aspect (the width over the height) times `kTanHalf`, and upwards by y times
`kTanHalf`, then made one long. The picture's rows run down, so y is subtracted. A ray that hits nothing looks
at the sky: `kHorizon` mixed towards `kZenith` by the direction's y times 2.5 plus 0.25, kept from 0 to 1. A ray that
hits reads the committed custom index, the material, 0 the floor, 1 the planet, 2 the moon, 3 the lamp, and takes that
entry of a table of four colours. The rays from the eye carry the cull mask 0x01: an [[instance]] can be hit only if
its own mask shares a bit with it (Step 1). The pixel at the right edge that the last check reads:

```
glm::vec3 eye{0.f, 1.6f, 5.4f}, lookAt{0.f, 0.2f, 0.f};
glm::vec3 forward = glm::normalize(lookAt - eye);                                  // (0, -0.251, -0.968)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.968, -0.251)
glm::vec2 screen = (glm::vec2(498.f, 123.f) + 0.5f) / glm::vec2(500.f, 300.f) * 2.f - 1.f;   // (0.994, -0.177)
glm::vec3 direction = glm::normalize(forward + screen.x * (500.f / 300.f) * 0.4f * right
                                     - screen.y * 0.4f * up);                     // (0.551, -0.152, -0.820)
float zenith = glm::clamp(direction.y * 2.5f + 0.25f, 0.f, 1.f);                   // 0: all horizon, rgb(143, 173, 219)
```

@figure pinhole

@question 0.563 0.003
**The top of the picture.** Pixel (250, 0)'s ray climbs: its direction's y is 0.1254. How much of `kZenith` is mixed in?
@hint
y times 2.5 plus 0.25, kept from 0 to 1.
@worked
0.1254 × 2.5 + 0.25 = 0.5635: a little more than half way to the deep blue overhead.
@end

@question 1 0
**Who may be hit.** The eye's rays carry 0x01; the lamp's mask is 0x01, the planet's 0x03. How many bits does 0x01
share with 0x03?
@hint
0x01 & 0x03.
@worked
0x01 & 0x03 = 0x01: one bit, not 0, so the planet can be hit by the eye's rays. So can the lamp: 0x01 & 0x01 = 0x01.
@end

**Write** `planet.comp`: the README's first lines (version 460, `GL_EXT_ray_query`, the picture at binding 0, the top
level at binding 1, a push-constant block of one `vec3`, `position`, the lamp's). Add its constants (`kEye`,
`kLookAt`, `kTanHalf`, the four first colours `kFirst`, `kEyeRays` 0x01, `kHorizon`, `kZenith`), local size 8 by 8,
and `main` as the maths gives it. Its edge cases:

- an invocation outside the picture returns;
- x times the aspect, y subtracted;
- the ray from `kEye` with least distance 0.001 and greatest 100, cull mask `kEyeRays`;
- walked to its end, the committed type tested;
- the material the committed custom index, no larger than 3;
- never the [[instance]] [[id]].

@byhand
Q: x not multiplied by the aspect?
A: The picture is 500 by 300, so a ray's sideways push must be 5 thirds of what the same number gives it upwards. Without it, the lamp, the planet's two squares and the moon are no longer under their checks' pixels: 4 of 8 (`renders/more.out`, b-no-aspect).
Q: y added, not subtracted?
A: The sky is at the bottom: 0 of 8 (`renders/more.out`, b-y-added).
Q: The eye's rays with cull mask 0xFF?
A: Every [[instance]] of Step 18 has bit 0x01, so the picture is the same: 8 of 8 (run b06). The mask says what these rays are for; a scene with something the eye must not see needs it. Checked only by reading.
Q: The material from `rayQueryGetIntersectionInstanceIdEXT`?
A: Stage 3 stops: it looks for the custom index's instruction and forbids the [[instance]] [[id]]'s, both checks failing (run b18).
Q: The material not limited to 3?
A: Every custom index here is 3 or less: 8 of 8 (run b20). Reading a GLSL array past its end is not defined: checked only by reading.

@nudge
`cross(a, b)` is at right angles to both. Which order of `forward` and the world's up points to the camera's right?

@nudge
`rayQueryGetIntersectionInstanceCustomIndexEXT` returns an `int`, and the limit is a `uint`. What goes between them?

@mine

@seen Every stage runs now. Stage 3 passes: the shader reads the custom index, and never the [[instance]] [[id]]. The app does not use the shader yet, so the picture is Step 15's one colour, and one check passes by it: the pixel at the right edge that expects the sky at the horizon.

## Step 17 · Two meshes, two bottom levels {think sim=17}

`BuildStructure`, brought over from `Chain.cpp` as it is; `BuildBottom`, which puts one mesh where a build can read it
and builds its bottom level; two more steps of `Setup`, `"sphere"` and `"plane"`; and `Cleanup`. The meshes are the
engine's (`Common/Shapes.hpp`):

```
Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // radius 1 around the origin, 64 slices, 32 stacks
size_t triangles = sphere.indices.size() / 3;             // 3968: 64 x 32 x 2, less 64 at each pole
uint32_t stride = sizeof(Common::Vertex3D);               // 32: a position, a normal, a uv
Common::Mesh plane = Common::MakePlane(1.f, 1u);          // a square of side 1 in the xz plane: 4 vertices, 6 indices
```

**The contract.** `BuildBottom(mesh, buffers, out)`:

- puts the mesh's vertices and indices in two `HostBuffer`s with Step 10's usages, kept in `buffers`;
- describes them with a stride of `sizeof(Common::Vertex3D)`;
- refuses with `InvalidArgument` what `ValidateTriangles` refuses;
- builds a bottom level into `out`;
- and logs "a mesh of N triangles: a bottom level of M bytes".

`Cleanup` destroys each structure that exists.

A bottom level holds triangles in one space of their own. A sphere and a flat square are different triangles: each
gets its own. How many times each appears, where and how large, is the top level's business, in Step 18. A
`Common::Vertex3D` is a position, a normal and a uv: 32 bytes, the position first. A build reads positions only, and
the stride tells it how far one vertex's position is from the next: 32 here, where App A's bare positions were 12
apart. `BuildStructure` neither knows nor cares which app it is in; Lesson 118 [[moves]] it into the framework.

@byhand
Q: The stride 12?
A: The build takes normals and uvs for positions: the spheres are splinters and the floor is gone, 3 of 8 (run b12).
Q: Every record naming the sphere's bottom level, the floor's too?
A: The floor's record becomes the sphere, 32 across at its scale of 16, with the eye inside it; its chequered inside fills the picture: 4 of 8 (run b11, its picture in Step 6's box).

**Also required.** The struct `MeshBuffers` of two `std::optional` buffers, `vertices` and `indices`; the members
`sphereMesh_`, `planeMesh_`, `sphere_` and `plane_`. Step 11's rules for `BuildStructure`, each measured there (runs
a05 to a07, a14 to a16).

**Write** `BuildStructure`, `BuildBottom`, the steps `"sphere"` and `"plane"`, and `Cleanup`.

@nudge
`MakeSphere` returns a temporary `Mesh`. Taken by `const` reference, does it live long enough for `HostBuffer`?

@nudge
Which number in the description tells the build that a position is followed by 20 bytes it must skip?

@mine

@seen The same picture. The app's log has two lines, which on the course's GPU read:

@terminal renders/appvariants.out 21-22

## Step 18 · Four instances: a material and a mask each {think sim=18}

`BuildScene`, a step `"top level"`, writes four [[instance]] records in the README's order, the planet, the lamp, the
floor, the moon, and builds the top level; `LampPosition` gives the lamp's place. The masks and the 24 bits, by
numbers:

```
uint8_t eyeRays = 0x01u, shadowRays = 0x02u;            // the shader's two cull masks (Steps 16 and 21)
uint8_t lamp = 0x01u, planet = 0x03u;                   // two of the four masks
bool lampSeen = (eyeRays & lamp) != 0;                  // true: the eye's rays may hit the lamp
bool lampInTheWay = (shadowRays & lamp) != 0;           // false: rays towards the lamp pass through it
bool planetInTheWay = (shadowRays & planet) != 0;       // true: the planet casts a shadow
RayTracing::AsInstanceDesc tooLarge;
tooLarge.customIndex = 1u << 24;                            // 16777216: one bit past the 24-bit field
tooLarge.blas = 0x40000u;
bool refused = !RayTracing::MakeInstance(tooLarge).has_value();   // true: MakeInstance refuses it
glm::vec3 lampAt{2.6f * std::cos(glm::radians(35.f)), 1.9f, 2.6f * std::sin(glm::radians(35.f))};   // (2.130, 1.9, 1.491)
```

**The contract.** Four records, in this order:

- the planet (the sphere, custom index 1, mask 0x03);
- the lamp (the sphere, 3, 0x01);
- the floor (the plane, 0, 0x03);
- the moon (the sphere, 2, 0x03).

Each place as the README gives it. Then the records' buffer, the address and the top level as App A's Step 12, with a
count of 4. A record `MakeInstance` refuses ends `Setup` with `InvalidArgument`.

@figure rows

The custom index carries the material, so the records' order can be anything, and nothing in this app may depend on
it (stage 3 forbids the [[instance]] [[id]]). Bit 0x01 of a mask means "the eye's rays may hit this"; bit 0x02, "the
rays towards the lamp may hit this", which is to say "this casts a shadow". The lamp is a small sphere around the light
itself, and the eye must see it. But every ray from a point towards the light ends inside it. So if such rays could hit
it, the lamp would shadow the whole world. The places, each read from the right:

- the planet turned about its own y [[axis]] by `--spin`, its [[axis]] leant about z by `--tilt`, lifted 0.3;
- the lamp made 0.15 of its size, then [[moved]] to `LampPosition()`, on a circle of radius 2.6, 1.9 up, at
  `--lamp_angle`;
- the floor made 16 times its size, then lowered by 1;
- the moon made 0.36 of its size, leant 35 degrees away from the eye about x, then [[moved]] to (-1.75, 0.55, 1.1).

A scale is part of a transform like a turn or a move: the bottom level never changes.

@byhand
Q: Each custom index the record's position, 0 to 3?
A: The planet has the floor's material and the lamp is not the lamp: 1 of 8 (run b17, its picture in Step 6's box).
Q: The material with bit 24 set?
A: "InvalidArgument: MakeInstance refused instance 0", and `Setup` fails with exit code 1 (run b19). Kept as the low 24 bits, it would have become another material without a word (Lesson 114, Step 5).
Q: The lamp's mask 0x03? No mask set at all?
A: Every ray towards the lamp stops at the lamp's own sphere, and the picture is all in shadow: 3 of 8 either way (runs b01, b04); a description's mask is 0xFF when not set.
Q: The lamp's mask 0x02? Every mask 0x01?
A: In shadow as well, and the eye's rays skip the lamp, which is not seen: 2 of 8 (run b02). Nothing casts a shadow: 7 of 8 (run b03).
Q: The lamp [[moved]], then scaled?
A: The scale shrinks the move too: the lamp's sphere is not around the light, and the check on the lamp reads sky, 7 of 8 (run b15).
Q: The top level built with a count of 3?
A: The fourth record, the moon, is not in it: 7 of 8 (run b10).

**Also required.** `LampPosition()` for the lamp's place here and for the light in Step 19: one function, so the sphere
and the light it stands for are the same point. `Cleanup` destroys the top level too, first.

**Write** `BuildScene`, `LampPosition`, the step `"top level"`, and the top level in `Cleanup`.

@nudge
`translate * scale` or `scale * translate`: which one makes the lamp small where it is made, before it is [[moved]]?

@nudge
A description's mask starts at 0xFF. Which of the four records must not keep it?

@mine

@seen The same picture. The log's third line of the app's:

@terminal renders/appvariants.out 23-23

## Step 19 · The picture: a dispatch that reaches every pixel {think sim=19}

Three more steps of `Setup`, `"picture"`, `"set"` and `"pipeline"`, and a frame that traces: App A's Step 13 without a
camera, since this shader has its own. The lamp's position is pushed in its place. What is new is the size:
`RunApps` runs this app at 500 by 300.

```
Pipelines::DispatchSize groups = Pipelines::DispatchFor({500u, 300u, 1u}, {8u, 8u, 1u});   // 63 x 38 x 1
uint32_t across = groups.x * 8u;                        // 504: four invocations past column 499
uint32_t lightBytes = sizeof(Planet::Light);            // 16: a glm::vec3, then one unused float
```

**The contract.** As App A's Step 13: the picture, the set with `scene_.handle` at binding 1, and the pipeline of
`planet.comp` with a compute push range of `sizeof(Light)`. The groups from `DispatchFor` of the target's size, logged
as "the picture: 500 x 300, 63 x 38 groups of 8 x 8". Each frame pushes a `Light` of `LampPosition()`, dispatches and
blits.

@figure edge

A dispatch runs whole groups ([Lesson 56](lesson:56#step-4), Step 4). 62 groups stop at column 495, so the count
rounds up, 63 by 38, which is what `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) works out. Then some
invocations have no pixel, and Step 16's shader returns at once for them. The shader's block is one `vec3`. The
README's `Light` is a `glm::vec3` and one more `float`, 16 bytes, the same 12 bytes first: a `vec3` padded to the size
of a `vec4`, as GLSL lines a `vec3` up in a block.

@byhand
Q: 504 by 304 invocations for 500 by 300 pixels: how many return at once?
A: 153,216 less 150,000: 3,216.
Q: The counts rounded down, 62 by 37?
A: Columns 496 to 499 and rows 296 to 299 are never written, and both checks at the edges fail: 6 of 8 (run b21). What those pixels hold is not defined: the picture's memory was never cleared.
Q: The groups worked out for 16 by 16?
A: Half as many each way: only the top left quarter is written, 1 of 8, the moon's check, which is inside it (run b24).
Q: The pixel from `gl_LocalInvocationID`? No test of the size in the shader?
A: Every group draws into the same 8 by 8 pixels: 0 of 8 (run b22). Without the test, 8 of 8 (run b23): a write outside an image has no effect (Lesson 56, Step 4); the test saves those invocations their rays. Checked only by reading.
Q: Nothing pushed? A range of 12 bytes?
A: The layer reports the dispatch, "uses push-constant statically but vkCmdPushConstants was not called yet", `VUID-vkCmdDispatch-None-08601`, and stage 4 stops (run b16). A range of 12, with 12 bytes pushed, passes, 8 of 8, with nothing from the layer (`renders/more.out`, b-range-12): the 16 is the README's, checked only by reading.

**Also required.** `Light`, public, of `position`, a `glm::vec3`, and one unused `float`. `kHorizon` goes from
`Planet.cpp`. The picture is made at the target's size, so `--width 500 --height 300` makes both 500 by 300: nothing in
the app says 500.

**Write** `MakePicture`, `MakeSet`, `MakePipeline`, `Light`, the three steps and the frame.

@nudge
An integer division rounds down. What does `DispatchFor` do that your own division would not?

@mine

@seen The scene is there, flat: a pale grey floor, its far edge against the sky, an orange disc, a blue one, and the lamp. Two checks pass: the last columns, which are sky, and the lamp, which is already its own colour. The check on the last rows still fails: its pixel is a dark square of the floor, and the floor has no squares until Step 20. The log's fourth line of the app's:

@terminal renders/appvariants.out 24-24

## Step 20 · Squares in the instance's own space, and the lamp's light {think sim=20}

`Shaders/planet.comp` again, inside the test for a hit: each material gets a second colour, and squares choose between
the two; then the lamp lights every [[surface]] but its own.

**The maths, whole.** One hit has two places. In the world it is `kEye` plus t times the ray's direction. In the
[[instance]]'s own space it is the committed object-space origin plus t times the object-space direction, as in App A's
Step 14. The floor's squares use the first: the whole numbers below the hit's x and below its z name a square a metre
wide. The spheres' squares use the second: in its own space the planet is a sphere of radius 1 around the origin, and
so is the moon. The hit made one long, `p`, is a direction. `atan(p.x, p.z)` (GLSL's two-argument arc tangent, from
minus half a turn to plus half a turn) over a whole turn, times 12, plus 6, is a longitude from 0 to 12. `acos(p.y)`
over half a turn, times 6, a latitude from 0 to 6. The square is the whole number below each. Counted in the
[[instance]]'s space, the planet's squares lean with `--tilt` and turn with `--spin` without the shader knowing either.
An even sum of the square's two numbers picks the first colour; an odd sum, the second.

The normal: the floor's is straight up. A sphere's, in its own space, is the hit itself; taken to the world by the
`mat3` of the object-to-world matrix and made one long again, since the moon's and the lamp's matrices also scale.
That is right because each scale here is the same along all three [[axes]]. The light is a point: from the hit to the
lamp's position is a direction and a distance, and the facing is the dot product of the normal with that direction,
never below 0. The colour is the square's colour times (0.18 + 0.82 times the facing); 0.18 is the **ambient**
light, the light that is everywhere (`kAmbient` in the shader).
The lamp's material is drawn as it is: nothing lights a lamp from inside.

```
glm::vec3 p{0.f, 0.f, 1.f};                                        // a sphere's own +z: its equator, facing out
int longitude = int(std::floor(std::atan2(p.x, p.z) / 6.2831853f * 12.f + 6.f));   // 6
int latitude = int(std::floor(std::acos(p.y) / 3.1415927f * 6.f));                  // 3: half way down
bool first = ((longitude + latitude) & 1) == 0;                     // false: 9 is odd, the second colour
glm::ivec2 floorSquare{int(std::floor(-0.5f)), int(std::floor(2.3f))};   // (-1, 2): the floor at x -0.5, z 2.3
glm::vec3 litSquare = glm::vec3(0.82f, 0.82f, 0.78f) * (0.18f + 0.82f * 1.f);   // facing 1: a light square keeps its colour
```

@figure squares

@question 12 0
**Another point of the sphere.** `p` = (1, 0, 0), the sphere's own +x. The sum of its square's two numbers?
@hint
atan(1, 0) is a quarter turn; acos(0) half of half a turn.
@worked
0.25 × 12 + 6 = 9, and 0.5 × 6 = 3: 9 + 3 = 12, even, the first colour. One square round from (0, 0, 1)'s 6 + 3.
@end

@question 1 0
**A negative square.** The floor at x = -0.5, z = 2.3 is square (-1, 2). `(-1 + 2) & 1`?
@hint
The sum is 1.
@worked
1 & 1 = 1: odd, the second colour. `&` with 1 asks for the lowest bit, which is right for negative sums too.
@end

@question 0.18 0.001
**Facing away.** A point of the floor the lamp's light reaches at a grazing angle, facing 0. Its colour, over the
square's?
@hint
0.18 plus 0.82 times 0.
@worked
0.18: only the light that is everywhere. Step 21's shadows give exactly this.
@end

**Write** the squares and the light inside the test for a hit, with more constants: `kSecond`, the four second colours;
`kFloor` 0 and `kLamp` 3; `kAmbient` 0.18. Its edge cases:

- the floor's square from the world hit, the spheres' from the own-space hit;
- the sphere's normal through the `mat3` of the committed object-to-world matrix, then normalised;
- the lamp drawn as it is;
- the facing towards `light.position`, never below 0.

This replaces Step 16's plain colour.

@byhand
Q: The planet's squares counted from the hit's place in the world?
A: The planet's and the moon's squares no longer lean and turn with their spheres: 5 of 8 (run b13).
Q: The sphere's normal left in its own space?
A: The planet is lit as if it stood straight: 5 of 8 (run b14).
Q: The check on the lamp expects rgb(255, 242, 178). Where does it come from?
A: Material 3, (1.00, 0.95, 0.70), unlit, times 255: 255, 242.25 and 178.5. The check allows 2 either way.

@nudge
`normalize(own)` gives the square, but the normal needs the matrix first. Why is the order different for the two?

@nudge
Which of the two places of the hit does the floor's square need, and which the planet's?

@mine

@seen Seven of the eight checks pass. The one left is the planet's shadow: that square of the floor is lit as if the planet were not there.

## Step 21 · Shadows: a second ray, and a lamp it passes through {think sim=21}

`Shaders/planet.comp`, a last time, where the lamp's light is added: before a point is lit, a second ray query asks
whether anything stands between it and the lamp.

**The maths, whole.** The first ray asked "what does the eye see through this pixel?"; the second asks "can this point
see the lamp?". It needs no nearest hit, no custom index, no place: only whether there is a hit at all. It starts 0.002
along the normal from the hit, because a ray that starts exactly on a triangle may hit that triangle. Where it starts is
a rounded number, a hair to one side or the other. It goes towards the lamp, no farther than the lamp's distance: what
lies beyond the lamp cannot shadow anything. `gl_RayFlagsTerminateOnFirstHitEXT`, joined to the opaque flag with `|`,
ends the walk at the first triangle found, wherever it is along the ray. Its cull mask is 0x02, so Step 18's masks let
it pass through the lamp and stop at the planet, the moon and the floor.
Nothing of this is in the bottom levels: the planet and the lamp are the same sphere; the records tell them apart. When
the walk found nothing, the committed type is `gl_RayQueryCommittedIntersectionNoneEXT` and the point is lit as in
Step 20; otherwise it gets the light that is everywhere alone.

```
glm::vec3 lightSquare{0.82f, 0.82f, 0.78f};                 // a light square of the floor, kFirst[0]
glm::vec3 shadowed = lightSquare * 0.18f;                   // (0.148, 0.148, 0.140): bytes 38, 38, 36
```

@figure shadow

@question 36 1
**The shadow's blue.** The planet's shadow on a light square: blue byte?
@hint
0.78 × 0.18, times 255.
@worked
0.1404 × 255 = 35.8: 36. The check in the planet's shadow expects rgb(38, 38, 36).
@end

**Write** the second query, with one more constant, `kShadowRays` 0x02. Its edge cases:

- only for a point that is not the lamp's;
- a second `rayQueryEXT` variable;
- its origin the world hit plus 0.002 times the normal, least distance 0, the direction towards the lamp, greatest
  distance the lamp's;
- both flags;
- walked to its end;
- in shadow when the committed type is not `gl_RayQueryCommittedIntersectionNoneEXT`, and then the colour is the base
  times `kAmbient`.

@byhand
Q: No second ray? Started but never walked?
A: Nothing is in shadow: 7 of 8, both (runs b07, b08).
Q: Started on the hit itself, not 0.002 off it?
A: The planet's lit side is speckled with its own shadow, and both checks on it read shadow{os|: 6 of 8|. So does the moon's check: 5 of 8} (run b09).
Q: Cull mask 0xFF?
A: Every ray stops at the lamp's sphere, and all is in shadow: 3 of 8 (run b05).
Q: Without `gl_RayFlagsTerminateOnFirstHitEXT`?
A: The same picture, 8 of 8 (run b25): any hit answers the question. How much shorter the flag makes the walk was not measured here. Checked only by reading.

@nudge
The first query's answers are still needed after the second. Can the second reuse the first's variable?

@nudge
Which argument of `rayQueryInitializeEXT` is the cull mask, and what must it be here?

@mine

@seen App B is done: all five stages, 8 of 8.

# Run it

## Step 22 · Run it {quick}

```
RunApps.bat 115
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 115a window` and `RunApps.bat 115b
window`; both finished apps ran so here, on the course's GPU, each capture checked against its spec, with nothing from
the validation layer (`renders/window.out`):

@terminal renders/window.out

The swapchain's format is `VK_FORMAT_B8G8R8A8_UNORM`, the one Step 13's blit converts to. Neither app was run here on a
hardware GPU.

Then try the options. App A: `--eye_angle 40` walks the eye round the chain, and `--links 16` makes a chain too large
for the camera's view volume. The near plane cuts the nearest links open, and you look inside them, exactly as a
rasteriser's clipping would leave them (Lesson 24, Step 3). App B: `--lamp_angle 120 --width 500 --height 300` swings
the shadows round, and `--tilt 0 --spin 0` stands the planet's squares straight. No option touches a bottom level: each
changes only the top level's records, or the rays (`renders/options.out` has each run's log).

@image 115-links16.png App A with `--links 16` (`renders/options.out`): the chain is larger than the view volume, and the near plane cuts its nearest links open.

@box At work
A renderer's top level has an [[instance]] for each object that can be hit, its custom index naming the object. So a
hit leads back to its material and its transform. The masks separate what different rays see, such as shadow rays that
skip glass or a light's own fitting, or a first-person [[view]] that skips the player's own body. Meshes that never move
can be merged into one bottom level, where the memory allows, so a ray has fewer [[instances]] to sort through.
Whether that is faster was not measured here: this lesson measured memory (Step 4), not tracing time.
@end

# Where this shows up next

- [Lesson 116](lesson:116) is build, update and compaction.
