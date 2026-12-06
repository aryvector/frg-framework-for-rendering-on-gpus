lesson: 128
title: Hybrid pass orchestration
emoji: 🎼
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 127, about ten minutes. A colleague's inline branch draws the backdrop as an arrow's head. Before
you open a hint, say what a geometry index counts: the geometries of the whole scene, or of one bottom level.

@fixit 127a

# Before you start

@outcome
The barriers between the steps of a **hybrid frame**: an instance copy, a top-level build, and ray queries from a
fragment shader and a compute shader, frame after frame. What each step reads and writes, in which stage and with which
access; a **plan** that gives the readers after a write one barrier and makes every rewrite wait; and a **check** that
says, one sentence each, every hazard a set of barriers leaves. Measured first, on the course's GPU with synchronization
validation on: two frames with the plan's barriers, then with three wrong ones and with none. Then `HybridFrame.cpp`, in
three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A frame of steps, and what each touches {background}

Lessons 125 and 126 built the top level once and then traced. A scene that [[moves]] rebuilds it every frame: the frame
copies its instance records into the instance buffer, builds the top level from them, then reads the structure from
passes in different stages, here a fragment shader's ray query and a compute shader's. The framework calls these steps
`HybridStep` (`WriteInstances`, `BuildBlas`, `BuildTlas`, `UpdateTlas`, `TraceFromFragment`, `TraceFromCompute`,
`TraceFromPipeline`) and what they touch `AsResource`: the instance buffer, the bottom levels, the top level.

Each step reads or writes each resource in one stage, with one access, and the specification says which (its words
here and in Step 2 as in Vulkan-Docs 1.4.357):

- The build's input buffers, `VkAccelerationStructureGeometryInstancesDataKHR::data` among them, "must be synchronized
  with the VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR [[pipeline]] stage and an access type of
  VK_ACCESS_SHADER_READ_BIT". The instance buffer is a buffer the build reads, not a structure.
- The build's source and destination structures: the same stage, and "VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR or
  VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, as appropriate".
- A ray query reads the top level with `ACCELERATION_STRUCTURE_READ`, in the stage of the shader that asks it: the
  layer's own words in Step 4 ask for that access "at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT" for a fragment shader's
  query. With the
  `rayQuery` feature enabled, a barrier's stages for that access may include "one of the
  `VK_PIPELINE_STAGE_*_SHADER_BIT` stages" (`VUID-VkMemoryBarrier2-dstAccessMask-03927`); without it, they must include
  the ray tracing stage, a build or copy stage, or all commands: "If dstAccessMask includes
  VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR, and the rayQuery feature is not enabled, dstStageMask must include
  VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_COPY_BIT_KHR, or VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT"
  (`VUID-VkMemoryBarrier2-dstAccessMask-06256`, in the words of the 1.4.357 registry; the 1.3.275 registry worded it
  "must not include any of the `VK_PIPELINE_STAGE_*_SHADER_BIT` stages except
  VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR").
- The bottom levels a top level's [[instances]] name are the framework's choice. The specification says only that the top
  level "takes a reference to any bottom level acceleration structure referenced by its [[instances]]. Those bottom level
  acceleration structure objects must be valid when the top level acceleration structure is accessed". A top-level
  build and a query both use them, so a rebuilt bottom level must be finished first, and the framework synchronises
  them as structures: `ACCELERATION_STRUCTURE_READ`, in the build's stage or the querying shader's.
- The copy, `vkCmdCopyBuffer`, writes with `TRANSFER_WRITE` in the `COPY` stage (Lesson 68, Step 5: the stage of
  "all copy commands"). The framework names `TRANSFER` for it: in Vulkan's header `VK_PIPELINE_STAGE_2_TRANSFER_BIT` is
  the same bit as `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`, every transfer command's stage, `COPY` among them. So the
  layer's words in Step 4 say `COPY` where the plan says `TRANSFER`, and Step 3's run shows the wider name is enough.

@figure frame

The red bars are the barriers Step 9's plan gives for these eight steps, B1 to B5; Steps 2 to 5 say why each is there,
and what happens without it.

## Step 2 · Three hazards, and one barrier for many readers {background}

[Lesson 68](lesson:68#step-1), Step 1: a barrier's stage masks order the work (an *execution dependency*), and its
access masks make what was written visible to the work after (a *memory dependency*). Two steps that touch one
resource, at least one of them writing, need a barrier between them. The specification names
three kinds: "Write-after-read hazards can be solved with just an execution dependency, but read-after-write and
write-after-write hazards need appropriate memory dependencies to be included between them."

@figure hazards

A barrier names stages and accesses on each side, and only what it names counts: "only the stages the application
specifies are considered part of each access scope". So a barrier from the build to `RAY_TRACING_SHADER`, as if every read of a
structure were a ray tracing [[pipeline]]'s, does not make the build's writes visible to a fragment shader's query. For an
execution dependency a barrier also takes in the stages logically earlier, on its source side, or later, on its
destination side, in the same [[pipeline]]'s order of stages. The five stages these steps use are in five different orders:
the transfer [[pipeline]]'s, the acceleration structure build's, the graphics [[pipeline]]'s (the fragment shader), the compute
[[pipeline]]'s and the ray tracing [[pipeline]]'s. So the earlier or later stages a barrier takes in are never another step's,
and the framework asks for each stage by its name.

A barrier orders the work of its source stages recorded before it against the work of its destination stages recorded
after it, however many steps later. So the fragment query and the compute query after one build need one barrier,
before the first of them, whose destination names both stages; the second barrier the frame would otherwise get is not
needed.

Two barriers can also make one dependency between them: the specification's *execution dependency chain*, which
exists when the second scope of the first barrier and the first scope of the second have stages in common, that is when
the first's destination stages and the second's source stages meet. A build, then a barrier to `FRAGMENT_SHADER`, then
one from `FRAGMENT_SHADER` to `COMPUTE_SHADER`, orders the build before the compute query. The plan below never needs
a chain for a read, and the check counts one in a single case, which Step 6 names.

## Step 3 · Measured: two frames with the plan's barriers {background}

Lesson 125's backdrop and arrow (in `renders/shaders`: its `scene.vert` and `arrow.frag` as they are, and
`backdrop.frag`, which is its `shader.frag` with three switches this program leaves off), the arrow at x 0.5 in the
first frame and x 0.1 in the second; a compute pass, the new `grid.comp`, asking one ray query for each of 32 by 32 points on the backdrop whether it is in
shadow. Both frames in one command buffer, eight steps, with the barriers the plan of Step 9 gives for
them (written out in `renders/measure128.cpp`, and compared with what the answer's `PlanHybridBarriers` returns: the
same five), and the image barriers the drawing needs; validation layer 1.4.357 with synchronization validation on, and with
the setting the course's tests turn on beside it, `syncval_shader_accesses_heuristic` (off unless asked for; Step 4
shows what the layer says without it). The program is `renders/measure128.cpp`, run by `renders/make.sh`; everything it
printed is in `renders/make.out` (its second line names the layer and the device it ran on), and the layer's own words
in `renders/words.out`, each case's under its title:

