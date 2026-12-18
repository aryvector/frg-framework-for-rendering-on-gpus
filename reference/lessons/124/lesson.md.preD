lesson: 124
title: Hit records for a scene
emoji: 🧭
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 123, about ten minutes. A colleague's hit region sends the second arrow to the third hit group.
Before you open a hint, say what must be a multiple of the base alignment, and what the stride is the distance
between.

@fixit 123a

# Before you start

@outcome
A plan for a scene's hit records: a block for each instance, one record for each of its geometries and each kind of
ray, blocks shared by copies of one mesh, a check of every rule the plan must keep, and the hit list Lesson 123's
`FillSbt` writes. Measured first, on lavapipe (llvmpipe, a software GPU): Lesson 114's three arrows, each made here a
bottom level of two geometries, traced with two ray types, then with the trace's terms and the plan's offsets changed one
way at a time. Then
`HitRecordPlan.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The formula's other three terms {background}

Lesson 123 used one term of the hit record formula, the [[instance]]'s record offset. The other three:

- **The geometry index.** A bottom level can be built from several geometries, an array of
  `VkAccelerationStructureGeometryKHR`; in the specification's words (1.4.357), "the index of each element of the pGeometries or
  ppGeometries members of VkAccelerationStructureBuildGeometryInfoKHR is used as the geometry index during ray
  traversal". An arrow built as its head, geometry 0, and its shaft, geometry 1, can give each its own hit group.
- **`sbtRecordStride` and `sbtRecordOffset`**, arguments of `traceRayEXT`. A renderer traces more than one kind of ray:
  camera rays that colour a hit, shadow rays that only need to know one happened. Each **ray type** needs its own hit
  group for every geometry, so geometry `g` gets one record a ray type, and a ray of type `r` passes `sbtRecordOffset`
  `r` and `sbtRecordStride` the number of ray types.

So each instance needs a **block** of `geometryCount × rayTypes` records, geometry `g`'s ray type `r` at `g × rayTypes +
r` inside it, and its record offset is where its block starts. Copies of one mesh with the same materials can **share**
one block: the same offset for each, and no more records. The caller says which with a **share key**, a number it
chooses and gives with each instance: [[instances]] with the same key share one block, and the key `kUniqueBlock`
(0xFFFFFFFF) means a block of the instance's own.

@figure block

The trace's two terms have a limit of their own: of `sbtRecordOffset` and `sbtRecordStride`, the GLSL extension says
"Only the 4 least-significant bits are used; other bits are ignored" (`GLSL_EXT_ray_tracing`), and the SPIR-V
instruction the shader is compiled to says the same of both. Both texts were read online in November 2026, in the
KhronosGroup GLSL and SPIRV-Registry repositories; neither is installed here.
Since every trace passes the number of ray types as its stride, the limit binds the stride as well as the ray type.

## Step 2 · Measured: one shared block, two ray types {background}

Lesson 114's three arrows, placed as they were there, but each now a bottom level of two geometries, its head and its
shaft (Lesson 114 built the arrow as one mesh); four hit groups, head and shaft for ray type 0 and for ray type 1, each
its own colour; the three [[instances]] sharing one block of four records at offset 0 (`renders/measure124.cpp`, run by
`renders/make.sh`; measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318);
everything it printed is in `renders/make.out`). The run files print neither version: both are what is installed on the
machine the run was made on. The program's messenger answers `VK_FALSE`: the layer reports what is wrong, and the call
still goes on to the driver. It asks the layer for errors only, not warnings: "layer: nothing" means the layer reported
no error:

@terminal renders/make.out 1-11

@image 124-right.png The camera's rays, ray type 0: every head red, every shaft green.

The 276 arrow pixels are 227 of head and 49 of shaft. Ray type 0 ran records 0 and 2; ray type 1, the same rays with
`sbtRecordOffset` 1, ran records 1 and 3: blue heads and yellow shafts. One block of four records served all three
arrows.

## Step 3 · Measured: the ray types left out of the trace {background}

@terminal renders/make.out 12-16

@figure flat

@image 124-flat.png The trace's sbtRecordStride 1: every shaft blue.

With `sbtRecordStride` 1, the shaft's geometry index counted one record instead of two, and every shaft ran record 1,
the head's hit group for ray type 1. Nothing reported it: record 1 is inside the region, and a stride of 1 is a valid
argument. The plan's `rayTypes` is the stride every trace must pass.

## Step 4 · Measured: past four bits {background}

@terminal renders/make.out 17-31

`sbtRecordOffset` 16 ran ray type 0's records, as 0 does; `sbtRecordStride` 18 counted as 2, and the picture was the
planned one. `sbtRecordStride` 16 counted as 0: every shaft ran record 0 + 1 × 0 = 0, the head's, and all 276 arrow
pixels came out red. The layer (version 1.4.357, asked for errors only) reported nothing any of the three times: on
lavapipe, only the low four bits were used, as the extension says. No other driver was measured, and the values 16 and
18 were constants compiled into the ray generation shader, not numbers known only when it runs. A plan of 16 ray types makes every trace pass a stride of 16, read as 0, so every geometry would
run geometry 0's hit groups; a seventeenth ray type would also run the first one's. Fifteen ray types are the most a
plan can have.

## Step 5 · Measured: blocks of their own, and offsets planned for one ray type {background}

@terminal renders/make.out 32-41

@figure short

@image 124-short.png Offsets 0, 2 and 4 in a table of four-record blocks: the second arrow's head and shaft swapped.

A block of its own for each arrow, at offsets 0, 4 and 8: the same picture from 12 records as from 4. Sharing is not
needed for a right picture; it saves the table's records. Offsets planned for one ray type, 0, 2 and 4, over blocks of
four: the second arrow's head read record 2, a shaft's, and its shaft record 4, a head's; the third arrow came out right
only because record 4 is a head's and record 6 a shaft's. The layer reported no error. Its block, records 2 to 5,
overlaps the first arrow's, 0 to 3, and the third arrow's, 4 to 7, overlaps it. The plan's check, `ValidateHitPlan` of
Step 9, says both, and says nothing of the two right plans (`renders/step5check.cpp`, run by `renders/step5check.sh`
with the answer's `HitRecordPlan.cpp`; no GPU is used):

@terminal renders/step5check.out 1-8

## Step 6 · What the framework decides {background}

- **The plan**: blocks in instance order, each where the one before ended; a shared key's block at its first
  instance's offset, adding nothing.
- **A record**: the specification's formula with the plan's terms, `HitRecordIndex` from Lesson 123; none for an
  instance the plan does not have.
- **The check**: every rule the plan breaks, one sentence each: no ray types or more than 15; a plan for another scene,
  said alone; then each instance's empty geometry, 24-bit offset, records past the table, sharing with another geometry
  count or at another offset, and overlaps.
- **The hit list**: a group a record, in record order, for `FillSbt`; a shared block asked of its first instance only.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/HitRecordPlan.cpp` (new) | the plan and a record; the check; the hit list | 8 to 10 |

