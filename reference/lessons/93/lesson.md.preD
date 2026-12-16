lesson: 93
title: Indirect command generation
emoji: 🗂️
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 92, about ten minutes. A colleague's scene report says 256 small cubes use every lane of their
workgroups. Before you open a hint, say how many lanes one cube's workgroup launches, how many of them have a vertex to
make, and so what share of its lanes the report should give the scene.

@fixit 92a

# Before you start

@outcome
One instanced draw per mesh, made on the GPU from the objects culling kept, and a CPU reference to check it against.
Measured first, on the course's GPU: one compute workgroup that counts 32 visible objects of three meshes, gives each
mesh its range, and places the objects; the same with the ranges one count late, which draws the same picture; with every
range at 0; without the [[barrier]] between counting and the ranges; and with the barrier after the dispatch reaching one of
its two readers. Then `DrawGeneration.cpp`: the reference, a check that needs nothing to compare against, and a
comparison of the GPU's draws with the reference's.

**Time:** about two and a half hours: ten minutes of warm-up, forty-five of reading with measurements, then three steps,
each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One draw per mesh {background}

Lesson 85's culling wrote one command per visible object. Objects that share a mesh can share one instanced command
instead: its `instanceCount` is how many of them are visible, and each [[instance]] finds its object in an instance
list, a buffer of object numbers read in the vertex shader at `gl_InstanceIndex`. That counts from the command's
`firstInstance`: in Lesson 83, Step 1, `gl_InstanceIndex` was the draw's `firstInstance`, which is what a command's
first [[instance]] gets; each [[instance]] after the first is one more. Each mesh's objects take a range of the list,
one range after another.

Made in three phases. Count the visible objects of each mesh. Give each mesh the start of its range: the counts of the
meshes before it, an exclusive prefix sum (the same choice as Lesson 63's slot: the kept values before this one). A
prefix sum is also called a scan; the measurements below call this phase that. Then
place each object in the next slot of its mesh's range: a cursor per mesh, starting at its range's start and [[moved]] on
by one after each object. It is a counting sort, the mesh the key and the objects the
values.

@figure phases

On the GPU each phase reads what the one before it wrote, so inside the workgroup the shader's `barrier()` stands
between them ([Lesson 57](lesson:57), Step 3). After the dispatch comes a different thing with the same name, a [[pipeline]]
barrier, which must reach the draw's two readers of what the shader wrote: the indirect read of the commands, and the
vertex shader's read of the list. Below, "the [[barrier]] between counting and the scan" is the first kind, and "the barrier
after the dispatch" the second.

A command whose `firstInstance` is not 0 needs the device feature `drawIndirectFirstInstance`, and several commands in
one call need `multiDrawIndirect` ([Lesson 82](lesson:82), Step 1). The measurements enable both. Without the first,
every range would have to start at slot 0, and one list could not hold three ranges.

## Step 2 · Measured: the scene, generated on the GPU {background}

64 objects on Lesson 85's 8 by 8 grid, object i of mesh i % 3: a triangle, a [[quad]], a diamond, from one pool of
vertices. Kept when its bounds, a circle of radius 0.15, touch the region from -0.5 to 0.5, as in Lesson 85. One
workgroup of 64 invocations generates the draws; one `vkCmdDrawIndirectCount` draws them into a 64 by 64 picture, the
shape from the command and the colour from the object, so the picture says which object was drawn with which shape
(`renders/measure93.cpp`, run by `renders/make.sh`; what it printed is in `renders/make.out`, and the layer's messages
in full in `renders/words.out`). Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318). The program's own messenger listens for validation errors only, not warnings, and returns `VK_FALSE`,
so a call the layer reports still runs. "the layer: nothing" below means no validation error:

@terminal renders/make.out 1-22

The CPU's own count of what is visible agrees with the GPU's: 10, 11 and 11, ranges at 0, 10 and 21, every object
drawn once, each with its own shape. Five runs left the same commands, the same list and the same picture, and within
each range the objects came in rising order, as one invocation after another would place them.

That order is this GPU's. Vulkan's specification says, in its chapter on shaders, "The relative execution order of
invocations of the same shader type is undefined." So `atomicAdd` hands out the slots of a range in an order that another
GPU, or another run, can change. Which objects a range holds is fixed; where in the range each one sits is not.

## Step 3 · Measured: the ranges one count late {background}

The same shader with the counts up to and with each mesh's, an inclusive prefix sum: 10, 21 and 32. Then the picture
against Step 2's, and the same with an instance list of room for the 32 visible objects only:

@terminal renders/make.out 23-52

@figure shifted

With room for 64, the picture is Step 2's, not one object different. The commands and the cursors that place the
objects were shifted alike, so each draw read exactly the slots its objects were written to: slots 10 to 19 and 21 to
42 of the 64, where they should have been 0 to 31. Slots 0 to 9, slot 20, and 43 to 63 were no command's. No picture
can see that.

