lesson: 110
title: Measuring what the CPU stopped doing
emoji: 📉
kind: Engine
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 109, about ten minutes. A colleague's reader of debug printf messages gives back only part of
what a shader printed. Before you open a hint, say where in a printf message the shader's own words begin.

@fixit 109a

# Before you start

@outcome
A count of what the CPU records for one frame, driven by the CPU and driven by the GPU. Measured first, on the course's
GPU: Lesson 93's scene, each mesh given its own material, recorded both ways. Every command is counted as it is
recorded, and the two pictures compared; then the CPU-driven way unsorted, and the scene a hundred times over. Then
`CommandTally.cpp`: the tally, the CPU-driven recording and its sort, and the GPU-driven recording. 13 tests, none of
which needs a GPU.

**Time:** about ninety minutes. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the CPU records {background}

**What it is for.** Lessons 85 and 93 moved the culling and the writing of the draws to the GPU. What justifies that
is the work the CPU no longer does in every frame. This lesson counts it: the commands the CPU records into one frame's
command buffer, each way, for the same picture.

**Where it sits.** Six kinds of command can grow with what a frame draws, each taught before:

| Command | What it does | Taught in |
|---|---|---|
| `vkCmdBindPipeline` | binds the shaders and fixed choices for the draws after it | [Lesson 21](lesson:21#step-23), Step 23 |
| `vkCmdBindDescriptorSets` | binds the buffers and images those shaders read | [Lesson 30](lesson:30#step-2), Step 2 |
| `vkCmdPushConstants` | hands the next draws a few bytes, without a buffer | the idea: [Lesson 04](lesson:4#step-1), Step 1; the call: [Lesson 57](lesson:57#step-13), Step 13 |
| `vkCmdDraw` | draws a mesh, `instanceCount` copies of it | [Lesson 08](lesson:8#step-2), Step 2 |
| `vkCmdDispatch` | runs a compute shader | [Lesson 55](lesson:55#step-1), Step 1 |
| `vkCmdDrawIndirect` | draws with numbers it reads from a buffer when the GPU runs it | [Lesson 82](lesson:82#step-1), Step 1 |

Here a {{material|material|material,materials|A pipeline and a descriptor set that go together.}}
is a pipeline and a descriptor set (a set, for short) that go together: what an object is drawn with. A frame can be
recorded two ways:

- **CPU-driven**: the CPU culls, then for each visible object binds its material unless it is bound already,
  pushes the object's number, and draws one instance.
- **GPU-driven**: a compute pass culls and writes the draws ([Lesson 93](lesson:93#step-1), Step 1); then, for each
  material, the CPU binds it and records one indirect draw.

**One small frame, by numbers.** Three visible objects: objects 0 and 1 of material 0, object 2 of material 1.

| | CPU-driven | GPU-driven |
|---|---|---|
| the recording | pipeline 0, set 0, push, draw; push, draw; pipeline 1, set 1, push, draw | the culling pass's pipeline, set, dispatch; pipeline 0, set 0, indirect draw; pipeline 1, set 1, indirect draw |
| commands | 10 | 9 |
| commands for 300 objects of the same two materials, sorted by material | 604: 4 binds, then a push and a draw for each object | 9 |

The GPU-driven recording names no object: the culling pass decides on the GPU which are drawn.

@details Deeper: the commands not counted
Both ways also record the rendering's begin and end and the barriers around the picture, and the GPU-driven way a fill
that sets the culling pass's count to zero and two barriers around the pass. None of these grows with the scene.
@end

## Step 2 · Measured: one frame, both ways {background}

Lesson 93's scene: 64 objects on an 8 by 8 grid, object i of mesh i % 3 (a triangle, a [[quad]], a diamond), 32
visible. Each mesh is also its own material here: the same shaders, and a set holding the material's colour. The
program records the frame both ways, counting each command, runs both and compares the pictures
(`renders/measure110.cpp`, run by `renders/make.py`; the installed Vulkan SDK's validation layer, 1.4.357; lavapipe,
a software GPU):

@terminal renders/make.out 1-8

GPU-driven, 12 commands: 3 for the culling pass, 3 for each of three materials. CPU-driven, sorted, 70: 6 binds, and
a push and a draw for each of the 32 objects. Not one pixel differs.

@figure streams

@details Deeper: how the pictures show a missing object
Each object is drawn in a colour of its own: its red is the object's number plus one, its green the material's number
plus one. So a missing object, or one that culling should have removed, would change pixels. 708 of the 4096 pixels
are covered.
@end

## Step 3 · Measured: unsorted {background}

The CPU-driven frame again, its objects in the order culling found them:

@terminal renders/make.out 9-12

29 binds of each kind, where sorted there were 3. Neighbouring objects are nearly always of different materials (28
of the 31 pairs), so a bind is skipped only 3 times in 32; sorted, 29 times. The draws and the picture are the same.

## Step 4 · Measured: a hundred times the scene {background}

Both ways again, every object copied a hundred times at its place (6400 objects, 3200 visible):

@terminal renders/make.out 13-20

@figure growth

CPU-driven, 6406 commands: 6 binds, and 2 for each of 3200 objects. GPU-driven, the same 12: its draws held 3200
[[instances]]. Times are not measured: on the course's GPU the driver itself runs on the CPU, so they would stand for
no other machine.

The layer (the SDK's 1.4.357) reported no error in the five runs; synchronization validation was off. The
program's messenger hears errors only and returns `VK_FALSE`, so a reported call would have gone on:

@terminal renders/make.out 21-22

## Step 5 · What the framework decides {background}

Three things, each the contract of a build step: how the tally counts (Step 7), when the CPU-driven recording binds
and how it sorts (Step 8), and what the GPU-driven recording holds (Step 9).

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Profiling/CommandTally.cpp` (new) | the tally; the CPU-driven recording and its sort; the GPU-driven recording | 7 to 9 |

`frg/include/Profiling/CommandTally.hpp` is given. `CmdOp` is the six kinds of command. `RecordedCmd` is one command,
its kind `op` and a number `arg`: the material bound, the bytes pushed, the instances drawn, the workgroups
dispatched, or the draws in an indirect draw. `ObjectDraw` is one visible object, its `object`, `material` and `mesh`
numbers; `CommandTally` seven counters that start at 0.

All of it is in `namespace FRG::Profiling`, where the new file's functions go too. The file starts as every `.cpp` of
FRG does: the module's `Pch.hpp`, then its own header. Run `TestEngine.bat 110` from the `frg` folder before writing
anything. All 13 tests wait:

@terminal sim/step-0.txt 4-44

# Part 3 · Build it

## Step 7 · The tally {quick sim=7} `CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept;`

`Tally` counts a recording: every command once in `commands`, the total this lesson compares, and each in its own
kind's field, which says what the total is made of.

```
std::vector<RecordedCmd> cmds = {{CmdOp::BindPipeline, 1u}, {CmdOp::PushConstants, 16u},
                                 {CmdOp::PushConstants, 48u}, {CmdOp::Draw, 1u}, {CmdOp::Dispatch, 1u}};
CommandTally t = Tally(cmds);   // t.commands 5: one for each command
                                // t.pipelineBinds 1, t.pushConstantBytes 64 (16 + 48), t.draws 1, t.dispatches 1
                                // t.descriptorBinds 0, t.indirectDraws 0
```

**The contract.** Every command adds 1 to `commands` and 1 to its own kind's field, an indirect draw whatever its
`arg`; a `PushConstants` adds its `arg`, the bytes, to `pushConstantBytes` instead. Nothing can fail.

A push costs the data it carries, so it counts bytes. An indirect draw is one command on the CPU, however many draws
the GPU makes from it:

| The commands | `Tally` gives |
|---|---|
| three `{CmdOp::DrawIndirect, 2u}` | `indirectDraws` 3 and `commands` 3 |
| none | every field 0 |

@byhand
Q: Step 2's CPU-driven recording: for each of three materials a pipeline and a set, then a push of 4 bytes and a draw for each of its 10, 11 and 11 visible objects. What does `Tally` give?
A: `commands` 70, `pipelineBinds` 3, `descriptorBinds` 3, `pushConstantBytes` 128 (32 x 4), `draws` 32, the other two 0: the second case of `renders/make.out`.
Q: A version that counts the pushes as calls. What does the trace's `t.pushConstantBytes` become?
A: 2, where 64 is right. "The tally counts every command" fails (`renders/mutations.out`, "tally: push calls not bytes").
Q: A version that adds an indirect draw's `arg` to `indirectDraws`. The first of the two cases?
A: 6, where 3 is right: the GPU's draws counted as the CPU's commands. "The GPU-driven path records the same few commands for any number of objects" fails ("tally: indirect by draws").
Q: A version whose `switch` has no `case` for `DrawIndirect`. What does cl say, and what does the first case give?
A: cl (MSVC 19.51) says nothing at TestEngine.bat's warning level, /W3: a `switch` may leave a value out. `indirectDraws` stays 0, and the same test fails ("tally: no case for DrawIndirect").

**Also required.** `noexcept` on the definition, as the header declares it. cl refuses a definition without it (MSVC
19.51): `error C2382: 'FRG::Profiling::Tally': redefinition; different exception specifications`.

@details Need a reminder? A switch over an enum class
`switch (k)` jumps to the `case` whose value equals `k`, and runs on until a `break`. The values of an `enum class` are
written with its name in front, as in `case Size::Small:`.
@end

**Write** `Tally`, the first function of `CommandTally.cpp`.

@mine

@seen One passes: "The tally counts every command". The other twelve wait for Steps 8 and 9.

## Step 8 · CPU-driven {think sim=8} `std::vector<RecordedCmd> RecordCpuDriven(const std::vector<ObjectDraw>& visible, uint32_t pushBytes);   std::vector<ObjectDraw> SortForState(std::vector<ObjectDraw> objects);`

`RecordCpuDriven` gives the commands a CPU-driven frame records for the visible objects, in the order given, each push
carrying `pushBytes`, the bytes a push holds. `SortForState` puts the objects in the order that makes that recording
bind least.

```
std::vector<ObjectDraw> v = {{10u, 4u, 2u}, {11u, 4u, 3u}, {12u, 7u, 2u}};   // object, material, mesh
std::vector<RecordedCmd> c = RecordCpuDriven(v, 16u);
    // c: BindPipeline 4, BindDescriptors 4, PushConstants 16, Draw 1,   object 10: material 4 bound
    //    PushConstants 16, Draw 1,                                       object 11: material 4 is bound already
    //    BindPipeline 7, BindDescriptors 7, PushConstants 16, Draw 1    object 12: material 7 bound
```

@figure bind

A sort is **stable** when items it counts as equal keep the order they came in. `SortForState` sorts by material
first, because a change of material costs two binds and a change of mesh none; then by mesh, as the test "Material
comes before mesh in the sort" requires. It is stable, so objects
of one material and mesh keep the order culling found them in.

```
std::vector<ObjectDraw> four = {{7u, 1u, 0u}, {3u, 0u, 0u}, {9u, 1u, 0u}, {2u, 1u, 0u}};
std::vector<ObjectDraw> s = SortForState(four);   // s: objects 3, 7, 9, 2: material 0's, then material 1's in the
                                                  //    order given; four is unchanged
```

**The contract.** `RecordCpuDriven` takes each object in order. When nothing is bound yet or its material is not the
one bound, it records a `BindPipeline` then a `BindDescriptors`, both with the material as `arg`. Then a
`PushConstants` of `pushBytes` and a `Draw` of 1. `SortForState` returns the objects stably sorted by material, then
mesh.

Further cases, each a test's:

| The objects (object, material, mesh) | What comes out |
|---|---|
| `{0, 5, 0}, {1, 5, 1}`, recorded | one bind of each kind |
| the tests' 12, object i of material i % 3, recorded | 12 pipeline binds; sorted first, 3 of each kind and 12 draws |
| `{0, 1, 0}, {1, 0, 1}, {2, 1, 1}, {3, 0, 0}`, sorted | objects 3, 1, 0, 2; recorded, 2 pipeline binds |
| 200 objects, object i of material (i x 7) % 2, all of mesh 0, sorted | each material's objects in increasing number |

@byhand
Q: A version that remembers only the bound material, starting at 0. The tests' 12, sorted, start with four objects of material 0. How many pipeline binds?
A: 2, where 3 is right. The four of material 0 are taken for bound, so their draws come before any pipeline is bound. "Sorted by material, each material binds once" fails (`renders/mutations.out`, "cpu: bound starts at 0, no flag").
Q: `std::sort` in place of `std::stable_sort`. Can the trace's `four` tell them apart?
A: No: `std::sort` promises nothing about the order of equal objects, so it may keep them or not. Here (MSVC 19.51's library) it gives 3, 7, 9, 2 too; on the 200 it does not keep the order, and "Sorting keeps equal objects in their original order" fails ("sort: unstable"). One small case does not prove a sort stable.
Q: A comparison of the mesh first, then the material. The third row?
A: Objects 3, 0, 1, 2, of materials 0, 1, 0, 1: 4 pipeline binds, where 2 is right. "Material comes before mesh in the sort" fails ("sort: mesh first").

**Also required.** `SortForState` takes its list by value: it sorts its own copy and returns it, and the caller's list
is unchanged.

@details Need a reminder? std::stable_sort and a lambda
`std::stable_sort(v.begin(), v.end(), before)` (`<algorithm>`) sorts `v` in place; `before(a, b)` returns true when
`a` must go before `b`. A lambda writes such a function where it is used:
`[](const int& a, const int& b) { return a > b; }` sorts the largest first.
@end

@details Deeper: why the order of objects alike matters
When the visible set changes from one frame to the next, a sort that is not stable may put objects of one material and
mesh in another order. Wherever draw order shows, in blending or at equal depths, the picture then flickers.
@end

**Write** `RecordCpuDriven` and `SortForState`.

@nudge
What must the recording remember from one object to the next, and what does it hold before the first object?

@nudge
Two objects of the same material: what decides their order? And of the same material and mesh?

@mine

@seen Eight pass now. The five that need `RecordGpuDriven` wait for Step 9.

## Step 9 · GPU-driven {quick sim=9} `std::vector<RecordedCmd> RecordGpuDriven(uint32_t materialCount, uint32_t meshCount);`

`RecordGpuDriven` gives the commands a GPU-driven frame records. It is given no objects: only how many materials
there are, and how many meshes each draws (the same for each, in this model). The culling pass's binds belong to no
material, and 0 would name material 0, so both carry `UINT32_MAX`, the largest `uint32_t`. Each material's indirect
draw holds one draw for each of its meshes. In Step 2's scene each mesh is its own material:

```
std::vector<RecordedCmd> c = RecordGpuDriven(3u, 1u);
    // c: BindPipeline UINT32_MAX, BindDescriptors UINT32_MAX, Dispatch 1,   the culling pass
    //    BindPipeline 0, BindDescriptors 0, DrawIndirect 1,                 material 0
    //    BindPipeline 1, BindDescriptors 1, DrawIndirect 1,                 material 1
    //    BindPipeline 2, BindDescriptors 2, DrawIndirect 1                  material 2
CommandTally t = Tally(c);   // t.commands 12: Step 2's GPU-driven count
```

**The contract.** First a `BindPipeline` and a `BindDescriptors` with `arg` `UINT32_MAX`, then a `Dispatch` of 1; then,
for each material m from 0, a `BindPipeline` m, a `BindDescriptors` m and a `DrawIndirect` with `arg` `meshCount`.

| The call | What comes out |
|---|---|
| `RecordGpuDriven(3u, 2u)` | 12 commands, each `DrawIndirect` with `arg` 2; tallied: 4 pipeline binds, 4 set binds, 1 dispatch, 3 indirect draws, 0 draws |
| `RecordGpuDriven(0u, 1u)` | the culling pass's 3 commands alone |

@byhand
Q: Five materials, and any number of objects. How many commands?
A: 18: 3 + 3 x 5.
Q: A version that records, for each material, one indirect draw of one draw for each mesh. What does `RecordGpuDriven(3u, 2u)` give?
A: 15 commands with 6 indirect draws, where 12 and 3 are right. "The GPU-driven path records the same few commands for any number of objects" fails ("gpu: draws per mesh").
Q: A version with 0 in place of `UINT32_MAX`. What do the trace's first two commands say?
A: `BindPipeline 0` and `BindDescriptors 0`: material 0's, as if the culling pass were material 0. "The culling pass binds its own pipeline and set before it dispatches" fails ("gpu: culling arg 0").

@details Deeper: why the culling pass binds before it dispatches
The dispatch writes the draws through its set, so its pipeline and its set are bound first. Two rules of the
specification (Vulkan-Docs 1.4.357) say so: VUID-vkCmdDispatch-None-08606, a valid pipeline must be bound to the bind
point the dispatch uses, and VUID-vkCmdDispatch-None-08600, a set the bound shader uses must have been bound. A real
culling pass also reads the objects' bounds through its set; Step 2's works each object's place out from its number.
@end

**Write** `RecordGpuDriven`.

@mine

@seen All 13. Two of them compare both ways, Steps 8 and 9 together: the lesson's scene, 70 commands against 12, and
scenes of 12 and 1200 objects, 30 and 2406 commands against 12.

# Run the tests

## Step 10 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 110
TestEngine.bat 110 upto
```

@tests
Every object is a draw on the CPU-driven path | each object gets a push and a draw
A bind is skipped when the same material is already bound | a second object of the bound material binds nothing
Each object records its material's binds, then its push, then a draw of one instance | every command's kind, argument and place
Unsorted, materials alternate and every object rebinds | without sorting, a change of material binds every time
Sorted by material, each material binds once | sorted, three materials bind three times
Sorting keeps equal objects in their original order | the sort is stable, on 4 objects and on 200
Material comes before mesh in the sort | the material is compared first, the mesh only on a tie
The GPU-driven path records the same few commands for any number of objects | the culling pass and three commands a material
The culling pass binds its own pipeline and set before it dispatches | the first three commands, and `UINT32_MAX` for the culling pass
The lesson's scene: 70 commands CPU-driven, 12 GPU-driven | the counts of Step 2's real recordings
Each indirect draw says how many draws it makes | an indirect draw's `arg` is the mesh count
The tally counts every command | every command counted, the pushes as bytes
The CPU-driven path grows with the scene; the GPU-driven path does not | 30 and 2406 commands CPU-driven, 12 GPU-driven

**Done when** all 13 pass, and `TestEngine.bat 110 upto` passes too.

@details Deeper: how the tests themselves were tested
26 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to 9,
were run through `TestEngine.bat 110` (`renders/mutations.py`, `renders/mutations.out`). Every one of the 26 fails at
least one test.
@end

@box At work
A renderer that [[moves]] to GPU-driven drawing measures the recording before and after: the commands, as here. On the
machines it ships for, it measures the time the recording takes too, which is what the count stands for.
@end

# Where this shows up next

- [Lesson 111](lesson:111) is GPU sorting and batching after culling.
