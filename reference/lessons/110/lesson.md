lesson: 110
title: Measuring what the CPU stopped doing
emoji: 📉
kind: Engine
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 109, about ten minutes. A colleague's reader of debug printf messages gives back only part of
what a shader printed. Before you open a hint, say where in a printf message the shader's own words begin.

@fixit 109a

# Before you start

@outcome
A count of what the CPU records for one frame, driven by the CPU and driven by the GPU: the binds, pushes, draws and
dispatches each way records for the same visible objects. Measured first, on the course's GPU: Lesson 93's scene, each
mesh given a material of its own, recorded both ways, every command counted as it was recorded, the two pictures
compared; the CPU-driven way unsorted; and the scene a hundred times over, both ways. Then `CommandTally.cpp`: the
tally, the CPU-driven recording and its sort, and the GPU-driven recording.

**Time:** about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the CPU records {background}

A frame driven by the CPU is culled on the CPU, and the CPU records each visible object: its material's pipeline and
set when they change, a push of the object's index, a draw. A frame driven by the GPU records a compute pass that culls
and writes the draws, as Lesson 93's did, then one indirect draw for each material. (Lesson 93's scene had no
materials, so it drew everything with one `vkCmdDrawIndirectCount`; here each mesh is given a material, and each
material needs its own pipeline and set, so each gets its own indirect draw.) Both draw the same picture; what differs
is the recording, the work on the CPU every frame. The framework counts it: each recording as a list of commands, and a
tally by kind.

@figure streams

The rendering's begin and end and the barriers around the picture are the same either way. The GPU-driven frame also
records a fill that sets the culling pass's count of draws to zero, and two barriers around the culling pass. Like the
others, these do not grow with the scene. None of them is counted: the count is the commands that grow, or do not grow,
with the scene.

## Step 2 · Measured: one frame, both ways {background}

