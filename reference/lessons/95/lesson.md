lesson: 95
title: The visibility buffer
emoji: 🔢
kind: Shader
shape: 4
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 94, about ten minutes. A colleague's memory packer saves more memory than the engine's plan, and
the engine's check finds two pairs of targets in one memory at once. Before you open a hint, say what a target does in
its last pass, and what the next target in its memory does in that same pass.

@fixit 94a

# Before you start

@outcome
Two apps that draw through a visibility buffer, on your framework, and `RunApps` checks both. App A is a table of
marbles. A mesh shader draws every triangle of the scene into a target of [[ids]], one number a pixel. A second pass
rebuilds each pixel from its number: the triangle's corners, the pixel's place among them, the object's texture from a
table of every texture, and the light. Then an outline only the numbers can place. App B is a wall of toys drawn by
one indirect call. It reads the [[ids]] back after each frame and looks up the one under a picked pixel. It shows what
was picked: the triangle, its toy, and the number itself in a row of tiles. Measured first, on the course's GPU: a
floor drawn that way against one drawn in one pass, and the rebuild without its perspective correction. Next, the
number written without its 1, and read without taking it off. Last, the device without the feature the first pass's
shader needs.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One number a pixel {background}

A frame drawn forward shades every fragment that passes the depth test when it is drawn, including those a nearer
triangle drawn later covers. A visibility buffer splits the frame in two passes. The first draws the scene into an
integer target, `r32ui` (one unsigned 32-bit number a pixel). It writes only which triangle covers the pixel:
`gl_PrimitiveID`, the triangle's number in the draw, plus 1, so the cleared 0 means nothing is there. The second pass
covers the screen once and, for each pixel, rebuilds what the rasterizer would have handed a fragment shader.

One pixel, followed through: triangle 5 covers it, so the first pass stores 5 + 1 = 6. The second pass reads 6 there
and takes the 1 off. It fetches triangle 5's three corners from the scene's own buffers, the vertices that indices 15,
16 and 17 name (three indices a triangle, the first at 3 × 5). It projects them as the first pass did, finds where the
pixel lies between them, and shades it. Each pixel is shaded once, and the first pass writes 4 bytes a pixel.

@figure rebuild

## Step 2 · Measured: rebuilt against drawn {background}

A checkered floor in perspective, 16 vertices and 18 triangles, 160 by 120, drawn two ways. Forward, in one pass, the
rasterizer interpolates the floor's coordinates. As a visibility buffer, it is rebuilt with the perspective correction
and without it (`renders/measure95.cpp`, run by `renders/make.py`). Its output is in `renders/make.out`, and the
specification's words for the rule the layer reported in `renders/words.out`:

@terminal renders/make.out 1-8

The rebuild matched the forward frame in all but 8 of its 2772 floor pixels. Each of the 8 is on a checker edge, a
pixel with a neighbour of the other colour in the forward frame. There the floor coordinate is next to a square's
border, and two computations of it, one by the rasterizer and one by hand, can fall on either side. A few on edges is
right; many anywhere is a mistake.

Without the correction, 955 pixels were the wrong colour. The weights found on the screen are a pixel's place between
the vertices as the screen shows them; the floor between them is foreshortened, its far part squeezed. Each weight
divided by its vertex's `w`, and the three made to add up to 1 again, gives the place on the floor: what the
rasterizer does for every value it interpolates.

@figure perspective

## Step 3 · Measured: the 1 left out {background}

The first pass writing `gl_PrimitiveID` itself, and the rebuild taking 1 off as before; then taking nothing off; then
the two pictures against each other:

@terminal renders/make.out 9-16

Triangle 0 wrote 0, which the rebuild takes for nothing: a black hole of 548 pixels at the front left. Every other
pixel rebuilt the triangle before its own. Against case 4's frame, where every other pixel rebuilt its own triangle,
it differed in only 2 pixels. The floor is one flat plane: the weights against the wrong triangle of that plane still
name the right point. A mistake that a flat test hides would show everywhere on a curved mesh.

## Step 4 · Measured: the feature, the last triangle, and a culled screen {background}

The device made without `geometryShader`, then the first pass's shader module and its pipeline made. Every case of
Steps 2 to 4 was measured with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU);
the run's last line, line 27 of `renders/make.out`, names the layer it found. The program's messenger returns
`VK_FALSE`: the layer reports a call, and the call goes on.

@terminal renders/make.out 17-23

The layer reported it twice, both times at `vkCreateShaderModule`: once for the module made alone, and once for the
fragment module the program makes again for its pipeline. `vkCreateGraphicsPipelines` itself was not reported. Both
reports are under the shader module's rule, `pCode-08740`. A fragment shader that reads `gl_PrimitiveID` is compiled
with SPIR-V's `Geometry` capability, though no geometry shader runs anywhere. That capability needs the
`geometryShader` feature, and the device was made without it.

The rebuild that takes nothing off finds, at every pixel, the triangle after its own. Against the forward frame, as in
Step 2:

@terminal renders/make.out 24-26

16 holes: the last triangle, 17, whose next would be 18, past the end of the index buffer. A read past the end of a
buffer is undefined; on this GPU those pixels came out black. The other 7 pixels unlike are on checker edges, as in
Step 2: everywhere else the next triangle, on the same flat floor, still names the right point.

The second pass has a trap of its own. Its one triangle, with corners at (-1, -1), (3, -1) and (-1, 3), goes round the
other way from the one the pipeline builder takes for a front. The builder's default is to cull back faces ([Lesson
21](lesson:21#step-12), Step 12). Measured in this lesson's first app, its second pipeline left at that default:
nothing of the second pass was drawn, and every pixel the checks read was black, rgb(0, 0, 0) (run a05, Step 6).

## Step 5 · Two apps: marbles shaded from their ids, toys picked by theirs {background}

Step 2's floor had 18 triangles of one object, and its rebuild fetched three positions. A scene has many objects, and
what a pixel needs is more than a position. The two apps take the two things a visibility buffer is good at.

**App A, a table of marbles, shaded from the [[ids]].** Thirteen marbles on a wooden table: 14 objects, drawn from two
meshes, a square and one sphere, 212 triangles in the scene's buffers. The first pass is a mesh shader (Lesson 90):
one workgroup for each of 92 meshlets, each a run of up to 32 triangles of one object. An [[id]] here holds two
numbers, the object and the triangle. The second pass takes them apart and fetches the triangle's three corners from
the same buffers the mesh shader read. It rebuilds the pixel's place in the triangle as in Step 2, and from it the
pixel's normal and texture coordinate. The object says which material, a place in one table of every texture (Lesson
42). Then the light. Last, a dark outline wherever the object changes within two pixels: the one thing in the frame
that only the [[ids]] can place. A marble is curved, so the mistakes Step 3's flat floor hid show here.

**App B, a wall of toys, one picked.** Twelve toys, dice and mirror balls, drawn by one indirect call from a pool of
two meshes (Lesson 83). The second pass needs no rebuild: it colours each pixel by its toy and gives each triangle a
tone. Then the app reads the [[ids]] back to the CPU (Lesson 26's `ReadBack`), looks at the one under a picked pixel,
and pushes it to the next frame's second pass. That pass shows the picked triangle in white, its toy tinted and rimmed
with gold, and the number itself in a row of tiles the checks can read. The framework hands an app no mouse: the
picked pixel is two options, `--pick_x` and `--pick_y`.

@figure bits

Both apps run their second pass with the [[ids]] as set 0. In App A the first pass's set, the scene's four buffers,
is bound again in the second pass as set 1: one set, two pipelines, a different number in each.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357. The mistakes are `renders/variants/*.patch`. Every line of what was said is in
`renders/appvariants.out`, with the number of pixels each picture differs in from its app's own. The build steps name
each run where it belongs.

A mistake shows in one of three ways. Stage 3 reads the shader and stops before the app runs. Stage 4 stops when the
run ends badly: `Setup` failed, the app crashed, or the layer reported an error. Stage 5 reads pixels and names the
checks that fail. Your framework's messenger answers the layer with `VK_FALSE` ([Lesson 10](lesson:10) connects it),
so a reported call goes on to the GPU anyway. Such a run can still draw the right picture ({os|a07, a09|a07}), or crash
later at what was reported (a08). Stage 4 stops on the framework's count, "The validation layer reported 2
error(s)". A crash shows as the exit code -1073741819, which is 0xC0000005: an access violation, a read or a write of
memory the program does not own.

Every check fails in at least one run. {os|Three|Five} mistakes change nothing `RunApps` can see here, and the steps that make
those parts say so. They are the table's binding without its flags (a31), a texture left in the layout of its upload
(a35), {os|and |}the rim reading past the target's edge (b13){os||, and the [[ids]]' sampler left linear in each app, which layer 1.4.357 reports and layer 1.4.370 does not (a09, b05)}.

@details Deeper: every run, by lesson
Each check is named by a few words of its title.

- In App A: the night, the first triangle, the perspective, the 1 off, the wood, the marble's material, its own
  triangle, the nearer marble, the last meshlet, a meshlet's own triangles, the outline and the picture's edge.
- In App B: the wall, the colour kept, the front faces, the [[id]] plus 1, every command, the ball's vertices, the
  white triangle, the tint, the rim, the first tile, the toy's tiles, the tile worth 64 and the tile worth 1.

