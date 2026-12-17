lesson: 115
title: BLAS and TLAS
emoji: 🌳
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then fourteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 114, about ten minutes. A colleague's conversion piles every instance up at the centre. Before
you open a hint, say which of the sixteen floats holds element (r, c) of a matrix stored column by column.

@fixit 114a

# Before you start

@outcome
The course's first ray-traced frames, from two apps of yours on your framework, and `RunApps` checks both. App A is a
chain of twelve links: one mesh in one bottom-level acceleration structure, and twelve [[instances]] of it in a
top-level one, each with its own place. App B is a chequered planet with a moon, a lamp and shadows: two meshes, two
bottom levels, and four [[instances]] whose custom index is their material and whose mask says which rays may hit
them. Both apps build their structures by hand, with Vulkan's own calls, and trace them from a compute shader with a
ray query. Measured first, on the course's GPU: what the top level adds to each [[instance]], read the right way and
the wrong way, the masks changed, and the memory one mesh a hundred times takes, instanced and merged.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then fourteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the top level adds {background}

Lesson 114 put one mesh in a BLAS and three [[instances]] of it in a TLAS. A scene has several meshes, so several
BLASes, and the TLAS holds an [[instance]] record for each place one of them appears. Besides its transform and its
BLAS, each record carries two more numbers:

- the **custom index**, 24 bits, any number the application chooses: "a 24-bit application-specified index value
  accessible to ray shaders in the InstanceCustomIndexKHR built-in", in the words of the specification (Vulkan-Docs
  version 1.4.357, which every quotation of the specification on this page is from). Here, which material the
  [[instance]] has.
- the **mask**, 8 bits. A ray carries a **cull mask**, and "The [[instance]] may only be hit if
  `Cull Mask & instance.mask != 0`". Here, which rays see the [[instance]]. The shader never reads the mask: the
  traversal compares it with the ray's cull mask and skips what shares no bit.

A shader can also ask for the hit's **instance [[id]]**: the [[instance]]'s position in the TLAS's array, which is only the
order the records were written in.

The scene: the arrow and a glass panel, the glass above the arrows at z = 0.5, and four [[instances]] written in an
order that is not the order of their custom indices.

@figure table

## Step 2 · Measured: the material by custom index, and by position {background}

One ray per pixel of a 64 by 64 frame, straight down from z = 1, cull mask 0x01; each pixel the material of the custom
index it hits (`renders/measure115.cpp`, plain Vulkan, run by `renders/make.sh`; what it printed is in
`renders/make.out`, without the loader's own lines; measured with validation layer 1.4.357 on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318)):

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
grow with the mesh. A copy that [[moves]] on its own needs an [[instance]] anyway; one that never [[moves]] can be merged, at
that price.

## Step 5 · Two apps: a chain, and a planet {background}

Steps 1 to 4 measured a top level with a program in plain Vulkan. Now two apps of yours each build one and trace it.
Lesson 118 writes the framework's builder for acceleration structures; until then there is none, and both apps build
theirs by hand: the sizes asked for, a buffer, the structure made on it, scratch memory, the build, a barrier. That is
on purpose. After doing it yourself, you will know what Lesson 118's builder does for each build.

@figure levels

**App A, a chain.** Twelve links closed into a ring. A link is a torus of 2,304 triangles, and it is in memory once:
one bottom level, 239,608 bytes on the course's GPU. The top level, 2,112 bytes, holds twelve records: each names the
link's bottom level and gives it a place, a turn and a move, with every second link laid flat. Twelve links merged into
one mesh would be twelve times the triangles (Step 4). The picture is traced by a compute shader, a ray for each pixel,
and the camera is the one a rasteriser would have: the rays run from the near plane to the far plane of its view
volume (Lesson 24). A link is coloured by its custom index, its number around the chain, lit by a normal the shader
works out in the link's own space, and faded with depth.

**App B, a planet.** Two bottom levels: a sphere of 3,968 triangles, 412,704 bytes, and a square of two triangles,
208 bytes. Four records in a top level of 712 bytes: the planet, the lamp, the floor and the moon, stored
in that order. Three of them are the one sphere, at three sizes. Each record's custom index is its material, 1, 3, 0
and 2: not the order they are stored in, so a shader that reads the position shows it, as in Step 2. And each has a
mask. The shader sends two kinds of ray: from the eye, with cull mask 0x01, and from each point it sees towards the
lamp, with 0x02, to find the shadows. The lamp's sphere has mask 0x01: seen by the first kind, skipped by the second,
which would otherwise always stop at it. The picture is 500 by 300, neither a multiple of the shader's group of 8, so
the dispatch must round up (Lesson 56).

@image 115-reference-a.png,115-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 500 by 300.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; the
lines `RunApps` printed are in `renders/appvariants.out`, without the Why and Hint paragraphs under a failed check, and
with at most the first ten error lines of a run and the last five lines of its log; validation layer 1.4.357 on
lavapipe, with the reference framework's messenger, which lets a reported call go on: the run fails at its end, on
the count of errors). A run named a.. changes App A, b.. App B.

Each mistake is explained in the step that writes its code: the Step column says which. Some rows use words taught
only there (scratch, the committed intersection, the first-hit flag): read the table once now for its shape, and
again after Step 21.

| Run | Lesson | Step | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|---|
| a01 | 115 | 12 | the top level built with a count of 1 | stage 5, 1 of 6 | only link 0 is traced: the five checks on other links read sky |
| a02 | 115 | 12 | no custom index set: all 0 | stage 5, 1 of 6 | every link is link 0's red |
| a03 | 115 | 9 | the query never walked: no `rayQueryProceedEXT` | stage 3 | "The shader walks each ray through the top level"; run alone, without the stages, every pixel is sky (`renders/more.out`, a-not-walked) |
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
| a21 | 115 | 9 | the committed intersection read without the test for a hit | stage 4, exit code 139 | the app crashed |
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
| b09 | 115 | 21 | the second ray started on the [[surface]] itself | stage 5, 6 of 8 | the two checks on the planet: it shadows itself |
| b25 | 115 | 21 | the second query without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 8 of 8 | none |
| b10 | 115 | 18 | the top level built with a count of 3 | stage 5, 7 of 8 | no moon |
| b11 | 115 | 17 | every record naming the sphere's bottom level | stage 5, 4 of 8 | the floor's record is a sphere 32 across, the eye inside it: no sky, no flat floor |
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
| b22 | 56 | 19 | the pixel from `gl_LocalInvocationID` | stage 5, 0 of 8 | every group writes the same 8 by 8 pixels |
| b23 | 56 | 9 | no test of the picture's size in the shader | passes, 8 of 8 | none |
| b24 | 56 | 19 | the groups worked out for 16 by 16 | stage 5, 1 of 8 | a quarter of the picture written |

The lessons are those each mistake belongs to: this lesson's (115), and the older ones the apps use (114, 24, 56).

Seven more measurements were made after these, each quoted in the step it belongs to (`renders/more.sh`, its output
`renders/more.out`): the same reference apps with one change each, the same layer, GPU and messenger.

Six of them, as `RunApps` captured them. In App A, the links [[moved]] before they are turned, so that each is swung
round the origin to another place, two links to each of six places (run a22); and glm's own `perspective` in place of `Common::Perspective`, which turns
the picture upside down and starts its rays a good way into the view volume, so that the near side of the chain is cut
open (run a28):

@image 115-a22-moved-then-turned.png,115-a28-opengl-projection.png Left: App A with each link [[moved]], then turned (run a22). Right: with OpenGL's projection (run a28).

In App B, each custom index set to its record's position: the planet has the floor's material, the lamp's sphere the
planet's, the floor the moon's, and the moon shines (run b17). The lamp's mask 0x03: every ray towards the lamp stops
at the lamp's own sphere, and nothing is lit (run b01). The group counts rounded down: the last four columns and the
last four rows are never written, and show whatever the picture's memory held (run b21):

@image 115-b17-custom-index-the-position.png,115-b01-lamp-mask-03.png Left: App B with each custom index its record's position (run b17). Right: with the lamp's mask 0x03 (run b01).

@image 115-b21-groups-rounded-down.png App B with the group counts rounded down (run b21): look at the right edge and the bottom edge.

And every record naming the sphere's bottom level, the floor's too (run b11): the floor's record, scaled by 16, is a
sphere 32 across with the eye inside it, and its chequered inside is all around.

@image 115-b11-one-bottom-level.png App B with every record naming the sphere's bottom level (run b11, captured in a second run of the same change, `renders/more.out`).

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Stage 4 is where most of the structures' own mistakes
show. A usage a buffer lacks, a feature the device lacks, a descriptor never written, an address off its alignment,
a structure never destroyed: `RunApps` stops each one at stage 4, before any check reads the picture, and the validation layer
names each one. Three more are stopped before Vulkan is asked, each with a sentence: `DeviceAddress` refuses a buffer without its
usage (a12), and `MakeInstance` refuses a record (a27, b19).

Nine mistakes pass, each measured, with its reason said where the code is written: no barrier after a build (a14: it is undefined behaviour that works on this GPU, Step 11); the scratch address not rounded up (a15: every address here was a multiple of 8 already, Step 11); the records' address not rounded up (a17: every buffer's address here was a multiple of 16 already, Step 12); `ComputeOperations()` left out (a35: this GPU has one queue family, Step 8); the ray through the pixel's corner (a34: half a pixel [[moves]] no pixel a check reads, Step 9); the eye's rays with cull mask 0xFF (b06: every [[instance]] has bit 0x01, Step 16); the custom index not limited (b20: none is above 3, Step 16); no test of the picture's size (b23: a write outside an image has no effect, Step 19); and the second query without its first-hit flag (b25: the same answer; without the flag the walk may go on past the first hit it finds, which was not measured, Step 21).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/115a/Source/` (new) | `main.cpp`, `Chain.hpp`, `Chain.cpp`, `Shaders/chain.comp` | 8 to 14 |
| `Apps/115b/Source/` (new) | `main.cpp`, `Planet.hpp`, `Planet.cpp`, `Shaders/planet.comp` | 15 to 21 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README also gives the link's mesh, two short functions to copy: the checks read
its picture to the pixel, and this lesson is about what is built from a mesh, not about making one. Both READMEs give
their shader's first lines: GLSL 4.60, the ray query extension and a uniform that is an acceleration structure are
syntax the course has not used before, and those lines are the contract between a shader and its app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, `Cleanup` gives back what the app made itself, and `main.cpp` is the one line that runs it. Each app also
uses two older lessons, where it needs them:

- App A uses [Lesson 114](lesson:114) (`DescribeTriangles`, `ValidateTriangles` and `AlignUp`; and an [[instance]]'s
  transform, a matrix kept column by column, through `MakeInstance`) and [Lesson 24](lesson:24) (clip coordinates, the
  divide by w, the view volume with depth from 0 to 1, and the viewport transform: all four gone through backwards,
  from a pixel to a ray).
- App B uses [Lesson 114](lesson:114) (the custom index, a 24-bit field that `MakeInstance` packs and checks) and
  [Lesson 56](lesson:56) (the dispatch: a picture whose sides are not multiples of the group, counts rounded up,
  invocations past the edge that return).

