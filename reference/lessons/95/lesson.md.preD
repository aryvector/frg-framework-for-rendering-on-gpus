lesson: 95
title: The visibility buffer
emoji: 🔢
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 94, about ten minutes. A colleague's memory packer saves more memory than the engine's plan, and
the engine's check finds two pairs of targets in one memory at once. Before you open a hint, say what a target does in
its last pass, and what the next target in its memory does in that same pass.

@fixit 94a

# Before you start

@outcome
Two apps that draw through a visibility buffer, on your framework, and `RunApps` checks both. App A is a table of
marbles: a mesh shader draws every triangle of the scene into a target of [[ids]], one number a pixel, and a second
pass rebuilds each pixel from its number: the triangle's corners, the pixel's place among them, the object's texture
from a table of every texture, the light, and an outline that only the numbers can place. App B is a wall of toys
drawn by one indirect call: it reads the [[ids]] back after each frame, looks up the one under a picked pixel, and
shows what was picked, the triangle, its toy, and the number itself in a row of tiles. Measured first, on the course's
GPU: a floor drawn that way against the floor drawn in one pass; the rebuild without its perspective correction; the
number written without its 1, and read without taking it off; and the device without the feature the first pass's
shader needs.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One number a pixel {background}

A frame drawn forward shades every fragment that passes the depth test when it is drawn, including those a nearer
triangle drawn later covers. A visibility buffer splits the frame. The first pass draws the scene into an integer target, `r32ui`, and writes nothing
but which triangle covers the pixel: `gl_PrimitiveID`, plus 1 so that the cleared 0 means nothing is there. The second
pass covers the screen once and, for each pixel, rebuilds what the rasterizer would have handed a fragment shader:
reads the [[id]], fetches the triangle's three vertices from the scene's own buffers, projects them as the first pass did,
finds where the pixel lies between them, and shades. Each pixel is shaded once, and the first pass writes 4 bytes a
pixel.

@figure rebuild

The first pass reads `gl_PrimitiveID` in a fragment shader, which the compiler turns into SPIR-V's `Geometry`
capability: the device must have the `geometryShader` feature, though no geometry shader runs anywhere.

## Step 2 · Measured: rebuilt against drawn {background}

A checkered floor in perspective, 16 vertices and 18 triangles, 160 by 120: drawn forward, in one pass with the floor's
coordinates interpolated by the rasterizer, and as a visibility buffer, rebuilt with the perspective correction and
without it (`renders/measure95.cpp`, run by `renders/make.sh`; what it printed is in `renders/make.out`, and the
specification's words for the rule the layer reported in `renders/words.out`):

@terminal renders/make.out 1-8

The rebuild matched the forward frame in all but 8 of its 2772 floor pixels, and every one of the 8 is on a checker
edge, a pixel with a neighbour of the other colour in the forward frame: there the floor coordinate is next to a
square's border, and two computations of it, one by the rasterizer and one by hand, can fall on either side. A few on edges is right; many anywhere is a mistake.

Without the correction, 955 pixels were the wrong colour. The weights found on the screen are a pixel's place between the
vertices as the screen shows them; the floor between them is foreshortened, its far part squeezed. Each weight divided by
its vertex's `w`, and the three made to add up to 1 again, gives the place on the floor: what the rasterizer does for
every value it interpolates.

@figure perspective

## Step 3 · Measured: the 1 left out {background}

The first pass writing `gl_PrimitiveID` itself, and the rebuild taking 1 off as before; then taking nothing off; then the
two pictures against each other:

@terminal renders/make.out 9-16

Triangle 0 wrote 0, which the rebuild takes for nothing: a black hole of 548 pixels at the front left. Every other
pixel rebuilt the triangle before its own. Against case 4's frame, where every other pixel rebuilt its own triangle,
it differed in only 2 pixels: the floor is one flat plane, and the weights against the wrong triangle of that plane
still name the right point of it. A mistake
that a flat test hides would show everywhere on a curved mesh.

## Step 4 · Measured: the feature, the last triangle, and a culled screen {background}

The device made without `geometryShader`, then the first pass's shader module and its pipeline made. Every case of
Steps 2 to 4 was measured with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318);
the run's last line, line 27 of `renders/make.out`, names the layer it found. The program's messenger returns
`VK_FALSE`: the layer reports a call, and the call goes on.

@terminal renders/make.out 17-23

The layer reported it twice, both times at `vkCreateShaderModule`: once for the module made alone, and once for the
fragment module the program makes again for its pipeline. `vkCreateGraphicsPipelines` itself was not reported. Both
reports are under the shader module's rule, `pCode-08740`: the SPIR-V declares the `Geometry` capability, which needs
the `geometryShader` feature, and the device was made without it.

The rebuild without its - 1 rebuilds, at every pixel, the triangle after its own. Against the forward frame, as in
Step 2:

@terminal renders/make.out 24-26

16 holes: the last triangle, 17, whose next would be 18, past the end of the index buffer. A read past the end of a
buffer is undefined; on this GPU those pixels came out black. The other 7 pixels unlike are on checker edges, as in
Step 2: everywhere else the next triangle, on the same flat floor, still names the right point.

