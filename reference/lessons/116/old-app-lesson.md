lesson: 116
title: Build, update, compaction
emoji: 🔄
kind: Shader
time: about two and a half hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 115, about ten minutes. A colleague's mask test never skips the glass. Before you open a hint,
say which bits 0x01 and 0x02 have in common.

@fixit 115a

# Before you start

@outcome
A scene that changes after it is built, kept current without building it again: a mesh whose corner is dragged, its
bottom level **refitted**, and an [[instance]] that [[moves]], the top level **updated**; then a larger structure
**compacted**, with the sizes before and after. Measured first, on the course's GPU: the step with each update left
out, with both built anew, with a refit the structure was not built for, and a compaction. Then you write all of it:
the app, Lesson 115's with the updates and the compaction, and its trace.

**Time:** about two and a half hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps
and a run.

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
  (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03668`). For a bottom level this is a **refit**. It
  is allowed only for a structure built with `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR`, and needs scratch
  of the sizes' `updateScratchSize`.
- **Compact it**, once it is built with `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR`: ask how many bytes
  it needs now, and copy it into a structure of that size.

@figure chain

## Step 2 · Measured: one step of animation {background}

One square, two [[instances]] of it, custom indices 0 and 1, both levels built to allow updates. One step: vertex 3
dragged out, the second [[instance]] [[moved]] right. Then the levels kept current one way or another, and one ray per pixel
coloured by [[instance]], darker on the square's second triangle (`renders/measure116.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-36

@image 116-right.png,116-norefit.png,116-noupdate.png Left: refitted and updated. Middle: updated, not refitted. Right: refitted, not updated. Four times as large.

@figure cases

Refitted and updated, both squares are stretched and the second is in its new place. Built anew: the same pixels. It
even used the same scratch, since on this GPU `updateScratchSize` equals the build's (41,256 bytes for the bottom level,
41,304 for the top). Not refitted, both squares keep their old shape,
the second in its new place. Not updated, the second square stays where it was, and neither is stretched, though the
bottom level was refitted: the top level was built over the bottom level as it was, and nothing told it of the change.
The order matters too:

@terminal renders/make.out 51-58

Updated first and refitted after, the top level was again built over the old bottom level, and the stretched parts
were missed as if there had been no refit. The validation layer said nothing for any of them: each structure was valid,
of an old scene. After a mesh changes, refit its bottom level, then update every top level above it.

## Step 3 · Measured: a refit the structure was not built for {background}

@terminal renders/make.out 37-45

The picture is right, and the layer reports the call: "For each element of pInfos, if its mode member is
VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR, its srcAccelerationStructure member must have previously been
constructed with VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR set in
VkAccelerationStructureBuildGeometryInfoKHR::flags in the build"
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`). A right picture here is this GPU's; the specification
forbids the call, so what another GPU makes of it is not defined.

## Step 4 · Measured: compaction {background}

A grid of 40 by 40 quads built to allow compaction; its compacted size written into a query of type
`VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR` by `vkCmdWriteAccelerationStructuresPropertiesKHR`; a
structure of that size; a copy with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`:

@terminal renders/make.out 46-50

@figure compaction

On the course's GPU the compacted size is the built size, 332,792 bytes: nothing to reclaim. That is this driver's;
the query is how an app finds out on each GPU, and the copy traces the same 1,024 pixels as the original.

## Step 5 · What the app does, and its mistakes {background}

