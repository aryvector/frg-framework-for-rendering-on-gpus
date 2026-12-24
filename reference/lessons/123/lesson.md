lesson: 123
title: The shader binding table
emoji: 🗂️
kind: Engine
shape: 4
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 122, about ten minutes. A colleague's boxes cut every sphere down. Before you open a hint, say how
far from its centre a sphere of radius `r` reaches along x.

@fixit 122a

# Before you start

@outcome
The shader binding table, laid out by the device's own rules: its limits read, the regions planned, the plan checked
at its real address. Each group's handle written into its record, the regions handed to the trace. Measured first, on
the course's GPU: Lesson 114's three arrows, each drawn by the hit group its instance's record offset names, then the
table changed one way at a time. Then `ShaderBindingTable.cpp`, in four steps.

**Time:** about two and a half hours. Ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Four regions, one formula {background}

A trace does not take its shaders from the pipeline: for each ray it looks a record up in the shader binding table,
memory the application fills, and runs the group the record names. So the table must be laid out the way the device
reads it. Lessons 120 to 122 laid theirs out by hand, one or two records a region; this lesson plans it.

The table sits in a buffer made with the usage `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR`, in four **regions**: ray
generation, miss, hit and callable. `vkCmdTraceRaysKHR` is given each region as a `VkStridedDeviceAddressRegionKHR`: a
device address, a **stride** between its records, and a size in bytes. A **record** is a group's [[handle]], the bytes
`vkGetRayTracingShaderGroupHandlesKHR` gives for it, then any data of your own.

The trace finds a record by arithmetic. The ray generation region holds one record: "there is no indexing". A miss runs
the record at the miss region's address plus its stride times the ray's miss index, as Lesson 120 measured. A hit runs
the record at the hit region's address plus its stride times

`instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset`

The first term comes from the [[instance]]: the 24-bit field Lesson 114's `MakeInstance` packs. The second says which
geometry of the instance's bottom level was hit. The last two come from the `traceRayEXT` call. This lesson uses the
first: three [[instances]], one geometry each, at record offsets 0, 1 and 2, each drawn by its own hit group.

@figure table

The device reports the numbers a table is laid out by (Step 8 reads them). `shaderGroupHandleSize` is a handle's size
in bytes. `shaderGroupBaseAlignment`: every region's address must be a multiple of it. `shaderGroupHandleAlignment`:
every miss, hit and callable stride must be a multiple of it. `maxShaderGroupStride`: no such stride may be larger.
Those rules are in the valid usage of `vkCmdTraceRaysKHR`, with one more: the ray generation region's size equal to its
stride. The indexing rules add "All data accessed must be less than pHitShaderBindingTable->size bytes from the base
address". Both quotes are Vulkan-Docs 1.4.357's (`renders/spec.out`).

## Step 2 · Measured: the table as planned {background}

Lesson 114's three arrows through Lesson 120's camera and sky. Five groups: ray generation, the sky miss, and three
triangles hit groups that colour red, green and blue. The [[instances]] at record offsets 0, 1 and 2, and the table
laid out by the rules. `renders/measure123.cpp`, run by `renders/make.py`, measured it with validation layer 1.4.357
on lavapipe (llvmpipe, a software GPU), as `make.py`'s first lines say. `renders/make.out` has the results it printed,
and `renders/words.out` the specification's words for each rule the layer named. Its messenger answers `VK_FALSE` and
asks for errors only, so the layer reports what is wrong, the trace still reaches the GPU, and "layer: nothing" means
no error.

@terminal renders/make.out 1-5

@image 123-right.png The frame, four times as large: each arrow drawn by its own hit group.

With the limits on the first line, the plan puts ray generation at 0, one record of 32; the miss region at 32; the
hit region at 64, three records of 32, to byte 160. The 276 arrow pixels are 93 red, 90 green and 93 blue.

## Step 3 · Measured: the record offsets, and the stride the trace counts in {background}

@terminal renders/make.out 6-13

@image 123-zero.png,123-twice.png Left: every instance at record 0. Right: the hit region traced at twice the stride it was written at.

Every instance at record 0 ran the first hit group: 276 red pixels, and the layer reported no error. To Vulkan, three
[[instances]] sharing a hit group is an ordinary choice.

@figure doubled