`HitRecordPlan.hpp` is given, with `InstanceHitRequest`, `HitRecordPlan`, the limits, `HardwareHitRecordIndex` and the
sentences `ValidateHitPlan` gives. It is in `frg/include/RayTracing/`, and declares everything in the RayTracing
module's namespace, `FRG::RayTracing`. The new file starts as every file of the module does, with the module's
`Pch.hpp` (the standard library: `std::map`, `std::set`, `std::string` are in it), then its own header,
`RayTracing/HitRecordPlan.hpp`, which brings Lesson 123's `ShaderBindingTable.hpp` with it. Its functions go inside
`namespace FRG::RayTracing { ... }`. It needs no `using namespace` line: everything it uses is in its own module or the
standard library. Run `TestEngine.bat 124` (Linux: `./TestEngine.sh 124`) before writing anything. One
test passes, the given `HardwareHitRecordIndex`'s; 15 wait:

@terminal sim/step-0.txt 3-37

# Part 3 · Build it

## Step 8 · The plan and a record {think} `HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances, uint32_t rayTypes);   uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry, uint32_t rayType);`

@job
`PlanHitRecords` takes the top level's [[instances]], in instance order, each with its geometry count and its share
key, and the number of ray types, and returns a `HitRecordPlan`: the ray types, one record offset for each instance,
and how many hit records the table needs. `RecordFor` answers, for that plan, which record a hit on one geometry of one
instance reads for one ray type, or `kNoRecord` for an instance the plan does not have. Neither can fail: a plan that
breaks a rule is still made, and Step 9's check says what is wrong with it. Both go in the new `HitRecordPlan.cpp`.

@idea
1. **The ray types, kept as they were given.** The plan's ray types are the stride every trace will pass (Step 3), so
   the plan keeps the number it was given, whatever it is, 0 and 16 included. Saying that 0 or 16 is wrong is Step 9's
   job: a plan that quietly changed the number would hide the mistake from the check, and from the traces.
