lesson: 93
title: Indirect command generation
emoji: 🗂️
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 92, about ten minutes. A colleague's scene report says 256 small cubes use every lane of their
workgroups. Before you open a hint, say how many lanes one cube's workgroup launches, how many of them have a vertex to
make, and so what share of its lanes the report should give the scene.

@fixit 92a

# Before you start

@outcome
One instanced draw per mesh, made on the GPU from the objects culling kept, and a CPU [[reference]] to check it against.
Measured first, on the course's GPU: one compute workgroup counts 32 visible objects of three meshes, gives each mesh
its range, and places the objects. The same with every range one count late, every range at 0, a barrier left out, and
a barrier that reaches one of the two stages where the draw reads the shader's writes. Then `DrawGeneration.cpp`: the
[[reference]], a check that needs nothing to compare against, and a comparison of the GPU's draws with the
[[reference]]'s.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One draw per mesh {background}

**What it is for.** Lesson 85's culling wrote one draw command per visible object: 32 visible objects, 32 commands.
Objects that share a mesh can share one instanced command instead, one command per mesh. Three meshes, three commands.

**Where it sits.** An instanced command draws its mesh `instanceCount` times. Each copy, an [[instance]], must find its
own object. It finds it in the
{{instance list|instance list|instance lists|A buffer of object numbers, grouped by mesh: instance k of a command reads slot firstInstance + k.}}:
a buffer of object numbers. The vertex shader reads it at `gl_InstanceIndex`, which counts from the command's
`firstInstance` ([Lesson 82](lesson:82#step-1), Step 1). So each mesh's objects take a *range* of the list:
`instanceCount` slots from slot `firstInstance`.

**One frame, by numbers.** Seven objects, object i of mesh i % 3: mesh 0 a triangle, mesh 1 a [[quad]], mesh 2 a
diamond. Culling kept objects 6, 1, 0 and 4, in that order. Three phases make the draws:

| Phase | Triangle | [[Quad]] | Diamond |
|---|---|---|---|
| 1. count: the mesh's visible objects | 2 | 2 | 0 |
| 2. start: the counts of the meshes before it | 0 | 2 | 4 |
| 3. place 6, 1, 0, 4 in turn, each at its mesh's next slot | slot 0: 6, slot 1: 0 | slot 2: 1, slot 3: 4 | none |

The list is 6 0 1 4. The commands draw 2 triangles from slot 0, 2 quads from slot 2, and 0 diamonds from slot 4, which
draws nothing.

Phase 2 is an exclusive prefix sum ([Lesson 58](lesson:58#step-4), Step 4): a running total that gives each mesh the
total *before* its own count is added. Phase 3 keeps a
{{cursor|cursor|cursors|A per-mesh counter that starts at the mesh's range and moves on by one after each object placed.}}
per mesh: it starts at the mesh's start, and [[moves]] on by one after each object. Counting first, then placing by key,
is a counting sort, with the mesh as the key.

@figure phases

**On the GPU.** One workgroup does all three phases, one invocation per object. The counts and the cursors are in
[[shared memory]] ([Lesson 57](lesson:57#step-1), Step 1). Each invocation adds to its mesh's with `atomicAdd`
([Lesson 57](lesson:57#step-8), Step 8), an add that no other invocation's access to the same value can come between.
Invocation 0 alone works out the starts, writes the commands, and writes their number, 3, as the count of draws. Each
phase reads what the one before wrote, so the shader's `barrier()` stands between them ([Lesson 57](lesson:57#step-3),
Step 3).

The draw is one `vkCmdDrawIndirectCount` ([Lesson 85](lesson:85#step-1), Step 1): it reads the count of draws from one
buffer, then that many commands from another. So it reads the shader's writes three times, in two stages: the count
and the commands at `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` with `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`, and the
list at `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`. The [[pipeline]]
[[barrier]] after the dispatch, from the compute shader's `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, must reach both, as
culling's draw needed ([Lesson 85](lesson:85#step-4), Step 4). A `firstInstance` that is not 0 needs
the device feature `drawIndirectFirstInstance`, and several commands in one call need `multiDrawIndirect`
([Lesson 82](lesson:82#step-1), Step 1). The measurements enable both.

## Step 2 · Measured: the scene, generated on the GPU {background}

64 objects on Lesson 85's 8 by 8 grid, object i of mesh i % 3, kept when its bounds, a circle of radius 0.15, touch
the region from -0.5 to 0.5. One workgroup of 64 invocations generates the draws. One `vkCmdDrawIndirectCount` draws
them into a 64 by 64 picture, the shape from the command and the colour from the object. So the picture says which
object was drawn with which shape. The program is `renders/measure93.cpp`, built and run by `renders/make.py`; its
output is `renders/make.out`, the layer's messages in full `renders/words.out`. Validation layer 1.4.357 on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318). The program's messenger listens for validation errors only and returns
`VK_FALSE`, so a call the layer reports still runs. "the layer: nothing" means no validation error:

@terminal renders/make.out 1-22

The CPU's own count agrees with the GPU's: 10, 11 and 11, ranges at 0, 10 and 21, every object drawn once, each in its
own shape. Five runs left the same commands, list and picture. Within each range the objects came in rising order.

That order is this GPU's. Vulkan's specification (1.4.357), in its section "Shader Execution", says "The relative
execution order of invocations of the same shader type is undefined." So another GPU, or another run, may place a
range's objects in another order. Which objects a range holds is fixed; where in the range each one sits is not.

## Step 3 · Measured: the ranges one count late {background}

The same shader with each start the count *up to and with* the mesh's own, an inclusive prefix sum: 10, 21 and 32.
The cursors start there too. First with the list's room for 64, then for 32, the visible objects:

@terminal renders/make.out 23-54

@figure shifted

With room for 64, the picture is Step 2's, not one object different. The commands and the cursors were shifted alike,
so each draw read exactly the slots its objects were written to: slots 10 to 42, where they should be 0 to 31. No
picture can see that.

With room for 32, the diamonds' range is slots 32 to 42, past the end. Only 21 of the 32 slots were written: the
diamonds' writes did not land in the list. The triangles and quads were drawn right, and no diamond was drawn where one
should be. The layer reported no error. Without the robustness features ([Lesson 78](lesson:78#step-1), Step 1),
reading or writing past the end of a buffer is undefined: what this GPU did, another need not.

@details Deeper: what the diamonds' reads past the end gave
In this case the vertex shader also wrote the object it read into a buffer of its own, so the run could count what
the diamonds' reads past the end gave. {os|It changed from process to process: 0 every time in two runs; 0 five times and
numbers of 64 or more six times in the other three.|They gave 0 every time, in each of five runs. On Windows some gave numbers of 64 or more.} A 0 draws object 0, which culling removed, as a diamond in its
corner. A number of 64 or more would be drawn outside the picture: by the shader's position formula its row is 8 or
more, its centre at y 1.125 or more (arithmetic; no run looked where).
@end

## Step 4 · Measured: ranges at 0, and the barriers {background}

Every `firstInstance` left at 0. The `barrier()` between counting and the prefix sum left out, five runs. Then, with
the layer's synchronization validation, the barrier after the dispatch to both stages, then to one of them:

@terminal renders/make.out 55-101

With every range at 0, all three commands read from slot 0: the ten triangle objects, and the [[quad]]'s and the
diamond's commands one more each, object 10. Eleven objects drawn, each with more than one shape (`*`), the rest not at
all.

Without the `barrier()` after counting, invocation 0 read the counts before the other invocations had added to them:
every `instanceCount` 0, nothing drawn, in each of five runs on this GPU. Without the barrier the order of the two is
not defined, so another GPU may read some of the counts, or all. The layer reported no error: no check that run had on
covers the order of a workgroup's invocations.

After the dispatch, a barrier that reached only `DRAW_INDIRECT` left the vertex shader's read of the list unordered
after the shader's writes: one report, at the draw. One that reached only `VERTEX_SHADER` left the two indirect reads
unordered, of the commands and of the count of draws: {os|two reports|one report, of the count's read, where layer 1.4.357 gives two}. The program's messenger let each reported call go
on, and the picture was right both times on this GPU.

@details Deeper: what the layer says, and the setting it needs
Case 9's report is in `renders/words.out`, each handle printed as 0x..., since a handle changes from run to run. The
rest of it says which barrier was missing: "The current synchronization allows VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT accesses at
VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_SHADER_STORAGE_READ_BIT
accesses at VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT."

The layer sees the vertex shader's read of the list only with its setting `syncval_shader_accesses_heuristic` on. The
program turns it on, as your framework does ([Lesson 37](lesson:37#step-14), Step 14). The same program with that
setting never passed (`make.py` runs it as `m93 noheur`, cases 8 to 10 only):

@terminal renders/noheur.out 3-22

Case 9 gave "the layer: nothing", and case 10 one report{os|, not two|}: the read of the count of draws, with
`vkCmdFillBuffer` named as the earlier writer, not the dispatch (`renders/noheur-words.out`).
@end

## Step 5 · Measured: the CPU's own mistake {background}

The CPU [[reference]] can make Step 3's mistake too: the same three phases, the prefix sum inclusive. In a `std::vector`
sized for the visible objects, the last range writes past the end. The tests, built with every earlier lesson's
[[reference]] code and this lesson's answer with that mistake put in, through `TestEngine.bat 93`
(`renders/inclusive.txt`):

@terminal renders/inclusive.txt 4-10 linux 4-11

{os|Five tests failed like this one. Its|The run stopped at the first test. Its} three triangles start at slot 3 of a list of 3, so all three writes {os|landed past the end, and the list kept its three 0s|go past the end}. Then the run ended:

@terminal renders/inclusive.txt 88-93 linux 25-30

{os|-1073740940 is 0xC0000374, the code Windows ends a program with when it finds its heap corrupted: the writes past the end broke the heap's own records.|134 is how a shell reports `std::abort()`. GCC's `std::vector` checked the index itself, as GCC 15 and later do in a build without optimization, and stopped before the first write: `Assertion '__n < this->size()' failed`, in a line of the library, not of yours. With an older GCC the writes land, and the tests fail or the program crashes later.} `TestEngine.bat 93 sanitize` builds the tests with {os|MSVC's|the compiler's} AddressSanitizer, which
checks each access as it happens {os|(`renders/inclusive-sanitize.txt`; the folder in front of `frg` is shortened to `...`)|(`renders/inclusive-sanitize.txt`)}:

@terminal renders/inclusive-sanitize.txt 7-10

And, further down the same report, where that address lies:

@terminal renders/inclusive-sanitize.txt 19-19

A write of 4 bytes just past a 12-byte vector, the three triangles' list, in `GenerateInstancedDraws`, at line 34 of
`DrawGeneration.cpp`: the line that places the objects. Line 34 is that line in the file the course's simulation built
from this lesson's answer with the mistake put in; in your own file the report names your own line.

## Step 6 · What the framework decides {background}

-  **The [[reference]]**: count, exclusive prefix sum, place, in the order given. A command for every mesh with
  `KeepSlot`, so command m is mesh m and the number of commands is known before anything runs; only for meshes with a
  visible object with `Compact`. Nothing at all when a visible object has no mesh.
- **The check**, with nothing to compare against: each command's vertices a mesh's, its range inside the list and no
  one else's, its objects of its mesh. Every slot in a range. Every visible object in the list once.
-  **The comparison** of a GPU's draws with the [[reference]]'s: the commands exactly, field by field; each range's
  objects as a collection, in any order (Step 2).

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuDriven/DrawGeneration.cpp` (new) | the [[reference]]; the check; the comparison | 8 to 10 |

The file starts as frg/src/README.md shows: the GpuDriven module's `Pch.hpp` first (it already has `<map>` and
`<algorithm>`), then `<GpuDriven/DrawGeneration.hpp>`. The definitions go inside the module's namespace,
`FRG::GpuDriven`. The file uses nothing from another module of FRG, so it needs no `using namespace` line.

`GpuDriven/DrawGeneration.hpp` is given, with `MeshRange` (a mesh's `firstVertex` and `vertexCount` in the shared
vertex pool), `EmptyMeshes` and `GeneratedDraws` (the `commands`, and the list, `instances`). Run `TestEngine.bat 93`
before writing anything. All 15 tests wait:

@terminal sim/step-0.txt 4-47

# Part 3 · Build it

## Step 8 · The reference {think sim=8} `GeneratedDraws GenerateInstancedDraws(const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes, EmptyMeshes mode);`

`GenerateInstancedDraws` is the CPU's answer to Step 2's shader: Step 1's three phases, on the objects culling kept
(`visibleObjects`), the mesh of every object (`meshOfObject`) and where each mesh's vertices are (`meshes`). `mode` says
what a mesh with no visible object gets: a command of 0 [[instances]] (`KeepSlot`), or none (`Compact`). Step 1's
frame, run:

```
std::vector<MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};   // triangle, quad, diamond: {firstVertex, vertexCount}
std::vector<uint32_t> meshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u};      // object i is of mesh i % 3
std::vector<uint32_t> visible = {6u, 1u, 0u, 4u};                 // the objects culling kept, in its order
GeneratedDraws d = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);
// d.commands: {3, 2, 0, 0}  {6, 2, 3, 2}  {6, 0, 9, 4}      each {vertexCount, instanceCount, firstVertex, firstInstance}
// d.instances: 6 0 1 4
GeneratedDraws c = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::Compact);
// c.commands: {3, 2, 0, 0}  {6, 2, 3, 2}       c.instances: 6 0 1 4
```

**The contract.** Every visible object is checked first: one whose number is at or past the size of `meshOfObject`, or
whose mesh is at or past the size of `meshes`, gives an empty `GeneratedDraws`. Otherwise one command per mesh, in the
order of `meshes`, as `{vertexCount, count, firstVertex, start}`, the start the exclusive prefix sum. `Compact` leaves
out a count of 0. The list is as long as the visible objects, each mesh's range holding its objects in the order given.

More cases, each a test's, on the tests' scene (Step 2's 64 objects):

| The call | Result | Why |
|---|---|---|
| the scene's 32 visible, `KeepSlot` | (3, 10, 0, 0), (6, 11, 3, 10), (6, 11, 9, 21); a list of 32 | Step 2's ranges |
| objects 0, 2, 3 (two triangles, a diamond), `KeepSlot` | the [[quad]]'s command (6, 0, 3, 2); the list 0 3 2 | an empty mesh keeps its command, at its start |
| the same, `Compact` | (3, 2, 0, 0), (6, 1, 9, 2); the same list | only the empty mesh's command goes |
| nothing visible, `KeepSlot` | three commands, each 0 [[instances]] from slot 0; an empty list | a frame with everything culled still draws |
| nothing visible, `Compact` | no command, an empty list | |
| objects 0 and 70 (of 64) | no command, an empty list | object 70 has no mesh |
| objects 0 and 5, object 5 of mesh 3 (of 3) | no command, an empty list | mesh 3 does not exist |

@byhand
Q: The cursor never [[moved]] on: each object written at its mesh's start. What is the trace's list?
A: 0 0 4 0. Objects 6 then 0 both go to slot 0, and 1 then 4 both to slot 2; slots 1 and 3 keep the 0 they were made with. A test fails ("8 generate: cursor not [[moved]]" in `renders/mutations.out`).
Q: The list made a copy of `visibleObjects`. What does the triangles' range hold?
A: Objects 6 and 1, so [[quad]] 1 is drawn as a triangle. The list 6 1 0 4 has the right objects, in the wrong ranges ("8 generate: placed in order of visibility").
Q: With `KeepSlot`, every empty mesh's command left out anyway. How many commands does the trace get?
A: Two, so command m is no longer mesh m. The test of objects 0, 2 and 3 expects three ("8 generate: compact always").
Q: The start set after the count is added, the inclusive sum. What are the trace's starts, and what does placing do?
A: 2, 4 and 4. The quads' cursor starts at slot 4 and writes slots 4 and 5 of a list of 4: past the end of the vector, the mistake Step 5 measured.

**Also required.** Check every visible object before counting any, both its number and its mesh. Check the mesh but not
the object's number, and object 70's mesh is read from past the end of `meshOfObject`: `TestEngine.bat 93 sanitize`
stops on that read ("8 generate: object [[id]] unchecked, sanitize"). In a normal build {os|what lies past the vector
decides: one run of `renders/mutations.py` failed a test, the next passed every one|GCC's `std::vector` stops the program at that read, as in Step 5: the test crashes, and the run ends there} ("8 generate: object [[id]]
unchecked, normal run").

**Write** `GenerateInstancedDraws`.

@details Need a reminder? Brace initialisation of a structure
`VkDrawIndirectCommand cmd{3u, 2u, 0u, 0u};` sets the members in the order the structure declares them:
`vertexCount`, `instanceCount`, `firstVertex`, `firstInstance`. `commands.push_back({...})` makes one the same way.
@end

@nudge
How many objects of each mesh are visible? How long must the list be?

@nudge
Where does each mesh's range start, given the counts of the meshes before it? Is a mesh's own count part of its start?

@nudge
After an object is placed at its mesh's next slot, where does that mesh's next object go? What must still hold the
starts when the commands are written?

@mine

@seen Six of the 15 pass: every test of the [[reference]].

## Step 9 · The check {think sim=9} `std::vector<std::string> ValidateGeneratedDraws(const GeneratedDraws& draws, const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes);`

`ValidateGeneratedDraws` checks draws against the inputs they were made from, with nothing to compare them with: so it
can check a GPU's draws for a scene no [[reference]] has seen. It returns one line of text for each problem, and nothing
for draws that are right. Step 8's draws, with the quads' range [[moved]] one slot early:

```
GeneratedDraws d = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);   // Step 8's: list 6 0 1 4
d.commands[1].firstInstance = 1u;   // the quads' range: slots 1 and 2, where it was 2 and 3
std::vector<std::string> lines = ValidateGeneratedDraws(d, visible, meshOf, meshes);
// lines[0]: "instance 1: in command 0's range and command 1's"
// lines[1]: "instance 1: object 0 is mesh 0's, in command 1's range"
// lines[2]: "instance 3: in no command's range"
```

Each slot has an owner, the first command whose range reaches it. Slot 1 already had command 0 when command 1 reached
it; its object, 0, is a triangle in the quads' range. No range reaches slot 3.

**The contract.** Command by command:

- its mesh, the first whose `firstVertex` and `vertexCount` are both the command's, else a "no mesh's" line and the
  next command;
- its range's end, `firstInstance + instanceCount` in 64 bits, past the list: a "past the list's" line and the next
  command;
- then each slot of the range: owned already (the overlap line, naming the first owner), and its object past the
  objects or of another mesh.

Then each run of slots no command owns, one line a run. Last, by object in increasing number: in the list but not visible, visible but not in the list, or in
the list more than once.

More cases, each a test's input:

| The draws | Lines | Why |
|---|---|---|
| the scene's, `KeepSlot` or `Compact` | none | right draws |
| the scene's commands with each `firstInstance` plus its count (10, 21, 32), the list as made | 21 lines "instance 10: object 10 is mesh 1's, in command 0's range" and the like; "command 2: [[instances]] 32 to 42, past the list's 32"; "[[instances]] 0 to 9: in no command's range"; "instance 20: in no command's range" | Step 3's commands; a run of empty slots is one line, a single slot says "instance" |
| objects 0, 1, 2; the diamond's `firstVertex` 8 | "command 2: 6 vertices from 8 are no mesh's"; "instance 2: in no command's range" | no mesh starts at 8; its range is not read |
| the same; the [[quad]]'s `vertexCount` 3 | "command 1: 3 vertices from 3 are no mesh's"; "instance 1: in no command's range" | half the [[quad]]: both numbers must match a mesh |
| objects 0, 1, 3, 4, `Compact`; slot 3 holds 70 | "instance 3: object 70, past the 64 objects"; "object 4: visible, not in the list"; "object 70: in the list, not visible" | an object past the objects is reported where it sits, then by object |
| the same; slot 1 holds 0 | "object 0: in the list 2 times"; "object 3: visible, not in the list" | each visible object once |
| objects 0, 1, 2; all three commands from slot 0 | "instance 0: in command 0's range and command 1's"; "instance 0: object 0 is mesh 0's, in command 1's range"; the same two for command 2; "[[instances]] 1 to 2: in no command's range" | the first owner stays named |

@byhand
Q: The mesh found by `firstVertex` alone. What does the half-[[quad]] row give?
A: No line at all: the [[quad]] matches by its first vertex, and its one slot holds a [[quad]]. A test fails ("9 validate: firstVertex only").
Q: Each later command made the slot's owner. What is the three-commands row's third line?
A: "instance 0: in command 1's range and command 2's", where the test expects command 0 ("9 validate: owner overwritten").
Q: The range's end added in 32 bits. What is the end of a range of 2 from slot 4294967295?
A: 1, which wraps round and looks inside a list of 32. In 64 bits it is 4294967297, past it. No test has numbers that large, so the 64 bits are checked only by reading ("9 validate: end in 32 bits (passes)").

**Also required.** The lines in the order of the contract, every word as the header's examples: the tests compare the
whole list returned. A range past the list of one slot says "instance", as a run of one empty slot does; no test has
it, so only the run in the Deeper box below shows it. Nothing is read past the list, whatever a command says.

**Write** `ValidateGeneratedDraws`.

@details Deeper: two ranges past the list that no test has
Three triangles' draws, the diamond's command changed, run on this lesson's code (`renders/zero.out`): 1 instance from
slot 3 of 3 gives "command 2: instance 3, past the list's 3"; 0 [[instances]] from slot 40 gives "command 2:
[[instances]] 40 to 39, past the list's 3". The second is stricter than the GPU needs, since 0 [[instances]] draw
nothing.
@end

@details Need a reminder? std::map, walked in order
`std::map<uint32_t, int64_t> times; ++times[7]; --times[3];` makes an entry the first time a key is used, starting at
0. A `for (const auto& [key, value] : times)` loop visits the keys in increasing order: 3 first, then 7.
@end

@nudge
Where does a command's range end? Can that sum pass 2^32 before it is compared?

@nudge
When a second command reaches a slot that already has an owner, which of the two should the line name, and should
the owner change?

@nudge
How can one pass over the owners find each run of slots that has none, and say it once?

@mine

@seen Ten of the 15 pass: the check's four tests too.

## Step 10 · The comparison {think sim=10} `std::vector<std::string> CompareGeneratedDraws(const GeneratedDraws& expected, const GeneratedDraws& actual);`

`CompareGeneratedDraws` compares a GPU's draws, `actual`, read back after the dispatch, with the [[reference]]'s,
`expected`, made from the same visible objects. It returns a line for each difference, and nothing when the GPU's
draws are the [[reference]]'s in every way the picture depends on: the order within a range is the GPU's to choose
(Step 2). Step 8's draws as the [[reference]], and a GPU's copy changed twice:

```
GeneratedDraws expected = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);   // list 6 0 1 4
GeneratedDraws actual = expected;                        // the GPU's, read back: the same, so far
std::swap(actual.instances[0], actual.instances[1]);     // actual's list: 0 6 1 4, the triangles the other way round
std::vector<std::string> none = CompareGeneratedDraws(expected, actual);   // none: empty
std::swap(actual.instances[1], actual.instances[2]);     // actual's list: 0 1 6 4, a triangle and a quad swapped
std::vector<std::string> lines = CompareGeneratedDraws(expected, actual);
// lines: "command 0: object 1 in the GPU's range, not the reference's"
//        "command 0: object 6 in the reference's range, not the GPU's"
//        "command 1: object 1 in the reference's range, not the GPU's"
//        "command 1: object 6 in the GPU's range, not the reference's"
```

**The contract.** A different number of commands is the first line; then each command both have: each of its four fields
that differs, the GPU's value first, and then its range is not read. Otherwise the [[reference]]'s range, its end in 64
bits, past the GPU's list or the [[reference]]'s: a line for each list it is past, the GPU's first, and the range is not
read. Otherwise, by object in increasing
number, one line for each time the GPU's range holds it more often than the [[reference]]'s, or less often.

More cases, each a test's, on the tests' scene:

| The GPU's draws | Lines | Why |
|---|---|---|
| two commands of three, command 1's `vertexCount` 3 | "the GPU wrote 2 commands, the [[reference]] 3"; "command 1: vertexCount 3, the [[reference]] 6" | the number first, then the two it has |
| Step 3's: each `firstInstance` plus its count, the list of 64 filled from those slots | "command 0: firstInstance 10, the [[reference]] 0" and the same for 21 and 32 | the ranges of differing commands are not read |
| the list cut to 30 | "command 2: [[instances]] 21 to 31, past the GPU's list of 30" | not read past a list |
| the [[reference]]'s list cut to 30 | the same, "past the [[reference]]'s list of 30" | |
| the list padded to 64 | none | the GPU's buffer has room past the ranges |
| object 12 three times in the triangles' range | object 12 "in the GPU's range" twice; objects 18 and 21 "in the [[reference]]'s range" | once for each time out of place |

@byhand
Q: Compared as one collection for the whole list, not range by range. What does the trace's second comparison give?
A: Nothing: 0 1 6 4 holds the same objects as 6 0 1 4, while object 1, a [[quad]], is drawn as a triangle. The test of objects 12 and 10 swapped fails ("10 compare: one set for all").
Q: Compared slot by slot. What does the trace's first comparison find?
A: A difference at slots 0 and 1, though a GPU may place a range's objects in any order. The test that reverses every range fails ("10 compare: element by element").
Q: One line per object, however many times it is out of place. How many lines for object 12 three times?
A: Three in all, one for object 12; the test expects four ("10 compare: once per object").
Q: Step 3's draws, with the range read even after a field differs. What more?
A: More lines, about the objects the two lists hold in the [[reference]]'s ranges, which are not where the GPU's commands read. The test expects only the three `firstInstance` lines ("10 compare: differing range read").

**Also required.** The lines in the order of the contract. The GPU's list may be longer than the [[reference]]'s: never
compare the two lengths.

**Write** `CompareGeneratedDraws`.

@details Need a reminder? Widening before adding
`uint32_t a = 4294967295u;` then `a + 2u` is made in 32 bits and wraps to 1. `uint64_t(a) + 2u` converts first, so the
sum is made in 64 bits: 4294967297.
@end

@nudge
Once a command's fields differ, what would reading its range add?

@nudge
Which list must the range fit in before a slot is read, the GPU's or the [[reference]]'s?

@nudge
A count per object, +1 for the GPU's range and −1 for the [[reference]]'s: what does a count of 0 mean, and what does 2?

@mine

@seen All 15 pass, the GPU test with them.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson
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
The [[reference]]'s draws validate cleanly, kept or compacted | the check finds nothing in right draws
The inclusive sum's draws: a range past the list, slots in no range, objects not drawn | the check finds Step 3's commands
A vertex range that is no mesh's is reported, and its command read no further | both of a mesh's vertex numbers are matched
Overlapping ranges, an object past the objects, and the list against the visible objects are reported | each slot's first owner, each object's [[id]], each object once
The same draws with each range in another order: no difference | the order within a range is not compared
Commands that differ are reported field by field, and so is their number | a differing command's range is not read
An object in another mesh's range is reported in both ranges, and once for each time it is out of place | ranges are compared one by one, by count
A range past either list is reported, not read | nothing is read past a list
On the GPU: the generator's draws agree with the [[reference]]; the inclusive sum's differ in every firstInstance | the comparison works on a real GPU's draws

**Done when** all 15 pass, and `TestEngine.bat 93 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

@details Deeper: what these tests catch
Of 36 small changes to the [[reference]] FRG's code for this lesson, {os|34|35} were seen by these tests. The script is
`renders/mutations.py`, run with {os|cl|GCC}, and its output `renders/mutations.out`. Each run has 19 tests: the 15 here and the
4 of TestCraft.cpp, linked into every run. {os|31|32} fail a test. The inclusive sum {os|fails some tests first (nine in this
run, four in the run before it, five in Step 5's), then ends the program with 0xC0000374, as in Step 5|stops the run at its first test, as in Step 5}. Two read past
the end of a vector. They are built as `sanitize` mode builds, which stops at the read: Step 8's object number left
unchecked (object 70 of 64), and Step 10's range read past a list cut to 30.

The same two built normally: {os|Step 10's fails its test, which got lines it did not expect from what lay past the list
(`renders/keep10.out`; those numbers change from run to run). Step 8's passed every test in this run and failed one
in the run before it (`renders/mutations-run1.out`, where its name still ended "(passes)"): what lies past the vector
decides. The other one|each crashes its test and stops the run, since GCC's `std::vector` checks the index itself. The only one} missed is a range's end added up in 32 bits (Step 9): no test has numbers that large.
@end

@box At work
A renderer that draws from the GPU keeps a CPU [[reference]] like this one beside it. Its tests read the GPU's draws
back and compare them, for scenes chosen to have empty meshes, full meshes and objects at every edge of the region.
At scale the phases split: many workgroups count, one sums, many place, each phase its own dispatch with a
barrier between, since a `barrier()` in a shader reaches only its own workgroup. The [[reference]] does not change.
@end

# Where this shows up next

- [Lesson 94](lesson:94) is render target management.
