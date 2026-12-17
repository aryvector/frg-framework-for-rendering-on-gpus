lesson: 118
title: AS memory management
emoji: 🗄️
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 117, about ten minutes. A colleague's frame decision refits a sunflower head that grew. Before
you open a hint, say what a refit keeps from the last build.

@fixit 117a

# Before you start

@outcome
A plan for the memory of many acceleration structures: all of them in one storage buffer, each at an offset the
specification allows, and the scratch of their builds in one buffer, shared or not by how the builds are recorded; and
a check of any plan against those rules. Measured first, on the course's GPU: three bottom levels in one buffer, placed
as planned and packed end to end, built in one command; then one scratch region for all three, built in one command
and one at a time. Then `AsMemory.cpp`: the plan and its check; and `AsBuild.cpp`: one structure built in one call,
bottom level or top, kept in the framework for the apps that follow.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One buffer for many structures {background}

Lessons 115 to 117 gave each structure a buffer of its own, and a scratch buffer of its own for its builds. A scene has
hundreds of bottom levels. Lesson 11's allocator already places many buffers in a few large blocks of memory, so a
buffer each is not an allocation each; it is still a `VkBuffer` each, placed at its own memory alignment, with an address
of its own to keep. One buffer can hold every structure, and one buffer every build's scratch. Two rules decide where
things can go in them, one for the structures and one for the scratch:

- A structure lives in its buffer at the offset given when it is created, and "offset must be a multiple of 256 bytes"
  (`VUID-VkAccelerationStructureCreateInfoKHR-offset-03734`).
- Builds recorded in one `vkCmdBuildAccelerationStructuresKHR` run together: "The range of memory backing the
  scratchData member of any element of pInfos that is accessed by this command must not overlap the memory backing the
  scratchData member of any other element of pInfos, which is accessed by this command"
  (`VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704`). Builds recorded one at a time can share one region,
  with a barrier after each: the next build reads and writes the bytes the last one wrote, and the specification asks
  that scratch accesses be synchronized with the build stage and "an access type of
  (VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR)". So the barrier
  goes from the build stage's acceleration-structure writes to the build stage's reads and writes.

Each scratch region also starts at a multiple of `minAccelerationStructureScratchOffsetAlignment`, as Lesson 114
measured.

@figure storage

## Step 2 · Measured: three structures, one buffer, one command {background}

An arrow, a square and a triangle; each bottom level's size asked for, the three placed in one storage buffer at
multiples of 256, their scratch regions one after another at the device's alignment, all three built in one command;
then a top level of one [[instance]] of each, and one ray per pixel. The program is `renders/measure118.cpp`, run by
`renders/make.sh`, and everything it printed is in `renders/make.out`. It was measured with the validation layer
1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), the course's GPU. The program's own messenger returns
`VK_FALSE`: the layer reports, and the call goes on to the GPU.

@terminal renders/make.out 1-9

@image 118-right.png The three structures from one buffer, traced, four times as large.

320, 208 and 152 bytes at 0, 512 and 768: 920 bytes of storage for 680 bytes of structures. The scratch is far larger,
123,808 bytes for the three builds, and is needed only while they run.

## Step 3 · Measured: packed end to end {background}

@terminal renders/make.out 10-18

The square at 320 and the triangle at 528: the layer reported each, "offset must be a multiple of 256 bytes", and the
picture was the same, pixel for pixel. The right picture is this GPU's; the rule is the specification's.

## Step 4 · Measured: one scratch region for the three {background}

@terminal renders/make.out 19-32

@figure scratch

One region of 41,368 bytes, the largest build's, at 0 for all three builds in one command: the validation layer 1.4.357
reported Step 1's second rule for the build command, "The range of memory backing the scratchData member of any
element of pInfos that is accessed by this command must not overlap the memory backing the scratchData member of any
other element of pInfos, which is accessed by this command" (`renders/words.out`), and the process was killed by signal
11 before the command finished. The report stopped nothing: this program's messenger returns `VK_FALSE`, so the work
went on to the GPU.

The same region, the same three builds, recorded one at a time, three commands with Step 1's barrier after each: the
same picture as Step 2's, pixel for pixel, and the layer reported no error. The program's messenger listens for errors
only, so "the layer: nothing" in its output means no error.

The layer ran its core checks here; its synchronization checks were off, so it would not have reported a missing
barrier either: the barrier is there because the specification asks for it, not because the layer did.

## Step 5 · What the framework decides {background}

- **The plan**: structures one after another, each at the next multiple of 256; `storageBytes` where the last ends.
  Batched builds: a scratch region each, at the next multiple of the alignment, `scratchBytes` where the last ends. One
  at a time: every region at 0, `scratchBytes` the largest. An alignment of 0 taken as 1.
- **Its check**: offset lists that do not match the builds, said alone; then each build's offset and end, structure and
  scratch, however the builds are recorded; then each pair that shares bytes, scratch only when batched. Every sentence
  names its numbers.
- **What the offsets are counted from**: the start of each buffer. A scratch offset that is a multiple of the alignment
  gives an aligned address only if the buffer's own address is: the scratch buffer is `scratchBytes` plus the
  alignment, its address rounded up with your `AlignUp`, as Lessons 115 to 117's apps did with their scratch.
- **Builds, not updates**: the plan uses each build's `buildScratch`. `AsSizes` also carries `updateScratch`, the scratch
  an update needs (Lesson 116), which this plan does not place.