2. **A running total of records.** Walk the [[instances]] in instance order with a count of the records given out so
   far, starting at 0. An instance's offset is the count as it stands; then its block, `geometryCount × rayTypes`
   records (Step 1: one for each geometry and each ray type), is added to the count. So each block starts where the
   one before ended, no two blocks overlap (Step 5's mistake cannot happen), and the count at the end is the table's
   size, `recordCount`. The order of the two matters: the offset is taken before the block is added, or each
   block would start where it ends.
3. **Sharing: remember the first block of each key.** A map from share key to offset. The first instance with a key
   makes its block as in station 2, and the map keeps where that block starts. Every later instance with the key takes
   that offset and adds no records, whatever its own geometry count: Step 5 drew the same picture from 4 records as
   from 12. A sharer whose geometry count differs is a mistake, but the plan does not judge it; Step 9's check says it.
4. **`kUniqueBlock` is not a key.** Every request that shares nothing carries `kUniqueBlock` (0xFFFFFFFF) as its key.
   To a map that is a number like any other, so it must be tested before the map is asked: otherwise the second
   unshared instance would find the first one's "key" and take its block.
5. **A record: the specification's formula with the plan's terms.** `HitRecordIndex` (given in
   `ShaderBindingTable.hpp`, [Lesson 123](lesson:123)) returns offset + geometry × stride + ray type offset. `RecordFor`
   hands it the instance's offset, the geometry, the plan's ray types as the stride (the stride every trace passes:
   Step 3 showed what another stride runs), and the ray type. An instance number past the plan's offsets has no
   offset to read, so it gets `kNoRecord` instead of a read past the vector.

@figure block

@plan
1. In the new `HitRecordPlan.cpp`, `PlanHitRecords`: make a `HitRecordPlan` and set its ray types to the number given.
   Its offsets start empty and its record count at `0u`, as the struct's defaults are.
2. Make an empty `std::map` from share key to offset.
3. Go through the [[instances]] in order. When an instance's share key is not `kUniqueBlock`, look the key up in the
   map. If it is there, append the offset found to the plan's offsets (at the end of the list) and go on to the next instance. If it is not, put
   the key in the map, with the plan's record count as its offset.
4. Append the plan's record count to the plan's offsets; then add the instance's geometry count times the ray types to
   the record count.
5. After the last instance, return the plan.
6. `RecordFor`: when the instance number is not below the number of the plan's offsets, return `kNoRecord`.
7. Otherwise return what `HitRecordIndex` gives for the instance's offset, the geometry, the plan's ray types and the
   ray type.

@rules
the plan's ray types are the `rayTypes` given, whatever it is | the header: they are "the sbtRecordStride every traceRayEXT passes". The ray types test plans 0, 15, 16 and 17 ray types and expects from Step 9's check no sentence for 15 and exactly one for each of the others, so the plan must be made, unchanged, even for a count the check will refuse. The plan left at its default 1 is caught (`renders/mutations.out`, "8 plan: ray types not kept").
the blocks go in instance order, each starting where the one before ended | the header: "each block where the one before ended". With 2, 1 and 3 geometries and two ray types the test expects offsets 0, 4 and 6. The offset taken after its block is added is caught ("8 plan: offset taken after its block").
a block is `geometryCount × rayTypes` records, and `recordCount` is the sum of the blocks | the header: "a block of geometryCount × rayTypes consecutive records". The same test expects 12 records; one over three hundred random scenes checks that no two (instance, geometry, ray type) triples share a record, that every record is below `recordCount`, and that `recordCount` is exactly the number of triples. One record an instance, and the ray types left out of the block, are each caught ("8 plan: one record an instance", "8 plan: ray types left out").
an instance whose key is not `kUniqueBlock` and was seen before takes that key's offset and adds no records, whatever its own geometry count | the header: "[[instances]] sharing a key take the first one's block, and add none". The test of four [[instances]], three with key 7, expects offsets 0, 4, 0 and 0 and 6 records. No sharing, and a sharer that adds its records, are each caught ("8 plan: no sharing", "8 plan: sharer adds records").
the first instance with a key makes its block as usual, and its offset is the key's | the later ones copy it, so it must be where the block really is: the same test expects the copies at 0, the first one's offset. The key's offset one past the block's start is caught ("8 plan: key offset after").
`kUniqueBlock` is never a key: test for it before the map is asked | the header: with `kUniqueBlock`, "this instance's records are its own". The first test plans three unshared [[instances]] and expects offsets 0, 1 and 2. `kUniqueBlock` looked up like a key is caught ("8 plan: kUniqueBlock taken for a key").
`RecordFor` is `HitRecordIndex` with the instance's offset, the geometry, the plan's ray types as the stride, and the ray type | the header: "the specification's rule, HitRecordIndex (Lesson 123), with this plan's terms". In the 2, 1, 3 scene the test expects instance 2's geometry 1 for ray type 1 at 6 + 1 × 2 + 1 = 9, instance 0's geometry 1 for ray type 0 at 2, and instance 1's geometry 0 for ray type 1 at 5. A stride of 1, and the ray type left out, are each caught ("8 record: stride 1", "8 record: ray type ignored").
`RecordFor` of an instance at or past the number of offsets is `kNoRecord` | the header: "kNoRecord for an instance past the plan's offsets"; an index past the offsets would read past the vector. The test asks for instance 3 of three. The comparison made `>` in place of `>=` is caught ("8 record: past the plan read").

@checks Two of the plan's tests, "[[Instances]] with the same share key use one block" and the one over three hundred random scenes, also ask Step 9's check that their plans are clean, so they pass at Step 9.

@hint
A `std::map<uint32_t, uint32_t>` from share key to offset holds what the first instance with each key was given: `find`
says whether a key is there, `emplace` puts one in. Push the offset before you add the block's records to the total, or
every block starts where it ends. `HitRecordIndex` is in `ShaderBindingTable.hpp` (Lesson 123), which
`HitRecordPlan.hpp` includes.

@pseudo
PlanHitRecords(instances, rayTypes):
    plan.rayTypes = rayTypes; offsets empty; recordCount 0
    shared = a map from share key to offset, empty
    for each instance, in order:
        if its shareKey is not kUniqueBlock:
            if shared has the key:
                push shared[key] to offsets; go on to the next
            shared[key] = plan.recordCount
        push plan.recordCount to offsets
        plan.recordCount += geometryCount * rayTypes
    return plan

RecordFor(plan, instance, geometry, rayType):
    if instance >= the number of offsets: return kNoRecord
    return HitRecordIndex(offsets[instance], geometry,
                          plan.rayTypes, rayType)

@mine

@seen

## Step 9 · The check {think} `std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances);`

@job
Given a plan and the [[instances]] it is meant for, return every way the plan breaks the rules of Steps 1 to 5, one
sentence each, in a fixed order; an empty list means the plan is safe to trace. A plan made by `PlanHitRecords` breaks
few of them; a plan made or changed by hand, or for another scene, can break any. The sentences are the header's, and
the tests compare them exactly.

@idea
1. **Said here, or nowhere.** Every mistake measured in Part 1 was silent on the GPU: nothing reported it, and where
   the trace's terms or the offsets were wrong, the wrong record ran or the low four bits decided which did. So this check is the only place they are ever said, and it says all of them at once: it collects
   every sentence in a list and returns the list whole, never stopping at the first. A plan with six faults says six
   things, and they are fixed at once.
2. **The ray types first.** They concern every instance, so they come before anything about one. 0 ray types is a
   stride of 0, which sends every geometry to the same record. More than `kMaxRayTypes` (15) is Step 4's measurement:
   only the low 4 bits of the stride are read, so 16 counted as 0 and every shaft ran the head's record. The sentence
   says what the stride would be read as: the ray types' low four bits.
3. **A plan for another scene: said alone.** When the plan has not one offset for each instance, there is no offset to
   judge an instance by, so nothing about the [[instances]] can be said. That one sentence, and the list goes back. It
   is the only early return.
4. **Each instance as a range of records.** Its block covers the records from its offset (its begin) up to, not
   including, the offset plus `geometryCount × rayTypes` (its end). Worked out in 64 bits: two 32-bit numbers
   multiplied can pass what 32 bits hold (2^31 geometries times two ray types is 2^32, which 32 bits make 0, and the
   block would seem to fit). Then three questions about the range, in the header's order: is it empty (no geometries:
   nothing a ray can hit, a mistake further up); does its begin fit the 24-bit offset field of the instance record
   (`MakeInstance`, [Lesson 114](lesson:114), gives nothing for 2^24 or more, so this says it first, and why); does its
   end pass `recordCount` (past the hit region, which the specification forbids).