With room for 32, the list the visible objects need, the diamonds' range is slots 32 to 42, past the end. Their writes
did not land in the list: 21 of its 32 slots were written. At least one of their reads past the end gave object 0, which
culling had removed, drawn as a diamond in its corner; no diamond was drawn where one should be (the picture counts objects 0 to 63 only: a read that
gave a larger number would draw off the grid, and this run would not show it). The layer reported no error. Reading and writing past
the end of a buffer is undefined without the robustness features (Lesson 78); what this GPU did is not what another
will.

## Step 4 · Measured: ranges at 0, and the barriers {background}

Every `firstInstance` left at 0; the [[barrier]] between counting and the scan left out, five runs; and with the layer's
synchronization validation (Lesson 85), the barrier after the dispatch to both readers, then to one of them:

@terminal renders/make.out 53-99

With every range at 0, all three commands read from slot 0: the ten triangle objects, and the [[quad]]'s and the
diamond's commands one more, object 10. Eleven objects drawn, each with more than one shape (`*`), the rest not at all.

Without the [[barrier]] after counting, invocation 0 read the counts before the other invocations had added to them, on
this GPU: every `instanceCount` 0, nothing drawn, in each of five runs. Without the barrier the order of the two is not
defined, so another GPU may read some of the counts, or all. The layer reported no error: this case ran with
core validation only, and no check this run had on covers the order of a workgroup's invocations.

After the dispatch, a barrier that reached only `DRAW_INDIRECT` left the vertex shader's read of the list unordered
after the shader's writes; one that reached only `VERTEX_SHADER` left the two indirect reads, of the commands and of the
count of draws, both written by the shader. Synchronization validation (layer 1.4.357) reported each read, at the draw:
one report in case 9, two in case 10. It sees the vertex shader's read of the list only with the layer setting
`syncval_shader_accesses_heuristic` on; the program turns it on, as your framework does
([Lesson 37](lesson:37#step-14), Step 14). With the setting never passed (`renders/noheur.out`: cases 8 to 10 from
`renders/noheur.cpp`, the same program with that one line changed), case 9 gave "the layer: nothing", and case 10 one
report, not two: the read of the count of draws, with `vkCmdFillBuffer` named as the earlier writer, not the dispatch. The rest of each case's first report says which barrier was missing; for case
9, "The current synchronization allows VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT accesses at
VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_SHADER_STORAGE_READ_BIT
accesses at VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT." (`renders/words.out`, each handle printed as 0x..., since a handle
changes from run to run). The program's messenger
let each reported call go on (the tests' messenger, which returns `VK_TRUE`, would have stopped the draw), and the
picture was right both times on this GPU, which runs one command after another.

## Step 5 · Measured: the CPU's own mistake {background}

The CPU reference can make Step 3's mistake too: the same three phases, the prefix sum inclusive. In a `std::vector`
sized for the visible objects, the last range writes past the end. The tests, built with every earlier lesson's reference
code and this lesson's answer with that mistake put in, through `TestEngine.sh 93` (`renders/inclusive.txt`):

@terminal renders/inclusive.txt 3-29

One test failed; then the program stopped, with a message from `malloc` that names nothing of this lesson's
("The tests did not fail: they crashed" is TestEngine's fixed wording for a run that stopped; here one test had failed
first). The write
past the end broke the heap's own records, and the next allocation found them broken. `TestEngine.sh 93 sanitize`
builds the tests with AddressSanitizer, which checks each access as it happens (`renders/inclusive-sanitize.txt`):

@terminal renders/inclusive-sanitize.txt 7-10

And, further down the same report, where that address lies:

@terminal renders/inclusive-sanitize.txt 17-17

A write of 4 bytes just past a 12-byte vector, in `GenerateInstancedDraws`, at line 34 of `DrawGeneration.cpp`: the
line that places the objects. Line 34 is that line in the file the course's simulation built from this lesson's answer
with the mistake put in; in your own file the report names your own line. When the tests crash instead of failing, that mode
says where.

## Step 6 · What the framework decides {background}

- **The reference**: count, exclusive prefix sum, place, in the order given; a command for every mesh with `KeepSlot`,
  so command m is mesh m and the number of commands is known before anything runs, or only for meshes with a visible
  object with `Compact`. A command of 0 [[instances]] draws nothing (Lesson 82, Step 4). Nothing at all when a visible object
  has no mesh.
- **The check**, with nothing to compare against: each command's vertices a mesh's, its range inside the list and no
  one else's, its objects of its mesh; every slot in a range; every visible object in the list once. Each problem said
  with the command, the slot or the object.
- **The comparison** of a GPU's draws with the reference's: the commands exactly, field by field; each range's objects
  as a collection, in any order. Not as one collection for the whole list: with a triangle's object swapped into the
  quads' range, the whole list still holds the right objects.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuDriven/DrawGeneration.cpp` (new) | the reference; the check; the comparison | 8 to 10 |

Start the file as frg/src/README.md shows: the GpuDriven module's `Pch.hpp` first (it already has `<map>` and
`<algorithm>`, which Steps 9 and 10 use), then `<GpuDriven/DrawGeneration.hpp>`; the definitions inside the module's
namespace, `FRG::GpuDriven`. This file names nothing from another module (only the standard library and Vulkan's
`VkDrawIndirectCommand`), so it needs no `using namespace` line.