Lesson 115's app, with one square in a host-visible vertex buffer and two [[instances]] of it, both levels built to
allow updates; before the top level, a grid built, its compacted size queried, the compacted copy made and both sizes
logged, and the copy a third [[instance]] in the frame's empty top right; the step written into the two buffers; the
bottom level refitted, then the top level updated; the trace. The finished
app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`, which needs the
maintainer's reference app, and `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| the BLAS not refitted | stage 5, 4 of 6 | (25, 15) and (52, 35) black: the stretched parts missed |
| the new vertices not written into the vertex buffer | stage 5, 4 of 6 | the same two pixels black, as with no refit |
| the TLAS not updated | stage 5, 2 of 6 | the [[moved]] square still at (25, 41), and the stretched parts missed |
| the new records not written into the [[instance]] buffer | stage 5, 3 of 6 | the [[moved]] square still at its old place, (25, 41) |
| the TLAS updated before the BLAS refit | stage 5, 4 of 6 | (25, 15) and (52, 35) black, as with no refit |
| the BLAS built without `ALLOW_UPDATE` | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667` |
| the TLAS built without `ALLOW_UPDATE` | stage 4 | the same VUID |
| the update with flags 0 | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03759` |
| the update's source not set | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630`, then a crash, exit code 139 |
| the query pool not reset | stage 4, exit code 1 | `VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-queryPool-02494` |
| the compacting copy not recorded | stage 5, 5 of 6 | (55, 8) black: the copy never written |
| the [[instance]] records' address 4 bytes on, off a multiple of 16 | stage 4, exit code 1 | the app's check: "The [[instances]]' address is not 16-byte aligned" |
| the same, without the app's check | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715` |
| the primitive index not read | stage 3 | "Each hit reports which triangle it struck" fails |

The compacted copy is in the scene for the check at (55, 8): without the copy recorded, that pixel is black. That check
has a limit, and it is said plainly: an app that skips the compaction and puts the original grid in the scene draws the
same picture, so the check sees that the copy is made and right, not that the app uses it in place of the original.