5. **Sharers measured against the first.** Step 8 made each key's block from the first instance with that key, so
   that instance fixes the key's geometry count and offset. A later sharer with another count reads geometries the
   block does not have; one at another offset reads records Step 10's hit list never wrote. Two maps from key, each
   filled the first time a key is seen, keep what the first instance had.
6. **Overlaps with every earlier instance.** Two ranges meet when each begins before the other ends; blocks that only
   touch do not meet, and an empty block meets nothing (its own sentence already says it is wrong). Sharers are skipped:
   they share their block on purpose. But two `kUniqueBlock` [[instances]] are not sharers, though their keys are
   equal, so the skip asks that the key is not `kUniqueBlock` first. Step 5's figure is the overlap this exists for.

@figure short

@plan
1. `ValidateHitPlan`: start an empty list of sentences.
2. When the plan's ray types are `0u`, add the zero sentence. When they are above `kMaxRayTypes`, add the ray-types
   sentence, naming the ray types twice and then their low four bits.
3. When the number of the plan's offsets is not the number of [[instances]], add the sentence naming both numbers,
   and return the list.
4. Make two empty `std::map`s from share key: one to a geometry count, one to an offset.
5. For each instance, in order: take its begin, which is its offset, and its end, which is the offset plus its geometry
   count times the plan's ray types, both as `uint64_t`, with the geometry count made 64-bit before it is multiplied.