@terminal renders/make.out 1-6

@image 128-right.png The second frame, twice as large: the arrow and its shadow, from the second frame's top level.

1,115 of the backdrop's pixels are in shadow in the second frame. Of the grid's 1,024 points, 114 were in shadow in the
first frame and 122 in the second. The layer said nothing.

That the counts differ says only that the two frames' queries read different top levels. To see that each read its own,
the same two frames were recorded again, with one instance in both: x 0.5 twice, then x 0.1 twice (case 6 of the
same program):

@terminal renders/make.out 32-35

Frame 1's grid is, point for point, the grid of x 0.5, and frame 2's the grid of x 0.1: each frame's queries read the
top level built from its own instance.

## Step 4 · Measured: three wrong barriers, and none {background}

The same two frames, with the plan changed one way at a time: the barriers to the queries naming `RAY_TRACING_SHADER`
instead of `FRAGMENT_SHADER`; `SHADER_READ` instead of `ACCELERATION_STRUCTURE_READ` for the queries; the second build
not waiting for the first frame's queries; and no barriers at all.

@terminal renders/make.out 7-31

@image 128-none.png No barriers at all: the same second frame.

Every frame came out as the plan's, to the pixel and the grid point. The layer, 1.4.357, with the setting on, reported
every one of the four mistakes, at the command that suffered from it:

- **The barriers to `RAY_TRACING_SHADER`**: a read after a write at the fragment pass's draw, `vkCmdDrawIndexed`, two
  errors in all. In its words: "Shader stage VK_SHADER_STAGE_FRAGMENT_BIT traces rays against
  VkAccelerationStructureKHR ..., which was previously written by vkCmdBuildAccelerationStructuresKHR", and "The
  current synchronization allows VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR accesses at
  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, but to prevent this hazard, it
  must allow these accesses at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT." (The handles it names are left out here: they
  are the layer's numbers for this program's objects, and say nothing about yours.)
- **`SHADER_READ` for the queries**: the same read after a write at the draw and at the compute pass's `vkCmdDispatch`,
  four errors; at the draw: "The current synchronization allows VK_ACCESS_2_SHADER_READ_BIT accesses at
  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, but to prevent this hazard, it must
  allow VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR accesses at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT."
- **The second build not waiting**: one error, a write after a read at the second build: "vkCmdBuildAccelerationStructuresKHR
  writes to VkBuffer ..., which was previously read by vkCmdDrawIndexed", with the hint "An execution dependency is
  sufficient to prevent this hazard", as Step 2 said of a write after a read. It names the fragment pass's read, and not
  the compute pass's read before the same build.
- **No barriers at all**: eight errors of five kinds, at the builds, the draws, the dispatches and the second copy,
  which writes the instance buffer "previously read by vkCmdBuildAccelerationStructuresKHR".

So here the picture shows none of these mistakes, and the layer shows each, one command at a time. The program's
messenger answers `VK_FALSE`, so every reported command was still recorded, and that is how the frames above were
drawn; the course's tests answer `VK_TRUE`, which the validation layer takes as a request to stop the reported call.
The course's GPU is llvmpipe (`make.out`'s second line), a CPU pretending to be a
GPU; a GPU that overlaps a build with the work around it may draw a wrong frame from the same commands. That was not
tested here: the course has no such GPU.

The same four sets once more, with `syncval_shader_accesses_heuristic` left at the layer's default, off (the last four
cases of the same program, the same messenger):

@terminal renders/make.out 36-54

Of the three wrong sets the layer said nothing, for the same frames. With no barriers at all it found four errors, at
the builds and the second copy, and none at a draw or a dispatch, where the shaders' queries read. So without the
setting, layer 1.4.357 reported no hazard of a shader's ray query here: that is why the course's tests turn it on.

## Step 5 · Measured: what the check says of the same five {background}

What the check of Step 10, `ValidateHybridBarriers`, says when given the same eight steps and each of the five sets of
barriers (`renders/plans.cpp`, run with my answer to Steps 9 and 10, its output in `renders/plans.out`; your own check
should print the same):

@terminal renders/plans.out 1-25

@figure check

The plan: nothing to say. The barriers to `RAY_TRACING_SHADER`: both fragment queries, with no barrier naming their
stage; the compute queries are still covered. `SHADER_READ` for the queries: all four, with the stages and not the
access. The second build not waiting: once for each query before it.

@terminal renders/plans.out 26-48

With no barriers: eleven hazards, every read after a write and every rewrite in the two frames, each sentence naming
both steps. For the same frames layer 1.4.357 gave eight errors (Step 4), each at the command that comes second; and
for the second build not waiting, the check names both queries before it, where the layer named the fragment pass's
read only.

## Step 6 · What the framework decides {background}

