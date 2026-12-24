lesson: 118
title: AS memory management
emoji: 🗄️
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 117, about ten minutes. A colleague's frame decision refits a sunflower head that grew. Before
you open a hint, say what a refit keeps from the last build.

@fixit 117a

# Before you start

@outcome
A plan for the memory of many acceleration structures: all of them in one storage buffer, each at an offset the
specification allows. The scratch of their builds goes in one buffer, shared or not by how the builds are recorded. A
check tests any plan against those rules. Measured first, on the course's GPU: three bottom levels in one buffer,
placed as planned and packed end to end, built in one command. Then one scratch region for all three, built in one
command and one at a time. Then `AsMemory.cpp` with the plan and its check, and `AsBuild.cpp`: one structure built in
one call, bottom level or top, kept in the framework for the apps that follow.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One buffer for many structures {background}

**What it is for.** An acceleration structure ([Lesson 114](lesson:114#step-1), Step 1) is the tree the GPU builds over
geometry so a ray visits only what it might hit. A bottom level holds meshes; a top level holds [[instances]] of
bottom levels. Each lives inside a buffer. Until now each structure had a buffer of its own
([Lesson 115](lesson:115#step-11), Step 11; [Lesson 116](lesson:116#step-16), Step 16). A scene can have many bottom
levels, and a `VkBuffer` each is as many objects to create, align and keep. One buffer can hold every structure.

**Where it sits.** Two buffers, then. The **storage buffer** holds the structures. Its name follows the usage it needs,
`VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR`; it is not a storage buffer in [Lesson 17](lesson:17)'s
sense, one a shader reads and writes.

The **scratch buffer** holds each build's **scratch**: GPU memory a build works in while it runs and leaves behind.
One query gives both sizes, as [Lesson 115](lesson:115#step-11)'s App A asked them by hand (Step 11).

A **plan** says where each structure and each scratch region goes, as an offset from its buffer's start.

**One plan, by numbers.** Step 2's three structures are 320, 208 and 152 bytes. The specification allows a structure
only at an offset that is a multiple of 256 (`VUID-VkAccelerationStructureCreateInfoKHR-offset-03734`: "offset must be
a multiple of 256 bytes").

| Structure | Bytes | Packed end to end | At multiples of 256 |
|---|---|---|---|
| arrow | 320 | 0 | 0 |
| square | 208 | 320 | 512: the first multiple of 256 at or after 320 |
| triangle | 152 | 528 | 768: the first at or after 512 + 208 = 720 |
| the buffer | | 680 bytes | 920 bytes |

Scratch has a rule of its own. To record a command is to write it into a command buffer, which runs only when it is
submitted ([Lesson 15](lesson:15#step-4), Step 4). Builds recorded in one `vkCmdBuildAccelerationStructuresKHR` run
together, and
"The range of memory backing the scratchData member of any element of pInfos that is accessed by this command must not
overlap the memory backing the scratchData member of any other element of pInfos, which is accessed by this command"
(`VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704`). A barrier is a command that makes later GPU work
wait for earlier work and see its writes ([Lesson 26](lesson:26#step-2), Step 2). Builds recorded one at a time, a
barrier after each, take turns and can share one region. Each region also starts on the device's
`minAccelerationStructureScratchOffsetAlignment`, 8 on the course's GPU ([Lesson 114](lesson:114#step-5), Step 5).

@figure storage

## Step 2 · Measured: three structures, one buffer, one command {background}

An arrow, a square and a triangle: each bottom level's size asked for, the three placed in one storage buffer at
multiples of 256. Their scratch regions follow one another at the device's alignment, and one command builds all
three. Then a top level of one [[instance]] of each, and one ray per pixel, cast with a **ray query**: a shader asks
the top level what the ray hits ([Lesson 114](lesson:114#step-1), Step 1). The program, in plain Vulkan, is not in
your copy: it holds Step 8's answer. What it printed is `renders/make.out`. It ran with the validation layer 1.4.357 on
lavapipe (llvmpipe, LLVM 21.1.7, a software GPU; Vulkan 1.4.318), the course's GPU. Its messenger returns `VK_FALSE`:
the layer reports a call, and the call still goes on to the GPU.

@terminal renders/make.out 1-9

@image 118-right.png The three structures from one buffer, traced, four times as large.

920 bytes of storage hold 680 bytes of structures. The scratch is {os|far larger, 123,808|larger, 1,056} bytes for the three builds, and
is needed only while they run.

## Step 3 · Measured: packed end to end {background}

@terminal renders/make.out 10-18

The square at 320 and the triangle at 528: the layer 1.4.357 reported both, by Step 1's rule (03734), and the picture
was the same, pixel for pixel.

## Step 4 · Measured: one scratch region for the three {background}

@terminal renders/make.out 19-32

@figure scratch

{os||The figure has the Windows recording's sizes. }Case 3 gives all three builds one region of {os|41,368|472} bytes, the largest build's, at 0, in one command. The layer 1.4.357
reported Step 1's scratch rule (`renders/words.out`), the call went on, and the process then crashed with exception
0xC0000005, an access violation: it touched memory it had no right to. Each case runs in a process of its own, so
case 4 still ran.

Case 4 records the same three builds one at a time: three commands, each followed by a barrier. Each barrier goes
from the build stage's acceleration-structure writes to the build stage's reads and writes: the stage and the two
access types the specification names for scratch accesses (paraphrased here, not quoted). The picture is Step 2's,
pixel for pixel, and the layer reported no error. Its synchronization checks were off in this program, so its silence
says nothing about the barrier.

## Step 5 · What the framework decides {background}

The framework makes the plan (Step 8), checks any plan (Step 9), and builds one structure in one call, a submission
of its own, waited for (Step 10). The geometry, the [[instances]] and the build flags stay the caller's.

**Offsets count from each buffer's start.** An aligned offset gives an aligned address only if the buffer's address is
aligned too. So the caller makes the scratch buffer `scratchBytes` plus the alignment, and rounds its address up with
`AlignUp` ([Lesson 114](lesson:114#step-10), Step 10).

## Step 6 · How the framework is checked here {background}

Fifteen tests run the plan and its check on the CPU. One runs them on the GPU: Step 2's three meshes placed by your
plan, built in one command, traced. Before it builds, it asks your `ValidateAsPlan`, then checks the plan with its own
code, and builds nothing whose structures or scratch regions share bytes (Step 4).

Two tests check Step 10's functions:

- two bottom levels and a top level of three [[instances]] built with them, then one ray per pixel, with the
  validation layer and its synchronization checks on;
- two calls on a device made without the extension, each refused and logged once.

# Part 2 · Where the code goes

## Step 7 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/AsMemory.cpp` (new) | the plan; its check | 8, 9 |
| `frg/src/RayTracing/AsBuild.cpp` (new) | `AccelerationStructure`'s destructor and moves; `Build`, `BuildBottomLevel`, `BuildTopLevel` | 10 |

`AsMemory.hpp` is given, with `kAsOffsetAlignment` (256), `AsSizes`, `AsMemoryPlan`, `BuildRecording` and the sentences
`ValidateAsPlan` gives; `AsBuild.hpp` is given, with the class `AccelerationStructure` and its accessors. Both files
put their definitions inside `namespace FRG::RayTracing`, after their `#include` lines (`frg/src/README.md` shows the
shape). `AsMemory.cpp` uses nothing from another module. `AsBuild.cpp` uses six (Core, Devices, GpuMemory, Resources,
Commands and Sync), each named with a `using namespace` line above its namespace, so that `Result`, `Device`,
`BufferBuilder` and the rest need no module in front of them. Run `TestEngine.bat 118` before writing anything: all 18
tests wait.

@terminal sim/step-0.txt 43-58

# Part 3 · Build it

## Step 8 · The plan {think sim=8} `AsMemoryPlan PlanAsMemory(const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording);`

`PlanAsMemory` places a list of builds in the two buffers. Each build is given as an `AsSizes`: what
`vkGetAccelerationStructureBuildSizesKHR` reported for it, the structure's bytes, `buildScratch` and `updateScratch`.
The plan, an `AsMemoryPlan`, holds an offset for each structure and for each scratch region, in the builds' order, and
the bytes each buffer needs.{os|| The scratch sizes in this example are the ones Step 2 printed on Windows.}

```
std::vector<AsSizes> three = {{320u, 41368u, 0u}, {208u, 41256u, 0u}, {152u, 41184u, 0u}};   // Step 2's sizes
AsMemoryPlan a = PlanAsMemory(three, 8u, BuildRecording::Batched);
    // a.structureOffsets 0, 512, 768        a.storageBytes 920: 768 + 152
    // a.scratchOffsets 0, 41368, 82624      a.scratchBytes 123808: 82624 + 41184
AsMemoryPlan b = PlanAsMemory(three, 8u, BuildRecording::OneAtATime);
    // b.structureOffsets 0, 512, 768        b.storageBytes 920
    // b.scratchOffsets 0, 0, 0              b.scratchBytes 41368, the largest
```

**The contract.** Each structure starts at the first multiple of 256 at or after the end of the one before, the first
at 0; `storageBytes` is where the last ends. Batched, each scratch region does the same at the alignment and
`scratchBytes` is where the last ends; one at a time, every region is at 0 and `scratchBytes` is the largest
`buildScratch`.

Further cases, each a test's. The tests' three builds are 320, 1,000 and 130 bytes of structure, with 1,000, 3,000 and
500 of build scratch (and 100, 300 and 50 of update scratch, which no plan here counts):

| Alignment, recording | Structure offsets, `storageBytes` | Scratch offsets, `scratchBytes` |
|---|---|---|
| 8, batched | 0, 512, 1536; 1666 | 0, 1000, 4000; 4500 |
| 128, batched | 0, 512, 1536; 1666 | 0, 1024, 4096; 4596: every region rounded, not only the first |
| 8, one at a time | 0, 512, 1536; 1666 | 0, 0, 0; 3000 |
| 0, batched | 0, 512, 1536; 1666 | 0, 1000, 4000; 4500: 0 taken as 1 |
| no builds | none; 0 | none; 0 |

@byhand
Q: Two builds, each 256 bytes of structure, with 1,001 and 500 bytes of scratch, alignment 0, batched. Where does each go?
A: Structures at 0 and 256, 512 bytes: the first ends on a multiple, so no gap. Scratch at 0 and 1,001, 1,501 bytes: 0 is taken as 1, and rounding to 1 [[moves]] nothing. The test "An alignment of 0 is taken as 1" checks the 1,001.
Q: A version that adds `updateScratch` where `buildScratch` belongs. The first row?
A: Regions at 0, 104 and 408, 458 bytes in all: 100 rounds up to 104, 404 to 408. "Batched builds get scratch regions of their own" fails (`renders/mutations.out`, "plan: scratch counts updates").
Q: A version that rounds `storageBytes` up to 256 as well?
A: 1,792 where 1,666 is right. Nothing after the last structure is ever used. "The storage buffer ends where the last structure does" fails ("plan: storage the sum, rounded").
Q: A version that rounds the scratch place only while it is still 0. The second row?
A: 0, 1,000 and 4,000, 4,500 in all: right for alignment 8, wrong for 128. "Scratch regions follow the device's alignment" fails{os||, and so does the GPU test that builds three structures in one buffer} ("plan: scratch aligned once").
Q: A version whose rounding divides by the alignment without asking for 0 first. The fourth row?
A: The test "An alignment of 0 is taken as 1" crashes. TestEngine prints `CRASHED  An alignment of 0 is taken as 1` and {os|`Divide by zero error`|`SIGFPE - Floating point error signal`}, an integer division by zero, and the run stops there: "5 of 18 passing.   12 not run: the run stopped at the crash." (`renders/mutations.out`, "plan: zero alignment divides").

**Also required.** No Vulkan call: the plan is arithmetic, made before any buffer exists, and it cannot fail.

@details Need a reminder? A helper only this file sees
A function inside `namespace { ... }`, an unnamed namespace, is visible in its own `.cpp` file and nowhere else, so its
name cannot clash with another file's. Lesson 05's `Log.cpp` keeps its small [[helpers]] that way.
@end

**Write** `PlanAsMemory`, in the new `AsMemory.cpp`.

@nudge
Going through the builds once, in order, what must you remember from one build to the next, for each buffer?

@nudge
One step of rounding serves every offset. What should it give for an alignment of 0?

@mine

@seen Five pass: the plan's own tests. The other thirteen wait for `ValidateAsPlan` (Step 9) and Step 10's functions.

## Step 9 · Its check {think sim=9} `std::vector<std::string> ValidateAsPlan(const AsMemoryPlan& plan, const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording);`

`ValidateAsPlan` says every way a plan breaks the rules for the builds it is meant for, one sentence each, with the
numbers in it; an empty list means the plan can be used. It judges any plan: `PlanAsMemory`'s, one edited by hand, or
one meant for the other recording. The sentences are the header's, word for word.{os|| The scratch sizes are again the ones Step 2 printed on Windows.}

```
std::vector<AsSizes> three = {{320u, 41368u, 0u}, {208u, 41256u, 0u}, {152u, 41184u, 0u}};   // Step 2's sizes
AsMemoryPlan p = PlanAsMemory(three, 8u, BuildRecording::Batched);
std::vector<std::string> said = ValidateAsPlan(p, three, 8u, BuildRecording::Batched);    // said: empty
p.structureOffsets[1] = 320u;                                     // the square packed end to end, as in Step 3
said = ValidateAsPlan(p, three, 8u, BuildRecording::Batched);
    // said: "structure 1 is at 320, not a multiple of 256"
AsMemoryPlan shared = PlanAsMemory(three, 8u, BuildRecording::OneAtATime);
said = ValidateAsPlan(shared, three, 8u, BuildRecording::OneAtATime);                    // said: empty
said = ValidateAsPlan(shared, three, 8u, BuildRecording::Batched);                       // Step 4's mistake
    // said: "scratch regions 0 and 1 both use bytes 0 to 41256 in one build command"
    //       "scratch regions 0 and 2 both use bytes 0 to 41184 in one build command"
    //       "scratch regions 1 and 2 both use bytes 0 to 41184 in one build command"
```

The square at 320 runs to 528 and overlaps nothing, so its offset is the only fault. Two ranges **share bytes** when
the larger of their starts is below the smaller of their ends; those two numbers are the bytes the sentence names.
Ranges that only meet, one ending where the next begins, share none.

**The contract.** When either offset list is not one entry per build, only the counts sentence. Otherwise, for each
build in order:

- its structure's offset not a multiple of 256;
- its end past `storageBytes`;
- its scratch offset not a multiple of the alignment (0 taken as 1);
- its scratch end past `scratchBytes`.

Then, for each pair i before j: structures that share bytes, and, only when batched, scratch regions that share bytes.

Further cases, each a test's, on the tests' three builds planned at 8:

| The plan | What `ValidateAsPlan` says |
|---|---|
| batched, a structure offset dropped | "the plan has 2 structure offsets and 3 scratch offsets for 3 builds", alone |
| batched, structure 1 at 320, and a fourth scratch offset | "the plan has 3 structure offsets and 4 scratch offsets for 3 builds", alone |
| batched, structure 1 at 256 | "structures 0 and 1 both use bytes 256 to 320" |
| batched, `storageBytes` 1600 | "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600" |
| batched, `scratchBytes` 4400 | "scratch 2, bytes 4000 to 4500, runs past the scratch buffer's 4400" |
| batched, judged at alignment 128 | "scratch 1 is at 1000, not a multiple of 128", "scratch 2 is at 4000, not a multiple of 128" |
| one at a time, `scratchBytes` 2000 | "scratch 1, bytes 0 to 3000, runs past the scratch buffer's 2000" |
| one at a time, scratch 2 at 4 | "scratch 2 is at 4, not a multiple of 8" |
| two builds of 256 bytes and 64 of scratch, batched | nothing: they meet at 256 and at 64 |
| batched, planned and judged at alignment 0 | nothing: 0 is taken as 1 |
| no builds, the empty plan | nothing |

@byhand
Q: The one-at-a-time plan with structure 1 at 300 and `storageBytes` 1600, judged as batched. What is said, in order?
A: Six sentences: "structure 1 is at 300, not a multiple of 256", "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600", "structures 0 and 1 both use bytes 300 to 320", then the three scratch pairs, 0 to 1000, 0 to 500 and 0 to 500. Each build's own sentences first, then the pairs; the test "Every problem is said, each build's first, then the pairs" expects exactly this list.
Q: A version that asks `from <= to` for the structures. The last row?
A: "structures 0 and 1 both use bytes 256 to 256": a pair that only meets, reported. "Ranges that only meet share no byte" fails. So do the two other tests whose structures meet: "An alignment of 0 is taken as 1" (at 256) and "A structure at an offset that is not a multiple of 256 is reported" (at 320) (`renders/mutations.out`, "validate: structure overlap <=").
Q: A version that takes the smaller start for `from`. The third row?
A: Three sentences where one is right: "structures 0 and 1 both use bytes 0 to 320", "structures 0 and 2 both use bytes 0 to 320", "structures 1 and 2 both use bytes 256 to 1256". The smaller start is below every other end, so every pair looks shared ("validate: overlap bytes wrong").
Q: A version that stops at the counts only when a list is too short. The second row?
A: Two sentences: the counts, then "structure 1 is at 320, not a multiple of 256". A fourth offset means nothing for three builds, so nothing after the counts should be said ("validate: count check goes on").
Q: A version that asks whether a scratch region runs past `scratchBytes` only when batched. The seventh row?
A: Nothing, where one sentence is right: the shared region must still hold the largest build. "Scratch too small, or misaligned, is reported" fails ("validate: scratch end unchecked one at a time").

**Also required.** Every number in a sentence written with `std::to_string`, in the header's words; the order inside
one build's four questions is the header's. No test has two faults in one build, so that order is checked only by
reading it.

@details Need a reminder? std::to_string
`std::to_string(1536u)` gives the `std::string` "1536", the number's digits; `+` joins two strings, or a string and a
string literal.
@end

**Write** `ValidateAsPlan`, the second function of `AsMemory.cpp`.

@nudge
A plan with several faults must say all of them, in a fixed order. Which questions belong to one build, and which
to two?

@nudge
When the offset lists do not match the builds, what would reading `structureOffsets[i]` for every build do?

@mine

@seen Sixteen pass, the GPU test of the plan among them. The last two wait for Step 10.

## Step 10 · Building in one call {think sim=10} `~AccelerationStructure();   AccelerationStructure(AccelerationStructure&& other) noexcept;   AccelerationStructure& operator=(AccelerationStructure&& other) noexcept;   Core::Result<AccelerationStructure> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, VkAccelerationStructureTypeKHR type, std::span<const VkAccelerationStructureGeometryKHR> geometries, std::span<const VkAccelerationStructureBuildRangeInfoKHR> ranges, VkBuildAccelerationStructureFlagsKHR flags, const std::string& debugName);   Core::Result<AccelerationStructure> BuildBottomLevel(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, std::span<const BlasGeometry> geometries, std::string debugName = {});   Core::Result<AccelerationStructure> BuildTopLevel(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, const Devices::DeviceFunctions& functions, std::span<const VkAccelerationStructureInstanceKHR> instances, std::string debugName = {});`

Every ray-traced app from Lesson 120 on builds its structures, each build with the same parts: the sizes, a buffer,
the structure, scratch and a submission. `AsBuild.hpp`
(given) declares `AccelerationStructure`: one structure and the buffer it lives in, owned together, with its handle,
its device address, its type and its size. `Build` makes one, from geometries and one range each, and waits until the
GPU has built it. `BuildBottomLevel` and `BuildTopLevel` call it for the two levels.

The trace runs on:

- a device made with `VK_KHR_acceleration_structure` and `VK_KHR_deferred_host_operations`;
- an allocator with device addresses on (Lesson 11's `SetDeviceAddresses`);
- a square's vertices and indices in a build-input buffer, described in `mesh` as Lesson 114 did.

```
const DeviceFunctions functions = DeviceFunctions::Load(device.Handle());  // the extension's functions loaded
const BlasGeometry square = DescribeTriangles(mesh);   // a square of 4 vertices and 6 indices: 2 triangles
auto blas = BuildBottomLevel(device, allocator, pool, functions, std::span(&square, 1u), "square");
    // blas: a bottom level, built and waited for: Size() 208, Address() not 0
AsInstanceDesc one;
one.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};   // as built
one.blas = blas->Address();                                                    // the square's address
const auto record = MakeInstance(one);                                         // Lesson 114: one record of 64 bytes
auto tlas = BuildTopLevel(device, allocator, pool, functions, std::span(&*record, 1u), "scene");
    // tlas: a top level of 1 instance, built and waited for; Address() not 0
AccelerationStructure scene = std::move(tlas).Value();
    // scene: the top level; the object left in tlas holds VK_NULL_HANDLE and 0
```

On a device made without the extension, its build functions are null:

```
const DeviceFunctions none = DeviceFunctions::Load(plain.Handle());    // a device made without the extension
auto a = BuildBottomLevel(plain, allocator, pool, none, {});           // a: NotSupported, logged
auto b = BuildTopLevel(plain, allocator, pool, none, {});              // b: InvalidArgument, logged: asked first
```

Both log records are in the category `AccelerationStructure`.

**The contract.** `Build` refuses, logged once: `NotSupported` when the `DeviceFunctions` member `Require`
([Lesson 10](lesson:10#step-38), Step 38) finds no `vkCmdBuildAccelerationStructuresKHR`, then `InvalidArgument` with
no geometry or not one range each. Otherwise it builds the structure in a buffer of its own, waits, and returns it with
its address. A move leaves `VK_NULL_HANDLE` and 0 behind; the destructor destroys the structure.

**Build's parts**, each with the lesson that taught it:

| Part | What it needs | Taught in |
|---|---|---|
| the refusal | an `Error`, logged in the category `AccelerationStructure`, and returned | Lesson 05, Step 14; Lesson 10, Step 16 |
| the sizes | `vkGetAccelerationStructureBuildSizesKHR`, given the build's description and each range's count | Lesson 115, Step 11 |
| the structure's buffer | exactly the structure's size; usages acceleration-structure storage and shader device address; device-local | Lesson 15, Steps 10 and 14 |
| the structure | `vkCreateAccelerationStructureKHR` on that buffer at offset 0; a failure is `VulkanCallFailed`, logged; its name set with `SetObjectName` | Lesson 15, Step 11 |
| the scratch | usages storage buffer and shader device address; its address rounded up as Step 5 says, to the device's alignment (0 taken as 1) | Lesson 15, Step 18; Lesson 114, Step 10 |
| the submission | `ImmediateSubmit`, with a barrier before the build and one after, each made with `RecordMemoryBarrier` | Lesson 15, Step 16; Lesson 26, Step 25 |
| the address | `vkGetAccelerationStructureDeviceAddressKHR`: what an [[instance]]'s `blas` points at | Lesson 114, Step 9 |

`vkCmdBuildAccelerationStructuresKHR` takes, for each build description, a pointer to that build's ranges: an array
of pointers, here of one.

**The two levels.** `BuildBottomLevel` copies each `BlasGeometry`'s geometry and range into two lists and builds a
bottom level with `VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR`, for a scene built once and traced every
frame. With no records, `BuildTopLevel` returns `InvalidArgument`, logged, before anything else. Otherwise it writes
the records into a host-visible buffer with build-input and shader-device-address usages, where the build reads them
as [[instance]] data, which "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`).
One geometry of type `VK_GEOMETRY_TYPE_INSTANCES_KHR` points there, its range counts the records, and it is built as
a top level for fast tracing.

@byhand
Q: `Build` waits on a fence after the build. Why does it still record a barrier after the build, and what does each of its two barriers order?
A: A fence's signal has an empty "second access scope" (Lesson 115, Step 11, its Deeper box): the wait makes no write of the build visible to later GPU work. The barrier after goes from build-stage acceleration-structure writes to acceleration-structure reads at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`: the next top level, or a shader that traces. The one before goes from build-stage acceleration-structure writes to build-stage acceleration-structure reads: a top level reads its bottom levels while it builds, and one built elsewhere may have no barrier after it. No test catches either one missing ("10 build: no barriers").
Q: A version whose move constructor copies the handle instead of taking it. What happens to the trace's `scene`?
A: Two objects hold one structure, and the first to end destroys it under the other: `Build` returns its object by moving it, so that happens before the caller ever uses it. The layer 1.4.357 reports "vkDestroyAccelerationStructureKHR(): accelerationStructure Invalid VkAccelerationStructureKHR Object 0xa000000000a." (the handle differs from run to run). The GPU test "BuildBottomLevel and BuildTopLevel make a scene a ray query hits where its instances are" fails (`renders/mutations.out`, "10 class: a move leaves the handle behind"; the whole run is in `renders/mutkeep/10_class_a_move_leaves_the_handle_behind.txt`).
Q: A version whose destructor destroys nothing. What does the layer say at the end?
A: When the GPU test's device is destroyed, the layer 1.4.357 reports "vkDestroyDevice(): VkDevice 0x22becacc2a0 has 3 leaked objects that have not been destroyed." (the pointer differs from run to run)
and names the test's three structures, and the test fails on that error ("10 class: the structure never destroyed").
Q: `BuildTopLevel` with no records, on the trace's `plain` device: why `InvalidArgument` and not `NotSupported`?
A: It asks for records before it calls `Build`, which asks for the functions. With the two checks the other way round, the test "A build without the extension, or without instances, is refused, and says why" gets `NotSupported` and fails ("10 top: no instances not refused").
Q: A version that asks the sizes with a `primitiveCount` of 1 for every range. What does the layer report for the trace's square?
A: The GPU test builds the same square. The layer 1.4.357 reports "vkCmdBuildAccelerationStructuresKHR(): pInfos[0].dstAccelerationStructure  was created with size (152), but an acceleration structure build with corresponding ppBuildRangeInfos[0] requires a minimum size of (208)." It also reports "The scratch size (41256) does not fit in any buffer": the scratch was sized by the same one-triangle query. The tests' messenger returns `VK_TRUE`, so the layer stops each build it reports; nothing is built, and the ray query hits nothing ("10 build: sizes for one primitive").
Q: A version that leaves acceleration-structure storage out of the structure buffer's usage?
A: The layer 1.4.357 reports "vkCreateAccelerationStructureKHR(): pCreateInfo->buffer was created with VK_BUFFER_USAGE_2_SHADER_DEVICE_ADDRESS_BIT." (`VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614`: the buffer must have the storage usage) and stops the call, which returns `VK_ERROR_VALIDATION_FAILED`. `Build` logs "VulkanCallFailed: vkCreateAccelerationStructureKHR -> VK_ERROR_VALIDATION_FAILED" and returns that error, and the GPU test fails with "an error: vkCreateAccelerationStructureKHR" ("10 build: storage without structure usage").
Q: A version that builds the bottom level as a top level?
A: The layer 1.4.357 reports at the sizes query "vkGetAccelerationStructureBuildSizesKHR(): pBuildInfo->pGeometries[0].geometryType is VK_GEOMETRY_TYPE_TRIANGLES_KHR but VkAccelerationStructureBuildGeometryInfoKHR::type is VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR." and stops it, so both sizes stay 0. The framework then refuses a buffer of 0 bytes with an assertion, "Assertion failed: bytes > 0 — a buffer of 0 bytes", which aborts. The test is `CRASHED`, doctest prints "SIGABRT - Abort (abnormal termination) signal", and the run stops: "16 of 18 passing.   1 not run: the run stopped at the crash." ("10 bottom: built as a top level").
Q: A version that counts one record in the top level's range. The GPU test traces three [[instances]]: which does it see?
A: Only the first. The pixels of the right square and of the triangle read -1, nothing hit, and the layer reports nothing: the build is right for one record. The GPU test fails ("10 top: one instance counted").

**Also required, each checked only by reading it.** On the course's GPU every test passes with each of these left out,
and the layer 1.4.357 says nothing (`renders/mutations.out`, the seven runs marked MISSED):

- the barriers before and after the build ("10 build: no barriers"), with the synchronization checks on;
- the scratch address rounded up with `AlignUp` ("10 build: scratch address not aligned"), and the scratch buffer made
  larger by the alignment ("10 build: scratch buffer without the extra alignment (passes)"). Here the alignment is 8,
  and the layer reported no address off it. But the specification allows an alignment of up to 256;
- the records at a multiple of 16 ("10 top: instances not at a multiple of 16"): another GPU's buffer addresses need
  not be multiples of 16;
- the move assignment leaving null behind ("10 class: a move assignment leaves the handle behind (passes)"): no test
  assigns one structure to another;
- `InvalidArgument` for no geometry when the functions are there ("10 build: no geometries accepted (passes)");
- `PREFER_FAST_TRACE` ("10 bottom: built for a fast build (passes)"): no test measures speed.

The category `AccelerationStructure` of the two refusals is checked only by reading it as well: the test counts the
log records, two, and reads no category, and no kept run leaves it out.

@details Need a reminder? std::exchange and a member std::optional
`std::exchange(x, v)` (`<utility>`) sets `x` to `v` and returns what `x` held. A `std::optional<Buffer>` member holds a
`Buffer` or nothing; `emplace(...)` puts one in, `->` reaches it, and it moves with `std::move` as a whole.
@end

**Write** the destructor, the two moves, `Build`, `BuildBottomLevel` and `BuildTopLevel`, in `AsBuild.cpp`.

@nudge
The structure lives in the buffer's memory. Which must go first when the object ends, and which of the two does the
destructor's body have to destroy by hand?

@nudge
`Build` returns its object by moving it. If the move left the handle behind, when would the first destruction happen?

@nudge
`BuildTopLevel` reads its records through an address. Where must that address point, and how much larger must the
buffer be to be sure of it?

@mine

@seen All 18 pass.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 118
TestEngine.bat 118 upto
```

@tests
Structures start at multiples of 256 | the second of the tests' three at 512, the third at 1,536
The storage buffer ends where the last structure does | 1,666 bytes, batched or one at a time
Batched builds get scratch regions of their own | regions at 0, 1,000 and 4,000, 4,500 bytes, at alignment 8
Scratch regions follow the device's alignment | at 128, the second and third regions at 1,024 and 4,096
Builds one at a time share one scratch region | three offsets of 0, 3,000 bytes: the largest
An alignment of 0 is taken as 1 | plans at alignment 0 place as at 1 and validate clean
A correct plan validates clean, batched or not | both of `PlanAsMemory`'s plans give no sentence
A shared-scratch plan used for a batched build is reported | the three pairs of scratch regions, in order
A structure at an offset that is not a multiple of 256 is reported | structure 1 at 320: one sentence
Overlapping structures and a buffer too small are reported | the shared bytes, and a storage buffer of 1,600
Scratch too small, or misaligned, is reported | the scratch end and alignment questions, batched and one at a time
Ranges that only meet share no byte | two builds that meet at 256 and at 64: nothing said
Every problem is said, each build's first, then the pairs | six sentences in a fixed order
A plan that does not cover every build is reported, and nothing else | the counts sentence, alone
No builds, no memory | an empty plan of 0 bytes, validated clean
On the GPU: three structures in one buffer, built in one command, as the plan places them | your plan on the GPU: three hits where the [[instances]] are, no validation error
BuildBottomLevel and BuildTopLevel make a scene a ray query hits where its [[instances]] are | Step 10's functions on the GPU, with synchronization checks on
A build without the extension, or without [[instances]], is refused, and says why | `NotSupported` and `InvalidArgument`, two log records

**Done when** all 18 pass, and `TestEngine.bat 118 upto` passes too. Two need a GPU with ray queries, and a third a
GPU; elsewhere they are skipped, and say why.

@details Deeper: how the tests themselves were tested
45 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 8 to
10, were run through `TestEngine.bat 118` with the validation layer 1.4.357 on lavapipe (`renders/mutations.py`,
`renders/mutations.out`). Each run's whole output is in `renders/mutkeep/`, where `Reference.cpp` is the reference
engine's file, not in your copy. 38 fail at least one test; {os|two|three} of them crash a test, which stops the run
("plan: zero alignment divides", "10 bottom: built as a top level"{os||, and "validate: no count check", which reads past the end of a list}). The other seven pass every test: the seven listed
under Step 10's "Also required", each checked only by reading it.
@end

@box At work
A renderer can suballocate its acceleration structures from a few large buffers, for example one for the static
scene and one rebuilt each frame. It can batch the builds of a frame into one command, with a scratch region each.
The scratch buffer is then sized for the largest batch and kept, since it is needed again every frame. Compacted
structures, Lesson 116's, can be copied into one buffer kept for them, packed by the same 256-byte rule. This box
describes a design; nothing in it was measured here.
@end

# Where this shows up next

- [Lesson 119](lesson:119) is the ray tracing pipeline builder. Its warm-up is this lesson's fixit: a placement that
  puts two structures in the same bytes.
- [Lesson 120](lesson:120#step-9) is the first to call `BuildBottomLevel` and `BuildTopLevel`: its app builds its
  scene with them (Step 9).