6. Then, in this order: the no-geometries sentence when its geometry count is `0u`; the 24-bit sentence when its begin
   is above `kMaxInstanceRecordOffset`; the past-the-table sentence, naming its begin, its end less one and the plan's
   record count, when its end is above the record count.
7. When its share key is not `kUniqueBlock`: try to put the key in both maps, with this instance's geometry count and
   offset. Where the key was there already, add the count sentence when the count kept differs from this one, and the
   offset sentence when the offset kept differs.
8. Then for each earlier instance, in order: skip it when this instance's key is not `kUniqueBlock` and the earlier
   one's key is the same. Otherwise take the earlier one's begin and end the same way; when both blocks have records
   and each begins before the other ends, add the overlap sentence, the earlier instance named first.
9. After the last instance, return the list.

@rules
`rayTypes` 0 is `"rayTypes is 0: every trace needs at least one ray type"` | the header's first sentence. A trace's stride of 0 would send every geometry to the same record, and no ray type would have records of its own. The test expects that sentence alone for 0 ray types. Leaving it out is caught ("9 check: zero ray types fine").
more than `kMaxRayTypes` (15) is `"N ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride N would be read as M"`, N the ray types and M their low 4 bits (`N & 15`); 15 is allowed | Step 4: `sbtRecordStride` 16 counted as 0 and every shaft ran the head's record, `sbtRecordOffset` 16 ran ray type 0's records, and the layer said nothing; only the check can say it. The test expects nothing for 15, `"... read as 0"` for 16 and `"... read as 1"` for 17. Refusing 15 is caught ("9 check: fifteen refused").
the ray-type sentences come first | the header: "In order", the ray types first. The test of six faults expects its first sentence to start with `"17 ray types"`. The ray-type sentence put at the end of the list is caught ("9 check: ray types said last").
a plan whose number of offsets is not the number of [[instances]] gets `"the plan has A offsets for B instances"`, and nothing after it | the header: "said alone if so". There is no offset to judge an instance by. The test gives a plan of 2 offsets for 3 [[instances]], the third with no geometries, and expects that one sentence only. Going on after it, and not checking the number at all, are each caught ("9 check: count mismatch goes on", "9 check: count unchecked").
then each instance `i` in order, its sentences in this order: no geometries, the 24-bit offset, past the table, the sharer's count, the sharer's offset, then its overlaps with earlier [[instances]] | the header lists them so; the test of six faults reads them by position: instance 1's empty block, then instance 2's records past the table before its sharing count, then the two overlaps. The list sorted before it is returned is caught ("9 check: sentences sorted").
a geometry count of 0 is `"instance I has no geometries"` | the header's sentence. An instance with no geometries has nothing a ray can hit, so a count of 0 here is a mistake further up; and its empty block gives it the same offset as the next instance. The test plans 1, 0 and 1 geometries and expects that sentence for instance 1 only. Leaving it out is caught ("9 check: empty fine").
an offset above `kMaxInstanceRecordOffset` (16777215) is `"instance I: offset O does not fit the 24-bit instanceShaderBindingTableRecordOffset"`; 16777215 itself fits | the instance record keeps 24 bits of it, and `MakeInstance` (Lesson 114) refuses more: a plan that needs more is said here, before `MakeInstance` refuses it. The test's first instance sits at 16777215 and is allowed; the second, at 16777216, is not. `>=` in place of `>`, and no check, are each caught ("9 check: 24 bits >=", "9 check: 24 bits unchecked").
a block whose end passes `recordCount` is `"instance I: records B to L run past the table's N records"`, B its first record and L its last (end − 1); a block that ends at `recordCount` is inside | the specification (1.4.357): "All data accessed must be less than pHitShaderBindingTable->size bytes from the base address". The test expects `"instance 1: records 4 to 9 run past the table's 9 records"`, and nothing when the table has 10. `>=` in place of `>`, no check, and the end named in place of the last record are each caught ("9 check: past >=", "9 check: past unchecked", "9 check: last record off by one").
the end is `begin + geometryCount × rayTypes` worked out in 64 bits, the product too | `geometryCount × rayTypes` alone can pass what 32 bits hold. The test plans 2^31 geometries with two ray types, 2^32 records, which 32 bits would make 0, and expects `"instance 0: records 0 to 4294967295 run past the table's 4 records"`. The end worked out in 32 bits is caught ("9 check: end in 32 bits").
a later sharer whose geometry count is not its key's first instance's is `"instance I shares key K with G geometries but has H"` | the header's sentence. The block is made from the first instance (Step 8), so it is the one the others must match: a sharer with three geometries in a two-geometry block would read its third geometry's records from whatever block comes next. The test expects `"instance 2 shares key 7 with 2 geometries but has 1"`. No check is caught ("9 check: key geometries unchecked").
a later sharer whose offset is not its key's first instance's is `"instance I shares key K at offset O, not the key's F"`, said apart from the count | the header's sentence. `HitGroupsFor` writes a shared block once, at its first instance's offset (Step 10): a sharer placed elsewhere by hand reads records never written. The test expects `"instance 1 shares key 7 at offset 4, not the key's 0"`. No check is caught ("9 check: sharer offset unchecked").
for each earlier instance `j`, in order, whose block and `i`'s both have records and meet, `"instances J and I: their records overlap"`; blocks that only touch do not meet | the header: "for each earlier instance j whose block overlaps i's". Step 5: overlapping blocks ran each other's hit groups, and nothing reported it. The test expects `"instances 0 and 1: their records overlap"` for blocks `[0, 4)` and `[2, 6)`, and nothing for `[0, 4)`, `[4, 8)`, `[8, 12)`. No check, and touching blocks taken to meet, are each caught ("9 check: overlap unchecked", "9 check: touching overlaps").
two [[instances]] with the same key (not `kUniqueBlock`) are not compared for overlap; two with `kUniqueBlock` are | the header: an overlap with an instance that does "not share its key". Sharers share their block on purpose: the same records, not an overlap. The clean plan of "[[Instances]] with the same share key use one block" has three [[instances]] at offset 0, and must give no sentence; the overlap test's [[instances]] are all `kUniqueBlock`. Sharers compared, and `kUniqueBlock` [[instances]] skipped as if they shared, are each caught ("9 check: sharers overlap", "9 check: unique blocks never compared").
an empty block overlaps nothing | the header: "a block of no records overlaps nothing"; its own sentence already says it is wrong. The test of six faults has an empty block at offset 1, inside another, and expects no overlap for it. Empty blocks compared is caught ("9 check: empty overlaps").
every sentence is collected; the only early return is the one for the number of offsets | a plan with six faults says six things, and they are fixed at once. Stopping after the first instance with a problem is caught ("9 check: first problem only").