Eight changes pass, and the rules say for each why. Both levels built anew in place of the updates: a rebuild from the
new data gives the same picture, so no check can tell the two apart; the difference is what each costs. The original
grid in place of its compacted copy, as above. No barrier after the compacting copy: undefined behaviour that works
here, as Lesson 115's missing barrier does. The result read without `VK_QUERY_RESULT_WAIT_BIT`, because the query's
command buffer had already been waited for, and as 32 bits, because the size fits in 32 bits. A cull mask of 0x01,
because the [[instances]]' masks are 0xFF, and the material index not limited to 1, because every custom index here is
0 or 1. And rays through the pixels' corners, because every checked pixel here lies more than a pixel from any edge
(`renders/edges.out`); Lesson 115 has the check that sees it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson116/main.cpp` (new) | Lesson 115's app: the square's two levels; the step and the updates; the compaction | 7, 8, 9 |
| `apps/lesson116/shader.comp` (new) | the trace, by [[instance]] and by triangle | 10 |

The shader's declarations are Lesson 115's contract (its Step 6), the same four lines: `#version 460`, the extension
`GL_EXT_ray_query` required, the frame at set 0, binding 0, `rgba8`, write-only, and the scene, an
`accelerationStructureEXT`, at set 0, binding 1. The README gives them again.

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 116`
(Linux: `./RunApps.sh 116`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The square and its two levels {think}

@job
`main.cpp`, new, from your Lesson 115 app: the arrow, the glass and the sizes taken out, and in their place one square
mesh, two [[instances]] of it, and both levels built so that they can be updated later. Lesson 115's `build` is split
into parts that Step 8's update can share: `run` records a build and waits for it, `scratch` makes scratch memory, and
`build` returns what an update needs to know of the structure. `triangles` describes a mesh whose buffers the caller
made, so that the caller can write the vertex buffer again. The trace is Lesson 115's, over the new top level. Until
there is a shader `RunApps` stops before it runs the app, so for now it only has to build.

@idea
An update is a build with another mode: the same command, the same kind of description, a different `mode` and a source
structure. So whatever a build and an update share is written once: recording the command with its barrier, and the
scratch. What an update needs that a build does not is the structure itself and the size of the update's scratch, which
the device gave when the structure was first sized; so `build` hands those back. And a structure can be updated only if
it was built to be: the flag goes on now, at the first build, or the update of Step 8 is invalid (Step 3).

@figure chain

@rules
== From your Lesson 115 app
your Lesson 115 app, renamed: the log category `Lesson116`, the program and application name `lesson116`, the title "Build, update, compaction" | the log and `--help` then say which lesson's app this is.
taken out: the arrow, the glass, the four rows and `TurnAndMove`, and the sizes of Lesson 115's Step 9 | this scene is one square, and nothing turns.
kept: the device, its features and extensions, the five functions and the scratch alignment, `buffer`, the frame, the set, the pipeline, the commands and the frame to `--out`, and the structures destroyed at the end | Lesson 115, Steps 7 and 8. A red clear, if you kept Lesson 112's there, may stay here too: the shader writes every pixel.
== The [[helpers]], split
`run(info, count)`: one range of `count` primitives, the build recorded with Lesson 115's barrier after it, in one `ImmediateSubmit`; failed, `Fail` | Lesson 115, Step 7: the barrier makes each build's writes visible to the next build and to the shader. A build and an update are the same command: written once, they cannot differ but in the info.
`scratch(size)`: a buffer of `size` plus the alignment, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, its address rounded up with `AlignUp` | as Lesson 115's build made its scratch: a build and an update each need their own size of it.
`build(type, geometry, count, flags)`: Lesson 115's, with the info's `flags` set to `flags`, its scratch from `scratch(buildScratchSize)`, recorded by `run`; it returns a `Built` of four: the structure, its address, its `accelerationStructureSize` and its `updateScratchSize` | the update of Step 8 needs the structure and the update's scratch size, and Step 9 logs the built size. The two scratch sizes are reported separately, the specification promises no relation between them, and an update's scratch must have the update's (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03672`); on this GPU they are equal (Step 2), and no other GPU was measured.
`triangles(vb, vertexCount, ib, indexCount)`: Lesson 115's `bottom` without making the buffers, which the caller makes and passes in, and without the build: the mesh described from the two buffers' addresses, `ValidateTriangles` (any sentence, `Fail`), and `DescribeTriangles`'s `BlasGeometry` returned | the square's vertex buffer must be one the caller keeps, since Step 8 writes the new vertex into it; and the same geometry is passed again to the refit.
== The square and its two levels
the square of the README in an array of 12 floats the app keeps and can change, its six indices, both in buffers from `buffer` with usage `BUILD_INPUT_READ_ONLY` | a refit reads the vertex buffer as it is then (Step 1): the new vertex goes into this buffer, so it must be host-visible, as `buffer` makes it.
the bottom level: `build` of the square's geometry with the flag `..._ALLOW_UPDATE_BIT_KHR` | an update's source "must have previously been constructed with ... ALLOW_UPDATE ..." (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03667`): measured without it, stage 4 stops on that VUID, though the picture was right (Step 3; `renders/variants.out`, lines 86 to 95).
`Move(x, y)`: 16 floats column by column, the identity but for column 3, (x, y, 0, 1) | `AsInstanceDesc`'s transform is column-major (Lesson 114, Step 9): a move is the last column.
the two [[instances]] through `MakeInstance`: custom index 0 at `Move(-0.5, 0.3)` and custom index 1 at `Move(-0.2, -0.3)`, both the square's bottom level, the mask left at its 0xFF; kept in a `std::vector`, and copied into a buffer with usage `BUILD_INPUT_READ_ONLY` | Step 8 makes the second record again and writes the vector into this buffer, so both are kept. The checks read the red square, custom index 0, and the blue one, custom index 1. Step 9 adds a third record to the vector, before the buffer is made.
the records' address checked to be a multiple of 16; otherwise `Fail`, "The [[instances]]' address is not 16-byte aligned" | Lesson 115, Step 8: the records' address "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`), and nothing promises this buffer that alignment; the allocator gave 64 on the course's GPU. Measured: the address taken 4 bytes on, stage 4 stops on that message (lines 336 to 349); without the check, stage 4 stops on `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715` (lines 350 to 359). The vertex and index buffers' addresses must be multiples of 4 (`-pInfos-03711`, `-03712`), as in Lesson 115: checked only by reading it.
the top level: `build` of Lesson 115's [[instances]] geometry, its count the records' count (2 until Step 9 adds the third), with `ALLOW_UPDATE` too | the top level is updated in Step 8 as well: measured without the flag, stage 4 stops on the same VUID (lines 215 to 224).
the set's binding 1 and the trace over this top level | the shader reads the scene through it.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 10.

