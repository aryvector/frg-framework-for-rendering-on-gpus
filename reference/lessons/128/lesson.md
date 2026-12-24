lesson: 128
title: Hybrid pass orchestration
emoji: 🎼
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 127, about ten minutes. A colleague's inline branch draws the backdrop as an arrow's head. Before
you open a hint, say what a geometry index counts: the geometries of the whole scene, or of one bottom level.

@fixit 127a

# Before you start

@outcome
The barriers between the steps of a **hybrid frame**: an instance copy, a top-level build, and ray queries from a
fragment shader and a compute shader, frame after frame. What each step reads and writes, in which stage and with which
access. A **plan** that gives the readers after a write one barrier and makes every rewrite wait. A **check** that says,
one sentence each, every hazard a set of barriers leaves. Measured first, on the course's GPU with synchronization
validation on: two frames with the plan's barriers, then with three wrong ones and with none. Then `HybridFrame.cpp`, in
three steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A frame of steps, and what each touches {background}

**What it is for.** Lessons 125 and 126 built the top level once and then traced. A scene that [[moves]] rebuilds it
every frame. The frame copies its instance records into the instance buffer and builds the top level from them. Passes
in different stages then read the structure, here a fragment shader's ray query and a compute shader's. Each pair of
steps that touch one thing needs the right barrier between them, frame after frame.