@checks

@hint
`std::to_string` turns each number into text. Keep `begin` and `end` as `uint64_t`, and cast the geometry count to
`uint64_t` before multiplying, or the product wraps first. Two `std::map`s from share key, one for the geometry count
and one for the offset, remember each key's first instance: `emplace` returns a pair whose `second` says whether the key was new. Two ranges
`[b1, e1)` and `[b2, e2)` meet when each begins before the other ends.

@pseudo
problems = empty
N = plan.rayTypes
if N == 0:
    add "rayTypes is 0: every trace needs at least one ray type"
if N > kMaxRayTypes:
    add N + " ray types: only 4 bits of sbtRecordOffset and "
        + "sbtRecordStride are used, so the stride " + N
        + " would be read as " + (N & 15)
if the number of offsets != the number of instances:
    add "the plan has " + (the number of offsets) + " offsets for "
        + (the number of instances) + " instances"
    return problems
keyGeometries, keyOffsets = maps from share key, empty
for each instance i:
    begin = offsets[i]
    end = begin + geometryCount * N                  (all 64-bit)
    if geometryCount == 0: add "instance " + i + " has no geometries"
    if begin > kMaxInstanceRecordOffset:
        add "instance " + i + ": offset " + begin + " does not fit "
            + "the 24-bit instanceShaderBindingTableRecordOffset"
    if end > plan.recordCount:
        add "instance " + i + ": records " + begin + " to " + (end - 1)
            + " run past the table's " + recordCount + " records"
    if shareKey is not kUniqueBlock:
        if the key is new: keep geometryCount and begin for it
        else:
            if its kept count differs: add "instance " + i
                + " shares key " + shareKey + " with " + kept count
                + " geometries but has " + geometryCount
            if its kept offset differs: add "instance " + i
                + " shares key " + shareKey + " at offset " + begin
                + ", not the key's " + kept offset
    for each earlier instance j:
        if both have the same key, and it is not kUniqueBlock: skip j
        otherBegin, otherEnd = j's block, as above
        if both blocks have records, begin < otherEnd
           and otherBegin < end:
            add "instances " + j + " and " + i
                + ": their records overlap"