Lesson 93's 64 objects and three meshes, and for the GPU-driven frame Lesson 93's culling compute pass, the same but
for a count of copies (Step 4 uses it). The drawing changed: each mesh has its own material here, a pipeline (the same
shaders for all three) and a set holding the material's colour, and each material has its own indirect draw. Recorded
GPU-driven and CPU-driven, sorted by material, each command counted by kind as it was recorded, both run, and the
pictures compared
(the maintainer's measurement, `renders/measure110.cpp` run by `renders/make.sh`; everything it printed is below):

@terminal renders/make.out 1-8

GPU-driven, 12 commands: the culling pass's pipeline, its set and its dispatch, and for each of three materials a
pipeline, a set and an indirect draw. CPU-driven, 70: a pipeline and a set for each material, 6, and a push and a draw
for each of the 32 visible objects, 64. Not one pixel differs: each object is drawn in a colour of its own, its red
the object's number plus one and its green the material's number plus one, so a missing object, or one that culling
should have removed, would show; 708 of the 4096 pixels are covered.

## Step 3 · Measured: unsorted {background}

The CPU-driven frame in the order culling found the objects, object by object:

@terminal renders/make.out 9-12

29 pipeline binds and 29 set binds where sorted there were 3 each: objects i and i + 1 are of different meshes, and a
bind is skipped only where two visible objects in a row share a material. The draws, the pushes and the picture are the
same. Unsorted, skipping saved 3 binds of 32; sorted, 29. Sorting is what makes skipping a bind worth much.

## Step 4 · Measured: a hundred times the scene {background}

Both ways again, over the 64 objects copied a hundred times, every copy at its object's place. For the GPU-driven
frame, the culling pass's one workgroup takes, for each of its 64 places, the hundred copies there:

@terminal renders/make.out 13-20

@figure growth

3200 visible objects: 6406 commands CPU-driven, 6 + 2 for each object. GPU-driven, the same 12 commands as for 32: the
culling pass's draws held 3200 [[instances]], so the work grew on the GPU. Not one pixel differs from the CPU-driven
picture. That shows every place is drawn, and not every copy: the hundred copies of a place cover the same pixels in
the same colour. The count of 3200 [[instances]] is what shows the copies. How long each recording takes depends on the
CPU and the driver, and is not measured here: on this course's
GPU the driver itself runs on the CPU, so its times would not stand for any other.

Over all five runs, the validation layer reported no error: "nothing" below is the program's word for that. The
measurement was made with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The
program's own messenger hears the layer's errors only, not its warnings, and returns `VK_FALSE`, so a reported call
would have gone on. These are the layer's core checks; synchronization validation was not on:

@terminal renders/make.out 21-22

## Step 5 · What the framework decides {background}

- **The tally**: each command counted, by kind; the pushes as bytes; an indirect draw as one call, its `arg` the draws in
  it.
- **The CPU-driven recording**: a pipeline and a set bound when the material changes, nothing bound at first; a push of
  the given bytes and a draw for each object. The sort: by material, then mesh, objects alike keeping their order.
- **The GPU-driven recording**: the culling pass's pipeline and set, `arg` `UINT32_MAX`, and one dispatch; then for each
  material its pipeline, its set and one indirect draw whose `arg` is `meshCount`, the meshes each material draws.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Profiling/CommandTally.cpp` (new) | the tally; the CPU-driven recording and its sort; the GPU-driven recording | 7 to 9 |

`frg/include/Profiling/CommandTally.hpp` is given, with `CmdOp`, `RecordedCmd`, `ObjectDraw` and `CommandTally`, in
`namespace FRG::Profiling`: the Profiling module's namespace, which the new file's functions go inside too. The file
starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Profiling/CommandTally.hpp`. Run
`TestEngine.bat 110` (Linux: `./TestEngine.sh 110`) before writing anything. All 13 tests wait:

@terminal sim/step-0.txt 3-43

# Part 3 · Build it

## Step 7 · The tally {quick} `CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept;`

@job
`Tally` counts a recording: given the list of commands one frame recorded, in order, it returns a `CommandTally` with
every command counted once in `commands`, and each kind in its own field. A push counts its bytes, not its calls. It
cannot fail, and the header declares it `noexcept`. It is the first function of the new file
`frg/src/Profiling/CommandTally.cpp`.

@idea
1. **A new file, in the Profiling module.** `CommandTally.hpp` is in `frg/include/Profiling/`, so its functions are
   defined inside `namespace FRG::Profiling`, the module's namespace. They use nothing from another module, so the file
   needs no `using namespace` line. The types it works with are all given in that header: `CmdOp`, the six kinds of
   command; `RecordedCmd`, one command, a kind and a number called `arg`; and `CommandTally`, seven counters that
   start at 0.
2. **One pass, two counts for each command.** Every command adds one to `commands`, the total the lesson compares
   (70 against 12, Step 2). Then it adds to the field of its own kind, so the tally also says what the total is made
   of: binds, pushes, draws or dispatches.
3. **A push counts its bytes.** What a push costs is the data it carries: four bytes for an object's index here, 64 for
   a matrix. So a `PushConstants` adds its `arg`, the bytes, to `pushConstantBytes`, and two pushes of 16 and 48 bytes
   count 64.
4. **An indirect draw counts as one.** The CPU records one command for it, however many draws its `arg` says the GPU
   will make from it. Counting the `arg` instead would count the GPU's work as the CPU's, and hide the very
   difference this lesson measures.
5. **Nothing can fail.** A count over a list has no error to give, so `Tally` returns the tally itself, not a
   `Result`.

@plan
1. In the new file `CommandTally.cpp`, inside the Profiling module's namespace, define `Tally`, marked `noexcept` as the
   header declares it. Start with a `CommandTally` as it comes: every counter at `0u`.
2. Go through the commands in order. For each one, first add one to the tally's command count.
3. Then look at the command's kind. A `BindPipeline` adds one to the pipeline binds; a `BindDescriptors`, one to the
   set binds; a `Draw`, one to the draws; a `Dispatch`, one to the dispatches; a `DrawIndirect`, one to the indirect
   draws. A `PushConstants` adds the command's argument to the bytes pushed.
4. After the last command, return the tally.

@rules
`commands` goes up by one for every command, whatever its kind | the header: "commands counts every recorded command". It is the total the lesson compares, 70 against 12 (Step 2). The tally test counts five commands and expects 5; not counting them is caught (`renders/mutations.out`, "tally: commands not counted").
`BindPipeline`, `BindDescriptors`, `Draw` and `Dispatch` each add one to their own field: `pipelineBinds`, `descriptorBinds`, `draws`, `dispatches` | the header: "a bind of each kind counted, ... the draws and dispatches counted". The tests read each field apart: the pipeline binds here, the set binds and the draws in Step 8's tests, the dispatches in Step 9's. A set bind counted as a pipeline bind is caught ("tally: sets as pipelines"), and so is each of a pipeline bind, a draw and a dispatch not counted ("tally: pipeline binds lost", "tally: draws lost", "tally: dispatch lost").
`PushConstants` adds its `arg` to `pushConstantBytes` | the header: "the pushes' bytes added up". The tally test pushes 16 bytes and 48 bytes and expects 64. Counting the calls instead is caught ("tally: push calls not bytes").
`DrawIndirect` adds one to `indirectDraws`, not its `arg` | the header: "the indirect draws counted as calls". Step 9's GPU-driven test expects three indirect draws of two draws each to count 3. Adding the `arg` is caught ("tally: indirect by draws").

@checks

@hint
A `switch` on `c.op` with one `case` for each of the six `CmdOp`s, and the `++t.commands` before it, outside the
`switch`. Leave out `default`: then the compiler can warn when a `case` for one of the six is missing. Clang 18.1.3
warns without being asked; GCC 13.3.0 warns only with `-Wall`, which `TestEngine.sh` does not pass, so its build shows
no warning (both checked with the `DrawIndirect` case left out, `renders/checks.out`; the warning is `-Wswitch`). MSVC
was not checked.

@pseudo
t = CommandTally{}                        (every field 0)
for each command c:
    t.commands += 1
    BindPipeline:    t.pipelineBinds += 1
    BindDescriptors: t.descriptorBinds += 1
    PushConstants:   t.pushConstantBytes += c.arg      (bytes)
    Draw:            t.draws += 1
    Dispatch:        t.dispatches += 1
    DrawIndirect:    t.indirectDraws += 1              (calls)
return t

@mine

@seen

## Step 8 · CPU-driven {think} `std::vector<RecordedCmd> RecordCpuDriven(const std::vector<ObjectDraw>& visible, uint32_t pushBytes);   std::vector<ObjectDraw> SortForState(std::vector<ObjectDraw> objects);`

@job
`RecordCpuDriven` gives the commands a CPU-driven frame records for the visible objects, in the order given: for each
object, its material's pipeline and set bound when they are not bound already, a push of `pushBytes` bytes, and a draw
of one instance. `SortForState` gives the same objects grouped by material, then by mesh, so that the recording binds
as little as possible. Neither can fail. An `ObjectDraw`, from the header, is one visible object: its number
(`object`), its `material` and its `mesh`.

@idea
1. **One thing remembered: the material bound now.** The recording walks the objects in the order given, and binds
   only when an object needs a material other than the one bound. Bound for every object, Step 2's 32 objects would
   record 32 binds of each kind, for the same picture.
2. **At the start nothing is bound, and the recording must be able to say so.** A material number alone cannot: a
   `bound` that simply starts at 0 would take material 0 for bound already, and skip its binds. So beside the material
   bound, a flag says whether anything is bound yet. This is the trap of the step.
3. **A change of material: two binds.** A material is a pipeline and a set (Step 1), so a change records a pipeline
   bind, then a set bind, each with the material's number as its `arg`. Then the material is the one bound.
4. **Every object: a push, then a draw.** Bound or not, each object pushes the caller's bytes (its index, in the real
   recording) and draws one instance. The push comes first because a draw uses what was bound and pushed before it.
   The first figure is the result for the lesson's scene, a square for each command; the second is this loop.