- **The scopes**: each step's read and write of each resource, from Step 1's rules; an empty scope where a step does
  not touch a resource.
- **The plan**: the steps in order. A read after a resource's last write joins the latest barrier recorded since that
  write, or gets one before its own step: source the write's stage and access, destination the read's. A write waits
  for the reads since the last write, their stages, and for that write, its stage and access, in the barrier before
  its own step. At most one barrier before a step.
- **The check**: every hazard in the steps: each read after the resource's last write; each write after every read
  since that write, and after the write. A hazard from step a to step b is covered when one barrier, recorded after a
  and before b or at b, names both sides' stages and, but for a write after a read, both accesses. That is stricter
  than the specification, which also lets a chain of barriers cover a hazard; the one chain the check counts is a
  write's: a reader before a write is not checked again at the next write, since the write between them waited for the
  reader and the next write waits for that write. One sentence a hazard, in step order, with one of four endings.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/HybridFrame.cpp` (new) | the scopes; the plan; the check | 8 to 10 |

`HybridFrame.hpp` is given, with `HybridStep`, `AsResource`, `SyncScope`, `HybridBarrier` and the sentences
`ValidateHybridBarriers` gives. It is in `frg/include/RayTracing/`, and declares everything in the RayTracing module's
namespace, `FRG::RayTracing`. The new file starts as every file of the module does, with the module's `Pch.hpp` (the
standard library), then its own header, `RayTracing/HybridFrame.hpp`. Its functions go inside
`namespace FRG::RayTracing { ... }`, and its small helper functions in an unnamed namespace inside that one. It needs no
`using namespace` line: everything it uses is in its own module, the standard library or Vulkan's header. Run `TestEngine.bat 128` (Linux: `./TestEngine.sh 128`) before writing anything. No test
passes; 19 wait:

@terminal sim/step-0.txt 3-44

# Part 3 · Build it

## Step 8 · The scopes {think} `SyncScope ReadScope(HybridStep step, AsResource resource) noexcept;   SyncScope WriteScope(HybridStep step, AsResource resource) noexcept;`

@job
For any step of a hybrid frame and any of the three resources, say how the step reads it (`ReadScope`) and how it
writes it (`WriteScope`): the `SyncScope`'s stage and access, or an empty scope, stage 0 and access 0, when the step
does not touch the resource that way. Nothing can fail: these are a table, written as code. Both go in the new
`HybridFrame.cpp`, and Steps 9 and 10 build everything on them.

@idea
1. **The names on this page.** `SyncScope` holds a `VkPipelineStageFlags2` and a `VkAccessFlags2`, so the stages and
   accesses are synchronization2's, `VK_PIPELINE_STAGE_2_...` and `VK_ACCESS_2_...`. From here on they are written
   without that start and without the `_BIT` or `_BIT_KHR` at the end: `ACCELERATION_STRUCTURE_BUILD` is
   `VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR`.
2. **A table already decided.** Step 1 settled every entry: the specification says which stage and which access each
   kind of use is synchronised with, but for the bottom levels behind a top level, where Step 1 gave the framework's
   choice. The figure is that table, and writing the two functions is filling it in.
3. **The reads of a build.** A top-level build reads the instance buffer as a build input, `SHADER_READ`, not as a
   structure (Step 1's rule for a build's input buffers), and the bottom levels as structures,
   `ACCELERATION_STRUCTURE_READ` (the framework's choice, Step 1), both in `ACCELERATION_STRUCTURE_BUILD`. An update reads the same, and also the top
   level itself: it refits the structure in place, so it reads what it rewrites, a reader and a writer of one resource.
4. **The trace's stage, the one thing to think about.** A ray query reads in the stage of the shader that asks it, so
   the three trace steps differ only in that stage: `FRAGMENT_SHADER`, `COMPUTE_SHADER`, `RAY_TRACING_SHADER`. A small
   helper that maps a trace step to its shader stage, and any other step to 0, keeps it from being written out three
   times. A trace reads both levels with `ACCELERATION_STRUCTURE_READ` (the bottom levels by the framework's choice,
   Step 1), and never the instance buffer: the build reads
   that, and a query reads the top level made from it.
5. **The writes.** The copy, `vkCmdCopyBuffer`, writes the instance buffer in `TRANSFER` (the wider name for its
   `COPY` stage, Step 1) with `TRANSFER_WRITE`; each
   build writes its own level, and an update the top level, in `ACCELERATION_STRUCTURE_BUILD` with
   `ACCELERATION_STRUCTURE_WRITE`.
6. **Everything else: an empty scope.** A stage of 0 means "does not", and Steps 9 and 10 skip it. Both functions are a
   lookup, so they cannot fail, and the header declares them `noexcept`.

@figure scopes

@plan
1. In the new `HybridFrame.cpp`, in an unnamed namespace, write a helper that gives a trace step's shader stage:
   `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` for `TraceFromFragment`, `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` for
   `TraceFromCompute`, `VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR` for `TraceFromPipeline`, and `0u` for any other
   step.
2. `ReadScope`, for `BuildTlas`: the build stage, `VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR`, with
   `VK_ACCESS_2_SHADER_READ_BIT` for the instance buffer; the build stage with
   `VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR` for the bottom levels; an empty scope for the top level.
3. For `UpdateTlas`: the build stage with the shader read access for the instance buffer, and the build stage with the
   structure read access for either level.
4. For the three trace steps: an empty scope for the instance buffer; for either level, the helper's stage with the
   structure read access.
5. For any other step, an empty scope.
6. `WriteScope`: `WriteInstances` writes the instance buffer in `VK_PIPELINE_STAGE_2_TRANSFER_BIT` with
   `VK_ACCESS_2_TRANSFER_WRITE_BIT`. `BuildBlas` writes the bottom levels, and `BuildTlas` and `UpdateTlas` the top
   level, in the build stage with `VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR`. Every other pair is an empty
   scope.
7. Keep `noexcept` on both definitions, as the header declares them.

@rules
`BuildTlas` reads the instance buffer in `ACCELERATION_STRUCTURE_BUILD` with `SHADER_READ`, and the bottom levels in the same stage with `ACCELERATION_STRUCTURE_READ`; it does not read the top level | the header: "A build reads its [[instances]] as SHADER_READ and its bottom levels as ACCELERATION_STRUCTURE_READ"; Step 1: the specification's rule for a build's input buffers, the instance data among them, is `SHADER_READ`, and with `ACCELERATION_STRUCTURE_READ` instead the copy is not made visible to the build. The [[instances]] read as a structure, and the bottom levels not read, are each caught (`renders/mutations.out`, "8 scope: [[instances]] read as a structure", "8 scope: build reads no bottom level").
`UpdateTlas` reads the instance buffer and the bottom levels as `BuildTlas` does, and the top level too, in the build stage with `ACCELERATION_STRUCTURE_READ` | the header: "an update reads the same, and the top level it rewrites". The test checks its instance read and its top-level read. The update's instance read left out is caught ("8 scope: update reads no [[instances]]").
a trace step reads both levels with `ACCELERATION_STRUCTURE_READ`, in its shader's stage: `FRAGMENT_SHADER` for `TraceFromFragment`, `COMPUTE_SHADER` for `TraceFromCompute`, `RAY_TRACING_SHADER` for `TraceFromPipeline` | the header: "a trace reads both structures in its own shader stage". Step 2: only the stages a barrier names are in its access scope; Step 5: a barrier to `RAY_TRACING_SHADER` left both fragment queries uncovered. Without the `rayQuery` feature, a barrier with this access that names only a fragment or compute stage breaks `VUID-VkMemoryBarrier2-dstAccessMask-06256` (Step 1); the GPU test enables the feature. A fragment trace and a pipeline trace given the compute stage are each caught ("8 scope: fragment trace as compute", "8 scope: pipeline trace as compute").
a trace does not read the instance buffer | the header names only the structures for a trace. The build reads the instance buffer; a query reads the top level made from it. A trace reading it is caught ("8 scope: trace reads [[instances]]").
the writes: `WriteInstances` the instance buffer in `TRANSFER` with `TRANSFER_WRITE`; `BuildBlas` the bottom levels, and `BuildTlas` and `UpdateTlas` the top level, in `ACCELERATION_STRUCTURE_BUILD` with `ACCELERATION_STRUCTURE_WRITE` | the header's rules: "a build's source and destination structures: the ACCELERATION_STRUCTURE_BUILD stage, and ACCELERATION_STRUCTURE_READ or _WRITE access"; Step 1: the copy, `vkCmdCopyBuffer`, writes in the transfer stage. The copy as a shader write, an update that writes nothing, and a bottom-level build that writes nothing are each caught ("8 scope: copy as a shader write", "8 scope: update writes nothing", "8 scope: BLAS build writes nothing").
every other pair is an empty scope, `{}`: `WriteInstances` and `BuildBlas` read nothing, a trace writes nothing, a build writes only its own level | the header: "an empty scope if it does not". Steps 9 and 10 skip an empty scope: an empty stage means "does not". The test asks three such pairs, all of the top level: a trace's write, a copy's read and a bottom-level build's write. A bottom-level build that writes the top level too is caught ("8 scope: BLAS build writes the top level too").
both are `noexcept` | the header declares them so, and a definition must say what its declaration says: a `ReadScope` without it does not build ("8 scope: ReadScope not noexcept (does not build)").

@checks

@hint
A `switch` on the step, with an `if` on the resource inside each case, reads like the figure. A helper in an unnamed
namespace that returns a trace step's shader stage, and 0 for any other step, serves all three trace cases at once. A
`SyncScope` can be returned as `{stage, access}`, and an empty one as `{}`.

@pseudo
TraceStage(step):                                 (unnamed namespace)
    TraceFromFragment -> FRAGMENT_SHADER
    TraceFromCompute  -> COMPUTE_SHADER
    TraceFromPipeline -> RAY_TRACING_SHADER
    any other step    -> 0

ReadScope(step, resource):        (BUILD: ACCELERATION_STRUCTURE_BUILD)
    BuildTlas:  instance buffer -> { BUILD, SHADER_READ }
                bottom levels   -> { BUILD, ACCELERATION_STRUCTURE_READ }
                top level       -> {}
    UpdateTlas: instance buffer -> { BUILD, SHADER_READ }
                either level    -> { BUILD, ACCELERATION_STRUCTURE_READ }
    a trace:    instance buffer -> {}
                either level    -> { TraceStage(step),
                                     ACCELERATION_STRUCTURE_READ }
    any other step -> {}

WriteScope(step, resource):
    WriteInstances, instance buffer -> { TRANSFER, TRANSFER_WRITE }
    BuildBlas, bottom levels   -> { BUILD, ACCELERATION_STRUCTURE_WRITE }
    BuildTlas or UpdateTlas, top level
                               -> { BUILD, ACCELERATION_STRUCTURE_WRITE }
    anything else -> {}

@mine

@seen

## Step 9 · The plan {think} `std::vector<HybridBarrier> PlanHybridBarriers(const std::vector<HybridStep>& steps);`

@job
Given a frame's steps in submission order, return the barriers that make it safe: each a `HybridBarrier`, recorded
just before its `beforeStep`, at most one before any step, in step order. Every read after a write must see the write,
and every write must wait for the reads and the write before it. Nothing can fail; a frame with no hazards gets no
barriers.

@idea
1. **One walk, with a history for each resource.** Walk the steps once, in order, keeping for each of the three
   resources what has happened to it so far: the step that last wrote it (none at first), how it was written (that
   write's scope), and the stages that have read it since. Each step asks its questions of that history, through Step
   8's scopes.
2. **A read asks: has this been written?** If not, there is nothing in this frame for it to wait for. If so, the write
   must be made visible to it, a memory dependency (Step 2; Lesson 68, Step 1: the access masks' half of a barrier): the barrier's source gains the write's stage and access,
   its destination the read's.
3. **One barrier for many readers.** A barrier orders the work before it against the work after it, however many steps
   later (Step 2). So a read first looks for the latest barrier recorded after the write and no later than its own
   step, and widens that one; only when there is none does it make one before its own step. That is how the fragment
   and the compute query after one build share B2.
4. **A write asks: has this been read or written since?** If so, it waits in the barrier before its own step: the
   source gains the stages of the reads since the last write, without their accesses (a write after a read needs only
   an execution dependency, the stage masks' half of a barrier: Lesson 68, Step 1), and the last write's stage and access (a write after a write needs a memory dependency);
   the destination gains the write's own stage and access. A first write, with nothing before it, needs nothing.
5. **At most one barrier before a step, in step order.** One small function gives the barrier before a step, making it
   only when there is none yet: a second need at the same step widens the barrier already there. And since a barrier
   is only ever made before the step being looked at, each new one comes after all the others: the list is in step
   order without being sorted.
6. **Inside one step: reads first, the top level first.** A step's reads are planned before its writes, so an update's
   read of the top level joins the barrier since the build, as every other read does; the other order gives a correct
   plan too, but another one. The resources are looked at top level first: a query reads both levels, so its top-level
   read makes the barrier before it, and its bottom-level read then joins that one, instead of widening the barrier
   before the build.
7. **Then the step becomes history.** A write makes it the resource's last write, keeps its scope, and forgets the
   readers since: the write already waited for them, and the next write waits for this one. A read only adds its
   stage to the readers since. An update, which does both, counts as the write. The flowchart is this walk; the frame
   figure is what it gives for Step 3's two frames.

@figure plan

@figure frame

@plan
1. `PlanHybridBarriers`: start an empty list of `HybridBarrier`s. Keep, for each of the three resources, a history:
   the step of its last write (none yet), that write's scope, and the stages of the reads since, `0u`.
2. Write two small lambdas. One finds the barrier whose step is a given step, or adds one with that step and empty
   scopes, and gives it back. The other finds, of the barriers recorded after one step and no later than another, the
   one with the largest step, or nothing.
3. Go through the steps in order. For each resource, the top level first, then the bottom levels, then the instance
   buffer: ask `ReadScope` how this step reads it. When it does, and the resource has a last write, take the latest
   barrier since that write, up to this step, or, if there is none, the barrier before this step. Add the write's
   stage and access to its source, and the read's stage and access to its destination.
4. Then, for each resource in the same order, ask `WriteScope` how this step writes it. When it does, and the resource
   has been read since its last write or has a last write, take the barrier before this step. Add the readers' stages
   to its source, and, when there is a last write, that write's stage and access; add this write's stage and access to
   its destination.
5. Then, for each resource: when this step writes it, this step becomes its last write, with this scope, and the
   readers' stages go back to `0u`; otherwise, when this step reads it, add the read's stage to the readers' stages.
6. After the last step, return the list.

@rules
at most one barrier before a step: a second need at the same step widens the barrier already there | the header: "at most one before each step". The tests count the barriers: 2 for one frame of copy, two builds and a fragment trace, 1 for two traces after one build, 5 for Step 3's two frames. A barrier for every reader is caught (`renders/mutations.out`, "9 plan: a barrier for every reader").
the barriers come out in step order | the header: "in step order"; the tests read them by position. The barriers listed in reverse order are caught ("9 plan: barriers in reverse order").
a read after the resource's last write joins the latest barrier recorded after that write and up to its own step, or, if there is none, gets a new one before its own step | the header: "before a write's first reader, one barrier that every reader until the next write shares". Step 2: the plan's B2 serves both queries. The test of a fragment and a compute trace after one build expects one barrier, before step 1, whose destination stages are `FRAGMENT_SHADER` and `COMPUTE_SHADER`. Reads not planned at all, and a reader that joins a barrier at its write's own step, are each caught ("9 plan: reads not planned", "9 plan: reader joins too early").
the barrier a read joins gains the write's stage and access in its source, and the read's stage and access in its destination | a read after a write needs a memory dependency (Step 2): the write made available, and visible to the read. In the four-step frame the test expects the barrier before the top-level build to have source `TRANSFER` and `ACCELERATION_STRUCTURE_BUILD` with `TRANSFER_WRITE` and `ACCELERATION_STRUCTURE_WRITE`, destination the build stage with `SHADER_READ` and `ACCELERATION_STRUCTURE_READ`. The read's access left out, and the write's stage left out, are each caught ("9 plan: read without its access", "9 plan: read waits for no stage").
a read of a resource no earlier step wrote needs nothing | there is no write in the frame for it to wait for. The test of two compute traces after one build expects one barrier: the build's reads of the instance buffer and the bottom levels, which nothing wrote, add none. Planning them is caught ("9 plan: a read with no write before it planned").
a step's reads are planned before its writes, and a step that writes a resource also has its reads planned | a choice the tests pin: the other order gives a correct plan too, but another one. Reads first, a read at a step that also writes joins the latest barrier since its resource's write, as every other read does; writes first, it would join the step's own new barrier instead. The update test expects the update's read of the top level in the barrier before the trace, the build stage among that barrier's destination stages. Writes planned first, and an update's read left out, are each caught ("9 plan: writes before reads", "9 plan: an update's read left out").
the resources are looked at top level first, then the bottom levels, then the instance buffer | a query reads both levels: its top-level read makes the barrier before it, and its bottom-level read joins that one instead of widening the barrier before the build. In the four-step frame the test expects the barrier before the build to have the build stage alone as its destination, which the other order breaks ("9 plan: resources in the other order").
a write after reads or a write of its resource uses the barrier before its own step: the source gains the stages of the reads since the last write, without their accesses, and, if there was a write, that write's stage and access; the destination gains the write's stage and access | the header: "before each rewrite, one that waits for the reads since (their stages, an execution dependency) and for the write before it (stage and access)". The update test expects the barrier before the update to have `RAY_TRACING_SHADER` and the build stage in its source, and the build stage with `ACCELERATION_STRUCTURE_WRITE` in its destination. Writes not planned, a write that waits for no reader, and one that waits for no writer are each caught ("9 plan: writes not planned", "9 plan: write waits for no reader", "9 plan: write waits for no writer").
the first write of a resource, with nothing before it, needs nothing | nothing has touched the resource yet in this frame. In the four-step frame the copy and both builds are first writes, and the test expects two barriers, both for reads. A barrier for a first write is caught ("9 plan: a first write gets a barrier").
after a step, a write of a resource makes it the last write, keeps its scope, and forgets the readers since; a read only adds its stage to the readers since; an update, which does both, counts as the write | the write already waited for those readers: the next write waits for the readers since, and for this write. With three builds of the top level, a fragment trace after the first and a compute trace after the second, the test expects the third build's barrier to wait for `COMPUTE_SHADER` and the build stage, and not for `FRAGMENT_SHADER`. Readers kept past a write, and reads not remembered, are each caught ("9 plan: readers kept past a write", "9 plan: reads not remembered").

@checks The test that records two frames on the GPU passes here: it checks your plan with its own check, not Step 10's, and records nothing if a barrier is missing or wrong. It needs a GPU with ray queries and the validation layer; elsewhere it is skipped, and says why. "Every planned frame validates" and "Readers before an earlier write are not waited for again" check your plan too, but then call Step 10's check, so they wait for Step 10.

@hint
A small struct for each resource's history (the last write's step, -1 for none; its `SyncScope`; the readers' stages)
in an array of three, indexed by `size_t(resource)`, holds the walk's state. Two lambdas carry the barrier logic: one
returns a reference to the barrier before a given step, pushing a new one if there is none; one returns a pointer to
the latest barrier after a given step and up to another, or `nullptr`. The trap: a reference into the vector is good
only until the next `push_back`, which can reallocate the vector, so widen the barrier at once and do not keep it.

@pseudo
kOrder = top level, bottom levels, instance buffer
barriers = empty
for each resource: lastWrite = none, written = {}, readStages = 0

before(i):  the barrier with beforeStep i; if none, push one and use it
latestSince(w, i):  of the barriers with w < beforeStep <= i,
                    the one with the largest beforeStep, or none

for each step i:
    for each resource r in kOrder:                     (the reads)
        read = ReadScope(step i, r)
        if read is empty, or r has no lastWrite: go on
        b = latestSince(r's lastWrite, i), or before(i) if none
        b.src gains r's written stage and access
        b.dst gains read's stage and access
    for each resource r in kOrder:                     (the writes)
        write = WriteScope(step i, r)
        if write is empty: go on
        if r's readStages is 0 and r has no lastWrite: go on
        b = before(i)
        b.src.stage gains r's readStages
        if r has a lastWrite: b.src gains written's stage and access
        b.dst gains write's stage and access
    for each resource r in kOrder:                     (the history)
        if step i writes r:
            lastWrite = i; written = the write; readStages = 0
        else if step i reads r: readStages gains the read's stage
return barriers

@mine

@seen

## Step 10 · The check {think} `std::vector<std::string> ValidateHybridBarriers(const std::vector<HybridStep>& steps, const std::vector<HybridBarrier>& barriers);`

@job
Given a frame's steps and a set of barriers, from Step 9's plan or from anywhere else, return one sentence for every
hazard the barriers leave uncovered, in step order; an empty list means the barriers are enough. Each sentence names
the two steps, what the second does to which resource, and one of four endings that says what is missing. The
sentences are the header's, and the tests compare them exactly.

@idea
1. **The same hazards, by the same walk.** The check walks the steps as the plan does (Step 6), with Step 8's
   `ReadScope` and `WriteScope` giving each side's stage and access, the resources in Step 9's order, and a history for each
   resource: its last write, and the steps that have read it since, each by its number, because here each reader is a
   hazard of its own and has its own sentence (the plan only needed their stages).
2. **Which hazards.** At each step: each read of a resource after its last write, stages and accesses; then each write
   after every reader since the last write, stages only (Step 2: an execution dependency is enough), and after the last
   write itself, stages and accesses. Then the history goes on as the plan's does: a write forgets the readers, since
   the write between them waited for them and the next write waits for that write (the one chain the check counts,
   Step 6); a read joins the list.
3. **Covered by one barrier between the two steps.** A barrier recorded before step `beforeStep` lies between a and b
   when a < `beforeStep` ≤ b: one at or before a orders nothing of a's work, one after b comes too late. It covers when
   its source stages include the first side's stage, its destination stages the second side's, and, but for a write
   after a read, its accesses likewise. A mask includes another when it has every one of its bits; it may have more.
   One barrier is asked for, not a chain of two: that is stricter than the specification, and Step 6 says why.
4. **Saying what is missing.** When no barrier covers, the failures are told apart in a fixed order: no barrier between
   at all; barriers, but none with both sides' stages, and then whether one of them names the second side's stage (so
   it is the first side's stage that no barrier waits for) or none does (so the second side's stage is named by none);
   or a barrier with the stages but not the accesses. The flowchart is this question for one hazard, step `a` to step
   `b`; Step 5 showed the four endings on the five measured sets of barriers.
5. **The names in a sentence.** A step by its enumerator's name, a resource in words, a stage or an access by its bit's
   name without prefix and suffix. A side of a hazard is one step's scope, one stage and one access, so a sentence only
   ever names one; joining several with `|`, and `none` for none, is there for a mask of more.

@figure check

@plan
1. In an unnamed namespace, write four small functions: a step's name, from a list of the seven enumerators' names in the
   enum's order; a resource's name, `"instance buffer"`, `"bottom levels"` or `"top level"`; a stage mask's names and
   an access mask's names, each bit the mask has by its short name, joined by `"|"`, or `"none"` for none. And a test
   that one mask has every bit of another.
2. `ValidateHybridBarriers`: start an empty list of sentences.
3. Write a lambda for one hazard: the first step and the second, both sides' scopes, whether the accesses matter, the
   resource and the verb, `"reads"` or `"rewrites"`. It goes through the barriers recorded after the first step and no
   later than the second, noting that there was one. When a barrier's source stages have the first side's stage and its
   destination stages the second side's, it notes that too; and when, besides, the accesses do not matter or both are
   covered the same way, the hazard is covered: return.
4. Otherwise build the sentence's start: the second step's number and name, the verb, the resource's name, then the
   first step's number and name. Add one ending: with no barrier between, the no-barrier ending; with none that had
   both stages, the waits-for ending with the first side's stage when a barrier between names the second side's stage
   in its destination, else the it-runs-in ending with the second side's stage; otherwise the access ending, the first
   side's access, then the second's.
5. Keep, for each resource, the step of its last write (none yet) and a list of the steps that read it since.
6. Go through the steps in order. For each resource, in Step 9's order: when this step reads it and it has a last
   write, check the hazard from that write, with that step's write scope and this read, the accesses mattering, verb
   `"reads"`.
7. Then, for each resource in the same order, when this step writes it: for each reader in the list, in the order they
   read, check the hazard from that reader, with the reader's stage and this write's stage, no accesses, the accesses
   not mattering, verb `"rewrites"`. Then, when it has a last write, check the hazard from that write, the accesses
   mattering, verb `"rewrites"`.
8. Then, for each resource: when this step writes it, this step becomes its last write and the list is emptied;
   otherwise, when this step reads it, add this step to the list.
9. After the last step, return the list.

@rules
a hazard from step `a` to step `b` is covered when one barrier with `a < beforeStep ≤ b` has every stage and access the hazard needs: source stages including the first side's stage, destination stages including the second side's, and, but for a write after a read, source access including the first side's access and destination access including the second's | the header: "A barrier covers a hazard between steps a and b when it is recorded after a and before b, or at b, and names both sides' stages, and, for a read after a write or a write after a write, their accesses". One barrier that names both sides needs no further reasoning; two barriers make one dependency only as a chain, so the check asks for one, and can report a hazard a chain would cover (Step 6). The test of a barrier at the build, one after the trace, and one between expects the first two to leave the trace uncovered. A barrier at the writer counted, one after the reader counted, the accesses ignored, the source access ignored, and the stages ignored are each caught (`renders/mutations.out`, "10 check: barrier at the writer counts", "10 check: barrier after the reader counts", "10 check: access ignored", "10 check: source access ignored", "10 check: stages ignored").
a mask includes another when it has every one of its bits, and it may have more | a barrier must name each stage and access the hazard needs, and a barrier shared by several readers names more than any one of them needs. Asking for the same bits exactly is caught ("10 check: covers only the same bits").
the hazards, as in Step 9's walk: a read of a resource after its last write; a write after each reader since the last write, stages only; a write after the last write, with accesses | Step 2: an execution dependency is enough for a write after a read. The test of a copy after a copy, with a barrier naming the stages and no access, expects `"... the barrier has the stages but not the access, TRANSFER_WRITE to TRANSFER_WRITE"`. No read after write checked, no write after read, no write after write, and a rewrite without its accesses are each caught ("10 check: no read after write", "10 check: no write after read", "10 check: no write after write", "10 check: rewrite without its access").
the readers are forgotten at a write | as the plan's: the write between them waited for them, and the next write waits for it, a chain through that write's stage; saying it again would be a hazard that is not there. With three builds and no barriers, the test expects six sentences, not seven. Readers kept past a write are caught ("10 check: readers kept past a write").
the order: steps in order; at each step its reads (top level, bottom levels, instance buffer), then its writes, each write's readers in the order they read, then its last write | the header: "one sentence each, in step order"; the tests read sentences by position. With Step 3's two frames and no barriers, the test expects eleven, step 4's rewrite after its reader at step 1 before its rewrite after the write at step 0, and step 5's after its reader at step 2 before the one after the write at step 1. The write checked before its readers is caught ("10 check: the write before its readers"). The order of the resources within one step is checked only by reading it: no test of the check has one step with a hazard on each of two resources.
the sentence starts `"step B (Name) reads the R after step A (Name)"`, `rewrites` for a write, Name the step's enumerator as written (`WriteInstances`, `BuildBlas`, `BuildTlas`, `UpdateTlas`, `TraceFromFragment`, `TraceFromCompute`, `TraceFromPipeline`), R `instance buffer`, `bottom levels` or `top level` | the header's form, which the tests compare exactly, for example `"step 1 (TraceFromCompute) reads the top level after step 0 (BuildTlas), with no barrier between them"`. Step names shifted by one, and two resource names swapped, are each caught ("10 check: step names shifted", "10 check: resource names swapped").
no barrier with `a < beforeStep ≤ b` at all: `", with no barrier between them"` | the header's first ending; Step 5: add a barrier. The test of a compute trace right after its build, with no barriers, expects it. That ending never said is caught ("10 check: no-barrier ending never said").
barriers there, but none with both sides' stages, and none naming the second side's stage in its destination: `": it runs in S, which no barrier between them names"`, S the second side's stage | the header's second ending. Step 5: name the second side's stage (in Step 5, the reader's). The test of a barrier to `RAY_TRACING_SHADER` before a fragment query expects `"...: it runs in FRAGMENT_SHADER, which no barrier between them names"`. This ending never said, the next one given in its place, is caught ("10 check: reader sentence always").
barriers there, none with both sides' stages, but one naming the second side's stage: `", but no barrier between them waits for S"`, S the first side's stage | the header's third ending: a barrier between the two names the second step's stage, and none waits for the first's. Step 5: wait for the first side's stage (in Step 5, the queries' before the second build); the first side can be a writer too, and then the fix is to wait for the write. The test of an update after a ray tracing trace, whose barrier waits only for the build, expects `"..., but no barrier between them waits for RAY_TRACING_SHADER"`. That ending never said is caught ("10 check: waits-for ending never said").
a barrier with both sides' stages but not the accesses: `": the barrier has the stages but not the access, A to B"`, A the first side's access and B the second's, what the hazard needs, not what the barrier has | the header's fourth ending. Step 5: add the access. The test expects `"ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ"` whether the barrier's destination access is wrong (`SHADER_READ`) or its source access (`ACCELERATION_STRUCTURE_READ`); and `"TRANSFER_WRITE to SHADER_READ"` for an instance buffer synchronised as a structure. The two accesses named the other way round are caught ("10 check: access ending reversed").
a stage or an access is named by its bit's name without the `VK_PIPELINE_STAGE_2_` or `VK_ACCESS_2_` prefix and the `_BIT` or `_BIT_KHR` suffix: `TRANSFER`, `ACCELERATION_STRUCTURE_BUILD`, `FRAGMENT_SHADER`, `COMPUTE_SHADER`, `RAY_TRACING_SHADER`; `TRANSFER_WRITE`, `SHADER_READ`, `ACCELERATION_STRUCTURE_READ`, `ACCELERATION_STRUCTURE_WRITE` | the names the header's sentences use, and the tests read. `SHADER_READ` left without a name is caught ("10 check: access names short"). A side of a hazard is always one step's scope, one stage and one access, so a sentence only ever names one; joining several with `|`, and `none` for none, is there for a mask of more, and is checked only by reading it.
the plan's own barriers leave nothing to say | Step 9's plan and this check agree on every hazard: three hundred random frames of one to nine steps, planned and checked, must give no sentence. A plan that leaves out a write's wait for its readers fails this test, as other mistakes of Step 9's do ("9 plan: write waits for no reader", for one).

@checks

@hint
The step names can come from an array in the enum's order, indexed by `size_t(step)`; the resource names from a
three-way choice. A lambda `check(a, b, src, dst, accessMatters, resource, word)` does one hazard: it loops over the
barriers, returns as soon as one covers, and otherwise remembers whether any barrier was between and whether any had
the stages, to choose the ending. The walk is Step 9's, but each resource keeps the list of its readers' step numbers,
since each reader is a hazard of its own.

@pseudo
Covers(have, need) = (have & need) == need

check(a, b, src, dst, accessMatters, r, word):
    for each barrier h with a < h.beforeStep <= b:
        stages = Covers(h.src.stage, src.stage)
                 and Covers(h.dst.stage, dst.stage)
        if stages, and (not accessMatters
                        or both accesses are covered): return
    head = "step " + b + " (" + name of step b + ") " + word + " the "
           + name of r + " after step " + a + " (" + name of step a + ")"
    if no barrier lay between a and b:
        add head + ", with no barrier between them"
    else if none of them had the stages:
        if one of them names dst.stage in its destination:
            add head + ", but no barrier between them waits for "
                + name of src.stage
        else:
            add head + ": it runs in " + name of dst.stage
                + ", which no barrier between them names"
    else:
        add head + ": the barrier has the stages but not the access, "
            + name of src.access + " to " + name of dst.access

for each resource: lastWrite = none, readers = empty list
for each step i:
    for each r in kOrder, if step i reads r and r has a lastWrite:
        check(lastWrite, i, WriteScope(that step, r),
              the read, true, r, "reads")
    for each r in kOrder, if step i writes r:
        for each reader c of r:
            check(c, i, { c's read stage, no access },
                  { the write's stage, no access }, false, r,
                  "rewrites")
        if r has a lastWrite:
            check(lastWrite, i, WriteScope(that step, r),
                  the write, true, r, "rewrites")
    for each r in kOrder:
        if step i writes r: lastWrite = i; readers emptied
        else if step i reads r: add i to readers
return problems

@mine

@seen Under the count the framework's log has three `WARNING` lines from the Memory module, "an allocation of 36 bytes
is larger than a block (1): it gets a block of its own", then 12 bytes and 64 bytes. They are expected: the GPU test
makes its own small buffers (the triangle's vertices and indices, one instance record) in an allocator whose blocks
are 1 byte, so that each gets a block of its own.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 128)
TestEngine.bat 128
REM this lesson and every one before it
TestEngine.bat 128 upto
```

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