`GpuDriven/DrawGeneration.hpp` is given, with `MeshRange`, `EmptyMeshes` and `GeneratedDraws`, and the messages the
check and the comparison give. Run `TestEngine.bat 93` (Linux: `./TestEngine.sh 93`) before writing anything. All 15 tests wait:

@terminal sim/step-0.txt 3-46

# Part 3 · Build it

## Step 8 · The reference {think} `GeneratedDraws GenerateInstancedDraws(const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes, EmptyMeshes mode);`

@job
`GenerateInstancedDraws` is the CPU's answer to Step 2's shader. From the objects culling kept (`visibleObjects`, their
numbers), the mesh of every object (`meshOfObject`) and where each mesh's vertices are (`meshes`), it makes a
`GeneratedDraws`: one instanced `VkDrawIndirectCommand` per mesh, and the instance list their ranges index into. `mode`
says what a mesh with no visible object gets: a command of 0 [[instances]] (`KeepSlot`) or none (`Compact`). A visible
object with no mesh gives nothing at all. It goes in the new file `frg/src/GpuDriven/DrawGeneration.cpp`.

@idea
1. **Every object checked, before any is counted.** Each visible object's number must be a place in `meshOfObject`,
   and the mesh found there a place in `meshes`. Counting an object that fails either would index past the end of a
   vector. Checking them all first means a bad input gives an empty `GeneratedDraws`, with nothing half made.
2. **Count.** One counter per mesh, all 0; each visible object adds 1 to its mesh's counter. Step 1's first phase.
3. **The starts: an exclusive prefix sum.** A running total, from 0, walks the meshes in order. Each mesh's start is
   the total *before* its own count is added; then its count is added. That order is the one decision that matters:
   with the count added first, every range starts one count late and the last runs past the list (Step 3 on the GPU,
   Step 5 on the CPU). It is the slot of [Lesson 63](lesson:63), Step 2 again: a kept value's slot is the number of
   kept values before it. At the end, the total is how many objects are visible: the list's length.
4. **One command per mesh.** In the order of `meshes`: the mesh's vertex count and first vertex, its count as the
   instance count, its start as the first instance. A mesh with no visible object keeps a command of 0 [[instances]] with
   `KeepSlot`, which draws nothing ([Lesson 82](lesson:82), Step 4), so command m is always mesh m; `Compact` leaves
   that command out.
5. **Place.** A cursor per mesh, starting at the mesh's start. Each object, in the order given, goes into the slot its
   mesh's cursor points at, and that cursor [[moves]] on by one. On the GPU, `atomicAdd` on a shared cursor does the same
   (Step 2), but in an order of its own; Step 10 allows for that.

@figure phases

@plan
1. In `DrawGeneration.cpp`, `GenerateInstancedDraws`: for each visible object, if its number is at or past the size of
   `meshOfObject`, or the mesh `meshOfObject` gives it is at or past the size of `meshes`, return an empty
   `GeneratedDraws`.
2. Make a count for each mesh, every one `0u`. For each visible object, add 1 to its mesh's count.
3. Make a start for each mesh (the pseudocode and my code call it `first`), and a running total of `0u`. For each mesh in order: set its start to the total, then
   add its count to the total.
4. Make an empty `GeneratedDraws`. For each mesh in order: with `Compact` and a count of 0, go on to the next mesh;
   otherwise add a `VkDrawIndirectCommand` to its commands with, in this order, the mesh's vertex count, the mesh's
   count, the mesh's first vertex, and the mesh's start.
5. Fill its instance list with as many `0u` as the total.
6. Copy the starts, as the cursors. For each visible object, in the order given: write the object's number into the
   list at its mesh's cursor, then add 1 to that cursor.
7. Return the draws.