Stage 3's two checks read the shader, not the picture. Runs a13 and b08 are not changes: they are the apps
as they stand one step before the end.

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
| a08 | 95 | the [[ids]] made without `SAMPLED` | stage 4 | a validation error at the descriptor write (`VUID-VkWriteDescriptorSet-descriptorType-00337`), then a crash, exit code -1073741819 |
| a09 | 95 | the [[ids]]' sampler left linear, the builder's default | {os|stage 4|passes, 12 of 12} | {os|a validation error at the draw (`VUID-vkCmdDraw-magFilter-04553`); the picture right|none} |
| a10 | 95 | the first pass without its depth test | stage 5, 11 of 12 | the nearer marble |
| a11 | 95 | the second pass's corners without the object's matrix | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a12 | 95 | the object taken from the upper 16 bits, not 24 | stage 5, 7 of 12 | the marble's material, its own triangle, the nearer marble, the last meshlet, the outline |
| a13 | 95 | Step 13's state: no outline | stage 5, 11 of 12 | the outline |
| a14 | 95 | the outline reads past the edge of the target | stage 5, 11 of 12 | the picture's edge |
| a15 | 95 | the device without `geometryShader` | stage 4 | a validation error at the shader's module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) |
| a16 | 95 | the full-screen triangle over half the screen | stage 5, 7 of 12 | the perspective, the 1 off, its own triangle, the nearer marble, the picture's edge |
| a17 | 95 | the material sampled with `texture`, the level left to the GPU | stage 3, 1 of 2 | "Nothing is sampled at a level the GPU works out" |
| a18 | 95 | the outline looks to the right only | stage 5, 11 of 12 | the outline |
| a19 | 95 | the second pass rebuilds a pixel whose [[id]] is 0 | stage 4 | a crash, exit code -1073741819 |
| a20 | 90 | the launch one workgroup short of the meshlets | stage 5, 11 of 12 | the last meshlet |
| a21 | 90 | every meshlet written as 32 triangles, whatever its count | {os|stage 5, 11 of 12|stage 4} | {os|a meshlet's own triangles|a crash, exit code -11, with no report} |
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
| a38 | 42 | every texture written to place 0 of the table | stage 4 | a crash, exit code -1073741819 |
| a39 | 42 | the texture coordinate without the object's `uvScale` | stage 5, 8 of 12 | the first triangle, the perspective, the wood, a meshlet's own triangles |
| a40 | 42 | Lesson 42's `BindlessTable::Create` called on the app's device | passes, 12 of 12 | none: `Create` accepts the device, which has the six features |
| b01 | 95 | the first pass writes the number itself, without the 1 | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the toy's tiles, the tile worth 64 |
| b02 | 95 | the second pass takes nothing off the [[id]] | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the toy's tiles, the tile worth 64 |
| b03 | 95 | the toy put 8 bits up, read 16 bits up | stage 5, 6 of 13 | all but the wall, the white triangle, the rim, the first tile, the tile worth 64, the tile worth 1 |
| b04 | 95 | no hand-over between the passes | stage 4 | 3 errors: a validation error and a hazard at the second pass's draw (`VUID-vkCmdDraw-imageLayout-00344`), and a third at `ReadBack`'s submission, `vkQueueSubmit2` (filed under {os|`VUID-vkCmdDraw-None-09600`|`VUID-VkImageMemoryBarrier2-oldLayout-01197`}) |
| b05 | 95 | the [[ids]]' sampler left linear, the builder's default | {os|stage 4|passes, 13 of 13} | {os|a validation error at the draw of each of the two frames, 2 in all (`VUID-vkCmdDraw-magFilter-04553`)|none} |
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
| b21 | 26 | the [[ids]] made without `TRANSFER_SRC` | stage 4 | validation errors at `ReadBack`'s barriers and copy (`VUID-VkImageMemoryBarrier2-oldLayout-01212`, `VUID-vkCmdCopyImageToBuffer-srcImage-00186`) |
| b22 | 26 | the texel's place with x and y swapped | stage 5, 7 of 13 | the white triangle, the tint, the rim, the first tile, the toy's tiles, the tile worth 64: nothing picked |
| b23 | 26 | the texel's place counted in texels, not bytes | stage 5, 8 of 13 | the white triangle, the tint, the rim, the tile worth 64, the tile worth 1: toy 5, triangle 1 picked |
| b24 | 26 | the rows counted from the bottom | stage 5, 11 of 13 | the white triangle, the tile worth 1: triangle 95 picked |
| b25 | 26 | the [[ids]] read back before the frame is submitted | stage 4 | a validation error at the submission |
| b26 | 26 | `ReadBack` told a texel is 1 byte | stage 4 | a validation error at the copy {os|of each of the two frames, 2 in all |}(`VUID-vkCmdCopyImageToBuffer-pRegions-00183`){os||, then a crash, exit code -11} |
| b27 | 26 | one byte of the texel copied out, not four | stage 5, 8 of 13 | the colour kept, the white triangle, the tint, the rim, the toy's tiles: toy 0 picked |
| b30 | 83 | every command's `firstInstance` 0 | stage 5, 2 of 13 | all but the wall and the tile worth 1 |
| b31 | 83 | the call draws 1 command | stage 5, 3 of 13 | all but the wall, the colour kept and the tile worth 1 |
| b32 | 83 | a stride of 16 bytes, `VkDrawIndirectCommand`'s | stage 4 | a validation error at the call of each of the two frames, 2 in all (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`) |
| b33 | 83 | the device without `multiDrawIndirect` | stage 4 | `ValidateIndirectDraw` refuses, `Setup` fails, exit code 1 |
| b34 | 83 | the device without `drawIndirectFirstInstance` | stage 4 | the app's own test fails `Setup`, exit code 1 |
| b35 | 83 | the ball's command with a `vertexOffset` of 0 | stage 5, 10 of 13 | every command, the ball's vertices, the tile worth 64 |
| b36 | 83 | the ball's command with a `firstIndex` of 0 | stage 5, 10 of 13 | every command, the ball's vertices, the tint |
| b37 | 83 | the commands' buffer without `INDIRECT_BUFFER` usage | stage 4 | a validation error at the call of each of the two frames, 2 in all (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`) |
| b38 | 83 | the index buffer bound as 16-bit indices | stage 5, 6 of 13 | all but the wall, the white triangle, the first tile, the toy's tiles, the tile worth 64, the tile worth 1 |

The night's check fails only when the second pass draws nothing (a05): its own mistake, a pixel of [[id]] 0 rebuilt,
crashes the app before a check is read (a19).
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/95a/Source/` (new) | `main.cpp`, `Marbles.hpp`, `Marbles.cpp`, `Shaders/scene.mesh`, `Shaders/vis.frag`, `Shaders/fullscreen.vert`, `Shaders/resolve.frag` | 8 to 14 |
| `Apps/95b/Source/` (new) | `main.cpp`, `Picker.hpp`, `Picker.cpp`, `Shaders/toy.vert`, `Shaders/ids.frag`, `Shaders/fullscreen.vert`, `Shaders/show.frag` | 15 to 20 |

Given: each app's `README.md`, the whole assignment. It holds what it draws, its numbers, its options, its checks,
and the declarations that are a contract between a shader and the set the app writes. It also holds blocks of code to
copy, which the checks depend on to the pixel and which this lesson is not about. They are App A's list of marbles
and the painter of its textures, App B's toys, and a few small shader functions. And `expected.spec` (the checks).
Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 90](lesson:90), a mesh shader: `SetMeshOutputsEXT`, three vertices and a triangle written for
  each triangle of a meshlet, and the number of each triangle, which a mesh shader writes itself. It also uses
  [Lesson 42](lesson:42), every texture in one table: the binding's four flags, the device's features, a set whose
  size is chosen when it is made, and an object's material a place in it.
- App B uses [Lesson 26](lesson:26), `ReadBack`: the layout it is told, the usage the image needs, and where a
  texel's bytes are in what it returns. It also uses [Lesson 83](lesson:83), one indirect call for every toy: a pool
  of two meshes, a command's `firstIndex`, `vertexOffset` and `firstInstance`, and the two features.

`RunApps.bat 95` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 95a` runs only App A. Run `RunApps.bat 95a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a frame of night {quick sim=8}

App A's first form runs and clears the target to the night, the colour of the picture wherever no object is. The
colour, as the code will give it:

```
VkClearColorValue night{{0.055f, 0.065f, 0.110f, 1.f}};   // the clear colour: r 0.055, g 0.065, b 0.110, alpha 1
long blue = std::lround(night.float32[2] * 255.f);        // 28: the target keeps a byte, the value times 255, rounded
```

**The contract.** `Setup` makes, in one named step `"device"`, a device that can draw. Each frame clears the whole
target to the night, leaves it in `FinalLayout()`, and submits once.

The night is stored as rgb(14, 17, 28), the colour the check "Where no object is, the night" reads. Make the device
in a function of its own, `MakeDevice`: Steps 11 and 13 add to what it asks.

@details Deeper: the tools, and the frame in order
`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for a queue family that can draw with
`GraphicsOperations()`, and `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) makes the device from it. The
frame starts with the target in `UNDEFINED`. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it
to `TRANSFER_DST_OPTIMAL`, the layout `vkCmdClearColorImage` writes in (`VUID-vkCmdClearColorImage-imageLayout-01394`),
and after the clear to `FinalLayout()`, the layout the framework captures it from.
@end

**Also required.** The class `Apps::Marbles` in `Source/Marbles.hpp` and `Source/Marbles.cpp`; `main.cpp` only runs it
(the README's names). One `Submit` a frame (`Framework/App.hpp`: a second is refused). Both checked only by reading.

**Write** `main.cpp`, `Marbles.hpp` and `Marbles.cpp`.

@details Need a reminder? A move
`std::move(features)` hands the set to `CreateDevice`. A `DeviceFeatureSet` owns its structures and cannot be copied,
so it is made, its setters called, and then it is moved in.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/resolve.frag`,
which Step 9 writes.

## Step 9 · The ids, and a pass that shows them {think sim=9}

Two shaders, new, `Shaders/fullscreen.vert` and `Shaders/resolve.frag` in a first form, and two more steps of `Setup`.
`"ids"` makes the target of [[ids]], a sampler for it and the set the second pass reads it through. `"resolve"` builds
the second pass's pipeline. The second pass comes first, as a viewer: the moment Step 11 draws its first triangles,
they are on the screen. Its triangle's corners, and the [[ids]]' clear value and size:

```
int index = 1;                                                // gl_VertexIndex of the second vertex
glm::vec2 corner{float((index << 1) & 2), float(index & 2)};  // (2, 0): vertex 0 gives (0, 0), vertex 2 (0, 2)
glm::vec2 position = corner * 2.f - 1.f;                      // (3, -1): the three are (-1, -1), (3, -1), (-1, 3)
uint32_t cleared = VkClearValue{}.color.uint32[0];            // 0: a clear value left at its zeros, "nothing here"
size_t bytes = size_t{512} * 512 * sizeof(uint32_t);          // 1048576: the ids of a 512 x 512 target, 4 bytes a pixel
```

**The contract.** `"ids"` makes an `R32_UINT` image of the target's size, a nearest sampler, and one set whose binding 0
holds both; `"resolve"` builds the pipeline of the two shaders. Each frame clears the [[ids]] to 0 in a first rendering,
hands them over, and draws one triangle over the target that gives each pixel a colour from its [[id]].

The sampler is nearest: the builder's default is linear, and this GPU's `R32_UINT` cannot be filtered linearly
(`renders/r32ui.out`).

@details Deeper: the parts, one by one
| The part | What it is | From |
|---|---|---|
| the [[ids]] | `ImageBuilder`: the target's width and height, `VK_FORMAT_R32_UINT` (one unsigned 32-bit number a pixel), usage colour attachment, for the pass that draws into it, and sampled, for the pass that reads it | [Lesson 26](lesson:26#step-19), Step 19; [Lesson 94](lesson:94#step-3), Step 3 |
| the sampler | `SamplerBuilder`, `SetFilter` and `SetMipmapMode` both nearest | [Lesson 26](lesson:26#step-24), Step 24 |
| the set | an allocator with room for 2 sets, each of 1 combined image sampler and 4 storage buffers (this set, and Step 10's); a [[layout]] of binding 0, a combined image sampler for the fragment stage; the set written with the [[ids]]' view, the sampler and `SHADER_READ_ONLY_OPTIMAL` | [Lesson 30](lesson:30#step-18), Steps 18 and 11; [Lesson 31](lesson:31#step-11), Step 11 |
| the first rendering | the [[ids]] from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`; a rendering over `TargetScissor()` with the [[ids]] as its one attachment, `LOAD_OP_CLEAR` and `STORE_OP_STORE`, begun and ended | |
| the hand-over | the [[ids]] from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`, which waits for the first pass's writes | Lesson 94, Step 3 |
| the second rendering | the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`; its view, `LOAD_OP_DONT_CARE` and `STORE_OP_STORE` over the target's `Area()`; the pipeline, the frame's viewport and scissor, the set as set 0, `vkCmdDraw` of 3 vertices; then `FinalLayout()` | |
| the pipeline | `fullscreen.vert` and `resolve.frag`, `CullMode::None`, the target's format, the [[ids]]' [[layout]] | |
@end

A helper of your own, `Attachment`, that fills a `VkRenderingAttachmentInfo` from a view, a layout, a load and a store
operation, and a clear value that is all zeros unless given, serves both renderings. No triangle will write 0 (Step
3), so the 0 the first rendering clears to stays what it means: nothing here. The second rendering does not load the
target: every pixel is written, which rests on the triangle covering the screen. That triangle goes round the way
the builder's default cull mode removes (Step 4), hence no culling.

The two shaders are plumbing. `fullscreen.vert` has no input: the trace's two lines are its `main`, with
`gl_VertexIndex` for `index`, and z 0 and w 1. `resolve.frag` reads its pixel's own texel with `texelFetch`, at
`ivec2(gl_FragCoord.xy)`, level 0: the texel by its address, no filter. From a `usampler2D`, an integer sampler, it
returns unsigned integers, and `.r` is the [[id]]. The colour is the night, `kNight`, for 0, and the README's
`IdColour` of it for any other number: neighbouring numbers get unrelated colours. Stage 3 checks the shader:
"The second pass reads the [[ids]] with texelFetch" looks for `OpImageFetch`, and "Nothing is sampled at a level the
GPU works out" forbids `OpImageSampleImplicitLod`, what `texture` compiles to.

@byhand
Q: The [[ids]] made without `SAMPLED`?
A: The layer reports the descriptor write, "vkUpdateDescriptorSets(): pDescriptorWrites[0].pImageInfo[0].imageView [[references]] an image which was not created with VK_IMAGE_USAGE_SAMPLED_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER." (`VUID-VkWriteDescriptorSet-descriptorType-00337`). The write goes on, the app crashes with exit code -1073741819, and stage 4 stops (run a08).
Q: No hand-over between the passes?
A: The layer reports the second pass's draw: the [[ids]] are used "with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL" where the "previous known layout" is `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` (`VUID-vkCmdDraw-imageLayout-00344`), and a "READ_AFTER_WRITE hazard detected". Stage 4 stops on the 2 errors; the picture is the right one, 0 pixels unlike (run a07). This GPU happened to draw it right: nothing ordered the read after the write.
Q: The sampler left as the builder makes it?
A: {os|The layer|Layer 1.4.370 says nothing, and all 12 checks pass (run a09). Layer 1.4.357, on Windows,} reports the draw, whose sampler "is set to use VK_FILTER_LINEAR with compareEnable is set to VK_FALSE, but image view's (VkImageView 0xa000000000a) format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT in its format features." (`VUID-vkCmdDraw-magFilter-04553`). `texelFetch` filters nothing, yet {os|the|that} layer judges the sampler in the descriptor: stage 4{os| (run a09)|}.
Q: Corners at (-1, -1), (1, -1) and (-1, 1)?
A: Half the screen: the pixels beyond its long edge keep what `DONT_CARE` left them, black here, and 7 of 12 checks pass (run a16).
Q: The second pipeline at the builder's default cull mode?
A: Nothing of the second pass is drawn, every checked pixel is black, 0 of 12 (run a05).
Q: The [[id]] read with `texture`?
A: Stage 3 stops on "Nothing is sampled at a level the GPU works out", before the app runs (run a06).

**Also required.** The set written with `SHADER_READ_ONLY_OPTIMAL`, the layout the hand-over leaves the [[ids]] in:
run a07's report compares the two.

**Write** `fullscreen.vert`, `resolve.frag` in its first form, and the steps `"ids"` and `"resolve"` with
`MakeIds`, `MakeResolve` and a `RecordFirstPass` that takes the command buffer.

@details Need a reminder? An unsigned constant in GLSL
A whole-number constant is an `int` in GLSL; `0u` is the unsigned 0, the type of an [[id]]. GLSL does not convert one
into the other in a comparison, so `id == 0u`.
@end

@nudge
The image is used two ways in every frame. What must its usage list?

@nudge
Which of the pipeline builder's defaults would throw the full-screen triangle away?

@mine

@seen Every stage runs now. The picture is the night from edge to edge: every [[id]] is 0, and your second pass drew
each pixel of it. Only the night's check passes; the others read objects not drawn yet.

## Step 10 · The scene: two meshes, fourteen objects, 92 meshlets {think sim=10}

One more step of `Setup`, `"scene"`, between `"ids"` and `"resolve"`. In it: the table's square and one sphere in one
pair of buffers, the fourteen objects drawn from them, their meshlets, the camera's matrix, and one set of four
buffers. Both
passes read a triangle's corners by number: the first to draw it, the second to rebuild a pixel. So the corners live
in storage buffers, which any shader reads by number, not in a vertex buffer bound to one pipeline (a mesh pipeline
has no vertex input anyway: Lesson 89, Step 1). The scene in numbers:

```
Common::Mesh square = Common::MakePlane(11.f, 1u);       // 4 vertices, 6 indices: 2 triangles
Common::Mesh sphere = Common::MakeSphere(1.f, 15u, 8u);  // 144 vertices, 630 indices: 210 triangles
uint32_t shared = sphere.indices[0] + 4u;                // 5: the sphere's vertex 1, after the square's 4
uint32_t runs = (210u + 32u - 1u) / 32u;                 // 7 meshlets a marble: six of 32, then one of 18
```

A `Mesh` (`Common/Shapes.hpp`) holds vertices, each a position, a normal and a texture coordinate, and indices, three a
triangle, counted from the mesh's own first vertex. The square's 4 vertices go first, so each of the sphere's indices
gets 4 added. Then an index is a place in the one array of vertices, and "triangle t" is the indices 3t, 3t + 1 and
3t + 2, whichever mesh it belongs to. Triangles 0 and 1 are the table, 2 to 211 the sphere.

A marble is not a mesh of its own. It is an **object**: a matrix that puts the one sphere somewhere, at some size,
turned some way, and the number of a material. The table is object 0: the identity matrix, material 0, and a `uvScale`
of 5.5, how many times its texture repeats (Step 13). The marbles are objects 1 to 13, in the README's order, each
matrix a translate, a turn about y, a tilt about x and a scale. An object's triangles are cut into **meshlets**, runs
of 32 at most: a mesh workgroup writes a small, fixed maximum of triangles (Lesson 90, Step 9), and Step 11 draws one
workgroup a meshlet. A meshlet is four numbers: its object, its first triangle in the buffers, its count, and padding.

@figure meshlets

| Meshlet | Object | First triangle | Count |
|---|---|---|---|
| 0 | 0, the table | 0 | 2 |
| 1 | 1, the first marble | 2 | 32 |
| 7 | 1 | 194 | 18 |
| 8 | 2 | 2 | 32 |
| 91 | 13, the last marble | 194 | 18 |

**The contract.** `"scene"` fills four storage buffers: the vertices, the indices, the 14 objects and the 92 meshlets.
It logs "14 objects, 212 triangles in the buffers, 92 meshlets", and makes the camera's matrix and one set of the
four. The set's bindings 0 to 2 are for the mesh and the fragment stage; binding 3, the meshlets, for the mesh stage
alone.

An object is 80 bytes: a `mat4`, 64; a `uint` material and a `float` `uvScale`, 8; and two `uint` of padding. It
is written out on both sides, because in `std430` a struct that holds a `mat4` is padded to a multiple of 16 bytes
anyway. A
`static_assert` beside each struct says 80 and 16: a size that differs reads every object after the first from the
wrong bytes. The camera is `Common::Perspective` times `Common::LookAt` (`Common/Maths.hpp`), with the README's
numbers. Each buffer is a `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) with storage usage; the set comes
from Step 9's allocator, which was given room for it. Every meshlet here is cut by counting: Step 11 writes three
vertices of its own for each triangle, so no vertex is shared. Lesson 91's `BuildMeshlets` (its Step 7) also keeps
to a limit of vertices, for meshlets whose triangles share them.

@byhand
Q: Meshlet 50: which object, which first triangle, how many?
A: Object 8, from triangle 2, 32 triangles. Meshlets 1 to 91 are the marbles', 7 each, and 50 - 1 = 49 = 7 × 7: the first of the eighth marble's.
Q: Every meshlet of an object started at the object's first triangle?
A: Each marble is its first 32 triangles drawn seven times, and its other 178 are not drawn: 7 of 12 (run a27).
Q: The objects in another order?
A: The order is also the order of drawing. The check "The nearer marble hides the farther" reads a place where a marble drawn later stands behind one drawn before (Step 11's depth test). Not run here: checked only by reading.

**Also required.** The log line, at Info, as the README gives it. The angle of the camera, and each turn and tilt, in
radians through `glm::radians`.

**Write** the step `"scene"`, in a function of your own, `MakeScene`, with the structs `Object` and `Meshlet` and the
members the README names.

@details Need a reminder? glm's transforms
`glm::translate(m, v)`, `glm::rotate(m, angle, axis)` and `glm::scale(m, v)` (`glm/gtc/matrix_transform.hpp`) each take
the matrix so far and return it times one more transform. Applied in the order written, the last one is the first
to act on a vertex.
@end

@nudge
The sphere's indices count from its own first vertex. In the shared array, what number does that vertex have?

@nudge
210 triangles in runs of at most 32: how long is the last run, and how does a loop that adds 32 each time find it?

@mine

@seen The same picture and the same checks. From this step on the app's log, `Apps/95a/Output/RunApps/Marbles.log`, has
the line `14 objects, 212 triangles in the buffers, 92 meshlets`: this step's code writes it. It is quoted from the
finished app's run, the first in `renders/appvariants.out`; this step's own run kept no log.

## Step 11 · The first pass: a mesh shader that numbers its triangles {think sim=11}

Two shaders, new, `Shaders/scene.mesh` and `Shaders/vis.frag`, and two more steps of `Setup`: `"shaders"` first, and
`"first pass"` last. Each frame, the first pass now draws: 92 mesh workgroups, one a meshlet, each writing its
triangles with a number of their own.

**The maths, whole.** Workgroup k, `gl_WorkGroupID.x`, draws `meshlets[k]`. There is no task stage to test the
meshlets first (Lesson 90, Step 1): every meshlet of this scene is in [[view]]. Before it writes anything, the workgroup
says how much it writes, `SetMeshOutputsEXT(vertices, triangles)`: three vertices for each of the meshlet's n triangles,
and n. The declaration at the top, `layout(triangles, max_vertices = 96, max_primitives = 32) out`, says the most any
workgroup may write.

Triangle t of the meshlet, t from 0, is triangle `firstTriangle + t` of the buffers. Its corner k is
`vertices[indices[3 × triangle + k]]`, and it is written as vertex 3t + k of the workgroup, at
`viewProjection × model × position`, the camera's matrix times the object's. The triangle's three vertex numbers,
`gl_PrimitiveTriangleIndicesEXT[t]`, are then 3t, 3t + 1 and 3t + 2, in the buffers' order: each front stays
counter-clockwise, as `Common/Shapes.hpp` made it.

**The number.** In a pipeline with a vertex shader, the rasterizer counts a draw's triangles, and `gl_PrimitiveID` in
the fragment shader is that count. Nobody counts a mesh shader's triangles: what the fragment shader reads is what the
mesh shader wrote for the triangle, `gl_MeshPrimitivesEXT[t].gl_PrimitiveID`, an `int`. So it can be any 32 bits.
Here it is two numbers in one: the object in the upper 24 bits, the triangle of the buffers in the lower 8 (212
triangles fit in 8 bits, 0 to 255). `vis.frag` writes it plus 1 into the [[ids]], as Step 3's floor did: the table's
first triangle is object 0, triangle 0, the number 0.

@figure frame_a

The last workgroup, worked on the CPU (`scene` is Step 10's buffers, as the CPU made them):

```
uint32_t workgroup = 91;                                  // gl_WorkGroupID.x: the launch's last workgroup
Meshlet meshlet = scene.meshlets[workgroup];              // object 13, first triangle 194, 18 triangles
uint32_t t = 17;                                          // the meshlet's last triangle
uint32_t triangle = meshlet.firstTriangle + t;            // 211: the last triangle of the buffers
uint32_t written = (meshlet.object << 8) | triangle;      // 3539: gl_PrimitiveID, as the mesh shader writes it
uint32_t id = written + 1u;                               // 3540: what vis.frag stores in the ids
```

@question 6 0
**Workgroup 0.** How many vertices does it announce with `SetMeshOutputsEXT`?
@hint
Meshlet 0 is the table's.
@worked
The table's meshlet holds 2 triangles, so 3 × 2 = 6 vertices, and 2 triangles.
@end

@question 2 0
**The table's second triangle.** What number does `vis.frag` store for its pixels?
@hint
Object 0, triangle 1 of the buffers.
@worked
(0 << 8) | 1 = 1, plus 1: 2.
@end

@question 515 0
**Workgroup 8, its first triangle.** What does `vis.frag` store?
@hint
Meshlet 8 is the second marble's first: object 2, from triangle 2.
@worked
t = 0, so the triangle is 2 + 0 = 2. (2 << 8) | 2 = 514, plus 1: 515.
@end

**Write** `scene.mesh` as the README declares it: `#version 460`, `GL_EXT_mesh_shader` required, local size 1, the
output declaration above, the README's three structs, four buffers and push block. Its edge cases:

- `SetMeshOutputsEXT` comes before any output is written, with the meshlet's own count;
- the number written is the triangle's in the buffers, not t, which starts again at 0 in every meshlet;
- the three vertex numbers keep the buffers' order.

And `vis.frag`: `#version 460`, one `uint` output at location 0, `gl_PrimitiveID` as a `uint` plus `1u`.

**The C++ around it.** `Setup` runs `"shaders"`, `"device"`, `"ids"`, `"scene"`, `"resolve"` and `"first pass"`, and
each frame's first rendering draws the scene with depth before the hand-over.

| Step of `Setup` | What it makes or adds | From |
|---|---|---|
| `"shaders"` | `scene.mesh` compiled, before there is a device, and kept in a member of your own, `meshCode_` | `LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10) |
| `"device"` | the extension `VK_EXT_mesh_shader` and its feature `meshShader`; `geometryShader`; `maintenance4` when `NeedsMaintenance4` says the SPIR-V needs it | Lesson 89, Steps 4 and 10 |
| `"first pass"` | a `D32_SFLOAT` depth image of the target's size; the stages, mesh and fragment, checked by `ValidateMeshStages`; `vkCmdDrawMeshTasksEXT` required of `Functions()`; the GPU's limits checked against 96 vertices, 32 triangles and 92 workgroups (`NotSupported` if below); then the pipeline | Lesson 89, Steps 7 and 8; [Lesson 10](lesson:10#step-38), Step 38 |

Why each feature: `geometryShader` because `vis.frag` reads `gl_PrimitiveID`, whichever stage wrote it (Step 4). A
mesh shader compiled for Vulkan 1.3 declares its workgroup size in a way that needs `maintenance4` (Lesson 89, Step 4),
and nothing in the GLSL says so: hence the shader before the device. The depth test: marbles stand in front of each
other, and a meshlet drawn later must not cover a nearer one. The depth image is needed only while the first pass
draws, so it is cleared to 1.0 and not stored.

@details Deeper: the pipeline and the frame, in order
The pipeline:

- `meshCode_` and `vis.frag`;
- back faces culled, counter-clockwise fronts;
- one colour attachment of `R32_UINT`;
- the depth format, the test `LESS` and depth written;
- the scene's [[layout]];
- push constants of one `glm::mat4` for the stages `PushConstantStages` gives.

In the frame, the depth image goes from `UNDEFINED` to
`DEPTH_ATTACHMENT_OPTIMAL`, and the first rendering gets it as its depth attachment. Inside the rendering: the
pipeline, the target's viewport and scissor, the scene's set as set 0, the camera pushed, and the framework's
`Functions().vkCmdDrawMeshTasksEXT` of 92, 1 and 1.
@end

@byhand
Q: The launch one workgroup short, 91?
A: The last meshlet, the last marble's last 18 triangles, is not drawn, and the table shows through the hole: 11 of 12, "The last meshlet is launched" fails (run a20).
Q: `SetMeshOutputsEXT(96, 32)` and 32 triangles written for every meshlet?
A: {os|The table's meshlet draws 30 triangles that are not its own, the sphere's first 30, with the table's matrix: "A meshlet writes only its own triangles" fails, 11 of 12 (run a21).|On Linux the app crashes, exit code -11, with no report from the layer: stage 4 (run a21). On Windows the table's meshlet drew 30 triangles that are not its own, the sphere's first 30, with the table's matrix: "A meshlet writes only its own triangles" failed, 11 of 12.}
Q: The vertex count given as the triangle count?
A: A third of the vertices the triangles name were announced: 2 of 12 pass, the night and "A marble's pixel is rebuilt from its own triangle" (run a28).
Q: Each triangle's last two vertex numbers swapped?
A: Every front is culled, the table's with them: 2 of 12 pass, the night and the outline (run a24).
Q: No `gl_PrimitiveID` written?
A: The table and the marbles are gone: 1 of 12, only the night (run a22).
Q: t written in place of the triangle's number in the buffers?
A: The second pass fetches the corners of another triangle: 7 of 12, and "A marble's pixel is rebuilt from its own triangle" is among those that fail (run a23).
Q: `vis.frag` without the 1? And with no 1 added and none taken off in Step 12?
A: The table's first triangle writes 0 and is drawn as night. Every other pixel is rebuilt from the triangle before its own. "The first triangle of the first object is drawn" fails, 10 of 12 (run a02). With neither, the first triangle is still 0, and the same check fails, 10 of 12 (run a04).
Q: The device without `meshShader`, without `geometryShader`, without `maintenance4`?
A: Stage 4 each time, on one report: "vkCreateGraphicsPipelines(): pCreateInfos[0] pStages include Mesh Shader but meshShader feature was not enabled." (`VUID-VkPipelineShaderStageCreateInfo-stage-02091`, run a25); "vkCreateShaderModule(): SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)." (`VUID-VkShaderModuleCreateInfo-pCode-08740`, run a15); "vkCreateShaderModule(): shader [VK_SHADER_STAGE_MESH_BIT_EXT] OpExecutionMode LocalSizeId is used but maintenance4 feature was not enabled." (`VUID-RuntimeSpirv-LocalSizeId-06434`, run a26).
Q: The first pass without its depth test?
A: Where two marbles overlap, the one drawn later wins: 11 of 12, "The nearer marble hides the farther" fails (run a10).

**Also required.** The push constants' stages are the pipeline's own: `PushConstantStages` of the mesh and the fragment
stage, the same flags in `vkCmdPushConstants`. [Lesson 89](lesson:89#step-3), Step 3 measured what a vertex stage's
flag does to a mesh pipeline. The course's GPU allows more than 96, 32 and 92 ([Lesson 89](lesson:89#step-4), Step 4
measured its limits), so the `NotSupported` is checked only by reading.

@nudge
t starts again at 0 in every meshlet. What must you add to it before it names a triangle of the buffers?

@nudge
The `"device"` step now reads `meshCode_`. Which step must come before it?

@mine

@seen The scene, in the [[ids]]' own colours: every triangle a colour of its own. The table is two large triangles;
each marble is 210 small ones. The checks on objects still fail: they read the finished colours.

## Step 12 · The rebuild: from an id to a lit surface {think sim=12}

`Shaders/resolve.frag` in a second form, and `Marbles.cpp` again. The second pass stops showing the [[ids]] and starts
using them. For each pixel it takes the object and the triangle out of the [[id]] and fetches the triangle's three
corners. It puts them on the screen where the first pass put them, finds where the pixel lies among them, corrects
that for perspective, and lights the pixel's own normal. Every object is clay for now: a constant of your own,
`kClay`, (0.80, 0.76, 0.70).

**The maths, whole.** The [[id]] less 1 is what the mesh shader wrote: shifted right by 8, the object; masked with
255, the triangle of the buffers. 0 is tested first: 0 less 1, unsigned, is 4294967295, and that shifted right by 8 is
object 16777215, far past a buffer of 14.

The corners come from the scene's own buffers, the vertices the mesh shader drew from: the indices
3 × triangle + k, and the vertices they name. Each goes through the same matrix, the camera's times the object's
`model`. Its clip position's x and y over its w run from -1 to 1 across the screen. Times 0.5, plus 0.5, times the
target's size, they are in pixels: the unit `gl_FragCoord.xy` counts in, from the top left, at the pixel's centre.
The size is asked of the [[ids]] themselves, `textureSize(ids, 0)`.

The weights on the screen use a function of your own, `Cross2(a, b)`: a.x × b.y - b.x × a.y, a cross product in 2D
(GLSL's `cross` is for `vec3` only). Name the corners on the screen s0, s1 and s2, the two edges e1 = s1 - s0 and
e2 = s2 - s0, and the pixel's offset d = pixel - s0. Corner 1's weight is Cross2(d, e2) / Cross2(e1, e2), corner 2's
is Cross2(e1, d) / Cross2(e1, e2), and corner 0's is what is left of 1. Those weights are right for the screen.

The correction, a second idea: each weight is divided by its corner's clip w, the w before the divide, and the three
by their sum (Step 2). That is the place on the [[surface]].

The pixel the check "The weights are corrected for perspective" reads, (148, 449), on the table:

```
uint32_t id = 2;                                          // the id stored at pixel (148, 449)
uint32_t packed = id - 1u;                                // 1: what the mesh shader wrote
uint32_t object = packed >> 8, triangle = packed & 255u;  // object 0, the table; triangle 1 of the buffers
```

Triangle 1 of the buffers is vertices 1, 2 and 3 of the square. Through the camera (the table's `model` changes
nothing), on the 512 by 512 target:

| Corner | On the table | Texture coordinate | Clip w | On the screen, in pixels |
|---|---|---|---|---|
| 0 | (5.5, 0, -5.5), far right | (1, 0) | 14.459 | (523.55, 108.44) |
| 1 | (-5.5, 0, 5.5), near left | (0, 1) | 5.538 | (-442.52, 688.18) |
| 2 | (5.5, 0, 5.5), near right | (1, 1) | 5.538 | (954.52, 688.18) |

All three are off the picture, which the rebuild does not mind. With them as s0, s1 and s2:

```
glm::vec2 e1 = s1 - s0, e2 = s2 - s0;                     // the two edges from corner 0, on the screen
glm::vec2 d = glm::vec2(148.5f, 449.5f) - s0;             // the pixel's centre, from corner 0
float b1 = Cross2(d, e2) / Cross2(e1, e2);                // 0.4499: corner 1's weight on the screen
float b2 = Cross2(e1, d) / Cross2(e1, e2);                // 0.1384: corner 2's; corner 0's is 1 - b1 - b2
glm::vec3 w = glm::vec3(1.f - b1 - b2, b1, b2) / glm::vec3(14.459f, 5.538f, 5.538f);  // each over its corner's w
w = w / (w.x + w.y + w.z);                                // (0.2114, 0.6031, 0.1855): the place on the table
```

@question 0.4117 0.0005
**Corner 0 on the screen.** What is corner 0's weight before the correction?
@hint
The three weights on the screen add up to 1.
@worked
1 - 0.4499 - 0.1384 = 0.4117. Corner 0 is the far corner, at w 14.459, so the correction shrinks its share to 0.2114.
@end

@question 0.3969 0.0005
**The texture coordinate.** What is u at this pixel, with the corrected weights?
@hint
The weights times the three corners' u: 1, 0 and 1.
@worked
0.2114 × 1 + 0.6031 × 0 + 0.1855 × 1 = 0.3969. (v is 0 × 0.2114 + 1 × 0.6031 + 1 × 0.1855 = 0.7886.)
@end

@question 0.5501 0.0005
**Not corrected.** What would u be with the screen's weights?
@hint
The same sum, with 0.4117, 0.4499 and 0.1384.
@worked
0.4117 + 0.1384 = 0.5501. The table's texture repeats 5.5 times (Step 13). 0.3969 × 5.5 = 2.183 lands on a dark
board, the colour the check reads. 0.5501 × 5.5 = 3.026, with v 0.5883 in place of 0.7886, lands on a light one.
@end

Then the light. The weights times the three corners' normals give the pixel's normal in the mesh's own space. `mat3`
of the object's `model`, its upper 3 by 3, turns it to the world. A marble is scaled the same along every [[axis]], so
that part of the matrix does for normals too. The normal is then made of length 1 again. Then the README's `Shade`.

**Write** the rebuild in `resolve.frag`:

- the README's structs `Vertex` and `Object`;
- at set 1, bindings 0, 1 and 2, the vertices, the indices and the objects, as the README declares them;
- the push block of one `mat4`;
- the README's `kLight`, `kHalf` and `Shade`; `kClay` and `Cross2`.

`IdColour` goes. Its edge cases:

- 0 is the night, tested before anything is read for it;
- the 1 is taken off before the split;
- each corner goes through the camera's matrix times the object's, as in `scene.mesh`;
- the weights are divided by the clip w.

And in `Marbles.cpp`: the resolve pipeline gets the scene's [[layout]] as its set 1 and the camera's matrix as a push
constant for the fragment stage. The frame binds both sets and pushes the matrix.

The scene's set is the first pass's set 0 and this pipeline's set 1. A set is bound at the number its [[layout]] has
in the pipeline that uses it. Each shader's `set =` says its own pipeline's number.

@byhand
Q: No test for 0?
A: An [[id]] of 0, less 1, names object 16777215: the app crashes, exit code -1073741819, and stage 4 stops (run a19).
Q: The object shifted right by 16, not 8?
A: Every pixel is taken for object 0, the table, and rebuilt with its matrix and material: 7 of 12, "A marble wears its own material" among those that fail (run a12).
Q: The 1 left on?
A: Every pixel is rebuilt from the triangle after its own. On a marble that is a neighbouring facet, and the weights fall outside it. "The 1 is taken off: the table's second triangle" and "A marble's pixel is rebuilt from its own triangle" fail, 9 of 12 (run a03).
Q: The corners without the object's matrix?
A: The table, whose matrix changes nothing, is right, and every marble is scrambled: 7 of 12 (run a11).
Q: The weights not corrected?
A: The table's boards stretch towards the camera: "The weights are corrected for perspective" fails, 8 of 12 (run a01).
Q: The light?
A: The normal and `Shade` decide every lit colour the checks read, but no run here changed the light alone: checked only by reading.

@nudge
Three of the table's corners are off the picture. Does the rebuild need them on it?

@nudge
The weights are divided by w: the w of the clip position, or something of the corner on the screen?

@mine

@seen The same shapes in lit clay: every pixel has found its triangle, its place in it, and its normal. The checks on
objects still read colours the materials give.

## Step 13 · The materials: every texture in one table {think sim=13}

`Marbles.hpp` and `Marbles.cpp` again, and `Shaders/resolve.frag` in a third form. A new step of `Setup`,
`"materials"`, before `"scene"`: it paints the README's seven textures and puts them all in one set, a table, at
places an allocator hands out. The objects get the places of their materials, and the second pass samples each
object's own texture. A set per material would mean a bind per object, and the second pass draws one triangle for the
whole screen: it cannot bind anything per object. So every texture goes into one array, and an object carries a
place in it ([Lesson 42](lesson:42#step-1), Step 1). The places, from Lesson 41's allocator:

```
Descriptors::BindlessIndexAllocator slots{16u, 1u};      // a table of 16 places, 1 frame in flight
std::optional<uint32_t> missing = slots.Acquire();       // 0: the first place, the missing material's
std::optional<uint32_t> wood = slots.Acquire();          // 1: material 0's; material k gets place k + 1
```

**The contract.** `"materials"` makes the table, adds the missing material and then materials 0 to 5 with `AddTexture`,
keeps each material's place, and logs "6 materials and the missing one in a table of 16". `AddTexture` fills a texture
and returns its place, or fails with `OutOfMemory`, "the table of 16 textures is full", when `Acquire` has none left.

The device asks for six more features, the README's list ([Lesson 42](lesson:42#step-9), Step 9).

@details Deeper: the parts, one by one
| The part | What it is | From |
|---|---|---|
| the table's [[layout]] | binding 0: 16 combined image samplers for the fragment stage, `SetBindingFlags(RequiredBindingFlags())`, and the [[layout]]'s flag `UPDATE_AFTER_BIND_POOL` | [Lesson 42](lesson:42#step-8), Step 8; its Step 2 says which flag is for which |
| the table's set | its own allocator, 1 set of 16 combined image samplers, with the pool's flag `UPDATE_AFTER_BIND`; the set allocated with the count 16 | [Lesson 42](lesson:42#step-9), Step 9 |
| the device | six features of `VkPhysicalDeviceVulkan12Features`, the README lists them: an array with no size, an index that differs from pixel to pixel, and one for each use the four flags allow | Lesson 42, Step 9 |
| a texture | the README's `PaintMaterial`; a 64 by 64 `R8G8B8A8_UNORM` image, sampled and transfer destination; a staging `HostBuffer`; one `ImmediateSubmit` with `SetupPool()` that [[moves]] it to `TRANSFER_DST_OPTIMAL`, copies, and [[moves]] it to `SHADER_READ_ONLY_OPTIMAL` | [Lesson 15](lesson:15#step-16), Step 16 |
| the copy's region | `Resources::MakeBufferImageCopy` of the builder's description, `Desc()`, level 0: the whole level from a tightly packed buffer | [Lesson 48](lesson:48#step-11), Step 11 |
| a place | `Acquire`, then `WriteImage` with the descriptor's type and that array element | [Lesson 41](lesson:41#step-9), Step 9 |
@end

In `resolve.frag`, the table is `layout(set = 2, binding = 0) uniform sampler2D materials[]`, an array with no size,
which needs `#extension GL_EXT_nonuniform_qualifier : require`. The texture coordinate is the weights times the
corners' u and v, as the normal was. The albedo is `textureLod(materials[nonuniformEXT(object.material)],
uv * object.uvScale, 0.0).rgb`, and `Shade` takes it in place of the clay. `nonuniformEXT` tells the compiler the index
is not the same for every pixel of the draw. `textureLod` asks for level 0. `texture` would work the level out from
how fast the coordinate changes between neighbouring pixels. But in a full-screen pass a neighbour can be another
triangle of another object (Lesson 96 rebuilds that rate from the triangle). These textures have one level, and
stage 3's check asks for it all the same.

Lesson 42's `BindlessTable` would do as well: its `Create` accepts this device, made with the six features (run a40
calls it, 12 of 12). The app builds the same set from the same parts, so every part is in sight.

@byhand
Q: A marble of material 3: which place does its object carry?
A: 4: the missing material took place 0, and material k gets k + 1. The check "A marble wears its own material" reads such a marble.
Q: A table of 4 places?
A: `Acquire` returns nothing for the fifth texture, material 3: `Setup` fails at `"materials"`, "OutOfMemory: the table of 4 textures is full", exit code 1 (run a36).
Q: The objects given their materials' numbers, not places?
A: The table shows the missing material's magenta squares and every marble its neighbour's texture: 1 of 12 (run a30).
Q: Every texture written at place 0?
A: Places 1 to 6 are never written, the shader reads them, and the app crashes, exit code -1073741819 (run a38).
Q: The pool without `UPDATE_AFTER_BIND`?
A: "vkAllocateDescriptorSets(): pAllocateInfo->pSetLayouts[0] was created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT but the descriptorPool was created with VkDescriptorPoolCreateFlags(0)." (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`), stage 4 (run a37).
Q: The device without `runtimeDescriptorArray`, or without `shaderSampledImageArrayNonUniformIndexing`?
A: Stage 4 both times, at the shader's module. The layer says "SPIR-V Capability RuntimeDescriptorArray was declared" (run a32) and "SPIR-V Capability SampledImageArrayNonUniformIndexing was declared" (run a33), each "but one of the following requirements is required" with the feature, `VUID-VkShaderModuleCreateInfo-pCode-08740`. The other four features are checked only by reading.
Q: The binding without its four flags?
A: Nothing changed and the layer said nothing, 12 of 12 (run a31). Nine of the sixteen places are never written, which only `PARTIALLY_BOUND` allows. [Lesson 42](lesson:42#step-3), Step 3 measured how little of that a layer can see. Checked only by reading.
Q: The textures left in `TRANSFER_DST_OPTIMAL`?
A: The same picture, and the layer said nothing, 12 of 12 (run a35), though the descriptors name `SHADER_READ_ONLY_OPTIMAL`. Checked only by reading.
Q: The material sampled with `texture`?
A: Stage 3 stops on "Nothing is sampled at a level the GPU works out", before the app runs (run a17).
Q: No `nonuniformEXT`?
A: 3546 pixels changed, along the objects' edges, where neighbouring pixels belong to objects of different materials: each took a neighbour's texture. One is the pixel "An object is outlined on every side" reads, just inside a marble: 11 of 12 (run a34).
Q: `uvScale` left out?
A: The table is two boards by two: 8 of 12, "The table wears the wood, many times over" among those that fail (run a39).

**Also required.** `"materials"` runs before `"scene"`: Step 10's `MakeScene` now reads the places, and in the other
order it finds none. The resolve pipeline has the table's [[layout]] third, as set 2, and the frame binds all three
sets.

**Write** the step `"materials"`, `AddTexture`, the six features, the places in `MakeScene`, and the texture in
`resolve.frag`.

@details Need a reminder? A member with no default constructor
`BindlessIndexAllocator` has no constructor without arguments, so a member of that type gets its arguments where it
is declared: `BindlessIndexAllocator slots_{kTableCapacity, 1u};`, with `kTableCapacity` a constant of your own, 16.
@end

@nudge
`MakeScene` gives each object a place. Where does it find it, and what must have run before?

@nudge
The binding has 16 places and only 7 textures. Which of the four flags lets the other nine stay unwritten?

@mine

@seen Wood and marbles. One check is left: there is no outline yet.

## Step 14 · The outline: what only the ids know {think sim=14}

`Shaders/resolve.frag`, finished. After a pixel has its colour, the second pass looks at four of its neighbours'
[[ids]]. Where one belongs to another object, the pixel is on an edge of its object, and its colour is darkened to a
quarter. Where one marble ends and the next begins is not in the colours: two marbles of one material, one in front
of the other, are the same colour on both sides of the edge. It is in the [[ids]]: the object changes. A frame shaded
in one pass, with no [[ids]], has no way to draw this line.

**The maths, whole.** `ObjectOf(id)`, a function of your own, is the object of an [[id]]: for 0 a constant of your own,
`kNoObject`, `0xffffffffu`, else the [[id]] less 1, shifted right by 8. "Nothing here" is given a number no object has,
so that the table's far edge, against the night, is an edge like any other. The four places are 2 to the right, 2 to the
left, 2 below and 2 above. A pixel is marked when the object at any of the four differs from its own, so the line is two
pixels wide on each side of an edge. A place two pixels past the picture's edge has no texel. A read there is not
allowed: "Applications must not execute operations that would access out of bounds memory [[locations]] unless
some form of bounds checking is enabled or behavior is otherwise explicitly defined" (the specification, Vulkan-Docs
1.4.357, "Shader Out-of-Bounds Memory Access"). So each place is clamped into the target first, `clamp(place, ivec2(0),
size - 1)`: at the picture's edge a pixel is then compared with itself, or with a nearer neighbour, and no line runs
along the frame. Marked pixels take their colour times 0.25.

Worked on the CPU, with `ObjectOf` as the shader has it:

```
uint32_t id = 3540;                                       // a pixel of the last marble (Step 11)
uint32_t mine = ObjectOf(id);                             // 13: (3540 - 1) >> 8
uint32_t night = ObjectOf(0u);                            // 4294967295, kNoObject: no object has that number
glm::ivec2 there = glm::clamp(glm::ivec2(510, 303) + glm::ivec2(2, 0), glm::ivec2(0), glm::ivec2(511));  // (511, 303)
```

@question 0 0
**The table.** What is `ObjectOf` of an [[id]] of 2?
@hint
2 less 1, shifted right by 8.
@worked
1 >> 8 = 0: the table. Its two triangles, [[ids]] 1 and 2, are one object, so the line between them is not drawn.
@end

@question 1 0
**Another marble.** What is `ObjectOf(257)`?
@hint
256 is 1 shifted left by 8.
@worked
(257 - 1) >> 8 = 1: the first marble, its triangle 0.
@end

@question 0 0
**The left edge.** Pixel (1, 40) looks 2 to the left. Which x does it read?
@hint
1 - 2 is -1, and the clamp's lower end is 0.
@worked
0: the picture's first column. Pixel (1, 40) compares with a neighbour one pixel away instead of two.
@end

**Write** the outline in `resolve.frag`: `kNoObject`, `ObjectOf`, the four offsets, and the colour times `0.25` on an
edge. Its edge cases:

- 0 is an object of its own;
- objects are compared, not whole [[ids]], or every triangle's edge is marked, a net over each marble;
- every place is clamped into the target before it is read.

@byhand
Q: No outline at all, Step 13's state?
A: 11 of 12: "An object is outlined on every side" reads a pixel just inside a marble's left edge (run a13).
Q: Only the place to the right compared?
A: A pixel inside a left edge has its own object to its right: the same check fails, 11 of 12 (run a18).
Q: No clamp?
A: Every object that reaches the picture's edge got an outline along it. The read past the edge returned something other than the pixel's own object, and "No outline runs along the picture's edge" fails, 11 of 12 (run a14). [Lesson 94](lesson:94#step-2), Step 2 measured what this GPU returned for a texel that is not there: black. An [[id]] read as 0 there is "nothing here", which fits the line run a14 drew; Vulkan does not define the read.

@nudge
At x 511, the place 2 to the right is x 513. What should the read see there instead?

@nudge
Two triangles of one marble meet inside it. What must the comparison look at so that their shared edge is not marked?

@mine

@seen All 12 checks pass: the outline is in, and App A is finished.

## Step 15 · App B: the app, and a wall {quick sim=15}

App B's first form, `main.cpp`, `Picker.hpp` and `Picker.cpp`, runs and clears the target to the wall, as Step 8 did
with the night:

```
VkClearColorValue wall{{0.075f, 0.085f, 0.130f, 1.f}};    // the clear colour: r 0.075, g 0.085, b 0.130, alpha 1
long red = std::lround(wall.float32[0] * 255.f);          // 19: rgb(19, 22, 33), the colour the checks read for the wall
```

**The contract.** `Setup` makes, in one step `"device"`, a device that can draw, in a `MakeDevice` of its own: Step 17
adds the indirect call's two features, Step 18 the one `gl_PrimitiveID` needs. Each frame clears the whole target to
the wall, leaves it in `FinalLayout()`, and submits once.

`RunApps` runs this app with `--frames 2`, a standard option of the framework's, and checks the second frame: from
Step 19 on, the second frame shows what the first frame's [[ids]] said. Nothing in the app counts frames.

**Also required.** The class `Apps::Picker` in `Source/Picker.hpp` and `Source/Picker.cpp`; `main.cpp` only runs it.
One `Submit` a frame. Both checked only by reading.

**Write** `main.cpp`, `Picker.hpp` and `Picker.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/show.frag`, Step 16's.

## Step 16 · The ids, and a pass that shows them {think sim=16}

`Picker.hpp` and `Picker.cpp` again, and two shaders, new: `Shaders/fullscreen.vert`, App A's, and `Shaders/show.frag`
in a first form. Every part has its twin in Step 9: `"ids"` makes the `R32_UINT` target; `"show"` makes the nearest
sampler, the set and the pipeline. What differs is the [[id]]: the toy in the upper 16 bits, the triangle in the lower
16, and 1 added to the whole (the figure). 16 bits each is more than twelve toys and 224 triangles need; what matters
is that both passes, and Step 19's code on the CPU, agree on it.

@figure bits

```
uint32_t id = 393313;                                     // an id the first pass stores, from Step 18 on
uint32_t toy = (id - 1u) >> 16;                           // 6: 393312 is 6 times 65536, plus 96
uint32_t triangle = (id - 1u) & 0xffffu;                  // 96
```

**The contract.** As Step 9's, with `"show"` in place of `"resolve"`: the [[ids]] cleared to 0 and handed over each
frame, and one triangle over the target. `show.frag` gives 0 the wall, a constant of your own, `kWall`, Step 15's
colour. Any other [[id]] gets the README's `ToyColour` of its toy times its `Tone` of its triangle. A toy keeps its
colour, and each of its triangles is a little lighter or darker than its neighbours.

The second pass needs only the [[ids]]: no buffer of the scene, no matrix. The allocator has room for the two
sets this app will have: this one, a combined image sampler, and Step 17's, one storage buffer. The `Attachment`
helper here leaves the clear value at its zeros, the 0 the [[ids]] are cleared to.

@byhand
Q: No hand-over?
A: Three errors, and stage 4 stops (run b04). Two are those of run a07 at the draw, `VUID-vkCmdDraw-imageLayout-00344` and the hazard. The third is at the submission of the finished app's `ReadBack` (Step 19), `vkQueueSubmit2`, in the first frame. `ReadBack` is told the [[ids]] are in `SHADER_READ_ONLY_OPTIMAL`, and with no hand-over they are still in `COLOR_ATTACHMENT_OPTIMAL`. So they are expected "to be in layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL.", which the layer files under {os|`VUID-vkCmdDraw-None-09600`|`VUID-VkImageMemoryBarrier2-oldLayout-01197`}, as in runs b20 and b25. All three are stamped within one millisecond, and `Pick` logs no frame. App A has no `ReadBack`, and run a07 has only the first two.
Q: The sampler left linear?
A: {os||With layer 1.4.370, no report, and all 13 checks pass (run b05). With layer 1.4.357, on Windows, }`VUID-vkCmdDraw-magFilter-04553` at the draw, once in each of the two frames: 2 errors, stage 4{os| (run b05)|}.
Q: The second pipeline at the builder's default cull mode?
A: Every checked pixel black, 0 of 13 (run b16).
Q: The [[id]] read with `texture`?
A: Stage 3 stops on "An [[id]] is fetched, never sampled" (run b12).
Q: No test for 0 before the 1 is taken off?
A: The wall is coloured as a toy that does not exist, rgb(220, 220, 220) where rgb(19, 22, 33) is due: "Where no toy is, the wall" fails, 12 of 13 (run b15).

**Write** `fullscreen.vert`, `show.frag` in its first form, and the steps `"ids"` and `"show"`.

@nudge
`show.frag` takes 1 off the [[id]]. What must it ask first?

@nudge
Which of Step 9's parts change here, and which come across as they are?

@mine

@seen Every stage runs. The picture is the wall from edge to edge: every [[id]] is 0.

## Step 17 · The toys: one pool, twelve commands {think sim=17}

Two more steps of `Setup`, and two features. `"toys"` puts the twelve toys' matrices into a storage buffer with a set
of its own, and makes the camera's matrix. `"commands"` puts the die and the ball into one vertex buffer and one index
buffer, the pool ([Lesson 83](lesson:83#step-1), Step 1). It writes one draw command a toy, checks the call that will
read them, and puts the commands in a buffer. In numbers:

```
Common::Mesh die = Common::MakeCube(1.3f);                         // 24 vertices, 36 indices
Common::Mesh ball = Common::MakeSphere(0.85f, 16u, 8u);            // 153 vertices, 672 indices: 224 triangles
VkDrawIndexedIndirectCommand toy1{672u, 1u, 36u, 24, 1u};          // toy 1, a ball: from index 36, each index plus 24
uint32_t bytes = 12u * sizeof(VkDrawIndexedIndirectCommand);       // 240: twelve commands, 20 bytes each
```

A `VkDrawIndexedIndirectCommand` is five numbers: how many indices, how many [[instances]], the first index, the
vertex offset, the first [[instance]]. The ball's indices stay as `MakeSphere` made them, counted from the ball's own
first vertex. A command's `vertexOffset` is added to every index it reads (Lesson 83, Step 3), and the ball's is 24,
the die's vertex count. `firstInstance` is the toy's number: the vertex shader reads it as `gl_InstanceIndex` and
takes its matrix from the buffer (Step 18), so twelve draws need no push and no bind between them. The README's
`IsDie` says which toy is which: dice and balls alternate like a chessboard's squares, four in a row.

**The contract.** `"toys"` fills a storage buffer with `ToyModel` of toys 0 to 11, in order, with a [[layout]] of one
storage buffer for the vertex stage and a set from Step 16's allocator. `"commands"` fills the pool and the twelve
commands, checks the call, logs "12 draws in one call, 240 bytes of commands", and fails with `NotSupported` when the
call is refused.

`MakeDevice` now requires `multiDrawIndirect`, for more than one command in a call, and `drawIndirectFirstInstance`,
for a `firstInstance` other than 0 ([Lesson 82](lesson:82#step-1), Step 1 quotes both rules). The check is
`ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8), given what the call will be given. It does not look
inside the commands, and neither do the validation layer's default checks (Lesson 82, Step 2): so the app refuses a
device without `drawIndirectFirstInstance` itself. The camera is `Common::Perspective` times `Common::LookAt`, the
README's numbers; Step 18 pushes it.

@details Deeper: what the check is given
- the buffer's size, 12 × 20 bytes, and its usage, `INDIRECT_BUFFER`;
- offset 0, 12 draws, the stride 20, the command's size 20;
- the limits from `QueryIndirectLimits` ([Lesson 82](lesson:82#step-7), Step 7), each feature kept only if
  `Features().IsEnabled` says the device was made with it.
@end

@byhand
Q: The ball's command with a `vertexOffset` of 0? With a `firstIndex` of 0?
A: Each time "Every command is drawn, each toy in its own place" and "A ball is drawn from the ball's own vertices" fail, 10 of 13 (runs b35 and b36).
Q: Every `firstInstance` 0?
A: Twelve toys drawn on top of each other at toy 0's place: 2 of 13 (run b30).
Q: The device without `multiDrawIndirect`?
A: `ValidateIndirectDraw` refuses: "NotSupported: 12 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", `Setup` fails, exit code 1 (run b33).
Q: The device without `drawIndirectFirstInstance`?
A: The app's own test: "NotSupported: the commands' firstInstance is not 0, and the device was made without drawIndirectFirstInstance", exit code 1 (run b34).
Q: The commands' buffer made with storage usage, while the check is told `INDIRECT_BUFFER`?
A: The check passes, and the layer reports the call: "vkCmdDrawIndexedIndirect(): buffer (VkBuffer 0x180000000018[commands]) was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT." (`VUID-vkCmdDrawIndexedIndirect-buffer-02709`), once in each of the two frames: 2 errors, stage 4 (run b37). One variable for the usage keeps the check and the buffer the same.
Q: A stride of 16, a `VkDrawIndirectCommand`'s?
A: "vkCmdDrawIndexedIndirect(): stride 16 is invalid or less than sizeof(VkDrawIndexedIndirectCommand) 20." (`VUID-vkCmdDrawIndexedIndirect-drawCount-00528`), once in each of the two frames: 2 errors, stage 4 (run b32). The app's check did not catch it: it was told 16 was the command's size too.

**Write** the steps `"toys"` and `"commands"`, and the two features.

@details Need a reminder? A struct written with braces
`VkDrawIndexedIndirectCommand{672u, 1u, 36u, 24, 1u}` gives the five members in the order they are declared.
`vertexOffset` is an `int32_t`, the others `uint32_t`.
@end

@nudge
A ball's indices start at 0 for the ball's first vertex. Which field of its command makes them point past the die's
24?

@nudge
The usage you check and the usage you make the buffer with: how do you make sure they cannot differ?

@mine

@seen The same picture and the same checks. From this step on the log has the line
`12 draws in one call, 240 bytes of commands`: this step's code writes it. It is quoted from the finished app's run
(`reference-b` in `renders/appvariants.out`); this step's own run kept no log.

## Step 18 · The first pass: twelve draws in one call {think sim=18}

Two shaders, new, `Shaders/toy.vert` and `Shaders/ids.frag`, and the last step of `Setup`, `"first pass"`: one call,
twelve commands, and each pixel a toy covers gets the toy's number and the triangle's, as one [[id]].

**The maths, whole.** `gl_InstanceIndex` in the vertex shader is the command's `firstInstance`, the toy (Step 17).
`toy.vert` takes the toy's matrix from the buffer with it and hands the number on to the fragment shader, `flat`. The
number is the same at all three corners of a triangle and must arrive unchanged. GLSL refuses an integer input of a
fragment shader that is not `flat`. Here the rasterizer counts: `gl_PrimitiveID` is the triangle's number in its own
draw. Each command is a draw of its own, so the count starts again at 0 for every toy, 0 to 11 for a die, 0 to 223 for
a ball. `ids.frag` puts the toy in the upper 16 bits and the triangle in the lower 16, and adds 1, as in Step 1. The
device needs `geometryShader` for `gl_PrimitiveID` (Step 4).

```
uint32_t toy = 6;                                         // gl_InstanceIndex: toy 6's command's firstInstance
uint32_t primitive = 96;                                  // gl_PrimitiveID: the ball's triangle 96, counted in its own draw
uint32_t id = ((toy << 16) | primitive) + 1u;             // 393313
```

@question 9 0
**A die's triangle.** Toy 0, triangle 8: what does `ids.frag` store?
@hint
Toy 0 shifted left by 16 is 0.
@worked
(0 << 16) | 8 = 8, plus 1: 9. Step 21's window run picks a pixel of it.
@end

@question 223 0
**A ball's last triangle.** What is the largest `gl_PrimitiveID` a ball's draw gives?
@hint
672 indices, three a triangle, counted from 0.
@worked
672 / 3 = 224 triangles: 0 to 223.
@end

@question 720897 0
**The last toy.** What does `ids.frag` store for toy 11's triangle 0?
@hint
11 × 65536, then the 1.
@worked
11 × 65536 = 720896, plus 1: 720897.
@end

**Write** `toy.vert`:

- `#version 460`;
- at set 0, binding 0, a `readonly` `std430` buffer of `mat4 models[]`;
- a push block of one `mat4`;
- the input, a `vec3` at location 0;
- the output, `flat out uint toy` at location 0;
- `toy` is `gl_InstanceIndex`, and the position the camera's matrix times `models[gl_InstanceIndex]` times the input
  with w 1.

And `ids.frag`: `#version 460`, `flat in uint toy` at location 0, one `uint` output. Its edge cases:

- `flat` on the fragment shader's input, where GLSL asks for it. On the vertex shader's output it says what the number
  is, though Vulkan does not ask the two to match;
- the 1 added last.

**The C++ around it.** `"first pass"` builds the pipeline of the two shaders, and the first rendering makes the one
call; `MakeDevice` requires `geometryShader`. No depth target: no toy hides another, and each is convex, so with its
back faces culled no pixel is covered twice.

@details Deeper: the pipeline and the frame, in order
The pipeline:

- the two shaders;
- one vertex binding of `sizeof(Common::Vertex3D)`, 32 bytes, and one attribute, the position, `R32G32B32_SFLOAT` at
  `offsetof(Common::Vertex3D, position)` ([Lesson 21](lesson:21#step-16), Step 16);
- back faces culled, counter-clockwise fronts;
- one colour attachment of `R32_UINT`;
- the toys' [[layout]];
- push constants of one `glm::mat4` for the vertex stage.

In the first rendering:

- the pipeline, the target's viewport and scissor, the toys' set, the camera pushed;
- `BindAsVertexBuffer` and `BindAsIndexBuffer` with `VK_INDEX_TYPE_UINT32` ([Lesson 21](lesson:21#step-26), Step 26);
- then `vkCmdDrawIndexedIndirect` of the commands' buffer, offset 0, 12 draws, a stride of 20
  ([Lesson 83](lesson:83#step-20), Step 20, made the same call for a skyline).
@end

@byhand
Q: `flat` left out on both sides?
A: glslang refuses line 5 of `ids.frag`, "error: 'uint' : must be qualified as flat in": `Setup` fails at `"first pass"`, exit code 1, stage 4 (run b14).
Q: The 1 not added?
A: Every pixel is shown as the triangle before its own: 6 of 13 (run b01).
Q: The toy put 8 bits up, while `show.frag` reads it 16 up?
A: The second pass finds toy 0 everywhere: 6 of 13, "The toy's tiles read 6: the tile worth 4 is lit" among those that fail (run b03).
Q: The device without `geometryShader`?
A: "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)." (`VUID-VkShaderModuleCreateInfo-pCode-08740`), stage 4 (run b06).
Q: No culling?
A: Back faces drawn after a toy's fronts cover them: 7 of 13, "A die shows its front faces" among those that fail (run b07).
Q: The index buffer bound as 16-bit?
A: Each 32-bit index is read as two, its lower half and then its upper half, 0: 6 of 13 (run b38).
Q: A draw count of 1?
A: Toy 0 alone is drawn: 3 of 13 (run b31).

@nudge
`gl_PrimitiveID` is an `int`, and `toy` a `uint`. What does the join need before `|`?

@nudge
Which stage's input does GLSL insist be `flat`?

@mine

@seen Twelve toys, each in its colour, each triangle in its own tone. The checks of what was picked fail: nothing is
picked yet.

## Step 19 · The pick: the ids read back {think sim=19}

`Picker.hpp` and `Picker.cpp` again, and `Shaders/show.frag` in a second form. "What is under this pixel?" usually
means a ray from the camera, tested against the scene. Here the first pass has answered it for every pixel at once:
the answer is the [[id]] at that pixel, and picking is reading one number. The app gets two options, `--pick_x` and
`--pick_y` (306 and 258), and a function `Pick`. After each frame is submitted, it reads the frame's [[ids]] back,
takes the one under the picked pixel, logs it, and keeps it for the next frame. Its bytes, with `texels` what
`ReadBack` returned:

```
uint32_t pickX = 306, pickY = 258, width = 512;           // the README's pixel, on the 512 x 512 target
size_t byte = sizeof(uint32_t) * (size_t{pickY} * width + pickX);  // 529608: the texel's first byte
uint32_t picked = 0;                                      // 0 before the first frame: nothing picked
std::memcpy(&picked, texels.data() + byte, sizeof(picked));        // 393313 in the finished app: toy 6, triangle 96
```

`ReadBack` ([Lesson 26](lesson:26#step-26), Step 26) copies an image's texels into a buffer the CPU can read. It
returns them as bytes, row after row from the top, each row the target's width, here 4 bytes a texel. It is told the
layout the image is in, `SHADER_READ_ONLY_OPTIMAL`, where the frame left the [[ids]]; it [[moves]] them to
`TRANSFER_SRC_OPTIMAL` for the copy and back, so the [[ids]] need a third usage, transfer source. It submits its own
commands with the framework's `SetupPool()` ([Lesson 37](lesson:37#step-13), Step 13), to the same queue as the
frame's; its first barrier waits for everything submitted before it on that queue. So `Pick` runs after the frame's
`Submit`, and reads the [[ids]] that frame drew. By then the frame's second pass is recorded: what `Pick` finds can
only change the next frame. So `RunApps` checks the second frame.

@figure pick

**The contract.** `Setup` refuses a picked pixel outside the target, `InvalidArgument`. After each frame's `Submit`,
`Pick` reads the [[ids]] back and keeps the [[id]] under the pixel in a member of its own, `picked_`. It logs "frame
F: pixel (X, Y) holds I: toy T, triangle N", or "holds 0: nothing". Each frame pushes `picked_` to `show.frag`, which
mixes every pixel of the picked toy towards white by 0.45, and makes the pixels whose own [[id]] is the picked one,
the one triangle, white.

In `show.frag`, `ToyOf(id)`, a function of your own, is the toy of an [[id]], or for 0 a constant of your own,
`kNoToy`, `0xffffffffu`. A picked [[id]] of 0 names no toy, and the wall's own toy is that same `kNoToy`, so the
comparison of toys sits inside "the [[id]] is not 0".

@byhand
Q: The [[ids]] made without `TRANSFER_SRC`?
A: The layer reports `ReadBack`'s own commands. Its barriers get "vkCmdPipelineBarrier2(): pDependencyInfo->pImageMemoryBarriers[0].newLayout (VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) is not compatible with" the [[ids]]' usage, sampled and colour attachment (`VUID-VkImageMemoryBarrier2-oldLayout-01212`). Its copy gets `VUID-vkCmdCopyImageToBuffer-srcImage-00186`. In all, 6 errors over the two frames, stage 4 (run b21).
Q: `ReadBack` told `COLOR_ATTACHMENT_OPTIMAL`?
A: At its submission, `vkQueueSubmit2`, the [[ids]] are expected "to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL.", stage 4 (run b20).
Q: `Pick` called before the frame's `Submit`?
A: In the first frame the [[ids]] are still in `UNDEFINED`: the same report, "current layout is VK_IMAGE_LAYOUT_UNDEFINED", stage 4 (run b25).
Q: `ReadBack` told 1 byte a texel?
A: Its buffer is a quarter of what the copy writes: "vkCmdCopyImageToBuffer(): pRegions[0] is trying to copy 1048576 bytes to/from the (VkBuffer 0x1d000000001d[ReadBack]) which exceeds the VkBuffer total size of 262144 bytes." (`VUID-vkCmdCopyImageToBuffer-pRegions-00183`){os|, once in each of the two frames: 2 errors, stage 4 (run b26). `Pick` then reads at byte 529608 of the 262144 that came back, which no rule of C++ defines.|. Then the app crashes, exit code -11: stage 4 (run b26). On Windows it ran on, and `Pick` read at byte 529608 of the 262144 that came back, which no rule of C++ defines.}
Q: x and y swapped?
A: The texel is wall, "holds 0: nothing", and 7 of 13 pass (run b22).
Q: The place counted in texels, not bytes?
A: The app picks toy 5, triangle 1: 8 of 13 (run b23).
Q: The rows counted from the bottom?
A: Triangle 95 of the same toy, and only "The picked triangle is white" and the tile worth 1 say so: 11 of 13 (run b24).
Q: One byte copied out, not four?
A: 97, toy 0's triangle 96: "A toy that was not picked keeps its colour" fails with four more, 8 of 13 (run b27).
Q: The toys compared for the white as well, not the [[ids]]?
A: The whole toy is white: "The picked toy is tinted" fails, 12 of 13 (run b11).
Q: `--pick_x 600`?
A: `Setup` fails, "InvalidArgument: the picked pixel (600, 258) is outside the 512 x 512 target", exit code 1 (`renders/window.out`).

**Also required.** The two options with `AddOption`, each with a line of help. `picked_` starts at 0 and is pushed to
the next frame's second pass: no run here changed when it is pushed, so that is checked only by reading.

**Write** the options, `Pick`, the third usage, the push, and the second form of `show.frag`.

@details Need a reminder? Four bytes into a number
`std::memcpy(&n, p, 4)` copies 4 bytes from `p` into the `uint32_t` `n`, in the machine's byte order, the same order
the GPU wrote them in here. It is the way the language allows; casting `p` to a `uint32_t*` is not.
@end

@nudge
The picked row times `TargetWidth()`: in which type is that product made, and how large can it get?

@nudge
With nothing picked, the wall and "no toy" are the same toy. Where must the comparison of toys sit?

@mine

@seen Toy 6 is lighter than the others, and one of its triangles is white: the log says
`frame 0: pixel (306, 258) holds 393313: toy 6, triangle 96` (quoted from the finished app's run, `reference-b` in
`renders/appvariants.out`; this step's own run kept no log). The rim and the tiles are Step 20's.

## Step 20 · The rim and the tiles {think sim=20}

`Shaders/show.frag`, finished. Two more things are drawn from the picked [[id]]:

- a rim of gold where the picked toy ends;
- a row of tiles at the bottom of the picture that spell the picked number out, bit by bit.

A check reads pixels, and a number in a log is not a pixel: the tiles make the read-back checkable to the bit.

**The maths, whole.** The rim is App A's outline asked about one toy. A pixel is on the rim when it and a texel three
pixels away, right, left, below or above, disagree about belonging to the picked toy. So the rim is three pixels
inside the toy and three outside, each place clamped into the target, as in Step 14. With nothing picked there is no
toy to rim, and the test is skipped.

The row of tiles starts at (16, 484). It is cut into places 18 pixels wide; a place's first 14 pixels are its tile,
the other 4 a gap, and a tile is 14 pixels high. A pixel's place is its x from the row's start over 18. Place 0 says
something was picked; places 2 to 5 are the toy's four bits; places 7 to 14 the triangle's eight; places 1 and 6 draw
nothing, a wider gap between the three groups. Gold, the README's (1.000, 0.820, 0.200), is 1; dark, its
(0.160, 0.170, 0.220), is 0. The highest bit comes first, as a number is written. Place 2 shows bit 3 of the toy and
place 5 bit 0: the bit is 5 less the place. For the triangle, 14 less the place. The number is the picked [[id]] less
1, split as ever. With nothing picked, 0 less 1 has every bit set, so "something was picked" is tested before any bit.
The tiles are drawn last, over wall, toy or rim.

@figure tiles

The tile the check "The triangle's tiles read 96: the tile worth 64 is lit" reads:

```
int x = 167;                                              // the pixel the check "the tile worth 64" reads
int place = (x - 16) / 18;                                // 8: its place in the row
uint32_t packed = 393313u - 1u;                           // 393312: toy 6, triangle 96
uint32_t bit = ((packed & 0xffffu) >> (14 - place)) & 1u; // 1: bit 6 of 96, the one worth 64: gold
```

@question 14 0
**The last tile.** The check "the tile worth 1 is dark" reads x 275. Which place is that?
@hint
(275 - 16) / 18, in whole numbers.
@worked
259 / 18 = 14, 7 pixels into its place: the tile of bit 0 of the triangle. 96 is even, so it is dark.
@end

@question 2 0
**A toy's tile.** The check "The toy's tiles read 6" reads x 77, place 3. Which bit of the toy does it show?
@hint
For the toy, the bit is 5 less the place.
@worked
5 - 3 = 2, the bit worth 4. Toy 6 is 0110: bit 2 is 1, so the tile is gold.
@end

@question 0 0
**Nothing picked.** In the first frame `picked` is 0. How many tiles are gold?
@hint
What does place 0 test, and what do the others test first?
@worked
None: every tile tests "something was picked" first, and nothing was. The 15 places are dark or gaps.
@end

**Write** the rim and the tiles in `show.frag`: a constant of your own for each of the two colours, the size from
`textureSize`. Its edge cases:

- the rim only when something was picked, every place clamped;
- a pixel left of the row tested before `/` and `%` (GLSL does not define `%` of a negative operand);
- "something was picked" tested before any bit;
- places 1 and 6 left as they are.

@byhand
Q: No rim and no tiles, Step 19's state?
A: 8 of 13 (run b08): the rim, the first tile, the toy's tiles and the triangle's two fail. The rim's check reads (309, 184), "just outside toy 6, within three pixels of it" (the spec's words).
Q: The lowest bit first?
A: "The triangle's tiles read 96: the tile worth 64 is lit" fails, 12 of 13 (run b09). Toy 6 is 0110, the same both ways.
Q: The number shown with the 1 left on?
A: 393313 is odd: "the tile worth 1 is dark" fails, 12 of 13 (run b10).
Q: The rim's places not clamped?
A: The same picture, 13 of 13 (run b13): the picked toy is far from the picture's edge. Checked only by reading.

@nudge
A pixel at x 10 is left of the row. What does `(10 - 16) % 18` give, and why should the shader never compute it?

@nudge
The first frame has `picked` 0. Which test keeps its tiles dark?

@mine

@seen All 13 checks pass: the rim and the tiles are in, and App B is finished.

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 95
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on Windows
11 with MSVC 19.51 and the course's GPU (lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`), with the course's [[reference]]
framework in place of yours. In a window, `RunApps.bat 95a window` and `RunApps.bat 95b window`; both finished apps
ran so here, each capture checked against its spec, and the validation layer 1.4.357 reported no error and no hazard.
The fourth line of each run is the loader's own, and names the layer it loaded (`renders/window.out`):

@terminal renders/window.out 1-12

A window does not change how App B picks: the framework hands an app no mouse, so a click cannot choose the pixel,
and the options do, with a window or without. Two more runs of the finished App B, the first picking a pixel of toy 0,
a die, the second a pixel outside the target:

@terminal renders/window.out 13-19

@box At work
A renderer that uses a visibility buffer writes the triangle and the object it belongs to in the one number, a few
bits each, as App A does. The rebuild reads the object's material and vertices from buffers the whole scene
shares. Its derivatives for texture sampling are rebuilt the same way, from the triangle, since a full-screen pass has
no neighbouring fragments of the same triangle: Lesson 96 does that. And a pick costs one read-back of the buffer,
a frame late, as App B shows.
@end

# Where this shows up next

- [Lesson 96](lesson:96) is deferred texturing.
- [Lesson 97](lesson:97) puts a visibility buffer beside a G-buffer and counts the bytes each writes and reads.