**Done when** all 19 pass, and `TestEngine.bat 128 upto` passes too. The last records two frames of {copy, build,
compute query}, Step 3's steps without the fragment pass, with one triangle for the scene, through your plan, with
synchronization validation on. It first checks your plan itself, and records nothing if a barrier is missing or wrong:
a hazard on the GPU could disturb the tests that run after it. It needs a GPU with ray queries and the validation layer;
elsewhere it is skipped, and says why.

Of 46 small changes to the reference implementation's code for this lesson (`renders/mutations.py`,
`renders/mutations.out`), 45 were caught by these tests (the run counts 23 tests: these 19 and the 4 every run
includes). The one left, a `ReadScope` defined without `noexcept`, does
not build: the compiler holds that rule.

@box At work
A renderer records its frame as passes and lets a frame graph place the barriers: each pass declares what it reads
and writes, in which stage, and the graph plans them as this lesson does, often with one barrier for many readers.
Synchronization validation is run in testing, and in Step 4 layer 1.4.357 reported each mistake, with
`syncval_shader_accesses_heuristic` on (with it off, the default, it said nothing of the three wrong sets), but only once the
frame was recorded, one command at a time, and not every hazard (the second build's wait for the compute query went
unnamed); and a right picture on one GPU says nothing of the next. The plan's own check says each hazard, with both
steps, before anything is recorded.
@end

# Where this shows up next

- [Lesson 129](lesson:129) is traced shadow integration.