5. **Sort, so that skipping is worth something.** A bind is skipped only when two objects in a row share a material:
   unsorted, Step 3 skipped 3 binds of 32; sorted, 29. So `SortForState` groups the objects by material first, because
   a change of material costs two binds and a change of mesh none, and by mesh only between objects of one material.
6. **Stable, so that objects alike keep their order.** Objects of the same material and mesh stay in the order culling
   found them. When the visible set changes from one frame to the next, a sort that is not stable may put such objects
   in another order, and wherever draw order shows, blending or equal depths, the picture flickers. `std::stable_sort`
   keeps their order. `SortForState` takes its list by value, so the caller's list is left as it was, and the sorted
   copy is what it returns.

@figure streams

@figure bind

@plan
1. `RecordCpuDriven`: start an empty list of commands, a flag saying nothing is bound yet, and a material bound,
   `0u` for now.
2. Go through the visible objects in the order given. When nothing is bound yet, or the object's material is not the
   one bound, add a `BindPipeline` with the object's material as its argument, then a `BindDescriptors` with the same;
   then remember that material as the one bound, and that something is bound.
3. Then, for every object, whether it bound or not: add a `PushConstants` whose argument is the push bytes the
   function was given, then a `Draw` whose argument is `1u`.
4. After the last object, return the list.
5. `SortForState`: sort the objects it was given with `std::stable_sort`, an object going before another when its
   material is smaller, or, when the two materials are equal, when its mesh is smaller. Return the objects.

