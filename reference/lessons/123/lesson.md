lesson: 123
title: The shader binding table
emoji: 🗂️
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 122, about ten minutes. A colleague's boxes cut every sphere down. Before you open a hint, say how
far from its centre a sphere of radius `r` reaches along x.

@fixit 122a

# Before you start

@outcome
The shader binding table, laid out by the device's own rules: its four limits read, the regions planned, the plan checked
at the address it will live at, each group's handle written into its record, and the regions handed to the trace.
Measured first, on the course's GPU: Lesson 114's three arrows, each drawn by its own hit group, chosen by the instance's
record offset, then the table changed one way at a time. Then `ShaderBindingTable.cpp`, in four steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Four regions, one formula {background}

Lessons 120 to 122 laid their tables out by hand, one or two records a region. The table is plain memory in a buffer made
with the usage `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR`, in four **regions**: ray generation, miss, hit and callable. Each region is what
`vkCmdTraceRaysKHR` is given, a `VkStridedDeviceAddressRegionKHR`: a device address, a **stride** between its records,
and a size in bytes. A **record** is a group's [[handle]], the bytes `vkGetRayTracingShaderGroupHandlesKHR` gives for it,
then any data of your own.

The trace finds a record by arithmetic. The ray generation region holds one record, "there is no indexing". A miss runs
the record at the miss region's address plus its stride times the ray's miss index, as Lesson 120 measured. A hit runs
the record at the hit region's address plus its stride times

`instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset`

the first term from the [[instance]], the 24-bit field Lesson 114's `MakeInstance` packs; the second from which geometry
of the instance's bottom level was hit; the last two from the `traceRayEXT` call. This lesson uses the first: three
[[instances]] at record offsets 0, 1 and 2, each drawn by its own hit group.

@figure table

The rules the regions must keep are in the valid usage of `vkCmdTraceRaysKHR`: every region's address a multiple of
`shaderGroupBaseAlignment`; every miss, hit and callable stride a multiple of `shaderGroupHandleAlignment` and at most
`maxShaderGroupStride`; the ray generation region's size equal to its stride; and, in the indexing rules, "All data
accessed must be less than pHitShaderBindingTable->size bytes from the base address".

## Step 2 · Measured: the table as planned {background}

Lesson 114's three arrows through Lesson 120's camera and sky; five stages and five groups, ray generation, the sky miss,
and three triangles hit groups that colour red, green and blue; the table laid out by the rules, the [[instances]] at record
offsets 0, 1 and 2 (`renders/measure123.cpp`, run by `renders/make.sh`; measured with validation layer 1.4.357 on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318); everything it printed is in `renders/make.out`, and the specification's
words for each rule the layer named, once each, in `renders/words.out`). Its messenger answers
`VK_FALSE`, as the specification asks of an application: the layer reports what is wrong, and the trace still goes on
to the GPU. So each case below shows what this GPU did with it; Step 4 ends with what changes under the course's
tests. The messenger asks the layer for errors only, not warnings: "layer: nothing" in the output means the layer
reported no error.

@terminal renders/make.out 1-5

@image 123-right.png The frame, four times as large: each arrow drawn by its own hit group.

This GPU's handle is 32 bytes, every miss, hit and callable stride is a multiple of 16, and regions start on multiples
of 32. The plan: ray generation at 0, one record of 32; the miss region at 32; the hit region at 64, three records of
32, to byte 160. The 276 arrow pixels are 93 red, 90 green and 93 blue.

## Step 3 · Measured: the record offsets, and the stride the trace counts in {background}

@terminal renders/make.out 6-13

@image 123-zero.png,123-twice.png Left: every instance at record 0. Right: the hit region traced at twice the stride it was written at.

Every instance at record 0 ran the first hit group: 276 red pixels, and the layer reported no error. To Vulkan, three [[instances]]
sharing a hit group is an ordinary choice.

@figure doubled

Traced at twice the stride, the record offsets count in steps of 64: the second arrow read the third record and came out
blue, all 90 of its pixels; the third read 192 bytes in, past the table, and its 93 pixels went to the sky. What lies
there is not defined; this GPU ran no hit group for it. The layer reported the region the trace was given, 192 bytes
from byte 64 of a buffer of 192: "The pHitShaderBindingTable->size (192) - 1 does not fit in any buffer", against the
rule "all addresses between deviceAddress and deviceAddress + size - 1 must be in the buffer device address range of
the same buffer" (`VUID-VkStridedDeviceAddressRegionKHR-size-04631`; layer 1.4.357, its whole message in
`renders/full.out`; the addresses in it are that run's). One description of the [[layout]], used to write the table
and to trace it, keeps the two strides the same.

## Step 4 · Measured: three rules the picture does not show {background}

@terminal renders/make.out 14-29

