lesson: 85
title: Compute frustum culling
emoji: ✂
kind: Shader
time: about four and a half hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 84, about ten minutes. A colleague packs the predicates of eight objects one byte each, and
hidden objects are drawn while a seen one is not. Before you open a hint, say how many bits of a predicate the GPU
tests, and where they start.

@fixit 84a

# Before you start

@outcome
The first time the GPU culls: it decides, object by object, which objects are drawn at all. You build that twice
over, on your framework, and `RunApps` checks both. App A is an
asteroid belt round a planet: a compute shader tests the bounding sphere of each of 512 rocks against the planes of
the camera's volume, writes a draw command for each rock it keeps, and counts them; one
`vkCmdDrawIndexedIndirectCount` draws as many as it counted, and a tally along the bottom shows the count. App B is a
forest in autumn, culled the same way, with a map in the corner: every tree from above, in its own colours if the
culling kept it and grey if it did not. Measured first, on the course's GPU: three tests of an object against a
region, a command that names its slot instead of its object, a count never set back to 0, a command for every object,
and each barrier left out, with the validation layer's synchronization checks on.

**Time:** about four and a half hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Culling on the GPU {background}

Culling leaves out what cannot be seen. Done on the CPU, it decides every draw before recording it. Done on the GPU,
nothing is decided until the frame runs: a compute shader tests each object and, for each one it keeps, writes a draw
command (Lesson 82) into a buffer and adds 1 to a count in another. `vkCmdDrawIndirectCount` (Lesson 83, Step 4) then
reads the count and draws that many commands. The CPU records the same few commands every frame, however many objects
are kept.

@figure frame

Three things make it work, and each is measured below: the test, which decides what is kept; the slot, which
`atomicAdd` gives each kept object, so that many invocations write commands at once without two taking one place; and
the order, the count set to 0 before the shader adds to it and the barriers between the fill, the shader and the draw.

## Step 2 · Measured: three tests {background}

64 objects on an 8 by 8 grid, centres from -0.875 to 0.875 a quarter apart, each with a bounding circle of radius
0.15. The region is -0.5 to 0.5 on both axes: smaller than the screen, so that what the culling keeps and what it
leaves out can both be seen. Each object is a small triangle at its centre, its red channel its number plus 1, so the
picture says which objects were drawn (`renders/measure85.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`). That run was made with validation layer 1.3.275; under layer 1.4.357, the one the apps run with,
the program printed the same lines for Steps 2 and 3 (`renders/make14.out`), and Step 4 says where the two differ:

@terminal renders/make.out 1-35

@figure tests

The circle kept 32. Its test is the distance from the centre to the region's nearest point, the centre clamped between
the region's corners, against the radius. The centre alone kept 16: every object across an edge was culled, though
part of its circle is in the region; in a renderer, an object that vanishes while some of it is still on the screen.
The centre against the region grown by the radius kept 36: the four diagonal objects too, whose circles stop short of
the region's corners. That test never culls what can be seen, so it is safe; it only draws a few objects more.

## Step 3 · Measured: the slot and the count {background}

Case 1 again, with the commands' first [[instances]] printed; then the slot written as the first [[instance]] instead of the
object; then three frames with the count never set back to 0; and last, every object given a slot and a command, the
culled ones an [[instance]] count of 0, as Lesson 82, Step 4's shader wrote its commands:

@terminal renders/make.out 2-4

@terminal renders/make.out 36-58

@terminal renders/make.out 105-115

Each kept object took the next slot from `atomicAdd`; here the slots came in the objects' order, 10, 11, 12 and on,
though nothing in Vulkan promises an order, and the draw needs none. With the slot as the first [[instance]], 32 objects
were drawn, the right number in the wrong places: the vertex shader places object `gl_InstanceIndex`, and slots 0 to 31
are objects 0 to 31, the top half of the grid. And without the fill, the count went 32, 64, 96: the shader only adds.
The picture stayed right here, because the objects did not move: slots 0 to 63 held the same commands twice, and the
draw read no more than its `maxDrawCount` of 64. In the third frame the shader's slots were 64 to 95, past the end of a
buffer of 64 commands: writes there Vulkan does not define without robustness (Lesson 78). And had the objects
[[moved]], slots 0 to 31 would still have held the first frame's commands, and the draw would have drawn them.

With every object given a command, the picture was case 1's, but the count was 64: the draw read 64 commands to draw
32 objects, and the 32 with an [[instance]] count of 0 drew nothing. That is right, and it is what Lesson 82, Step 4
did; but then the count is always the number of objects, whatever the culling kept. The count says how many were kept
only when only the kept objects take a slot.


## Step 4 · Measured: the barriers {background}

The same frame with the validation layer's synchronization checks on, then with each barrier left out, then with the
fill recorded after the dispatch. These runs were made with layer 1.3.275:

@terminal renders/make.out 59-100

With both barriers, nothing was reported. Without the barrier to the draw, the layer reported the draw's read of the
commands after the shader's write, and its read of the count after the fill's. Without the barrier after the fill, it
reported the shader's read of the count. In cases 6 to 10 the picture had case 1's objects every time: the course's
GPU runs one command after another, so a missing barrier shows only in the layer's report. And there is a picture in
every case because the program's own messenger returns `VK_FALSE` (`renders/measure85.cpp`): the layer reports a call,
and the call still runs. The messenger of your framework's tests returns `VK_TRUE`, and there the layer stops the call
it reports.

Case 9 is the barrier after the fill from `CLEAR` instead of `ALL_TRANSFER`. The specification (Vulkan-Docs 1.4.357)
says a fill "is treated
as a "transfer" operation for the purposes of synchronization barriers" (the specification's page for
`vkCmdFillBuffer`), and `CLEAR` "specifies the execution of clear commands", where "clear commands" is the
specification's chapter of that name, the chapter `vkCmdFillBuffer` is in. So by the specification the barrier from
`CLEAR` covers the fill. Layer 1.3.275 counted the fill as a copy, `SYNC_COPY_TRANSFER_WRITE`, and so reported
the shader's read of the count, as in case 8. `ALL_TRANSFER` is the copy, blit, resolve and clear stages together,
with the copy of acceleration structures (the registry, `vk.xml`, from which the specification's list is made; 1.3.275
and 1.4.357 say the same), so it covers the fill whichever of them it is counted in.

Case 11 is the fill in the wrong place, after the dispatch: the layer reported the fill's write after the shader's read
of the count, and the draw's read of the count after the fill's write. Here the picture showed it too: the fill set
the count back to 0 after the shader had counted, the draw read 0, and no object was drawn.

Case 10 is case 7 with the commands' binding declared without `writeonly`: layer 1.3.275 then reported the count and
not the commands. Lesson 82, Step 4 met the same with that layer. And in case 7 the count's report names the fill as
the count's last writer, though the shader's `atomicAdd` wrote it afterwards: the layer did not count that add as a
write. Its silence is no proof that a barrier is there.

Case 12 is case 1 on a device made without the `multiDrawIndirect` feature:

@terminal renders/make.out 101-104

One `vkCmdDrawIndirectCount` drew 32 commands, and the layer said nothing. That is the specification, not luck. The
feature's own words (Vulkan-Docs 1.4.357, the chapter on features) are about the two calls without a count: "If this
feature is not enabled, the drawCount parameter to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be
0 or 1." The calls with a count have no such rule. What ties them to the feature is a limit: "The
maxDrawIndirectCount member of the VkPhysicalDeviceLimits structure must also be 1 if this feature is not supported",
and the count such a call reads "must be less than or equal to VkPhysicalDeviceLimits::maxDrawIndirectCount"
(`VUID-vkCmdDrawIndirectCount-countBuffer-02717`). The course's GPU supports the feature, and its limit is
4294967295 whether a device enables the feature or not (`renders/limits.out`): 32 is within it. On a GPU that does
not support the feature, the limit is 1, and a count of 32 would break that rule. Step 13 comes back to this.

The program was run again on 15 November with the same layer, and printed `renders/make.out` line for line
(`renders/make275.sh`, `renders/make275.out`).