**Where it sits.** The framework calls these steps `HybridStep`: `WriteInstances`, `BuildBlas`, `BuildTlas`,
`UpdateTlas` (a refit of the top level in place), `TraceFromFragment`, `TraceFromCompute` and `TraceFromPipeline` (a
ray tracing pipeline's trace). The enumerators and the tests say trace where this page says query, a shader's ray
query. What they touch is an `AsResource`: the instance buffer, the bottom levels, the top level. Two frames of four
steps:

@figure frame

The red bars are the barriers Step 9's plan gives, B1 to B5. Step 2 says why a barrier goes between two steps, and
Step 4 shows what happens without them.

**Short names.** A barrier names stages and accesses by synchronization2's flags ([Lesson 26](lesson:26), Step 3).
From here on they are written without `VK_PIPELINE_STAGE_2_` or `VK_ACCESS_2_` in front and `_BIT` or `_BIT_KHR` behind:
`ACCELERATION_STRUCTURE_BUILD` is `VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR`. In tables and traces,
`BUILD` is `ACCELERATION_STRUCTURE_BUILD`, and `AS_READ`, `AS_WRITE` are `ACCELERATION_STRUCTURE_READ`,
`ACCELERATION_STRUCTURE_WRITE`.

**One use of each kind.** Each step reads or writes each resource in one stage, with one access:

| A step | does what to which resource | stage | access | decided by |
|---|---|---|---|---|
| the copy, `vkCmdCopyBuffer` | writes the instance buffer | `TRANSFER` | `TRANSFER_WRITE` | the copy's stage (below) |
| a build | reads the instance buffer, a build input | `BUILD` | `SHADER_READ` | the specification |
| a build | reads or writes a structure | `BUILD` | `AS_READ` or `AS_WRITE` | the specification |
| a ray query | reads the top level | the stage of its shader: `FRAGMENT_SHADER`, `COMPUTE_SHADER`, `RAY_TRACING_SHADER` | `AS_READ` | the specification, and the layer in Step 4 |
| a build or a query | reads the bottom levels | as it reads the top level | `AS_READ` | the framework |

The instance buffer is a buffer the build reads, not a structure, so its access is `SHADER_READ`. The bottom levels
are the framework's choice. The specification only says they must be valid when the top level is used. So a rebuilt
bottom level must be finished before a top-level build or a query uses it, and the framework synchronises them as
structures. A copy runs at `COPY` ([Lesson 68](lesson:68#step-5), Step 5). The framework names `TRANSFER`: in Vulkan's
header `VK_PIPELINE_STAGE_2_TRANSFER_BIT` is the same bit as `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`, every transfer
command's stage, `COPY` among them. So the layer says `COPY` in Step 4 where the plan says `TRANSFER`, and Step 3's
run shows the wider name is enough.

@details Deeper: the specification's words (Vulkan-Docs 1.4.357)
- The build's input buffers, `VkAccelerationStructureGeometryInstancesDataKHR::data` among them, "must be synchronized
  with the VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR [[pipeline]] stage and an access type of
  VK_ACCESS_SHADER_READ_BIT".
- The build's source and destination structures: the same stage, and "VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR or
  VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, as appropriate".
- The top level "takes a [[reference]] to any bottom level acceleration structure referenced by its [[instances]]. Those
  bottom level acceleration structure objects must be valid when the top level acceleration structure is accessed".
- With the `rayQuery` feature enabled, a barrier's stages for `ACCELERATION_STRUCTURE_READ` may include "one of the
  `VK_PIPELINE_STAGE_*_SHADER_BIT` stages" (`VUID-VkMemoryBarrier2-dstAccessMask-03927`). Without it: "If
  dstAccessMask includes VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR, and the rayQuery feature is not enabled,
  dstStageMask must include VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR,
  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_COPY_BIT_KHR,
  or VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT" (`VUID-VkMemoryBarrier2-dstAccessMask-06256`). The course's GPU test
  enables the feature.
@end

## Step 2 · Three hazards, and one barrier for many readers {background}

Two steps that touch one resource, at least one of them writing, make a *hazard*. The copy writes the instance buffer
and the build reads it: the build must not start before the copy ends, and it must see what the copy wrote. A barrier
between the two steps answers in two halves ([Lesson 68](lesson:68#step-1), Step 1).

Its stage masks give an *execution dependency*: the work after the barrier waits for the work before it. The second
frame's build needs only that against the first frame's queries: they read the top level it rewrites, and must end
first.

Its access masks add a *memory dependency*: the work after the barrier also sees what the work before it wrote. A
query after a build needs both: it must wait, and it must see the built top level. The specification names three
kinds of hazard: "Write-after-read hazards can be solved with just an execution dependency, but read-after-write and
write-after-write hazards need appropriate memory dependencies to be included between them."

@figure hazards

So a write after a read needs the reader's stage in the barrier's source, and no access. A barrier counts only the
stages it names. A barrier from the build to `RAY_TRACING_SHADER`, as if every read of a structure were a ray tracing
[[pipeline]]'s, does not make the build's writes visible to a fragment shader's query (Step 4 measures it).

**One barrier for many readers.** A barrier orders the work of its source stages recorded before it against the work of
its destination stages recorded after it, however many steps later. So the fragment query and the compute query after
one build need one barrier, before the first of them, whose destination names both stages: B2 in Step 1's figure.

@details Deeper: earlier and later stages, and chains
For an execution dependency, a barrier also takes in the stages logically earlier on its source side, and later on its
destination side, in one [[pipeline]]'s order of stages. The five stages here belong to five different orders: the
transfer, the acceleration structure build, the graphics [[pipeline]]'s fragment shader, compute and ray tracing. So
those earlier or later stages are never another step's, and the framework names each stage. This is read from the
specification's order of stages, not run here.

Two barriers can also make one dependency: an *execution dependency chain*, when the first's destination stages and the
second's source stages meet. A build, a barrier to `FRAGMENT_SHADER`, then one from `FRAGMENT_SHADER` to
`COMPUTE_SHADER` orders the build before the compute query: the specification's rule, and no run here records a
chain. The plan never needs a chain for a read; the check counts one in a single case (Step 6).
@end

## Step 3 · Measured: two frames with the plan's barriers {background}

The program `renders/measure128.cpp` records Lesson 125's backdrop and arrow, the arrow at x 0.5 in the first frame and
x 0.1 in the second. Its shaders are in `renders/shaders`: `scene.vert` and `arrow.frag` are Lesson 125's, and
`backdrop.frag` is its `shader.frag` with four switches the program leaves unset, so the same shader. A compute pass,
the new `grid.comp`, asks one ray query for each of 32 by 32 points on the backdrop: is it in shadow? Both frames go in
one command buffer, eight steps, with Step 9's five barriers (the same five the answer's `PlanHybridBarriers` gives)
and the image barriers the drawing needs.

It runs with validation layer 1.4.357, synchronization validation on, and the setting the course's tests turn on beside
it, `syncval_shader_accesses_heuristic` (off unless asked for; Step 4 shows what the layer says without it).
`renders/make.py` builds and runs it. Everything it printed is in `renders/make.out` (its second line names the layer
and the device), and the layer's own words in `renders/words.out`, each case's under its title:

@terminal renders/make.out 1-6

@image 128-right.png The second frame, twice as large: the arrow and its shadow, from the second frame's top level.

1,115 of the backdrop's pixels are in shadow in the second frame. Of the grid's 1,024 points, 114 were in shadow in the
first frame and 122 in the second. The layer said nothing.

That the counts differ says only that the two frames' queries read different top levels. To see that each read its own,
the same two frames were recorded again with one instance in both: x 0.5 twice, then x 0.1 twice (case 6).

@terminal renders/make.out 32-35

Frame 1's grid is, point for point, the grid of x 0.5, and frame 2's the grid of x 0.1: each frame's queries read the
top level built from its own instance.

## Step 4 · Measured: three wrong barriers, and none {background}

The same two frames, with the plan changed one way at a time:

- the barriers to the queries naming `RAY_TRACING_SHADER` instead of `FRAGMENT_SHADER`;
- `SHADER_READ` instead of `ACCELERATION_STRUCTURE_READ` for the queries;
- the second build not waiting for the first frame's queries;
- no barriers at all.

@terminal renders/make.out 7-31

@image 128-none.png No barriers at all: the same second frame.

Every frame came out as the plan's, to the pixel and the grid point. Layer 1.4.357, with the setting on, reported each
of the four mistakes at the command that suffered from it:

- **`RAY_TRACING_SHADER` for the queries**: a read after a write at the fragment pass's draw, `vkCmdDrawIndexed`, two
  errors. The layer said "The current synchronization allows VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR accesses
  at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, but to prevent this hazard,
  it must allow these accesses at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT."
- **`SHADER_READ` for the queries**: the same read after a write at the draw and at the compute pass's `vkCmdDispatch`,
  four errors. At the draw: "The current synchronization allows VK_ACCESS_2_SHADER_READ_BIT accesses at
  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, but to prevent this hazard, it must
  allow VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR accesses at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT."
- **The second build not waiting**: one error, a write after a read at the second build. The layer said "No sufficient
  synchronization is present to ensure that a write (VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR) at
  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR does not conflict with a prior read
  (VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR) at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT." Its hint was "An
  execution dependency is sufficient to prevent this hazard.", as Step 2 said. It names the fragment query, and not
  the compute query.
- **No barriers at all**: eight errors of five kinds, at the builds, the draws, the dispatches and the second copy.

The whole messages are in `renders/words.out`; the handles in them are the layer's numbers for this program's objects.
The program's messenger answers `VK_FALSE`, so every reported command was still recorded, and that is how the frames
were drawn; the course's tests answer `VK_TRUE`, which asks the layer to stop the reported call. The course's GPU is
llvmpipe, a CPU pretending to be a GPU. A GPU that overlaps a build with the work around it may draw a wrong frame from
the same commands; that cannot be tested here, which has no such GPU.

The same four sets once more, with `syncval_shader_accesses_heuristic` left at the layer's default, off (the last four
cases, the same messenger):

@terminal renders/make.out 36-54

Of the three wrong sets the layer said nothing. With no barriers it found four errors, at the builds and the second
copy, and none at a draw or a dispatch, where the queries read. Without the setting, layer 1.4.357 reported no hazard
of a shader's ray query here: that is why the course's tests turn it on.

## Step 5 · Measured: what the check says of the same five {background}

Step 10's check, `ValidateHybridBarriers`, given the same eight steps and each of the five sets of barriers.
`renders/plans.out` holds the run with the course's own `HybridFrame.cpp`:

@terminal renders/plans.out 1-25

The plan: nothing to say. `RAY_TRACING_SHADER`: both fragment queries, with no barrier naming their stage; the compute
queries are still covered. `SHADER_READ`: all four queries, which have the stages and not the access. The second build
not waiting: once for each query before it.

@terminal renders/plans.out 26-48

With no barriers: eleven hazards, each sentence naming both steps. For the same frames the layer gave eight errors
(Step 4), each at the command that comes second. For the second build not waiting, the check names both queries,
where the layer named the fragment query only.

## Step 6 · What the framework decides {background}

Steps 8, 9 and 10 write the scopes, the plan and the check. One choice is the framework's. The check counts a hazard
as covered only by one barrier between its two steps, never by a chain of two (Step 2's Deeper box). So it is stricter
than the specification. A build, a barrier from it to `FRAGMENT_SHADER` before a fragment query, then one from
`FRAGMENT_SHADER` to `COMPUTE_SHADER` before a compute query: the check says "step 2 (TraceFromCompute) reads the top
level after step 0 (BuildTlas), but no barrier between them waits for ACCELERATION_STRUCTURE_BUILD". The one chain the
check counts is a write's. A reader before a write is not checked again at the next write, since the write between
them waited for the reader and the next write waits for that write.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/HybridFrame.cpp` (new) | the scopes; the plan; the check | 8 to 10 |

`HybridFrame.hpp` is given, in `frg/include/RayTracing/`, with:

- `HybridStep`;
- `AsResource`;
- `SyncScope` (a stage and an access);
- `HybridBarrier` (the step it is recorded before, `beforeStep`, and a `SyncScope` for each side, `src` and `dst`);
- the sentences of Step 10.

Everything is in `FRG::RayTracing`. The new file starts with the module's `Pch.hpp` (the standard library), then
`RayTracing/HybridFrame.hpp`; its functions go inside `namespace FRG::RayTracing { ... }`, and its small [[helpers]]
in an unnamed namespace inside that one. It needs no `using namespace` line. Run `TestEngine.bat 128` before writing anything. No test passes; 19 wait:

@terminal sim/step-0.txt 4-45

# Part 3 · Build it

## Step 8 · The scopes {think sim=8} `SyncScope ReadScope(HybridStep step, AsResource resource) noexcept;   SyncScope WriteScope(HybridStep step, AsResource resource) noexcept;`

`ReadScope` says how a step reads a resource and `WriteScope` how it writes it: Step 1's table, written as code. Steps
9 and 10 build everything on them:

```
SyncScope a = ReadScope(HybridStep::BuildTlas, AsResource::Instances);        // a: BUILD, SHADER_READ
SyncScope b = ReadScope(HybridStep::BuildTlas, AsResource::Blas);             // b: BUILD, AS_READ
SyncScope c = ReadScope(HybridStep::TraceFromFragment, AsResource::Tlas);     // c: FRAGMENT_SHADER, AS_READ
SyncScope d = WriteScope(HybridStep::WriteInstances, AsResource::Instances);  // d: TRANSFER, TRANSFER_WRITE
SyncScope e = WriteScope(HybridStep::TraceFromFragment, AsResource::Tlas);    // e: stage 0, access 0
```

**The contract.** Each pair gets the stage and access of Step 1's table: R for a read, W for a write in the figure. A
pair the step does not read, or does not write, gets an empty scope: stage 0 and access 0, which Steps 9 and 10 skip.

@figure scopes

A trace's three steps differ only in the stage. `UpdateTlas` refits the top level in place, so it reads what it
rewrites.

@byhand
Q: Which resources does `UpdateTlas` read, and with what? Which does it write?
A: All three: the instance buffer with `BUILD`, `SHADER_READ`, and both levels with `BUILD`, `AS_READ`. It writes the top level only, `BUILD`, `AS_WRITE`.
Q: A version gives `TraceFromFragment` the compute stage. Step 9's plan follows the scopes. What does B2's destination name for Step 3's frames, and which test fails?
A: `COMPUTE_SHADER` alone, and B5's the same: the fragment query is in no barrier's destination. Step 10's check says nothing of this plan, since it reads the same wrong scope; the test "A trace reads in the stage of the shader that runs it" fails. Step 4's first wrong set is the same kind of mistake with `RAY_TRACING_SHADER`; the layer's words for this plan were not measured.

**Also required.** Both are `noexcept`, as the header declares them: a definition must say what its declaration says.
MSVC 19.51 refuses a `ReadScope` without it: "error C2382: 'FRG::RayTracing::ReadScope': redefinition; different
exception specifications". No test checks that `UpdateTlas` reads the bottom levels (By hand 1): checked only by
reading.

**Write** `ReadScope` and `WriteScope` in the new `HybridFrame.cpp`.

@details Need a reminder? Cases that share code
In a `switch`, cases written one under another with nothing between them share the code after the last one:
`case A: case B: return x;` returns `x` for both. `default:` takes every value no case names.
@end

@nudge
The three trace steps differ in one thing. Where can that one thing live, so it is written once?

@nudge
Most pairs are blanks in the figure. What does one `return` give for all of them?

@mine

@seen Four: the tests of the scopes.

## Step 9 · The plan {think sim=9} `std::vector<HybridBarrier> PlanHybridBarriers(const std::vector<HybridStep>& steps);`

`PlanHybridBarriers` takes a frame's steps in submission order and returns the barriers that make it safe, each recorded
just before its `beforeStep`. A frame of a copy, a bottom-level build, a top-level build and a fragment query:

```
std::vector<HybridStep> frame = {HybridStep::WriteInstances, HybridStep::BuildBlas, HybridStep::BuildTlas,
                                 HybridStep::TraceFromFragment};
std::vector<HybridBarrier> plan = PlanHybridBarriers(frame);
// plan: 2 barriers
// plan[0]: beforeStep 2; src TRANSFER|BUILD, TRANSFER_WRITE|AS_WRITE; dst BUILD, SHADER_READ|AS_READ
// plan[1]: beforeStep 3; src BUILD, AS_WRITE; dst FRAGMENT_SHADER, AS_READ
```

The build reads two things written before it, so `plan[0]` carries both writes. The copy and both builds are first
writes of their resource: nothing came before them to wait for.

**The contract.** A read after a resource's last write joins the latest barrier since that write, up to its own step,
or gets one before its step. A write after reads or a write gets the barrier before its step, which waits for them. At
most one barrier before a step, in step order; a frame with no hazard gets none.

More frames:

| Frame | Barriers | Why |
|---|---|---|
| `BuildTlas`, `TraceFromFragment`, `TraceFromCompute` | one, before step 1: `BUILD`, `AS_WRITE` to `FRAGMENT_SHADER\|COMPUTE_SHADER`, `AS_READ` | the compute query joins the barrier the fragment query made |
| `BuildTlas`, `TraceFromCompute`, `TraceFromCompute` | one, before step 1 | the second query joins it too |
| `BuildTlas`, `TraceFromPipeline`, `UpdateTlas` | before step 1: `BUILD`, `AS_WRITE` to `RAY_TRACING_SHADER\|BUILD`, `AS_READ`; before step 2: `RAY_TRACING_SHADER\|BUILD`, `AS_WRITE` to `BUILD`, `AS_WRITE` | the update's read of the top level joins the first barrier; its write waits for the query and the build |
| Step 3's two frames | five, before steps 1, 2, 4, 5 and 6 | B1 to B5 of Step 1's figure |

A step's reads are planned before its writes, so the update's read joins the barrier since the build, as every other
read does. The other order would also give a safe plan, but another one, and the tests pin this one. The resources are
looked at top level first, then the bottom levels, then the instance buffer.

@byhand
Q: A version makes a new barrier for every reader, never looking for one since the write. How many barriers does it give the table's first frame?
A: Two, before step 1 and before step 2. "Readers in several stages share one barrier" fails.
Q: A version looks at the instance buffer first, then the bottom levels, then the top level. What is `plan[0]`'s destination stage in the trace?
A: `BUILD|FRAGMENT_SHADER`. The query's bottom-level read comes first; the latest barrier since `BuildBlas` wrote them is `plan[0]`, so it widens that one. Its top-level read then makes `plan[1]`.
Q: Three builds of the top level, a fragment query after the first and a compute query after the second. What does the barrier before the third build wait for? And in a version that keeps the readers after a write?
A: `BUILD|COMPUTE_SHADER`: the second build already waited for the fragment query. The version waits for `BUILD|FRAGMENT_SHADER|COMPUTE_SHADER`, and "Readers before an earlier write are not waited for again" fails.

**Also required.** Each hazard adds its two sides to its barrier: the source gains the earlier step's stage and access
(a reader's stage only), the destination the later step's. The walk keeps, for each resource, its last write (the step
and the scope) and the stages read since.
After a step, a write makes it the last write and forgets the readers; a read only adds its stage; an update, which
does both, counts as the write.

**Write** `PlanHybridBarriers`.

@details Need a reminder? A reference into a std::vector
`T& x = v.back();` names the last element in place. A later `push_back` may move every element to new memory, and `x`
then names memory that is gone. Use such a reference at once, before the vector grows.
@end

@nudge
For each resource, what must the walk remember from the steps before?

@nudge
A read looks for a barrier to join. Recorded after which step, and up to which?

@nudge
An update reads and writes the top level. Which one does the history keep?

@mine

@seen 10 of 19 pass: the 4 scope tests, 5 of the plan's, and the GPU test. That one checks your plan with a check of
its own, not Step 10's, records two frames of {copy, build, compute query} with synchronization validation on, and
records nothing if a barrier is missing or wrong. "Every planned frame validates" and "Readers before an earlier write
are not waited for again" check your plan too, but call Step 10's check, so they wait for Step 10.

## Step 10 · The check {think sim=10} `std::vector<std::string> ValidateHybridBarriers(const std::vector<HybridStep>& steps, const std::vector<HybridBarrier>& barriers);`

`ValidateHybridBarriers` takes a frame's steps and any set of barriers, and returns one sentence for each hazard the
barriers leave uncovered. An empty list means the barriers are enough:

```
std::vector<HybridStep> steps = {HybridStep::BuildTlas, HybridStep::TraceFromFragment};
std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);   // plan: 1 barrier, before step 1: BUILD, AS_WRITE to FRAGMENT_SHADER, AS_READ
std::vector<std::string> said = ValidateHybridBarriers(steps, plan);   // said: empty: the plan covers the one hazard
said = ValidateHybridBarriers(steps, {});
// said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas), with no barrier between them"
plan[0].dst.stage = VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;   // plan[0]: BUILD, AS_WRITE to RAY_TRACING_SHADER, AS_READ
said = ValidateHybridBarriers(steps, plan);
// said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, which
//        no barrier between them names"
plan[0].dst.stage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
plan[0].dst.access = VK_ACCESS_2_SHADER_READ_BIT;                      // plan[0]: BUILD, AS_WRITE to FRAGMENT_SHADER, SHADER_READ
said = ValidateHybridBarriers(steps, plan);
// said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): the barrier has the stages but not
//        the access, ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ"
```

**The contract.** The hazards are Step 9's: each read after its resource's last write; each write after every reader
since the last write (stages only), then after the last write. A hazard from step a to step b is covered by one barrier
with a < `beforeStep` ≤ b whose source stages include the first side's stage and destination stages the second's.
Except for a write after a read, the same goes for the accesses. Otherwise one sentence, in step order, a step's reads
before its rewrites.

"Include" means every bit, and more may be there: B2 names two stages and covers each query. Each sentence starts
`step B (Name) reads the R after step A (Name)`, `rewrites` for a write: the step's number and enumerator name, R one of
`instance buffer`, `bottom levels`, `top level`. It ends in one of four ways:

| The barriers between a and b | The sentence ends |
|---|---|
| none | `, with no barrier between them` |
| some, none with both stages, none whose destination names the second side's stage | `: it runs in S, which no barrier between them names`, S the second side's stage |
| some, none with both stages, one whose destination names the second side's stage | `, but no barrier between them waits for S`, S the first side's stage |
| one with both stages, without the accesses | `: the barrier has the stages but not the access, A to B`, the first side's access, then the second's |

More cases:

| Steps | Barriers | Sentences |
|---|---|---|
| `BuildTlas`, `TraceFromPipeline`, `UpdateTlas` | before 1: `BUILD`, `AS_WRITE` to `RAY_TRACING_SHADER\|BUILD`, `AS_READ`; before 2: `BUILD`, `AS_WRITE` to `BUILD`, `AS_WRITE` | "step 2 (UpdateTlas) rewrites the top level after step 1 (TraceFromPipeline), but no barrier between them waits for RAY_TRACING_SHADER" |
| `WriteInstances`, `WriteInstances` | before 1: `TRANSFER`, no access, to `TRANSFER`, no access | "step 1 (WriteInstances) rewrites the instance buffer after step 0 (WriteInstances): the barrier has the stages but not the access, TRANSFER_WRITE to TRANSFER_WRITE" |
| `WriteInstances`, `BuildTlas` | before 1: `TRANSFER`, `TRANSFER_WRITE` to `BUILD`, `AS_READ` | "step 1 (BuildTlas) reads the instance buffer after step 0 (WriteInstances): the barrier has the stages but not the access, TRANSFER_WRITE to SHADER_READ" |
| `BuildTlas`, `TraceFromCompute` | before 1: `BUILD`, `AS_READ` to `COMPUTE_SHADER`, `AS_READ` | the access sentence, "ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ": the source's access is wrong |
| three builds of the top level, a fragment query after the first, a compute query after the second | none | six; the last two: the third build after the compute query, then after the second build. Not a seventh for the fragment query |
| Step 3's two frames | none | eleven (Step 5): step 4's rewrite after its reader at step 1 comes before its rewrite after the write at step 0; step 5's read of the instance buffer comes before its three rewrites of the top level |

@byhand
Q: In the trace, the plan's barrier is recorded before step 0 instead of step 1. What does the check say? And recorded before step 2?
A: Both times "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas), with no barrier between them". Before step 0 it orders nothing of the build's work; before step 2 it comes after the query.
Q: A version's mask test asks for the same bits exactly. What does it say of the plan for `BuildTlas`, `TraceFromFragment`, `TraceFromCompute`?
A: Two sentences, "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, which no barrier between them names", and the same for step 2 with `COMPUTE_SHADER`. The shared barrier names both stages, so it equals neither.

**Also required.** Step 9's plan and this check agree: the test "Every planned frame validates" plans and checks three
hundred random frames of one to nine steps, and wants no sentence. A stage or access is named by its short name, as
the sentences above show. Several bits are joined with `|`, and none is `none`. But no sentence names a mask of more
than one bit, so that is checked only by reading it. So is the order of the resources within one step: a step writes
one resource, and no test has a step with two read hazards on different resources. So is the resource word
`bottom levels`: no test's sentence names it.

**Write** `ValidateHybridBarriers`, with its small [[helpers]] (a step's name, a resource's name, a mask's names) in the
unnamed namespace.

@details Need a reminder? A lambda that captures by reference
`auto add = [&](int k) { total += k; };` writes a small function inside another. `[&]` lets its body use, and change,
the enclosing function's variables, here `total`, as they are at each call.
@end

@nudge
A hazard has two steps, a and b. Which barriers lie between them, counted by `beforeStep`?

@nudge
No barrier covered. What must you have noted on the way through the barriers to choose the ending?

@nudge
For a write after a read, the check needs each reader's step, not only its stage. What does the history keep instead
of Step 9's stages?

@mine

@seen Under the count the framework's log has three `WARNING` lines from the Memory module, "an allocation of 36 bytes
is larger than a block (1): it gets a block of its own", then 12 bytes and 64 bytes. They are expected. The GPU test
makes its own small buffers (the triangle's vertices and indices, one instance record) in an allocator whose blocks
are 1 byte, so that each gets a block of its own.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 128
TestEngine.bat 128 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
A build writes its structure in the build stage | build writes
A build reads its [[instances]] as SHADER_READ, not as a structure | build reads
A trace reads in the stage of the shader that runs it | a query's stage
Steps that do not touch a resource have empty scopes | empty scopes
A frame gets a barrier before the top-level build and one before the trace | one frame
Readers in several stages share one barrier | readers share
Reads after reads need nothing | reads after reads
An update waits for the traces before it | an update waits
Every planned frame validates | plan and check agree
A missing barrier is reported | no barrier
A barrier for the ray tracing stage does not cover a fragment shader's query | the wrong stage
The right stage without the right access is reported | the access
An update that does not wait for the trace before it is reported | no wait
Instance data synchronised as a structure is reported | the [[instances]]' access
A barrier counts only between the two steps | between
Readers before an earlier write are not waited for again | readers forgotten
Two frames: every problem said, in step order | every problem
The two frames' plan: five barriers, the traces sharing one | Step 3's plan
Two frames recorded with the plan's barriers trace each frame's own [[instances]] | traced

**Done when** all 19 pass, and `TestEngine.bat 128 upto` passes too. The last test needs a GPU with ray queries and
the validation layer; elsewhere it is skipped, and says why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 46 small changes to the [[reference]] engine's code for this lesson, each breaking one rule
of one step, and `renders/mutations.out` says which test caught each. The run counts 23 tests: these 19 and the 4
every run includes. 45 changes were caught. The one left, a `ReadScope` defined without `noexcept`, {os|does not build:
cl's error C2382 holds that rule (Step 8).|passes every test:
GCC builds it with a warning (clang refuses it).}
@end

@box At work
A renderer records its frame as passes and lets a frame graph place the barriers. Each pass declares what it reads and
writes, in which stage. The graph plans them as this lesson does, often with one barrier for many readers.
Synchronization validation, run in testing, judges a frame once it is recorded; the plan's own check says each hazard,
with both steps, before anything is recorded.
@end

# Where this shows up next

- [Lesson 129](lesson:129) is traced shadow integration.