`RunApps 115` runs both apps, App A and then App B, each through the five stages; `RunApps 115a` runs only App A. Run
`RunApps.bat 115a` (Linux: `./RunApps.sh 115a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Chain.hpp` and `Chain.cpp`. The class
`Apps::Chain` declares its two options, refuses a number of links it cannot draw, makes a device that can build
acceleration structures and trace ray queries, and each frame clears the whole target to the sky's colour and leaves
it in the layout the framework expects. Its input is the command line, which the framework reads; its result, a
captured frame of one colour. A `--links` that is odd, below 6 or above 20 comes back from `Setup` as
`InvalidArgument` before any device is made. A GPU without one of the three extensions or the three features is not
chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends
the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame,
   then `Cleanup` ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, checked before anything is made.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), called in
   the constructor, declares an option and the variable it is written into before `Setup` runs. The chain needs an even
   number of links, since flat and upright links take turns all the way round; 6 are the fewest that still look like a
   chain, and 20 are already more than Step 13's camera can see whole. `Setup` checks the number first, where a wrong
   one costs nothing. `Failed` ([Lesson 10](lesson:10#step-35), Step 35) makes the error to return, a `Result<void>`
   holding the code and the sentence, and logs it.
3. **Three extensions.** `VK_KHR_acceleration_structure` brings the structures and their builds; `VK_KHR_ray_query`
   lets any shader trace a ray; and the first of them requires `VK_KHR_deferred_host_operations` to be enabled with it,
   even by an app that never defers anything. `RequireExtension` of a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) asks for each.
4. **Three features.** An extension enabled is not its feature on: `accelerationStructure` and `rayQuery` are each a
   member of a feature structure of their extension, and `Require` asks for a member by its name. The third is Vulkan
   1.2's `bufferDeviceAddress`: everything a build reads is named by a device address, not by a buffer's handle. A
   `TriangleMeshDesc` holds two of them, and an [[instance]]'s description its bottom level's
   ([Lesson 114](lesson:114#step-8), Steps 8 and 9). The framework sees that feature and makes its allocator hand out
   memory for addresses ([Lesson 37](lesson:37#step-15), Step 15).
5. **A queue that computes.** The trace is a compute shader: `ComputeOperations()` asks for a queue family that can
   dispatch. `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) takes the finished set, chooses a GPU that has
   all of it, and makes the device, the allocator, the frame's resources and the target, or returns the error. It is
   the one step of `Setup` so far, given to `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11), which runs named
   steps in order and returns the first failure, logged with the step's name.
6. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   the sky, (0.035, 0.045, 0.085), and it goes on to its `FinalLayout()`, the layout the framework captures it from.
   One command buffer, begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Chain.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Chain`.
2. `Chain.hpp`: the class `Chain`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two members: `links_`, a `uint32_t`, `12u` at
   first, and `eyeAngle_`, a `float`, `0.f` at first.
3. `Chain.cpp`: the constructor passes the name `"Chain"` and a one-line brief to `App`, then calls `AddOption()` twice:
   `"links"` into `links_`, `"eye_angle"` into `eyeAngle_`, each with a line of help.
4. In an unnamed namespace, a constant `kSky`, a `VkClearColorValue` of `0.035f`, `0.045f`, `0.085f` and `1.f`.
5. `Setup`: if `links_` is below `6u`, above `20u` or odd, return `Failed()` with `ErrorCode::InvalidArgument` and a
   sentence that names the option and the value given.
6. Then return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; `RequireExtension()`
   of the three names, `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`, `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME`
   and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of the three members, `accelerationStructure` of
   `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayQuery` of `VkPhysicalDeviceRayQueryFeaturesKHR` and
   `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`; return `CreateDevice()` given that set, moved in.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
8. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `kSky`, over its one level and one
   layer.
9. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Chain`, derived from `FRG::Framework::App`, in `Source/Chain.hpp` and `Source/Chain.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`--links` even, from 6 to 20, tested at the top of `Setup`; otherwise `InvalidArgument`, with the option and the value in the sentence | flat and upright links alternate, so an odd chain would end with two of a kind side by side. Measured, `--links 7`: "InvalidArgument: --links must be even, from 6 to 20; it is 7", exit code 1 (`renders/options.out`). No check of `RunApps` runs with another number: checked only by reading it, and by trying it.
the three extensions required: `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`, `VK_KHR_ray_query` | the first and the third are what the app uses. The second is required by the first, and "All required device extensions for each extension in the VkDeviceCreateInfo::ppEnabledExtensionNames list must also be present in that list" (`VUID-vkCreateDevice-ppEnabledExtensionNames-01387`). Measured without the second: the layer reports that rule at `vkCreateDevice`, "Missing extension required to enable device extension VK_KHR_acceleration_structure", and stage 4 stops (run a10).
the features `accelerationStructure` and `rayQuery` required | an extension enabled is not its feature on. Measured without the first: "accelerationStructure feature was not enabled" at each of the three calls of the extension the app got to make (`VUID-vkGetAccelerationStructureBuildSizesKHR-accelerationStructure-08933`, `VUID-vkCreateAccelerationStructureKHR-accelerationStructure-03611`, `VUID-vkDestroyAccelerationStructureKHR-accelerationStructure-08934`), and stage 4 stops (run a08). Without the second: the shader's module is reported, "SPIR-V Capability RayQueryKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`), and stage 4 stops (run a09).
the feature `bufferDeviceAddress` required | every input of a build is an address. Measured without it: "The bufferDeviceAddress feature must be enabled" at every `vkGetBufferDeviceAddress` (`VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`), and stage 4 stops (run a11).
`ComputeOperations()` | the trace is a compute dispatch, and it is submitted to the framework's queue: that queue's family must be able to compute. The course's GPU has one queue family, which can: measured without it, all five stages pass (run a35). Checked only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()`, and one `Submit` a frame | the framework reads the target from that layout after the frame, and a frame submits once: a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`). Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.

@checks Stage 3 first looks for `Source/Shaders/chain.comp`, which Step 9 writes: no check is read until then.

@hint
Lesson 56's App A started the same way, and the sample in `Framework/App.hpp`'s comment is the shape. `Require` takes a
pointer to a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the set, so
the seven calls chain. A `VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one layer, is
"the whole target". The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it
into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Chain>(argc, argv)

Chain(): App("Chain", "Torus links closed into a ring: ...")
    AddOption("links", "How many links: even, from 6 to 20", links_)
    AddOption("eye_angle", "Degrees the eye has gone around ...",
              eyeAngle_)

Setup:
    if links_ < 6 or links_ > 20 or links_ is odd:
        return Failed(InvalidArgument,
                      "--links must be even, from 6 to 20; it is " N)
    return RunSteps("Setup", {
        "device": features = DeviceFeatureSet
                  features.ComputeOperations()
                      .RequireExtension(acceleration structure)
                      .RequireExtension(deferred host operations)
                      .RequireExtension(ray query)
                      .Require(accelerationStructure)
                      .Require(rayQuery)
                      .Require(bufferDeviceAddress, of Vulkan 1.2)
                  return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kSky,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The shader: one ray for each pixel {think}

@job
`Shaders/chain.comp`, new: the whole trace, before there is anything to trace. One invocation for each pixel. It
finds the two points of the camera's view volume that lie under its pixel's centre, on the near plane and on the far
plane; sends one ray from the first towards the second through the top level, with a ray query; and writes the pixel:
the sky if the ray hit nothing, or the colour of the link it hit, which the link's custom index chooses. Its inputs:
the picture and the top level, at bindings 0 and 1 of set 0, and a push-constant block of a matrix and a count. No app
uses it yet: after this step `RunApps` compiles it, checks it, and for the first time runs the app. Step 14 comes
back to it for the shading.

@idea
1. **A contract, given.** GLSL 4.60 is the version ray queries need; the extension `GL_EXT_ray_query` gives the types
   `accelerationStructureEXT` and `rayQueryEXT` and the `rayQuery...EXT` functions. The top level is a uniform of the
   first type, read through a descriptor of type `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`. The course has not
   used this syntax before, so the README gives the file's first lines: they are what Step 13's set and push constants
   must agree with.
2. **A pixel, back to clip space.** [Lesson 24](lesson:24#step-5), Step 5, took normalised device coordinates to
   pixels: x from -1 to 1 across the width. This goes the other way: the pixel's centre, half a pixel in from its
   corner, over the size, times 2, less 1. The y needs no flip here: clip space's y runs down, as the picture's rows do
   ([Lesson 24](lesson:24#step-5), Step 5); `Common::Perspective`, in Step 13, is where the world's up becomes up on
   the screen.
3. **Two depths, two points.** The view volume keeps depth from 0 at the near plane to 1 at the far plane
   ([Lesson 24](lesson:24#step-2), Step 2). So under this pixel lie the clip-space points (x, y, 0, 1) and (x, y, 1, 1).
   The matrix the app pushes, `clipToWorld`, is the inverse of projection times [[view]]: it takes each back towards
   the world.
4. **Undo the divide.** A projection puts the distance from the eye into w, and the pipeline divides by it
   ([Lesson 24](lesson:24#step-1), Step 1). The inverse matrix gives the world point times some w of its own: dividing
   x, y and z by that w gives the point. The ray starts at the near point and ends at the far point: exactly the part
   of the world a rasteriser would not have clipped away.
5. **The query.** `rayQueryInitializeEXT` starts a query: the top level, the ray flags, a cull mask, the origin, the
   least distance, the direction, the greatest distance. `rayQueryProceedEXT` walks it, through the top level and,
   under each [[instance]] the ray reaches, the bottom level; it returns false when the walk is over. Every triangle
   here is opaque, so the walk needs no help from the shader: started, walked to its end, asked.
6. **Hit, or sky.** The walk keeps the nearest hit: the **committed** intersection. A ray that hit nothing has none,
   and its pixel is the sky. One that hit a triangle is asked for its [[instance]]'s custom index, the link's number,
   which picks the link's place on a colour wheel: three cosines, a third of a turn apart.

@figure ray

@plan
1. The contract, as the README gives it: GLSL version 460; the extension `GL_EXT_ray_query`, required; the local size,
   8 by 8; the picture at set 0, binding 0, an `rgba8` `writeonly` `image2D`; the top level at binding 1, an
   `accelerationStructureEXT`; a `push_constant` block of `clipToWorld`, a `mat4`, and `links`, a `uint`.
2. A constant `kSky`, the sky's three numbers.
3. `main`: the pixel is the first two numbers of `gl_GlobalInvocationID`; the picture's size is `imageSize()` of it; an
   invocation whose pixel is outside that size returns.
4. The pixel's centre in clip space: the pixel plus `0.5`, over the size, times `2.0`, less `1.0`.
5. Two points: `clipToWorld` times the clip position at depth `0.0`, w `1.0`, and at depth `1.0`. Divide each one's
   first three numbers by its fourth: the ray's origin and its end.
6. The ray's reach is the distance between them; its direction, the step from the origin to the end over the reach.
7. A `rayQueryEXT` variable; `rayQueryInitializeEXT()` with the top level, `gl_RayFlagsOpaqueEXT`, the cull mask
   `0xFF`, the origin, `0.0`, the direction and the reach; then `rayQueryProceedEXT()` in a loop with nothing in it,
   until it returns false.
8. The colour starts as `kSky`. If `rayQueryGetIntersectionTypeEXT()` of the committed intersection is
   `gl_RayQueryCommittedIntersectionTriangleEXT`: the custom index, from
   `rayQueryGetIntersectionInstanceCustomIndexEXT()`, over `links`, is the link's place on the wheel; the colour is a
   half plus half the cosine of a whole turn times that place plus nothing, a third and two thirds.
9. One `imageStore()` of the colour, alpha `1.0`, at the pixel.

@rules
== The contract
the file's first lines as the README gives them: version 460, `GL_EXT_ray_query`, the picture at binding 0, the top level at binding 1, the block of `clipToWorld` and `links` | Step 13's set and push constants are made to match them. Stage 3 compiles the file: without the version or the extension it does not compile (Lesson 02, Step 2: glslang refuses ray tracing and ray queries at 450).
the local size 8 by 8, and an invocation outside the picture's size returns | Step 13 dispatches for groups of 8 by 8. At 512 by 512 the groups cover the picture exactly, so no invocation falls outside. App B's 500 by 300 is where some do (Step 19): measured there without the test, 8 of 8 (run b23), since a write outside an image has no effect. The test saves those invocations their rays: checked only by reading it.
== From a pixel to a ray
the pixel's centre: the pixel plus 0.5, over the size, times 2, less 1, on x and on y | [Lesson 24](lesson:24#step-5), Step 5, the other way round: a pixel's centre is half a pixel in from its corner. Measured through the corner: the picture [[moves]] by half a pixel, and all six checks pass (run a34), since each reads a pixel well inside what it reads. Checked only by reading it.
y is not turned over in the shader | clip space's y runs down, as the picture's rows do, and `Common::Perspective` has already turned the world's up into it. Measured with y flipped again: the picture is upside down, 2 of 6 (run a29).
the near point at depth 0 and the far point at depth 1 | Vulkan's view volume keeps depth from 0 to 1 ([Lesson 24](lesson:24#step-2), Step 2); -1 is where OpenGL's near plane is. Measured with the ray started at depth -1: it starts in front of the near plane, every hit is farther along it, and every link is fainter than it should be: 1 of 6 (run a30).
each point's x, y and z divided by its w | the inverse of a projection gives a point times a w of its own ([Lesson 24](lesson:24#step-1), Step 1, backwards). Measured without the divide: no ray meets the chain, and the picture is all sky: 1 of 6 (run a31).
the ray from the near point, least distance 0, direction one long, greatest distance the reach | the distance t of a hit is then a length in the world, and t over the reach is how far the hit is between the two planes, which Step 14 uses.
== The query
`rayQueryInitializeEXT` with `gl_RayFlagsOpaqueEXT` and the cull mask 0xFF | every link's mask is the description's 0xFF, and 0xFF shares a bit with any mask that is not 0: nothing is hidden in this app. The flag says what is true of the mesh: `TriangleMeshDesc`'s `opaque` starts true (Lesson 114, Step 8).
`rayQueryProceedEXT` until it returns false | a query does nothing until it is walked. Stage 3 looks for `OpRayQueryProceedKHR`, which the call compiles to: measured without the loop, stage 3 stops (run a03).
the committed intersection's type tested before anything else is asked of it | a ray that hit nothing has no committed intersection, and its custom index is not there to ask for. Measured without the test: the app crashed, exit code 139, at stage 4 (run a21).
the colour from the committed custom index: `0.5 + 0.5 cos(2π (index / links + (0, 1/3, 2/3)))` | the README's wheel: the checks expect each link's own colour. Stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR`: measured with the [[instance]] [[id]] in its place, stage 3 stops (run a04). In this app record i has custom index i, so the picture would be the same: that is why this check reads the shader.
one `imageStore` at the pixel, alpha 1 | every pixel of the picture is written once, by its own invocation.

@checks

@hint
`rayQueryEXT query;` declares a query: a local variable like any other. Every query function takes the query first.
The type and the custom index are each asked of the committed intersection by a second argument `true`; `false` asks
of the candidate the walk has stopped at, which this app never needs. `cos` of a `vec3` is the three cosines.
`6.2831853` is a whole turn in radians. The trap: `near.xyz / near.w`, not `near.xyz`: without the divide the two
points are nowhere near the chain.

@pseudo
the contract of the README
kSky = (0.035, 0.045, 0.085)

main:
    pixel = ivec2(the global invocation id .xy)
    size = imageSize(picture)
    if pixel.x >= size.x or pixel.y >= size.y: return
    clip = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0
    near = camera.clipToWorld * (clip, 0.0, 1.0)
    far  = camera.clipToWorld * (clip, 1.0, 1.0)
    origin = near.xyz / near.w;  end = far.xyz / far.w
    reach = length(end - origin)
    direction = (end - origin) / reach
    a rayQueryEXT query
    rayQueryInitializeEXT(query, scene, gl_RayFlagsOpaqueEXT, 0xFF,
                          origin, 0.0, direction, reach)
    while rayQueryProceedEXT(query): nothing
    colour = kSky
    if the committed type is gl_RayQueryCommittedIntersectionTriangleEXT:
        turn = float(the committed custom index) / float(camera.links)
        colour = 0.5 + 0.5 * cos(6.2831853 * (turn + (0, 1/3, 2/3)))
    imageStore(picture, pixel, (colour, 1.0))

@mine

@seen Every stage runs now. Stage 3 finds both instructions in the shader. Stage 4 runs the app, which does not use the shader yet: the picture is Step 8's sky. One check passes, the one that reads the sky inside the chain; the five that read a link fail.

## Step 10 · One link, where a build can read it {quick}

@job
`Chain.hpp` and `Chain.cpp` again: one more step of `Setup`, `"link"`, done by a new function `MakeLink`. It makes the
link's mesh, with the two functions the README gives, and puts its vertices and its indices into two buffers that an
acceleration structure build can read. Its result: the two buffers and the two counts, kept as members. A buffer that
cannot be made comes back as its error.

@idea
1. **The mesh is given.** A link is a torus around the z axis: 48 rings of 24 points, 1,152 vertices of three floats,
   and two triangles for each of the 1,152 quads between them, 2,304 triangles. `TorusVertices` and `TorusIndices` are
   in the README, to copy: this lesson is about what is built from a mesh, not about making one.
2. **A build reads addresses.** A bottom level is built from the vertices at one address and the indices at another
   ([Lesson 114](lesson:114#step-8), Step 8). So each buffer must be able to give its address: the usage
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, without which `DeviceAddress`
   ([Lesson 15](lesson:15#step-18), Step 18) refuses.
3. **And it must be allowed to read them.** A buffer a build reads its input from needs the usage
   `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` as well.
4. **One call a buffer.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer of some
   data's size, with the usage asked, and copies the data in. The buffers are members: a structure does not copy its
   mesh's buffers, but Step 11's build must find them alive.

@plan
1. `Chain.hpp`: the function `MakeLink`, private, returning a `Result` of nothing; the members `vertices_` and
   `indices_`, each an `std::optional` of `Resources::Buffer`, and `vertexCount_` and `indexCount_`, each `0u` at
   first.
2. `Chain.cpp`: the four constants and the two functions of the README, in the unnamed namespace.
3. `MakeLink`: call `TorusVertices()` and `TorusIndices()`; keep how many of each there are.
4. One usage for both buffers: build input, read only, together with shader device address.
5. `HostBuffer()` of the points, as a span of `glm::vec3`, with that usage, moved into `vertices_`; a failure
   returned as it is. The same for the indices, a span of `uint32_t`, into `indices_`.
6. `Setup`: the step `"link"`, after `"device"`, returns `MakeLink()`.

@rules
`TorusVertices` and `TorusIndices` as the README gives them | the checks read the picture to the pixel, and a pixel near a link's edge depends on where the mesh's triangles are.
both usages on both buffers: build input, read only, and shader device address | "The buffers from which the buffer device addresses for all of the geometry.triangles.vertexData, geometry.triangles.indexData ... are queried must have been created with the VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR usage flag set" (`VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673`). Measured without the first usage: the layer reports that rule for both addresses at Step 11's build, and stage 4 stops (run a07). Without the second: `DeviceAddress` refuses with `InvalidArgument` (Lesson 15, Step 18), in the reference framework's words "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address", and `Setup` fails at Step 11's step with exit code 1 (run a12).
the buffers kept as members, and the two counts with them | Step 11's build reads the buffers, after this function has returned, and its description needs both counts.

@checks No check reads this step yet: the picture is still Step 8's sky. Stage 4 does run it, with the validation layer on.

@hint
`std::span<const glm::vec3>(points)` is a span of a vector's elements, and `HostBuffer`'s template takes a span of
anything trivially copyable. `MoveInto` puts a `Result`'s value into a member and returns a `Result` of nothing: the
error if there was one. A `glm::vec3` is three floats, 12 bytes, with nothing between one and the next.

@pseudo
MakeLink:
    points = TorusVertices(); indices = TorusIndices()
    vertexCount_ = points.size(); indexCount_ = indices.size()
    usage = ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY
            | SHADER_DEVICE_ADDRESS
    made = HostBuffer(Device(), Allocator(), span(points), usage,
                      "link vertices").MoveInto(vertices_)
    if not made: return made
    return HostBuffer(Device(), Allocator(), span(indices), usage,
                      "link indices").MoveInto(indices_)

Setup: ... "link": return MakeLink()

@mine

@seen The same picture, and one more line in the app's log, `Apps/115a/Output/RunApps/Chain.log`: "Setup: step 2 of 2, link", with its time.
## Step 11 · A build, by hand: the bottom level {think}

@job
`Chain.hpp` and `Chain.cpp` again: the function that builds one acceleration structure, `BuildStructure`; the function
that builds the link's bottom level with it, `BuildLink`, as one more step of `Setup`, `"bottom level"`; and `Cleanup`.
`BuildStructure` is given a type, bottom or top level, one geometry and how many primitives it has; it fills a
`Structure`: Vulkan's handle, the buffer the structure lives in, its device address and its size in bytes.
`BuildLink` describes the link's mesh from Step 10's buffers, checks the description, builds the bottom level and
logs its size. `Cleanup` destroys the structure. Failures: the extension's functions not loaded is `Require`'s
`NotSupported`; a mesh that `ValidateTriangles` refuses is `InvalidArgument` with its first sentence; a buffer, the
structure or the submission that fails comes back as its own error.

@idea
1. **The functions are the device's.** The five calls of this step belong to `VK_KHR_acceleration_structure`, and the
   loader's library does not export them by name (`renders/loader.out`). `DeviceFunctions`
   ([Lesson 10](lesson:10#step-38), Step 38) asked the device for each when the framework made it, and `Functions()`
   lends them ([Lesson 37](lesson:37#step-13), Step 13); `Require` says plainly when one is missing.
2. **Ask before you allocate.** A structure's size is the device's business: it depends on the driver. So the build is
   described first, in a `VkAccelerationStructureBuildGeometryInfoKHR`: the type, one geometry, a wish to trace fast.
   `vkGetAccelerationStructureBuildSizesKHR` reads the description and the count of primitives, no data, and answers
   with two sizes: the structure's, and the scratch memory its build needs.
3. **A buffer, then the structure on it.** An acceleration structure owns no memory: it lives in a buffer made for
   it, with the usage `ACCELERATION_STRUCTURE_STORAGE`. `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10)
   makes the buffer; `vkCreateAccelerationStructureKHR` makes the structure on it, empty.
4. **Scratch, at an address the device takes.** The build needs working memory, by address, and the address must be
   a multiple of the device's `minAccelerationStructureScratchOffsetAlignment`: 8 on the course's GPU, up to 256
   elsewhere. So the scratch buffer is made that much larger than asked, and its address rounded up with `AlignUp`
   ([Lesson 114](lesson:114#step-10), Step 10). It is a local: when the build has run, it is not needed again.
5. **The build, and a barrier.** `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) records, submits and
   waits. It records `vkCmdBuildAccelerationStructuresKHR`, then `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25): what the build wrote must be visible to whatever reads the structure
   later, the top level's build and the shader's trace. Waiting for a fence does not say that; a barrier does.
6. **Where it is.** `vkGetAccelerationStructureDeviceAddressKHR` gives the structure's address: what an [[instance]]
   names its bottom level by, in Step 12.
7. **The bottom level is one call of it.** `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) turns a
   `TriangleMeshDesc` into the geometry and its count of triangles; `ValidateTriangles` first: it names, in a sentence, a mesh that
   cannot describe triangles at all (no vertices, an index count that is not a multiple of three, a stride shorter
   than a vertex, an address of 0). It does not check the counts themselves: a wrong count still builds without a
   word (Lesson 114, Step 4).
8. **Yours to destroy.** The framework destroys what it made. The structure is a Vulkan handle the app made itself:
   `Cleanup` destroys it, and the buffer it lives in follows when the app's members go. `Cleanup` also runs after a
   `Setup` that failed ([Lesson 37](lesson:37#step-21), Step 21), perhaps before there was a device: it asks for the
   device only where a structure exists.

@figure build

@plan
1. `Chain.hpp`: the override `Cleanup`; a public struct `Structure` of four: `handle`, a `VkAccelerationStructureKHR`,
   null at first; `storage`, an `std::optional` of `Resources::Buffer`; `address`, a `VkDeviceAddress`; and `bytes`, a
   `VkDeviceSize`. The functions `BuildStructure`, taking a `VkAccelerationStructureTypeKHR`, a
   `VkAccelerationStructureGeometryKHR` by reference, a `uint32_t` count and a `Structure` to fill, and `BuildLink`.
   The member `link_`, a `Structure`.
2. `BuildStructure`: take `Functions()`; if its `Require()` of `"vkCmdBuildAccelerationStructuresKHR"` fails, return
   that.
3. A build geometry info: the type given; the flag `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`; the
   mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR`; one geometry, the one given. Ask
   `vkGetAccelerationStructureBuildSizesKHR()` for the sizes of a build on the device,
   `VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR`, with the count.
4. A buffer of `accelerationStructureSize` bytes, usage acceleration structure storage and shader device address,
   device-local memory, moved into the structure's `storage`. Then `vkCreateAccelerationStructureKHR()`, through
   `Core::Call()` of the call's name and a lambda that makes the call, with that buffer, that size and the type, into `handle`; keep the size in `bytes`.
5. The device's scratch alignment: a `VkPhysicalDeviceAccelerationStructurePropertiesKHR` chained into a
   `VkPhysicalDeviceProperties2`, filled by `vkGetPhysicalDeviceProperties2()`.
6. A scratch buffer, local, of `buildScratchSize` plus the alignment, usage storage buffer and shader device address.
   Its `DeviceAddress()`, rounded up with `AlignUp()`, is the info's scratch address; the structure's handle is its
   destination.
7. One range, whose `primitiveCount` is the count. `ImmediateSubmit()` with `SetupPool()`, recording
   `vkCmdBuildAccelerationStructuresKHR()` of the one info and a pointer to the range, then `RecordMemoryBarrier()`:
   from the build stage's acceleration-structure writes to the acceleration-structure reads of the build stage and
   the compute shader stage. A failure is returned.
8. `vkGetAccelerationStructureDeviceAddressKHR()` of the handle, into `address`.
9. `BuildLink`: the two buffers' `DeviceAddress()`; a `TriangleMeshDesc` of them, `vertexCount_`, a stride of one
   `glm::vec3`, and `indexCount_`. If `ValidateTriangles()` returns any sentence, return `Failed()` with the first.
   `DescribeTriangles()`; `BuildStructure()` of a bottom level, its geometry and its range's count, into `link_`. Log
   the triangles and `link_.bytes`.
10. `Cleanup`: if `link_.handle` is not null, `vkDestroyAccelerationStructureKHR()` through `Functions()`, and the
    handle back to null. `Setup`: the step `"bottom level"`.

@rules
== The description and the sizes
`Require` of `"vkCmdBuildAccelerationStructuresKHR"` first, its failure returned | the pointers in `DeviceFunctions` are null when the extension was not enabled, and calling a null pointer is a crash; `Require` turns that into `NotSupported`, "... was not loaded: enable VK_KHR_acceleration_structure on the device" (Lesson 10, Step 38). One name stands for the five: they come from the one extension.
the build described once: the type given, mode build, one geometry, prefer fast trace; the same description for the sizes and for the build | the sizes are for a description: built from another, they may not be enough. Fast trace: the chain is built once and traced every frame.
the sizes asked for a build on the device, with the count of primitives | `VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR`: the GPU builds it, in a command buffer. The count is triangles for a bottom level and [[instances]] for a top level.
== The structure and its scratch
the structure's buffer: `accelerationStructureSize` bytes, usage acceleration structure storage and shader device address; the structure made on it with that size and the type given, through `Core::Call` | "buffer must have been created with the VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR usage flag set" (`VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614`). Measured without it: the layer reports that rule, the call's check turns the report into `ValidationFailed`, and `Setup` fails at "bottom level" with exit code 1 (run a05, made before 25 November with the macro `FRG_CHECK`, which counted the layer's reports as `Core::Call` does).
the scratch buffer: `buildScratchSize` plus the alignment, usage storage buffer and shader device address | the layer looks for a buffer with storage-buffer usage behind the whole scratch range. Measured without it: "pInfos[0].scratchData.deviceAddress ... has no buffer(s) associated that are valid" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12261`, a rule of 1.4.357's registry; 1.3.275 had it as `pInfos-03674`), once for each build, and stage 4 stops (run a06).
the scratch address rounded up to `minAccelerationStructureScratchOffsetAlignment` | "its scratchData.deviceAddress member must be a multiple of VkPhysicalDeviceAccelerationStructurePropertiesKHR::minAccelerationStructureScratchOffsetAlignment" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`); the extra bytes leave room to round up. Lesson 114, Step 5, measured the layer reporting an address off it. Here the allocator's addresses were multiples of 8 already: measured without the rounding, all five stages pass (run a15). Checked only by reading it; another GPU's alignment may be 256.
== The build
one range with the count; the build recorded by `ImmediateSubmit` through `SetupPool()` | `ImmediateSubmit` waits for the GPU (Lesson 15, Step 16), so the structure is built when the function returns. `SetupPool()` is the pool the framework keeps for work outside the frames.
after the build, in the same command buffer, a memory barrier: from stage `ACCELERATION_STRUCTURE_BUILD`, access `ACCELERATION_STRUCTURE_WRITE`, to stages `ACCELERATION_STRUCTURE_BUILD` and `COMPUTE_SHADER`, access `ACCELERATION_STRUCTURE_READ` | the top level's build reads the bottom level, and the shader reads the top level: each must see the writes before it. Waiting on a fence does not say so: a fence signal's "second access scope is empty" (the specification 1.4.357, "Fences", the fence signal operation). Measured without the barrier: all five stages pass, and synchronization validation says nothing (run a14). It works on this GPU and is not right: no check can see it. Checked only by reading it.
the structure's address from `vkGetAccelerationStructureDeviceAddressKHR`, kept | an [[instance]] names its bottom level by it (Step 12).
== The bottom level, and the end
`ValidateTriangles` before `DescribeTriangles`; the stride 12, three floats | `ValidateTriangles` names a mesh that cannot describe triangles at all (no vertices, an index count that is not a multiple of three, a stride shorter than a vertex, an address of 0) before Vulkan is asked. `TorusVertices` gives bare positions, one `glm::vec3` after another. No run here left the call out or changed the stride: checked only by reading it.
the app's log line: "one link: 2304 triangles, a bottom level of N bytes" | the README's. No check reads the log: checked only by reading it. On the course's GPU N is 239608.
`Cleanup` destroys the structure, through `Functions()` | it is a handle the app made. Measured with nothing destroyed: at the device's end the layer reports "has 2 leaked objects that have not been destroyed", both structures of the finished app (`VUID-vkDestroyDevice-device-05137`), and stage 4 stops (run a16).
`Cleanup` asks for `Functions()` and `Device()` only where a handle is not null | `Cleanup` runs after a failed `Setup` too, and before `CreateDevice` there is no device: `Device()` is a bug to call (`Framework/App.hpp`), and the functions are that device's. `--links 7` fails before the device is made: measured, it ends with its sentence and exit code 1, not with an assertion (`renders/options.out`).

@checks No check of the picture reads this step yet. Stage 4 runs the build, with the validation layer watching every call of it.

@hint
`LogInfo() << LogCategory() << ... << End()` logs a line; `LogCategory()` is the app's name, from `App`. A Vulkan structure written `VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_...};` has its
`sType` set and the rest zero. `vkGetAccelerationStructureBuildSizesKHR` takes the count by address: a pointer to
one `uint32_t` for each geometry. The trap: `vkCmdBuildAccelerationStructuresKHR` takes an array of pointers to arrays
of ranges, so make a pointer to your one range, and give that pointer's address.

@pseudo
BuildStructure(type, geometry, primitives, out):
    vk = Functions()
    if not vk.Require("vkCmdBuildAccelerationStructuresKHR"): return it
    info: type, PREFER_FAST_TRACE, mode BUILD, 1 geometry, &geometry
    vk.vkGetAccelerationStructureBuildSizesKHR(device, DEVICE build type,
                                               &info, &primitives, &sizes)
    out.storage = BufferBuilder: sizes.accelerationStructureSize,
        ACCELERATION_STRUCTURE_STORAGE | SHADER_DEVICE_ADDRESS, DeviceLocal
    create: out.storage's buffer, that size, type
    Core::Call("vkCreateAccelerationStructureKHR", a lambda returning
        vk.vkCreateAccelerationStructureKHR(device, &create,
                                            null, &out.handle))
    a failure: return it
    out.bytes = sizes.accelerationStructureSize
    limits = the acceleration structure properties, chained into
             vkGetPhysicalDeviceProperties2
    alignment = limits.minAccelerationStructureScratchOffsetAlignment
    scratch = BufferBuilder: sizes.buildScratchSize + alignment,
        STORAGE_BUFFER | SHADER_DEVICE_ADDRESS, DeviceLocal
    info.dstAccelerationStructure = out.handle
    info.scratchData.deviceAddress = AlignUp(scratch's address, alignment)
    range = {primitives, 0, 0, 0}; ranges = &range
    ImmediateSubmit(Device(), SetupPool(), cb:
        vk.vkCmdBuildAccelerationStructuresKHR(cb, 1, &info, &ranges)
        RecordMemoryBarrier(cb, AS_BUILD, AS_WRITE,
                            AS_BUILD | COMPUTE_SHADER, AS_READ))
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(device,
                                                                out.handle)

BuildLink:
    mesh: vertices_'s address, vertexCount_, stride 12,
          indices_'s address, indexCount_
    problems = ValidateTriangles(mesh)
    if any: return Failed(InvalidArgument, "the link's mesh: " first)
    link = DescribeTriangles(mesh)
    BuildStructure(BOTTOM_LEVEL, link.geometry,
                   link.range.primitiveCount, link_)
    log "one link: " triangles " triangles, a bottom level of "
        link_.bytes " bytes"

Cleanup:
    if link_.handle is not null:
        Functions().vkDestroyAccelerationStructureKHR(device, it, null)
        link_.handle = null
    return Ok()

@mine

@seen The same picture. The app's log now has its own first line, which on the course's GPU reads:

@terminal renders/appvariants.out 9-9

## Step 12 · Twelve instances, one top level {think}

@job
`Chain.hpp` and `Chain.cpp` again: one more step of `Setup`, `"top level"`, done by `BuildChain`. It writes one
[[instance]] record for each link: the link's place, as a transform; its number, as the custom index; and the bottom
level's address. It puts the records into a buffer a build can read, at its first address that is a multiple of 16,
and builds the top level from them with Step 11's `BuildStructure`. Its result: the records' buffer and the top level,
kept as members, and a line in the log. A record `MakeInstance` refuses is `InvalidArgument`.

@idea
1. **Where the links are.** Their centres lie on a circle in the xz plane, link i at the angle i twelfths of a turn.
   Neighbours are 0.7 apart, which makes the circle's radius 0.7 over twice the sine of half the angle between them:
   1.35 for twelve links.
2. **A place is three matrices.** In its own space a link lies in the xy plane, around z. Read from the right, as
   matrices apply: an even link is first laid flat, a quarter turn about x; every link is then turned about y by a
   quarter turn less its angle, which points an upright link's own z axis away from the chain's middle (a flat link,
   turned about its own axis, looks the same); then it is [[moved]] to its centre. A flat link lies in the chain's plane; an upright one stands along the chain, through the holes of its two
   neighbours. glm writes it as a product: the move, times the turn about y, times the quarter turn.
3. **Column by column.** `AsInstanceDesc`'s transform is 16 floats, column by column, and so is a `glm::mat4`:
   `glm::value_ptr` gives its 16 floats in that order. `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) turns
   them into the 3 by 4 rows the record wants; Lesson 114, Step 3, measured what copying them as they lie does.
4. **The custom index is the link's number.** Step 9's shader reads it back to colour the link. The mask stays 0xFF,
   the description's default: every ray may hit every link. `MakeInstance` refuses a record without a bottom level's
   address, so `link_.address` goes in.
5. **The records, where the build reads them.** A host-visible buffer, with Step 10's two usages. The build reads
   the records at an address the specification asks to be a multiple of 16, and nothing promises that a buffer's
   address is one. On the course's GPU every one was; on your AMD RX 9070 XT, App B's was not, and an earlier version
   of these apps, which only checked the address, stopped there. So the buffer is made 15 bytes larger than the
   records, with `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10), and the records go at its first address
   that is a multiple of 16: the buffer's address rounded up with `AlignUp` ([Lesson 114](lesson:114#step-10),
   Step 10), as Step 11 does for the scratch, and `Write` ([Lesson 15](lesson:15#step-15), Step 15) at that offset,
   the rounded address less the buffer's. The rounding adds at most 15 bytes to the address, so the records always fit.
   `HostBuffer` cannot do this: it writes at the buffer's start.
6. **The top level is `BuildStructure` again.** One geometry whose type is [[instances]] and whose data is the
   records' address; its primitives are the records, so the count is the number of links.

@figure chain

@plan
1. `Chain.hpp`: the function `BuildChain`; the members `instances_`, an `std::optional` of `Resources::Buffer`, and
   `chain_`, a `Structure`.
2. `Chain.cpp`: a constant `kSpacing`, `0.7f`. `BuildChain`: the circle's radius, `kSpacing` over twice the sine of
   `Common::kPi` over the number of links.
3. For each link: its angle, a whole turn times its number over the number of links; its centre, the radius times the
   angle's cosine on x, nothing on y, the radius times its sine on z.
4. Its place: `glm::translate()` of the centre, times `glm::rotate()` about y by a quarter turn less the angle; for an
   even link, times `glm::rotate()` about x by a quarter turn.
5. An `AsInstanceDesc`: the place's 16 floats copied into `transform` from `glm::value_ptr()`; `customIndex`, the
   link's number; `blas`, `link_.address`. `MakeInstance()`; an empty result returns `Failed()`, naming the link.
6. A `std::span` of the records. `BufferBuilder()`: the span's `size_bytes()` plus `15u`, usage build input, read
   only, and shader device address, `GpuMemory::MemoryUsage::HostVisible`, a name; `Build()` into `instances_`. Its
   `DeviceAddress()`, rounded up to `16u` with `RayTracing::AlignUp()`: the records' address. `Write()` the span's
   bytes at that address less the buffer's; a failure is returned.
7. A `VkAccelerationStructureGeometryKHR` of type `VK_GEOMETRY_TYPE_INSTANCES_KHR`: its `instances` part's `sType`
   set, and the data's device address the records' address.
8. `BuildStructure()` of a top level, that geometry and the number of links, into `chain_`. Log the links and
   `chain_.bytes`.
9. `Cleanup`: both structures, the top level first. `Setup`: the step `"top level"`.

@rules
== The places
link i at the angle i over the number of links, of a whole turn; its centre (r cos a, 0, r sin a), with r = 0.7 / (2 sin(π / links)) | the README's chain: the checks read links where these numbers put them.
the place: the move, times the turn about y by a quarter turn less the angle, times, for an even link, a quarter turn about x | a product applies from the right. Measured in the other order, the turn times the move: each link is swung round the origin to another place, 0 of 6 (run a22). With the quarter turn on the left, made last: an even link, once placed, is swung a quarter turn about the world's x axis, out of the chain's plane, 4 of 6 (run a26).
the quarter turn about x for even links only | measured with every link laid flat: 2 of 6 (run a24). With no link laid flat: 3 of 6 (run a36).
the turn about y is a quarter turn less the angle, not the angle less a quarter turn | measured the other way: the flat links look the same, since a torus turned about its own axis is the same torus, and four of the six upright ones stand at another angle to the chain: 5 of 6, the one check on an upright link away from the front and the back (run a25).
the 16 floats in `transform` column by column, as `glm::value_ptr` gives them | `AsInstanceDesc`'s transform is column-major (Lesson 114, Step 9). Measured row by row: the [[moves]] are lost and the turns transposed, every link at the middle: 1 of 6 (run a23).
== The records
`customIndex` the link's number | Step 9's shader colours by it. Measured with none set: every link is link 0's red, 1 of 6 (run a02).
`blas` the bottom level's address; a record `MakeInstance` refuses ends `Setup` | `MakeInstance` refuses an address of 0 (Lesson 114, Step 9). Measured with it left out: "InvalidArgument: MakeInstance refused link 0", exit code 1 (run a27).
the records in one host-visible buffer, usage build input, read only, and shader device address | Step 10's rule, for the same reason: the build reads them by an address.
the buffer 15 bytes larger than the records, and the records at its first address that is a multiple of 16 | the layer's words for the rule: "must be aligned to 16 bytes when geometryType is VK_GEOMETRY_TYPE_INSTANCES_KHR and geometry.[[instances]].arrayOfPointers is VK_FALSE" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`). Vulkan promises a buffer no such alignment for this usage. On the course's GPU every buffer's address was a multiple of 16; on your AMD RX 9070 XT, App B's records' buffer was not, and the earlier version of the apps, which checked the address and stopped, ended `Setup` there with "NotSupported: the [[instances]]' address is not a multiple of 16". Measured: the records written at the buffer's own address, not rounded up: the app passes here (run a17), because here the two are the same: checked only by reading it. The records 4 bytes past the rounded address: the layer reports the rule at the build, and stage 4 stops (run a18).
== The top level
one geometry of type `VK_GEOMETRY_TYPE_INSTANCES_KHR`, its `instances` part's `sType` set, its data the records' address; the count the number of links | a top level's primitives are its records. Measured with a count of 1: only link 0 is in the top level, 1 of 6 (run a01).
`Cleanup` destroys both structures | Step 11's rule: the leak the layer reported there named both.

@checks No check of the picture reads this step yet: nothing traces the top level until Step 13. Stage 4 runs both builds.

@hint
`glm::translate(glm::mat4(1.f), centre)` is a move, and `glm::rotate(glm::mat4(1.f), angle, axis)` a turn of `angle`
radians about `axis`; they are in `Common/Maths.hpp`'s includes. `std::copy_n` copies 16 floats into
`desc.transform.begin()`. The geometry's `geometry` member is a union: set `geometry.instances`, not
`geometry.triangles`. `Write` takes bytes: `std::as_bytes()` of the span. The trap: the product reads from the right. `translate * rotate` turns the link where it lies,
then [[moves]] it; `rotate * translate` [[moves]] it, then swings it round the origin.

@pseudo
BuildChain:
    ringRadius = kSpacing / (2 * sin(pi / links_))
    for i in 0 .. links_ - 1:
        angle = 2 * pi * i / links_
        centre = (ringRadius * cos(angle), 0, ringRadius * sin(angle))
        place = translate(centre) * rotate(pi / 2 - angle, about y)
        if i is even: place = place * rotate(pi / 2, about x)
        desc.transform = the 16 floats of place, column by column
        desc.customIndex = i; desc.blas = link_.address
        record = MakeInstance(desc)
        if empty: return Failed(InvalidArgument,
                                "MakeInstance refused link " i)
        records += record
    all = span(records)
    instances_ = BufferBuilder: size all.size_bytes() + 15,
        usage BUILD_INPUT_READ_ONLY | SHADER_DEVICE_ADDRESS,
        HostVisible, named; Build()
    start = instances_'s DeviceAddress()
    address = AlignUp(start, 16)
    instances_.Write(bytes of all, address - start)
    geometry: type INSTANCES; instances.sType set;
              instances.data.deviceAddress = address
    BuildStructure(TOP_LEVEL, geometry, links_, chain_)
    log links_ " links: a top level of " chain_.bytes " bytes"

Cleanup: for chain_, then link_: destroy it if it exists

@mine

@seen The same picture: the chain is built, and nothing looks at it yet. The log has a second line of the app's:

@terminal renders/appvariants.out 10-10

## Step 13 · The picture: the camera, the dispatch, the blit {think}

@job
`Chain.hpp` and `Chain.cpp` again: three more steps of `Setup`, `"picture"`, `"set"` and `"pipeline"`, and a frame
that traces. `MakePicture` makes the image the shader writes; `MakeSet` makes the set that hands the shader the
picture and the top level; `MakePipeline` makes the compute pipeline from Step 9's shader and works out the groups.
Each frame works out the camera, pushes its inverse to the shader, dispatches, and blits the picture onto the target
in place of Step 8's clear. Inputs: the top level, `--eye_angle`, the target's size. Result: the chain in the
picture, each link in one flat colour. An image, a set or a pipeline that cannot be made comes back as its error; a
dispatch the device does not allow, as `NotSupported` with `ValidateDispatch`'s sentence.

@idea
1. **A picture of the app's own.** A compute shader writes through a storage image, and the target cannot be one
   when there is a window: a swapchain's image is `B8G8R8A8_UNORM`, made without storage usage
   ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes an `R8G8B8A8_UNORM` image of the target's size,
   and a blit carries it onto the target, converting the format where it differs (Lesson 56's App A did the same).
   `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes the image with its memory and its view, or an error.
2. **A set of two.** Binding 0, the picture, a storage image; binding 1, the top level, an acceleration structure:
   Step 9's two declarations. `DescriptorWriter`'s `WriteAccelerationStructure`
   ([Lesson 31](lesson:31#step-11), Step 11) writes the second. `DescriptorSetLayoutBuilder`
   ([Lesson 30](lesson:30#step-14), Step 14) makes the set's [[layout]] from the two bindings, and
   `DescriptorAllocatorBuilder` (Lesson 30, Step 18) the allocator the one set comes from; each returns its object or
   an error.
3. **The pipeline and the groups.** `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13) with the
   shader, the set's [[layout]] and a push-constant range of 68 bytes; `DispatchFor`
   ([Lesson 55](lesson:55#step-9), Step 9) turns the target's size into groups of 8 by 8, and `ValidateDispatch`
   (Step 11 of that lesson) checks them against the device's limits, which `QueryComputeLimits`
   ([Lesson 55](lesson:55#step-10), Step 10) reads. `ShaderPath` ([Lesson 37](lesson:37#step-13), Step 13) gives the
   shader file's path inside the app's Source folder.
4. **The camera, as a rasteriser would have it.** The eye is 2.6 above the chain's plane and 4.6 from its axis,
   looking at the middle. `Common::LookAt` is the [[view]] matrix; `Common::Perspective` the projection: 45 degrees from top
   to bottom, the near plane 3.5 from the eye and the far plane 7.5. It keeps depth from 0 at the near plane to 1 at
   the far, and it turns y over, so that up in the world is up on the screen (`Common/Maths.hpp`). Their product takes
   a point of the world to clip space ([Lesson 24](lesson:24#step-1), Step 1).
5. **Its inverse, for the shader.** A rasteriser multiplies every vertex by that product. A ray tracer goes the other
   way, from a pixel to the world: the shader gets the inverse matrix, and Step 9 does the rest. Nothing of the
   structures changes when the eye [[moves]]: the top level is built once, and each frame only asks it another
   question.
6. **One frame.** The picture from `UNDEFINED` to `GENERAL`, the layout a storage image is written in; the pipeline,
   the set and the push constants; the dispatch; the picture to `TRANSFER_SRC_OPTIMAL`, a transition that waits for
   the shader's writes; the target to `TRANSFER_DST_OPTIMAL`; the blit; the target to its `FinalLayout()`. Each change of [[layout]] is a
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14), which records the barrier and returns nothing.

@figure frame_a

@plan
1. `Chain.hpp`: a public struct `Camera` of `clipToWorld`, a `glm::mat4`, and `links`, a `uint32_t`; the functions
   `MakePicture`, `MakeSet` and `MakePipeline`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `pipeline_`
   and `groups_`.
2. `Chain.cpp`: the constants `kEyeDistance`, `4.6f`; `kEyeHeight`, `2.6f`; `kFovY`, `45.f`; `kNear`, `3.5f`; `kFar`,
   `7.5f`; `kGroup`, `8u`. Step 8's `kSky` goes: the shader has its own.
3. `MakePicture`: `ImageBuilder`, the target's width and height, `VK_FORMAT_R8G8B8A8_UNORM`, usage storage and
   transfer source, into `picture_`.
4. `MakeSet`: a set [[layout]] of a `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` at binding 0 and a
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR` at binding 1, both for the compute stage; an allocator of one set
   with one descriptor of each type; the set; `DescriptorWriter`: `WriteImage()` of the picture's view at binding 0,
   no sampler, `VK_IMAGE_LAYOUT_GENERAL`, the storage-image type; `WriteAccelerationStructure()` of `chain_.handle` at
   binding 1; `Update()`.
5. `MakePipeline`: `DispatchFor()` of the target's size for groups of `kGroup` by `kGroup`, into `groups_`;
   `ValidateDispatch()` with `QueryComputeLimits()`, a first sentence returned as `NotSupported`;
   `ComputePipelineBuilder` with `ShaderPath()` of `"Shaders/chain.comp"`, the set's [[layout]] and
   `AddPushConstantRange()` for the compute stage, offset `0u`, the size of `Camera`.
6. `ExecuteIteration`, after the begin: the eye, `kEyeDistance` times the sine of `eyeAngle_` in radians on x,
   `kEyeHeight` on y, `kEyeDistance` times the cosine on z; the aspect, the target's width over its height.
7. `Common::Perspective()` of `kFovY` in radians, the aspect, `kNear` and `kFar`, times `Common::LookAt()` from the
   eye to the origin; a `Camera` of that product's `glm::inverse()` and `links_`.
8. The picture from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline; bind the set at the
   compute bind point; `vkCmdPushConstants()` of the `Camera`; `vkCmdDispatch()` of `groups_`; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
9. In place of the clear: `vkCmdBlitImage()` of the whole picture onto the whole target, `VK_FILTER_NEAREST`. The
   target's two transitions stay as they were.
10. `Setup`: the steps `"picture"`, `"set"` and `"pipeline"`.

@rules
== The picture and the set
the picture: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source | the shader's `rgba8` is this format; the shader writes it and the blit reads it. The target itself cannot be the storage image when there is a window (Lesson 37, Step 16).
the set: binding 0 a storage image, binding 1 an acceleration structure, both for the compute stage; both written | the shader's two declarations. Measured with the second never written: "the descriptor [... Binding 1, Index 0, variable "scene"] is being used in dispatch but has never been updated" (`VUID-vkCmdDispatch-None-08114`), and stage 4 stops (run a13).
the push-constant range: the compute stage, offset 0, 68 bytes, the size of `Camera`, a `glm::mat4` then a `uint32_t` | the shader's block is a `mat4` at byte 0 and a `uint` at byte 64. Measured with a range of 64 bytes: the layer reports the pipeline, "has a push constant buffer Block with range [0, 68] which is outside the VkPushConstantRange of [0, 64]" (`VUID-VkComputePipelineCreateInfo-layout-10069`), and the push of 68 bytes (`VUID-vkCmdPushConstants-offset-01795`), and stage 4 stops (`renders/more.out`, a-range-64).
== The camera
the eye at (4.6 sin e, 2.6, 4.6 cos e), looking at the origin; 45 degrees, the target's width over its height, near 3.5, far 7.5 | the README's camera: the checks read the chain where it puts it, and the depths it gives.
`Common::Perspective`, not glm's own | `Common::Perspective` is Vulkan's: depth from 0 to 1, y turned over (`Common/Maths.hpp`). glm's `perspective` is OpenGL's: depth from -1 to 1, y up. Measured with it: the picture is upside down, and the part of the view volume nearest the eye is missing, since Step 9's depth 0 is then a plane about 4.8 from the eye, where OpenGL's depth is 0, not the near plane at 3.5: 1 of 6 (run a28).
projection times [[view]], then inverted | the [[view]] matrix is applied first: `projection * view * position`. Measured as the two the other way round, and measured not inverted: each time no link is under any check, 1 of 6 (runs a33, a32).
== The frame
the groups from `DispatchFor`, checked by `ValidateDispatch` | Lesson 55, Steps 9 and 11. 512 by 512 in groups of 8 by 8 is 64 by 64 exactly.
the picture in `GENERAL` for the dispatch, then `TRANSFER_SRC_OPTIMAL` for the blit; the target in `TRANSFER_DST_OPTIMAL` for the blit, then its `FinalLayout()` | each use of an image names the layout it expects, and each transition waits for the writes before it (Lesson 26). Lesson 56, Step 5, measured three of them wrong in its App A, the picture never taken to `GENERAL`, blitted from `GENERAL`, and the target left in `TRANSFER_DST_OPTIMAL`: each stops stage 4.
the blit: the whole picture onto the whole target, `VK_FILTER_NEAREST` | the two are the same size, so each pixel goes to its own place; a blit, not a copy, because with a window the target's format is `B8G8R8A8_UNORM` and only a blit converts. Measured on that path, where the log names the swapchain's format, `VK_FORMAT_B8G8R8A8_UNORM`: 6 of 6 (`renders/window.out`, Step 22).

@checks No check passes that did not before: the links are in the picture, each in its one flat colour, and the checks expect them shaded.

@hint
`ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`, `DispatchFor` in `Pipelines/Compute.hpp`, the
descriptor builders in `Descriptors/DescriptorSetLayout.hpp`. A `VkImageBlit` has two corners for the source and two
for the destination: the first of each is zero as it is made, the second is (width, height, 1). `glm::radians` turns
degrees into radians, and `glm::inverse` inverts a matrix. The trap: the order of the product. `Perspective * LookAt`
applies the [[view]] matrix first, as a vertex shader's `projection * view * position` does.

@pseudo
MakePicture: ImageBuilder: TargetWidth() x TargetHeight(),
    R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC -> picture_

MakeSet:
    setLayout_: binding 0 STORAGE_IMAGE, binding 1
                ACCELERATION_STRUCTURE, both COMPUTE
    sets_: SetSetsPerPool(1), one STORAGE_IMAGE,
           one ACCELERATION_STRUCTURE
    set_ = sets_->Allocate(*setLayout_)
    DescriptorWriter: WriteImage(0, picture's view, no sampler,
                                 GENERAL, STORAGE_IMAGE)
                      WriteAccelerationStructure(1, chain_.handle)
                      Update(Device(), set_)

MakePipeline:
    groups_ = DispatchFor({width, height, 1}, {8, 8, 1})
    problems = ValidateDispatch(groups_, {8, 8, 1}, the device's limits)
    if any: return Failed(NotSupported, the first)
    pipeline_ = ComputePipelineBuilder: ShaderPath("Shaders/chain.comp"),
        *setLayout_, push range COMPUTE, 0, sizeof(Camera)

ExecuteIteration(frame): begin
    around = radians(eyeAngle_)
    eye = (4.6 * sin(around), 2.6, 4.6 * cos(around))
    worldToClip = Perspective(radians(45), width / height, 3.5, 7.5)
                  * LookAt(eye, (0, 0, 0))
    camera = { inverse(worldToClip), links_ }
    TransitionImage(picture: UNDEFINED -> GENERAL)
    pipeline_->Bind(cb); vkCmdBindDescriptorSets(compute, set_)
    vkCmdPushConstants(cb, layout, COMPUTE, 0, sizeof(Camera), &camera)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    TransitionImage(picture: GENERAL -> TRANSFER_SRC)
    TransitionImage(target: UNDEFINED -> TRANSFER_DST)
    vkCmdBlitImage(picture -> target, the whole of each, NEAREST)
    TransitionImage(target: TRANSFER_DST -> FinalLayout())
    end; return frame.Submit(cb)

@mine

@seen The chain is there: twelve links, each in the colour its custom index gives it, flat and upright in turn. Still 1 of 6: every check on a link expects it lit and faded with depth, which is Step 14.

## Step 14 · Shading in the link's own space, and depth {think}

@job
`Shaders/chain.comp` again, inside the test for a hit: the link's colour becomes a lit colour, and fades with depth.
For the light, the shader needs the [[surface]]'s normal at the point hit, and has no vertex data to read it from: it
works the normal out, in the link's own space, where every link is the same torus, and takes it to the world with the
[[instance]]'s own matrix. For the depth, it uses how far along the ray the hit is: 0 on the near plane, 1 on the far
one. Result: the finished picture.

@idea
1. **Every link is one torus.** The bottom level holds the link once, in its own space: a tube of radius 0.1 around a
   circle of radius 0.5 in the xy plane. The top level's twelve records only say where that one mesh appears. So a
   question about the link's shape is best asked in the link's own space, where the answer is the same for all twelve.
2. **The ray, as the link sees it.** To test an [[instance]], the walk takes the ray into the [[instance]]'s own
   space with the inverse of its transform. The query hands that ray out: `rayQueryGetIntersectionObjectRayOriginEXT`
   and `rayQueryGetIntersectionObjectRayDirectionEXT`. The hit's distance t, from `rayQueryGetIntersectionTEXT`, is
   the same number along both rays: the hit, in the link's space, is that origin plus t times that direction.
3. **A torus's normal.** The nearest point of the tube's middle circle to the hit is the hit's x and y, made 0.5
   long, with z 0. From there to the hit is straight out through the tube's wall: the normal.
4. **Back to the world.** The light's direction is the world's. `rayQueryGetIntersectionObjectToWorldEXT` is the
   [[instance]]'s transform, a matrix of four columns of three numbers; its first three columns turn a direction of the link's space into the
   world's. The links are turned and [[moved]], never stretched, so a normal turns as any direction does.
5. **Light.** A fifth of the colour everywhere, and the rest by how squarely the normal faces the light: the dot
   product of the two, never below 0.
6. **Depth.** The ray started on the near plane and its reach ends on the far plane, so t over the reach runs from 0
   to 1 between them, as a rasteriser's depth runs, though not by the same curve: this one is even along the ray. The
   colour is mixed towards the sky by 0.85 of it, and the far side of the chain fades into the dark.

@figure own

@plan
1. Two more constants: `kLight`, the direction towards the light, `0.3`, `0.9` and `0.5`, normalised where it is used;
   `kMajor`, `0.5`, the radius of the tube's middle circle.
2. Inside the hit: `t`, from `rayQueryGetIntersectionTEXT()` of the committed intersection.
3. The hit in the link's space: `rayQueryGetIntersectionObjectRayOriginEXT()` plus `t` times
   `rayQueryGetIntersectionObjectRayDirectionEXT()`, both of the committed intersection.
4. The nearest point of the circle: `kMajor` times `normalize()` of the hit's x and y with z `0.0`.
5. The normal: the `mat3` of `rayQueryGetIntersectionObjectToWorldEXT()`, times the hit less that point, normalised.
6. The lit colour: Step 9's colour times `0.2` plus `0.8` times the larger of `0.0` and the normal's `dot()` with the
   light's direction.
7. The pixel's colour: `mix()` of the lit colour and `kSky` by `0.85` times `t` over the reach, in place of Step 9's
   plain colour.

@rules
the hit in the link's own space: the committed object-space ray origin plus t times the committed object-space ray direction | the torus's circle is around the link's own z axis, so the hit must be in that space too. Measured with the world's ray in their place: the normals are those of a torus lying at the world's origin, and the links are lit wrongly: 3 of 6 (run a20).
the nearest point of the tube's circle: 0.5 times the hit's x and y made one long, z 0; the normal from it to the hit | the tube's middle is the circle of radius `kMajor` in the link's xy plane (the README's mesh).
the normal through the first three columns of the committed object-to-world matrix, then normalised | the light's direction is the world's. Measured with the normal left in the link's space: every link is lit as if it lay where its mesh was made, 2 of 6 (run a19).
lit: the colour times 0.2 plus 0.8 times the larger of 0 and the dot product of the normal and the light, (0.3, 0.9, 0.5) made one long | the README's light: the checks expect these colours within 6.
the pixel: the lit colour mixed towards the sky by 0.85 times t over the reach | the README's depth. The check on the far side expects a link about 0.7 of the way between the planes, faded most of the way to the sky; the check on the near side, one at 0.07, almost its full colour. Measured by writing t over the reach as a grey: 0.702 at the far check's pixel, 0.071 at the near one's (`renders/more.out`, a-depth).

@checks

@hint
`mat3(m)` of a `mat4x3` keeps its first three columns, the turn, and drops the fourth, the move. `normalize(vec3(hit.xy,
0.0))` is the direction from the link's axis to the hit, flat in the link's plane. `mix(a, b, 0.0)` is a, and `mix(a,
b, 1.0)` is b. The trap: `origin + t * direction` with the world's ray is the hit in the world; the torus's own
circle is around the link's z axis, not the world's.

@pseudo
kLight = (0.3, 0.9, 0.5); kMajor = 0.5

inside the hit:
    t = the committed T
    hit = the committed object ray origin
          + t * the committed object ray direction
    onRing = kMajor * normalize((hit.x, hit.y, 0.0))
    normal = normalize(mat3(the committed object-to-world)
                       * (hit - onRing))
    turn, base: as Step 9's colour
    lit = base * (0.2 + 0.8 * max(dot(normal, normalize(kLight)), 0.0))
    colour = mix(lit, kSky, 0.85 * t / reach)

@mine

@seen App A is done: all five stages, 6 of 6.
## Step 15 · App B: the app, and a sky {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Planet.hpp` and `Planet.cpp`. The class
`Apps::Planet` declares its three options, makes the same device as App A's, and each frame clears the target to the
colour of the sky at the horizon and leaves it in the layout the framework expects. Its result: a captured frame of
one colour. A GPU without what the device needs is not chosen, and `Setup` returns the error.

@idea
1. **The same start as App A.** A class in `Apps`, one line of `main`, a `DeviceFeatureSet` with compute, the three
   extensions and the three features of Step 8: this app builds acceleration structures and traces ray queries too.
   Written again, not shared: each app is whole in its own folder.
2. **Three options.** How far the planet's axis leans, how far the planet has turned about it, and where the lamp is
   on its circle around the planet: all three end up in [[instance]] transforms in Step 18. None needs a check: any
   angle is a place.
3. **A frame of sky.** The target cleared to (0.56, 0.68, 0.86), the colour Step 16's shader gives the sky at the
   horizon, and left in its `FinalLayout()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Planet.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Planet`.
2. `Planet.hpp`: the class `Planet`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`, and three `float` members: `tilt_`, `23.f` at first; `spin_`, `20.f`; `lampAngle_`, `35.f`.
3. `Planet.cpp`: the constructor passes `"Planet"` and a brief to `App`, and calls `AddOption()` three times:
   `"tilt"`, `"spin"` and `"lamp_angle"`.
4. A constant `kHorizon`, a `VkClearColorValue` of `0.56f`, `0.68f`, `0.86f` and `1.f`.
5. `Setup`: `RunSteps()` of one step, `"device"`, as App A's Step 8 has it.
6. `ExecuteIteration`: as App A's Step 8, clearing to `kHorizon`.

@rules
the class `Apps::Planet`, derived from `FRG::Framework::App`, in `Source/Planet.hpp` and `Source/Planet.cpp`; `main.cpp` only runs it | as App A's: `RunApps` builds every `.cpp` of `Source/`, and the README asks for these names.
the device as App A's: compute, the three extensions, the three features | this app makes the same calls. Step 8 measured the three features and the deferred-host-operations extension each left out (runs a08 to a11): stage 4 stops. Without `ComputeOperations()` all five stages pass on this GPU (run a35). The other two extensions were left out in no run.
the three options `--tilt`, `--spin` and `--lamp_angle`, with the defaults 23, 20 and 35 | the checks run with the defaults, and read the picture those three numbers give.
the target cleared, left in `FinalLayout()`, and one `Submit` a frame | Step 8's rules.

@checks Stage 3 first looks for `Source/Shaders/planet.comp`, which Step 16 writes: no check is read until then.

@hint
Your `Chain.cpp` after Step 8 is this file with other names, without the test of `--links`. An option whose variable is
a `float` takes a number with or without a decimal point.

@pseudo
main(argc, argv): return Run<Apps::Planet>(argc, argv)

Planet(): App("Planet", "A chequered planet, its moon and a lamp: ...")
    AddOption("tilt", "Degrees the planet's axis leans", tilt_)
    AddOption("spin", "Degrees the planet has turned ...", spin_)
    AddOption("lamp_angle", "Degrees the lamp has gone ...", lampAngle_)

Setup: return RunSteps("Setup", { "device": as App A's Step 8 })

ExecuteIteration(frame): as App A's Step 8, the clear to kHorizon

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 16 writes.

## Step 16 · The shader: a ray from the eye, and a material {think}

@job
`Shaders/planet.comp`, new, in its first form. One invocation for each pixel: it sends a ray from the eye through its
pixel's centre, and writes the sky's colour if the ray hits nothing, or the first colour of the material of the
[[instance]] it hits. The material is the [[instance]]'s custom index, and the rays from the eye carry a cull mask of
their own. Inputs: the picture and the top level, at bindings 0 and 1; a push-constant block of the lamp's position,
which this step declares and Step 20 uses. Steps 20 and 21 come back to the file: the squares and the light, then
the shadows.

@idea
1. **The contract, again.** Version 460, `GL_EXT_ray_query`, the picture at binding 0 and the top level at binding
   1, as App A's; the push-constant block here is one `vec3`, the lamp's position in the world. The README gives these
   lines.
2. **A pinhole, not a matrix.** App A went from a pixel to the world through the inverse of a rasteriser's matrix.
   This camera is built straight from what it is: an eye, a point it looks at, and how wide it sees. Three directions
   follow: `forward`, from the eye towards that point; `right`, across both `forward` and the world's up; and the
   camera's own `up`, across those two.
3. **A pixel's direction.** The pixel's centre, from -1 to 1 across the picture and down it. Its ray leaves the eye
   along `forward`, pushed sideways by x times the tangent of half the angle of [[view]], and upwards by y times it. Two
   things to get right: the picture is wider than it is tall, so x is also multiplied by the width over the height;
   and the picture's rows run down, so y is subtracted.
4. **Who may be hit.** The fourth argument of `rayQueryInitializeEXT` is the ray's cull mask: an [[instance]] can be
   hit only if its own mask shares a bit with it (Step 1). The rays from the eye carry 0x01, "what is seen". Step 18
   gives each [[instance]] its mask, and Step 21 a second kind of ray with another.
5. **Which material.** The committed intersection's custom index is the number the app stored with the
   [[instance]]: 0 the floor, 1 the planet, 2 the moon, 3 the lamp. It picks a colour from a table of four. Not the
   [[instance]] [[id]]: that is the record's position in the top level, which Step 18 makes different on purpose.
6. **The sky.** A ray that hits nothing looks at the sky: pale at the horizon, deep blue overhead, mixed by how
   steeply the ray climbs.

@figure pinhole

@plan
1. The contract, as the README gives it: version 460; `GL_EXT_ray_query`; the local size, 8 by 8; the picture, an
   `rgba8` `writeonly` `image2D` at set 0, binding 0; the top level, an `accelerationStructureEXT`, at binding 1; a
   `push_constant` block of one `vec3`, `position`.
2. The constants of the README: `kEye`, `kLookAt` and `kTanHalf`; the four first colours, `kFirst`, an array of four
   `vec3`; `kEyeRays`, `0x01u`; `kHorizon` and `kZenith`.
3. `main`: the pixel from `gl_GlobalInvocationID`; the picture's size from `imageSize()`; an invocation outside it
   returns.
4. `forward`, `normalize()` of `kLookAt` less `kEye`; `right`, `normalize()` of `cross()` of `forward` and the world's
   up; `up`, `cross()` of `right` and `forward`.
5. The pixel's centre from -1 to 1: the pixel plus `0.5`, over the size, times `2.0`, less `1.0`. The aspect: the
   width over the height, as floats.
6. The direction: `normalize()` of `forward`, plus x times the aspect times `kTanHalf` times `right`, less y times
   `kTanHalf` times `up`.
7. A query: `rayQueryInitializeEXT()` with the top level, `gl_RayFlagsOpaqueEXT`, `kEyeRays`, `kEye`, `0.001`, the
   direction and `100.0`; `rayQueryProceedEXT()` until it returns false.
8. The colour: `mix()` of `kHorizon` and `kZenith` by the direction's y times `2.5` plus `0.25`, kept between `0.0` and
   `1.0`.
9. If the committed intersection is a triangle: the material is its custom index, no larger than `3u`; the colour is
   that entry of `kFirst`.
10. `imageStore()` of the colour, alpha `1.0`.

@rules
== The contract and the camera
the file's first lines and its constants as the README gives them | Step 19's set and push constants match the declarations, and the checks read the picture these numbers give.
the pixel's centre, from -1 to 1; x multiplied by the aspect; y subtracted | the picture is 500 by 300 for the checks, so a ray's sideways push must be 5 thirds of what the same number gives it upwards; and row 0 is the picture's top. Measured without the aspect: the lamp, the planet's two squares and the moon are no longer under their checks' pixels, 4 of 8. Measured with y added: the sky is at the bottom, 0 of 8 (`renders/more.out`, b-no-aspect and b-y-added).
the ray from `kEye`, least distance 0.001, greatest 100 | everything in the scene is nearer than 100, and nothing is nearer than 0.001.
== The query
the cull mask of the eye's rays: 0x01 | an [[instance]] is hit only if its mask shares a bit with it (Step 1). Every [[instance]] of Step 18 has bit 0x01, so 0xFF would draw the same picture: measured, 8 of 8 (run b06). The mask says what these rays are for; a scene with something the eye must not see needs it. Checked only by reading it.
`rayQueryProceedEXT` until it returns false, and the committed type tested | App A's Step 9: a query not walked hits nothing, and one not tested crashed the app (runs a03, a21).
the material from `rayQueryGetIntersectionInstanceCustomIndexEXT`, never from `rayQueryGetIntersectionInstanceIdEXT` | stage 3 looks for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` and forbids `OpRayQueryGetIntersectionInstanceIdKHR`. Measured with the [[instance]] [[id]]: stage 3 stops, both checks failing (run b18).
the material no larger than 3 | there are four materials, and reading a GLSL array past its end is not defined. Every custom index here is 3 or less: measured without the limit, 8 of 8 (run b20). Checked only by reading it.
the sky: `kHorizon` mixed towards `kZenith` by the direction's y times 2.5 plus 0.25, kept from 0 to 1 | the README's sky: the check at the right edge reads it at the horizon, rgb(143, 173, 219).

@checks

@hint
`cross(a, b)` is at right angles to both; `cross(forward, vec3(0.0, 1.0, 0.0))` points to the camera's right.
`clamp(v, 0.0, 1.0)` keeps a number between the two. `rayQueryGetIntersectionInstanceCustomIndexEXT` returns an
`int`: `uint(...)` before `min` with `3u`. An array of four `vec3` is written `vec3[4](a, b, c, d)`. The trap: the
minus before y. With a plus the floor is overhead.

@pseudo
the contract of the README; the README's constants

main:
    pixel = ivec2(the global invocation id .xy)
    size = imageSize(picture)
    if pixel.x >= size.x or pixel.y >= size.y: return
    forward = normalize(kLookAt - kEye)
    right = normalize(cross(forward, (0, 1, 0)))
    up = cross(right, forward)
    screen = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0
    aspect = float(size.x) / float(size.y)
    direction = normalize(forward + screen.x * aspect * kTanHalf * right
                                  - screen.y * kTanHalf * up)
    a rayQueryEXT eyeRay
    rayQueryInitializeEXT(eyeRay, scene, gl_RayFlagsOpaqueEXT, kEyeRays,
                          kEye, 0.001, direction, 100.0)
    while rayQueryProceedEXT(eyeRay): nothing
    colour = mix(kHorizon, kZenith,
                 clamp(direction.y * 2.5 + 0.25, 0.0, 1.0))
    if the committed type is gl_RayQueryCommittedIntersectionTriangleEXT:
        material = min(uint(the committed custom index), 3u)
        colour = kFirst[material]
    imageStore(picture, pixel, (colour, 1.0))

@mine

@seen Every stage runs now. Stage 3 passes: the shader reads the custom index, and never the [[instance]] [[id]]. The app does not use the shader yet, so the picture is Step 15's one colour, and one check passes by it: the pixel at the right edge that expects the sky at the horizon.

## Step 17 · Two meshes, two bottom levels {think}

@job
`Planet.hpp` and `Planet.cpp` again: Step 11's `BuildStructure`, brought over from App A as it is; a function
`BuildBottom`, which puts one mesh where a build can read it and builds its bottom level; two more steps of `Setup`,
`"sphere"` and `"plane"`, one call of it each; and `Cleanup`. The meshes are the engine's: `Common::MakeSphere` and
`Common::MakePlane`. Result: two bottom levels, each with its mesh's two buffers, and two lines in the log. Failures
are Step 11's.

@idea
1. **Two meshes, so two bottom levels.** A bottom level holds triangles in one space of their own. A sphere and a flat
   square are different triangles: each gets its own. How many times each appears, and where and how large, is the
   top level's business, in Step 18.
2. **The engine's meshes.** `Common::MakeSphere` gives a sphere of radius 1 around the origin, here of 64 slices and
   32 stacks, 3,968 triangles; `Common::MakePlane`, a square of side 1 in the xz plane, two triangles
   (`Common/Shapes.hpp`). Each is a `Common::Mesh`: vertices and 32-bit indices.
3. **A vertex is more than a position.** A `Common::Vertex3D` is a position, a normal and a uv: 32 bytes, the position
   first. A build wants positions only, and `TriangleMeshDesc`'s stride tells it how far one vertex's position is from
   the next: 32 here, where App A's bare positions were 12 apart. The same buffer could feed a rasteriser.
4. **One function, twice.** `BuildBottom` is App A's `MakeLink` and `BuildLink` in one, for any mesh: the two
   `HostBuffer`s with Step 10's usages, their addresses, the description, `ValidateTriangles`, `DescribeTriangles`,
   `BuildStructure`. The buffers must outlive the function: they go into a small struct the app keeps for each mesh.
5. **The same build.** `BuildStructure` neither knows nor cares which app it is in: copy it from `Chain.cpp`, with
   the class's name changed. Lesson 118 [[moves]] it into the framework, for exactly this reason.

@plan
1. `Planet.hpp`: `Cleanup`; the struct `Structure`, as App A's; a struct `MeshBuffers` of two `std::optional` buffers,
   `vertices` and `indices`; the functions `BuildStructure`, as App A's, and `BuildBottom`, taking a `Common::Mesh`, a
   `MeshBuffers` and a `Structure`; the members `sphereMesh_` and `planeMesh_`, `sphere_` and `plane_`.
2. `Planet.cpp`: `BuildStructure`, as in `Chain.cpp`.
3. `BuildBottom`: `HostBuffer()` of the mesh's vertices, as a span of `Common::Vertex3D`, usage build input, read
   only, and shader device address, into the `vertices` given; the same for its indices.
4. Both buffers' `DeviceAddress()`. A `TriangleMeshDesc`: the two addresses, the number of vertices, the stride the
   size of a `Common::Vertex3D`, the number of indices.
5. `ValidateTriangles()`, a first sentence returned as `InvalidArgument`; `DescribeTriangles()`; `BuildStructure()`
   of a bottom level into the `Structure` given; log the triangles and the bytes.
6. `Setup`: `"sphere"` returns `BuildBottom()` of `Common::MakeSphere()` with radius `1.f`, `64u` slices and `32u`
   stacks, `sphereMesh_` and `sphere_`; `"plane"`, of `Common::MakePlane()` with size `1.f` and `1u` division,
   `planeMesh_` and `plane_`.
7. `Cleanup`: destroy each of the two structures that exists, as App A's does.

@rules
`BuildStructure` as App A's | Step 11's rules, every one. Runs a05 to a07 and a14 to a16 measured them there.
the sphere `Common::MakeSphere(1, 64, 32)`, the square `Common::MakePlane(1, 1)` | the README's meshes. Step 20's shader counts on a sphere of radius 1 around the origin and a square in the xz plane.
each mesh's vertices and indices in `HostBuffer`s with both usages, kept in the app's `MeshBuffers` | Step 10's rule, and its reason.
the stride 32, the size of a `Common::Vertex3D` | the position is the first 12 bytes of every 32. Measured with a stride of 12: the build takes normals and uvs for positions: the spheres are splinters and the floor is gone, 3 of 8 (run b12).
`ValidateTriangles` before `DescribeTriangles`; one bottom level for each mesh | Step 11's reason. Measured with every record naming the sphere's bottom level, the floor's too: the floor's record becomes the sphere, 32 across at its scale of 16, with the eye inside it. Its chequered inside fills the picture where the flat floor and the sky were: 4 of 8 (run b11; its picture is in Step 6).
the log line, for each: "a mesh of N triangles: a bottom level of M bytes" | the README's. Checked only by reading it.
`Cleanup` destroys the structures that exist | Step 11's rule (run a16).

@checks No check of the picture reads this step yet. Stage 4 runs both builds under the validation layer.

@hint
`Common::MakeSphere(1.f, 64u, 32u)` returns a temporary `Mesh`; a function that takes it by `const` reference keeps it
alive for the call, which is long enough: `HostBuffer` copies the data. `sizeof(Common::Vertex3D)` is 32, and
`Common/Vertices.hpp` asserts it. The trap: the stride. With 12, the build reads the normals and uvs as if they were
positions, and the planet is a heap of splinters.

@pseudo
BuildStructure: as Chain.cpp's, Step 11

BuildBottom(mesh, buffers, out):
    usage = ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY
            | SHADER_DEVICE_ADDRESS
    buffers.vertices = HostBuffer(span(mesh.vertices), usage)
    buffers.indices  = HostBuffer(span(mesh.indices), usage)
    desc: vertices' address, mesh.vertices.size(),
          stride sizeof(Vertex3D), indices' address,
          mesh.indices.size()
    problems = ValidateTriangles(desc)
    if any: return Failed(InvalidArgument, "a mesh: " first)
    triangles = DescribeTriangles(desc)
    BuildStructure(BOTTOM_LEVEL, triangles.geometry,
                   triangles.range.primitiveCount, out)
    log "a mesh of " count " triangles: a bottom level of "
        out.bytes " bytes"

Setup: ...
    "sphere": BuildBottom(MakeSphere(1, 64, 32), sphereMesh_, sphere_)
    "plane":  BuildBottom(MakePlane(1, 1), planeMesh_, plane_)

Cleanup: for sphere_ and plane_: destroy it if it exists

@mine

@seen The same picture. The app's log has two lines, which on the course's GPU read:

@terminal renders/appvariants.out 19-20

## Step 18 · Four instances: a material and a mask each {think}

@job
`Planet.hpp` and `Planet.cpp` again: one more step of `Setup`, `"top level"`, done by `BuildScene`, and a small
function `LampPosition`. `BuildScene` writes four [[instance]] records, in the README's order: the planet, the lamp,
the floor, the moon. Each names its bottom level, the sphere's or the plane's, and carries its place, its material as
the custom index, and a mask that says which rays may hit it. Then the records' buffer, the check of its address and
the top level, as App A's Step 12. Result: the top level, and a line in the log. Failures are Step 12's.

@idea
1. **Four records, two meshes.** The planet, the lamp and the moon are the sphere's bottom level three times, each
   with a transform of its own: full size, 0.15 of it, 0.36 of it. The floor is the plane's, 16 times its size. A
   scale is part of a transform like a turn or a move: the bottom level never changes.
2. **The order is not the material.** The records are stored as the scene was thought of: planet, lamp, floor, moon.
   Their materials are 1, 3, 0 and 2. The custom index carries the material, so the order can be anything: Step 2
   measured what a shader that reads the position sees.
3. **A material is 24 bits.** `AsInstanceDesc`'s `customIndex` goes into a 24-bit field of the record, and
   `MakeInstance` refuses a number that does not fit ([Lesson 114](lesson:114#step-9), Step 9): a material with bit
   24 set would otherwise become another material without a word (Lesson 114, Step 5).
4. **Two kinds of ray, two bits.** Bit 0x01 means "the eye's rays may hit this"; bit 0x02, "the rays towards the lamp
   may hit this", which is to say "this casts a shadow". The planet, the moon and the floor have both: 0x03. The lamp
   has 0x01 alone. It is a small sphere around the light itself: seen, it must be; but a ray from any point towards
   the light ends inside it, and if such rays could hit it, the lamp would shadow the whole world.
5. **Each place, read from the right.** The planet: turned about its own y axis by `--spin`, its axis leant over about
   z by `--tilt`, lifted 0.3. The lamp: made small first, then [[moved]] to `LampPosition()`, a point on a circle of
   radius 2.6, 1.9 up, at `--lamp_angle`. The floor: made large, then lowered by 1. The moon: made small, its axis leant 35
   degrees away from the eye, about x, then [[moved]] to its place.
6. **The rest is Step 12.** The records through `MakeInstance`, into a buffer 15 bytes larger than they are, at its
   first address that is a multiple of 16, and `BuildStructure` of a top level with a count of four.

@figure rows

@plan
1. `Planet.hpp`: the functions `BuildScene` and `LampPosition`, the second `const`, returning a `glm::vec3`; the
   members `instances_` and `scene_`.
2. `Planet.cpp`: four constants for the materials, `kFloorMaterial` `0u`, `kPlanetMaterial` `1u`, `kMoonMaterial` `2u`
   and `kLampMaterial` `3u`; two for the masks, `kSeenAndShadows`, `0x03u`, and `kSeenOnly`, `0x01u`, each a `uint8_t`.
3. `LampPosition`: `2.6f` times the cosine of `lampAngle_` in radians on x, `1.9f` on y, `2.6f` times the sine on z.
4. `BuildScene`: a small struct `Row` of a pointer to a `Structure`, a `glm::mat4`, a material and a mask; an array of
   four rows, in the README's order, each place a product of `glm::translate()`, `glm::rotate()` and `glm::scale()`
   as the README gives it.
5. For each row: an `AsInstanceDesc` of the place's 16 floats, the material as `customIndex`, the mask, and the row's
   structure's `address` as `blas`; `MakeInstance()`; an empty result returns `Failed()`.
6. The records into `instances_` as in Step 12: `BufferBuilder()` of their size plus `15u`, `Write()` at the address
   rounded up to `16u`; the geometry of type `VK_GEOMETRY_TYPE_INSTANCES_KHR` at that address; `BuildStructure()` of a top level with the number of records, into `scene_`;
   log the records and the bytes.
7. `Cleanup`: the top level too, first. `Setup`: the step `"top level"`.

@rules
== The records
the four records in the README's order: planet, lamp, floor, moon | the order is the [[instance]] [[id]], which nothing in this app may depend on: the stage-3 check forbids reading it.
each record's `customIndex` its material: 1, 3, 0, 2 | the shader's tables are in material order. Measured with each custom index its record's position, 0 to 3: the planet is drawn with the floor's material and the lamp is not the lamp: 1 of 8 (run b17).
a custom index must fit 24 bits; a record `MakeInstance` refuses ends `Setup` | Lesson 114, Step 9. Measured with bit 24 set in the material: "InvalidArgument: MakeInstance refused [[instance]] 0", and `Setup` fails with exit code 1 (run b19).
each record's `blas` the address of its mesh's bottom level | three records name the sphere's, one the plane's (run b11, above).
== The masks
the planet, the floor and the moon: mask 0x03; the lamp: 0x01 | bit 0x01 is for the eye's rays, bit 0x02 for the rays towards the lamp (Steps 16 and 21). Measured with the lamp's mask 0x03, or with no mask set, which leaves every record the description's 0xFF: every ray towards the lamp stops at the lamp's own sphere, and all the picture is in shadow, 3 of 8 (runs b01, b04). With the lamp's mask 0x02: in shadow as well, and the eye's rays skip the lamp, which is not seen: 2 of 8 (run b02). With every mask 0x01: nothing casts a shadow, 7 of 8 (run b03).
== The places
each place the README's product, read from the right | the checks read the planet, the moon, the lamp and the shadows where these put them. Measured with the lamp [[moved]], then scaled: the scale shrinks the move as well, the lamp's sphere is not around the light, and the check on the lamp reads sky: 7 of 8 (run b15).
`LampPosition()` for the lamp's place here, and for the light in Step 19 | one function, so the sphere and the light it stands for are the same point.
== The top level
the records' buffer, 15 bytes larger, the records at its first address that is a multiple of 16, the geometry, as App A's Step 12; the count 4 | Step 12's rules (runs a17, a18); on your AMD RX 9070 XT this app's buffer was the one whose address was not a multiple of 16. Measured with a count of 3: the fourth record, the moon, is not in the top level, 7 of 8 (run b10).

@checks No check of the picture reads this step yet: nothing traces the top level until Step 19. Stage 4 runs the build.

@hint
`glm::scale(glm::mat4(1.f), glm::vec3{0.15f})` scales by 0.15 on every axis. A product reads from the right:
`translate * scale` makes the sphere small where it lies, at the origin, then [[moves]] it; `scale * translate` [[moves]]
it, then shrinks everything, the move included. `desc.mask` is a `uint8_t`. `row.mesh->address` is the bottom level's
address: Step 17 filled it. The trap: the lamp's mask. Leave it at the description's 0xFF and the picture is all
shadow.

@pseudo
LampPosition: a = radians(lampAngle_)
    return (2.6 * cos(a), 1.9, 2.6 * sin(a))

BuildScene:
    rows, in this order:
      sphere_, translate(0, 0.3, 0) * rotate(tilt_, about z)
               * rotate(spin_, about y),          kPlanetMaterial, 0x03
      sphere_, translate(LampPosition()) * scale(0.15),
                                                  kLampMaterial,   0x01
      plane_,  translate(0, -1, 0) * scale(16),   kFloorMaterial,  0x03
      sphere_, translate(-1.75, 0.55, 1.1) * rotate(-35 degrees, about x)
               * scale(0.36),                     kMoonMaterial,   0x03
    for each row:
        desc.transform = the 16 floats of row.place
        desc.customIndex = row.material; desc.mask = row.mask
        desc.blas = row.mesh->address
        record = MakeInstance(desc)
        if empty: return Failed(InvalidArgument,
                                "MakeInstance refused instance " n)
    instances_, the records at AlignUp(start, 16), the geometry:
        as App A's Step 12
    BuildStructure(TOP_LEVEL, geometry, 4, scene_)
    log "4 instances of 2 bottom levels: a top level of "
        scene_.bytes " bytes"

@mine

@seen The same picture. The log's third line of the app's:

@terminal renders/appvariants.out 21-21
## Step 19 · The picture: a dispatch that reaches every pixel {think}

@job
`Planet.hpp` and `Planet.cpp` again: three more steps of `Setup`, `"picture"`, `"set"` and `"pipeline"`, and a frame
that traces: App A's Step 13 without a camera, since this shader has its own, and with the lamp's position pushed in
its place. What is new is the picture's size. `RunApps` runs this app at 500 by 300, and neither number is a multiple
of the shader's group of 8: the groups must cover the picture's last columns and rows too, and the shader's
invocations beyond its edge must do nothing. Result: the scene in the picture, every [[instance]] in its material's
first colour. Failures are Step 13's.

@idea
1. **A picture of the app's own, a set of two, a blit.** As App A's Step 13, and for its reasons: an `R8G8B8A8_UNORM`
   storage image of the target's size; a set of the picture and the top level; a compute pipeline with a
   push-constant range, 16 bytes here; the picture blitted onto the target.
2. **Groups are whole.** A dispatch runs whole groups of 8 by 8 invocations ([Lesson 56](lesson:56#step-4), Step 4).
   500 pixels across are 62 groups and 4 pixels more: 62 groups stop at column 495. 300 down are 37 groups and 4 more:
   37 stop at row 295. So the counts round up, 63 by 38, which is what `DispatchFor`
   ([Lesson 55](lesson:55#step-9), Step 9) works out. Rounded down, the last four columns and the last four rows are
   never written.
3. **And then some invocations have no pixel.** 63 groups reach column 503, and 38 reach row 303: 504 by 304
   invocations for 500 by 300 pixels. Step 16's shader returns at once when its pixel is outside the picture's size.
   Here that saves each of them its rays and changes no pixel, since a write outside an image has no effect
   (Lesson 56, Step 4); it is still what a shader should say.
4. **The lamp's position, pushed.** The shader's block is one `vec3`. In C++ the range is a struct of a `glm::vec3`
   and one more `float`, 16 bytes: the same 12 bytes first. The 16 is the README's: a `vec3` padded to the size of a
   `vec4`, since GLSL lines a `vec3` up in a block as it does a `vec4`. The shader reads only the 12: a range of 12
   bytes was measured too, 8 of 8, with nothing from the layer (`renders/more.out`, b-range-12). The app pushes `LampPosition()`, the very point Step 18
   put the lamp's sphere around, so the light and its lamp cannot drift apart. Step 20's shader reads it.

@figure edge

@plan
1. `Planet.hpp`: a public struct `Light` of `position`, a `glm::vec3`, and one unused `float`; the functions
   `MakePicture`, `MakeSet` and `MakePipeline`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `pipeline_` and
   `groups_`.
2. `Planet.cpp`: the constant `kGroup`, `8u`; Step 15's `kHorizon` goes.
3. `MakePicture` and `MakeSet`: as App A's Step 13, the set's second binding written with `scene_.handle`.
4. `MakePipeline`: `DispatchFor()` of the target's width and height for groups of `kGroup` by `kGroup`, into
   `groups_`; `ValidateDispatch()` with `QueryComputeLimits()`, a first sentence returned as `NotSupported`; log the
   picture's size and the groups; `ComputePipelineBuilder` with `ShaderPath()` of `"Shaders/planet.comp"`, the set's
   [[layout]] and a push-constant range for the compute stage, offset `0u`, the size of `Light`.
5. `ExecuteIteration`, after the begin: a `Light` of `LampPosition()`; the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the set; `vkCmdPushConstants()` of the `Light`; `vkCmdDispatch()`
   of `groups_`; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
6. In place of the clear: `vkCmdBlitImage()` of the whole picture onto the whole target, `VK_FILTER_NEAREST`.
7. `Setup`: the steps `"picture"`, `"set"` and `"pipeline"`.

@rules
the picture, the set and the blit as App A's Step 13 | its rules: the set's two bindings, both written (run a13); the layouts.
the groups from `DispatchFor` of the target's size: for 500 by 300, 63 by 38 | Lesson 55, Step 9: a count rounds up. Measured rounded down, 62 by 37: columns 496 to 499 and rows 296 to 299 are never written, and both checks at the edges fail, 6 of 8 (run b21). What those pixels hold then is not defined: the picture's memory was never cleared.
the groups for the shader's own group size, 8 by 8 | measured for 16 by 16: half as many groups each way, so only the top left quarter of the picture is written: 1 of 8, the moon's check, which is inside it (run b24).
the pixel from `gl_GlobalInvocationID`, and an invocation outside the picture's size returns | Lesson 56, Step 1. Measured from `gl_LocalInvocationID`: every group draws into the same 8 by 8 pixels, 0 of 8 (run b22). Without the test of the size: 8 of 8 (run b23), because a write outside an image has no effect (Lesson 56, Step 4); the test saves the rays. Checked only by reading it.
the push-constant range: the compute stage, 16 bytes; the lamp's position pushed every frame | the shader's block is a `vec3` at byte 0; the README's 16 bytes are that `vec3` padded to a `vec4`'s size. A range of 12 passes as well, 8 of 8 (`renders/more.out`, b-range-12): the size is checked only by reading it. Measured with nothing pushed: the layer reports the dispatch, "uses push-constant statically but vkCmdPushConstants was not called yet" (`VUID-vkCmdDispatch-None-08601`), and stage 4 stops (run b16).

@checks

@hint
`DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u})` returns the three counts. The picture is made
at the target's size, so `--width 500 --height 300` makes both 500 by 300: nothing in the app says 500. Run the app
yourself with those two options, and look at `Apps/115b/Output`. The trap: dividing the width by 8 yourself. An
integer division rounds down.

@pseudo
MakePicture, MakeSet: as App A's Step 13, with scene_.handle

MakePipeline:
    groups_ = DispatchFor({width, height, 1}, {8, 8, 1})
    problems = ValidateDispatch(groups_, {8, 8, 1}, the device's limits)
    if any: return Failed(NotSupported, the first)
    log "the picture: " width " x " height ", " groups_.x " x "
        groups_.y " groups of 8 x 8"
    pipeline_ = ComputePipelineBuilder: ShaderPath("Shaders/planet.comp"),
        *setLayout_, push range COMPUTE, 0, sizeof(Light)

ExecuteIteration(frame): begin
    light = { LampPosition(), 0 }
    TransitionImage(picture: UNDEFINED -> GENERAL)
    pipeline_->Bind(cb); vkCmdBindDescriptorSets(compute, set_)
    vkCmdPushConstants(cb, layout, COMPUTE, 0, sizeof(Light), &light)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    TransitionImage(picture: GENERAL -> TRANSFER_SRC)
    TransitionImage(target: UNDEFINED -> TRANSFER_DST)
    vkCmdBlitImage(picture -> target, the whole of each, NEAREST)
    TransitionImage(target: TRANSFER_DST -> FinalLayout())
    end; return frame.Submit(cb)

@mine

@seen The scene is there, flat: a pale grey floor, its far edge against the sky, an orange disc, a blue one, and the lamp. Two checks pass: the last columns, which are sky, and the lamp, which is already its own colour. The check on the last rows still fails: its pixel is a dark square of the floor, and the floor has no squares until Step 20. The log's fourth line of the app's:

@terminal renders/appvariants.out 22-22

## Step 20 · Squares in the instance's own space, and the lamp's light {think}

@job
`Shaders/planet.comp` again, inside the test for a hit. Each material gets its second colour, and a pattern of
squares chooses between the two: on the floor, a square for each metre of the world; on the planet and the moon,
squares of the sphere's own longitude and latitude, counted in the [[instance]]'s own space, so that they lean and
turn with it. Then the lamp lights every [[surface]] but its own: a point is as bright as it squarely faces the lamp,
on top of a little light that is everywhere. Inputs: the hit, and the lamp's position from the push constants.
Result: the picture without its shadows.

@idea
1. **Two places for one hit.** In the world, the hit is the eye plus t times the ray's direction. In the
   [[instance]]'s own space it is the object-space origin plus t times the object-space direction, as App A's Step 14
   found it. The floor's squares use the first; the spheres' squares, the second.
2. **The floor: a square a metre.** The whole number below the hit's x, and below its z: two integers that name a
   square of the world. Their sum is even on every other square, like a chessboard's.
3. **A sphere: twelve around, six down.** In its own space the planet is a sphere of radius 1 around the origin, and
   so is the moon: the same bottom level. The hit, made one long, is a direction. Its angle around the sphere's own
   y axis, `atan` of x and z, is a longitude, cut into 12; its angle down from the pole, `acos` of y, a latitude, cut
   into 6. Because this is counted in the [[instance]]'s space, the planet's squares lean with `--tilt` and turn with
   `--spin` without the shader knowing either number: the top level's transform carries them.
4. **The normal.** The floor's is the world's up. A sphere's, in its own space, is the hit itself; taken to the world
   by the first three columns of the object-to-world matrix and made one long again, since the moon's and the lamp's
   matrices also scale. That is right because each scale here is the same along all three axes: a stretch would need
   the inverse of the matrix, transposed.
5. **Light from a point.** From the hit to the lamp's position is a direction and a distance. How squarely the
   [[surface]] faces the lamp is the dot product of the normal and that direction, never below 0. The colour is the
   square's colour times 0.18, the light that is everywhere, plus 0.82 times that facing.
6. **The lamp is not lit.** Material 3 is drawn as it is: nothing lights a lamp from inside.

@figure squares

@plan
1. More constants: `kSecond`, the four second colours; `kFloor`, `0u`, and `kLamp`, `3u`; `kAmbient`, `0.18`.
2. Inside the hit, after the material: `t`, from `rayQueryGetIntersectionTEXT()`; the hit in the world, `kEye` plus
   `t` times the direction; the hit in the [[instance]]'s own space, from
   `rayQueryGetIntersectionObjectRayOriginEXT()` and `rayQueryGetIntersectionObjectRayDirectionEXT()`.
3. A normal and a square, an `ivec2`. For the floor: the normal is straight up, and the square is `floor()` of the
   world hit's x and z.
4. For the others: the normal is `normalize()` of the `mat3` of `rayQueryGetIntersectionObjectToWorldEXT()` times the
   own-space hit. With `p` the own-space hit made one long, the square is `floor()` of two numbers: `atan()` of `p.x`
   and `p.z`, over a whole turn, times `12.0`, plus `6.0`; and `acos()` of `p.y`, over half a turn, times `6.0`.
5. The base colour: `kFirst` of the material where the square's two numbers add up to an even number, `kSecond`
   otherwise.
6. The lamp's material: the colour is the base colour. Any other: the step from the world hit to `light.position`,
   its length, the facing as above; the colour is the base times `kAmbient` plus one less `kAmbient` times the
   facing. This replaces Step 16's plain colour.

@rules
the floor's square from the hit in the world; a sphere's from the hit in its own space | the planet's squares must lean and turn with its record. Measured with the planet's squares counted from the hit's place in the world: the planet's and the moon's squares no longer lean and turn with their spheres, 5 of 8 (run b13).
12 squares around the sphere's own y axis and 6 from pole to pole; the first colour where the two numbers add up to an even number | the README's pattern: the two checks on the planet read two neighbouring squares, cream and orange.
a sphere's normal: the own-space hit through the first three columns of the object-to-world matrix, normalised | the lamp's direction is the world's. Measured with the normal left in the sphere's space: the planet is lit as if it stood straight, 5 of 8 (run b14).
the lamp's material drawn as it is; the others: the base colour times 0.18 plus 0.82 times the facing | the README's light. The check on the lamp expects rgb(255, 242, 178), material 3 unlit.
the facing from `light.position`, the push constant | the app's `LampPosition()`: the light is where the lamp's sphere is, at any `--lamp_angle`.

@checks

@hint
`atan(x, z)` with two arguments is the angle measured from the z axis towards the x axis, from minus half a turn to plus half a turn; adding
`6.0` after the division makes every square's number positive. `(a + b) & 1` is 0 for an even sum, and works for
negative numbers too, which the floor's squares have. `floor` of a `vec2` is a `vec2`: `ivec2(...)` around it. The
trap: `normalize(own)` for the square, but the matrix times `own`, then `normalize`, for the normal.

@pseudo
kSecond = the four second colours; kFloor = 0; kLamp = 3
kAmbient = 0.18

inside the hit, after material:
    t = the committed T
    world = kEye + t * direction
    own = the committed object ray origin
          + t * the committed object ray direction
    if material == kFloor:
        normal = (0, 1, 0)
        square = ivec2(floor(world.xz))
    else:
        normal = normalize(mat3(the committed object-to-world) * own)
        p = normalize(own)
        square = ivec2(floor((atan(p.x, p.z) / 6.2831853 * 12.0 + 6.0,
                              acos(p.y) / 3.1415927 * 6.0)))
    base = ((square.x + square.y) & 1) == 0 ? kFirst[material]
                                            : kSecond[material]
    if material == kLamp: colour = base
    else:
        toLamp = light.position - world
        away = length(toLamp)
        facing = max(dot(normal, toLamp / away), 0.0)
        colour = base * (kAmbient + (1.0 - kAmbient) * facing)

@mine

@seen Seven of the eight checks pass. The one left is the planet's shadow: that square of the floor is lit as if the planet were not there.

## Step 21 · Shadows: a second ray, and a lamp it passes through {think}

@job
`Shaders/planet.comp`, a last time, where the lamp's light is added. Before a point is lit, the shader asks whether
anything stands between it and the lamp: a second ray query, from the point towards the lamp, no farther than the
lamp. If it hits anything, the point gets only the light that is everywhere. These rays carry their own cull mask,
0x02, and the lamp's own sphere, whose mask is 0x01, is not for them. Result: the finished picture.

@idea
1. **The same top level, another question.** The first ray asked "what does the eye see through this pixel?". The
   second asks "can this point see the lamp?". It needs no nearest hit, no custom index, no place: only whether there
   is a hit at all.
2. **Start a little off the [[surface]].** A ray that starts exactly on a triangle may hit that triangle: where it
   starts is a rounded number, a hair to one side or the other. So the ray starts 0.002 along the normal, just above
   the [[surface]].
3. **Stop at the lamp.** The ray's greatest distance is the distance to the lamp: what lies beyond the lamp cannot
   shadow anything.
4. **The first hit is enough.** The flag `gl_RayFlagsTerminateOnFirstHitEXT` ends the walk at the first triangle the
   ray is found to hit, wherever it is along the ray: for a yes or no, there is no reason to look for the nearest.
5. **The lamp must not shadow its own light.** The light is the centre of the lamp's sphere, so every one of these
   rays ends inside that sphere, having crossed its [[surface]]. Their cull mask is 0x02; the lamp's mask, 0x01,
   shares no bit with it, so the walk skips the lamp as if it were not there (Step 3). The planet, the moon and the
   floor, 0x03, share bit 0x02: they cast shadows. Nothing of this is in the bottom levels: the planet and the lamp
   are the same sphere. It is the top level's records that tell them apart.
6. **No hit means light.** The committed intersection's type is `gl_RayQueryCommittedIntersectionNoneEXT` when the
   walk found nothing: then the point is lit as in Step 20.

@figure shadow

@plan
1. One more constant: `kShadowRays`, `0x02u`.
2. Where the facing has been worked out: a second `rayQueryEXT` variable.
3. `rayQueryInitializeEXT()` with the top level; the flags `gl_RayFlagsOpaqueEXT` and
   `gl_RayFlagsTerminateOnFirstHitEXT` together; `kShadowRays`; the origin, the world hit plus `0.002` times the normal;
   `0.0`; the direction towards the lamp; the distance to the lamp.
4. `rayQueryProceedEXT()` until it returns false.
5. The point is in shadow if `rayQueryGetIntersectionTypeEXT()` of the committed intersection is not
   `gl_RayQueryCommittedIntersectionNoneEXT`.
6. The colour: the base times `kAmbient`, plus, only when the point is not in shadow, one less `kAmbient` times the
   facing.

@rules
a second ray query for each point that is not the lamp's: from the hit towards the lamp, greatest distance the distance to the lamp | the question is whether anything is between the two. Measured without it, and with it started but never walked: nothing is in shadow, 7 of 8 (runs b07, b08).
its origin 0.002 along the normal from the hit | measured from the hit itself: the planet's lit side is speckled with its own shadow, and both checks on it read shadow: 6 of 8 (run b09).
its cull mask 0x02 | the lamp's sphere, mask 0x01, must be skipped. Measured with 0xFF: every ray stops at the lamp's sphere, all in shadow, 3 of 8 (run b05).
the flags `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT` | any hit answers the question. Measured without the second flag: the picture is the same, 8 of 8 (run b25). The flag lets the walk end at the first hit it finds; how much shorter that makes the walk was not measured here. Checked only by reading it.
in shadow when the committed type is not `gl_RayQueryCommittedIntersectionNoneEXT`: then the colour is the base times 0.18 | the check in the planet's shadow expects rgb(38, 38, 36): a light square of the floor, 0.82, 0.82, 0.78, times 0.18.

@checks

@hint
Two ray flags are joined with `|`. The second query is a second variable: the first one's answers are still needed
after it. `toLamp / away` is the direction, already one long. The trap: the cull mask is the fourth argument, and the
second query's is not the first's.

@pseudo
kShadowRays = 0x02

where facing is known:
    a rayQueryEXT shadowRay
    rayQueryInitializeEXT(shadowRay, scene,
        gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT,
        kShadowRays, world + 0.002 * normal, 0.0, toLamp / away, away)
    while rayQueryProceedEXT(shadowRay): nothing
    shadowed = the committed type is not
               gl_RayQueryCommittedIntersectionNoneEXT
    colour = base * (kAmbient
                     + (shadowed ? 0.0 : (1.0 - kAmbient) * facing))

@mine

@seen App B is done: all five stages, 8 of 8.
# Run it

## Step 22 · Run it {quick}

```
REM Linux: ./RunApps.sh 115
RunApps.bat 115
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). This machine has not run it on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface and a swapchain whose images are the targets (the log's
line says what was made: `VK_FORMAT_B8G8R8A8_UNORM`, four images; the file does not show the presents), and passed every check of their [[specs]], with nothing from the validation layer:

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT, and passed
(reported by the learner, 10 November: no output of that run is kept here). These two apps were run there too, on 23
November, in an earlier version of the course's reference apps: App A passed all five stages, and App B stopped in `Setup` at "top level" with
"NotSupported: the [[instances]]' address is not a multiple of 16", because its records' buffer was not at a multiple of
16 (Step 12). The version here, with the records at the buffer's first multiple of 16, has not run there.
Here the records always land at offset 0 in their buffer. A run here forced them 16 bytes in, in all six apps of
Lessons 115 to 117, and every app built, ran and passed every check of its spec (`renders/offset16.out`). In the same run, two apps that then wrote their
records each frame at offset 0 crashed, exit code 139: a wrong offset does show. No GPU has yet given this version a
non-zero offset of its own. So run both there again. Run the course's reference apps as before, with
`VerifyWindows.bat --references` and the folder of the maintainer references: its test 22 is the run that failed. Run
your own apps with `RunApps.bat 115`.

Then play. App A: `--eye_angle 40` walks the eye round the chain, and `--links 16` makes a chain too large for the
camera's view volume: the near plane cuts the nearest links open, and you look inside them, exactly as a rasteriser's
clipping would leave them (Lesson 24, Step 3). App B: `--lamp_angle 120 --width 500 --height 300` swings the shadows
round, and `--tilt 0 --spin 0` stands the planet's squares straight. In both, no option touches
a bottom level: each changes only the top level's records, or the rays.

@image 115-links16.png App A with `--links 16` (`renders/options.out`): the chain is larger than the view volume, and the near plane cuts its nearest links open.

@box At work
A renderer's top level has an [[instance]] for each object that can be hit, its custom index naming the object, so a
hit leads back to its material and its transform; the masks separate what different rays see, such as shadow rays that
skip glass or a light's own fitting, or a first-person [[view]] that skips the player's own body. Meshes that never move
are often merged into one bottom level, where the memory allows, since a ray then has fewer [[instances]] to sort
through. That is common practice, not measured here: this lesson measured memory (Step 4), not tracing time.
@end

# Where this shows up next

- [Lesson 116](lesson:116) is build, update and compaction.