@rules
nothing is bound at first: the first object binds its material, whatever it is, 0 included | the header's "What must hold": "Nothing is bound before the first object, so the first object binds whatever its material". Sorted, the tests' twelve objects start with material 0 and must bind three times, not two. A `bound` starting at 0 with no flag is caught (`renders/mutations.out`, "cpu: bound starts at 0, no flag"), and so is a first object that never binds ("cpu: first never bound").
an object whose material is the one bound binds nothing | the header: a bind "only when they differ from what is bound". The test records two objects of material 5 and expects one bind of each kind. Binding for every object is caught ("cpu: binds every object").
a change of material records a `BindPipeline`, then a `BindDescriptors`, both with the material as `arg` | the header: "a BindPipeline and a BindDescriptors of that material". The exact-sequence test checks every command's kind and argument. Binding the mesh's or the object's number is caught ("cpu: pipeline of the mesh", "cpu: set of the object"), and so is a set never bound ("cpu: no set bind").
then every object records a `PushConstants` with `arg` `pushBytes`, then a `Draw` with `arg` 1 | the header's "What must hold": after the binds, a push of the push bytes, "then a Draw of 1 instance". The test records materials 4, 4 and 7 with 16 bytes and expects exactly: bind pipeline 4, bind set 4, push 16, draw 1, push 16, draw 1, bind pipeline 7, bind set 7, push 16, draw 1. A fixed 64 bytes, a draw before its push, a draw of 0 [[instances]] and no draw are each caught ("cpu: push not given bytes", "cpu: draw before push", "cpu: draw of 0 [[instances]]", "cpu: no draw").
`SortForState` is a stable sort | the header: "objects with the same material and mesh keep their order (a stable sort)". The test sorts four objects and expects 3, 7, 9, 2, and 200 objects of two materials, each material's objects in increasing number. `std::sort` in its place is caught ("sort: unstable"). The 200 are what catch it: on the four objects, `std::sort` here (GCC 13.3.0's library) happens to keep the order too, and on the 200 it leaves 102 neighbours out of order (`renders/checks.out`). One small case does not prove a sort stable.
the sort compares the material first, and the mesh only when the materials are equal | the header: "grouped by material, then mesh". Sorted by mesh first, the materials interleave again and the binds come back. (That a pipeline change also costs the GPU more than a change of mesh is the usual rule; it is not measured here.) The test sorts four objects of two materials and two meshes, and expects two pipeline binds and the first object of material 0 and mesh 0. Mesh first is caught ("sort: mesh first"), and so is the material alone ("sort: material only").
`SortForState` returns the sorted objects | the header: it gives "The objects grouped by material, then mesh". Returning an empty list is caught ("sort: returns nothing").

@checks

@hint
`std::stable_sort` takes the objects' `begin()` and `end()` and a lambda that says whether `a` goes before `b`:
compare the materials when they differ, and the meshes when they do not. A `bool anyBound` beside the `uint32_t bound`
says whether anything is bound yet. `RecordedCmd` is two fields, so `cmds.push_back({CmdOp::Draw, 1u})` makes one.

@pseudo
RecordCpuDriven(visible, pushBytes):
    cmds = []
    anyBound = false;  bound = 0
    for each object o, in order:
        if not anyBound or o.material != bound:
            add { BindPipeline, o.material }
            add { BindDescriptors, o.material }
            bound = o.material;  anyBound = true
        add { PushConstants, pushBytes }
        add { Draw, 1 }
    return cmds

SortForState(objects):
    stable sort: a before b when a.material < b.material,
                 or the materials are equal and a.mesh < b.mesh
    return objects

@mine

@seen

## Step 9 · GPU-driven {quick} `std::vector<RecordedCmd> RecordGpuDriven(uint32_t materialCount, uint32_t meshCount);`

@job
`RecordGpuDriven` gives the commands a GPU-driven frame records: the culling pass, which binds its own pipeline and set
and dispatches, and then, for each material, its pipeline and set bound and one indirect draw of `meshCount` draws.
`meshCount` is how many meshes each material draws; in this model every material draws the same number. It is given no
objects at all, and cannot fail.