return problems

@mine

@seen

## Step 10 · The hit list {think} `std::vector<uint32_t> HitGroupsFor(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances, const std::function<uint32_t(uint32_t instance, uint32_t geometry, uint32_t rayType)>& groupOf);`

@job
Turn the plan into the list `FillSbt` (Lesson 123) takes for the hit region: one hit group index for each record, in
record order. The caller says which group each (instance, geometry, ray type) runs, through `groupOf`; `HitGroupsFor`
asks it, and puts each answer at the record that triple reads. A shared block is asked of its first instance only.

@idea
1. **A list as long as the table, all zeros.** `FillSbt` ([Lesson 123](lesson:123), Step 11) takes the hit region's
   groups as a list in record order: entry `k` is the group record `k` runs. So the list has one entry for each of the
   plan's records, and a record no instance reaches keeps group 0, as the header says.
2. **Ask the formula where each answer goes.** For every instance, every geometry below its count and every ray type
   below the plan's, `RecordFor` (Step 8: the record that triple reads, or `kNoRecord`) says where the group goes.
   Counting records along instead would be a second copy of the formula; asking `RecordFor` makes the list match what
   the hardware reads by construction, sharing included. The figure shows the one block: the head's two ray types at
   records 0 and 1, the shaft's at 2 and 3.
3. **A shared block once.** A shared block's later [[instances]] land on the same records, so asking them again would
   only write the same records twice, or different groups over the first one's. A set of the keys whose block is
   written already says which [[instances]] to skip entirely, as the header asks: "a shared block is asked of the
   first instance that uses it only".