Traced at twice the stride, the record offsets count in steps of 64. The second arrow read the third record and came
out blue, all 90 of its pixels. The third read at byte 192 of the table, 32 past its end, and its 93 pixels went to
the sky. What lies there is not defined; this GPU ran no hit group for it. The layer reported the region running
past its buffer, `VUID-VkStridedDeviceAddressRegionKHR-size-04631`. One description of the [[layout]], used to write
the table and to trace it, keeps the two strides the same.

@details Deeper: what the layer said of the doubled stride
The hit region the trace was given starts at byte 64 of the table and is 192 bytes long. The buffer is 192 bytes too,
and the table sits inside it (16 bytes in, in that run), so the region runs out of it. The layer
said "The pHitShaderBindingTable->size (192) - 1 does not fit in any buffer". The region broke the rule "all addresses
between deviceAddress and deviceAddress + size - 1 must be in the buffer device address range of the same buffer".
The layer was 1.4.357; its whole message is in `renders/full.out`, and the addresses in it are that run's.
@end

## Step 4 · Measured: three rules the picture does not show {background}

@terminal renders/make.out 14-29

With the hit region given to the trace as one record, not three, the second and third arrows read records past the
region's size, which the specification's "must" forbids; the layer reported no error. The ray generation region's size
twice its stride brought `VUID-vkCmdTraceRaysKHR-size-04023`. The table placed 16 bytes past the base alignment brought
three VUIDs, one for each region with records. All three pictures were right.

A check of the [[layout]] at its real address catches the last two. The first depends on the [[instances]], which no
[[layout]] knows: filling refuses it when given the three hit groups they use (Step 11). The check and filling were run
on cases 3 to 7 with the code this lesson ends with (`renders/cases.cpp`, `renders/cases.out`; plain arithmetic).

@details Deeper: the layer's words for cases 5 and 6
Case 5: "pRaygenShaderBindingTable->size (64) is not equal to stride (32)", against the rule "The size member of
pRayGenShaderBindingTable must be equal to its stride member". Case 6, for the miss region:
"pMissShaderBindingTable->deviceAddress (0x...) must be aligned to
VkPhysicalDeviceRayTracingPipelinePropertiesKHR::shaderGroupBaseAlignment (32)", the address a different one in every
run (layer 1.4.357, `renders/full.out`).
@end