The apps of this lesson run under another layer, 1.4.357, the one `RunApps` finds on the course's machine. Measured
again with it (`renders/make14.sh`; everything in `renders/make14.out`, the layer's words in `renders/words14.out`),
cases 1 to 6, 12 and 13 came out as before, and cases 7 to 11 otherwise. Asked as these runs ask, with the
synchronization feature alone:

@terminal renders/make14.out 65-90

Layer 1.4.357 counts what a shader reads and writes through its descriptors only with a setting,
`syncval_shader_accesses_heuristic`, off by default, which your framework turns on ([Lesson 37](lesson:37#step-14),
Step 14). Without it, every report here is the draw's read of the count after the fill's write; the commands, which
only the shader writes, are in none of them, and case 9 passes. With the setting on:

@terminal renders/make14.out 169-207

Case 7 has its two reports again, and case 8 is reported where it happens, at the dispatch. Two cases came out unlike
layer 1.3.275's. Case 9 passes: this layer counts the fill at the `CLEAR` stage, as the specification's words say, so a
barrier from `CLEAR` covers it; `ALL_TRANSFER` covers it under either layer, and it is what the apps use. And case 10
is reported exactly as case 7: this layer goes by the shader's instructions, a store into the commands, and
`writeonly` changes nothing it reports. One thing is the same in both [[layers]]: the count's report in case 7 names the
fill, not the shader's `atomicAdd`, as the last write.

## Step 5 · From a square to a camera: six planes {background}

Steps 2 to 4 culled against a square on the screen, so that what was left out could be seen. A renderer culls against
what the camera can see, and Lesson 24, Step 2 already says what that is. A position is inside the view volume when,
in clip coordinates, -w <= x <= w, -w <= y <= w and 0 <= z <= w. Clip coordinates are the camera's matrix times the
position in the world, so each of the six inequalities is a plane in the world.

Take the first, -w <= x, or x + w >= 0. With M the camera's matrix (projection times [[view]]) and p a position, x is row
0 of M times (p, 1) and w is row 3 times (p, 1). So x + w is (row 0 + row 3) times (p, 1): four numbers, (a, b, c, d),
and the inequality reads a p.x + b p.y + c p.z + d >= 0. That is a plane, with the inside on its positive side. The
six planes are six sums or differences of rows:

| The inequality | The plane's four numbers | With `Common::Perspective`, it is |
|---|---|---|
| -w <= x | row 3 + row 0 | the left side |
| x <= w | row 3 - row 0 | the right side |
| -w <= y | row 3 + row 1 | the top (y runs down in clip coordinates) |
| y <= w | row 3 - row 1 | the bottom |
| 0 <= z | row 2 | the near plane |
| z <= w | row 3 - row 2 | the far plane |

The fifth is row 2 alone, because Vulkan's z starts at 0 (Lesson 24, Step 2); OpenGL's volume has -w <= z there, and
its near plane is row 3 + row 2. A plane's four numbers may be scaled by anything positive without [[moving]] the plane.
Divided by the length of (a, b, c), they make that sum a distance: how far p is inside the plane, in the world's
units, negative when it is outside.

@figure planes

An object is tested by a sphere round it: a centre and a radius. The sphere is wholly outside a plane when its centre
is more than its radius outside, that is, when the distance is less than minus the radius. Outside any one plane, the
object is culled; otherwise it is kept. This is Step 2's third test, the region grown by the radius: a sphere near a
corner of the volume can be outside the volume and still inside every plane's reach, and it is kept. The test never
culls what can be seen, and it costs six dot products.

Two things about the volume change the planes, and each app has one.

- **Depth clamp** (Lesson 24, Step 6) turns off clipping at the near and the far plane: what is nearer than the near
  plane is drawn, at depth 0. A culling test must leave out only what the rasteriser would not have drawn, so with
  depth clamp on the near plane is not tested. The four sides still cull everything behind the camera: a point there
  has w below 0, and no x lies between -w and w (Lesson 24, Step 2). The far plane is still tested when the depth
  buffer is cleared to 1 and the test is `LESS`: what lies beyond is clamped to depth 1, and 1 is not less than 1. App
  A's volume is this one.
- **Reversed depth** (Lesson 43, Step 6) makes z = w the near plane and z = 0 the far one. The six inequalities are the
  same six; only the names of the last two change places, and a test of all six needs no name. App B's volume is this
  one.

## Step 6 · Two apps: a belt, and a forest with its map {background}

**App A is an asteroid belt.** A planet with a ring of 512 rocks, seen from just above the ring. Every rock is one of
three meshes kept in one pool (Lesson 83, Step 1), turned, scaled and placed by its entry in a table: a centre, a
radius, a colour, a shape. Three rocks are placed by hand, and the README gives the rest from a seed. Rock 0 drifts
past the lens, nearer than the near plane; rock 1 lies across the near plane; rock 2 is a stray beyond the far plane.

Each frame, a compute shader runs one invocation a rock: Step 5's test of the rock's sphere against five planes, the
near plane left out because the pipeline draws with depth clamp; and for a rock it keeps, Step 3's slot from the
count, and an indexed draw command there: the mesh's indices and vertices in the pool, one [[instance]], and the rock's
number as the first [[instance]]. One `vkCmdDrawIndexedIndirectCount` then draws as many commands as the shader counted.
The planet is drawn by a draw of the CPU's own. Along the bottom, a tally: a bar one pixel long for each rock kept,
drawn by a vertex shader that reads the count.

@figure frame_a

Culling to the camera leaves out only what is not in the picture, so the picture cannot show whether it happened: the
tally does. The scene's viewport is the 480 rows above it, and the camera's aspect is that viewport's.

**App B is a forest.** 512 trees round a clearing, mountains far behind with snow on their tops, and a camera that
sees a wedge of it. The trees are culled as the rocks are, against all six planes, and drawn by the same kind of
call. In the corner, a map: the same forest from straight above, through a second, orthographic camera. The ground is
drawn darker where the main camera's planes leave it out; every tree is drawn as a grey dot; then the trees the
culling kept are drawn again, by the very commands the culling wrote, in their own colours. A coloured dot is a tree
that will be drawn; a grey one was culled.

@figure frame_b

Two older lessons make App B's picture. Every [[surface]] takes its two colours from one table of materials, by a slot
number, and the slots come from Lesson 41's `BindlessIndexAllocator`. Each frame is a season; while a frame is being
drawn the app writes the next season's materials, into slots that frame does not read, and the checks read the third
frame, autumn. And the depth
buffer is reversed (Lesson 43): 1 at the near plane, 0.1 from the camera, and 0 at the far one, 500 away. Each
mountain's snow is a triangle 0.03 in front of its rock, more than 400 from the camera, where standard depth cannot
tell the two apart.

@image 85a-step-14.png,85b-step-19.png App A (left): the planet, the rocks the culling kept, and the tally, 236 pixels long. App B (right): the forest in autumn, and its map: the wedge the camera sees, the kept trees in colour, the culled ones grey.

**What should the counts be?** `renders/model.py` is a model of both scenes on the CPU, written apart from the apps:
each README's objects from the seed, each camera's matrix, Step 5's planes and test, and the same test done wrong in
the ways Step 2 measured and in the ways Step 7 measures in the apps. Everything it printed (`renders/model.out`):

@terminal renders/model.out

The model keeps 236 rocks and 142 trees. What the two finished apps logged, each run as `RunApps` runs it
(`renders/appvariants.out`):

@terminal renders/appvariants.out 9-9

@terminal renders/appvariants.out 18-18

The culling on the GPU kept as many as the model, in both. The model's other lines say what each wrong test would
change, and Step 7 measures them in the apps: the centre alone loses 7 rocks, among them rock 400, half below the
picture; the near plane loses rock 0 alone; without the far plane the stray rock 2 is kept, and drawn nowhere.

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` printed, without the explanations under each failed check, is in `renders/appvariants.out`). They were
measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). App A has nine checks of the
picture and one of its shader, App B ten of the picture and one of its shader. "Kept" is the app's own line in the
log, where the run got that far:

| Run | Lesson | The change | Kept | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|---|
| a01 | 85 | the centre tested, not the sphere | 229 | stage 5, 7 of 9 | the rock half below the picture; the tally counts all 236 |
| a02 | 85 | no test: every rock kept | 512 | stage 5, 8 of 9 | the tally counts no more than 236 |
| a03 | 85 | the sphere with twice its radius | 249 | stage 5, 8 of 9 | the same |
| a04 | 85 | the planes not scaled | 234 | stage 5, 8 of 9 | the tally counts all 236 |
| a14 | 85 | the far plane left out | 237 | stage 5, 8 of 9 | the tally counts no more than 236 |
| a05 | 85 | each command's first [[instance]] its slot | 236 | stage 5, 5 of 9 | the rock half below, its own rock, the block, the viewport's shape |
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
| b25 | 41 | the allocator for 0 frames in flight | 142 | stage 5, 3 of 10, in three runs of three | the same seven |
| b27 | 41 | no allocator: the old row written over | 142 | stage 5, 3 of 10, in three runs of three | the same seven |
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

The lessons are those each mistake belongs to: this lesson's (85), and the older ones the apps use, with Lesson 55's
dispatch and Lesson 21's depth test, which App A needs too.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. The counts say what the picture cannot: a01, a03, a04
and a14 keep the model's numbers for those tests in Step 6, 229, 249, 234 and 237, and the tally is what fails. Which
checks fail says which number is wrong: a `vertexOffset` or a `firstIndex` of 0 costs the blocks, a `maxDrawCount` of
64 every rock after the 64th command.

Four kinds of mistake are caught at stage 4, before any picture is checked. A barrier left out (a10, a11, b05): the
layer's synchronization validation reports the hazard, while the count is right: this GPU runs one command after
another, and the framework's own messenger, the one these runs use, returns `VK_FALSE`, so the call the layer reports
still runs, and the run fails at its end, on the number of errors. The fill after the dispatch (a09) is reported too; there the count was 0, and nothing would have been
drawn. A call the device may not make (a33, a34, a38, a45): the validation layer reports it. A call the app itself
refuses before it records anything (a22, with your Lesson 24 rule; a35 and a41, with Lesson 82's
`ValidateIndirectDraw`; a37, with the app's check of the feature): `Setup` fails, and the run ends with exit code 1. And a slot used wrong where the allocator notices (b21, b23, b24): the app's own error ends the run.

Two of the runs are races, b25 and b27: the CPU writes next season's colours into a row the frame just submitted is
still to read. Each was run three times; each time the write came first, and the same seven checks failed. A GPU that
read the table sooner could pass.

Seven changes pass, each for a reason said where the code is written. The fill's barrier from `CLEAR` (a12): this layer
counts the fill at that stage (Step 4). The tally's read left out of the barrier (a15), and the first-instance feature
not asked for with the app's check of it gone (a42): the layer does not see either, and this GPU draws right anyway;
both are checked only by reading them. No fill in App B (b04): its picture is right with the count three times too
large, and only its log says so; App A's tally catches the same mistake (a08). The foot as the sphere's centre (b08):
one more tree is kept, a dot on the map that no check reads: 17 pixels differ from the finished app's picture. Row 3
plus row 2 (b11) and the map on the picture's depth (b09): the same picture to the pixel, in this scene, 0 pixels
differing. Each capture was compared with the finished app's by `renders/pictures.sh` (`renders/pictures.out`).

# Part 2 · Where the code goes

## Step 8 · Two apps, eight files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/85a/Source/` (new) | `main.cpp`, `Belt.hpp`, `Belt.cpp`, `Shaders/rock.vert`, `Shaders/rock.frag`, `Shaders/cull.comp`, `Shaders/tally.vert`, `Shaders/tally.frag` | 9 to 14 |
| `Apps/85b/Source/` (new) | `main.cpp`, `Forest.hpp`, `Forest.cpp`, `Shaders/land.vert`, `Shaders/land.frag`, `Shaders/cull.comp` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, the scene with every number, the options, the
checks, and the blocks of code that make the scene, to copy as they are: the checks depend on them) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, `Cleanup` runs once after the last, and `main.cpp` is the one line
that runs it. The meshes, the matrices and the random numbers come from the framework's Common module
(`Common/Shapes.hpp`, `Common/Maths.hpp`, `Common/CpuRandom.hpp`), which is shipped with it and has no lesson. Each
app also uses two older lessons, where it needs them:

- App A uses [Lesson 83](lesson:83) (a pool of meshes, and indexed commands that each name a mesh's place in the pool
  and, by the first [[instance]], an object; a count of draws read from a buffer) and [Lesson 24](lesson:24) (the view
  volume, whose inequalities are the planes; the viewport, which gives the picture its shape; and depth clamp, which
  draws what is nearer than the near plane).
- App B uses [Lesson 41](lesson:41) (slots of a table handed out by `BindlessIndexAllocator`, given back, and handed
  out again only after the frames that may still read them) and [Lesson 43](lesson:43) (reversed depth: the
  projection's depth 1 at the near plane and 0 at the far one, a float depth buffer cleared to 0, the test turned
  round).

`RunApps 85` runs both apps, App A and then App B, each through the five stages; `RunApps 85a` runs only App A. Run
`RunApps.bat 85a` (Linux: `./RunApps.sh 85a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and empty space {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Belt.hpp` and `Belt.cpp`. The class `Apps::Belt`
makes a device that can draw; each frame, it clears the whole target to the colour of space and leaves it in the
layout the framework expects. Its input is the command line, which the framework reads; its result, a captured frame
of one colour. A device that cannot be made comes back from `Setup` as an error, which the framework logs before it
ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to `FRG::Framework::Run`,
   which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame, then `Cleanup`
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can draw.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs
   the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step
   16) that asks for a queue family that can draw. Steps 11 to 13 will ask it for more.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **Space, then the layout the framework reads.** `vkCmdClearColorImage` fills the target with `05070D`, stored as it
   is: the target is a UNORM image, so the three bytes arrive unchanged. Then the target goes to its `FinalLayout()`,
   the layout the framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Belt.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Belt`.
2. `Belt.hpp`: the class `Belt`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Belt.cpp`: a constant `kSpace`, `0x05070Du`, in an unnamed namespace; the constructor passes the name `"Belt"` and
   a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`; return
   `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to `Common::Colour::FromHex` of `kSpace`, over its one level and one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Belt`, derived from `FRG::Framework::App`, in `Source/Belt.hpp` and `Source/Belt.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`. Checked only by reading it: Step 10 replaces the clear.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56, Step 5 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/cull.comp`, which Step 12 writes: no check is read until then.

@hint
Lesson 76's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape. A
`VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one layer, is "the whole target";
`Colour::AsClearColor()` gives the `VkClearColorValue`. The trap: `DeviceFeatureSet` cannot be copied, so make it, call
its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Belt>(argc, argv)

kSpace = 0x05070D
Belt(): App("Belt", "An asteroid belt culled to the camera ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         Colour::FromHex(kSpace), the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · The pool, the rocks, and 513 draws {think}

@job
`Belt.hpp` and `Belt.cpp` again, and two shaders, `Shaders/rock.vert` and `Shaders/rock.frag`: five more steps of
`Setup`, `"pool"`, `"rocks"`, `"depth"`, `"set"` and `"scene"`, the option `--seed`, and a frame that draws. The app
makes the README's four meshes as one pool, its 513 objects as a table for the vertex shader, a depth buffer and a
pipeline; each frame draws the planet and all 512 rocks, each by a draw of its own, through the scene's viewport,
the 480 rows above where the tally will be. Inputs: the README's meshes, `MakeBelt` and the seed; result: the planet
and its belt. A target that is not 512 by 512 is `InvalidArgument`; a buffer, an image, a set or a pipeline that
cannot be made comes back as it was.

@idea
1. **Four meshes, one pool.** `Common::MakeSphere` and `Common::MakeCube` (`Common/Shapes.hpp`, shipped) each return
   a mesh: vertices of a position, a normal and a texture coordinate, and indices that count from the mesh's own
   first vertex. The four go one after another into one vertex buffer and one index buffer (Lesson 83, Step 1), and
   for each the app keeps three numbers: how many indices it has, where its indices start, and where its vertices
   start. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a buffer holding given data in one call, or
   returns an error.
2. **A draw names a mesh by those three numbers.** `vkCmdDrawIndexed` takes an index count, a first index and a
   vertex offset, which is added to every index before it finds a vertex (Lesson 83, Step 3). So one pair of buffers,
   bound once, draws any of the four.
3. **A draw names its object by its first [[instance]].** Each draw has one [[instance]], and its first [[instance]] is the
   object's number: in the vertex shader `gl_InstanceIndex` is then that number, and the shader reads the object's
   centre, radius, colour and shape from the table, a storage buffer at binding 0 of one descriptor set.
   `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-11), Step 11) describes the set, a `DescriptorAllocator`
   ([Lesson 30](lesson:30#step-18), Step 18) makes it, and `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step
   11) points it at the buffer. No push constant changes from draw to draw. Step 13 depends on this: a command the
   GPU writes can carry a first [[instance]], and nothing else of its own.
4. **The camera, and its picture's shape.** `Common::Perspective` and `Common::LookAt` (`Common/Maths.hpp`) make the
   matrix, pushed once. The scene is drawn through a viewport of 512 by 480 pixels, which maps clip coordinates'
   -1 to 1 onto those pixels (Lesson 24, Step 5), so the projection's aspect is 512 / 480: with the target's own
   512 / 512, every rock would be drawn wider than it is.
5. **Nearer wins, whatever the order.** A depth buffer, `D32_SFLOAT`, cleared to 1 with the test `LESS`
   ([Lesson 21](lesson:21#step-19), Step 19). The planet hides the far side of the belt, and from Step 13 on the rocks
   are drawn in whatever order the GPU's invocations took their slots: only the depth test makes that order not
   matter.
6. **513 draws, for now.** The planet first, then a loop over the rocks. This is the CPU's way, and what the lesson
   replaces: Step 13 draws the rocks with one call.

@plan
1. `Belt.hpp`: the structures `Rock` (a `glm::vec3` centre, a `float` radius, a `glm::vec3` colour, a `uint32_t`
   shape: 32 bytes) and `Shape` (`uint32_t` index count and first index, `int32_t` vertex offset, one unused
   `uint32_t`: 16 bytes); the functions `MakePool`, `MakeRocks`, `MakeDepth`, `MakeSet` and `MakeScene`; the members
   the plan below names.
2. `Belt.cpp`: the constants `kRocks` (`512u`), `kPlanet` (the same number), `kSceneHeight` (`480u`), the depth
   format, the near and far planes, the eye and what it looks at; the README's `MakeBelt`, copied. The constructor
   adds the option `"seed"`; `Setup` gains the five steps.
3. `MakePool`: the four meshes in the README's order. For each, in order: record in `shapes_` the size of its
   indices, the number of indices already in the pool and the number of vertices already in the pool; then append its
   vertices and its indices. Two `HostBuffer`s: the vertices with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, the indices
   with `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`.
4. `MakeRocks`: refuse a target that is not 512 by 512 (`InvalidArgument`). Call `MakeBelt` with the seed; keep each
   rock's shape in `shapeOf_`; a `HostBuffer` of all 513 with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`. The matrix:
   `Common::Perspective` of 50 degrees, given in radians (`glm::radians()`), the aspect 512 over `kSceneHeight`, the near and far planes, times
   `Common::LookAt` of the eye and what it looks at.
5. `MakeDepth`: an `ImageBuilder` image of the target's size, the depth format, depth-stencil attachment usage.
6. `MakeSet`: a set layout with binding 0, a storage buffer for the vertex stage; an allocator of one set with room
   for four storage buffers (Steps 12 and 14 fill the other three); allocate the set; write the rocks at binding 0.
7. `MakeScene`: a `GraphicsPipelineBuilder` with the two shaders; one vertex binding of the size of a
   `Common::Vertex3D`; attributes 0 and 1, three floats each, at the offsets of its position and its normal; back
   faces culled, counter-clockwise the front; the target's colour format, the depth format, the depth test `LESS`,
   depth written; the set's [[layout]]; a push constant range for the vertex stage of the size of a `glm::mat4`.
8. `rock.vert`: the README's `Rock`, the table at binding 0, the matrix as the push constant, and `Spin`, copied.
   The object is `gl_InstanceIndex`. The position: the centre plus the radius times the turned mesh position, through
   the matrix; a planet, shape `3u`, is not turned. Pass on the turned normal, the mesh's own y, and, flat, the
   colour and the shape.
9. `rock.frag`: the README's light on the normalized normal; a planet's colour first multiplied by its bands; alpha
   `1.0`.
10. `ExecuteIteration`, in place of the clear: the target to `COLOR_ATTACHMENT_OPTIMAL` and the depth buffer to
    `DEPTH_ATTACHMENT_OPTIMAL`, both from `UNDEFINED`; a rendering on both, the colour cleared to `kSpace` and
    stored, the depth cleared to `1.f` and not stored.
11. Set the viewport to 512 by `kSceneHeight` from (0, 0), depth 0 to 1, and the scissor to the same rectangle. Bind
    the pipeline, the set, the vertex buffer and the index buffer (`VK_INDEX_TYPE_UINT32`); push the matrix.
12. Draw the planet: `vkCmdDrawIndexed` with shape 3's three numbers, one [[instance]], first [[instance]] `kPlanet`. Then
    for each rock, the same call with its shape's three numbers and its own number as the first [[instance]].
13. End the rendering; the target to its `FinalLayout()`.

@rules
the pool in the README's order: boulder, block, shard, planet; each mesh's first index and vertex offset counted as the pool grows | the checks read these shapes in these places. Measured, from Step 13 on, with every command's vertex offset 0 (run a30), and with every first index 0 (run a31): the blocks and the shards are drawn from the boulder's vertices, or with the boulder's indices, and each time the three checks that read a block fail.
each draw's first [[instance]] its object's number | the vertex shader reads the table at `gl_InstanceIndex`. "Each command draws its own rock" reads a rock in its own place; measured with another number there, from Step 13 on: four checks fail (run a05).
the scene's viewport and scissor 512 by 480, and the projection's aspect 512 / 480 | Lesson 24, Step 5. Measured, the target's aspect: every rock is drawn wider, the planes follow the same matrix and keep 224 rocks, and "The picture has the viewport's shape" fails with the tally's first check (run a23). Measured, the whole target's viewport: the scene is stretched down over the tally's rows, and five checks fail (run a24).
the depth test `LESS`, written, the buffer cleared to 1 | measured with no depth test: a rock of the belt's far side is drawn over the planet, and "The planet hides the rocks behind it" fails (run a40).
back faces culled, counter-clockwise the front | `Common/Shapes.hpp`: "Every triangle of a mesh is counter-clockwise seen from outside", and through `Common::Perspective` it stays so on the screen. Measured on the finished app with no face culled in this pipeline (`renders/pictures.out`): every check passes, and 2331 pixels differ, all inside the rectangle that holds rocks 0 and 1. Step 11's depth clamp gives every fragment nearer than the near plane the same depth, 0, and with `LESS` the triangle drawn first wins there, a back face as readily as a front one. Everywhere else the depth test alone draws the same picture. No check reads the difference: it is caught by that measurement and by reading only.
the target left in `FinalLayout()`, one `Submit` | Step 9's rules still hold.

@checks Still stage 3: the shader the spec names is Step 12's.

@hint
`offsetof(Common::Vertex3D, position)` and `offsetof(Common::Vertex3D, normal)` give the two offsets; the formats are
`VK_FORMAT_R32G32B32_SFLOAT`. The pool's loop must read the two sizes before it appends: a mesh's first index is how
many indices came before it. In GLSL, a `vec3` followed by a `float` or a `uint` packs into 16 bytes under `std430`,
which is how `Rock` comes to 32 and matches the C++ structure. `gl_InstanceIndex` is an `int`: make it a `uint` for
`Spin`. This step's picture has no rock 0, and of rock 1 only slivers: Step 11 says why.

@pseudo
MakePool:
    meshes = MakeSphere(1, 8, 5), MakeCube(2 / sqrt(3)),
             MakeSphere(1, 4, 2), MakeSphere(1, 48, 24)
    for k = 0 to 3:
        shapes_[k] = { meshes[k].indices.size(), indices.size(),
                       vertices.size() }
        append meshes[k].vertices to vertices, its indices to indices
    vertices_ = HostBuffer(vertices, VERTEX_BUFFER)
    indices_  = HostBuffer(indices, INDEX_BUFFER)

MakeRocks:
    target not 512 x 512: return Failed(InvalidArgument, ...)
    rocks = MakeBelt(seed_);  shapeOf_ = each rock's shape
    rocks_ = HostBuffer(rocks, STORAGE_BUFFER)
    viewProjection_ = Perspective(radians(50), 512 / 480, 2, 48)
                      * LookAt(kEye, kLookAt)

rock.vert:
    rock = rocks[gl_InstanceIndex]
    spin = rock.shape == 3 ? identity : Spin(gl_InstanceIndex)
    world = rock.centre + rock.radius * (spin * position)
    worldNormal = spin * normal; height = position.y
    colour = rock.colour; shape = rock.shape         (both flat)
    gl_Position = viewProjection * (world, 1)

rock.frag:
    lit = 0.18 + 0.82 * max(dot(normalize(worldNormal), kSun), 0)
    base = colour;  if shape == 3: base *= 0.8 + 0.2 * sin(height * 24)
    outColour = (base * lit, 1)

ExecuteIteration:
    target: UNDEFINED -> COLOR_ATTACHMENT
    depth:  UNDEFINED -> DEPTH_ATTACHMENT
    begin rendering: colour cleared to kSpace, depth cleared to 1
    viewport and scissor: 512 x 480 from (0, 0)
    bind scene_, set_, vertices_, indices_ (UINT32); push the matrix
    p = shapes_[3]
    vkCmdDrawIndexed(p.indexCount, 1, p.firstIndex, p.vertexOffset, 512)
    for rock = 0 to 511:
        s = shapes_[shapeOf_[rock]]
        vkCmdDrawIndexed(s.indexCount, 1, s.firstIndex, s.vertexOffset,
                         rock)
    end rendering; target -> FinalLayout()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app. Run the app yourself to see this step: `Apps/85a/Build/app`, built by stage 2, writes its capture into `Apps/85a/Output`: the planet and its belt. The two rocks nearest the lens are not whole yet: Step 11. The reference app as it stands after this step, run that way here (`renders/pictures.sh`, `renders/pictures.out`):

@image 85a-hand-step-10.png App A after Step 10, run by hand: the planet and the belt, all 512 rocks drawn by the CPU. Above the belt, the slivers are what is left of rock 1; rock 0 is not there.

## Step 11 · Depth clamp: the rocks nearer than the near plane {quick}

@job
Two lines, in `Belt.cpp`: the device asked for the `depthClamp` feature, and the scene's pipeline told to clamp depth.
The result: rock 0, wholly nearer than the near plane, and rock 1, which lies across it, are drawn. A GPU without the
feature ends `Setup` at `"device"`, with the feature's name in the log.

@idea
1. **Why two rocks are not there.** The near plane is 2 from the eye. Rock 0 is 1.45 away and 0.14 in radius: all of it
   has z below 0 in clip coordinates, outside the volume, and the rasteriser clips it away. Rock 1's centre is on the
   near plane: the nearer part of every face is clipped, and what is left of it in Step 10's picture is three
   slivers.
2. **What depth clamp changes.** With it, nothing is clipped at the near or the far plane (Lesson 24, Step 6): a
   primitive is drawn whole, and each fragment's depth is clamped to the viewport's range, 0 to 1. Rock 0 is drawn at
   depth 0, in front of everything.
3. **A feature, and a pipeline's setting.** The device's feature `depthClamp` lets a pipeline do it;
   `GraphicsPipelineBuilder::SetDepthClamp` ([Lesson 21](lesson:21#step-17), Step 17) makes this pipeline do it. Your
   builder refuses the second without the first ([Lesson 24](lesson:24#step-10), Step 10): `Build` returns
   `FeatureUnsupported` rather than leave it to the driver.
4. **What it means for the culling.** From now on the rasteriser draws what is nearer than the near plane. Step 12's
   test must therefore not cull there (Step 5).

@plan
1. In `Setup`'s `"device"` step: after `GraphicsOperations()`, `Require` the member `depthClamp` of
   `VkPhysicalDeviceFeatures`.
2. In `MakeScene`: `SetDepthClamp` with `true`.

@rules
`SetDepthClamp(true)` on the scene's pipeline | rocks 0 and 1 are part of the README's scene. Measured without it: "The rock drifting past the lens is drawn" and "A rock across the near plane is drawn whole" fail, both pixels the colour of space (run a21).
the device's `depthClamp` feature required | "If the depthClamp feature is not enabled, depthClampEnable must be VK_FALSE" (`VUID-VkPipelineRasterizationStateCreateInfo-depthClampEnable-00782`). Measured without it: your builder's own check ends `Setup`, "depth clamp needs the depthClamp feature", and stage 4 stops on exit code 1 (run a22).

@checks Still stage 3: the shader the spec names is Step 12's.

@hint
`features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::depthClamp)`: a feature is named by its member
([Lesson 06](lesson:6#step-16), Step 16).

@pseudo
Setup, "device":
    features.GraphicsOperations()
            .Require(&VkPhysicalDeviceFeatures::depthClamp)

MakeScene:
    ... .SetFrontFace(CounterClockwise)
        .SetDepthClamp(true)
        .SetColorFormat(...) ...

@mine

@seen Still stage 3. Run by hand, the picture has two more rocks, large, above the belt: the red boulder is rock 0, the blue block rock 1. The reference app after this step (`renders/pictures.out`; 14413 pixels differ from Step 10's picture, all in the rectangle of these two rocks):

@image 85a-hand-step-11.png App A after Step 11, run by hand: rock 0, the red boulder, and rock 1, the blue block, drawn whole.

## Step 12 · The culling {think}

@job
`Shaders/cull.comp`, new, and `Belt.hpp` and `Belt.cpp` again: three more buffers, the set's other three bindings, the
five planes, a step of `Setup`, `"cull"`, a fill, a barrier and a dispatch at the start of the frame, and `Cleanup`.
The shader runs one invocation a rock: Step 5's test of its sphere against the planes, and for a rock it keeps, a slot
from the count and a draw command there. Inputs: the rocks, the shapes' places in the pool, the planes; result: the
commands and their count in two buffers, and one line in the log. Nothing is drawn differently yet: the CPU's loop
still draws all 512. A dispatch the device cannot run is `NotSupported`.

@idea
1. **Five planes, from the matrix.** Step 5's table: each plane is row 3 of the camera's matrix plus or minus another
   row. `glm::transpose` turns the matrix's columns into rows, so its element 3 is row 3. Left, right, top, bottom
   and far; each divided by the length of its first three numbers, so that the shader's sum is a distance. Not the
   near plane: Step 11 turned depth clamp on, and what is nearer than the near plane is drawn.
2. **The test.** For each plane, the dot product of its normal with the rock's centre, plus its fourth number, is how
   far the centre is inside. Less than minus the radius: the whole sphere is outside that plane, and the invocation
   returns without writing anything.
3. **The slot.** All 512 invocations write into the same two buffers at once. `atomicAdd` on the count adds 1 and
   returns the count as it was before, as one step no other invocation can come between (Step 3): each kept rock
   gets a slot of its own, slots 0 upwards with no gap, and the count ends at the number kept.
4. **The command.** An indexed draw's five numbers, 20 bytes: the index count, the [[instance]] count, the first index,
   the vertex offset, the first [[instance]]. The shader copies the rock's shape's three numbers from a table of the
   four shapes, at binding 1; one [[instance]]; and the rock's own number as the first [[instance]], which is how Step
   10's vertex shader finds the rock.
5. **Two buffers, each made for all its users.** The commands: storage, for the shader that writes them, and
   indirect, for Step 13's draw; `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) makes a buffer of a given
   size on the device. The count: storage, indirect, and transfer destination for the fill; a `HostBuffer`, so that
   the CPU can read it at the end.
6. **The frame's order.** The count is set to 0, because the shader only adds. `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25) makes the shader's reads and writes of the count wait for the fill. Then
   the dispatch: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) gives 8 groups of 64 for 512 rocks, and
   `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) lists what the device's limits forbid, before
   anything is recorded.
7. **The count, to the CPU.** `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) after the dispatch;
   `Cleanup` runs after the last frame, with the device idle (`Framework/App.hpp`): it reads the count through the
   buffer's mapping and logs it.

@figure invocation

@plan
1. `Belt.hpp`: the override `Cleanup`; the structure `Frustum`, an array of five `glm::vec4`; the function
   `MakeCull`; the members `frustum_`, `culled_` (false at first), `shapeTable_`, `commands_`, `count_`, `cull_` and
   `groups_`.
2. `Belt.cpp`: the constants `kGroup`, `64u`, and `kStride`, the size of a `VkDrawIndexedIndirectCommand`; a function
   `Plane` that returns a row divided by the length of its first three numbers. The
   device's features gain `ComputeOperations()`. `Setup` gains `"cull"`.
3. `MakeRocks`, after the matrix: its transpose; the five planes, `Plane()` of row 3 plus row 0, row 3 less row 0,
   row 3 plus row 1, row 3 less row 1, row 3 less row 2.
4. `MakeSet`, first: the commands, a `BufferBuilder` buffer of `kRocks` times `kStride` bytes, usage indirect and
   storage; the count, a `HostBuffer` of one `uint32_t` of 0, usage indirect, storage and transfer destination; the
   shapes, a `HostBuffer` of `shapes_`, usage storage. The set's [[layout]]: binding 0 gains the compute stage;
   bindings 1, 2 and 3 are storage buffers for the compute stage. Write the shapes at 1, the commands at 2, the count
   at 3.
5. `MakeCull`: the groups, `DispatchFor()` of `kRocks` for groups of `kGroup`; `ValidateDispatch()` of them against
   `QueryComputeLimits()`: any problem is `NotSupported`. Build a compute pipeline with the shader, the set's
   [[layout]], and a push constant range for the compute stage of the size of `Frustum`.
6. `Shaders/cull.comp`: local size 64 on x; the structures `Rock`, `Shape` and `Command`; the four buffers at
   bindings 0 to 3, the rocks and the shapes `readonly`, the commands `writeonly`; the push block, five `vec4`.
7. `main`: the rock is the global invocation's x; return if it is not below `512u`.
8. For each of the five planes: if the dot product of the plane's xyz with the rock's centre, plus the plane's w, is
   less than minus the rock's radius, return.
9. The slot: what `atomicAdd()` of `1u` on the count returns. At that slot, a `Command`: the shape's index count,
   `1u`, the shape's first index, its vertex offset, the rock.
10. `ExecuteIteration`, first: `vkCmdFillBuffer` of the count's 4 bytes with 0; `RecordMemoryBarrier()` from
    `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute stage's storage read
    and storage write; bind the pipeline and the set at the compute bind point; push `frustum_`; dispatch the groups;
    `RecordHostReadBarrier()` for the compute stage's storage writes. Before `Submit`, set `culled_`.
11. `Cleanup`: return success unless a frame has run; `Invalidate()` the count; copy its `uint32_t` from
    `MappedData()`; log the README's line, with that count in it.

@rules
== The planes
the five planes: row 3 plus and less row 0, plus and less row 1, and less row 2, each scaled so that its normal has length 1 | Step 5. Measured, not scaled: the sum is no distance, 234 rocks are kept, the model's count for this mistake (it loses rocks 224, 241 and 421 and keeps the stray rock 2), and "The tally counts all 236 rocks" fails (run a04).
no near plane | depth clamp draws what is nearer (Step 11). Measured with row 2 tested too: rock 0 is culled, 235 kept, and "The rock drifting past the lens is drawn" fails (run a20).
the far plane | what is beyond it is clamped to depth 1, and fails `LESS` against the 1 the buffer was cleared to: not drawn, so rightly culled. Measured without it: 237, the stray rock 2 kept and seen nowhere; only "The tally counts no more than 236" fails (run a14).
== The shader
culled when the sum is less than minus the radius, for any plane | Step 2. Measured, the centre alone: 229 kept, and "A rock half below the picture is still drawn" fails with the tally's first check (run a01). Twice the radius: 249 (run a03). No test: 512 (run a02). Each fails a check of the tally.
the slot from `atomicAdd` | stage 3's check, "Each kept rock takes its slot atomically", looks for `OpAtomicIAdd`. Measured, the count read and written back: `RunApps` stops at stage 3 (run a06).
a slot only for a kept rock | the count is then how many were kept (Step 3). Measured, every rock a command and the culled ones an [[instance]] count of 0: the same picture from a count of 512, and "The tally counts no more than 236" fails (run a07).
the command: the shape's index count, 1, its first index, its vertex offset, the rock's number | Step 10's rules for a draw, now written by the GPU. Each is measured at Step 13, where the commands are first read.
64 invocations a group, 8 groups from `DispatchFor`, and an invocation whose rock is 512 or more returns | measured, one group: only the first 64 rocks are tested, 26 are kept, and five checks fail (run a13). The return: 512 is 8 times 64, so no invocation is past the last rock here: checked only by reading it.
the commands `writeonly`, the rocks and the shapes `readonly` | each says what the shader does with the buffer. No check reads it: Step 4 measured that layer 1.4.357 goes by the shader's instructions, not by these words. Checked only by reading it.
== The frame
the fill of the count with 0, before the dispatch, every frame | the shader only adds (Step 3). The checks read the second frame. Measured without the fill: 472, twice 236, and "The tally counts no more than 236" fails (run a08). Measured after the dispatch: the count is 0 when the draw reads it, and stage 4 stops on hazards first (run a09).
the barrier from the fill: `ALL_TRANSFER` and `TRANSFER_WRITE`, to the compute stage's storage read and write | measured without it: stage 4 stops on "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer ...[count], which was previously written by vkCmdFillBuffer." (run a10; the `...` stands for the buffer's handle, a number that changes from run to run). From `CLEAR` alone it passes under this layer (run a12); layer 1.3.275 reported it (Step 4, case 9), and `ALL_TRANSFER` is right under both.
the commands: usage indirect and storage; the count: indirect, storage and transfer destination | the shader writes both through the set ("the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00331`), and the fill writes the count ("dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set", `VUID-vkCmdFillBuffer-dstBuffer-00029`). The indirect usage is Step 13's.
the log line `the culling kept K of 512 rocks` | the README asks for it; Step 6 compares it with the model's count.

@checks Only "Each kept rock takes its slot atomically" is this step's own. The picture's checks first become readable here, because stage 3 waited for this step's shader: at this step the CPU still draws every rock, so they pass on the work of Step 10 (the rocks' places and shapes, the viewport's shape, the planet's depth) and of Step 11 (the two rocks at the near plane). The rule each depends on names it. From Step 13 on the culling's commands are what is drawn, and the same checks read this step's shader too.

@hint
`glm::transpose(viewProjection_)[3]` is row 3. In GLSL the push block is `vec4 planes[5]`, 80 bytes, the size of the
C++ structure. `atomicAdd(drawCount, 1u)` returns the value before the add. A `Command` is built with its
constructor, its five values in order; its fourth member is an `int`. `std::memcpy` from `MappedData()` after
`Invalidate()` is how [Lesson 58](lesson:58#step-16)'s App A read its result (Step 16).

@pseudo
Plane(row): return row / length(row.xyz)

MakeRocks, after the matrix:
    rows = transpose(viewProjection_)
    frustum_.planes = Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]),
                      Plane(rows[3] + rows[1]), Plane(rows[3] - rows[1]),
                      Plane(rows[3] - rows[2])

cull.comp:   local size 64
  rock = global id .x;  if rock >= 512: return
  r = rocks[rock]
  for p = 0 to 4:
      if dot(planes[p].xyz, r.centre) + planes[p].w < -r.radius: return
  slot = atomicAdd(drawCount, 1)
  s = shapes[r.shape]
  commands[slot] = Command(s.indexCount, 1, s.firstIndex,
                           s.vertexOffset, rock)

ExecuteIteration, first:
    vkCmdFillBuffer(count_, 0, 4 bytes, 0)
    RecordMemoryBarrier(ALL_TRANSFER, TRANSFER_WRITE ->
                        COMPUTE_SHADER, STORAGE_READ | STORAGE_WRITE)
    bind cull_, set_ (compute); push frustum_
    vkCmdDispatch(groups_)                          (8 groups of 64)
    RecordHostReadBarrier(COMPUTE_SHADER, STORAGE_WRITE)

Cleanup:
    no frame has run: return Ok
    count_->Invalidate(); kept = the uint32_t at MappedData()
    log "the culling kept K of 512 rocks"

@mine

@seen Every stage runs now. The picture is Step 11's, drawn by the CPU's 513 draws; the log has what the GPU decided: `the culling kept 236 of 512 rocks`, the model's count in Step 6. The checks that fail are the tally's two.

## Step 13 · One call draws what was kept {think}

@job
`Belt.cpp` again: three more features of the device, the call's rules checked in `MakeCull`, a barrier after the
dispatch, and in the rendering one `vkCmdDrawIndexedIndirectCount` in place of the loop over the rocks. Inputs: the
commands and the count the culling wrote in this same command buffer; result: the same picture, from 236 draws that
the CPU never recorded one by one. A device without one of the features, or a call the device's limits forbid, ends
`Setup` with `NotSupported` or the feature's name.

@idea
1. **A draw whose parameters are in a buffer.** `vkCmdDrawIndexedIndirectCount` is Lesson 83, Step 4's call for
   Lesson 83, Step 3's indexed commands: it reads a count from one buffer, then that many commands from another, each
   `stride` bytes after the one before, and draws each as `vkCmdDrawIndexed` would with its five numbers. It never
   reads more than its `maxDrawCount`, whatever the count says.
2. **Three features.** `drawIndirectCount`, of Vulkan 1.2, is the call itself. `drawIndirectFirstInstance` allows a
   first [[instance]] other than 0, and every command here has its rock's number there. `multiDrawIndirect` is asked
   for too, though no rule of this call names it: Step 4's case 12 drew 32 commands from one call with a count on a
   device made without it. There are two reasons to ask. A GPU that does not support the feature has a
   `maxDrawIndirectCount` of 1, and the count this call reads must stay within that limit
   (`VUID-vkCmdDrawIndexedIndirectCount-countBuffer-02717`). And Lesson 82's `ValidateIndirectDraw`, which the next
   station uses, was written for `vkCmdDrawIndexedIndirect`, the call without a count: it refuses 512 draws without
   the feature, and 512 draws above the limit.
3. **Checked before it is recorded.** `QueryIndirectLimits` ([Lesson 82](lesson:82#step-7), Step 7) reads what the GPU
   allows; each of its two features is kept only if this device was made with it, which the framework's `Features()`
   says. `ValidateIndirectDraw` ([Lesson 82](lesson:82#step-8), Step 8) then lists every rule that
   `vkCmdDrawIndexedIndirect`, the call without a count, would break for up to 512 commands: the buffer's usage and
   size, the stride, the number of draws against the limit. For the call with a count these are the rules of the
   commands' buffer; the count buffer's own rules (its usage, its offset) are left to the layer, as run a38 shows.
   The commands themselves are written on the
   GPU, where `FirstInstanceViolations` (Lesson 82, Step 9) cannot look: so the app asks for the feature, and stops
   if the device was made without it.
4. **The draw waits for the shader.** The draw reads both buffers as its parameters, at the `DRAW_INDIRECT` stage,
   with the access `INDIRECT_COMMAND_READ` (Lesson 82, Step 4). A barrier from the shader's storage writes to that
   read goes after the dispatch.
5. **The planet stays the CPU's.** It is always drawn, so nothing has to decide it: its own `vkCmdDrawIndexed`, as
   before.

@figure frame_a

@plan
1. `Setup`'s `"device"` step: `Require` also `multiDrawIndirect` and `drawIndirectFirstInstance` of
   `VkPhysicalDeviceFeatures`, and `drawIndirectCount` of `VkPhysicalDeviceVulkan12Features`.
2. `MakeCull`, before the pipeline: `QueryIndirectLimits()` of the physical device; keep each of its two features
   only if `Features()` has it enabled. `ValidateIndirectDraw()` for the commands' size and usage, offset `0u`,
   `kRocks` draws, a stride and a command size of `kStride`, those limits: any problem is `NotSupported`. If the
   limits say first [[instances]] must be 0, that is `NotSupported` too.
3. `ExecuteIteration`, after the dispatch: `RecordMemoryBarrier()` from the compute stage's storage writes to
   `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`.
4. In the rendering, after the planet's draw and in place of the loop: `vkCmdDrawIndexedIndirectCount` with the
   commands and offset `0u`, the count and offset `0u`, `kRocks` as the most draws, `kStride` as the stride.
5. Remove `shapeOf_`: the CPU no longer needs to know a rock's shape.

@rules
`vkCmdDrawIndexedIndirectCount`: the commands from 0, the count from 0, a `maxDrawCount` of 512, a stride of 20 | the shader's commands are `VkDrawIndexedIndirectCommand`s, 20 bytes each. Measured with a stride of 16: stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-stride-03142` (run a33). Measured with `vkCmdDrawIndirectCount`, the call for commands that are not indexed: each command's five numbers are read as four, and six checks fail (run a32). Measured with a `maxDrawCount` of 64: the first 64 commands are drawn and no more, and four checks fail (run a36).
the device's `drawIndirectCount` | measured without it: stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-None-04445` (run a34).
`multiDrawIndirect` and `drawIndirectFirstInstance`, required, and checked through `ValidateIndirectDraw` and the limits | measured without the first: the app's own check ends `Setup`, with `VUID-vkCmdDrawIndexedIndirect-drawCount-02718` in its words (run a41). That VUID is `vkCmdDrawIndexedIndirect`'s, the call the helper was written for; the call with a count has no such rule (Step 4, case 12), and what the feature gives it is the limit, `maxDrawIndirectCount`, which is 1 on a GPU without the feature. Without the second: the app's own check, exit code 1 (run a37). Without the second and without that check: every check passes and the layer says nothing (run a42). The layer's checks that `RunApps` runs with (core and synchronization) do not read commands the GPU wrote; its GPU-assisted validation, off by default ([Lesson 109](lesson:109)), can. This GPU drew from each first [[instance]] anyway; the specification leaves it undefined ("If the drawIndirectFirstInstance feature is not enabled, firstInstance must be 0", `VUID-VkDrawIndexedIndirectCommand-firstInstance-00554`). The feature is checked only by the app's own check, and by reading it.
the commands and the count made with the indirect usage | the commands: the app's own `ValidateIndirectDraw` ends `Setup`, with `VUID-vkCmdDrawIndexedIndirect-buffer-02709` in its words (run a35). The count: stage 4 stops on `VUID-vkCmdDrawIndexedIndirectCount-countBuffer-02715` (run a38).
the barrier from the compute stage's storage writes to `DRAW_INDIRECT`'s `INDIRECT_COMMAND_READ` | measured without it: stage 4 stops on "READ_AFTER_WRITE hazard detected. vkCmdDrawIndexedIndirectCount reads indirect VkBuffer ...[commands], which was previously written by vkCmdDispatch." (run a11).
each command's first [[instance]] the rock, its first index and vertex offset its shape's (Step 12's shader) | measured, the slot as the first [[instance]]: in this run rocks 0 and 1 took slots 0 and 1 and stayed themselves, the other commands drew other rocks, and four checks fail (run a05). Every vertex offset 0: three checks fail (run a30). Every first index 0: the same three (run a31).
the planet's own draw, first [[instance]] 512 | measured with 0 there: the planet's mesh is drawn as object 0, at rock 0's place and size, and "The planet hides the rocks behind it" fails (run a43).

@checks

@hint
The call takes two buffers and two offsets, the commands' first, then the count's:
`vkCmdDrawIndexedIndirectCount(cb, commands, 0, count, 0, 512, 20)`. `Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect)`
says whether this device was made with a feature. The picture does not change at this step, and that is the point:
look at the log's count, and at how few commands the frame now records.

@pseudo
Setup, "device":
    features.GraphicsOperations().ComputeOperations()
        .Require(depthClamp).Require(multiDrawIndirect)
        .Require(drawIndirectFirstInstance)
        .Require(VkPhysicalDeviceVulkan12Features::drawIndirectCount)

MakeCull, before the pipeline:
    limits = QueryIndirectLimits(physical device)
    limits.multiDrawIndirect &= Features().IsEnabled(multiDrawIndirect)
    limits.drawIndirectFirstInstance &= Features().IsEnabled(...)
    problems = ValidateIndirectDraw(commands_->Size(), commands_->Usage(),
                                    0, kRocks, kStride, kStride, limits)
    any problem: return Failed(NotSupported, the first)
    not limits.drawIndirectFirstInstance: return Failed(NotSupported, ...)

ExecuteIteration, after the dispatch:
    RecordMemoryBarrier(COMPUTE_SHADER, STORAGE_WRITE ->
                        DRAW_INDIRECT, INDIRECT_COMMAND_READ)
  in the rendering, after the planet's draw:
    vkCmdDrawIndexedIndirectCount(cb, commands_, 0, count_, 0,
                                  kRocks, kStride)

@mine

@seen The same picture, and the same checks as after Step 12: the rocks are now drawn from the commands the GPU wrote. What changed is not in the picture: the frame records one call where it recorded 512.

## Step 14 · The tally {quick}

@job
Two shaders, `Shaders/tally.vert` and `Shaders/tally.frag`, and in `Belt.hpp` and `Belt.cpp` a step of `Setup`,
`"tally"`, and one more draw at the end of the rendering: a strip along the bottom 32 rows of the picture, and on it a
bar one pixel long for each rock the culling kept. Input: the count, read by the vertex shader; result: the count
where a check can read it.

@idea
1. **What the picture cannot show.** Culling to the camera leaves out only what is not in the picture. The count is
   the one thing that says it happened, and that it happened once: a count never set back to 0 is twice as long in
   the second frame.
2. **A vertex shader that reads the count.** One draw of six vertices and two [[instances]]: [[instance]] 0 is the strip,
   [[instance]] 1 the bar. The bar's length in pixels is the count, read from the buffer at binding 3, so that binding
   gains the vertex stage. A pixel becomes clip coordinates by dividing by 256 and taking 1 away: the target is 512
   wide and high.
3. **The whole target's viewport.** The scene was drawn through 480 rows; the tally's pixels are counted on all 512.
   `Frame::SetViewportAndScissor` ([Lesson 37](lesson:37#step-12), Step 12) sets both to the whole target.
4. **Another reader, another scope.** The vertex shader reads the count as a storage buffer. A barrier's second
   scope covers only the accesses it names, so the barrier after the dispatch names this read too, beside the draw's.

@plan
1. `Belt.hpp`: the function `MakeTally` and the member `tally_`. `Setup` gains `"tally"`.
2. `MakeSet`: binding 3 gains the vertex stage.
3. `MakeTally`: a `GraphicsPipelineBuilder` with the two shaders; no face culled; the target's colour format and the
   depth format; no depth test and no depth write; the set's [[layout]].
4. `tally.vert`: the count at binding 3, `readonly`; a constant array of the six corners of a unit square, two
   triangles. For [[instance]] 0: from (0, 480), 512 by 32, the colour `20242C`. For [[instance]] 1: from (0, 488), the
   count wide and 16 high, the colour `FFB000`. The pixel is the corner times the size, plus where it is from;
   `gl_Position` is the pixel over 256, less 1, with z `0.0` and w `1.0`. The colour goes out flat.
5. `tally.frag`: the colour in, flat; out with alpha `1.0`.
6. `ExecuteIteration`: the barrier after the dispatch gains `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT` in its second
   stages and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` in its second accesses. After the rocks' draw: the frame's
   `SetViewportAndScissor`; bind the tally's pipeline and the set; draw 6 vertices, 2 [[instances]].

@rules
the strip, 512 by 32 from (0, 480), `20242C`; the bar from (0, 488), 16 high, the count long, `FFB000` | "The tally counts all 236 rocks" reads the bar's last pixel, (235, 496), and "The tally counts no more than 236" the strip beside it, (236, 496). One pixel a rock: a count that is one out fails one of them.
drawn through the whole target's viewport and scissor | the tally's rows are below the scene's viewport. Measured through the scene's: the tally is squeezed into the scene's rows, and three checks fail, the tally's two among them (run a46).
the barrier's second scope names the vertex shader's storage read as well | a barrier lets only the accesses it names in its second scope see the writes. Measured without it, the barrier to the draw alone: every check passes and the layer says nothing (run a15). Checked only by reading it.
the tally's pipeline names the depth format, with the test and the write off | it is used in a rendering that has a depth attachment. Measured without the format: stage 4 stops on `VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08914`, "VkRenderingInfo::pDepthAttachment->imageView format (VK_FORMAT_D32_SFLOAT) must match the corresponding format in VkPipelineRenderingCreateInfo::depthAttachmentFormat (VK_FORMAT_UNDEFINED)" (run a45).

@checks

@hint
`const vec2 kCorners[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));` and
`gl_VertexIndex` picks one. `float(drawCount)` is the bar's width. A colour written as bytes, `vec3(255, 176, 0) /
255.0`, arrives as those bytes on a UNORM target.

@pseudo
tally.vert:
    from = instance 0 ? (0, 480) : (0, 488)
    size = instance 0 ? (512, 32) : (drawCount, 16)
    pixel = from + kCorners[gl_VertexIndex] * size
    gl_Position = (pixel / 256 - 1, 0, 1)
    colour = instance 0 ? (32, 36, 44) / 255 : (255, 176, 0) / 255

ExecuteIteration:
    the barrier after the dispatch, second scope:
        DRAW_INDIRECT | VERTEX_SHADER,
        INDIRECT_COMMAND_READ | SHADER_STORAGE_READ
    after the rocks' draw:
        frame.SetViewportAndScissor(cb)
        bind tally_, set_;  vkCmdDraw(cb, 6, 2, 0, 0)

@mine

@seen

## Step 15 · App B: the app, and a sky {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Forest.hpp` and `Forest.cpp`. The class
`Apps::Forest` makes a device that can draw; each frame, it clears the whole target to the sky's colour and leaves it
in the layout the framework expects. Input: the command line; result: a captured frame of one colour. A device that
cannot be made comes back from `Setup` as an error.

@idea
1. **A new app, the same beginning.** Nothing of App A is reused: another folder, another class. What is the same is
   the shape of every app on your framework: `main.cpp` hands the class to `FRG::Framework::Run`
   ([Lesson 37](lesson:37#step-21), Step 21); `Setup` is a `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) whose
   first step makes the device from a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16).
2. **The sky is the clear.** The target starts every frame in `UNDEFINED`. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it
   with the sky, `B7D4EC`, stored as it is; then it goes to its `FinalLayout()`.
3. **One submission.** Begun, recorded, ended, and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Forest.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Forest`.
2. `Forest.hpp`: the class `Forest`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Forest.cpp`: a constant `kSky`, `0xB7D4ECu`, in an unnamed namespace; the constructor passes the name `"Forest"`
   and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`; return
   `CreateDevice` given that set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to `Common::Colour::FromHex` of `kSky`; the target
   to its `FinalLayout()`; end the command buffer; return what `Submit` returns.

@rules
the class `Apps::Forest`, derived from `FRG::Framework::App`, in `Source/Forest.hpp` and `Source/Forest.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the target left in `FinalLayout()`, one `Submit` a frame | Step 9's rules, for this app as for that one.

@checks Stage 3 first looks for `Source/Shaders/cull.comp`, which Step 18 writes: no check is read until then.

@hint
Step 9, with another name and another colour. Write it again rather than copy it: the second time is quicker, and it
is how the shape of an app stays in your hands.

@pseudo
main(argc, argv): return Run<Apps::Forest>(argc, argv)

kSky = 0xB7D4EC
Forest(): App("Forest", "A forest culled to the camera ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         Colour::FromHex(kSky), the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 18 writes.

## Step 16 · The forest, whole, with depth reversed {think}

@job
`Forest.hpp` and `Forest.cpp` again, and two shaders, `Shaders/land.vert` and `Shaders/land.frag`: five more steps of
`Setup`, `"pool"`, `"trees"`, `"depth"`, `"set"` and `"land"`, the option `--seed`, and a frame that draws. The app
makes the README's two meshes as one pool, its 513 objects as a table, a depth buffer whose depth is reversed, and a
pipeline; each frame draws the land, then all 512 trees as the [[instances]] of one draw. The colours are stand-ins for
now, one for each kind of [[surface]]: Step 17 brings the materials. Inputs: the README's `MakeTree`, `MakeLandMesh`,
`MakeForest` and the seed; result: a forest under mountains with snow on them. A target that is not 512 by 512 is
`InvalidArgument`.

@idea
1. **Two meshes, one pool, one table.** As Step 10: the tree, then the land, in one vertex buffer and one index
   buffer, the land's first index and vertex offset counted from the tree's sizes. The table has 512 trees and, as
   object 512, the land: a "tree" of height and spread 1 standing at the origin, so the one vertex shader that scales
   a tree to its height and [[moves]] it to its foot leaves the land's vertices where they are.
2. **512 trees are one draw.** Every tree is the same mesh, so one `vkCmdDrawIndexed` of 512 [[instances]] draws them
   all, and `gl_InstanceIndex`, which runs from the first [[instance]], 0, to 511, is the tree. The land is a draw of
   one [[instance]] whose first [[instance]] is 512.
3. **What a vertex is.** Each vertex of the pool carries, in its texture coordinate, what it is (0 bark, 1 crown, 2
   ground, 3 rock, 4 snow) and how far up that thing it is, 0 to 1. For now the fragment shader picks a stand-in
   colour by the first; Step 17 replaces that with a material.
4. **Why depth must be reversed here.** The near plane is 0.1 away, so that a crown close to the lens is not cut;
   the far plane is 500 away, beyond the mountains. A depth buffer stores a + b / d for a distance d (Lesson 43, Step
   1), and with standard depth almost all of its range is used up close to the near plane: more than 400 away, two
   [[surfaces]] 0.03 apart get the same 32-bit float. Each mountain's snow is such a [[surface]], 0.03 in front of its rock.
   Reversed, 1 at the near plane and 0 at the far one, the far depths are small numbers, where floats are dense
   (Lesson 43, Step 2), and the snow and the rock get different depths.
5. **Reversed depth is three changes** (Lesson 43, Step 6). The projection: reversed depth must come from the
   projection itself (Lesson 43, Step 5), and `Common::Perspective`, given the far plane where the near one goes and
   the near plane where the far one goes, is that projection. Step 6's model printed it: depth 1 at 0.1, 0 at 500. The
   depth buffer is cleared to 0, the far plane now. And the test is turned round: `GREATER`,
   [Lesson 21](lesson:21#step-19), Step 19's `SetDepthTest` with another comparison.
6. **A float buffer.** `D32_SFLOAT`: the gain is the floats' density near 0, and a fixed-point buffer has none
   (Lesson 43, Step 3).

@plan
1. `Forest.hpp`: the structure `Tree` (a `glm::vec3` foot, a `float` height, a `float` spread, a `uint32_t` species,
   two unused `uint32_t`: 32 bytes) and the structure `Draw`, for now one `glm::mat4`; the functions `MakePool`,
   `MakeTrees`, `MakeDepth`, `MakeSet` and `MakeLand`; the members the plan below names.
2. `Forest.cpp`: the constants `kTrees` (`512u`), `kLand` (the same number), the depth format, `kNear` (`0.1f`),
   `kFar` (`500.f`), `kHalf` (`150.f`), the eye and what it looks at; the README's `MakeTree`, `MakeLandMesh` and
   `MakeForest`, copied. The constructor adds the option `"seed"`; `Setup` gains the five steps.
3. `MakePool`: the tree's vertices and indices, then the land's appended. Keep the tree's number of indices, the
   land's number of indices, the land's first index (the tree's number of indices) and the land's vertex offset (the
   tree's number of vertices). Two `HostBuffer`s, as Step 10's.
4. `MakeTrees`: refuse a target that is not 512 by 512. The camera's matrix: `Common::Perspective` of 50 degrees, given
   in radians (`glm::radians()`), aspect `1.f`, then `kFar`, then `kNear`, in that order, times `Common::LookAt`. A `HostBuffer` of what
   `MakeForest` returns, storage usage.
5. `MakeDepth`: an image of the target's size, `VK_FORMAT_D32_SFLOAT`, depth-stencil attachment usage.
6. `MakeSet`: a set layout with binding 0, a storage buffer for the vertex stage; an allocator of one set with room
   for five storage buffers; allocate the set; write the trees at binding 0.
7. `MakeLand`: a `GraphicsPipelineBuilder` with the two shaders; the vertex binding and the three attributes of
   `Common::Vertex3D::Layout()`; no face culled; the target's colour format, the depth format, the depth test
   `VK_COMPARE_OP_GREATER`, depth written; the set's [[layout]]; a push constant range for the vertex and fragment
   stages of the size of `Draw`.
8. `land.vert`: the README's `Tree`, the table at binding 0, the push block. The tree is `gl_InstanceIndex`; `across`
   is its height times its spread; the position is the foot plus the mesh position times (`across`, height,
   `across`); the normal is the mesh's divided by that same vector. Pass on the position, the normal, `uv.y` as
   `along`, and, flat, what the vertex is, `uv.x` as a `uint`.
9. `land.frag`: five stand-in colours, bark, crown, ground, rock, snow; the colour is the one for what the vertex is,
   times a little of `along`, times the README's light.
10. `ExecuteIteration`, in place of the clear: the target and the depth buffer to their attachment layouts; a
    rendering on both, the colour cleared to the sky and stored, the depth cleared to `0.f`. The whole target's
    viewport and scissor; bind the pipeline, the set and the two buffers; push the matrix. Draw the land:
    `vkCmdDrawIndexed` with its index count, one [[instance]], its first index, its vertex offset, first [[instance]]
    `kLand`. Draw the trees: the tree's index count, `kTrees` [[instances]], first index 0, vertex offset 0, first
    [[instance]] 0. End the rendering; the target to its `FinalLayout()`.

@rules
the projection given the far plane first and the near plane second | depth is then 1 at the near plane and 0 at the far one (`renders/model.out`, lines 9 and 10). Measured, standard depth with its own clear and test: only "A mountain's snow is in front of its rock" fails: the snow and its rock get one depth, and the rock wins (run b30). Measured, standard depth turned round by the viewport's depth range, 1 to 0: only the snow's check fails again, as Lesson 43, Step 5 said of a depth reversed afterwards (run b31).
the depth buffer cleared to 0 | 0 is the far plane. Measured cleared to 1: nothing is nearer than the near plane, nothing is drawn, and all ten checks fail (run b32).
the test `GREATER` (Step 19 makes it `GREATER_OR_EQUAL`) | the nearer [[surface]] has the greater depth. Measured, the projection reversed and the clear and the test left as they were, 1 and `LESS_OR_EQUAL`: the farthest [[surface]] wins every pixel, and seven checks fail, "A pine near the camera hides what is behind it" and the snow's among them (run b33).
the depth buffer `D32_SFLOAT` | Lesson 43, Step 3. Measured, reversed depth in `X8_D24_UNORM_PACK32`: only the snow's check fails (run b35); in `D16_UNORM`, the same (run b34); standard depth in 24 bits, the same (run b36).
the land drawn with first [[instance]] 512, the trees with 512 [[instances]] from 0 | `gl_InstanceIndex` is the object, and object 512 is the land's row of the table. No run of this app changes it (App A's run a43 is the same mistake there): checked only by reading it.
the README's meshes, forest and camera, as they are | every check reads a pixel of this scene.

@checks Still stage 3: the shader the spec names is Step 18's.

@hint
`Common::Vertex3D::Layout()` gives the stride and the three attributes; a loop adds them to the builder. The normal
divided by the scale, not multiplied: a tree stretched upwards has faces that lean more, and that is what dividing
does. `uint(uv.x)` turns 0.0 to 4.0 into 0 to 4. If the picture is all sky, the clear is 1 or the test is `LESS`: with
depth reversed nothing can pass those.

@pseudo
MakePool:
    tree = MakeTree(); land = MakeLandMesh()
    vertices = tree.vertices + land.vertices; indices likewise
    treeIndices_ = tree.indices.size(); landIndices_ = land.indices.size()
    landFirstIndex_ = tree.indices.size()
    landVertexOffset_ = tree.vertices.size()

MakeTrees:
    camera_ = Perspective(radians(50), 1, kFar, kNear)   (far first)
              * LookAt(kEye, kLookAt)
    trees_ = HostBuffer(MakeForest(seed_), STORAGE_BUFFER)

MakeLand: ... .SetDepthFormat(D32_SFLOAT)
              .SetDepthTest(true, GREATER).SetDepthWrite(true) ...

land.vert:
    tree = trees[gl_InstanceIndex]
    across = tree.height * tree.spread
    size = (across, tree.height, across)
    world = tree.foot + position * size
    worldNormal = normal / size;  along = uv.y;  what = uint(uv.x)
    gl_Position = viewProjection * (world, 1)

land.frag:
    colour = kStandIn[what] * (0.75 + 0.25 * along)
    colour *= 0.5 + 0.5 * max(dot(normalize(worldNormal), kSun), 0)

ExecuteIteration:
    begin rendering: colour cleared to kSky, depth cleared to 0
    whole viewport; bind land_, set_, the pool; push camera_
    vkCmdDrawIndexed(landIndices_, 1, landFirstIndex_,
                     landVertexOffset_, 512)             (the land)
    vkCmdDrawIndexed(treeIndices_, 512, 0, 0, 0)          (every tree)
    end rendering; target -> FinalLayout()

@mine

@seen Still stopped at stage 3. Run the app yourself (`Apps/85b/Build/app`): a green forest, every crown in the same green, and dark grey mountains with pale tops. The pale tops are this step's proof: each is a triangle of snow 0.03 in front of its mountain, more than 400 away. The reference app after this step, run that way here with `--frames 3` (`renders/pictures.out`):

@image 85b-hand-step-16.png App B after Step 16, run by hand: one green for every tree, and the snow in front of each mountain's rock.

## Step 17 · A table of materials, and the seasons {think}

@job
`Forest.hpp`, `Forest.cpp` and both shaders again: a step of `Setup`, `"materials"`, two functions, `AddMaterial` and
`TurnSeason`, a table of 12 materials in a storage buffer, and a `BindlessIndexAllocator` that says which of its rows
are free. Every [[surface]] now takes its two colours from the table, by a slot the app pushes. Each frame is drawn in a
season, and while a frame is being drawn the app makes the next season ready: a material that changes gives its slot
back and takes another, and its colours go into the new row. Inputs: the README's materials and its year; result: the
forest in spring at frame 0, summer at frame 1, autumn at frame 2. A table with no free row is `OutOfMemory`, and ends
the run.

@idea
1. **One table, and a number for each draw.** Lesson 41, Step 1: instead of binding something else for each
   material, everything a draw may need is in one table, bound once, and the draw is told a row's number. Here a row
   is two colours in a storage buffer, and the numbers go in the push constants: eight of them, one for each use,
   bark, pine, birch, maple, ground, rock, snow, culled. The vertex shader works out a vertex's use from what it is
   and its tree's species, looks up that use's slot, and hands it on to the fragment shader, flat.
2. **Who says which rows are free.** `BindlessIndexAllocator` ([Lesson 41](lesson:41#step-9), Step 9): `Acquire`
   returns a free slot, or nothing when the table is full. `AddMaterial` asks it for a slot and writes the two
   colours into that row of the buffer, and no other row: `Buffer::Write` ([Lesson 15](lesson:15#step-15), Step 15)
   takes the bytes and where they go. The app never chooses a row itself, and never assumes one.
3. **The next season is made ready while this frame is drawn.** `Submit` hands the frame to the GPU and returns; the
   framework waits for it only after `ExecuteIteration` has returned ([Lesson 37](lesson:37#step-19), Step 19). A
   renderer uses that time, and so does this app: straight after `Submit` it calls `TurnSeason` for the next frame's
   season. For the birch, the maple and the ground: the same colours as now, and the material keeps its slot
   (spring's ground is summer's); other colours, and its slot is given back with `Release`
   ([Lesson 41](lesson:41#step-10), Step 10) and a new material added.
4. **The frame in flight still reads the old row.** The GPU reads the table as it draws, some time after `Submit`
   returned. Colours written over a row that frame reads would change the frame being drawn: Lesson 41, Step 3's
   slot reused too early. So a slot given back is not free at once: the allocator hands it out again only
   `framesInFlight` calls of `EndFrame` later ([Lesson 41](lesson:41#step-11), Step 11), and until then `Acquire`
   gives another row. Here one frame is in flight, the one just submitted; `EndFrame` is called first thing in the
   next frame, when the framework has waited for the last one.
5. **Twelve rows are enough.** Eight materials are in use and up to three wait. Without `EndFrame`, or without
   `Release`, nothing ever comes back, and the second change of season finds the table full.

@figure slots

@plan
1. `Forest.hpp`: the structure `Material`, two `glm::vec4`, low and high; an enumeration `Use` of the eight uses in
   the README's order, with a ninth name for their number; `Draw` gains an array of eight `uint32_t`, the slots; the
   functions `MakeMaterials`, `AddMaterial` (two colours as `uint32_t`; returns a slot or an error) and `TurnSeason`
   (a season's number); the members `slots_`, the allocator; `slotOf_`, an array of eight `uint32_t`; `season_`,
   `0u`; and the buffer `materials_`.
2. `Forest.cpp`: the constant `kTableSize`, `12u`; the README's `Season` and `kYear`, copied. The constructor makes
   `slots_` with `kTableSize` slots and `1u` frame in flight. `Setup` gains `"materials"`, before `"set"`.
3. `AddMaterial`: `Acquire()` a slot; if there is none, return the error `OutOfMemory`. Make a `Material` of the two
   colours, `Common::Colour::FromHex` of each as a `vec4`; `Write()` its bytes into the buffer at the slot times the
   size of a `Material`; return the slot.
4. `MakeMaterials`: the buffer first, a `HostBuffer` of 12 empty materials, storage usage. Then `AddMaterial` for
   bark, pine, rock, snow and culled, in the README's order, each slot kept in `slotOf_` at its use; then spring's
   birch, maple and ground.
5. `TurnSeason`: for the birch, the maple and the ground, in that order: if the new season's two colours are those of
   the season the table is ready for, nothing; otherwise `Release()` the use's slot (a refusal is `InvalidArgument`),
   and `AddMaterial` the new colours, its slot kept in `slotOf_`. Then remember the season.
6. `MakeSet`: binding 1, a storage buffer for the fragment stage; write the materials there.
7. `ExecuteIteration`: first, `EndFrame()`. Push `slotOf_` with the matrix. At the end: if `Submit` fails, return its
   error; otherwise return what `TurnSeason` gives for the next frame's season, the frame's `Index()` plus 1, modulo 4.
8. `land.vert`: the push block gains an array of eight `uint`, the slots. The use: 0 for bark; for a crown, 1 plus the tree's species;
   otherwise what the vertex is plus 2. Pass on, flat, the slot the block has for that use, in place of what the
   vertex is.
9. `land.frag`: the structure `Material` and the table at binding 1, 12 of them, `readonly`. The colour is the
   material's low and high mixed by `along`, in place of the stand-ins.

@rules
a slot is what `Acquire` returned, and nothing else | Lesson 41, Step 1: a number in a push constant is only a number, and the row it names holds whatever was last written there. Measured, the shader taking the use's own number for the slot: nine of the ten checks fail (run b20). Measured, a season's new slot not kept, so that the old one is still pushed: the next change gives that old slot back a second time, `Release` refuses it, and stage 4 stops on exit code 1 with "a slot given back that was not in use" in the log (run b21).
a new material's colours go into the row `Acquire` returned, and only there | measured, written into the row just given back instead: seven checks fail, the season's three and four of the map's, whose colours come from the same table (run b22). Measured, never written: the same seven (run b26).
the allocator made for 1 frame in flight, and `Release` then `Acquire` at a change | the frame just submitted reads the old row while the new colours are written. Measured with 0 frames in flight, a slot free the moment it is given back: `Acquire` returns the very slot, winter's colours land in the rows autumn's frame is reading, and the same seven fail (run b25). Measured with no allocator at a change, the new colours written over the old row: the same (run b27). Both are races between the CPU's write and the GPU's reads: each was run three times (`renders/appvariants.out`), and each time the write came first and the same seven checks failed. A GPU slower to start could read the old colours first and pass.
`EndFrame` once a frame, first, and `Release` for a material that changes | 8 materials are in use, and a change gives back 2 or 3. Measured without `EndFrame`: the slots given back never come round, the second change's `Acquire` finds the table full, and stage 4 stops on exit code 1 with "the table of materials is full" in the log (run b23). Measured without `Release`: the same (run b24).
the next season made ready after `Submit`, not before the frame is recorded | a frame is drawn with the slots as they are when it is recorded. Measured, made ready before: the third frame is drawn in winter, and the same seven fail (run b28).
the seasons, the materials and their order, as the README has them | the checks read autumn's colours on the third frame.

@checks Still stage 3: the shader the spec names is Step 18's.

@hint
`std::optional<uint32_t> slot = slots_.Acquire(); if (!slot) ...`. A function that returns `Result<uint32_t>` returns
an error with `Failed(...).GetError()`: `Failed` logs and gives a `Result<void>`, and its error is what the other
`Result` takes. `MoveInto(slotOf_[Birch])` stores a slot and gives back the `Result<void>` to test.
`std::as_bytes(std::span<const Material>(&material, 1u))` is one material as `Write` wants it. In GLSL, `uint
slots[8]` in a push block takes 32 bytes, as the C++ array does.

@pseudo
AddMaterial(low, high):
    slot = slots_.Acquire()
    none: return Failed(OutOfMemory, "the table of materials is full")
    material = { FromHex(low) as vec4, FromHex(high) as vec4 }
    materials_->Write(material's bytes, slot * sizeof(Material))
    return slot

TurnSeason(season):
    was = kYear[season_]; now = kYear[season]
    for use in Birch, Maple, Ground, with its two colours then and now:
        the same colours: nothing
        else: slots_.Release(slotOf_[use])    (false: InvalidArgument)
              slotOf_[use] = AddMaterial(now's low, now's high)
    season_ = season

ExecuteIteration(frame):
    slots_.EndFrame()                (the last frame is over)
    ... push { camera_, slotOf_ } ...
    end cb;  frame.Submit(cb), or return its error
    return TurnSeason((frame.Index() + 1) % 4)   (while it is drawn)

land.vert:
    what = uint(uv.x)
    use = what == 0 ? 0 : (what == 1 ? 1 + tree.species : what + 2)
    slot = draw.slots[use]                              (flat out)

land.frag:
    material = materials[slot]
    colour = mix(material.low.rgb, material.high.rgb, along)

@mine

@seen Still stage 3. Run by hand, `Apps/85b/Build/app --frames 3`: autumn, gold birches and red maples among the pines; `--frames 1` is spring, `--frames 4` winter. The reference app after this step, with `--frames 3` (`renders/pictures.out`):

@image 85b-hand-step-17.png App B after Step 17, run by hand with three frames: autumn.

## Step 18 · The culling, and one call for the trees {think}

@job
`Shaders/cull.comp`, new, and `Forest.hpp` and `Forest.cpp` again: the six planes in a buffer, the commands and their
count, the set's bindings 2, 3 and 4, a step of `Setup`, `"cull"`, three more features of the device, and in the frame
a fill, a dispatch and one `vkCmdDrawIndexedIndirectCount` in place of the draw of 512 [[instances]]. It is Steps 12 and
13 again, for trees, in one step: the second time, you know where each piece goes. Inputs: the trees and the camera's
matrix; result: the same picture, drawn from the commands of the trees the camera can see, and one line in the log.

@idea
1. **Six planes this time.** No depth clamp here, so the volume is all of Step 5's table: row 3 plus and less row 0,
   plus and less row 1, row 2, and row 3 less row 2. With depth reversed, row 2 is the far plane and row 3 less row 2
   the near one; the test needs neither name. The six go into a small storage buffer, not push constants, for want of
   room: this shader and Step 19's fragment shader both read them, and Step 19's push block is 112 bytes already.
   Six `vec4` more would make it 208, and a device has to allow only 128 (`maxPushConstantsSize`).
2. **A tree's sphere.** The table has a foot, a height and a spread. The sphere's centre is the foot raised by half
   the height, and its radius 0.6 of the height: enough for the foot, the top and the crown's widest ring at any
   spread the README makes.
3. **The slot and the command**, as Step 12's: `atomicAdd` on the count, and an indexed command at that slot. Every
   tree is the pool's first mesh, so the first index and the vertex offset are 0, and the index count is pushed to
   the shader; the tree's number is the first [[instance]].
4. **The frame's order**, as Steps 12 and 13: the fill, its barrier, the dispatch; a barrier to the draw's indirect
   read; and the host-read barrier, for `Cleanup`'s line in the log. `DispatchFor`, `ValidateDispatch`,
   `QueryIndirectLimits` and `ValidateIndirectDraw` check the dispatch and the call before anything is recorded
   (Lessons [55](lesson:55#step-9) and [82](lesson:82#step-8)).
5. **One call, in place of 512 [[instances]].** `vkCmdDrawIndexedIndirectCount` draws the kept trees, each a command of
   one [[instance]]. The land is still the CPU's own draw.

@plan
1. `Forest.hpp`: the override `Cleanup`; the function `MakeCull`; the members `culled_`, `frustum_`, `commands_`,
   `count_`, `cull_` and `groups_`.
2. `Forest.cpp`: the constants `kGroup`, `64u`, and `kStride`; the function `Plane`, as
   Step 12's. The device's features gain `ComputeOperations()` and the three features of Step 13. `Setup` gains
   `"cull"`.
3. `MakeTrees`, after the camera's matrix: its transpose; the six planes, `Plane()` of row 3 plus row 0, row 3 less
   row 0, row 3 plus row 1, row 3 less row 1, row 2, row 3 less row 2; a `HostBuffer` of the six, storage usage.
4. `MakeSet`, first: the commands and the count, made as Step 12's, for `kTrees` commands. The set's [[layout]]: binding
   0 gains the compute stage; bindings 2, 3 and 4 are storage buffers for the compute stage. Write the planes at 2,
   the commands at 3, the count at 4.
5. `MakeCull`: as Step 12's and Step 13's together: the groups and their check against `QueryComputeLimits()`, the indirect limits and the call's
   check, then a compute pipeline with the shader, the set's [[layout]] and a push constant range of the size of one
   `uint32_t`.
6. `Shaders/cull.comp`: local size 64; the structures `Tree` and `Command`; the trees at binding 0 and the planes at
   binding 2, `readonly`; the commands at binding 3, `writeonly`; the count at binding 4; the push block, one `uint`,
   the tree's index count.
7. `main`: the tree is the global invocation's x; return if it is not below `512u`. The centre: its foot plus half
   its height along y. The radius: `0.6` of its height. For each of the six planes: return if the plane's xyz dotted
   with the centre, plus its w, is less than minus the radius.
8. The slot: what `atomicAdd()` of `1u` on the count returns. At that slot, a `Command`: the pushed index count,
   `1u`, `0u`, `0`, the tree.
9. `ExecuteIteration`, after `EndFrame()` and the command buffer's begin: the fill, its barrier, the bind, the push of
   `treeIndices_`, the dispatch; `RecordMemoryBarrier()` to the draw's indirect read; `RecordHostReadBarrier()`. In
   the rendering, in place of the trees' draw: `vkCmdDrawIndexedIndirectCount`, as Step 13's, with `kTrees`. Before
   `Submit`, set `culled_`.
10. `Cleanup`: as Step 12's; log the README's line, with the count in it.

@rules
six planes, each scaled; culled when the sum is less than minus the radius for any plane | Step 5. Measured, the centre alone: 124 trees kept, 18 fewer, as many as the model loses, and only "A tree whose sphere reaches into the wedge is kept" fails (run b01). No test: 512, and only "A tree behind the camera is grey on the map" fails (run b02). Measured with row 3 plus row 2 in place of row 2, OpenGL's near plane, which with depth reversed lies beyond the far plane: the same 142 trees and the same picture to the pixel (`renders/pictures.out`), because in this forest no verdict depends on the far plane (run b11). Checked only by reading it.
the sphere: the foot raised by half the height, 0.6 of the height | the README's. Measured with the foot as the centre: 143 kept, one tree more, a dot in colour on the map (17 pixels differ, `renders/pictures.out`), and every check passes (run b08). Checked only by reading it.
the slot from `atomicAdd`; the command's first [[instance]] the tree | stage 3's check, "Each kept tree takes its slot atomically". Measured, the slot as the first [[instance]]: four checks fail, two of the map's and the birches' and the maples' (run b03). Measured, the count read and written back: `RunApps` stops at stage 3 (run b14).
the fill before the dispatch, every frame | the shader only adds. Measured without it: the third frame's count is 426, three times 142; the draw reads the same 142 commands three times over and the picture is right; no check of this app sees it, only the log (run b04). App A's tally is what shows this mistake. Checked only by reading it, and by the log.
the barrier from the shader's writes to `DRAW_INDIRECT`'s `INDIRECT_COMMAND_READ` | measured without it: stage 4 stops on a hazard at `vkCmdDrawIndexedIndirectCount` (run b05).
the three features, and the checks of the dispatch and the call | Step 13's rules, for this device. No run of this app leaves a feature or a check out (App A's runs a34, a37 and a41 do): checked only by reading it.
the log line `the culling kept K of 512 trees` | the README asks for it; Step 6 compares it with the model's 142.

@checks Only "Each kept tree takes its slot atomically" is this step's own. The others first become readable here, because stage 3 waited for this step's shader: the snow's and the pine's are the work of Step 16's depth, and the birches', the maples' and the ground's of Step 17's seasons; the rule each depends on names it. From this step on the trees they read are drawn by the culling's commands, so a wrong command fails them too (run b03).

@hint
Write the shader from Step 12's, from memory first: local size, structures, buffers, the early return, the loop over
the planes, `atomicAdd`, the command. What differs: six planes from a buffer, the sphere worked out from the tree, and
`Command(mesh.indexCount, 1u, 0u, 0, tree)`. The trap in the set: binding 1 is the materials', for the fragment
shader; the culling's bindings are 0, 2, 3 and 4.

@pseudo
MakeTrees, after camera_:
    rows = transpose(camera_)
    planes = Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]),
             Plane(rows[3] + rows[1]), Plane(rows[3] - rows[1]),
             Plane(rows[2]),           Plane(rows[3] - rows[2])
    frustum_ = HostBuffer(planes, STORAGE_BUFFER)

cull.comp:   local size 64
  tree = global id .x;  if tree >= 512: return
  t = trees[tree]
  centre = t.foot + (0, 0.5 * t.height, 0);  radius = 0.6 * t.height
  for p = 0 to 5:
      if dot(planes[p].xyz, centre) + planes[p].w < -radius: return
  slot = atomicAdd(drawCount, 1)
  commands[slot] = Command(mesh.indexCount, 1, 0, 0, tree)

ExecuteIteration:
    slots_.EndFrame();  begin cb
    vkCmdFillBuffer(count_, 0, 4 bytes, 0)
    RecordMemoryBarrier(ALL_TRANSFER, TRANSFER_WRITE ->
                        COMPUTE_SHADER, STORAGE_READ | STORAGE_WRITE)
    bind cull_, set_ (compute); push treeIndices_; vkCmdDispatch(groups_)
    RecordMemoryBarrier(COMPUTE_SHADER, STORAGE_WRITE ->
                        DRAW_INDIRECT, INDIRECT_COMMAND_READ)
    RecordHostReadBarrier(COMPUTE_SHADER, STORAGE_WRITE)
    ... the land's draw ...
    vkCmdDrawIndexedIndirectCount(cb, commands_, 0, count_, 0,
                                  kTrees, kStride)

@mine

@seen Every stage runs now. The picture is Step 17's autumn, drawn from 142 commands: the log has `the culling kept 142 of 512 trees`, the model's count. The checks that pass read the picture; the map's wait for Step 19.

## Step 19 · The map: what the culling kept, from above {think}

@job
`Forest.hpp`, `Forest.cpp` and the two land shaders again: a second camera, a second rendering in each frame, and
three more push constants. In the 200 by 200 pixels from (304, 8), the forest from straight above: the ground,
darker where the main camera's planes leave it out; all 512 trees as grey dots; and over them, in their own colours,
the trees the culling kept, drawn by the same commands as in the picture. Inputs: the commands, the count, the planes
and the table; result: the culling's verdicts, where they can be seen and checked.

@idea
1. **A debugging [[view]] of a decision.** The picture cannot show what was culled: it was culled because it is not
   there. A second camera that sees everything can. `Common::Orthographic` looks straight down on the forest's 300
   by 300 units, with -z, the main camera's way ahead, up the map.
2. **The same commands, drawn again.** A coloured dot must mean "the culling kept this tree", not "the CPU thinks it
   would be kept". So the map's coloured trees are drawn by the very `vkCmdDrawIndexedIndirectCount` the picture
   used, the commands and the count the GPU wrote, through the map's camera.
3. **Grey first, colour over it.** One draw of all 512 [[instances]] in the culled material, then the kept ones. A kept
   tree's coloured copy lands exactly on its grey copy, at the same depth: with `GREATER` it would lose to itself,
   so the test becomes `GREATER_OR_EQUAL`. Where two different trees' dots overlap, the taller is nearer the map's
   camera and wins, whatever order the GPU took the slots in.
4. **Dots, and flat colours.** From above a tree is a few pixels. A push constant, when above 0, makes every crown
   that radius, 5.5 here, a dot about 7 pixels across on the map, and makes the colours flat: the material's high colour, no sunlight. A second, when 1, puts
   every crown and trunk in the culled material's slot. A third, when 1, asks the fragment shader for the wedge.
5. **The wedge is the test itself, a pixel at a time.** For the map's ground, the fragment shader takes the
   ground's point in the world and Step 18's six planes, and darkens the pixel if the point is outside any of them:
   what stays bright is the ground the camera can see. A tree's dot in colour outside the bright wedge is a tree
   whose sphere reaches in: Step 5's test keeps it.
6. **A second rendering.** The map needs the picture's colour kept and a depth buffer of its own: a rendering that
   loads the colour and clears the depth to 0 again, with the map's rectangle as viewport and scissor
   (Lesson 24, Step 5).

@figure frame_b

@plan
1. `Forest.hpp`: `Draw` gains a `float`, the dot's radius, and two `uint32_t`, grey and wedge, and one unused
   `uint32_t`: 112 bytes. The member `overhead_`, a matrix.
2. `Forest.cpp`: the constants `kDot`, `5.5f`, and `kMap`, the rectangle 200 by 200 at (304, 8). In `MakeTrees`:
   `overhead_` is `Common::Orthographic` from minus `kHalf` to `kHalf` both ways, with `200.f` then `1.f` for its
   depth, times `Common::LookAt` from (0, 100, 0) to the origin with (0, 0, -1) as up.
3. `MakeSet`: binding 2 gains the fragment stage. `MakeLand`: the comparison becomes
   `VK_COMPARE_OP_GREATER_OR_EQUAL`.
4. `land.vert`: the push block gains the three. `across` is the dot over `0.3` when the dot is above 0; `along` is
   `1.0` then. When grey is 1 and the vertex is bark or crown, its use is 7, the culled material.
5. `land.frag`: the planes at binding 2, and the push block. The sunlight only when the dot is `0.0`. When wedge is 1:
   the pixel is inside if, for all six planes, the plane's xyz dotted with the world position, plus its w, is not
   below 0; outside, the colour is multiplied by `0.55`.
6. `ExecuteIteration`: the picture's push becomes the matrix, the slots, `0.f`, `0u`, `0u`. After the picture's
   rendering ends, begin a second: the colour loaded, the depth cleared to `0.f`. Set the viewport to `kMap`, depth
   0 to 1, and the scissor to `kMap`.
7. Three draws, each after a push with `overhead_`, the slots and `kDot`: the land, with wedge 1; all the trees,
   `kTrees` [[instances]], with grey 1; the kept trees, `vkCmdDrawIndexedIndirectCount` again, with neither. End the
   rendering.

@rules
the kept trees drawn on the map by the culling's own commands and count | a coloured dot is then the GPU's verdict. "A tree the camera sees is in colour on the map" and "A tree behind the camera is grey on the map" read one dot of each kind; "A tree whose sphere reaches into the wedge is kept" reads a coloured dot outside the bright wedge. Measured, the centre alone: that dot is grey (run b01). Measured, no test: every dot is in colour (run b02). Measured, the coloured trees drawn by the CPU's own draw of all 512: "A tree behind the camera is grey on the map" fails (run b13).
grey first, then the kept trees; the test `GREATER_OR_EQUAL` | measured with the kept trees drawn first: the grey dots cover them, and "A tree the camera sees is in colour on the map" and "A tree whose sphere reaches into the wedge is kept" fail (run b06). Measured with `GREATER`: no coloured copy passes, every dot is grey, and the same two fail (run b10).
the second rendering clears the depth again | the map is not behind the picture. Measured with the picture's depth kept: the same picture to the pixel (`renders/pictures.out`), and every check passes: in this scene each of the map's pixels has a depth at least the picture's there (run b09). Another scene could hide the map behind it: checked only by reading it.
the ground darker outside the six planes | "The map's ground is bright where the camera sees" and its partner read one pixel inside the wedge and one outside. Measured with the wedge off: "The map's ground is dark where the camera does not see" fails (run b07). With the test turned round, the ground dark inside the wedge: "The map's ground is bright where the camera sees" fails (run b12).
the map's rectangle, camera, dot and flat colours as the README has them | the checks read single dots, each about 7 pixels across. No run changes these numbers: checked only by reading it.

@checks

@hint
`VkRect2D kMap{{304, 8}, {200u, 200u}}` is the scissor as it is, and its four numbers as floats are the viewport. The
three pushes differ in one or two members: a small lambda that takes a `Draw` and calls `vkCmdPushConstants` keeps
them short. In the fragment shader, start with `bool inside = true;` and `&&` each plane's test into it. If the map
is all grey dots, the test is still `GREATER`.

@pseudo
overhead_ = Orthographic(-150, 150, -150, 150, 200, 1)   (reversed too)
            * LookAt((0, 100, 0), (0, 0, 0), up (0, 0, -1))

land.vert:
    across = draw.dot > 0 ? draw.dot / 0.3 : tree.height * tree.spread
    along  = draw.dot > 0 ? 1 : uv.y
    if draw.grey == 1 and what <= 1: use = 7

land.frag:
    if draw.dot == 0: colour *= the sunlight
    if draw.wedge == 1:
        inside = true
        for p = 0 to 5:
            inside = inside and dot(planes[p].xyz, world) + planes[p].w >= 0
        if not inside: colour *= 0.55

ExecuteIteration, after the picture's rendering:
    begin rendering: colour loaded, depth cleared to 0
    viewport and scissor: kMap
    push { overhead_, slotOf_, kDot, grey 0, wedge 1 }
    vkCmdDrawIndexed(landIndices_, 1, landFirstIndex_,
                     landVertexOffset_, 512)
    push { overhead_, slotOf_, kDot, grey 1, wedge 0 }
    vkCmdDrawIndexed(treeIndices_, 512, 0, 0, 0)
    push { overhead_, slotOf_, kDot, grey 0, wedge 0 }
    vkCmdDrawIndexedIndirectCount(cb, commands_, 0, count_, 0,
                                  kTrees, kStride)
    end rendering

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 85
RunApps.bat 85
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each
frame, and passed every check of their [[specs]], with no error and no hazard from the validation layer (1.4.357; the script counts the log's lines of `ERROR` and of
hazards, not its warnings):

@terminal renders/window.out

The expected colours of both [[specs]] are the reference apps' on this GPU. A check of the tally or of the map reads a
flat colour to within 3 of 255. A check of a rock or of a tree reads a lit [[surface]], to within 8, at a pixel chosen
away from an edge; the planet's check reads to within 10, the snow's to within 6. One check of a lit [[surface]] is as
tight as the flat ones: App B's ground in the picture, to within 3; it is the likeliest to differ on another GPU. A
GPU that puts an edge one pixel elsewhere should still pass, but that has not been tried.

Then play. App A: `--seed 7`, another belt; the tally's length is the log's count. App B: `--frames 1` is spring,
`--frames 4` winter, and `--seed 7` another forest. Each of these was run here on the finished apps, with
layer 1.4.357 on lavapipe (`renders/options.sh`, `renders/options.out`): exit code 0, and no error. With `--seed 7` the belt kept 256 rocks and
the tally was 256 pixels long. The pixel of the birch that a check reads was rgb(126, 173, 76) at `--frames 1`, green;
rgb(197, 157, 41) at `--frames 3`, gold; and rgb(131, 123, 117) at `--frames 4`, bare, with the ground's pixel
rgb(204, 210, 215), snow.

@box At work
Renderers cull a whole scene this way, usually with a count of tens of thousands: one compute pass tests every
object's bounds against the camera's planes and writes a command for each object it keeps, with a first [[instance]]
that finds the object's data. The test rarely stops at the planes: Lesson 86 asks a second question, is the object
hidden behind something nearer; in a renderer that test usually sits in this same shader, after the planes, and its
verdict goes into the same count. A map like App B's
is a debugging tool most engines have, often with the camera's planes frozen while the camera itself flies on, so
that what the cull leaves out can be looked at from outside. And the materials of a culled scene are picked by
number for the reason App B's are: when the GPU decides what is drawn, the CPU cannot bind a material between draws.
@end

# Where this shows up next

- [Lesson 86](lesson:86) is hierarchical depth and occlusion: culling what is on the screen but hidden, with a
  pyramid of the depth buffer.