4. **Never past the list.** A plan made by hand, or for another scene, can name records past its own record count
   (Step 9's check would say so, but nothing makes the caller ask it first). A write there would write past the vector,
   so a record not below the list's size is skipped, and `groupOf` is not asked for it.

@figure block

@plan
1. `HitGroupsFor`: make a list of `uint32_t` with one entry for each of the plan's records, each `0u`.
2. Make an empty `std::set` of the share keys whose block is written.
3. For each instance, in order: when its share key is not `kUniqueBlock`, put the key in the set; if it was in the
   set already, go on to the next instance.
4. For each geometry below the instance's geometry count, and inside that each ray type below the plan's ray types:
   ask `RecordFor` for the record. When the record is below the list's size, set that entry to what `groupOf` gives
   for the instance, the geometry and the ray type.
5. After the last instance, return the list.

@rules
the list has `recordCount` entries, each 0 to begin with | the header: "recordCount entries", and "A record no instance reaches keeps group 0". `FillSbt` (Lesson 123) takes the hit region's groups in record order: entry `k` is record `k`'s group. A list grown past the record count is caught ("10 groups: grown past the table"). Unreached records starting at group 1 are not ("10 groups: records start at group 1 (passes)"): every test's plan reaches every record, so the zeros are checked only by reading it.
for each instance in order, each geometry below its count and each ray type below `plan.rayTypes`, the group `groupOf(i, g, r)` goes at `RecordFor(plan, i, g, r)`; `groupOf` is asked once for each triple it writes, in that order, and never otherwise | the header: "groupOf(instance, geometry, rayType) names the group". The records come from the formula the hardware applies, so the list matches what a hit reads. The test plans three [[instances]], the first and third sharing key 4, ray type 0 answering `10 × i + g` and ray type 1 always 9, and expects the list 0, 9, 1, 9, 10, 9. Ray type 0 only, geometry 0 only, and geometry and ray type swapped in the question are each caught ("10 groups: ray type 0 only", "10 groups: geometry 0 only", "10 groups: record by order").
an instance whose key is not `kUniqueBlock` and was written already is not asked at all | the header: "a shared block is asked of the first instance that uses it only". Its copies read the same records; asking them again would only write the same records twice, or different ones over them. The test records which [[instances]] `groupOf` was asked about and expects 0, 0, 0, 0, 1, 1: never instance 2. Asking it again is caught ("10 groups: shared block asked again").
a record at or past the list's end is not written | a plan made by hand, or for another scene, can name records past the table, and writing them would write past the vector. The test of `HitGroupsFor` also hands it a plan made by hand, one record for two [[instances]] of one geometry each, and expects that one record alone, group 5. A list grown to hold the second record is caught ("10 groups: grown past the table"). Without the check the second instance's record is written past the vector: a plain run here did not notice ("10 groups: no bound check, plain (passes)"), and built with the sanitizers, as `./TestEngine.sh 124 sanitize` builds, the run stopped at the write ("10 groups: no bound check, sanitize").

@checks The last test traces the plan on the GPU: three [[instances]], two sharing a block, two rays a pixel. It checks the plan with your Step 9 check and the table with Lesson 123's `ValidateSbt` first, and traces nothing if either says anything. It needs a GPU with ray tracing [[pipelines]]; elsewhere it is skipped, and says why.

@hint
`std::vector<uint32_t> groups(plan.recordCount, 0u)` makes the zeros. A `std::set<uint32_t>` of the keys whose block is
written already does the skipping: its `insert` returns a pair whose `second` says whether the key was new. A
`std::function` is called like a function: `groupOf(i, g, r)`.

@pseudo
groups = plan.recordCount zeros
written = a set of share keys, empty
for each instance i, in order:
    if its shareKey is not kUniqueBlock:
        if the key is in written: go on to the next instance
        put the key in written
    for each geometry g below its geometryCount:
        for each ray type r below plan.rayTypes:
            record = RecordFor(plan, i, g, r)
            if record < the size of groups:
                groups[record] = groupOf(i, g, r)
return groups

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 124)
TestEngine.bat 124
REM this lesson and every one before it
TestEngine.bat 124 upto
```

@tests
One geometry and one ray type is one record an instance | one record
An instance's block is its geometries times the ray types | blocks
RecordFor is the specification's rule with the plan's terms | RecordFor
Every instance, geometry and ray type has a record of its own, inside the table | every record
[[Instances]] with the same share key use one block | sharing
Sharing a block needs the same number of geometries, and the same offset | sharing's rule
No ray types, or more than fifteen, is reported | ray types
The hardware wraps what the plan must not: ray type 16 is ray type 0, and a stride of 16 is 0 | the hardware
An offset wider than 24 bits is reported | 24 bits
Overlapping blocks are reported | overlaps
A block that runs past the table is reported | past the table
An instance with no geometries is reported | no geometries
A plan for another scene is said, and only that | another scene
Every problem is said, the ray types first, then each instance's in order | every problem
HitGroupsFor fills every record from groupOf, a shared block once | the hit list
Each geometry and each ray type runs its own hit group, a shared block for the copies | traced

**Done when** all 16 pass, and `TestEngine.bat 124 upto` passes too. One needs a GPU with ray tracing [[pipelines]];
elsewhere it is skipped, and says why.

Of 39 small changes to the reference implementation's code for this lesson, in 40 runs because one change, the record
check left out, was built both plainly and with the sanitizers (`renders/mutations.py`, `renders/mutations.out`), 37
were caught by these tests in a plain build, and that one more only when built with the sanitizers. Two runs pass, and
both are named on the page: unreached records starting at group 1 (every test's plan reaches
every record, so Step 10's zeros are checked only by reading it), and the record check left out in a plain build, where
the write past the list went unnoticed.

@box At work
A renderer's scene has thousands of [[instances]] and hundreds of materials; its hit records can be planned the way this
lesson plans them, and a record can hold the material's data after the handle. With more than one ray type, such as the
camera's and the shadow's, the stride every trace passes is best kept in one constant beside the plan, since a trace with
another stride runs the wrong hit groups and nothing reports it.
@end

# Where this shows up next

- [Lesson 125](lesson:125) is ray queries from a fragment shader.
- [Lesson 130](lesson:130) and [Lesson 132](lesson:132) plan their scenes' hit records with this lesson's functions.