Under the course's tests the messenger answers `VK_TRUE`, and the layer stops each call it reports, so no driver is
given it ([Lesson 108](lesson:108#step-3), Step 3). The same program run that way (`set STOP=1` first;
`renders/make_stop.out`), cases 3 to 6:

@terminal renders/make_stop.out 10-29

Each trace the layer reported left not one arrow pixel. The one-record hit region, which the layer does not report,
drew the right picture.

## Step 5 · Measured: records closer together than a handle {background}

@terminal renders/make.out 30-33

@figure overlap

A stride of 16 is a multiple of this GPU's handle alignment, so no stride rule forbids it, and the layer has no VUID
for it. But each 32-byte handle, written 16 bytes after the one before, covers that one's back half. The specification
forbids that in its text only (Deeper). The hit region's size is 64, to the end of the last handle, so the overlap is
the only mistake measured. The picture was right and the layer reported no error; why was not measured, and nothing
promises it on another GPU. Filling refuses two groups or more written closer together than a handle, and takes one
group alone (`renders/cases.out`, case 7).

@details Deeper: the specification's words, and the region's size
"Each entry in the shader binding table consists of shaderGroupHandleSize bytes of data", as
`vkGetRayTracingShaderGroupHandlesKHR` gave them or all zeros. And "The application must organize the contents of the
shader binding table's memory in a way that application of the indexing rules will lead to correct records"
(Vulkan-Docs 1.4.357, `renders/spec.out`). Three records of 16 would be 48 bytes. The last handle, bytes 32 to 63 of
the region, would break "All data accessed must be less than pHitShaderBindingTable->size bytes from the base
address" as well.
@end

## Step 6 · What the framework decides {background}

The framework reads the limits and turns a planned region into what the trace takes (Step 8). It plans the table
(Step 9), checks the plan at the table's real address (Step 10) and fills it (Step 11).

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/ShaderBindingTable.cpp` (new) | the limits and the regions; the plan; the check; filling | 8 to 11 |

The file's functions go in the module's namespace, `FRG::RayTracing`, which `ShaderBindingTable.hpp` declares them
in. The file starts with the module's `Pch.hpp`, then `RayTracing/ShaderBindingTable.hpp`, and needs no `using
namespace` line. It uses only types from its own module, Vulkan and the standard library.

`ShaderBindingTable.hpp` is given, with `SbtLimits`, `SbtRegion`, `SbtLayout`, `HitRecordIndex` (written there: it is
`constexpr`) and the sentences `ValidateSbt` gives. Run `TestEngine.bat 123` before writing anything. One test passes,
the formula's; 19 wait:

@terminal sim/step-0.txt 4-46

# Part 3 · Build it

## Step 8 · The limits and the regions {quick sim=8} `SbtLimits QuerySbtLimits(VkPhysicalDevice physicalDevice);   VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept;`

`QuerySbtLimits` reads the four numbers a table is laid out by. `StridedRegion` turns one planned region into what
`vkCmdTraceRaysKHR` takes.

The four limits are not in `VkPhysicalDeviceProperties`. They are in `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`,
the ray tracing [[pipeline]] extension's own structure. The device fills it when it is chained to the `pNext` of a
`VkPhysicalDeviceProperties2` given to `vkGetPhysicalDeviceProperties2`: [Lesson 119, Step 13](lesson:119#step-13) read
`maxRayRecursionDepth` from the same structure that way. A plan keeps every offset from the table's start;
`StridedRegion` adds the table's address, in this one place. Here `physicalDevice` is the course's GPU, and each
region is written `{offset, stride, size}`:

```
SbtLimits limits = QuerySbtLimits(physicalDevice);   // limits: handleSize 32, handleAlignment 16,
                                                     //   baseAlignment 32, maxStride 16384
SbtRegion raygen{0, 32, 32};
VkStridedDeviceAddressRegionKHR g = StridedRegion(raygen, 0x10000);     // g: 0x10000, stride 32, size 32
SbtRegion hit{64, 32, 96};
VkStridedDeviceAddressRegionKHR h = StridedRegion(hit, 0x10000);        // h: 0x10040, stride 32, size 96
SbtRegion callable{160, 32, 0};
VkStridedDeviceAddressRegionKHR c = StridedRegion(callable, 0x10000);   // c: 0, stride 0, size 0
```

**The contract.** `QuerySbtLimits` returns the device's `shaderGroupHandleSize`, `shaderGroupHandleAlignment`,
`shaderGroupBaseAlignment` and `maxShaderGroupStride`, each in its field. `StridedRegion` returns the table's address
plus the region's offset, its stride and its size. A region of size 0 gives three zeros: an unused region's address
is "zero if the region is unused" (Vulkan-Docs 1.4.357, `renders/spec.out`).

**Also required.** `StridedRegion` is `noexcept`, as the header declares it. Without it, cl (MSVC 19.51) refuses the
definition: "error C2382: 'FRG::RayTracing::StridedRegion': redefinition; different exception specifications"
(`renders/mutations.out`, "8 strided: noexcept dropped (does not build)"). Step 9 rounds sizes up to multiples of the
two alignments. Write its rounding helper here: it rounds a value up to a multiple of an alignment, and takes an
alignment of 0 as 1, since limits never read are all 0. Lesson 114's `AlignUp` does not serve: it asks for a power of
two, and `AlignUp(36, 0)` is 0, not 36. Put the helper in an unnamed namespace; no test sees where it is, so that is
checked only by reading.

**Write** `QuerySbtLimits`, `StridedRegion` and the rounding helper, in the new `ShaderBindingTable.cpp`.

@details Need a reminder? The unnamed namespace
A function written inside `namespace { ... }` in a .cpp file is seen only in that file. Lesson 21's builder keeps its
small [[helpers]] that way, so two files can each have a [[helper]] of the same name.
@end

@mine

@seen Two: the formula's and the limits. The test of `StridedRegion` plans with Step 9's `PlanSbt`, so it waits.

## Step 9 · The plan {think sim=9} `SbtLayout PlanSbt(const SbtLimits& limits, uint32_t missCount, uint32_t hitCount, uint32_t callableCount, uint32_t recordDataBytes = 0u) noexcept;`

`PlanSbt` lays the table out from the limits, the number of miss, hit and callable records, and the bytes of your own
data after each handle. It returns an `SbtLayout`: each of the four regions as `{offset, stride, size}`, offsets from
the table's start, and the table's `totalSize`. It cannot fail.

Every miss, hit and callable record starts on the handle alignment, so one **record stride** serves them all: the
handle plus the data, rounded up to the handle alignment. Ray generation holds one record, its size equal to its
stride:

```
SbtLimits course{32, 16, 32, 16384};         // the course's GPU's limits, as Step 8 read them
SbtLayout plan = PlanSbt(course, 1, 3, 0);
    // plan: raygen {0, 32, 32}, miss {32, 32, 32}, hit {64, 32, 96}, callable {160, 32, 0}; totalSize 160
SbtLayout data = PlanSbt(course, 1, 3, 0, 8);
    // data: raygen {0, 64, 64}, miss {64, 48, 48}, hit {128, 48, 144}, callable {288, 48, 0}; totalSize 272
```

In `data`, a record is 40 bytes, so the stride is 48. The ray generation region is that rounded up to the base
alignment, 64, so it reaches where the miss region starts. The hit region starts at 112 rounded up to 128.

**The contract.** Every region keeps Step 1's rules for the counts given: ray generation at 0 holding one record,
then miss, hit and callable, each on the base alignment and its count of records long. An empty region takes no bytes,
and `totalSize` ends at the last record.

More plans, with `common` = `{32, 32, 64, 4096}`, a GPU with larger alignments:

| The call | The plan | Why |
|---|---|---|
| `PlanSbt(common, 2, 3, 1)` | raygen {0, 64, 64}, miss {64, 32, 64}, hit {128, 32, 96}, callable {256, 32, 32}; total 288 | the hit region ends at 224, so callable starts at 256 |
| `PlanSbt(common, 0, 2, 1)` | miss {64, 32, 0}; hit at 64; callable at 128; total 160 | the empty miss region takes no bytes |
| `PlanSbt(common, 2, 3, 0)` | callable {256, 32, 0}; total 224 | an empty region at the end adds nothing to the total |
| `PlanSbt(handleOnly, 1, 2, 0, 4)`, only `handleSize` 32 set | raygen {0, 36, 36}, miss {36, 36, 36}, hit {72, 36, 72}; total 144 | both alignments 0, taken as 1: nothing is rounded |

The last row's limits are filled in part by hand: a plan is still made, and Step 10 checks it.

@byhand
Q: `PlanSbt(common, 1, 1, 0, 8)`. What is the hit stride?
A: 64: a record of 40 bytes, rounded up to a multiple of 32.
Q: A version does not round the ray generation region up to the base alignment. What is `data`'s ray generation region, and where does the miss region start?
A: {0, 48, 48}, and the miss region still at 64: bytes 48 to 63 belong to no region. The test "The ray generation region's size equals its stride" fails: it expects 64 (`renders/mutations.out`, "9 plan: ray generation not rounded").
Q: A version [[moves]] the place reached for an empty region too. What is the third row's total?
A: 256, not 224: the empty callable region's offset becomes the end.
Q: A version of Step 8's helper always rounds, `(v + a - 1) / a * a`. What happens to the last row?
A: A division by zero. The test "An alignment of 0 is taken as 1" crashes with {os|"Divide by zero error"|"SIGFPE - Floating point error signal"}, and the run stops there (`renders/mutations.out`, "8 align: 0 not taken as 1").

**Also required.** `PlanSbt` is `noexcept`, as the header declares it (`renders/mutations.out`, "9 plan: noexcept
dropped (does not build)"). An empty region gets the record stride too, as the header says of every stride; nothing
reads it (Step 8), so a stride of 0 there passes every test: checked only by reading. Add the data's bytes to the
handle size as a `VkDeviceSize`, so the sums are 64-bit like the offsets; no test's sum comes near 32 bits, so that
too is checked only by reading.

**Write** `PlanSbt`.

@details Need a reminder? A lambda that changes the function's locals
`auto bump = [&](int by) { total += by; };` inside a function makes a small function, `bump(3)`, that can read and
change that function's locals through `[&]`. A parameter that is a [[reference]], `int& x`, lets it change a variable
of the caller's.
@end

@nudge
The miss, hit and callable regions are placed by the same three sentences. How do you write them once?

@nudge
What does the plan need to remember between one region and the next?

@mine

@seen Eight: the five tests of the plan and the regions for the trace join the formula's and the limits. "An
alignment of 0 is taken as 1" also checks its plan with `ValidateSbt`, Step 10's.

## Step 10 · The check {think sim=10} `std::vector<std::string> ValidateSbt(const SbtLayout& layout, const SbtLimits& limits, VkDeviceAddress tableAddress);`

`ValidateSbt` says each rule of `vkCmdTraceRaysKHR` on the regions' addresses, strides and sizes that a [[layout]]
breaks on its own when the table sits at `tableAddress`; an empty list means it can be traced. It judges any
[[layout]], one edited by hand or placed at an address the plan never saw. Alignment is asked of each region's real
address (Step 8), as Step 4's table, 16 bytes off, showed.

```
SbtLimits course{32, 16, 32, 16384};
SbtLayout plan = PlanSbt(course, 1, 3, 0);    // raygen {0, 32, 32}, miss {32, 32, 32}, hit {64, 32, 96}
std::vector<std::string> placed = ValidateSbt(plan, course, 0x10000);   // placed: empty
std::vector<std::string> off = ValidateSbt(plan, course, 0x10010);
    // off, three sentences, in this order:
    //   "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
    //    (VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682)"
    //   "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
    //    (VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)"
    //   "the hit region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
    //    (VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-03689)"
```

The empty callable region gets no sentence: it has no address to judge (Step 8).

**The contract.** Every rule the plan breaks at `tableAddress`, one header sentence each, region by region in the
regions' order, then ray generation's size. A handle size of 0 gives only "shaderGroupHandleSize is 0: the limits were
never read".

Each case changes the trace's `plan` (or the limits) one way, placed at `0x10000` unless the row says otherwise:

| The change | `ValidateSbt`'s sentences |
|---|---|
| the miss region's offset 48 | "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 (VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)" only |
| `PlanSbt(course, 1, 1, 1)` with every stride 40, ray generation's size 40 too, the total 1000 | "the miss stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03686)", the same for hit (`stride-03690`) and callable (`stride-03694`); none for ray generation, whose size must equal its stride instead |
| `PlanSbt(course, 1, 1, 0)` with the miss stride 16384 and the hit stride 16400, the total 100000 | "the hit stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)" only: equal to the limit is allowed (`stride-04029` for miss, `stride-04041` for callable) |
| the same, the hit stride 16408 | "the hit stride 16408 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)", then "the hit stride 16408 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)" |
| Step 3's hit region, {64, 64, 192} | "the hit region ends at byte 256, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)" |
| `PlanSbt(course, 1, 1, 0)` with ray generation's stride 16 | "the ray generation region's size 32 is not its stride 16 (VUID-vkCmdTraceRaysKHR-size-04023)" |
| the same, its size 0 | "the ray generation region is empty: a trace reads its one record from it" |
| limits never read, `SbtLimits{}`, at `0x10010` | "shaderGroupHandleSize is 0: the limits were never read", and nothing else |
| Step 9's last row: limits with `handleSize` 32 and `maxStride` 16384, both alignments 0, at `0x10004` | none: an alignment of 0 asks nothing |

The check knows no buffer, so it asks Step 3's rule of the table: a region ending past `totalSize` is said, one ending
exactly there is not.

@byhand
Q: A version stops at the first sentence. What does `off` hold?
A: One sentence, the ray generation region's. A reader fixes it and is told about the miss region next time.
Q: `PlanSbt(course, 1, 1, 0)` with ray generation's stride 16, the hit stride 40 and the hit size 400, at `0x10010`. How many sentences, and in what order?
A: Six. The ray generation, miss and hit regions 16 bytes past; the hit stride 40 not a multiple. Then "the hit region ends at byte 464, past the table's 96"; the ray generation size 32 not its stride 16.
Q: A version takes the remainder of the region's offset alone, not of the table's address plus it. What does `off` hold?
A: Nothing: every planned offset is a multiple of 32. Step 4's three VUIDs go unsaid.
Q: A version says a region is past the table when its end is at `totalSize` or beyond. What does `placed` hold?
A: "the hit region ends at byte 160, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)": the hit region ends exactly where the table does.

@details Deeper: what the check cannot judge
`ValidateSbt` knows no buffer and no [[instance]], so three kinds of rule of the same command are not its to judge:

- that each region's address comes from a buffer made with `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR` (VUIDs
  03681, 03684, 03688 and 03692)
- that a stride is no larger than that buffer (`VUID-VkStridedDeviceAddressRegionKHR-size-04632`)
- Step 1's rule that every record a ray reads lies within its region's size, which depends on the [[instances]]'
  record offsets.

The layer named 04631 for Step 3's region, a rule
about the buffer; for that region the check says it ends past the table (case 3 in `renders/cases.out`).
@end

**Also required.** Every sentence is the header's, word for word, with its numbers: the tests compare whole strings.

**Write** `ValidateSbt`.

@details Need a reminder? The remainder, `%`
`a % b` is what is left of `a` after taking away `b` as many whole times as fit: `0x10010 % 32` is 16, `0x10020 % 32` is
0. A remainder by 0 is a division by zero, as in Step 9's last By-hand question.
@end

@nudge
The four regions ask the same questions, with their own names and VUIDs. How do you write the questions once?

@nudge
Limits filled in part by hand can hold an alignment of 0. Which questions must look at an alignment before they use it?

@mine

@seen Seventeen: every test of the check, and "An alignment of 0 is taken as 1". The three that wait need `FillSbt`.

## Step 11 · Filling {think sim=11} `bool FillSbt(std::span<std::byte> table, const SbtLayout& layout, const SbtLimits& limits, std::span<const std::byte> handles, uint32_t raygen, std::span<const uint32_t> miss, std::span<const uint32_t> hit, std::span<const uint32_t> callable);`

`FillSbt` writes each group's handle into its record. `handles` are the bytes `vkGetRayTracingShaderGroupHandlesKHR`
returned, one handle a group in group order; `raygen`, `miss`, `hit` and `callable` say which group goes in each
region's records, in record order:

```
SbtLimits course{32, 16, 32, 16384};
SbtLayout plan = PlanSbt(course, 1, 2, 1, 8);
    // plan: raygen {0, 64, 64}, miss {64, 48, 48}, hit {128, 48, 96}, callable {224, 48, 48}; totalSize 272
std::vector<std::byte> handles(4 * 32);         // four groups' handles, 32 bytes each, in group order
for (size_t b = 0; b < handles.size(); ++b)
    handles[b] = std::byte(b / 32 * 16 + 1);    // every byte of group g's handle is g * 16 + 1: 1, 17, 33, 49
std::vector<std::byte> table(plan.totalSize);   // 272 bytes, all 0
const uint32_t miss[] = {1}, hit[] = {3, 2}, callable[] = {2};
bool filled = FillSbt(table, plan, course, handles, 0, miss, hit, callable);   // filled: true
    // table: bytes 0-31 hold 1 (group 0), 64-95 hold 17 (group 1), 128-159 hold 49 (group 3),
    //        176-207 hold 33 (group 2), 224-255 hold 33 (group 2); every other byte is still 0
```

The bytes after each handle are your data's, left as they were.

**The contract.** Each listed group's `handleSize` bytes go to record k of its region, at the region's offset plus k
strides, and nothing else is written; true. False, with not one byte written, when any record cannot be: every
question is asked of every record before the first write.

Unless a row says otherwise, the refusals use:

- `small = PlanSbt(course, 1, 2, 0)` (raygen {0, 32, 32}, miss {32, 32, 32}, hit {64, 32, 64}, total 128)
- a 128-byte table
- `handles` as above
- ray generation group 0, `miss` {1} and `hit` {3, 2}

| The change | `FillSbt` | Why |
|---|---|---|
| `hit` {3, 4} | false | group 4 of four [[handles]] does not exist |
| ray generation group 4 | false | the same |
| `hit` {1, 2, 3} | false | three groups, two records: the third handle would end 96 bytes into a 64-byte region |
| `miss` {1, 2} | false | the same, one record |
| `callable` {1} | false | an empty region has no record |
| ray generation's size 16 | false | its one handle would end at 32, past the region |
| the hit stride 16, `hit` {3, 2} | false | each handle would be written over half of the one before (Step 5) |
| the hit stride 16, `hit` {2} | true | one handle alone overlaps nothing |
| a table of 127 bytes | false | the last hit record would run past the table |
| limits never read, `SbtLimits{}` | false | a handle size of 0: the limits were never read |

In every false row, the table stays all 0.

@byhand
Q: In the trace, which bytes does hit record 1 cover, and which group's handle is there?
A: Bytes 176 to 207, at 128 plus one stride of 48: group 2's, every byte 33.
Q: A version writes record k at the region's offset plus k handle sizes, not k strides. Where does hit record 1 go in the trace?
A: Bytes 160 to 191: over record 0's own data and the first half of record 1's handle, so bytes 192 to 207 stay 0. The test "Filling writes each group's handle into its record" fails.
Q: A version writes each record as soon as it is checked. What does the first row leave in the table?
A: Group 0's handle at bytes 0 to 31, group 1's at 32 to 63 and group 3's at 64 to 95, then false: the caller cannot tell which records are right.

**Also required.** Do the offsets in `size_t` or `VkDeviceSize`, not `uint32_t`: a record's place is a stride times an
index, plus an offset. No test's table comes near 32 bits, so this is checked only by reading.

**Write** `FillSbt`.

@details Need a reminder? std::span
A `std::span<const uint32_t>` is a [[view]] of someone else's array: a pointer and a count, no copy. `miss.size()` is
the count and `miss[k]` the k-th element. A plain array or a `std::vector` passes as one, and `{}` is an empty one.
@end

@nudge
Every refusal must come before the first write. How many passes over the regions does that take?

@nudge
Ray generation gets one group, not a list. How can it go through the same questions as the others?

@mine

@seen All 20: filling, its refusals, and the three arrows traced, each by its own hit group.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
TestEngine.bat 123
TestEngine.bat 123 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
A record's stride is the handle plus its data, rounded to the handle alignment | strides
The ray generation region's size equals its stride | ray generation
Every region starts on the base alignment | offsets
A region's size is its records times its stride | sizes
An empty region has size zero, and the total ends at the last record | empty regions
An alignment of 0 is taken as 1 | alignment 0
The hit record index follows the specification's formula | the formula
A planned [[layout]] validates at an aligned address | clean
A table off the base alignment is reported, region by region | addresses
A stride that is not a multiple of the handle alignment is reported | stride multiple
A stride above maxShaderGroupStride is reported | stride limit
A region past the table's end is reported | the end
A ray generation size different from its stride is reported, and so is no ray generation record | ray generation size
Limits never read are said, and only that | unread
Every problem is said, the regions in order, then ray generation's size | every problem
Filling writes each group's handle into its record | filling
Filling refuses what it cannot write, and writes nothing | refusals
A region for the trace is the table's address plus its offset, and an empty one is all zero | regions
The limits are the device's own | the limits
Each instance runs the hit group its record offset names | traced

**Done when** all 20 pass, and `TestEngine.bat 123 upto` passes too. Two need a GPU with ray tracing [[pipelines]];
elsewhere they are skipped, and say why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 45 small changes to the [[reference]] engine's code for this lesson, each breaking one
rule of one step, and `renders/mutations.out` says which test caught each. Here they caught 42: {os|39|36} as a failed test,
{os|and three by|three by an index past the end of an array, where GCC's library stops the run, and three by} crashing the test "An alignment of 0 is taken as 1" (Step 9, By hand). Each of {os|the|these last} three is a division
by an alignment of 0, and the run stops there: "5 of 20 passing.   14 not run: the run stopped at the crash." Two more are {os|refused by
cl, with error C2382|built by
GCC with a warning (clang refuses them), and pass every test}: `StridedRegion` and `PlanSbt` defined without the `noexcept` their header declares. The one
{os|missed|other missed} gives an empty region a stride of 0: nothing reads it.
@end

@box At work
A renderer's table has a hit record for each geometry of each instance, and more for each kind of ray: Lesson 124 lays
those out. It is rebuilt when the [[pipeline]] changes, since the [[handles]] are the [[pipeline]]'s, and it is often
kept in memory only the GPU reads, copied in once. Its [[layout]] is computed once and used to write it and to trace it
(Step 3).
@end

# Where this shows up next

- [Lesson 124](lesson:124) is hit records for a scene.
