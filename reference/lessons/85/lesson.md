lesson: 85
title: Compute frustum culling
emoji: ✂
kind: Shader
shape: 4
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 84, about ten minutes. A colleague packs the predicates of eight objects one byte each, and
hidden objects are drawn while a seen one is not. Before you open a hint, say how many bits of a predicate the GPU
tests, and where they start.

@fixit 84a

# Before you start

@outcome
The first time the GPU culls: it decides, object by object, which objects are drawn. You build that twice, on
your framework, and `RunApps` checks both. App A is an asteroid belt round a planet. A compute shader tests the
bounding sphere of each of 512 rocks against the planes of the camera's volume, writes a draw command for each rock it
keeps, and counts them. One `vkCmdDrawIndexedIndirectCount` draws as many as it counted, and a tally along the bottom
shows the count. App B is a forest in autumn, culled the same way. A map in the corner shows every tree from above, in
its own colours if the culling kept it and grey if not.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Culling on the GPU {background}

**Culling** leaves out what cannot be seen. Done on the CPU, it decides every draw before recording it. Done on the
GPU, nothing is decided until the frame runs. A compute shader tests each object. For each one it keeps, it writes a
draw command (Lesson 82) into a buffer and adds 1 to a count in another. `vkCmdDrawIndirectCount`
([Lesson 83](lesson:83#step-4), Step 4) then reads the count and draws that many commands. The CPU records the same
few commands every frame, however many objects are kept.

@figure frame

Three things make it work, and Steps 2 to 4 measure each. The **test** decides what is kept. The **slot** is the place
in the commands' buffer that `atomicAdd` gives each kept object, so that many invocations write commands at once
without two taking one place. The **order** is the count set to 0 before the shader adds to it, and the barriers
between the fill, the shader and the draw.

## Step 2 · Measured: three tests {background}

64 objects on an 8 by 8 grid, centres from -0.875 to 0.875 a quarter apart, each with a bounding circle of radius
0.15. The region is -0.5 to 0.5 on both axes: smaller than the screen, so that what the culling keeps and what it
leaves out can both be seen. Each object is a small triangle at its centre, its red channel its number plus 1, so the
picture says which objects were drawn. The program is `renders/measure85.cpp`, plain Vulkan on the course's GPU
(lavapipe), built with cl and run by `renders/make.py`; everything it printed is in `renders/make.out`:

@terminal renders/make.out 2-36

@figure tests

The circle kept 32. Its test is the distance from the centre to the region's nearest point, the centre clamped between
the region's corners, against the radius. The centre alone kept 16. Every object across an edge was culled, though
part of its circle is in the region. In a renderer, such an object vanishes while some of it is still on the screen.
The centre against the region grown by the radius kept 36: the four diagonal objects too, whose circles stop short of
the region's corners. That test never culls what can be seen, so it is safe; it only draws a few objects more.

## Step 3 · Measured: the slot and the count {background}

Case 1 again, with the commands' first [[instances]] printed. Then the slot written as the first [[instance]] instead
of the object. Then three frames with the count never set back to 0. Last, every object given a slot and a command,
the culled ones an [[instance]] count of 0, as [Lesson 82](lesson:82#step-4), Step 4's shader wrote its commands:

@terminal renders/make.out 3-5

@terminal renders/make.out 37-59

@terminal renders/make.out 94-104

Each kept object took the next slot from `atomicAdd`; here the slots came in the objects' order, 10, 11, 12 and on,
though nothing in Vulkan promises an order, and the draw needs none. With the slot as the first [[instance]], 32
objects were drawn: the right number in the wrong places. The vertex shader places object `gl_InstanceIndex`, and
slots 0 to 31 are objects 0 to 31, the top half of the grid. Without the fill, the count went 32, 64, 96: the shader
only adds. The picture stayed right here only because the objects did not move: slots 0 to 63 held the same commands
twice, and the draw read no more than its `maxDrawCount` of 64. In the third frame the shader's slots were 64 to 95,
past the end of a buffer of 64 commands: writes there Vulkan does not define without robustness (Lesson 78).

With every object given a command, the picture was case 1's, but the count was 64: the draw read 64 commands to draw
32 objects. That is right, and it is what Lesson 82, Step 4 did; but then the count is always the number of objects.
The count says how many were kept only when only the kept objects take a slot.

## Step 4 · Measured: the barriers {background}

The same frame with the validation layer's synchronization checks on, then with each barrier left out, then with the
fill recorded after the dispatch. The program's second run turns on the layer's setting
`syncval_shader_accesses_heuristic`, as your framework does ([Lesson 37](lesson:37#step-14), Step 14), so these are the
reports the apps of this lesson would get (validation layer 1.4.357):

@terminal renders/make.out 164-206

With both barriers, nothing was reported (case 6). Without the barrier to the draw (case 7), the layer reported the
{os|draw's read of the commands after the shader's write, and its read of the count after the fill's.|draw's read of the count after the fill's write. It said nothing of the draw's read of the commands after the shader's write, which layer 1.4.357 reports too, though no barrier orders that read either.} Without the barrier
after the fill (case 8), it reported the shader's read of the count, at the dispatch. With the fill after the dispatch
(case 11), it reported the fill's write after the shader's read, and the draw's read after the fill. Here the picture
showed it too: the fill set the count back to 0 after the shader had counted, and no object was drawn.

In cases 6 to 10 the picture had case 1's objects every time: the course's GPU runs one command after another, so a
missing barrier shows only in the layer's report. There is a picture in every case because the program's own
messenger returns `VK_FALSE`: the layer reports a call, and the call still runs.

Case 12 is case 1 on a device made without the `multiDrawIndirect` feature:

@terminal renders/make.out 207-210

One `vkCmdDrawIndirectCount` drew 32 commands, and the layer said nothing. The rule that names the feature is about
the two calls without a count: "If the multiDrawIndirect feature is not enabled, drawCount must be 0 or 1"
(`VUID-vkCmdDrawIndirect-drawCount-02718`, and the same for `vkCmdDrawIndexedIndirect`). What ties the calls with a
count to it is a limit: the count such a call reads "must be less than or equal to
VkPhysicalDeviceLimits::maxDrawIndirectCount" (`VUID-vkCmdDrawIndirectCount-countBuffer-02717`); both texts are SDK
1.4.357's, in `renders/specquotes.out`. The specification's table of limits adds that `maxDrawIndirectCount` "must also
be 1 if this feature is not supported" (no file on this machine holds that text: checked only by reading the
specification). The course's GPU supports the feature and reports a limit of 4294967295 (`renders/limits.out`). A
limit is the GPU's, read before any device is made, so it does not change with the features a device enables. Step
13 comes back to this.

@details Deeper: the fill's stage, `writeonly`, and the layer without its setting
Case 9 is the barrier after the fill from `CLEAR` instead of `ALL_TRANSFER`, and it passes. The specification says a
fill "is treated as a 'transfer' operation for the purposes of synchronization barriers" (the page for
`vkCmdFillBuffer`). And `CLEAR` "specifies the execution of clear commands", the specification's chapter that
`vkCmdFillBuffer` is in (both checked only by reading the specification). The layer's reports name the fill's write
"at VK_PIPELINE_STAGE_2_CLEAR_BIT". So a barrier from `CLEAR` covers it. `ALL_TRANSFER` is the copy, blit, resolve and
clear stages together, with the copy of acceleration structures (the registry, `vk.xml`: `renders/specquotes.out`). So
it covers the fill whichever of them a tool counts it in. The apps use it.

Case 10 is case 7 with the commands' binding declared without `writeonly`: the same {os|two reports|one report}. The layer goes by the
shader's instructions, a store into the commands, and `writeonly` changes nothing it reports. And in case 7 the count's
report names the fill as the count's last writer, though the shader's `atomicAdd` wrote it afterwards: the layer did
not count that add as a write. Its silence is no proof that a barrier is there.

The program's first run is the same program without the setting (`renders/make.out`, lines 60 to 89). There every
report is the draw's read of the count after the fill's write. The layer counted no access a shader makes through its
descriptors. So the commands, which only the shader writes, are in none of them, and case 8 is reported only at the
draw. The layer's whole messages are in `renders/words.out`.
@end

## Step 5 · From a square to a camera: six planes {background}

Steps 2 to 4 culled against a square on the screen, so that what was left out could be seen. A renderer culls against
what the camera can see, and [Lesson 24](lesson:24#step-2), Step 2 says what that is. A position is inside the view
volume when, in clip coordinates, -w <= x <= w, -w <= y <= w and 0 <= z <= w. Clip coordinates are the camera's matrix
times the position in the world, so each of the six inequalities is a plane in the world.

Take the first, -w <= x, or x + w >= 0. With M the camera's matrix (projection times [[view]]) and p a position, x is
row 0 of M times (p, 1) and w is row 3 times (p, 1). So x + w is (row 0 + row 3) times (p, 1): four numbers, (a, b, c,
d), and the inequality reads a p.x + b p.y + c p.z + d >= 0. That is a plane, with the inside on its positive side. The
six planes are six sums or differences of rows:

| The inequality | The plane's four numbers | With `Common::Perspective`, it is |
|---|---|---|
| -w <= x | row 3 + row 0 | the left side |
| x <= w | row 3 - row 0 | the right side |
| -w <= y | row 3 + row 1 | the top (y runs down in clip coordinates) |
| y <= w | row 3 - row 1 | the bottom |
| 0 <= z | row 2 | the near plane |
| z <= w | row 3 - row 2 | the far plane |

The fifth is row 2 alone, because Vulkan's z starts at 0 (Lesson 24, Step 2). A plane's four numbers may be scaled by
anything positive without [[moving]] the plane. Divided by the length of (a, b, c), they make that sum a distance: how
far p is inside the plane, in the world's units, negative when it is outside.

@figure planes

An object is tested by a sphere round it: a centre and a radius. The sphere is wholly outside a plane when its centre
is more than its radius outside: when the distance is less than minus the radius. Outside any one plane, the
object is culled; otherwise it is kept. This is Step 2's third test, the region grown by the radius: a sphere near a
corner of the volume can be outside the volume and still inside every plane's reach, and it is kept. The test never
culls what can be seen, and it costs six dot products: each plane's sum above is the dot product of (a, b, c) with p,
plus d.

Two things about the volume change the planes, and each app has one.

- **Depth clamp** ([Lesson 24](lesson:24#step-6), Step 6) turns off clipping at the near and the far plane: what is
  nearer than the near plane is drawn, at depth 0. A culling test must leave out only what the rasteriser would not
  have drawn, so with depth clamp on the near plane is not tested. The far plane still is, when the depth buffer is
  cleared to 1 and the test is `LESS`: what lies beyond is clamped to depth 1, and 1 is not less than 1. App A's
  volume is this one.
- **Reversed depth** ([Lesson 43](lesson:43#step-6), Step 6) makes z = w the near plane and z = 0 the far one. The six
  inequalities are the same six; only the names of the last two change places, and a test of all six needs no name.
  App B's volume is this one.

## Step 6 · Two apps: a belt, and a forest with its map {background}

**App A is an asteroid belt.** A planet with a ring of 512 rocks, seen from just above the ring. Every rock is one of
three meshes kept in one pool ([Lesson 83](lesson:83#step-1), Step 1), turned, scaled and placed by its entry in a
table: a centre, a radius, a colour, a shape. Three rocks are placed by hand, and the README gives the rest from a
seed. Rock 0 drifts past the lens, nearer than the near plane; rock 1 lies across the near plane; rock 2 is a stray
beyond the far plane.

Each frame, a compute shader runs one invocation a rock: Step 5's test of the rock's sphere against five planes, the
near plane left out because the pipeline draws with depth clamp. For a rock it keeps, it takes Step 3's slot from the
count and writes an indexed draw command there. One `vkCmdDrawIndexedIndirectCount` then draws as many commands as the
shader counted. The planet is drawn by a draw of the CPU's own. Along the bottom, a tally: a bar one pixel long for
each rock kept, drawn by a vertex shader that reads the count.

@figure frame_a

Culling to the camera leaves out only what is not in the picture, so the picture cannot show whether it happened: the
tally does. The scene's viewport is the 480 rows above it, and the camera's aspect is that viewport's.

**App B is a forest.** 512 trees round a clearing, mountains far behind with snow on their tops, and a camera that
sees a wedge of it. The trees are culled as the rocks are, against all six planes, and drawn by the same kind of call.
In the corner, a map: the same forest from straight above, through a second, orthographic camera. The ground is drawn
darker where the main camera's planes leave it out, and every tree is drawn as a grey dot. Then the trees the culling
kept are drawn again, by the commands the culling wrote, in their own colours. A coloured dot is a tree that will be
drawn; a grey one was culled.

@figure frame_b

Two older lessons make App B's picture. Every [[surface]] takes its two colours from one table of materials, by a slot
number, and the slots come from [Lesson 41](lesson:41#step-1)'s `BindlessIndexAllocator`. Each frame is a season, and
the checks read the third frame, autumn. And the depth buffer is reversed (Lesson 43): 1 at the near plane, 0.1 from
the camera, and 0 at the far one, 500 away. So each mountain's snow, a triangle 0.03 in front of its rock and more
than 400 from the camera, is told apart from the rock.

@image 85a-step-14.png,85b-step-19.png App A (left): the planet, the rocks the culling kept, and the tally, 236 pixels long. App B (right): the forest in autumn, and its map: the wedge the camera sees, the kept trees in colour, the culled ones grey.

**What should the counts be?** `renders/model.py` is a model of both scenes on the CPU, written apart from the apps.
It has each README's objects from the seed, each camera's matrix, Step 5's planes and test, and the same test done
wrong in the ways Step 7 measures in the apps:

@terminal renders/model.out

The model keeps 236 rocks and 142 trees. The two finished apps, each run as `RunApps` runs it, logged the same
(`renders/appvariants.out`):

@terminal renders/appvariants.out 9-9

@terminal renders/appvariants.out 18-18

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time, and each change was run as `RunApps` runs it, with the course's
reference framework in place of yours. Each of the 67 mistakes is a patch in `renders/variants/`. What `RunApps`
printed is in `renders/appvariants.out`. A mistake shows in one of four places.

- **Stage 3**, before the app runs: `RunApps` looks for `OpAtomicIAdd` in the compiled culling shader, so a count
  read and written back without `atomicAdd` stops there.
- **Stage 4, on the app's own check**: a call the app refuses before it records anything (a missing feature, a buffer
  without its usage) fails `Setup`, and the run ends with exit code 1.
- **Stage 4, on the validation layer**: a call the device may not make, or a barrier left out. The framework's
  messenger returns `VK_FALSE`, so the reported call still runs and the frame is drawn; the run fails at its end, on
  the number of the layer's errors.
- **Stage 5**, on the picture: the checks read pixels, and the tally's two checks read the count. A test that keeps a
  few rocks too many or too few changes nothing the eye sees: the tally is what fails.

Each build step names the runs of its own mistakes. Some mistakes pass every check, and each of those says so where
the code is written.

@details Deeper: every run, in one table
"Kept" is the app's own line in the log, where the run got that far.

| Run | Lesson | The change | Kept | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|---|
| a01 | 85 | the centre tested, not the sphere | 229 | stage 5, 7 of 9 | the rock half below the picture; the tally counts all 236 |
| a02 | 85 | no test: every rock kept | 512 | stage 5, 8 of 9 | the tally counts no more than 236 |
| a03 | 85 | the sphere with twice its radius | 249 | stage 5, 8 of 9 | the same |
| a04 | 85 | the planes not scaled | 234 | stage 5, 8 of 9 | the tally counts all 236 |
| a14 | 85 | the far plane left out | 237 | stage 5, 8 of 9 | the tally counts no more than 236 |
| a05 | 85 | each command's first [[instance]] its slot | 236 | stage 5, 5 of 9 in each of three runs | the rock half below, its own rock, the block, the viewport's shape |
| a06 | 85 | the count read and written back, no `atomicAdd` | | stage 3 | "Each kept rock takes its slot atomically" |
| a07 | 85 | every rock a command, the culled ones 0 [[instances]] | 512 | stage 5, 8 of 9 | the tally counts no more than 236 |
| a08 | 85 | no fill: the count never set back to 0 | 472 | stage 5, 8 of 9 | the same |
| a09 | 85 | the fill after the dispatch | 0 | stage 4 | hazards: the fill after the shader's read, the draw's and the tally's reads after the fill |
| a10 | 85 | no barrier after the fill | 236 | stage 4 | a hazard at the dispatch |
| a11 | 85 | no barrier between the culling and the draws | 236 | stage 4 | hazards at the draw and the tally |
| a12 | 85 | the fill's barrier from `CLEAR` | 236 | passes, 9 of 9 | none |
| a15 | 85 | the barrier after the culling for the draw's read alone | 236 | passes, 9 of 9 | none |
| a39 | 83 | Step 12's state: the CPU still draws all 512 | 236 | stage 5, 7 of 9 | the tally's two |
| a13 | 55 | one group dispatched | 26 | stage 5, 4 of 9 | five: the rock half below, its own rock, the block, the viewport's shape, the tally counts all 236 |
| a20 | 24 | the near plane tested too | 235 | stage 5, 7 of 9 | the rock drifting past the lens; the tally counts all 236 |
| a21 | 24 | the pipeline without depth clamp | 236 | stage 5, 7 of 9 | the rock drifting past the lens; the rock across the near plane |
| a22 | 24 | depth clamp, the feature not asked for | | stage 4, exit code 1 | your builder's own check |
| a23 | 24 | the projection's aspect the target's | 224 | stage 5, 7 of 9 | the viewport's shape; the tally counts all 236 |
| a24 | 24 | the scene through the whole target's viewport | 236 | stage 5, 4 of 9 | five: the rock half below, its own rock, the block, the viewport's shape, the planet |
| a25 | 24 | the viewport's depth range 1 to 0 | 236 | stage 5, 6 of 9 | the two rocks at the near plane; the planet |
| a46 | 24 | the tally through the scene's viewport | 236 | stage 5, 6 of 9 | the rock half below; the tally's two |
| a30 | 83 | every command's `vertexOffset` 0 | 236 | stage 5, 6 of 9 | the rock across the near plane, the block, the viewport's shape |
| a31 | 83 | every command's `firstIndex` 0 | 236 | stage 5, 6 of 9 | the same three |
| a32 | 83 | the commands read by `vkCmdDrawIndirectCount` | 236 | stage 5, 3 of 9 | six: all but the planet's and the tally's two |
| a33 | 83 | a stride of 16 | 236 | stage 4 | `VUID-vkCmdDrawIndexedIndirectCount-stride-03142` |
| a34 | 83 | the device without `drawIndirectCount` | 236 | stage 4 | `VUID-vkCmdDrawIndexedIndirectCount-None-04445` |
| a35 | 83 | the commands without the indirect usage | | stage 4, exit code 1 | the app's own check, `ValidateIndirectDraw` |
| a36 | 83 | a `maxDrawCount` of 64 | 236 | stage 5, 5 of 9 | the rock half below, its own rock, the block, the viewport's shape |
| a37 | 83 | the device without `drawIndirectFirstInstance` | | stage 4, exit code 1 | the app's own check |
| a38 | 83 | the count without the indirect usage | 236 | stage 4 | `VUID-vkCmdDrawIndexedIndirectCount-countBuffer-02715` |
| a41 | 83 | the device without `multiDrawIndirect` | | stage 4, exit code 1 | the app's own check, `ValidateIndirectDraw` |
| a42 | 83 | without `drawIndirectFirstInstance`, and without the app's check of it | 236 | passes, 9 of 9 | none |
| a43 | 83 | the planet's draw with first [[instance]] 0 | 236 | stage 5, 8 of 9 | the planet hides the rocks behind it |
| a40 | 21 | no depth test | 236 | stage 5, 8 of 9 | the planet hides the rocks behind it |
| a45 | 21 | the tally's pipeline without the depth format | 236 | stage 4 | `VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08914` |
| b01 | 85 | the centre tested, not the sphere | 124 | stage 5, 9 of 10 | the tree whose sphere reaches into the wedge |
| b02 | 85 | no test: every tree kept | 512 | stage 5, 9 of 10 | the tree behind the camera is grey |
| b08 | 85 | the sphere's centre the tree's foot | 143 | passes, 10 of 10 | none |
| b11 | 85 | row 3 plus row 2 in place of row 2: a plane beyond the far one | 142 | passes, 10 of 10 | none |
| b03 | 85 | each command's first [[instance]] its slot | 142 | stage 5, 6 of 10 | the tree in colour, the tree whose sphere reaches in, the birches, the maples |
| b14 | 85 | the count read and written back, no `atomicAdd` | | stage 3 | "Each kept tree takes its slot atomically" |
| b04 | 85 | no fill | 426 | passes, 10 of 10 | none |
| b05 | 85 | no barrier between the culling and the draws | 142 | stage 4 | hazards at the draws |
| b06 | 85 | the map: the kept trees first, the grey ones over them | 142 | stage 5, 8 of 10 | the tree in colour; the tree whose sphere reaches in |
| b10 | 85 | the map's test `GREATER` | 142 | stage 5, 8 of 10 | the same two |
| b13 | 85 | the map's coloured trees from the CPU's draw of all 512 | 142 | stage 5, 9 of 10 | the tree behind the camera is grey |
| b07 | 85 | the map's ground without the planes' test | 142 | stage 5, 9 of 10 | the ground dark where the camera does not see |
| b12 | 85 | the planes' test turned round on the map | 142 | stage 5, 9 of 10 | the ground bright where the camera sees |
| b09 | 85 | the map drawn on the picture's depth | 142 | passes, 10 of 10 | none |
| b20 | 41 | the shader takes the use's number for the slot | 142 | stage 5, 1 of 10 | nine: all but the pine's |
| b21 | 41 | a new slot not kept: the old one still pushed | 142 | stage 4, exit code 1 | the app's own check: `Release` refuses the slot |
| b22 | 41 | the new colours written into the row given back | 142 | stage 5, 3 of 10 | seven: the season's three, the map's four |
| b26 | 41 | the new row never written | 142 | stage 5, 3 of 10 | the same seven |
| b25 | 41 | the allocator for 0 frames in flight | 142 | stage 5, 3 of 10 in each of three runs | the same seven |
| b27 | 41 | no allocator: the old row written over | 142 | stage 5, 3 of 10 in each of three runs | the same seven |
| b28 | 41 | the next season made ready before the frame | 142 | stage 5, 3 of 10 | the same seven |
| b23 | 41 | no `EndFrame` | 142 | stage 4, exit code 1 | "the table of materials is full" |
| b24 | 41 | no `Release` | 142 | stage 4, exit code 1 | the same |
| b30 | 43 | standard depth, cleared to 1, `LESS_OR_EQUAL` | 142 | stage 5, 9 of 10 | the mountain's snow |
| b31 | 43 | standard depth, the viewport's range 1 to 0 | 142 | stage 5, 9 of 10 | the same |
| b36 | 43 | standard depth in `X8_D24_UNORM_PACK32` | 142 | stage 5, 9 of 10 | the same |
| b35 | 43 | reversed depth in `X8_D24_UNORM_PACK32` | 142 | stage 5, 9 of 10 | the same |
| b34 | 43 | reversed depth in `D16_UNORM` | 142 | stage 5, 9 of 10 | the same |
| b32 | 43 | the depth buffer cleared to 1 | 142 | stage 5, 0 of 10 | all ten |
| b33 | 43 | the projection reversed, the clear and the test not | 142 | stage 5, 3 of 10 | seven: the map's three trees, the birches, the maples, the pine, the snow |

The lessons are those each mistake belongs to: this lesson's (85), and the older ones the apps use. Every check of
both apps fails for at least one mistake aimed at it. Runs a05, b25 and b27 are races, and could differ from run to
run. `renders/appvariants.out` holds three runs of each, and here all three gave the same result. In a05 the order in
which the invocations took their slots decides which rocks stay themselves. In b25 and b27 the CPU's write of the next
season's colours races the GPU's read of the row.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, eight files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/85a/Source/` (new) | `main.cpp`, `Belt.hpp`, `Belt.cpp`, `Shaders/rock.vert`, `Shaders/rock.frag`, `Shaders/cull.comp`, `Shaders/tally.vert`, `Shaders/tally.frag` | 9 to 14 |
| `Apps/85b/Source/` (new) | `main.cpp`, `Forest.hpp`, `Forest.cpp`, `Shaders/land.vert`, `Shaders/land.frag`, `Shaders/cull.comp` | 15 to 19 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, the
scene with every number, the options, the checks, and the blocks of code that make the scene. Copy those blocks as
they are: the checks depend on them. Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, `Cleanup` runs once after the last, and `main.cpp` runs the class.
The meshes, the matrices and the random numbers come from the framework's Common module (`Common/Shapes.hpp`,
`Common/Maths.hpp`, `Common/CpuRandom.hpp`), which is shipped with it and has no lesson. App A also uses
[Lesson 83](lesson:83) (a pool of meshes, and indexed commands that each name a mesh's place in it) and
[Lesson 24](lesson:24) (the view volume, the viewport and depth clamp). App B uses [Lesson 41](lesson:41) (slots
handed out by `BindlessIndexAllocator`) and [Lesson 43](lesson:43) (reversed depth).

`RunApps.bat 85` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 85a` runs App A alone. Run `RunApps.bat 85a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and empty space {quick sim=9}

App A's first form runs and clears the whole target to the colour of space, `05070D`, and draws nothing. The colour,
as the code will give it:

```
Colour space = Colour::FromHex(0x05070D);         // space: r 0.020, g 0.027, b 0.051: each byte over 255
VkClearColorValue clear = space.AsClearColor();   // clear.float32: 0.020, 0.027, 0.051, 1: stored as 5, 7, 13
```

**The contract.** `Setup` makes, in one named step `"device"`, a device whose queue family can draw. Each frame clears
the whole target to `05070D`, leaves it in `FinalLayout()`, and submits once.

`main.cpp` hands the class `Apps::Belt` to `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21), which
makes it, reads the command line, calls `Setup` once and `ExecuteIteration` once a frame. `RunSteps`
([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) says what the device must do: `GraphicsOperations()` asks
for a queue family that can draw. The target starts every frame in `UNDEFINED`; `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) moves it to `TRANSFER_DST_OPTIMAL`, a layout `vkCmdClearColorImage` may write
in, and then to `FinalLayout()`, the layout the framework captures it from. The target is a UNORM image, so the three
bytes arrive as they are.

**Also required.** The class in `Source/Belt.hpp` and `Source/Belt.cpp`, `main.cpp` only running it: `RunApps` builds
every `.cpp` of `Source/`, and the README names them. One `Submit` a frame: a second is refused, "Frame::Submit called
twice in frame N: a frame submits once" (`Framework/App.hpp`).

**Write** `main.cpp`, `Belt.hpp` and `Belt.cpp`.

@details Need a reminder? A pointer to a member, and a move
`&VkPhysicalDeviceFeatures::depthClamp` names a member of the structure, not of any one object; Step 11 passes such
names to `Require`. `std::move(features)` hands the set to `CreateDevice`: a `DeviceFeatureSet` owns its structures and
cannot be copied.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · The pool, the rocks, and 513 draws {think sim=10}

Five more steps of `Setup`, `"pool"`, `"rocks"`, `"depth"`, `"set"` and `"scene"`, and the option `--seed`. A frame
draws the planet and every rock, each by a `vkCmdDrawIndexed` of its own: the CPU's way, which Step 13 replaces. The
pool and the camera, by numbers:

```
Mesh boulder = MakeSphere(1.f, 8u, 5u);         // 54 vertices, 192 indices: shape 0
Mesh block = MakeCube(2.f / std::sqrt(3.f));    // 24 vertices, 36 indices: shape 1, after the boulder
Shape blockShape{36u, 192u, 54, 0u};            // 36 indices from the pool's index 192, each plus 54
float aspect = 512.f / 480.f;                   // 1.067: the scene's viewport, not the 512 by 512 target
```

**The contract.** `"pool"` puts the README's four meshes one after another into one vertex buffer and one index buffer
and keeps each one's `Shape`. `"rocks"` refuses a target that is not 512 by 512 (`InvalidArgument`) and puts
`MakeBelt(seed)`'s 513 objects into a storage buffer. Each frame draws the planet, then rocks 0 to 511, each with its
shape's three numbers and its own number as the first [[instance]], through a viewport of 512 by 480, depth tested.

A `Shape` is the three numbers a draw needs to find one mesh in the pool ([Lesson 83](lesson:83#step-3), Step 3). They
are the mesh's index count, its first index, and the vertex offset added to each of its indices, which count from its
own first vertex. Both running sums grow as the meshes are appended:

| Shape | Mesh | Index count | First index | Vertex offset |
|---|---|---|---|---|
| 0, a boulder | `MakeSphere(1.f, 8u, 5u)` | 192 | 0 | 0 |
| 1, a block | `MakeCube(2.f / std::sqrt(3.f))` | 36 | 192 | 54 |
| 2, a shard | `MakeSphere(1.f, 4u, 2u)` | 24 | 228 | 78 |
| 3, the planet | `MakeSphere(1.f, 48u, 24u)` | 6624 | 252 | 93 |

A draw names its object by its first [[instance]]. With one [[instance]], `gl_InstanceIndex` is the first [[instance]]
([Lesson 08](lesson:08#step-2), Step 2), and `rock.vert` reads that object's entry of the table, a storage buffer at
binding 0. Step 13 depends on this: a command the GPU writes can carry a first [[instance]], and nothing else of its
own. The set is a [[layout]] of storage buffers ([Lesson 30](lesson:30#step-11), Step 11) and an allocator with room
for four (Steps 12 and 14 fill the other three; [Lesson 30](lesson:30#step-18), Step 18). It is written with the rocks
([Lesson 31](lesson:31#step-11), Step 11). The camera is `Common::Perspective` times `Common::LookAt`, pushed once;
the viewport maps clip coordinates' -1 to 1 onto its 512 by 480 pixels ([Lesson 24](lesson:24#step-5), Step 5), so the
projection's aspect is that viewport's. A `D32_SFLOAT` depth buffer cleared to 1 with the test `LESS`
([Lesson 21](lesson:21#step-19), Step 19) lets the planet hide the far side of the belt, in whatever order the rocks
are drawn. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer holding given data in one call.

The two shaders are plumbing, given in the README. `rock.vert` places a vertex at the centre plus the radius times
the turned mesh position (the README's `Spin`; the planet, shape 3, is not turned), through the camera's matrix. It
passes on the turned normal, the mesh's own y, and, `flat`, the colour and the shape. `rock.frag` lights the colour
with the README's sun, a planet's colour first multiplied by its bands.

@byhand
Q: The planet's draw: which five numbers after the command buffer?
A: `vkCmdDrawIndexed(cb, 6624, 1, 252, 93, 512)`: the planet's shape, one instance, and object 512, the planet's row of
the table.
Q: Every vertex offset 0? (From Step 13 on the GPU writes the commands, and run a30 made the shader write 0 there.)
A: Every block and shard is drawn from the boulder's vertices: the rock across the near plane, the block, and the
viewport's shape fail, 6 of 9 (run a30). Every first index 0 fails the same three (run a31).
Q: The projection's aspect the target's, 1?
A: Every rock is drawn wider than it is; the planes come from the same matrix and keep 224 rocks. "The picture has the
viewport's shape" and "The tally counts all 236 rocks" fail, 7 of 9 (run a23).
Q: The scene through the whole target's viewport?
A: The scene is stretched down over the tally's rows, and five checks fail, 4 of 9 (run a24).
Q: No depth test?
A: A rock of the belt's far side is drawn over the planet: "The planet hides the rocks behind it" fails, 8 of 9 (run
a40).

**Also required.** Back faces culled, counter-clockwise the front: every triangle of a Common mesh is counter-clockwise
seen from outside (`Common/Shapes.hpp`). With no face culled, every check passes and 2334 pixels differ, all within x 65
to 270 and y 23 to 152 (`renders/pictures.out`); which faces win there was not measured. No check reads it. `Rock` in
C++ and in GLSL is 32 bytes, as the README gives it.

**Write** the five steps, the option, `rock.vert` and `rock.frag`, and the frame's draws.

@details Need a reminder? `offsetof`
`offsetof(Common::Vertex3D, normal)` is the byte at which `normal` starts inside one `Vertex3D`. A vertex attribute
needs it, with the binding's stride, `sizeof(Common::Vertex3D)`, to find each vertex's normal.
@end

@nudge
A mesh's first index is how many indices came before it in the pool. In your loop, when must you read the two sizes:
before you append the mesh, or after?

@nudge
A draw of one [[instance]]: what is `gl_InstanceIndex` in it, and which number of `vkCmdDrawIndexed` sets it?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app. Run the app yourself to see this
step: `Apps\85a\Build\app.exe`, built by stage 2, writes its capture into `Apps\85a\Output`. The reference app as it
stands after this step, run so here (`renders/pictures.out`):

@image 85a-hand-step-10.png App A after Step 10, run by hand: the planet and the belt, all 512 rocks drawn by the CPU. Above the belt, the slivers are what is left of rock 1; rock 0 is not there.

## Step 11 · Depth clamp: the rocks nearer than the near plane {quick sim=11}

Two rocks are missing from Step 10's picture. Step 10's camera matrix, applied to their centres:

```
glm::vec4 clip0 = viewProjection * glm::vec4(4.79f, 3.076f, 21.048f, 1.f);   // rock 0: z -0.573, w 1.451: z below 0
glm::vec4 clip1 = viewProjection * glm::vec4(4.623f, 3.279f, 20.43f, 1.f);   // rock 1: z 0.000, w 2.000: on the near plane
float depth0 = std::clamp(clip0.z / clip0.w, 0.f, 1.f);                       // 0: rock 0's depth, once clamped
```

**The contract.** The device requires the `depthClamp` feature, and the scene's pipeline clamps depth. Rocks 0 and 1
are then drawn whole.

Rock 0's z is below 0: outside the volume's 0 <= z, nearer than the near plane. And its radius, 0.14, is less than
its distance from that plane, so the rasteriser clips all of it away. Rock 1's centre is on the near plane, and the
nearer part of every face is clipped. Depth clamp ([Lesson 24](lesson:24#step-6), Step 6) turns that clipping off. A
primitive is drawn whole, and each fragment's depth is clamped to the viewport's range, 0 to 1. So rock 0 is drawn at
depth 0, in front of everything. The device's `depthClamp` feature lets a pipeline do it, and
`GraphicsPipelineBuilder::SetDepthClamp` ([Lesson 21](lesson:21#step-17), Step 17) makes this pipeline do it. From now
on the rasteriser draws what is nearer than the near plane, so Step 12's test must not cull there.

@byhand
Q: The pipeline without `SetDepthClamp(true)`?
A: "The rock drifting past the lens is drawn" and "A rock across the near plane is drawn whole" fail, 7 of 9 (run a21).
Q: `SetDepthClamp(true)` on a device made without the feature?
A: Your builder refuses it ([Lesson 24](lesson:24#step-10), Step 10): `Setup` fails at `"scene"`, "depth clamp needs the
depthClamp feature", and stage 4 stops on exit code 1 (run a22).

**Write** the two lines.

@mine

@seen Still stage 3. Run by hand, the picture has two more rocks, large, above the belt: the red boulder is rock 0, the
blue block rock 1. The reference app after this step (`renders/pictures.out`; 14413 pixels differ from Step 10's
picture, all in the rectangle of these two rocks):

@image 85a-hand-step-11.png App A after Step 11, run by hand: rock 0, the red boulder, and rock 1, the blue block, drawn whole.

## Step 12 · The culling {think sim=12}

`Shaders/cull.comp`, new: the compute shader that decides, rock by rock, what is drawn. And in `Belt.cpp`, what it
needs: three more buffers, the set's other three bindings, the five planes, a step of `Setup`, `"cull"`, the frame's
fill, barrier and dispatch, and `Cleanup`, which logs the count. Nothing is drawn differently yet: the CPU's loop still
draws all 512; this step's result is a line in the log.

**The maths, whole.** The planes come from Step 5's table. `glm::transpose` turns the matrix's columns into rows, so
`rows[3]` of the transpose is row 3. Five planes: row 3 plus row 0, row 3 less row 0, row 3 plus row 1, row 3 less row
1, and row 3 less row 2, the far plane. Not row 2, the near plane, since Step 11 draws what is nearer. Each is divided
by the length of its first three numbers, so that `dot(plane.xyz, centre) + plane.w` is how far the centre is inside
it. The CPU works them out once and pushes them: `vec4 planes[5]`, 80 bytes.

The shader runs one invocation a rock: 8 groups of 64 (`DispatchFor`, [Lesson 55](lesson:55#step-9), Step 9), and
`gl_GlobalInvocationID.x` is the rock. A rock whose sum is less than minus its radius for any plane is culled: its
invocation returns and writes nothing. A rock that is kept adds 1 to the count with `atomicAdd`, as one step no other
invocation can come between ([Lesson 57](lesson:57#step-8), Step 8). The add returns the count as it was: that number
is the rock's **slot**, and no other rock gets it. At that slot it writes a `VkDrawIndexedIndirectCommand`, 20 bytes:
its shape's index count, 1 [[instance]], its shape's first index and vertex offset, and its own number as the first
[[instance]]. That last number is how `rock.vert` finds it. The shapes' four `Shape`s are a table the shader reads at
binding 1.

One rock, worked on the CPU with the reference's `Common::` functions and the README's `MakeBelt`:

```
glm::mat4 rows = glm::transpose(viewProjection);                      // rows[k] is row k of the camera's matrix
glm::vec4 bottom = Plane(rows[3] - rows[1]);                          // (-0.346, 0.817, -0.461, 9.770): xyz of length 1
Rock rock = MakeBelt(85u)[400];                                       // centre (4.428, 0.253, 18.540), radius 0.462
float inside = glm::dot(glm::vec3(bottom), rock.centre) + bottom.w;   // -0.105: the centre is 0.105 below the picture
bool culled = inside < -rock.radius;                                  // false: part of the rock is in the picture
VkDrawIndexedIndirectCommand command{192u, 1u, 0u, 0, 400u};          // what it writes at its slot: a boulder, rock 400
```

The same test over all 512 rocks keeps 236: the model's count (Step 6).

@question 8 0
**The groups.** 512 rocks, 64 invocations a group. How many groups does the dispatch need?
@hint
Each group tests 64 rocks.
@worked
512 / 64 = 8, with nothing left over: no invocation is past the last rock. The shader still returns when its rock is
512 or more, so that another number of rocks cannot write past the table.
@end

@question 0.039 0.001
**Rock 224.** Its sum for the right plane is -0.158, and its radius 0.197. How far into the picture does its sphere
still reach?
@hint
Inside by the sum plus the radius.
@worked
-0.158 + 0.197 = 0.039: the sphere is kept. The centre alone would cull rock 224; run a01 tested the centre alone and
kept 229 rocks, 7 fewer.
@end

@question 7.4 0.01
**Rock 2.** The stray: its sum for the far plane is -8.000, and its radius 0.6. How far outside the far plane is its
nearest point?
@hint
How far is the centre outside, less the radius?
@worked
8.000 - 0.6 = 7.4: wholly beyond the far plane, so culled. Without the far plane, rock 2 is kept and drawn nowhere: 237
rocks, and "The tally counts no more than 236" fails (run a14).
@end

@question 4700 0
**The last command.** 236 rocks are kept. At which byte of the commands' buffer does the command at the last slot
start?
@hint
The slots are 0 to 235; each command is 20 bytes.
@worked
235 × 20 = 4700. The buffer holds 512 commands, 10240 bytes, so a count of 512 still fits.
@end

**Write** `cull.comp`:

- local size 64;
- the README's `Rock`, a `Shape` of four `uint`-sized members, and a `Command` of `VkDrawIndexedIndirectCommand`'s
  five;
- the rocks at binding 0 and the shapes at 1, `readonly`;
- the commands at 2, `writeonly`;
- the count at 3;
- the five planes as the push constant block.

Its edge cases:

- an invocation whose rock is 512 or more returns;
- a rock outside any one plane by more than its radius returns before it touches the count;
- the slot is what `atomicAdd` returns;
- the command goes at that slot, never at the rock's own number.

**The contract.** `"cull"` checks the dispatch against the device's limits (`ValidateDispatch`,
[Lesson 55](lesson:55#step-11), Step 11), returns `NotSupported` with the first problem it lists, and builds the
compute pipeline. Each frame sets the count to 0, makes the shader wait for that, runs 8 groups, and makes the count
readable by the CPU; `Cleanup` logs `the culling kept K of 512 rocks`.

The commands' buffer is storage for the shader and indirect for Step 13's draw: `BufferBuilder`
([Lesson 15](lesson:15#step-10), Step 10) makes it, 512 × 20 bytes. The count is storage, indirect and transfer
destination, for the fill: a `HostBuffer` of one 0, so the CPU can read it at the end. The fill is
`vkCmdFillBuffer` of its 4 bytes; `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from
`ALL_TRANSFER`'s transfer write to the compute stage's storage read and write makes the shader wait for it (Step 4,
case 8). After the dispatch, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15). `Cleanup` runs after
the last frame, with the device idle: it calls `Invalidate()` on the count, copies its `uint32_t` from `MappedData()`,
and logs it, as [Lesson 58](lesson:58#step-16)'s App A read its result (Step 16).

@figure invocation

@byhand
Q: The centre tested, not the sphere?
A: 229 rocks kept: "A rock half below the picture is still drawn" (rock 400, above) and "The tally counts all 236 rocks"
fail, 7 of 9 (run a01).
Q: The near plane tested too?
A: Rock 0 is culled: 235 kept, and "The rock drifting past the lens is drawn" fails with the tally's first check (run
a20).
Q: The planes not divided by their lengths?
A: The sums are no distances: 234 kept, the model's count for this mistake, and "The tally counts all 236 rocks" fails
(run a04).
Q: The count read, added to and written back, with no `atomicAdd`?
A: `RunApps` stops at stage 3: "Each kept rock takes its slot atomically" finds no `OpAtomicIAdd` in the compiled shader
(run a06).
Q: Every rock given a command, the culled ones with 0 instances?
A: The same picture, from a count of 512: "The tally counts no more than 236" fails (run a07).
Q: No fill?
A: The checks read the second frame: 472, twice 236, and "The tally counts no more than 236" fails (run a08).
Q: No barrier after the fill?
A: Stage 4 stops on "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads
VkBuffer 0xf000000000f[count], which was previously written by vkCmdFillBuffer." (run a10; the handle differs from
machine to machine). From `CLEAR` alone it passes (run a12, Step 4's Deeper box).

**Also required.** The commands `writeonly`, the rocks and the shapes `readonly`: no check reads these words, and the
layer goes by the shader's instructions (Step 4's Deeper box); checked only by reading.

@nudge
What must an invocation know before it may touch the count at all?

@nudge
`atomicAdd` returns a number. What is that number to this rock, and where does its command go?

@mine

@seen Every stage runs now. The picture is Step 11's, drawn by the CPU's 513 draws; the log has what the GPU decided:
`the culling kept 236 of 512 rocks`, the model's count. The checks that fail are the tally's two.

## Step 13 · One call draws what was kept {think sim=13}

Three more features of the device, the call checked in `MakeCull`, a barrier after the dispatch, and in the rendering
one `vkCmdDrawIndexedIndirectCount` in place of the loop over the rocks. The checks of the call, by numbers, with your
Lesson 82 functions:

```
IndirectLimits limits{true, true, 4294967295u};      // this device: multiDrawIndirect, first instances, the count's limit
VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
std::vector<std::string> fine = ValidateIndirectDraw(10240, usage, 0, 512, 20, 20, limits);   // empty
limits.multiDrawIndirect = false;                     // a device made without the feature
std::vector<std::string> one = ValidateIndirectDraw(10240, usage, 0, 512, 20, 20, limits);    // one problem: "512 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)"
```

**The contract.** The device requires `multiDrawIndirect`, `drawIndirectFirstInstance` and `drawIndirectCount`;
`"cull"` returns `NotSupported` with the first problem `ValidateIndirectDraw` finds, or when first [[instances]] must be
0. Each frame, after the dispatch, the draw waits for the shader's writes, and one call draws the commands the count
names: from offset 0, the count from offset 0, at most 512, 20 bytes apart.

`vkCmdDrawIndexedIndirectCount` ([Lesson 83](lesson:83#step-4), Step 4) reads a count from one buffer, then that many
commands from another, each `stride` bytes after the one before. It draws each as `vkCmdDrawIndexed` would with its
five numbers, and never reads more than its `maxDrawCount`. `drawIndirectCount` (Vulkan 1.2) is the call itself.
`drawIndirectFirstInstance` allows a first [[instance]] other than 0, and every command here has its rock's number
there. `multiDrawIndirect` is asked for though no rule of this call names it (Step 4, case 12). A GPU without it has a
`maxDrawIndirectCount` of 1. And Lesson 82's `ValidateIndirectDraw`, written for `vkCmdDrawIndexedIndirect`, the call
without a count, refuses 512 draws without it.

`QueryIndirectLimits` ([Lesson 82](lesson:82#step-7), Step 7) reads what the GPU allows; keep each of its two features
only if this device was made with it, which `Features().IsEnabled`, given the member, says. `ValidateIndirectDraw`
([Lesson 82](lesson:82#step-8), Step 8) then lists what the call would break for up to 512 commands: the buffer's usage
and size, the stride, the number of draws. The commands are written on the GPU, where `FirstInstanceViolations`
([Lesson 82](lesson:82#step-9), Step 9) cannot look, so the app stops if first [[instances]] are not allowed. The draw
reads both buffers as its parameters, at the `DRAW_INDIRECT` stage with `INDIRECT_COMMAND_READ`
([Lesson 82](lesson:82#step-4), Step 4): a barrier from the shader's storage writes to that read goes after the
dispatch. The planet keeps its own `vkCmdDrawIndexed`.

@figure frame_a

@byhand
Q: A stride of 16?
A: Stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-stride-03142` (run a33).
Q: `vkCmdDrawIndirectCount`, the call for commands that are not indexed?
A: Each command's five numbers are read as four: six checks fail, 3 of 9 (run a32).
Q: A `maxDrawCount` of 64?
A: The first 64 commands are drawn and no more: four checks fail, 5 of 9 (run a36).
Q: The device made without `drawIndirectCount`?
A: Stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-None-04445` (run a34).
Q: Without `multiDrawIndirect`?
A: The app's own check ends `Setup` with the trace's problem, and stage 4 shows exit code 1 (run a41).
Q: Without `drawIndirectFirstInstance`, and without the app's check of it?
A: Every check passes and the layer says nothing (run a42): the layer's checks that `RunApps` runs with do not read
commands the GPU wrote, and this GPU drew from each first instance anyway. The specification leaves it undefined: "If
the drawIndirectFirstInstance feature is not enabled, firstInstance must be 0"
(`VUID-VkDrawIndexedIndirectCommand-firstInstance-00554`). With the check, `Setup` stops (run a37). Checked only by the
app's own check, and by reading.
Q: The count's buffer without the indirect usage?
A: Stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-countBuffer-02715` (run a38): `ValidateIndirectDraw` checks only
the commands' buffer. The commands' buffer without it: the app's own check, "the buffer was made without
VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (VUID-vkCmdDrawIndexedIndirect-buffer-02709)" (run a35).
Q: No barrier after the dispatch?
A: Stage 4 stops on "vkCmdDrawIndexedIndirectCount(): READ_AFTER_WRITE hazard detected. vkCmdDrawIndexedIndirectCount
reads {os|indirect VkBuffer 0xe000000000e[commands], which was previously written by vkCmdDispatch.|draw count VkBuffer 0xf000000000f[count], which was previously written by vkCmdFillBuffer.}" (run a11; the handle
differs from machine to machine).
Q: The slot as each command's first instance?
A: The commands draw other rocks in other places: four checks fail (run a05). Which rocks depends on the order the
invocations took their slots, and that can change from run to run: here 5 of 9, in each of three runs.
Q: The planet's draw with first instance 0?
A: The planet's mesh is drawn as object 0, at rock 0's place and size: "The planet hides the rocks behind it" fails (run
a43).

**Write** the features, the checks in `MakeCull`, the barrier and the call; remove the loop, and with it the CPU's list
of each rock's shape.

@nudge
`ValidateIndirectDraw` takes the limits. Which two of them must you lower first, and from what does this device say
whether to?

@nudge
The barrier's second half: which stage reads the commands, and with which access?

@mine

@seen The same picture, and the same checks as after Step 12: the rocks are now drawn from the commands the GPU wrote.
What changed is not in the picture: the frame records one call where it recorded 512.

## Step 14 · The tally {quick sim=14}

Two shaders, `tally.vert` and `tally.frag`, a step of `Setup`, `"tally"`, and one more draw at the end of the
rendering. Along the bottom 32 rows, a strip, and on it a bar one pixel long for each rock the culling kept.
The bar's far corner, for a count of 236:

```
glm::vec2 from{0.f, 488.f}, size{236.f, 16.f};       // the bar: from (0, 488), the count long, 16 high
glm::vec2 corner = from + glm::vec2(1.f, 1.f) * size;  // (236, 504): the unit square's corner (1, 1), scaled
glm::vec2 clip = corner / 256.f - 1.f;                 // (-0.078, 0.969): a pixel over 256, less 1
```

**The contract.** One draw of 6 vertices and 2 [[instances]] through the whole target's viewport:

- [[instance]] 0, the strip, 512 by 32 from (0, 480), `20242C`;
- [[instance]] 1, the bar from (0, 488), 16 high and the count long, `FFB000`.

The barrier after the dispatch also makes the vertex shader's read of the count wait.

The count is the one thing that says the culling happened, and that it happened once. `tally.vert` reads it from
binding 3, which gains the vertex stage, and picks a corner of a unit square, two triangles, by `gl_VertexIndex`. The
target is 512 wide and high, so a pixel over 256, less 1, is in clip coordinates. The scene was drawn through 480
rows: `Frame::SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12) sets both back to the whole target. A
barrier's second half covers only the accesses it names, so the barrier after the dispatch gains the vertex stage's
storage read beside the draw's. The tally's pipeline has no depth test and no depth write, but it is used in a
rendering that has a depth attachment, so it names the depth format.

@byhand
Q: The tally drawn through the scene's viewport?
A: It is squeezed into the scene's rows: three checks fail, the tally's two among them, 6 of 9 (run a46).
Q: The barrier for the draw's read alone, the vertex shader's read left out?
A: Every check passes and the layer says nothing (run a15): checked only by reading.
Q: The tally's pipeline without the depth format?
A: Stage 4 stops on `VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08914` (run a45).

**Also required.** "The tally counts all 236 rocks" reads the bar's last pixel, (235, 496), and "The tally counts no
more than 236" the strip beside it, (236, 496): a count one out fails one of them.

**Write** `tally.vert`, `tally.frag`, `"tally"` and the draw.

@mine

@seen

## Step 15 · App B: the app, and a sky {quick sim=15}

App B's first form, Step 9's again with another name and another colour: the whole target cleared to the sky,
`B7D4EC`.

```
Colour sky = Colour::FromHex(0xB7D4EC);         // sky: r 0.718, g 0.831, b 0.925
VkClearColorValue clear = sky.AsClearColor();   // clear.float32: 0.718, 0.831, 0.925, 1: stored as 183, 212, 236
```

**The contract.** `Setup` makes, in one named step `"device"`, a device whose queue family can draw. Each frame clears
the whole target to `B7D4EC`, leaves it in `FinalLayout()`, and submits once.

Nothing of App A is reused: another folder, another class, `Apps::Forest` in `Source/Forest.hpp` and
`Source/Forest.cpp`. Write it again rather than copy it.

**Write** `main.cpp`, `Forest.hpp` and `Forest.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 18 writes.

## Step 16 · The forest, whole, with depth reversed {think sim=16}

Five more steps of `Setup`, `"pool"`, `"trees"`, `"depth"`, `"set"` and `"land"`, the option `--seed`, and two
shaders, `land.vert` and `land.frag`. A frame draws the land and then all 512 trees as the [[instances]] of one draw.
The colours are stand-ins for now, one for each kind of [[surface]]: Step 17 brings the materials. Depth, standard and
reversed, by numbers:

```
glm::mat4 reversed = Perspective(glm::radians(50.f), 1.f, 500.f, 0.1f);   // the far plane given first, then the near
glm::vec4 nearest = reversed * glm::vec4(0.f, 0.f, -0.1f, 1.f);           // depth nearest.z / nearest.w: 1, the near plane
glm::vec4 farthest = reversed * glm::vec4(0.f, 0.f, -500.f, 1.f);         // depth 0, the far plane
glm::mat4 standard = Perspective(glm::radians(50.f), 1.f, 0.1f, 500.f);   // depth 0 at the near plane, 1 at the far
glm::vec4 rock = standard * glm::vec4(0.f, 0.f, -400.f, 1.f);             // depth 0.99995005
glm::vec4 snow = standard * glm::vec4(0.f, 0.f, -399.97f, 1.f);           // 0.03 nearer: the same float, 0.99995005
```

**The contract.** `"pool"` puts the README's tree and then its land into one vertex buffer and one index buffer.
`"trees"` refuses a target that is not 512 by 512 and puts `MakeForest(seed)`'s 513 objects into a storage buffer. The
depth buffer is `D32_SFLOAT`. Each frame clears depth to 0, tests `GREATER`, and draws the land as object 512, then
the tree mesh in 512 [[instances]] from 0.

Two [[surfaces]] 0.03 apart, 400 from the camera, get the same 32-bit float under standard depth. A depth buffer
stores a + b / d for a distance d ([Lesson 43](lesson:43#step-1), Step 1), and almost all its range is used up close
to the near plane. Each mountain's snow is such a [[surface]], 0.03 in front of its rock. Reversed, the far depths are
small numbers, where floats are dense ([Lesson 43](lesson:43#step-2), Step 2): 5.001e-05 for the rock and 5.003e-05
for the snow. Reversed depth is three changes ([Lesson 43](lesson:43#step-6), Step 6):

- the projection given the far plane where the near one goes, so that depth 1 is near and 0 is far;
- the depth buffer cleared to 0, the far plane now;
- the test turned round, `GREATER`.

And a float buffer, `D32_SFLOAT`: the gain is the floats' density near 0, which a fixed-point buffer does not have
([Lesson 43](lesson:43#step-3), Step 3).

Every tree is the same mesh, so one `vkCmdDrawIndexed` of 512 [[instances]] draws them all, and `gl_InstanceIndex`,
from the first [[instance]], 0, to 511, is the tree. The land is object 512: a "tree" of height and spread 1 at the
origin. It is drawn with first [[instance]] 512, its first index 54 and vertex offset 42 (the tree's 54 indices and 42
vertices come before it). `land.vert` is plumbing from the README: the position is the foot plus the mesh position
times (height × spread, height, height × spread), and the normal divided by that same vector. It passes on `uv.y` as
how far up, and `uv.x` as what the vertex is, `flat`. `land.frag` picks a stand-in colour by what the vertex is.

@byhand
Q: Standard depth, cleared to 1, `LESS_OR_EQUAL`?
A: Only "A mountain's snow is in front of its rock" fails: the snow and its rock get one depth, and the rock, drawn
after it, wins (run b30). Standard depth turned round by the viewport's depth range, 1 to 0, fails the same check alone
(run b31), as [Lesson 43](lesson:43#step-5), Step 5 said of a depth reversed afterwards.
Q: The depth buffer cleared to 1?
A: Nothing is nearer than 1 with `GREATER`: nothing is drawn, and all ten checks fail (run b32).
Q: The projection reversed, the clear and the test left at 1 and `LESS_OR_EQUAL`?
A: The farthest surface wins every pixel: seven checks fail, the pine's and the snow's among them (run b33).
Q: Reversed depth in `X8_D24_UNORM_PACK32`, or in `D16_UNORM`?
A: The snow's check fails, each alone (runs b35 and b34); standard depth in 24 bits, the same (run b36).

**Also required.** The land drawn with first [[instance]] 512, the trees with 512 [[instances]] from 0. No run of this
app changes it (App A's run a43 is the same mistake there), so it is checked only by reading. The README's meshes,
forest and camera as they are: every check reads a pixel of this scene.

**Write** the five steps, the option, the two shaders with stand-in colours, and the frame's two draws.

@nudge
Which three things must change together for reversed depth, and what is the picture if only one of them does?

@nudge
The land is drawn by the same vertex shader as a tree. What must its row of the table hold so that the shader leaves
its vertices where they are?

@mine

@seen Still stopped at stage 3. Run the app yourself (`Apps\85b\Build\app.exe --frames 3`): a green forest, every crown
in the same green, and dark grey mountains with pale tops. The pale tops are this step's proof: each is a triangle of
snow 0.03 in front of its mountain, more than 400 away. The reference app after this step, run so here
(`renders/pictures.out`):

@image 85b-hand-step-16.png App B after Step 16, run by hand: one green for every tree, and the snow in front of each mountain's rock.

## Step 17 · A table of materials, and the seasons {think sim=17}

A step of `Setup`, `"materials"`, two functions, `AddMaterial` and `TurnSeason`, a table of 12 materials in a storage
buffer, and a `BindlessIndexAllocator` that says which rows are free. Every [[surface]] now takes its two colours from
the table, by a slot the app pushes, and each frame is drawn in a season. While frame 0 is drawn, the summer birch is
made ready, with your Lesson 41 allocator. The eight materials of `"materials"` have taken slots 0 to 7, the birch's 5:

```
BindlessIndexAllocator slots(12u, 1u);                // 12 rows, 1 frame in flight; slots 0 to 7 then taken
bool given = slots.Release(5u);                       // true: spring's birch row; frame 0 may still read it
std::optional<uint32_t> summer = slots.Acquire();     // 8: not 5, which waits
slots.EndFrame();                                     // frame 1 begins: frame 0 is over
std::optional<uint32_t> later = slots.Acquire();      // 5: free again
```

**The contract.** `AddMaterial` takes a slot from the allocator, writes the two colours into that row and no other,
and returns the slot, or `OutOfMemory` when the table is full. Each frame begins with `EndFrame`, is recorded with the
slots as they are, and after `Submit` calls `TurnSeason` for the next frame's season. There, a material whose colours
change gives its slot back and takes a new one.

[Lesson 41](lesson:41#step-1), Step 1: everything a draw may need is in one table, bound once, and the draw is told a
row's number. Here a row is two colours, and the numbers are eight push constants, one for each use: bark, pine,
birch, maple, ground, rock, snow, culled. `land.vert` works out a vertex's use from what it is and its tree's species,
looks up that use's slot, and hands it on, `flat`; `land.frag` mixes the row's two colours by how far up. `Acquire`
([Lesson 41](lesson:41#step-9), Step 9) returns a free slot or nothing; `Buffer::Write`
([Lesson 15](lesson:15#step-15), Step 15) writes bytes at an offset, here the slot times 32.

`Submit` hands the frame to the GPU and returns; the framework waits for it only after `ExecuteIteration` has returned
([Lesson 37](lesson:37#step-19), Step 19). The app uses that time to make the next season ready, while the GPU still
reads the old rows. So a slot given back must not be handed out at once ([Lesson 41](lesson:41#step-3), Step 3's slot
reused too early). `Release` ([Lesson 41](lesson:41#step-10), Step 10) makes it wait, and `EndFrame`
([Lesson 41](lesson:41#step-11), Step 11) frees it once the frame that read it is over. 12 rows are enough: 8 in use,
and up to 3 waiting. `renders/slots.out` follows the first three frames. The finished app ran nine frames, round the
year and into spring again, with no error (`renders/options.out`, `--frames 9`).

@figure slots

@byhand
Q: The shader takes the use's own number, 0 to 7, as the slot?
A: A number in a push constant is only a number: the row it names holds whatever was last written there. Nine of the ten
checks fail (run b20).
Q: A season's new slot not kept, the old one still pushed?
A: The next change gives that old slot back a second time. `Release` refuses it, and the app ends with "a slot given
back that was not in use", exit code 1 at stage 4 (run b21).
Q: The new colours written into the row just given back?
A: Seven checks fail, the season's three and four of the map's, whose colours come from the same table (run b22). Never
written: the same seven (run b26).
Q: The allocator made for 0 frames in flight?
A: A slot is free the moment it is given back: `Acquire` hands out a row the frame just submitted is still reading, and
winter's colours are written into it. The same seven fail, in each of three runs (run b25); with no allocator at all,
the new colours written over the old row, the same (run b27). Both are races between the CPU's write and the GPU's read:
here the write came first each time, and a GPU that read sooner could pass.
Q: No `EndFrame`, or no `Release`?
A: The slots given back never come round: the second change finds the table full, and the app ends with "the table of
materials is full", exit code 1 (runs b23 and b24).
Q: The next season made ready before the frame is recorded?
A: The third frame is drawn in winter: the same seven fail (run b28).

**Write** `"materials"`, `AddMaterial`, `TurnSeason`, the frame's `EndFrame` and push, and the shaders' lookup.

@details Need a reminder? `std::optional`
`std::optional<uint32_t>` holds a `uint32_t` or nothing. `if (!slot)` asks whether it is empty, and `*slot` is the
number inside.
@end

@nudge
After `Submit`, which season is the table made ready for, and how do you get its number from the frame?

@nudge
A material whose colours do not change between two seasons: what should `TurnSeason` do with its slot?

@mine

@seen Still stage 3. Run by hand, `Apps\85b\Build\app.exe --frames 3`: autumn, gold birches and red maples among the
pines; `--frames 1` is spring, `--frames 4` winter. The reference app after this step, with `--frames 3`
(`renders/pictures.out`):

@image 85b-hand-step-17.png App B after Step 17, run by hand with three frames: autumn.

## Step 18 · The culling, and one call for the trees {think sim=18}

`Shaders/cull.comp` for App B, new. In `Forest.cpp`, the six planes in a buffer, the commands and their count, the
set's bindings 2, 3 and 4, a step of `Setup`, `"cull"`, and the three features of Step 13. In the frame, a fill, a
dispatch and one `vkCmdDrawIndexedIndirectCount` in place of the draw of 512 [[instances]]. It is Steps 12 and 13
again, for trees: the second time, you know where each piece goes.

**The maths, whole.** No depth clamp here, so the volume is all of Step 5's table: six planes, row 2 among them. With
depth reversed, row 2 is the far plane and row 3 less row 2 the near one; the test needs neither name. The planes go
into a small storage buffer, not push constants. Step 19's fragment shader reads them too, and the push block is 96
bytes already (the matrix and eight slots), with more to come in Step 19. Six `vec4` more would make at least 192, and
a device has to allow only 128 (`maxPushConstantsSize`).

A tree's table entry has a foot, a height and a spread. Its sphere's centre is the foot raised by half the height,
and its radius 0.6 of the height: enough for the foot, the top, and the crown's widest ring at any spread the README
makes. Every tree is the pool's first mesh, so a command's first index and vertex offset are 0, and the tree's index
count is pushed; the tree's number is the first [[instance]]. One tree, with Step 16's camera:

```
Tree tree = MakeForest(85u)[29];                                     // foot (34.85, 0, 6.51), height 13.772
glm::vec3 centre = tree.foot + glm::vec3(0.f, 0.5f * tree.height, 0.f);   // (34.85, 6.886, 6.51): halfway up
float radius = 0.6f * tree.height;                                   // 8.263
glm::vec4 right = Plane(rows[3] - rows[0]);                          // (-0.906, -0.035, -0.421, 29.972)
float inside = glm::dot(glm::vec3(right), centre) + right.w;         // -4.595: its middle is off the right side
bool culled = inside < -radius;                                      // false: the sphere still reaches into the wedge
```

The same test over the forest keeps 142 trees, the model's count. Tree 29 is one of the 18 the centre alone would lose.

@question 6 0
**A sphere.** A tree 10 high. What is its sphere's radius?
@hint
0.6 of the height.
@worked
0.6 × 10 = 6, round a centre 5 above its foot. The sphere reaches from 1 below the foot to 1 above the top.
@end

@question 0.042 0.001
**Tree 0.** Its sum for the right plane is -6.302, its radius 6.260. How far outside the right plane is its sphere's
nearest point?
@hint
How far is the centre outside, less the radius?
@worked
6.302 - 6.260 = 0.042: culled, by the narrowest margin in this forest (`renders/model.out`, "the closest verdict").
@end

@question 96 0
**The planes' buffer.** Six planes, each a `vec4` of floats. How many bytes does the buffer hold?
@hint
A `vec4` is four 4-byte floats.
@worked
6 × 16 = 96 bytes, at binding 2, read by the culling and by Step 19's fragment shader.
@end

**Write** `cull.comp` for the trees:

- local size 64;
- the README's `Tree` and the `Command`;
- the trees at binding 0 and the planes at binding 2, `readonly`;
- the commands at 3, `writeonly`;
- the count at 4;
- one `uint` pushed, the tree's index count.

Its edge cases: as Step 12's, with six planes from the buffer and the sphere worked out from the tree.
Binding 1 is the materials', for the fragment shader: the culling's bindings are 0, 2, 3 and 4.

**The contract.** `"cull"` makes the planes' buffer, the commands and the count, checks the dispatch and the call
(Steps 12 and 13), and builds the pipeline. Each frame, after `EndFrame`: the fill, its barrier, the dispatch, the
barrier to the draw's indirect read and the host-read barrier; in the rendering, the land and then one
`vkCmdDrawIndexedIndirectCount` for the trees. `Cleanup` logs `the culling kept K of 512 trees`.

@byhand
Q: The centre tested, not the sphere?
A: 124 trees kept, 18 fewer, as many as the model loses; only "A tree whose sphere reaches into the wedge is kept" fails
(run b01).
Q: No test?
A: 512: only "A tree behind the camera is grey on the map" fails (run b02).
Q: Row 3 plus row 2 in place of row 2, OpenGL's near plane, which with depth reversed lies beyond the far plane?
A: The same 142 trees and the same picture to the pixel (`renders/pictures.out`): in this forest no verdict depends on
the far plane (run b11). Checked only by reading.
Q: The foot as the sphere's centre?
A: 143 kept, one tree more, a dot in colour on the map; every check passes, and 17 pixels differ from the finished app's
picture (run b08, `renders/pictures.out`). Checked only by reading.
Q: The slot as the command's first instance?
A: Four checks fail, two of the map's and the birches' and the maples' (run b03). The count read and written back:
`RunApps` stops at stage 3 (run b14).
Q: No fill?
A: The third frame's count is 426, three times 142. The draw reads the same 142 commands three times over and the
picture is right. No check of this app sees it, only the log (run b04). App A's tally catches the same mistake (run
a08).
Q: No barrier between the culling and the draw?
A: Stage 4 stops on a hazard at `vkCmdDrawIndexedIndirectCount` (run b05).

**Also required.** The three features and the checks of the dispatch and the call. No run of this app leaves one out
(App A's runs a34, a37 and a41 do), so here they are checked only by reading.

@nudge
Write the shader from Step 12's, from memory first. Which three lines differ?

@nudge
Which bindings does the culling read, and which one must it leave alone?

@mine

@seen Every stage runs now. The picture is Step 17's autumn, drawn from 142 commands: the log has
`the culling kept 142 of 512 trees`, the model's count. The checks that pass read the picture; the map's wait for
Step 19.

## Step 19 · The map: what the culling kept, from above {think sim=19}

A second camera, a second rendering in each frame, and three more push constants. In the 200 by 200 pixels from
(304, 8), the forest from straight above:

- the ground, darker where the main camera's planes leave it out;
- all 512 trees as grey dots;
- over them, in their own colours, the trees the culling kept, drawn by the same commands as in the picture.

The map's camera, by numbers:

```
glm::mat4 overhead = Orthographic(-150.f, 150.f, -150.f, 150.f, 200.f, 1.f) * LookAt({0.f, 100.f, 0.f}, {0.f, 0.f, 0.f}, {0.f, 0.f, -1.f});
glm::vec4 eye = overhead * glm::vec4(0.f, 0.f, 70.f, 1.f);   // x 0, y 0.467: the main camera's spot, below the middle
float row = 8.f + (eye.y + 1.f) * 100.f;                     // 154.7: the map's 200 rows start at row 8
float crown = 0.3f * (5.5f / 0.3f) * 200.f / 300.f;          // 3.67: a crown's radius in pixels, a dot about 7 across
```

**The contract.** After the picture, a second rendering keeps the colour and clears the depth to 0, through the map's
rectangle, with three draws:

- the land, its ground darkened by 0.55 outside the six planes;
- all 512 trees in the culled material;
- then the kept trees, by the same `vkCmdDrawIndexedIndirectCount` as the picture's.

The depth test is now `GREATER_OR_EQUAL`.

The picture cannot show what was culled: a culled tree is not in it. A second camera that sees everything can.
`Common::Orthographic` looks straight down on the forest's 300 by 300 units, given its depth range the other way
round, 200 then 1, as reversed as the main camera's. Up the map is -z, the main camera's way ahead. A coloured dot
must mean "the culling kept this tree", not "the CPU thinks it would", so the map's coloured trees are drawn by the
commands and count the GPU wrote. A kept tree's coloured copy lands exactly on its grey copy, at the same depth:
with `GREATER` it would lose to itself, so the test becomes `GREATER_OR_EQUAL`.

The three push constants:

- the dot's radius, which, when above 0, makes every crown that radius and the colours flat (the material's high
  colour, no sunlight);
- grey, which, when 1, gives every crown and trunk the culled material's slot;
- wedge, which, when 1, asks `land.frag` to test the ground's point in the world against Step 18's six planes, the
  same sum as the culling's, and darken it if it is outside any.

What stays bright is the ground the camera can see, and
a coloured dot outside it is a tree whose sphere reaches in. The second rendering loads the colour, clears its own
depth to 0, and sets the map's rectangle as viewport and scissor ([Lesson 24](lesson:24#step-5), Step 5).

@figure frame_b

@byhand
Q: The map's coloured trees drawn by the CPU's draw of all 512?
A: Every dot is in colour: "A tree behind the camera is grey on the map" fails (run b13).
Q: The kept trees drawn first, the grey ones over them?
A: The grey dots cover them: "A tree the camera sees is in colour on the map" and "A tree whose sphere reaches into the
wedge is kept" fail (run b06). The test left at `GREATER`: no coloured copy passes, and the same two fail (run b10).
Q: The map drawn on the picture's depth?
A: The same picture to the pixel (`renders/pictures.out`), and every check passes: in this scene each of the map's
pixels has a depth at least the picture's there (run b09). Another scene could hide the map behind it: checked only by
reading.
Q: The wedge off? The test turned round?
A: Off: "The map's ground is dark where the camera does not see" fails (run b07). Turned round, the ground dark inside
the wedge: "The map's ground is bright where the camera sees" fails (run b12).

**Also required.** The map's rectangle, camera, dot and flat colours as the README has them: the checks read single
dots, each about 7 pixels across. No run changes these numbers: checked only by reading.

**Write** the second camera, the push constants, the shaders' map paths and the second rendering.

@nudge
The three draws differ in one or two push constants. What does each one push, and in what order must they go?

@nudge
In `land.frag`, start with `inside` true. What does each of the six planes do to it?

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 85
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe
with validation layer 1.4.357, with the course's reference framework in place of yours. In a window,
`RunApps.bat 85a window` and `RunApps.bat 85b window`; both finished apps ran so here, each capture checked against its
spec, with no error and no hazard in the log (`renders/window.out`):

@terminal renders/window.out

The expected colours of both [[specs]] are the reference apps' on this GPU. A check of the tally or of the map reads a
flat colour to within 3 of 255. A check of a rock or of a tree reads a lit [[surface]], to within 8, at a pixel chosen
away from an edge. The planet's to within 10, the snow's to within 6, App B's ground in the picture to
within 3. They were run only on this GPU: a GPU that puts an edge one pixel elsewhere should still pass, but
that has not been tried.

Then try the options. App A: `--seed 7`, another belt; the tally's length is the log's count. App B: `--frames 1` is
spring, `--frames 4` winter, and `--seed 7` another forest. Each was run here on the finished apps
(`renders/options.out`): exit code 0, and no error. With `--seed 7` the belt kept 256 rocks and the tally was 256
pixels long. The pixel of the birch that a check reads was:

- rgb(126, 173, 76) at `--frames 1`, green;
- rgb(197, 157, 41) at `--frames 3`, gold;
- rgb(131, 123, 117) at `--frames 4`, bare, with the ground's pixel rgb(204, 210, 215), snow.

@box At work
Renderers cull a whole scene this way, usually with a count of tens of thousands. One compute pass tests every
object's bounds against the camera's planes. It writes a command for each object it keeps, with a first [[instance]]
that finds the object's data. The test rarely stops at the planes. Lesson 86 asks a second question: is the object
hidden behind something nearer? In a renderer that test usually sits in this same shader, after the planes, and its
verdict goes into the same count. A map like App B's is a debugging tool most engines have. Often the camera's planes
are frozen while the camera itself flies on, so that what the cull leaves out can be looked at from outside. And
the materials of a culled scene are picked by number for the reason App B's are: when the GPU decides what is drawn,
the CPU cannot bind a material between draws.
@end

# Where this shows up next

- [Lesson 86](lesson:86) is hierarchical depth and occlusion: culling what is on the screen but hidden, with a
  pyramid of the depth buffer.