The hit region given to the trace as one record, not three: the picture was right, and the layer reported no error, though
the second and third arrows read records past the region's size, which the specification's "must" forbids. The ray
generation region's size twice its stride: right again, and the layer reported "pRaygenShaderBindingTable->size (64) is
not equal to stride (32)", against the rule "The size member of pRayGenShaderBindingTable must be equal to its stride
member" (`VUID-vkCmdTraceRaysKHR-size-04023`). The table placed 16 bytes past the base alignment: right again, and
three VUIDs, one for each region with records, since each region's address is the table's plus its offset; for the miss
region, "pMissShaderBindingTable->deviceAddress (0x...) must be aligned to
VkPhysicalDeviceRayTracingPipelinePropertiesKHR::shaderGroupBaseAlignment (32)", the address a different one in every
run (layer 1.4.357, `renders/full.out`). A picture that is right proves none of these rules kept. A check of the
[[layout]] at its real address catches the last two. The first, a hit region shorter than the records the [[instances]]
use, depends on the [[instances]], which no [[layout]] knows: the check has nothing to say of it, and filling refuses it
when it is given the three hit groups the [[instances]] use (Step 11). Both were run on the regions of cases 3 to 7 with the
code this lesson ends with (`renders/cases.cpp`, `renders/cases.out`; plain arithmetic, no GPU).