@rules
a visible object whose number is at or past the size of `meshOfObject`, or whose mesh is at or past the size of `meshes`: an empty `GeneratedDraws`, every object checked before any is counted | the header's "Return": nothing, if a visible object has no mesh. Counting it would index past `meshOfObject` or past the counts. The test gives object 70 of 64, then an object of mesh 3 of 3, and expects no command, and for the second an empty list too; no check at all is caught (`renders/mutations.out`, "8 generate: no mesh check"). Check only the mesh, and the number past `meshOfObject` is read anyway: only sanitize mode stops on that ("8 generate: object [[id]] unchecked, sanitize": measured on Linux, g++ with AddressSanitizer; `TestEngine.bat 93 sanitize` uses MSVC's AddressSanitizer, which was not run here); the normal run passes ("8 generate: object [[id]] unchecked, normal run (passes)").
each mesh's start is the sum of the counts of the meshes before it, taken before its own count is added: an exclusive prefix sum | the header's "What must hold". Step 2's ranges start at 0, 10 and 21, and the test of the scene expects exactly those. With the count added first (10, 21 and 32), every range starts one count late and the last runs past the list: caught, by a failed test and then the run stopping, as in Step 5 ("8 generate: inclusive").
one command per mesh, in the order of `meshes`, its four fields in `VkDrawIndirectCommand`'s order (vertexCount, instanceCount, firstVertex, firstInstance): the mesh's vertex count, its visible count, the mesh's first vertex, its start | the draw reads the four fields in the order the structure declares them. The tests compare all four of every command: (3, 10, 0, 0), (6, 11, 3, 10) and (6, 11, 9, 21) for the scene. Every `firstInstance` left at 0 is caught ("8 generate: firstInstance 0").
`KeepSlot` keeps a command for a mesh with no visible object, `instanceCount` 0 and its start as `firstInstance`; `Compact` leaves it out and changes nothing else | the header's `EmptyMeshes`. The test of objects 0, 2 and 3 (two triangles and a diamond) expects the [[quad]]'s command as (6, 0, 3, 2) with `KeepSlot`, and with `Compact` the two others unchanged, and the same list. The mode ignored, and every empty mesh compacted whatever the mode, are both caught ("8 generate: compact ignored", "8 generate: compact always").
nothing visible: with `KeepSlot` one command a mesh, each `instanceCount` 0 and `firstInstance` 0; with `Compact` none; the list empty either way | a frame with everything culled still draws (the test's reason). Returning nothing at once for an empty input is caught ("8 generate: nothing visible, nothing made").
the list holds exactly one slot for each visible object | the ranges tile it: the scene's is 32 long, and the test checks that length. A list with a slot for every object, 64, is caught ("8 generate: room for every object").
each object goes into the next free slot of its mesh's range, in the order given | the header's "What must hold": each mesh's range holds its visible objects in the order given. The tests expect the list exactly: (6, 0, 3) stays (6, 0, 3), and the scene's is the order Step 2's GPU placed its objects in. A cursor that does not move on, and the objects left in the order they are visible, are both caught ("8 generate: cursor not [[moved]]", "8 generate: placed in order of visibility").

@checks A prefix sum with the count added first makes the last range run past the list, and the placing then writes past its end: on Linux a test fails and then the run stops with a message from `malloc`, as in Step 5 (what Windows says then was not checked here). Sanitize mode names the line (measured with `TestEngine.sh 93 sanitize`, Step 5; `TestEngine.bat 93 sanitize`, MSVC's, was not run here).

@hint
A `std::vector<uint32_t>` of `meshes.size()` zeros holds the counts, another the starts; a running `total` makes the
prefix sum, and is the list's length at the end. A `VkDrawIndirectCommand` can be made with its four fields in braces.
The cursors are a copy of the starts: `cursor[mesh]++` gives the slot and [[moves]] on, in one expression.

@pseudo
for each visible object o:
    if o >= meshOfObject.size() or meshOfObject[o] >= meshes.size():
        return an empty GeneratedDraws
count = one 0 per mesh
for each visible object o: count[meshOfObject[o]] += 1
first = one 0 per mesh; total = 0
for each mesh m, in order:
    first[m] = total                  (before adding its own count)
    total += count[m]
for each mesh m, in order:
    if mode is Compact and count[m] == 0: no command for it
    else: add the command { meshes[m].vertexCount, count[m],
                            meshes[m].firstVertex, first[m] }
draws.instances = total zeros
cursor = a copy of first
for each visible object o, in the order given:
    draws.instances[cursor[meshOfObject[o]]] = o
    cursor[meshOfObject[o]] += 1
return draws

@mine

@seen

## Step 9 · The check {think} `std::vector<std::string> ValidateGeneratedDraws(const GeneratedDraws& draws, const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes);`

@job
`ValidateGeneratedDraws` checks a set of generated draws against the inputs they were made from, with nothing to compare
them with, so it can check the GPU's draws for a scene no reference has seen. It returns one line of text for each
problem, in the order the rules below give, and nothing for draws that are right. It must not read past the list, whatever
the commands say.

@idea
1. **Whose command is it?** A command's mesh is the first mesh whose first vertex and vertex count are both the
   command's. When there is none, the command draws a shape that is no mesh's, half a [[quad]] say, and the layer says
   nothing: "a command that points at the wrong vertices is still a valid command" ([Lesson 83](lesson:83), Step 2).
   Which objects its range should hold cannot be said, so it is reported and read no further.
2. **Is its range inside the list?** The range starts at the command's first instance and is instance-count slots
   long. Its end is added up in 64 bits, where a huge first instance plus a count cannot wrap round to a small number
   and look inside. A range past the list's end is reported and read no further: past the end is not the list, and
   on this GPU it drew a culled object (Step 3).
3. **Each slot: whose, and what.** An owner per slot, none at first. The first command to reach a slot becomes its
   owner; a later one is reported with that first owner, which never changes, so however many commands share a slot,
   the lines name the same one. Then the same slot's object: past the objects, or another mesh's.
4. **The slots no command owns.** After the commands, the owners are walked once, and each run of slots with no owner
   is one line: Step 3's shifted ranges, in a list of 32, give two lines, not eleven. One slot reads "instance 20",
   a run "[[instances]] 0 to 9": one small function writes both, and idea 2's "past the list's" line uses it too.
5. **Each visible object once.** By object, a count: 1 more for each slot holding it, 1 less for each time it is
   visible. A `std::map` walks its keys in increasing order, so the same draws always give the same lines in the
   same order. Above 0 and not visible: in the list, not visible. Visible and below 0: missing. Visible and above 0:
   there more than once.

@plan
1. In `ValidateGeneratedDraws`, start an empty list of lines, and an owner for each slot of the draws' instance list,
   every one `-1` (none), in signed 64-bit numbers.
2. For each command, by its number: find the first mesh whose first vertex and vertex count are both the command's.
   If there is none, add the "are no mesh's" line and go on to the next command.
3. Take the range's start, the command's first instance, and its end, the first instance plus the instance count,
   added in 64 bits. If the end is past the list's length, add the "past the list's" line, its slots written as one
   slot or a run, and go on to the next command.
4. For each slot of the range, in order: if it has an owner, add the overlap line naming that owner and this
   command; if not, make this command its owner. Then, for the same slot: if its object is at or past the size of
   `meshOfObject`, add the "past the objects" line; otherwise, if the object's mesh is not the command's mesh, add the
   "is mesh M's" line.
5. After the commands, walk the owners. For each run of slots with no owner, add one "in no command's range" line,
   naming the one slot or the run.
6. Count by object, in a map: add 1 for each slot of the list holding it, take 1 away for each time it is visible.
7. Walk the map in increasing object number and add the line that fits: above 0 and not visible, "in the list, not
   visible"; visible and below 0, "visible, not in the list"; visible and above 0, "in the list N times", N the count
   plus 1.
8. Return the lines.

@rules
the lines come command by command, then the slots in no range, then the objects; each command's in the order below | the tests compare the whole list returned with an exact list of lines: every word, and the order. The lines sorted before they are returned is caught (`renders/mutations.out`, "9 validate: lines sorted").
a command's mesh is the first mesh whose `firstVertex` and `vertexCount` are both the command's; none: `command C: V vertices from F are no mesh's`, and the command is read no further | which mesh's objects its range should hold cannot be said, so its slots are not checked, and they show as in no range. The test [[moves]] the diamonds' `firstVertex` to 8, then gives the [[quad]]'s command 3 vertices (half the [[quad]], its `firstVertex` a mesh's), and expects for each its line and then `instance 2: in no command's range` (or `instance 1`). Never reporting it, and matching the first vertex only, are both caught ("9 validate: vertex range", "9 validate: firstVertex only").
a range is `instanceCount` slots from `firstInstance`, its end, `firstInstance + instanceCount`, added up in 64 bits; past the list's end: `command C: instances A to B, past the list's N`, B its last slot, or `command C: instance A, past the list's N` for a range of one slot, as for the runs below; and the command read no further | Step 3: a range past the end reads what is not the list. The test named after the inclusive sum takes the reference's draws and adds each command's count to its `firstInstance` (10, 21 and 32), the list left as the reference filled it: a mistake in the commands alone, where Step 3's GPU and Step 5's CPU shifted the cursors too. So it expects first a line for each of the 21 objects that now lie in another mesh's command's range ("instance 10: object 10 is mesh 1's, in command 0's range" and 20 more), then "command 2: [[instances]] 32 to 42, past the list's 32"; not checking is caught ("9 validate: past the list"). Checked only by reading it: the 64 bits (no test has numbers that large; the sum in 32 bits passes every test, "9 validate: end in 32 bits (passes)"), and the one-slot form (no test has it; `renders/zero.out` shows it: "command 2: instance 3, past the list's 3"). A command of 0 [[instances]] whose `firstInstance` is past the list is reported the same way, B one less than A ("[[instances]] 40 to 39, past the list's 3": `renders/zero.out`, this lesson's code run by `renders/zero.sh` on three triangles and a diamonds' command of 0 from slot 40): it draws nothing, so this is stricter than the GPU needs; no test has the case.
each slot of a range already owned: `instance S: in command O's range and command C's`, O staying the first owner; a slot not owned becomes this command's | two commands reading one slot draw one object twice and leave another undrawn. The test of three commands on slot 0 expects command 0 in both lines. Never reporting it, and the owner overwritten by each later command, are both caught ("9 validate: overlap", "9 validate: owner overwritten").
then, for that same slot, its object: at or past the size of `meshOfObject`, `instance S: object X, past the N objects`; of another mesh, `instance S: object X is mesh M's, in command C's range` | an object number past the objects reads past the per-object data; an object in another mesh's range is drawn with the wrong shape. In the test of three commands on slot 0, each overlap line comes just before its object line. Leaving out either check is caught ("9 validate: object past", "9 validate: wrong mesh").
after the commands, each run of slots no command owns, once, in the order of the slots: `instances A to B: in no command's range`, or `instance A: in no command's range` for a run of one | the same test's shifted commands, on its list of 32, leave slots 0 to 9 and slot 20 in no range: two lines, not eleven. A line for each empty slot, and no line at all, are both caught ("9 validate: gaps each", "9 validate: gaps none").
last, by object, in increasing number, the times it is in the list less the times it is visible: not visible and in the list, `object X: in the list, not visible`; visible and missing, `object X: visible, not in the list`; visible and there more than once, `object X: in the list N times`, N the times it is there (each visible object listed once in `visibleObjects`) | each object once, in a fixed order, so the same draws always give the same lines; a list that lost one object and holds another twice draws the wrong scene. The test that writes object 70 into a slot expects "object 4: visible, not in the list" before "object 70: in the list, not visible". Leaving out any one of the three lines is caught ("9 validate: not visible", "9 validate: lost", "9 validate: twice").
draws that are right give no line | the reference's draws, kept or compacted, validate cleanly (a test). A range that ends exactly at the list's end reported as past it is caught ("9 validate: end at the list's end refused").

@checks

@hint
A small function in an unnamed namespace, `Slots`, that writes "instance 4" or "[[instances]] 0 to 9", serves both the range
past the list and the runs of empty slots. Keep the owners in a `std::vector<int64_t>` of the list's length, -1 meaning
none. A `std::map<uint32_t, int64_t>` walks its keys in increasing order: +1 for each slot's object, -1 for each visible
object. `std::find` over `visibleObjects` says whether an object is visible.

@pseudo
(a message split over two lines is one line of text)
Slots(a, b) = "instance {a}" if a == b, else "instances {a} to {b}"
owner = one -1 per slot of draws.instances
for each command c:
    mesh = the first mesh with c's firstVertex and c's vertexCount
    if none: add "command {c}: {vertexCount} vertices from
                  {firstVertex} are no mesh's"; next command
    begin = firstInstance; end = begin + instanceCount  (64 bits)
    if end > the list's size:
        add "command {c}: " + Slots(begin, end - 1)
            + ", past the list's {the list's size}"; next command
    for each slot s from begin to end - 1:
        if owner[s] >= 0:
            add "instance {s}: in command {owner[s]}'s range
                 and command {c}'s"
        else: owner[s] = c
        x = draws.instances[s]
        if x >= meshOfObject.size():
            add "instance {s}: object {x}, past the
                 {meshOfObject.size()} objects"
        else if meshOfObject[x] != mesh:
            add "instance {s}: object {x} is mesh {meshOfObject[x]}'s,
                 in command {c}'s range"
for each run of slots a to b with no owner, in order:
    add Slots(a, b) + ": in no command's range"
times = a map, object -> +1 per slot holding it, -1 if visible
for each object x in times, in increasing order:
    visible = x is in visibleObjects
    if not visible and times[x] > 0:
        add "object {x}: in the list, not visible"
    else if visible and times[x] < 0:
        add "object {x}: visible, not in the list"
    else if visible and times[x] > 0:
        add "object {x}: in the list {times[x] + 1} times"
return the lines

@mine

@seen

## Step 10 · The comparison {think} `std::vector<std::string> CompareGeneratedDraws(const GeneratedDraws& expected, const GeneratedDraws& actual);`

@job
`CompareGeneratedDraws` compares the GPU's draws, `actual`, read back after the dispatch, with the reference's,
`expected`, made from the same visible objects. It returns a line for each difference, in the order the rules below give,
and nothing when the GPU's draws are the reference's in every way this scene's picture depends on. The GPU's list may be longer
than the reference's, and either list may be too short for a range: nothing past a list is read.

@idea
1. **The number of commands, first.** If the GPU wrote a different number of commands, that is the first line. Then
   the commands both have are compared, one by one, up to the smaller of the two numbers.
2. **Each command exactly, field by field.** The four fields, in `VkDrawIndirectCommand`'s order; each one that
   differs is a line, the GPU's value first. A command that differs in any field is already reported, so its
   objects are not compared. With another `instanceCount` or `firstInstance` its range is a different set of slots,
   and comparing them would say the same difference again, slot after slot. With another `vertexCount` or
   `firstVertex` its range is the same slots, and every object in them is drawn in the wrong shape, whichever
   objects they are: comparing them adds nothing.
3. **The range, inside both lists.** The reference's range, its end added up in 64 bits as in Step 9. The GPU's list
   may be longer than the reference's: its buffer has room for every object, and only the ranges are the draws. But
   either list may be too short, so the range is checked against the GPU's list, then the reference's, and past
   either it is not read.
4. **A range's objects, as a collection.** Which objects a range holds is fixed; where in the range each one sits is
   the GPU's to choose (Step 2: Vulkan does not order the invocations). So, for each range and by object, a count:
   1 more for each time the GPU's range holds it, 1 less for each time the reference's does. A count of 0 is
   agreement, in any order; a count of 2 is two lines. Range by range, not as one collection for the whole list: with
   a triangle's object swapped into the quads' range, the whole list still holds the right objects.

@plan
1. In `CompareGeneratedDraws`, start an empty list of lines. If the two numbers of commands differ, add the "the GPU
   wrote" line.
2. For each command both have, up to the smaller number: compare its four fields in the order vertex count, instance
   count, first vertex, first instance, and for each that differs add a line with the GPU's value and the
   reference's. If any differed, go on to the next command.
3. Take the end of the reference's range, its first instance plus its instance count, added in 64 bits. If the end is
   past the GPU's list, add the "past the GPU's list" line; if it is past the reference's list, add the same line
   naming the reference's. If either was added, go on to the next command.
4. For each slot of the range, in a map by object: add 1 for the GPU's object in that slot, and take 1 away for the
   reference's.
5. Walk the map in increasing object number: for a count above 0, add the "in the GPU's range" line that many times;
   for a count below 0, the "in the reference's range" line that many times.
6. Return the lines.

@rules
the lines come in the order below, command by command | the tests compare the whole list returned with an exact list of lines: every word, and the order. The lines sorted before they are returned is caught (`renders/mutations.out`, "10 compare: lines sorted").
a different number of commands first: `the GPU wrote A commands, the reference E`; then each command both have | the test of a GPU that wrote two commands of three expects that line first, then the one difference of the two it has. Not reporting the number is caught ("10 compare: number").
each of a command's four fields that differs, in the order vertexCount, instanceCount, firstVertex, firstInstance: `command C: FIELD A, the reference E`, A the GPU's | the inclusive sum's commands differ in `firstInstance` only, each by its own count: the test expects "command 0: firstInstance 10, the reference 0" and the two others, and nothing more. Not comparing the fields is caught ("10 compare: fields").
a command that differs in any field: its range is not read | the command is already reported. With another `instanceCount` or `firstInstance` its range is a different set of slots, and comparing them would repeat the one difference many times; with another `vertexCount` or `firstVertex` every object of its range is drawn in the wrong shape, and comparing the objects adds nothing. In the test of the inclusive sum's commands the GPU's list holds each mesh's objects at the shifted slots, as Step 3's GPU left them; in the test of two commands of three, command 1's `vertexCount` is 3 and of that command only that field's line is expected. Reading the range anyway is caught ("10 compare: differing range read").
the range, from the reference's command, its end in 64 bits as in Step 9, past the GPU's list: `command C: instances A to B, past the GPU's list of N`; past the reference's: the same with `the reference's`; always "[[instances]] A to B", even for one slot, unlike Step 9; the GPU's checked first, and after either the range is not read | reading past a list reads memory that is not the list. The test cuts the GPU's list to 30 and expects "command 2: [[instances]] 21 to 31, past the GPU's list of 30", and with the two swapped, "the reference's list of 30". A check that reports the line and reads the range anyway is caught both ways: sanitize mode stops at the read ("10 compare: past not checked, sanitize"; on Linux, g++ with AddressSanitizer; MSVC's was not run here), and in the normal run the values past the list were counted as objects, so the test got lines it did not expect, such as "command 2: object 114369 in the GPU's range, not the reference's" ("10 compare: past not checked, normal run"; that run's whole output is `renders/keep10.out`; what lies past a list changes from run to run, so the numbers do too). Checked only by reading it: the 64 bits, as in Step 9; both lists too short together (both lines, the GPU's first); and a range of one slot.
the GPU's list may be longer than the reference's | the GPU's buffer has room for every object; only the ranges are the draws. The test pads the GPU's list to 64 and expects no line. Comparing the two lists' lengths is caught ("10 compare: lists' lengths compared").
within a range, by object in increasing number: once for each time the GPU's range holds it more often, `command C: object X in the GPU's range, not the reference's`; once for each time less often, `command C: object X in the reference's range, not the GPU's` | an object in another mesh's range is drawn with the wrong shape: the test swaps objects 12 and 10 and expects four lines, two in each range. A range holding one object three times draws it twice too often: two lines, not one. One line per object however many times, and the whole list compared as one collection, are both caught ("10 compare: once per object", "10 compare: one set for all").
the order within a range is not compared | Step 2: Vulkan does not order the invocations; a check that fails on a correct GPU teaches its readers to ignore it. The test reverses every range and expects no line. Comparing slot by slot is caught ("10 compare: element by element").

@checks

@hint
`std::min` of the two numbers of commands bounds the loop. The four fields with their names can be a small array of
(name, the GPU's value, the reference's value), walked once. Take the range's end as
`uint64_t(firstInstance) + instanceCount`. A `std::map<uint32_t, int64_t>` again: +1 for each of the GPU's objects in the range, -1 for each of
the reference's; an entry of +2 is two lines.

@pseudo
(a message split over two lines is one line of text)
if the two numbers of commands differ:
    add "the GPU wrote {actual's number} commands,
         the reference {expected's number}"
for each command c that both have, e = expected's, a = actual's:
    for each field, in the order vertexCount, instanceCount,
                    firstVertex, firstInstance:
        if a's differs from e's:
            add "command {c}: {field} {a's}, the reference {e's}"
    if any field differed: next command
    end = e.firstInstance + e.instanceCount          (64 bits)
    if end > actual.instances.size():
        add "command {c}: instances {e.firstInstance} to {end - 1},
             past the GPU's list of {actual.instances.size()}"
    if end > expected.instances.size():
        add the same, with "the reference's" and its size
    if either: next command
    times = a map, object -> count
    for each slot s of the range:
        times[actual.instances[s]] += 1
        times[expected.instances[s]] -= 1
    for each object x in times, in increasing order:
        if times[x] > 0, that many times: add "command {c}:
            object {x} in the GPU's range, not the reference's"
        if times[x] < 0, that many times: add "command {c}:
            object {x} in the reference's range, not the GPU's"
return the lines

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 93)
TestEngine.bat 93
REM this lesson and every one before it
TestEngine.bat 93 upto
REM when the tests crash instead of failing (Step 5)
TestEngine.bat 93 sanitize
```

@tests
One mesh: one command, every visible object an instance, in the order given | count and place, for the simplest scene
The scene's firstInstance is the counts before each mesh's: 0, 10, 21 | the prefix sum is exclusive
Each object is placed in its own mesh's range, in the order given | a cursor per mesh, [[moved]] on after each object
KeepSlot keeps an empty mesh's command; Compact leaves it out, and the others are unchanged | both ways of an empty mesh
Nothing visible: a command of 0 per mesh, or none, and an empty list | an empty frame still makes valid draws
A visible object with no mesh: nothing generated | nothing is indexed past the counts
The reference's draws validate cleanly, kept or compacted | the check finds nothing in right draws
The inclusive sum's draws: a range past the list, slots in no range, objects not drawn | the check finds commands shifted as Step 3's were, on a list left as the reference filled it
A vertex range that is no mesh's is reported, and its command read no further | both of a mesh's vertex numbers are matched
Overlapping ranges, an object past the objects, and the list against the visible objects are reported | each slot's first owner, each object's [[id]], each object once
The same draws with each range in another order: no difference | the order within a range is not compared
Commands that differ are reported field by field, and so is their number | a differing command's range is not read
An object in another mesh's range is reported in both ranges, and once for each time it is out of place | ranges are compared one by one, by count
A range past either list is reported, not read | nothing is read past a list
On the GPU: the generator's draws agree with the reference; the inclusive sum's differ in every firstInstance | the comparison works on a real GPU's draws

**Done when** all 15 pass, and `TestEngine.bat 93 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

The maintainer made 36 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each, on Linux with g++ (`renders/mutations.py`; its output, `renders/mutations.out`, 19 tests in each run: the 15 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 34 changes that breaks a rule the tests can see was caught.
Two of them are the same read past the end of a vector, in Step 10, once in `sanitize` mode, which stopped at the read,
and once in a normal build, where what it read gave lines the test did not expect. A third, Step 8's read past
`meshOfObject`, was caught in `sanitize` mode, which stopped at the read. One, the inclusive sum, was caught by a failed
test and then the run stopping, as in Step 5. The 32 that failed a test each failed one that needs no GPU, and the two
`sanitize` stops come from inputs only those tests give (object 70 of 64, a list cut to 30), so all 34 are caught where
the GPU test is skipped too. The two marked "(passes)" were not, and the steps say so where their rules are:

- **A range's end added up in 32 bits** (Step 9): no test has a first instance and a count near 2^32.
- **Step 8's read past `meshOfObject`, in a normal build**: what it read happened not to change a result; only
  `sanitize` mode stops on it.

@box At work
A renderer that draws from the GPU keeps a CPU reference like this one beside it, and in its tests reads the GPU's
draws back and compares them, for scenes chosen to have empty meshes, full meshes and objects at every edge of the
region. At scale the phases split: many workgroups count, one scans, many place, each phase its own dispatch with a
barrier between, since a `barrier()` in a shader reaches only its own workgroup. The reference does not change.
@end

# Where this shows up next

- [Lesson 94](lesson:94) is render target management.