And a trap of the second pass. Its one triangle, with corners at (-1, -1), (3, -1) and (-1, 3), goes round the other
way from the way the pipeline builder takes for a front, and the builder's default is to cull back faces
([Lesson 21](lesson:21#step-12), Step 12). Measured in this lesson's first app, its second pipeline left at that
default: nothing of the second pass was drawn, and every pixel the checks read was black, rgb(0, 0, 0) (run a05,
Step 6).

## Step 5 · Two apps: marbles shaded from their ids, toys picked by theirs {background}

Step 2's floor had 18 triangles of one object, and its rebuild fetched three positions. A scene has many objects, and
what a pixel needs is more than a position. The two apps take the two things a visibility buffer is good at.

**App A, a table of marbles, shaded from the [[ids]].** Thirteen marbles on a wooden table: 14 objects, drawn from
two meshes, a square and one sphere, 212 triangles in the scene's buffers. The first pass is a mesh shader
(Lesson 90): one workgroup for each of 92 meshlets, each a run of up to 32 triangles of one object. An [[id]] here
holds two numbers, the object and the triangle. The second pass takes them apart, fetches the triangle's three
corners from the same buffers the mesh shader read, rebuilds the pixel's place in the triangle as in Step 2, and from
it the pixel's normal and texture coordinate; the object says which material, a place in one table of every texture
(Lesson 42); then the light. Last, a dark outline wherever the object changes within two pixels: the one thing in the
frame that only the [[ids]] can place. A marble is curved, so the mistakes Step 3's flat floor hid show here.

**App B, a wall of toys, one picked.** Twelve toys, dice and mirror balls, drawn by one indirect call from a pool of
two meshes (Lesson 83). The second pass needs no rebuild at all: it colours each pixel by its toy and gives each
triangle a tone. Then the app reads the [[ids]] back to the CPU (Lesson 26's `ReadBack`), looks at the one under a
picked pixel, and pushes it to the next frame's second pass, which shows the picked triangle in white, its toy tinted
and rimmed with gold, and the number itself in a row of tiles the checks can read. This machine has no display, and
the framework hands an app no mouse: the picked pixel is two options, `--pick_x` and `--pick_y`.

@figure bits

Both apps run their second pass with the [[ids]] as set 0. In App A the first pass's set, the scene's four buffers,
is bound again in the second pass as set 1: one set, two pipelines, a different number in each.

One thing App A cannot use as it is: Lesson 42's `BindlessTable`. Its `Create` refuses a device that was not made with
`DeviceBuilder::SetDescriptorIndexing`, and the framework makes its device from a `DeviceFeatureSet`, which does not set
that switch: measured, `FeatureUnsupported`. The app builds the same set from the same parts (Step 13).

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`, with the number of pixels each picture differs in from its
app's own). Runs a13 and b08 are not changes: they are the apps as they stand one step before the end.

Every run here goes through the framework's own messenger ([Lesson 10](lesson:10) connects it), which returns
`VK_FALSE`: the layer reports a call, and the call goes on to the GPU all the same. So a run with a report can still
draw the right picture (a07, a09), or crash later at what was reported (a08), and stage 4 stops when the run is over,
on the framework's count: "The validation layer reported 2 error(s)". The messenger of your tests returns `VK_TRUE`:
there the reported call is stopped.

Each check is named by a few words of its title: in App A the night, the first triangle, the perspective, the 1 off,
the wood, the marble's material, its own triangle, the nearer marble, the last meshlet, a meshlet's own triangles, the
outline and the picture's edge; in App B the wall, the colour kept, the front faces, the [[id]] plus 1, every command,
the ball's vertices, the white triangle, the tint, the rim, the first tile, the toy's tiles, the tile worth 64 and the
tile worth 1. Stage 3's two checks read the shader, not the picture.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail, and what shows |
|---|---|---|---|---|
| a01 | 95 | the weights not corrected for perspective | stage 5, 8 of 12 | the first triangle, the perspective, a meshlet's own triangles, the picture's edge |
| a02 | 95 | the first pass writes the number itself, without the 1 | stage 5, 10 of 12 | the first triangle, a meshlet's own triangles |
| a03 | 95 | the second pass takes nothing off the [[id]] | stage 5, 9 of 12 | the 1 off, its own triangle, the picture's edge |
| a04 | 95 | no 1 added and none taken off | stage 5, 10 of 12 | the first triangle, a meshlet's own triangles |
| a05 | 95 | the second pass's pipeline with the builder's default cull mode | stage 5, 0 of 12 | all: every checked pixel black |
| a06 | 95 | the [[id]] read through the sampler, with `texture` | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| a41 | 95 | every [[id]] read with `texture`, the pixel's and the outline's | stage 3, 0 of 2 | both of the shader's checks |
| a07 | 95 | no hand-over between the passes | stage 4 | a validation error and a hazard at the second pass's draw (`VUID-vkCmdDraw-imageLayout-00344`); the picture right |
| a08 | 95 | the [[ids]] made without `SAMPLED` | stage 4 | a validation error at the descriptor write (`VUID-VkWriteDescriptorSet-descriptorType-00337`), then a crash, exit code 139 |
| a09 | 95 | the [[ids]]' sampler left linear, the builder's default | stage 4 | a validation error at the draw (`VUID-vkCmdDraw-magFilter-04553`) |
| a10 | 95 | the first pass without its depth test | stage 5, 11 of 12 | the nearer marble |
| a11 | 95 | the second pass's corners without the object's matrix | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a12 | 95 | the object taken from the upper 16 bits, not 24 | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a13 | 95 | Step 13's state: no outline | stage 5, 11 of 12 | the outline |
| a14 | 95 | the outline reads past the edge of the target | stage 5, 11 of 12 | the picture's edge |
| a15 | 95 | the device without `geometryShader` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a16 | 95 | the full-screen triangle over half the screen | stage 5, 7 of 12 | the perspective, the 1 off, its own triangle, the nearer marble, the picture's edge |
| a17 | 95 | the material sampled with `texture`, the level left to the GPU | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| a18 | 95 | the outline looks to the right only | stage 5, 11 of 12 | the outline |
| a19 | 95 | the second pass rebuilds a pixel whose [[id]] is 0 | stage 4 | a crash, exit code 139 |
| a20 | 90 | the launch one workgroup short of the meshlets | stage 5, 11 of 12 | the last meshlet |
| a21 | 90 | every meshlet written as 32 triangles, whatever its count | stage 5, 11 of 12 | a meshlet's own triangles |
| a22 | 90 | the mesh shader does not write its triangles' `gl_PrimitiveID` | stage 5, 1 of 12 | all but the night |
| a23 | 90 | the triangle's number in its meshlet, not in the buffers | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a24 | 90 | each triangle's three vertices named in the other order | stage 5, 2 of 12 | all but the night and the outline |
| a25 | 90 | the device with the extension, without the `meshShader` feature | stage 4 | a validation error at the pipeline (`VUID-VkPipelineShaderStageCreateInfo-stage-02091`) |
| a26 | 90 | the device without `maintenance4` | stage 4 | a validation error at the shader's module (`VUID-RuntimeSpirv-LocalSizeId-06434`) |
| a27 | 90 | every meshlet of an object starts at the object's first triangle | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a28 | 90 | the vertex count given as the triangle count | stage 5, 2 of 12 | all but the night and its own triangle |
| a30 | 42 | an object given its material's number, not its place in the table | stage 5, 1 of 12 | all but the night: the missing material's magenta |
| a31 | 42 | the table's binding without its four flags | passes, 12 of 12 | none: checked only by reading it |
| a32 | 42 | the device without `runtimeDescriptorArray` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a33 | 42 | the device without `shaderSampledImageArrayNonUniformIndexing` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a34 | 42 | the index into the table without `nonuniformEXT` | stage 5, 11 of 12 | the outline: a neighbour's texture at an edge |
| a35 | 42 | a texture left in `TRANSFER_DST_OPTIMAL` after its upload | passes, 12 of 12 | none: checked only by reading it |
| a36 | 42 | a table with room for 4 textures | stage 4 | `Setup` fails, "the table of 4 textures is full", exit code 1 |
| a37 | 42 | the table's pool without `UPDATE_AFTER_BIND` | stage 4 | a validation error at the allocation (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`) |
| a38 | 42 | every texture written to place 0 of the table | stage 4 | a crash, exit code 139 |
| a39 | 42 | the texture coordinate without the object's `uvScale` | stage 5, 8 of 12 | the first triangle, the perspective, the wood, a meshlet's own triangles |
| a40 | 42 | Lesson 42's `BindlessTable::Create`, on the framework's device | stage 4 | `Setup` fails, `FeatureUnsupported`, exit code 1 |
| b01 | 95 | the first pass writes the number itself, without the 1 | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the toy's tiles, the tile worth 64 |
| b02 | 95 | the second pass takes nothing off the [[id]] | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the toy's tiles, the tile worth 64 |
| b03 | 95 | the toy put 8 bits up, read 16 bits up | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the tile worth 64, the tile worth 1 |
| b04 | 95 | no hand-over between the passes | stage 4 | 3 errors: a validation error and a hazard at the second pass's draw (`VUID-vkCmdDraw-imageLayout-00344`), and a third at the submission, `vkQueueSubmit2` (filed under `VUID-vkCmdDraw-None-09600`) |
| b05 | 95 | the [[ids]]' sampler left linear, the builder's default | stage 4 | a validation error at the draw (`VUID-vkCmdDraw-magFilter-04553`) |
| b06 | 95 | the device without `geometryShader` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| b07 | 95 | the first pass with no culling | stage 5, 7 of 13 | the colour kept, the front faces, the ball's vertices, the tint, the tile worth 64, the tile worth 1 |
| b08 | 95 | Step 19's state: no rim, no tiles | stage 5, 8 of 13 | the rim, the first tile, the toy's tiles, the tile worth 64, the tile worth 1 |
| b09 | 95 | the tiles show the lowest bit first | stage 5, 12 of 13 | the tile worth 64 |
| b10 | 95 | the tiles show the [[id]] as read, the 1 not taken off | stage 5, 12 of 13 | the tile worth 1 |
| b11 | 95 | the picked toy compared for the white, not the picked [[id]] | stage 5, 12 of 13 | the tint: the whole toy white |
| b12 | 95 | the [[id]] read through the sampler, with `texture` | stage 3, 1 of 2 | "An [[id]] is fetched, never sampled" |
| b39 | 95 | every [[id]] read with `texture`, the pixel's and the rim's | stage 3, 0 of 2 | both of the shader's checks |
| b13 | 95 | the rim reads past the edge of the target | passes, 13 of 13 | none: checked only by reading it |
| b14 | 95 | the toy's number handed on without `flat` | stage 4 | the shader does not compile, `Setup` fails, exit code 1 |
| b15 | 95 | a pixel whose [[id]] is 0 coloured as a toy | stage 5, 12 of 13 | the wall |
| b16 | 95 | the second pass's pipeline with the builder's default cull mode | stage 5, 0 of 13 | all: every checked pixel black |
| b20 | 26 | `ReadBack` told the [[ids]] are in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error at the submission |
| b21 | 26 | the [[ids]] made without `TRANSFER_SRC` | stage 4 | validation errors at `ReadBack`'s barrier and copy (`VUID-vkCmdCopyImageToBuffer-srcImage-00186`) |
| b22 | 26 | the texel's place with x and y swapped | stage 5, 7 of 13 | the white triangle, the tint, the rim, the first tile, the toy's tiles, the tile worth 64: nothing picked |
| b23 | 26 | the texel's place counted in texels, not bytes | stage 5, 8 of 13 | the white triangle, the tint, the rim, the tile worth 64, the tile worth 1: toy 5, triangle 1 picked |
| b24 | 26 | the rows counted from the bottom | stage 5, 11 of 13 | the white triangle, the tile worth 1: triangle 95 picked |
| b25 | 26 | the [[ids]] read back before the frame is submitted | stage 4 | a validation error at the submission |
| b26 | 26 | `ReadBack` told a texel is 1 byte | stage 4 | a validation error at the copy (`VUID-vkCmdCopyImageToBuffer-pRegions-00183`) |
| b27 | 26 | one byte of the texel copied out, not four | stage 5, 8 of 13 | the colour kept, the white triangle, the tint, the rim, the toy's tiles: toy 0 picked |
| b30 | 83 | every command's `firstInstance` 0 | stage 5, 2 of 13 | all but the wall and the tile worth 1 |
| b31 | 83 | the call draws 1 command | stage 5, 3 of 13 | all but the wall, the colour kept and the tile worth 1 |
| b32 | 83 | a stride of 16 bytes, `VkDrawIndirectCommand`'s | stage 4 | a validation error at the call (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`) |
| b33 | 83 | the device without `multiDrawIndirect` | stage 4 | `ValidateIndirectDraw` refuses, `Setup` fails, exit code 1 |
| b34 | 83 | the device without `drawIndirectFirstInstance` | stage 4 | the app's own test fails `Setup`, exit code 1 |
| b35 | 83 | the ball's command with a `vertexOffset` of 0 | stage 5, 10 of 13 | every command, the ball's vertices, the tile worth 64 |
| b36 | 83 | the ball's command with a `firstIndex` of 0 | stage 5, 10 of 13 | every command, the ball's vertices, the tint |
| b37 | 83 | the commands' buffer without `INDIRECT_BUFFER` usage | stage 4 | a validation error at the call (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`) |
| b38 | 83 | the index buffer bound as 16-bit indices | stage 5, 6 of 13 | all but the wall, the white triangle, the first tile, the toy's tiles, the tile worth 64, the tile worth 1 |

Every check fails in at least one run. The night's check fails only when the second pass draws nothing (a05): its own
mistake, a pixel of [[id]] 0 rebuilt, crashes the app before a check is read (a19). Three mistakes change nothing that
`RunApps` can see here, and the steps that make those parts say so: the table's binding without its flags (a31), a texture left in the layout of its
upload (a35), and the rim reading past the target's edge (b13).

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/95a/Source/` (new) | `main.cpp`, `Marbles.hpp`, `Marbles.cpp`, `Shaders/scene.mesh`, `Shaders/vis.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 8 to 14 |
| `Apps/95b/Source/` (new) | `main.cpp`, `Picker.hpp`, `Picker.cpp`, `Shaders/toy.vert`, `Shaders/ids.frag`, `Shaders/fullscreen.vert`, `Shaders/show.frag` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, the
declarations that are a contract between a shader and the set the app writes, and the blocks of code to copy, which
the checks depend on to the pixel and which this lesson is not about: App A's list of marbles and the painter of its
textures, App B's toys, and a few small shader functions) and `expected.spec` (the checks). Each app is a class of
yours in `namespace Apps`, derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to
21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one
line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 90](lesson:90) (a mesh shader: `SetMeshOutputsEXT`, three vertices and a triangle written for
  each triangle of a meshlet, and the number of each triangle, which a mesh shader writes itself) and
  [Lesson 42](lesson:42) (every texture in one table: the binding's four flags, the device's features, a set whose
  size is chosen when it is made, and an object's material a place in it).
- App B uses [Lesson 26](lesson:26) (`ReadBack`: the layout it is told, the usage the image needs, and where a
  texel's bytes are in what it returns) and [Lesson 83](lesson:83) (one indirect call for every toy: a pool of two
  meshes, a command's `firstIndex`, `vertexOffset` and `firstInstance`, and the two features).

`RunApps 95` runs both apps, App A and then App B, each through the five stages; `RunApps 95a` runs only App A. Run
`RunApps.bat 95a` (Linux: `./RunApps.sh 95a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a frame of night {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Marbles.hpp` and `Marbles.cpp`. The class
`Apps::Marbles` makes a device that can draw; each frame, it clears the whole target to the night's colour and leaves
it in the layout the framework expects. Its input is the command line, which the framework reads; its result, a
captured frame of one colour. A device that cannot be made comes back from `Setup` as an error, which the framework
logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The device, in a function of its own.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in
   order and logs the first that fails. The first step is `"device"`: a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can draw, handed to `CreateDevice`
   ([Lesson 37](lesson:37#step-16), Step 16). It is a function, `MakeDevice`, because two later steps add to what it
   asks: Step 11 a mesh shader, Step 13 a table of textures.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **The night, then the layout the framework reads.** `vkCmdClearColorImage` fills it with the night's colour, (0.055,
   0.065, 0.110): until Step 9 draws, nothing is there. Then the target goes to its `FinalLayout()`, the layout the
   framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence ([Lesson 37](lesson:37#step-12), Step 12).

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Marbles.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Marbles`.
2. `Marbles.hpp`: the class `Marbles`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides, `Setup` and `ExecuteIteration`, and a private `MakeDevice`.
3. `Marbles.cpp`: a constant `kNight`, a `VkClearColorValue` of red `0.055f`, green `0.065f`, blue `0.110f`, alpha
   `1.f`. The constructor passes the name `"Marbles"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which returns `MakeDevice()`.
5. `MakeDevice`: a `DeviceFeatureSet`; call its `GraphicsOperations()`; return `CreateDevice` given that set, handed
   over with `std::move`: a feature set cannot be copied.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
8. Clear it with `vkCmdClearColorImage` to `kNight`, over its one level and one layer.
9. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Marbles`, derived from `FRG::Framework::App`, in `Source/Marbles.hpp` and `Source/Marbles.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, `InvalidArgument`: "Frame::Submit called twice in frame N: a frame submits once"; none is reported by `ExecuteIteration`'s caller: "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/resolve.frag`, which Step 9 writes: no check is read until then.

@hint
Lesson 90's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape. A
`VkClearColorValue` holds its four floats in `float32`; a `VkImageSubresourceRange` of the colour aspect, level 0, one
level, layer 0, one layer, is "the whole target". The trap: `DeviceFeatureSet` cannot be copied, so make it, call its
setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Marbles>(argc, argv)

Marbles(): App("Marbles", "A table of marbles as a visibility ...")

Setup: return RunSteps("Setup", { "device": return MakeDevice() })

MakeDevice:
    features = DeviceFeatureSet
    features.GraphicsOperations()
    return CreateDevice(move(features))

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kNight,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 9 · The ids, and a pass that shows them {think}

@job
`Marbles.hpp` and `Marbles.cpp` again, and two shaders, new: `Shaders/fullscreen.vert` and `Shaders/resolve.frag`, in a
first form. `Setup` gets two more steps: `"ids"` makes the target of [[ids]], a sampler for it, and the descriptor set
the second pass reads it through; `"resolve"` builds the second pass's pipeline. Each frame now has both passes in
place: the first clears the [[ids]] to 0 and draws nothing yet; then the hand-over; then the second pass covers the
target with one triangle and gives every pixel a colour made from its [[id]]: the night for 0, a colour of its own for
any other number. Inputs: the framework's target. Result: a picture of night, every pixel of it drawn by your second
pass. An image, a sampler, a set or a pipeline that cannot be made comes back from `Setup` as it was.

@idea
1. **The viewer before the [[view]].** The second pass is built first, in a form that shows what the [[ids]] hold. Then
   the moment Step 11 writes its first triangles, they are on the screen, and every later step changes a picture
   you can look at.
2. **A target of whole numbers.** `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes an image of the
   target's size, `VK_FORMAT_R32_UINT`: one unsigned 32-bit number a pixel, 4 bytes. Its usage lists both of its uses,
   or the second is refused when it comes: colour attachment, for the pass that draws into it, and sampled, for the
   pass that reads it ([Lesson 94](lesson:94#step-3), Step 3).
3. **0 is nothing here.** The first pass is a rendering with the [[ids]] as its one colour attachment, loaded with
   `CLEAR` and stored. A `VkClearValue` left at its zeros clears an integer target to 0. No triangle will ever write
   0 (Step 3), so 0 stays what it is now, everywhere: nothing here.
4. **The hand-over.** Between the passes the [[ids]] go from `COLOR_ATTACHMENT_OPTIMAL` to
   `SHADER_READ_ONLY_OPTIMAL`: `TransitionImage` waits for the first pass's writes and puts the image in the layout
   the set will name. The picture cannot show it when it is missing, so stage 4 does (Step 6).
5. **A sampler that filters nothing.** The shader reads a texel by its address, with `texelFetch`, and no filter runs.
   But the descriptor is a combined image sampler and needs a sampler, and the layer judges the sampler in the
   descriptor, not how the shader reads through it: it reports a linear one with a format that does not allow linear
   filtering, as this GPU's `R32_UINT` does not (`renders/r32ui.out`). `SamplerBuilder`
   ([Lesson 26](lesson:26#step-24), Step 24) makes linear ones unless told: nearest is asked for, both ways.
6. **The set.** A `DescriptorAllocator` ([Lesson 30](lesson:30#step-18), Step 18) with room for the two sets the app
   will have besides the table of textures: this one, a combined image sampler, and Step 10's, four storage buffers.
   A [[layout]] of one binding ([Lesson 30](lesson:30#step-11), Step 11), a set allocated from it, and
   `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) writes the [[ids]]' view, the sampler and the layout
   the image will be in when it is read.
7. **One triangle over the screen.** `fullscreen.vert` has no input: vertex 0, 1 and 2 land at (-1, -1), (3, -1) and
   (-1, 3), and the square from -1 to 1, the whole screen, lies inside that triangle. Its corners run the way the
   pipeline builder's default cull mode removes (Step 4), so the pipeline is built with no culling.
8. **A colour for a number.** `resolve.frag` reads its pixel's own texel, `ivec2(gl_FragCoord.xy)`, level 0, and takes
   the first component: an integer sampler, `usampler2D`, returns unsigned integers. 0 is the night; any other number
   goes through the README's `IdColour`, which scrambles it into a colour, so that neighbouring numbers get unrelated
   colours.
9. **Nothing kept of the target.** The second pass writes every pixel, so its attachment is loaded with `DONT_CARE`:
   that rests on the triangle really covering the screen.

@plan
1. `Shaders/fullscreen.vert`: version 460, no inputs. In `main`, a `vec2` whose x is the vertex's index shifted left by
   1 and masked with 2, and whose y is the index masked with 2, both as floats: (0, 0), (2, 0), (0, 2). `gl_Position`
   is that times `2.0` minus `1.0`, with z `0.0` and w `1.0`.
2. `Shaders/resolve.frag`: version 460; at set 0, binding 0, a `usampler2D`, the [[ids]]; the output, a `vec4` at
   location 0; the constant `kNight`; the README's `IdColour`.
3. Its `main`: the pixel, `gl_FragCoord.xy` as an `ivec2`; the [[id]], the first component of `texelFetch()` of the
   [[ids]] there at level 0; the output is `kNight` if the [[id]] is `0u`, else `IdColour()` of it, with alpha `1.0`.
4. `Marbles.hpp`: `MakeIds`, `MakeResolve` and `RecordFirstPass`, which takes a command buffer; the members `ids_`,
   `idSampler_`, `sets_`, `idLayout_`, `idSet_` and `resolve_`.
5. `Marbles.cpp`: a helper `Attachment`, which fills a `VkRenderingAttachmentInfo` from a view, a layout, a load
   operation, a store operation and a clear value that is all zeros unless given.
6. `MakeIds`: the image with `ImageBuilder`: the target's width and height, `VK_FORMAT_R32_UINT`, the usages
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`.
7. The sampler with `SamplerBuilder`: `SetFilter()` and `SetMipmapMode()`, both nearest.
8. The allocator with `DescriptorAllocatorBuilder`: 2 sets a pool; a set holds 1
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and 4 `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`.
9. The [[layout]] with `DescriptorSetLayoutBuilder`: binding 0, a combined image sampler, for the fragment stage.
   Allocate `idSet_` from it; with `DescriptorWriter`, `WriteImage()` at binding 0 the [[ids]]' view, the sampler and
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, then `Update()`.
10. `MakeResolve`: `GraphicsPipelineBuilder`: `AddShader()` of the two files' `ShaderPath()`, `SetCullMode()` none,
    `SetColorFormat()` the target's format, `AddDescriptorSetLayout()` of `idLayout_`; build into `resolve_`.
11. `RecordFirstPass`: move the [[ids]] from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a rendering over `TargetScissor()` with the [[ids]] as its attachment,
    `VK_ATTACHMENT_LOAD_OP_CLEAR` and `VK_ATTACHMENT_STORE_OP_STORE`, begun and ended; then move the [[ids]] to
    `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
12. `ExecuteIteration`: after the begin, `RecordFirstPass()`. In place of the clear: the target from
    `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a rendering over the target's `Area()`
    with the target's view, `VK_ATTACHMENT_LOAD_OP_DONT_CARE` and `VK_ATTACHMENT_STORE_OP_STORE`; inside it, bind
    `resolve_`, call the frame's `SetViewportAndScissor()`, bind `idSet_` as set 0 with `vkCmdBindDescriptorSets()`,
    and `vkCmdDraw()` 3 vertices, 1 [[instance]]; after it, the target to its `FinalLayout()`.
13. `Setup`: the steps `"ids"` and `"resolve"`, after `"device"`.

@rules
the [[ids]]: the target's size, `VK_FORMAT_R32_UINT`, usage colour attachment and sampled | one unsigned 32-bit number a pixel, written by the first pass and read by the second. Measured in the finished app, made without `SAMPLED`: the layer reports the descriptor write, "references an image which was not created with VK_IMAGE_USAGE_SAMPLED_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER" (`VUID-VkWriteDescriptorSet-descriptorType-00337`), and the app crashes: stage 4 stops on exit code 139 (run a08).
the [[ids]] cleared to 0 by the first pass's rendering, and stored | 0 is "nothing here", and the second pass reads what the first stored: the check "Where no object is, the night" reads (256, 40).
after the first pass, the [[ids]] from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` | Lesson 94's hand-over: it waits for the first pass's writes and puts the image in the layout the set names. Measured, left out: the layer reports the second pass's draw, "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`), and a hazard, "READ_AFTER_WRITE hazard detected": stage 4 stops, and the picture it wrote is the right one, pixel for pixel (run a07).
a nearest sampler | the rule is about a linear sampler "used to sample" an image whose format does not allow linear filtering. `texelFetch` samples nothing, yet layer 1.4.357 reported the sampler in the descriptor all the same; a nearest one satisfies the rule either way. Measured, the builder's linear one: "VK_FILTER_LINEAR ... but image view's ... format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT" (`VUID-vkCmdDraw-magFilter-04553`), and stage 4 stops (run a09).
the set written with `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` | the layout the [[ids]] are in when the second pass reads them: the hand-over's. It is the layout the layer compared in run a07.
`fullscreen.vert`: vertices 0, 1 and 2 at (-1, -1), (3, -1) and (-1, 3) | the square from -1 to 1 lies inside it, so every pixel runs the second pass once. Measured, corners at (-1, -1), (1, -1) and (-1, 1), half the screen: the pixels beyond its long edge keep what `DONT_CARE` left them, black here, and the checks that read them fail (run a16).
the second pipeline with `CullMode::None` | Step 4: the full-screen triangle is a back face to the builder's default. Measured, the default left: every checked pixel black, 0 of 12 (run a05).
the [[id]] read with `texelFetch` at `ivec2(gl_FragCoord.xy)`, level 0 | stage 3's two checks: "The second pass reads the [[ids]] with texelFetch" looks for `OpImageFetch`, and "Nothing is sampled at a level the GPU works out" forbids `OpImageSampleImplicitLod`. Measured, the [[id]] read with `texture`: stage 3 stops on the second check, before the app is run, so no picture was drawn to compare (run a06). Measured, the outline's reads (Step 14) made with `texture` as well: no `OpImageFetch` is left in the shader, and both checks fail (run a41).

@checks

@hint
`(gl_VertexIndex << 1) & 2` is 0, 2, 0 for the three vertices and `gl_VertexIndex & 2` is 0, 0, 2. `texelFetch` takes
the sampler, an `ivec2` and a level, and from a `usampler2D` returns a `uvec4`: `.r` is the number. Constants of a
`uint` end in `u`. `MoveInto` puts a `Result`'s value into an `std::optional` member and returns a `Result<void>` to
test, as in Lesson 90's apps. The trap: `SamplerBuilder`'s defaults are linear, so nearest must be asked for, and an
integer target's clear value is `clearValue.color.uint32`, which a zeroed `VkClearValue` already holds as 0.

@pseudo
fullscreen.vert: main:
    corner = (float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2))
    gl_Position = (corner * 2 - 1, 0, 1)

resolve.frag: set 0, binding 0: usampler2D ids; out vec4 colour
    main: pixel = ivec2(gl_FragCoord.xy)
          id = texelFetch(ids, pixel, 0).r
          colour = (id == 0 ? kNight : IdColour(id), 1)

MakeIds:
    ids_ = ImageBuilder: target's size, R32_UINT,
           COLOR_ATTACHMENT | SAMPLED
    idSampler_ = SamplerBuilder: filter Nearest, mipmap Nearest
    sets_ = DescriptorAllocatorBuilder: 2 sets a pool,
            1 COMBINED_IMAGE_SAMPLER and 4 STORAGE_BUFFER a set
    idLayout_ = 0 COMBINED_IMAGE_SAMPLER, FRAGMENT
    idSet_ = sets_->Allocate(*idLayout_)
    write: 0 ids_ view, idSampler_, SHADER_READ_ONLY; Update

MakeResolve:
    resolve_ = GraphicsPipelineBuilder: fullscreen.vert, resolve.frag,
               CullMode::None, the target's format, idLayout_

RecordFirstPass(cb):
    TransitionImage(ids: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(area TargetScissor(), ids: CLEAR, STORE)
    vkCmdEndRendering
    TransitionImage(ids: COLOR_ATTACHMENT -> SHADER_READ_ONLY)

ExecuteIteration, between the begin and the end:
    RecordFirstPass(cb)
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(area frame.Target().Area(),
                        target's view: DONT_CARE, STORE)
        resolve_->Bind(cb); frame.SetViewportAndScissor(cb)
        vkCmdBindDescriptorSets(GRAPHICS, resolve_->Layout(), set 0,
                                idSet_)
        vkCmdDraw(cb, 3, 1, 0, 0)
    vkCmdEndRendering
    TransitionImage(target: COLOR_ATTACHMENT -> FinalLayout())

@mine

@seen Every stage runs now. The picture is the night from edge to edge: every [[id]] is 0, and your second pass drew each pixel of it. The checks on objects read things that are not drawn yet.

## Step 10 · The scene: two meshes, fourteen objects, 92 meshlets {think}

@job
`Marbles.hpp` and `Marbles.cpp` again: one more step of `Setup`, `"scene"`, between `"ids"` and `"resolve"`. It puts
the table's square and one sphere into one pair of buffers, makes the fourteen objects drawn from them (the table and
the README's thirteen marbles), cuts each object's triangles into meshlets, works out the camera's matrix, and makes
one descriptor set of the four buffers. Inputs: the README's list of marbles, `Common::MakePlane` and
`Common::MakeSphere`. Result: four storage buffers and their set, kept as members, and one line in the log. Nothing
is drawn from them yet, so the picture is Step 9's. A buffer or a set that cannot be made comes back as it was.

@idea
1. **Buffers both passes read.** The first pass needs every triangle's corners to draw it; the second needs them
   again, to work out where a pixel lies in its triangle. So the corners live where any shader can read them by
   number: in storage buffers, not in a vertex buffer bound to one pipeline. (A mesh pipeline has no vertex input
   anyway: Lesson 89, Step 1.)
2. **Two meshes, one numbering.** `MakePlane` and `MakeSphere` (`Common/Shapes.hpp`) each return a `Mesh`: vertices
   with a position, a normal and a texture coordinate, and indices, three a triangle, counted from the mesh's own
   first vertex. The table's 4 vertices go first, so each of the sphere's indices gets 4 added: then an index is a
   place in the one array of vertices, and "triangle t" means the indices 3t, 3t + 1 and 3t + 2, whichever mesh it
   belongs to. Triangles 0 and 1 are the table, 2 to 211 the sphere.
3. **One sphere, thirteen marbles.** A marble is not thirteen more meshes: it is an object, a matrix that puts the
   one sphere somewhere, at some size, turned some way, and the number of a material. The table is an object too.
   An object is 80 bytes: a `mat4`, 64; a `uint` and a `float`, 8; and two `uint` of padding, written out on both
   sides, because in `std430` a struct that holds a `mat4` is padded to a multiple of 16 bytes anyway.
4. **Meshlets: runs of 32.** A mesh workgroup writes a small, fixed maximum of triangles (Lesson 90, Step 9). So each
   object's triangles are cut into runs of 32 at most, and a run is a meshlet: which object, its first triangle, how
   many. The table is one meshlet of 2; a marble is seven, six of 32 and one of 18. The mesh shader will write three
   vertices of its own for each triangle (Step 11), so no vertex it writes is shared between two triangles, and
   cutting is counting: Lesson 91's `BuildMeshlets` (its Step 7) also keeps to a limit of vertices, for meshlets
   whose triangles share the vertices they write.
5. **The camera.** `Common::Perspective` times `Common::LookAt` (`Common/Maths.hpp`), from the README's numbers. Both
   passes will be pushed this one matrix.
6. **Four buffers, one set.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes each from a span, with
   storage usage. One [[layout]] of four storage buffers: the vertices, the indices and the objects for the mesh and
   the fragment stage, the meshlets for the mesh stage alone. The set comes from Step 9's allocator, which was given
   room for it.

@figure meshlets

@plan
1. `Marbles.hpp`: the structs `Object` (a `glm::mat4`, a `uint32_t`, a `float`, two `uint32_t` of padding) and
   `Meshlet` (four `uint32_t`: the object, the first triangle, the count, padding), public; `MakeScene`; the members
   `vertices_`, `indices_`, `objects_`, `meshlets_`, `meshletCount_`, `viewProjection_`, `sceneLayout_` and
   `sceneSet_`.
2. `Marbles.cpp`: `static_assert` that `Object` is 80 bytes and `Meshlet` 16; a constant `kMeshletTriangles`, `32u`;
   the README's `Marble` and `kMarbles`.
3. `MakeScene`: the two meshes, `Common::MakePlane()` of `11.f` and `1u`, and `Common::MakeSphere()` of `1.f`, `15u`
   and `8u`. The vertices: the square's, then the sphere's. The indices: the square's, then each of the sphere's plus
   the number of the square's vertices.
4. A helper that adds one object from a matrix, a material, a `uvScale`, a first triangle and a count: it appends the
   `Object` (its material, for now, the number it was given), then one `Meshlet` for every run of `kMeshletTriangles`
   triangles, the last run holding what is left.
5. Add the table: the identity matrix, material `0u`, `5.5f`, from triangle `0u`, the square's triangles. Then, for
   each marble of `kMarbles`: its matrix as the README says, its material, `1.f`, from the sphere's first triangle,
   the sphere's triangles.
6. `meshletCount_` is the number of meshlets. Log the README's line, at Info.
7. `viewProjection_`: `Common::Perspective()` times `Common::LookAt()`, with the README's numbers; the angle goes in
   as radians, through `glm::radians()`.
8. Four buffers with `Resources::HostBuffer()`, each from a span of its vector, usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`.
9. `sceneLayout_`: bindings 0, 1 and 2, storage buffers for `VK_SHADER_STAGE_MESH_BIT_EXT` and
   `VK_SHADER_STAGE_FRAGMENT_BIT`; binding 3, a storage buffer for the mesh stage. Allocate `sceneSet_` from `sets_`;
   `WriteBuffer()` each buffer, whole, as `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`; `Update()`.
10. `Setup`: the step `"scene"`, between `"ids"` and `"resolve"`.

@rules
the vertices: the square's 4, then the sphere's 144, as `Common::Vertex3D`; the indices: the square's 6, then the sphere's, each plus 4 | a triangle's three indices must each be a place in the one array. The shaders read a vertex as eight floats, 32 bytes, as `Common::Vertex3D` is laid out: a `std430` struct of two `vec3` and a `vec2` would be 48: a `vec3` is aligned to 16 bytes, so the three start at 0, 16 and 32, and 40 is rounded up to 48 (worked out, not measured here, from the rule [Lesson 75](lesson:75#step-3), Step 3 measured on an array of `vec3`).
`MakePlane(11, 1)` and `MakeSphere(1, 15, 8)`; the table first | the README's scene: every pixel a check reads is where these triangles land. Triangle 0 of the buffers is the table's first: the check "The first triangle of the first object is drawn" reads it.
an object is 80 bytes and a meshlet 16, each with a `static_assert` | the shaders' `std430` structs are 80 and 16 bytes. A size that differs reads every object after the first from the wrong bytes.
the objects in the README's order: the table, then `kMarbles` from first to last; a marble's matrix: translate, rotate about y, rotate about x, scale, in that order | the README's scene. The order is also the order of drawing, which the check "The nearer marble hides the farther" depends on: there a marble drawn later stands behind one drawn before (Step 11).
a meshlet: its object, its first triangle in the buffers, its count; each run starts where the one before ended | measured in the finished app, every meshlet of an object starting at the object's first triangle: each marble is its first 32 triangles drawn seven times, a cap, and the table shows through the rest (run a27).
the last run of an object holds what is left: 2 for the table, 18 for a marble | 210 is not a multiple of 32. The mesh shader writes as many triangles as the meshlet says (Step 11), so the count must be the truth.
the set: bindings 0 to 2 for the mesh and the fragment stage, binding 3 for the mesh stage | the README's contract: both passes read the vertices, the indices and the objects; only the mesh shader reads the meshlets.

@checks The scene is in its buffers, and nothing draws it until Step 11.

@hint
`mesh.indices.size() / 3` is a mesh's triangles. `std::min(kMeshletTriangles, count - done)` is a run's length, in a
loop that adds `kMeshletTriangles` to `done`. `glm::translate`, `glm::rotate` and `glm::scale` (`glm/gtc/matrix_transform.hpp`)
each take the matrix so far and return it times one more; `glm::radians` turns degrees into what `glm::rotate` takes.
`WriteBuffer`'s type argument defaults to a uniform buffer: say `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`. The trap: the
sphere's indices count from the sphere's own first vertex, and in the shared array that vertex is number 4.

@pseudo
MakeScene:
    square = MakePlane(11, 1); sphere = MakeSphere(1, 15, 8)
    vertices = square.vertices, then sphere.vertices
    indices  = square.indices, then each sphere index + 4
    add(model, material, uvScale, first, count):
        object = objects.size()
        objects += {model, material, uvScale}
        for done = 0; done < count; done += 32:
            meshlets += {object, first + done, min(32, count - done)}
    add(identity, 0, 5.5, 0, 2)                        // the table
    for marble in kMarbles:
        model = translate(x, radius, z) * rotate(radians(turn), y)
              * rotate(radians(tilt), x) * scale(radius)
        add(model, marble.material, 1, 2, 210)
    meshletCount_ = meshlets.size()
    log "14 objects, 212 triangles in the buffers, 92 meshlets"
    viewProjection_ = Perspective(radians(40), aspect, 0.5, 40)
                    * LookAt((0, 6, 8), (0, 0.3, 0.1))
    vertices_, indices_, objects_, meshlets_ = HostBuffer(.., STORAGE)
    sceneLayout_ = 0, 1, 2: STORAGE_BUFFER, MESH | FRAGMENT;
                   3: STORAGE_BUFFER, MESH
    sceneSet_ = sets_->Allocate(*sceneLayout_); write the four; Update

@mine

@seen The same picture and the same checks. From this step on the app's log, `Apps/95a/Output/RunApps/Marbles.log`, has the line `14 objects, 212 triangles in the buffers, 92 meshlets`: this step's code writes it. It is quoted from the finished app's run, the first in `renders/appvariants.out`; this step's own run kept no log.

## Step 11 · The first pass: a mesh shader that numbers its triangles {think}

@job
Two shaders, new, `Shaders/scene.mesh` and `Shaders/vis.frag`, and `Marbles.hpp` and `Marbles.cpp` again. `Setup`
gets a first step, `"shaders"`, which compiles the mesh shader before there is a device, and a last one,
`"first pass"`, which makes a depth target, checks what the pipeline needs, and builds it; `MakeDevice` asks for what
a mesh shader and `gl_PrimitiveID` need. Each frame, the first pass now draws: 92 mesh workgroups, one a meshlet, each
writing its triangles with a number of their own. Inputs: Step 10's set and matrix. Result: the scene, every triangle
in a colour of its own, through Step 9's second pass. A shader that does not compile, a GPU whose mesh shaders cannot
write a meshlet, or a pipeline that cannot be made: each is an error from `Setup`.

@idea
1. **One workgroup, one meshlet.** The draw launches 92 mesh workgroups itself, as Lesson 89's pipeline did (its
   Step 1): there is no task stage here to test the meshlets first (Lesson 90, Step 1), since every meshlet of this
   scene is in [[view]]. Workgroup k is one invocation, and `gl_WorkGroupID.x` is k: it draws `meshlets[k]`.
2. **How much, before anything.** `SetMeshOutputsEXT` says how many vertices and triangles this workgroup writes
   (Lesson 90, Step 9): three vertices for each of the meshlet's triangles, and its count of triangles. The
   declaration at the top says the most any workgroup may write: 96 and 32.
3. **Three vertices of its own for each triangle.** Corner k of the meshlet's triangle t is read from the vertices
   through the indices, as Step 10 numbered them, and written as vertex 3t + k at `viewProjection * model * position`.
   The triangle's three vertex numbers are then 3t, 3t + 1 and 3t + 2, in the buffers' order, which keeps each
   triangle's front where `Common/Shapes.hpp` put it: counter-clockwise.
4. **The number is the mesh shader's to write.** In a pipeline with a vertex shader, the rasterizer counts a draw's
   triangles, and `gl_PrimitiveID` in the fragment shader is that count. Nobody counts a mesh shader's triangles:
   what the fragment shader reads is what the mesh shader wrote for that triangle, in
   `gl_MeshPrimitivesEXT[t].gl_PrimitiveID`. So it can be any 32 bits, and here it is two numbers in one: the object
   in the upper 24 bits, the triangle of the buffers in the lower 8 (212 triangles fit in 8 bits).
5. **Plus 1.** `vis.frag` writes `gl_PrimitiveID` plus 1 into the [[ids]], exactly as Step 3's floor did: the table
   is object 0 and its first triangle is triangle 0, the number 0.
6. **The feature, still.** A fragment shader that reads `gl_PrimitiveID` declares SPIR-V's `Geometry` capability
   (Step 1), whichever stage wrote the number: the device needs `geometryShader` beside the extension
   `VK_EXT_mesh_shader` and its feature `meshShader`.
7. **The shader before the device.** Compiled for Vulkan 1.3, a mesh shader declares its workgroup size in a way that
   needs the `maintenance4` feature (Lesson 89, Step 4). `LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10)
   compiles the file with no device; `NeedsMaintenance4` (Lesson 89, Step 10) reads its SPIR-V and answers; and
   `MakeDevice` asks for the feature when it says yes, as Lesson 90's App A did.
8. **A depth target.** Marbles stand in front of each other and of the table, and a meshlet drawn later must not
   cover a nearer one drawn before: `D32_SFLOAT`, cleared to 1.0, test `LESS`, written. It is needed only while the
   first pass draws, so it is not stored.
9. **Checked before it is built.** `ValidateMeshStages` (Lesson 89, Step 8) for the stages; `Require` of the
   framework's `Functions()` ([Lesson 10](lesson:10#step-38), Step 38) for the extension's draw command;
   `QueryMeshSupport` (Lesson 89, Step 7) for the GPU's limits, against 96 vertices, 32 triangles and a launch of 92.
10. **The pipeline and the launch.** `GraphicsPipelineBuilder`: the mesh shader's code, already compiled, and
    `vis.frag`; back faces culled, counter-clockwise fronts; the [[ids]]' format and the depth's; Step 10's
    [[layout]]; push constants for the stages `PushConstantStages` gives (Lesson 89, Step 8). In the frame:
    `vkCmdDrawMeshTasksEXT` of 92, 1 and 1.

@figure frame_a

@plan
1. `Shaders/scene.mesh`: version 460, the extension `GL_EXT_mesh_shader` required; a local size of 1 on x; the output
   [[layout]]: `triangles`, `max_vertices` 96, `max_primitives` 32; the README's three structs, four buffers and push
   block.
2. Its `main`: the meshlet, `meshlets` at `gl_WorkGroupID.x`. `SetMeshOutputsEXT()` of three times its triangle count
   and its triangle count. The matrix: the camera's times the meshlet's object's `model`.
3. For each triangle t of the meshlet: its number in the buffers, the meshlet's first triangle plus t; for each of its
   three corners k, the vertex at the index 3 times that number plus k, written to `gl_MeshVerticesEXT` at 3t + k:
   `gl_Position` is the matrix times the vertex's position with w `1.0`.
4. Then `gl_PrimitiveTriangleIndicesEXT` at t: the three numbers 3t, 3t + 1 and 3t + 2. And `gl_MeshPrimitivesEXT`
   at t: its `gl_PrimitiveID` is the object shifted left by 8, joined with the triangle's number in the buffers, as
   an `int`.
5. `Shaders/vis.frag`: version 460; the output, a `uint` at location 0; `main` writes `gl_PrimitiveID` as a `uint`,
   plus `1u`.
6. `Marbles.hpp`: `LoadShaders` and `MakeFirstPass`; the members `meshCode_`, `depth_`, `stages_` and `first_`.
7. `LoadShaders`: `Shaders::LoadShaderCode()` of `Shaders/scene.mesh` into `meshCode_`. `Setup`: `"shaders"` first,
   `"first pass"` last.
8. `MakeDevice`: `RequireExtension()` of `VK_EXT_MESH_SHADER_EXTENSION_NAME`; `Require()` of the member `meshShader`
   of `VkPhysicalDeviceMeshShaderFeaturesEXT` and of `geometryShader` of `VkPhysicalDeviceFeatures`; and, if
   `MeshShading::NeedsMaintenance4()` of the mesh code's SPIR-V says so, of `maintenance4` of
   `VkPhysicalDeviceVulkan13Features`.
9. `MakeFirstPass`: the depth image with `ImageBuilder`: the target's size, `VK_FORMAT_D32_SFLOAT`, usage
   `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`.
10. Set `stages_` to a mesh and a fragment stage; if `MeshShading::ValidateMeshStages()` returns a problem, fail with
    it. `Require()` of `Functions()` for `"vkCmdDrawMeshTasksEXT"`. `MeshShading::QueryMeshSupport()`: if its limits
    are below 96 vertices, 32 triangles, or `meshletCount_` workgroups on the first axis, fail with `NotSupported`.
11. The pipeline: `AddShader()` of `meshCode_` and of `vis.frag`'s path; `SetCullMode()` back, `SetFrontFace()`
    counter-clockwise; `AddColorAttachment()` of `VK_FORMAT_R32_UINT`; `SetDepthFormat()`, `SetDepthTest()` with
    `VK_COMPARE_OP_LESS`, `SetDepthWrite()`; `AddDescriptorSetLayout()` of `sceneLayout_`; `AddPushConstantRange()`
    of one `glm::mat4` for `MeshShading::PushConstantStages()` of `stages_`.
12. `RecordFirstPass`: also move the depth image from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`; give the rendering a depth attachment, cleared to `1.f`, stored with
    `VK_ATTACHMENT_STORE_OP_DONT_CARE`. Inside the rendering: bind `first_`; set the viewport and the scissor to
    `TargetViewport()` and `TargetScissor()`; bind `sceneSet_` as set 0; push `viewProjection_` for the same stages;
    then the framework's `Functions()`' `vkCmdDrawMeshTasksEXT()` of `meshletCount_`, `1u` and `1u`.

@rules
`scene.mesh`: workgroup k draws `meshlets[k]`; the launch is 92 by 1 by 1 | one workgroup a meshlet. Measured, a launch of 91: the last meshlet, the last marble's last 18 triangles, is not drawn; the table shows through the hole, and "The last meshlet is launched" fails (run a20).
`SetMeshOutputsEXT` of three times the meshlet's triangle count, and its triangle count | what is written must be what was announced. Measured, 96 and 32 for every meshlet: the table's meshlet draws 30 triangles that are not its own, a cap of the sphere lying in the middle of the table, and "A meshlet writes only its own triangles" fails (run a21). Measured, the vertex count given as the triangle count: a third of the vertices the triangles name were announced; the table is gone, and slivers of each marble are left (run a28).
vertex 3t + k is corner k of the meshlet's triangle t; the triangle's vertex numbers are 3t, 3t + 1, 3t + 2, in that order | the order keeps each triangle's front counter-clockwise, as `Common/Shapes.hpp` made it, and the pipeline culls the backs. Measured, the last two swapped: every front is culled, the table with them, and what is left of each marble is its far side, seen from inside; 2 of 12 pass (run a24).
`gl_MeshPrimitivesEXT[t].gl_PrimitiveID`: the object shifted left by 8, joined with the triangle's number in the buffers | the fragment shader reads what the mesh shader wrote, and nothing else numbers the triangles. Measured, not written: the table and the marbles are gone, and the picture is one flat colour from the table's far edge down; 1 of 12 passes (run a22). Measured, the triangle's place in its meshlet in place of its number in the buffers: the second pass fetches the corners of another triangle, and "A marble's pixel is rebuilt from its own triangle" fails (run a23).
`vis.frag`: `gl_PrimitiveID` plus 1 | Step 3. Measured, without the 1: the table's first triangle writes 0 and is drawn as night, and every other pixel is rebuilt from the triangle before its own; "The first triangle of the first object is drawn" fails (run a02). With no 1 added and none taken off, the same check fails: the first triangle is still 0 (run a04).
the device: `VK_EXT_mesh_shader`, `meshShader`, `geometryShader`, and `maintenance4` when the SPIR-V needs it | each is a rule of Vulkan's. Measured, each left out in turn, and stage 4 stops each time: "pStages include Mesh Shader but meshShader feature was not enabled" (`VUID-VkPipelineShaderStageCreateInfo-stage-02091`, run a25); "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`, run a15): a mesh shader wrote the number, and the fragment shader that reads it still declares `Geometry`; "OpExecutionMode LocalSizeId is used but maintenance4 feature was not enabled" (`VUID-RuntimeSpirv-LocalSizeId-06434`, run a26).
a depth target, cleared to 1.0; depth test `LESS`, depth written | the check "The nearer marble hides the farther". Measured, the test off: where two marbles overlap, the one drawn later wins, and that check fails (run a10).
the first pipeline: back faces culled, counter-clockwise fronts; the [[ids]]' format; the scene's [[layout]]; push constants for `PushConstantStages` of a mesh and a fragment stage | the pipeline is made for the attachments it draws into. The push constants' stages must be the pipeline's own ([Lesson 89](lesson:89#step-3), Step 3, measured what a vertex stage's flag does to a mesh pipeline).

@checks

@hint
`gl_MeshVerticesEXT[i].gl_Position`, `gl_PrimitiveTriangleIndicesEXT[i]` (a `uvec3`) and
`gl_MeshPrimitivesEXT[i].gl_PrimitiveID` (an `int`) are the three arrays a mesh shader writes. A vertex's position is
`vec4(v.px, v.py, v.pz, 1.0)`: the struct is eight floats. `Require` takes a pointer to a member:
`&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader`. A depth attachment's clear value is
`clearValue.depthStencil`, `{1.f, 0u}`. The trap: the number written is the triangle's in the buffers, the meshlet's
first triangle plus t, not t: t starts again at 0 in every meshlet.

@pseudo
scene.mesh: local_size_x 1; triangles, max_vertices 96, max_primitives 32
    main: meshlet = meshlets[gl_WorkGroupID.x]
          SetMeshOutputsEXT(3 * meshlet.triangleCount,
                            meshlet.triangleCount)
          toClip = camera.viewProjection * objects[meshlet.object].model
          for t in 0 .. meshlet.triangleCount - 1:
              triangle = meshlet.firstTriangle + t
              for k in 0, 1, 2:
                  corner = vertices[indices[3 * triangle + k]]
                  gl_MeshVerticesEXT[3 * t + k].gl_Position =
                      toClip * (corner.px, corner.py, corner.pz, 1)
              gl_PrimitiveTriangleIndicesEXT[t] =
                  (3 * t, 3 * t + 1, 3 * t + 2)
              gl_MeshPrimitivesEXT[t].gl_PrimitiveID =
                  int((meshlet.object << 8) | triangle)

vis.frag: out uint id; main: id = uint(gl_PrimitiveID) + 1

LoadShaders: meshCode_ = LoadShaderCode(ShaderPath("Shaders/scene.mesh"))

MakeDevice, before CreateDevice:
    features.RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
            .Require(meshShader).Require(geometryShader)
    if NeedsMaintenance4(meshCode_->spirv): Require(maintenance4)

MakeFirstPass:
    depth_ = ImageBuilder: target's size, D32_SFLOAT, DEPTH_STENCIL
    stages_ = mesh and fragment; ValidateMeshStages(stages_): none
    Functions().Require("vkCmdDrawMeshTasksEXT")
    limits = QueryMeshSupport(Device().PhysicalHandle()).limits
    below 96 vertices, 32 triangles or 92 groups: NotSupported
    first_ = GraphicsPipelineBuilder: meshCode_, vis.frag,
             cull Back, front CounterClockwise, colour R32_UINT,
             depth D32_SFLOAT, test LESS, write, sceneLayout_,
             push constants: PushConstantStages(stages_), a mat4

RecordFirstPass, new:
    TransitionImage(depth: UNDEFINED -> DEPTH_ATTACHMENT)
    the rendering also has depth: CLEAR to 1.0, DONT_CARE
    inside it: first_->Bind(cb); viewport and scissor of the target
               bind sceneSet_ as set 0; push viewProjection_
               Functions().vkCmdDrawMeshTasksEXT(cb, meshletCount_, 1, 1)

@mine

@seen The scene, in the [[ids]]' own colours: every triangle a colour of its own. The table is two large triangles; each marble is 210 small ones. The checks on objects still fail: they read the finished colours.

## Step 12 · The rebuild: from an id to a lit surface {think}

@job
`Shaders/resolve.frag` in a second form, and `Marbles.cpp` again. The second pass stops showing the [[ids]] and starts
using them: for each pixel it takes the object and the triangle out of the [[id]], fetches the triangle's three corners
from the scene's buffers, puts them on the screen where the first pass put them, finds where the pixel lies among
them, corrects that for perspective, and from the corners' normals works out the pixel's own, which it lights. Every
object is one colour for now, clay. The pipeline gets the scene's set and the camera's matrix. Inputs: the [[ids]],
Step 10's set and matrix. Result: the table and its marbles in lit clay.

@idea
1. **Two numbers out of one.** The [[id]] less 1 is what the mesh shader wrote: shifted right by 8, the object;
   masked with 255, the triangle of the buffers. 0 is tested first: 0 less 1, unsigned, is 4294967295, and that
   shifted right by 8 is object 16777215, far outside a buffer of 14 objects.
2. **The corners, from the scene's own buffers.** The triangle's three indices, and through them three vertices: the
   very vertices the mesh shader drew it from. The visibility buffer stored nothing about them; everything is looked
   up again.
3. **Where the first pass put them.** Each corner goes through the same matrix, the camera's times the object's,
   written as the same expression as in `scene.mesh`. Its x and y over its w run from -1 to 1 across the screen;
   times 0.5, plus 0.5, times the target's size, they are in pixels, the unit `gl_FragCoord.xy` counts in. The size
   is asked of the [[ids]] themselves, `textureSize`: the rebuild stays right at any size.
4. **Three weights.** The pixel's centre is some amount of each corner: three weights that add up to 1. With the two
   edges from corner 0 and the pixel's offset from it, each of two weights is one 2D cross product over the cross
   product of the edges, and the first is what is left of 1.
5. **Corrected for perspective.** Those weights are right for the screen, and the [[surface]] is foreshortened: each is
   divided by its corner's w, and the three by their sum (Step 2). The table shows it most: its two triangles run
   from under the camera to the far edge.
6. **What the corners carry.** The weights times the three normals give the pixel's normal in the mesh's own space;
   the upper 3 by 3 of the object's matrix turns it to the world (a marble is scaled the same along every axis, so
   that part of the matrix does for normals too), and it is made of length 1 again. Step 13 does the same with the
   texture coordinates.
7. **The light.** The README's `Shade`: a diffuse term, and a glint.
8. **One set, two numbers.** The scene's set is the first pass's set 0. In the second pass's pipeline it is set 1,
   after the [[ids]]: a set is bound at the number its [[layout]] has in the pipeline that uses it, and each shader's
   `set =` says its own pipeline's number.

@figure rebuild

@plan
1. `Shaders/resolve.frag`: the README's structs `Vertex` and `Object`; at set 1, bindings 0, 1 and 2, the vertices,
   the indices and the objects, as the README declares them; the push block; the README's `kLight`, `kHalf` and
   `Shade`; a constant `kClay`, a `vec3` of `0.80`, `0.76` and `0.70`. `IdColour` goes.
2. A function `Cross2` of two `vec2`, a and b: a's x times b's y, less b's x times a's y.
3. `main`: the size, `textureSize()` of the [[ids]] at level 0; the colour starts as `kNight`; the rest only if the
   [[id]] is not `0u`.
4. The [[id]] less `1u`; the triangle, that masked with `255u`; the object, `objects` at that shifted right by 8; the
   matrix, the camera's times the object's `model`.
5. For each corner k: the vertex, `vertices` at `indices` at 3 times the triangle plus k; its clip position, the
   matrix times its position with w `1.0`; its place on the screen, the clip position's x and y over its w, times
   `0.5`, plus `0.5`, times the size.
6. The edges from corner 0 to corners 1 and 2; the offset from corner 0 to `gl_FragCoord.xy`; the second weight,
   `Cross2()` of the offset and the second edge over `Cross2()` of the two edges; the third, `Cross2()` of the first
   edge and the offset over the same; the first, 1 less both.
7. Divide each weight by its corner's clip w; divide the three by their sum.
8. The normal: the weights times the three corners' normals, added. The colour: `Shade()` of `kClay` and the normal
   multiplied by `mat3()` of the object's `model`, normalized.
9. The output: the colour with alpha `1.0`.
10. `Marbles.cpp`, `MakeResolve`: after `idLayout_`, `AddDescriptorSetLayout()` of `sceneLayout_`; and
    `AddPushConstantRange()` of one `glm::mat4` for the fragment stage.
11. `ExecuteIteration`: bind two sets from set 0, `idSet_` and `sceneSet_`; push `viewProjection_` for the fragment
    stage.

@rules
0 is the night, tested before anything is read for it | an [[id]] of 0, less 1, names object 16777215. Measured in the finished app, no test: the app crashes, and stage 4 stops on exit code 139 (run a19).
the object is the [[id]] less 1 shifted right by 8, the triangle the [[id]] less 1 masked with 255 | what `scene.mesh` wrote. Measured, shifted by 16: every pixel is taken for the table, object 0, and rebuilt with its matrix and material; "A marble wears its own material" fails (run a12).
the 1 is taken off | measured, left on: every pixel is rebuilt from the triangle after its own. On the table that is the same plane once and then a triangle of the sphere; on a marble it is a neighbouring facet, and the weights fall outside it: "The 1 is taken off: the table's second triangle" fails, and "A marble's pixel is rebuilt from its own triangle" (run a03).
each corner through the camera's matrix times the object's `model`, as in `scene.mesh` | the corners must land where the first pass put them, or the pixel is placed in another triangle, or in none. Measured, the object's matrix left out here: the table, whose matrix changes nothing, is right, and every marble's texture is scrambled; 7 of 12 pass (run a11).
the corners on the screen: x and y over w, times 0.5, plus 0.5, times the [[ids]]' size | `gl_FragCoord.xy` counts in pixels from the top left, at the pixel's centre; the clip position runs from -1 to 1 after the divide.
the three weights divided by their corners' clip w, then by their sum | Step 2. Measured, not corrected: the table's boards stretch towards the camera, and "The weights are corrected for perspective" fails (run a01).
the normal: the weights times the corners' normals, through `mat3` of the object's `model`, normalized; the light, the README's `Shade` | every lit colour the checks read. Checked only by reading it: no run here changed the light alone.
the second pipeline's [[layouts]]: the [[ids]]' as set 0, the scene's as set 1; push constants of one `mat4` for the fragment stage | `resolve.frag` declares the [[ids]] at set 0 and the scene's buffers at set 1: a pipeline's [[layouts]] are in the order of its shaders' sets.

@checks Every check on an object reads a colour its material gives, and the objects are clay until Step 13.

@hint
GLSL's `cross` is for `vec3` only; on two `vec2` it does not compile, hence `Cross2`. A `Vertex` is eight floats:
`vec3(v.nx, v.ny, v.nz)` is its normal. `mat3(m)` of a `mat4` is its upper 3 by 3. An array of structs, `Vertex
corner[3]`, with a `vec4 clip[3]` and a `vec2 screen[3]` beside it, keeps the three corners' values together. The
trap: the weights are divided by `clip[k].w`, the w before the divide, not by anything of `screen[k]`.

@pseudo
resolve.frag: main:
    pixel = ivec2(gl_FragCoord.xy); size = textureSize(ids, 0)
    id = texelFetch(ids, pixel, 0).r
    shaded = kNight
    if id != 0:
        packed = id - 1; triangle = packed & 255
        object = objects[packed >> 8]
        toClip = camera.viewProjection * object.model
        for k in 0, 1, 2:
            corner[k] = vertices[indices[3 * triangle + k]]
            clip[k]   = toClip * (corner[k].px, .py, .pz, 1)
            screen[k] = (clip[k].xy / clip[k].w * 0.5 + 0.5) * size
        e1 = screen[1] - screen[0]; e2 = screen[2] - screen[0]
        d  = gl_FragCoord.xy - screen[0]
        den = Cross2(e1, e2)
        b1 = Cross2(d, e2) / den; b2 = Cross2(e1, d) / den
        w = (1 - b1 - b2, b1, b2) / (clip[0].w, clip[1].w, clip[2].w)
        w = w / (w.x + w.y + w.z)
        n = w.x * corner[0]'s normal + w.y * corner[1]'s
          + w.z * corner[2]'s
        shaded = Shade(kClay, normalize(mat3(object.model) * n))
    colour = (shaded, 1)

MakeResolve: ... idLayout_, sceneLayout_,
             push constants: FRAGMENT, a mat4

ExecuteIteration, in the second rendering:
    bind sets 0 and 1: idSet_, sceneSet_
    push viewProjection_, FRAGMENT

@mine

@seen The same shapes in lit clay: every pixel has found its triangle, its place in it, and its normal. The checks on objects still read colours the materials give.

## Step 13 · The materials: every texture in one table {think}

@job
`Marbles.hpp` and `Marbles.cpp` again, and `Shaders/resolve.frag` in a third form. A new step of `Setup`,
`"materials"`, before `"scene"`: it paints the README's seven textures, fills an image with each, and puts them all in
one descriptor set, a table, at places it is handed by an allocator; `AddTexture` does one texture. The objects get the
places of their materials, `MakeDevice` asks for what such a table needs, and the second pass reads the pixel's texture
coordinate off the corners and samples the object's own texture. Inputs: the README's painter. Result: the wooden
table and thirteen marbles in their colours. A table that is full, an image or a set that cannot be made: an error
from `Setup`.

@idea
1. **One table, one number an object.** A set per material would mean a bind per object, and the second pass draws
   one triangle for the whole screen: it cannot bind anything per object. Every texture goes into one array, and an
   object carries a place in it ([Lesson 41](lesson:41#step-1), Step 1; [Lesson 42](lesson:42#step-1), Step 1). The
   shader finds its object from the [[id]], and its texture from the object.
2. **Not `BindlessTable` itself.** Lesson 42's `Create` first asks whether the device was made with
   `DeviceBuilder::SetDescriptorIndexing`, a switch of the engine's device builder that the framework's
   `DeviceFeatureSet` does not set, and refuses: measured, `FeatureUnsupported`, "a bindless table needs descriptor
   indexing: DeviceBuilder::SetDescriptorIndexing(true)". So the app makes the same set from the same parts, which
   are all yours already.
3. **The binding's four flags.** One binding, an array of 16 combined image samplers, with
   `RequiredBindingFlags()` ([Lesson 42](lesson:42#step-8), Step 8): places nobody has written, writes while the set
   is in use, a size chosen when the set is made (its Step 2 says which flag is for which). The [[layout]] and the
   pool each carry their update-after-bind flag, and `Allocate` is given the count
   ([Lesson 42](lesson:42#step-9), Step 9).
4. **Six features.** `runtimeDescriptorArray`, for an array the shader declares with no size;
   `shaderSampledImageArrayNonUniformIndexing`, for an index that differs from pixel to pixel; and one for each use
   the flags allow: `descriptorBindingPartiallyBound`, `descriptorBindingSampledImageUpdateAfterBind`,
   `descriptorBindingUpdateUnusedWhilePending`, `descriptorBindingVariableDescriptorCount`.
5. **A texture, made the usual way.** The painter's texels go into a staging buffer, `HostBuffer`; an image with
   sampled and transfer-destination usage; one `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) [[moves]]
   it to `TRANSFER_DST_OPTIMAL`, copies, and [[moves]] it to `SHADER_READ_ONLY_OPTIMAL`, the layout its descriptor
   names. The copy's region comes from `Resources::MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11):
   given an image's description and a level, it returns the `VkBufferImageCopy` of that whole level, to or from a
   tightly packed buffer. The description is the one the image was built from: the builder's `Desc`.
6. **A place is the allocator's to give.** `BindlessIndexAllocator::Acquire` ([Lesson 41](lesson:41#step-9), Step 9)
   hands out the next free place; the descriptor is written there, with `WriteImage`'s last argument. The missing
   material goes in first and gets place 0: an object whose material was never set, 0, shows magenta squares
   instead of something that might pass for right. So material k is at place k + 1, and the objects must be given
   places, not numbers.
7. **The level, asked for.** The shader samples with `textureLod` at level 0. `texture` would work the level out from
   how fast the coordinate changes between neighbouring pixels, and in a full-screen pass a neighbour can be another
   triangle of another object: Lesson 96 rebuilds that rate from the triangle. These textures have one level, so
   nothing could go wrong here, and stage 3 asks for it all the same.
8. **An index that differs from pixel to pixel.** `materials[nonuniformEXT(object.material)]`: the qualifier (the
   extension `GL_EXT_nonuniform_qualifier`) tells the compiler the index is not the same for every pixel of the draw.

@plan
1. `Marbles.hpp`: a public constant `kTableCapacity`, `16u`; `MakeMaterials`, and `AddTexture`, which takes a material
   and returns a `Result` of a `uint32_t`; the members `textures_` (a vector of images), `textureSampler_`,
   `tableLayout_`, `tableSets_`, `tableSet_`, `slots_` (a `BindlessIndexAllocator` of `kTableCapacity` places and 1
   frame in flight) and `materialSlots_` (a vector of `uint32_t`).
2. `Marbles.cpp`: the README's painter and its constants.
3. `MakeDevice`: `Require()` of the six members of `VkPhysicalDeviceVulkan12Features` the README lists.
4. `MakeMaterials`: a sampler with `SamplerBuilder`, as it makes it. The table's [[layout]]: binding 0,
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, fragment stage, a count of `kTableCapacity`; `SetBindingFlags()` of
   `Descriptors::RequiredBindingFlags()`; `AddFlags()` of
   `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`.
5. A second allocator, `tableSets_`: 1 set a pool, `kTableCapacity` combined image samplers a set, `AddFlags()` of
   `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`. Allocate `tableSet_` from the [[layout]] with the count
   `kTableCapacity`.
6. `AddTexture()` of `kMissing`, its place not kept; then of each material from 0 to 5, its place appended to
   `materialSlots_`. Log the README's line.
7. `AddTexture`: `PaintMaterial()`; an image with `ImageBuilder`, 64 by 64, `VK_FORMAT_R8G8B8A8_UNORM`, the usages
   `VK_IMAGE_USAGE_SAMPLED_BIT` and `VK_IMAGE_USAGE_TRANSFER_DST_BIT`; a staging buffer, `HostBuffer()` of the texels
   with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`.
8. In one `Commands::ImmediateSubmit()` with `SetupPool()`: the image from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdCopyBufferToImage()` with the region
   `Resources::MakeBufferImageCopy()` gives for the builder's description, level 0; the image to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
9. `Acquire()` a place from `slots_`; none left is an `Error` of `ErrorCode::OutOfMemory`. `WriteImage()` at binding
   0 the image's view, the sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, as a combined image sampler, at
   that array element; `Update()` of `tableSet_`. Keep the image in `textures_`; return the place.
10. `MakeScene`: an object's material is `materialSlots_` at the number it was given. `Setup`: `"materials"` before
    `"scene"`.
11. `MakeResolve`: a third `AddDescriptorSetLayout()`, of `tableLayout_`. `ExecuteIteration`: bind three sets,
    `idSet_`, `sceneSet_` and `tableSet_`.
12. `Shaders/resolve.frag`: require `GL_EXT_nonuniform_qualifier`; at set 2, binding 0, `materials`, an array of
    `sampler2D` with no size. `kClay` goes.
13. In `main`: the texture coordinate, the weights times the three corners' u and v, added. The albedo: the first
    three components of `textureLod()` of `materials` at `nonuniformEXT()` of the object's `material`, at the
    coordinate times the object's `uvScale`, level `0.0`. `Shade()` takes the albedo in place of the clay.

@rules
the table's binding: 16 combined image samplers, fragment stage, with `RequiredBindingFlags()`; the [[layout]] with `UPDATE_AFTER_BIND_POOL`; a pool with `UPDATE_AFTER_BIND`; the set allocated with a count of 16 | Lesson 42's table. Measured, the pool without its flag: "pSetLayouts[0] was created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT but the descriptorPool was created with VkDescriptorPoolCreateFlags(0)" (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`), stage 4 (run a37). Measured, the binding without its four flags: nothing changed here, and the layer said nothing (run a31): nine of the sixteen places are never written, which only `PARTIALLY_BOUND` allows, and [Lesson 42](lesson:42#step-3), Step 3, measured how little of that a layer can see. Checked only by reading it.
the device made with the six features | each is a rule of Vulkan's. Measured, two of them left out in turn, and stage 4 stops both times at the shader's module: "SPIR-V Capability RuntimeDescriptorArray was declared" (run a32) and "SPIR-V Capability SampledImageArrayNonUniformIndexing was declared" (run a33), both `VUID-VkShaderModuleCreateInfo-pCode-08740`. The other four are checked only by reading them.
not Lesson 42's `BindlessTable::Create` | measured on the framework's device: "FeatureUnsupported: a bindless table needs descriptor indexing: DeviceBuilder::SetDescriptorIndexing(true)", `Setup` fails, and stage 4 stops on exit code 1 (run a40).
a texture's place is what `Acquire` returned, and its descriptor is written at that array element | measured, every texture written at place 0: places 1 to 6 are never written, the shader reads them, and the app crashes: stage 4, exit code 139 (run a38). A table of 4 places for 7 textures: `Acquire` returns nothing for the fifth, and `Setup` fails with "the table of 4 textures is full" (run a36).
the missing material first, at place 0; an object's `material` is its material's place, `materialSlots_` at its number | the checks "A marble wears its own material" and "The table wears the wood, many times over". Measured, the objects given numbers, not places: the table shows the missing material's magenta squares and every marble its neighbour's texture; 1 of 12 passes (run a30).
each texture left in `SHADER_READ_ONLY_OPTIMAL`, the layout its descriptor names | `VUID-vkCmdDraw-imageLayout-00344`, the rule run a07 broke for the [[ids]]. Measured, the textures left in `TRANSFER_DST_OPTIMAL`: the picture is the same and the layer says nothing (run a35). Checked only by reading it.
the material sampled with `textureLod`, level 0 | stage 3's check "Nothing is sampled at a level the GPU works out". Measured, `texture`: stage 3 stops, before the app is run, so no picture was drawn to compare (run a17).
the index into `materials` qualified `nonuniformEXT` | the index differs from pixel to pixel within one draw. Measured, without it: 3546 pixels changed, along the objects' edges, where neighbouring pixels belong to objects of different materials: each took a neighbour's texture. One of them is the pixel the check "An object is outlined on every side" reads, just inside a marble: the table's wood, darkened, where the marble's red is due, and that check fails (run a34).
the texture coordinate: the weights times the corners' u and v, times the object's `uvScale` | the table's `uvScale` is 5.5, a marble's 1. Measured, `uvScale` left out: the table is two boards by two, and "The table wears the wood, many times over" fails (run a39).

@checks

@hint
`AddBinding`'s fourth argument is the count; `SetBindingFlags` is for the binding added last. `Allocate` has a second
form that takes the count for a binding of variable size. `WriteImage`'s fifth argument is the descriptor's type and
its sixth the array element. `std::move(result).Value()` moves an image out of its `Result` into the vector. A member
of a class type with no default constructor is initialised where it is declared: `slots_{kTableCapacity, 1u}`. The
trap: `MakeScene` runs after `MakeMaterials` now, and reads `materialSlots_`; in the other order the vector is empty.

@pseudo
MakeDevice, before CreateDevice:
    features.Require(runtimeDescriptorArray)
            .Require(shaderSampledImageArrayNonUniformIndexing)
            .Require(descriptorBindingPartiallyBound)
            .Require(descriptorBindingSampledImageUpdateAfterBind)
            .Require(descriptorBindingUpdateUnusedWhilePending)
            .Require(descriptorBindingVariableDescriptorCount)

MakeMaterials:
    textureSampler_ = SamplerBuilder, its defaults
    tableLayout_ = 0: COMBINED_IMAGE_SAMPLER, FRAGMENT, count 16
                   SetBindingFlags(RequiredBindingFlags())
                   AddFlags(UPDATE_AFTER_BIND_POOL)
    tableSets_ = DescriptorAllocatorBuilder: 1 set a pool,
                 16 COMBINED_IMAGE_SAMPLER a set,
                 AddFlags(UPDATE_AFTER_BIND)
    tableSet_ = tableSets_->Allocate(*tableLayout_, 16)
    AddTexture(kMissing)                               // place 0
    for material in 0 .. 5:
        materialSlots_ += AddTexture(material)
    log "6 materials and the missing one in a table of 16"

AddTexture(material):
    texels = PaintMaterial(material)
    texture = ImageBuilder: 64 x 64, R8G8B8A8_UNORM,
              SAMPLED | TRANSFER_DST
    staging = HostBuffer(texels, TRANSFER_SRC)
    ImmediateSubmit(SetupPool()):
        TransitionImage(UNDEFINED -> TRANSFER_DST)
        vkCmdCopyBufferToImage(staging, texture, TRANSFER_DST,
                               MakeBufferImageCopy(desc, 0, 0, 1))
        TransitionImage(TRANSFER_DST -> SHADER_READ_ONLY)
    slot = slots_.Acquire(); none: Error(OutOfMemory, "... is full")
    DescriptorWriter: WriteImage(0, view, textureSampler_,
        SHADER_READ_ONLY, COMBINED_IMAGE_SAMPLER, slot)
        Update(Device(), tableSet_)
    textures_ += texture; return slot

MakeScene: objects += {model, materialSlots_[material], uvScale}

resolve.frag: set 2, binding 0: sampler2D materials[]
    uv = w.x * corner[0]'s (u, v) + w.y * corner[1]'s
       + w.z * corner[2]'s
    albedo = textureLod(materials[nonuniformEXT(object.material)],
                        uv * object.uvScale, 0).rgb
    shaded = Shade(albedo, normalize(mat3(object.model) * n))

@mine

@seen Wood and marbles. One check is left: there is no outline yet.

## Step 14 · The outline: what only the ids know {quick}

@job
`Shaders/resolve.frag`, finished. After a pixel has its colour, the second pass looks at four of its neighbours'
[[ids]], two pixels away each way; where one of them belongs to another object, the pixel is on an edge of its
object, and its colour is darkened to a quarter. Inputs: the [[ids]]. Result: the finished picture, each marble and
the table's far edge drawn round in a dark line four pixels wide.

@idea
1. **Something a picture cannot give back.** Where one marble ends and the next begins is not in the colours: two
   marbles of one material, one in front of the other, are the same colour on both sides of the edge. It is in the
   [[ids]]: the object changes. A frame shaded in one pass, with no [[ids]], has no way to draw this line.
2. **The object of an [[id]].** Its upper 24 bits, once the 1 is off. "Nothing here", 0, is given a number no object
   has, so that the table's far edge, against the night, is an edge like any other.
3. **Two pixels away, each way.** Right, left, below, above. A pixel is marked when any of the four differs from its
   own object, so the line is two pixels wide on each side of an edge.
4. **Inside the target.** A place two pixels past the picture's edge has no texel, and what a read of it returns is
   not defined. Each place is clamped into the target first: at the picture's edge a pixel is then compared with
   itself, or with a nearer neighbour, and no line runs along the frame.

@plan
1. `Shaders/resolve.frag`: a constant `kNoObject`, `0xffffffffu`; a function `ObjectOf` of an [[id]]: `kNoObject` if it
   is `0u`, else the [[id]] less `1u`, shifted right by 8.
2. `main`, in place of the last line: an array of the four offsets, (2, 0), (-2, 0), (0, 2) and (0, -2); the pixel's
   own object, `ObjectOf()` of its [[id]].
3. For each offset: the place, the pixel plus the offset, clamped with `clamp()` between zero and the size less 1, on both axes; if
   `ObjectOf()` of `texelFetch()` of the [[ids]] there, at level 0, is not the pixel's own object, the pixel is on an
   edge.
4. The output: the colour times `0.25` on an edge, as it is elsewhere; alpha `1.0`.

@rules
the object of an [[id]]: `kNoObject` for 0, else the [[id]] less 1 shifted right by 8 | objects are compared, not whole [[ids]], and "nothing here" is an object of its own, so the table's far edge is outlined against the night.
four places: 2 right, 2 left, 2 below, 2 above; any that differs marks the pixel | the check "An object is outlined on every side" reads a pixel just inside a marble's left edge. Measured, Step 13's state, no outline: it fails (run a13). Measured, only the place to the right compared: a pixel inside a left edge has the same object to its right, and the check fails again (run a18).
each place clamped into the target | a read past the image's edge is not allowed at all: "Applications must not execute operations that would access out of bounds memory [[locations]] unless some form of bounds checking is enabled or behavior is otherwise explicitly defined" (the specification, Vulkan-Docs 1.4.357, "Shader Out-of-Bounds Memory Access", where its "Image Reads" sends a coordinate that is out of bounds). Measured, no clamp: every object that reaches the picture's edge got an outline along it, so the read past the edge returned something other than the pixel's own object, and "No outline runs along the picture's edge" fails (run a14). [Lesson 94](lesson:94#step-2), Step 2 measured what this GPU returns for a `texelFetch` of a texel that is not there: black, every channel 0, and 0 is "nothing here".
a marked pixel's colour times 0.25, alpha 1 | the outline's darkness: the check reads the marble's colour at a quarter.

@checks

@hint
`clamp(v, ivec2(0), size - 1)` clamps both components of an `ivec2` at once. An array constant in GLSL:
`const ivec2 kAround[4] = ivec2[4](ivec2(2, 0), ...)`. A `bool` that starts `false` and is `||`-ed with each
comparison is "any of the four". The trap: comparing whole [[ids]] marks every triangle's edge, a net over each
marble; the outline compares objects.

@pseudo
ObjectOf(id): return id == 0 ? kNoObject : (id - 1) >> 8

main, in place of the last line:
    mine = ObjectOf(id); edge = false
    for offset in (2, 0), (-2, 0), (0, 2), (0, -2):
        there = clamp(pixel + offset, (0, 0), size - 1)
        edge = edge or ObjectOf(texelFetch(ids, there, 0).r) != mine
    colour = (edge ? shaded * 0.25 : shaded, 1)

@mine

@seen

## Step 15 · App B: the app, and a wall {quick}

@job
The three C++ files of App B, in a first form: `main.cpp`, `Picker.hpp` and `Picker.cpp`. The class `Apps::Picker`
makes a device that can draw; each frame, it clears the target to the wall's colour and leaves it in the layout the
framework expects. Its input is the command line; its result, a captured frame of one colour. A device that cannot be
made comes back from `Setup` as an error.

@idea
1. **The same start as App A.** A class in `Apps`, one line of `main`, `RunSteps` with a `"device"` step that calls
   `MakeDevice` (Step 8). `MakeDevice` is a function here too: Step 17 adds the indirect draw's two features to it,
   Step 18 the feature `gl_PrimitiveID` needs.
2. **The wall.** Until Step 16 draws, the frame is the wall's colour, (0.075, 0.085, 0.130), put there by
   `vkCmdClearColorImage` between two `TransitionImage`s, as in Step 8.
3. **Two frames.** `RunApps` runs this app with `--frames 2`, a standard option of the framework's, and checks the
   second frame: from Step 19 on, the second frame shows what the first frame's [[ids]] said. Nothing in the app
   counts frames; `ExecuteIteration` is simply called twice.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Picker.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Picker`.
2. `Picker.hpp`: the class `Picker`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides, and a private `MakeDevice`.
3. `Picker.cpp`: a constant `kWall`, a `VkClearColorValue` of red `0.075f`, green `0.085f`, blue `0.130f`, alpha
   `1.f`. The constructor passes the name `"Picker"` and a one-line brief to `App`.
4. `Setup`: `RunSteps` of one step, `"device"`, which returns `MakeDevice()`. `MakeDevice`: a `DeviceFeatureSet`, its
   `GraphicsOperations()`, then `CreateDevice` given the set, handed over with `std::move`.
5. `ExecuteIteration`: begin the frame's command buffer; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage()` to `kWall`; the target to its `FinalLayout()`;
   end; return what `Submit` returns.

@rules
the class `Apps::Picker`, derived from `FRG::Framework::App`, in `Source/Picker.hpp` and `Source/Picker.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()` | Step 8's two rules: `VUID-vkCmdClearColorImage-imageLayout-01394`, and the layout the framework reads the target from.
one `Submit` a frame | Step 8's rule: a second is refused by `Submit` itself, and none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/show.frag`, which Step 16 writes.

@hint
Step 8, with other names and another colour. The trap is the same: the feature set is handed to `CreateDevice` with `std::move`.

@pseudo
main(argc, argv): return Run<Apps::Picker>(argc, argv)

Picker(): App("Picker", "A wall of toys and one picked pixel ...")

Setup: return RunSteps("Setup", { "device": return MakeDevice() })

MakeDevice:
    features = DeviceFeatureSet; features.GraphicsOperations()
    return CreateDevice(move(features))

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kWall,
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/show.frag`, Step 16's.

## Step 16 · The ids, and a pass that shows them {think}

@job
`Picker.hpp` and `Picker.cpp` again, and two shaders, new: `Shaders/fullscreen.vert` and `Shaders/show.frag`, in a first
form. `Setup` gets two more steps: `"ids"` makes the target of [[ids]]; `"show"` makes a sampler, the descriptor set
the second pass reads the [[ids]] through, and the second pass's pipeline. Each frame has both passes in place: the
first clears the [[ids]] to 0 and draws nothing yet; the hand-over; the second gives every pixel a colour from its
[[id]]: the wall for 0, and for any other number the toy's colour in the triangle's tone. Result: a picture of wall,
drawn by your second pass. An image, a sampler, a set or a pipeline that cannot be made comes back as it was.

@idea
1. **The same plan as App A's Step 9.** The viewer first: a target of `R32_UINT`, cleared to 0 by a rendering that
   draws nothing; the hand-over to `SHADER_READ_ONLY_OPTIMAL`; a nearest sampler; a set of one combined image sampler;
   one triangle over the screen, with no culling; the target loaded with `DONT_CARE`.
2. **What this [[id]] holds.** The toy in the upper 16 bits, the triangle in the lower 16, and 1 added to the whole
   (the figure). 16 bits each is more than twelve toys and 224 triangles need; what matters is that both passes, and
   Step 19's code on the CPU, agree on it.
3. **A colour for the toy, a tone for the triangle.** `show.frag` takes the 1 off, shifts for the toy, masks for the
   triangle, and multiplies the README's `ToyColour` by its `Tone`: a toy keeps its colour, and each of its triangles
   is a little lighter or darker than its neighbours. The second pass needs nothing but the [[ids]]: no buffer of
   the scene, no matrix.
4. **The attachment helper.** Both renderings fill a `VkRenderingAttachmentInfo` the same way: a view, a layout, a load
   operation, a store operation. The clear value is left at its zeros, which is the 0 the [[ids]] are cleared to.
5. **Room for two sets.** The allocator is made for the two sets this app will have: this one, and Step 17's, one
   storage buffer.

@figure bits

@plan
1. `Shaders/fullscreen.vert`: as App A's (Step 9): version 460, no inputs, the three corners from `gl_VertexIndex`.
2. `Shaders/show.frag`: version 460; at set 0, binding 0, a `usampler2D`, the [[ids]]; the output, a `vec4` at
   location 0; the constant `kWall`; the README's `ToyColour` and `Tone`.
3. Its `main`: the [[id]], the first component of `texelFetch()` of the [[ids]] at the pixel, level 0. The colour is
   `kWall`; if the [[id]] is not `0u`, it is `ToyColour()` of the [[id]] less `1u` shifted right by 16, times
   `Tone()` of the [[id]] less `1u` masked with `0xffffu`. The output: the colour, alpha `1.0`.
4. `Picker.hpp`: `MakeIds`, `MakeShow` and `RecordFirstPass`; the members `ids_`, `idSampler_`, `sets_`, `idLayout_`,
   `idSet_` and `show_`.
5. `Picker.cpp`: the helper `Attachment`: a `VkRenderingAttachmentInfo` from a view, a layout, a load operation and a
   store operation.
6. `MakeIds`: `ImageBuilder`: the target's size, `VK_FORMAT_R32_UINT`, the usages
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`.
7. `MakeShow`: the sampler, nearest both ways; the allocator, 2 sets a pool, 1 combined image sampler and 1 storage
   buffer a set; `idLayout_`, binding 0, a combined image sampler for the fragment stage; `idSet_`, written with the
   [[ids]]' view, the sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
8. Then the pipeline: the two shaders' paths, `SetCullMode()` none, `SetColorFormat()` the target's format,
   `AddDescriptorSetLayout()` of `idLayout_`; into `show_`.
9. `RecordFirstPass`: the [[ids]] from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; a
   rendering over `TargetScissor()`, the [[ids]] loaded with `VK_ATTACHMENT_LOAD_OP_CLEAR` and stored, begun and
   ended; the [[ids]] to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
10. `ExecuteIteration`: `RecordFirstPass()`; then, in place of the clear, the target to
    `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, a rendering with `VK_ATTACHMENT_LOAD_OP_DONT_CARE`, `show_` bound,
    the frame's viewport and scissor, `idSet_` bound as set 0, a draw of 3 vertices; the target to its
    `FinalLayout()`.
11. `Setup`: `"ids"` and `"show"`, after `"device"`.

@rules
the [[ids]]: the target's size, `VK_FORMAT_R32_UINT`, usage colour attachment and sampled; cleared to 0 by the first pass's rendering, and stored | the second pass reads what the first stored, and 0 must mean "no toy": the check "Where no toy is, the wall" reads (256, 20).
after the first pass, the [[ids]] from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` | Step 9's hand-over. Measured in the finished app, the hand-over left out: the layer reports the draw that reads the [[ids]], "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`), and a hazard, "READ_AFTER_WRITE hazard detected"; and a third error at the submission, `vkQueueSubmit2`: "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL", which the layer files under `VUID-vkCmdDraw-None-09600`, a rule whose words are about descriptors: "all image subresources identified by that descriptor must be in the image layout identified when the descriptor was written". The framework counts 3 errors, and stage 4 stops (run b04; run a07 had the first two).
a nearest sampler | measured, the builder's linear one: "VK_FILTER_LINEAR ... but image view's ... format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT" (`VUID-vkCmdDraw-magFilter-04553`), and stage 4 stops (run b05).
the second pipeline with `CullMode::None` | the full-screen triangle is a back face to the builder's default. Measured, the default left: every checked pixel black, 0 of 13 (run b16).
the [[id]] read with `texelFetch`, at the pixel's own texel | stage 3's two checks: "The second pass reads the [[ids]] with texelFetch" looks for `OpImageFetch`, and "An [[id]] is fetched, never sampled" forbids `OpImageSampleImplicitLod`. Measured, the [[id]] read with `texture`: stage 3 stops on the second check, before the app is run, so no picture was drawn to compare (run b12). Measured, the rim's reads (Step 20) made with `texture` as well: no `OpImageFetch` is left in the shader, and both checks fail (run b39).
0 is the wall, tested before the 1 is taken off | measured, no test: the wall is coloured as a toy that does not exist, rgb(220, 220, 220), and "Where no toy is, the wall" fails (run b15).
the toy is the [[id]] less 1 shifted right by 16, the triangle the [[id]] less 1 masked with `0xffff` | the README's [[id]]; Step 18 writes it. The checks of the toys' colours read what this gives, from Step 18 on.

@checks

@hint
Everything here has a twin in Step 9. `(id - 1u) >> 16` is the toy and `(id - 1u) & 0xffffu` the triangle. The trap:
the test for 0 comes before the 1 is taken off.

@pseudo
show.frag: set 0, binding 0: usampler2D ids; out vec4 colour
    main: id = texelFetch(ids, ivec2(gl_FragCoord.xy), 0).r
          shaded = kWall
          if id != 0:
              shaded = ToyColour((id - 1) >> 16) * Tone((id - 1) & 0xffff)
          colour = (shaded, 1)

MakeIds: ids_ = ImageBuilder: target's size, R32_UINT,
                COLOR_ATTACHMENT | SAMPLED

MakeShow:
    idSampler_ = SamplerBuilder: filter Nearest, mipmap Nearest
    sets_ = DescriptorAllocatorBuilder: 2 sets a pool,
            1 COMBINED_IMAGE_SAMPLER and 1 STORAGE_BUFFER a set
    idLayout_ = 0 COMBINED_IMAGE_SAMPLER, FRAGMENT
    idSet_ = sets_->Allocate(*idLayout_)
    write: 0 ids_ view, idSampler_, SHADER_READ_ONLY; Update
    show_ = GraphicsPipelineBuilder: fullscreen.vert, show.frag,
            CullMode::None, the target's format, idLayout_

RecordFirstPass(cb):
    TransitionImage(ids: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(area TargetScissor(), ids: CLEAR, STORE)
    vkCmdEndRendering
    TransitionImage(ids: COLOR_ATTACHMENT -> SHADER_READ_ONLY)

ExecuteIteration, between the begin and the end:
    RecordFirstPass(cb)
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(area frame.Target().Area(),
                        target's view: DONT_CARE, STORE)
        show_->Bind(cb); frame.SetViewportAndScissor(cb)
        vkCmdBindDescriptorSets(GRAPHICS, show_->Layout(), set 0,
                                idSet_)
        vkCmdDraw(cb, 3, 1, 0, 0)
    vkCmdEndRendering
    TransitionImage(target: COLOR_ATTACHMENT -> FinalLayout())

@mine

@seen Every stage runs. The picture is the wall from edge to edge: every [[id]] is 0.

## Step 17 · The toys: one pool, twelve commands {think}

@job
`Picker.hpp` and `Picker.cpp` again: two more steps of `Setup`, and two features. `"toys"` puts the twelve toys'
matrices into a storage buffer with a set of its own, and makes the camera's matrix. `"commands"` puts the die and the
ball into one vertex buffer and one index buffer, the pool; writes one draw command a toy; checks the call that will
read them; and puts the commands into a buffer. `MakeDevice` requires the two features such a call needs. Inputs: the
README's `IsDie` and `ToyModel`. Result: four buffers, a set and a matrix as members, a line in the log, and the
picture still Step 16's. A call the GPU's limits or the device's features do not allow is `NotSupported`.

@idea
1. **One pool, many shapes.** The die's vertices and indices, then the ball's, in one vertex buffer and one index
   buffer ([Lesson 83](lesson:83#step-1), Step 1). The ball's indices stay as `MakeSphere` made them, counted from the
   ball's own first vertex: a command's `vertexOffset` is added to every index it reads, and the ball's is 24, the
   die's vertex count (Lesson 83, Step 3).
2. **A command is five numbers.** `VkDrawIndexedIndirectCommand`: how many indices, how many [[instances]], the first
   index, the vertex offset, the first [[instance]]. A die: 36 indices from index 0, `vertexOffset` 0. A ball: 672
   indices from index 36, `vertexOffset` 24. One [[instance]] each.
3. **The command says which toy.** `firstInstance` is the toy's number. The vertex shader reads it as
   `gl_InstanceIndex` and takes its matrix from the buffer: twelve draws, no push constant between them, no bind
   (Lesson 82, Step 1; Lesson 83's apps did the same with plots and buildings).
4. **Two features.** More than one command in a call needs `multiDrawIndirect`; a `firstInstance` other than 0 needs
   `drawIndirectFirstInstance`. Both are required of the device.
5. **The call, checked before it is recorded.** `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8) is
   given what the call will be given: the buffer's size and usage, the offset, 12 draws, the stride, the command's
   size, and the limits from `QueryIndirectLimits` ([Lesson 82](lesson:82#step-7), Step 7), each feature kept only if
   the device was made with it: the framework's `Features().IsEnabled`. It does not look inside the commands, so the
   app itself refuses a device without `drawIndirectFirstInstance`: the validation layer's default checks cannot see
   a `firstInstance` in a buffer either (Lesson 82, Step 2). Lesson 82's `FirstInstanceViolations` (its Step 9) makes
   exactly this test, but it takes a vector of `VkDrawIndirectCommand`, and these commands are
   `VkDrawIndexedIndirectCommand`: so the app tests the feature itself.
6. **The matrices.** `ToyModel` for each toy, in a storage buffer the vertex stage reads; its set comes from Step
   16's allocator. The camera is one matrix, pushed in Step 18.

@plan
1. `Picker.hpp`: `MakeToys` and `MakeCommands`; the members `models_`, `toyLayout_`, `toySet_`, `viewProjection_`,
   `vertices_`, `indices_`, `commands_` and `drawCount_`.
2. `Picker.cpp`: the constants `kToys`, `12u`, and `kStride`, the size of a `VkDrawIndexedIndirectCommand`; the
   README's `IsDie` and `ToyModel`.
3. `MakeDevice`: `Require()` of `multiDrawIndirect` and of `drawIndirectFirstInstance`, members of
   `VkPhysicalDeviceFeatures`.
4. `MakeToys`: a vector of `ToyModel()` of each toy; `HostBuffer()` of it with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`;
   `toyLayout_`, binding 0, a storage buffer for the vertex stage; `toySet_` from `sets_`, written with the buffer,
   whole, as `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`.
5. `viewProjection_`: `Common::Perspective()` times `Common::LookAt()`, with the README's numbers; the angle goes in
   as radians, through `glm::radians()`.
6. `MakeCommands`: the two meshes, `Common::MakeCube()` of `1.3f` and `Common::MakeSphere()` of `0.85f`, `16u` and
   `8u`. The vertices: the die's, then the ball's, in a `HostBuffer()` with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`. The
   indices: the die's, then the ball's, unchanged, with `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`.
7. One command a toy, in order. A die: the die's index count, 1 [[instance]], first index 0, vertex offset 0, first
   [[instance]] the toy. A ball: the ball's index count, 1 [[instance]], first index the die's index count, vertex
   offset the die's vertex count, first [[instance]] the toy. `drawCount_` is their number.
8. The limits: `Commands::QueryIndirectLimits()` of the GPU; each of its two features kept only if `Features()` says
   `IsEnabled()` for it.
9. `Commands::ValidateIndirectDraw()` of the commands' bytes (the count times `kStride`), the usage
   `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, offset 0, `drawCount_`, `kStride` twice (the stride, and the command's
   size) and the limits. A problem: fail with `NotSupported` and the problem's text. Limits without
   `drawIndirectFirstInstance`: fail with `NotSupported` too.
10. Log the README's line; then the commands in a `HostBuffer()` with that same usage.
11. `Setup`: `"toys"` and `"commands"`, after `"show"`.

@rules
the pool: the die's vertices and indices, then the ball's; a ball's command: 672 indices from index 36, `vertexOffset` 24 | the checks "A ball is drawn from the ball's own vertices" and "Every command is drawn, each toy in its own place" read two balls. Measured in the finished app: a `vertexOffset` of 0, or a `firstIndex` of 0, and both fail (runs b35 and b36).
each command's `firstInstance` is its toy's number | it is the one thing that tells twelve draws apart. Measured, every `firstInstance` 0: twelve toys drawn on top of each other at toy 0's place, and 2 of 13 pass (run b30).
the device made with `multiDrawIndirect` and `drawIndirectFirstInstance` | Lesson 82, Step 1 quotes both rules. Measured, the first left out: `ValidateIndirectDraw` refuses the call, "12 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", and `Setup` fails (run b33). The second left out: the app's own test fails `Setup`, "the commands' firstInstance is not 0, and the device was made without drawIndirectFirstInstance" (run b34). Stage 4 stops on the exit code, 1, both times.
the commands' buffer made with `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, the same usage `ValidateIndirectDraw` is given | measured, the buffer made with another usage than the one checked: the app's check passes, and the layer reports the call, "was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT" (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`): stage 4 (run b37).
the stride is the size of a `VkDrawIndexedIndirectCommand`, 20 bytes | measured, 16, a `VkDrawIndirectCommand`'s: the layer reports "stride 16 is invalid or less than sizeof(VkDrawIndexedIndirectCommand) 20" (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`), stage 4 (run b32). The app's own check did not catch it: it was told 16 was the command's size too.
the matrices in a storage buffer for the vertex stage, `ToyModel` of toys 0 to 11 in order | `toy.vert` reads the matrix at `gl_InstanceIndex` (Step 18), and every toy's pixel the checks read is where its matrix puts it.

@checks Nothing reads the commands until Step 18.

@hint
A `VkDrawIndexedIndirectCommand` can be written with braces, its five fields in order; `vertexOffset` is an
`int32_t`, the others `uint32_t`. `Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect)` asks the
framework what the device was made with. Lesson 83's App B checked its one call the same way. The trap: the usage
given to `ValidateIndirectDraw` and the usage the buffer is made with must be one variable, or the check checks
something else than the buffer.

@pseudo
MakeDevice, before CreateDevice:
    features.Require(multiDrawIndirect)
            .Require(drawIndirectFirstInstance)

MakeToys:
    models = ToyModel(0) .. ToyModel(11)
    models_ = HostBuffer(models, STORAGE_BUFFER)
    toyLayout_ = 0 STORAGE_BUFFER, VERTEX
    toySet_ = sets_->Allocate(*toyLayout_); write models_; Update
    viewProjection_ = Perspective(radians(40), aspect, 0.5, 40)
                    * LookAt((1.6, 0.9, 12.6), (0, -0.25, 0))

MakeCommands:
    die = MakeCube(1.3); ball = MakeSphere(0.85, 16, 8)
    vertices_ = HostBuffer(die's then ball's, VERTEX_BUFFER)
    indices_  = HostBuffer(die's then ball's, INDEX_BUFFER)
    for toy in 0 .. 11:
        commands += IsDie(toy) ? {36, 1, 0, 0, toy}
                               : {672, 1, 36, 24, toy}
    drawCount_ = 12
    limits = QueryIndirectLimits(Device().PhysicalHandle())
    limits.multiDrawIndirect &= IsEnabled(multiDrawIndirect)
    limits.drawIndirectFirstInstance &=
        IsEnabled(drawIndirectFirstInstance)
    usage = INDIRECT_BUFFER
    problems = ValidateIndirectDraw(12 * 20, usage, 0, 12, 20, 20,
                                    limits)
    any, or no drawIndirectFirstInstance: NotSupported
    log "12 draws in one call, 240 bytes of commands"
    commands_ = HostBuffer(commands, usage)

@mine

@seen The same picture and the same checks. From this step on the log has the line `12 draws in one call, 240 bytes of commands`: this step's code writes it. It is quoted from the finished app's run (`reference-b` in `renders/appvariants.out`); this step's own run kept no log.

## Step 18 · The first pass: twelve draws in one call {think}

@job
Two shaders, new, `Shaders/toy.vert` and `Shaders/ids.frag`, and `Picker.hpp` and `Picker.cpp` again: the last step of
`Setup`, `"first pass"`, builds the first pipeline, `MakeDevice` requires `geometryShader`, and the first pass draws:
one call, twelve commands. Each pixel a toy covers gets the toy's number and the triangle's, as one [[id]]. Inputs:
Step 17's buffers, set and matrix. Result: the twelve toys, each in its colour, each triangle in its own tone,
through Step 16's second pass. A shader that does not compile or a pipeline that cannot be made is an error from
`Setup`.

@idea
1. **Which toy.** `gl_InstanceIndex` is the command's `firstInstance`, the toy (Step 17). `toy.vert` takes the toy's
   matrix from the buffer with it, and hands the number on to the fragment shader.
2. **Handed on `flat`.** The number is the same at all three corners of a triangle and must arrive unchanged:
   GLSL refuses an integer input of a fragment shader that is not `flat`. The vertex shader's output is written
   `flat` too, to say what it is, though Vulkan does not ask the two to match.
3. **Which triangle.** Here the rasterizer counts: `gl_PrimitiveID` is the triangle's number in its own draw, and
   each command is a draw of its own, so it starts again at 0 for every toy: 0 to 11 for a die, 0 to 223 for a ball.
   The device needs `geometryShader` for it (Step 1).
4. **One [[id]].** `ids.frag` puts the toy in the upper 16 bits and the triangle in the lower 16, and adds 1: toy 0's
   triangle 0 would otherwise be 0, nothing.
5. **No depth target.** No toy hides another, and each is convex: with its back faces culled, no pixel is covered
   twice. `Common/Shapes.hpp` winds every triangle counter-clockwise seen from outside, so those are the fronts.
6. **The pipeline.** `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-16), Step 16): one vertex binding, 32
   bytes a vertex, and one attribute, the position, three floats at its offset in `Common::Vertex3D`; the normal and
   the texture coordinate are in the buffer and not read. One colour attachment, `R32_UINT`. The toys' [[layout]], and
   push constants of one matrix for the vertex stage.
7. **The call.** The vertex and the index buffer bound, the set, the matrix pushed, and
   `vkCmdDrawIndexedIndirect`: the buffer of commands, from offset 0, twelve of them, 20 bytes apart
   ([Lesson 83](lesson:83#step-20), Step 20, made the same call for a skyline).

@plan
1. `Shaders/toy.vert`: version 460; at set 0, binding 0, a `readonly` `std430` buffer holding an array of `mat4`,
   `models`; a push block of one `mat4`, `viewProjection`; the input, a `vec3` at location 0; the output, at
   location 0, `flat`, a `uint`, `toy`.
2. Its `main`: `toy` is `gl_InstanceIndex` as a `uint`; `gl_Position` is the camera's matrix times `models` at
   `gl_InstanceIndex` times the position with w `1.0`.
3. `Shaders/ids.frag`: version 460; the input `toy`, `flat`, at location 0; the output, a `uint` at location 0.
   `main`: the output is `toy` shifted left by 16, joined with `gl_PrimitiveID` as a `uint`, plus `1u`.
4. `Picker.hpp`: `MakeFirstPass`; the member `first_`. `MakeDevice`: `Require()` of `geometryShader`.
5. `MakeFirstPass`: `AddShader()` of the two files' paths; `AddVertexBinding()` of binding 0, the size of a
   `Common::Vertex3D`; `AddVertexAttribute()` of location 0, binding 0, `VK_FORMAT_R32G32B32_SFLOAT`, the offset of
   `position`; `SetCullMode()` back, `SetFrontFace()` counter-clockwise; `AddColorAttachment()` of
   `VK_FORMAT_R32_UINT`; `AddDescriptorSetLayout()` of `toyLayout_`; `AddPushConstantRange()` of one `glm::mat4`
   for the vertex stage.
6. `RecordFirstPass`, inside the rendering: bind `first_`; set the viewport and the scissor to `TargetViewport()` and
   `TargetScissor()`; bind `toySet_` as set 0; push `viewProjection_` for the vertex stage; `BindAsVertexBuffer()`
   of `vertices_`, `BindAsIndexBuffer()` of `indices_` with `VK_INDEX_TYPE_UINT32`; then
   `vkCmdDrawIndexedIndirect()` of `commands_`' handle, offset 0, `drawCount_`, `kStride`.
7. `Setup`: `"first pass"` last.

@rules
`toy.vert`: the toy is `gl_InstanceIndex`; its matrix is `models` at that number; the number goes out `flat` | Step 17's `firstInstance`. Measured, `flat` left out on both sides: glslang refuses `ids.frag`, "'uint' : must be qualified as flat in", `Setup` fails, and stage 4 stops on the exit code (run b14).
`ids.frag`: the toy shifted left by 16, joined with `gl_PrimitiveID`, plus 1 | the check "An [[id]] is the toy and the triangle, plus 1". Measured, the 1 not added: every pixel is shown as the triangle before its own, and 6 of 13 pass (run b01). The toy shifted by 8: the second pass, which shifts back by 16, finds toy 0 everywhere, and "The toy's tiles read 6: the tile worth 4 is lit" is among the 7 that fail (run b03).
the device made with `geometryShader` | Step 1. Measured without: "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`), stage 4 (run b06).
back faces culled, counter-clockwise fronts; no depth target | the check "A die shows its front faces". Measured, no culling: back faces drawn after a toy's fronts cover them, and 7 of 13 pass (run b07).
the index buffer bound as `VK_INDEX_TYPE_UINT32` | `Common::Mesh` holds 32-bit indices. Measured, bound as 16-bit: each 32-bit index is read as two, its lower half and then its upper half, 0, and 6 of 13 pass (run b38).
one `vkCmdDrawIndexedIndirect`: offset 0, 12 commands, a stride of 20 | "Every command is drawn, each toy in its own place" reads toy 11. Measured, a count of 1: toy 0 alone is drawn, and 3 of 13 pass (run b31).

@checks

@hint
`offsetof(Common::Vertex3D, position)` is the attribute's offset. `(toy << 16) | uint(gl_PrimitiveID)`
joins the two numbers; `gl_PrimitiveID` is an `int`. `Buffer`'s `BindAsVertexBuffer` and `BindAsIndexBuffer`
([Lesson 21](lesson:21#step-26), Step 26) bind it at offset 0. Back faces culled and counter-clockwise fronts are
the pipeline builder's defaults (Lesson 21, Step 12); saying both keeps the reason beside the pipeline. The trap:
`flat` must be on the fragment shader's input; the vertex shader's output carries it only for the reader.

@pseudo
toy.vert: set 0, binding 0: readonly buffer { mat4 models[]; }
          push: mat4 viewProjection; in vec3 inPosition
          flat out uint toy
    main: toy = uint(gl_InstanceIndex)
          gl_Position = viewProjection * models[gl_InstanceIndex]
                      * (inPosition, 1)

ids.frag: flat in uint toy; out uint id
    main: id = ((toy << 16) | uint(gl_PrimitiveID)) + 1

MakeDevice, before CreateDevice: features.Require(geometryShader)

MakeFirstPass:
    first_ = GraphicsPipelineBuilder: toy.vert, ids.frag,
             binding 0: 32 bytes; attribute 0: R32G32B32_SFLOAT at 0,
             cull Back, front CounterClockwise, colour R32_UINT,
             toyLayout_, push constants: VERTEX, a mat4

RecordFirstPass, inside the rendering:
    first_->Bind(cb); viewport and scissor of the target
    bind toySet_ as set 0; push viewProjection_, VERTEX
    vertices_->BindAsVertexBuffer(cb)
    indices_->BindAsIndexBuffer(cb, UINT32)
    vkCmdDrawIndexedIndirect(cb, commands_, 0, drawCount_, kStride)

@mine

@seen Twelve toys, each in its colour, each triangle in its own tone. The checks of what was picked fail: nothing is picked yet.

## Step 19 · The pick: the ids read back {think}

@job
`Picker.hpp` and `Picker.cpp` again, and `Shaders/show.frag` in a second form. The app gets its two options,
`--pick_x` and `--pick_y`, and a function `Pick`: after each frame is submitted, it reads the frame's [[ids]] back to
the CPU, takes the one under the picked pixel, logs what it says, and keeps it. The next frame's second pass is pushed
that [[id]], and shows the picked triangle in white and the rest of its toy tinted towards white. Inputs: the two
options. Result: in the second frame, toy 6, a mirror ball, lighter than the others, with one white triangle under
pixel (306, 258). A picked pixel outside the target is `InvalidArgument`, from `Setup`; a read-back that fails comes
back from `ExecuteIteration` as it was.

@idea
1. **The picture already knows.** "What is under this pixel?" usually means a ray from the camera, tested against
   the scene. Here the first pass has answered it for every pixel at once: the answer is the [[id]] at that pixel.
   Picking is reading one number.
2. **Reading it on the CPU.** `ReadBack` ([Lesson 26](lesson:26#step-26), Step 26) copies an image's texels into a
   buffer the CPU can read, and returns them as bytes: it is told the layout the image is in, [[moves]] it to
   `TRANSFER_SRC_OPTIMAL` for the copy and back, and waits for the GPU. So the [[ids]] need a third usage, transfer
   source, and `ReadBack` is told `SHADER_READ_ONLY_OPTIMAL`, where the frame left them.
3. **After the frame is submitted.** `ReadBack` submits its own commands, with the framework's `SetupPool()`
   ([Lesson 37](lesson:37#step-13), Step 13), a pool of the graphics family: they go to the same queue as the
   frame's. Being submitted later does not by itself make them wait; `ReadBack`'s first barrier does, since on one
   queue it waits for everything submitted before it. So `ReadBack` is called after the frame's `Submit`, and reads
   the [[ids]] that frame drew.
4. **One frame late.** By then the frame's second pass is already recorded. What `Pick` finds can only change the
   next frame: the app keeps it in a member, 0 before the first frame, and pushes it to `show.frag` each frame (the
   figure). That is why `RunApps` looks at the second frame.
5. **Which bytes.** The texels come back row after row from the top, each row the target's width, 4 bytes a texel
   (`ReadBack`'s header). Pixel (x, y) starts at byte 4 times (y times the width, plus x); its four bytes are the
   [[id]], copied out with `memcpy`.
6. **What the shader does with it.** The picked [[id]] names a toy, by the same shift as any [[id]]: every pixel of
   that toy is mixed towards white. And the pixels whose own [[id]] is the picked one, the one triangle, are white.
   A picked [[id]] of 0 names no toy.

@figure pick

@plan
1. `Picker.hpp`: `Pick`, which takes the frame's number; the members `pickX_`, `306u`, `pickY_`, `258u`, and
   `picked_`, `0u`.
2. The constructor: `AddOption()` of `"pick_x"` and of `"pick_y"`, each with a line of help and its member.
3. `MakeIds`: first, if `pickX_` is not below `TargetWidth()` or `pickY_` not below `TargetHeight()`, fail with
   `InvalidArgument` and a text that names the pixel and the target's size. The image's usage: one more,
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`.
4. `MakeShow`: `AddPushConstantRange()` of one `uint32_t` for the fragment stage.
5. `ExecuteIteration`: in the second rendering, push `picked_` for the fragment stage. At the end: if `Submit` failed,
   return its error; else return `Pick()` of the frame's `Index()`.
6. `Pick`: `Resources::ReadBack()` of the [[ids]]: the device, the allocator, `SetupPool()`, the image's handle,
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, `TargetExtent()`, 4 bytes a texel. On failure return it.
7. `memcpy()` the 4 bytes at 4 times (`pickY_` times `TargetWidth()`, plus `pickX_`) into `picked_`. Log the README's
   line for a hit, or for 0.
8. `Shaders/show.frag`: a push block of one `uint`, `picked`; a constant `kNoToy`, `0xffffffffu`; a function `ToyOf` of
   an [[id]]: `kNoToy` if it is `0u`, else the [[id]] less `1u`, shifted right by 16.
9. `main`: the pixel's toy, `ToyOf()` of its [[id]]; the picked toy, `ToyOf()` of `picked`. After the toy's colour: if
   the two toys are the same, `mix()` the colour towards white by `0.45`; if the [[id]] is `picked`, the colour is
   white.

@rules
the [[ids]] made with `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` too | `ReadBack` copies from the image. Measured without: the layer reports `ReadBack`'s own commands, "srcImage ... was created with VK_IMAGE_USAGE_2_SAMPLED_BIT_KHR|VK_IMAGE_USAGE_2_COLOR_ATTACHMENT_BIT_KHR but requires VK_IMAGE_USAGE_2_TRANSFER_SRC_BIT_KHR" (`VUID-vkCmdCopyImageToBuffer-srcImage-00186`), and stage 4 stops (run b21).
`ReadBack` told `SHADER_READ_ONLY_OPTIMAL`, the layout the frame left the [[ids]] in | `ReadBack`'s first barrier starts from the layout it is told. Measured, told `COLOR_ATTACHMENT_OPTIMAL`: at its submission the layer reports that the command buffer "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL", stage 4 (run b20).
`ReadBack` after the frame's `Submit` | it reads what has been submitted. Measured, called before: in the first frame the [[ids]] are still in `UNDEFINED`, "expects VkImage ... to be in layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED", stage 4 (run b25).
4 bytes a texel, given to `ReadBack` | `R32_UINT`. Measured, 1: `ReadBack`'s buffer is a quarter of what the copy writes, "trying to copy 1048576 bytes ... which exceeds the VkBuffer total size of 262144 bytes" (`VUID-vkCmdCopyImageToBuffer-pRegions-00183`), stage 4 (run b26). `Pick` then looks for its texel at byte 529608 of the 262144 that came back, which no rule of C++ defines; that run logged "holds 0: nothing".
the texel at byte 4 times (`pickY_` times the width, plus `pickX_`), all four bytes | the checks "The picked triangle is white" and the four of the tiles. Measured: x and y swapped, the texel is wall, nothing is picked, and 7 of 13 pass (run b22); the place counted in texels and not bytes, the app picks toy 5, triangle 1 (run b23); the rows counted from the bottom, triangle 95 of the same toy, and only the white triangle and the tile worth 1 say so (run b24); one byte copied, 97, toy 0's triangle 96: "A toy that was not picked keeps its colour" fails with four more (run b27).
the picked [[id]] pushed to the next frame's second pass; 0 before the first frame | the checks read the second frame. Checked only by reading it: no run here changed when the [[id]] is pushed.
`show.frag`: a pixel of the picked [[id]]'s toy mixed towards white by 0.45; a pixel whose [[id]] is the picked [[id]], white | "The picked toy is tinted" and "The picked triangle is white". Measured, toys compared for the white as well: the whole toy is white, and "The picked toy is tinted" fails (run b11).
a picked pixel outside the target fails `Setup` | the byte it names is outside what `ReadBack` returns. Measured: `--pick_x 600` ends the run with code 1 and "the picked pixel (600, 258) is outside the 512 x 512 target" (`renders/window.out`).

@checks

@hint
`ReadBack` returns a `Result` of a vector of `std::byte`: `MoveInto` a local vector. `std::memcpy` is how
four bytes become a `uint32_t` without a cast the language frowns on. `size_t{pickY_} * TargetWidth()` does the
multiplication in a type wide enough for any target. The trap: the test `mine == theirs` comes inside "the [[id]] is
not 0": outside it, with nothing picked, the wall and "no toy" would be the same toy.

@pseudo
Picker(): AddOption("pick_x", "...", pickX_)
          AddOption("pick_y", "...", pickY_)

MakeIds, first:
    pickX_ >= TargetWidth() or pickY_ >= TargetHeight():
        InvalidArgument "the picked pixel (x, y) is outside ..."
    usage: COLOR_ATTACHMENT | SAMPLED | TRANSFER_SRC

MakeShow: ... push constants: FRAGMENT, a uint32_t

ExecuteIteration: in the second rendering, push picked_, FRAGMENT
    at the end: submitted = frame.Submit(cb); failed: return it
                return Pick(frame.Index())

Pick(frame):
    texels = ReadBack(Device(), Allocator(), SetupPool(),
                      ids_->Handle(), SHADER_READ_ONLY,
                      TargetExtent(), 4)
    memcpy(&picked_, texels + 4 * (pickY_ * TargetWidth() + pickX_), 4)
    log "frame F: pixel (X, Y) holds I: toy T, triangle N"
        or "... holds 0: nothing"

show.frag: push: uint picked
    ToyOf(id): return id == 0 ? kNoToy : (id - 1) >> 16
    main: mine = ToyOf(id); theirs = ToyOf(pick.picked)
          if id != 0:
              shaded = ToyColour(mine) * Tone((id - 1) & 0xffff)
              if mine == theirs: shaded = mix(shaded, white, 0.45)
              if id == pick.picked: shaded = white

@mine

@seen Toy 6 is lighter than the others, and one of its triangles is white: the log says `frame 0: pixel (306, 258) holds 393313: toy 6, triangle 96` (quoted from the finished app's run, `reference-b` in `renders/appvariants.out`; this step's own run kept no log). The rim and the tiles are Step 20's.

## Step 20 · The rim and the tiles {think}

@job
`Shaders/show.frag`, finished. Two more things are drawn from the picked [[id]]: a rim of gold where the picked toy
ends, and a row of tiles at the bottom of the picture that spell the picked number out, bit by bit: one tile that says
something was picked, four for the toy, eight for the triangle. Inputs: the [[ids]] and the picked [[id]]. Result: the
finished picture: toy 6 rimmed with gold, and the tiles reading picked, 0110, 01100000: toy 6, triangle 96.

@idea
1. **A rim from the [[ids]].** The same test as App A's outline, asked about one toy: a pixel is on the rim when it
   and a texel three pixels away disagree about belonging to the picked toy. Three pixels each way, so the rim is
   three pixels inside the toy and three outside. The places are clamped into the target, for the reason they were
   in Step 14.
2. **Only when something was picked.** With nothing picked there is no toy to rim: the test is skipped, and the wall
   stays the wall.
3. **A number, made visible.** A check reads pixels, and a number in a log is not a pixel. So the shader draws the
   picked number where a check can read it: a tile for each bit, gold for 1 and dark for 0, the highest bit first,
   as a number is written. That makes the read-back checkable to the bit: one tile wrong, and a check says which.
4. **Places and tiles.** The row is cut into places 18 pixels wide; a place's first 14 pixels are its tile, the other
   4 a gap. The pixel's place is its x from the row's start over 18. Place 0 is "picked"; places 2 to 5 the toy's
   four bits; places 7 to 14 the triangle's eight; places 1 and 6 draw nothing, a wider gap between the three groups
   (the figure).
5. **Which bit a tile shows.** For the toy, place 2 is the highest of four bits, bit 3, and place 5 is bit 0: the bit
   is 5 less the place. For the triangle, place 7 is bit 7 and place 14 bit 0: 14 less the place. The number is the
   picked [[id]] less 1, split as ever.
6. **Over everything.** The tiles are drawn last, over wall, toy or rim: they are a display, not part of the scene.

@figure tiles

@plan
1. `Shaders/show.frag`: the constants `kGold`, the README's, and `kDark`, the dark tile's colour.
2. `main`: the size, `textureSize()` of the [[ids]] at level 0.
3. After the toy's colour, and only if the picked toy is not `kNoToy`: for each of the four offsets (3, 0), (-3, 0),
   (0, 3) and (0, -3), the place, the pixel plus the offset clamped with `clamp()` between zero and the size less 1, on both axes; whether
   the texel there belongs to the picked toy, `ToyOf()` of its [[id]] compared with the picked toy; if that differs
   from whether the pixel does, the colour is `kGold`.
4. The tiles: the pixel less (16, 484). Only where its y is from 0 to 13, its x from 0 to less than 15 times 18, and
   its x modulo 18 is below 14: the place is its x over 18; the number, `picked` less `1u`; whether something was
   picked, `picked` not `0u`.
5. Place 0: `kGold` if something was picked, else `kDark`.
6. Places 2 to 5: `kGold` if something was picked and bit 5 less the place of the number shifted right by 16 is 1,
   else `kDark`.
7. Places 7 and above: `kGold` if something was picked and bit 14 less the place of the number masked with `0xffffu`
   is 1, else `kDark`. Places 1 and 6: nothing.

@rules
the rim: gold where a pixel and a texel 3 away, right, left, below or above, disagree about belonging to the picked toy; only when something was picked | the check "The picked toy has a rim of gold" reads (309, 184), on the wall, just above the toy, in the rim's outer three pixels. Measured without the rim and the tiles, Step 19's state: 8 of 13 (run b08).
each place clamped into the target | Step 14's rule. Checked only by reading it: the picked toy is far from the picture's edge, and measured with no clamp the picture is the same, 13 of 13 (run b13).
the tiles: 15 places 18 pixels apart from (16, 484), each tile 14 by 14; place 0 gold when something was picked; places 2 to 5 the toy's bits 3 to 0; places 7 to 14 the triangle's bits 7 to 0 | the four checks of the tiles read places 0, 3, 8 and 14: for toy 6, triangle 96 they are gold, gold, gold and dark. Measured, the lowest bit first: "The triangle's tiles read 96: the tile worth 64 is lit" fails (run b09; toy 6 is 0110, the same both ways).
the number shown is the picked [[id]] less 1 | measured, the 1 left on: 393313 is odd, and "The triangle's tiles read 96: the tile worth 1 is dark" fails (run b10).
with nothing picked, every tile dark | a picked [[id]] of 0, less 1, is every bit set. The first frame is such a frame; `RunApps` checks the second. Checked only by reading it.

@checks

@hint
Bit b of a number n is `(n >> b) & 1u`. `inRow.x / 18` and `inRow.x % 18` are the place and the pixel's position in
it; test `inRow.x >= 0` before either: a pixel left of the row has no place in it, and GLSL does not define `%` of a
negative operand. The shift's amount may be an `int`; `uint(5 - tile)` is a matter of taste. The trap: with nothing picked, `picked` less 1 is 4294967295, every bit set: the tiles must test
"something was picked" first, or the twelve tiles of the number all light up.

@pseudo
main, after the toy's colour:
    if theirs != kNoToy:
        for offset in (3, 0), (-3, 0), (0, 3), (0, -3):
            there = clamp(pixel + offset, (0, 0), size - 1)
            if (ToyOf(texelFetch(ids, there, 0).r) == theirs)
                    != (mine == theirs):
                shaded = kGold
    inRow = pixel - (16, 484)
    if 0 <= inRow.y < 14 and 0 <= inRow.x < 15 * 18
            and inRow.x % 18 < 14:
        tile = inRow.x / 18; packed = pick.picked - 1
        some = pick.picked != 0
        if tile == 0: shaded = some ? kGold : kDark
        else if 2 <= tile < 6:
            bit = ((packed >> 16) >> (5 - tile)) & 1
            shaded = some and bit == 1 ? kGold : kDark
        else if tile >= 7:
            bit = ((packed & 0xffff) >> (14 - tile)) & 1
            shaded = some and bit == 1 ? kGold : kDark
    colour = (shaded, 1)

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 95
RunApps.bat 95
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each
frame, and passed every check of their `expected.spec`, with nothing from the validation layer. The fourth line of
each run is the loader's own (`VK_LOADER_DEBUG=layer`): the validation layer was loaded, from the folder where this
machine keeps its layer 1.4.357. Its reports would go
through the framework's messenger, and be counted as lines of ERROR:

@terminal renders/window.out 1-12

A window does not change how App B picks: the framework hands an app no mouse, so a click cannot choose the pixel,
and the options do, with a window or without. Two more runs of the finished App B, the first picking a pixel of toy 0,
a die, the second a pixel outside the target:

@terminal renders/window.out 13-19

@box At work
A renderer that uses a visibility buffer writes the triangle and the object it belongs to in the one number, a few
bits each, as App A does, and the rebuild reads the object's material and vertices from buffers the whole scene
shares. Its derivatives for texture sampling are rebuilt the same way, from the triangle, since a full-screen pass has
no neighbouring fragments of the same triangle: Lesson 96 does that. And the buffer is the cheapest picker there is:
editors read one pixel of it back under the mouse, a frame late, as App B does.
@end

# Where this shows up next

- [Lesson 96](lesson:96) is deferred texturing.
- [Lesson 97](lesson:97) puts a visibility buffer beside a G-buffer and counts the bytes each writes and reads.