Under the course's tests, the messenger answers `VK_TRUE`, and then the layer stops the call it reported, so no driver is
given it ([Lesson 108](lesson:108#step-3), Step 3, measured it for a submit and for a recorded command). The same program run that way (`STOP=1`;
`renders/make_stop.out`, the same layer and GPU), cases 3 to 6:

@terminal renders/make_stop.out 10-29

Each of the three traces the layer reported left not one arrow pixel: the trace was stopped. The one-record hit region,
which the layer does not report, drew the right picture as before.

## Step 5 · Measured: records closer together than a handle {background}

@terminal renders/make.out 30-33

@figure overlap

A stride of 16 is a multiple of this GPU's handle alignment, so no stride rule forbids it, and the layer has no VUID
for it; but each 32-byte handle, written 16 bytes after the one before, covers that one's back half. The
specification does forbid that result, in its text: "Each entry in the shader binding table consists of
shaderGroupHandleSize bytes of data", as `vkGetRayTracingShaderGroupHandlesKHR` gave them or all zeros, and "The
application must organize the contents of the shader binding table's memory in a way that application of the
indexing rules will lead to correct records" (Vulkan-Docs 1.4.357, raytracing.adoc). The hit region's size is 64 here, to the end of the last
handle: three records of 16 would be 48, and the last handle, bytes 32 to 63 of the region, would break "All data
accessed must be less than pHitShaderBindingTable->size bytes from the base address" as well. At 64, the overlap is
the only mistake measured. The picture was right and the layer reported no error. Why this GPU drew it right was not
measured: it seems to find a group from part of its handle, and nothing promises that, here or on another GPU, where
the handle's last 16 bytes may matter. Filling refuses two groups or more written closer together than a handle, and takes one group alone
(`renders/cases.out`, case 7).

## Step 6 · What the framework decides {background}

- **The limits**: read from the device, all four; all 0 until read, and the check says so when they never were.
- **The plan**: one ray generation record, rounded to the base alignment; each region after it on the base alignment;
  every stride the handle plus your data, rounded to the handle alignment; an empty region of size 0.
- **The check**: at the table's real address, every rule of Steps 3 and 4 that a [[layout]] alone can break, one
  sentence each, with the number that is wrong, the limit, and the VUID. Step 1's rule, every record read within its
  region's size, depends on the [[instances]]' record offsets, which the check does not know.
- **Filling**: every record checked before any is written, so a refusal writes nothing. A region given more groups
  than it has records is refused, and so are two groups or more written closer together than a handle.
- **The regions for the trace**: the table's address added once, and an empty region all zero, the specification's
  "zero if the region is unused".

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/ShaderBindingTable.cpp` (new) | the limits and the regions; the plan; the check; filling | 8 to 11 |

The file's functions go in the module's namespace, `FRG::RayTracing`, which `ShaderBindingTable.hpp` declares them
in. The file starts with the module's `Pch.hpp`, then `RayTracing/ShaderBindingTable.hpp`, and needs no `using
namespace` line: it uses only its own module's types, Vulkan's and the standard library's.

`ShaderBindingTable.hpp` is given, with `SbtLimits`, `SbtRegion`, `SbtLayout`, `HitRecordIndex` (written there: it is
`constexpr`) and the sentences `ValidateSbt` gives. Run `TestEngine.bat 123` (Linux: `./TestEngine.sh 123`) before
writing anything. One test passes, the formula's; 19 wait:

@terminal sim/step-0.txt 3-45

# Part 3 · Build it

## Step 8 · The limits and the regions {quick} `SbtLimits QuerySbtLimits(VkPhysicalDevice physicalDevice);   VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept;`

@job
Two small functions, one at each end of the table's life. `QuerySbtLimits` reads from the device the four numbers a
table is laid out by, into an `SbtLimits`. `StridedRegion` turns one planned region, whose offset counts from the
table's start, into the `VkStridedDeviceAddressRegionKHR` that `vkCmdTraceRaysKHR` takes, at the table's real address.
They go in the new `ShaderBindingTable.cpp`, with a small rounding helper in an unnamed namespace that Step 9 uses.

@idea
1. **The limits are the device's, never numbers of yours.** A table laid out by made-up numbers is right on one GPU
   only: this GPU's are 32, 16, 32 and 16,384 (Step 2), and the specification allows others. The four are not among
   the limits of `VkPhysicalDeviceProperties`: they are in `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, the ray
   tracing pipeline extension's own structure, which the device fills when it is chained to the `pNext` of a
   `VkPhysicalDeviceProperties2` given to `vkGetPhysicalDeviceProperties2`.
2. **Offsets in the plan, the address added once.** The plan keeps every offset from the table's start, and
   `StridedRegion` adds the table's address, in this one place. Step 4's table placed 16 bytes off [[moved]] every
   region with it: one address added in one place is one thing to get right.
3. **An empty region is all zero.** The specification says a region's address is "zero if the region is unused", so
   a region of size 0 goes to the trace as three zeros, whatever its offset and stride in the plan.
4. **A rounding helper, for Step 9.** It rounds a value up to a multiple of an alignment. Limits never read are all 0
   (Step 6), and rounding to a multiple of 0 would divide by zero; a multiple of 1 asks nothing. So an alignment of 0
   or 1 leaves the value as it is. Lesson 114's `AlignUp` does not serve here: it asks for a power of two, and for an
   alignment of 0 its arithmetic gives 0, not the value.

@figure table

@plan
1. In the new file, in an unnamed namespace, the rounding helper: given a value and an alignment, both `VkDeviceSize`,
   return the value rounded up to a multiple of the alignment when the alignment is above 1, and the value itself
   otherwise.
2. `QuerySbtLimits`: a `VkPhysicalDeviceRayTracingPipelinePropertiesKHR` with its structure type, chained to the `pNext`
   of a `VkPhysicalDeviceProperties2` with its own; give the second to `vkGetPhysicalDeviceProperties2` with the
   physical device given.
3. Return an `SbtLimits` holding its `shaderGroupHandleSize`, `shaderGroupHandleAlignment`, `shaderGroupBaseAlignment`
   and `maxShaderGroupStride`, each in its own field.
4. `StridedRegion`: for a region of size 0, return a region of three zeros. Otherwise return the table's address plus
   the region's offset, then the region's stride and its size.

@rules
`handleSize`, `handleAlignment`, `baseAlignment` and `maxStride` are the device's `shaderGroupHandleSize`, `shaderGroupHandleAlignment`, `shaderGroupBaseAlignment` and `maxShaderGroupStride`, read from its ray tracing pipeline properties | the header: "The device's limits, from its VkPhysicalDeviceRayTracingPipelinePropertiesKHR". The GPU test compares each with the device's own and checks that the handle size is above 0. Caught (`renders/mutations.out`): "8 query: handle size lost", "8 query: base alignment from the handle", "8 query: handle alignment lost", "8 query: stride limit lost".
`StridedRegion` of a region of size 0 is `{0, 0, 0}` | the header: "all zero for an empty region", which it calls the specification's "zero if the region is unused". The test expects all three fields 0 for the empty callable region. Caught ("8 strided: empty region kept").
otherwise it is `{tableAddress + offset, stride, size}` | the header: "the table's address plus the region's offset, its stride and its size". With the table at `0x10000`, the test expects the hit region to start at `0x10040`, with stride 32 and size 96, and the ray generation region's size equal to its stride. Before the GPU test traces, it requires each region to be exactly that. Caught ("8 strided: table address left out").
`StridedRegion` is `noexcept` | the header declares it so: it adds two numbers, and nothing in it can fail. A definition without it does not compile ("8 strided: noexcept dropped (does not build)").
the helper rounds a value up to a multiple of the alignment when the alignment is above 1, and leaves it as it is otherwise | the header: "An alignment of 0 is taken as 1" (`PlanSbt`, Step 9). It is used, and tested, from Step 9 on: rounding by an alignment of 0 crashes the run in "An alignment of 0 is taken as 1" ("8 align: 0 not taken as 1").

@checks The test of `StridedRegion` plans its [[layout]] with Step 9's `PlanSbt`, so it passes at Step 9. The test of the limits needs a GPU with ray tracing pipelines; on one without, it is skipped, and says why.

@hint
`vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2`, whose `pNext` can point at the ray tracing
structure, `sType` `VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR`. A
`VkStridedDeviceAddressRegionKHR` is three numbers, `deviceAddress`, `stride` and `size`, and can be returned as
`{a, b, c}`. Rounding up to a multiple of `a`: `(v + a - 1) / a * a`.

@pseudo
SbtAlign(v, a):                               (unnamed namespace)
    if a > 1: return v rounded up to a multiple of a
    return v                                  (0 or 1 asks nothing)

QuerySbtLimits(physicalDevice):
    rt = ray tracing pipeline properties, sType set
    p2 = VkPhysicalDeviceProperties2, sType set, pNext = &rt
    vkGetPhysicalDeviceProperties2(physicalDevice, &p2)
    return { rt.shaderGroupHandleSize, rt.shaderGroupHandleAlignment,
             rt.shaderGroupBaseAlignment, rt.maxShaderGroupStride }

StridedRegion(region, tableAddress):
    if region.size is 0: return { 0, 0, 0 }
    return { tableAddress + region.offset, region.stride, region.size }

@mine

@seen

## Step 9 · The plan {think} `SbtLayout PlanSbt(const SbtLimits& limits, uint32_t missCount, uint32_t hitCount, uint32_t callableCount, uint32_t recordDataBytes = 0u) noexcept;`

@job
`PlanSbt` lays the table out from the limits, the number of miss, hit and callable records, and the bytes of your own
data after each handle. It returns an `SbtLayout`: for each of the four regions its offset from the table's start, its
stride and its size, and the table's `totalSize`. It cannot fail.

@idea
1. **One stride for the whole table.** Every record has the same shape, a handle and then your data, and every
   record's handle must start on the handle alignment: the specification asks every miss, hit and callable stride to
   be a multiple of it (VUIDs 03686, 03690 and 03694). So the record stride is that length rounded up to
   `handleAlignment`, with Step 8's helper.
2. **Ray generation first: one record.** Vulkan asks only that its size equal its stride (VUID 04023, Step 4).
   The course's choice: its stride, and its size, are the record stride rounded up to `baseAlignment`. Every region
   starts on the base alignment (idea 3), so the region after it starts exactly where it ends: the ray generation
   region covers every byte up to there.
3. **Each region in turn, where the table has reached.** The miss, hit and callable regions follow in that order, each
   starting at the place reached, rounded up to `baseAlignment`, and reaching its count times the stride further. The
   figure is this GPU's plan, region by region.
4. **The trap: an empty region.** It takes no bytes, so it must not move the place reached: its offset is where it
   would have started, and its size 0. The total is where the last region with records ends.
5. **Limits filled in part, by hand, still give a plan.** An alignment of 0 is taken as 1 (Step 8's helper does that), so a plan
   is made, and `ValidateSbt` (Step 10) then says what is wrong with it.

@figure table

@plan
1. The record stride: the handle size, made a `VkDeviceSize`, plus the data's bytes, rounded up to the handle
   alignment with Step 8's helper.
2. The ray generation region: offset `0u`, and its stride and its size both the record stride rounded up to the base
   alignment. The place the table has reached is its end.
3. For the miss, hit and callable regions, in that order, each with its count: its offset is the place reached
   rounded up to the base alignment, its stride the record stride, and its size the count times the stride. When the
   count is above 0, the place reached becomes the region's offset plus its size; an empty region leaves it where it
   was.
4. The total size is the place reached after the three. Return the [[layout]].

@rules
one record stride for the miss, hit and callable regions: `handleSize + recordDataBytes`, rounded up to `handleAlignment` | the header: "every stride is that rounded up to the handle alignment"; every miss, hit and callable stride must be a multiple of `shaderGroupHandleAlignment` (VUIDs 03686, 03690 and 03694). The test expects 32 with no data, 48 for 8 bytes at an alignment of 16, and 64 for 8 bytes at 32. Caught (`renders/mutations.out`): "9 plan: record data ignored", "9 plan: stride not aligned".
the ray generation region is at 0, and its stride and its size are both the record stride rounded up to `baseAlignment` | the header: "The ray generation region's size equals its stride (VUID-vkCmdTraceRaysKHR-size-04023)". Vulkan asks no more; the rounding is the course's choice, so that the region reaches the place the next region starts at. The test expects 64 for both at a base alignment of 64, and 64 for a 48-byte record at 32. Caught: "9 plan: ray generation not rounded", "9 plan: ray generation size not its stride".
the miss, hit and callable regions follow in that order, each starting at the place reached rounded up to `baseAlignment` | the header: "each region starting on the base alignment"; Step 4: three VUIDs, one a region. At 64, the test expects the miss region at 64, hit at 128 and callable at 256, 288 in all. Caught ("9 plan: regions not on the alignment").
a region's size is its count times the stride | "All data accessed must be less than pHitShaderBindingTable->size bytes from the base address": the test expects 96, 144 and 192 for 2, 3 and 4 records of 48 bytes. Caught ("9 plan: size one record").
an empty region has size 0 and its offset where it would have started, and the place reached does not move for it | the header: "A region of no records has size 0, its offset where it would have started". The test expects a trailing empty callable region at 160 with a total of 160, and an empty miss region at 64 with the hit region at 64 too. Caught ("9 plan: empty region [[moves]] the end").
`totalSize` is where the last region with records ends | the header: "the table's bytes: where the last region with records ends". An empty region at the end adds nothing: the test expects 224 with the empty callable region at 256. Caught ("9 plan: total at the callable region").
an empty region gets the record stride too | the header: "every stride is that rounded up to the handle alignment". Nothing reads it: `StridedRegion` hands the trace zeros for an empty region. A stride of 0 there passes every test ("9 plan: empty region stride 0 (passes)"): checked only by reading it.
an alignment of 0 is taken as 1, for both alignments | the header: "An alignment of 0 is taken as 1". With only a 32-byte handle set and 4 bytes of data, the test expects ray generation 36 bytes, the miss region at 36, the hit region at 72 and 144 in all. Caught ("8 align: 0 not taken as 1", by the run crashing in that test).
`PlanSbt` is `noexcept` | the header declares it so: integer arithmetic on numbers it was given. A definition without it does not compile ("9 plan: noexcept dropped (does not build)").

@checks The test of an alignment of 0 also checks its [[layout]] with Step 10's `ValidateSbt`, so it passes at Step 10.

@hint
Step 8's helper does every rounding. A lambda `place(region, count)`, which reads and [[moves]] the place reached, serves
the three regions after ray generation. Make the handle size a `VkDeviceSize` before adding the data's bytes, so that
the sums are 64-bit like the offsets.

@pseudo
PlanSbt(limits, missCount, hitCount, callableCount, dataBytes):
    stride = SbtAlign(handleSize + dataBytes, handleAlignment)
    first  = SbtAlign(stride, baseAlignment)
    raygen = { offset 0, stride first, size first }
    end    = first                          (where the table is)
    place(region, count):
        region.offset = SbtAlign(end, baseAlignment)
        region.stride = stride
        region.size   = count * stride
        if count > 0: end = region.offset + region.size
    place(miss, missCount)
    place(hit, hitCount)
    place(callable, callableCount)
    totalSize = end
    return the layout

@mine

@seen

## Step 10 · The check {think} `std::vector<std::string> ValidateSbt(const SbtLayout& layout, const SbtLimits& limits, VkDeviceAddress tableAddress);`

@job
`ValidateSbt` says every rule of `vkCmdTraceRaysKHR` about the regions' addresses, strides and sizes that a [[layout]]
can break on its own when the table sits at `tableAddress`, one sentence each, naming what is wrong and, where Vulkan has one, the limit and the VUID; an empty list means the
[[layout]] can be traced. It judges any [[layout]], not only `PlanSbt`'s: one edited by hand, or a planned one placed at
an address the plan never saw.

It knows no buffer and no [[instance]], so three kinds of rule of the same command are not its to judge: that each
region's address comes from a buffer made with `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR` (VUIDs 03681, 03684,
03688 and 03692); that a stride is no larger than that buffer (`VUID-VkStridedDeviceAddressRegionKHR-size-04632`);
and Step 1's rule that every record a ray reads lies within its region's size, which depends on the [[instances]]'
record offsets.

@idea
1. **Rules about addresses, a [[layout]] of offsets.** A region's address is the table's plus its offset, so every
   alignment question is asked of that sum. Step 4: every planned offset aligned, the table 16 bytes off, three VUIDs.
2. **Limits never read: said alone.** A handle size of 0 means the limits were never read, and every other rule would
   be judged against a [[layout]] of nothing. So that one sentence, and nothing else.
3. **Each region with records, in order.** Ray generation, miss, hit, callable. An empty region is skipped: it goes to
   the trace as zeros (Step 8), so there is no address to judge.
4. **Four questions for a region, in this order.** Its address on the base alignment. For miss, hit and callable
   only, its stride a multiple of the handle alignment, then at most the stride limit: the specification gives ray
   generation no stride rule, since its size must equal its stride instead. Last, its end inside the table's `totalSize` bytes: the table is taken to end there, and a region past the buffer
   is the layer's VUID 04631 of Step 3.
5. **Alignments only above 1.** Limits filled only in part, by hand, can hold alignments of 0: a remainder by 0 would divide by
   zero, and a multiple of 1 asks nothing.
6. **Then ray generation's size.** A rule about that region alone: empty, a trace has no record to read; otherwise its
   size must equal its stride (VUID 04023, Step 4).
7. **Every fault a sentence, with its numbers.** Step 4: right pictures hid every one of these rules, so the sentence
   is where the reader learns what to change: the number that is wrong, the limit, and the VUID. The figure is the
   whole order.

@figure check

@plan
1. If the limits' handle size is 0, return only `"shaderGroupHandleSize is 0: the limits were never read"`.
2. Otherwise, with an empty list of sentences, go through the four regions in the order ray generation, miss, hit,
   callable, each with its name as the sentences say it ("ray generation", "miss", "hit", "callable") and the endings
   of its VUIDs, as the header lists them. Skip a region of size 0. Every VUID ends its sentence as the header shows:
   a space, then the VUID's whole name in round brackets, as in "... shaderGroupHandleAlignment, 16
   (VUID-vkCmdTraceRaysKHR-stride-03690)".
3. Its address: when the base alignment is above 1, take the remainder of the table's address plus the region's offset
   by the base alignment. If it is not 0, add the header's sentence "the NAME region starts PAST bytes past a multiple
   of shaderGroupBaseAlignment, B", with the region's address VUID.
4. For miss, hit and callable only: when the handle alignment is above 1 and the stride is not a multiple of it, add
   "the NAME stride S is not a multiple of shaderGroupHandleAlignment, H"; then, when the stride is above the stride
   limit, "the NAME stride S exceeds maxShaderGroupStride, M"; each with the region's own VUID.
5. Its end, the offset plus the size: when it is past the [[layout]]'s total size, add "the NAME region ends at byte E,
   past the table's T", with VUID-VkStridedDeviceAddressRegionKHR-size-04631.
6. After the four: a ray generation region of size 0 adds
   `"the ray generation region is empty: a trace reads its one record from it"`; otherwise, a size that is not its
   stride adds "the ray generation region's size Z is not its stride S", with VUID-vkCmdTraceRaysKHR-size-04023.
   Return the sentences.

@rules
a handle size of 0: only "shaderGroupHandleSize is 0: the limits were never read" | the header: "a handle size of 0, said alone". With a handle of 0 bytes, every other rule would be judged against a [[layout]] of nothing. The test plans with empty limits, places the table 16 bytes off, and expects this one sentence. Caught (`renders/mutations.out`, "10 validate: unread limits not alone").
then the regions in the order ray generation, miss, hit, callable, each skipped when its size is 0 | the header: "for the ray generation, miss, hit and callable regions in turn, each with records". An empty region goes to the trace as zeros (Step 8), so there is no address to judge. The test places a table with an empty callable region 16 bytes off, and expects three sentences, not four. Caught ("10 validate: empty regions checked").
a region's address, `tableAddress + offset`, not a multiple of `baseAlignment` (when it is above 1): "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 (VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)", with `pRayGenShaderBindingTable-03682`, `pHitShaderBindingTable-03689` and `pCallableShaderBindingTable-03693` for the others | Step 4: the planned offsets were all aligned, and the table 16 bytes off broke three rules. The test places a table 16 bytes off, one 32 bytes off a base alignment of 64, and [[moves]] one region's offset to 48 at an aligned address, where only that region is said. Caught: "10 validate: offset alone", "10 validate: table address alone".
for miss, hit and callable only, a stride that is not a multiple of `handleAlignment` (when it is above 1): "the hit stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)", with `stride-03686` for miss and `stride-03694` for callable | the specification gives ray generation no stride rule: its size must equal its stride instead. The test gives all four regions a stride of 40 and expects three sentences. Caught: "10 validate: stride multiple unchecked", "10 validate: ray generation stride checked", "10 validate: hit VUID for miss".
for miss, hit and callable only, a stride above `maxStride`: "the hit stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)", with `stride-04029` for miss and `stride-04041` for callable | "less than or equal to" the limit, so a stride equal to it is allowed: the test keeps 16,384 and reports 16,400. Caught ("10 validate: stride limit >=").
for every region with records, its end, `offset + size`, past `totalSize`: "the hit region ends at byte 256, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)" | the header: "the table is taken to be totalSize bytes from that address". Step 3: the region traced past its buffer was the layer's VUID 04631, a rule about the buffer. The check knows no buffer, so it asks the same of the table's `totalSize` bytes; the two agree when the buffer ends where the table does. A region ending exactly at the total is inside it: the test checks both, and a ray generation region that ends past it. Caught: "10 validate: end >=", "10 validate: end unchecked".
within one region, the questions in that order: its address, its stride's multiple, its stride's limit, its end | the header's order. The test of every problem expects the hit region's address, then its stride, then its end. The test of a stride above the limit also gives the hit region a stride of 16,408, 8 past a multiple of 16 and above 16,384, and expects the multiple's sentence, then the limit's. Caught ("10 validate: limit before multiple").
after the regions, the ray generation region: size 0, "the ray generation region is empty: a trace reads its one record from it"; otherwise a size that is not its stride, "the ray generation region's size 32 is not its stride 16 (VUID-vkCmdTraceRaysKHR-size-04023)" | the header's last two sentences. Step 4: a size twice the stride drew the right picture, and the layer reported it. A stride of 16 is legal on its own; only the size and the stride disagree. Caught: "10 validate: empty ray generation not said", "10 validate: size and stride unchecked".
the alignments are used only when above 1 | limits filled only in part, by hand, a handle size with alignments of 0, would divide by zero; a multiple of 0 or 1 asks nothing. The test of an alignment of 0 also validates its [[layout]] against limits with a 32-byte handle, a stride limit of 16,384 and both alignments 0, at address 0x10004, and expects no problem. A remainder by either alignment of 0 crashes the run there instead ("10 validate: base alignment 0 divides, sanitize", "10 validate: handle alignment 0 divides, sanitize").
every one of these rules is asked, and every sentence names its numbers | the header: "one sentence each". Step 4: right pictures hid every one of these; the sentence is where the reader learns what to change. The test gives one [[layout]] four faults and expects six sentences: the address once for each of the three regions with records, then the hit stride, the hit region's end and the ray generation size. Stopping at the first is caught ("10 validate: first problem only").

@checks

@hint
A small table of the four regions, each with its name and the endings of its VUIDs (ray generation has only the address
one), lets one loop ask every question. `%` gives how far past a multiple an address is. `std::to_string` writes every
number; copy each sentence from the header, since the tests compare whole strings.

@pseudo
ValidateSbt(layout, limits, tableAddress):
    if handleSize is 0:
        return only "shaderGroupHandleSize is 0: the limits were
                     never read"
    for each region R, NAME and VUIDs, in the order raygen, miss,
        hit, callable;  skip R when its size is 0:
        past = (tableAddress + R.offset) % baseAlignment
               (0 when baseAlignment is 0 or 1)
        past != 0 -> "the NAME region starts PAST bytes past
                      a multiple of shaderGroupBaseAlignment, B
                      (VUID-vkCmdTraceRaysKHR-" + R's address
                      VUID + ")"
        not raygen, handleAlignment > 1,
          R.stride % handleAlignment != 0
                  -> "the NAME stride S is not a multiple of
                      shaderGroupHandleAlignment, H
                      (VUID-vkCmdTraceRaysKHR-" + R's multiple
                      VUID + ")"
        not raygen, R.stride > maxStride
                  -> "the NAME stride S exceeds
                      maxShaderGroupStride, M
                      (VUID-vkCmdTraceRaysKHR-" + R's limit
                      VUID + ")"
        R.offset + R.size > totalSize
                  -> "the NAME region ends at byte E, past the
                      table's T (VUID-VkStridedDeviceAddressRegionKHR
                      -size-04631)"
    raygen size 0  -> "the ray generation region is empty: a trace
                       reads its one record from it"
    else size != stride
                   -> "the ray generation region's size Z is not its
                       stride S (VUID-vkCmdTraceRaysKHR-size-04023)"
    return the sentences

@mine

@seen

## Step 11 · Filling {think} `bool FillSbt(std::span<std::byte> table, const SbtLayout& layout, const SbtLimits& limits, std::span<const std::byte> handles, uint32_t raygen, std::span<const uint32_t> miss, std::span<const uint32_t> hit, std::span<const uint32_t> callable);`

@job
`FillSbt` writes each group's handle into its record of the table. `handles` are the bytes
`vkGetRayTracingShaderGroupHandlesKHR` returned, one handle a group in group order; `raygen`, `miss`, `hit` and
`callable` say which group goes in each region's records, in record order. It returns true when every record was
written, and false, having written nothing at all, when any record cannot be.

@idea
1. **Where a record is, and where its handle comes from.** Record k of a region sits at the region's offset plus k
   strides; group g's handle starts g handle sizes into `handles`. The writing is that, repeated.
2. **All the thinking is in refusing.** The header lists when: a handle size of 0 (the limits never read; and the
   number of groups, the [[handles]]' bytes over the handle size, would divide by zero); a group index past the
   [[handles]]; more groups than a region has records, since record k's handle must end within the region's size, or
   it would be written into the next region; a region given two groups or more whose stride is shorter than a handle
   (Step 5: each handle written over half of the one before); a record that runs past the table.
3. **Every question first, then every write.** A table half filled and a `false` is worse than an untouched one: the
   caller cannot know which records are right. So every question is asked of every record of every region, and only
   then is anything written.
4. **Ray generation is a region like the others**, with a list of one group: the same checks and the same writing
   serve all four.
5. **Only the handle.** A record's bytes after its handle are your data's, and are left as they were.

@figure overlap

@plan
1. If the limits' handle size is 0, return false. The number of groups is the [[handles]]' size divided by the handle
   size.
2. Pair each region with its list of groups: the ray generation region with a list of the one group given, then the
   miss, hit and callable regions with theirs.
3. First, every check, pair by pair: when the list has two groups or more and the region's stride is less than the
   handle size, return false. Then for each record k of the list: a group index at the number of groups or past it
   returns false; and with the record's end, k times the stride plus the handle size, past the region's size, or the
   region's offset plus that end past the table's size, return false.
4. Then, pair by pair and record by record: copy the handle size's bytes from the [[handles]], starting at the group's
   index times the handle size, into the table at the region's offset plus k times the stride.
5. Return true.

@rules
a handle size of 0: false | the header: false "if the handle size is 0". The limits were never read; and the number of groups is the [[handles]]' bytes over the handle size, which would divide by zero. Caught (`renders/mutations.out`, "11 fill: handle size 0 accepted").
a group index at the number of groups or past it: false | the header: "a group index is past the [[handles]]": a handle that does not exist. The test gives a hit list naming group 4 of four [[handles]], and a ray generation group of 4. Caught ("11 fill: index <=").
a record whose handle would end past its region's size, `k * stride + handleSize > size`: false | the header: "a region is given more groups than it has records (record k's handle must end within the region's size)". More groups than records would be written into the next region, and a trace may read nothing past a region's size. The test gives three hit groups for two records, two miss groups for one, a callable group for an empty region, and a ray generation region of 16 bytes. Caught ("11 fill: region size unchecked").
a region given two groups or more whose stride is shorter than a handle: false | the header: "each handle would be written over the one before". Step 5: this GPU did not mind, and another may. One group alone has nothing to overlap: the test refuses a stride of 16 for two hit groups and accepts it for one. Caught: "11 fill: overlap allowed", "11 fill: overlap for one record".
a record that runs past the table, `offset + k * stride + handleSize > table.size()`: false | the header: "a record runs past table". The test gives a table one byte short. Caught ("11 fill: table size unchecked").
every check is made before any byte is written | the header: "false, writing nothing". The test checks that three tables it was refused on are still all zero. Caught ("11 fill: written while checking").
record k of each region gets `handleSize` bytes, copied from `handles` at its group index times `handleSize`, to the region's offset plus `k * stride` | the header: the lists are "the group indices of each region's records, in record order": record 0 of the hit region holds whichever group the list says. The test fills the hit region with groups 3 then 2, and reads the handle bytes of the records. Caught: "11 fill: handle by record number", "11 fill: records a handle apart".
only the handle is written | the bytes after it are your data's, left as they were: the test checks that the byte after a handle is still 0. Caught ("11 fill: your data overwritten").
all four regions are written, callable too | the test reads the callable record. Caught ("11 fill: callable not written").

@checks The traced test needs a GPU with ray tracing pipelines; on one without, it is skipped, and says why.

@hint
A small struct pairing a region with its list of groups, and an array of four of them (the ray generation one with a
one-element array made from `raygen`), lets two loops cover everything: one that checks, then one that writes.
`std::memcpy` copies; do the offsets in `size_t` or `VkDeviceSize`, not in `uint32_t`.

@pseudo
FillSbt(table, layout, limits, handles, raygen, miss, hit, callable):
    if handleSize is 0: return false
    groups = handles.size() / handleSize
    parts = (raygen region, [raygen]), (miss region, miss),
            (hit region, hit), (callable region, callable)
    for each part (region R, list ids):          first, every check
        if ids has 2 or more and R.stride < handleSize: return false
        for each record k of ids:
            if ids[k] >= groups: return false
            end = k * R.stride + handleSize
            if end > R.size or R.offset + end > table.size():
                return false
    for each part, each record k:                 then, every write
        copy handleSize bytes from handles at ids[k] * handleSize
             to table at R.offset + k * R.stride
    return true

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 123)
TestEngine.bat 123
REM this lesson and every one before it
TestEngine.bat 123 upto
```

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

Of 45 small changes to the reference implementation's code for this lesson, 42 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`): 39 as a failed test, and three, a division by an alignment of 0, by
the run crashing in "An alignment of 0 is taken as 1" (SIGFPE on Linux, where they were run; on Windows doctest's name for it is "Divide by zero error", read in `third_party/doctest.h` and not run here; their whole output is in `renders/crash.out`). Two more are refused by the compiler: `StridedRegion` and
`PlanSbt` defined without the `noexcept` their header declares. The one missed gives an empty region a stride of 0
instead of the record stride: nothing reads an empty region's stride, and `StridedRegion` hands the trace all zeros
for it.

@box At work
A renderer's table has a hit record for each geometry of each instance, and more for each kind of ray: Lesson 124 lays
those out. It is rebuilt when the [[pipeline]] changes, since the [[handles]] are the [[pipeline]]'s, and it is often kept in memory only the GPU
reads, copied in once. The [[layout]] is computed in one place and used both to write the table and to trace it: the
doubled stride of Step 3 is what happens when the two are worked out separately.
@end

# Where this shows up next

- [Lesson 124](lesson:124) is hit records for a scene.