- **One structure in one call**: what Lesson 115's App A did by hand for each build (its Step 11), kept in the framework:
  ask the sizes, make the structure in a buffer of its own, make scratch at an aligned address, record the build in one
  submission (between two barriers here; Lesson 115's had one, after it), wait, and ask the structure's address. Each build is its own submission, waited for,
  so a structure is finished when the call returns. The choices that are the topic stay the caller's: the geometry
  (`DescribeTriangles`, Lesson 114), the [[instances]] (`MakeInstance`), and, through `Build`, the build flags. Refused, and logged once: a
  device without the extension's build functions, and nothing to build.

## Step 6 · How the framework is checked here {background}

The tests run the plan through its rules on the CPU, and once on the GPU: Step 2's three meshes placed by your plan,
built in one command, traced, with the layer on. Once every function is written, the tests run in one process, so nothing that ended Step 4's process
is allowed to happen there: before it builds, the GPU test asks your `ValidateAsPlan`, then checks the plan with its own
code, and builds nothing whose scratch regions or structures share bytes. And the test of an alignment of 0 runs your two
functions in a child process on Linux, so that a division by zero fails that one test instead of ending the run (on
Windows the test framework reports the crash itself; that was not run here).

Step 10's functions are checked on the GPU too: two bottom levels built with your `BuildBottomLevel`, a square and a
triangle, a top level of three [[instances]] of them built with your `BuildTopLevel`, then one ray per pixel, with the
validation layer and its synchronization checks on. And on a device made without the extension, two calls that must be
refused, each logged once.

# Part 2 · Where the code goes

## Step 7 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/AsMemory.cpp` (new) | the plan; its check | 8, 9 |
| `frg/src/RayTracing/AsBuild.cpp` (new) | `AccelerationStructure`'s destructor and moves; `Build`, `BuildBottomLevel`, `BuildTopLevel` | 10 |

`AsMemory.hpp` is given, with `kAsOffsetAlignment`, `AsSizes`, `AsMemoryPlan`, `BuildRecording` and the sentences
`ValidateAsPlan` gives; `AsBuild.hpp` is given, with the class `AccelerationStructure` and its accessors. Both files put
their definitions inside the RayTracing module's namespace, `namespace FRG::RayTracing`, after their `#include` lines
(`frg/src/README.md` shows the shape). `AsMemory.cpp` uses nothing from another module. `AsBuild.cpp` uses six (Core,
Devices, GpuMemory, Resources, Commands and Sync), and names each with a `using namespace` line above its namespace,
so that `Result`, `Device`, `BufferBuilder` and the rest need no module in front of them. Run `TestEngine.bat 118` (Linux: `./TestEngine.sh 118`) before writing anything. All 18 tests
wait:

@terminal sim/step-0.txt 3-57

# Part 3 · Build it

## Step 8 · The plan {think} `AsMemoryPlan PlanAsMemory(const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording);`

@job
`PlanAsMemory` places a list of builds, each given as the sizes `vkGetAccelerationStructureBuildSizesKHR` reported for
it (`AsSizes`), in two shared buffers: every structure in one storage buffer, and every build's scratch in one scratch
buffer. It returns an `AsMemoryPlan`: an offset for each structure and one for each scratch region, in the builds'
order, and the bytes each buffer must have. How the builds will be recorded, `BuildRecording::Batched` or
`BuildRecording::OneAtATime`, decides the scratch. It goes in the new `AsMemory.cpp`; it calls no Vulkan and cannot fail.

@idea
1. **One walk, two places reached.** Go through the builds once, in their order, remembering how far each buffer has
   been filled. Each build's two offsets are added in that order, because a build finds its own by its position: the
   GPU test reads three of each for its three meshes.
2. **The storage side: the next multiple of 256.** Round the place reached up to a multiple of 256
   (`kAsOffsetAlignment`, Step 1's first rule), put the structure there, and move past it. `storageBytes` is where the
   last structure ends: nothing after it is ever used. This side is the same however the builds are recorded. The
   figure is this side, for Step 2's three structures.
3. **The scratch side splits on the recording.** Batched builds run together and may not share scratch (Step 1's
   second rule; in Step 4 one shared region killed the process), so each gets a region of its own, placed as the
   structures are, at the device's alignment. Every region is rounded, not only the first: each region's start is a
   build's scratch address, and Lesson 114, Step 5 measured one off the alignment. Builds one at a time take turns,
   a barrier between, so they share one region at 0, as large as the largest of them.
4. **Builds, not updates.** A build's scratch is its `buildScratch`. `AsSizes` also carries `updateScratch`, an
   update's (Lesson 116), which this plan does not place (Step 5).
5. **One small helper rounds up, and is safe for 0.** It rounds by division, which gives the right multiple for any
   alignment (the limit is a power of two, for which a mask would also do; the plan is made once, not each frame, so
   speed does not matter here). An alignment of 0, a limit the caller forgot to read, is taken as 1, so nothing ever
   divides by zero.
6. **The caller's part.** The offsets count from each buffer's start, so they land on the alignment only if the
   buffer's own address does. The caller makes the scratch buffer `scratchBytes` plus the alignment and rounds its
   address up with `AlignUp` ([Lesson 114](lesson:114#step-10), Step 10), as Lessons 115 to 117's apps did with their scratch
   and as the GPU test does.

@figure storage

@plan
1. In `AsMemory.cpp`, inside an unnamed namespace, write the helper: given a value and an alignment, return the value
   as it is when the alignment is `0u`; otherwise the value plus the alignment less one, divided by the alignment,
   times the alignment.
2. `PlanAsMemory`: start an empty plan, and two places reached, one for storage and one for scratch, both `0u`.
3. For each build, in order: round the storage place up to `kAsOffsetAlignment`; add it to the plan's structure
   offsets; move the storage place on by the build's structure size; set the plan's storage bytes to it.
4. Then, when the recording is `BuildRecording::Batched`: round the scratch place up to the scratch alignment; add it to
   the plan's scratch offsets; move it on by the build's build-scratch size; set the plan's scratch bytes to it.
5. Otherwise add `0u` to the scratch offsets, and set the plan's scratch bytes to the larger of what it holds and the
   build's build-scratch size, with `std::max`.
6. After the last build, return the plan.

@rules
each structure starts at the next multiple of 256 (`kAsOffsetAlignment`) at or after the end of the one before; the first at 0 | a structure's "offset must be a multiple of 256 bytes" (`VUID-VkAccelerationStructureCreateInfoKHR-offset-03734`); the header's "What must hold". Step 3: end to end, two structures off the rule, and only the layer said so. The test's three sizes, 320, 1000 and 130, must land at 0, 512 and 1536. Structures end to end are caught (`renders/mutations.out`, "plan: structures end to end"), and so are structures at multiples of 128 ("plan: structures at 128").
`storageBytes` is where the last structure ends, not rounded up | the header: "storageBytes is where the last one ends". 1,536 + 130 = 1,666, which the test expects for both recordings. Rounding it up to 256 is caught ("plan: storage the sum, rounded").
batched: each scratch region starts at the next multiple of `scratchAlignment` at or after the end of the one before, the first at 0; `scratchBytes` is where the last one ends | the header: no two batched regions may overlap (`VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704`). Step 4: one region for three builds in one command, and the process was killed. The test expects 0, 1,000 and 4,000, and 4,500 in all, at an alignment of 8. Batched builds sharing a region are caught ("plan: batched shares scratch"), and so are batched offsets never added ("plan: batched scratch offsets not pushed").
every region is aligned, not only the first | the header: each region "at the next multiple of" the alignment. At an alignment of 128 the test expects the second and third regions at 1,024 and 4,096, and 4,596 in all. Regions not rounded at all are caught ("plan: scratch not aligned"), and so is only the first rounded ("plan: scratch aligned once").
one at a time: every scratch offset is 0, and `scratchBytes` is the largest `buildScratch` | the header: "all share one region at offset 0, and scratchBytes is the largest build's scratch". The test expects three zeros and 3,000. The sizes added up instead are caught ("plan: shared scratch the sum").
the scratch is each build's `buildScratch`, never its `updateScratch` | `AsSizes` holds what the sizes query reported for a build, both kinds; this plan is for builds (Step 5). The test's sizes carry update sizes too, which must not be counted; counting them is caught ("plan: scratch counts updates").
an alignment of 0 is taken as 1 | the header: "An alignment of 0 is taken as 1". The test plans its three builds at 0 and expects the second region at 1,000 and 4,500 in all, and plans two builds of 1,001 and 500 bytes of scratch and expects the second at 1,001; both plans must also validate clean (Step 9). It runs in a child process on Linux, so that a division by zero fails that test alone (Step 6): a helper that divides by 0 is caught ("plan: zero alignment divides").
one structure offset and one scratch offset for every build, in the builds' order; no builds, an empty plan of 0 bytes | the header: "No builds: an empty plan, 0 bytes". The GPU test needs three offsets of each kind for its three meshes, and the test of no builds expects nothing at all. Offsets left out are caught ("plan: batched scratch offsets not pushed").

@checks Four tests that check the plan also call Step 9's `ValidateAsPlan`: the alignment of 0, the empty scene, the ranges that only meet, and the first GPU test. They pass with it.

@hint
`kAsOffsetAlignment` is in the header. One small function in an unnamed namespace, "round up to a multiple, and leave
the value as it is for an alignment of 0", serves every offset. `std::max` keeps the largest scratch size. The plan's
offset lists are `std::vector<VkDeviceSize>`: `push_back` in the builds' order.

@pseudo
RoundUp(value, alignment):                  (unnamed namespace)
    if alignment is 0: return value         (0 taken as 1)
    return (value + alignment - 1) / alignment * alignment

PlanAsMemory(builds, scratchAlignment, recording):
    plan = empty;  storage = 0;  scratch = 0
    for each build b, in order:
        storage = RoundUp(storage, 256)
        add storage to plan.structureOffsets
        storage += b.structure;  plan.storageBytes = storage
        if recording is Batched:
            scratch = RoundUp(scratch, scratchAlignment)
            add scratch to plan.scratchOffsets
            scratch += b.buildScratch;  plan.scratchBytes = scratch
        else:
            add 0 to plan.scratchOffsets
            plan.scratchBytes = max(plan.scratchBytes, b.buildScratch)
    return plan

@mine

@seen

## Step 9 · Its check {think} `std::vector<std::string> ValidateAsPlan(const AsMemoryPlan& plan, const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording);`

@job
`ValidateAsPlan` says every way a plan breaks the rules for the builds it is meant for, one sentence each, with the
numbers in it; an empty list means the plan can be used. It is given the plan, the builds, the alignment and the
recording, so it can judge any plan: `PlanAsMemory`'s, one edited by hand, or one meant for another recording. Same
file; no Vulkan call.

@idea
1. **First: does the plan cover the builds at all?** If either offset list has a different count from the builds,
   reading an offset for each build would run past the shorter list, and offsets beyond the builds mean nothing to
   check. So that is said alone, in one sentence with the three counts, and nothing else is asked.
2. **The alignment, made safe.** 0 is taken as 1 here too, as in Step 8: a remainder by 0 is a division by 0.
3. **Each build on its own: four questions.** Is its structure at a multiple of 256? Does its structure end inside the
   storage buffer? Is its scratch region at a multiple of the alignment? Does its scratch region end inside the scratch
   buffer? An end equal to the buffer's size is inside: every right plan ends exactly there. All four are asked however
   the builds are recorded: one at a time, the shared region must still hold the largest build and start on the
   alignment. The first figure has the order.
4. **Then each pair of builds, for bytes they share.** Two ranges share bytes when the later start is before the earlier
   end: take the larger of the two starts and the smaller of the two ends, and they share bytes when the first is below
   the second. Ranges that only meet, one ending where the next begins, share nothing. Structures may never share;
   scratch regions may share only when the builds take turns (the second figure, Step 4). The sentence gives the shared
   bytes, so the reader knows where to look.
5. **Everything is said, in a fixed order.** No question stops the check, except the counts. Every build's own sentences
   come first, build by build; then the pairs, 0 and 1, 0 and 2, 1 and 2, and so on, so a plan with several faults
   says all of them, and they are fixed at once.

@figure check

@figure scratch

@plan
1. `ValidateAsPlan`: when the plan's structure offsets or its scratch offsets are not exactly one for each build,
   return a list holding only the counts sentence, with the two list sizes and the number of builds in it (the rules
   below word it, and every other sentence).
2. Take the alignment as given, or `1u` when it is `0u`. Start an empty list of sentences.
3. For each build, in order, work out where its structure starts and ends (its offset, and that plus the build's
   structure size) and where its scratch region starts and ends (its scratch offset, and that plus its build-scratch
   size). Then add, in this order, a sentence when: the structure start is not a multiple of `kAsOffsetAlignment`; the
   structure end is past the plan's storage bytes; the scratch start is not a multiple of the alignment; the scratch
   end is past the plan's scratch bytes.
4. After that loop, a second one over each pair of builds, the first before the second: take the larger of their two
   structure starts and the smaller of their two structure ends; when the first is below the second, add the
   structures' sentence with those two numbers.
5. In the same pair, only when the recording is `BuildRecording::Batched`, ask the same of their two scratch regions,
   and add the scratch regions' sentence.
6. Return the list, with `std::to_string` having written every number in it.

@rules
first, when either offset list's size is not the number of builds: only "the plan has 2 structure offsets and 3 scratch offsets for 3 builds", with the three counts | the header: that sentence, "and nothing else". The test drops a structure offset, then adds a scratch offset to a plan that also has a structure at 320, and expects the one sentence each time, nothing about the 320. No count check is caught (`renders/mutations.out`, "validate: no count check"), and so is a check that goes on when there are more offsets than builds ("validate: count check goes on").
the alignment of 0 is taken as 1 here too | the header: "An alignment of 0 is taken as 1". The test validates the plan made with alignment 0, with alignment 0, and expects it clean; taking 0 as 2 is caught ("validate: alignment 0 not 1").
then, for each build in order: an offset that is not a multiple of 256, "structure 1 is at 320, not a multiple of 256" | `VUID-VkAccelerationStructureCreateInfoKHR-offset-03734`: the test [[moves]] the second structure to 320, where it overlaps nothing, and expects exactly this. The check left out is caught ("validate: 256 unchecked").
its structure's end, offset plus `structure`, past `storageBytes`: "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600" | a structure past the end of its buffer. An end equal to `storageBytes` is inside: every right plan ends exactly there, and `>=` here fails the clean plans ("validate: end >=").
its scratch offset not a multiple of the alignment: "scratch 1 is at 1000, not a multiple of 128", the alignment as taken (1 for 0) | Lesson 114, Step 5: the layer reported a scratch address off the alignment (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`). The test validates a plan made at 8 against 128, and a shared region [[moved]] to 4. The check left out is caught ("validate: scratch alignment unchecked").
its scratch end, offset plus `buildScratch`, past `scratchBytes`: "scratch 2, bytes 4000 to 4500, runs past the scratch buffer's 4400" | a region shorter than its build's scratch lets the build write past it. The check left out is caught ("validate: scratch end unchecked").
these four are asked of every build however the builds are recorded | one at a time, the shared region must still hold the largest build and start on the alignment: the test gives a one-at-a-time plan 2,000 bytes of scratch and expects "scratch 1, bytes 0 to 3000, runs past the scratch buffer's 2000". Asking the scratch questions only of batched plans is caught ("validate: scratch alignment unchecked one at a time", "validate: scratch end unchecked one at a time").
then each pair i before j (0 and 1, 0 and 2, 1 and 2, ...): with `from` the larger of the two starts and `to` the smaller of the two ends, `from < to` is "structures 0 and 1 both use bytes 256 to 320" | two structures in the same bytes overwrite each other's trees; the bytes say where to look. The test [[moves]] structure 1 to 256 and expects exactly those bytes. The question left out is caught ("validate: no structure overlap"), and so is the smaller start taken for `from` ("validate: overlap bytes wrong").
in the same pair, when the recording is `Batched`, the same question of the two scratch regions: "scratch regions 0 and 1 both use bytes 0 to 1000 in one build command" | `VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704`, and Step 4's killed process. One at a time, every region at 0 is the plan, and right (Step 4, measured): the test expects the one-at-a-time plan clean as it is, and three sentences when it is used for a batched build. Never asking is caught ("validate: scratch overlap never"), and so is asking for one-at-a-time plans too ("validate: scratch overlap always").
ranges that only meet share no byte | the header: "Two ranges that only meet share no byte". The test plans two builds whose structures meet at 256 and whose scratch regions meet at 64, and expects nothing; `from <= to` is caught ("validate: structure overlap <=").
every rule is asked; the pairs come after every build's own sentences | the header's order. The test [[moves]] structure 1 to 300, shortens the storage to 1,600 and validates a one-at-a-time plan as batched, and expects six sentences in this order: structure 1's offset, structure 2's end, then the structures' pair, then the three scratch pairs. Asking only the pairs of build 0 leaves "scratch regions 1 and 2 ..." out, and fails this test and the shared-scratch one ("validate: only build 0's pairs checked"). Asking the pairs inside the first loop would put them between the builds' sentences, where this test does not expect them (checked by reading the test, not measured). The order of the builds and of the pairs is pinned by tests that compare whole lists: scratch 1 before scratch 2 ("Scratch too small, or misaligned, is reported"), and the pairs 0 and 1, 0 and 2, 1 and 2 ("A shared-scratch plan used for a batched build is reported"). The order of the four questions inside one build is the header's, and no test has two faults in one build, so that much is checked only by reading it.

@checks The GPU test runs on the course's GPU, and is expected to pass here; on a GPU without ray queries it is skipped, and says why. Before it builds, it asks your `ValidateAsPlan`, then checks the plan with its own code (Step 6).

@hint
`std::max` and `std::min` give the later start and the earlier end. The lists' `size()` is a `size_t`, and
`std::to_string` writes every number in the sentences. A small lambda that makes "bytes A to B" serves four of them. A
second loop, after the first, over `j` from `i + 1`, visits each pair once.

@pseudo
ValidateAsPlan(plan, builds, scratchAlignment, recording):
    n = the number of builds
    if plan.structureOffsets or plan.scratchOffsets has not n:
        return only "the plan has S structure offsets and
                     C scratch offsets for N builds"
    align = 1 if scratchAlignment is 0, else scratchAlignment
    problems = an empty list
    for each build i, in order:
        at  = structureOffsets[i];  end  = at + structure
        sat = scratchOffsets[i];    send = sat + buildScratch
        at % 256 != 0 ->
            "structure I is at AT, not a multiple of 256"
        end > storageBytes ->
            "structure I, bytes AT to END, runs past the storage
             buffer's STORAGEBYTES"
        sat % align != 0 ->
            "scratch I is at SAT, not a multiple of ALIGN"
        send > scratchBytes ->
            "scratch I, bytes SAT to SEND, runs past the scratch
             buffer's SCRATCHBYTES"
        (each sentence is one string; the capitals are the numbers,
         through std::to_string)
    for each pair i < j, in order:
        from = max(the two structure starts)
        to   = min(the two structure ends)
        from < to -> "structures I and J both use bytes FROM to TO"
        if Batched: the same for the two scratch regions ->
            "scratch regions I and J both use bytes FROM to TO
             in one build command"
    return problems

@mine

@seen

## Step 10 · Building in one call {think} `~AccelerationStructure();   AccelerationStructure(AccelerationStructure&& other) noexcept;   AccelerationStructure& operator=(AccelerationStructure&& other) noexcept;   Core::Result<AccelerationStructure> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, VkAccelerationStructureTypeKHR type, std::span<const VkAccelerationStructureGeometryKHR> geometries, std::span<const VkAccelerationStructureBuildRangeInfoKHR> ranges, VkBuildAccelerationStructureFlagsKHR flags, const std::string& debugName);   Core::Result<AccelerationStructure> BuildBottomLevel(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, std::span<const BlasGeometry> geometries, std::string debugName = {});   Core::Result<AccelerationStructure> BuildTopLevel(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, std::span<const VkAccelerationStructureInstanceKHR> instances, std::string debugName = {});`

@job
`AsBuild.hpp` (given) declares `AccelerationStructure`: one acceleration structure and the buffer it lives in, owned
together, with its handle, its device address, its type and its size. Write its destructor and its two moves. Then
`Build`, which builds one structure of a given type from geometries and their ranges, one range each, and waits until
the GPU has built it; and two short functions on top of it: `BuildBottomLevel`, a bottom level from
`DescribeTriangles`' results, and `BuildTopLevel`, a top level from `MakeInstance`'s records. Each returns the
structure, or an error: `NotSupported` when the device lacks the extension's build functions, `InvalidArgument` when
there is nothing to build, each logged once; a buffer or the submission that fails comes back with its own error. They
go in the new `AsBuild.cpp`. The allocator must give device addresses (Lesson 11's `SetDeviceAddresses`).

@idea
1. **A structure and its buffer, owned together.** A structure lives inside a buffer's memory (Step 1), so it must go
   before its buffer does. The class holds both: its destructor destroys the structure, through the destroy function
   it kept from the device's functions, and the buffer, a member, frees itself afterwards, as members do once the
   destructor's body has run. The two moves take the handle and the address and leave null and 0 behind, so exactly
   one object ever destroys a structure: [Lesson 15](lesson:15#step-14)'s `Buffer` moves the same way (Step 14).
   `Build` is the class's friend, the one function that fills it.
2. **Can this device build at all?** The build functions belong to an extension: on a device made without
   `VK_KHR_acceleration_structure`, the `DeviceFunctions` the caller passes holds null for them, and calling one would
   crash. `Require` ([Lesson 10](lesson:10#step-38), Step 38) gives success when a function was loaded, or a `NotSupported`
   error, and logs nothing: the caller decides. `Build` decides it is a failure, and asks this before anything else,
   since without the extension nothing else matters: a test refuses an empty bottom level on such a device, and expects
   `NotSupported`.
3. **Is there anything to build?** No geometry, or not one range for each geometry: `InvalidArgument`. Each refusal is
   logged once, in the category `AccelerationStructure`: one small helper makes the `Error` from a code and a sentence,
   writes it with `LogError()` and a `LogCategoryName` ([Lesson 05](lesson:5#step-14), Step 14; an error into the log,
   [Lesson 10](lesson:10#step-16), Step 16), and returns it.
4. **Ask the sizes.** `vkGetAccelerationStructureBuildSizesKHR`, given the build's description (its type, its flags,
   the mode "build", the geometries) and each range's primitive count, gives the structure's size and the build's
   scratch size, as [Lesson 115](lesson:115#step-11)'s App A asked them by hand (Step 11).
5. **The structure, in a buffer of its own.** `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10; its `Build`, Step 14,
   gives a `Buffer` or an error) makes a device-local buffer of exactly the structure's size. Its usage says what it
   is for: acceleration-structure storage, because a structure may only be placed in such a buffer, and a shader
   device address, because asking the structure's address needs it. `vkCreateAccelerationStructureKHR` places the
   structure at offset 0. A name, when one is given, goes on it with `SetObjectName` ([Lesson 15](lesson:15#step-11), Step 11).
6. **Scratch, at an aligned address.** A second buffer, for storage and with a device address, of the build's scratch
   size plus the device's `minAccelerationStructureScratchOffsetAlignment` (read with `vkGetPhysicalDeviceProperties2`,
   0 taken as 1). Its address comes from `DeviceAddress` ([Lesson 15](lesson:15#step-18), Step 18: the address, or an error),
   rounded up with your `AlignUp` ([Lesson 114](lesson:114#step-10), Step 10): the extra bytes are the room that rounding up
   may take. The scratch is needed only while the build runs, so it is a local of `Build`, freed when it returns,
   after the wait.
7. **One submission, waited for: barrier, build, barrier.** `ImmediateSubmit`
   ([Lesson 15](lesson:15#step-16), Step 16) records with the function it is given, submits, and waits for the GPU,
   or returns an error. Inside, the build sits between two barriers made by `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25).
   The build itself is one description, and a pointer to its ranges.
   The barrier after it goes from this build's writes to the structure reads of every later command: a top level built
   from this structure, a shader that traces. Waiting on a fence does not make the GPU's writes visible to later GPU
   work (Lesson 115, Step 11: a fence signal's "second access scope is empty"), so this barrier is needed, waited for
   or not.
   The barrier before it goes from earlier builds' structure writes to this build's reads, both at the build stage. A
   top level reads its bottom levels while it builds. Bottom levels made by `Build` are already covered, by the
   barrier each of their own builds ended with; the barrier before is for a bottom level that other code built and
   put no barrier after, such as an app's own build command.
   It names reads only, where Step 1's barrier between builds that share a scratch region names reads and writes:
   every `Build` has a scratch buffer of its own, so no build here touches another's scratch.
8. **The address last.** `vkGetAccelerationStructureDeviceAddressKHR` gives the address an [[instance]] record points
   at: the `blas` of `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9).
9. **The bottom level: the geometries as they come.** `BuildBottomLevel` copies each `BlasGeometry`
   (`DescribeTriangles`' result, [Lesson 114](lesson:114#step-8), Step 8) into a list of geometries and a list of ranges, and
   builds a bottom level of them, for fast tracing: a structure is traced many times for each time it is built.
10. **The top level: the records in a buffer first.** A top level reads its [[instance]] records from device memory.
    No records: `InvalidArgument`, logged, before anything else. Otherwise a host-visible buffer, made for build input
    and with a device address, 15 bytes larger than the records, which go at its first address that is a multiple of
    16, written by `Write` ([Lesson 15](lesson:15#step-15), Step 15) at that offset: [[instance]] data must start on a multiple
    of 16, and a buffer's address need not be one (on your AMD RX 9070 XT, the records' buffers of three apps of
    Lessons 115 and 116 were not, and those apps stopped; they now do the same as this). One geometry of type "[[instances]]" points
    there, its range counts the records, and the build is a top level, for fast tracing.

@figure build

@plan
1. In `AsBuild.cpp`, inside the RayTracing module's namespace, an unnamed namespace with two [[helpers]]. The first takes an
   error code and a sentence, makes an `Error` of them, logs it with `LogError()` in the category
   `"AccelerationStructure"`, and returns it. The second chains the acceleration structure properties into
   `vkGetPhysicalDeviceProperties2` for a physical device, and returns its minimum scratch offset alignment.
2. The destructor: when the handle is not null and a destroy function was kept, call it with the device and the
   handle.
3. The move constructor: copy the device, the destroy function, the type and the size; take the handle and the address
   with `std::exchange`, leaving `VK_NULL_HANDLE` and `0u` behind; move the buffer. The move assignment, unless the
   object is assigned to itself: first destroy its own structure as the destructor does, then the same.
4. `Build`: when `Require()` on the functions fails for `"vkCmdBuildAccelerationStructuresKHR"`, return the first
   helper's `NotSupported`. When there are no geometries, or not as many ranges as geometries, its `InvalidArgument`.
5. Describe the build in a `VkAccelerationStructureBuildGeometryInfoKHR`: its structure type, the type, the flags, the
   mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR`, the geometries and their count. Gather the ranges' primitive
   counts into a list, and ask `vkGetAccelerationStructureBuildSizesKHR`, through the functions, for
   `VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR`.
6. Make the storage buffer with `BufferBuilder`: the structure's size, the usages
   `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`,
   `MemoryUsage::DeviceLocal`, the debug name. If it fails, return its error; otherwise keep it in a new
   `AccelerationStructure`.
7. Create the structure on that buffer with `vkCreateAccelerationStructureKHR`: the buffer, the structure's size, the
   type. If that fails, return a `VulkanCallFailed` error naming the call, with its result, logged. Then keep the
   device, the destroy function, the type and the size, and name the structure with `SetObjectName()` when a name was
   given.
8. Make the scratch buffer: the scratch size plus the alignment (the second helper's, at least `1u`), the usages
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, device-local; ask its
   `DeviceAddress()`. Either failing, return its error. Give the description the structure as its destination and, as
   its scratch address, `AlignUp()` of the buffer's address to the alignment.
9. Call `ImmediateSubmit()` with a function that records: a memory barrier from
   `VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR` with `VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR`
   to the same stage with `VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR`; `vkCmdBuildAccelerationStructuresKHR`
   with the one description and a pointer to the first range; a memory barrier from the build stage's structure writes
   to `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` with structure reads. If the submission fails, return its error.
10. Ask `vkGetAccelerationStructureDeviceAddressKHR` for the structure's address, keep it, and return the structure.
11. `BuildBottomLevel`: copy each geometry's geometry and range into two lists, and return what `Build()` gives for
    them with `VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR`, `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`
    and the name.
12. `BuildTopLevel`: with no records, return the first helper's `InvalidArgument`. Make a host-visible buffer of the
    records' bytes plus `15u`, the usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
    `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; ask its address; round that up to a multiple of `16u` with `AlignUp()`;
    `Write()` the records at the distance between the two addresses. Anything failing, return its error.
13. Describe one geometry: its structure type, the geometry type `VK_GEOMETRY_TYPE_INSTANCES_KHR`, its [[instances]] data's
    structure type, and the rounded address as the data; and one range whose primitive count is the number of
    records. Return what `Build()` gives for them with `VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR`, for fast
    tracing, and the name.

@rules
== The class
the destructor destroys the structure, when there is one | a structure never destroyed is still alive when its device is destroyed: "All child objects created on device that can be destroyed or freed must have been destroyed or freed prior to destroying device" (`VUID-vkDestroyDevice-device-05137`, in the 1.4.357 registry). The GPU test fails on any validation error. The structure never destroyed (`renders/mutations.out`, "10 class: the structure never destroyed"; the whole output of each changed run is kept in `renders/mutkeep/`, in a file named after the change, here `10_class_the_structure_never_destroyed.txt`, and every layer report quoted in these rules is from the file of the change named beside it): at the device's end the layer 1.4.357 reported "has 3 leaked objects that have not been destroyed", the test's three structures, and the test failed.
the moves leave `VK_NULL_HANDLE` and 0 behind | otherwise two objects destroy one structure. `Build` returns its object by moving it, so the first destruction would come before the caller ever used it; the GPU test also moves the top level once and traces with the moved one. A move constructor that leaves the handle behind: "10 class: a move leaves the handle behind". No test assigns one structure to another, so the move assignment is checked only by reading it ("10 class: a move assignment leaves the handle behind (passes)").
== The refusals
the extension's build functions are asked first: missing, `NotSupported`, logged once | the header's "What must hold". The second test calls `BuildBottomLevel` with no geometries on a device without the extension, and expects `NotSupported`: "10 build: the functions never asked".
no geometry, or not one range for each geometry: `InvalidArgument`, logged once | the header. No test builds with the functions present and nothing to build, so this is checked only by reading it ("10 build: no geometries accepted (passes)").
each refusal is logged once, in the category `AccelerationStructure` | the header: "logged once (category AccelerationStructure)". The second test makes two refusals and expects exactly two log records: a refusal not logged is caught ("10 build: a refusal not logged"). The category itself is checked only by reading it.
`BuildTopLevel` with no records: `InvalidArgument`, logged once, before `Build` asks anything | the header: "No [[instances]] is InvalidArgument, logged". The second test calls it on a device without the extension and expects `InvalidArgument`, which only this order gives: "10 top: no [[instances]] not refused".
== The build
the sizes are asked with each range's primitive count | the header. A structure made for fewer primitives than are built is too small for its build ("10 build: sizes for one primitive"): the layer 1.4.357 reported that `dstAccelerationStructure` "was created with size (152), but an acceleration structure build with corresponding ppBuildRangeInfos[0] requires a minimum size of (208)", and that the scratch range "has no buffer(s) associated that are valid": the scratch buffer was sized by the same one-primitive query, so it is too small too ("The scratch size (41256) does not fit in any buffer"; `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12258`, in the 1.4.357 registry; 1.3.275's has no such rule). Both reports are on `vkCmdBuildAccelerationStructuresKHR`, and the tests' messenger returns `VK_TRUE`, so the layer skipped that call: no build ran, and the ray query hit nothing.
the structure's buffer is exactly the structure's size, with acceleration-structure storage and shader device address usage; the structure at offset 0 | the header. "buffer must have been created with the VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR usage flag set" (`VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614`, in the 1.4.357 registry); asking its address needs the device-address usage (`VUID-vkGetAccelerationStructureDeviceAddressKHR-pInfo-09542`, in the 1.4.357 registry; 1.3.275's has no such rule). The storage usage left out ("10 build: storage without structure usage"): the layer 1.4.357 reported `vkCreateAccelerationStructureKHR`, and the tests' messenger returns `VK_TRUE`, so the layer stopped the call: it returned `VK_ERROR_VALIDATION_FAILED`, no structure was made, and `BuildBottomLevel` failed with "vkCreateAccelerationStructureKHR". That run's log also holds the error `Build` made, "VulkanCallFailed: vkCreateAccelerationStructureKHR -> VK_ERROR_VALIDATION_FAILED", in the category AccelerationStructure; no test expects this failure or its log line, so the error's code and its logging are checked only by reading it. The device-address usage left out ("10 build: storage without device-address usage"): the layer 1.4.357 reported `vkGetAccelerationStructureDeviceAddressKHR` and, with the tests' messenger, skipped it, so the address came back 0, and the GPU test's check that it is not 0 failed. The buffer being exactly the structure's size, and the structure at offset 0, have no change of their own: checked only by reading it.
the scratch buffer has storage-buffer and shader device address usage, and is the scratch size plus the alignment | the header. The scratch address must come from a buffer made with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-12261` in 1.4.357; `pInfos-03674` in 1.3.275). The storage usage left out ("10 build: scratch without storage usage"): the layer 1.4.357 reported that `pInfos[0].scratchData.deviceAddress` "has no buffer(s) associated that are valid", once for each of the test's three builds, on `vkCmdBuildAccelerationStructuresKHR`; the tests' messenger returns `VK_TRUE`, so the layer skipped each build, and the ray query hit nothing. The buffer made of the scratch size alone ("10 build: scratch buffer without the extra alignment (passes)"): every test passes, and the layer 1.4.357 reported nothing. On the course's GPU the alignment is 8 and the buffers' addresses were already multiples of it (the next rule's change, the address not rounded, drew no report either), so rounding up took none of the extra room; on a GPU where it does, the scratch would run past a buffer made without it. Checked only by reading it.
the scratch address is the buffer's address rounded up to the alignment with `AlignUp` | the header; "its scratchData.deviceAddress member must be a multiple of" the alignment (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`), and Lesson 114, Step 5 measured the layer reporting it. The address not rounded ("10 build: scratch address not aligned"): every test passes, and the layer 1.4.357 reported nothing. No test here can see it on the course's GPU, whose alignment is 8; the specification allows one as large as 256 (Lesson 114, Step 5). Checked only by reading it.
one `ImmediateSubmit`: a barrier from build-stage structure writes to build-stage structure reads, the build, then a barrier from build-stage structure writes to structure reads at every stage | the header. The barrier after the build makes its writes visible to whatever reads the structure next, a top level built from it or a shader that traces; a fence does not (Station 7). The barrier before it does the same for a bottom level that other code built with no barrier after; for bottom levels `Build` made, their own second barrier has already done it. Both barriers left out ("10 build: no barriers"): every test passes, and the layer 1.4.357, its synchronization checks on in the GPU test, reported nothing, as Lesson 115 measured for its app's barrier (Step 11). No test can see it: checked only by reading it.
the structure's address is asked with `vkGetAccelerationStructureDeviceAddressKHR` and kept | the header calls `Address()` "What an instance's blas and a shader's acceleration-structure descriptor point at". The GPU test requires an address that is not 0 and puts each bottom level's in its [[instances]]: "10 build: the address never asked".
== The two levels
`BuildBottomLevel` builds a bottom level, for fast tracing, from each geometry's geometry and range | the header: "built for fast tracing (PREFER_FAST_TRACE)". Built as a top level ("10 bottom: built as a top level"): the layer 1.4.357 reported at the sizes query "If type is VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, the geometryType member of elements of either pGeometries or ppGeometries must be VK_GEOMETRY_TYPE_INSTANCES_KHR" (`VUID-VkAccelerationStructureBuildGeometryInfoKHR-type-03789`); the tests' messenger returns `VK_TRUE`, so the layer skipped the sizes query and the sizes stayed 0; the structure's buffer was then asked for 0 bytes, the framework's assertion "a buffer of 0 bytes" ended the run, and the test crashed: "the run stopped at the crash". (That run had 22 tests, this lesson's 18 and four of the test framework's own, and printed "16 of 22 passing.   5 not run"; `TestEngine.bat 118` runs 18.) Fast build in place of fast trace builds a right structure that is slower to trace, and no test measures speed: checked only by reading it ("10 bottom: built for a fast build (passes)").
the records go in a host-visible buffer with build-input and shader device address usage | the header; every buffer a build reads by address "must have been created with the VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR usage flag set" (`VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673`, in the 1.4.357 registry's wording). Left out ("10 top: [[instances]] without build-input usage"): the layer 1.4.357 reported that `pInfos[0].pGeometries[0].geometry.instances.data.deviceAddress` "has no buffer(s) associated that are valid", on `vkCmdBuildAccelerationStructuresKHR`; the tests' messenger returns `VK_TRUE`, so the layer skipped that call: the top level was never built, and the ray query hit nothing.
the records start at a multiple of 16, in a buffer made 15 bytes larger | the header; the [[instance]] data's address "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`). Written at the buffer's own address instead ("10 top: [[instances]] not at a multiple of 16"): every test passes, and the layer 1.4.357 reported nothing. No test here can see it on the course's GPU; another GPU's buffer addresses need not be multiples of 16, and on your AMD RX 9070 XT three apps' records' buffers were not. Checked only by reading it.
one geometry of type `VK_GEOMETRY_TYPE_INSTANCES_KHR` at that address, its range's primitive count the number of records, built as a top level for fast tracing | the header: "the one geometry is of type [[INSTANCES]], its range's primitiveCount the number of [[instances]]". The GPU test traces three [[instances]] and checks a pixel on each: counting one, "10 top: one [[instance]] counted".

@checks Both tests need a GPU; the first also needs ray queries, and on a GPU without them it is skipped, and says why. It runs on the course's GPU, and is expected to pass here, with the validation layer and its synchronization checks on.

@hint
The handle and the address move with `std::exchange(other.structure_, VK_NULL_HANDLE)`, and the buffer, a
`std::optional<Resources::Buffer>`, with `std::move`. A builder's calls chain: `BufferBuilder().SetSize(...)`, then
`.AddUsage(...)`, `.SetMemory(...)`, `.Build(device, allocator)`. The properties come back through a
`VkPhysicalDeviceProperties2` whose `pNext` points at a `VkPhysicalDeviceAccelerationStructurePropertiesKHR`.
`vkCmdBuildAccelerationStructuresKHR` takes an array of pointers to range arrays, one for each description: for one
description, the address of a pointer to the first range. `std::as_bytes` turns the span of records into the bytes
`Write` takes; `size_bytes()` is how many there are.

@pseudo
Refuse(code, sentence):           (unnamed namespace)
    error = Error{code, sentence}
    log it: LogError, category "AccelerationStructure"
    return error

~AccelerationStructure:  if structure and destroy: destroy it
move:   copy device, destroy, type, size; move buffer;
        structure, address = exchange with null, 0
        (assignment: not to itself; destroy own first)

Build(device, allocator, pool, functions, type, geometries,
      ranges, flags, name):
    functions lack vkCmdBuildAccelerationStructuresKHR ->
        Refuse(NotSupported, ...)
    no geometries, or counts differ -> Refuse(InvalidArgument, ...)
    info = {type, flags, mode BUILD, geometries}
    sizes = BuildSizes(DEVICE, info, each range's primitiveCount)
    storage = buffer(structure size, AS_STORAGE | DEVICE_ADDRESS,
                     device-local, name)          failed -> its error
    structure = Create(storage, size, type)       failed -> logged
    keep device, destroy, type, size; name it if named
    align = max(scratch alignment, 1)
    scratch = buffer(scratch size + align,
                     STORAGE_BUFFER | DEVICE_ADDRESS)  failed -> error
    info.dst = structure
    info.scratch = AlignUp(scratch's address, align)
    ImmediateSubmit:
        barrier BUILD/AS_WRITE -> BUILD/AS_READ
        build(info, &ranges)
        barrier BUILD/AS_WRITE -> ALL_COMMANDS/AS_READ
    failed -> its error
    address = the structure's device address
    return it

BuildBottomLevel(..., geometries, name):
    the geometries' geometry and range, in two lists
    return Build(..., BOTTOM_LEVEL, lists, PREFER_FAST_TRACE, name)

BuildTopLevel(..., instances, name):
    none -> Refuse(InvalidArgument, ...)
    input = host buffer(bytes + 15, BUILD_INPUT_READ_ONLY |
                        DEVICE_ADDRESS)
    at = AlignUp(input's address, 16)
    write the records at at - input's address
    geometry: INSTANCES, data at;  range: count = instances
    return Build(..., TOP_LEVEL, geometry, range,
                 PREFER_FAST_TRACE, name)

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 118)
TestEngine.bat 118
REM this lesson and every one before it
TestEngine.bat 118 upto
```

@tests
Structures start at multiples of 256 | 256
The storage buffer ends where the last structure does | the storage
Batched builds get scratch regions of their own | batched
Scratch regions follow the device's alignment | the alignment
Builds one at a time share one scratch region | one at a time
An alignment of 0 is taken as 1 | 0 as 1
A correct plan validates clean, batched or not | clean
A shared-scratch plan used for a batched build is reported | shared scratch
A structure at an offset that is not a multiple of 256 is reported | the offset
Overlapping structures and a buffer too small are reported | overlap
Scratch too small, or misaligned, is reported | scratch
Ranges that only meet share no byte | meeting
Every problem is said, each build's first, then the pairs | every problem
A plan that does not cover every build is reported, and nothing else | the counts
No builds, no memory | empty
On the GPU: three structures in one buffer, built in one command, as the plan places them | on the GPU
BuildBottomLevel and BuildTopLevel make a scene a ray query hits where its [[instances]] are | built in one call
A build without the extension, or without [[instances]], is refused, and says why | refused

**Done when** all 18 pass, and `TestEngine.bat 118 upto` passes too. Two need a GPU with ray queries, and a third a
GPU; elsewhere they are skipped, and say why.

Of 45 small changes to the reference implementation's code for this lesson, 38 were caught by these tests, one of them
by a crash that ended the run. Seven were not: the four marked "(passes)", as expected, and three that break a rule no
test can see on the course's GPU (the scratch address not rounded, no barriers, the [[instance]] records not at a
multiple of 16). Step 10's rules say each of the seven is checked only by reading it (`renders/mutations.py`,
`renders/mutations.out`; each run's whole output is in `renders/mutkeep/`; all 45 were run together on 23 November).
Those runs link this lesson's 18 tests with four of the test framework's own, so their counts are out of 22, and they
ran with the validation layer 1.4.357 on lavapipe and the tests' messenger, which returns `VK_TRUE`: the layer skips
each call it reports.

@box At work
A renderer suballocates its acceleration structures from a few large buffers, often one for the static scene and one
that is rebuilt each frame, and batches the builds of a frame into one command with a scratch region each; the scratch
buffer is sized for the largest batch and kept, since it is needed again every frame. Compacted structures, Lesson 116's,
are copied into one buffer kept for compacted structures, packed by the same 256-byte rule. That is common practice,
not measured here.
@end

# Where this shows up next

- [Lesson 119](lesson:119) is the ray tracing pipeline builder. Its warm-up is this lesson's fixit: a placement that
  puts two structures in the same bytes.
- [Lesson 120](lesson:120#step-9) is the first to call `BuildBottomLevel` and `BuildTopLevel`: its app builds its
  scene with them (Step 9).