@hint
A small `struct Built` declared inside `main`, before the lambdas, holds the four values; `build` returns one with a
brace list. The flags are a `VkBuildAccelerationStructureFlagsKHR`. `triangles` takes the buffers as `const FRG::Resources::Buffer&`
and reads their addresses with `DeviceAddress` (Lesson 15, Step 18). The flag's full name is `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR`. The trap: `build` used to make the
scratch itself; now `scratch` does, for both a build and an update, with the size each needs.

@pseudo
from your Lesson 115 app: rename to Lesson116 / "lesson116",
    Arguments("lesson116", "Build, update, compaction")
    take out the arrow, the glass, the rows, TurnAndMove, the sizes
Move(x, y): {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  x, y, 0, 1}

Built = {handle, address, size, updateScratch}
run(info, count):
    range = {count, 0, 0, 0}
    ImmediateSubmit: buildAs(1 info, the range's address);
        Lesson 115's barrier
    on failure: Fail("Building an acceleration structure failed")
scratch(size):
    b = buffer(size + align, STORAGE_BUFFER, none)
    return AlignUp(b's address, align)
build(type, geometry, count, flags):
    Lesson 115's, with info.flags = flags,
    info.scratch = scratch(sizes.buildScratchSize); run(info, count)
    return Built{the structure, its address,
                 sizes.accelerationStructureSize, sizes.updateScratchSize}
triangles(vb, vertexCount, ib, indexCount):
    mesh from vb's and ib's addresses, the counts, stride 12
    ValidateTriangles: each sentence Fail(it)
    return DescribeTriangles(mesh)

vertices[12] = the README's four vertices; indices[6] = {0, 1, 2, 1, 3, 2}
input = BUILD_INPUT_READ_ONLY; updatable = ALLOW_UPDATE
vb, ib = buffer(their bytes, input, them)
square = triangles(vb, 4, ib, 6)
blas = build(BOTTOM_LEVEL, square.geometry, its primitiveCount, updatable)
records: k = 0, 1: MakeInstance(Move(-0.5, 0.3) or Move(-0.2, -0.3),
    customIndex k, blas.address); empty: Fail
instanceBuffer = buffer(records' bytes, input, records)
at = its address; at % 16 not 0:
    Fail("The instances' address is not 16-byte aligned")
tg: as Lesson 115's, from at
tlas = build(TOP_LEVEL, tg, the records' count, updatable)
scene = tlas.handle
the frame, the set, the pipeline and the trace as Lesson 115's

@mine

@seen The shader is not there yet: stage 3 says so.

## Step 8 · One step of animation, and the updates {think}

@job
`main.cpp` again, between the two levels and the trace: one step of animation, and both levels brought up to date with
it. A corner of the square is dragged out, which changes the bottom level's input; the second [[instance]] [[moves]]
right, which changes the top level's. Then `update` refits the bottom level and updates the top level, each in place.
The trace of Step 7 then sees the new scene. The shader is not written yet, so the app does not run: this step only has
to build.

@idea
A structure never reads its input buffers again by itself: writing them changes nothing until the structure is built or
updated (Step 1). Each change lives in one level: a vertex in the bottom level's input, a transform in the top level's.
And the levels depend on each other in one direction: the top level holds the bounds of each bottom level as it was
when the top level was last built or updated. So the order is the bottom level first, then the top level, even for an
[[instance]] that did not move (Step 2). The figure is that chain.

@figure chain

@rules
== The step
vertex 3, the array's floats 9 and 10, to 0.55 and 0.45; then the whole array copied into the vertex buffer's mapping | the refit reads the vertex buffer, not the app's array. Measured, the array changed but not copied: the stretched parts missed, 4 of 6, as with no refit (lines 143 to 171).
the second record made again by `MakeInstance`, custom index 1 at `Move(0.35, -0.3)`, the same bottom level, in the vector's place 1; then the vector copied into the [[instance]] buffer | `MakeInstance` converts the transform and checks the fields; editing one float of the old record would skip both, though here it would give the same bytes. Measured, the records not copied: the [[moved]] square stayed at its old place, 3 of 6 (lines 172 to 204).
the CPU writes both buffers now, with no flush and no wait | `ImmediateSubmit` waited for the builds (Lesson 15, Step 16), so the GPU reads neither buffer meanwhile; and `MemoryUsage::HostVisible` is host-coherent (Lesson 11, Step 5): the writes reach the next submission with no flush.
== The update
`update(built, type, geometry, count, flags)`: an info of that type, mode `..._MODE_UPDATE_KHR`, source and destination both the structure, the same one geometry, its scratch from `scratch(updateScratchSize)`, recorded by `run` with the same `count` | an update in place: "its srcAccelerationStructure and dstAccelerationStructure members must either be the same VkAccelerationStructureKHR, or not have any memory aliasing" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03668`). Measured without the source, the layer reported that it "must not be VK_NULL_HANDLE" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-04630`), and the app crashed, exit code 139 (lines 225 to 238).
the update's `flags` the same as the build's, `ALLOW_UPDATE` | "its flags member must have the same value which was specified when srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03759`): measured with flags 0, stage 4 stops on that VUID (lines 205 to 214).
the bottom level refitted, then the top level updated: the square's geometry, 2 triangles, then the [[instances]]' geometry, the records' count | each level holds what changed in its own input: without the refit, both squares kept their old shape, 4 of 6 (lines 11 to 39); without the update, the [[moved]] square stayed behind and neither was stretched, 2 of 6 (lines 40 to 85). In the other order, the top level took the old bottom level's bounds, and the stretched parts were missed, 4 of 6 (lines 96 to 124).
an update, not a build | the point of the lesson is the cheaper way, and an update needs the same triangles or [[instances]] in the same order, as here. Measured, both levels built anew in place, mode `BUILD`: all six checks pass (lines 239 to 248), since a rebuild of the new data draws the same picture. The difference is the work, which no check measures: checked only by reading it.

@checks `RunApps` still stops at stage 3: there is no shader yet. The app first runs at Step 10.

@hint
The vertex buffer's `MappedData` (Lesson 15, Step 15) is a `void*`: `std::memcpy` the 12 floats into it. `records[1]`
takes the new record from the `std::optional` that `MakeInstance` returns. `update` takes the `Built` by `const`
reference and reads its `handle` and `updateScratch`; its mode is `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`. The trap: the top level's update must come after the bottom
level's, even though no line of the top level's input says the bottom level changed.

@pseudo
update(s, type, geometry, count, flags):
    info: type, flags, mode UPDATE, src = dst = s.handle,
          1 geometry, &geometry
    info.scratch = scratch(s.updateScratch); run(info, count)

vertices[9] = 0.55; vertices[10] = 0.45
memcpy(vb's MappedData, vertices, its size)
moved = MakeInstance(Move(0.35, -0.3), customIndex 1, blas.address)
    empty: Fail("MakeInstance refused an instance")
records[1] = moved
memcpy(instanceBuffer's MappedData, records, their size)
update(blas, BOTTOM_LEVEL, square.geometry, its primitiveCount,
       updatable)
update(tlas, TOP_LEVEL, tg, the records' count, updatable)

@mine

@seen The same as after Step 7: stage 3 finds no shader yet.

## Step 9 · Compaction {think}

@job
`main.cpp` again, between the square's bottom level and the [[instances]]: a larger structure compacted, the two sizes
logged, and the compacted copy put in the scene. A grid of 40 by 40 [[quads]] is built to allow compaction; a query asks
the device how many bytes the built structure needs now; a structure of that many bytes is made, and the grid copied
into it in compact mode. The top level then holds the copy as a third [[instance]], small, in the frame's empty top
right, so the trace sees it: the check at (55, 8) reads it. Two more extension functions are loaded for this, beside the
five: `vkCmdWriteAccelerationStructuresPropertiesKHR` and `vkCmdCopyAccelerationStructureKHR`. What the check cannot
see: an app that skips the compaction and puts the original grid in the scene draws the same picture.

@idea
How much a built structure could shrink is known only to the device, and only after the build has run: so the app asks,
with a query that the device writes on the GPU timeline, and reads the answer once that command has finished. Then the
copy does the shrinking: a structure of the size the query gave, and a copy into it in compact mode. On this GPU the
answer is the size it was built at (Step 4): the query is how an app finds out on each GPU, and why it asks rather than
assumes. A compacted copy is a structure like any other, so an [[instance]] can name it: put in the scene, it shows
whether the copy was made, though not whether it was made in place of the original.

@figure compaction

@rules
== Two more functions
the two functions of the job, by `vkGetDeviceProcAddr` with the five; any of the seven null, `Fail` | the same extension as the five; the loader exports none of the seven by name (Lesson 115, Step 7, whose `loader.out` lists all seven).
== The grid
the grid, the README's: (40 + 1) by (40 + 1) vertices, x and y from -0.5 to 0.5 in steps of 1/40, z 0, row by row; for each [[quad]], its corner `a` = y × 41 + x and the six indices a, a + 1, a + 41 and a + 1, a + 42, a + 41; both in buffers with usage `BUILD_INPUT_READ_ONLY`; `triangles` | 3,200 triangles, the grid of Step 4.
its bottom level: `build` with the flag `..._ALLOW_COMPACTION_BIT_KHR` | the query's structures "must have been built with ... ALLOW_COMPACTION ..." (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-accelerationStructures-03431`), and so must a compacting copy's source (`VUID-VkCopyAccelerationStructureInfoKHR-src-03411`).
== The compacted size
a query pool of one query, of the compacted-size type, made with `vkCreateQueryPool` and destroyed once read | the size is a query result, written by a command (Step 4).
one `ImmediateSubmit`: the query reset with `vkCmdResetQueryPool`, then the grid's compacted size written into query 0 | "The queries identified by queryPool and firstQuery must be unavailable" (`VUID-vkCmdWriteAccelerationStructuresPropertiesKHR-queryPool-02494`), and a new query's state is not known until it is reset. Measured without the reset, the layer reported that VUID, `ImmediateSubmit` returned `ValidationFailed`, and the app stopped with exit code 1 (lines 249 to 262). The build's barrier reaches this command: its reads "must be synchronized with the ... ACCELERATION_STRUCTURE_COPY ... [[pipeline]] stage or the ... ACCELERATION_STRUCTURE_BUILD ... [[pipeline]] stage" (the specification, of that command), and `run`'s barrier is to the build stage.
`vkGetQueryPoolResults` of the one query into a `VkDeviceSize`, its stride 8, flags `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WAIT_BIT`; not `VK_SUCCESS`, or a size of 0, `Fail` | 64 bits: a size is a `VkDeviceSize`, and the 32-bit default cannot hold 4 GiB or more (Lesson 80, Step 3 measured both flags with timestamps); here the size fits in 32 bits, so 32 bits passed (lines 273 to 282). Wait: the result is there only once the command has run; here `ImmediateSubmit` has already waited, so without the flag it passed too (lines 263 to 272). Both are checked only by reading them.
== The copy and the log
a buffer of the compacted size, usage `ACCELERATION_STRUCTURE_STORAGE`; a bottom-level structure of that size on it, kept for the end; one `ImmediateSubmit` of `vkCmdCopyAccelerationStructureKHR` from the grid to it, mode `..._MODE_COMPACT_KHR`; failed, `Fail` | the copy is the compaction: the query only says how small it can be. Measured with the copy not recorded, the structure was never written, and (55, 8) came out black, 5 of 6 (lines 283 to 305). Tracing a structure never written is undefined: black here, and on another GPU who knows; a correct app passes everywhere.
in the same command buffer, after the copy, Lesson 115's barrier | the top level's build reads the copy as it builds, as it reads every bottom level: the copy's writes must be visible to it (Lesson 115, Step 7). Measured without it, all six checks pass and synchronization validation says nothing: undefined behaviour that works on this GPU, as Lesson 115's missing barrier does, and no check can see it (lines 370 to 379).
logged at Info: the grid's triangles, its built size and its compacted size | Step 4's comparison. On the course's GPU: "the grid, 3200 triangles: built 332792 bytes, compacted 332792". No check reads it.
== The compacted grid in the scene
all of this step before the [[instances]] are made; then a third record through `MakeInstance`: the compacted structure's address, asked as `build` asks it, custom index 0, the default mask, and a transform that scales by 0.3 in x and y, then [[moves]] to (0.75, 0.75), column by column as every transform here | the top level is built from the records, so the copy must exist before them. Scaled and [[moved]] so, the grid covers pixels 51 to 60 across and 3 to 12 down, the frame's empty top right, away from the other checks. The check at (55, 8) expects material 0, rgb(230, 77, 51) within 3, not darkened: that pixel's triangle of the grid is not its primitive 1. Measured with the original grid in place of the copy: all six pass (lines 360 to 369): the check sees that the copy is made and right, not that it replaces the original.
the top level's count, and the update's, the records' count: 3 now | the update of Step 8 updates all the [[instances]], the grid's too, which did not change.

@checks `RunApps` still stops at stage 3: there is no shader yet. Once Step 10's shader is there, the check at (55, 8) reads this step's copy.

@hint
`vkCreateQueryPool` and `vkGetQueryPoolResults` are core Vulkan, called directly; a `VkQueryPoolCreateInfo` needs its
`sType`, its type and its count. Lesson 80, Step 9 made and reset a query pool of timestamps the same way. The full names: `VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR`,
`VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR` and `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`. The
copy's description is a `VkCopyAccelerationStructureInfoKHR` of source, destination and mode. The trap: `writeProperties` takes an array of
structures, so it takes the address of the grid's handle and a count of 1. And the order: the whole step goes before the
[[instances]] are made, since the third record needs the copy's address.

@pseudo
writeProperties, copyAs by vkGetDeviceProcAddr; any of the seven null:
    Fail("The acceleration-structure functions could not be loaded")

for y in 0..40, x in 0..40: vertex (x / 40 - 0.5, y / 40 - 0.5, 0)
for y in 0..39, x in 0..39: a = y * 41 + x;
    indices a, a + 1, a + 41,  a + 1, a + 42, a + 41
gv, gi = buffer(their bytes, input, them)
gridGeometry = triangles(gv, vertices, gi, indices)
grid = build(BOTTOM_LEVEL, its geometry, its primitiveCount,
             ALLOW_COMPACTION)
queries = vkCreateQueryPool(type COMPACTED_SIZE, count 1)
    not VK_SUCCESS: Fail("Creating the query pool failed")
ImmediateSubmit: vkCmdResetQueryPool(queries, 0, 1);
    writeProperties(1, &grid.handle, COMPACTED_SIZE, queries, 0)
    on failure: Fail("Querying the compacted size failed")
compacted = vkGetQueryPoolResults(queries, 0, 1, 8 bytes, stride 8,
                                  64_BIT | WAIT_BIT)
vkDestroyQueryPool; not VK_SUCCESS or 0:
    Fail("Reading the compacted size failed")
small = a structure of compacted bytes, BOTTOM_LEVEL, on a buffer
    of ACCELERATION_STRUCTURE_STORAGE; into structures
ImmediateSubmit: copyAs({src grid.handle, dst small, mode COMPACT});
    Lesson 115's barrier; on failure: Fail("Compacting failed")
log Info: "the grid, " triangles " triangles: built " grid.size
    " bytes, compacted " compacted

then, after the two records, before the instance buffer:
    MakeInstance({0.3, 0, 0, 0,  0, 0.3, 0, 0,  0, 0, 1, 0,
                  0.75, 0.75, 0, 1}, customIndex 0,
                 blas = addressOf(small)); empty: Fail; add it

@mine

@seen The same as after Step 8: stage 3 finds no shader yet. Once Step 10's shader is there and the app runs, its log,
`apps/lesson116/build/run.log`, holds this step's line; on the course's GPU, "the grid, 3200 triangles: built 332792
bytes, compacted 332792".

## Step 10 · The trace {quick}

@job
`shader.comp`, new, beside `main.cpp`: Lesson 115's trace with two changes. The cull mask lets every [[instance]]
through, and the colour is by custom index from two materials, made darker where the ray struck the square's second
triangle. Its declarations are Lesson 115's contract (Step 6). The darker triangle is what makes a stale shape visible,
and stage 3 checks that the shader asks for it.

@idea
Dragging vertex 3 [[moves]] the square's diagonal, where its two triangles meet, and the refit follows it. One colour for the whole
square would show only its outline; a different shade for each triangle also shows where the diagonal is, so a shape
that was not refitted shows inside as well as at its edge. The committed intersection reports which triangle of its
geometry it struck, its primitive index, as it reports the custom index. The figure is what each way of keeping the
levels showed at the five checked pixels.

@figure cases

@rules
Lesson 115's shader: the contract, the 8 by 8 group, the pixel and the bounds check, the ray, the walk and the committed type | Lesson 115, Step 10.
the cull mask 0xFF | every [[instance]] here keeps `AsInstanceDesc`'s mask, 0xFF: nothing to skip. 0x01 passed as well, since it shares a bit with 0xFF (lines 306 to 315).
the two materials by custom index: 0 is (0.9, 0.3, 0.2), 1 is (0.2, 0.5, 0.9); no index above 1 | the README's. The check at (55, 8) expects material 0 itself, rgb(230, 77, 51) within 3, on the compacted grid (Step 9), and (25, 41), where nothing is, black within 2. Every custom index here is 0 or 1, so without the limit all six pass (lines 316 to 325): checked only by reading it, as in Lesson 115.
times 0.6 when `rayQueryGetIntersectionPrimitiveIndexEXT` of the committed intersection is 1 | the square's second triangle, indices 1, 3, 2, holds the dragged vertex 3. The checks expect rgb(138, 46, 31) at (25, 15) and (17, 21) and rgb(31, 76, 138) at (52, 35) and (44, 40), each within 3: 0.6 of each material. Stage 3's one check, "Each hit reports which triangle it struck", looks for `OpRayQueryGetIntersectionPrimitiveIndexKHR`: measured without it, stage 3 fails (lines 125 to 142).

@checks Stage 3 reads only the shader; with it, the app runs, and all six of the picture's checks pass.

@hint
`rayQueryGetIntersectionPrimitiveIndexEXT` takes the query and `true`, for the committed intersection, and returns an
`int`. A `vec3` multiplies by a `float`.

@pseudo
Lesson 115's shader, with:
    kMaterial = (0.9, 0.3, 0.2), (0.2, 0.5, 0.9), a vec3 array of 2
    rayQueryInitializeEXT with the cull mask 0xFF
    on a committed triangle:
        colour = kMaterial[min(the committed custom index, 1)]
        if the committed primitive index is 1: colour *= 0.6

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 116           # Linux: ./RunApps.sh 116
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all
five stages, 6 of 6 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and
passed; that run predates the change of 11 November to the include lines, so it has not been repeated on Windows. The
stages check the picture and the shader, not the log: the check at (55, 8) sees the compacted copy traced, and only the
log shows its size, so read your app's logged sizes against Step 4's yourself. `RunApps` keeps the log in `apps/lesson116/build/run.log`; the reference app's line there, on
the course's GPU: "the grid, 3200 triangles: built 332792 bytes, compacted 332792".

@box At work
A renderer refits the bottom levels of meshes that deform, skinned characters and cloth, each frame, and updates the
top level for everything that [[moves]]. An update keeps the tree that was built for the old positions, which may suit
the new ones less well, so deforming meshes are also rebuilt now and then, a few each frame. Structures that never
change are built once, compacted where the GPU reclaims anything, and the uncompacted copies freed. This is common
practice, not measured here: the lesson measured pictures and sizes on the course's GPU, not tracing times.
@end

# Where this shows up next

- [Lesson 117](lesson:117) is why build cost dominates.