@idea
1. **No objects at all.** This is the point of the lesson in one function. The GPU culls the objects and writes the
   draws ([Lesson 93](lesson:93)), so the CPU's recording no longer depends on them: the function is given only how
   many materials there are, and how many meshes each material draws. Three commands for the culling pass and three
   for each material,
   `3 + 3 × materialCount`, whether 32 objects are visible or 3200 (Step 4).
2. **The culling pass first: its pipeline, its set, one dispatch.** The dispatch writes the draws through its set (a
   real culling pass also reads the objects' bounds through it; Step 2's works each object's place out from its
   number). So the pipeline and the set are bound before it, as in Step 2's real recording. A dispatch with no
   pipeline bound, or without the set its shader uses, breaks a rule of the specification
   (VUID-vkCmdDispatch-None-08606 and VUID-vkCmdDispatch-None-08600, both in Vulkan-Docs 1.4.357). The culling is one
   workgroup here, so the dispatch's `arg` is 1.
3. **A name for what is no material.** The culling pass's pipeline and set belong to no material, and 0 would name the
   first material. So both binds carry `UINT32_MAX`, the largest `uint32_t`, which no material number reaches here.
4. **Then each material: its pipeline, its set, one indirect draw.** Each material needs its own pipeline and set, and
   so its own indirect draw (Step 1). Its `arg` is how many draws the GPU makes from it: one for each mesh the material
   draws, each of them a command the culling pass wrote, as Lesson 93's generator does. In Step 2's scene each mesh is
   its own material, so each indirect draw holds one draw: that recording is `RecordGpuDriven(3, 1)`.

@figure growth

@plan
1. `RecordGpuDriven`: start the list with the culling pass's three commands: a `BindPipeline` and a `BindDescriptors`,
   each with `UINT32_MAX` as its argument, then a `Dispatch` with `1u`.
2. For each material number, from `0u` up to the material count and not including it: add a `BindPipeline` and a
   `BindDescriptors`, each with the material's number, then a `DrawIndirect` whose argument is the mesh count.
3. Return the list.

@rules
first a `BindPipeline` and a `BindDescriptors`, then a `Dispatch` with `arg` 1 | the header's "What must hold": "First a BindPipeline and a BindDescriptors ... and a Dispatch of 1". The test checks the first three commands exactly. Leaving out the culling pass's set is caught (`renders/mutations.out`, "gpu: no culling set").
both culling binds with `arg` `UINT32_MAX` | the header: "arg UINT32_MAX, the culling pass's, not a material's"; 0 would name the first material. The test expects `UINT32_MAX` in both binds. 0 in their place is caught ("gpu: culling arg 0").
then, for each material m from 0, a `BindPipeline` m, a `BindDescriptors` m and a `DrawIndirect` with `arg` `meshCount` | the header: "for each material m from 0: BindPipeline m, BindDescriptors m, DrawIndirect with arg meshCount". The tests check each material's three commands in order, that every indirect draw's `arg` is the mesh count, and 12 commands for three materials, with one mesh and with two. A material's set left out is caught ("gpu: no material set"), and so is recording, for each material, `meshCount` indirect draws of one draw each in place of one indirect draw of `meshCount` draws ("gpu: draws per mesh").

@checks Two of the tests that pass now are comparisons of both paths, Steps 8 and 9 together: the lesson's scene, 70 commands against 12, and a scene of 12 objects and one of 1200, 30 and 2406 commands against 12.

@hint
The vector can start with the three culling commands already in it, written as a list in braces; then one loop
appends three commands for each material.

@pseudo
cmds = [ { BindPipeline, UINT32_MAX },
         { BindDescriptors, UINT32_MAX },
         { Dispatch, 1 } ]
for each material m from 0 to materialCount - 1:
    add { BindPipeline, m }
    add { BindDescriptors, m }
    add { DrawIndirect, meshCount }
return cmds

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 110)
TestEngine.bat 110
REM this lesson and every one before it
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

Of 25 small changes to the reference implementation's code for this lesson, all 25 were caught by these tests (the
maintainer's `renders/mutations.py` and `renders/mutations.out`).

@box At work
A renderer that [[moves]] to GPU-driven drawing measures the recording before and after: the commands, as here, and on the
machines it ships for, the time the recording takes, which is what the count stands for. The count is the part that
does not depend on the machine.
@end

# Where this shows up next

- [Lesson 111](lesson:111) is GPU sorting and batching after culling.
